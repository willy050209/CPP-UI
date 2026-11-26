// filepath: tests/mvvm_test.cpp
/**
 * @file mvvm_test.cpp
 * @brief Unit tests for the MVVM framework covering ViewModelBase, RelayCommand, DataContext inheritance, and background thread marshalling.
 *        MVVM 架構（ViewModelBase、RelayCommand、DataContext 繼承、執行緒自動封送）單元測試。
 */

#include <atomic>
#include <cassert>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include "compat/Compat.hpp"
#include "ui/mvvm/ViewModelBase.hpp"
#include "ui/mvvm/ICommand.hpp"
#include "ui/mvvm/RelayCommand.hpp"
#include "ui/controls/Button.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/Border.hpp"
#include "ui/app/Application.hpp"

namespace {

/// <summary>
/// Sample ViewModel exposing Count and Title properties with change notifications.
/// 測試用 ViewModel，提供具備屬性變更通知之 Count 與 Title 屬性。
/// </summary>
class CounterViewModel : public cppui::mvvm::ViewModelBase {
public:
    auto GetCount() const noexcept -> std::int32_t { return m_count; }

    auto SetCount(const std::int32_t newCount) -> bool {
        return SetProperty(m_count, newCount, "Count");
    }

    auto GetTitle() const noexcept -> std::string { return m_title; }

