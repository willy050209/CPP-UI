// filepath: include/ui/controls/ScrollViewer.hpp
/**
 * @file ScrollViewer.hpp
 * @brief Declares ScrollViewer control providing a scrollable viewport, mouse wheel interaction, boundary clipping, and visual scrollbars.
 *        宣告滾動容器控制項 (ScrollViewer)，提供可視區域滾動、滑鼠滾輪支援、邊界裁切與自繪視覺卷軸。
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/input/PointerEventArgs.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Scrollbar visibility policy enumeration (aligned with WPF ScrollBarVisibility).
/// 卷軸可見性策略列舉 (ScrollBarVisibility，對標 WPF ScrollBarVisibility)。
/// </summary>
enum class ScrollBarVisibility : std::uint32_t {
    Disabled = 0,
    Auto     = 1,
    Hidden   = 2,
    Visible  = 3
};

/// <summary>
/// Scrollable container control (ScrollViewer) providing viewport scrolling,
/// mouse wheel support, and rendered scrollbar tracks and thumbs.
/// 具備可視區域滾動、滑鼠滾輪支援與自繪卷軸軌道滑塊的滾動容器控制項 (ScrollViewer)。
/// </summary>
class ScrollViewer : public ContentControl {
public:
    using ScrollBarVisibility = cppui::controls::ScrollBarVisibility;

    /// <summary>
    /// Constructs an empty ScrollViewer control.
    /// 建構空白滾動容器控制項。
    /// </summary>
    ScrollViewer();

    /// <summary>
    /// Constructs a ScrollViewer wrapping the specified content element.
    /// 建構包含特定子內容之滾動容器控制項。
    /// </summary>
    /// <param name="content">Child element shared pointer; must not be nullptr. / 子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when content is nullptr. / 當 content 為 nullptr 時擲出。</exception>
    explicit ScrollViewer(std::shared_ptr<core::UIElement> content);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ScrollViewer() override = default;

    /// <summary>
    /// Gets the current vertical scroll offset in pixels.
    /// 取得當前垂直滾動偏移量 (像素)。
    /// </summary>
    /// <returns>Vertical scroll offset in pixels. / 垂直偏移像素值。</returns>
    COMPAT_NODISCARD auto GetVerticalOffset() const noexcept -> float { return m_verticalOffset; }

    /// <summary>
    /// Sets the vertical scroll offset (clamped to [0, ExtentHeight - ViewportHeight]).
    /// 設定垂直滾動偏移量 (將自動限制於 [0, ExtentHeight - ViewportHeight])。
    /// </summary>
    /// <param name="offset">Target vertical offset in pixels. / 目標偏移像素值。</param>
    auto SetVerticalOffset(float offset) -> void;

    /// <summary>
    /// Gets the current horizontal scroll offset in pixels.
    /// 取得當前水平滾動偏移量 (像素)。
    /// </summary>
    /// <returns>Horizontal scroll offset in pixels. / 水平偏移像素值。</returns>
    COMPAT_NODISCARD auto GetHorizontalOffset() const noexcept -> float { return m_horizontalOffset; }

    /// <summary>
    /// Sets the horizontal scroll offset.
    /// 設定水平滾動偏移量。
    /// </summary>
    /// <param name="offset">Target horizontal offset in pixels. / 目標偏移像素值。</param>
    auto SetHorizontalOffset(float offset) -> void;

    /// <summary>
    /// Gets the total vertical extent height of the scrolled content.
    /// 取得內容延伸整體高度 (ExtentHeight)。
    /// </summary>
    /// <returns>Total extent height in pixels. / 內容總高度像素值。</returns>
    COMPAT_NODISCARD auto GetExtentHeight() const noexcept -> float { return m_extentHeight; }

    /// <summary>
    /// Gets the total horizontal extent width of the scrolled content.
    /// 取得內容延伸整體寬度 (ExtentWidth)。
    /// </summary>
    /// <returns>Total extent width in pixels. / 內容總寬度像素值。</returns>
    COMPAT_NODISCARD auto GetExtentWidth() const noexcept -> float { return m_extentWidth; }

    /// <summary>
    /// Gets the current visible viewport height.
    /// 取得當前可視視區高度 (ViewportHeight)。
    /// </summary>
    /// <returns>Viewport height in pixels. / 視區高度像素值。</returns>
    COMPAT_NODISCARD auto GetViewportHeight() const noexcept -> float { return m_viewportHeight; }

    /// <summary>
    /// Gets the current visible viewport width.
    /// 取得當前可視視區寬度 (ViewportWidth)。
    /// </summary>
    /// <returns>Viewport width in pixels. / 視區寬度像素值。</returns>
    COMPAT_NODISCARD auto GetViewportWidth() const noexcept -> float { return m_viewportWidth; }

    /// <summary>
    /// Gets the step distance for a single wheel notch or line scroll (default 32 px).
    /// 取得單次滾輪或按鍵滾動之步進距離 (預設為 32 像素)。
    /// </summary>
    /// <returns>Scroll step in pixels. / 步進距離像素值。</returns>
    COMPAT_NODISCARD auto GetScrollStep() const noexcept -> float { return m_scrollStep; }

    /// <summary>
    /// Sets the step distance for single-line or wheel scrolling.
    /// 設定單次滾動步進距離。
    /// </summary>
    /// <param name="step">Scroll step in pixels. / 步進距離像素值。</param>
    auto SetScrollStep(float step) noexcept -> void;

    /// <summary>
    /// Gets the width of the vertical scrollbar.
    /// 取得垂直卷軸之寬度。
    /// </summary>
    /// <returns>Scrollbar width in pixels. / 卷軸寬度像素值。</returns>
    COMPAT_NODISCARD auto GetScrollBarWidth() const noexcept -> float { return m_scrollBarWidth; }

    /// <summary>
    /// Sets the width of the vertical scrollbar.
    /// 設定垂直卷軸寬度。
    /// </summary>
    /// <param name="width">Scrollbar width in pixels. / 卷軸寬度像素值。</param>
    auto SetScrollBarWidth(float width) noexcept -> void;

    /// <summary>
    /// Gets the horizontal scrollbar visibility policy.
    /// 取得水平卷軸可見性策略。
    /// </summary>
    /// <returns>ScrollBarVisibility enum value. / ScrollBarVisibility 列舉值。</returns>
    COMPAT_NODISCARD auto GetHorizontalScrollBarVisibility() const noexcept -> ScrollBarVisibility {
        return m_horizontalScrollBarVisibility;
    }

    /// <summary>
    /// Sets the horizontal scrollbar visibility policy.
    /// 設定水平卷軸可見性策略。
    /// </summary>
    /// <param name="visibility">ScrollBarVisibility enum value. / ScrollBarVisibility 列舉值。</param>
    auto SetHorizontalScrollBarVisibility(ScrollBarVisibility visibility) noexcept -> void {
        m_horizontalScrollBarVisibility = visibility;
        InvalidateVisual();
    }

    /// <summary>
    /// Gets the vertical scrollbar visibility policy.
    /// 取得垂直卷軸可見性策略。
    /// </summary>
    /// <returns>ScrollBarVisibility enum value. / ScrollBarVisibility 列舉值。</returns>
    COMPAT_NODISCARD auto GetVerticalScrollBarVisibility() const noexcept -> ScrollBarVisibility {
        return m_verticalScrollBarVisibility;
    }

    /// <summary>
    /// Sets the vertical scrollbar visibility policy.
    /// 設定垂直卷軸可見性策略。
    /// </summary>
    /// <param name="visibility">ScrollBarVisibility enum value. / ScrollBarVisibility 列舉值。</param>
    auto SetVerticalScrollBarVisibility(ScrollBarVisibility visibility) noexcept -> void {
        m_verticalScrollBarVisibility = visibility;
        InvalidateVisual();
    }

    /// <summary>
    /// Scrolls vertically to the top edge.
    /// 滾動至最頂端。
    /// </summary>
    auto ScrollToHome() -> void;

    /// <summary>
    /// Scrolls vertically to the bottom edge.
    /// 滾動至最底端。
    /// </summary>
    auto ScrollToEnd() -> void;

    /// <summary>
    /// Scrolls to the top (aligned with WPF ScrollToTop).
    /// 滾動至最頂端 (對標 WPF ScrollToTop)。
    /// </summary>
    auto ScrollToTop() -> void { ScrollToHome(); }

    /// <summary>
    /// Scrolls to the bottom (aligned with WPF ScrollToBottom).
    /// 滾動至最底端 (對標 WPF ScrollToBottom)。
    /// </summary>
    auto ScrollToBottom() -> void { ScrollToEnd(); }

    /// <summary>
    /// Scrolls horizontally to the left edge (aligned with WPF ScrollToLeftEnd).
    /// 滾動至最左端 (對標 WPF ScrollToLeftEnd)。
    /// </summary>
    auto ScrollToLeftEnd() -> void { SetHorizontalOffset(0.0f); }

    /// <summary>
    /// Scrolls horizontally to the right edge (aligned with WPF ScrollToRightEnd).
    /// 滾動至最右端 (對標 WPF ScrollToRightEnd)。
    /// </summary>
    auto ScrollToRightEnd() -> void { SetHorizontalOffset(m_extentWidth - m_viewportWidth); }

    /// <summary>
    /// Scrolls up by one step.
    /// 向上滾動一行步進量。
    /// </summary>
    auto LineUp() -> void;

    /// <summary>
    /// Scrolls down by one step.
    /// 向下滾動一行步進量。
    /// </summary>
    auto LineDown() -> void;

    /// <summary>
    /// Scrolls left by one step.
    /// 向左滾動一行步進量。
    /// </summary>
    auto LineLeft() -> void { SetHorizontalOffset(m_horizontalOffset - m_scrollStep); }

    /// <summary>
    /// Scrolls right by one step.
    /// 向右滾動一行步進量。
    /// </summary>
    auto LineRight() -> void { SetHorizontalOffset(m_horizontalOffset + m_scrollStep); }

    /// <summary>
    /// Scrolls up by one viewport page height.
    /// 向上滾動一整頁視區高度。
    /// </summary>
    auto PageUp() -> void;

    /// <summary>
    /// Scrolls down by one viewport page height.
    /// 向下滾動一整頁視區高度。
    /// </summary>
    auto PageDown() -> void;

    /// <summary>
    /// Measure pass: gives child content unconstrained height to compute true extent size.
    /// 測量階段：允許內部子內容具有無限垂直高度以獲取真實延伸尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arrange pass: positions child content according to scroll offsets and updates viewport metrics.
    /// 排列階段：依據垂直偏移位置配置子內容，並計算可視區範圍。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 容器最終尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders container background and border.
    /// 繪製容器外觀背景與邊框。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Post-render pass: renders floating scrollbar track and thumb above child content.
    /// 後置繪製階段：於子內容上方呈現浮動卷軸軌道與滑塊。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnPostRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme color tokens to the scrollbar.
    /// 套用主題規格代幣至卷軸。
    /// </summary>
    /// <param name="theme">Theme reference. / 主題常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

protected:
    /// <summary>
    /// Computes the bounding rectangle of the vertical scrollbar track.
    /// 計算卷軸軌道之區域矩形。
    /// </summary>
    /// <returns>Track bounding rectangle. / 軌道矩形。</returns>
    COMPAT_NODISCARD auto GetTrackRect() const noexcept -> core::Rect;

    /// <summary>
    /// Computes the bounding rectangle of the vertical scrollbar thumb.
    /// 計算卷軸滑塊之區域矩形。
    /// </summary>
    /// <returns>Thumb bounding rectangle. / 滑塊矩形。</returns>
    COMPAT_NODISCARD auto GetThumbRect() const noexcept -> core::Rect;

private:
    /// <summary>
    /// Registers pointer wheel and scrollbar thumb drag event handlers.
    /// 註冊滾輪與卷軸滑塊拖曳事件處理常式。
    /// </summary>
    auto InitializeHandlers() -> void;

    // Current vertical scroll offset / 當前垂直滾動偏移量
    float m_verticalOffset   = 0.0f;
    // Current horizontal scroll offset / 當前水平滾動偏移量
    float m_horizontalOffset = 0.0f;
    // Content total extent height / 內容延伸總高度
    float m_extentHeight     = 0.0f;
    // Content total extent width / 內容延伸總寬度
    float m_extentWidth      = 0.0f;
    // Visible viewport height / 可視視區高度
    float m_viewportHeight   = 0.0f;
    // Visible viewport width / 可視視區寬度
    float m_viewportWidth    = 0.0f;
    // Single step scroll distance / 單步滾動距離
    float m_scrollStep       = 32.0f;
    // Vertical scrollbar width / 垂直卷軸寬度
    float m_scrollBarWidth   = 10.0f;

    // Horizontal scrollbar visibility policy / 水平卷軸可見性策略
    ScrollBarVisibility m_horizontalScrollBarVisibility = ScrollBarVisibility::Disabled;
    // Vertical scrollbar visibility policy / 垂直卷軸可見性策略
    ScrollBarVisibility m_verticalScrollBarVisibility   = ScrollBarVisibility::Auto;

    // Thumb drag interaction state / 滑塊拖曳互動狀態
    bool  m_isDraggingThumb  = false;
    // Thumb hover state / 滑塊懸停狀態
    bool  m_isThumbHovered   = false;
    // Mouse Y at drag start / 拖曳起點滑鼠 Y 座標
    float m_dragStartMouseY  = 0.0f;
    // Vertical offset at drag start / 拖曳起點垂直偏移量
    float m_dragStartOffset  = 0.0f;

    // Scrollbar track color / 卷軸軌道色彩
    core::Color m_trackColor{ 30, 34, 45, 140 };
    // Scrollbar thumb resting color / 卷軸滑塊預設色彩
    core::Color m_thumbColor{ 100, 115, 140, 180 };
    // Scrollbar thumb hover color / 卷軸滑塊懸停色彩
    core::Color m_thumbHoverColor{ 130, 150, 180, 220 };
    // Scrollbar thumb pressed color / 卷軸滑塊按下色彩
    core::Color m_thumbPressedColor{ 160, 180, 210, 255 };
};

} // namespace controls
} // namespace cppui
