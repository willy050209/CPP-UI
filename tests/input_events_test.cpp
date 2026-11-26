// filepath: tests/input_events_test.cpp
/**
 * @file input_events_test.cpp
 * @brief Unit tests for input routing, bubbling/tunneling events, focus management, and raw input pipeline.
 *        輸入路由、冒泡與穿透事件、焦點管理與原始輸入管線單元測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/Visual.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/input/InputTypes.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"

namespace {

/// <summary>
/// Named UIElement test helper for event routing verification.
/// 用於事件路由驗證的具名 UIElement 測試輔助類別。
/// </summary>
class TestElement : public cppui::core::UIElement {
public:
    std::string name;
    explicit TestElement(std::string n) : name(std::move(n)) {}
};

/// <summary>
/// UIElement subclass counting virtual input hook invocations.
/// 用於計算虛擬輸入掛鉤方法呼叫次數的 UIElement 子類別。
/// </summary>
class HookSpyElement : public cppui::core::UIElement {
public:
    std::int32_t pressedCount = 0;
    std::int32_t releasedCount = 0;
    std::int32_t movedCount = 0;
    std::int32_t keyDownCount = 0;
    std::int32_t keyUpCount = 0;

protected:
    auto OnPointerPressedCore(cppui::input::PointerEventArgs& e) -> void override {
        pressedCount++;
        cppui::core::UIElement::OnPointerPressedCore(e);
    }

    auto OnPointerReleasedCore(cppui::input::PointerEventArgs& e) -> void override {
        releasedCount++;
        cppui::core::UIElement::OnPointerReleasedCore(e);
    }

    auto OnPointerMovedCore(cppui::input::PointerEventArgs& e) -> void override {
        movedCount++;
        cppui::core::UIElement::OnPointerMovedCore(e);
    }

    auto OnKeyDownCore(cppui::input::KeyEventArgs& e) -> void override {
        keyDownCount++;
        cppui::core::UIElement::OnKeyDownCore(e);
    }

    auto OnKeyUpCore(cppui::input::KeyEventArgs& e) -> void override {
        keyUpCount++;
        cppui::core::UIElement::OnKeyUpCore(e);
    }
};

} // namespace

/// <summary>
/// Entry point executing M5 input routing, focus management, and event pipeline tests.
/// 測試進入點，執行 M5 輸入路由、焦點管理與事件管線單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace input = cppui::input;
    namespace pal = cppui::pal;

    compat::println("=================================================");
    compat::println(" [CPPUI M5] Input & Routed Events System Tests   ");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // [Test 1] Tunneling & Bubbling Strict Order
    // [Test 1] 隧道與冒泡嚴格順序驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 1] Tunneling & Bubbling Strict Order...");
    {
        const auto root = std::make_shared<TestElement>("Root");
        const auto child = std::make_shared<TestElement>("Child");
        const auto leaf = std::make_shared<TestElement>("Leaf");

        root->AddVisualChild(child);
        child->AddVisualChild(leaf);

        std::vector<std::string> log;

        const auto attachLog = [&](const std::shared_ptr<TestElement>& elem) -> void {
            elem->AddHandler(input::StandardEvents::PreviewPointerPressed, [&log, n = elem->name](input::RoutedEventArgs&) -> void {
                log.push_back(n + ":Preview");
            });
            elem->AddHandler(input::StandardEvents::PointerPressed, [&log, n = elem->name](input::RoutedEventArgs&) -> void {
                log.push_back(n + ":Bubble");
            });
        };

        attachLog(root);
        attachLog(child);
        attachLog(leaf);

        input::PointerEventArgs args(input::StandardEvents::PointerPressed, leaf.get(), core::Point(10.0f, 10.0f));
        input::EventRoute route(leaf.get());
        route.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, args);

        [[maybe_unused]] const std::vector<std::string> expected = {
            "Root:Preview", "Child:Preview", "Leaf:Preview",
            "Leaf:Bubble", "Child:Bubble", "Root:Bubble"
        };

        assert(log.size() == expected.size());
        for (std::size_t i = 0; i < expected.size(); ++i) {
            assert(log[i] == expected[i]);
        }
        compat::println("  [PASS] Tunneling (Root->Leaf) then Bubbling (Leaf->Root) order verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] Handled Short-Circuiting
    // [Test 2] Handled 標記短路停止傳播驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 2] Handled Short-Circuiting Propagation...");
    {
        const auto root = std::make_shared<TestElement>("Root");
        const auto child = std::make_shared<TestElement>("Child");
        const auto leaf = std::make_shared<TestElement>("Leaf");

        root->AddVisualChild(child);
        child->AddVisualChild(leaf);

        std::vector<std::string> log;

        root->AddHandler(input::StandardEvents::PreviewPointerPressed, [&](input::RoutedEventArgs&) -> void {
            log.push_back("Root:Preview");
        });
        child->AddHandler(input::StandardEvents::PreviewPointerPressed, [&](input::RoutedEventArgs& e) -> void {
            log.push_back("Child:Preview (Handles!)");
            e.SetHandled(true);
        });
        leaf->AddHandler(input::StandardEvents::PreviewPointerPressed, [&](input::RoutedEventArgs&) -> void {
            log.push_back("Leaf:Preview");
        });
        leaf->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs&) -> void {
            log.push_back("Leaf:Bubble");
        });
        child->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs&) -> void {
            log.push_back("Child:Bubble");
        });
        root->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs&) -> void {
            log.push_back("Root:Bubble");
        });

        input::PointerEventArgs args(input::StandardEvents::PointerPressed, leaf.get(), core::Point(10.0f, 10.0f));
        input::EventRoute route(leaf.get());
        route.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, args);

        assert(log.size() == 2);
        assert(log[0] == "Root:Preview");
        assert(log[1] == "Child:Preview (Handles!)");
        assert(args.IsHandled());
        compat::println("  [PASS] Handled = true stops regular downstream and upstream handlers.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] HandledEventsToo Registration
    // [Test 3] HandledEventsToo 註冊行為驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 3] HandledEventsToo Registration...");
    {
        const auto root = std::make_shared<TestElement>("Root");
        const auto leaf = std::make_shared<TestElement>("Leaf");
        root->AddVisualChild(leaf);

        [[maybe_unused]] bool leafCalled = false;
        [[maybe_unused]] bool regularCalled = false;
        [[maybe_unused]] bool handledTooCalled = false;

        leaf->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs& e) -> void {
            leafCalled = true;
            e.SetHandled(true);
        });

        root->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs&) -> void {
            regularCalled = true;
        }, false);

        root->AddHandler(input::StandardEvents::PointerPressed, [&](input::RoutedEventArgs&) -> void {
            handledTooCalled = true;
        }, true); // handledEventsToo = true

        input::PointerEventArgs args(input::StandardEvents::PointerPressed, leaf.get(), core::Point(5.0f, 5.0f));
        input::EventRoute route(leaf.get());
        route.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, args);

        assert(leafCalled);
        assert(!regularCalled);
        assert(handledTooCalled);
        compat::println("  [PASS] handledEventsToo = true correctly receives handled events.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] Pointer Enter & Exit Direct Routing
    // [Test 4] 指標移入與移出直接路由驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 4] Pointer Enter & Exit Direct Routing...");
    {
        input::InputManager::Get().ResetState();

        const auto root = std::make_shared<layout::Panel>();
        root->SetVisualBounds(core::Rect(0.0f, 0.0f, 400.0f, 400.0f));

        const auto btnA = std::make_shared<TestElement>("BtnA");
        btnA->SetVisualOffset(core::Point(10.0f, 10.0f));
        btnA->SetVisualBounds(core::Rect(0.0f, 0.0f, 100.0f, 50.0f));

        const auto btnB = std::make_shared<TestElement>("BtnB");
        btnB->SetVisualOffset(core::Point(150.0f, 10.0f));
        btnB->SetVisualBounds(core::Rect(0.0f, 0.0f, 100.0f, 50.0f));

        root->AddChild(btnA);
        root->AddChild(btnB);

        std::vector<std::string> hoverLog;
        btnA->OnPointerEntered([&](input::PointerEventArgs&) -> void { hoverLog.push_back("BtnA:Enter"); });
        btnA->OnPointerExited([&](input::PointerEventArgs&) -> void { hoverLog.push_back("BtnA:Exit"); });
        btnB->OnPointerEntered([&](input::PointerEventArgs&) -> void { hoverLog.push_back("BtnB:Enter"); });
        btnB->OnPointerExited([&](input::PointerEventArgs&) -> void { hoverLog.push_back("BtnB:Exit"); });

        // 1. Move inside BtnA (20, 20)
        // 1. 滑入 BtnA 內部 (20, 20)
        pal::RawMouseEventData m1;
        m1.position = core::Point(20.0f, 20.0f);
        input::InputManager::Get().ProcessMouseMove(*root, m1, pal::KeyModifiers::None);
        assert(hoverLog.size() == 1 && hoverLog[0] == "BtnA:Enter");
        assert(input::InputManager::Get().GetHoveredElement() == btnA.get());

        // 2. Move inside BtnB (160, 20)
        // 2. 移動至 BtnB 內部 (160, 20)
        pal::RawMouseEventData m2;
        m2.position = core::Point(160.0f, 20.0f);
        input::InputManager::Get().ProcessMouseMove(*root, m2, pal::KeyModifiers::None);
        assert(hoverLog.size() == 3);
        assert(hoverLog[1] == "BtnA:Exit");
        assert(hoverLog[2] == "BtnB:Enter");
        assert(input::InputManager::Get().GetHoveredElement() == btnB.get());

        // 3. Move outside buttons (350, 350)
        // 3. 移出外部 (350, 350)
        pal::RawMouseEventData m3;
        m3.position = core::Point(350.0f, 350.0f);
        input::InputManager::Get().ProcessMouseMove(*root, m3, pal::KeyModifiers::None);
        assert(hoverLog.size() == 4);
        assert(hoverLog[3] == "BtnB:Exit");
        assert(input::InputManager::Get().GetHoveredElement() == root.get());

        input::InputManager::Get().ResetState();
        compat::println("  [PASS] Hover state tracking accurately generates Enter/Exit pair.");
    }

    // -------------------------------------------------------------------------
    // [Test 5] Pointer Capture Semantics
    // [Test 5] 指標捕獲語意驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 5] Pointer Capture Semantics...");
    {
        input::InputManager::Get().ResetState();

        const auto root = std::make_shared<layout::Panel>();
        root->SetVisualBounds(core::Rect(0.0f, 0.0f, 400.0f, 400.0f));

        const auto btn = std::make_shared<TestElement>("Btn");
        btn->SetVisualOffset(core::Point(10.0f, 10.0f));
        btn->SetVisualBounds(core::Rect(0.0f, 0.0f, 100.0f, 50.0f));
        root->AddChild(btn);

        [[maybe_unused]] bool movedReceived = false;
        [[maybe_unused]] bool releasedReceived = false;

        btn->OnPointerMoved([&](input::PointerEventArgs&) -> void { movedReceived = true; });
        btn->OnPointerReleased([&](input::PointerEventArgs&) -> void { releasedReceived = true; });

        // Capture pointer on press
        // 按下時捕獲指標
        input::InputManager::Get().CapturePointer(btn.get());
        assert(input::InputManager::Get().GetCapturedElement() == btn.get());

        // Move mouse to far corner (390, 390); btn must still receive Moved
        // 滑鼠移到視窗最遠角落 (390, 390)，依然應由 btn 收到 Moved
        pal::RawMouseEventData mMove;
        mMove.position = core::Point(390.0f, 390.0f);
        input::InputManager::Get().ProcessMouseMove(*root, mMove, pal::KeyModifiers::None);
        assert(movedReceived);

        // Release mouse; btn receives Released
        // 滑鼠放開，btn 收到 Released
        pal::RawMouseEventData mUp;
        mUp.position = core::Point(390.0f, 390.0f);
        input::InputManager::Get().ProcessMouseUp(*root, mUp, pal::KeyModifiers::None);
        assert(releasedReceived);

        input::InputManager::Get().ReleasePointerCapture();
        assert(input::InputManager::Get().GetCapturedElement() == nullptr);

        compat::println("  [PASS] PointerCapture holds event dispatch even when mouse leaves element.");
    }

    // -------------------------------------------------------------------------
    // [Test 6] Focus Management & Focus Events
    // [Test 6] 焦點管理與焦點事件驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 6] Focus Management & Focus Events...");
    {
        input::FocusManager::Get().ClearFocus();

        const auto elem1 = std::make_shared<TestElement>("Elem1");
        const auto elem2 = std::make_shared<TestElement>("Elem2");
        elem1->SetFocusable(true);
        elem2->SetFocusable(true);

        std::vector<std::string> focusLog;
        elem1->OnGotFocus([&](input::FocusEventArgs&) -> void { focusLog.push_back("Elem1:Got"); });
        elem1->OnLostFocus([&](input::FocusEventArgs&) -> void { focusLog.push_back("Elem1:Lost"); });
        elem2->OnGotFocus([&](input::FocusEventArgs&) -> void { focusLog.push_back("Elem2:Got"); });
        elem2->OnLostFocus([&](input::FocusEventArgs&) -> void { focusLog.push_back("Elem2:Lost"); });

        [[maybe_unused]] const bool s1 = input::FocusManager::Get().SetFocus(elem1.get());
        assert(s1 && elem1->IsFocused() && !elem2->IsFocused());
        assert(input::FocusManager::Get().GetFocusedElement() == elem1.get());
        assert(focusLog.size() == 1 && focusLog[0] == "Elem1:Got");

        [[maybe_unused]] const bool s2 = input::FocusManager::Get().SetFocus(elem2.get());
        assert(s2 && !elem1->IsFocused() && elem2->IsFocused());
        assert(input::FocusManager::Get().GetFocusedElement() == elem2.get());
        assert(focusLog.size() == 3);
        assert(focusLog[1] == "Elem1:Lost");
        assert(focusLog[2] == "Elem2:Got");

        input::FocusManager::Get().ClearFocus();
        assert(!elem1->IsFocused() && !elem2->IsFocused());
        assert(input::FocusManager::Get().GetFocusedElement() == nullptr);
        assert(focusLog.size() == 4 && focusLog[3] == "Elem2:Lost");

        compat::println("  [PASS] GotFocus and LostFocus events dispatched in lockstep.");
    }

    // -------------------------------------------------------------------------
    // [Test 7] Tab & Shift+Tab Navigation Algorithm
    // [Test 7] Tab 與 Shift+Tab 導航演算法驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 7] Tab & Shift+Tab Navigation Algorithm...");
    {
        const auto root = std::make_shared<layout::Panel>();
        const auto f1 = std::make_shared<TestElement>("F1");
        const auto f2 = std::make_shared<TestElement>("F2");
        const auto f3 = std::make_shared<TestElement>("F3");

        f1->SetFocusable(true);
        f2->SetFocusable(true);
        f3->SetFocusable(true);

        f1->SetTabIndex(10);
        f2->SetTabIndex(5);
        f3->SetTabIndex(20);

        root->AddChild(f1);
        root->AddChild(f2);
        root->AddChild(f3);

        // Expected TabIndex order: F2 (5) -> F1 (10) -> F3 (20)
        // 預期 TabIndex 排序為: F2 (5) -> F1 (10) -> F3 (20)
        input::FocusManager::Get().ClearFocus();

        // First Tab: enters F2
        // 第一次 Tab：應進入 F2
        input::FocusManager::Get().MoveFocus(root.get(), true);
        assert(input::FocusManager::Get().GetFocusedElement() == f2.get());

        // Second Tab: enters F1
        // 第二次 Tab：應進入 F1
        input::FocusManager::Get().MoveFocus(root.get(), true);
        assert(input::FocusManager::Get().GetFocusedElement() == f1.get());

        // Third Tab: enters F3
        // 第三次 Tab：應進入 F3
        input::FocusManager::Get().MoveFocus(root.get(), true);
        assert(input::FocusManager::Get().GetFocusedElement() == f3.get());

        // Fourth Tab: wraps back to F2
        // 第四次 Tab：循環回 F2
        input::FocusManager::Get().MoveFocus(root.get(), true);
        assert(input::FocusManager::Get().GetFocusedElement() == f2.get());

        // Shift+Tab (reverse): returns to F3
        // Shift+Tab (逆向)：回到 F3
        input::FocusManager::Get().MoveFocus(root.get(), false);
        assert(input::FocusManager::Get().GetFocusedElement() == f3.get());

        // Clear focus to prevent dangling access across scope destruction
        // 清理焦點，防止跨區塊物件解構時存取
        input::FocusManager::Get().ClearFocus();
        compat::println("  [PASS] TabIndex order and wrap-around navigation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 8] RawInputEvent Pipeline Dispatch
    // [Test 8] RawInputEvent 管線派發驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 8] RawInputEvent Pipeline Dispatch...");
    {
        input::InputManager::Get().ResetState();
        input::FocusManager::Get().ClearFocus();

        const auto root = std::make_shared<layout::Panel>();
        root->SetVisualBounds(core::Rect(0.0f, 0.0f, 600.0f, 400.0f));

        const auto inputTarget = std::make_shared<TestElement>("InputTarget");
        inputTarget->SetVisualOffset(core::Point(50.0f, 50.0f));
        inputTarget->SetVisualBounds(core::Rect(0.0f, 0.0f, 200.0f, 80.0f));
        inputTarget->SetFocusable(true);
        root->AddChild(inputTarget);

        [[maybe_unused]] bool clickPressed = false;
        [[maybe_unused]] bool keyDownReceived = false;
        [[maybe_unused]] std::string typedText;

        inputTarget->OnPointerPressed([&]([[maybe_unused]] input::PointerEventArgs& e) -> void {
            clickPressed = true;
            assert(e.IsLeftButton());
        });

        inputTarget->OnKeyDown([&]([[maybe_unused]] input::KeyEventArgs& e) -> void {
            keyDownReceived = true;
            assert(e.GetKey() == input::Key::A);
            assert(e.GetVirtualKey() == static_cast<std::uint32_t>(input::Key::A));
        });

        inputTarget->OnTextInput([&](input::TextInputEventArgs& e) -> void {
            typedText = std::string(e.GetText().data(), e.GetText().size());
        });

        // 1. Inject MouseDown (70, 70) -> clicks inputTarget and focuses it automatically
        // 1. 注入 MouseDown (70, 70) -> 點擊 inputTarget 並自動獲焦
        const pal::RawInputEvent evDown = pal::RawInputEvent::MakeMouseDown(
            core::Point(70.0f, 70.0f),
            pal::RawMouseButton::Left,
            1,
            pal::KeyModifiers::None
        );
        input::InputManager::Get().ProcessRawEvent(*root, evDown);

        assert(clickPressed);
        assert(input::FocusManager::Get().GetFocusedElement() == inputTarget.get());

        // 2. Inject KeyDown (Key::A)
        // 2. 注入 KeyDown (Key::A)
        const pal::RawInputEvent evKey = pal::RawInputEvent::MakeKeyDown(input::Key::A, 0, pal::KeyModifiers::None);
        input::InputManager::Get().ProcessRawEvent(*root, evKey);
        assert(keyDownReceived);

        // 3. Inject TextInput ('中')
        // 3. 注入 TextInput ('中')
        pal::RawInputEvent evText;
        evText.type = pal::RawEventType::TextInput;
        evText.text.codepoint = 0x4E2D; // '中'
        input::InputManager::Get().ProcessRawEvent(*root, evText);
        assert(typedText == "中");

        input::FocusManager::Get().ClearFocus();
        input::InputManager::Get().ResetState();
        compat::println("  [PASS] RawInputEvent end-to-end pipeline correctly dispatched.");
    }

    // -------------------------------------------------------------------------
    // [Test 9] Virtual Hooks Single Dispatch (No Double-Dispatch)
    // [Test 9] 虛擬掛鉤單次派發驗證（避免重複派發）
    // -------------------------------------------------------------------------
    compat::println("[Test 9] Virtual Hooks Single Dispatch (No Double-Dispatch)...");
    {
        const auto root = std::make_shared<HookSpyElement>();
        const auto child = std::make_shared<HookSpyElement>();
        root->AddVisualChild(child);

        // 1. PointerPressed route dispatch (Preview -> Bubble)
        // 1. PointerPressed 路由派發 (Preview -> Bubble)
        input::PointerEventArgs pressArgs(input::StandardEvents::PointerPressed, child.get(), core::Point(10.0f, 10.0f));
        input::EventRoute pressRoute(child.get());
        pressRoute.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, pressArgs);

        // Child and root should only have their virtual hook invoked EXACTLY ONCE (during bubble)
        // 子節點與根節點的虛擬掛鉤方法應僅在冒泡階段被呼叫一次
        assert(child->pressedCount == 1);
        assert(root->pressedCount == 1);

        // 2. PointerReleased route dispatch
        // 2. PointerReleased 路由派發
        input::PointerEventArgs relArgs(input::StandardEvents::PointerReleased, child.get(), core::Point(10.0f, 10.0f));
        input::EventRoute relRoute(child.get());
        relRoute.Dispatch(input::StandardEvents::PreviewPointerReleased, input::StandardEvents::PointerReleased, relArgs);
        assert(child->releasedCount == 1);
        assert(root->releasedCount == 1);

        // 3. PointerMoved route dispatch
        // 3. PointerMoved 路由派發
        input::PointerEventArgs moveArgs(input::StandardEvents::PointerMoved, child.get(), core::Point(15.0f, 15.0f));
        input::EventRoute moveRoute(child.get());
        moveRoute.Dispatch(input::StandardEvents::PreviewPointerMoved, input::StandardEvents::PointerMoved, moveArgs);
        assert(child->movedCount == 1);
        assert(root->movedCount == 1);

        // 4. KeyDown & KeyUp route dispatch
        // 4. KeyDown 與 KeyUp 路由派發
        input::KeyEventArgs keyArgs(input::StandardEvents::KeyDown, child.get(), input::Key::Return);
        input::EventRoute keyRoute(child.get());
        keyRoute.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, keyArgs);
        assert(child->keyDownCount == 1);
        assert(root->keyDownCount == 1);

        input::KeyEventArgs keyUpArgs(input::StandardEvents::KeyUp, child.get(), input::Key::Return);
        input::EventRoute keyUpRoute(child.get());
        keyUpRoute.Dispatch(input::StandardEvents::PreviewKeyUp, input::StandardEvents::KeyUp, keyUpArgs);
        assert(child->keyUpCount == 1);
        assert(root->keyUpCount == 1);

        // 5. Early termination in tunneling: if preview handled, bubbling skipped and virtual hooks never fire
        // 5. 隧道階段提早終止：若 Preview 已處理，則跳過冒泡且不觸發虛擬掛鉤
        const auto previewHandleChild = std::make_shared<HookSpyElement>();
        previewHandleChild->AddHandler(input::StandardEvents::PreviewPointerPressed, [](input::RoutedEventArgs& e) -> void {
            e.SetHandled(true);
        });
        input::PointerEventArgs handledArgs(input::StandardEvents::PointerPressed, previewHandleChild.get(), core::Point(5.0f, 5.0f));
        input::EventRoute handledRoute(previewHandleChild.get());
        handledRoute.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, handledArgs);
        assert(previewHandleChild->pressedCount == 0);

        compat::println("  [PASS] Single dispatch of virtual hooks verified; preview short-circuiting verified.");
    }

    compat::println("=================================================");
    compat::println(" ALL M5 INPUT & ROUTED EVENTS TESTS PASSED!      ");
    compat::println("=================================================");
    return 0;
}
