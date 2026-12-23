// filepath: tests/platform_app_coverage_test.cpp
/**
 * @file platform_app_coverage_test.cpp
 * @brief Comprehensive, fast, deterministic coverage test suite for Platform, App,
 *        Input, Core, Layout, Dialogs, Clipboard, and Diagnostics subsystems.
 *        涵蓋平台視窗、應用程式生命週期、輸入路由、核心視覺樹、排版、
 *        對話框、剪貼簿與診斷模組之高覆蓋率、快速且確定性單元測試。
 */

#include "compat/Compat.hpp"
#include <cstdio>
#include <cstdlib>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Dispatcher.hpp"
#include "ui/app/Form.hpp"
#include "ui/app/Timer.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/core/Visual.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/diagnostics/VisualTreeInspector.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include "ui/dialogs/FileDialogForm.hpp"
#include "ui/dialogs/FolderBrowserDialog.hpp"
#include "ui/dialogs/MessageBox.hpp"
#include "ui/dialogs/MessageBoxForm.hpp"
#include "ui/dialogs/OpenFileDialog.hpp"
#include "ui/dialogs/SaveFileDialog.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/ILightDismissable.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/Key.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/VirtualizingStackPanel.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/PlatformWindowGeneric.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/pal/RunLoop.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/theme/ThemeManager.hpp"

#include "../src/pal/generic/ClipboardGeneric.hpp"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <imm.h>
#include "../src/pal/win32/ClipboardWin32.hpp"
#include "../src/pal/win32/PlatformWindowWin32.hpp"
#endif

#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace {

/// <summary>
/// Runtime verification helper that always evaluates its condition regardless of NDEBUG.
/// 執行期驗證輔助函式，無論是否定義 NDEBUG 皆會求值並檢查條件。
/// </summary>
/// <param name="condition">Condition expected to be true. / 預期為真的條件。</param>
/// <param name="message">Diagnostic message printed on failure. / 失敗時輸出的診斷訊息。</param>
static auto Require(const bool condition, const compat::string_view message) -> void {
    if (!condition) {
        compat::println("[FAIL] {}", message);
        std::abort();
    }
}

/// <summary>
/// Form subclass exposing protected rendering, resize, and window helpers for coverage tests.
/// 公開受保護之渲染、尺寸調整與視窗輔助方法的 Form 測試子類別。
/// </summary>
class FormCoverageSubclass final : public cppui::app::Form {
public:
    FormCoverageSubclass() = default;

    /// <summary>
    /// Invokes protected RenderFrame directly.
    /// 直接呼叫受保護之 RenderFrame。
    /// </summary>
    auto InvokeRenderFrame() -> void {
        RenderFrame();
    }

    /// <summary>
    /// Invokes protected HandleWindowResize directly.
    /// 直接呼叫受保護之 HandleWindowResize。
    /// </summary>
    /// <param name="width">New width in pixels. / 新寬度（像素）。</param>
    /// <param name="height">New height in pixels. / 新高度（像素）。</param>
    auto InvokeHandleWindowResize(const std::uint32_t width, const std::uint32_t height) -> void {
        HandleWindowResize(width, height);
    }

    /// <summary>
    /// Invokes protected EnsurePlatformWindow directly.
    /// 直接呼叫受保護之 EnsurePlatformWindow。
    /// </summary>
    auto InvokeEnsurePlatformWindow() -> void {
        EnsurePlatformWindow();
    }

    /// <summary>
    /// Invokes protected SetupPlatformEvents directly.
    /// 直接呼叫受保護之 SetupPlatformEvents。
    /// </summary>
    auto InvokeSetupPlatformEvents() -> void {
        SetupPlatformEvents();
    }
};

#if defined(_WIN32)
/// <summary>
/// RAII guard that temporarily locks the Win32 clipboard for failure-path testing.
/// 暫時鎖定 Win32 剪貼簿以測試開啟失敗路徑之 RAII 守衛。
/// </summary>
class ClipboardLockGuard final {
public:
    ClipboardLockGuard() noexcept {
        m_locked = (::OpenClipboard(nullptr) != FALSE);
    }

    ~ClipboardLockGuard() noexcept {
        if (m_locked) {
            ::CloseClipboard();
        }
    }

    ClipboardLockGuard(const ClipboardLockGuard&) = delete;
    auto operator=(const ClipboardLockGuard&) -> ClipboardLockGuard& = delete;

    /// <summary>
    /// Queries whether the clipboard lock was acquired.
    /// 查詢是否成功取得剪貼簿鎖定。
    /// </summary>
    /// <returns>True if locked; otherwise false. / 若已鎖定傳回 true。</returns>
    COMPAT_NODISCARD auto IsLocked() const noexcept -> bool {
        return m_locked;
    }

private:
    bool m_locked = false;
};

/// <summary>
/// RAII guard holding the Win32 clipboard open from a dedicated worker thread with a real HWND
/// so OpenClipboard(nullptr) reliably fails on the calling thread.
/// 於獨立背景執行緒以真實 HWND 鎖定 Win32 剪貼簿之 RAII 守衛，確保主執行緒 OpenClipboard(nullptr) 穩定失敗。
/// </summary>
class ClipboardHwndLockGuard final {
public:
    ClipboardHwndLockGuard() {
        m_worker = std::thread([this]() -> void {
            cppui::pal::WindowDesc desc;
            desc.title = "ClipLock";
            desc.width = 64;
            desc.height = 64;
            desc.visible = false;
            desc.centerScreen = false;
            cppui::pal::win32::PlatformWindowWin32 lockWin(desc);
            const HWND hwnd = lockWin.GetHwnd();
            const bool opened = (hwnd != nullptr) && (::OpenClipboard(hwnd) != FALSE);
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_locked = opened;
                m_ready = true;
            }
            m_cv.notify_one();

            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this]() -> bool { return m_release; });
            lock.unlock();

            if (opened) {
                ::CloseClipboard();
            }
            lockWin.Close();
        });

        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this]() -> bool { return m_ready; });
    }

    ~ClipboardHwndLockGuard() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_release = true;
        }
        m_cv.notify_one();
        if (m_worker.joinable()) {
            m_worker.join();
        }
    }

    ClipboardHwndLockGuard(const ClipboardHwndLockGuard&) = delete;
    auto operator=(const ClipboardHwndLockGuard&) -> ClipboardHwndLockGuard& = delete;

    /// <summary>
    /// Queries whether the worker thread acquired the clipboard lock.
    /// 查詢背景執行緒是否成功鎖定剪貼簿。
    /// </summary>
    /// <returns>True if locked; otherwise false. / 若已鎖定傳回 true。</returns>
    COMPAT_NODISCARD auto IsLocked() const noexcept -> bool {
        return m_locked;
    }

private:
    std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_ready = false;
    bool m_release = false;
    bool m_locked = false;
    std::thread m_worker;
};

/// <summary>
/// RAII guard that sets modifier keys in the calling thread's keyboard state and restores them on exit.
/// 暫時於當前執行緒鍵盤狀態設定修飾鍵並於離開作用域時還原之 RAII 守衛。
/// </summary>
class KeyboardStateModifierGuard final {
public:
    KeyboardStateModifierGuard() noexcept {
        m_saved = (::GetKeyboardState(m_original) != FALSE);
        if (m_saved) {
            BYTE modified[256] = {};
            for (std::size_t i = 0U; i < 256U; ++i) {
                modified[i] = m_original[i];
            }
            modified[VK_CONTROL] = 0x80U;
            modified[VK_SHIFT] = 0x80U;
            modified[VK_MENU] = 0x80U;
            modified[VK_LWIN] = 0x80U;
            ::SetKeyboardState(modified);
        }
    }

    ~KeyboardStateModifierGuard() noexcept {
        if (m_saved) {
            ::SetKeyboardState(m_original);
        }
    }

    KeyboardStateModifierGuard(const KeyboardStateModifierGuard&) = delete;
    auto operator=(const KeyboardStateModifierGuard&) -> KeyboardStateModifierGuard& = delete;

private:
    BYTE m_original[256] = {};
    bool m_saved = false;
};
#endif

/// <summary>
/// Dummy UIElement subclass used to test focus, layout, events, and rendering hooks.
/// 用於測試焦點、排版、事件與繪圖掛鉤之 UIElement 測試衍生類別。
/// </summary>
class CoverageElement final : public cppui::core::UIElement {
public:
    CoverageElement() = default;

    /// <summary>
    /// Overrides OnRender to record rendering calls.
    /// 覆寫 OnRender 以記錄繪圖呼叫次數。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(cppui::rendering::DrawingContext& dc) -> void override {
        (void)dc;
        ++renderCount;
    }

    /// <summary>
    /// Overrides OnKeyUp to record key-up callbacks.
    /// 覆寫 OnKeyUp 以記錄放開按鍵回呼次數。
    /// </summary>
    /// <param name="e">Key event arguments. / 按鍵事件參數。</param>
    auto OnKeyUpCore(cppui::input::KeyEventArgs& e) -> void override {
        (void)e;
        ++keyUpCoreCount;
    }

    // Recorded counters / 呼叫計數器
    std::uint32_t renderCount = 0;
    std::uint32_t keyUpCoreCount = 0;
};

/// <summary>
/// Mock light-dismissable popup paired with a UIElement for InputManager tests.
/// 用於 InputManager Light-Dismiss 測試之模擬浮層元件。
/// </summary>
class MockPopup final : public cppui::core::UIElement, public cppui::input::ILightDismissable {
public:
    MockPopup() {
        SetWidth(100.0f);
        SetHeight(60.0f);
    }

    /// <summary>
    /// Queries whether the popup stays open on outside interaction.
    /// 查詢浮層是否鎖定常開。
    /// </summary>
    /// <returns>True if stays open. / 若常開回傳 true。</returns>
    COMPAT_NODISCARD auto StaysOpen() const noexcept -> bool override {
        return !lightDismissEnabled;
    }

    /// <summary>
    /// Returns the placement target element.
    /// 取得浮層錨點目標元件指標。
    /// </summary>
    /// <returns>Target pointer. / 錨點元件指標。</returns>
    COMPAT_NODISCARD auto PlacementTarget() const noexcept -> cppui::core::UIElement* override {
        return placementTarget;
    }

    /// <summary>
    /// Sets the open or closed state of the popup and tracks dismiss calls.
    /// 設定浮層開啟或關閉狀態並累計關閉次數。
    /// </summary>
    /// <param name="open">True to open; false to dismiss. / true 開啟，false 關閉。</param>
    auto SetIsOpen(const bool open) -> void override {
        if (!open && isOpen) {
            ++dismissCount;
        }
        isOpen = open;
    }

    cppui::core::UIElement* placementTarget = nullptr;
    bool lightDismissEnabled = true;
    bool isOpen = true;
    std::uint32_t dismissCount = 0;
};

/// <summary>
/// Test Form subclass that sets DialogResult and wakes the window upon being shown.
/// 測試用 Form 子類別，於 OnShown 設定對話框結果並喚醒視窗以避免阻塞。
/// </summary>
class InstantModalForm final : public cppui::app::Form {
public:
    explicit InstantModalForm(const cppui::app::DialogResult resultToReturn)
        : m_resultToReturn(resultToReturn) {
        SetTitle("Instant Modal Test");
        SetFormSize(320, 200);
    }

    /// <summary>
    /// Sets the dialog result and wakes the native window immediately.
    /// 設定結果並立即喚醒原生視窗。
    /// </summary>
    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        SetDialogResult(m_resultToReturn);
        if (const auto win = GetPlatformWindow()) {
            win->WakeUp();
        }
    }

private:
    cppui::app::DialogResult m_resultToReturn;
};

/// <summary>
/// Test Form subclass that disposes itself during OnShown without setting DialogResult.
/// 測試用 Form 子類別，於 OnShown 直接呼叫 Close() 以測試模態迴圈 !m_isDisposed 分支。
/// </summary>
class CloseOnShownModalForm final : public cppui::app::Form {
public:
    CloseOnShownModalForm() {
        SetTitle("Close On Shown Modal");
        SetFormSize(240, 160);
    }

    /// <summary>
    /// Disposes the form immediately inside OnShown.
    /// 於 OnShown 立即關閉並釋放表單。
    /// </summary>
    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        Close();
    }
};

/// <summary>
/// Test Form subclass that closes only its underlying platform window during OnShown.
/// 測試用 Form 子類別，於 OnShown 僅關閉底層平台視窗以測試模態迴圈 !m_window->IsClosed() 分支。
/// </summary>
class CloseWindowOnShownModalForm final : public cppui::app::Form {
public:
    CloseWindowOnShownModalForm() {
        SetTitle("Close Win On Shown Modal");
        SetFormSize(240, 160);
    }

    /// <summary>
    /// Closes the platform window directly without calling Form::Close.
    /// 直接關閉底層平台視窗而不呼叫 Form::Close。
    /// </summary>
    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        if (const auto win = GetPlatformWindow()) {
            win->Close();
        }
    }
};

/// <summary>
/// UIElement subclass that invokes Form::FitContentSize re-entrantly during MeasureOverride.
/// 於 MeasureOverride 中重入呼叫 Form::FitContentSize 之測試元件。
/// </summary>
class ReentrantMeasureElement final : public cppui::core::UIElement {
public:
    /// <summary>
    /// Constructs a re-entrant measure helper bound to a target Form.
    /// 建構綁定至目標表單之重入測量測試元件。
    /// </summary>
    /// <param name="targetForm">Target Form pointer. / 目標表單指標。</param>
    explicit ReentrantMeasureElement(cppui::app::Form* const targetForm) noexcept
        : m_targetForm(targetForm) {}

    /// <summary>
    /// Triggers FitContentSize once while already inside FitContentSize.
    /// 在 FitContentSize 執行期間重入觸發一次 FitContentSize。
    /// </summary>
    /// <param name="availableSize">Available layout size. / 可用排版尺寸。</param>
    /// <returns>Fixed desired size. / 固定期望尺寸。</returns>
    auto MeasureOverride(const cppui::core::Size availableSize) -> cppui::core::Size override {
        (void)availableSize;
        if (m_targetForm != nullptr && !m_reentered) {
            m_reentered = true;
            m_targetForm->FitContentSize();
        }
        return cppui::core::Size(120.0f, 80.0f);
    }

private:
    cppui::app::Form* m_targetForm = nullptr;
    bool m_reentered = false;
};

/// <summary>
/// Test Form subclass used to exercise Application::Run() cleanly without hanging.
/// 測試用 Form 子類別，用於安全且非阻塞地驗證 Application::Run() 主迴圈。
/// </summary>
class LoopTestForm final : public cppui::app::Form {
public:
    LoopTestForm() {
        SetTitle("App Loop Coverage Form");
        SetFormSize(300, 200);
    }

    /// <summary>
    /// Marks the form as shown and keeps it alive until the idle handler exits.
    /// 標記顯示並等待閒置回呼結束主迴圈。
    /// </summary>
    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        shownCount += 1;
    }

    std::uint32_t shownCount = 0;
};

/// <summary>
/// Minimal service type used to verify Application::GetRequiredService branches.
/// 用於驗證 Application::GetRequiredService 分支之最小測試服務型別。
/// </summary>
struct DummyCovService final {
    std::int32_t value = 42;
};

/// <summary>
/// Test Form subclass that exits the application loop immediately when shown.
/// 測試用 Form 子類別，於 OnShown 立即呼叫 Application::Exit() 以非阻塞結束訊息迴圈。
/// </summary>
class ExitOnShownForm final : public cppui::app::Form {
public:
    ExitOnShownForm() {
        SetTitle("Exit On Shown Form");
        SetFormSize(240, 160);
    }

    /// <summary>
    /// Posts an exit request when the form is shown.
    /// 表單顯示時投遞結束應用程式請求。
    /// </summary>
    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        cppui::app::Application::Post([]() -> void {
            cppui::app::Application::Exit();
        });
    }
};

