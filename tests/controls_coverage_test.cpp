// filepath: tests/controls_coverage_test.cpp
/**
 * @file controls_coverage_test.cpp
 * @brief Comprehensive, fast, deterministic coverage test suite for CPPUI controls.
 *        Exercises layout (Measure/Arrange), rendering (DisplayList + DrawingContext),
 *        pointer/wheel/key/text/focus/IME event dispatch, theming, and Fail-Fast validation
 *        across all controls in src/controls/.
 *        CPPUI 控制項全方位覆蓋率單元測試套件，涵蓋排版、繪製、輸入事件、主題套用與參數防護。
 */

#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/ComboBox.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/ContextMenu.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/DataGrid.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/MenuItem.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/controls/Popup.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "ui/controls/RadioButton.hpp"
#include "ui/controls/ScrollViewer.hpp"
#include "ui/controls/Separator.hpp"
#include "ui/controls/Slider.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/controls/ToolTip.hpp"
#include "ui/controls/ToolTipService.hpp"
#include "ui/controls/TreeView.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/diagnostics/VisualTreeInspector.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/Key.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/ioc/ServiceCollection.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/VirtualizingStackPanel.hpp"
#include "ui/mvvm/ICommand.hpp"
#include "ui/mvvm/RelayCommand.hpp"
#include "ui/mvvm/ViewModelBase.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/reactive/Signal.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/text/Font.hpp"
#include "ui/theme/Theme.hpp"
#include "ui/theme/ThemeManager.hpp"

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace {

/// <summary>
/// Minimal test command implementing ICommand for Button and MenuItem verification.
/// 用於 Button 與 MenuItem 驗證之輕量 ICommand 測試實作。
/// </summary>
class TestCommand final : public cppui::mvvm::ICommand {
public:
    /// <summary>
    /// Constructs a TestCommand with initial execution eligibility.
    /// 建構具備初始可執行狀態之測試命令。
    /// </summary>
    /// <param name="canExecute">Initial CanExecute state. / 初始可執行狀態。</param>
    explicit TestCommand(const bool canExecute = true) noexcept
        : m_canExecute(canExecute) {}

    /// <summary>
    /// Checks whether the command can execute.
    /// 檢查命令是否可執行。
    /// </summary>
    /// <param name="parameter">Unused command parameter. / 未使用之參數。</param>
    /// <returns>Current eligibility flag. / 當前可執行狀態。</returns>
    COMPAT_NODISCARD auto CanExecute([[maybe_unused]] void* const parameter = nullptr) const -> bool override {
        return m_canExecute;
    }

    /// <summary>
    /// Increments the execution counter.
    /// 遞增執行次數計數器。
    /// </summary>
    /// <param name="parameter">Unused command parameter. / 未使用之參數。</param>
    auto Execute([[maybe_unused]] void* const parameter = nullptr) -> void override {
        ++m_executeCount;
    }

    /// <summary>
    /// Registers a CanExecuteChanged listener.
    /// 註冊 CanExecute 變更監聽器。
    /// </summary>
    /// <param name="handler">Callback handler. / 回呼函式。</param>
    auto AddCanExecuteChangedHandler(CanExecuteChangedHandler handler) -> void override {
        if (handler) {
            m_handlers.push_back(std::move(handler));
        }
    }

    /// <summary>
    /// Notifies all listeners that CanExecute state changed.
    /// 通知所有監聽器 CanExecute 狀態已變更。
    /// </summary>
    auto NotifyCanExecuteChanged() -> void override {
        for (const auto& h : m_handlers) {
            h();
        }
    }

    /// <summary>
    /// Updates CanExecute eligibility and broadcasts change notification.
    /// 更新可執行狀態並廣播通知。
    /// </summary>
    /// <param name="value">New CanExecute flag. / 新的可執行旗標。</param>
    auto SetCanExecute(const bool value) -> void {
        m_canExecute = value;
        NotifyCanExecuteChanged();
    }

    /// <summary>
    /// Gets the number of times Execute was called.
    /// 取得 Execute 被呼叫之次數。
    /// </summary>
    /// <returns>Execution count. / 執行次數。</returns>
    COMPAT_NODISCARD auto GetExecuteCount() const noexcept -> std::uint32_t {
        return m_executeCount;
    }

private:
    bool m_canExecute = true;
    std::uint32_t m_executeCount = 0;
    std::vector<CanExecuteChangedHandler> m_handlers;
};

/// <summary>
/// Test Control subclass exposing protected helper and virtual hooks for direct verification.
/// 公開受保護輔助函式與虛擬回呼點之測試 Control 子類。
/// </summary>
class ExposedControl final : public cppui::controls::Control {
public:
    /// <summary>
    /// Exposes DeflateSize for unit testing.
    /// 公開 DeflateSize 供單元測試使用。
    /// </summary>
    /// <param name="sz">Outer size. / 外圍尺寸。</param>
    /// <returns>Deflated inner size. / 內縮後尺寸。</returns>
    COMPAT_NODISCARD auto CallDeflate(const cppui::core::Size sz) const noexcept -> cppui::core::Size {
        return DeflateSize(sz);
    }

    /// <summary>
    /// Exposes InflateSize for unit testing.
    /// 公開 InflateSize 供單元測試使用。
    /// </summary>
    /// <param name="sz">Inner size. / 內部尺寸。</param>
    /// <returns>Inflated outer size. / 外擴後尺寸。</returns>
    COMPAT_NODISCARD auto CallInflate(const cppui::core::Size sz) const noexcept -> cppui::core::Size {
        return InflateSize(sz);
    }

    /// <summary>
    /// Exposes RenderBackgroundAndBorder for unit testing.
    /// 公開 RenderBackgroundAndBorder 供單元測試使用。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    /// <param name="bounds">Target rect. / 繪製矩形。</param>
    auto CallRenderBgBorder(cppui::rendering::DrawingContext& dc, const cppui::core::Rect& bounds) -> void {
        RenderBackgroundAndBorder(dc, bounds);
    }

    /// <summary>
    /// Invokes all protected core hooks on the base Control class.
    /// 呼叫 Control 基底類別之所有受保護核心虛擬回呼點。
    /// </summary>
    auto CallCoreHooks() -> void {
        OnClickCore();
        OnDoubleClickCore();
        OnTextChangedCore("hook");
        OnEnabledChangedCore(true);
        OnVisibleChangedCore(true);
        OnResizeCore(cppui::core::Size(10.0f, 10.0f));
        OnMoveCore(cppui::core::Point(5.0f, 5.0f));
    }

    /// <summary>
    /// Forwards OnPaint to the base class for coverage.
    /// 轉發 OnPaint 至基底類別。
    /// </summary>
    /// <param name="g">Graphics instance. / 繪圖物件。</param>
    auto OnPaint(cppui::graphics::Graphics& g) -> void override {
        cppui::controls::Control::OnPaint(g);
        ++m_paintCount;
    }

    /// <summary>
    /// Gets the count of OnPaint invocations.
    /// 取得 OnPaint 呼叫次數。
    /// </summary>
    /// <returns>Invocation count. / 呼叫次數。</returns>
    COMPAT_NODISCARD auto GetPaintCount() const noexcept -> std::uint32_t {
        return m_paintCount;
    }

    /// <summary>
    /// Adds a visual child element for hierarchy testing.
    /// 加入視覺子元件以供階層測試。
    /// </summary>
    /// <param name="child">Child element. / 子元件。</param>
    auto AttachChild(std::shared_ptr<cppui::core::UIElement> child) -> void {
        AddVisualChild(std::move(child));
    }

    /// <summary>
    /// Exposes layout-pending state for SuspendLayout/ResumeLayout testing.
    /// 設定待排版旗標以供掛起/恢復佈局測試。
    /// </summary>
    auto MarkLayoutPending() noexcept -> void {
        m_isLayoutPending = true;
    }

    /// <summary>
    /// Overrides MeasureOverride to return a deterministic size.
    /// 覆寫 MeasureOverride 以回傳固定測試尺寸。
    /// </summary>
    /// <param name="availableSize">Available size. / 可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride([[maybe_unused]] const cppui::core::Size availableSize) -> cppui::core::Size override {
        return cppui::core::Size(80.0f, 40.0f);
    }

private:
    std::uint32_t m_paintCount = 0;
};

/// <summary>
/// Measures, arranges, and renders a UIElement into a fresh DisplayList.
/// 對元件執行 Measure、Arrange 並渲染至全新 DisplayList。
/// </summary>
/// <param name="elem">Target element pointer. / 目標元件指標。</param>
/// <param name="w">Arrange width. / 排列寬度。</param>
/// <param name="h">Arrange height. / 排列高度。</param>
static auto LayoutAndRender(cppui::core::UIElement* const elem, const float w, const float h) -> void {
    assert(elem != nullptr);
    elem->Measure(cppui::core::Size(w, h));
    elem->Arrange(cppui::core::Rect(0.0f, 0.0f, w, h));
    cppui::rendering::DisplayList dl;
    cppui::rendering::DrawingContext dc(dl);
    elem->OnRender(dc);
}

/// <summary>
/// Dispatches a pointer bubble event directly to a target element.
/// 直接對目標元件派發冒泡指標事件。
/// </summary>
/// <param name="elem">Target element. / 目標元件。</param>
/// <param name="ev">Routed event descriptor. / 路由事件描述項。</param>
/// <param name="pos">Window/local position. / 座標位置。</param>
/// <param name="button">Mouse button. / 滑鼠按鈕。</param>
/// <param name="mods">Key modifiers. / 修飾鍵。</param>
/// <param name="clickCount">Click count. / 連擊次數。</param>
/// <param name="wheelY">Vertical wheel delta. / 垂直滾輪增量。</param>
static auto SendPointer(
    cppui::core::UIElement* const elem,
    const cppui::input::RoutedEvent& ev,
    const cppui::core::Point pos,
    const cppui::pal::RawMouseButton button = cppui::pal::RawMouseButton::Left,
    const cppui::pal::KeyModifiers mods = cppui::pal::KeyModifiers::None,
    const std::int32_t clickCount = 1,
    const std::int32_t wheelY = 0
) -> void {
    cppui::input::PointerEventArgs args(ev, elem, pos, button, mods, clickCount, 0, wheelY);
    cppui::input::EventRoute route(elem);
    if (ev.GetStrategy() == cppui::input::RoutingStrategy::Direct) {
        route.DispatchDirect(ev, args);
    } else {
        route.DispatchBubble(ev, args);
    }
}

/// <summary>
/// Dispatches a keyboard KeyDown event directly to a target element.
/// 直接對目標元件派發 KeyDown 鍵盤事件。
/// </summary>
/// <param name="elem">Target element. / 目標元件。</param>
/// <param name="key">Key code. / 按鍵碼。</param>
/// <param name="mods">Key modifiers. / 修飾鍵。</param>
static auto SendKeyDown(
    cppui::core::UIElement* const elem,
    const cppui::input::Key key,
    const cppui::pal::KeyModifiers mods = cppui::pal::KeyModifiers::None
) -> void {
    cppui::input::KeyEventArgs args(cppui::input::StandardEvents::KeyDown, elem, key, 0, false, mods);
    cppui::input::EventRoute route(elem);
    route.DispatchBubble(cppui::input::StandardEvents::KeyDown, args);
}

/// <summary>
/// Verifies that invoking fn throws the specified exception type.
/// 驗證執行 fn 時會擲出指定型別之例外。
/// </summary>
/// <typeparam name="Ex">Expected exception type. / 預期例外型別。</typeparam>
/// <typeparam name="Fn">Callable type. / 可呼叫物件型別。</typeparam>
/// <param name="fn">Callable to execute. / 欲執行之函式。</param>
template <typename Ex, typename Fn>
static auto ExpectThrows(Fn&& fn) -> void {
    bool caught = false;
    try {
        fn();
    } catch (const Ex&) {
        caught = true;
    }
    assert(caught);
    (void)caught;
}

/// <summary>
/// Compares two floats with an absolute epsilon tolerance.
/// 以絕對誤差容限比較兩個浮點數。
/// </summary>
/// <param name="a">First value. / 第一個數值。</param>
/// <param name="b">Second value. / 第二個數值。</param>
/// <param name="eps">Tolerance. / 容許誤差。</param>
/// <returns>True when within epsilon. / 若在誤差內傳回 true。</returns>
COMPAT_NODISCARD static auto ApproxEq(const float a, const float b, const float eps = 0.01f) noexcept -> bool {
    return std::fabs(a - b) <= eps;
}

// -----------------------------------------------------------------------------
// 1. ToolTip & ToolTipService
// -----------------------------------------------------------------------------

/// <summary>
/// Covers ToolTip construction, theming, rendering, and ToolTipService lifecycle.
/// 覆蓋 ToolTip 建構、主題、繪製與 ToolTipService 完整生命週期。
/// </summary>
static auto TestToolTipCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace theme = cppui::theme;
    namespace app = cppui::app;

    // Default & text constructors + ApplyTheme + Render
    controls::ToolTip emptyTip;
    emptyTip.ApplyTheme(theme::Theme::Light());
    LayoutAndRender(&emptyTip, 120.0f, 32.0f);

    auto tip = std::make_shared<controls::ToolTip>("Helpful hint");
    assert(tip->GetContentText() == "Helpful hint");
    assert(!tip->IsHitTestVisible());
    LayoutAndRender(tip.get(), 140.0f, 28.0f);

    // Null argument Fail-Fast guards
    ExpectThrows<std::invalid_argument>([]() -> void {
        controls::ToolTipService::SetToolTip(nullptr, "hint");
    });
    ExpectThrows<std::invalid_argument>([&tip]() -> void {
        controls::ToolTipService::SetToolTip(nullptr, tip);
    });
    assert(controls::ToolTipService::GetToolTip(nullptr) == nullptr);
    controls::ToolTipService::ShowToolTip(nullptr);
    controls::ToolTipService::HideToolTip(nullptr);

    // Host inside a Form so OverlayLayer resolves cleanly
    auto form = std::make_shared<app::Form>();
    form->SetFormSize(640, 480);
    auto btn = std::make_shared<controls::Button>("Hover Me");
    btn->SetWidth(100.0f);
    btn->SetHeight(30.0f);
    form->SetContent(btn);
    form->Measure(core::Size(640.0f, 480.0f));
    form->Arrange(core::Rect(0.0f, 0.0f, 640.0f, 480.0f));

    // Unregistered element queries are safe no-ops
    assert(controls::ToolTipService::GetToolTip(btn.get()) == nullptr);
    controls::ToolTipService::ShowToolTip(btn.get());
    controls::ToolTipService::HideToolTip(btn.get());

    // Attach plain-text tooltip
    controls::ToolTipService::SetToolTip(btn.get(), "Click to confirm");
    const auto attached = controls::ToolTipService::GetToolTip(btn.get());
    assert(attached != nullptr);
    assert(attached->GetContentText() == "Click to confirm");

    // Hover lifecycle via pointer events
    SendPointer(btn.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 1);

    SendPointer(btn.get(), input::StandardEvents::PointerExited, core::Point(200.0f, 200.0f));
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    SendPointer(btn.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 1);
    SendPointer(btn.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    // Explicit Show / Hide APIs
    controls::ToolTipService::ShowToolTip(btn.get());
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 1);
    controls::ToolTipService::HideToolTip(btn.get());
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    // Replace with custom ToolTip then clear with nullptr
    controls::ToolTipService::SetToolTip(btn.get(), tip);
    assert(controls::ToolTipService::GetToolTip(btn.get()) == tip);
    controls::ToolTipService::ShowToolTip(btn.get());
    controls::ToolTipService::SetToolTip(btn.get(), std::shared_ptr<controls::ToolTip>{});
    assert(controls::ToolTipService::GetToolTip(btn.get()) == nullptr);
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    compat::println("  [PASS] ToolTip & ToolTipService coverage");
}

// -----------------------------------------------------------------------------
// 2. ProgressBar
// -----------------------------------------------------------------------------

/// <summary>
/// Covers ProgressBar range clamping, stepping, orientations, indeterminate mode, rendering, and theming.
/// 覆蓋 ProgressBar 範圍夾限、步進、方向、未定態、繪製與主題套用。
/// </summary>
static auto TestProgressBarCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    controls::ProgressBar pb;
    float lastVal = -1.0f;
    std::uint32_t changeCount = 0;
    pb.OnValueChanged([&lastVal, &changeCount](const float v) -> void {
        lastVal = v;
        ++changeCount;
    });

    // Empty bounds early return
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        pb.OnRender(dc);
    }

    // Value clamping & unchanged no-op
    pb.SetValue(50.0f);
    assert(ApproxEq(pb.GetValue(), 50.0f));
    assert(ApproxEq(lastVal, 50.0f));
    assert(changeCount == 1);
    pb.SetValue(50.0f);
    assert(changeCount == 1);
    pb.SetValue(150.0f);
    assert(ApproxEq(pb.GetValue(), 100.0f));
    pb.SetValue(-20.0f);
    assert(ApproxEq(pb.GetValue(), 0.0f));

    // Step and Increment
    pb.SetStep(15.0f);
    assert(ApproxEq(pb.GetStep(), 15.0f));
    pb.PerformStep();
    assert(ApproxEq(pb.GetValue(), 15.0f));
    pb.Increment(25.0f);
    assert(ApproxEq(pb.GetValue(), 40.0f));

    // Horizontal determinate render (rounded + square + zero fill + no border)
    LayoutAndRender(&pb, 200.0f, 20.0f);
    pb.SetCornerRadius(0.0f);
    pb.SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(&pb, 200.0f, 20.0f);
    pb.SetValue(0.0f);
    LayoutAndRender(&pb, 200.0f, 20.0f);

    // Min/Max cross-clamping (min > max, max < min, zero range)
    pb.SetValue(60.0f);
    pb.SetMinimum(80.0f);
    assert(ApproxEq(pb.GetMinimum(), 80.0f));
    assert(ApproxEq(pb.GetValue(), 80.0f));
    pb.SetMinimum(120.0f);
    assert(ApproxEq(pb.GetMaximum(), 120.0f));
    assert(ApproxEq(pb.GetValue(), 120.0f));
    LayoutAndRender(&pb, 200.0f, 20.0f); // range == 0 branch
    pb.SetMaximum(50.0f);
    assert(ApproxEq(pb.GetMinimum(), 50.0f));
    assert(ApproxEq(pb.GetMaximum(), 50.0f));
    pb.SetMinimum(0.0f);
    pb.SetMaximum(100.0f);
    pb.SetValue(45.0f);

    // Indeterminate Horizontal & Vertical
    pb.SetIndeterminate(true);
    pb.SetIndeterminate(true);
    assert(pb.IsIndeterminate());
    pb.SetCornerRadius(4.0f);
    pb.SetBorderBrush(core::Color(200, 200, 200, 255));
    LayoutAndRender(&pb, 200.0f, 20.0f);

    pb.SetOrientation(layout::Orientation::Vertical);
    pb.SetOrientation(layout::Orientation::Vertical);
    assert(pb.GetOrientation() == layout::Orientation::Vertical);
    LayoutAndRender(&pb, 24.0f, 160.0f);

    // Determinate Vertical
    pb.SetIndeterminate(false);
    pb.SetCornerRadius(0.0f);
    LayoutAndRender(&pb, 24.0f, 160.0f);

    // ApplyTheme: default vs explicit background & border
    pb.ApplyTheme(theme::Theme::Light());
    pb.SetBackground(core::Color(10, 20, 30, 255));
    pb.SetBorderBrush(core::Color(40, 50, 60, 255));
    pb.ApplyTheme(theme::Theme::Dark());

    (void)lastVal;
    (void)changeCount;
    compat::println("  [PASS] ProgressBar coverage");
}

// -----------------------------------------------------------------------------
// 3. Slider
// -----------------------------------------------------------------------------

