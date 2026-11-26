// filepath: include/ui/designer/commands/PropertyCommands.hpp
/**
 * @file PropertyCommands.hpp
 * @brief Undoable commands for modifying node properties and attached properties,
 *        including timestamp-based coalescing support.
 *        屬性設定與附加屬性可撤銷命令 (含時間戳記與連續操作 Coalescing 合併)。
 */

#pragma once

#include <chrono>
#include <string>
#include "ui/designer/commands/IUndoableCommand.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Undoable command to set a control's own property, supporting automatic coalescing
/// of rapid consecutive updates to the same node property.
/// 設定控制項自身屬性命令 (SetPropertyCommand)。
/// 內建連續操作合併機制 (Coalescing)，短時間內連續微調同一屬性自動合併為單一 Undo 步驟。
/// </summary>
class CPPUI_API SetPropertyCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a SetPropertyCommand.
    /// 建構設定屬性命令。
    /// </summary>
    /// <param name="nodeUuid">Target widget node UUID. / 目標控制項 UUID。</param>
    /// <param name="propertyName">Target property name. / 屬性名稱。</param>
    /// <param name="newValue">New property value. / 新屬性值。</param>
    SetPropertyCommand(std::string nodeUuid, std::string propertyName, PropertyValue newValue);

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~SetPropertyCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;

    COMPAT_NODISCARD auto CanMergeWith(const IUndoableCommand& other) const -> bool override;
    auto MergeWith(const IUndoableCommand& other) -> void override;

    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

    COMPAT_NODISCARD auto GetNodeUuid() const noexcept -> const std::string& { return m_nodeUuid; }
    COMPAT_NODISCARD auto GetPropertyName() const noexcept -> const std::string& { return m_propertyName; }
    COMPAT_NODISCARD auto GetNewValue() const noexcept -> const PropertyValue& { return m_newValue; }

private:
    std::string m_nodeUuid;
    std::string m_propertyName;
    PropertyValue m_newValue;
    PropertyValue m_oldValue;
    std::chrono::steady_clock::time_point m_timestamp;
};

/// <summary>
/// Undoable command to set a control's attached property (e.g., Grid.Row, Canvas.Left).
/// 設定控制項附加屬性命令 (SetAttachedPropertyCommand)。
/// </summary>
class CPPUI_API SetAttachedPropertyCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a SetAttachedPropertyCommand.
    /// 建構設定附加屬性命令。
    /// </summary>
    /// <param name="nodeUuid">Target widget node UUID. / 目標控制項 UUID。</param>
    /// <param name="propertyName">Attached property name. / 附加屬性名稱。</param>
    /// <param name="newValue">New attached property value. / 新附加屬性值。</param>
    SetAttachedPropertyCommand(std::string nodeUuid, std::string propertyName, PropertyValue newValue);

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~SetAttachedPropertyCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;

    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_nodeUuid;
    std::string m_propertyName;
    PropertyValue m_newValue;
    PropertyValue m_oldValue;
};

} // namespace designer
} // namespace cppui
