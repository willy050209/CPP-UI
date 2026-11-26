// filepath: include/ui/layout/LayoutTypes.hpp
/**
 * @file LayoutTypes.hpp
 * @brief Core layout enumerations (HorizontalAlignment, VerticalAlignment, Visibility, Orientation).
 *        佈局基礎列舉型別定義 (HorizontalAlignment, VerticalAlignment, Visibility, Orientation)。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Horizontal alignment mode for layout positioning.
/// 水平對齊模式。
/// </summary>
enum class HorizontalAlignment : std::uint8_t {
    // Align to the left edge / 靠左對齊
    Left = 0,
    // Center horizontally / 水平置中
    Center = 1,
    // Align to the right edge / 靠右對齊
    Right = 2,
    // Stretch to fill available width / 延展填滿可用寬度
    Stretch = 3
};

/// <summary>
/// Vertical alignment mode for layout positioning.
/// 垂直對齊模式。
/// </summary>
enum class VerticalAlignment : std::uint8_t {
    // Align to the top edge / 靠上對齊
    Top = 0,
    // Center vertically / 垂直置中
    Center = 1,
    // Align to the bottom edge / 靠下對齊
    Bottom = 2,
    // Stretch to fill available height / 延展填滿可用高度
    Stretch = 3
};

/// <summary>
/// Visibility state of a UI element during layout and rendering.
/// 元件可見性狀態。
/// </summary>
enum class Visibility : std::uint8_t {
    // Display the element and participate in layout / 正常顯示並參與排版
    Visible = 0,
    // Do not render, but reserve space in layout / 隱藏不渲染，但仍保留尺寸空間參與排版
    Hidden = 1,
    // Do not display and occupy no layout space (DesiredSize = 0, 0) / 完全摺疊隱藏，不佔用任何排版空間 (DesiredSize = 0, 0)
    Collapsed = 2
};

/// <summary>
/// Primary stacking direction for linear containers such as StackPanel.
/// 排列方向 (用於 StackPanel 等線性容器)。
/// </summary>
enum class Orientation : std::uint8_t {
    // Arrange children horizontally from left to right / 由左至右水平排列
    Horizontal = 0,
    // Arrange children vertically from top to bottom / 由上至下垂直排列
    Vertical = 1
};

} // namespace layout
} // namespace cppui