/// <summary>
/// Covers Slider dragging, keyboard stepping, min/max clamping, orientations, rendering, and theming.
/// 覆蓋 Slider 拖曳、鍵盤步進、上下限夾限、方向切換、繪製與主題套用。
/// </summary>
static auto TestSliderCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    // Constructor with inverted max < min
    controls::Slider inverted(10.0f, 5.0f, 7.0f);
    assert(ApproxEq(inverted.GetMinimum(), 10.0f));
    assert(ApproxEq(inverted.GetMaximum(), 10.0f));
    assert(ApproxEq(inverted.GetValue(), 10.0f));

    controls::Slider slider(0.0f, 100.0f, 50.0f);
    std::uint32_t changed = 0;
    float lastVal = -1.0f;
    slider.OnValueChanged([&changed, &lastVal](const float v) -> void {
        ++changed;
        lastVal = v;
    });

    // Empty bounds render & UpdateValueFromPosition early return
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        slider.OnRender(dc);
    }
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(50.0f, 12.0f));
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(50.0f, 12.0f));

    slider.SetSmallChange(2.0f);
    slider.SetLargeChange(20.0f);
    assert(ApproxEq(slider.GetSmallChange(), 2.0f));
    assert(ApproxEq(slider.GetLargeChange(), 20.0f));

    // Arrange Horizontal
    LayoutAndRender(&slider, 200.0f, 30.0f);

    // Hover & drag lifecycle (Horizontal)
    SendPointer(&slider, input::StandardEvents::PointerEntered, core::Point(10.0f, 15.0f));
    LayoutAndRender(&slider, 200.0f, 30.0f); // hovered branch

    // Non-left button press ignored
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(100.0f, 15.0f), pal::RawMouseButton::Right);
    // Pointer move while not dragging ignored
    SendPointer(&slider, input::StandardEvents::PointerMoved, core::Point(120.0f, 15.0f));
    // Release while not dragging ignored
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(120.0f, 15.0f));

    // Left press, move, release
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(150.0f, 15.0f), pal::RawMouseButton::Left);
    LayoutAndRender(&slider, 200.0f, 30.0f); // dragging + focused branch
    SendPointer(&slider, input::StandardEvents::PointerMoved, core::Point(180.0f, 15.0f));
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(180.0f, 15.0f), pal::RawMouseButton::Right); // ignored
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(180.0f, 15.0f), pal::RawMouseButton::Left);
    SendPointer(&slider, input::StandardEvents::PointerExited, core::Point(300.0f, 300.0f));
    assert(changed > 0);
    assert(lastVal > 50.0f);

    // Keyboard navigation
    slider.SetValue(50.0f);
    SendKeyDown(&slider, input::Key::Right);
    assert(ApproxEq(slider.GetValue(), 52.0f));
    SendKeyDown(&slider, input::Key::Up);
    assert(ApproxEq(slider.GetValue(), 54.0f));
    SendKeyDown(&slider, input::Key::Left);
    assert(ApproxEq(slider.GetValue(), 52.0f));
    SendKeyDown(&slider, input::Key::Down);
    assert(ApproxEq(slider.GetValue(), 50.0f));
    SendKeyDown(&slider, input::Key::PageUp);
    assert(ApproxEq(slider.GetValue(), 70.0f));
    SendKeyDown(&slider, input::Key::PageDown);
    assert(ApproxEq(slider.GetValue(), 50.0f));
    SendKeyDown(&slider, input::Key::Home);
    assert(ApproxEq(slider.GetValue(), 0.0f));
    LayoutAndRender(&slider, 200.0f, 30.0f); // activeW == 0 branch
    SendKeyDown(&slider, input::Key::End);
    assert(ApproxEq(slider.GetValue(), 100.0f));
    SendKeyDown(&slider, input::Key::A); // unhandled key
    assert(ApproxEq(slider.GetValue(), 100.0f));

    // Vertical orientation + drag + render
    slider.SetOrientation(layout::Orientation::Vertical);
    slider.SetOrientation(layout::Orientation::Vertical);
    assert(slider.GetOrientation() == layout::Orientation::Vertical);
    LayoutAndRender(&slider, 30.0f, 200.0f);
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(15.0f, 100.0f));
    SendPointer(&slider, input::StandardEvents::PointerMoved, core::Point(15.0f, 40.0f));
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(15.0f, 40.0f));
    slider.SetValue(0.0f);
    LayoutAndRender(&slider, 30.0f, 200.0f);

    // Zero-range guard & min/max cross-clamping
    slider.SetMinimum(150.0f);
    assert(ApproxEq(slider.GetMaximum(), 150.0f));
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(15.0f, 50.0f));
    SendPointer(&slider, input::StandardEvents::PointerReleased, core::Point(15.0f, 50.0f));
    LayoutAndRender(&slider, 30.0f, 200.0f);
    slider.SetMaximum(50.0f);
    assert(ApproxEq(slider.GetMinimum(), 50.0f));

    // Disabled element ignores pointer and keyboard
    slider.SetEnabled(false);
    SendPointer(&slider, input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    SendPointer(&slider, input::StandardEvents::PointerExited, core::Point(10.0f, 10.0f));
    SendPointer(&slider, input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    SendKeyDown(&slider, input::Key::Right);

    slider.ApplyTheme(theme::Theme::Light());
    input::FocusManager::Get().ClearFocus();
    (void)changed;
    (void)lastVal;
    compat::println("  [PASS] Slider coverage");
}

// -----------------------------------------------------------------------------
// 4. DataGrid
// -----------------------------------------------------------------------------

/// <summary>
/// Covers DataGrid column sizing, sorting, selection, scrolling, keyboard/pointer events, rendering, and Fail-Fast checks.
/// 覆蓋 DataGrid 欄寬計算、排序、選取、捲動、鍵盤/滑鼠事件、繪製與例外防護。
/// </summary>
static auto TestDataGridCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    controls::DataGrid grid;

    // Empty bounds / empty columns render
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        grid.OnRender(dc);
    }
    LayoutAndRender(&grid, 400.0f, 200.0f);

    // Key events on empty rows
    SendKeyDown(&grid, input::Key::Down);
    SendKeyDown(&grid, input::Key::Up);

    // Fail-Fast exceptions
    ExpectThrows<std::out_of_range>([&grid]() -> void { static_cast<void>(grid.GetColumn(0)); });
    ExpectThrows<std::out_of_range>([&grid]() -> void {
        const controls::DataGrid& cg = grid;
        static_cast<void>(cg.GetColumn(0));
    });
    ExpectThrows<std::out_of_range>([&grid]() -> void { grid.SetCellValue(0, 0, "x"); });
    ExpectThrows<std::out_of_range>([&grid]() -> void { static_cast<void>(grid.GetCellValue(0, 0)); });
    ExpectThrows<std::out_of_range>([&grid]() -> void { grid.SetSelectedIndex(-2); });
    ExpectThrows<std::out_of_range>([&grid]() -> void { grid.SetSelectedIndex(0); });
    ExpectThrows<std::out_of_range>([&grid]() -> void { grid.SortByColumn(0); });
    ExpectThrows<std::invalid_argument>([&grid]() -> void { grid.SetHeaderHeight(0.0f); });
    ExpectThrows<std::invalid_argument>([&grid]() -> void { grid.SetRowHeight(-1.0f); });

    // Columns: Pixel, Auto, Star(2), Star(0 -> defaults to 1)
    grid.AddColumn("ID", controls::DataGridLength::Pixel(60.0f));
    grid.AddColumn("Name", controls::DataGridLength::Star(2.0f));
    grid.AddColumn("Department", controls::DataGridLength::Auto());
    grid.AddColumn("Note", controls::DataGridLength::Star(0.0f));
    grid.GetColumn(0).sortDirection = controls::DataGridSortDirection::None;
    const controls::DataGrid& cgrid = grid;
    assert(cgrid.GetColumn(1).header == "Name");

    // Rows including a short row
    grid.AddRow({ "1", "Charlie", "Eng", "OK" });
    grid.AddRow({ "2", "Alice", "Ops" });
    grid.AddRow({ "3", "Bob", "Design", "Note" });
    for (std::uint32_t i = 0; i < 15; ++i) {
        grid.AddRow({ std::to_string(10 + i), "User" + std::to_string(i), "QA", "Pass" });
    }

    // SetCellValue extending a short row + out-of-range col read
    ExpectThrows<std::out_of_range>([&grid]() -> void { static_cast<void>(grid.GetCellValue(1, 5)); });
    grid.SetCellValue(1, 3, "Extended");
    assert(grid.GetCellValue(1, 3) == "Extended");

    // Property setters (changed & unchanged)
    grid.SetHeaderHeight(30.0f);
    grid.SetHeaderHeight(30.0f);
    grid.SetRowHeight(22.0f);
    grid.SetRowHeight(22.0f);
    grid.SetAlternatingRowBackground(false);
    grid.SetAlternatingRowBackground(false);
    grid.SetAlternatingRowBackground(true);
    assert(grid.IsAlternatingRowBackground());

    std::int32_t lastSel = -99;
    grid.OnSelectedIndexChanged([&lastSel](const std::int32_t idx) -> void { lastSel = idx; });
    std::size_t lastSortCol = 999;
    controls::DataGridSortDirection lastSortDir = controls::DataGridSortDirection::None;
    grid.OnSort([&lastSortCol, &lastSortDir](const std::size_t c, const controls::DataGridSortDirection d) -> void {
        lastSortCol = c;
        lastSortDir = d;
    });

    // Layout & render (normal, zebra, ascending, descending, narrow remainingWidth==0)
    LayoutAndRender(&grid, 450.0f, 180.0f);
    grid.SortByColumn(1);
    assert(lastSortCol == 1);
    assert(lastSortDir == controls::DataGridSortDirection::Ascending);
    grid.SetSelectedIndex(1);
    grid.SetSelectedIndex(1);
    assert(lastSel == 1);
    LayoutAndRender(&grid, 450.0f, 180.0f);

    grid.SortByColumn(1);
    assert(lastSortDir == controls::DataGridSortDirection::Descending);
    LayoutAndRender(&grid, 100.0f, 180.0f); // remainingWidth == 0 fallback (80px per star col)

    // Render edge cases: contentH <= 0 and dataH <= 0 and border alpha == 0
    grid.SetPadding(core::Thickness(50.0f));
    LayoutAndRender(&grid, 80.0f, 80.0f);
    grid.SetPadding(core::Thickness(0.0f));
    LayoutAndRender(&grid, 400.0f, 20.0f); // dataH <= 0
    grid.SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(&grid, 400.0f, 180.0f);

    // Restore border & test pointer header click (sort), data click (select), wheel
    grid.SetBorderBrush(core::Color(100, 100, 100, 255));
    LayoutAndRender(&grid, 450.0f, 180.0f);

    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f), pal::RawMouseButton::Right);
    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left); // sort col 0
    assert(lastSortCol == 0);
    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(80.0f, 10.0f), pal::RawMouseButton::Left); // sort col 1
    assert(lastSortCol == 1);
    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(449.0f, 10.0f), pal::RawMouseButton::Left);
    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(50.0f, 60.0f), pal::RawMouseButton::Left); // select row
    SendPointer(&grid, input::StandardEvents::PointerWheel, core::Point(50.0f, 60.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 0);
    SendPointer(&grid, input::StandardEvents::PointerWheel, core::Point(50.0f, 60.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    assert(grid.GetScrollOffset() > 0.0f);
    grid.SetScrollOffset(-10.0f);
    assert(ApproxEq(grid.GetScrollOffset(), 0.0f));
    grid.SetScrollOffset(0.0f);
    grid.SetScrollOffset(10000.0f);
    LayoutAndRender(&grid, 450.0f, 180.0f); // clamps m_scrollOffset and skips offscreen rows

    // Keyboard Up / Down navigation
    grid.SetSelectedIndex(-1);
    SendKeyDown(&grid, input::Key::Up);
    assert(grid.GetSelectedIndex() == 0);
    SendKeyDown(&grid, input::Key::Up); // stays at 0
    assert(grid.GetSelectedIndex() == 0);
    SendKeyDown(&grid, input::Key::Down);
    assert(grid.GetSelectedIndex() == 1);
    grid.SetSelectedIndex(-1);
    SendKeyDown(&grid, input::Key::Down);
    assert(grid.GetSelectedIndex() == 0);
    grid.SetSelectedIndex(static_cast<std::int32_t>(grid.GetRowCount() - 1));
    SendKeyDown(&grid, input::Key::Down); // stays at last
    SendKeyDown(&grid, input::Key::A);

    // Disabled ignores pointer/wheel/key
    grid.SetEnabled(false);
    SendPointer(&grid, input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    SendPointer(&grid, input::StandardEvents::PointerWheel, core::Point(10.0f, 10.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    SendKeyDown(&grid, input::Key::Up);

    // Extra DataGrid branch coverage: fresh ApplyTheme (default border), header/row miss clicks,
    // Up when selectedIndex > 0, zero-height render, zero-thickness border, contentW <= 0, non-alternating
    {
        controls::DataGrid freshGrid;
        freshGrid.ApplyTheme(theme::Theme::Light());
        freshGrid.AddColumn("C0", controls::DataGridLength::Pixel(60.0f));
        freshGrid.AddRow({ "R0" });
        freshGrid.AddRow({ "R1" });
        freshGrid.AddRow({ "R2" });
        freshGrid.SetAlternatingRowBackground(false);
        freshGrid.SetBorderThickness(0.0f);
        LayoutAndRender(&freshGrid, 200.0f, 120.0f);

        freshGrid.SetSelectedIndex(2);
        SendKeyDown(&freshGrid, input::Key::Up);
        assert(freshGrid.GetSelectedIndex() == 1);

        // PointerPressed above padding, beyond last column, and below last row
        freshGrid.SetPadding(core::Thickness(12.0f));
        SendPointer(&freshGrid, input::StandardEvents::PointerPressed, core::Point(5.0f, 2.0f), pal::RawMouseButton::Left);
        SendPointer(&freshGrid, input::StandardEvents::PointerPressed, core::Point(190.0f, 20.0f), pal::RawMouseButton::Left);
        SendPointer(&freshGrid, input::StandardEvents::PointerPressed, core::Point(20.0f, 500.0f), pal::RawMouseButton::Left);

        // Zero-height render & contentW <= 0 with contentH > 0
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        freshGrid.Arrange(core::Rect(0.0f, 0.0f, 100.0f, 0.0f));
        freshGrid.OnRender(dc);
        freshGrid.SetPadding(core::Thickness(60.0f, 0.0f, 60.0f, 0.0f));
        freshGrid.Arrange(core::Rect(0.0f, 0.0f, 80.0f, 100.0f));
        freshGrid.OnRender(dc);

        // Fractional scroll skips clipped top/bottom rows
        freshGrid.SetPadding(core::Thickness(0.0f));
        freshGrid.AddRow({ "R3" });
        freshGrid.AddRow({ "R4" });
        freshGrid.AddRow({ "R5" });
        freshGrid.SetRowHeight(20.0f);
        freshGrid.SetScrollOffset(30.0f);
        freshGrid.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 70.0f));
        freshGrid.OnRender(dc);
    }

    // ApplyTheme default & explicit
    grid.ApplyTheme(theme::Theme::Light());
    grid.SetBackground(core::Color(15, 20, 25, 255));
    grid.SetBorderBrush(core::Color(35, 40, 45, 255));
    grid.SetForeground(core::Color(230, 235, 240, 255));
    grid.ApplyTheme(theme::Theme::Dark());

    // ClearRows resets selection and scroll
    grid.ClearRows();
    assert(grid.GetRowCount() == 0);
    assert(grid.GetSelectedIndex() == -1);
    assert(ApproxEq(grid.GetScrollOffset(), 0.0f));

    (void)lastSel;
    (void)lastSortCol;
    (void)lastSortDir;
    input::FocusManager::Get().ClearFocus();
    compat::println("  [PASS] DataGrid coverage");
}

// -----------------------------------------------------------------------------
// 5. TreeView & TreeViewItem
// -----------------------------------------------------------------------------

/// <summary>
/// Covers TreeViewItem manipulation, lazy loading, TreeView navigation, rendering, and Fail-Fast checks.
/// 覆蓋 TreeViewItem 操作、延遲載入、TreeView 導航、繪製與參數防護。
/// </summary>
static auto TestTreeViewCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    // TreeViewItem direct coverage
    controls::TreeViewItem defaultItem;
    defaultItem.SetText("Root");
    assert(defaultItem.GetText() == "Root");
    ExpectThrows<std::invalid_argument>([&defaultItem]() -> void {
        defaultItem.AddItem(std::shared_ptr<controls::TreeViewItem>{});
    });
    const auto c1 = defaultItem.AddItem("Child 1");
    assert(c1->GetParent() == &defaultItem);
    defaultItem.RemoveItem(std::shared_ptr<controls::TreeViewItem>{});
    defaultItem.RemoveItem(std::make_shared<controls::TreeViewItem>("Missing"));
    defaultItem.RemoveItem(c1);
    assert(c1->GetParent() == nullptr);
    const auto c2 = defaultItem.AddItem("Child 2");
    defaultItem.ClearItems();
    assert(c2->GetParent() == nullptr);

    // TreeView setup & Fail-Fast
    controls::TreeView tree;
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        tree.OnRender(dc);
    }
    SendKeyDown(&tree, input::Key::Down); // empty tree

    ExpectThrows<std::invalid_argument>([&tree]() -> void {
        tree.AddRootItem(std::shared_ptr<controls::TreeViewItem>{});
    });
    ExpectThrows<std::invalid_argument>([&tree]() -> void { tree.SetItemHeight(0.0f); });
    ExpectThrows<std::invalid_argument>([&tree]() -> void { tree.SetIndentWidth(-2.0f); });

    tree.SetItemHeight(24.0f);
    tree.SetItemHeight(26.0f);
    tree.SetIndentWidth(20.0f);
    tree.SetIndentWidth(18.0f);

    controls::TreeViewItem* lastSel = nullptr;
    tree.OnSelectedItemChanged([&lastSel](controls::TreeViewItem* const it) -> void { lastSel = it; });

    const auto rootA = tree.AddRootItem("Folder A");
    const auto childA1 = rootA->AddItem("File A1");
    const auto childA2 = rootA->AddItem("File A2");
    std::uint32_t lazyCalls = 0;
    const auto rootLazy = tree.AddRootItem("Lazy Node");
    rootLazy->SetExpandingHandler([&lazyCalls](controls::TreeViewItem& self) -> void {
        ++lazyCalls;
        static_cast<void>(self.AddItem("Loaded Child"));
    });
    const auto rootLeaf = tree.AddRootItem("Leaf");
    for (std::uint32_t i = 0; i < 12; ++i) {
        static_cast<void>(tree.AddRootItem("Extra " + std::to_string(i)));
    }

    // RemoveRootItem edge cases
    const auto tempRoot = tree.AddRootItem("Temp");
    tree.SetSelectedItem(tempRoot.get());
    tree.SetSelectedItem(tempRoot.get());
    tree.RemoveRootItem(std::shared_ptr<controls::TreeViewItem>{});
    tree.RemoveRootItem(std::make_shared<controls::TreeViewItem>("NotInTree"));
    tree.RemoveRootItem(tempRoot);
    assert(tree.GetSelectedItem() == nullptr);

    // Arrange & Render with rounded corners, square corners, no border, contentW/H <= 0
    LayoutAndRender(&tree, 260.0f, 120.0f);
    tree.SetCornerRadius(0.0f);
    tree.SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(&tree, 260.0f, 120.0f);
    tree.SetPadding(core::Thickness(50.0f));
    LayoutAndRender(&tree, 60.0f, 60.0f);
    tree.SetPadding(core::Thickness(2.0f));
    tree.SetBorderBrush(core::Color(90, 95, 105, 255));
    LayoutAndRender(&tree, 260.0f, 120.0f);

    // Pointer click on expander arrow of rootA (expands)
    SendPointer(&tree, input::StandardEvents::PointerPressed, core::Point(6.0f, 10.0f), pal::RawMouseButton::Right);
    SendPointer(&tree, input::StandardEvents::PointerPressed, core::Point(6.0f, 10.0f), pal::RawMouseButton::Left);
    assert(rootA->IsExpanded());
    // Pointer click on label of childA1 (selects)
    SendPointer(&tree, input::StandardEvents::PointerPressed, core::Point(80.0f, 36.0f), pal::RawMouseButton::Left);
    assert(tree.GetSelectedItem() == childA1.get());
    assert(lastSel == childA1.get());
    // Render expanded & selected slice
    LayoutAndRender(&tree, 260.0f, 120.0f);

    // Wheel scrolling
    SendPointer(&tree, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 0);
    SendPointer(&tree, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    assert(tree.GetScrollOffset() > 0.0f);
    tree.SetScrollOffset(-5.0f);
    assert(ApproxEq(tree.GetScrollOffset(), 0.0f));
    tree.SetScrollOffset(0.0f);
    tree.SetScrollOffset(5000.0f);
    LayoutAndRender(&tree, 260.0f, 120.0f);
    tree.SetScrollOffset(0.0f);

    // Keyboard navigation: Up, Down, Right (expand + enter child), Left (collapse + goto parent)
    tree.SetSelectedItem(nullptr);
    SendKeyDown(&tree, input::Key::Up);
    assert(tree.GetSelectedItem() == rootA.get());
    SendKeyDown(&tree, input::Key::Up); // index 0 stays
    tree.SetSelectedItem(nullptr);
    SendKeyDown(&tree, input::Key::Down);
    assert(tree.GetSelectedItem() == rootA.get());
    SendKeyDown(&tree, input::Key::Down);
    assert(tree.GetSelectedItem() == childA1.get());
    SendKeyDown(&tree, input::Key::Left); // moves to parent rootA
    assert(tree.GetSelectedItem() == rootA.get());
    SendKeyDown(&tree, input::Key::Left); // collapses rootA
    assert(!rootA->IsExpanded());
    SendKeyDown(&tree, input::Key::Right); // expands rootA
    assert(rootA->IsExpanded());
    SendKeyDown(&tree, input::Key::Right); // moves to first child childA1
    assert(tree.GetSelectedItem() == childA1.get());

    // Lazy load via Right arrow on rootLazy (triggers once even on re-expand)
    tree.SetSelectedItem(rootLazy.get());
    SendKeyDown(&tree, input::Key::Right);
    assert(rootLazy->IsExpanded());
    assert(lazyCalls == 1);
    rootLazy->SetExpanded(false);
    rootLazy->SetExpanded(false);
    rootLazy->SetExpanded(true);
    assert(lazyCalls == 1);

    // Leaf node navigation & unhandled key
    tree.SetSelectedItem(rootLeaf.get());
    SendKeyDown(&tree, input::Key::Right);
    SendKeyDown(&tree, input::Key::Left);
    SendKeyDown(&tree, input::Key::A);

    // Disabled ignores pointer, wheel, key
    tree.SetEnabled(false);
    SendPointer(&tree, input::StandardEvents::PointerPressed, core::Point(6.0f, 10.0f));
    SendPointer(&tree, input::StandardEvents::PointerWheel, core::Point(6.0f, 10.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    SendKeyDown(&tree, input::Key::Down);

    // Extra TreeView branch coverage: fresh ApplyTheme (default border), Up when currentIndex > 0,
    // click above padding / below items / on leaf arrow zone / on lazy-only arrow zone,
    // Right on expanded childless node, zero-height / zero-border-thickness / contentW <= 0 renders
    {
        controls::TreeView freshTree;
        freshTree.ApplyTheme(theme::Theme::Light());
        const auto r0 = freshTree.AddRootItem("R0");
        const auto r1 = freshTree.AddRootItem("R1");
        const auto rLazyOnly = freshTree.AddRootItem("LazyOnly");
        rLazyOnly->SetExpandingHandler([](controls::TreeViewItem&) -> void {
            // Intentionally adds zero children
        });
        const auto rUnselected = freshTree.AddRootItem("Unselected");
        freshTree.RemoveRootItem(rUnselected);

        freshTree.SetSelectedItem(r1.get());
        SendKeyDown(&freshTree, input::Key::Up);
        assert(freshTree.GetSelectedItem() == r0.get());
        (void)r0;

        // Right on expanded empty lazy node
        freshTree.SetSelectedItem(rLazyOnly.get());
        SendKeyDown(&freshTree, input::Key::Right);
        assert(rLazyOnly->IsExpanded());
        SendKeyDown(&freshTree, input::Key::Right); // expanded, no children

        // Clicks: above padding (relY < 0), below items, leaf arrow zone, lazy-only arrow zone
        freshTree.SetPadding(core::Thickness(12.0f));
        LayoutAndRender(&freshTree, 200.0f, 200.0f);
        SendPointer(&freshTree, input::StandardEvents::PointerPressed, core::Point(20.0f, 2.0f), pal::RawMouseButton::Left);
        SendPointer(&freshTree, input::StandardEvents::PointerPressed, core::Point(20.0f, 195.0f), pal::RawMouseButton::Left);
        SendPointer(&freshTree, input::StandardEvents::PointerPressed, core::Point(16.0f, 18.0f), pal::RawMouseButton::Left); // leaf arrow zone
        assert(freshTree.GetSelectedItem() == r0.get());
        SendPointer(&freshTree, input::StandardEvents::PointerPressed, core::Point(16.0f, 12.0f + freshTree.GetItemHeight() * 2.0f + 6.0f), pal::RawMouseButton::Left); // lazy-only arrow zone

        // Border thickness 0, zero-height bounds, contentW <= 0 with contentH > 0, clipped row skip
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        freshTree.SetBorderThickness(0.0f);
        freshTree.SetPadding(core::Thickness(0.0f));
        freshTree.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));
        freshTree.OnRender(dc);
        freshTree.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 0.0f));
        freshTree.OnRender(dc);
        freshTree.SetPadding(core::Thickness(60.0f, 0.0f, 60.0f, 0.0f));
        freshTree.Arrange(core::Rect(0.0f, 0.0f, 80.0f, 100.0f));
        freshTree.OnRender(dc);
        freshTree.SetPadding(core::Thickness(0.0f));
        for (std::uint32_t k = 0; k < 6; ++k) {
            static_cast<void>(freshTree.AddRootItem("Tail " + std::to_string(k)));
        }
        freshTree.SetScrollOffset(30.0f);
        freshTree.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 50.0f));
        freshTree.OnRender(dc);
    }

    // ApplyTheme default & explicit
    tree.ApplyTheme(theme::Theme::Light());
    tree.SetBackground(core::Color(10, 15, 20, 255));
    tree.SetBorderBrush(core::Color(30, 35, 40, 255));
    tree.SetForeground(core::Color(220, 225, 230, 255));
    tree.ApplyTheme(theme::Theme::Dark());

    tree.ClearItems();
    assert(tree.GetItems().empty());
    assert(tree.GetSelectedItem() == nullptr);

    (void)childA2;
    (void)lastSel;
    (void)lazyCalls;
    input::FocusManager::Get().ClearFocus();
    compat::println("  [PASS] TreeView & TreeViewItem coverage");
}

// -----------------------------------------------------------------------------
// 6. MenuItem & ContextMenu
// -----------------------------------------------------------------------------