/// <summary>
/// Helper performing move-assignment between references to avoid -Wself-move diagnostics.
/// 透過雙重參考執行移動賦值以覆蓋自我移動分支且避免觸發 -Wself-move 警告。
/// </summary>
/// <param name="dst">Destination timer. / 目標計時器。</param>
/// <param name="src">Source timer. / 來源計時器。</param>
static auto MoveAssignTimer(cppui::app::Timer& dst, cppui::app::Timer& src) noexcept -> void {
    dst = std::move(src);
}

/// <summary>
/// Recursively collects all Button controls within a visual subtree.
/// 遞迴蒐集視覺子樹內所有 Button 控制項。
/// </summary>
/// <param name="node">Root visual node. / 根視覺節點。</param>
/// <param name="out">Output button pointer vector. / 輸出按鈕指標清單。</param>
static auto CollectButtons(
    cppui::core::Visual* const node,
    std::vector<cppui::controls::Button*>& out
) -> void {
    if (!node) {
        return;
    }
    if (auto* const btn = dynamic_cast<cppui::controls::Button*>(node)) {
        out.push_back(btn);
    }
    const std::size_t count = node->GetVisualChildrenCount();
    for (std::size_t i = 0; i < count; ++i) {
        CollectButtons(node->GetVisualChild(i), out);
    }
}

/// <summary>
/// Simulates clicking a button by dispatching PointerPressed and PointerReleased routed events.
/// 透過派發 PointerPressed 與 PointerReleased 路由事件模擬點擊按鈕。
/// </summary>
/// <param name="btn">Target button pointer. / 目標按鈕指標。</param>
static auto ClickButton(cppui::controls::Button* const btn) -> void {
    if (!btn) {
        return;
    }
    cppui::input::PointerEventArgs downArgs(
        cppui::input::StandardEvents::PointerPressed,
        btn,
        cppui::core::Point(4.0f, 4.0f),
        cppui::pal::RawMouseButton::Left,
        cppui::pal::KeyModifiers::None,
        1
    );
    btn->RaiseEvent(downArgs);

    cppui::input::PointerEventArgs upArgs(
        cppui::input::StandardEvents::PointerReleased,
        btn,
        cppui::core::Point(4.0f, 4.0f),
        cppui::pal::RawMouseButton::Left,
        cppui::pal::KeyModifiers::None,
        1
    );
    btn->RaiseEvent(upArgs);
}

/// <summary>
/// Tests all Key helpers and every branch in KeyToString.
/// 測試 Key.hpp 所有分類/轉換函式以及 KeyToString 的每個按鍵分支。
/// </summary>
static auto TestKeyCoverage() -> void {
    namespace input = cppui::input;

    volatile std::uint32_t vkA = 0x41U;
    volatile std::uint32_t vkZ = 0x5AU;
    Require(input::FromVirtualKey(vkA) == input::Key::A, "FromVirtualKey(A)");
    Require(input::ToVirtualKey(input::FromVirtualKey(vkZ)) == 0x5AU, "ToVirtualKey(Z)");

    // Modifiers (runtime inputs prevent constant-folding under optimization)
    const input::Key modKeys[] = {
        input::Key::Shift, input::Key::Control, input::Key::Menu,
        input::Key::LShift, input::Key::RShift,
        input::Key::LControl, input::Key::RControl,
        input::Key::LMenu, input::Key::RMenu,
        input::Key::LWin, input::Key::RWin
    };
    for (const input::Key k : modKeys) {
        volatile std::uint32_t raw = static_cast<std::uint32_t>(k);
        Require(input::IsModifierKey(static_cast<input::Key>(raw)), "IsModifierKey(true)");
    }
    volatile std::uint32_t vkEnter = static_cast<std::uint32_t>(input::Key::Enter);
    Require(!input::IsModifierKey(static_cast<input::Key>(vkEnter)), "IsModifierKey(false)");

    // Arrows
    const input::Key arrowKeys[] = {
        input::Key::Left, input::Key::Up, input::Key::Right, input::Key::Down
    };
    for (const input::Key k : arrowKeys) {
        volatile std::uint32_t raw = static_cast<std::uint32_t>(k);
        Require(input::IsArrowKey(static_cast<input::Key>(raw)), "IsArrowKey(true)");
    }
    volatile std::uint32_t vkHome = static_cast<std::uint32_t>(input::Key::Home);
    Require(!input::IsArrowKey(static_cast<input::Key>(vkHome)), "IsArrowKey(false)");

    // Function & Alphanumeric
    volatile std::uint32_t vkF1 = static_cast<std::uint32_t>(input::Key::F1);
    volatile std::uint32_t vkF24 = static_cast<std::uint32_t>(input::Key::F24);
    volatile std::uint32_t vkD0 = static_cast<std::uint32_t>(input::Key::D0);
    volatile std::uint32_t vkD9 = static_cast<std::uint32_t>(input::Key::D9);
    volatile std::uint32_t vkSpace = static_cast<std::uint32_t>(input::Key::Space);
    Require(input::IsFunctionKey(static_cast<input::Key>(vkF1)), "IsFunctionKey(F1)");
    Require(input::IsFunctionKey(static_cast<input::Key>(vkF24)), "IsFunctionKey(F24)");
    Require(!input::IsFunctionKey(static_cast<input::Key>(vkA)), "IsFunctionKey(A)");
    Require(input::IsAlphaNumeric(static_cast<input::Key>(vkD0)), "IsAlphaNumeric(D0)");
    Require(input::IsAlphaNumeric(static_cast<input::Key>(vkD9)), "IsAlphaNumeric(D9)");
    Require(input::IsAlphaNumeric(static_cast<input::Key>(vkA)), "IsAlphaNumeric(A)");
    Require(input::IsAlphaNumeric(static_cast<input::Key>(vkZ)), "IsAlphaNumeric(Z)");
    Require(!input::IsAlphaNumeric(static_cast<input::Key>(vkSpace)), "IsAlphaNumeric(Space)");

    // Exhaustive KeyToString checks
    const std::pair<input::Key, compat::string_view> cases[] = {
        { input::Key::None, "None" },
        { input::Key::Backspace, "Backspace" },
        { input::Key::Tab, "Tab" },
        { input::Key::Clear, "Clear" },
        { input::Key::Return, "Return" },
        { input::Key::Shift, "Shift" },
        { input::Key::Control, "Control" },
        { input::Key::Menu, "Alt" },
        { input::Key::Pause, "Pause" },
        { input::Key::CapsLock, "CapsLock" },
        { input::Key::Escape, "Escape" },
        { input::Key::Space, "Space" },
        { input::Key::PageUp, "PageUp" },
        { input::Key::PageDown, "PageDown" },
        { input::Key::End, "End" },
        { input::Key::Home, "Home" },
        { input::Key::Left, "Left" },
        { input::Key::Up, "Up" },
        { input::Key::Right, "Right" },
        { input::Key::Down, "Down" },
        { input::Key::Select, "Select" },
        { input::Key::Print, "Print" },
        { input::Key::Execute, "Execute" },
        { input::Key::PrintScreen, "PrintScreen" },
        { input::Key::Insert, "Insert" },
        { input::Key::Delete, "Delete" },
        { input::Key::Help, "Help" },
        { input::Key::D0, "0" }, { input::Key::D1, "1" }, { input::Key::D2, "2" },
        { input::Key::D3, "3" }, { input::Key::D4, "4" }, { input::Key::D5, "5" },
        { input::Key::D6, "6" }, { input::Key::D7, "7" }, { input::Key::D8, "8" },
        { input::Key::D9, "9" },
        { input::Key::A, "A" }, { input::Key::B, "B" }, { input::Key::C, "C" },
        { input::Key::D, "D" }, { input::Key::E, "E" }, { input::Key::F, "F" },
        { input::Key::G, "G" }, { input::Key::H, "H" }, { input::Key::I, "I" },
        { input::Key::J, "J" }, { input::Key::K, "K" }, { input::Key::L, "L" },
        { input::Key::M, "M" }, { input::Key::N, "N" }, { input::Key::O, "O" },
        { input::Key::P, "P" }, { input::Key::Q, "Q" }, { input::Key::R, "R" },
        { input::Key::S, "S" }, { input::Key::T, "T" }, { input::Key::U, "U" },
        { input::Key::V, "V" }, { input::Key::W, "W" }, { input::Key::X, "X" },
        { input::Key::Y, "Y" }, { input::Key::Z, "Z" },
        { input::Key::LWin, "LWin" }, { input::Key::RWin, "RWin" },
        { input::Key::Apps, "Apps" }, { input::Key::Sleep, "Sleep" },
        { input::Key::NumPad0, "NumPad0" }, { input::Key::NumPad1, "NumPad1" },
        { input::Key::NumPad2, "NumPad2" }, { input::Key::NumPad3, "NumPad3" },
        { input::Key::NumPad4, "NumPad4" }, { input::Key::NumPad5, "NumPad5" },
        { input::Key::NumPad6, "NumPad6" }, { input::Key::NumPad7, "NumPad7" },
        { input::Key::NumPad8, "NumPad8" }, { input::Key::NumPad9, "NumPad9" },
        { input::Key::Multiply, "Multiply" }, { input::Key::Add, "Add" },
        { input::Key::Separator, "Separator" }, { input::Key::Subtract, "Subtract" },
        { input::Key::Decimal, "Decimal" }, { input::Key::Divide, "Divide" },
        { input::Key::F1, "F1" }, { input::Key::F2, "F2" }, { input::Key::F3, "F3" },
        { input::Key::F4, "F4" }, { input::Key::F5, "F5" }, { input::Key::F6, "F6" },
        { input::Key::F7, "F7" }, { input::Key::F8, "F8" }, { input::Key::F9, "F9" },
        { input::Key::F10, "F10" }, { input::Key::F11, "F11" }, { input::Key::F12, "F12" },
        { input::Key::F13, "F13" }, { input::Key::F14, "F14" }, { input::Key::F15, "F15" },
        { input::Key::F16, "F16" }, { input::Key::F17, "F17" }, { input::Key::F18, "F18" },
        { input::Key::F19, "F19" }, { input::Key::F20, "F20" }, { input::Key::F21, "F21" },
        { input::Key::F22, "F22" }, { input::Key::F23, "F23" }, { input::Key::F24, "F24" },
        { input::Key::NumLock, "NumLock" }, { input::Key::Scroll, "ScrollLock" },
        { input::Key::LShift, "LShift" }, { input::Key::RShift, "RShift" },
        { input::Key::LControl, "LControl" }, { input::Key::RControl, "RControl" },
        { input::Key::LMenu, "LAlt" }, { input::Key::RMenu, "RAlt" },
        { input::Key::OemSemicolon, ";" }, { input::Key::OemPlus, "+" },
        { input::Key::OemComma, "," }, { input::Key::OemMinus, "-" },
        { input::Key::OemPeriod, "." }, { input::Key::OemQuestion, "/" },
        { input::Key::OemTilde, "`" }, { input::Key::OemOpenBrackets, "[" },
        { input::Key::OemPipe, "\\" }, { input::Key::OemCloseBrackets, "]" },
        { input::Key::OemQuotes, "'" }
    };
    for (const auto& entry : cases) {
        Require(input::KeyToString(entry.first) == entry.second, "KeyToString match");
    }
    Require(input::KeyToString(static_cast<input::Key>(0xFFFFU)) == "Unknown", "KeyToString unknown");

    compat::println("[PASS] TestKeyCoverage");
}

/// <summary>
/// Tests Geometry.hpp Point, Size, Rect, Thickness, and Color methods and comparison branches.
/// 測試 Geometry.hpp 之 Point、Size、Rect、Thickness 與 Color 所有方法與比較分支。
/// </summary>
static auto TestGeometryCoverage() -> void {
    namespace core = cppui::core;

    volatile float f1 = 10.0f;
    volatile float f2 = 20.0f;
    volatile float f3 = 30.0f;
    volatile float f4 = 40.0f;
    volatile float fZero = 0.0f;

    const core::Point p1(f1, f2);
    const core::Point p2(f1, f2);
    const core::Point p3(f2, f2);
    const core::Point p4(f1, f3);
    Require(p1 == p2, "Point==");
    Require(!(p1 == p3), "Point x diff");
    Require(!(p1 == p4), "Point y diff");
    Require(p1 != p3, "Point!=");

    const core::Size s1(f1, f2);
    const core::Size s2(f1, f2);
    const core::Size s3(f3, f2);
    const core::Size s4(f1, f3);
    Require(s1 == s2, "Size==");
    Require(!(s1 == s3), "Size w diff");
    Require(!(s1 == s4), "Size h diff");
    Require(!s1.IsEmpty(), "Size not empty");
    Require(core::Size(fZero, f2).IsEmpty(), "Size w empty");
    Require(core::Size(f1, fZero).IsEmpty(), "Size h empty");

    const core::Rect r1(f1, f2, f3, f4);
    const core::Rect rSame(f1, f2, f3, f4);
    Require(r1.Origin() == core::Point(f1, f2), "Rect::Origin");
    Require(r1 == rSame, "Rect==");
    Require(!(r1 == core::Rect(f2, f2, f3, f4)), "Rect x diff");
    Require(!(r1 == core::Rect(f1, f3, f3, f4)), "Rect y diff");
    Require(!(r1 == core::Rect(f1, f2, f4, f4)), "Rect w diff");
    Require(!(r1 == core::Rect(f1, f2, f3, f1)), "Rect h diff");
    Require(!(r1 != rSame), "Rect!= false");
    Require(r1 != core::Rect(fZero, f2, f3, f4), "Rect!= true");
    Require(!r1.IsEmpty(), "Rect not empty");
    Require(core::Rect(f1, f2, fZero, f4).IsEmpty(), "Rect w empty");
    Require(core::Rect(f1, f2, f3, fZero).IsEmpty(), "Rect h empty");

    const core::Thickness tSym(f1, f2);
    const core::Thickness tExplicit(f1, f2, f1, f2);
    Require(tSym == tExplicit, "Thickness==");
    Require(!(tSym == core::Thickness(f3, f2, f1, f2)), "Thickness l diff");
    Require(!(tSym == core::Thickness(f1, f3, f1, f2)), "Thickness t diff");
    Require(!(tSym == core::Thickness(f1, f2, f3, f2)), "Thickness r diff");
    Require(!(tSym == core::Thickness(f1, f2, f1, f3)), "Thickness b diff");
    Require(!(tSym != tExplicit), "Thickness!= false");
    Require(tSym != core::Thickness(f3), "Thickness!= true");

    volatile std::uint8_t c0 = 0;
    volatile std::uint8_t c1 = 10;
    volatile std::uint8_t c2 = 20;
    volatile std::uint8_t c3 = 30;
    volatile std::uint8_t c4 = 40;
    const core::Color colEmpty(c0, c0, c0, c0);
    Require(colEmpty.IsEmpty(), "Color::IsEmpty true");
    Require(!core::Color(c1, c0, c0, c0).IsEmpty(), "Color r non-zero");
    Require(!core::Color(c0, c1, c0, c0).IsEmpty(), "Color g non-zero");
    Require(!core::Color(c0, c0, c1, c0).IsEmpty(), "Color b non-zero");
    Require(!core::Color(c0, c0, c0, c1).IsEmpty(), "Color a non-zero");

    const core::Color colA(c1, c2, c3, c4);
    const core::Color colB(c1, c2, c3, c4);
    Require(colA == colB, "Color==");
    Require(!(colA == core::Color(c0, c2, c3, c4)), "Color r diff");
    Require(!(colA == core::Color(c1, c0, c3, c4)), "Color g diff");
    Require(!(colA == core::Color(c1, c2, c0, c4)), "Color b diff");
    Require(!(colA == core::Color(c1, c2, c3, c0)), "Color a diff");

    compat::println("[PASS] TestGeometryCoverage");
}

