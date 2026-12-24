// filepath: src/designer/surface/DesignerHitTest.cpp
/**
 * @file DesignerHitTest.cpp
 * @brief Implementation of geometric handle hit-testing and tail-recursive AST node hit-testing.
 *        設計期節點與八向選取控制點命中測試器實作。
 */

#include "ui/designer/surface/DesignerHitTest.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace cppui {
namespace designer {
namespace surface {

namespace {

template <typename NodePtr>
struct HitWorkItem final {
    NodePtr node;
    bool childrenVisited = false;
};

// Tail-recursive worklist DFS matching reverse z-order (last child first, then parent)
// 尾遞迴工作清單深度優先搜尋（依照由後往前之 Z 軸順序，先子後父）
template <typename NodePtr>
auto HitTestNodeTailRec(
    std::vector<HitWorkItem<NodePtr>>& worklist,
    const std::map<std::string, core::Rect>& boundsMap,
    const core::Point point
) -> NodePtr {
    if (worklist.empty()) {
        return nullptr;
    }

    const HitWorkItem<NodePtr> current = worklist.back();
    worklist.pop_back();

    if (!current.node) {
        return HitTestNodeTailRec(worklist, boundsMap, point);
    }

    if (current.childrenVisited) {
        // All children missed; test self bounds
        // 所有子節點皆未命中；檢驗自身邊界
        const auto it = boundsMap.find(current.node->GetUuid());
        const core::Rect selfBounds = (it != boundsMap.end())
            ? it->second
            : DesignerHitTest::EstimateNodeBounds(*current.node);

        if (selfBounds.Contains(point)) {
            return current.node;
        }
        return HitTestNodeTailRec(worklist, boundsMap, point);
    }

    // Push parent as ready after children, then push children forward so last child is popped first
    // 先壓入已訪問標記之父節點，再依序壓入子節點使最上層（最後）子節點優先彈出
    worklist.push_back({ current.node, true });
    const std::size_t childCount = current.node->GetChildCount();
    for (std::size_t i = 0; i < childCount; ++i) {
        worklist.push_back({ current.node->GetChild(i), false });
    }

    return HitTestNodeTailRec(worklist, boundsMap, point);
}

template <typename NodePtr>
auto RunHitTestNode(
    NodePtr root,
    const std::map<std::string, core::Rect>& boundsMap,
    const core::Point point
) -> NodePtr {
    if (!root) {
        return nullptr;
    }
    std::vector<HitWorkItem<NodePtr>> worklist;
    worklist.push_back({ root, false });
    return HitTestNodeTailRec(worklist, boundsMap, point);
}

} // anonymous namespace

auto DesignerHitTest::HitTestHandle(
    const core::Rect& bounds,
    const core::Point point,
    const float handleSize,
    const float hitTolerance
) noexcept -> HandleType {
    if (bounds.IsEmpty()) {
        return HandleType::None;
    }

    constexpr std::array<HandleType, 8> allHandles = {
        HandleType::TopLeft,
        HandleType::TopCenter,
        HandleType::TopRight,
        HandleType::MiddleLeft,
        HandleType::MiddleRight,
        HandleType::BottomLeft,
        HandleType::BottomCenter,
        HandleType::BottomRight
    };

    const auto it = compat::ranges::find_if(allHandles, [&](const HandleType h) noexcept -> bool {
        const core::Rect r = GetHandleRect(bounds, h, handleSize);
        const core::Rect expanded(
            r.x - hitTolerance,
            r.y - hitTolerance,
            r.width + 2.0f * hitTolerance,
            r.height + 2.0f * hitTolerance
        );
        return expanded.Contains(point);
    });

    return (it != allHandles.end()) ? *it : HandleType::None;
}

auto DesignerHitTest::HitTestNode(
    WidgetNode* const root,
    const std::map<std::string, core::Rect>& boundsMap,
    const core::Point point
) -> WidgetNode* {
    return RunHitTestNode(root, boundsMap, point);
}

auto DesignerHitTest::HitTestNode(
    const WidgetNode* const root,
    const std::map<std::string, core::Rect>& boundsMap,
    const core::Point point
) -> const WidgetNode* {
    return RunHitTestNode(root, boundsMap, point);
}

auto DesignerHitTest::EstimateNodeBounds(const WidgetNode& node) -> core::Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 100.0f;
    float h = 30.0f;

    if (const auto wProp = node.GetProperty("Width"); wProp && wProp->Is<double>()) {
        w = static_cast<float>(wProp->Get<double>().value());
    }

    if (const auto hProp = node.GetProperty("Height"); hProp && hProp->Is<double>()) {
        h = static_cast<float>(hProp->Get<double>().value());
    }

    if (const auto leftAtt = node.GetAttachedProperty("Canvas.Left"); leftAtt && leftAtt->Is<double>()) {
        x = static_cast<float>(leftAtt->Get<double>().value());
    }

    if (const auto topAtt = node.GetAttachedProperty("Canvas.Top"); topAtt && topAtt->Is<double>()) {
        y = static_cast<float>(topAtt->Get<double>().value());
    }

    return core::Rect(x, y, w, h);
}

} // namespace surface
} // namespace designer
} // namespace cppui