/// <summary>
/// Covers MenuItem submenu/shortcut/command/rendering and ContextMenu & ContextMenuService.
/// 覆蓋 MenuItem 子選單/快捷鍵/命令/繪製與 ContextMenu / ContextMenuService。
/// </summary>
static auto TestMenuItemAndContextMenuCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace app = cppui::app;

    controls::MenuItem emptyItem;
    LayoutAndRender(&emptyItem, 160.0f, 28.0f);

    auto parentItem = std::make_shared<controls::MenuItem>("File");
    parentItem->SetHeader("File Menu");
    parentItem->SetInputGestureText("Ctrl+F");
    assert(parentItem->GetHeader() == "File Menu");
    assert(parentItem->GetInputGestureText() == "Ctrl+F");

    // Open/Close submenu no-op when empty
    parentItem->OpenSubmenu();
    parentItem->CloseSubmenu();

    // Null guard & remove edge cases
    ExpectThrows<std::invalid_argument>([&parentItem]() -> void {
        parentItem->AddMenuItem(std::shared_ptr<controls::MenuItem>{});
    });
    auto sub1 = std::make_shared<controls::MenuItem>("Open");
    sub1->SetInputGestureText("Ctrl+O");
    auto sub2 = std::make_shared<controls::MenuItem>("Save");
    parentItem->AddMenuItem(sub1);
    parentItem->AddMenuItem(sub2);
    parentItem->RemoveMenuItem(std::shared_ptr<controls::MenuItem>{});
    parentItem->RemoveMenuItem(std::make_shared<controls::MenuItem>("Ghost"));
    parentItem->RemoveMenuItem(sub2);
    assert(parentItem->GetSubmenuItems().size() == 1);

    // Command & click handler on leaf item
    auto cmd = std::make_shared<TestCommand>(true);
    sub1->SetCommand(cmd);
    assert(sub1->GetCommand() == cmd);
    std::uint32_t clicks = 0;
    sub1->AddClickHandler(nullptr);
    sub1->AddClickHandler([&clicks](controls::MenuItem&) -> void { ++clicks; });

    // Highlight & render both states (with submenu and leaf with gesture)
    parentItem->SetHighlighted(true);
    parentItem->SetHighlighted(true);
    assert(parentItem->IsHighlighted());
    LayoutAndRender(parentItem.get(), 200.0f, 28.0f);
    parentItem->SetHighlighted(false);
    LayoutAndRender(parentItem.get(), 200.0f, 28.0f);
    LayoutAndRender(sub1.get(), 180.0f, 28.0f);

    // Pointer hover & press on submenu item (opens submenu popup)
    SendPointer(parentItem.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    SendPointer(parentItem.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    SendPointer(parentItem.get(), input::StandardEvents::PointerExited, core::Point(200.0f, 200.0f));
    parentItem->CloseSubmenu();

    // Pointer press on leaf item executes handler & command
    SendPointer(sub1.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    assert(clicks == 1);
    assert(cmd->GetExecuteCount() == 1);

    // ContextMenu & ContextMenuService
    auto form = std::make_shared<app::Form>();
    form->SetFormSize(640, 480);
    auto host = std::make_shared<controls::Button>("Right Click");
    form->SetContent(host);
    form->Measure(core::Size(640.0f, 480.0f));
    form->Arrange(core::Rect(0.0f, 0.0f, 640.0f, 480.0f));

    auto menu = std::make_shared<controls::ContextMenu>();
    ExpectThrows<std::invalid_argument>([&menu]() -> void {
        menu->AddMenuItem(std::shared_ptr<controls::MenuItem>{});
    });
    auto mLeaf = std::make_shared<controls::MenuItem>("Action");
    menu->AddMenuItem(mLeaf);
    menu->AddMenuItem(std::make_shared<controls::MenuItem>("Other"));
    assert(menu->GetMenuItemCount() == 2);
    assert(menu->GetMenuItem(0) == mLeaf);
    assert(menu->GetMenuItem(99) == nullptr);

    menu->RemoveMenuItem(std::shared_ptr<controls::MenuItem>{});
    menu->RemoveMenuItem(std::make_shared<controls::MenuItem>("Missing"));
    menu->RemoveMenuItem(menu->GetMenuItem(1));
    assert(menu->GetMenuItemCount() == 1);

    // ContextMenuService guards & attachment
    ExpectThrows<std::invalid_argument>([&menu]() -> void {
        controls::ContextMenuService::SetContextMenu(nullptr, menu);
    });
    assert(controls::ContextMenuService::GetContextMenu(nullptr) == nullptr);
    assert(controls::ContextMenuService::GetContextMenu(host.get()) == nullptr);

    controls::ContextMenuService::SetContextMenu(host.get(), menu);
    assert(controls::ContextMenuService::GetContextMenu(host.get()) == menu);

    // Left-click release does not open; right-click release opens
    SendPointer(host.get(), input::StandardEvents::PointerReleased, core::Point(20.0f, 20.0f), pal::RawMouseButton::Left);
    assert(!menu->IsOpen());
    SendPointer(host.get(), input::StandardEvents::PointerReleased, core::Point(20.0f, 20.0f), pal::RawMouseButton::Right);
    assert(menu->IsOpen());

    // Clicking leaf inside ContextMenu closes owning Popup
    mLeaf->TriggerClick();
    assert(!menu->IsOpen());

    menu->Show(host.get(), core::Point(10.0f, 10.0f));
    assert(menu->IsOpen());
    menu->Close();
    assert(!menu->IsOpen());

    menu->ClearMenuItems();
    assert(menu->GetMenuItemCount() == 0);

    // Detach context menu
    controls::ContextMenuService::SetContextMenu(host.get(), nullptr);
    assert(controls::ContextMenuService::GetContextMenu(host.get()) == nullptr);

    // Open submenu closed automatically in destructor
    {
        auto scopedParent = std::make_shared<controls::MenuItem>("Scoped");
        scopedParent->AddMenuItem(std::make_shared<controls::MenuItem>("Child"));
        scopedParent->OpenSubmenu();
    }

    (void)clicks;
    compat::println("  [PASS] MenuItem & ContextMenu coverage");
}

// -----------------------------------------------------------------------------
// 7. RadioButton & CheckBox
// -----------------------------------------------------------------------------

/// <summary>
/// Covers RadioButton mutual exclusion (parent & named groups), CheckBox 2/3-state toggling, rendering, and theming.
/// 覆蓋 RadioButton 群組互斥、CheckBox 雙/三態切換、繪製與主題套用。
/// </summary>
static auto TestRadioAndCheckBoxCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace theme = cppui::theme;

    // RadioButton without parent or content
    controls::RadioButton orphan;
    orphan.SetChecked(true);
    orphan.SetChecked(true);
    orphan.SetChecked(false);
    LayoutAndRender(&orphan, 100.0f, 28.0f);

    // Unnamed sibling group inside StackPanel
    layout::StackPanel panel;
    auto rb1 = std::make_shared<controls::RadioButton>("Opt 1");
    auto rb2 = std::make_shared<controls::RadioButton>("Opt 2");
    panel.AddChild(rb1);
    panel.AddChild(rb2);
    std::uint32_t rb1Events = 0;
    rb1->OnCheckedChanged([&rb1Events](const bool) -> void { ++rb1Events; });

    rb1->PerformClick();
    assert(rb1->IsChecked());
    assert(!rb2->IsChecked());
    rb1->PerformClick(); // already checked no-op
    assert(rb1->IsChecked());
    rb2->PerformClick();
    assert(!rb1->IsChecked());
    assert(rb2->IsChecked());
    assert(rb1Events == 2);

    // Named group across nested panels
    layout::StackPanel root;
    auto subA = std::make_shared<layout::StackPanel>();
    auto subB = std::make_shared<layout::StackPanel>();
    auto g1 = std::make_shared<controls::RadioButton>("G1");
    auto g2 = std::make_shared<controls::RadioButton>("G2");
    auto gOther = std::make_shared<controls::RadioButton>("Other");
    g1->SetGroupName("Alpha");
    g2->SetGroupName("Alpha");
    gOther->SetGroupName("Beta");
    subA->AddChild(g1);
    subB->AddChild(g2);
    subB->AddChild(gOther);
    root.AddChild(subA);
    root.AddChild(subB);

    gOther->SetChecked(true);
    g1->SetChecked(true);
    assert(g1->IsChecked());
    assert(gOther->IsChecked());
    g2->SetChecked(true);
    assert(!g1->IsChecked());
    assert(g2->IsChecked());
    assert(gOther->IsChecked());

    // RadioButton render: unchecked normal, hovered, checked, focused + ApplyTheme
    SendPointer(g1.get(), input::StandardEvents::PointerEntered, core::Point(5.0f, 5.0f));
    LayoutAndRender(g1.get(), 120.0f, 28.0f);
    input::FocusManager::Get().SetFocus(g2.get());
    LayoutAndRender(g2.get(), 120.0f, 28.0f);
    g2->ApplyTheme(theme::Theme::Light());
    input::FocusManager::Get().ClearFocus();

    // CheckBox: default (no content), 2-state, 3-state, events, render, ApplyTheme
    controls::CheckBox emptyCb;
    LayoutAndRender(&emptyCb, 40.0f, 28.0f);

    controls::CheckBox cb("Accept");
    std::uint32_t cbChanges = 0;
    std::uint32_t cbIndet = 0;
    cb.OnCheckedChanged([&cbChanges](const bool) -> void { ++cbChanges; });
    cb.OnIndeterminate([&cbIndet]() -> void { ++cbIndet; });

    cb.PerformClick();
    assert(cb.IsChecked());
    cb.PerformClick();
    assert(!cb.IsChecked());
    assert(cbChanges == 2);

    cb.SetIsThreeState(true);
    assert(cb.IsThreeState());
    cb.Toggle(); // Unchecked -> Checked
    assert(cb.GetCheckState() == controls::CheckState::Checked);
    LayoutAndRender(&cb, 120.0f, 28.0f);
    cb.Toggle(); // Checked -> Indeterminate
    assert(cb.GetCheckState() == controls::CheckState::Indeterminate);
    assert(cbIndet == 1);
    LayoutAndRender(&cb, 120.0f, 28.0f);
    cb.Toggle(); // Indeterminate -> Unchecked
    assert(cb.GetCheckState() == controls::CheckState::Unchecked);
    cb.SetCheckState(controls::CheckState::Unchecked); // same state no-op

    SendPointer(&cb, input::StandardEvents::PointerEntered, core::Point(5.0f, 5.0f));
    input::FocusManager::Get().SetFocus(&cb);
    LayoutAndRender(&cb, 120.0f, 28.0f);
    cb.ApplyTheme(theme::Theme::Light());
    input::FocusManager::Get().ClearFocus();

    (void)rb1Events;
    (void)cbChanges;
    (void)cbIndet;
    compat::println("  [PASS] RadioButton & CheckBox coverage");
}

// -----------------------------------------------------------------------------
// 8. ComboBox
// -----------------------------------------------------------------------------

/// <summary>
/// Covers ComboBox item mutation, dropdown popup open/close, selection callbacks, pointer events, and rendering.
/// 覆蓋 ComboBox 項目增刪改、下拉浮層開關、選取回呼、指標事件與繪製。
/// </summary>
static auto TestComboBoxCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace app = cppui::app;

    auto form = std::make_shared<app::Form>();
    form->SetFormSize(640, 480);
    auto combo = std::make_shared<controls::ComboBox>();
    form->SetContent(combo);
    form->Measure(core::Size(640.0f, 480.0f));
    form->Arrange(core::Rect(0.0f, 0.0f, 640.0f, 480.0f));

    // Empty render (placeholder "(Select...)")
    LayoutAndRender(combo.get(), 180.0f, 32.0f);
    assert(combo->GetItem(0).empty());
    assert(combo->GetSelectedItem().empty());

    std::int32_t lastIdx = -99;
    combo->AddSelectionChangedHandler(nullptr);
    combo->AddSelectionChangedHandler([&lastIdx](controls::ComboBox&, const std::int32_t idx) -> void {
        lastIdx = idx;
    });

    // Item add / insert / remove / clear
    combo->AddItem("Alpha");
    assert(combo->GetSelectedIndex() == 0);
    assert(combo->GetSelectedItem() == "Alpha");
    combo->InsertItem(0, "First");
    combo->InsertItem(99, "Last");
    assert(combo->GetItemCount() == 3);
    assert(combo->GetItem(0) == "First");
    assert(combo->GetItem(2) == "Last");

    // Selection bounds & no-op
    combo->SetSelectedIndex(-2);
    combo->SetSelectedIndex(99);
    combo->SetSelectedIndex(0);
    combo->SetSelectedIndex(2);
    assert(lastIdx == 2);

    // Remove out-of-range & removing selected last item adjusts selectedIndex
    combo->RemoveItem(99);
    combo->RemoveItem(2);
    assert(combo->GetSelectedIndex() == 1);

    // Hover + open/close dropdown + explicit dimensions
    combo->SetWidth(200.0f);
    combo->SetHeight(34.0f);
    SendPointer(combo.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    LayoutAndRender(combo.get(), 200.0f, 34.0f);
    SendPointer(combo.get(), input::StandardEvents::PointerExited, core::Point(300.0f, 300.0f));
    SendPointer(combo.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    assert(combo->IsDropDownOpen());
    combo->SetIsDropDownOpen(true); // same state no-op
    SendPointer(combo.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    assert(!combo->IsDropDownOpen());

    // Render without border
    combo->SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(combo.get(), 200.0f, 34.0f);

    // Render with borderThickness == 0
    combo->SetBorderBrush(core::Color(100, 100, 100, 255));
    combo->SetBorderThickness(0.0f);
    LayoutAndRender(combo.get(), 200.0f, 34.0f);
    combo->SetBorderThickness(1.0f);

    // Open dropdown, find a MenuItem inside the OverlayLayer floating Popup, and click it
    combo->SetIsDropDownOpen(true);
    assert(combo->IsDropDownOpen());
    if (form->GetOverlayLayer() != nullptr && form->GetOverlayLayer()->GetFloatingElementCount() > 0) {
        std::function<controls::MenuItem*(core::Visual*)> findMenuItem =
            [&findMenuItem](core::Visual* const v) -> controls::MenuItem* {
                if (v == nullptr) {
                    return nullptr;
                }
                if (auto* const mi = dynamic_cast<controls::MenuItem*>(v)) {
                    return mi;
                }
                const std::size_t n = v->GetVisualChildrenCount();
                for (std::size_t i = 0; i < n; ++i) {
                    if (auto* const found = findMenuItem(v->GetVisualChild(i))) {
                        return found;
                    }
                }
                return nullptr;
            };
        controls::MenuItem* const hitItem = findMenuItem(form->GetOverlayLayer());
        if (hitItem != nullptr) {
            hitItem->TriggerClick();
            assert(!combo->IsDropDownOpen());
            assert(combo->GetSelectedIndex() == 0);
        }
    }

    // Extra RemoveItem edge cases: removing before selected and removing at selected
    combo->AddItem("Extra1");
    combo->AddItem("Extra2");
    combo->SetSelectedIndex(2);
    combo->RemoveItem(0); // size 4 -> 3, selected 2 < 3 so stays 2
    assert(combo->GetSelectedIndex() == 2);
    combo->RemoveItem(2); // size 3 -> 2, selected 2 >= 2 so becomes 1
    assert(combo->GetSelectedIndex() == 1);

    // SetSelectedIndex unchanged no-op & valid GetItem
    combo->SetSelectedIndex(1);
    assert(!combo->GetItem(0).empty());

    combo->ClearItems();
    assert(combo->GetItemCount() == 0);
    assert(combo->GetSelectedIndex() == -1);
    combo->InsertItem(0, "Rebuilt");
    assert(combo->GetSelectedIndex() == 0);

    // Destructor while dropdown is open
    {
        auto scoped = std::make_shared<controls::ComboBox>();
        scoped->AddItem("One");
        scoped->SetIsDropDownOpen(true);
    }

    (void)lastIdx;
    compat::println("  [PASS] ComboBox coverage");
}

// -----------------------------------------------------------------------------
// 9. ListBox
// -----------------------------------------------------------------------------

/// <summary>
/// Covers ListBox virtualized & non-virtualized rendering, item mutation, selection, scroll, keyboard/pointer events, and Fail-Fast checks.
/// 覆蓋 ListBox 虛擬化/非虛擬化繪製、項目增刪、選取、捲動、鍵盤/指標事件與例外防護。
/// </summary>
static auto TestListBoxCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    controls::ListBox lb;
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        lb.OnRender(dc);
    }

    // Fail-Fast checks
    ExpectThrows<std::out_of_range>([&lb]() -> void { lb.InsertItem(1, "bad"); });
    ExpectThrows<std::out_of_range>([&lb]() -> void { lb.RemoveItem(0); });
    ExpectThrows<std::out_of_range>([&lb]() -> void { static_cast<void>(lb.GetItem(0)); });
    ExpectThrows<std::out_of_range>([&lb]() -> void { lb.SetSelectedIndex(-2); });
    ExpectThrows<std::out_of_range>([&lb]() -> void { lb.SetSelectedIndex(0); });
    ExpectThrows<std::invalid_argument>([&lb]() -> void { lb.SetItemHeight(0.0f); });

    // Empty keyboard edge cases
    SendKeyDown(&lb, input::Key::Up);
    SendKeyDown(&lb, input::Key::Down);
    SendKeyDown(&lb, input::Key::Home);
    SendKeyDown(&lb, input::Key::End);
    lb.ClearItems(); // selected == -1 no-op

    std::int32_t lastIdx = -99;
    lb.OnSelectedIndexChanged([&lastIdx](const std::int32_t idx) -> void { lastIdx = idx; });

    lb.AddItem("Zero");
    lb.SetSelectedIndex(0);
    lb.RemoveItem(0); // selected only item -> -1
    assert(lb.GetSelectedIndex() == -1);
    assert(lb.GetSelectedItem().empty());

    lb.AddItem("One");
    lb.AddItem("Two");
    lb.AddItem("Three");
    lb.SetSelectedIndex(2);
    lb.InsertItem(0, "Inserted"); // shifts selectedIndex to 3
    assert(lb.GetSelectedIndex() == 3);
    assert(lb.GetSelectedItem() == "Three");
    lb.RemoveItem(0); // shifts selectedIndex back to 2
    assert(lb.GetSelectedIndex() == 2);
    lb.RemoveItem(2); // removes last selected item -> 1
    assert(lb.GetSelectedIndex() == 1);
    lb.AddItem("Four");
    lb.SetSelectedIndex(1);
    lb.RemoveItem(1); // removes middle selected item
    assert(lb.GetSelectedIndex() == 1);

    // SetSelectedItem found & missing
    lb.SetSelectedItem("One");
    assert(lb.GetSelectedIndex() == 0);
    lb.SetSelectedItem("DoesNotExist");
    assert(lb.GetSelectedIndex() == -1);

    // Populate many items for scrolling & virtualization
    for (std::uint32_t i = 0; i < 20; ++i) {
        lb.AddItem("Row " + std::to_string(i));
    }
    lb.SetItemHeight(22.0f);
    lb.SetItemHeight(22.0f);
    lb.ScrollIntoView(-1);
    lb.ScrollIntoView(999);

    // ScrollIntoView before layout (viewH <= 0 fallback to 200)
    lb.ScrollIntoView(15);

    // Virtualized & non-virtualized rendering + cornerRadius==0 + no border + contentH<=0
    LayoutAndRender(&lb, 180.0f, 120.0f);
    lb.SetVirtualizationEnabled(false);
    lb.SetVirtualizationEnabled(false);
    lb.SetCornerRadius(0.0f);
    lb.SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(&lb, 180.0f, 120.0f);
    lb.SetVirtualizationEnabled(true);
    lb.SetPadding(core::Thickness(80.0f));
    LayoutAndRender(&lb, 100.0f, 100.0f);
    lb.SetPadding(core::Thickness(2.0f));
    lb.SetBorderBrush(core::Color(100, 100, 100, 255));
    LayoutAndRender(&lb, 180.0f, 120.0f);

    // ScrollIntoView up & down
    lb.ScrollIntoView(0);
    assert(ApproxEq(lb.GetScrollOffset(), 0.0f));
    lb.ScrollIntoView(18);
    assert(lb.GetScrollOffset() > 0.0f);
    lb.ScrollIntoView(18); // already visible no-op

    // Pointer click, wheel, keyboard navigation
    SendPointer(&lb, input::StandardEvents::PointerPressed, core::Point(20.0f, 20.0f), pal::RawMouseButton::Right);
    SendPointer(&lb, input::StandardEvents::PointerPressed, core::Point(20.0f, 20.0f), pal::RawMouseButton::Left);
    SendPointer(&lb, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 0);
    SendPointer(&lb, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 120);

    lb.SetSelectedIndex(-1);
    SendKeyDown(&lb, input::Key::Up);
    assert(lb.GetSelectedIndex() == 0);
    SendKeyDown(&lb, input::Key::Up);
    lb.SetSelectedIndex(-1);
    SendKeyDown(&lb, input::Key::Down);
    assert(lb.GetSelectedIndex() == 0);
    SendKeyDown(&lb, input::Key::Down);
    assert(lb.GetSelectedIndex() == 1);
    SendKeyDown(&lb, input::Key::End);
    assert(lb.GetSelectedIndex() == static_cast<std::int32_t>(lb.GetItemCount() - 1));
    SendKeyDown(&lb, input::Key::Down);
    SendKeyDown(&lb, input::Key::Home);
    assert(lb.GetSelectedIndex() == 0);
    SendKeyDown(&lb, input::Key::A);

    // Disabled ignores input
    lb.SetEnabled(false);
    SendPointer(&lb, input::StandardEvents::PointerPressed, core::Point(20.0f, 20.0f));
    SendPointer(&lb, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    SendKeyDown(&lb, input::Key::Down);

    // Extra ListBox branch coverage: fresh ApplyTheme (default border), Up when selectedIndex > 0,
    // visible selected item render, zero-height / zero-border-thickness / contentW <= 0 renders
    {
        controls::ListBox freshLb;
        freshLb.ApplyTheme(theme::Theme::Light());
        freshLb.AddItem("Sel 0");
        freshLb.AddItem("Sel 1");
        freshLb.AddItem("Sel 2");
        freshLb.SetSelectedIndex(2);
        SendKeyDown(&freshLb, input::Key::Up);
        assert(freshLb.GetSelectedIndex() == 1);

        // Render with visible selected item and borderThickness == 0
        freshLb.SetBorderThickness(0.0f);
        LayoutAndRender(&freshLb, 160.0f, 120.0f);

        // Render with height == 0 and with contentW <= 0 && contentH > 0
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        freshLb.Arrange(core::Rect(0.0f, 0.0f, 160.0f, 0.0f));
        freshLb.OnRender(dc);
        freshLb.SetPadding(core::Thickness(60.0f, 0.0f, 60.0f, 0.0f));
        freshLb.Arrange(core::Rect(0.0f, 0.0f, 80.0f, 100.0f));
        freshLb.OnRender(dc);
        freshLb.SetPadding(core::Thickness(0.0f));
        freshLb.SetVirtualizationEnabled(false);
        freshLb.SetScrollOffset(10.0f);
        freshLb.Arrange(core::Rect(0.0f, 0.0f, 160.0f, 30.0f));
        freshLb.OnRender(dc);
    }

    // ApplyTheme default & explicit
    lb.ApplyTheme(theme::Theme::Light());
    lb.SetBackground(core::Color(10, 20, 30, 255));
    lb.SetBorderBrush(core::Color(40, 50, 60, 255));
    lb.ApplyTheme(theme::Theme::Dark());

    lb.ClearItems();
    assert(lb.GetSelectedIndex() == -1);
    (void)lastIdx;
    input::FocusManager::Get().ClearFocus();
    compat::println("  [PASS] ListBox coverage");
}

// -----------------------------------------------------------------------------
// 10. ScrollViewer
// -----------------------------------------------------------------------------

/// <summary>
/// Covers ScrollViewer viewport layout, scrolling helpers, scrollbar thumb dragging, visibility policies, and theming.
/// 覆蓋 ScrollViewer 視區排版、滾動輔助、滑塊拖曳、可見性策略與主題切換。
/// </summary>
static auto TestScrollViewerCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    // Empty ScrollViewer
    controls::ScrollViewer emptySv;
    LayoutAndRender(&emptySv, 200.0f, 150.0f);
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        emptySv.OnPostRender(dc);
    }

    // Content larger than viewport
    auto tallContent = std::make_shared<controls::Button>("Tall");
    tallContent->SetWidth(500.0f);
    tallContent->SetHeight(800.0f);
    controls::ScrollViewer sv(tallContent);
    sv.SetScrollStep(40.0f);
    sv.SetScrollBarWidth(12.0f);
    assert(ApproxEq(sv.GetScrollStep(), 40.0f));
    assert(ApproxEq(sv.GetScrollBarWidth(), 12.0f));

    // Measure with explicit width/height vs auto
    sv.SetWidth(200.0f);
    sv.SetHeight(200.0f);
    sv.Measure(core::Size(300.0f, 300.0f));
    sv.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));
    assert(ApproxEq(sv.GetViewportWidth(), 200.0f));
    assert(ApproxEq(sv.GetViewportHeight(), 200.0f));
    assert(sv.GetExtentHeight() > sv.GetViewportHeight());

    // Scroll helpers
    sv.ScrollToEnd();
    assert(sv.GetVerticalOffset() > 0.0f);
    sv.ScrollToHome();
    assert(ApproxEq(sv.GetVerticalOffset(), 0.0f));
    sv.ScrollToBottom();
    sv.ScrollToTop();
    sv.LineDown();
    assert(ApproxEq(sv.GetVerticalOffset(), 40.0f));
    sv.LineUp();
    assert(ApproxEq(sv.GetVerticalOffset(), 0.0f));
    sv.PageDown();
    assert(ApproxEq(sv.GetVerticalOffset(), 200.0f));
    sv.PageUp();
    assert(ApproxEq(sv.GetVerticalOffset(), 0.0f));
    sv.ScrollToRightEnd();
    assert(sv.GetHorizontalOffset() > 0.0f);
    sv.ScrollToLeftEnd();
    assert(ApproxEq(sv.GetHorizontalOffset(), 0.0f));
    sv.LineRight();
    sv.LineLeft();

    // Pointer wheel
    SendPointer(&sv, input::StandardEvents::PointerWheel, core::Point(50.0f, 50.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 0);
    SendPointer(&sv, input::StandardEvents::PointerWheel, core::Point(50.0f, 50.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
    assert(sv.GetVerticalOffset() > 0.0f);

    // Track clicks (below thumb -> PageDown, above thumb -> PageUp)
    sv.ScrollToHome();
    SendPointer(&sv, input::StandardEvents::PointerPressed, core::Point(194.0f, 180.0f), pal::RawMouseButton::Left);
    assert(sv.GetVerticalOffset() > 0.0f);
    sv.ScrollToEnd();
    SendPointer(&sv, input::StandardEvents::PointerPressed, core::Point(194.0f, 5.0f), pal::RawMouseButton::Left);
    assert(sv.GetVerticalOffset() < 600.0f);

    // Thumb hover, drag, release, exit
    sv.ScrollToHome();
    SendPointer(&sv, input::StandardEvents::PointerMoved, core::Point(194.0f, 15.0f));
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sv.OnPostRender(dc); // hovered thumb
    }
    SendPointer(&sv, input::StandardEvents::PointerExited, core::Point(50.0f, 50.0f)); // clears hover
    SendPointer(&sv, input::StandardEvents::PointerPressed, core::Point(194.0f, 15.0f), pal::RawMouseButton::Left);
    SendPointer(&sv, input::StandardEvents::PointerMoved, core::Point(194.0f, 100.0f));
    assert(sv.GetVerticalOffset() > 0.0f);
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sv.OnPostRender(dc); // pressed/dragging thumb
    }
    SendPointer(&sv, input::StandardEvents::PointerExited, core::Point(194.0f, 100.0f)); // ignored while dragging
    SendPointer(&sv, input::StandardEvents::PointerReleased, core::Point(194.0f, 100.0f), pal::RawMouseButton::Left);

    // Visibility modes & Light/Dark theme
    sv.SetHorizontalScrollBarVisibility(controls::ScrollBarVisibility::Auto);
    assert(sv.GetHorizontalScrollBarVisibility() == controls::ScrollBarVisibility::Auto);
    sv.SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Visible);
    assert(sv.GetVerticalScrollBarVisibility() == controls::ScrollBarVisibility::Visible);
    sv.ApplyTheme(theme::Theme::Light());
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sv.OnRender(dc);
        sv.OnPostRender(dc);
    }
    sv.SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Hidden);
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sv.OnPostRender(dc);
    }
    sv.ApplyTheme(theme::Theme::Dark());

    // Disabled ignores pointer
    sv.SetEnabled(false);
    SendPointer(&sv, input::StandardEvents::PointerPressed, core::Point(194.0f, 15.0f));
    SendPointer(&sv, input::StandardEvents::PointerMoved, core::Point(194.0f, 50.0f));

    // Extra ScrollViewer branch coverage: non-scrollable wheel/press, GetThumbRect empty,
    // press outside thumb/track, hover->unhover thumb, release when not dragging, exit when not hovered,
    // OnPostRender Auto when content fits and when viewportHeight == 0
    {
        auto smallContent = std::make_shared<controls::Button>("Small");
        smallContent->SetWidth(80.0f);
        smallContent->SetHeight(40.0f);
        struct ExposedScrollViewer final : public controls::ScrollViewer {
            using controls::ScrollViewer::ScrollViewer;
            using controls::ScrollViewer::GetThumbRect;
        };
        ExposedScrollViewer smallSv(smallContent);
        smallSv.SetWidth(200.0f);
        smallSv.SetHeight(150.0f);
        smallSv.Measure(core::Size(200.0f, 150.0f));
        smallSv.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 150.0f));

        const core::Rect emptyThumb = smallSv.GetThumbRect();
        assert(ApproxEq(emptyThumb.width, 0.0f));
        (void)emptyThumb;

        SendPointer(&smallSv, input::StandardEvents::PointerWheel, core::Point(20.0f, 20.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, -120);
        SendPointer(&smallSv, input::StandardEvents::PointerPressed, core::Point(20.0f, 20.0f), pal::RawMouseButton::Right);
        SendPointer(&smallSv, input::StandardEvents::PointerPressed, core::Point(20.0f, 20.0f), pal::RawMouseButton::Left);
        SendPointer(&smallSv, input::StandardEvents::PointerReleased, core::Point(20.0f, 20.0f), pal::RawMouseButton::Left);
        SendPointer(&smallSv, input::StandardEvents::PointerExited, core::Point(20.0f, 20.0f));
        SendPointer(&smallSv, input::StandardEvents::PointerMoved, core::Point(194.0f, 15.0f));
        SendPointer(&smallSv, input::StandardEvents::PointerMoved, core::Point(50.0f, 50.0f));

        smallSv.SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Auto);
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        smallSv.OnPostRender(dc);
        smallSv.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 0.0f));
        smallSv.OnPostRender(dc);
    }

    // Re-enable sv for outside track/thumb click and hover/unhover
    sv.SetEnabled(true);
    sv.SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Auto);
    sv.ScrollToHome();
    SendPointer(&sv, input::StandardEvents::PointerPressed, core::Point(50.0f, 50.0f), pal::RawMouseButton::Left);
    SendPointer(&sv, input::StandardEvents::PointerMoved, core::Point(194.0f, 15.0f));
    SendPointer(&sv, input::StandardEvents::PointerMoved, core::Point(50.0f, 50.0f));

    compat::println("  [PASS] ScrollViewer coverage");
}

// -----------------------------------------------------------------------------
// 11. Control Base Class
// -----------------------------------------------------------------------------

