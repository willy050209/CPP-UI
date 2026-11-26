// filepath: include/ui/designer/commands/IUndoableCommand.hpp
/**
 * @file IUndoableCommand.hpp
 * @brief Abstract undoable/redoable command interface for reversible AST modifications.
 *        撤銷/重做可逆命令介面 (IUndoableCommand)。
 */

#pragma once

#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {

class FormDocumentNode;

/// <summary>
/// Abstract undoable/redoable command interface implementing the Command Pattern.
/// Guarantees lossless undo and redo across all AST mutations.
/// 可撤銷/重做抽象命令介面 (IUndoableCommand)。
/// 實作命令模式 (Command Pattern)，保證所有對 AST 的修改皆可無損撤銷與還原。
/// </summary>
class CPPUI_API IUndoableCommand {
public:
    virtual ~IUndoableCommand() = default;

    /// <summary>
    /// Executes the command for the first time.
    /// 首次執行命令。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD virtual auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> = 0;

    /// <summary>
    /// Undoes the command, restoring the AST to its pre-execution state.
    /// 撤銷命令，將 AST 還原至操作前狀態。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD virtual auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> = 0;

    /// <summary>
    /// Re-applies the command after being undone.
    /// 重做命令，將 AST 套用修改。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD virtual auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> = 0;

    /// <summary>
    /// Determines whether this command can coalesce with a subsequent command.
    /// 判斷是否可與下一個連續命令進行合併 (Coalescing)。
    /// </summary>
    /// <param name="other">Subsequent command candidate. / 後續候選命令。</param>
    /// <returns>True if mergeable. / 若可合併則回傳 true。</returns>
    COMPAT_NODISCARD virtual auto CanMergeWith([[maybe_unused]] const IUndoableCommand& other) const -> bool {
        return false;
    }

    /// <summary>
    /// Merges the payload of a subsequent command into this command.
    /// 合併後續命令內容。
    /// </summary>
    /// <param name="other">Subsequent command to absorb. / 欲合併之後續命令。</param>
    virtual auto MergeWith([[maybe_unused]] const IUndoableCommand& other) -> void {}

    /// <summary>
    /// Gets a human-readable description of the command for UI history display.
    /// 取得命令可讀描述 (供 UI 顯示「復原: 修改按鈕大小」等)。
    /// </summary>
    /// <returns>Localized description string. / 可讀描述字串。</returns>
    COMPAT_NODISCARD virtual auto GetDescription() const -> std::string = 0;
};

} // namespace designer
} // namespace cppui
