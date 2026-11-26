// filepath: src/designer/ast/CardinalityValidator.cpp
/**
 * @file CardinalityValidator.cpp
 * @brief Implementation of CardinalityValidator container constraints and cycle detection.
 *        CardinalityValidator 容器約束與循環引用驗證實作。
 */

#include "ui/designer/ast/CardinalityValidator.hpp"
#include "ui/designer/ast/WidgetNode.hpp"
#include <utility>

namespace cppui {
namespace designer {

namespace {

// Tail-recursive helper walking up the parent chain to detect hierarchy cycles
// 尾遞迴輔助函式：沿父節點鏈向上追溯以偵測階層循環引用
static auto checkCycleRecursive(
    const WidgetNode* curr,
    const WidgetNode& nodeToMove
) -> compat::expected<void, DesignerError> {
    if (curr == nullptr) {
        return {};
    }
    if (curr == &nodeToMove) {
        DesignerError err;
        err.code = DesignerErrorCode::CyclicHierarchy;
        err.message = "Cyclic hierarchy detected: target parent is a descendant of the node being moved";
        return compat::unexpected(std::move(err));
    }
    // Tail position recursive call / 位於尾位置的遞迴呼叫
    return checkCycleRecursive(curr->GetParent(), nodeToMove);
}

} // anonymous namespace

auto CardinalityValidator::CanAddChild(
    const WidgetNode& parent,
    const NodeType childType
) -> compat::expected<void, DesignerError> {
    const ContainerCategory category = parent.GetCategory();

    // 1. Leaf controls cannot host any child elements / 葉節點禁止包含任何子節點
    if (category == ContainerCategory::Leaf) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidChildType;
        err.message = "Leaf controls cannot host any child elements";
        return compat::unexpected(std::move(err));
    }

    // 2. Single-child containers hold at most 1 child / 單一子節點容器最多容納 1 個子節點
    if (category == ContainerCategory::SingleChild) {
        if (parent.GetChildCount() >= 1) {
            DesignerError err;
            err.code = DesignerErrorCode::ContainerFull;
            err.message = "SingleChild container already contains a child element";
            return compat::unexpected(std::move(err));
        }
    }

    // 3. Hierarchical container constraints (e.g., ContextMenu and MenuItem only accept MenuItem or Separator)
    // 階層式容器之特殊約束 (例如 ContextMenu 與 MenuItem 僅允許包含 MenuItem 或 Separator)
    if (parent.GetType() == NodeType::ContextMenu || parent.GetType() == NodeType::MenuItem) {
        if (childType != NodeType::MenuItem && childType != NodeType::Separator) {
            DesignerError err;
            err.code = DesignerErrorCode::InvalidChildType;
            err.message = "ContextMenu and MenuItem only accept MenuItem or Separator as children";
            return compat::unexpected(std::move(err));
        }
    }

    return {};
}

auto CardinalityValidator::CheckCycle(
    const WidgetNode& targetParent,
    const WidgetNode& nodeToMove
) -> compat::expected<void, DesignerError> {
    // A node cannot become its own child / 自身不能成為自身的子節點
    if (&targetParent == &nodeToMove) {
        DesignerError err;
        err.code = DesignerErrorCode::CyclicHierarchy;
        err.message = "Cannot reparent node to itself";
        return compat::unexpected(std::move(err));
    }

    // Walk up the ancestor chain of targetParent via tail recursion / 透過尾遞迴向上追溯 targetParent 的祖先節點鏈
    return checkCycleRecursive(&targetParent, nodeToMove);
}

} // namespace designer
} // namespace cppui