/// <summary>
/// Covers base Control identity, text, bounds, Anchor/Dock, font inheritance, focus, capture, layout suspend/resume, graphics, and events.
/// 覆蓋 Control 基底識別、文字、幾何邊界、錨定/停靠、字型繼承、焦點、捕獲、佈局掛起恢復與繪圖互操作。
/// </summary>
static auto TestControlBaseCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;
    namespace theme = cppui::theme;
    namespace app = cppui::app;

    // AnchorStyles bitwise operators (non-constant operands to avoid constant folding)
    const controls::AnchorStyles aTop = controls::AnchorStyles::Top;
    const controls::AnchorStyles aLeft = controls::AnchorStyles::Left;
    const auto mask = (aTop | aLeft) ^ (aLeft & aLeft);
    assert(mask == aTop);
    const auto invertedMask = ~mask;
    assert(invertedMask != mask);
    (void)mask;
    (void)invertedMask;

    ExposedControl c1;
    ExposedControl c2;
    assert(c1 == c1);
    assert(c1 != c2);
    assert(c1.GetHashCode() == std::hash<controls::Control>{}(c1));
    assert(c1.GetHashCode() == std::hash<std::reference_wrapper<const controls::Control>>{}(std::cref(c1)));

    // Control.hpp inline helpers: SetLeft, SetTop, SetPadding(h,v), BackColor/ForeColor aliases,
    // HasExplicit* queries, Select()
    c1.SetLeft(15.0f);
    c1.SetTop(25.0f);
    assert(ApproxEq(c1.GetLeft(), 15.0f));
    assert(ApproxEq(c1.GetTop(), 25.0f));
    c1.SetPadding(6.0f, 3.0f);
    assert(ApproxEq(c1.GetPadding().left, 6.0f));
    assert(ApproxEq(c1.GetPadding().top, 3.0f));
    const bool hadBg = c1.HasExplicitBackground();
    const bool hadFg = c1.HasExplicitForeground();
    const bool hadBd = c1.HasExplicitBorder();
    (void)hadBg;
    (void)hadFg;
    (void)hadBd;
    c1.SetBackColor(core::Color(11, 22, 33, 255));
    c1.SetForeColor(core::Color(200, 210, 220, 255));
    assert(c1.GetBackColor() == core::Color(11, 22, 33, 255));
    assert(c1.GetForeColor() == core::Color(200, 210, 220, 255));
    assert(c1.HasExplicitBackground());
    assert(c1.HasExplicitForeground());
    c1.SetFocusable(true);
    c1.Select();
    assert(c1.IsFocused());
    input::FocusManager::Get().ClearFocus();

    // Identity & Tag
    c1.SetName("PrimaryCtrl");
    assert(c1.GetName() == "PrimaryCtrl");
    auto tagVal = std::make_shared<std::uint32_t>(42U);
    c1.SetTag(tagVal);
    assert(*c1.GetTag<std::uint32_t>() == 42U);

    // Text, Enabled, Visible events
    std::uint32_t textEv = 0;
    std::uint32_t enabledEv = 0;
    std::uint32_t visibleEv = 0;
    std::uint32_t sizeEv = 0;
    std::uint32_t locEv = 0;
    std::uint32_t enterEv = 0;
    std::uint32_t leaveEv = 0;
    std::uint32_t paintEv = 0;

    c1.OnClick([]() -> void {});
    c1.OnDoubleClick([]() -> void {});
    c1.OnTextChanged([&textEv](compat::string_view) -> void { ++textEv; });
    c1.OnEnabledChanged([&enabledEv](const bool) -> void { ++enabledEv; });
    c1.OnVisibleChanged([&visibleEv](const bool) -> void { ++visibleEv; });
    c1.OnSizeChanged([&sizeEv](const core::Size) -> void { ++sizeEv; });
    c1.OnLocationChanged([&locEv](const core::Point) -> void { ++locEv; });
    c1.OnMouseEnter([&enterEv]() -> void { ++enterEv; });
    c1.OnMouseLeave([&leaveEv]() -> void { ++leaveEv; });
    c1.OnPaintHandler([&paintEv](cppui::graphics::Graphics&) -> void { ++paintEv; });

    c1.CallCoreHooks();
    c1.SetText("Hello");
    c1.SetText("Hello");
    assert(c1.GetText() == "Hello");
    assert(textEv == 1);

    c1.SetEnabled(false);
    assert(enabledEv == 1);
    SendPointer(&c1, input::StandardEvents::PointerEntered, core::Point(1.0f, 1.0f));
    SendPointer(&c1, input::StandardEvents::PointerExited, core::Point(1.0f, 1.0f));
    assert(enterEv == 0 && leaveEv == 0);
    c1.SetEnabled(true);
    SendPointer(&c1, input::StandardEvents::PointerEntered, core::Point(1.0f, 1.0f));
    SendPointer(&c1, input::StandardEvents::PointerExited, core::Point(1.0f, 1.0f));
    assert(enterEv == 1 && leaveEv == 1);

    c1.SetVisible(false);
    assert(!c1.IsVisible());
    assert(visibleEv == 1);
    c1.SetVisible(true);
    assert(c1.IsVisible());

    // Bounds, client rect, Anchor & Dock
    c1.SetBounds(core::Rect(10.0f, 20.0f, 120.0f, 60.0f));
    assert(ApproxEq(c1.GetRight(), 130.0f));
    assert(ApproxEq(c1.GetBottom(), 80.0f));
    assert(c1.GetClientRectangle().width > 0.0f);
    assert(sizeEv >= 1 && locEv >= 1);
    c1.SetAnchor(controls::AnchorStyles::Right | controls::AnchorStyles::Bottom);
    c1.SetAnchor(controls::AnchorStyles::Right | controls::AnchorStyles::Bottom);
    c1.SetDock(controls::DockStyle::Fill);
    c1.SetDock(controls::DockStyle::Fill);

    // Insets & RenderBackgroundAndBorder edge cases
    c1.SetPadding(core::Thickness(4.0f));
    c1.SetBorderThickness(core::Thickness(1.0f));
    assert(ApproxEq(c1.CallDeflate(core::Size(100.0f, 50.0f)).width, 90.0f));
    assert(ApproxEq(c1.CallInflate(core::Size(90.0f, 40.0f)).width, 100.0f));
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        c1.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 0.0f, 0.0f)); // empty early return
        c1.SetBackground(core::Color(20, 30, 40, 255));
        c1.SetBorderBrush(core::Color(80, 90, 100, 255));
        c1.SetCornerRadius(0.0f);
        c1.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
        c1.SetCornerRadius(6.0f);
        c1.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
    }

    // CreateGraphics & OnRender
    auto g = c1.CreateGraphics();
    assert(g != nullptr);
    LayoutAndRender(&c1, 120.0f, 60.0f);
    assert(c1.GetPaintCount() == 1);
    assert(paintEv == 1);

    // Layout suspend/resume & repaint helpers
    c1.SuspendLayout();
    c1.MarkLayoutPending();
    c1.ResumeLayout(false);
    c1.ResumeLayout(true); // suspendCount == 0 no-op
    c1.SuspendLayout();
    c1.SuspendLayout();
    c1.ResumeLayout(true); // nested: count 2 -> 1
    c1.ResumeLayout(false); // count 1 -> 0 without pending
    c1.PerformLayout();
    c1.Invalidate();
    c1.Invalidate(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
    c1.Update();
    c1.Refresh();

    // GetLocation when m_isArrangeValid is true
    const core::Point arrangedLoc = c1.GetLocation();
    (void)arrangedLoc;

    // RenderBackgroundAndBorder with borderThickness == 0
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        c1.SetBorderThickness(0.0f);
        c1.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
        c1.SetBorderThickness(1.0f);
    }

    // BringToFront / SendToBack with no parent
    c2.BringToFront();
    c2.SendToBack();

    // Focus() failures: not focusable, not visible
    c2.SetFocusable(false);
    assert(!c2.Focus());
    c2.SetFocusable(true);
    c2.SetVisible(false);
    assert(!c2.Focus());
    c2.SetVisible(true);

    // GetParent() traversing through an intermediate non-Control UIElement
    auto outerCtrl = std::make_shared<ExposedControl>();
    auto midPanel = std::make_shared<layout::StackPanel>();
    auto innerCtrl = std::make_shared<ExposedControl>();
    midPanel->AddChild(innerCtrl);
    outerCtrl->AttachChild(midPanel);
    assert(innerCtrl->GetParent() == outerCtrl.get());

    // ContainsFocus() with a plain Visual child (non-UIElement, non-Control)
    auto plainVisual = std::make_shared<core::Visual>();
    outerCtrl->AddVisualChild(plainVisual);
    input::FocusManager::Get().ClearFocus();
    assert(!outerCtrl->ContainsFocus());

    // Coordinate conversion
    const core::Rect scr = c1.RectangleToScreen(core::Rect(2.0f, 3.0f, 20.0f, 10.0f));
    const core::Rect cli = c1.RectangleToClient(scr);
    assert(ApproxEq(cli.x, 2.0f));

    // Hierarchy, font inheritance, ApplyTheme, Z-order, ContainsFocus
    auto form = std::make_shared<app::Form>();
    form->SetFormSize(400, 300);
    auto parentCtrl = std::make_shared<ExposedControl>();
    auto childCtrl = std::make_shared<ExposedControl>();
    auto childElem = std::make_shared<core::UIElement>();
    childElem->SetFocusable(true);

    parentCtrl->SetFont(text::FontDescriptor("TestFont", 16.0f, text::FontWeight::Bold, text::FontStyle::Italic));
    parentCtrl->AttachChild(childCtrl);
    parentCtrl->AttachChild(childElem);
    form->SetContent(parentCtrl);

    assert(childCtrl->GetParent() == parentCtrl.get());
    assert(childCtrl->GetTopLevelControl() == form.get());
    assert(childCtrl->FindForm() == form.get());
    assert(parentCtrl->Contains(childCtrl.get()));
    assert(!parentCtrl->Contains(nullptr));
    assert(!parentCtrl->Contains(parentCtrl.get()));
    assert(parentCtrl->GetChildControls().size() == 1);
    assert(childCtrl->GetFontFamily() == "TestFont");
    assert(ApproxEq(childCtrl->GetFontSize(), 16.0f));
    assert(childCtrl->GetFontWeight() == text::FontWeight::Bold);
    assert(childCtrl->GetFontStyle() == text::FontStyle::Italic);

    childCtrl->BringToFront();
    childCtrl->SendToBack();
    parentCtrl->ApplyTheme(theme::Theme::Light());

    childCtrl->SetFocusable(true);
    assert(childCtrl->Focus());
    assert(parentCtrl->ContainsFocus());
    input::FocusManager::Get().SetFocus(childElem.get());
    assert(parentCtrl->ContainsFocus());
    input::FocusManager::Get().ClearFocus();
    assert(!parentCtrl->ContainsFocus());
    childCtrl->SetEnabled(false);
    assert(!childCtrl->Focus());

    // Capture & release in destructor
    {
        ExposedControl capCtrl;
        assert(capCtrl.CaptureMouse());
        assert(capCtrl.HasMouseCapture());
    }

    (void)textEv;
    (void)enabledEv;
    (void)visibleEv;
    (void)sizeEv;
    (void)locEv;
    (void)enterEv;
    (void)leaveEv;
    (void)paintEv;
    compat::println("  [PASS] Control base class coverage");
}

// -----------------------------------------------------------------------------
// 12. Popup & OverlayLayer
// -----------------------------------------------------------------------------

/// <summary>
/// Covers Popup placement modes, auto-flip, clamping, stack-allocated open, and OverlayLayer hit-testing/guards.
/// 覆蓋 Popup 定位模式、邊界翻轉、夾限、Stack 配置開啟與 OverlayLayer 命中測試及參數防護。
/// </summary>
static auto TestPopupAndOverlayCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace app = cppui::app;

    // OverlayLayer null guards & hit-test branches
    controls::OverlayLayer overlay;
    ExpectThrows<std::invalid_argument>([&overlay]() -> void {
        overlay.AddFloatingElement(std::shared_ptr<core::UIElement>{});
    });
    ExpectThrows<std::invalid_argument>([&overlay]() -> void {
        overlay.RemoveFloatingElement(std::shared_ptr<core::UIElement>{});
    });
    ExpectThrows<std::invalid_argument>([&overlay]() -> void {
        overlay.RemoveFloatingElement(static_cast<core::UIElement*>(nullptr));
    });
    assert(controls::OverlayLayer::GetOverlayLayer(nullptr) == nullptr);

    auto floatBtn = std::make_shared<controls::Button>("Float");
    floatBtn->SetWidth(80.0f);
    floatBtn->SetHeight(30.0f);
    floatBtn->SetVisualOffset(core::Point(20.0f, 20.0f));
    overlay.AddFloatingElement(floatBtn);
    assert(overlay.GetFloatingElementCount() == 1);
    overlay.Measure(core::Size(400.0f, 300.0f));
    overlay.Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

    assert(overlay.HitTest(core::Point(40.0f, 30.0f)) == floatBtn.get());
    assert(overlay.HitTest(core::Point(200.0f, 200.0f)) == nullptr); // click-through
    assert(overlay.HitTest(core::Point(500.0f, 500.0f)) == nullptr); // outside bounds
    overlay.SetOpacity(0.0f);
    assert(overlay.HitTest(core::Point(40.0f, 30.0f)) == nullptr);
    overlay.SetOpacity(1.0f);
    overlay.SetVisible(false);
    assert(overlay.HitTest(core::Point(40.0f, 30.0f)) == nullptr);
    overlay.SetVisible(true);

    overlay.RemoveFloatingElement(floatBtn);
    assert(overlay.GetFloatingElementCount() == 0);

    // Popup all placement modes & auto-flip
    auto form = std::make_shared<app::Form>();
    form->SetFormSize(400, 300);
    auto anchor = std::make_shared<controls::Button>("Anchor");
    anchor->SetWidth(80.0f);
    anchor->SetHeight(30.0f);
    form->SetContent(anchor);
    form->Measure(core::Size(400.0f, 300.0f));
    form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

    auto popup = std::make_shared<controls::Popup>();
    popup->SetWidth(100.0f);
    popup->SetHeight(60.0f);
    popup->AddOpenedHandler(nullptr);
    popup->AddClosedHandler(nullptr);

    std::uint32_t opened = 0;
    std::uint32_t closed = 0;
    popup->AddOpenedHandler([&opened](controls::Popup&) -> void { ++opened; });
    popup->AddClosedHandler([&closed](controls::Popup&) -> void { ++closed; });

    // Open without placement target
    popup->Open();
    popup->Open(); // same state no-op
    assert(popup->IsOpen() && opened == 1);
    popup->SetPlacementTarget(anchor.get());

    // Exercise every placement mode (both normal and overflow flip edges)
    popup->SetOffset(core::Point(0.0f, 0.0f));
    anchor->Arrange(core::Rect(10.0f, 260.0f, 80.0f, 30.0f));
    anchor->SetVisualOffset(core::Point(10.0f, 260.0f));
    popup->SetPlacementMode(controls::PlacementMode::Bottom); // flips up
    anchor->Arrange(core::Rect(10.0f, 10.0f, 80.0f, 30.0f));
    anchor->SetVisualOffset(core::Point(10.0f, 10.0f));
    popup->SetPlacementMode(controls::PlacementMode::Top); // flips down
    anchor->Arrange(core::Rect(320.0f, 100.0f, 80.0f, 30.0f));
    anchor->SetVisualOffset(core::Point(320.0f, 100.0f));
    popup->SetPlacementMode(controls::PlacementMode::Right); // flips left
    anchor->Arrange(core::Rect(10.0f, 100.0f, 80.0f, 30.0f));
    anchor->SetVisualOffset(core::Point(10.0f, 100.0f));
    popup->SetPlacementMode(controls::PlacementMode::Right); // no flip
    popup->SetPlacementMode(controls::PlacementMode::Left); // flips right
    anchor->Arrange(core::Rect(250.0f, 100.0f, 80.0f, 30.0f));
    anchor->SetVisualOffset(core::Point(250.0f, 100.0f));
    popup->SetPlacementMode(controls::PlacementMode::Left); // no flip
    popup->SetPlacementMode(controls::PlacementMode::Mouse);
    popup->SetPlacementMode(controls::PlacementMode::Custom);
    popup->SetOffset(core::Point(5.0f, 5.0f));
    popup->SetHorizontalOffset(8.0f);
    popup->SetVerticalOffset(12.0f);
    assert(ApproxEq(popup->GetHorizontalOffset(), 8.0f));
    assert(ApproxEq(popup->GetVerticalOffset(), 12.0f));
    popup->Close();
    assert(closed == 1);

    // Closed popup setters (m_isOpen == false branches)
    popup->SetPlacementTarget(anchor.get());
    popup->SetPlacementMode(controls::PlacementMode::Bottom);
    popup->SetOffset(core::Point(1.0f, 2.0f));
    popup->SetHorizontalOffset(3.0f);
    popup->SetVerticalOffset(4.0f);

    // Empty popup with default width/height (<= 0) triggers 120x36 fallback & default 800x600 window fallback
    auto defaultPopup = std::make_shared<controls::Popup>();
    defaultPopup->Open();
    defaultPopup->Close();

    // Stack-allocated Popup catches bad_weak_ptr cleanly & closes in destructor
    {
        controls::Popup stackPopup;
        stackPopup.SetPlacementTarget(anchor.get());
        stackPopup.Open();
        assert(stackPopup.IsOpen());
    }

    (void)opened;
    (void)closed;
    compat::println("  [PASS] Popup & OverlayLayer coverage");
}

// -----------------------------------------------------------------------------
// 13. Button
// -----------------------------------------------------------------------------

/// <summary>
/// Covers Button commands, DialogResult form close, content alignments, height protection, pointer/key events, and rendering.
/// 覆蓋 Button 命令、DialogResult 關窗、內容對齊、高度保護、指標/鍵盤事件與繪製。
/// </summary>
static auto TestButtonCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;
    namespace app = cppui::app;

    controls::Button emptyBtn;
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        emptyBtn.OnRender(dc);
    }
    LayoutAndRender(&emptyBtn, 100.0f, 32.0f);

    auto btn = std::make_shared<controls::Button>("OK");
    ExpectThrows<std::invalid_argument>([&btn]() -> void {
        btn->SetCommand(std::shared_ptr<cppui::mvvm::ICommand>{});
    });

    auto cmd = std::make_shared<TestCommand>(false);
    btn->SetCommand(cmd);
    assert(!btn->IsEnabled());
    cmd->SetCanExecute(true);
    assert(btn->IsEnabled());

    std::uint32_t clickCount1 = 0;
    std::uint32_t clickCount2 = 0;
    btn->OnClick([&clickCount1](controls::Button&) -> void { ++clickCount1; });
    btn->OnClick([&clickCount2]() -> void { ++clickCount2; });

    // Background color clamping at extremes (0 and 255)
    btn->SetBackground(core::Color(250, 5, 128, 255));
    btn->SetHoverBackground(core::Color(200, 210, 220, 255));
    btn->SetPressedBackground(core::Color(50, 60, 70, 255));
    btn->SetFocusBorderBrush(core::Color(255, 200, 0, 255));

    // All Horizontal & Vertical content alignments + height protection
    btn->SetPadding(core::Thickness(4.0f, 18.0f, 4.0f, 18.0f));
    btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Left);
    btn->SetVerticalContentAlignment(layout::VerticalAlignment::Top);
    LayoutAndRender(btn.get(), 140.0f, 30.0f);
    btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Right);
    btn->SetVerticalContentAlignment(layout::VerticalAlignment::Bottom);
    LayoutAndRender(btn.get(), 140.0f, 30.0f);
    btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Stretch);
    btn->SetVerticalContentAlignment(layout::VerticalAlignment::Stretch);
    LayoutAndRender(btn.get(), 140.0f, 30.0f);
    btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Center);
    btn->SetVerticalContentAlignment(layout::VerticalAlignment::Center);
    btn->SetCornerRadius(0.0f);
    btn->SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(btn.get(), 140.0f, 36.0f);

    // Pointer press & release inside (triggers click) vs outside (cancels)
    SendPointer(btn.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    LayoutAndRender(btn.get(), 140.0f, 36.0f);
    SendPointer(btn.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left);
    LayoutAndRender(btn.get(), 140.0f, 36.0f);
    SendPointer(btn.get(), input::StandardEvents::PointerReleased, core::Point(500.0f, 500.0f), pal::RawMouseButton::Left);
    assert(clickCount1 == 0);

    SendPointer(btn.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left);
    SendPointer(btn.get(), input::StandardEvents::PointerReleased, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left);
    assert(clickCount1 == 1 && clickCount2 == 1);
    assert(cmd->GetExecuteCount() == 1);

    // Keyboard Space & Enter
    input::FocusManager::Get().SetFocus(btn.get());
    LayoutAndRender(btn.get(), 140.0f, 36.0f);
    SendKeyDown(btn.get(), input::Key::Space);
    SendKeyDown(btn.get(), input::Key::Enter);
    SendKeyDown(btn.get(), input::Key::A);
    assert(clickCount1 == 3);
    SendPointer(btn.get(), input::StandardEvents::PointerExited, core::Point(500.0f, 500.0f));
    input::FocusManager::Get().ClearFocus();

    // DialogResult closing a Form
    auto form = std::make_shared<app::Form>();
    form->SetFormSize(300, 200);
    auto okBtn = std::make_shared<controls::Button>("Close");
    okBtn->SetDialogResult(app::DialogResult::OK);
    form->SetContent(okBtn);
    okBtn->PerformClick();
    assert(form->GetDialogResult() == app::DialogResult::OK);

    // Disabled render & ignored inputs
    btn->SetEnabled(false);
    btn->SetEnabled(false);
    LayoutAndRender(btn.get(), 140.0f, 36.0f);
    SendPointer(btn.get(), input::StandardEvents::PointerEntered, core::Point(10.0f, 10.0f));
    SendPointer(btn.get(), input::StandardEvents::PointerExited, core::Point(10.0f, 10.0f));
    SendPointer(btn.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f));
    SendPointer(btn.get(), input::StandardEvents::PointerReleased, core::Point(10.0f, 10.0f));
    SendKeyDown(btn.get(), input::Key::Space);

    // ApplyTheme: default vs explicit
    controls::Button themedBtn("Themed");
    themedBtn.ApplyTheme(theme::Theme::Light());
    btn->ApplyTheme(theme::Theme::Dark());

    (void)clickCount1;
    (void)clickCount2;
    compat::println("  [PASS] Button coverage");
}

// -----------------------------------------------------------------------------
// 14. TextBox
// -----------------------------------------------------------------------------

/// <summary>
/// Covers TextBox ReadOnly, MaxLength, password masking, IME composition, clipboard, selection, scroll, and rendering.
/// 覆蓋 TextBox 唯讀、長度限制、密碼遮罩、IME 組字、剪貼簿、選取、水平捲動與繪製。
/// </summary>
static auto TestTextBoxCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;
    namespace app = cppui::app;

    auto form = std::make_shared<app::Form>();
    form->SetFormSize(400, 200);
    auto tb = std::make_shared<controls::TextBox>("Enter text...");
    form->SetContent(tb);
    form->Measure(core::Size(400.0f, 200.0f));
    form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 200.0f));

    // Empty bounds render & placeholder render
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        tb->OnRender(dc);
    }
    LayoutAndRender(tb.get(), 120.0f, 32.0f);

    tb->SetPlaceholder("Hint");
    tb->SetPlaceholderColor(core::Color(160, 165, 175, 255));
    tb->SetFontSize(14.0f);
    tb->SetFontFamily("Arial");
    tb->SetText("Hello World");
    tb->SetCaretIndex(5);
    assert(tb->GetCaretIndex() == 5);
    assert(tb->GetCaretRect().height > 0.0f);

    // Password masking
    tb->SetIsPassword(true);
    tb->SetPasswordChar('#');
    assert(tb->IsPassword());
    assert(tb->GetPasswordChar() == '#');
    LayoutAndRender(tb.get(), 120.0f, 32.0f);
    tb->SetIsPassword(false);

    // MaxLength truncation on existing text, SetText, and InsertText
    tb->SetMaxLength(8);
    assert(tb->GetMaxLength() == 8);
    assert(tb->GetText().size() == 8);
    tb->SetText("1234567890");
    assert(tb->GetText().size() == 8);
    tb->InsertText("XYZ"); // already at max
    assert(tb->GetText().size() == 8);
    tb->SetText("123456");
    tb->InsertText("WXYZ"); // partial truncate
    assert(tb->GetText() == "123456WX");
    tb->SetMaxLength(0);

    // ReadOnly blocks mutations
    tb->SetReadOnly(true);
    assert(tb->IsReadOnly());
    tb->SelectAll();
    tb->InsertText("Blocked");
    tb->Cut();
    tb->Paste();
    SendKeyDown(tb.get(), input::Key::Backspace);
    SendKeyDown(tb.get(), input::Key::Delete);
    {
        input::ImeCompositionEventArgs imeArgs(input::StandardEvents::ImeComposition, tb.get(), "組字", 1, false);
        input::EventRoute route(tb.get());
        route.DispatchBubble(input::StandardEvents::ImeComposition, imeArgs);
    }
    assert(tb->GetText() == "123456WX");
    tb->SetReadOnly(false);

    // Clipboard Copy / Cut / Paste via Ctrl shortcuts
    tb->Select(0, 4);
    SendKeyDown(tb.get(), input::Key::C, pal::KeyModifiers::Control);
    SendKeyDown(tb.get(), input::Key::X, pal::KeyModifiers::Control);
    assert(tb->GetText() == "56WX");
    tb->Select(0, 2);
    SendKeyDown(tb.get(), input::Key::V, pal::KeyModifiers::Control);
    tb->Clear();
    assert(tb->GetText().empty());

    // IME composing -> render -> lost focus clears composition
    tb->SetText("AB CD");
    tb->SetCaretIndex(2);
    input::FocusManager::Get().SetFocus(tb.get());
    {
        input::ImeCompositionEventArgs imeComp(input::StandardEvents::ImeComposition, tb.get(), "中", 1, false);
        input::EventRoute route(tb.get());
        route.DispatchBubble(input::StandardEvents::ImeComposition, imeComp);
        assert(tb->GetCompositionText() == "中");
        assert(tb->GetCompositionCursor() == 1);
    }
    assert(tb->GetCaretRect().width > 0.0f);
    LayoutAndRender(tb.get(), 120.0f, 32.0f); // IME composition render path

    // Commit IME composition
    {
        input::ImeCompositionEventArgs imeCommit(input::StandardEvents::ImeComposition, tb.get(), "文", 0, true);
        input::EventRoute route(tb.get());
        route.DispatchBubble(input::StandardEvents::ImeComposition, imeCommit);
        assert(tb->GetCompositionText().empty());
        assert(tb->GetText().find("文") != std::string::npos);
    }

    // Backspace & Delete over UTF-8 multi-byte character
    SendKeyDown(tb.get(), input::Key::Backspace);
    SendKeyDown(tb.get(), input::Key::Home);
    SendKeyDown(tb.get(), input::Key::Right);
    SendKeyDown(tb.get(), input::Key::Right, pal::KeyModifiers::Shift);
    SendKeyDown(tb.get(), input::Key::Delete);
    SendKeyDown(tb.get(), input::Key::End);
    SendKeyDown(tb.get(), input::Key::Left, pal::KeyModifiers::Shift);
    SendKeyDown(tb.get(), input::Key::Home, pal::KeyModifiers::Shift);
    SendKeyDown(tb.get(), input::Key::End, pal::KeyModifiers::Shift);
    SendKeyDown(tb.get(), input::Key::Right); // collapse selection to end

    // Double-click whitespace & punctuation + Shift-click
    tb->SetText("a   !b");
    LayoutAndRender(tb.get(), 160.0f, 32.0f);
    SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(22.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
    SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(38.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
    SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::Shift, 1);
    SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Right, pal::KeyModifiers::None, 1);

    // LostFocus clears active composition
    {
        input::ImeCompositionEventArgs imeComp(input::StandardEvents::ImeComposition, tb.get(), "試", 1, false);
        input::EventRoute route(tb.get());
        route.DispatchBubble(input::StandardEvents::ImeComposition, imeComp);
    }
    input::FocusManager::Get().ClearFocus();
    assert(tb->GetCompositionText().empty());

    // Long text horizontal scrolling & square/borderless render
    tb->SetText("This is a very long string that definitely exceeds the viewport width for scrolling.");
    tb->SetCornerRadius(0.0f);
    tb->SetBorderBrush(core::Color(0, 0, 0, 0));
    LayoutAndRender(tb.get(), 80.0f, 32.0f);
    tb->SetCaretIndex(0);
    LayoutAndRender(tb.get(), 80.0f, 32.0f);

    // Empty TextInput ignored
    {
        input::TextInputEventArgs emptyIn(input::StandardEvents::TextInput, tb.get(), 0, "");
        input::EventRoute route(tb.get());
        route.DispatchBubble(input::StandardEvents::TextInput, emptyIn);
    }

    // ApplyTheme default & explicit
    tb->ApplyTheme(theme::Theme::Light());
    tb->SetBackground(core::Color(15, 20, 25, 255));
    tb->SetBorderBrush(core::Color(50, 60, 70, 255));
    tb->SetSelectionColor(core::Color(100, 120, 200, 150));
    tb->ApplyTheme(theme::Theme::Dark());

    // Extra TextBox branch coverage:
    // UTF-8 forward/backward skip, punctuation/underscore/space/word double-click,
    // click while IME composing, PointerMoved when not selecting & drag selecting across UTF-8,
    // PointerReleased when not selecting, empty IME commit, Backspace at 0, Delete with no selection
    // and at end, Right with selection, LostFocus while selecting, Control::OnTextChanged handler,
    // InsertText empty & within maxLength, GetSelectedText empty, Copy/Cut/Paste edge cases,
    // SetCaretIndex while composing, same-value setters, OnRender edge cases
    {
        auto tb2 = std::make_shared<controls::TextBox>();
        std::uint32_t baseTextEv = 0;
        static_cast<controls::Control&>(*tb2).OnTextChanged([&baseTextEv](compat::string_view) -> void {
            ++baseTextEv;
        });

        // No-op setters with same values
        tb2->SetReadOnly(false);
        tb2->SetIsPassword(false);
        tb2->SetPasswordChar('*');
        tb2->SetPasswordChar('#'); // while password == false
        tb2->SetPlaceholder("");
        tb2->SetFontSize(tb2->GetFontSize());
        tb2->SetFontFamily(tb2->GetFontFamily());
        tb2->SetPlaceholderColor(core::Color(1, 2, 3, 255));
        tb2->SetPlaceholderColor(core::Color(1, 2, 3, 255));

        // Empty TextBox OnRender (no placeholder) & zero-height render & borderThickness == 0
        tb2->Arrange(core::Rect(0.0f, 0.0f, 120.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            tb2->OnRender(dc);
        }
        tb2->SetBorderThickness(0.0f);
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        tb2->SetBorderThickness(1.0f);

        // Empty selection & clipboard edge cases
        assert(tb2->GetSelectedText().empty());
        tb2->Copy();
        tb2->Cut();
        tb2->InsertText(""); // empty text, no selection
        tb2->SetMaxLength(20);
        tb2->InsertText("OK"); // fits within maxLength
        tb2->SetMaxLength(0);
        tb2->SetText("");

        // PointerMoved when not selecting & PointerReleased when not selecting
        SendPointer(tb2.get(), input::StandardEvents::PointerMoved, core::Point(10.0f, 10.0f));
        SendPointer(tb2.get(), input::StandardEvents::PointerReleased, core::Point(10.0f, 10.0f));

        // IME composing on empty TextBox (compBefore empty, compAfter empty)
        input::FocusManager::Get().SetFocus(tb2.get());
        {
            input::ImeCompositionEventArgs imeComp(input::StandardEvents::ImeComposition, tb2.get(), "中", 1, false);
            input::EventRoute route(tb2.get());
            route.DispatchBubble(input::StandardEvents::ImeComposition, imeComp);
        }
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);

        // SetCaretIndex while IME composition is active
        tb2->SetCaretIndex(0);

        // Click while IME composition is active clears composition
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left);
        assert(tb2->GetCompositionText().empty());

        // Commit empty IME composition
        {
            input::ImeCompositionEventArgs imeEmpty(input::StandardEvents::ImeComposition, tb2.get(), "", 0, true);
            input::EventRoute route(tb2.get());
            route.DispatchBubble(input::StandardEvents::ImeComposition, imeEmpty);
        }

        // UTF-8 forward/backward navigation & Delete (no selection + at end) + Backspace at 0
        tb2->SetText("中文!");
        tb2->SetCaretIndex(0);
        SendKeyDown(tb2.get(), input::Key::Left); // PrevCharIndex(0)
        SendKeyDown(tb2.get(), input::Key::Backspace); // caret == 0
        SendKeyDown(tb2.get(), input::Key::Right); // SkipUtf8ContinuationForward across "中"
        assert(tb2->GetCaretIndex() == 3);
        SendKeyDown(tb2.get(), input::Key::Delete); // deletes "文" with no selection
        assert(tb2->GetText() == "中!");
        SendKeyDown(tb2.get(), input::Key::End);
        SendKeyDown(tb2.get(), input::Key::Delete); // caret == size

        // Selection collapsed by Right arrow (no Shift)
        tb2->Select(0, 3);
        SendKeyDown(tb2.get(), input::Key::Right);
        assert(tb2->GetSelectedText().empty());

        // Double-click punctuation "!!!", spaces "   ", word "word", underscore "___", UTF-8 "中"
        tb2->SetText("!!!");
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
        tb2->SetText("   ");
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
        tb2->SetText("___");
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
        tb2->SetText("word");
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);
        tb2->SetText("中文");
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        SendPointer(tb2.get(), input::StandardEvents::PointerPressed, core::Point(8.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 1);
        SendPointer(tb2.get(), input::StandardEvents::PointerMoved, core::Point(30.0f, 16.0f), pal::RawMouseButton::Left);
        // LostFocus while m_isSelecting == true
        input::FocusManager::Get().ClearFocus();

        // Render with selection + empty composition (already) and with selection + active composition
        input::FocusManager::Get().SetFocus(tb2.get());
        tb2->SelectAll();
        {
            input::ImeCompositionEventArgs imeComp(input::StandardEvents::ImeComposition, tb2.get(), "測", 1, false);
            input::EventRoute route(tb2.get());
            route.DispatchBubble(input::StandardEvents::ImeComposition, imeComp);
        }
        LayoutAndRender(tb2.get(), 120.0f, 32.0f);
        input::FocusManager::Get().ClearFocus();

        // Fresh ApplyTheme with default background, border, font
        controls::TextBox freshTb;
        freshTb.ApplyTheme(theme::Theme::Light());
        (void)baseTextEv;
    }

    compat::println("  [PASS] TextBox coverage");
}