/// <summary>
/// Tests RawInputEvent.hpp modifier operators, data constructors, and convenience factory overloads.
/// 測試 RawInputEvent.hpp 修飾鍵運算子、資料建構子與便利工廠多載函式。
/// </summary>
static auto TestRawInputEventCoverage() -> void {
    namespace pal = cppui::pal;
    namespace core = cppui::core;

    volatile std::uint8_t mShift = static_cast<std::uint8_t>(pal::KeyModifiers::Shift);
    volatile std::uint8_t mCtrl = static_cast<std::uint8_t>(pal::KeyModifiers::Control);
    const pal::KeyModifiers combined = static_cast<pal::KeyModifiers>(mShift) | static_cast<pal::KeyModifiers>(mCtrl);
    Require(pal::HasModifier(combined, pal::KeyModifiers::Shift), "operator| Shift");
    Require(pal::HasModifier(combined, pal::KeyModifiers::Control), "operator| Control");

    volatile std::uint32_t cp = 0x41U;
    const pal::RawTextInputData textData(cp);
    Require(textData.codepoint == 0x41U, "RawTextInputData ctor");

    const pal::RawImeData imeShort("hello", 2, true);
    Require(imeShort.cursorPosition == 2 && imeShort.isResult, "RawImeData short");
    const std::string longText(sizeof(imeShort.text) + 32, 'x');
    const pal::RawImeData imeLong(longText, 0, false);
    Require(imeLong.text[sizeof(imeLong.text) - 1] == '\0', "RawImeData truncated null-terminated");

    const core::Point pos(12.0f, 34.0f);
    const auto moveEv = pal::RawInputEvent::MakeMouseMove(pos, combined, 100);
    Require(moveEv.type == pal::RawEventType::MouseMove, "MakeMouseMove 3-arg");
    const auto upEv = pal::RawInputEvent::MakeMouseUp(pos, pal::RawMouseButton::Left, combined, 101);
    Require(upEv.type == pal::RawEventType::MouseUp, "MakeMouseUp 4-arg");
    const auto wheelEv = pal::RawInputEvent::MakeMouseWheel(pos, 120, 0, combined, 102);
    Require(wheelEv.type == pal::RawEventType::MouseWheel, "MakeMouseWheel 5-arg");
    const auto imeCompLong = pal::RawInputEvent::MakeImeComposition(longText, 1, false, 103);
    Require(imeCompLong.ime.text[sizeof(imeCompLong.ime.text) - 1] == '\0', "MakeImeComposition truncation");

    compat::println("[PASS] TestRawInputEventCoverage");
}

/// <summary>
/// Tests PlatformWindowFactory validation and backend creation paths.
/// 測試 PlatformWindowFactory 參數驗證與各平台視窗建立路徑。
/// </summary>
static auto TestPlatformWindowFactoryCoverage() -> void {
    namespace pal = cppui::pal;

    pal::WindowDesc badW;
    badW.width = 0;
    badW.height = 100;
    pal::WindowDesc badH;
    badH.width = 100;
    badH.height = 0;
    pal::WindowDesc valid;
    valid.width = 160;
    valid.height = 120;
    valid.visible = false;

    const auto expectInvalidArg = [](const std::function<void()>& fn, const compat::string_view label) -> void {
        bool threw = false;
        try {
            fn();
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        Require(threw, label);
    };

    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::Create(badW); }, "Create width=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::Create(badH); }, "Create height=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateGeneric(badW); }, "CreateGeneric width=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateGeneric(badH); }, "CreateGeneric height=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateX11(badW); }, "CreateX11 width=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateX11(badH); }, "CreateX11 height=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateWayland(badW); }, "CreateWayland width=0");
    expectInvalidArg([&]() -> void { (void)pal::PlatformWindowFactory::CreateWayland(badH); }, "CreateWayland height=0");

#if !defined(CPPUI_HAS_X11) || !CPPUI_HAS_X11
    bool x11RuntimeThrew = false;
    try {
        (void)pal::PlatformWindowFactory::CreateX11(valid);
    } catch (const std::runtime_error&) {
        x11RuntimeThrew = true;
    }
    Require(x11RuntimeThrew, "CreateX11 unsupported runtime_error");
#endif

#if !defined(CPPUI_HAS_WAYLAND) || !CPPUI_HAS_WAYLAND
    bool wlRuntimeThrew = false;
    try {
        (void)pal::PlatformWindowFactory::CreateWayland(valid);
    } catch (const std::runtime_error&) {
        wlRuntimeThrew = true;
    }
    Require(wlRuntimeThrew, "CreateWayland unsupported runtime_error");
#endif

    const auto genWin = pal::PlatformWindowFactory::CreateGeneric(valid);
    Require(genWin != nullptr, "CreateGeneric valid");
    genWin->Close();

    compat::println("[PASS] TestPlatformWindowFactoryCoverage");
}

/// <summary>
/// Tests RunLoop.hpp lifecycle, paint hook wiring orders, redraw dispatch, idle wait, and shutdown branches.
/// 測試 RunLoop.hpp 生命週期、繪製掛鉤註冊順序、重繪派發、低延遲等待與關閉分支。
/// </summary>
static auto TestRunLoopCoverage() -> void {
    namespace pal = cppui::pal;

    // 1. Default state & RequestRedraw without window
    {
        pal::RunLoop loop;
        Require(!loop.IsRunning(), "RunLoop initially stopped");
        loop.RequestRedraw();

        std::uint32_t frames = 0;
        loop.SetRenderCallback([&loop, &frames]() -> void {
            ++frames;
            loop.Stop();
        });
        loop.Run();
        Require(frames == 1, "RunLoop headless single frame");
        Require(!loop.IsRunning(), "RunLoop stopped after Stop()");
    }

    // 2. AttachWindow BEFORE SetRenderCallback, full frame -> WaitEvents(16) -> paint hook -> Stop()
    {
        pal::WindowDesc desc;
        desc.title = "RunLoopWin1";
        desc.width = 200;
        desc.height = 150;
        auto win = std::make_shared<pal::PlatformWindowGeneric>(desc);

        pal::RunLoop loop;
        loop.AttachWindow(win);
        std::uint32_t frames = 0;
        loop.SetRenderCallback([&loop, &win, &frames]() -> void {
            ++frames;
            if (frames == 1) {
                win->RequestRedraw();
            } else {
                loop.Stop();
            }
        });
        loop.RequestRedraw();
        loop.Run();
        Require(frames >= 2, "RunLoop paint hook triggered second frame");
        win->Close();
    }

    // 3. SetRenderCallback BEFORE AttachWindow, then Run() with already-closed window
    {
        pal::WindowDesc desc;
        desc.title = "RunLoopWin2";
        desc.width = 200;
        desc.height = 150;
        auto win = std::make_shared<pal::PlatformWindowGeneric>(desc);
        win->Close();

        pal::RunLoop loop;
        loop.SetRenderCallback([]() -> void {});
        loop.AttachWindow(win);
        loop.Run();
        Require(!loop.IsRunning(), "RunLoop exits immediately on closed window");
    }

    // 4. Open window with EMPTY render callback; close from worker thread
    {
        pal::WindowDesc desc;
        desc.title = "RunLoopWin3";
        desc.width = 200;
        desc.height = 150;
        auto win = std::make_shared<pal::PlatformWindowGeneric>(desc);

        pal::RunLoop loop;
        loop.AttachWindow(win);
        loop.SetRenderCallback(std::function<void()>{});

        std::thread closer([win]() -> void {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            win->Close();
            win->WakeUp();
        });
        loop.Run();
        closer.join();
        Require(!loop.IsRunning(), "RunLoop exits when worker closes window");
    }

    // 5. Render callback requests another redraw while stopping (hits !m_needsRedraw false branch)
    {
        pal::WindowDesc desc;
        desc.title = "RunLoopWin4";
        desc.width = 160;
        desc.height = 120;
        auto win = std::make_shared<pal::PlatformWindowGeneric>(desc);

        pal::RunLoop loop;
        loop.AttachWindow(win);
        loop.SetRenderCallback([&loop]() -> void {
            loop.RequestRedraw();
            loop.Stop();
        });
        loop.RequestRedraw();
        loop.Run();

        // Clear render callback after paint hook was installed, then fire paint hook
        loop.SetRenderCallback(std::function<void()>{});
        win->RequestRedraw();
        win->PollEvents();
        win->Close();
    }

    compat::println("[PASS] TestRunLoopCoverage");
}

/// <summary>
/// Tests DirtyRectTracker overlay rendering, expiration, FPS counter, and merging branches.
/// 測試 DirtyRectTracker 覆蓋層繪製、過期清除、FPS 顯示與矩形合併邊界分支。
/// </summary>
static auto TestDirtyRectTrackerCoverage() -> void {
    namespace diag = cppui::diagnostics;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    auto& tracker = diag::DirtyRectTracker::Get();
    const diag::DiagnosticsOptions savedOpts = tracker.GetOptions();

    diag::DiagnosticsOptions opts;
    opts.enableDirtyRectOverlay = true;
    opts.showFpsCounter = true;
    opts.overlayDurationMs = 500;
    tracker.SetOptions(opts);
    tracker.ClearDirtyRects();
    tracker.Preallocate(16);

    // Empty rect ignored
    tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
    assert(tracker.GetDirtyRectCount() == 0);

    // Empty merge returns empty span
    [[maybe_unused]] const auto emptyMerged = tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));
    assert(emptyMerged.empty());

    // Record overlapping and vertically ordered rects to exercise sort + merge branches
    tracker.RecordDirtyRect(core::Rect(10.0f, 80.0f, 40.0f, 20.0f));
    tracker.RecordDirtyRect(core::Rect(10.0f, 20.0f, 40.0f, 20.0f));
    tracker.RecordDirtyRect(core::Rect(20.0f, 25.0f, 40.0f, 20.0f));
    tracker.RecordDirtyRect(core::Rect(1000.0f, 1000.0f, 50.0f, 50.0f));
    [[maybe_unused]] const auto merged = tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 800.0f, 600.0f));
    assert(!merged.empty());
    assert(!tracker.GetMergedDirtyRects().empty());

    // RenderOverlay early return on non-positive dimensions
    rendering::DisplayList dl;
    dl.BeginRecord();
    rendering::DrawingContext dc(dl);
    tracker.RenderOverlay(dc, 0.0f, 600.0f);
    tracker.RenderOverlay(dc, 800.0f, 0.0f);

    // RenderOverlay active dirty rects + FPS HUD
    tracker.UpdateFps(0.0f);
    tracker.UpdateFps(0.016f);
    tracker.RenderOverlay(dc, 800.0f, 600.0f);

    // Expired rects branch (durationMs = 0)
    opts.overlayDurationMs = 0;
    tracker.SetOptions(opts);
    tracker.RecordDirtyRect(core::Rect(5.0f, 5.0f, 30.0f, 30.0f));
    tracker.RenderOverlay(dc, 800.0f, 600.0f);
    dl.EndRecord();

    tracker.ClearDirtyRects();
    tracker.SetOptions(savedOpts);

    compat::println("[PASS] TestDirtyRectTrackerCoverage");
}

/// <summary>
/// Tests VisualTreeInspector picker hook, F12 toggle, BuildVisualTree, and all RenderOverlay branches.
/// 測試 VisualTreeInspector 吸管掛鉤、F12 切換、視覺樹建構與覆蓋層所有繪製分支。
/// </summary>
static auto TestVisualTreeInspectorCoverage() -> void {
    namespace diag = cppui::diagnostics;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    auto& tracker = diag::DirtyRectTracker::Get();
    const diag::DiagnosticsOptions savedOpts = tracker.GetOptions();
    auto& inspector = diag::VisualTreeInspector::Get();

    // Null root returns empty list
    assert(inspector.BuildVisualTree(nullptr).empty());

    auto root = std::make_shared<CoverageElement>();
    root->SetVisualBounds(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
    auto child = std::make_shared<CoverageElement>();
    child->SetVisualBounds(core::Rect(10.0f, 10.0f, 120.0f, 40.0f));
    child->Measure(core::Size(120.0f, 40.0f));
    child->Arrange(core::Rect(10.0f, 10.0f, 120.0f, 40.0f));
    root->AddVisualChild(child);

    auto zeroBoundsChild = std::make_shared<CoverageElement>();
    zeroBoundsChild->SetVisualBounds(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));

    // F12 disabled branch
    diag::DiagnosticsOptions opts = savedOpts;
    opts.enableVisualTreeInspector = false;
    tracker.SetOptions(opts);
    inspector.SetVisible(false);
    inspector.OnF12Pressed(*root);
    assert(!inspector.IsVisible());

    // F12 enabled branch
    opts.enableVisualTreeInspector = true;
    tracker.SetOptions(opts);
    inspector.OnF12Pressed(*root);
    assert(inspector.IsVisible());

    rendering::DisplayList dl;
    dl.BeginRecord();
    rendering::DrawingContext dc(dl);

    // Hidden + picker off early return
    inspector.SetVisible(false);
    assert(!inspector.IsPickerActive());
    inspector.RenderOverlay(dc, 800.0f, 600.0f);

    // Zero viewport early return
    inspector.SetVisible(true);
    inspector.RenderOverlay(dc, 0.0f, 600.0f);
    inspector.RenderOverlay(dc, 800.0f, -1.0f);

    // Visible ON, picker OFF, inspectedElement == nullptr
    inspector.InspectElement(nullptr);
    inspector.RenderOverlay(dc, 800.0f, 600.0f);

    // Picker ON, hoveredElement non-empty bounds, inspectedElement empty bounds
    inspector.EnablePickerMode(true);
    assert(inspector.IsPickerActive());
    inspector.OnMouseMove(child.get());
    inspector.InspectElement(zeroBoundsChild.get());
    inspector.RenderOverlay(dc, 800.0f, 600.0f);

    // Picker ON, hoveredElement empty bounds, inspectedElement non-empty bounds
    inspector.OnMouseMove(zeroBoundsChild.get());
    inspector.OnMouseDown(child.get());
    assert(!inspector.IsPickerActive());
    assert(inspector.GetInspectedElement() == child.get());
    inspector.RenderOverlay(dc, 800.0f, 600.0f);

    // Picker OFF + inspectedElement non-empty
    inspector.SetVisible(true);
    inspector.RenderOverlay(dc, 800.0f, 600.0f);
    dl.EndRecord();

    // Cleanup global state
    inspector.InspectElement(nullptr);
    inspector.SetHoveredElement(nullptr);
    inspector.SetVisible(false);
    tracker.SetOptions(savedOpts);

    compat::println("[PASS] TestVisualTreeInspectorCoverage");
}

