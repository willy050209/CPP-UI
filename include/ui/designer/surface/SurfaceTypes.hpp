// filepath: include/ui/designer/surface/SurfaceTypes.hpp
/**
 * @file SurfaceTypes.hpp
 * @brief Core design surface types, resize handle enumerations, snap guide descriptors, and surface configuration options.
 *        CPPUI Designer 設計表面基礎型別、控制點列舉、吸附導引線與組態選項。
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/controls/Control.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Eight-way selection resize handle enumeration.
/// 八向選取縮放控制點列舉 (HandleType)。
/// </summary>
enum class HandleType : std::uint8_t {
    None = 0,
    TopLeft,
    TopCenter,
    TopRight,
    MiddleLeft,
    MiddleRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

/// <summary>
/// Canvas pointer drag interaction mode enumeration.
/// 畫布滑鼠拖曳互動模式列舉 (DragMode)。
/// </summary>
enum class DragMode : std::uint8_t {
    None = 0,
    Move,
    Resize,
    RubberBand,
    Create,
    ScrollH,
    ScrollV
};

/// <summary>
/// Snap guide orientation enumeration.
/// 吸附導引線方向列舉 (SnapOrientation)。
/// </summary>
enum class SnapOrientation : std::uint8_t {
    Horizontal, // Horizontal line (fixed Y axis) / 水平線 (Y 軸固定)
    Vertical    // Vertical line (fixed X axis) / 垂直線 (X 軸固定)
};

/// <summary>
/// Smart alignment snap guide descriptor.
/// 智慧吸附導引線描述項 (SnapLine)。
/// </summary>
struct SnapLine {
    // Line orientation / 導引線方向
    SnapOrientation orientation = SnapOrientation::Horizontal;
    // X coordinate for vertical lines, or Y coordinate for horizontal lines / 垂直線之 X 座標，或水平線之 Y 座標
    float position = 0.0f;
    // Segment start coordinate (DIP) / 線段起點座標 (DIP)
    float start = 0.0f;
    // Segment end coordinate (DIP) / 線段終點座標 (DIP)
    float end = 0.0f;
    // Guide line color (default Magenta) / 導引線色彩 (預設洋紅 Magenta)
    core::Color color{ 224, 17, 95, 255 };

    /// <summary>
    /// Compares two SnapLine instances for equality.
    /// 比較兩個 SnapLine 實例是否相等。
    /// </summary>
    /// <param name="other">Other SnapLine to compare against. / 欲比較之另一 SnapLine 實例。</param>
    /// <returns>True if all fields are equal. / 若所有欄位相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const SnapLine& other) const noexcept -> bool {
        return orientation == other.orientation &&
               position == other.position &&
               start == other.start &&
               end == other.end &&
               color == other.color;
    }
};

/// <summary>
/// Design surface appearance and snapping configuration options.
/// 畫布表面選項組態 (SurfaceOptions)。
/// </summary>
struct SurfaceOptions {
    // Grid spacing in DIP / 網格間距 (DIP)
    float gridSize = 8.0f;
    // Enable snapping to grid / 是否啟用網格吸附
    bool snapToGrid = true;
    // Enable snapping to sibling guides / 是否啟用兄弟元件導引線吸附
    bool snapToGuides = true;
    // Snap threshold distance in DIP / 吸附臨界閥值 (DIP)
    float snapThreshold = 6.0f;
    // Show background dot grid / 是否顯示背景網格點
    bool showGrid = true;
    // Grid dot color / 網格點色彩
    core::Color gridColor{ 200, 200, 200, 60 };
    // Selection box outline color / 選取外框線色彩
    core::Color selectionBorderColor{ 0, 120, 215, 255 };
    // Selection box fill color / 選取框填滿色彩
    core::Color selectionFillColor{ 0, 0, 0, 0 };
    // Resize handle fill color / 控制點填充色彩
    core::Color handleColor{ 255, 255, 255, 255 };
    // Resize handle border color / 控制點邊框色彩
    core::Color handleBorderColor{ 0, 120, 215, 255 };
    // Resize handle side length in DIP / 控制點方塊邊長 (DIP)
    float handleSize = 6.0f;
};

/// <summary>
/// Returns the mouse cursor style corresponding to an eight-way HandleType.
/// 依據八向 HandleType 取得對應之滑鼠游標樣式。
/// </summary>
/// <param name="handle">Handle type. / 控制點類型。</param>
/// <returns>CursorType enumeration value. / CursorType 游標列舉值。</returns>
COMPAT_NODISCARD CPPUI_API auto GetCursorForHandle(HandleType handle) noexcept -> controls::CursorType;

/// <summary>
/// Computes the geometric square bounds of a handle for a given element bounding rectangle.
/// 計算指定控制點在給定元件邊界矩形下的 Handle 幾何小方塊。
/// </summary>
/// <param name="bounds">Target element bounding rectangle. / 目標元件邊界矩形。</param>
/// <param name="handle">Handle type. / 控制點類型。</param>
/// <param name="size">Handle side length in pixels. / Handle 方塊邊長 (像素)。</param>
/// <returns>Bounding Rect of the handle. / Handle 所在之 Rect 邊界。</returns>
COMPAT_NODISCARD CPPUI_API auto GetHandleRect(const core::Rect& bounds, HandleType handle, float size = 6.0f) noexcept -> core::Rect;

} // namespace surface
} // namespace designer
} // namespace cppui