// -----------------------------------------------------------------------------
// 15. Remaining Gaps: ContentControl, Label, PictureBox, Separator, TextBlock
// -----------------------------------------------------------------------------

/// <summary>
/// Covers remaining branches in ContentControl, Label, PictureBox, Separator, and TextBlock.
/// 覆蓋 ContentControl、Label、PictureBox、Separator 與 TextBlock 之剩餘分支。
/// </summary>
static auto TestRemainingControlsCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;
    namespace theme = cppui::theme;

    // ContentControl
    controls::ContentControl cc;
    ExpectThrows<std::invalid_argument>([&cc]() -> void {
        cc.SetContent(std::shared_ptr<core::UIElement>{});
    });
    cc.SetContent("Initial");
    cc.SetContent(cc.GetContent()); // same pointer no-op
    cc.SetText("Updated");
    assert(cc.GetText() == "Updated");
    cc.SetFontFamily("Consolas");
    cc.SetFontSize(13.0f);
    cc.SetFontWeight(text::FontWeight::Bold);
    cc.SetFontStyle(text::FontStyle::Italic);
    cc.SetFont(text::FontDescriptor("Arial", 14.0f));
    cc.SetForeground(core::Color(220, 220, 220, 255));
    LayoutAndRender(&cc, 120.0f, 32.0f);

    // Non-TextBlock nested Control content forwarding
    auto nestedCtrl = std::make_shared<controls::Button>("Nested");
    cc.SetContent(nestedCtrl);
    assert(cc.GetContentText().empty());
    cc.SetFontFamily("Verdana");
    cc.SetFontSize(15.0f);
    cc.SetFontWeight(text::FontWeight::Normal);
    cc.SetFontStyle(text::FontStyle::Normal);
    cc.SetFont(text::FontDescriptor("Segoe UI", 12.0f));
    cc.SetForeground(core::Color(255, 255, 255, 255));
    cc.SetContentText("Replaced");
    assert(cc.GetContentText() == "Replaced");

    // Empty ContentControl measure/arrange/render
    controls::ContentControl emptyCc;
    LayoutAndRender(&emptyCc, 50.0f, 20.0f);

    // Label target focus forwarding
    controls::Label l1;
    controls::Label l2("Name:");
    auto targetBox = std::make_shared<controls::TextBox>();
    controls::Label l3(std::make_shared<controls::TextBlock>("Elem:"));
    l2.SetTarget(targetBox.get());
    SendPointer(&l2, input::StandardEvents::PointerPressed, core::Point(5.0f, 5.0f));
    assert(targetBox->IsFocused());
    targetBox->SetEnabled(false);
    input::FocusManager::Get().ClearFocus();
    SendPointer(&l2, input::StandardEvents::PointerPressed, core::Point(5.0f, 5.0f));
    assert(!targetBox->IsFocused());
    l1.SetTarget(nullptr);
    SendPointer(&l1, input::StandardEvents::PointerPressed, core::Point(5.0f, 5.0f));
    (void)l3;

    // PictureBox all 5 size modes + Load error handling
    controls::PictureBox emptyPb;
    LayoutAndRender(&emptyPb, 100.0f, 100.0f);
    ExpectThrows<std::invalid_argument>([&emptyPb]() -> void {
        static_cast<void>(emptyPb.Load(""));
    });
    assert(emptyPb.Load("nonexistent_coverage_image.png"));
    assert(emptyPb.GetImage() != nullptr);
    emptyPb.SetImageLocation("nonexistent_coverage_image.png");
    assert(!emptyPb.GetImageLocation().empty());

    auto bmp = std::make_shared<graphics::Bitmap>(64U, 32U);
    controls::PictureBox pb(bmp);
    assert(pb.GetImage() == bmp);
    pb.SetImage(bmp); // same no-op
    pb.SetSizeMode(graphics::PictureBoxSizeMode::Normal);
    assert(pb.GetSizeMode() == graphics::PictureBoxSizeMode::Normal);
    LayoutAndRender(&pb, 100.0f, 100.0f);
    pb.SetSizeMode(graphics::PictureBoxSizeMode::StretchImage);
    LayoutAndRender(&pb, 100.0f, 100.0f);
    pb.SetSizeMode(graphics::PictureBoxSizeMode::AutoSize);
    LayoutAndRender(&pb, 100.0f, 100.0f);
    pb.SetSizeMode(graphics::PictureBoxSizeMode::CenterImage);
    LayoutAndRender(&pb, 100.0f, 100.0f);
    pb.SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
    LayoutAndRender(&pb, 32.0f, 16.0f);
    LayoutAndRender(&pb, 128.0f, 128.0f);
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        pb.Measure(core::Size(10.0f, 10.0f));
        pb.Arrange(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        static_cast<core::UIElement&>(pb).OnRender(dc); // empty view bounds
    }

    // Separator H/V + Fail-Fast + explicit color
    controls::Separator sepH;
    controls::Separator sepV(layout::Orientation::Vertical);
    ExpectThrows<std::invalid_argument>([&sepH]() -> void {
        sepH.SetThickness(-1.0f);
    });
    sepH.SetThickness(2.0f);
    sepH.SetThickness(2.0f);
    sepH.SetOrientation(layout::Orientation::Horizontal);
    LayoutAndRender(&sepH, 100.0f, 20.0f); // Default theme line color + Horizontal (accounts for vertical margin 4+4)
    sepH.SetLineColor(core::Color(255, 0, 0, 255));
    LayoutAndRender(&sepH, 100.0f, 20.0f); // Explicit line color + Horizontal
    sepV.SetOrientation(layout::Orientation::Horizontal);
    sepV.SetOrientation(layout::Orientation::Vertical);
    LayoutAndRender(&sepV, 20.0f, 100.0f); // Default theme line color + Vertical (accounts for horizontal margin 4+4)
    {
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sepH.Arrange(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        sepH.OnRender(dc);
    }

    // TextBlock wrapping/alignment/trimming/empty/transparent/theme
    controls::TextBlock tbEmpty;
    LayoutAndRender(&tbEmpty, 100.0f, 24.0f);
    controls::TextBlock tb("Sample text block for wrapping coverage");
    tb.SetText("Sample text block for wrapping coverage");
    tb.SetFont(text::FontDescriptor("Arial", 14.0f));
    tb.SetFontSize(16.0f);
    tb.SetFontSize(16.0f);
    tb.SetFontFamily("Segoe UI");
    tb.SetFontFamily("Segoe UI");
    tb.SetFontWeight(text::FontWeight::Bold);
    tb.SetFontStyle(text::FontStyle::Italic);
    tb.SetTextWrapping(text::TextWrapping::WordWrap);
    tb.SetTextWrapping(text::TextWrapping::WordWrap);
    tb.SetTextAlignment(text::TextAlignment::Center);
    tb.SetTextAlignment(text::TextAlignment::Center);
    tb.SetTextTrimming(text::TextTrimming::CharacterEllipsis);
    tb.SetTextTrimming(text::TextTrimming::CharacterEllipsis);
    LayoutAndRender(&tb, 120.0f, 60.0f);
    tb.Measure(core::Size(0.0f, 24.0f)); // WordWrap with availableSize.width <= 0
    {
        // Dirty TextBlock OnRender without calling Measure first
        controls::TextBlock dirtyTb("Rendered while dirty");
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        dirtyTb.OnRender(dc);
    }
    tb.SetTextWrapping(text::TextWrapping::NoWrap);
    LayoutAndRender(&tb, 0.0f, 24.0f);
    tb.SetForeground(core::Color(255, 255, 255, 0));
    LayoutAndRender(&tb, 120.0f, 24.0f); // alpha == 0 early return
    tb.ApplyTheme(theme::Theme::Light());
    controls::TextBlock tbDefaultTheme("Default");
    tbDefaultTheme.ApplyTheme(theme::Theme::Dark());

    compat::println("  [PASS] ContentControl, Label, PictureBox, Separator, TextBlock coverage");
}

// -----------------------------------------------------------------------------
// 16. Fluent DSL Coverage
// -----------------------------------------------------------------------------

/// <summary>
/// Covers every factory, modifier, overload, Signal binding, and dynamic_cast branch in Fluent.hpp.
/// 覆蓋 Fluent.hpp 中所有工廠函式、屬性修飾子、多載、Signal 綁定與 dynamic_cast 分支。
/// </summary>
static auto TestFluentDslCoverage() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;
    namespace graphics = cppui::graphics;
    namespace layout = cppui::layout;
    namespace reactive = cppui::reactive;
    namespace text = cppui::text;

    // Default UIBuilder<T>() and implicit conversions + operator-> / operator*
    dsl::UIBuilder<controls::Button> defaultBtn;
    defaultBtn->SetWidth(90.0f);
    (*defaultBtn).SetHeight(28.0f);
    std::shared_ptr<controls::Button> btnPtr = defaultBtn;
    std::shared_ptr<core::UIElement> elemPtr = defaultBtn;
    std::shared_ptr<core::Visual> visPtr = defaultBtn;
    assert(btnPtr != nullptr && elemPtr != nullptr && visPtr != nullptr);
    (void)btnPtr;
    (void)elemPtr;
    (void)visPtr;

    // Border factory (with child and without child) + all Border-branch modifiers
    auto emptyBorder = dsl::Border();
    assert(emptyBorder.Get()->GetChild() == nullptr);
    (void)emptyBorder;
    auto styledBorder = dsl::Border(dsl::TextBlock("Inside"))
        .Background(core::Color(20, 30, 40, 255))
        .BorderBrush(core::Color(80, 90, 100, 255))
        .BorderThickness(core::Thickness(1.0f))
        .BorderThickness(2.0f)
        .BorderThickness(2.0f, 1.0f)
        .BorderThickness(1.0f, 2.0f, 3.0f, 4.0f)
        .CornerRadius(6.0f)
        .Padding(core::Thickness(2.0f))
        .Padding(4.0f)
        .Padding(6.0f, 3.0f)
        .Padding(1.0f, 2.0f, 3.0f, 4.0f)
        .Margin(core::Thickness(1.0f))
        .Margin(2.0f)
        .Margin(3.0f, 4.0f)
        .Margin(1.0f, 2.0f, 3.0f, 4.0f)
        .MinWidth(20.0f)
        .MaxWidth(400.0f)
        .MinHeight(10.0f)
        .MaxHeight(300.0f)
        .AutoSize(true)
        .HorizontalAlignment(layout::HorizontalAlignment::Stretch)
        .VerticalAlignment(layout::VerticalAlignment::Center)
        .Visibility(layout::Visibility::Visible)
        .Visible(false)
        .Visible(true)
        .Opacity(0.8f)
        .Focusable(true)
        .TabIndex(2)
        .TabStop(true)
        .Row(0)
        .Column(0)
        .RowSpan(1)
        .ColumnSpan(1)
        .Left(5.0f)
        .Top(6.0f)
        .DataContext(std::make_shared<std::uint32_t>(7U));
    assert(styledBorder.Get()->GetChild() != nullptr);

    // TextBlock modifiers & Signal BindText (TextBlock branch)
    reactive::Signal<std::int32_t> counterSig(42);
    auto tbBuilder = dsl::TextBlock("Initial")
        .Foreground(core::Color(240, 240, 245, 255))
        .FontSize(18.0f)
        .FontFamily("Segoe UI")
        .FontWeight(text::FontWeight::Bold)
        .FontStyle(text::FontStyle::Italic)
        .Text("Updated")
        .BindText(counterSig, [](const std::int32_t v) -> std::string {
            return "Val=" + std::to_string(v);
        });
    assert(tbBuilder.Get()->GetText() == "Val=42");
    counterSig.Set(99);
    assert(tbBuilder.Get()->GetText() == "Val=99");
    (void)tbBuilder;

    // Control modifiers & Signal BindText (Control branch) + Command + OnPaint
    auto cmd = std::make_shared<TestCommand>(true);
    std::uint32_t btnClicks = 0;
    auto btnBuilder = dsl::Button("Go")
        .Name("dslBtn")
        .Tag(std::make_shared<std::uint32_t>(1U))
        .Enabled(true)
        .Cursor(controls::CursorType::Hand)
        .Anchor(controls::AnchorStyles::Top | controls::AnchorStyles::Left)
        .Dock(controls::DockStyle::None)
        .Bounds(0.0f, 0.0f, 100.0f, 32.0f)
        .Font(text::FontDescriptor("Arial", 13.0f))
        .FontSize(14.0f)
        .FontFamily("Consolas")
        .FontWeight(text::FontWeight::SemiBold)
        .FontStyle(text::FontStyle::Normal)
        .Background(core::Color(30, 60, 120, 255))
        .Foreground(core::Color(255, 255, 255, 255))
        .BorderBrush(core::Color(50, 90, 160, 255))
        .BorderThickness(1.0f)
        .CornerRadius(4.0f)
        .Padding(6.0f)
        .Text("Run")
        .Command(cmd)
        .OnClick([&btnClicks]() -> void { ++btnClicks; })
        .OnPaint([](cppui::graphics::Graphics&) -> void {})
        .BindText(counterSig, [](const std::int32_t v) -> std::string {
            return "Btn=" + std::to_string(v);
        });
    assert(btnBuilder.Get()->GetText() == "Btn=99");
    (void)btnClicks;

    // RadioButton factory + Checked + OnCheckedChanged + GroupName
    std::uint32_t rbChanges = 0;
    auto rbBuilder = dsl::RadioButton("Choice A")
        .GroupName("DslGroup")
        .OnCheckedChanged([&rbChanges](const bool) -> void { ++rbChanges; })
        .Checked(true);
    assert(rbBuilder.Get()->IsChecked());
    assert(rbChanges == 1);
    (void)rbBuilder;
    (void)rbChanges;

    // CheckBox factory + Checked + OnCheckedChanged
    std::uint32_t cbChanges = 0;
    auto cbBuilder = dsl::CheckBox("Agree")
        .OnCheckedChanged([&cbChanges](const bool) -> void { ++cbChanges; })
        .Checked(true);
    assert(cbBuilder.Get()->IsChecked());
    assert(cbChanges == 1);
    (void)cbBuilder;
    (void)cbChanges;

    // ProgressBar factory + all modifiers + OnValueChanged
    std::uint32_t pbChanges = 0;
    auto pbBuilder = dsl::ProgressBar(0.0f, 100.0f, 20.0f)
        .Orientation(layout::Orientation::Vertical)
        .Minimum(10.0f)
        .Maximum(90.0f)
        .Step(5.0f)
        .Indeterminate(true)
        .OnValueChanged([&pbChanges](const float) -> void { ++pbChanges; })
        .Value(50.0f);
    assert(ApproxEq(pbBuilder.Get()->GetValue(), 50.0f));
    assert(pbBuilder.Get()->IsIndeterminate());
    assert(pbChanges == 1);
    (void)pbBuilder;
    (void)pbChanges;

    // Slider factory + all modifiers + OnValueChanged
    std::uint32_t slChanges = 0;
    auto slBuilder = dsl::Slider(0.0f, 100.0f, 10.0f)
        .Orientation(layout::Orientation::Vertical)
        .Minimum(0.0f)
        .Maximum(200.0f)
        .SmallChange(2.0f)
        .LargeChange(20.0f)
        .OnValueChanged([&slChanges](const float) -> void { ++slChanges; })
        .Value(75.0f);
    assert(ApproxEq(slBuilder.Get()->GetValue(), 75.0f));
    assert(slChanges == 1);
    (void)slBuilder;
    (void)slChanges;

    // Separator factory + Orientation + Thickness
    auto sepH = dsl::Separator();
    auto sepV = dsl::Separator(layout::Orientation::Vertical)
        .Orientation(layout::Orientation::Horizontal)
        .Thickness(3.0f);
    assert(sepH.Get()->GetOrientation() == layout::Orientation::Horizontal);
    assert(ApproxEq(sepV.Get()->GetThickness(), 3.0f));
    (void)sepH;
    (void)sepV;

    // ListBox factory + Items + SelectedIndex + OnSelectedIndexChanged
    std::int32_t lbSel = -1;
    auto lbBuilder = dsl::ListBox()
        .Items({ "Alpha", "Beta", "Gamma" })
        .OnSelectedIndexChanged([&lbSel](const std::int32_t idx) -> void { lbSel = idx; })
        .SelectedIndex(1);
    assert(lbBuilder.Get()->GetItemCount() == 3);
    assert(lbSel == 1);
    (void)lbBuilder;
    (void)lbSel;

    // TextBox factory + Placeholder + OnTextChanged + Label Target
    auto txtBuilder = dsl::TextBox("Type here")
        .Placeholder("New hint")
        .OnTextChanged([](compat::string_view) -> void {});
    auto lblBuilder = dsl::Label("Field:")
        .Target(txtBuilder.Get().get());
    assert(lblBuilder.Get()->GetTarget() == txtBuilder.Get().get());

    // PictureBox factory + Image + SizeMode + BindImage
    auto bmp1 = std::make_shared<graphics::Bitmap>(16U, 16U);
    auto bmp2 = std::make_shared<graphics::Bitmap>(32U, 32U);
    reactive::Signal<std::shared_ptr<graphics::Bitmap>> imgSig(bmp1);
    auto picBuilder = dsl::PictureBox(bmp1)
        .Image(bmp2)
        .SizeMode(graphics::PictureBoxSizeMode::Zoom)
        .BindImage(imgSig);
    imgSig.Set(bmp2);
    assert(picBuilder.Get()->GetImage() == bmp2);
    (void)picBuilder;

    // Container factories including nullptr child filtering
    auto vstack = dsl::VStack({ nullptr, btnBuilder, styledBorder }).Spacing(6.0f).Orientation(layout::Orientation::Vertical);
    auto hstack = dsl::HStack({ nullptr, lblBuilder, txtBuilder }).Spacing(4.0f).Orientation(layout::Orientation::Horizontal);
    auto grid = dsl::Grid({ nullptr, vstack, hstack });
    assert(grid.Get()->GetChildren().size() == 2);
    (void)grid;

    // Exercise false branches of dynamic_cast checks on a plain core::UIElement subclass
    struct PlainElement final : public core::UIElement {};
    dsl::UIBuilder<PlainElement> plain;
    plain.Background(core::Color(0, 0, 0, 255))
        .Foreground(core::Color(0, 0, 0, 255))
        .BorderBrush(core::Color(0, 0, 0, 255))
        .BorderThickness(1.0f)
        .CornerRadius(2.0f)
        .Padding(3.0f)
        .FontSize(12.0f)
        .FontFamily("Arial")
        .FontWeight(text::FontWeight::Normal)
        .FontStyle(text::FontStyle::Normal)
        .Spacing(4.0f)
        .Orientation(layout::Orientation::Horizontal)
        .OnClick([]() -> void {})
        .Checked(true)
        .OnCheckedChanged([](const bool) -> void {})
        .Name("plain")
        .Tag(nullptr)
        .Enabled(true)
        .Cursor(controls::CursorType::Arrow)
        .Anchor(controls::AnchorStyles::None)
        .Dock(controls::DockStyle::None)
        .Bounds(0.0f, 0.0f, 10.0f, 10.0f)
        .Font(text::FontDescriptor("Arial", 12.0f))
        .OnPaint([](cppui::graphics::Graphics&) -> void {})
        .Text("ignored")
        .Placeholder("ignored")
        .OnTextChanged([](compat::string_view) -> void {})
        .BindText(counterSig, [](const std::int32_t v) -> std::string { return std::to_string(v); })
        .Command(cmd)
        .Image(bmp1)
        .SizeMode(graphics::PictureBoxSizeMode::Normal)
        .BindImage(imgSig)
        .GroupName("none")
        .Value(1.0f)
        .Minimum(0.0f)
        .Maximum(10.0f)
        .Step(1.0f)
        .SmallChange(1.0f)
        .LargeChange(5.0f)
        .Indeterminate(false)
        .OnValueChanged([](const float) -> void {})
        .Thickness(1.0f)
        .Target(nullptr)
        .Items({ "X" })
        .SelectedIndex(0)
        .OnSelectedIndexChanged([](const std::int32_t) -> void {});

    // Empty DataContext guard (null m_element)
    dsl::UIBuilder<PlainElement> nullElem{ std::shared_ptr<PlainElement>{} };
    nullElem.DataContext(nullptr);

    compat::println("  [PASS] Fluent DSL coverage");
}

// -----------------------------------------------------------------------------
// 17. Wave 3 Targeted Branch Coverage
// -----------------------------------------------------------------------------

/// <summary>
/// Minimal mock clipboard used to test empty and non-empty TextBox paste paths deterministically.
/// 用於決定性測試 TextBox 貼上空/非空內容分支之模擬剪貼簿。
/// </summary>
class MockClipboard final : public cppui::pal::IClipboard {
public:
    /// <summary>
    /// Checks whether the mock clipboard currently holds non-empty text.
    /// 檢查模擬剪貼簿目前是否含有非空文字。
    /// </summary>
    /// <returns>True when text is non-empty. / 若文字非空傳回 true。</returns>
    COMPAT_NODISCARD auto ContainsText() const -> bool override {
        return !m_text.empty();
    }

    /// <summary>
    /// Returns the stored mock clipboard text.
    /// 回傳儲存於模擬剪貼簿之文字。
    /// </summary>
    /// <returns>Stored text string. / 已儲存之文字字串。</returns>
    COMPAT_NODISCARD auto GetText() const -> std::string override {
        return m_text;
    }

    /// <summary>
    /// Stores UTF-8 text in the mock clipboard.
    /// 將 UTF-8 文字儲存至模擬剪貼簿。
    /// </summary>
    /// <param name="text">Text to store. / 欲儲存之文字。</param>
    auto SetText(compat::string_view text) -> void override {
        m_text.assign(text.data(), text.size());
    }

    /// <summary>
    /// Clears the mock clipboard text.
    /// 清空模擬剪貼簿文字。
    /// </summary>
    auto Clear() -> void override {
        m_text.clear();
    }

private:
    std::string m_text;
};

/// <summary>
/// Minimal mock inspector hook for covering InputManager DevTools picker and F12 branches.
/// 用於覆蓋 InputManager DevTools 選取器與 F12 分支之模擬掛鉤。
/// </summary>
class MockInspectorHook final : public cppui::input::IInputInspectorHook {
public:
    /// <summary>
    /// Queries whether picker mode is currently active.
    /// 查詢選取器模式目前是否啟用。
    /// </summary>
    /// <returns>Active picker flag. / 選取器啟用旗標。</returns>
    COMPAT_NODISCARD auto IsPickerActive() const noexcept -> bool override {
        return m_pickerActive;
    }

    /// <summary>
    /// Records mouse-move picker notifications.
    /// 記錄選取器滑鼠移動通知。
    /// </summary>
    /// <param name="hitUI">Hit element pointer. / 命中之元件指標。</param>
    auto OnMouseMove([[maybe_unused]] cppui::core::UIElement* const hitUI) -> void override {
        ++m_moveCount;
    }

    /// <summary>
    /// Records mouse-down picker notifications.
    /// 記錄選取器滑鼠按下通知。
    /// </summary>
    /// <param name="hitUI">Hit element pointer. / 命中之元件指標。</param>
    auto OnMouseDown([[maybe_unused]] cppui::core::UIElement* const hitUI) -> void override {
        ++m_downCount;
    }

    /// <summary>
    /// Records F12 shortcut invocations.
    /// 記錄 F12 快捷鍵觸發次數。
    /// </summary>
    /// <param name="root">Visual tree root reference. / 視覺樹根節點引用。</param>
    auto OnF12Pressed([[maybe_unused]] cppui::core::UIElement& root) -> void override {
        ++m_f12Count;
    }

    /// <summary>
    /// Sets whether the mock picker reports active state.
    /// 設定模擬選取器是否回報為啟用狀態。
    /// </summary>
    /// <param name="active">New active state. / 新的啟用狀態。</param>
    auto SetPickerActive(const bool active) noexcept -> void {
        m_pickerActive = active;
    }

    /// <summary>
    /// Gets the recorded mouse-move count.
    /// 取得記錄之滑鼠移動次數。
    /// </summary>
    /// <returns>Move count. / 移動次數。</returns>
    COMPAT_NODISCARD auto GetMoveCount() const noexcept -> std::uint32_t {
        return m_moveCount;
    }

