// filepath: include/ui/layout/StackPanel.hpp
/**
 * @file StackPanel.hpp
 * @brief Declares StackPanel, a linear layout container stacking children horizontally or vertically with spacing.
 *        宣告 StackPanel 線性堆疊排版容器，支援水平或垂直軸向排列與子元件間距。
 */

#pragma once

#include "ui/layout/LayoutTypes.hpp"
#include "ui/layout/Panel.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Linear stacking layout panel arranging child elements horizontally or vertically with configurable spacing.
/// 線性堆疊排版容器 (StackPanel)，將子元件依照水平或垂直軸線依序排列，支援元件間距 (Spacing)。
/// </summary>
class StackPanel : public Panel {
public:
    /// <summary>
    /// Constructs a StackPanel with the given orientation.
    /// 建構線性堆疊排版容器。
    /// </summary>
    /// <param name="orientation">Stacking direction, defaulting to Vertical. / 排列方向，預設為垂直 (Vertical)。</param>
    explicit StackPanel(Orientation orientation = Orientation::Vertical) noexcept
        : m_orientation(orientation) {}

    /// <summary>
    /// Virtual destructor for StackPanel.
    /// StackPanel 虛擬解構子。
    /// </summary>
    ~StackPanel() override = default;

    /// <summary>
    /// Gets the current stacking orientation.
    /// 取得當前堆疊排列方向。
    /// </summary>
    /// <returns>Orientation enum value. / Orientation 列舉值。</returns>
    COMPAT_NODISCARD auto GetOrientation() const noexcept -> Orientation { return m_orientation; }

    /// <summary>
    /// Sets the stacking orientation.
    /// 設定堆疊排列方向。
    /// </summary>
    /// <param name="orientation">Orientation enum value. / Orientation 列舉值。</param>
    auto SetOrientation(Orientation orientation) -> void;

    /// <summary>
    /// Gets the spacing between adjacent children in pixels.
    /// 取得子元件之間的間距。
    /// </summary>
    /// <returns>Spacing in pixels. / 間距像素值。</returns>
    COMPAT_NODISCARD auto GetSpacing() const noexcept -> float { return m_spacing; }

    /// <summary>
    /// Sets the spacing between adjacent children in pixels.
    /// 設定子元件之間的間距。
    /// </summary>
    /// <param name="spacing">Spacing in pixels. / 間距像素值。</param>
    auto SetSpacing(float spacing) -> void;

    /// <summary>
    /// Measures children along the main axis and finds the maximum cross-axis extent.
    /// 覆寫排版度量，沿主軸累加各子節點尺寸並求副軸最大尺寸。
    /// </summary>
    /// <param name="availableSize">Available layout size. / 可用尺寸。</param>
    /// <returns>Desired container size. / 容器期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges children sequentially along the main axis.
    /// 覆寫排版排列，沿主軸依序放置各子元件。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

private:
    // Stacking axis orientation / 堆疊排列方向
    Orientation m_orientation = Orientation::Vertical;
    // Spacing between consecutive visible children / 相鄰可見子元件間距
    float       m_spacing = 0.0f;
};

} // namespace layout
} // namespace cppui
