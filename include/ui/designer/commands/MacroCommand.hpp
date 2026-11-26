// filepath: include/ui/designer/commands/MacroCommand.hpp
/**
 * @file MacroCommand.hpp
 * @brief Composite macro command encapsulating multiple atomic operations as one transaction.
 *        複合巨集命令 (MacroCommand) 批次操作交易封裝。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "ui/designer/commands/IUndoableCommand.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Composite macro command bundling multiple atomic commands into a single
/// transactional unit with all-or-nothing rollback, undo, and redo semantics.
/// 複合巨集命令 (MacroCommand)。
/// 將多個不可分割的原子操作打包為單一交易 (Transaction)，支援一鍵還原或重做。
/// </summary>
class CPPUI_API MacroCommand : public IUndoableCommand {
public:
    /// <summary>
    /// Constructs a macro command with an optional description.
    /// 建構複合巨集命令。
    /// </summary>
    /// <param name="description">Optional display description. / 可選之顯示描述。</param>
    explicit MacroCommand(std::string description = "");

    /// <summary>
    /// Destructor defined in .cpp.
    /// 解構子。
    /// </summary>
    ~MacroCommand() override;

    /// <summary>
    /// Appends a child command to the transaction batch.
    /// 新增子命令至批次交易清單中。
    /// </summary>
    /// <param name="command">Child command unique_ptr. / 子命令唯一指標。</param>
    auto AddCommand(std::unique_ptr<IUndoableCommand> command) -> void;

    /// <summary>
    /// Gets the number of child commands in this batch.
    /// 取得子命令數量。
    /// </summary>
    /// <returns>Child command count. / 子命令數量。</returns>
    COMPAT_NODISCARD auto GetCommandCount() const noexcept -> std::size_t {
        return m_commands.size();
    }

    COMPAT_NODISCARD auto Execute(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;
    COMPAT_NODISCARD auto Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> override;

    COMPAT_NODISCARD auto GetDescription() const -> std::string override;

private:
    std::string m_description;
    std::vector<std::unique_ptr<IUndoableCommand>> m_commands;
};

} // namespace designer
} // namespace cppui