/// <summary>
/// Tests InputManager raw event routing, UTF-8 text ranges, inspector hook, and popup light-dismiss.
/// 測試 InputManager 原始事件轉譯、UTF-8 多位元組區間、診斷掛鉤與浮層自動關閉。
/// </summary>
static auto TestInputManagerCoverage() -> void {
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace core = cppui::core;
    namespace diag = cppui::diagnostics;

    auto& im = input::InputManager::Get();
    auto& fm = input::FocusManager::Get();
    auto& tracker = diag::DirtyRectTracker::Get();
    auto& inspector = diag::VisualTreeInspector::Get();
    const diag::DiagnosticsOptions savedOpts = tracker.GetOptions();

    im.ResetState();
    fm.ClearFocus();

    auto root = std::make_shared<CoverageElement>();
    root->SetFocusable(true);
    root->SetWidth(400.0f);
    root->SetHeight(300.0f);
    root->Measure(core::Size(400.0f, 300.0f));
    root->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

    auto target = std::make_shared<CoverageElement>();
    target->SetFocusable(true);
    target->SetWidth(100.0f);
    target->SetHeight(60.0f);
    root->AddVisualChild(target);
    target->Measure(core::Size(100.0f, 60.0f));
    target->Arrange(core::Rect(10.0f, 10.0f, 100.0f, 60.0f));

    // ProcessRawEvent: MouseUp, MouseWheel, KeyUp, ImeEndComposition, TextInput (1/2/3/4-byte UTF-8)
    std::string collectedText;
    root->AddHandler(input::StandardEvents::TextInput, [&collectedText](input::RoutedEventArgs& e) -> void {
        if (const auto* const te = dynamic_cast<const input::TextInputEventArgs*>(&e)) {
            collectedText.append(te->GetText().data(), te->GetText().size());
        }
    });

    const core::Point inside(30.0f, 30.0f);
    const core::Point outside(999.0f, 999.0f);

    im.ProcessRawEvent(*root, pal::RawInputEvent::MakeMouseUp(inside, inside, pal::RawMouseButton::Left, pal::KeyModifiers::None, 1));
    im.ProcessRawEvent(*root, pal::RawInputEvent::MakeMouseWheel(outside, outside, 120, 0, pal::KeyModifiers::None, 2));
    im.ProcessRawEvent(*root, pal::RawInputEvent::MakeKeyUp(input::Key::A, 0, pal::KeyModifiers::None, 3));
    im.ProcessRawEvent(*root, pal::RawInputEvent::MakeImeEndComposition(4));

    // UTF-8 1-byte ('A'), 2-byte (U+00E9), 3-byte (U+4E2D), 4-byte (U+1F600)
    const std::array<std::uint32_t, 4> codepoints = {{ 0x41U, 0x00E9U, 0x4E2DU, 0x1F600U }};
    for (const std::uint32_t cp : codepoints) {
        pal::RawInputEvent te;
        te.type = pal::RawEventType::TextInput;
        te.text.codepoint = cp;
        im.ProcessRawEvent(*root, te);
    }
    assert(!collectedText.empty());

    // CapturePointer(nullptr), ReleasePointerCapture mismatch, NotifyElementDestroyed
    assert(!im.CapturePointer(nullptr));
    assert(im.CapturePointer(target.get()));
    im.NotifyElementDestroyed(target.get());
    assert(im.GetCapturedElement() == nullptr);

    // Inspector hook paths (mouse move, mouse down, F12)
    diag::DiagnosticsOptions opts = savedOpts;
    opts.enableVisualTreeInspector = true;
    tracker.SetOptions(opts);
    inspector.SetVisible(true);
    inspector.EnablePickerMode(true);
    im.SetInspectorHook(&inspector);

    im.ProcessMouseMove(*root, pal::RawInputEvent::MakeMouseMove(outside, outside, pal::KeyModifiers::None, 5).mouse, pal::KeyModifiers::None);
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(outside, outside, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 6).mouse, pal::KeyModifiers::None);
    assert(!inspector.IsPickerActive());

    const bool wasVisible = inspector.IsVisible();
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::F12, 0, pal::KeyModifiers::None, 7).key, pal::KeyModifiers::None);
    (void)wasVisible;
    assert(inspector.IsVisible() != wasVisible);

    // Tab navigation branch
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::Tab, 0, pal::KeyModifiers::None, 8).key, pal::KeyModifiers::None);
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::Tab, 0, pal::KeyModifiers::Shift, 9).key, pal::KeyModifiers::Shift);

    im.SetInspectorHook(nullptr);
    inspector.InspectElement(nullptr);
    inspector.SetHoveredElement(nullptr);
    inspector.SetVisible(false);
    tracker.SetOptions(savedOpts);

    // Popup light-dismiss paths
    im.RegisterOpenPopup(nullptr);
    im.UnregisterOpenPopup(nullptr);

    auto popup = std::make_shared<MockPopup>();
    popup->placementTarget = target.get();
    root->AddVisualChild(popup);
    popup->Measure(core::Size(100.0f, 60.0f));
    popup->Arrange(core::Rect(200.0f, 10.0f, 100.0f, 60.0f));

    im.RegisterOpenPopup(popup.get());
    // Re-registering updates token branch
    im.RegisterOpenPopup(popup.get(), popup->GetLifetimeToken());
    assert(!im.GetOpenPopups().empty());

    // Hit inside placement target (should NOT dismiss)
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(inside, inside, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 10).mouse, pal::KeyModifiers::None);
    assert(popup->dismissCount == 0);

    // Hit inside popup (should NOT dismiss)
    const core::Point popupPt(220.0f, 20.0f);
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(popupPt, popupPt, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 11).mouse, pal::KeyModifiers::None);
    assert(popup->dismissCount == 0);

    // Hit outside both (SHOULD dismiss)
    const core::Point farOut(380.0f, 280.0f);
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(farOut, farOut, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 12).mouse, pal::KeyModifiers::None);
    assert(popup->dismissCount == 1);

    // Unregister & ResetState
    im.NotifyElementDestroyed(popup.get());
    im.UnregisterOpenPopup(popup.get());
    im.ResetState();
    fm.ClearFocus();

    // Dead popup pruning branch
    {
        auto tempPopup = std::make_shared<MockPopup>();
        im.RegisterOpenPopup(tempPopup.get(), tempPopup->GetLifetimeToken());
    }
    assert(im.GetOpenPopups().empty());

    // IME composition with empty focus fallback
    im.ProcessImeComposition(*root, pal::RawInputEvent::MakeImeComposition("abc", 1, false, 13).ime);
    im.ProcessImeComposition(*root, pal::RawInputEvent::MakeImeComposition("", 0, false, 14).ime);

    // Additional InputManager edge branches:
    // 1. ReleasePointerCapture mismatch & nullptr
    Require(im.CapturePointer(target.get()), "CapturePointer(target)");
    im.ReleasePointerCapture(root.get());
    Require(im.GetCapturedElement() == target.get(), "Release mismatch retains capture");
    im.ProcessMouseMove(*root, pal::RawInputEvent::MakeMouseMove(outside, outside, pal::KeyModifiers::None, 15).mouse, pal::KeyModifiers::None);
    im.ProcessMouseUp(*root, pal::RawInputEvent::MakeMouseUp(outside, outside, pal::RawMouseButton::Left, pal::KeyModifiers::None, 16).mouse, pal::KeyModifiers::None);
    im.ProcessMouseWheel(*root, pal::RawInputEvent::MakeMouseWheel(outside, outside, 60, 0, pal::KeyModifiers::None, 17).mouse, pal::KeyModifiers::None);
    im.ReleasePointerCapture(nullptr);
    Require(im.GetCapturedElement() == nullptr, "Release(nullptr) clears capture");

    // 2. Escape with no popups, then dead popup above alive popup (recursive dismissTopAlivePopup)
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::Escape, 0, pal::KeyModifiers::None, 18).key, pal::KeyModifiers::None);
    auto staysOpenPopup = std::make_shared<MockPopup>();
    staysOpenPopup->lightDismissEnabled = false;
    im.RegisterOpenPopup(staysOpenPopup.get(), staysOpenPopup->GetLifetimeToken());
    {
        auto deadTop = std::make_shared<MockPopup>();
        im.RegisterOpenPopup(deadTop.get(), deadTop->GetLifetimeToken());
    }
    // Outside mouse down skips StaysOpen popup
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(farOut, farOut, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 19).mouse, pal::KeyModifiers::None);
    Require(staysOpenPopup->dismissCount == 0, "StaysOpen popup not dismissed on mouse down");
    // Escape prunes dead popup and dismisses alive popup underneath
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::Escape, 0, pal::KeyModifiers::None, 20).key, pal::KeyModifiers::None);
    Require(staysOpenPopup->dismissCount == 1, "Escape dismisses alive popup");

    // 3. ProcessKeyDown with legacy F12 (0x77) and inspector hook
    im.SetInspectorHook(&inspector);
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(static_cast<input::Key>(0x77U), 0, pal::KeyModifiers::None, 21).key, pal::KeyModifiers::None);
    // ProcessMouseDown with picker active and hitUI == nullptr (outside root)
    inspector.EnablePickerMode(true);
    im.ProcessMouseDown(*root, pal::RawInputEvent::MakeMouseDown(outside, outside, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 22).mouse, pal::KeyModifiers::None);
    im.SetInspectorHook(nullptr);
    inspector.InspectElement(nullptr);
    inspector.SetHoveredElement(nullptr);
    inspector.SetVisible(false);

    // 4. TextInput control char filter & > 0x10FFFF codepoint & focused element
    fm.SetFocus(target.get());
    im.ProcessTextInput(*root, pal::RawTextInputData(0x08U));
    im.ProcessTextInput(*root, pal::RawTextInputData(0x110000U));
    im.ProcessTextInput(*root, pal::RawTextInputData(0x42U));
    im.ProcessImeComposition(*root, pal::RawInputEvent::MakeImeComposition("def", 1, true, 23).ime);
    im.ProcessKeyDown(*root, pal::RawInputEvent::MakeKeyDown(input::Key::Escape, 0, pal::KeyModifiers::None, 24).key, pal::KeyModifiers::None);

    // 5. Tab when no element is focusable
    auto unfocusableRoot = std::make_shared<CoverageElement>();
    unfocusableRoot->SetFocusable(false);
    fm.ClearFocus();
    im.ProcessKeyDown(*unfocusableRoot, pal::RawInputEvent::MakeKeyDown(input::Key::Tab, 0, pal::KeyModifiers::None, 25).key, pal::KeyModifiers::None);
    im.ResetState();
    fm.ClearFocus();

    compat::println("[PASS] TestInputManagerCoverage");
}

/// <summary>
/// Tests FocusManager and EventRoute edge cases.
/// 測試 FocusManager 與 EventRoute 的空指標與空分支邊界條件。
/// </summary>
static auto TestFocusAndEventRouteCoverage() -> void {
    namespace input = cppui::input;

    auto& fm = input::FocusManager::Get();
    fm.ClearFocus();
    assert(fm.SetFocus(nullptr));
    assert(!fm.MoveFocus(nullptr, true));

    auto hidden = std::make_shared<CoverageElement>();
    hidden->SetFocusable(true);
    hidden->SetVisibility(cppui::layout::Visibility::Collapsed);
    assert(!fm.SetFocus(hidden.get()));
    assert(!fm.MoveFocus(hidden.get(), true));

    // EventRoute empty branch
    input::EventRoute emptyRoute(nullptr);
    input::RoutedEventArgs args(input::StandardEvents::PointerPressed, nullptr);
    emptyRoute.DispatchBubble(input::StandardEvents::PointerPressed, args);
    emptyRoute.DispatchTunnel(input::StandardEvents::PreviewPointerPressed, args);

    // Non-empty Tunnel dispatch
    auto root = std::make_shared<CoverageElement>();
    auto child = std::make_shared<CoverageElement>();
    root->AddVisualChild(child);
    [[maybe_unused]] std::uint32_t tunnelHits = 0;
    root->AddHandler(input::StandardEvents::PreviewKeyUp, [&tunnelHits](input::RoutedEventArgs&) -> void {
        ++tunnelHits;
    });
    input::KeyEventArgs keyArgs(
        input::StandardEvents::PreviewKeyUp,
        child.get(),
        static_cast<std::uint32_t>(input::Key::Enter),
        0,
        false,
        cppui::pal::KeyModifiers::None
    );
    child->RaiseEvent(keyArgs);
    assert(tunnelHits == 1);

    compat::println("[PASS] TestFocusAndEventRouteCoverage");
}

/// <summary>
/// Tests PlatformWindowGeneric lifecycle, DPI, resize, move semantics, framebuffer, and WaitEvents.
/// 測試 PlatformWindowGeneric 生命週期、DPI、移動語意、幀緩衝區與 WaitEvents 等待/喚醒分支。
/// </summary>
static auto TestPlatformWindowGenericCoverage() -> void {
    namespace pal = cppui::pal;

    pal::WindowDesc desc;
    desc.title = "GenCov";
    desc.width = 320;
    desc.height = 240;

    pal::PlatformWindowGeneric win1(desc);
    pal::PlatformWindowGeneric win2(std::move(win1));
    pal::PlatformWindowGeneric win3(desc);
    win3 = std::move(win2);

    win3.SetTitle("Generic Updated");
    assert(win3.GetTitle() == "Generic Updated");

    std::uint8_t dummyHandle = 0;
    win3.SetNativeHandle(&dummyHandle);
    assert(win3.GetNativeHandle() == &dummyHandle);

    win3.Show();
    assert(win3.HasPendingRedraw());
    win3.ClearRedrawRequest();
    assert(!win3.HasPendingRedraw());

    // DPI scale guards and change notification
    [[maybe_unused]] std::uint32_t dpiEvents = 0;
    win3.SetEventCallback([&dpiEvents](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::DpiChanged) {
            ++dpiEvents;
        }
    });
    win3.SetDpiScale(0.0f);
    win3.SetDpiScale(1.0f);
    win3.SetDpiScale(1.5f);
    win3.PollEvents();
    assert(dpiEvents == 1);
    assert(win3.GetFramebufferSize().width == 480.0f);

    // Invalid size & empty framebuffer guards
    win3.SetSize(0, 0);
    win3.PresentFramebuffer(compat::span<const std::uint32_t>(), 0, 0);
    const std::vector<std::uint32_t> tinyPixels(4, 0xFF00FF00U);
    win3.PresentFramebuffer(compat::span<const std::uint32_t>(tinyPixels.data(), tinyPixels.size()), 2, 2);

    // WaitEvents: timeout=0, timeout>0 with redraw pending, timeout<0 woken from worker thread
    win3.RequestRedraw();
    assert(win3.WaitEvents(0));
    win3.ClearRedrawRequest();
    assert(win3.WaitEvents(5));

    std::thread waker([&win3]() -> void {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        win3.WakeUp();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        win3.RequestRedraw();
    });
    assert(win3.WaitEvents(-1));
    waker.join();

    // Paint callback
    [[maybe_unused]] std::uint32_t paints = 0;
    win3.SetPaintCallback([&paints]() -> void { ++paints; });
    win3.RequestRedraw();
    win3.PollEvents();
    assert(paints == 1);

    win3.Hide();
    win3.Close();
    assert(win3.IsClosed());
    assert(!win3.WaitEvents(5));
    win3.InjectEvent(pal::RawInputEvent::MakeClose(99));

    // Additional PlatformWindowGeneric edge branches
    {
        // Zero-dimension constructor fallback (800x600)
        pal::WindowDesc zeroDesc;
        zeroDesc.title = "ZeroGen";
        zeroDesc.width = 0;
        zeroDesc.height = 0;
        pal::PlatformWindowGeneric zeroWin(zeroDesc);
        Require(zeroWin.GetSize().width == 800.0f && zeroWin.GetSize().height == 600.0f, "Zero desc fallback");

        // Same-size SetSize early return & SetSize(0,0) clamp to 1x1 with callback
        zeroWin.SetSize(800, 600);
        std::uint32_t resizeCount = 0;
        zeroWin.SetEventCallback([&resizeCount, &zeroWin](const pal::RawInputEvent& ev) -> void {
            ++resizeCount;
            if (ev.type == pal::RawEventType::WindowClose) {
                return;
            }
            if (ev.type == pal::RawEventType::KeyDown) {
                zeroWin.Close();
            }
        });
        zeroWin.SetSize(0, 0);
        Require(zeroWin.GetSize().width == 1.0f && zeroWin.GetSize().height == 1.0f, "SetSize(0,0) clamp");
        Require(resizeCount == 1, "SetSize fires callback");

        // PresentFramebuffer invalid width/height/empty guards & valid copy
        zeroWin.PresentFramebuffer(compat::span<const std::uint32_t>(), 2, 2);
        const std::vector<std::uint32_t> px(4, 0xFF112233U);
        const compat::span<const std::uint32_t> pxSpan(px.data(), px.size());
        zeroWin.PresentFramebuffer(pxSpan, 0, 2);
        zeroWin.PresentFramebuffer(pxSpan, 2, 0);
        zeroWin.PresentFramebuffer(pxSpan, 2, 2);

        // WaitEvents(0) with empty queue & PollEvents closing mid-batch
        Require(zeroWin.WaitEvents(0), "WaitEvents(0) empty queue");
        zeroWin.InjectEvent(pal::RawInputEvent::MakeKeyDown(cppui::input::Key::A, 0, pal::KeyModifiers::None, 1));
        zeroWin.InjectEvent(pal::RawInputEvent::MakeKeyDown(cppui::input::Key::B, 0, pal::KeyModifiers::None, 2));
        zeroWin.PollEvents();
        Require(zeroWin.IsClosed(), "Closed mid-batch");
        // Idempotent Close() and PollEvents() on closed window
        zeroWin.Close();
        zeroWin.PollEvents();

        // WaitEvents(-1) woken by InjectEvent, and Close() without callback
        pal::WindowDesc noCbDesc;
        noCbDesc.width = 100;
        noCbDesc.height = 100;
        pal::PlatformWindowGeneric noCbWin(noCbDesc);
        std::thread injector([&noCbWin]() -> void {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            noCbWin.InjectEvent(pal::RawInputEvent::MakeKeyUp(cppui::input::Key::A, 0, pal::KeyModifiers::None, 3));
        });
        Require(noCbWin.WaitEvents(-1), "WaitEvents(-1) woken by InjectEvent");
        injector.join();
        noCbWin.InjectEvent(pal::RawInputEvent::MakeKeyUp(cppui::input::Key::B, 0, pal::KeyModifiers::None, 4));
        noCbWin.PollEvents(); // No event callback branch
        noCbWin.Close();      // Close without callback branch
    }

    // Remaining PlatformWindowGeneric & IPlatformWindow raw-pointer overload branches
    {
        pal::WindowDesc edgeDesc;
        edgeDesc.width = 120;
        edgeDesc.height = 100;
        pal::PlatformWindowGeneric edgeWin(edgeDesc);

        // Same width, different height (hits height comparison false branch in SetSize)
        edgeWin.SetSize(120, 140);
        // SetSize & SetDpiScale without event callback
        edgeWin.SetDpiScale(1.25f);
        Require(edgeWin.GetDpiScale() == 1.25f, "SetDpiScale without callback");

        // IPlatformWindow raw-pointer PresentFramebuffer overload guards
        pal::IPlatformWindow& iface = edgeWin;
        const std::vector<std::uint32_t> rawPx(4, 0xFF445566U);
        iface.PresentFramebuffer(nullptr, 2, 2);
        iface.PresentFramebuffer(rawPx.data(), 0, 2);
        iface.PresentFramebuffer(rawPx.data(), 2, 0);
        iface.PresentFramebuffer(rawPx.data(), 2, 2);

        // WaitEvents(0) with non-empty eventQueue
        edgeWin.ClearRedrawRequest();
        edgeWin.InjectEvent(pal::RawInputEvent::MakeKeyDown(cppui::input::Key::C, 0, pal::KeyModifiers::None, 10));
        Require(edgeWin.WaitEvents(0), "WaitEvents(0) non-empty queue");

        // WaitEvents(timeoutMs > 0) woken by InjectEvent
        std::thread injectWake([&edgeWin]() -> void {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            edgeWin.InjectEvent(pal::RawInputEvent::MakeKeyUp(cppui::input::Key::C, 0, pal::KeyModifiers::None, 11));
        });
        Require(edgeWin.WaitEvents(500), "WaitEvents(500) woken by InjectEvent");
        injectWake.join();

        // WaitEvents(timeoutMs > 0) woken by RequestRedraw
        edgeWin.ClearRedrawRequest();
        std::thread redrawWake([&edgeWin]() -> void {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            edgeWin.RequestRedraw();
        });
        Require(edgeWin.WaitEvents(500), "WaitEvents(500) woken by RequestRedraw");
        redrawWake.join();

        // PollEvents where eventCallback closes window while pendingRedraw & paintCallback are set
        edgeWin.SetPaintCallback([]() -> void {});
        edgeWin.SetEventCallback([&edgeWin](const pal::RawInputEvent&) -> void {
            edgeWin.Close();
        });
        edgeWin.RequestRedraw();
        edgeWin.InjectEvent(pal::RawInputEvent::MakeKeyDown(cppui::input::Key::D, 0, pal::KeyModifiers::None, 12));
        edgeWin.PollEvents();
        Require(edgeWin.IsClosed(), "PollEvents closed before paintCallback");

        // WaitEvents(-1) woken by Close()
        pal::PlatformWindowGeneric closeWaitWin(edgeDesc);
        std::thread closeWake([&closeWaitWin]() -> void {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            closeWaitWin.Close();
            closeWaitWin.WakeUp();
        });
        (void)closeWaitWin.WaitEvents(-1);
        closeWake.join();
        Require(closeWaitWin.IsClosed(), "WaitEvents(-1) woken by Close");
    }

    compat::println("[PASS] TestPlatformWindowGenericCoverage");
}