    auto SetTitle(const compat::string_view newTitle) -> bool {
        const std::string s(newTitle.data(), newTitle.size());
        return SetProperty(m_title, s, "Title");
    }

private:
    std::int32_t m_count = 0;
    std::string m_title = "Initial Title";
};

/// <summary>
/// Tests ViewModelBase property change notification and duplicate value suppression.
/// 測試 ViewModelBase 屬性變更通知與重複設值防護。
/// </summary>
static auto TestViewModelPropertyChanged() -> void {
    compat::println("[Test] 測試 ViewModelBase 屬性變更通知...");
    CounterViewModel vm;

    [[maybe_unused]] std::string changedProperty;
    [[maybe_unused]] std::int32_t changeCount = 0;
    vm.AddPropertyChangedHandler([&](const compat::string_view propName) -> void {
        changedProperty = std::string(propName.data(), propName.size());
        changeCount++;
    });

    // First modification: should trigger notification
    // 第一次修改值：應觸發通知
    [[maybe_unused]] const bool changed1 = vm.SetCount(10);
    assert(changed1 == true);
    assert(vm.GetCount() == 10);
    assert(changeCount == 1);
    assert(changedProperty == "Count");

    // Setting the same value: must not trigger notification
    // 設定相同的值：不應觸發通知
    [[maybe_unused]] const bool changed2 = vm.SetCount(10);
    assert(changed2 == false);
    assert(changeCount == 1); // Remains 1 / 仍為 1

    // Modify another property
    // 修改另一個屬性
    [[maybe_unused]] const bool changed3 = vm.SetTitle("Updated");
    assert(changed3 == true);
    assert(changeCount == 2);
    assert(changedProperty == "Title");

    compat::println("  ✔ ViewModelBase 屬性變更與重複值保護驗證通過！");
}

/// <summary>
/// Tests RelayCommand execution, CanExecute predicate, CanExecuteChanged, and factory helpers.
/// 測試 RelayCommand 執行、可執行狀態判定、變更通知與工廠函數。
/// </summary>
static auto TestRelayCommandExecution() -> void {
    namespace mvvm = cppui::mvvm;
    compat::println("[Test] 測試 RelayCommand 執行與可執行狀態...");
    bool executed = false;
    bool canRun = false;

    const auto cmd = std::make_shared<mvvm::RelayCommand>(
        [&]() -> void { executed = true; },
        [&]() -> bool { return canRun; }
    );

    assert(cmd->CanExecute() == false);
    assert(executed == false);

    canRun = true;
    assert(cmd->CanExecute() == true);

    cmd->Execute();
    assert(executed == true);

    // Test CanExecuteChanged notification
    // 測試 CanExecuteChanged 通知
    [[maybe_unused]] bool canExecuteChangedNotified = false;
    cmd->AddCanExecuteChangedHandler([&]() -> void {
        canExecuteChangedNotified = true;
    });

    cmd->NotifyCanExecuteChanged();
    assert(canExecuteChangedNotified == true);

    // Test RelayCommand::Create and MakeCommand factory helpers
    // 測試 RelayCommand::Create 與 MakeCommand 工廠函數
    [[maybe_unused]] bool factoryExecuted1 = false;
    const auto cmdCreate = mvvm::RelayCommand::Create([&]() -> void { factoryExecuted1 = true; });
    assert(cmdCreate != nullptr);
    assert(cmdCreate->CanExecute() == true);
    cmdCreate->Execute();
    assert(factoryExecuted1 == true);

    [[maybe_unused]] bool factoryExecuted2 = false;
    const auto cmdMake = mvvm::MakeCommand(
        [&]() -> void { factoryExecuted2 = true; },
        []() -> bool { return true; });
    assert(cmdMake != nullptr);
    assert(cmdMake->CanExecute() == true);
    cmdMake->Execute();
    assert(factoryExecuted2 == true);

    compat::println("  ✔ RelayCommand 執行、狀態通知與工廠函數驗證通過！");
}

/// <summary>
/// Tests Button command binding and automatic IsEnabled synchronization with CanExecute.
/// 測試 Button 命令綁定與 IsEnabled 隨 CanExecute 自動連動。
/// </summary>
static auto TestButtonCommandBindingAndCanExecute() -> void {
    namespace mvvm = cppui::mvvm;
    namespace controls = cppui::controls;
    compat::println("[Test] 測試 Button 命令綁定與 IsEnabled 自動連動...");
    [[maybe_unused]] bool cmdRan = false;
    bool allowed = false;

    const auto cmd = std::make_shared<mvvm::RelayCommand>(
        [&]() -> void { cmdRan = true; },
        [&]() -> bool { return allowed; }
    );

    const auto btn = std::make_shared<controls::Button>("Action");
    btn->SetCommand(cmd);

    // Since allowed is initially false, the button must be disabled automatically
    // 由於 allowed 初始為 false，按鈕應自動被禁用
    assert(btn->IsEnabled() == false);

    // Simulate click on disabled button; command must not execute
    // 模擬點擊被禁用的按鈕，命令不應執行
    btn->OnClick([&]() -> void {});
    assert(cmdRan == false);

    // Update condition and broadcast state change
    // 變更條件並廣播狀態變更
    allowed = true;
    cmd->NotifyCanExecuteChanged();

    // Button should become enabled automatically
    // 按鈕應自動變為啟用狀態
    assert(btn->IsEnabled() == true);

    // Trigger button command execution
    // 觸發按鈕點擊
    if (btn->IsEnabled() && btn->GetCommand()->CanExecute()) {
        btn->GetCommand()->Execute();
    }
    assert(cmdRan == true);

    compat::println("  ✔ Button Command 綁定與自動啟用/禁用連動驗證通過！");
}

/// <summary>
/// Tests DataContext inheritance down the visual tree and local child overrides.
/// 測試 DataContext 沿視覺樹向下繼承與局部子節點覆寫。
/// </summary>
static auto TestDataContextVisualTreeInheritance() -> void {
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    compat::println("[Test] 測試 DataContext 沿視覺樹繼承...");
    const auto rootPanel = std::make_shared<layout::StackPanel>();
    const auto border = std::make_shared<layout::Border>();
    const auto button = std::make_shared<controls::Button>("Click");

    border->SetChild(button);
    rootPanel->AddChild(border);

    const auto vm = std::make_shared<CounterViewModel>();
    vm->SetCount(99);

    // Before setting DataContext, all nodes should return nullptr
    // 在未設定 DataContext 前，所有節點均應為 nullptr
    assert(button->GetDataContext() == nullptr);
    assert(border->GetDataContext() == nullptr);
    assert(rootPanel->GetDataContext() == nullptr);

    // Set DataContext only on the top-level rootPanel
    // 僅在最頂層 rootPanel 設定 DataContext
    rootPanel->SetDataContext(vm);

    // Child border and grandchild button should inherit vm down the visual tree
    // 子節點 border 與孫節點 button 應自動沿視覺樹繼承取得 vm
    assert(rootPanel->GetDataContext() == vm);
    assert(border->GetDataContext() == vm);
    assert(button->GetDataContext() == vm);

    [[maybe_unused]] const auto resolvedVm = button->GetDataContentType<CounterViewModel>();
    assert(resolvedVm != nullptr);
    assert(resolvedVm->GetCount() == 99);

    // If a child overrides its own DataContext, it should resolve its own instance
    // 若子節點手動覆蓋自己的 DataContext，應取得自己的實例
    const auto customVm = std::make_shared<CounterViewModel>();
    customVm->SetCount(777);
    button->SetDataContext(customVm);

    assert(button->GetDataContentType<CounterViewModel>()->GetCount() == 777);
    assert(border->GetDataContentType<CounterViewModel>()->GetCount() == 99);

    compat::println("  ✔ DataContext 視覺樹向下繼承與局部覆寫驗證通過！");
}

/// <summary>
/// Tests RelayCommand parameterized Execute and CanExecute callbacks.
/// 測試 RelayCommand 攜帶參數之 Execute 與 CanExecute 回呼。
/// </summary>
static auto TestRelayCommandWithParameter() -> void {
    namespace mvvm = cppui::mvvm;
    compat::println("[Test] 測試 RelayCommand 攜帶參數之 Execute 與 CanExecute...");
    [[maybe_unused]] std::int32_t receivedValue = 0;
    const auto cmd = std::make_shared<mvvm::RelayCommand>(
        [&](void* const p) -> void {
            if (p) {
                receivedValue = *static_cast<std::int32_t*>(p);
            }
        },
        [](void* const p) -> bool {
            if (!p) {
                return false;
            }
            return *static_cast<std::int32_t*>(p) > 0;
        }
    );

    std::int32_t testNeg = -5;
    assert(cmd->CanExecute(&testNeg) == false);

    std::int32_t testPos = 42;
    assert(cmd->CanExecute(&testPos) == true);

    cmd->Execute(&testPos);
    assert(receivedValue == 42);

    compat::println("  ✔ RelayCommand 參數化命令執行與判定驗證通過！");
}

/// <summary>
/// Tests broadcasting PropertyChanged events to multiple observers.
/// 測試 ViewModelBase 向多個觀察者廣播屬性變更事件。
/// </summary>
static auto TestMultiplePropertyChangedObservers() -> void {
    compat::println("[Test] 測試 ViewModelBase 多觀察者廣播...");
    CounterViewModel vm;

    [[maybe_unused]] std::int32_t observer1Count = 0;
    [[maybe_unused]] std::int32_t observer2Count = 0;
    [[maybe_unused]] std::string obs1Prop;
    [[maybe_unused]] std::string obs2Prop;

    vm.AddPropertyChangedHandler([&](const compat::string_view p) -> void {
        observer1Count++;
        obs1Prop = std::string(p.data(), p.size());
    });

    vm.AddPropertyChangedHandler([&](const compat::string_view p) -> void {
        observer2Count++;
        obs2Prop = std::string(p.data(), p.size());
    });

    vm.SetCount(100);

    assert(observer1Count == 1);
    assert(observer2Count == 1);
    assert(obs1Prop == "Count");
    assert(obs2Prop == "Count");

    compat::println("  ✔ ViewModelBase 多重觀察者廣播驗證通過！");
}

/// <summary>
/// Tests multi-level deep visual tree DataContext overrides and sibling branch isolation.
/// 測試深層視覺樹 DataContext 多層級局部覆寫與兄弟分支隔離。
/// </summary>
static auto TestDeepDataContextVisualTreeOverride() -> void {
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    compat::println("[Test] 測試深層視覺樹 DataContext 多層級局部覆寫...");
    const auto root = std::make_shared<layout::StackPanel>();
    const auto childBranch1 = std::make_shared<layout::Border>();
    const auto grandchild = std::make_shared<controls::Button>("GrandChild");
    childBranch1->SetChild(grandchild);

    const auto childBranch2 = std::make_shared<controls::Button>("Sibling");

    root->AddChild(childBranch1);
    root->AddChild(childBranch2);

    const auto vmRoot = std::make_shared<CounterViewModel>();
    vmRoot->SetCount(10);

    const auto vmBranch1 = std::make_shared<CounterViewModel>();
    vmBranch1->SetCount(20);

    root->SetDataContext(vmRoot);
    childBranch1->SetDataContext(vmBranch1);

    // Verify grandchild inherits vmBranch1 (count=20)
    // 驗證 grandchild 繼承 branch1 的 vmBranch1 (count=20)
    assert(grandchild->GetDataContentType<CounterViewModel>()->GetCount() == 20);

    // Verify sibling inherits vmRoot (count=10)
    // 驗證 sibling 繼承 root 的 vmRoot (count=10)
    assert(childBranch2->GetDataContentType<CounterViewModel>()->GetCount() == 10);

    compat::println("  ✔ 深層視覺樹 DataContext 多層級繼承與分支隔離驗證通過！");
}

/// <summary>
/// Tests automatic marshalling of background thread ViewModel property updates to the UI thread.
/// 測試背景執行緒修改 ViewModel 屬性時自動封送至主執行緒通知。
/// </summary>
static auto TestViewModelBackgroundThreadMarshalling() -> void {
    compat::println("[Test] 測試 ViewModelBase 背景執行緒屬性變更自動封送至主執行緒...");
    const auto vm = std::make_shared<CounterViewModel>();

    std::atomic<std::int32_t> notificationCount{ 0 };
    [[maybe_unused]] std::thread::id receivedThreadId;
    [[maybe_unused]] std::string receivedProperty;

    vm->AddPropertyChangedHandler([&](const compat::string_view propName) -> void {
        notificationCount++;
        receivedThreadId = std::this_thread::get_id();
        receivedProperty = std::string(propName.data(), propName.size());
    });

    std::thread worker([&]() -> void {
        // Update ViewModel property from a background thread
        // 從背景執行緒更新 ViewModel 屬性
        vm->SetCount(42);
    });
    worker.join();

    // After background thread update, handler is marshalled to the Dispatcher queue
    // and must not fire before the main thread drains tasks / calls DoEvents
    // 在背景執行緒變更後，因為被自動封送至 Dispatcher 佇列，
    // 在主執行緒 DrainTasks / DoEvents 之前，handler 尚未被觸發
    assert(notificationCount == 0);

    // Main thread processes the event queue
    // 主執行緒處理事件佇列
    cppui::app::Application::DoEvents();

    // Verify callback ran safely on the main thread
    // 驗證回呼已在主執行緒安全執行
    assert(notificationCount == 1);
    assert(receivedProperty == "Count");
    assert(receivedThreadId == std::this_thread::get_id());
    assert(vm->GetCount() == 42);

    compat::println("  ✔ ViewModelBase 背景執行緒屬性變更自動封送 (Thread Marshalling) 驗證通過！");
}

} // namespace

/// <summary>
/// Entry point executing the MVVM framework unit test suite.
/// 測試進入點，執行全部 MVVM 框架單元測試套件。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==================================================");
    compat::println(" CPPUI MVVM Framework TDD Unit Test Suite");
    compat::println("==================================================");

    TestViewModelPropertyChanged();
    TestRelayCommandExecution();
    TestButtonCommandBindingAndCanExecute();
    TestDataContextVisualTreeInheritance();
    TestRelayCommandWithParameter();
    TestMultiplePropertyChangedObservers();
    TestDeepDataContextVisualTreeOverride();
    TestViewModelBackgroundThreadMarshalling();

    compat::println("==================================================");
    compat::println(" 全部 8 項 MVVM 單元測試通過！");
    compat::println("==================================================");
    return 0;
}
