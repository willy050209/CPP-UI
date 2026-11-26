// filepath: include/ui/layout/Canvas.hpp
/**
 * @file Canvas.hpp
 * @brief Declares Canvas, an absolute-positioning panel container supporting Left and Top attached properties.
 *        宣告 Canvas 絕對定位版面容器，支援子元件 X/Y (Left/Top) 附加屬性配置。
 */

#pragma once

#include <memory>
#include <unordered_map>
#include "compat/Compat.hpp"
#include "ui/layout/Panel.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Absolute-positioning layout panel supporting Left and Top attached properties for child coordinates.
/// 絕對定位版面容器 (Canvas)，允許透過 Canvas::SetLeft、Canvas::SetTop 等附加屬性精確設定子元件於畫布中的絕對位置。
/// </summary>
class Canvas : public Panel {
public:
    /// <summary>
    /// Constructs a Canvas layout container.
    /// 建構畫布版面容器。
    /// </summary>
    Canvas() = default;

    /// <summary>
    /// Virtual destructor for Canvas.
    /// Canvas 虛擬解構子。
    /// </summary>
    ~Canvas() override = default;

    /// <summary>
    /// Sets the Left attached property of an element on the canvas.
    /// 設定元件於畫布中的 Left 附加屬性。
    /// </summary>
    /// <param name="element">Target UI element reference. / 目標 UI 元件引用。</param>
    /// <param name="left">X-axis offset in pixels. / X 軸偏移像素值。</param>
    static auto SetLeft(core::UIElement& element, float left) -> void;

    /// <summary>
    /// Gets the Left attached property of an element on the canvas.
    /// 取得元件於畫布中的 Left 附加屬性。
    /// </summary>
    /// <param name="element">Target UI element const reference. / 目標 UI 元件常數引用。</param>
    /// <returns>X-axis offset in pixels. / X 軸偏移像素值。</returns>
    COMPAT_NODISCARD static auto GetLeft(const core::UIElement& element) -> float;

    /// <summary>
    /// Sets the Top attached property of an element on the canvas.
    /// 設定元件於畫布中的 Top 附加屬性。
    /// </summary>
    /// <param name="element">Target UI element reference. / 目標 UI 元件引用。</param>
    /// <param name="top">Y-axis offset in pixels. / Y 軸偏移像素值。</param>
    static auto SetTop(core::UIElement& element, float top) -> void;

    /// <summary>
    /// Gets the Top attached property of an element on the canvas.
    /// 取得元件於畫布中的 Top 附加屬性。
    /// </summary>
    /// <param name="element">Target UI element const reference. / 目標 UI 元件常數引用。</param>
    /// <returns>Y-axis offset in pixels. / Y 軸偏移像素值。</returns>
    COMPAT_NODISCARD static auto GetTop(const core::UIElement& element) -> float;

    /// <summary>
    /// Sets the Left attached property of an element (shared_ptr overload).
    /// 設定元件於畫布中的 Left 附加屬性 (shared_ptr 多載)。
    /// </summary>
    /// <param name="element">Target UI element smart pointer. / 目標 UI 元件智慧指標。</param>
    /// <param name="left">X-axis offset in pixels. / X 軸偏移像素值。</param>
    static auto SetLeft(const std::shared_ptr<core::UIElement>& element, float left) -> void;

    /// <summary>
    /// Gets the Left attached property of an element (shared_ptr overload).
    /// 取得元件於畫布中的 Left 附加屬性 (shared_ptr 多載)。
    /// </summary>
    /// <param name="element">Target UI element smart pointer. / 目標 UI 元件智慧指標。</param>
    /// <returns>X-axis offset in pixels. / X 軸偏移像素值。</returns>
    COMPAT_NODISCARD static auto GetLeft(const std::shared_ptr<core::UIElement>& element) -> float;

    /// <summary>
    /// Sets the Top attached property of an element (shared_ptr overload).
    /// 設定元件於畫布中的 Top 附加屬性 (shared_ptr 多載)。
    /// </summary>
    /// <param name="element">Target UI element smart pointer. / 目標 UI 元件智慧指標。</param>
    /// <param name="top">Y-axis offset in pixels. / Y 軸偏移像素值。</param>
    static auto SetTop(const std::shared_ptr<core::UIElement>& element, float top) -> void;

    /// <summary>
    /// Gets the Top attached property of an element (shared_ptr overload).
    /// 取得元件於畫布中的 Top 附加屬性 (shared_ptr 多載)。
    /// </summary>
    /// <param name="element">Target UI element smart pointer. / 目標 UI 元件智慧指標。</param>
    /// <returns>Y-axis offset in pixels. / Y 軸偏移像素值。</returns>
    COMPAT_NODISCARD static auto GetTop(const std::shared_ptr<core::UIElement>& element) -> float;

    /// <summary>
    /// Measures each visible child with unconstrained canvas bounds.
    /// 覆寫排版度量，畫布依據子元件期望尺寸進行度量。
    /// </summary>
    /// <param name="availableSize">Available size. / 可用尺寸。</param>
    /// <returns>Desired size of the canvas (0, 0). / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges each visible child at its attached Left/Top absolute coordinates.
    /// 覆寫排版排列，依據 Left/Top 附加屬性將子元件配置至絕對座標。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

private:
    // Attached Left coordinate storage / Left 附加屬性儲存表
    static std::unordered_map<const core::UIElement*, float> s_leftProperties;
    // Attached Top coordinate storage / Top 附加屬性儲存表
    static std::unordered_map<const core::UIElement*, float> s_topProperties;
};

} // namespace layout
} // namespace cppui