#if defined(_WIN32)
/// <summary>
/// Tests PlatformWindowWin32 non-blocking window messages, APIs, DPI, IME, and post-close guards.
/// 測試 PlatformWindowWin32 非阻塞視窗訊息、公開 API、DPI/IME 設定與關閉後防護分支。
/// </summary>
static auto TestPlatformWindowWin32Coverage() -> void {
    namespace pal = cppui::pal;
    namespace core = cppui::core;

    // 1. Frameless / non-resizable hidden window creation
    pal::WindowDesc desc;
    desc.title = "Win32Cov";
    desc.width = 320;
    desc.height = 240;
    desc.resizable = false;
    desc.decorated = false;
    desc.visible = false;

    pal::win32::PlatformWindowWin32 win(desc);
    const HWND hwnd = win.GetHwnd();
    assert(hwnd != nullptr);

    std::uint32_t eventCount = 0;
    std::uint32_t paintCount = 0;
    win.SetEventCallback([&eventCount](const pal::RawInputEvent&) -> void {
        ++eventCount;
    });
    win.SetPaintCallback([&paintCount]() -> void {
        ++paintCount;
    });

    win.Show();
    win.SetTitle("Win32 標題測試");
    win.SetTitle("");
    win.SetSize(360, 260);
    win.SetImeCompositionWindow(core::Rect(10.0f, 20.0f, 2.0f, 18.0f));

    // PresentFramebuffer valid and invalid inputs
    win.PresentFramebuffer(compat::span<const std::uint32_t>(), 0, 0);
    const std::vector<std::uint32_t> smallBuf(4, 0xFF336699U);
    win.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 100, 100);
    win.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 2, 2);

    // Non-blocking message coverage via SendMessageW
    ::SendMessageW(hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(8, 8));
    ::SendMessageW(hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(10, 10));
    ::SendMessageW(hwnd, WM_MOUSELEAVE, 0, 0);
    ::SendMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
    ::SendMessageW(hwnd, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(12, 12));
    ::SendMessageW(hwnd, WM_MBUTTONDOWN, MK_MBUTTON, MAKELPARAM(14, 14));
    ::SendMessageW(hwnd, WM_LBUTTONUP, 0, MAKELPARAM(10, 10));
    ::SendMessageW(hwnd, WM_RBUTTONUP, 0, MAKELPARAM(12, 12));
    ::SendMessageW(hwnd, WM_MBUTTONUP, 0, MAKELPARAM(14, 14));
    ::SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), MAKELPARAM(20, 20));
    ::SendMessageW(hwnd, WM_KEYDOWN, 'A', (static_cast<LPARAM>(1) << 30));
    ::SendMessageW(hwnd, WM_SYSKEYDOWN, VK_F10, 0);
    ::SendMessageW(hwnd, WM_KEYUP, 'A', 0);
    ::SendMessageW(hwnd, WM_SYSKEYUP, VK_F10, 0);
    ::SendMessageW(hwnd, WM_CHAR, 'A', 0);
    ::SendMessageW(hwnd, WM_IME_STARTCOMPOSITION, 0, 0);
    ::SendMessageW(hwnd, WM_IME_COMPOSITION, 0, GCS_RESULTSTR | GCS_COMPSTR | GCS_CURSORPOS);
    ::SendMessageW(hwnd, WM_IME_ENDCOMPOSITION, 0, 0);
    ::SendMessageW(hwnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(0, 0));

    RECT dpiRect = { 0, 0, 400, 300 };
    ::SendMessageW(hwnd, WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&dpiRect));
    ::SendMessageW(hwnd, WM_SETFOCUS, 0, 0);
    ::SendMessageW(hwnd, WM_KILLFOCUS, 0, 0);

    // PresentFramebuffer width=0 / height=0 guards
    win.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 0, 2);
    win.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 2, 0);

    // Paint without callback
    win.SetPaintCallback(nullptr);
    win.RequestRedraw();
    ::UpdateWindow(hwnd);
    win.SetPaintCallback([&paintCount]() -> void {
        ++paintCount;
    });

    win.RequestRedraw();
    ::UpdateWindow(hwnd);
    win.WakeUp();
    (void)win.WaitEvents(10);
    (void)win.WaitEvents(0);
    win.PollEvents();

    assert(eventCount > 0);
    (void)paintCount;

    // WM_CLOSE with callback registered (dispatches event without closing)
    ::SendMessageW(hwnd, WM_CLOSE, 0, 0);

    // WM_CLOSE without callback registered (calls Close())
    win.SetEventCallback(nullptr);
    win.Hide();
    ::SendMessageW(hwnd, WM_CLOSE, 0, 0);
    assert(win.IsClosed());
    // Double close exercises else branch (m_hwnd == nullptr)
    win.Close();

    // Post-close guard branches
    win.Show();
    win.Hide();
    win.SetSize(100, 100);
    win.SetTitle("Closed");
    win.WakeUp();
    win.PollEvents();
    win.RequestRedraw();
    assert(!win.WaitEvents(0));
    win.SetImeCompositionWindow(core::Rect(0.0f, 0.0f, 1.0f, 10.0f));
    win.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 2, 2);

    // Visible-on-create constructor branch
    {
        pal::WindowDesc visDesc;
        visDesc.title = "Win32VisCov";
        visDesc.width = 160;
        visDesc.height = 120;
        visDesc.visible = true;
        visDesc.centerScreen = false;
        pal::win32::PlatformWindowWin32 visWin(visDesc);
        Require(!visWin.IsClosed(), "Visible Win32 window created");

        const HWND visHwnd = visWin.GetHwnd();
        std::uint32_t visPaints = 0U;
        visWin.SetPaintCallback([&visPaints]() -> void { ++visPaints; });

        // QueryCurrentModifiers branches (Ctrl, Shift, Alt, Win)
        {
            const KeyboardStateModifierGuard modGuard;
            ::SendMessageW(visHwnd, WM_MOUSEMOVE, 0, MAKELPARAM(4, 4));
        }

        // WaitEvents with INFINITE timeout woken by WakeUp
        visWin.WakeUp();
        (void)visWin.WaitEvents(-1);

        // WM_IME_COMPOSITION flag combinations (0 and GCS_COMPSTR without GCS_CURSORPOS)
        ::SendMessageW(visHwnd, WM_IME_COMPOSITION, 0, 0);
        ::SendMessageW(visHwnd, WM_IME_COMPOSITION, 0, GCS_COMPSTR);

        // Optional live IME composition attempt (no assertions depend on IME availability)
        const HIMC hIMC = ::ImmGetContext(visHwnd);
        if (hIMC != nullptr) {
            const wchar_t compSample[] = L"A";
            (void)::ImmSetCompositionStringW(
                hIMC,
                SCS_SETSTR,
                const_cast<wchar_t*>(compSample),
                static_cast<DWORD>(sizeof(wchar_t)),
                nullptr,
                0
            );
            ::SendMessageW(visHwnd, WM_IME_COMPOSITION, 0, GCS_COMPSTR | GCS_CURSORPOS | GCS_RESULTSTR);
            (void)::ImmNotifyIME(hIMC, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ::ImmReleaseContext(visHwnd, hIMC);
        }

        // WM_SIZE / WM_PAINT with zero height and zero width while paintCallback is set
        ::SendMessageW(visHwnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(200, 0));
        visWin.RequestRedraw();
        ::UpdateWindow(visHwnd);
        ::SendMessageW(visHwnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(0, 200));
        visWin.RequestRedraw();
        ::UpdateWindow(visHwnd);

        // WM_DPICHANGED without paint callback
        visWin.SetPaintCallback(nullptr);
        RECT noPaintDpiRect = { 0, 0, 240, 180 };
        ::SendMessageW(visHwnd, WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&noPaintDpiRect));

        visWin.Close();
    }

    // Frameless window WM_DPICHANGED zero-width / zero-height with paintCallback set
    {
        pal::WindowDesc flatDesc;
        flatDesc.title = "Win32FlatDpi";
        flatDesc.width = 120;
        flatDesc.height = 80;
        flatDesc.resizable = false;
        flatDesc.decorated = false;
        flatDesc.visible = false;
        pal::win32::PlatformWindowWin32 flatWin(flatDesc);
        const HWND flatHwnd = flatWin.GetHwnd();
        flatWin.SetPaintCallback([]() -> void {});

        RECT zeroW = { 0, 0, 0, 80 };
        ::SendMessageW(flatHwnd, WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&zeroW));
        RECT zeroH = { 0, 0, 80, 0 };
        ::SendMessageW(flatHwnd, WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&zeroH));

        // Optional IME CPS_COMPLETE attempt for GCS_RESULTSTR path
        const HIMC hIMC = ::ImmGetContext(flatHwnd);
        if (hIMC != nullptr) {
            (void)::ImmNotifyIME(hIMC, NI_COMPOSITIONSTR, CPS_COMPLETE, 0);
            ::SendMessageW(flatHwnd, WM_IME_COMPOSITION, 0, GCS_RESULTSTR);
            ::ImmReleaseContext(flatHwnd, hIMC);
        }
        flatWin.Close();
    }

    // Post-WM_DESTROY guard branches: WM_DESTROY sets m_isClosed = true while m_hwnd remains non-null,
    // exercising the second half of every (m_hwnd && !m_isClosed) / (!m_hwnd || m_isClosed) guard.
    {
        pal::WindowDesc destroyedDesc;
        destroyedDesc.title = "Win32PostDestroyCov";
        destroyedDesc.width = 160;
        destroyedDesc.height = 120;
        destroyedDesc.visible = false;
        destroyedDesc.centerScreen = false;
        pal::win32::PlatformWindowWin32 destroyedWin(destroyedDesc);
        const HWND destroyedHwnd = destroyedWin.GetHwnd();
        Require(destroyedHwnd != nullptr, "Post-destroy test HWND created");

        // Trigger WM_DESTROY directly so HandleMessage sets m_isClosed = true without clearing m_hwnd
        ::SendMessageW(destroyedHwnd, WM_DESTROY, 0, 0);
        Require(destroyedWin.IsClosed(), "Window marked closed after WM_DESTROY");
        Require(destroyedWin.GetHwnd() != nullptr, "HWND remains non-null before Close()");

        destroyedWin.Show();
        destroyedWin.Hide();
        destroyedWin.SetTitle("IgnoredAfterDestroy");
        destroyedWin.SetSize(200, 150);
        destroyedWin.PollEvents();
        Require(!destroyedWin.WaitEvents(0), "WaitEvents returns false when m_isClosed is true");
        destroyedWin.RequestRedraw();
        destroyedWin.WakeUp();
        destroyedWin.SetImeCompositionWindow(core::Rect(0.0f, 0.0f, 1.0f, 10.0f));
        destroyedWin.PresentFramebuffer(compat::span<const std::uint32_t>(smallBuf.data(), smallBuf.size()), 2, 2);

        // Clean up the native window and DC properly
        destroyedWin.Close();
        Require(destroyedWin.GetHwnd() == nullptr, "HWND cleared after Close()");
    }

    // Regression: PresentFramebuffer rejects undersized buffers and overflow dimensions safely
    {
        pal::WindowDesc fbDesc;
        fbDesc.title = "Win32FbBoundsCov";
        fbDesc.width = 160;
        fbDesc.height = 120;
        fbDesc.visible = false;
        fbDesc.centerScreen = false;
        pal::win32::PlatformWindowWin32 fbWin(fbDesc);
        const compat::span<const std::uint32_t> tinySpan(smallBuf.data(), smallBuf.size());
        fbWin.PresentFramebuffer(tinySpan, 100U, 100U);
        fbWin.PresentFramebuffer(tinySpan, 0x10000000U, 0x10000000U);
        const HWND fbHwnd = fbWin.GetHwnd();
        Require(fbHwnd != nullptr, "Fb bounds test HWND created");
        fbWin.Close();
        Require(fbWin.GetHwnd() == nullptr, "HWND cleared after Close()");
    }

    // Regression: WM_NCDESTROY clears GWLP_USERDATA, m_hwnd, and marks window closed
    {
        pal::WindowDesc ncDesc;
        ncDesc.title = "Win32NcDestroyCov";
        ncDesc.width = 160;
        ncDesc.height = 120;
        ncDesc.visible = false;
        ncDesc.centerScreen = false;
        pal::win32::PlatformWindowWin32 ncWin(ncDesc);
        const HWND ncHwnd = ncWin.GetHwnd();
        const HDC ncHdc = ncWin.GetHdc();
        Require(ncHwnd != nullptr, "NC destroy test HWND created");
        ::SendMessageW(ncHwnd, WM_NCDESTROY, 0, 0);
        Require(::GetWindowLongPtrW(ncHwnd, GWLP_USERDATA) == 0, "GWLP_USERDATA cleared on WM_NCDESTROY");
        Require(ncWin.IsClosed(), "Window marked closed on WM_NCDESTROY");
        Require(ncWin.GetHwnd() == nullptr, "HWND cleared on WM_NCDESTROY");
        if (ncHdc != nullptr) {
            ::ReleaseDC(ncHwnd, ncHdc);
        }
        ::DestroyWindow(ncHwnd);
    }

    // Regression: destroying an unclosed focused Form disconnects callbacks before DestroyWindow
    {
        cppui::app::Form unclosedFocusedForm;
        unclosedFocusedForm.SetFormSize(160, 120);
        unclosedFocusedForm.Show();
        if (const auto focusWin = unclosedFocusedForm.GetPlatformWindow()) {
            if (const auto focusHwnd = static_cast<HWND>(focusWin->GetNativeHandle())) {
                ::SetFocus(focusHwnd);
            }
        }
    }

    compat::println("[PASS] TestPlatformWindowWin32Coverage");
}
#endif

