// filepath: src/designer/commands/WidgetCommands.cpp
/**
 * @file WidgetCommands.cpp
 * @brief Implementation of AddWidgetCommand, RemoveWidgetCommand, and MoveWidgetCommand
 *        for reversible AST topology manipulation.
 *        WidgetCommands 拓撲增刪移命令實作。
 */

#include "ui/designer/commands/WidgetCommands.hpp"
#include "ui/designer/ast/CardinalityValidator.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/ast/IdentifierValidator.hpp"
#include <cstddef>
#include <limits>
#include <utility>

namespace cppui {
namespace designer {

// ============================================================================
// AddWidgetCommand
// ============================================================================

AddWidgetCommand::AddWidgetCommand(std::string parentUuid, std::unique_ptr<WidgetNode> node, const std::size_t index)
    : m_parentUuid(std::move(parentUuid))
    , m_node(std::move(node))
    , m_targetIndex(index) {
    if (m_node) {
        m_childUuid = m_node->GetUuid();
    }
}

AddWidgetCommand::~AddWidgetCommand() = default;

auto AddWidgetCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return Redo(doc);
}

auto AddWidgetCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    if (!m_node) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "AddWidgetCommand: node is null or already in tree";
        return compat::unexpected(std::move(err));
    }

    WidgetNode* const parent = doc.FindByUuid(m_parentUuid);
    if (!parent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "AddWidgetCommand: parent node not found: " + m_parentUuid;
        return compat::unexpected(std::move(err));
    }

    return CardinalityValidator::CanAddChild(*parent, m_node->GetType())
        .and_then([this, parent]() -> compat::expected<void, DesignerError> {
            m_childUuid = m_node->GetUuid();
            if (m_targetIndex == std::numeric_limits<std::size_t>::max() || m_targetIndex >= parent->GetChildCount()) {
                m_actualIndex = parent->GetChildCount();
                return parent->AddChild(std::move(m_node));
            }
            m_actualIndex = m_targetIndex;
            return parent->InsertChild(m_actualIndex, std::move(m_node));
        })
        .transform([this, &doc]() -> void {
            doc.NodeAddedSignal().Notify({ m_parentUuid, m_childUuid, m_actualIndex });
        });
}

auto AddWidgetCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const parent = doc.FindByUuid(m_parentUuid);
    if (!parent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "AddWidgetCommand::Undo: parent node not found: " + m_parentUuid;
        return compat::unexpected(std::move(err));
    }

    return parent->RemoveChildByUuid(m_childUuid)
        .transform([this, &doc](std::unique_ptr<WidgetNode> removed) -> void {
            m_node = std::move(removed);
            doc.NodeRemovedSignal().Notify({ m_parentUuid, m_childUuid });
        });
}

auto AddWidgetCommand::GetDescription() const -> std::string {
    return "新增控制項";
}

// ============================================================================
// RemoveWidgetCommand
// ============================================================================

RemoveWidgetCommand::RemoveWidgetCommand(std::string parentUuid, std::string childUuid)
    : m_parentUuid(std::move(parentUuid))
    , m_childUuid(std::move(childUuid)) {}

RemoveWidgetCommand::~RemoveWidgetCommand() = default;

auto RemoveWidgetCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return Redo(doc);
}

auto RemoveWidgetCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const parent = doc.FindByUuid(m_parentUuid);
    if (!parent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RemoveWidgetCommand: parent not found: " + m_parentUuid;
        return compat::unexpected(std::move(err));
    }

    const WidgetNode* const child = parent->FindByUuid(m_childUuid);
    if (!child) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RemoveWidgetCommand: child not found: " + m_childUuid;
        return compat::unexpected(std::move(err));
    }

    const auto idxOpt = parent->IndexOfChild(child);
    if (!idxOpt.has_value()) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RemoveWidgetCommand: child is not a direct child of parent";
        return compat::unexpected(std::move(err));
    }
    m_index = idxOpt.value();

    return parent->RemoveChild(m_index)
        .transform([this, &doc](std::unique_ptr<WidgetNode> removed) -> void {
            m_removedSubtree = std::move(removed);
            doc.NodeRemovedSignal().Notify({ m_parentUuid, m_childUuid });
        });
}

auto RemoveWidgetCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    if (!m_removedSubtree) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "RemoveWidgetCommand::Undo: removed subtree is null";
        return compat::unexpected(std::move(err));
    }

    WidgetNode* const parent = doc.FindByUuid(m_parentUuid);
    if (!parent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RemoveWidgetCommand::Undo: parent not found: " + m_parentUuid;
        return compat::unexpected(std::move(err));
    }

    const std::size_t insertIdx = (m_index > parent->GetChildCount()) ? parent->GetChildCount() : m_index;

    return parent->InsertChild(insertIdx, std::move(m_removedSubtree))
        .transform([this, &doc, insertIdx]() -> void {
            doc.NodeAddedSignal().Notify({ m_parentUuid, m_childUuid, insertIdx });
        });
}

auto RemoveWidgetCommand::GetDescription() const -> std::string {
    return "移除控制項";
}

// ============================================================================
// MoveWidgetCommand
// ============================================================================

MoveWidgetCommand::MoveWidgetCommand(std::string nodeUuid, std::string newParentUuid, const std::size_t newIndex)
    : m_nodeUuid(std::move(nodeUuid))
    , m_newParentUuid(std::move(newParentUuid))
    , m_newIndex(newIndex) {}

MoveWidgetCommand::~MoveWidgetCommand() = default;