    /// <summary>
    /// Gets the recorded mouse-down count.
    /// 取得記錄之滑鼠按下次數。
    /// </summary>
    /// <returns>Down count. / 按下次數。</returns>
    COMPAT_NODISCARD auto GetDownCount() const noexcept -> std::uint32_t {
        return m_downCount;
    }

    /// <summary>
    /// Gets the recorded F12 invocation count.
    /// 取得記錄之 F12 觸發次數。
    /// </summary>
    /// <returns>F12 count. / F12 觸發次數。</returns>
    COMPAT_NODISCARD auto GetF12Count() const noexcept -> std::uint32_t {
        return m_f12Count;
    }

private:
    bool m_pickerActive = false;
    std::uint32_t m_moveCount = 0;
    std::uint32_t m_downCount = 0;
    std::uint32_t m_f12Count = 0;
};

/// <summary>
/// Non-UIElement ILightDismissable mock for InputManager registration and dismissal edge cases.
/// 非 UIElement 之 ILightDismissable 模擬實作，用於測試 InputManager 浮層註冊與收合邊界分支。
/// </summary>
class MockLightDismissable final : public cppui::input::ILightDismissable {
public:
    /// <summary>
    /// Constructs a mock popup with configurable stays-open state and placement target.
    /// 建構具備可配置常開狀態與錨定目標之模擬浮層。
    /// </summary>
    /// <param name="staysOpen">Initial stays-open flag. / 初始常開旗標。</param>
    /// <param name="target">Optional placement target. / 可選之錨定目標。</param>
    MockLightDismissable(const bool staysOpen, cppui::core::UIElement* const target = nullptr) noexcept
        : m_staysOpen(staysOpen)
        , m_target(target) {}

    /// <summary>
    /// Queries whether the mock popup stays open on outside clicks.
    /// 查詢模擬浮層於外部點擊時是否維持開啟。
    /// </summary>
    /// <returns>Stays-open flag. / 常開旗標。</returns>
    COMPAT_NODISCARD auto StaysOpen() const noexcept -> bool override {
        return m_staysOpen;
    }

    /// <summary>
    /// Returns the mock placement target pointer.
    /// 回傳模擬錨定目標指標。
    /// </summary>
    /// <returns>Placement target pointer. / 錨定目標指標。</returns>
    COMPAT_NODISCARD auto PlacementTarget() const noexcept -> cppui::core::UIElement* override {
        return m_target;
    }

    /// <summary>
    /// Updates the mock open state.
    /// 更新模擬開啟狀態。
    /// </summary>
    /// <param name="open">New open state. / 新的開啟狀態。</param>
    auto SetIsOpen(const bool open) -> void override {
        m_isOpen = open;
    }

    /// <summary>
    /// Queries whether the mock popup is currently open.
    /// 查詢模擬浮層目前是否為開啟狀態。
    /// </summary>
    /// <returns>Open state flag. / 開啟狀態旗標。</returns>
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool {
        return m_isOpen;
    }

private:
    bool m_staysOpen = false;
    bool m_isOpen = true;
    cppui::core::UIElement* m_target = nullptr;
};

/// <summary>
/// Test UIElement that invalidates Measure during Arrange to exercise LayoutManager oscillation defense.
/// 在 Arrange 期間無效化 Measure 之測試元件，用於覆蓋 LayoutManager 震盪防護分支。
/// </summary>
class OscillatingElement final : public cppui::core::UIElement {
public:
    /// <summary>
    /// Returns a fixed desired size.
    /// 回傳固定期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size. / 可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride([[maybe_unused]] const cppui::core::Size availableSize) -> cppui::core::Size override {
        return cppui::core::Size(50.0f, 20.0f);
    }

    /// <summary>
    /// Repeatedly invalidates Measure until a bounded counter expires.
    /// 重複無效化 Measure 直到達上限，以觸發 LayoutManager 震盪偵測。
    /// </summary>
    /// <param name="finalSize">Final arranged size. / 最終排列尺寸。</param>
    auto ArrangeOverride([[maybe_unused]] const cppui::core::Size finalSize) -> void override {
        if (m_remaining > 0) {
            --m_remaining;
            InvalidateMeasure();
        }
    }

private:
    std::uint32_t m_remaining = 10;
};

/// <summary>
/// Child UIElement that calls RemoveChild on its parent Panel during destruction.
/// 於解構期間對父 Panel 呼叫 RemoveChild 之測試子元件，用於覆蓋 Panel::m_isDestroying 分支。
/// </summary>
class SelfRemovingChild final : public cppui::core::UIElement {
public:
    /// <summary>
    /// Constructs a child referencing its owning Panel.
    /// 建構持有父 Panel 指標之測試子元件。
    /// </summary>
    /// <param name="owner">Owning panel pointer. / 所屬 Panel 指標。</param>
    explicit SelfRemovingChild(cppui::layout::Panel* const owner) noexcept
        : m_owner(owner) {}

    /// <summary>
    /// Attempts to detach from the owner Panel during destruction.
    /// 於解構期間嘗試從父 Panel 移除自身。
    /// </summary>
    ~SelfRemovingChild() override {
        if (m_owner != nullptr) {
            m_owner->RemoveChild(this);
        }
    }

private:
    cppui::layout::Panel* m_owner = nullptr;
};

/// <summary>
/// Targeted branch coverage tests covering remaining reachable branches across Wave 3 target files.
/// 針對第三波目標檔案之剩餘可達分支進行精準覆蓋率測試。
/// </summary>
static auto TestWave3BranchCoverage() -> void {
    namespace app = cppui::app;
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;
    namespace graphics = cppui::graphics;
    namespace input = cppui::input;
    namespace ioc = cppui::ioc;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;
    namespace reactive = cppui::reactive;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;
    namespace theme = cppui::theme;

    // 1. TextBox remaining branches
    {
        auto mockClip = std::make_shared<MockClipboard>();
        pal::Clipboard::SetCustomClipboard(mockClip);

        auto tb = std::make_shared<controls::TextBox>();
        tb->OnTextChanged(std::function<void(compat::string_view)>{}); // null handler
        tb->SetText("A");
        tb->SetCaretIndex(1);
        SendKeyDown(tb.get(), input::Key::Left); // SkipUtf8ContinuationBackward(pos == 0)
        tb->SetText("AB");
        tb->SetCaretIndex(2);
        SendKeyDown(tb.get(), input::Key::Left); // SkipUtf8ContinuationBackward(non-continuation)
        tb->SetCaretIndex(1);
        SendKeyDown(tb.get(), input::Key::Right); // SkipUtf8ContinuationForward(non-continuation)
        SendKeyDown(tb.get(), input::Key::Right); // SkipUtf8ContinuationForward(pos == size)

        // Ctrl + non-shortcut key
        SendKeyDown(tb.get(), input::Key::Z, pal::KeyModifiers::Control);

        // Double-click on empty TextBox
        tb->SetText("");
        LayoutAndRender(tb.get(), 140.0f, 32.0f);
        SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);

        // Click left edge & double-click past end of text
        tb->SetText("HelloWorld");
        LayoutAndRender(tb.get(), 140.0f, 32.0f);
        SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(0.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 1);
        SendPointer(tb.get(), input::StandardEvents::PointerMoved, core::Point(135.0f, 16.0f), pal::RawMouseButton::Left);
        SendPointer(tb.get(), input::StandardEvents::PointerMoved, core::Point(0.0f, 16.0f), pal::RawMouseButton::Left);
        SendPointer(tb.get(), input::StandardEvents::PointerReleased, core::Point(0.0f, 16.0f), pal::RawMouseButton::Left);
        SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(138.0f, 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 2);

        // Empty clipboard paste branch & GetSelectedText non-empty
        tb->Select(0, 5);
        assert(!tb->GetSelectedText().empty());
        mockClip->Clear();
        tb->Paste();

        // Password mode with empty text & explicit font during ApplyTheme
        tb->SetIsPassword(true);
        tb->SetText("");
        tb->SetFontSize(15.0f);
        LayoutAndRender(tb.get(), 140.0f, 32.0f);
        tb->ApplyTheme(theme::Theme::Dark());

        // IME composition cursor offset > 0 and == 0, empty and non-empty text
        input::FocusManager::Get().SetFocus(tb.get());
        {
            input::ImeCompositionEventArgs ime0(input::StandardEvents::ImeComposition, tb.get(), "ab", 0, false);
            input::EventRoute r(tb.get());
            r.DispatchBubble(input::StandardEvents::ImeComposition, ime0);
        }
        static_cast<void>(tb->GetCaretRect());
        tb->SetText("Hi");
        tb->SetCaretIndex(1);
        {
            input::ImeCompositionEventArgs ime1(input::StandardEvents::ImeComposition, tb.get(), "cd", 1, false);
            input::EventRoute r(tb.get());
            r.DispatchBubble(input::StandardEvents::ImeComposition, ime1);
        }
        static_cast<void>(tb->GetCaretRect());
        LayoutAndRender(tb.get(), 140.0f, 32.0f);

        // Zero-width OnRender early return
        tb->Arrange(core::Rect(0.0f, 0.0f, 0.0f, 32.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            tb->OnRender(dc);
        }

        input::FocusManager::Get().ClearFocus();
        pal::Clipboard::SetCustomClipboard(nullptr);
    }

    // 2. InputManager remaining branches
    {
        auto& im = input::InputManager::Get();
        im.ResetState();
        layout::StackPanel root;
        auto child = std::make_shared<controls::Button>("Target");
        child->SetWidth(100.0f);
        child->SetHeight(30.0f);
        root.AddChild(child);
        root.Measure(core::Size(300.0f, 200.0f));
        root.Arrange(core::Rect(0.0f, 0.0f, 300.0f, 200.0f));

        // Non-UIElement ILightDismissable mock + StaysOpen == true + click on placement target
        MockLightDismissable staysOpenPopup(true, child.get());
        MockLightDismissable targetPopup(false, child.get());
        im.RegisterOpenPopup(&staysOpenPopup);
        im.RegisterOpenPopup(&targetPopup);
        assert(im.GetOpenPopups().size() == 2);

        pal::RawMouseEventData moveOnChild{};
        moveOnChild.position = core::Point(20.0f, 10.0f);
        pal::RawMouseEventData moveOutside{};
        moveOutside.position = core::Point(500.0f, 500.0f);
        pal::RawMouseEventData downOnChild{};
        downOnChild.position = core::Point(20.0f, 10.0f);
        downOnChild.button = pal::RawMouseButton::Left;
        pal::RawMouseEventData downOutside{};
        downOutside.position = core::Point(500.0f, 500.0f);
        downOutside.button = pal::RawMouseButton::Left;

        // Hover onto child then off to nullptr
        im.ProcessMouseMove(root, moveOnChild, pal::KeyModifiers::None);
        im.ProcessMouseMove(root, moveOutside, pal::KeyModifiers::None);
        assert(im.GetHoveredElement() == nullptr);

        // Inspector hook picker active on move/down (hit child and miss root) + F12 / 0x77
        MockInspectorHook hook;
        hook.SetPickerActive(true);
        im.SetInspectorHook(&hook);
        im.ProcessMouseMove(root, moveOnChild, pal::KeyModifiers::None);
        im.ProcessMouseDown(root, downOnChild, pal::KeyModifiers::None); // inside placementTarget
        assert(targetPopup.IsOpen());
        assert(staysOpenPopup.IsOpen());
        im.ProcessMouseDown(root, downOutside, pal::KeyModifiers::None); // outside: closes targetPopup, keeps staysOpenPopup
        assert(!targetPopup.IsOpen());
        assert(staysOpenPopup.IsOpen());
        assert(hook.GetMoveCount() >= 1);
        assert(hook.GetDownCount() >= 2);
        im.UnregisterOpenPopup(&targetPopup);
        im.UnregisterOpenPopup(&staysOpenPopup);

        // CapturePointer overrides hit target in ProcessMouseDown & ProcessMouseUp fallback to root
        im.CapturePointer(child.get());
        im.ProcessMouseDown(root, downOutside, pal::KeyModifiers::None);
        im.ReleasePointerCapture(child.get());
        im.ProcessMouseUp(root, downOutside, pal::KeyModifiers::None);

        // F12 and 0x77 with hook active
        pal::RawKeyEventData f12Key{};
        f12Key.virtualKey = static_cast<std::uint32_t>(input::Key::F12);
        im.ProcessKeyDown(root, f12Key, pal::KeyModifiers::None);
        pal::RawKeyEventData altKey{};
        altKey.virtualKey = 0x77U;
        im.ProcessKeyDown(root, altKey, pal::KeyModifiers::None);
        assert(hook.GetF12Count() == 2);
        im.SetInspectorHook(nullptr);
        im.ProcessKeyDown(root, f12Key, pal::KeyModifiers::None);

        // ProcessKeyUp and ProcessImeEndComposition with and without focused element
        input::FocusManager::Get().SetFocus(child.get());
        pal::RawKeyEventData keyA{};
        keyA.virtualKey = static_cast<std::uint32_t>(input::Key::A);
        im.ProcessKeyUp(root, keyA, pal::KeyModifiers::None);
        im.ProcessImeEndComposition(root);
        input::FocusManager::Get().ClearFocus();
        im.ProcessKeyUp(root, keyA, pal::KeyModifiers::None);
        im.ProcessImeEndComposition(root);

        im.ResetState();
    }

    // 3. EventRoute empty / dead-token UAF protection branches
    {
        input::EventRoute nullRoute(nullptr);
        input::RoutedEventArgs dummyArgs(input::StandardEvents::KeyDown, nullptr);
        nullRoute.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, dummyArgs);
        nullRoute.DispatchDirect(input::StandardEvents::PointerEntered, dummyArgs);
        nullRoute.DispatchBubble(input::StandardEvents::KeyDown, dummyArgs);
        nullRoute.DispatchTunnel(input::StandardEvents::PreviewKeyDown, dummyArgs);

        // Destroy child during tunnel phase to cover dead LifetimeToken checks in Dispatch
        auto parent = std::make_shared<layout::StackPanel>();
        auto ephemeral = std::make_shared<controls::Button>("Temp");
        parent->AddChild(ephemeral);
        parent->AddHandler(input::StandardEvents::PreviewKeyDown, [&parent, &ephemeral](input::RoutedEventArgs&) -> void {
            if (ephemeral) {
                parent->RemoveChild(ephemeral);
                ephemeral.reset();
            }
        });
        input::EventRoute route(ephemeral.get());
        input::KeyEventArgs kargs(input::StandardEvents::KeyDown, ephemeral.get(), input::Key::A);
        route.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, kargs);
        assert(!ephemeral);
    }

    // 4. DataGrid remaining branches
    {
        controls::DataGrid dg;
        dg.AddColumn("ID", controls::DataGridLength::Pixel(60.0f));
        dg.AddColumn("Name", controls::DataGridLength::Auto());
        dg.AddRow({ "B", "Second" });
        dg.AddRow({ "A" }); // short row missing col 1
        dg.AddRow({ "C" }); // short row missing col 1
        LayoutAndRender(&dg, 200.0f, 120.0f);
        dg.SortByColumn(1); // no sort handler + short rows on both sides
        // Click header outside all column widths
        SendPointer(&dg, input::StandardEvents::PointerPressed, core::Point(195.0f, 10.0f), pal::RawMouseButton::Left);
        // Key::Down from -1 selects 0; Key::Down at last row is no-op
        dg.SetSelectedIndex(-1);
        SendKeyDown(&dg, input::Key::Down);
        assert(dg.GetSelectedIndex() == 0);
        dg.SetSelectedIndex(2);
        SendKeyDown(&dg, input::Key::Down);
        assert(dg.GetSelectedIndex() == 2);
        // Render with contentW == 0 (huge horizontal padding)
        dg.SetPadding(core::Thickness(120.0f, 0.0f, 120.0f, 0.0f));
        LayoutAndRender(&dg, 200.0f, 120.0f);
    }

    // 5. Popup remaining branches (Top/Right/Left auto-flip & normal, Mouse/Custom, empty size fallback, destroyed overlay)
    {
        auto form = std::make_shared<app::Form>();
        form->SetFormSize(400, 300);
        auto canvas = std::make_shared<layout::Canvas>();
        auto anchor = std::make_shared<controls::Button>("Anchor");
        anchor->SetWidth(80.0f);
        anchor->SetHeight(30.0f);
        layout::Canvas::SetLeft(*anchor, 10.0f);
        layout::Canvas::SetTop(*anchor, 10.0f);
        canvas->AddChild(anchor);
        form->SetContent(canvas);
        form->Measure(core::Size(400.0f, 300.0f));
        form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

        auto popup = std::make_shared<controls::Popup>(); // empty content -> desired == 0 fallback
        popup->SetPlacementTarget(anchor.get());
        popup->SetPlacementMode(controls::PlacementMode::Top); // flips down near top edge
        popup->SetIsOpen(true);
        popup->SetPlacementMode(controls::PlacementMode::Left); // flips right near left edge
        popup->SetPlacementMode(controls::PlacementMode::Mouse);
        popup->SetPlacementMode(controls::PlacementMode::Custom);
        popup->SetWidth(100.0f);
        popup->SetHeight(40.0f);
        popup->SetPlacementMode(controls::PlacementMode::Right); // fits right
        layout::Canvas::SetLeft(*anchor, 310.0f);
        layout::Canvas::SetTop(*anchor, 250.0f);
        form->Measure(core::Size(400.0f, 300.0f));
        form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        popup->SetPlacementMode(controls::PlacementMode::Right); // flips left near right edge
        popup->SetPlacementMode(controls::PlacementMode::Top); // fits top near bottom edge
        popup->SetPlacementMode(controls::PlacementMode::Left); // fits left near right edge
        popup->SetIsOpen(false);
        // Test unattached Popup (no overlay layer)
        controls::Popup standalone;
        standalone.SetIsOpen(true);
        standalone.SetIsOpen(false);
    }

    // 6. TreeView remaining branches
    {
        controls::TreeView tv;
        auto root1 = tv.AddRootItem("Root1");
        auto leaf = root1->AddItem("Leaf");
        (void)leaf;
        auto root2 = tv.AddRootItem("Root2");
        (void)root2;
        root1->SetExpanded(true);
        LayoutAndRender(&tv, 200.0f, 120.0f);

        // Keys when m_selectedItem == nullptr
        tv.SetSelectedItem(nullptr);
        SendKeyDown(&tv, input::Key::Right);
        SendKeyDown(&tv, input::Key::Left);
        SendKeyDown(&tv, input::Key::Down);
        assert(tv.GetSelectedItem() == root1.get());
        SendKeyDown(&tv, input::Key::Down); // Leaf
        SendKeyDown(&tv, input::Key::Down); // Root2
        SendKeyDown(&tv, input::Key::Down); // stays on Root2 (last item)
        assert(tv.GetSelectedItem() == root2.get());

        // Click expander zone on leaf (no children) vs parent
        SendPointer(&tv, input::StandardEvents::PointerPressed, core::Point(25.0f, 28.0f), pal::RawMouseButton::Left);

        // Render with contentW == 0
        tv.SetPadding(core::Thickness(120.0f, 0.0f, 120.0f, 0.0f));
        LayoutAndRender(&tv, 200.0f, 120.0f);
    }

    // 7. VirtualizingStackPanel remaining branches
    {
        layout::VirtualizingStackPanel vsp(layout::Orientation::Vertical);
        vsp.SetOrientation(layout::Orientation::Vertical); // same no-op
        vsp.SetItemCount(0); // same no-op
        vsp.SetItemExtent(24.0f); // same no-op
        vsp.SetItemExtent(-5.0f); // ignored
        vsp.UpdateViewport(0.0f, 0.0f); // itemCount == 0
        vsp.SetItemCount(50);
        // No generator set yet -> Measure with 0, normal, and huge availableSize
        vsp.Measure(core::Size(0.0f, 0.0f));
        vsp.Measure(core::Size(200.0f, 100.0f));
        vsp.Measure(core::Size(1e10f, 1e10f));
        vsp.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));

        // Generator returning nullptr on odd indices, no recycler set
        vsp.SetContainerGenerator([](const std::size_t idx) -> std::shared_ptr<core::UIElement> {
            if (idx % 2 == 1) {
                return nullptr;
            }
            return std::make_shared<controls::TextBlock>("Item " + std::to_string(idx));
        });
        vsp.UpdateViewport(0.0f, 100.0f);
        vsp.Measure(core::Size(200.0f, 100.0f));
        vsp.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));
        // Scroll far down to force recycling without m_recycler
        vsp.UpdateViewport(600.0f, 100.0f);
        // Now attach recycler and scroll back up
        std::uint32_t recycledCount = 0;
        vsp.SetContainerRecycler([&recycledCount](std::size_t, core::UIElement*) -> void {
            ++recycledCount;
        });
        vsp.UpdateViewport(0.0f, 100.0f);
        (void)recycledCount;

        // Horizontal orientation with 0, normal, and huge availableSize
        vsp.SetOrientation(layout::Orientation::Horizontal);
        vsp.Measure(core::Size(200.0f, 0.0f));
        vsp.Measure(core::Size(200.0f, 40.0f));
        vsp.Measure(core::Size(200.0f, 1e10f));
        vsp.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 40.0f));
    }

    // 8. Button remaining branches
    {
        auto btn = std::make_shared<controls::Button>("Act");
        LayoutAndRender(btn.get(), 100.0f, 32.0f);
        // Non-left mouse button press ignored
        SendPointer(btn.get(), input::StandardEvents::PointerPressed, core::Point(10.0f, 10.0f), pal::RawMouseButton::Right);
        assert(!btn->IsPressed());

        // OnClick(ClickEventHandler) invoked with non-Button source via bubbling from a child
        std::uint32_t handlerHits = 0;
        btn->OnClick([&handlerHits](controls::Button&) -> void { ++handlerHits; });
        auto plainSrc = std::make_shared<ExposedControl>();
        btn->AddVisualChild(plainSrc);
        input::RoutedEventArgs foreignArgs(controls::Button::ClickEvent, plainSrc.get());
        plainSrc->RaiseEvent(foreignArgs);
        assert(handlerHits == 0);

        // Command with CanExecute == false
        auto disabledCmd = std::make_shared<TestCommand>(false);
        btn->SetCommand(disabledCmd);
        btn->PerformClick();
        assert(disabledCmd->GetExecuteCount() == 0);
        btn->SetEnabled(true);

        // All Horizontal/Vertical ContentAlignment enum values
        const layout::HorizontalAlignment hAligns[] = {
            layout::HorizontalAlignment::Left,
            layout::HorizontalAlignment::Center,
            layout::HorizontalAlignment::Right,
            layout::HorizontalAlignment::Stretch
        };
        const layout::VerticalAlignment vAligns[] = {
            layout::VerticalAlignment::Top,
            layout::VerticalAlignment::Center,
            layout::VerticalAlignment::Bottom,
            layout::VerticalAlignment::Stretch
        };
        for (const auto ha : hAligns) {
            btn->SetHorizontalContentAlignment(ha);
            for (const auto va : vAligns) {
                btn->SetVerticalContentAlignment(va);
                btn->Arrange(core::Rect(0.0f, 0.0f, 120.0f, 40.0f));
            }
        }
        // Zero height / zero border thickness / transparent border OnRender
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            btn->OnRender(dc);
        }
        btn->Arrange(core::Rect(0.0f, 0.0f, 0.0f, 32.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            btn->OnRender(dc);
        }
        btn->SetBorderBrush(core::Color(0, 0, 0, 0));
        LayoutAndRender(btn.get(), 100.0f, 32.0f);
    }

    // 9. Control remaining branches
    {
        ExposedControl ec;
        ec.SetEnabled(true); // same no-op
        ec.SetVisibility(layout::Visibility::Collapsed);
        assert(!ec.IsVisible());
        assert(!ec.Focus());
        ec.SetVisibility(layout::Visibility::Visible);
        assert(ec.IsVisible());
        // GetLocation / GetSize while m_isArrangeValid == false
        const core::Point loc = ec.GetLocation();
        const core::Size sz = ec.GetSize();
        ec.SetSize(sz); // same size no-op
        (void)loc;
        // RenderBackgroundAndBorder with zero width & zero height
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            ec.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 0.0f, 20.0f));
            ec.CallRenderBgBorder(dc, core::Rect(0.0f, 0.0f, 20.0f, 0.0f));
        }
        // Update() when valid vs invalid
        ec.Arrange(core::Rect(0.0f, 0.0f, 80.0f, 40.0f));
        ec.Update();
        ec.InvalidateArrange();
        ec.Update();
        // OnClickCore / OnDoubleClickCore with no handlers
        ec.CallCoreHooks();
        ec.OnClick([]() -> void {});
        ec.OnDoubleClick([]() -> void {});
        ec.CallCoreHooks();
    }

    // 10. ListBox remaining branches
    {
        controls::ListBox lb;
        lb.OnSelectedIndexChanged(std::function<void(std::int32_t)>{}); // null handler
        // Key::Down on empty ListBox
        SendKeyDown(&lb, input::Key::Down);
        assert(lb.GetSelectedItem().empty());
        lb.AddItem("One");
        lb.AddItem("Two");
        lb.AddItem("Three");
        lb.SetSelectedIndex(1);
        assert(lb.GetSelectedItem() == "Two");
        // InsertItem before and after selectedIndex
        lb.InsertItem(0, "Zero");
        assert(lb.GetSelectedIndex() == 2);
        lb.InsertItem(4, "Four");
        assert(lb.GetSelectedIndex() == 2);
        // RemoveItem before and after selectedIndex
        lb.RemoveItem(0);
        assert(lb.GetSelectedIndex() == 1);
        lb.RemoveItem(3);
        assert(lb.GetSelectedIndex() == 1);
        // PointerPressed in top padding (relY < 0) and below last item
        LayoutAndRender(&lb, 140.0f, 120.0f);
        SendPointer(&lb, input::StandardEvents::PointerPressed, core::Point(10.0f, 0.0f), pal::RawMouseButton::Left);
        SendPointer(&lb, input::StandardEvents::PointerPressed, core::Point(10.0f, 118.0f), pal::RawMouseButton::Left);
        // Virtualization disabled OnRender & zero contentW OnRender
        lb.SetVirtualizationEnabled(false);
        LayoutAndRender(&lb, 140.0f, 120.0f);
        lb.SetPadding(core::Thickness(100.0f, 0.0f, 100.0f, 0.0f));
        LayoutAndRender(&lb, 140.0f, 120.0f);
    }

    // 11. LayoutManager remaining branches
    {
        layout::LayoutManager mgr;
        layout::StackPanel root;
        auto child = std::make_shared<controls::Button>("LM");
        root.AddChild(child);
        mgr.ResetStats();
        mgr.UpdateLayout(root, core::Size(200.0f, 100.0f)); // fullPass
        mgr.UpdateLayout(root, core::Size(200.0f, 100.0f)); // clean no-op
        mgr.UpdateLayout(root, core::Size(200.0f, 120.0f)); // height changed only
        child->InvalidateMeasure();
        mgr.UpdateLayout(root, core::Size(200.0f, 120.0f)); // dirty subtree partial pass

        // Oscillation detection branch (bounded iterations)
        OscillatingElement osc;
        mgr.SetMaxIterations(3U);
        assert(mgr.GetMaxIterations() == 3U);
        mgr.UpdateLayout(osc, core::Size(100.0f, 60.0f));
        assert(mgr.GetStats().totalOscillations >= 1);
        mgr.SetMaxIterations(layout::LayoutManager::kDefaultMaxLayoutIterations);
    }

    // 12. ComboBox remaining branches
    {
        controls::ComboBox cb;
        assert(cb.GetSelectedItem().empty());
        cb.SetSelectedIndex(-2); // ignored
        cb.SetSelectedIndex(5);  // ignored
        cb.AddItem("First");
        cb.AddItem("Second"); // selectedIndex != -1
        cb.InsertItem(1, "Middle"); // selectedIndex != -1
        cb.AddSelectionChangedHandler(nullptr);
        cb.SetSelectedIndex(1);
        cb.SetSelectedIndex(-1);
        assert(cb.GetSelectedItem().empty());
        cb.SetIsDropDownOpen(true);
        assert(cb.IsDropDownOpen());
        // Destructor closes open dropdown popup cleanly
    }

    // 13. PictureBox remaining branches
    {
        auto bmp = std::make_shared<graphics::Bitmap>(64U, 32U);
        controls::PictureBox pb(bmp);
        pb.SetImageLocation(""); // empty location branch
        pb.SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
        pb.Measure(core::Size(0.0f, 16.0f));  // availableSize.width == 0
        pb.Measure(core::Size(32.0f, 0.0f));  // availableSize.height == 0
        pb.Measure(core::Size(128.0f, 64.0f)); // larger than image
        // Zero-width OnRender
        pb.Arrange(core::Rect(0.0f, 0.0f, 0.0f, 50.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            static_cast<core::UIElement&>(pb).OnRender(dc);
        }
    }

    // 14. Signal.hpp remaining branches
    {
        reactive::Signal<std::int32_t> sig(10);
        std::uint32_t fires = 0;
        const auto id = sig.Subscribe([&fires](const std::int32_t) -> void { ++fires; });
        sig.Set(10); // equal value -> no notification
        assert(fires == 0);
        sig.Set(20);
        assert(fires == 1);
        sig.Unsubscribe(999999U); // non-existent id
        sig.Unsubscribe(id);

        // Bind with null target & destroyed target
        sig.Bind(std::shared_ptr<controls::TextBlock>{}, [](controls::TextBlock&, const std::int32_t) -> void {});
        {
            auto tempTb = std::make_shared<controls::TextBlock>();
            sig.Bind(tempTb, [](controls::TextBlock& t, const std::int32_t v) -> void {
                t.SetText(std::to_string(v));
            });
        }
        sig.Set(30); // weakTarget.lock() returns null
    }

    // 15. Panel.cpp remaining branches
    {
        layout::StackPanel sp;
        ExpectThrows<std::invalid_argument>([&sp]() -> void {
            sp.RemoveChild(std::shared_ptr<core::UIElement>{});
        });
        assert(sp.GetChild(0) == nullptr);
        assert(sp.GetChild(99) == nullptr);
        auto child = std::make_shared<SelfRemovingChild>(&sp);
        sp.AddChild(child);
        assert(sp.GetChild(0) == child.get());
        child.reset(); // Destroyed inside ~Panel sets m_isDestroying == true before child dtor calls RemoveChild
    }

    // 16. ThemeManager.cpp remaining branches
    {
        auto& tm = theme::ThemeManager::Get();
        tm.SetThemeMode(theme::ThemeMode::HighContrast);
        assert(tm.GetCurrentTheme().GetMode() == theme::ThemeMode::HighContrast);
        tm.SetThemeMode(theme::ThemeMode::Custom);
        assert(tm.GetCurrentTheme().GetMode() == theme::ThemeMode::Custom);
        ExpectThrows<std::invalid_argument>([&tm]() -> void {
            static_cast<void>(tm.AddThemeChangedHandler(nullptr));
        });
        std::size_t h2 = 0;
        const std::size_t h1 = tm.AddThemeChangedHandler([&tm, &h2](const theme::Theme&) -> void {
            if (h2 != 0) {
                tm.RemoveThemeChangedHandler(h2);
                h2 = 0;
            }
        });
        h2 = tm.AddThemeChangedHandler([](const theme::Theme&) -> void {});
        tm.SetThemeMode(theme::ThemeMode::Dark);
        tm.RemoveThemeChangedHandler(h1);
        tm.RemoveThemeChangedHandler(h2);
    }

    // 17. ServiceCollection.cpp remaining branches
    {
        struct DummySvc {
            std::uint32_t value = 42U;
        };
        ioc::ServiceCollection sc;
        sc.AddSingleton<DummySvc>(std::function<std::shared_ptr<DummySvc>(ioc::IServiceProvider&)>{
            [](ioc::IServiceProvider&) -> std::shared_ptr<DummySvc> {
                return std::make_shared<DummySvc>();
            }
        });
        const auto sp = sc.BuildServiceProvider();
        const auto s1 = sp->GetService<DummySvc>();
        const auto s2 = sp->GetService<DummySvc>();
        assert(s1 != nullptr && s1 == s2);
        (void)s1;
        (void)s2;

        // Moved-from ServiceCollection Fail-Fast guards
        ioc::ServiceCollection moved = std::move(sc);
        ExpectThrows<std::runtime_error>([&sc]() -> void {
            sc.AddTransient<DummySvc>();
        });
        ExpectThrows<std::runtime_error>([&sc]() -> void {
            static_cast<void>(sc.BuildServiceProvider());
        });
        (void)moved;
    }

    // 18. Fluent.hpp null concrete UIBuilder false dynamic_cast branches
    {
        reactive::Signal<std::int32_t> sig(1);
        reactive::Signal<std::shared_ptr<graphics::Bitmap>> imgSig(nullptr);
        auto cmd = std::make_shared<TestCommand>(true);
        dsl::UIBuilder<controls::Button> nullBtn(nullptr);
        nullBtn.Background(core::Color(0, 0, 0, 255))
            .Foreground(core::Color(0, 0, 0, 255))
            .BorderBrush(core::Color(0, 0, 0, 255))
            .BorderThickness(1.0f)
            .CornerRadius(2.0f)
            .Padding(3.0f)
            .FontSize(12.0f)
            .FontFamily("Arial")
            .FontWeight(text::FontWeight::Normal)
            .FontStyle(text::FontStyle::Normal)
            .OnClick([]() -> void {})
            .Name("null")
            .Tag(nullptr)
            .Enabled(true)
            .Cursor(controls::CursorType::Arrow)
            .Anchor(controls::AnchorStyles::None)
            .Dock(controls::DockStyle::None)
            .Bounds(0.0f, 0.0f, 10.0f, 10.0f)
            .Font(text::FontDescriptor("Arial", 12.0f))
            .OnPaint([](graphics::Graphics&) -> void {})
            .Text("null")
            .BindText(sig, [](const std::int32_t v) -> std::string { return std::to_string(v); })
            .Command(cmd)
            .DataContext(nullptr);

        dsl::UIBuilder<layout::Border> nullBorder(nullptr);
        nullBorder.Background(core::Color(0, 0, 0, 255))
            .BorderBrush(core::Color(0, 0, 0, 255))
            .BorderThickness(1.0f)
            .CornerRadius(2.0f)
            .Padding(3.0f);

        dsl::UIBuilder<controls::TextBlock> nullTb(nullptr);
        nullTb.Foreground(core::Color(0, 0, 0, 255))
            .FontSize(12.0f)
            .FontFamily("Arial")
            .FontWeight(text::FontWeight::Normal)
            .FontStyle(text::FontStyle::Normal)
            .Text("null")
            .BindText(sig, [](const std::int32_t v) -> std::string { return std::to_string(v); });

        dsl::UIBuilder<controls::TextBox> nullTbox(nullptr);
        nullTbox.Placeholder("null").OnTextChanged([](compat::string_view) -> void {});

        dsl::UIBuilder<controls::CheckBox> nullCb(nullptr);
        nullCb.Checked(true).OnCheckedChanged([](const bool) -> void {});

        dsl::UIBuilder<controls::RadioButton> nullRb(nullptr);
        nullRb.GroupName("g").Checked(true).OnCheckedChanged([](const bool) -> void {});

        dsl::UIBuilder<controls::ProgressBar> nullPb(nullptr);
        nullPb.Orientation(layout::Orientation::Horizontal)
            .Value(1.0f).Minimum(0.0f).Maximum(10.0f).Step(1.0f).Indeterminate(false)
            .OnValueChanged([](const float) -> void {});

        dsl::UIBuilder<controls::Slider> nullSl(nullptr);
        nullSl.Orientation(layout::Orientation::Horizontal)
            .Value(1.0f).Minimum(0.0f).Maximum(10.0f).SmallChange(1.0f).LargeChange(2.0f)
            .OnValueChanged([](const float) -> void {});

        dsl::UIBuilder<controls::Separator> nullSep(nullptr);
        nullSep.Orientation(layout::Orientation::Horizontal).Thickness(1.0f);

        dsl::UIBuilder<controls::ListBox> nullLb(nullptr);
        nullLb.Items({ "a" }).SelectedIndex(0).OnSelectedIndexChanged([](const std::int32_t) -> void {});

        dsl::UIBuilder<controls::Label> nullLbl(nullptr);
        nullLbl.Target(nullptr);

        dsl::UIBuilder<controls::PictureBox> nullPic(nullptr);
        nullPic.Image(nullptr).SizeMode(graphics::PictureBoxSizeMode::Normal).BindImage(imgSig);

        dsl::UIBuilder<layout::StackPanel> nullSp(nullptr);
        nullSp.Spacing(2.0f).Orientation(layout::Orientation::Vertical);
    }

    compat::println("  [PASS] Wave 3 targeted branch coverage");
}