/// <summary>
/// Tests ClipboardGeneric, Clipboard facade, and ClipboardWin32 (preserving prior clipboard text).
/// 測試通用剪貼簿、門面類別與 Win32 剪貼簿基本非阻塞介面（保留原有內容）。
/// </summary>
static auto TestClipboardCoverage() -> void {
    namespace pal = cppui::pal;

    // ClipboardGeneric
    pal::ClipboardGeneric gen;
    assert(!gen.ContainsText());
    gen.SetText("Generic UTF-8 測試");
    assert(gen.ContainsText());
    assert(gen.GetText() == "Generic UTF-8 測試");
    gen.Clear();
    assert(!gen.ContainsText());

    // Clipboard facade GetCurrent
    pal::Clipboard::SetCustomClipboard(std::make_shared<pal::ClipboardGeneric>());
    assert(pal::Clipboard::GetCurrent() != nullptr);
    pal::Clipboard::SetCustomClipboard(nullptr);

#if defined(_WIN32)
    // Preserve and restore real clipboard text if accessible
    pal::ClipboardWin32 winCb;
    const bool hadText = winCb.ContainsText();
    const std::string savedText = hadText ? winCb.GetText() : std::string();

    winCb.Clear();
    // ContainsText on empty clipboard hits !m_fallbackText.empty() branch
    Require(!winCb.ContainsText(), "ClipboardWin32 empty ContainsText");
    // GetText on empty clipboard hits !hData branch
    (void)winCb.GetText();
    // Put an empty UTF-16 string into the clipboard to exercise wlen == 0 branch
    {
        const ClipboardLockGuard emptyLock;
        if (emptyLock.IsLocked()) {
            ::EmptyClipboard();
            const HGLOBAL hEmpty = ::GlobalAlloc(GMEM_MOVEABLE, sizeof(wchar_t));
            if (hEmpty != nullptr) {
                auto* const ptr = static_cast<wchar_t*>(::GlobalLock(hEmpty));
                if (ptr != nullptr) {
                    ptr[0] = L'\0';
                    ::GlobalUnlock(hEmpty);
                    if (::SetClipboardData(CF_UNICODETEXT, hEmpty) == nullptr) {
                        ::GlobalFree(hEmpty);
                    }
                } else {
                    ::GlobalFree(hEmpty);
                }
            }
        }
    }
    (void)winCb.GetText();
    winCb.SetText("");
    winCb.SetText("CPPUI_Coverage_Clip");
    (void)winCb.GetText();

    // Temporarily hold clipboard open from another thread with a real HWND to hit retry loop & fallback branches
    {
        const ClipboardHwndLockGuard lockGuard;
        if (lockGuard.IsLocked()) {
            pal::ClipboardWin32 blockedCb;
            blockedCb.SetText("fallback_only");
            Require(blockedCb.GetText() == "fallback_only", "ClipboardWin32 fallback GetText");
            blockedCb.Clear();
            Require(blockedCb.GetText().empty(), "ClipboardWin32 fallback Clear");
        }
    }

    if (hadText) {
        winCb.SetText(savedText);
    } else {
        winCb.Clear();
    }
#endif

    compat::println("[PASS] TestClipboardCoverage");
}

/// <summary>
/// Tests DialogUtilities edge cases, MessageBoxForm variants, and non-blocking FileDialogForm flows.
/// 測試 DialogUtilities 邊界條件、MessageBoxForm 所有變體與非阻塞 FileDialogForm 互動流程。
/// </summary>
static auto TestDialogsCoverage() -> void {
    namespace dialogs = cppui::dialogs;
    namespace theme = cppui::theme;
    namespace fs = compat::filesystem;

    // DialogUtilities edge cases
    assert(dialogs::DialogUtilities::MatchesPattern("abc", "") == false);
    assert(dialogs::DialogUtilities::MatchesPattern("", "") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("report_final", "report*") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("report", "report***") == true);
    assert(dialogs::DialogUtilities::EnsureExtension("", "txt").empty());
    assert(dialogs::DialogUtilities::EnsureExtension("abc", "") == "abc");

    // MessageBoxForm icons, buttons, theme application, and button click lambda
    const std::array<dialogs::MessageBoxIcon, 5> icons = {{
        dialogs::MessageBoxIcon::None,
        dialogs::MessageBoxIcon::Information,
        dialogs::MessageBoxIcon::Warning,
        dialogs::MessageBoxIcon::Error,
        dialogs::MessageBoxIcon::Question
    }};
    const std::array<dialogs::MessageBoxButtons, 6> btnSets = {{
        dialogs::MessageBoxButtons::OK,
        dialogs::MessageBoxButtons::OKCancel,
        dialogs::MessageBoxButtons::YesNo,
        dialogs::MessageBoxButtons::YesNoCancel,
        dialogs::MessageBoxButtons::RetryCancel,
        dialogs::MessageBoxButtons::AbortRetryIgnore
    }};
    for (std::size_t i = 0; i < btnSets.size(); ++i) {
        auto mb = std::make_shared<dialogs::MessageBoxForm>(
            "Coverage message",
            i == 0 ? "" : "Caption",
            btnSets[i],
            icons[i % icons.size()],
            dialogs::MessageBoxDefaultButton::Button2
        );
        static_cast<cppui::app::Form*>(mb.get())->OnLoad();
        std::vector<cppui::controls::Button*> btns;
        CollectButtons(mb.get(), btns);
        assert(!btns.empty());
        // Clicking internal button sets DialogResult and calls Close() without blocking
        btns.front()->PerformClick();
        assert(mb->IsDisposed());
    }

    // Prepare temporary directory for FileDialogForm non-blocking tests
    std::error_code ec;
    const fs::path tempRoot = fs::temp_directory_path(ec) / "cppui_cov_filedlg_tmp";
    fs::remove_all(tempRoot, ec);
    fs::create_directories(tempRoot / "sub_dir", ec);
    const fs::path sampleFile = tempRoot / "sample.txt";
    {
        std::ofstream ofs(sampleFile.string());
        ofs << "hello coverage";
    }

    // Open mode: navigate, refresh, filter cycle, click dir/file buttons, empty/dir/valid confirm
    {
        auto openForm = std::make_shared<dialogs::FileDialogForm>(
            dialogs::FileDialogFormMode::Open,
            "Open Cov",
            tempRoot.string(),
            "",
            "Text (*.txt)|*.txt|All (*.*)|*.*",
            99U, // Out-of-range filterIndex clamps to 0
            "txt",
            false,
            false,
            true,
            true
        );
        static_cast<cppui::app::Form*>(openForm.get())->OnLoad();
        std::vector<cppui::controls::Button*> btns;
        CollectButtons(openForm.get(), btns);
        for (auto* const b : btns) {
            const compat::string_view label = b->GetText();
            if (label.find("[檔案]") != compat::string_view::npos) {
                ClickButton(b);
                break;
            }
        }
        // Trigger filter cycling button
        for (auto* const b : btns) {
            if (b->GetText() == "Text (*.txt)") {
                ClickButton(b);
                break;
            }
        }
        // Trigger refresh button
        for (auto* const b : btns) {
            if (b->GetText() == "重新整理") {
                ClickButton(b);
                break;
            }
        }
        // Trigger up button
        for (auto* const b : btns) {
            if (b->GetText() == "上一層 [..]") {
                ClickButton(b);
                break;
            }
        }
        // Confirm empty returns early (no modal dialog)
        (void)openForm->SimulateConfirm("");
        // Confirm directory navigates (no modal dialog)
        (void)openForm->SimulateConfirm((tempRoot / "sub_dir").string());
        // Confirm existing file succeeds and closes
        [[maybe_unused]] const auto res = openForm->SimulateConfirm(sampleFile.string());
        assert(res == cppui::app::DialogResult::OK);
    }

    // Save mode: overwritePrompt=false avoids any blocking MessageBox
    {
        auto saveForm = std::make_shared<dialogs::FileDialogForm>(
            dialogs::FileDialogFormMode::Save,
            "Save Cov",
            tempRoot.string(),
            "new_output",
            "All (*.*)|*.*",
            1U,
            "log",
            false,
            false,
            false,
            true
        );
        static_cast<cppui::app::Form*>(saveForm.get())->OnLoad();
        // Trigger cancel button
        std::vector<cppui::controls::Button*> btns;
        CollectButtons(saveForm.get(), btns);
        for (auto* const b : btns) {
            if (b->GetText() == "取消") {
                b->PerformClick();
                break;
            }
        }
        assert(saveForm->GetDialogResult() == cppui::app::DialogResult::Cancel);
    }

    // SelectFolder mode: valid directory confirmation
    {
        auto folderForm = std::make_shared<dialogs::FileDialogForm>(
            dialogs::FileDialogFormMode::SelectFolder,
            "Folder Cov",
            tempRoot.string(),
            "",
            "",
            1U,
            "",
            false,
            false,
            false,
            true
        );
        static_cast<cppui::app::Form*>(folderForm.get())->OnLoad();
        [[maybe_unused]] const auto res = folderForm->SimulateConfirm(tempRoot.string());
        assert(res == cppui::app::DialogResult::OK);
    }

    // Theme switching coverage on MessageBoxForm & FileDialogForm
    auto& tm = theme::ThemeManager::Get();
    const auto savedMode = tm.GetCurrentTheme().GetMode();
    {
        auto themedMb = std::make_shared<dialogs::MessageBoxForm>("Theme", "T", dialogs::MessageBoxButtons::OK, dialogs::MessageBoxIcon::Information);
        auto themedFd = std::make_shared<dialogs::FileDialogForm>(dialogs::FileDialogFormMode::Open, "Theme", tempRoot.string());
        tm.SetThemeMode(savedMode == theme::ThemeMode::Dark ? theme::ThemeMode::Light : theme::ThemeMode::Dark);
        tm.SetThemeMode(savedMode);
        themedMb->Close();
        themedFd->Close();
    }

    // Non-blocking dialog configuration objects (never call ShowDialog on OS modal!)
    dialogs::OpenFileDialog ofd;
    ofd.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    ofd.SetTitle("Non-blocking Open");
    dialogs::SaveFileDialog sfd;
    sfd.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    sfd.SetTitle("Non-blocking Save");
    dialogs::FolderBrowserDialog fbd;
    fbd.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    fbd.SetTitle("Non-blocking Folder");

    fs::remove_all(tempRoot, ec);

    compat::println("[PASS] TestDialogsCoverage");
}

/// <summary>
/// Tests UIElement and Visual remaining branches (alignment, visibility, opacity, reparenting, exceptions).
/// 測試 UIElement 與 Visual 剩餘未覆蓋分支（對齊、隱藏、透明度、重新掛載與例外防護）。
/// </summary>
static auto TestCoreElementAndVisualCoverage() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace rendering = cppui::rendering;
    namespace input = cppui::input;

    auto parent1 = std::make_shared<CoverageElement>();
    auto parent2 = std::make_shared<CoverageElement>();
    auto child = std::make_shared<CoverageElement>();

    // Reparenting + duplicate + null guards
    parent1->AddVisualChild(nullptr);
    parent1->AddVisualChild(child);
    parent1->AddVisualChild(child);
    parent2->AddVisualChild(child);
    parent2->RemoveVisualChild(nullptr);
    parent2->RemoveVisualChild(parent1); // Not a child

    // SendVisualChildToBack(nullptr) throws
    bool threw = false;
    try {
        parent2->SendVisualChildToBack(nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // TransformToAncestor / TransformFromAncestor
    child->SetVisualOffset(core::Point(15.0f, 25.0f));
    const core::Point toAnc = child->TransformToAncestor(core::Point(5.0f, 5.0f), parent2.get());
    assert(toAnc.x == 20.0f && toAnc.y == 30.0f);
    const core::Point fromAnc = child->TransformFromAncestor(toAnc, parent2.get());
    assert(fromAnc.x == 5.0f && fromAnc.y == 5.0f);

    // GetVisualChild out of range returns nullptr
    assert(parent2->GetVisualChild(99) == nullptr);

    // Alignment Left/Top + Collapsed Measure/Arrange/HitTest/Render
    child->SetHorizontalAlignment(layout::HorizontalAlignment::Left);
    child->SetVerticalAlignment(layout::VerticalAlignment::Top);
    child->SetWidth(50.0f);
    child->SetHeight(30.0f);
    parent2->Measure(core::Size(200.0f, 200.0f));
    parent2->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));

    // Opacity branch in Visual::Render
    child->SetOpacity(0.5f);
    rendering::DisplayList dl;
    dl.BeginRecord();
    rendering::DrawingContext dc(dl);
    parent2->Render(dc);
    dl.EndRecord();
    assert(child->renderCount >= 1);

    // Collapsed child skips Measure, Arrange, HitTest, Render
    child->SetVisibility(layout::Visibility::Collapsed);
    child->InvalidateMeasure();
    child->InvalidateArrange();
    child->Measure(core::Size(100.0f, 100.0f));
    child->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));
    assert(child->HitTest(core::Point(5.0f, 5.0f)) == nullptr);
    assert(parent2->HitTest(core::Point(500.0f, 500.0f)) == nullptr);
    const std::uint32_t prevRender = child->renderCount;
    parent2->Render(dc);
    assert(child->renderCount == prevRender);

    // UIElement RemoveHandler, RaiseEvent(null), OnKeyUp
    child->SetVisibility(layout::Visibility::Visible);
    child->OnKeyUp([](input::KeyEventArgs&) -> void {});
    child->RemoveHandler(input::StandardEvents::KeyUp);
    input::RoutedEventArgs nullArgs;
    child->RaiseEvent(nullArgs);

    // Additional UIElement & Visual edge branches
    const float nanVal = std::numeric_limits<float>::quiet_NaN();
    const float infVal = std::numeric_limits<float>::infinity();
    child->Measure(core::Size(nanVal, infVal));
    child->Measure(core::Size(-5.0f, 20.0f));
    child->Arrange(core::Rect(nanVal, infVal, -1.0f, infVal));

    // Null typed/raw handlers (RegisterTypedHandler & AddHandler early returns)
    child->AddHandler(input::StandardEvents::KeyDown, cppui::core::UIElement::RoutedEventHandler{});
    child->OnPointerPressed(nullptr);
    child->OnPointerReleased(nullptr);
    child->OnPointerMoved(nullptr);
    child->OnKeyDown(nullptr);
    child->OnKeyUp(nullptr);

    // Same-value setters (false branches) & alignment/bounds propagation
    child->SetMargin(child->GetMargin());
    child->SetWidth(child->GetWidth());
    child->SetHeight(child->GetHeight());
    child->SetAutoSize(child->GetAutoSize());
    child->SetMinWidth(child->GetMinWidth());
    child->SetMaxWidth(child->GetMaxWidth());
    child->SetMinHeight(child->GetMinHeight());
    child->SetMaxHeight(child->GetMaxHeight());
    child->SetHorizontalAlignment(layout::HorizontalAlignment::Left);
    child->SetVerticalAlignment(layout::VerticalAlignment::Top);
    child->SetVisibility(layout::Visibility::Visible);

    // InvalidateArrange propagation up parent chain
    parent2->Measure(core::Size(200.0f, 200.0f));
    parent2->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));
    child->InvalidateArrange();

    // Visual edge branches: self-add, null RemoveVisualChild(shared_ptr), BringVisualChildToFront(nullptr),
    // PointToScreen/Client, zero-opacity HitTest/Render, hidden child skipped in HitTest
    parent2->AddVisualChild(parent2);
    parent2->RemoveVisualChild(std::shared_ptr<core::Visual>{});
    bool bringThrew = false;
    try {
        parent2->BringVisualChildToFront(nullptr);
    } catch (const std::invalid_argument&) {
        bringThrew = true;
    }
    Require(bringThrew, "BringVisualChildToFront(nullptr) throws");

    auto extraChild = std::make_shared<CoverageElement>();
    parent2->AddVisualChild(extraChild);
    parent2->BringVisualChildToFront(child.get());
    parent2->BringVisualChildToFront(child.get());
    parent2->SendVisualChildToBack(child.get());
    parent2->SendVisualChildToBack(child.get());
    const core::Point screenPt = child->PointToScreen(core::Point(1.0f, 2.0f));
    (void)child->PointToClient(screenPt);

    extraChild->SetVisible(false);
    (void)parent2->HitTest(core::Point(10.0f, 10.0f));
    child->SetOpacity(0.0f);
    Require(child->HitTest(core::Point(5.0f, 5.0f)) == nullptr, "HitTest opacity=0");
    child->Render(dc);
    child->SetOpacity(1.0f);
    parent2->ClearVisualChildren();

    compat::println("[PASS] TestCoreElementAndVisualCoverage");
}

