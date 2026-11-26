// filepath: include/ui/designer/surface/SnapEngine.hpp
/**
 * @file SnapEngine.hpp
 * @brief Stateless pure-functional smart snapping calculation engine (Snap-to-Grid & Snap-to-Sibling).
 *        智慧吸附純函數計算引擎 (Snap-to-Grid & Snap-to-Sibling)。
 */

#pragma once

#include <cmath>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/designer/surface/SurfaceTypes.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Result of a smart alignment snap calculation.
/// 吸附計算結果結構 (SnapResult)。
/// </summary>
struct SnapResult {
    // Adjusted top-left position of the target widget / 修正後之目標元件左上角座標
    core::Point snappedPos;
    // Triggered guide lines to render on the canvas / 觸發並需在畫布繪製之導引線清單
    std::vector<SnapLine> activeGuides;
    // Whether horizontal X axis was snapped / X 軸是否已吸附
    bool snappedX = false;
    // Whether vertical Y axis was snapped / Y 軸是否已吸附
    bool snappedY = false;
};

/// <summary>
/// Stateless smart snapping calculation engine following pure functional design.
/// 智慧吸附計算引擎 (SnapEngine)，遵循純函數原則，無任何內部狀態，專注於幾何對齊吸附計算。
/// </summary>
class CPPUI_API SnapEngine {
public:
    /// <summary>
    /// Computes the snapped coordinate value against grid intervals.
    /// 計算針對網格點之吸附數值。
    /// </summary>
    /// <param name="val">Original coordinate value. / 原始數值。</param>
    /// <param name="gridSize">Grid spacing. / 網格間距。</param>
    /// <param name="threshold">Snap threshold distance. / 吸附臨界閥值。</param>
    /// <returns>Snapped value if within threshold, otherwise original value. / 若在閥值內回傳吸附後數值，否則回傳原值。</returns>
    COMPAT_NODISCARD static auto SnapToGrid(float val, float gridSize, float threshold) noexcept -> float;

    /// <summary>
    /// Computes smart edge/center guide alignment and grid snapping against sibling bounds.
    /// 針對拖曳目標矩形與兄弟元件清單執行智慧邊緣/中心線與網格吸附計算。
    /// </summary>
    /// <param name="targetBounds">Current bounds of the dragged target (DIP). / 目標元件當前邊界矩形 (DIP)。</param>
    /// <param name="siblingBounds">Bounds of sibling widgets. / 其他兄弟元件邊界矩形清單。</param>
    /// <param name="options">Surface configuration options. / 畫布表面選項組態。</param>
    /// <returns>SnapResult with adjusted position and active guides. / 吸附結果物件（包含修正後位置與導引線）。</returns>
    COMPAT_NODISCARD static auto CalculateSnap(
        const core::Rect& targetBounds,
        compat::span<const core::Rect> siblingBounds,
        const SurfaceOptions& options
    ) -> SnapResult;
};

} // namespace surface
} // namespace designer
} // namespace cppui