/// <summary>
/// Test ViewModelBase subclass exposing NotifyPropertyChanged for direct coverage.
/// 公開 NotifyPropertyChanged 供單元測試驗證之測試 ViewModelBase 子類別。
/// </summary>
class TestViewModel final : public cppui::mvvm::ViewModelBase {
public:
    /// <summary>
    /// Updates the sample value and raises property-changed notification.
    /// 更新範例數值並觸發屬性變更通知。
    /// </summary>
    /// <param name="value">New value. / 新數值。</param>
    auto SetValue(const std::int32_t value) -> void {
        static_cast<void>(SetProperty(m_value, value, "Value"));
    }

    /// <summary>
    /// Directly emits a property-changed notification for testing.
    /// 直接觸發屬性變更通知以供測試。
    /// </summary>
    /// <param name="name">Property name view. / 屬性名稱視圖。</param>
    auto Raise(const compat::string_view name) -> void {
        NotifyPropertyChanged(name);
    }

private:
    std::int32_t m_value = 0;
};

/// <summary>
/// Test UIElement that invalidates Arrange during Arrange to exercise LayoutManager oscillation branches.
/// 在 Arrange 期間僅無效化 Arrange 之測試元件，用於覆蓋 LayoutManager 震盪與 dirty 組合分支。
/// </summary>
class ArrangeOscillatingElement final : public cppui::core::UIElement {
public:
    /// <summary>
    /// Returns a fixed desired size.
    /// 回傳固定期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size. / 可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride([[maybe_unused]] const cppui::core::Size availableSize) -> cppui::core::Size override {
        return cppui::core::Size(40.0f, 20.0f);
    }

    /// <summary>
    /// Repeatedly invalidates Arrange while leaving Measure valid.
    /// 保持 Measure 有效但重複無效化 Arrange。
    /// </summary>
    /// <param name="finalSize">Final arranged size. / 最終排列尺寸。</param>
    auto ArrangeOverride([[maybe_unused]] const cppui::core::Size finalSize) -> void override {
        InvalidateMeasure();
        InvalidateArrange();
    }
};

/// <summary>
/// Light-dismiss mock whose SetIsOpen invokes a custom callback for re-entrant unregister testing.
/// 支援於 SetIsOpen 執行自訂回呼之模擬浮層，用於測試重入註銷分支。
/// </summary>
class CallbackLightDismissable final : public cppui::input::ILightDismissable {
public:
    /// <summary>
    /// Constructs a callback-driven mock popup.
    /// 建構由回呼驅動之模擬浮層。
    /// </summary>
    /// <param name="onClose">Callback invoked on SetIsOpen(false). / 關閉時呼叫之回呼函式。</param>
    explicit CallbackLightDismissable(std::function<void()> onClose)
        : m_onClose(std::move(onClose)) {}

    /// <summary>
    /// Returns false so outside clicks attempt dismissal.
    /// 回傳 false 以允許外部點擊觸發自動關閉。
    /// </summary>
    /// <returns>Always false. / 固定為 false。</returns>
    COMPAT_NODISCARD auto StaysOpen() const noexcept -> bool override {
        return false;
    }

    /// <summary>
    /// Returns nullptr placement target.
    /// 回傳空錨定目標。
    /// </summary>
    /// <returns>Always nullptr. / 固定為 nullptr。</returns>
    COMPAT_NODISCARD auto PlacementTarget() const noexcept -> cppui::core::UIElement* override {
        return nullptr;
    }

    /// <summary>
    /// Runs the configured callback when closing.
    /// 於關閉時觸發設定之回呼函式。
    /// </summary>
    /// <param name="open">New open state. / 新的開啟狀態。</param>
    auto SetIsOpen(const bool open) -> void override {
        if (!open && m_onClose) {
            m_onClose();
        }
    }

private:
    std::function<void()> m_onClose;
};

