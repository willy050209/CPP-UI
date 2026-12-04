// filepath: include/ui/designer/commands/WidgetCommands.hpp
/**
 * @file WidgetCommands.hpp
 * @brief Undoable AST topology commands for adding, removing, and reparenting widget nodes.
 *        控制項樹狀拓撲增刪移可撤銷命令 (Add/Remove/Move)。
 */

#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <string>
#include "ui/designer/ast/WidgetNode.hpp"
#include "ui/designer/commands/IUndoableCommand.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Undoable command for adding a child widget node into a parent container.
/// 新增控制項命令 (AddWidgetCommand)。
/// </summary>
class CPPUI_API AddWidgetCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs an AddWidgetCommand.
    /// 建構新增控制項命令。
    /// </summary>
    /// <param name="parentUuid">Target parent container UUID. / 目標父容器 UUID。</param>
    /// <param name="node">Widget node to insert. / 欲新增之控制項節點。</param>
    /// <param name="index">Target insertion index (max appends to end). / 插入索引 (預設附於尾端)。</param>
    AddWidgetCommand(
        std::string parentUuid,
        std::unique_ptr<WidgetNode> node,
        std::size_t index = std::numeric_limits<std::size_t>::max()
    );

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~AddWidgetCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_parentUuid;
    std::unique_ptr<WidgetNode> m_node;
    std::size_t m_targetIndex;
    std::size_t m_actualIndex = 0;
    std::string m_childUuid;
};

/// <summary>
/// Undoable command for removing a child widget node while retaining its entire
/// subtree for lossless restoration upon Undo.
/// 移除控制項命令 (RemoveWidgetCommand)。
/// 完整保留被刪除節點及其深層子樹，確保 Undo 時無失真復原。
/// </summary>
class CPPUI_API RemoveWidgetCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a RemoveWidgetCommand.
    /// 建構移除控制項命令。
    /// </summary>
    /// <param name="parentUuid">Parent container UUID. / 父容器 UUID。</param>
    /// <param name="childUuid">Target child UUID to remove. / 欲移除之子節點 UUID。</param>
    RemoveWidgetCommand(std::string parentUuid, std::string childUuid);

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~RemoveWidgetCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_parentUuid;
    std::string m_childUuid;
    std::size_t m_index = 0;
    std::unique_ptr<WidgetNode> m_removedSubtree;
};

/// <summary>
/// Undoable command for moving/reparenting a widget node within the AST hierarchy.
/// 節點階層移動/重新掛載命令 (MoveWidgetCommand)。
/// </summary>
class CPPUI_API MoveWidgetCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a MoveWidgetCommand.
    /// 建構移動控制項命令。
    /// </summary>
    /// <param name="nodeUuid">Target node UUID to move. / 欲移動之節點 UUID。</param>
    /// <param name="newParentUuid">Destination parent UUID. / 目標新父容器 UUID。</param>
    /// <param name="newIndex">Target insertion index in new parent. / 新父容器內之插入索引。</param>
    MoveWidgetCommand(std::string nodeUuid, std::string newParentUuid, std::size_t newIndex);

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~MoveWidgetCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_nodeUuid;
    std::string m_oldParentUuid;
    std::string m_newParentUuid;
    std::size_t m_oldIndex = 0;
    std::size_t m_newIndex = 0;
};

/// <summary>
/// Undoable command for renaming a widget node's custom display label and/or C++ identifier.
/// 重新命名控制項顯示名稱與/或 C++ 識別碼之可撤銷命令 (RenameWidgetCommand)。
/// </summary>
class CPPUI_API RenameWidgetCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a RenameWidgetCommand.
    /// 建構重新命名控制項命令。
    /// </summary>
    /// <param name="nodeUuid">Target widget node UUID. / 目標節點 UUID。</param>
    /// <param name="newDisplayName">New display label (empty clears DisplayName override). / 新顯示名稱（空字串表示清除覆寫）。</param>
    /// <param name="newMemberName">New C++ identifier name (empty preserves existing name). / 新 C++ 識別碼名稱（空字串表示維持原識別碼）。</param>
    RenameWidgetCommand(
        std::string nodeUuid,
        std::string newDisplayName,
        std::string newMemberName = ""
    );

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~RenameWidgetCommand() override;

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_nodeUuid;
    std::string m_newDisplayName;
    std::string m_newMemberName;
    PropertyValue m_oldDisplayNameProp;
    std::string m_oldMemberName;
};

} // namespace designer
} // namespace cppui
