// filepath: src/designer/commands/MacroCommand.cpp
/**
 * @file MacroCommand.cpp
 * @brief Implementation of MacroCommand providing transactional batch execute, undo, and redo.
 *        MacroCommand 實作 (交易式保證原子批次執行與復原)。
 */

#include "ui/designer/commands/MacroCommand.hpp"
#include <cstddef>
#include <utility>

namespace cppui {
namespace designer {

namespace {

// Tail-recursive rollback helper undoing executed commands in reverse order
// 尾遞迴回滾輔助函式：依反序撤銷已執行之命令
static auto rollbackCommands(
    const std::vector<std::unique_ptr<IUndoableCommand>>& commands,
    FormDocumentNode& doc,
    const std::size_t remainingCount
) -> void {
    if (remainingCount == 0) {
        return;
    }
    [[maybe_unused]] const auto rollbackRes = commands[remainingCount - 1]->Undo(doc);
    rollbackCommands(commands, doc, remainingCount - 1);
}

// Tail-recursive forward execution helper for Execute and Redo
// 尾遞迴正向執行輔助函式，供 Execute 與 Redo 共用
static auto executeCommandsRecursive(
    const std::vector<std::unique_ptr<IUndoableCommand>>& commands,
    FormDocumentNode& doc,
    const std::size_t index,
    const bool isRedo
) -> compat::expected<void, DesignerError> {
    if (index >= commands.size()) {
        return {};
    }
    const auto res = isRedo ? commands[index]->Redo(doc) : commands[index]->Execute(doc);
    if (!res.has_value()) {
        // Transaction failed; roll back executed steps in reverse order / 交易失敗，倒序還原已執行的操作
        rollbackCommands(commands, doc, index);
        return res;
    }
    return executeCommandsRecursive(commands, doc, index + 1, isRedo);
}

// Tail-recursive reverse undo helper
// 尾遞迴反向撤銷輔助函式
static auto undoCommandsRecursive(
    const std::vector<std::unique_ptr<IUndoableCommand>>& commands,
    FormDocumentNode& doc,
    const std::size_t remainingCount
) -> compat::expected<void, DesignerError> {
    if (remainingCount == 0) {
        return {};
    }
    const auto res = commands[remainingCount - 1]->Undo(doc);
    if (!res.has_value()) {
        return res;
    }
    return undoCommandsRecursive(commands, doc, remainingCount - 1);
}

} // anonymous namespace

MacroCommand::MacroCommand(std::string description)
    : m_description(std::move(description)) {}

MacroCommand::~MacroCommand() = default;

auto MacroCommand::AddCommand(std::unique_ptr<IUndoableCommand> command) -> void {
    if (command) {
        m_commands.push_back(std::move(command));
    }
}

auto MacroCommand::Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return executeCommandsRecursive(m_commands, doc, 0, false);
}

auto MacroCommand::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return executeCommandsRecursive(m_commands, doc, 0, true);
}

auto MacroCommand::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    return undoCommandsRecursive(m_commands, doc, m_commands.size());
}

auto MacroCommand::GetDescription() const -> std::string {
    if (!m_description.empty()) {
        return m_description;
    }
    return "複合操作 (" + std::to_string(m_commands.size()) + " 項)";
}

} // namespace designer
} // namespace cppui