/// <summary>
/// Tests remaining coverage gaps in Grid, StackPanel, Border, Canvas, VirtualizingStackPanel, and LayoutManager.
/// 測試排版子系統（Grid、StackPanel、Border、Canvas、VirtualizingStackPanel、LayoutManager）剩餘分支。
/// </summary>
static auto TestLayoutCoverage() -> void {
    namespace layout = cppui::layout;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    // 1. Grid: empty definitions fallback + Auto rows/cols + inverted min/max
    auto grid = std::make_shared<layout::Grid>();
    auto gChild = std::make_shared<CoverageElement>();
    gChild->SetWidth(40.0f);
    gChild->SetHeight(25.0f);
    grid->AddChild(gChild);
    grid->Measure(core::Size(200.0f, 150.0f));
    grid->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 150.0f));

    auto autoGrid = std::make_shared<layout::Grid>();
    autoGrid->AddRow(layout::RowDefinition(layout::GridLength::Auto()));
    autoGrid->AddColumn(layout::ColumnDefinition(layout::GridLength::Auto()));
    autoGrid->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f), 100.0f, 50.0f)); // min > max
    auto agChild = std::make_shared<CoverageElement>();
    agChild->SetWidth(30.0f);
    agChild->SetHeight(20.0f);
    autoGrid->AddChild(agChild);
    layout::Grid::SetRow(*agChild, 0);
    layout::Grid::SetColumn(*agChild, 0);
    autoGrid->Measure(core::Size(200.0f, 200.0f));
    autoGrid->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));

    // 2. StackPanel with collapsed child
    auto stack = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
    auto collapsed = std::make_shared<CoverageElement>();
    collapsed->SetVisibility(layout::Visibility::Collapsed);
    stack->AddChild(collapsed);
    stack->Measure(core::Size(100.0f, 100.0f));
    stack->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));

    // 3. Border: same child no-op, replace child, collapsed child, empty render, square corner render
    auto border = std::make_shared<layout::Border>();
    auto bChild1 = std::make_shared<CoverageElement>();
    auto bChild2 = std::make_shared<CoverageElement>();
    border->SetChild(bChild1);
    border->SetChild(bChild1); // same child
    border->SetChild(bChild2); // replace child
    bChild2->SetVisibility(layout::Visibility::Collapsed);
    border->Measure(core::Size(100.0f, 100.0f));
    border->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));

    rendering::DisplayList dl;
    dl.BeginRecord();
    rendering::DrawingContext dc(dl);
    border->OnRender(dc); // empty rect early return
    border->SetWidth(80.0f);
    border->SetHeight(40.0f);
    border->SetBackground(core::Color(10, 20, 30, 255));
    border->SetCornerRadius(0.0f);
    border->Measure(core::Size(80.0f, 40.0f));
    border->Arrange(core::Rect(0.0f, 0.0f, 80.0f, 40.0f));
    border->OnRender(dc); // DrawRectangle branch
    dl.EndRecord();

    // 4. Canvas shared_ptr overloads (non-null and null)
    const std::shared_ptr<core::UIElement> cChild = std::make_shared<CoverageElement>();
    const std::shared_ptr<core::UIElement> cNull;
    layout::Canvas::SetLeft(cChild, 12.0f);
    layout::Canvas::SetTop(cChild, 34.0f);
    assert(layout::Canvas::GetLeft(cChild) == 12.0f);
    assert(layout::Canvas::GetTop(cChild) == 34.0f);
    layout::Canvas::SetLeft(cNull, 99.0f);
    layout::Canvas::SetTop(cNull, 99.0f);
    assert(layout::Canvas::GetLeft(cNull) == 0.0f);
    assert(layout::Canvas::GetTop(cNull) == 0.0f);

    // 5. VirtualizingStackPanel horizontal orientation + recycle clear on itemCount=0
    auto vsp = std::make_shared<layout::VirtualizingStackPanel>(layout::Orientation::Vertical);
    vsp->SetContainerGenerator([](std::size_t) -> std::shared_ptr<core::UIElement> {
        return std::make_shared<CoverageElement>();
    });
    vsp->SetOrientation(layout::Orientation::Horizontal);
    vsp->SetItemExtent(0.0f); // ignored invalid
    vsp->SetItemExtent(30.0f);
    vsp->SetItemCount(10);
    vsp->UpdateViewport(0.0f, 90.0f);
    vsp->Measure(core::Size(300.0f, 40.0f));
    vsp->Arrange(core::Rect(0.0f, 0.0f, 300.0f, 40.0f));
    vsp->Measure(core::Size(300.0f, 0.0f));
    assert(vsp->GetActiveContainerCount() > 0);
    vsp->SetItemCount(0);
    vsp->UpdateViewport(0.0f, 90.0f);
    assert(vsp->GetActiveContainerCount() == 0);

    // 6. LayoutManager move semantics & getters
    layout::LayoutManager lm1;
    lm1.SetMaxIterations(64);
    assert(lm1.GetMaxIterations() == 64);
    layout::LayoutManager lm2(std::move(lm1));
    layout::LayoutManager lm3;
    lm3 = std::move(lm2);
    assert(lm3.GetMaxIterations() == 64);

    compat::println("[PASS] TestLayoutCoverage");
}