/// <summary>
/// Wave 4 targeted branch coverage tests covering remaining reachable branches across
/// controls, layout, input, core, diagnostics, MVVM, IoC, and geometry helpers.
/// 第四波精準分支覆蓋率測試，涵蓋控制項、排版、輸入、核心、診斷、MVVM、IoC 與幾何之剩餘可達分支。
/// </summary>
static auto TestWave4BranchCoverage() -> void {
    namespace app = cppui::app;
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace diagnostics = cppui::diagnostics;
    namespace graphics = cppui::graphics;
    namespace input = cppui::input;
    namespace ioc = cppui::ioc;
    namespace layout = cppui::layout;
    namespace mvvm = cppui::mvvm;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace theme = cppui::theme;

    // 1. TextBox: trailing-hit edge, zero border thickness with opaque brush, explicit Control font, IME caret at 0
    {
        auto tb = std::make_shared<controls::TextBox>();
        tb->SetText("HelloWorld");
        tb->SetBorderBrush(core::Color(120, 120, 120, 255));
        tb->SetBorderThickness(core::Thickness(0.0f));
        LayoutAndRender(tb.get(), 200.0f, 32.0f);

        // Sweep clicks across text to cover trailing-hit true/false at interior and end positions
        for (std::int32_t x = 0; x <= 140; x += 3) {
            SendPointer(tb.get(), input::StandardEvents::PointerPressed, core::Point(static_cast<float>(x), 16.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 1);
            SendPointer(tb.get(), input::StandardEvents::PointerMoved, core::Point(static_cast<float>(x + 5), 16.0f), pal::RawMouseButton::Left);
            SendPointer(tb.get(), input::StandardEvents::PointerReleased, core::Point(static_cast<float>(x + 5), 16.0f), pal::RawMouseButton::Left);
        }

        // Control::SetFontSize sets m_hasExplicitFont = true so TextBox::ApplyTheme hits the false branch
        static_cast<controls::Control&>(*tb).SetFontSize(15.0f);
        tb->ApplyTheme(theme::Theme::Light());

        // IME composition with non-empty text and caret at 0, cursor == 0 and cursor > 0
        tb->SetText("Hi");
        tb->SetCaretIndex(0);
        input::FocusManager::Get().SetFocus(tb.get());
        {
            input::ImeCompositionEventArgs ime0(input::StandardEvents::ImeComposition, tb.get(), "xy", 0, false);
            input::EventRoute r(tb.get());
            r.DispatchBubble(input::StandardEvents::ImeComposition, ime0);
            static_cast<void>(tb->GetCaretRect());
        }
        {
            input::ImeCompositionEventArgs ime1(input::StandardEvents::ImeComposition, tb.get(), "xy", 1, false);
            input::EventRoute r(tb.get());
            r.DispatchBubble(input::StandardEvents::ImeComposition, ime1);
            static_cast<void>(tb->GetCaretRect());
        }
        // Reset IME composition
        {
            input::ImeCompositionEventArgs imeCommit(input::StandardEvents::ImeComposition, tb.get(), "", 0, true);
            input::EventRoute r(tb.get());
            r.DispatchBubble(input::StandardEvents::ImeComposition, imeCommit);
        }
        // Check empty-bounds Form hosting (form != nullptr && platformWindow == nullptr)
        auto form = std::make_shared<app::Form>();
        form->SetContent(tb);
        tb->SetCaretIndex(1);
        input::FocusManager::Get().ClearFocus();
    }

    // 2. InputManager: real Popup hit-test, Escape dead-token dismissal, PruneDeadPopups, picker-off hook, re-entrant unregister
    {
        auto& im = input::InputManager::Get();
        im.ResetState();

        auto form = std::make_shared<app::Form>();
        form->SetFormSize(400, 300);
        auto canvas = std::make_shared<layout::Canvas>();
        auto anchor = std::make_shared<controls::Button>("Anchor");
        anchor->SetWidth(80.0f);
        anchor->SetHeight(30.0f);
        layout::Canvas::SetLeft(*anchor, 10.0f);
        layout::Canvas::SetTop(*anchor, 10.0f);
        canvas->AddChild(anchor);
        form->SetContent(canvas);
        form->Measure(core::Size(400.0f, 300.0f));
        form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

        auto popupContent = std::make_shared<controls::Button>("InsidePopup");
        popupContent->SetWidth(120.0f);
        popupContent->SetHeight(40.0f);
        auto realPopup = std::make_shared<controls::Popup>(popupContent);
        realPopup->SetPlacementTarget(anchor.get());
        realPopup->SetPlacementMode(controls::PlacementMode::Bottom);
        realPopup->SetStaysOpen(false);
        realPopup->SetIsOpen(true);
        if (auto* const ol = form->GetOverlayLayer()) {
            ol->Measure(core::Size(400.0f, 300.0f));
            ol->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
            form->BringVisualChildToFront(ol);
        }
        form->Measure(core::Size(400.0f, 300.0f));
        form->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        realPopup->UpdatePlacement();

        // Inspector hook set with pickerMode == false
        MockInspectorHook hook;
        hook.SetPickerActive(false);
        im.SetInspectorHook(&hook);

        pal::RawMouseEventData moveOnAnchor{};
        moveOnAnchor.position = core::Point(20.0f, 20.0f);
        im.ProcessMouseMove(*form, moveOnAnchor, pal::KeyModifiers::None);

        // Click on anchor (inside placementTarget, outside popup element)
        pal::RawMouseEventData downOnAnchor{};
        downOnAnchor.position = core::Point(20.0f, 20.0f);
        downOnAnchor.button = pal::RawMouseButton::Left;
        im.ProcessMouseDown(*form, downOnAnchor, pal::KeyModifiers::None);
        assert(realPopup->IsOpen());

        // Click inside popup element itself
        pal::RawMouseEventData downOnPopup{};
        downOnPopup.position = core::Point(20.0f, 55.0f);
        downOnPopup.button = pal::RawMouseButton::Left;
        im.ProcessMouseDown(*form, downOnPopup, pal::KeyModifiers::None);
        assert(realPopup->IsOpen());

        // Register dead-token popup and test PruneDeadPopups / GetOpenPopups / Escape dismissal
        MockLightDismissable deadMock(false, nullptr);
        core::LifetimeToken deadTok = core::LifetimeToken::Create();
        deadTok.Invalidate();
        im.RegisterOpenPopup(&deadMock, deadTok);
        static_cast<void>(im.GetOpenPopups());

        // Push another dead-token popup right before Escape so dismissTopAlivePopup skips it
        MockLightDismissable aliveMock(false, nullptr);
        im.RegisterOpenPopup(&aliveMock);
        im.RegisterOpenPopup(&deadMock, deadTok);
        pal::RawKeyEventData escKey{};
        escKey.virtualKey = static_cast<std::uint32_t>(input::Key::Escape);
        im.ProcessKeyDown(*form, escKey, pal::KeyModifiers::None);
        assert(!aliveMock.IsOpen());

        // Re-entrant unregister during ProcessMouseDown outside-click close loop
        CallbackLightDismissable* reentrantPtr = nullptr;
        CallbackLightDismissable firstMock([&im, &reentrantPtr]() -> void {
            if (reentrantPtr != nullptr) {
                im.UnregisterOpenPopup(reentrantPtr);
            }
        });
        CallbackLightDismissable secondMock([]() -> void {});
        reentrantPtr = &secondMock;
        im.RegisterOpenPopup(&firstMock);
        im.RegisterOpenPopup(&secondMock);
        pal::RawMouseEventData downOutside{};
        downOutside.position = core::Point(380.0f, 280.0f);
        downOutside.button = pal::RawMouseButton::Left;
        im.ProcessMouseDown(*form, downOutside, pal::KeyModifiers::None);
        im.UnregisterOpenPopup(&firstMock);
        im.UnregisterOpenPopup(&secondMock);

        if (realPopup->IsOpen()) {
            realPopup->Close();
        }
        im.SetInspectorHook(nullptr);
        im.ResetState();
    }

    // 3. Popup: tight window preventing flip, Right auto-flip, invalid enum default, dead overlay token, zero-width overlay
    {
        auto form = std::make_shared<app::Form>();
        form->SetFormSize(200, 120);
        auto canvas = std::make_shared<layout::Canvas>();
        auto anchor = std::make_shared<controls::Button>("A");
        anchor->SetWidth(100.0f);
        anchor->SetHeight(60.0f);
        layout::Canvas::SetLeft(*anchor, 80.0f);
        layout::Canvas::SetTop(*anchor, 30.0f);
        canvas->AddChild(anchor);
        form->SetContent(canvas);
        form->Measure(core::Size(200.0f, 120.0f));
        form->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 120.0f));

        // Large popup so neither Top nor Bottom nor Left nor Right fits -> hits false branches of flip guards
        auto bigContent = std::make_shared<controls::Button>("Big");
        bigContent->SetWidth(150.0f);
        bigContent->SetHeight(100.0f);
        auto popup = std::make_shared<controls::Popup>(bigContent);
        popup->SetPlacementTarget(anchor.get());
        popup->SetPlacementMode(controls::PlacementMode::Top);
        popup->SetIsOpen(true);
        popup->SetPlacementMode(controls::PlacementMode::Bottom);
        popup->SetPlacementMode(controls::PlacementMode::Left);
        popup->SetPlacementMode(controls::PlacementMode::Right);
        popup->SetPlacementMode(static_cast<controls::PlacementMode>(99));
        popup->Close();

        // Explicit Right auto-flip where left room IS sufficient
        auto medContent = std::make_shared<controls::Button>("Med");
        medContent->SetWidth(60.0f);
        medContent->SetHeight(30.0f);
        auto flipPopup = std::make_shared<controls::Popup>(medContent);
        flipPopup->SetPlacementTarget(anchor.get());
        flipPopup->SetPlacementMode(controls::PlacementMode::Right);
        flipPopup->SetIsOpen(true);
        flipPopup->UpdatePlacement();

        // Empty popup with explicit width/height and without overlay bounds
        auto emptySized = std::make_shared<controls::Popup>();
        emptySized->SetWidth(90.0f);
        emptySized->SetHeight(25.0f);
        emptySized->UpdatePlacement();

        // Zero-width overlay layer fallback to 800x600
        auto zeroForm = std::make_shared<app::Form>();
        zeroForm->SetFormSize(0, 0);
        auto zAnchor = std::make_shared<controls::Button>("Z");
        zeroForm->SetContent(zAnchor);
        auto zPopup = std::make_shared<controls::Popup>();
        zPopup->SetPlacementTarget(zAnchor.get());
        zPopup->SetIsOpen(true);
        zPopup->UpdatePlacement();

        // Destroy owning Form while flipPopup is still open -> covers dead m_overlayToken branch on Close()
        form.reset();
        flipPopup->Close();
        zPopup->Close();
    }

    // 4. EventRoute: dead token during DispatchBubble and DispatchTunnel
    {
        auto parent = std::make_shared<layout::StackPanel>();
        auto ephemeral = std::make_shared<controls::Button>("E");
        parent->AddChild(ephemeral);

        input::EventRoute tunnelRoute(ephemeral.get());
        parent->AddHandler(input::StandardEvents::PreviewKeyDown, [&parent, &ephemeral](input::RoutedEventArgs&) -> void {
            if (ephemeral) {
                parent->RemoveChild(ephemeral);
                ephemeral.reset();
            }
        });
        input::KeyEventArgs kTunnel(input::StandardEvents::PreviewKeyDown, ephemeral.get(), input::Key::A);
        tunnelRoute.DispatchTunnel(input::StandardEvents::PreviewKeyDown, kTunnel);

        auto parent2 = std::make_shared<layout::StackPanel>();
        auto child2 = std::make_shared<controls::Button>("C");
        parent2->AddChild(child2);
        input::EventRoute bubbleRoute(child2.get());
        child2->AddHandler(input::StandardEvents::KeyDown, [&parent2](input::RoutedEventArgs&) -> void {
            parent2.reset();
        });
        input::KeyEventArgs kBubble(input::StandardEvents::KeyDown, child2.get(), input::Key::B);
        bubbleRoute.DispatchBubble(input::StandardEvents::KeyDown, kBubble);
        assert(!parent2);
    }

    // 5. LayoutManager: width-only resize, arrange-only invalidation, Arrange-only oscillation
    {
        layout::LayoutManager mgr;
        layout::StackPanel root;
        auto child = std::make_shared<controls::Button>("L");
        root.AddChild(child);
        auto rawVisual = std::make_shared<core::Visual>();
        root.AddVisualChild(rawVisual);
        mgr.ResetStats();
        mgr.UpdateLayout(root, core::Size(200.0f, 100.0f));
        mgr.UpdateLayout(root, core::Size(220.0f, 100.0f)); // width changed only
        root.InvalidateArrange();
        mgr.UpdateLayout(root, core::Size(220.0f, 100.0f)); // arrange-only invalid

        // Arrange-only oscillation (Measure valid, Arrange invalid)
        ArrangeOscillatingElement aOsc;
        mgr.SetMaxIterations(2U);
        mgr.UpdateLayout(aOsc, core::Size(100.0f, 60.0f));
        assert(mgr.GetStats().totalOscillations >= 1);
        mgr.SetMaxIterations(layout::LayoutManager::kDefaultMaxLayoutIterations);
    }

    // 6. Grid: Collapsed child, Auto/Pixel combinations, Star(0) track
    {
        layout::Grid grid;
        grid.AddRow(layout::RowDefinition(layout::GridLength::Auto()));
        grid.AddRow(layout::RowDefinition(layout::GridLength::Pixel(40.0f)));
        grid.AddRow(layout::RowDefinition(layout::GridLength::Star(0.0f)));
        grid.AddColumn(layout::ColumnDefinition(layout::GridLength::Pixel(60.0f)));
        grid.AddColumn(layout::ColumnDefinition(layout::GridLength::Auto()));
        grid.AddColumn(layout::ColumnDefinition(layout::GridLength::Star(0.0f)));

        auto c1 = std::make_shared<controls::Button>("R0C0");
        layout::Grid::SetRow(*c1, 0);
        layout::Grid::SetColumn(*c1, 0);
        grid.AddChild(c1);

        auto c2 = std::make_shared<controls::Button>("R1C1");
        layout::Grid::SetRow(*c2, 1);
        layout::Grid::SetColumn(*c2, 1);
        grid.AddChild(c2);

        auto collapsed = std::make_shared<controls::Button>("Hidden");
        collapsed->SetVisibility(layout::Visibility::Collapsed);
        layout::Grid::SetRow(*collapsed, 2);
        layout::Grid::SetColumn(*collapsed, 2);
        grid.AddChild(collapsed);

        LayoutAndRender(&grid, 300.0f, 200.0f);
    }

    // 7. ComboBox: closed destructor, unselected GetSelectedItem, AddItem/InsertItem while selected
    {
        controls::ComboBox closedCb;
        assert(closedCb.GetSelectedItem().empty());
        closedCb.AddItem("Alpha");
        closedCb.AddItem("Beta");
        closedCb.InsertItem(1, "Mid");
        assert(!closedCb.IsDropDownOpen());
        closedCb.SetSelectedIndex(2);
        assert(closedCb.GetSelectedItem() == "Beta");
        closedCb.RemoveItem(99);
    }

    // 8. DataGrid: header left padding click, vertical-only huge padding (contentH <= 0 && contentW > 0), scroll skip
    {
        controls::DataGrid dg;
        dg.AddColumn("ID", controls::DataGridLength::Pixel(60.0f));
        dg.AddColumn("Name", controls::DataGridLength::Star(1.0f));
        for (std::uint32_t i = 0; i < 20; ++i) {
            dg.AddRow({ std::to_string(i), "Row" + std::to_string(i) });
        }
        dg.SetPadding(core::Thickness(10.0f, 100.0f, 10.0f, 100.0f));
        LayoutAndRender(&dg, 300.0f, 120.0f); // contentW > 0, contentH == 0
        // Click header in left padding zone (pt.x < leftOffset)
        SendPointer(&dg, input::StandardEvents::PointerPressed, core::Point(2.0f, 105.0f), pal::RawMouseButton::Left);
        dg.SetPadding(core::Thickness(0.0f));
        LayoutAndRender(&dg, 300.0f, 100.0f);
        dg.SetScrollOffset(120.0f);
        LayoutAndRender(&dg, 300.0f, 100.0f);
        dg.SetSelectedIndex(19);
        SendKeyDown(&dg, input::Key::Down); // already at last row
    }

    // 9. Diagnostics: VisualTreeInspector & DirtyRectTracker
    {
        auto& vti = diagnostics::VisualTreeInspector::Get();
        auto& drt = diagnostics::DirtyRectTracker::Get();
        const auto savedOpts = drt.GetOptions();

        diagnostics::DiagnosticsOptions opts{};
        opts.enableDirtyRectOverlay = true;
        opts.showFpsCounter = true;
        opts.enableVisualTreeInspector = true;
        opts.overlayDurationMs = 500U;
        drt.SetOptions(opts);
        drt.ClearDirtyRects();
        drt.Preallocate(16U);

        // Ignored degenerate dirty rects
        drt.RecordDirtyRect(core::Rect(0.0f, 0.0f, 0.0f, 10.0f));
        drt.RecordDirtyRect(core::Rect(0.0f, 0.0f, 10.0f, 0.0f));
        assert(drt.GetDirtyRectCount() == 0);

        // Valid dirty rects testing overlap, Y-disjoint, X-disjoint, and viewport clipping
        drt.RecordDirtyRect(core::Rect(10.0f, 10.0f, 40.0f, 20.0f));
        drt.RecordDirtyRect(core::Rect(20.0f, 100.0f, 40.0f, 20.0f)); // X overlaps, Y disjoint
        drt.RecordDirtyRect(core::Rect(30.0f, 15.0f, 30.0f, 25.0f));  // overlaps first
        drt.RecordDirtyRect(core::Rect(500.0f, 500.0f, 20.0f, 20.0f)); // clipped out
        const auto mEmptyVp = drt.MergeDirtyRects(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        assert(!mEmptyVp.empty());
        const auto mClipped = drt.MergeDirtyRects(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));
        assert(mClipped.size() == 2);
        assert(drt.GetMergedDirtyRects().size() == mClipped.size());

        // UpdateFps edge cases
        drt.UpdateFps(-0.5f);
        drt.UpdateFps(0.1f);
        drt.UpdateFps(0.6f);
        assert(drt.GetCurrentFps() > 0.0f);

        // RenderOverlay: zero size, normal duration, zero duration
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            drt.RenderOverlay(dc, 0.0f, 0.0f);
            drt.RenderOverlay(dc, 640.0f, 480.0f);
        }
        opts.overlayDurationMs = 0U;
        drt.SetOptions(opts);
        drt.RecordDirtyRect(core::Rect(0.0f, 0.0f, 20.0f, 20.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            drt.RenderOverlay(dc, 640.0f, 480.0f);
        }
        drt.ClearDirtyRects();

        // VisualTreeInspector
        layout::StackPanel root;
        auto child = std::make_shared<controls::Button>("Inspect");
        root.AddChild(child);
        auto nonUiVisual = std::make_shared<core::Visual>();
        root.AddVisualChild(nonUiVisual);
        root.Measure(core::Size(300.0f, 200.0f));
        root.Arrange(core::Rect(0.0f, 0.0f, 300.0f, 200.0f));

        const auto tree = vti.BuildVisualTree(&root);
        assert(tree.size() >= 2);
        assert(vti.BuildVisualTree(nullptr).empty());

        vti.SetVisible(false);
        vti.EnablePickerMode(false);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            vti.RenderOverlay(dc, 640.0f, 480.0f); // both false early return
        }

        // Picker active + visible false (covers m_impl->visible false branch at line 210)
        vti.EnablePickerMode(true);
        vti.OnMouseMove(child.get());
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            vti.RenderOverlay(dc, 0.0f, 0.0f);     // zero window size early return
            vti.RenderOverlay(dc, 640.0f, 480.0f); // picker active, panel hidden
        }

        // Visible true, inspected element with non-zero bounds, then zero bounds, then nullptr
        vti.SetVisible(true);
        vti.OnMouseDown(child.get());
        assert(vti.GetInspectedElement() == child.get());
        assert(!vti.IsPickerModeEnabled());
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            vti.RenderOverlay(dc, 640.0f, 480.0f);
        }
        controls::Button zeroBtn("Zero");
        vti.InspectElement(&zeroBtn);
        vti.EnablePickerMode(true);
        vti.SetHoveredElement(&zeroBtn);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            vti.RenderOverlay(dc, 640.0f, 480.0f);
        }
        vti.InspectElement(nullptr);
        vti.EnablePickerMode(false);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            vti.RenderOverlay(dc, 640.0f, 480.0f);
        }
        vti.OnF12Pressed(root);
        opts.enableVisualTreeInspector = false;
        drt.SetOptions(opts);
        vti.OnF12Pressed(root);
        vti.SetVisible(false);
        drt.SetOptions(savedOpts);
    }

    // 10. TreeView: ClearItems, click outside expander on indented child, vertical-only padding
    {
        controls::TreeView tv;
        auto r1 = tv.AddRootItem("R1");
        auto c1 = r1->AddItem("C1");
        r1->SetExpanded(true);
        tv.SetPadding(core::Thickness(2.0f, 100.0f, 2.0f, 100.0f));
        LayoutAndRender(&tv, 200.0f, 120.0f); // contentW > 0, contentH == 0
        tv.SetPadding(core::Thickness(2.0f));
        LayoutAndRender(&tv, 200.0f, 120.0f);
        // Click left of indented child expander (x < nodeX)
        SendPointer(&tv, input::StandardEvents::PointerPressed, core::Point(4.0f, 30.0f), pal::RawMouseButton::Left);
        r1->ClearItems();
        assert(!r1->HasChildren());
        (void)c1;
    }

    // 11. ScrollViewer: PointerExited while dragging thumb, SetHorizontalOffset no-op, zero viewport GetThumbRect, OnPostRender visibility modes
    {
        auto sv = std::make_shared<controls::ScrollViewer>();
        auto tall = std::make_shared<controls::Button>("Tall");
        tall->SetWidth(400.0f);
        tall->SetHeight(500.0f);
        sv->SetContent(tall);
        // Zero viewport height with positive extent (PointerMoved invokes protected GetThumbRect)
        sv->Measure(core::Size(200.0f, 0.0f));
        sv->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 0.0f));
        SendPointer(sv.get(), input::StandardEvents::PointerMoved, core::Point(195.0f, 0.0f));

        LayoutAndRender(sv.get(), 200.0f, 100.0f);
        sv->SetHorizontalOffset(0.0f); // unchanged no-op
        sv->SetHorizontalOffset(20.0f);
        sv->SetHorizontalOffset(20.0f); // unchanged no-op

        // Drag thumb (scrollbar x in [190, 200], thumb y in [1, 25]) then send PointerExited while still dragging
        SendPointer(sv.get(), input::StandardEvents::PointerPressed, core::Point(195.0f, 10.0f), pal::RawMouseButton::Left);
        SendPointer(sv.get(), input::StandardEvents::PointerExited, core::Point(250.0f, 250.0f));
        SendPointer(sv.get(), input::StandardEvents::PointerReleased, core::Point(195.0f, 20.0f), pal::RawMouseButton::Left);

        // OnPostRender with Visible / Hidden / Auto (small content)
        sv->SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Visible);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            sv->OnPostRender(dc);
        }
        sv->SetVerticalScrollBarVisibility(controls::ScrollBarVisibility::Auto);
        tall->SetHeight(50.0f);
        LayoutAndRender(sv.get(), 200.0f, 100.0f);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            sv->OnPostRender(dc);
        }
    }

    // 12. Visual: BringVisualChildToFront/SendVisualChildToBack boundary & absent, HitTest opacity==0 & invisible, Render hidden child
    {
        layout::StackPanel sp;
        auto a = std::make_shared<controls::Button>("A");
        auto b = std::make_shared<controls::Button>("B");
        auto stranger = std::make_shared<controls::Button>("S");
        sp.AddChild(a);
        sp.AddChild(b);
        sp.BringVisualChildToFront(b.get());       // already front
        sp.BringVisualChildToFront(stranger.get()); // not a child
        sp.SendVisualChildToBack(a.get());          // already back
        sp.SendVisualChildToBack(stranger.get());   // not a child
        sp.Measure(core::Size(200.0f, 100.0f));
        sp.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));

        a->SetOpacity(0.0f);
        assert(a->HitTest(core::Point(5.0f, 5.0f)) == nullptr);
        b->SetVisible(false);
        assert(b->HitTest(core::Point(5.0f, 5.0f)) == nullptr);
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        sp.Render(dc);
    }

    // 13. Border, Canvas, StackPanel, OverlayLayer
    {
        // Border: zero edge thickness, identical thickness/padding, no child, collapsed child, empty bounds render
        layout::Border border;
        border.SetBorderThickness(core::Thickness(1.0f, 0.0f, 1.0f, 0.0f));
        border.SetBorderThickness(core::Thickness(1.0f, 0.0f, 1.0f, 0.0f));
        border.SetPadding(core::Thickness(4.0f));
        border.SetPadding(core::Thickness(4.0f));
        border.SetBorderBrush(core::Color(255, 255, 255, 255));
        border.Measure(core::Size(100.0f, 50.0f)); // no child
        border.Arrange(core::Rect(0.0f, 0.0f, 100.0f, 50.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            border.OnRender(dc);
        }
        auto hiddenChild = std::make_shared<controls::Button>("H");
        hiddenChild->SetVisibility(layout::Visibility::Collapsed);
        border.SetChild(hiddenChild);
        border.Measure(core::Size(100.0f, 50.0f));
        border.Arrange(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            border.OnRender(dc);
        }

        // Canvas: unset GetLeft/GetTop (fresh stack element avoids freed heap address reuse) & Collapsed child
        layout::Canvas canvas;
        controls::Button unsetCvChild("CVUnset");
        assert(ApproxEq(layout::Canvas::GetLeft(unsetCvChild), 0.0f));
        assert(ApproxEq(layout::Canvas::GetTop(unsetCvChild), 0.0f));
        auto cvChild = std::make_shared<controls::Button>("CV");
        cvChild->SetVisibility(layout::Visibility::Collapsed);
        canvas.AddChild(cvChild);
        canvas.Measure(core::Size(200.0f, 200.0f));
        canvas.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));

        // StackPanel: unchanged SetSpacing & Collapsed child
        layout::StackPanel sp;
        sp.SetSpacing(0.0f);
        sp.SetSpacing(4.0f);
        sp.SetSpacing(4.0f);
        auto spHidden = std::make_shared<controls::Button>("SPH");
        spHidden->SetVisibility(layout::Visibility::Collapsed);
        sp.AddChild(spHidden);
        sp.Measure(core::Size(200.0f, 200.0f));
        sp.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));

        // OverlayLayer: hidden floating child in HitTest, MeasureOverride, ArrangeOverride
        controls::OverlayLayer overlay;
        auto flHidden = std::make_shared<controls::Button>("FH");
        flHidden->SetVisible(false);
        overlay.AddFloatingElement(flHidden);
        overlay.Measure(core::Size(300.0f, 200.0f));
        overlay.Arrange(core::Rect(0.0f, 0.0f, 300.0f, 200.0f));
        assert(overlay.HitTest(core::Point(10.0f, 10.0f)) == nullptr);
    }

    // 14. FocusManager: invisible/non-focusable SetFocus, invisible root, TabStop=false, backward wrap
    {
        auto& fm = input::FocusManager::Get();
        fm.ClearFocus();

        layout::StackPanel root;
        auto nonFocusable = std::make_shared<controls::TextBlock>("NF");
        assert(!fm.SetFocus(nonFocusable.get()));

        auto noTabStop = std::make_shared<controls::Button>("NoTab");
        noTabStop->SetTabStop(false);
        auto b1 = std::make_shared<controls::Button>("B1");
        auto b2 = std::make_shared<controls::Button>("B2");
        auto nonUi = std::make_shared<core::Visual>();
        root.AddVisualChild(nonUi);
        root.AddChild(nonFocusable);
        root.AddChild(noTabStop);
        root.AddChild(b1);
        root.AddChild(b2);

        // MoveFocus backward with no current focus picks last focusable (b2)
        assert(fm.MoveFocus(&root, false));
        assert(fm.GetFocusedElement() == b2.get());
        // MoveFocus forward wraps to first (b1)
        assert(fm.MoveFocus(&root, true));
        assert(fm.GetFocusedElement() == b1.get());
        // MoveFocus backward from index 0 wraps to last (b2)
        assert(fm.MoveFocus(&root, false));
        assert(fm.GetFocusedElement() == b2.get());

        // Invisible root early return
        root.SetVisible(false);
        assert(!fm.MoveFocus(&root, true));
        fm.ClearFocus();
    }

    // 15. ListBox, Control, Button, PictureBox, ProgressBar, Slider, Separator, CheckBox, MenuItem
    {
        // ListBox vertical-only huge padding -> contentW > 0, contentH == 0
        controls::ListBox lb;
        lb.AddItem("A");
        lb.SetPadding(core::Thickness(4.0f, 100.0f, 4.0f, 100.0f));
        LayoutAndRender(&lb, 200.0f, 120.0f);

        // Control: IsVisible false via Visibility::Collapsed, GetLocation/GetSize valid & half-zero, GetFontSize explicit, Focus fail paths
        ExposedControl ec;
        ec.SetFocusable(false);
        assert(!ec.Focus());
        ec.SetFocusable(true);
        ec.SetEnabled(false);
        assert(!ec.Focus());
        ec.SetEnabled(true);
        static_cast<core::UIElement&>(ec).SetVisibility(layout::Visibility::Collapsed);
        assert(!ec.IsVisible());
        static_cast<core::UIElement&>(ec).SetVisibility(layout::Visibility::Visible);
        ec.SetFontSize(18.0f);
        assert(ApproxEq(ec.GetFontSize(), 18.0f));
        ec.Arrange(core::Rect(10.0f, 20.0f, 80.0f, 0.0f));
        static_cast<void>(ec.GetLocation());
        static_cast<void>(ec.GetSize());

        // Button: height protection branch + border.a > 0 && borderThickness.top == 0
        controls::Button btn("Tall");
        btn.SetPadding(core::Thickness(8.0f, 12.0f, 8.0f, 12.0f));
        btn.SetBorderThickness(core::Thickness(0.0f));
        btn.SetBorderBrush(core::Color(200, 200, 200, 255));
        LayoutAndRender(&btn, 120.0f, 26.0f);

        // PictureBox: Zoom when only height < imgH, only width < imgW, zero-height OnRender
        auto bmp = std::make_shared<graphics::Bitmap>(64U, 32U);
        controls::PictureBox pic(bmp);
        pic.SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
        pic.Measure(core::Size(100.0f, 16.0f));
        pic.Measure(core::Size(32.0f, 100.0f));
        pic.Arrange(core::Rect(0.0f, 0.0f, 64.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            static_cast<core::UIElement&>(pic).OnRender(dc);
        }

        // ProgressBar: zero-height OnRender + ApplyTheme without explicit border
        controls::ProgressBar pb;
        pb.Arrange(core::Rect(0.0f, 0.0f, 120.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            pb.OnRender(dc);
        }
        controls::ProgressBar pbDefault;
        pbDefault.ApplyTheme(theme::Theme::Light());

        // Slider: zero-height UpdateValueFromPosition & OnRender, unfocused OnRender
        controls::Slider sl(0.0f, 100.0f, 50.0f);
        sl.Arrange(core::Rect(0.0f, 0.0f, 120.0f, 0.0f));
        SendPointer(&sl, input::StandardEvents::PointerPressed, core::Point(60.0f, 0.0f), pal::RawMouseButton::Left);
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            sl.OnRender(dc);
        }
        sl.Arrange(core::Rect(0.0f, 0.0f, 120.0f, 24.0f));
        input::FocusManager::Get().ClearFocus();
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            sl.OnRender(dc);
        }

        // Separator: zero-height OnRender
        controls::Separator sep;
        sep.Arrange(core::Rect(0.0f, 0.0f, 120.0f, 0.0f));
        {
            rendering::DisplayList dl;
            rendering::DrawingContext dc(dl);
            sep.OnRender(dc);
        }

        // CheckBox: SetChecked(true) and SetChecked(false)
        controls::CheckBox cb("Chk");
        cb.SetChecked(true);
        assert(cb.IsChecked());
        cb.SetChecked(false);
        assert(!cb.IsChecked());

        // MenuItem: PointerEntered with submenu vs without
        controls::MenuItem mi;
        SendPointer(&mi, input::StandardEvents::PointerEntered, core::Point(5.0f, 5.0f));
        mi.AddMenuItem(std::make_shared<controls::MenuItem>("Sub"));
        SendPointer(&mi, input::StandardEvents::PointerEntered, core::Point(5.0f, 5.0f));
        mi.CloseSubmenu();
    }

    // 16. Geometry.hpp, Key.hpp, PointerEventArgs.hpp, LifetimeToken.hpp
    {
        // Rect::Intersect branches: b < other.b, r <= l, r > l && b <= t
        const core::Rect r1(0.0f, 0.0f, 10.0f, 10.0f);
        const core::Rect r2(2.0f, 2.0f, 6.0f, 20.0f);   // r1.Bottom() < r2.Bottom()
        const core::Rect r3(20.0f, 2.0f, 10.0f, 10.0f); // disjoint X (r <= l)
        const core::Rect r4(2.0f, 20.0f, 10.0f, 10.0f); // overlap X, disjoint Y (b <= t)
        assert(!r1.Intersect(r2).IsEmpty());
        assert(r1.Intersect(r3).IsEmpty());
        assert(r1.Intersect(r4).IsEmpty());

        // Color::GetSaturation when r == g && g != b
        const core::Color blueTint(10, 10, 20, 255);
        assert(blueTint.GetSaturation() > 0.0f);

        // Key.hpp: IsFunctionKey & IsAlphaNumeric
        assert(input::IsFunctionKey(input::Key::F1));
        assert(input::IsFunctionKey(input::Key::F24));
        assert(!input::IsFunctionKey(input::Key::A));
        assert(!input::IsFunctionKey(static_cast<input::Key>(0x90U)));
        assert(input::IsAlphaNumeric(input::Key::D0));
        assert(input::IsAlphaNumeric(input::Key::D9));
        assert(input::IsAlphaNumeric(input::Key::A));
        assert(input::IsAlphaNumeric(input::Key::Z));
        assert(!input::IsAlphaNumeric(static_cast<input::Key>(0x3AU)));
        assert(!input::IsAlphaNumeric(input::Key::Space));

        // PointerEventArgs::GetPosition(nullptr)
        input::PointerEventArgs pArgs(input::StandardEvents::PointerMoved, nullptr, core::Point(12.0f, 34.0f));
        const core::Point winPos = pArgs.GetPosition(nullptr);
        assert(ApproxEq(winPos.x, 12.0f) && ApproxEq(winPos.y, 34.0f));
        (void)winPos;

        // LifetimeToken::Invalidate on default-constructed empty token
        core::LifetimeToken emptyToken;
        emptyToken.Invalidate();
        assert(!emptyToken.IsAlive());
    }

    // 17. MVVM: RelayCommand & ViewModelBase
    {
        mvvm::RelayCommand emptyCmd(std::function<void()>{}, std::function<bool()>{});
        assert(emptyCmd.CanExecute());
        emptyCmd.Execute(); // m_execute == nullptr
        emptyCmd.AddCanExecuteChangedHandler(nullptr);
        emptyCmd.NotifyCanExecuteChanged();

        std::uint32_t runs = 0;
        bool allowed = false;
        mvvm::RelayCommand gatedCmd([&runs]() -> void { ++runs; }, [&allowed]() -> bool { return allowed; });
        gatedCmd.Execute(); // CanExecute == false
        assert(runs == 0);
        allowed = true;
        gatedCmd.Execute();
        assert(runs == 1);
        gatedCmd.AddCanExecuteChangedHandler([&runs]() -> void { ++runs; });
        gatedCmd.NotifyCanExecuteChanged();
        assert(runs == 2);
        (void)runs;

        TestViewModel vm;
        vm.AddPropertyChangedHandler(nullptr);
        std::uint32_t propHits = 0;
        vm.AddPropertyChangedHandler([&propHits](const compat::string_view) -> void { ++propHits; });
        vm.SetValue(0); // unchanged
        assert(propHits == 0);
        vm.SetValue(7);
        assert(propHits == 1);
        vm.Raise("Manual");
        assert(propHits == 2);
        (void)propHits;
    }

    // 18. IoC: ServiceCollection.hpp null instance/factory Fail-Fast guards
    {
        struct SvcA {
            std::uint32_t v = 1U;
        };
        ioc::ServiceCollection sc;
        ExpectThrows<std::invalid_argument>([&sc]() -> void {
            sc.AddSingleton<SvcA>(std::shared_ptr<SvcA>{});
        });
        ExpectThrows<std::invalid_argument>([&sc]() -> void {
            sc.AddSingleton<SvcA>(std::function<std::shared_ptr<SvcA>(ioc::IServiceProvider&)>{});
        });
        ExpectThrows<std::invalid_argument>([&sc]() -> void {
            sc.AddTransient<SvcA>(std::function<std::shared_ptr<SvcA>(ioc::IServiceProvider&)>{});
        });
    }

    // --- Wave 6 exact zero-count branch targets (TextBox, TreeView, PictureBox) ---
    {
        // TextBox: explicit font + ApplyTheme, narrow scroll right/left, selection + IME composition render, trailing drag
        controls::TextBox tb;
        tb.SetFont(cppui::text::FontDescriptor("Arial", 16.0f));
        tb.ApplyTheme(theme::ThemeManager::Get().GetCurrentTheme());
        tb.SetText("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        tb.Measure(core::Size(60.0f, 30.0f));
        tb.Arrange(core::Rect(0.0f, 0.0f, 60.0f, 30.0f));
        input::FocusManager::Get().SetFocus(&tb);
        SendKeyDown(&tb, input::Key::End);
        LayoutAndRender(&tb, 60.0f, 30.0f);
        SendKeyDown(&tb, input::Key::Home);
        LayoutAndRender(&tb, 60.0f, 30.0f);

        tb.SelectAll();
        input::ImeCompositionEventArgs imeArgs(input::StandardEvents::ImeComposition, &tb, "組", 1, false);
        input::EventRoute imeRoute(&tb);
        imeRoute.DispatchBubble(input::StandardEvents::ImeComposition, imeArgs);
        LayoutAndRender(&tb, 160.0f, 30.0f);
        input::ImeCompositionEventArgs imeEnd(input::StandardEvents::ImeComposition, &tb, "", 0, true);
        imeRoute.DispatchBubble(input::StandardEvents::ImeComposition, imeEnd);

        // Trailing-hit click & drag on right half of characters
        tb.SetText("ABCDEFGH");
        LayoutAndRender(&tb, 200.0f, 30.0f);
        SendPointer(&tb, input::StandardEvents::PointerPressed, core::Point(12.0f, 15.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 1);
        SendPointer(&tb, input::StandardEvents::PointerMoved, core::Point(36.0f, 15.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 0);
        SendPointer(&tb, input::StandardEvents::PointerReleased, core::Point(36.0f, 15.0f), pal::RawMouseButton::Left, pal::KeyModifiers::None, 0);
        input::FocusManager::Get().ClearFocus();

        // TreeView: Key::Down with no selection (-1) & scrolled viewport culling
        controls::TreeView tv;
        for (std::int32_t i = 0; i < 30; ++i) {
            tv.AddRootItem(std::make_shared<controls::TreeViewItem>("Item " + std::to_string(i)));
        }
        tv.Measure(core::Size(120.0f, 100.0f));
        tv.Arrange(core::Rect(0.0f, 0.0f, 120.0f, 100.0f));
        SendKeyDown(&tv, input::Key::Down);
        for (std::int32_t i = 0; i < 3; ++i) {
            input::PointerEventArgs wheelEvt(
                input::StandardEvents::PointerWheel,
                &tv,
                core::Point(50.0f, 50.0f),
                pal::RawMouseButton::None,
                pal::KeyModifiers::None,
                0,
                0,
                -120
            );
            input::EventRoute wRoute(&tv);
            wRoute.DispatchBubble(input::StandardEvents::PointerWheel, wheelEvt);
        }
        LayoutAndRender(&tv, 120.0f, 100.0f);

        // PictureBox: 0x0 Bitmap copy-constructed from moved-from Bitmap
        graphics::Bitmap tmpBmp(4, 4);
        graphics::Bitmap sinkBmp(std::move(tmpBmp));
        (void)sinkBmp;
        auto zeroBmp = std::make_shared<graphics::Bitmap>(tmpBmp);
        controls::PictureBox pb;
        pb.SetImage(zeroBmp);
        LayoutAndRender(&pb, 80.0f, 60.0f);
    }

    compat::println("  [PASS] Wave 4 targeted branch coverage");
}

} // namespace

int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI] Comprehensive Controls Coverage Suite   ");
    compat::println("=================================================");

    cppui::theme::ThemeManager::Get().SetThemeMode(cppui::theme::ThemeMode::Dark);

    TestToolTipCoverage();
    TestProgressBarCoverage();
    TestSliderCoverage();
    TestDataGridCoverage();
    TestTreeViewCoverage();
    TestMenuItemAndContextMenuCoverage();
    TestRadioAndCheckBoxCoverage();
    TestComboBoxCoverage();
    TestListBoxCoverage();
    TestScrollViewerCoverage();
    TestControlBaseCoverage();
    TestPopupAndOverlayCoverage();
    TestButtonCoverage();
    TestTextBoxCoverage();
    TestRemainingControlsCoverage();
    TestFluentDslCoverage();
    TestWave3BranchCoverage();
    TestWave4BranchCoverage();

    // Restore default global state
    cppui::input::FocusManager::Get().ClearFocus();
    cppui::theme::ThemeManager::Get().SetThemeMode(cppui::theme::ThemeMode::Dark);

    compat::println("=================================================");
    compat::println(" ALL CONTROLS COVERAGE TESTS PASSED!             ");
    compat::println("=================================================");
    return 0;
}
