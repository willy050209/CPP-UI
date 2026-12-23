// filepath: include/ui/core/UIElement.hpp
/**
 * @file UIElement.hpp
 * @brief Declares the core UIElement base class with layout sizing, dirty state tracking,
 *        two-pass Measure/Arrange pipeline, hit testing, focus management, and routed events.
 *        宣告核心 UIElement 基底類別，具備佈局幾何約束、髒標記追蹤、雙階段排版管線、
 *        命中測試、焦點管理與路由事件分發功能。
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/core/Visual.hpp"
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/reactive/Signal.hpp"

namespace cppui {
namespace core {

/// <summary>
/// Core UI element base class supporting layout constraints, dirty-flag propagation,
/// two-pass Measure/Arrange layout pipeline, MVVM DataContext inheritance, and routed events.
/// Inherits from Visual.
/// 具備佈局幾何約束、髒標記追蹤、雙階段排版管線與路由事件分發的核心 UI 元件基底類別 (UIElement)，
/// 繼承自 Visual，引入 Margin、Alignment、Measure/Arrange 及 RoutedEvent 事件處理。
/// </summary>
class UIElement : public Visual {
public:
    using RoutedEventHandler         = std::function<void(input::RoutedEventArgs&)>;
    using PointerEventHandler        = std::function<void(input::PointerEventArgs&)>;
    using KeyEventHandler            = std::function<void(input::KeyEventArgs&)>;
    using TextInputEventHandler      = std::function<void(input::TextInputEventArgs&)>;
    using ImeCompositionEventHandler = std::function<void(input::ImeCompositionEventArgs&)>;
    using FocusEventHandler          = std::function<void(input::FocusEventArgs&)>;

    /// <summary>
    /// Constructs a core UIElement instance.
    /// 建構核心 UI 元件實例。
    /// </summary>
    UIElement() = default;

    /// <summary>
    /// Virtual destructor that invalidates lifetime tokens and notifies input/focus managers.
    /// 虛擬解構子，使生命週期權杖失效並通知輸入與焦點管理員。
    /// </summary>
    ~UIElement() override;

    // --- Layout Geometry Constraints / 佈局幾何約束屬性 ---

    /// <summary>
    /// Gets the outer margin thickness.
    /// 取得外邊距留白厚度 (Margin)。
    /// </summary>
    /// <returns>Margin Thickness value. / Thickness 外距厚度。</returns>
    COMPAT_NODISCARD auto GetMargin() const noexcept -> Thickness { return m_margin; }

    /// <summary>
    /// Sets the outer margin thickness and invalidates measure if changed.
    /// 設定外邊距留白厚度。
    /// </summary>
    /// <param name="margin">Margin Thickness value. / Thickness 外距厚度。</param>
    auto SetMargin(const Thickness& margin) -> void;

    /// <summary>
    /// Gets the explicit width constraint (negative value indicates Auto).
    /// 取得顯式約束寬度 (負值表示 Auto)。
    /// </summary>
    /// <returns>Width constraint value. / 約束寬度值。</returns>
    COMPAT_NODISCARD auto GetWidth() const noexcept -> float { return m_width; }

    /// <summary>
    /// Sets the explicit width constraint and invalidates measure if changed.
    /// 設定顯式約束寬度。
    /// </summary>
    /// <param name="width">Width in DIPs (or negative for Auto). / 寬度像素值 (或負值表示 Auto)。</param>
    auto SetWidth(float width) -> void;

    /// <summary>
    /// Gets the explicit height constraint (negative value indicates Auto).
    /// 取得顯式約束高度 (負值表示 Auto)。
    /// </summary>
    /// <returns>Height constraint value. / 約束高度值。</returns>
    COMPAT_NODISCARD auto GetHeight() const noexcept -> float { return m_height; }

    /// <summary>
    /// Sets the explicit height constraint and invalidates measure if changed.
    /// 設定顯式約束高度。
    /// </summary>
    /// <param name="height">Height in DIPs (or negative for Auto). / 高度像素值 (或負值表示 Auto)。</param>
    auto SetHeight(float height) -> void;

    /// <summary>
    /// Gets whether content auto-sizing (AutoSize) is enabled.
    /// 取得元件是否啟用內容自適應 (AutoSize)。
    /// </summary>
    /// <returns>True if enabled; otherwise false. / 若啟用傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetAutoSize() const noexcept -> bool { return m_autoSize; }

    /// <summary>
    /// Sets whether content auto-sizing (AutoSize) is enabled.
    /// 設定元件是否啟用內容自適應 (AutoSize)。
    /// </summary>
    /// <param name="autoSize">True to enable auto-sizing, false for explicit fixed sizing. / true 啟用自適應尺寸，false 維持手動固定尺寸。</param>
    auto SetAutoSize(bool autoSize) -> void;

    /// <summary>
    /// Gets the minimum width constraint.
    /// 取得最小寬度約束。
    /// </summary>
    /// <returns>Minimum width in DIPs. / 最小寬度像素值。</returns>
    COMPAT_NODISCARD auto GetMinWidth() const noexcept -> float { return m_minWidth; }

    /// <summary>
    /// Sets the minimum width constraint.
    /// 設定最小寬度約束。
    /// </summary>
    /// <param name="minWidth">Minimum width in DIPs. / 最小寬度像素值。</param>
    auto SetMinWidth(float minWidth) -> void;

    /// <summary>
    /// Gets the maximum width constraint.
    /// 取得最大寬度約束。
    /// </summary>
    /// <returns>Maximum width in DIPs. / 最大寬度像素值。</returns>
    COMPAT_NODISCARD auto GetMaxWidth() const noexcept -> float { return m_maxWidth; }

    /// <summary>
    /// Sets the maximum width constraint.
    /// 設定最大寬度約束。
    /// </summary>
    /// <param name="maxWidth">Maximum width in DIPs. / 最大寬度像素值。</param>
    auto SetMaxWidth(float maxWidth) -> void;

    /// <summary>
    /// Gets the minimum height constraint.
    /// 取得最小高度約束。
    /// </summary>
    /// <returns>Minimum height in DIPs. / 最小高度像素值。</returns>
    COMPAT_NODISCARD auto GetMinHeight() const noexcept -> float { return m_minHeight; }

    /// <summary>
    /// Sets the minimum height constraint.
    /// 設定最小高度約束。
    /// </summary>
    /// <param name="minHeight">Minimum height in DIPs. / 最小高度像素值。</param>
    auto SetMinHeight(float minHeight) -> void;

    /// <summary>
    /// Gets the maximum height constraint.
    /// 取得最大高度約束。
    /// </summary>
    /// <returns>Maximum height in DIPs. / 最大高度像素值。</returns>
    COMPAT_NODISCARD auto GetMaxHeight() const noexcept -> float { return m_maxHeight; }

    /// <summary>
    /// Sets the maximum height constraint.
    /// 設定最大高度約束。
    /// </summary>
    /// <param name="maxHeight">Maximum height in DIPs. / 最大高度像素值。</param>
    auto SetMaxHeight(float maxHeight) -> void;

    /// <summary>
    /// Gets the horizontal alignment mode.
    /// 取得水平對齊方式。
    /// </summary>
    /// <returns>HorizontalAlignment enum value. / HorizontalAlignment 列舉值。</returns>
    COMPAT_NODISCARD auto GetHorizontalAlignment() const noexcept -> layout::HorizontalAlignment {
        return m_horizontalAlignment;
    }

    /// <summary>
    /// Sets the horizontal alignment mode.
    /// 設定水平對齊方式。
    /// </summary>
    /// <param name="alignment">HorizontalAlignment enum value. / HorizontalAlignment 列舉值。</param>
    auto SetHorizontalAlignment(layout::HorizontalAlignment alignment) -> void;

    /// <summary>
    /// Gets the vertical alignment mode.
    /// 取得垂直對齊方式。
    /// </summary>
    /// <returns>VerticalAlignment enum value. / VerticalAlignment 列舉值。</returns>
    COMPAT_NODISCARD auto GetVerticalAlignment() const noexcept -> layout::VerticalAlignment {
        return m_verticalAlignment;
    }

    /// <summary>
    /// Sets the vertical alignment mode.
    /// 設定垂直對齊方式。
    /// </summary>
    /// <param name="alignment">VerticalAlignment enum value. / VerticalAlignment 列舉值。</param>
    auto SetVerticalAlignment(layout::VerticalAlignment alignment) -> void;

    /// <summary>
    /// Gets the visibility mode (Visible / Hidden / Collapsed).
    /// 取得可見性模式 (Visible / Hidden / Collapsed)。
    /// </summary>
    /// <returns>Visibility enum value. / Visibility 列舉值。</returns>
    COMPAT_NODISCARD auto GetVisibility() const noexcept -> layout::Visibility { return m_visibility; }

    /// <summary>
    /// Sets the visibility mode.
    /// 設定可見性模式。
    /// </summary>
    /// <param name="visibility">Visibility enum value. / Visibility 列舉值。</param>
    auto SetVisibility(layout::Visibility visibility) -> void;

    // --- Layout Results & Bounds Cache / 排版結果與邊界快取 ---

    /// <summary>
    /// Gets the desired size computed during the Measure pass.
    /// 取得排版度量期望尺寸 (DesiredSize)。
    /// </summary>
    /// <returns>Desired Size. / 期望尺寸。</returns>
    COMPAT_NODISCARD auto GetDesiredSize() const noexcept -> Size { return m_desiredSize; }

    /// <summary>
    /// Gets the arranged render bounds rectangle.
    /// 取得排版排列配置矩形邊界 (RenderBounds)。
    /// </summary>
    /// <returns>Render bounds Rect. / 渲染邊界矩形。</returns>
    COMPAT_NODISCARD auto GetRenderBounds() const noexcept -> Rect { return m_renderBounds; }

    /// <summary>
    /// Sets the arranged render bounds rectangle and synchronizes VisualOffset and VisualBounds.
    /// 設定排版排列配置矩形邊界 (RenderBounds)，並同步視覺偏移與邊界。
    /// </summary>
    /// <param name="bounds">Render bounds Rect. / 渲染邊界矩形。</param>
    auto SetRenderBounds(const Rect& bounds) noexcept -> void {
        m_renderBounds = bounds;
        SetVisualOffset(Point(bounds.x, bounds.y));
        SetVisualBounds(Rect(0.0f, 0.0f, bounds.width, bounds.height));
    }

    /// <summary>
    /// Gets the actual arranged layout size.
    /// 取得實際佈局尺寸 (ActualSize)。
    /// </summary>
    /// <returns>Actual Size. / 實際尺寸。</returns>
    COMPAT_NODISCARD auto GetActualSize() const noexcept -> Size { return m_renderBounds.GetSize(); }

    // --- Dirty State & Invalidation / 髒標記狀態與控制 ---

    /// <summary>
    /// Checks whether the measure cache is valid.
    /// 檢查度量階段快取是否有效。
    /// </summary>
    /// <returns>True if valid; otherwise false. / 若有效回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsMeasureValid() const noexcept -> bool { return m_isMeasureValid; }

    /// <summary>
    /// Checks whether the arrange cache is valid.
    /// 檢查排列階段快取是否有效。
    /// </summary>
    /// <returns>True if valid; otherwise false. / 若有效回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsArrangeValid() const noexcept -> bool { return m_isArrangeValid; }

    /// <summary>
    /// Checks whether the visual rendering cache is valid.
    /// 檢查視覺渲染快取是否有效。
    /// </summary>
    /// <returns>True if valid; otherwise false. / 若有效回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsVisualValid() const noexcept -> bool { return m_isVisualValid; }

    /// <summary>
    /// Marks measure and arrange as dirty and bubbles invalidation up to parent UIElements.
    /// 標記尺寸為髒區，並向上冒泡通知父容器重新排版。
    /// </summary>
    auto InvalidateMeasure() -> void;

    /// <summary>
    /// Marks arrange as dirty and bubbles invalidation up to parent UIElements.
    /// 標記排列為髒區，通知重新配置子節點位置。
    /// </summary>
    auto InvalidateArrange() -> void;

    /// <summary>
    /// Marks visual state as dirty for redraw without re-running Measure or Arrange.
    /// 標記視覺為髒區，僅通知重繪，完全不重跑 Measure 與 Arrange。
    /// </summary>
    auto InvalidateVisual() -> void;

    // --- Two-Pass Layout Pipeline / 雙階段排版管線入口 ---

    /// <summary>
    /// Executes the first layout pass (Measure) to compute DesiredSize.
    /// 執行第一階段尺寸度量 (Measure Pipeline)。
    /// </summary>
    /// <param name="availableSize">Available space offered by parent. / 父容器提供之可用尺寸約束。</param>
    auto Measure(Size availableSize) -> void;

    /// <summary>
    /// Executes the second layout pass (Arrange) to position and size the element.
    /// 執行第二階段排列定位 (Arrange Pipeline)。
    /// </summary>
    /// <param name="finalRect">Final bounding rectangle allocated by parent. / 父容器分配給本元件之最終邊界矩形。</param>
    auto Arrange(Rect finalRect) -> void;

    // --- Derived Layout Customization Hooks / 子類別重寫之排版實作點 ---

    /// <summary>
    /// Virtual hook for custom content measurement in derived elements.
    /// 自訂尺寸度量實作點，供衍生元件覆寫以計算內容所需期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available content size. / 可用尺寸。</param>
    /// <returns>Desired content size. / 元件內容期望尺寸。</returns>
    virtual auto MeasureOverride(Size availableSize) -> Size;

    /// <summary>
    /// Virtual hook for custom child arrangement in derived elements.
    /// 自訂排列定位實作點，供衍生元件覆寫以排列子元件。
    /// </summary>
    /// <param name="finalSize">Final allocated content size. / 實際分配之尺寸。</param>
    virtual auto ArrangeOverride(Size finalSize) -> void;

    /// <summary>
    /// Gets the parent UIElement in the visual tree, or nullptr if not a UIElement.
    /// 取得視覺樹之父 UIElement 指標。
    /// </summary>
    /// <returns>Parent UIElement pointer, or nullptr. / 父 UIElement 指標，若無則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetParentUIElement() const noexcept -> UIElement*;

    // --- MVVM DataContext Inheritance / MVVM DataContext 繼承體系 ---

    /// <summary>
    /// Gets the DataContext; if unset on this node, recursively inherits from ancestors.
    /// 取得資料上下文 (DataContext)；若本節點未設定則沿視覺樹向上繼承尋找。
    /// </summary>
    /// <returns>Type-erased shared_ptr to DataContext. / 資料上下文之泛型 shared_ptr。</returns>
    COMPAT_NODISCARD auto GetDataContext() const -> std::shared_ptr<void>;

    /// <summary>
    /// Sets the DataContext on this element.
    /// 設定本節點之資料上下文 (DataContext)。
    /// </summary>
    /// <param name="dataContext">DataContext shared_ptr. / 資料上下文 shared_ptr。</param>
    auto SetDataContext(std::shared_ptr<void> dataContext) -> void;

    /// <summary>
    /// Retrieves and casts the inherited DataContext to target type T.
    /// 依型別 T 取得並轉型資料上下文。
    /// </summary>
    /// <typeparam name="T">Target ViewModel or data type. / 目標 ViewModel 或資料型別。</typeparam>
    /// <returns>Typed shared_ptr&lt;T&gt;. / 型別化的 shared_ptr&lt;T&gt;。</returns>
    template<typename T>
    COMPAT_NODISCARD auto GetDataContentType() const -> std::shared_ptr<T> {
        return std::static_pointer_cast<T>(GetDataContext());
    }

    // --- Routed Event Registration & Dispatch / 路由事件註冊與派發 ---

    /// <summary>
    /// Registers a routed event handler for the specified event.
    /// 註冊路由事件處理常式。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor. / 路由事件定義描述項。</param>
    /// <param name="handler">Event handler callback. / 事件處理回呼函式。</param>
    /// <param name="handledEventsToo">Whether to receive already-handled events (default false). / 是否接收已標記為 Handled 之事件，預設為 false。</param>
    auto AddHandler(
        const input::RoutedEvent& routedEvent,
        RoutedEventHandler handler,
        bool handledEventsToo = false
    ) -> void;

    /// <summary>
    /// Removes all registered handlers for the specified routed event.
    /// 移除指定路由事件之所有處理常式。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor. / 路由事件定義描述項。</param>
    auto RemoveHandler(const input::RoutedEvent& routedEvent) -> void;

    /// <summary>
    /// Raises a routed event along the visual tree route according to its routing strategy.
    /// 沿視覺樹路由通道觸發引發路由事件。
    /// </summary>
    /// <param name="e">Routed event arguments reference. / 路由事件參數引用。</param>
    auto RaiseEvent(input::RoutedEventArgs& e) -> void;

    /// <summary>
    /// Internal routed event dispatch entry invoked by EventRoute.
    /// 內部路由事件派發實作函式。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor. / 路由事件描述項。</param>
    /// <param name="e">Event arguments reference. / 事件參數引用。</param>
    auto RaiseEventInternal(const input::RoutedEvent& routedEvent, input::RoutedEventArgs& e) -> void;

    // Convenience event registration helpers / 便捷事件掛載語法糖

    /// <summary>
    /// Registers a PointerPressed event handler.
    /// 註冊指標下壓 (PointerPressed) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerPressed(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a PointerReleased event handler.
    /// 註冊指標釋放 (PointerReleased) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerReleased(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a PointerMoved event handler.
    /// 註冊指標移動 (PointerMoved) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerMoved(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a PointerWheel event handler.
    /// 註冊指標滾輪 (PointerWheel) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerWheel(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a PointerEntered event handler.
    /// 註冊指標進入 (PointerEntered) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerEntered(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a PointerExited event handler.
    /// 註冊指標離開 (PointerExited) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnPointerExited(PointerEventHandler handler) -> void;

    /// <summary>
    /// Registers a KeyDown event handler.
    /// 註冊按鍵下壓 (KeyDown) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnKeyDown(KeyEventHandler handler) -> void;

    /// <summary>
    /// Registers a KeyUp event handler.
    /// 註冊按鍵釋放 (KeyUp) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnKeyUp(KeyEventHandler handler) -> void;

    /// <summary>
    /// Registers a TextInput event handler.
    /// 註冊文字輸入 (TextInput) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnTextInput(TextInputEventHandler handler) -> void;

    /// <summary>
    /// Registers an ImeComposition event handler.
    /// 註冊輸入法組字 (ImeComposition) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnImeComposition(ImeCompositionEventHandler handler) -> void;

    /// <summary>
    /// Registers a GotFocus event handler.
    /// 註冊獲得焦點 (GotFocus) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnGotFocus(FocusEventHandler handler) -> void;

    /// <summary>
    /// Registers a LostFocus event handler.
    /// 註冊失去焦點 (LostFocus) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件處理常式。</param>
    auto OnLostFocus(FocusEventHandler handler) -> void;

    // Virtual class-handler hooks for derived elements / 子類別事件處理虛擬回呼點

    /// <summary>
    /// Virtual class handler for PointerPressed.
    /// 指標下壓虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerPressedCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for PointerReleased.
    /// 指標釋放虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerReleasedCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for PointerMoved.
    /// 指標移動虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerMovedCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for PointerWheel.
    /// 指標滾輪虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerWheelCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for PointerEntered.
    /// 指標進入虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerEnteredCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for PointerExited.
    /// 指標離開虛擬處理點。
    /// </summary>
    /// <param name="e">Pointer event args. / 事件參數。</param>
    virtual auto OnPointerExitedCore([[maybe_unused]] input::PointerEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for KeyDown.
    /// 按鍵下壓虛擬處理點。
    /// </summary>
    /// <param name="e">Key event args. / 事件參數。</param>
    virtual auto OnKeyDownCore([[maybe_unused]] input::KeyEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for KeyUp.
    /// 按鍵釋放虛擬處理點。
    /// </summary>
    /// <param name="e">Key event args. / 事件參數。</param>
    virtual auto OnKeyUpCore([[maybe_unused]] input::KeyEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for TextInput.
    /// 文字輸入虛擬處理點。
    /// </summary>
    /// <param name="e">TextInput event args. / 事件參數。</param>
    virtual auto OnTextInputCore([[maybe_unused]] input::TextInputEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for ImeComposition.
    /// 輸入法組字虛擬處理點。
    /// </summary>
    /// <param name="e">ImeComposition event args. / 事件參數。</param>
    virtual auto OnImeCompositionCore([[maybe_unused]] input::ImeCompositionEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for GotFocus.
    /// 獲得焦點虛擬處理點。
    /// </summary>
    /// <param name="e">Focus event args. / 事件參數。</param>
    virtual auto OnGotFocusCore([[maybe_unused]] input::FocusEventArgs& e) -> void {}

    /// <summary>
    /// Virtual class handler for LostFocus.
    /// 失去焦點虛擬處理點。
    /// </summary>
    /// <param name="e">Focus event args. / 事件參數。</param>
    virtual auto OnLostFocusCore([[maybe_unused]] input::FocusEventArgs& e) -> void {}

    // --- Hit Testing & Focus Properties / 命中測試與焦點屬性 ---

    /// <summary>
    /// Performs local-coordinate hit testing if hit-test visibility is enabled.
    /// 執行局部座標命中測試。
    /// </summary>
    /// <param name="localPoint">Local point to test. / 局部座標點。</param>
    /// <returns>Hit Visual pointer, or nullptr if missed. / 命中的 Visual 指標。</returns>
    COMPAT_NODISCARD auto HitTest(Point localPoint) -> Visual* override;

    /// <summary>
    /// Checks whether this element participates in hit testing.
    /// 檢查是否參與命中測試。
    /// </summary>
    /// <returns>True if hit-test visible. / 若參與命中測試傳回 true。</returns>
    COMPAT_NODISCARD auto IsHitTestVisible() const noexcept -> bool { return m_isHitTestVisible; }

    /// <summary>
    /// Sets whether this element participates in hit testing.
    /// 設定是否參與命中測試。
    /// </summary>
    /// <param name="visible">Hit-test visibility flag. / 是否參與命中測試。</param>
    auto SetHitTestVisible(bool visible) noexcept -> void { m_isHitTestVisible = visible; }

    /// <summary>
    /// Checks whether this element can receive keyboard focus.
    /// 檢查是否可獲得焦點。
    /// </summary>
    /// <returns>True if focusable. / 若可獲焦傳回 true。</returns>
    COMPAT_NODISCARD auto IsFocusable() const noexcept -> bool { return m_isFocusable; }

    /// <summary>
    /// Sets whether this element can receive keyboard focus.
    /// 設定是否可獲得焦點。
    /// </summary>
    /// <param name="focusable">Focusable flag. / 是否可獲焦。</param>
    auto SetFocusable(bool focusable) noexcept -> void { m_isFocusable = focusable; }

    /// <summary>
    /// Checks whether this element currently holds keyboard focus.
    /// 檢查目前是否擁有鍵盤焦點。
    /// </summary>
    /// <returns>True if focused. / 若正擁有焦點傳回 true。</returns>
    COMPAT_NODISCARD auto IsFocused() const noexcept -> bool { return m_isFocused; }

    /// <summary>
    /// Sets the internal focus state (invoked by FocusManager).
    /// 內部設定焦點狀態。
    /// </summary>
    /// <param name="focused">Focus state flag. / 焦點狀態。</param>
    auto SetFocusedInternal(bool focused) noexcept -> void;

    /// <summary>
    /// Gets the Tab navigation order index.
    /// 取得 Tab 鍵跳轉序號。
    /// </summary>
    /// <returns>Tab index value. / Tab 鍵序號。</returns>
    COMPAT_NODISCARD auto GetTabIndex() const noexcept -> std::int32_t { return m_tabIndex; }

    /// <summary>
    /// Sets the Tab navigation order index.
    /// 設定 Tab 鍵跳轉序號。
    /// </summary>
    /// <param name="index">Tab index value. / Tab 鍵序號。</param>
    auto SetTabIndex(std::int32_t index) noexcept -> void { m_tabIndex = index; }

    /// <summary>
    /// Checks whether this element acts as a Tab navigation stop.
    /// 檢查是否為 Tab 停靠點。
    /// </summary>
    /// <returns>True if Tab stop. / 若為停靠點傳回 true。</returns>
    COMPAT_NODISCARD auto IsTabStop() const noexcept -> bool { return m_isTabStop; }

    /// <summary>
    /// Sets whether this element acts as a Tab navigation stop.
    /// 設定是否為 Tab 停靠點。
    /// </summary>
    /// <param name="tabStop">Tab stop flag. / 是否為停靠點。</param>
    auto SetTabStop(bool tabStop) noexcept -> void { m_isTabStop = tabStop; }

    // --- Lifetime Token & Managed Connections / 生命週期權杖與連線管理 ---

    /// <summary>
    /// Gets the lightweight LifetimeToken bound to this UIElement's lifespan.
    /// Automatically invalidated on destruction to guard async callbacks against Use-After-Free.
    /// 取得與本 UIElement 生命週期繫結之輕量級權杖 (LifetimeToken)。
    /// 當本元件解構時該權杖自動失效，可用於防範非同步回呼、Dispatcher 與定時器之 Use-After-Free。
    /// </summary>
    /// <returns>Associated LifetimeToken instance. / 所屬 LifetimeToken 實例。</returns>
    COMPAT_NODISCARD auto GetLifetimeToken() const noexcept -> LifetimeToken { return m_lifetimeToken; }

    /// <summary>
    /// Transfers an RAII ScopedConnection into this element's managed lifetime,
    /// disconnecting automatically when the element is destroyed.
    /// 將 RAII 訂閱連線納入本元件生命週期管理，元件解構時自動中斷訂閱。
    /// </summary>
    /// <param name="connection">ScopedConnection to manage. / 欲託管之 ScopedConnection。</param>
    auto ManageConnection(reactive::ScopedConnection connection) -> void {
        m_managedConnections.push_back(std::move(connection));
    }

    // --- Attached Layout Properties & Service Lifetime Storage / 附加排版屬性與附屬服務生命週期託管 ---

    /// <summary>
    /// Gets the Canvas Left attached coordinate stored on this element.
    /// 取得儲存於本元件上的 Canvas Left 附加座標。
    /// </summary>
    /// <returns>Left offset in logical pixels. / 邏輯像素 Left 偏移值。</returns>
    COMPAT_NODISCARD auto GetCanvasLeft() const noexcept -> float { return m_canvasLeft; }

    /// <summary>
    /// Sets the Canvas Left attached coordinate stored on this element.
    /// 設定儲存於本元件上的 Canvas Left 附加座標。
    /// </summary>
    /// <param name="left">Left offset in logical pixels. / 邏輯像素 Left 偏移值。</param>
    auto SetCanvasLeft(const float left) noexcept -> void { m_canvasLeft = left; }

    /// <summary>
    /// Gets the Canvas Top attached coordinate stored on this element.
    /// 取得儲存於本元件上的 Canvas Top 附加座標。
    /// </summary>
    /// <returns>Top offset in logical pixels. / 邏輯像素 Top 偏移值。</returns>
    COMPAT_NODISCARD auto GetCanvasTop() const noexcept -> float { return m_canvasTop; }

    /// <summary>
    /// Sets the Canvas Top attached coordinate stored on this element.
    /// 設定儲存於本元件上的 Canvas Top 附加座標。
    /// </summary>
    /// <param name="top">Top offset in logical pixels. / 邏輯像素 Top 偏移值。</param>
    auto SetCanvasTop(const float top) noexcept -> void { m_canvasTop = top; }

    /// <summary>
    /// Gets the Grid Row attached index stored on this element.
    /// 取得儲存於本元件上的 Grid Row 附加索引。
    /// </summary>
    /// <returns>Zero-based row index. / 從零起算之列索引。</returns>
    COMPAT_NODISCARD auto GetGridRow() const noexcept -> std::size_t { return m_gridRow; }

    /// <summary>
    /// Sets the Grid Row attached index stored on this element.
    /// 設定儲存於本元件上的 Grid Row 附加索引。
    /// </summary>
    /// <param name="row">Zero-based row index. / 從零起算之列索引。</param>
    auto SetGridRow(const std::size_t row) noexcept -> void { m_gridRow = row; }

    /// <summary>
    /// Gets the Grid Column attached index stored on this element.
    /// 取得儲存於本元件上的 Grid Column 附加索引。
    /// </summary>
    /// <returns>Zero-based column index. / 從零起算之欄索引。</returns>
    COMPAT_NODISCARD auto GetGridColumn() const noexcept -> std::size_t { return m_gridColumn; }

    /// <summary>
    /// Sets the Grid Column attached index stored on this element.
    /// 設定儲存於本元件上的 Grid Column 附加索引。
    /// </summary>
    /// <param name="col">Zero-based column index. / 從零起算之欄索引。</param>
    auto SetGridColumn(const std::size_t col) noexcept -> void { m_gridColumn = col; }

    /// <summary>
    /// Gets the Grid RowSpan attached count stored on this element.
    /// 取得儲存於本元件上的 Grid RowSpan 跨列數。
    /// </summary>
    /// <returns>Row span count (at least 1). / 跨列數（至少為 1）。</returns>
    COMPAT_NODISCARD auto GetGridRowSpan() const noexcept -> std::size_t { return m_gridRowSpan; }

    /// <summary>
    /// Sets the Grid RowSpan attached count stored on this element.
    /// 設定儲存於本元件上的 Grid RowSpan 跨列數。
    /// </summary>
    /// <param name="span">Row span count. / 跨列數。</param>
    auto SetGridRowSpan(const std::size_t span) noexcept -> void { m_gridRowSpan = span; }

    /// <summary>
    /// Gets the Grid ColumnSpan attached count stored on this element.
    /// 取得儲存於本元件上的 Grid ColumnSpan 跨欄數。
    /// </summary>
    /// <returns>Column span count (at least 1). / 跨欄數（至少為 1）。</returns>
    COMPAT_NODISCARD auto GetGridColumnSpan() const noexcept -> std::size_t { return m_gridColumnSpan; }

    /// <summary>
    /// Sets the Grid ColumnSpan attached count stored on this element.
    /// 設定儲存於本元件上的 Grid ColumnSpan 跨欄數。
    /// </summary>
    /// <param name="span">Column span count. / 跨欄數。</param>
    auto SetGridColumnSpan(const std::size_t span) noexcept -> void { m_gridColumnSpan = span; }

    /// <summary>
    /// Stores or clears a lifetime-bound attached service object on this element.
    /// Stored services are released automatically during ~UIElement().
    /// 於本元件儲存或移除與元件生命週期綁定之附屬服務物件，解構時自動釋放。
    /// </summary>
    /// <param name="key">Unique service identifier key. / 唯一服務識別鍵值。</param>
    /// <param name="service">Service instance, or nullptr to remove. / 服務實例，傳入 nullptr 代表移除。</param>
    auto SetAttachedService(std::uint32_t key, std::shared_ptr<void> service) -> void;

    /// <summary>
    /// Retrieves a previously stored attached service object by key.
    /// 依鍵值查詢先前儲存於本元件之附屬服務物件。
    /// </summary>
    /// <param name="key">Unique service identifier key. / 唯一服務識別鍵值。</param>
    /// <returns>Stored service pointer, or nullptr if absent. / 儲存之服務指標，不存在時回傳 nullptr。</returns>
    COMPAT_NODISCARD auto GetAttachedService(std::uint32_t key) const noexcept -> std::shared_ptr<void>;

protected:
    // Lifetime token invalidated upon destruction / 解構時自動失效之生命週期權杖
    core::LifetimeToken                     m_lifetimeToken{ core::LifetimeToken::Create() };
    // Managed RAII signal subscriptions / 受託管之 RAII 訊號訂閱連線
    std::vector<reactive::ScopedConnection> m_managedConnections;

    // Entry binding a numeric service key to a lifetime-owned attached service object
    // 綁定數值服務鍵值與生命週期託管附屬服務物件之項目
    struct AttachedServiceEntry {
        std::uint32_t         key = 0;
        std::shared_ptr<void> value;
    };

    // Attached services released automatically in ~UIElement() / 於解構時自動釋放之附屬服務清單
    std::vector<AttachedServiceEntry> m_attachedServices;

    // Built-in Canvas and Grid attached layout properties / 內建 Canvas 與 Grid 附加排版屬性
    float       m_canvasLeft = 0.0f;
    float       m_canvasTop = 0.0f;
    std::size_t m_gridRow = 0;
    std::size_t m_gridColumn = 0;
    std::size_t m_gridRowSpan = 1;
    std::size_t m_gridColumnSpan = 1;

    /// <summary>
    /// Internal entry storing a registered routed event listener.
    /// 儲存已註冊路由事件監聽器之內部結構項目。
    /// </summary>
    struct HandlerEntry {
        // Target routed event identifier / 目標路由事件識別碼
        std::uint32_t      eventId = 0;
        // Registered event handler callback / 已註冊之事件處理回呼
        RoutedEventHandler handler;
        // Whether to invoke even if handled / 是否接收已標記為 Handled 之事件
        bool               handledEventsToo = false;

        /// <summary>
        /// Default constructor.
        /// 預設建構子。
        /// </summary>
        HandlerEntry() = default;

        /// <summary>
        /// Constructs a HandlerEntry with event ID, callback, and handledEventsToo flag.
        /// 以事件識別碼、回呼與 handledEventsToo 旗標建構項目。
        /// </summary>
        /// <param name="id">Event identifier. / 事件識別碼。</param>
        /// <param name="h">Event handler callback. / 事件處理回呼。</param>
        /// <param name="too">Invoke on handled events flag. / 是否接收已處理事件。</param>
        HandlerEntry(std::uint32_t id, RoutedEventHandler h, bool too = false)
            : eventId(id), handler(std::move(h)), handledEventsToo(too) {}
    };

    // Registered routed event handlers / 已註冊之路由事件處理器清單
    std::vector<HandlerEntry>   m_eventHandlers;
    // Local DataContext instance / 本節點資料上下文指標
    std::shared_ptr<void>       m_dataContext;

    // Interaction & focus state flags / 互動與焦點狀態旗標
    bool                        m_isHitTestVisible = true;
    bool                        m_isFocusable = false;
    bool                        m_isFocused = false;
    std::int32_t                m_tabIndex = 0;
    bool                        m_isTabStop = true;

    // Layout constraints (< 0 width/height indicates Auto) / 佈局幾何約束 (寬高小於 0 表示 Auto)
    Thickness                   m_margin{ 0.0f, 0.0f, 0.0f, 0.0f };
    float                       m_width = -1.0f;
    float                       m_height = -1.0f;
    float                       m_minWidth = 0.0f;
    float                       m_maxWidth = 1000000.0f;
    float                       m_minHeight = 0.0f;
    float                       m_maxHeight = 1000000.0f;
    layout::HorizontalAlignment m_horizontalAlignment = layout::HorizontalAlignment::Stretch;
    layout::VerticalAlignment   m_verticalAlignment = layout::VerticalAlignment::Stretch;
    layout::Visibility          m_visibility = layout::Visibility::Visible;
    bool                        m_autoSize = false;

    // Cached layout results / 排版狀態快取
    Size                        m_desiredSize{ 0.0f, 0.0f };
    Rect                        m_renderBounds{ 0.0f, 0.0f, 0.0f, 0.0f };
    Size                        m_previousAvailableSize{ -1.0f, -1.0f };
    Rect                        m_previousFinalRect{ -1.0f, -1.0f, -1.0f, -1.0f };

    // Layout & visual dirty flags / 排版與視覺髒標記
    bool                        m_isMeasureValid = false;
    bool                        m_isArrangeValid = false;
    bool                        m_isVisualValid = false;
};

} // namespace core
} // namespace cppui