/// <summary>
/// Tests Timer moved-from guards, sender tick handlers, live interval update, and invalid arguments.
/// 測試 Timer 移動後防護、Sender 回呼、執行期間更新間隔與非法參數例外。
/// </summary>
static auto TestTimerCoverage() -> void {
    namespace app = cppui::app;

    app::Timer timer;
    timer.SetInterval(200);
    bool ticked = false;
    timer.OnTick([&ticked](app::Timer&) -> void {
        ticked = true;
    });
    timer.PerformTick();
    assert(ticked);

    // Invalid empty handler throws
    bool threw = false;
    try {
        timer.AddTickHandler(app::Timer::TickHandler{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // Enable -> SetInterval while enabled -> Restart -> Move
    timer.Start();
    timer.SetInterval(500);
    timer.Restart();
    app::Timer moved(std::move(timer));

    // Moved-from instance guards
    assert(timer.GetInterval() == 100);
    assert(!timer.IsEnabled());
    timer.SetEnabled(true);
    timer.SetTag(nullptr);
    assert(timer.GetTag() == nullptr);
    timer.ClearTickHandlers();
    assert(timer.GetTickHandlerCount() == 0);
    timer.SetInterval(150);
    timer.AddTickHandler([]() -> void {});
    timer.AddTickHandler([](app::Timer&) -> void {});

    moved.Stop();

    // Additional Timer coverage: exceptions, LifetimeToken handler, move-assign, live scheduler sorting
    const auto expectTimerArg = [](const std::function<void()>& fn, const compat::string_view label) -> void {
        bool didThrow = false;
        try {
            fn();
        } catch (const std::invalid_argument&) {
            didThrow = true;
        }
        Require(didThrow, label);
    };
    app::Timer t;
    expectTimerArg([&]() -> void { const app::Timer bad(0); (void)bad; }, "Timer(0)");
    expectTimerArg([&]() -> void { t.SetInterval(0); }, "Timer::SetInterval(0)");
    expectTimerArg([&]() -> void { t.OnTick(app::Timer::TickHandler{}); }, "Timer::OnTick(empty)");
    expectTimerArg([&]() -> void { t.OnTick(app::Timer::TickWithSenderHandler{}); }, "Timer::OnTick(sender empty)");
    expectTimerArg([&]() -> void { t.AddTickHandler(app::Timer::TickHandler{}); }, "Timer::AddTickHandler(empty)");
    expectTimerArg([&]() -> void { t.AddTickHandler(cppui::core::LifetimeToken{}, app::Timer::TickHandler{}); }, "Timer::AddTickHandler(token empty)");
    expectTimerArg([&]() -> void { t.AddTickHandler(app::Timer::TickWithSenderHandler{}); }, "Timer::AddTickHandler(sender empty)");

    // LifetimeToken live & dead
    cppui::core::LifetimeToken token = cppui::core::LifetimeToken::Create();
    std::uint32_t tokenTicks = 0;
    t.AddTickHandler(token, [&tokenTicks]() -> void { ++tokenTicks; });
    t.PerformTick();
    Require(tokenTicks == 1, "Timer live token tick");
    token.Invalidate();
    t.PerformTick();
    Require(tokenTicks == 1, "Timer dead token skipped");

    // SetEnabled idempotency + move-assign + two concurrent timers to hit comparator
    t.SetEnabled(false);
    std::uint32_t liveTicks1 = 0;
    std::uint32_t liveTicks2 = 0;
    app::Timer tFast(15);
    app::Timer tSlow(60);
    tFast.OnTick([&liveTicks1]() -> void { ++liveTicks1; });
    tSlow.OnTick([&liveTicks2]() -> void { ++liveTicks2; });
    tFast.Start();
    tFast.Start();
    tSlow.Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    app::Application::DoEvents();
    (void)liveTicks1;
    (void)liveTicks2;

    app::Timer tDest;
    tDest = std::move(tSlow);
    tDest.Stop();
    tFast.Stop();

    // Move-construct, move-assign, and PerformTick from an already moved-from Timer (m_impl == nullptr)
    app::Timer movedAgain(std::move(timer));
    app::Timer assignFromMoved;
    assignFromMoved = std::move(timer);
    movedAgain.PerformTick();

    // Trigger posted tick then stop before draining to hit RaiseTick(!force && !m_enabled)
    {
        app::Timer stopBeforeDrain(10);
        std::uint32_t lateTicks = 0U;
        stopBeforeDrain.OnTick([&lateTicks]() -> void { ++lateTicks; });
        stopBeforeDrain.Start();
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        stopBeforeDrain.Stop();
        app::Application::DoEvents();
        (void)lateTicks;
    }

    // Destroy timer after tick is posted so weakImpl.lock() returns nullptr in DoEvents
    {
        {
            app::Timer ephemeral(10);
            ephemeral.OnTick([]() -> void {});
            ephemeral.Start();
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        app::Application::DoEvents();
    }

    // Self move-assignment guard (this == &other)
    {
        app::Timer selfTimer(50);
        MoveAssignTimer(selfTimer, selfTimer);
        Require(selfTimer.GetInterval() == 50, "Timer self move-assign preserves state");
    }

    compat::println("[PASS] TestTimerCoverage");
}

/// <summary>
/// Tests Form lifecycle edge cases, ShowDialog (non-blocking), Skia backend path, and AppBuilder/Dispatcher.
/// 測試 Form 生命週期邊界、非阻塞 ShowDialog、Skia 渲染路徑與 AppBuilder/Dispatcher。
/// </summary>
static auto TestFormAndApplicationCoverage() -> void {
    namespace app = cppui::app;

    // AppHost(nullptr) throws
    bool threw = false;
    try {
        const app::AppHost badHost(nullptr);
        (void)badHost;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // Application::GetRequiredService throws before ServiceProvider is configured
    bool reqThrew = false;
    try {
        (void)app::Application::GetRequiredService<DummyCovService>();
    } catch (const cppui::core::InvalidOperationException&) {
        reqThrew = true;
    }
    Require(reqThrew, "GetRequiredService throws without provider");

    // AppBuilder::WithDiagnostics + registered Form resolution + GetRequiredService success path
    {
        auto builder = app::Application::CreateBuilder();
        cppui::diagnostics::DiagnosticsOptions diagOpts;
        diagOpts.showFpsCounter = true;
        (void)builder.WithDiagnostics(diagOpts);
        builder.Services().AddSingleton<DummyCovService>();
        builder.Services().AddSingleton<ExitOnShownForm>();
        auto host = builder.Build();
        app::Application::SetServiceProvider(host.Services());
        const auto svc = app::Application::GetRequiredService<DummyCovService>();
        Require(svc != nullptr && svc->value == 42, "GetRequiredService resolves registered service");
        Require(host.Run<ExitOnShownForm>() == 0, "AppHost::Run resolves registered Form");
        app::Application::SetServiceProvider(cppui::ioc::ServiceCollection().BuildServiceProvider());
    }

    // Dispatcher empty action throws
    threw = false;
    try {
        app::Application::GetDispatcher().InvokeAsync(std::function<void()>{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // Application::Post empty action throws (1-arg and 2-arg overloads)
    threw = false;
    try {
        app::Application::Post(std::function<void()>{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        app::Application::Post(cppui::core::LifetimeToken{}, std::function<void()>{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::Post(token, empty) throws");

    // Application fail-fast null checks
    threw = false;
    try {
        (void)app::Application::Run(static_cast<app::Form*>(nullptr));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::Run(nullptr Form*)");
    threw = false;
    try {
        (void)app::Application::Run(std::shared_ptr<app::Form>{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::Run(empty shared_ptr)");
    threw = false;
    try {
        app::Application::SetServiceProvider(nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::SetServiceProvider(nullptr)");
    threw = false;
    try {
        app::Application::RegisterForm(nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::RegisterForm(nullptr)");
    threw = false;
    try {
        app::Application::UnregisterForm(nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    Require(threw, "Application::UnregisterForm(nullptr)");
    app::Application::AddExitHandler(nullptr);
    app::Application::AddIdleHandler(nullptr);

    // Application metadata & non-blocking helpers
    (void)app::Application::GetExecutablePath();
    (void)app::Application::GetStartupPath();
    (void)app::Application::GetStartupPath(); // cached path branch
    (void)app::Application::GetActiveForm();
    app::Application::WakeUpUIThread(); // no open forms branch

    // Form properties with live window, AutoSize text content, WindowState, Hide, Close idempotency
    const auto savedBackend = app::Application::GetPlatformBackend();
    auto form = std::make_shared<app::Form>();
    form->Hide(); // Hide before Show hits !m_window branch
    form->SetAutoSize(false);
    form->SetContent(compat::string_view("Manual Mode Text"));
    form->SetWidth(0.0f);
    form->SetHeight(0.0f);
    form->SetWidth(form->GetFormSize().width);
    form->SetHeight(form->GetFormSize().height);
    form->SetSizeToContent(app::SizeToContent::WidthAndHeight);
    form->SetContent("AutoSize Text Content");
    form->SetWindowState(app::WindowState::Maximized);
    form->Show();
    // Second Show() hits !m_isLoaded == false and !m_isShown == false
    form->Show();
    // SetWindowState(Maximized) while m_window already exists
    form->SetWindowState(app::WindowState::Maximized);
    // Explicit background skips auto-theme overwrite in theme change handler
    form->SetBackground(cppui::core::Color(20, 40, 60, 255));
    auto& themeMgr = cppui::theme::ThemeManager::Get();
    const auto savedThemeMode = themeMgr.GetCurrentTheme().GetMode();
    themeMgr.SetThemeMode(savedThemeMode == cppui::theme::ThemeMode::Dark ? cppui::theme::ThemeMode::Light : cppui::theme::ThemeMode::Dark);
    themeMgr.SetThemeMode(savedThemeMode);
    // Send WM_DPICHANGED to live Form HWND to hit SetupPlatformEvents DpiChanged branch
#if defined(_WIN32)
    if (form->GetPlatformWindow() && form->GetPlatformWindow()->GetNativeHandle()) {
        RECT formDpiRect = { 0, 0, 440, 340 };
        ::SendMessageW(
            static_cast<HWND>(form->GetPlatformWindow()->GetNativeHandle()),
            WM_DPICHANGED,
            MAKEWPARAM(96, 96),
            reinterpret_cast<LPARAM>(&formDpiRect)
        );
    }
#endif
    form->SetTitle("Updated Live Title");
    form->SetFormSize(420, 320);
    // Duplicate RegisterForm hits existing.get() == form.get() branch
    app::Application::RegisterForm(form);
    form->SetWindowState(app::WindowState::Minimized);
    form->SetWindowState(app::WindowState::Normal);
    app::Application::DoEvents();
    app::Application::WakeUpUIThread();
    (void)form->CaptureToBitmap();
    // CaptureToBitmap fallback size when Manual mode has m_width == 0 && m_height == 0
    form->SetSizeToContent(app::SizeToContent::Manual);
    form->SetFormSize(0, 0);
    (void)form->CaptureToBitmap();
    form->Hide();
    form->Close();
    form->Close(); // idempotent on disposed
    form->Show();  // no-op on disposed
    form->InvalidateForm(); // no-op on disposed

    // Re-entrant FitContentSize guard coverage
    {
        app::Form reentrantForm;
        reentrantForm.SetSizeToContent(app::SizeToContent::WidthAndHeight);
        reentrantForm.SetContent(std::make_shared<ReentrantMeasureElement>(&reentrantForm));
        reentrantForm.FitContentSize();
    }

    // Form additional branches: FitContentSize manual guard, Minimized on Show, cancel Close,
    // non-shared_ptr stack Form, RenderFrame lazy context/target init, HandleWindowResize
    {
        app::Form stackForm;
        stackForm.SetSizeToContent(app::SizeToContent::Manual);
        stackForm.FitContentSize();
        stackForm.SetWindowState(app::WindowState::Minimized);
        stackForm.AddClosingHandler(nullptr);
        stackForm.AddClosedHandler(nullptr);
        bool cancelOnce = true;
        stackForm.AddClosingHandler([&cancelOnce](app::Form&, app::FormClosingEventArgs& e) -> void {
            if (cancelOnce) {
                cancelOnce = false;
                e.Cancel = true;
            }
        });
        stackForm.Show();
        stackForm.Close(); // canceled
        Require(!stackForm.IsDisposed(), "Form::Close canceled");
        stackForm.Close(); // actually closes
        Require(stackForm.IsDisposed(), "Form::Close completes");
    }

    {
        auto sub = std::make_shared<FormCoverageSubclass>();
        sub->SetFormSize(200, 150);
        // HandleWindowResize & RenderFrame before window created (hits !m_window branches)
        sub->InvokeHandleWindowResize(220, 160);
        sub->InvokeRenderFrame();
        sub->InvokeSetupPlatformEvents();
        app::Application::SetPlatformBackend(app::PlatformBackend::Win32);
        sub->InvokeEnsurePlatformWindow();
        sub->InvokeHandleWindowResize(220, 160);
        // Switch to Skia while m_renderContext is null -> lazy SkiaRenderContext init in RenderFrame
        app::Application::SetPlatformBackend(app::PlatformBackend::Skia);
        sub->InvokeRenderFrame();
        // Zero width / zero height early returns in RenderFrame
        sub->SetFormSize(0, 100);
        sub->InvokeRenderFrame();
        sub->SetFormSize(100, 0);
        sub->InvokeRenderFrame();
        // Platform window closed while Form is not yet disposed
        sub->SetFormSize(120, 90);
        if (const auto win = sub->GetPlatformWindow()) {
            win->Close();
        }
        sub->InvokeRenderFrame();
        sub->InvalidateForm();
        sub->Close();
        // Disposed Form early return in RenderFrame
        sub->SetFormSize(120, 90);
        sub->InvokeRenderFrame();
    }

    // Skia Form destroyed without calling Close() exercises ~Form() m_renderContext teardown
    app::Application::SetPlatformBackend(app::PlatformBackend::Skia);
    {
        app::Form unclosedSkiaForm;
        unclosedSkiaForm.SetFormSize(160, 120);
        unclosedSkiaForm.Show();
    }

    // Skia backend initialization and lazy SoftwareRenderTarget init branch in Form
    app::Application::SetPlatformBackend(app::PlatformBackend::Skia);
    {
        auto skiaForm = std::make_shared<FormCoverageSubclass>();
        skiaForm->SetFormSize(200, 150);
        skiaForm->Show();
        (void)skiaForm->CaptureToBitmap();
        // Switch to Win32 while m_renderTarget is null -> lazy SoftwareRenderTarget init in RenderFrame
        app::Application::SetPlatformBackend(app::PlatformBackend::Win32);
        skiaForm->InvokeRenderFrame();
        skiaForm->Close();
    }
    app::Application::SetPlatformBackend(savedBackend);

    // Non-blocking ShowDialog without, with unshown owner, and with live owner
    {
        auto modal = std::make_shared<InstantModalForm>(app::DialogResult::OK);
        [[maybe_unused]] const auto res = modal->ShowDialog(nullptr);
        assert(res == app::DialogResult::OK);
    }
    {
        auto unshownOwner = std::make_shared<app::Form>();
        auto modal = std::make_shared<InstantModalForm>(app::DialogResult::OK);
        [[maybe_unused]] const auto res = modal->ShowDialog(unshownOwner);
        assert(res == app::DialogResult::OK);
    }
    {
        auto closeOnShown = std::make_shared<CloseOnShownModalForm>();
        (void)closeOnShown->ShowDialog(nullptr);
    }
    {
        auto closeWinOnShown = std::make_shared<CloseWindowOnShownModalForm>();
        (void)closeWinOnShown->ShowDialog(nullptr);
        closeWinOnShown->Close();
    }
    {
        auto owner = std::make_shared<app::Form>();
        owner->Show();
        auto modal = std::make_shared<InstantModalForm>(app::DialogResult::Cancel);
        [[maybe_unused]] const auto res = modal->ShowDialog(owner);
        assert(res == app::DialogResult::Cancel);
        owner->Close();
    }

    // Application::DoEvents / WakeUpUIThread / Run with unshown and window-closed forms
    {
        auto unshownForm = std::make_shared<app::Form>();
        auto winClosedForm = std::make_shared<app::Form>();
        winClosedForm->Show();
        if (const auto win = winClosedForm->GetPlatformWindow()) {
            win->Close();
        }
        app::Application::RegisterForm(unshownForm);
        app::Application::DoEvents();
        app::Application::WakeUpUIThread();
        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        // Run exits immediately via !waited branch because no open form has a live window
        (void)app::Application::Run();
        winClosedForm->Close();
    }

    // Application::Exit closing formA whose ClosedHandler closes formB hits !f->IsDisposed() false branch
    {
        auto formA = std::make_shared<app::Form>();
        auto formB = std::make_shared<app::Form>();
        formA->AddClosedHandler([formB](app::Form&, app::FormClosedEventArgs&) -> void {
            formB->Close();
        });
        formA->Show();
        formB->Show();
        app::Application::Post([]() -> void {
            app::Application::Exit();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
        (void)app::Application::Run(formA);
    }

    // Form with non-null closed platform window (GetNativeHandle() == nullptr)
    {
        auto closedWinOwner = std::make_shared<app::Form>();
        closedWinOwner->Show();
        if (const auto win = closedWinOwner->GetPlatformWindow()) {
            win->Close();
        }
        closedWinOwner->SetWindowState(app::WindowState::Maximized);
        closedWinOwner->Show();
        closedWinOwner->SetWindowState(app::WindowState::Minimized);
        closedWinOwner->Show();
        auto modal = std::make_shared<InstantModalForm>(app::DialogResult::OK);
        (void)modal->ShowDialog(closedWinOwner);
        closedWinOwner->Close();
    }

    // Application::Run(Form*) non-null pointer overload (ownership transferred via make_unique::release)
    {
        auto ownedForm = std::make_unique<ExitOnShownForm>();
        app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
        Require(app::Application::Run(ownedForm.release()) == 0, "Application::Run(Form*)");
    }

    // RunInternal: IdleHandler exits with form still open, OnLastWindowClose empty s_openForms,
    // PollEvents snapshot disposed form, and WaitEvents on s_mainForm
    {
        auto idleExitForm = std::make_shared<app::Form>();
        idleExitForm->Show();
        app::Application::AddIdleHandler([]() -> void {
            app::Application::Exit();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
        (void)app::Application::Run(idleExitForm);
    }

    {
        auto lastForm = std::make_shared<app::Form>();
        app::Application::Post([lastForm]() -> void {
            lastForm->Close();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        (void)app::Application::Run(lastForm);
    }

    {
        auto mainWaitForm = std::make_shared<app::Form>();
        static std::int32_t idleTicks = 0;
        idleTicks = 0;
        app::Application::AddIdleHandler([mainWaitForm]() -> void {
            ++idleTicks;
            if (idleTicks >= 2) {
                mainWaitForm->Close();
            }
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
        (void)app::Application::Run(mainWaitForm);
    }

    {
        auto disposedMain = std::make_shared<app::Form>();
        disposedMain->Close();
        auto unshownFirst = std::make_shared<app::Form>();
        auto liveSecond = std::make_shared<app::Form>();
        app::Application::RegisterForm(unshownFirst);
        liveSecond->Show();
        static std::int32_t idleStep = 0;
        idleStep = 0;
        app::Application::AddIdleHandler([unshownFirst, liveSecond]() -> void {
            ++idleStep;
            if (idleStep == 1) {
                app::Application::WakeUpUIThread();
                return;
            }
            app::Application::UnregisterForm(unshownFirst.get());
            liveSecond->Close();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        (void)app::Application::Run(disposedMain);
    }

#if defined(_WIN32)
    // DoEvents and RunInternal PollEvents snapshot hitting !f->IsDisposed() false branch
    {
        auto formA = std::make_shared<app::Form>();
        auto formB = std::make_shared<app::Form>();
        formA->AddClosedHandler([formB](app::Form&, app::FormClosedEventArgs&) -> void {
            formB->Close();
        });
        formA->Show();
        formB->Show();
        if (formA->GetPlatformWindow() && formA->GetPlatformWindow()->GetNativeHandle()) {
            ::PostMessageW(static_cast<HWND>(formA->GetPlatformWindow()->GetNativeHandle()), WM_CLOSE, 0, 0);
        }
        app::Application::DoEvents();
        Require(formA->IsDisposed() && formB->IsDisposed(), "DoEvents cascade close");
    }

    {
        auto formA = std::make_shared<app::Form>();
        auto formB = std::make_shared<app::Form>();
        formA->AddClosedHandler([formB](app::Form&, app::FormClosedEventArgs&) -> void {
            formB->Close();
        });
        formA->Show();
        formB->Show();
        app::Application::Post([formA]() -> void {
            if (formA->GetPlatformWindow() && formA->GetPlatformWindow()->GetNativeHandle()) {
                ::PostMessageW(static_cast<HWND>(formA->GetPlatformWindow()->GetNativeHandle()), WM_CLOSE, 0, 0);
            }
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        (void)app::Application::Run(formA);
    }
#endif

    // WakeUpUIThread with disposed mainForm (GetPlatformWindow() == nullptr) and no live open forms
    {
        auto disposedMain = std::make_shared<app::Form>();
        disposedMain->Close();
        auto closedOpen = std::make_shared<app::Form>();
        closedOpen->Show();
        if (const auto win = closedOpen->GetPlatformWindow()) {
            win->Close();
        }
        app::Application::Post([]() -> void {
            app::Application::WakeUpUIThread();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        (void)app::Application::Run(disposedMain);
        closedOpen->Close();
    }

    // WakeUpUIThread fallback to s_mainForm when s_openForms has no live window
    {
        auto mainOnly = std::make_shared<LoopTestForm>();
        app::Application::Post([mainOnly]() -> void {
            app::Application::UnregisterForm(mainOnly.get());
            app::Application::WakeUpUIThread(); // hits s_mainForm live branch
            if (const auto win = mainOnly->GetPlatformWindow()) {
                win->Close();
            }
            app::Application::WakeUpUIThread(); // hits s_mainForm closed branch
            mainOnly->Close();
        });
        app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
        (void)app::Application::Run(mainOnly);
    }

    // Non-blocking Application::Run() with OnLastWindowClose where mainForm closes first
    {
        auto secondary = std::make_shared<app::Form>();
        secondary->Show();
        static std::atomic<std::int32_t> s_idleStep{ 0 };
        s_idleStep.store(0);
        app::Application::AddIdleHandler([secondary]() -> void {
            const std::int32_t step = s_idleStep.fetch_add(1);
            if (step == 0) {
                // Keep secondary open on step 0 so RunInternal waits on s_openForms
                return;
            }
            secondary->Close();
            app::Application::Exit();
        });

        app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
        auto loopForm = std::make_shared<LoopTestForm>();
        // Close loopForm inside a one-shot task before WaitEvents checks s_mainForm
        app::Application::Post([loopForm]() -> void {
            loopForm->Close();
        });
        [[maybe_unused]] const std::int32_t exitCode = app::Application::Run(loopForm);
        assert(exitCode == 0);
        assert(loopForm->shownCount == 1);
    }

    // Application::ExitThread, headless Run() under OnExplicitShutdown and OnMainWindowClose
    app::Application::ExitThread();
    app::Application::SetShutdownMode(app::ShutdownMode::OnExplicitShutdown);
    assert(app::Application::Run() == 0);
    app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
    assert(app::Application::Run() == 0);

    // Restarting a Timer after Application::Exit() exercises TimerScheduler::EnsureRunning m_stopRequested branch
    {
        app::Timer postExitTimer(50);
        postExitTimer.Start();
        postExitTimer.Stop();
    }

    compat::println("[PASS] TestFormAndApplicationCoverage");
}

} // namespace

/// <summary>
/// Test executable entry point running all platform/app/core/layout/diagnostics coverage suites.
/// 測試程式進入點，依序執行所有平台、應用程式、核心、排版與診斷覆蓋率測試。
/// </summary>
/// <returns>Returns 0 when all assertions succeed. / 全數通過回傳 0。</returns>
int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Platform/App/Core/Layout Coverage Suite     ");
    compat::println("==========================================================");

    TestKeyCoverage();
    TestGeometryCoverage();
    TestRawInputEventCoverage();
    TestPlatformWindowFactoryCoverage();
    TestRunLoopCoverage();
    TestDirtyRectTrackerCoverage();
    TestVisualTreeInspectorCoverage();
    TestInputManagerCoverage();
    TestFocusAndEventRouteCoverage();
    TestPlatformWindowGenericCoverage();
#if defined(_WIN32)
    TestPlatformWindowWin32Coverage();
#endif
    TestClipboardCoverage();
    TestDialogsCoverage();
    TestCoreElementAndVisualCoverage();
    TestLayoutCoverage();
    TestTimerCoverage();
    TestFormAndApplicationCoverage();

    compat::println("==========================================================");
    compat::println(" ALL PLATFORM/APP COVERAGE TESTS PASSED!                  ");
    compat::println("==========================================================");
    return 0;
}
