// filepath: src/designer/surface/SnapEngine.cpp
/**
 * @file SnapEngine.cpp
 * @brief Implementation of the stateless pure-functional smart snapping calculation engine.
 *        智慧吸附純函數計算引擎實作，採用宣告式摺疊與零狀態純函數設計。
 */

#include "ui/designer/surface/SnapEngine.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace cppui {
namespace designer {
namespace surface {

namespace {

struct AxisSnapAcc final {
    bool found = false;
    float bestDelta = 0.0f;
    float guidePos = 0.0f;
    float guideStart = 0.0f;
    float guideEnd = 0.0f;
};

struct AlignPair final {
    float target;
    float sibling;
    float guidePos;
};

// Evaluates best alignment candidate along a single axis (X or Y) using declarative fold_left
// 使用宣告式 fold_left 計算單軸（X 或 Y）之最佳對齊吸附候選結果
auto CalculateAxisSnap(
    const core::Rect& targetBounds,
    const compat::span<const core::Rect> siblingBounds,
    const float snapThreshold,
    const bool isVerticalGuide
) -> compat::optional<AxisSnapAcc> {
    const float tMin = isVerticalGuide ? targetBounds.x : targetBounds.y;
    const float tSize = isVerticalGuide ? targetBounds.width : targetBounds.height;
    const float tCenter = tMin + tSize * 0.5f;
    const float tMax = tMin + tSize;

    const float tOrthMin = isVerticalGuide ? targetBounds.y : targetBounds.x;
    const float tOrthMax = tOrthMin + (isVerticalGuide ? targetBounds.height : targetBounds.width);

    const AxisSnapAcc initAcc{ false, snapThreshold + 1.0f, 0.0f, 0.0f, 0.0f };

    const AxisSnapAcc best = compat::ranges::fold_left(
        siblingBounds,
        initAcc,
        [&](AxisSnapAcc acc, const core::Rect& sib) -> AxisSnapAcc {
            const float sMin = isVerticalGuide ? sib.x : sib.y;
            const float sSize = isVerticalGuide ? sib.width : sib.height;
            const float sCenter = sMin + sSize * 0.5f;
            const float sMax = sMin + sSize;

            const float sOrthMin = isVerticalGuide ? sib.y : sib.x;
            const float sOrthMax = sOrthMin + (isVerticalGuide ? sib.height : sib.width);

            const std::array<AlignPair, 5> pairs = {{
                { tMin,    sMin,    sMin },    // Leading edge align / 前緣對齊
                { tMax,    sMax,    sMax },    // Trailing edge align / 後緣對齊
                { tCenter, sCenter, sCenter }, // Center align / 中心對齊
                { tMin,    sMax,    sMax },    // Leading to trailing / 前緣貼齊後緣
                { tMax,    sMin,    sMin }     // Trailing to leading / 後緣貼齊前緣
            }};

            return compat::ranges::fold_left(
                pairs,
                acc,
                [&](const AxisSnapAcc cur, const AlignPair& p) -> AxisSnapAcc {
                    const float delta = p.sibling - p.target;
                    if (std::abs(delta) <= snapThreshold && std::abs(delta) < std::abs(cur.bestDelta)) {
                        return AxisSnapAcc{
                            true,
                            delta,
                            p.guidePos,
                            (std::min)(tOrthMin, sOrthMin) - 10.0f,
                            (std::max)(tOrthMax, sOrthMax) + 10.0f
                        };
                    }
                    return cur;
                }
            );
        }
    );

    if (!best.found) {
        return compat::nullopt;
    }
    return best;
}

} // anonymous namespace

auto SnapEngine::SnapToGrid(const float val, const float gridSize, const float threshold) noexcept -> float {
    if (gridSize <= 0.0f) {
        return val;
    }
    const float rounded = std::round(val / gridSize) * gridSize;
    if (std::abs(val - rounded) <= threshold) {
        return rounded;
    }
    return val;
}

auto SnapEngine::CalculateSnap(
    const core::Rect& targetBounds,
    const compat::span<const core::Rect> siblingBounds,
    const SurfaceOptions& options
) -> SnapResult {
    SnapResult result;
    result.snappedPos = core::Point(targetBounds.x, targetBounds.y);

    if (options.snapToGuides) {
        // Horizontal X axis snapping (vertical guide line)
        // 水平 X 軸吸附運算（產生垂直導引線）
        if (const auto snapX = CalculateAxisSnap(targetBounds, siblingBounds, options.snapThreshold, true)) {
            result.snappedPos.x += snapX->bestDelta;
            result.snappedX = true;

            SnapLine line;
            line.orientation = SnapOrientation::Vertical;
            line.position = snapX->guidePos;
            line.start = snapX->guideStart;
            line.end = snapX->guideEnd;
            result.activeGuides.push_back(line);
        }

        // Vertical Y axis snapping (horizontal guide line)
        // 垂直 Y 軸吸附運算（產生水平導引線）
        if (const auto snapY = CalculateAxisSnap(targetBounds, siblingBounds, options.snapThreshold, false)) {
            result.snappedPos.y += snapY->bestDelta;
            result.snappedY = true;

            SnapLine line;
            line.orientation = SnapOrientation::Horizontal;
            line.position = snapY->guidePos;
            line.start = snapY->guideStart;
            line.end = snapY->guideEnd;
            result.activeGuides.push_back(line);
        }
    }

    // Grid snapping fallback when guide snapping did not engage
    // 網格吸附（若未觸發導引線）
    if (!result.snappedX && options.snapToGrid) {
        const float gridX = SnapToGrid(result.snappedPos.x, options.gridSize, options.snapThreshold);
        if (gridX != result.snappedPos.x) {
            result.snappedPos.x = gridX;
            result.snappedX = true;
        }
    }

    if (!result.snappedY && options.snapToGrid) {
        const float gridY = SnapToGrid(result.snappedPos.y, options.gridSize, options.snapThreshold);
        if (gridY != result.snappedPos.y) {
            result.snappedPos.y = gridY;
            result.snappedY = true;
        }
    }

    return result;
}

} // namespace surface
} // namespace designer
} // namespace cppui