auto MoveWidgetCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    const WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node || !node->GetParent()) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "MoveWidgetCommand: node or its parent not found";
        return compat::unexpected(std::move(err));
    }
    m_oldParentUuid = node->GetParent()->GetUuid();
    const auto oldIdxOpt = node->GetParent()->IndexOfChild(node);
    if (!oldIdxOpt.has_value()) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "MoveWidgetCommand: child not found in its parent";
        return compat::unexpected(std::move(err));
    }
    m_oldIndex = oldIdxOpt.value();
    return Redo(doc);
}

auto MoveWidgetCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const oldParent = doc.FindByUuid(m_oldParentUuid);
    WidgetNode* const newParent = doc.FindByUuid(m_newParentUuid);
    if (!oldParent || !newParent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "MoveWidgetCommand: old or new parent not found";
        return compat::unexpected(std::move(err));
    }

    const WidgetNode* const node = oldParent->FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "MoveWidgetCommand: node to move not found";
        return compat::unexpected(std::move(err));
    }

    return CardinalityValidator::CheckCycle(*newParent, *node)
        .and_then([newParent, node]() -> compat::expected<void, DesignerError> {
            return CardinalityValidator::CanAddChild(*newParent, node->GetType());
        })
        .and_then([this, oldParent]() -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError> {
            return oldParent->RemoveChildByUuid(m_nodeUuid);
        })
        .and_then([this, &doc, newParent](std::unique_ptr<WidgetNode> removedNode) -> compat::expected<void, DesignerError> {
            const std::size_t targetIdx = (m_newIndex > newParent->GetChildCount())
                ? newParent->GetChildCount()
                : m_newIndex;
            return newParent->InsertChild(targetIdx, std::move(removedNode))
                .transform([this, &doc, targetIdx]() -> void {
                    doc.NodeMovedSignal().Notify({ m_nodeUuid, m_oldParentUuid, m_newParentUuid, targetIdx });
                });
        });
}

auto MoveWidgetCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const newParent = doc.FindByUuid(m_newParentUuid);
    WidgetNode* const oldParent = doc.FindByUuid(m_oldParentUuid);
    if (!newParent || !oldParent) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "MoveWidgetCommand::Undo: parents not found";
        return compat::unexpected(std::move(err));
    }

    return newParent->RemoveChildByUuid(m_nodeUuid)
        .and_then([this, &doc, oldParent](std::unique_ptr<WidgetNode> removedNode) -> compat::expected<void, DesignerError> {
            const std::size_t targetIdx = (m_oldIndex > oldParent->GetChildCount())
                ? oldParent->GetChildCount()
                : m_oldIndex;
            return oldParent->InsertChild(targetIdx, std::move(removedNode))
                .transform([this, &doc, targetIdx]() -> void {
                    doc.NodeMovedSignal().Notify({ m_nodeUuid, m_newParentUuid, m_oldParentUuid, targetIdx });
                });
        });
}

auto MoveWidgetCommand::GetDescription() const -> std::string {
    return "移動控制項";
}

// ============================================================================
// RenameWidgetCommand
// ============================================================================

RenameWidgetCommand::RenameWidgetCommand(
    std::string nodeUuid,
    std::string newDisplayName,
    std::string newMemberName
)
    : m_nodeUuid(std::move(nodeUuid))
    , m_newDisplayName(std::move(newDisplayName))
    , m_newMemberName(std::move(newMemberName)) {}

RenameWidgetCommand::~RenameWidgetCommand() = default;

auto RenameWidgetCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RenameWidgetCommand: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    if (!m_newMemberName.empty() && m_newMemberName != node->GetName()) {
        const auto validRes = IdentifierValidator::ValidateIdentifier(m_newMemberName);
        if (!validRes.has_value()) {
            return compat::unexpected(validRes.error());
        }
        if (!IdentifierValidator::IsUniqueInDocument(doc, m_newMemberName, node->GetUuid())) {
            DesignerError err;
            err.code = DesignerErrorCode::DuplicateIdentifier;
            err.message = "Identifier '" + m_newMemberName + "' is already used by another widget";
            return compat::unexpected(std::move(err));
        }
    }

    const auto existingDisp = node->GetProperty("DisplayName");
    m_oldDisplayNameProp = existingDisp.has_value() ? *existingDisp : PropertyValue{};
    m_oldMemberName = node->GetName();

    return Redo(doc);
}

auto RenameWidgetCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RenameWidgetCommand::Redo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    const std::string targetMember = m_newMemberName.empty() ? m_oldMemberName : m_newMemberName;
    if (!targetMember.empty() && targetMember != node->GetName()) {
        node->SetName(targetMember);
    }

    if (m_newDisplayName.empty() || m_newDisplayName == node->GetName()) {
        node->RemoveProperty("DisplayName");
    } else {
        node->SetProperty("DisplayName", PropertyValue(m_newDisplayName));
    }

    doc.PropertyChangedSignal().Notify({
        m_nodeUuid,
        "Name",
        PropertyValue(m_oldMemberName),
        PropertyValue(m_newDisplayName.empty() ? node->GetName() : m_newDisplayName)
    });
    return {};
}

auto RenameWidgetCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "RenameWidgetCommand::Undo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    const std::string currentName = node->GetName();
    if (!m_oldMemberName.empty() && m_oldMemberName != currentName) {
        node->SetName(m_oldMemberName);
    }

    if (m_oldDisplayNameProp.IsEmpty()) {
        node->RemoveProperty("DisplayName");
    } else {
        node->SetProperty("DisplayName", m_oldDisplayNameProp);
    }

    doc.PropertyChangedSignal().Notify({
        m_nodeUuid,
        "Name",
        PropertyValue(currentName),
        PropertyValue(m_oldMemberName)
    });
    return {};
}

auto RenameWidgetCommand::GetDescription() const -> std::string {
    return "重新命名控制項";
}

} // namespace designer
} // namespace cppui
