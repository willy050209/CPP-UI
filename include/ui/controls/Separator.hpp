// filepath: include/ui/controls/Separator.hpp
/**
 * @file Separator.hpp
 * @brief Separator control rendering horizontal or vertical divider lines between control groups.
 *        分隔線控制項，支援水平與垂直方向之細線呈現。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/layout/LayoutTypes.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Separator control (Separator) used to visually divide groups of controls
/// inside menus, toolbars, or layout containers in horizontal or vertical orientation.
/// 分隔線控制項 (Separator)
/// 用於在選單、工具列或容器中區隔不同群組之控制項，支援水平與垂直方向。
/// </summary>
class Separator : public Control {
public:
    /// <summary>
    /// Constructs a default horizontal Separator control (thickness 1.0f).
    /// 建構預設水平分隔線控制項 (厚度為 1.0f)。
    /// </summary>
    Separator();

    /// <summary>
    /// Constructs a Separator control with the specified orientation.
    /// 建構指定方向之分隔線控制項。
    /// </summary>
    /// <param name="orientation">Line orientation (Horizontal or Vertical). / 分隔線方向 (Horizontal 或 Vertical)。</param>
    explicit Separator(layout::Orientation orientation);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~Separator() override = default;

    /// <summary>
    /// Gets the separator orientation.
    /// 取得分隔線方向。
    /// </summary>
    /// <returns>Orientation enum value. / 方向列舉值。</returns>
    COMPAT_NODISCARD auto GetOrientation() const noexcept -> layout::Orientation { return m_orientation; }

    /// <summary>
    /// Sets the separator orientation.
    /// 設定分隔線方向。
    /// </summary>
    /// <param name="orientation">Orientation enum value. / 方向列舉值。</param>
    auto SetOrientation(layout::Orientation orientation) -> void;

    /// <summary>
    /// Gets the separator line thickness in pixels.
    /// 取得分隔線線條厚度 (像素)。
    /// </summary>
    /// <returns>Thickness value in pixels. / 厚度數值。</returns>
    COMPAT_NODISCARD auto GetThickness() const noexcept -> float { return m_thickness; }

    /// <summary>
    /// Sets the separator line thickness.
    /// 設定分隔線線條厚度。
    /// </summary>
    /// <param name="thickness">Thickness in pixels; must be >= 0.0f. / 厚度像素值，必須大於等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when thickness is negative. / 當 thickness 小於 0.0f 時擲出。</exception>
    auto SetThickness(float thickness) -> void;

    /// <summary>
    /// Gets the separator line color.
    /// 取得分隔線繪製顏色。
    /// </summary>
    /// <returns>Line Color object. / 顏色物件。</returns>
    COMPAT_NODISCARD auto GetLineColor() const noexcept -> core::Color { return m_lineColor; }

    /// <summary>
    /// Sets the separator line color.
    /// 設定分隔線繪製顏色。
    /// </summary>
    /// <param name="color">Line Color to set. / 欲設定之顏色。</param>
    auto SetLineColor(core::Color color) -> void;

    /// <summary>
    /// Measures desired dimensions based on orientation and line thickness.
    /// 排版測量階段，依方向與厚度回傳所需尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the horizontal or vertical divider line.
    /// 控制項繪製階段，繪製水平或垂直分隔線。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

private:
    // Orientation, line thickness, color, and explicit color flag
    // 分隔線方向、線條厚度、顏色與顯式顏色旗標
    layout::Orientation m_orientation = layout::Orientation::Horizontal;
    float               m_thickness = 1.0f;
    core::Color         m_lineColor;
    bool                m_hasExplicitLineColor = false;
};

} // namespace controls
} // namespace cppui
