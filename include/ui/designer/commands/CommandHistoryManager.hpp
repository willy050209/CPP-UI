// filepath: include/ui/designer/commands/CommandHistoryManager.hpp
/**
 * @file CommandHistoryManager.hpp
 * @brief Undo/Redo command history stack manager with coalescing, save-point tracking, and dirty state.
 *        Undo/Redo 命令歷史管理員、存檔點 (SavePoint) 與 IsDirty 狀態機。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/commands/IUndoableCommand.hpp"

namespace cppui {
namespace designer {

class FormDocumentNode;

/// <summary>
/// Command history stack manager implementing an Undo/Redo state machine
/// with command coalescing, bounded history depth, and SavePoint dirty tracking.
/// 命令歷史堆疊管理員 (CommandHistoryManager)。
/// 管理 Undo/Redo 狀態機，支援命令連續合併 (Coalescing)、最大堆疊限制與 SavePoint 髒狀態追蹤。
/// </summary>
class CPPUI_API CommandHistoryManager {
public:
    /// <summary>
    /// Constructs a history manager with a bounded stack capacity.
    /// 建構具備最大容量上限之命令歷史管理員。
    /// </summary>
    /// <param name="maxHistorySize">Maximum number of stored commands (defaults to 200 if 0). / 最大歷史命令數 (若為 0 則預設 200)。</param>
    explicit CommandHistoryManager(std::size_t maxHistorySize = 200);

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~CommandHistoryManager();

    /// <summary>
    /// Executes a new command and pushes it onto the history stack (truncating any obsolete Redo branch).
    /// 執行新命令並推入歷史堆疊 (自動清除已作廢之 Redo 分支)。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <param name="command">Command unique_ptr to execute. / 欲執行之命令唯一指標。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc, std::unique_ptr<IUndoableCommand> command) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Undoes the most recent executed command.
    /// 撤銷上一步操作。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <returns>Void on success or UndoStackEmpty / command error. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Redoes the next previously undone command.
    /// 重做已撤銷之操作。
    /// </summary>
    /// <param name="doc">Target form document. / 目標表單文件。</param>
    /// <returns>Void on success or RedoStackEmpty / command error. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Checks whether Undo is currently available.
    /// 是否可執行 Undo。
    /// </summary>
    /// <returns>True if at least one command can be undone. / 若可撤銷則回傳 true。</returns>
    COMPAT_NODISCARD auto CanUndo() const noexcept -> bool;

    /// <summary>
    /// Checks whether Redo is currently available.
    /// 是否可執行 Redo。
    /// </summary>
    /// <returns>True if at least one command can be redone. / 若可重做則回傳 true。</returns>
    COMPAT_NODISCARD auto CanRedo() const noexcept -> bool;

    /// <summary>
    /// Gets the current Undo stack depth.
    /// 取得目前 Undo 堆疊長度。
    /// </summary>
    /// <returns>Number of undoable commands. / 可撤銷命令數。</returns>
    COMPAT_NODISCARD auto GetUndoCount() const noexcept -> std::size_t;

    /// <summary>
    /// Gets the current Redo stack depth.
    /// 取得目前 Redo 堆疊長度。
    /// </summary>
    /// <returns>Number of redoable commands. / 可重做命令數。</returns>
    COMPAT_NODISCARD auto GetRedoCount() const noexcept -> std::size_t;

    /// <summary>
    /// Marks the current command index as the clean Save Point.
    /// 設定目前命令指標為存檔點 (Save Point)。
    /// </summary>
    auto SetSavePoint() noexcept -> void;

    /// <summary>
    /// Checks whether the document has unsaved changes relative to the Save Point.
    /// 判斷自上次存檔以來文件是否已被修改 (IsDirty)。
    /// </summary>
    /// <returns>True if dirty. / 若已修改則回傳 true。</returns>
    COMPAT_NODISCARD auto IsDirty() const noexcept -> bool;

    /// <summary>
    /// Clears all command history and resets the save point.
    /// 清空所有歷史堆疊並重置存檔點。
    /// </summary>
    auto Clear() noexcept -> void;

    /// <summary>
    /// Gets the description of the next command to undo.
    /// 取得即將 Undo 的命令描述。
    /// </summary>
    /// <returns>Command description or empty string. / 命令描述或空字串。</returns>
    COMPAT_NODISCARD auto GetUndoDescription() const -> std::string;

    /// <summary>
    /// Gets the description of the next command to redo.
    /// 取得即將 Redo 的命令描述。
    /// </summary>
    /// <returns>Command description or empty string. / 命令描述或空字串。</returns>
    COMPAT_NODISCARD auto GetRedoDescription() const -> std::string;

private:
    std::size_t m_maxHistorySize;
    std::vector<std::unique_ptr<IUndoableCommand>> m_history;
    std::size_t m_currentIndex = 0;
    std::size_t m_savePointIndex = 0;
};

} // namespace designer
} // namespace cppui
