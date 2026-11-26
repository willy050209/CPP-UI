// filepath: src/designer/commands/PropertyCommands.cpp
/**
 * @file PropertyCommands.cpp
 * @brief Implementation of SetPropertyCommand and SetAttachedPropertyCommand with
 *        reactive property change notification and coalescing support.
 *        PropertyCommands 實作 (含屬性變更通知與連續操作 Coalescing 合併)。
 */

#include "ui/designer/commands/PropertyCommands.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/metadata/AttachedProperties.hpp"
#include <utility>

namespace cppui {
namespace designer {

// ============================================================================
// SetPropertyCommand
// ============================================================================

SetPropertyCommand::SetPropertyCommand(std::string nodeUuid, std::string propertyName, PropertyValue newValue)
    : m_nodeUuid(std::move(nodeUuid))
    , m_propertyName(std::move(propertyName))
    , m_newValue(std::move(newValue))
    , m_timestamp(std::chrono::steady_clock::now()) {}

SetPropertyCommand::~SetPropertyCommand() = default;

auto SetPropertyCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "SetPropertyCommand: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    const auto existing = node->GetProperty(m_propertyName);
    m_oldValue = existing.has_value() ? *existing : PropertyValue{};

    node->SetProperty(m_propertyName, m_newValue);
    m_timestamp = std::chrono::steady_clock::now();
    doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_oldValue, m_newValue });
    return {};
}

auto SetPropertyCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "SetPropertyCommand::Redo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    node->SetProperty(m_propertyName, m_newValue);
    doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_oldValue, m_newValue });
    return {};
}

auto SetPropertyCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "SetPropertyCommand::Undo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    if (m_oldValue.IsEmpty()) {
        node->RemoveProperty(m_propertyName);
    } else {
        node->SetProperty(m_propertyName, m_oldValue);
    }

    doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_newValue, m_oldValue });
    return {};
}

auto SetPropertyCommand::CanMergeWith(const IUndoableCommand& other) const -> bool {
    const auto* const otherCmd = dynamic_cast<const SetPropertyCommand*>(&other);
    if (!otherCmd) {
        return false;
    }
    if (otherCmd->m_nodeUuid != m_nodeUuid || otherCmd->m_propertyName != m_propertyName) {
        return false;
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(otherCmd->m_timestamp - m_timestamp).count();
    return elapsed >= 0 && elapsed <= 300;
}

auto SetPropertyCommand::MergeWith(const IUndoableCommand& other) -> void {
    const auto& otherCmd = dynamic_cast<const SetPropertyCommand&>(other);
    m_newValue = otherCmd.m_newValue;
    m_timestamp = otherCmd.m_timestamp;
}

auto SetPropertyCommand::GetDescription() const -> std::string {
    return "修改屬性 " + m_propertyName;
}

// ============================================================================
// SetAttachedPropertyCommand
// ============================================================================

SetAttachedPropertyCommand::SetAttachedPropertyCommand(std::string nodeUuid, std::string propertyName, PropertyValue newValue)
    : m_nodeUuid(std::move(nodeUuid))
    , m_propertyName(std::move(propertyName))
    , m_newValue(std::move(newValue)) {}

SetAttachedPropertyCommand::~SetAttachedPropertyCommand() = default;

auto SetAttachedPropertyCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return AttachedProperties::Validate(m_propertyName, m_newValue)
        .and_then([this, &doc]() -> compat::expected<void, DesignerError> {
            WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
            if (!node) {
                DesignerError err;
                err.code = DesignerErrorCode::NodeNotFound;
                err.message = "SetAttachedPropertyCommand: node not found: " + m_nodeUuid;
                return compat::unexpected(std::move(err));
            }

            const auto existing = node->GetAttachedProperty(m_propertyName);
            m_oldValue = existing.has_value() ? *existing : PropertyValue{};

            node->SetAttachedProperty(m_propertyName, m_newValue);
            doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_oldValue, m_newValue });
            return {};
        });
}

auto SetAttachedPropertyCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "SetAttachedPropertyCommand::Redo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    node->SetAttachedProperty(m_propertyName, m_newValue);
    doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_oldValue, m_newValue });
    return {};
}

auto SetAttachedPropertyCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    WidgetNode* const node = doc.FindByUuid(m_nodeUuid);
    if (!node) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "SetAttachedPropertyCommand::Undo: node not found: " + m_nodeUuid;
        return compat::unexpected(std::move(err));
    }

    if (m_oldValue.IsEmpty()) {
        node->RemoveAttachedProperty(m_propertyName);
    } else {
        node->SetAttachedProperty(m_propertyName, m_oldValue);
    }

    doc.PropertyChangedSignal().Notify({ m_nodeUuid, m_propertyName, m_newValue, m_oldValue });
    return {};
}

auto SetAttachedPropertyCommand::GetDescription() const -> std::string {
    return "修改附加屬性 " + m_propertyName;
}

} // namespace designer
} // namespace cppui
