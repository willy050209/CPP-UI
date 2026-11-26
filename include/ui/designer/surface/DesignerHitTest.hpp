// filepath: include/ui/designer/surface/DesignerHitTest.hpp
/**
 * @file DesignerHitTest.hpp
 * @brief Design-time AST node and eight-way resize handle geometric hit-tester.
 *        設計期節點與八向選取控制點命中測試器。
 */

#pragma once

#include <map>
#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/designer/ast/WidgetNode.hpp"
#include "ui/designer/surface/SurfaceTypes.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Design-time geometric hit-tester for handles, hierarchical AST nodes, and bounds estimation.
/// 設計期命中測試器 (DesignerHitTest)，提供純幾何計算：Handle 控制點命中、多層階層節點命中與邊界估算。
/// </summary>
class CPPUI_API DesignerHitTest {
public:
    /// <summary>
    /// Tests whether a point hits any of the eight resize handles around the given bounds.
    /// 檢驗目標點是否命中給定元件邊界上的任一 8 向 Handle。
    /// </summary>
    /// <param name="bounds">Widget bounding rectangle in canvas coordinates. / 元件邊界矩形 (畫布座標)。</param>
    /// <param name="point">Point to test in canvas coordinates. / 待檢測點 (畫布座標)。</param>
    /// <param name="handleSize">Handle square size. / Handle 方塊大小。</param>
    /// <param name="hitTolerance">Extra hit tolerance radius. / 命中容差半徑。</param>
    /// <returns>Hit HandleType, or HandleType::None if missed. / 命中的 HandleType，若未命中任何 Handle 回傳 HandleType::None。</returns>
    COMPAT_NODISCARD static auto HitTestHandle(
        const core::Rect& bounds,
        core::Point point,
        float handleSize = 6.0f,
        float hitTolerance = 3.0f
    ) noexcept -> HandleType;

    /// <summary>
    /// Traverses the AST widget tree top-down (reverse z-order) to find the deepest hit node.
    /// 由上而下遞迴檢驗命中哪一個 AST WidgetNode。
    /// </summary>
    /// <param name="root">Root container node to start traversal. / 起始走訪之根容器節點。</param>
    /// <param name="boundsMap">Mapping from node UUID to canvas Rect bounds. / 節點 UUID 至畫布 Rect 邊界之映射表。</param>
    /// <param name="point">Point to test in canvas coordinates. / 待檢測點 (畫布座標)。</param>
    /// <returns>Deepest hit WidgetNode pointer, or nullptr if missed. / 命中最深層之節點指標，若未命中回傳 nullptr。</returns>
    COMPAT_NODISCARD static auto HitTestNode(
        WidgetNode* root,
        const std::map<std::string, core::Rect>& boundsMap,
        core::Point point
    ) -> WidgetNode*;

    /// <summary>
    /// Const overload: traverses the AST widget tree to find the deepest hit node.
    /// 常數重載版本：由上而下遞迴檢驗命中哪一個 AST WidgetNode。
    /// </summary>
    /// <param name="root">Const root container node to start traversal. / 起始走訪之唯讀根容器節點。</param>
    /// <param name="boundsMap">Mapping from node UUID to canvas Rect bounds. / 節點 UUID 至畫布 Rect 邊界之映射表。</param>
    /// <param name="point">Point to test in canvas coordinates. / 待檢測點 (畫布座標)。</param>
    /// <returns>Deepest hit const WidgetNode pointer, or nullptr if missed. / 命中最深層之唯讀節點指標，若未命中回傳 nullptr。</returns>
    COMPAT_NODISCARD static auto HitTestNode(
        const WidgetNode* root,
        const std::map<std::string, core::Rect>& boundsMap,
        core::Point point
    ) -> const WidgetNode*;

    /// <summary>
    /// Estimates basic canvas bounds from a node's Width/Height and attached Canvas.Left/Top properties.
    /// 依據節點自身屬性 (Width, Height) 與附加屬性 (Canvas.Left, Canvas.Top) 估算基本畫布邊界。
    /// </summary>
    /// <param name="node">Target AST node. / 目標節點。</param>
    /// <returns>Estimated bounding Rect. / 估算的 Rect 邊界。</returns>
    COMPAT_NODISCARD static auto EstimateNodeBounds(const WidgetNode& node) -> core::Rect;
};

} // namespace surface
} // namespace designer
} // namespace cppui
