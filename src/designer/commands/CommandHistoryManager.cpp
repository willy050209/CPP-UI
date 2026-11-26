// filepath: src/designer/commands/CommandHistoryManager.cpp
/**
 * @file CommandHistoryManager.cpp
 * @brief Implementation of CommandHistoryManager state machine, coalescing, and save-point tracking.
 *        CommandHistoryManager 狀態機、連續合併與存檔點追蹤實作。
 */

#include "ui/designer/commands/CommandHistoryManager.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include <cstddef>
#include <limits>
#include <utility>

namespace cppui {
namespace designer {

namespace {

constexpr std::size_t kInvalidSavePoint = std::numeric_limits<std::size_t>::max();

} // anonymous namespace

CommandHistoryManager::CommandHistoryManager(const std::size_t maxHistorySize)
    : m_maxHistorySize(maxHistorySize > 0 ? maxHistorySize : 200) {}

CommandHistoryManager::~CommandHistoryManager() = default;

auto CommandHistoryManager::Execute(
    FormDocumentNode& doc,
    std::unique_ptr<IUndoableCommand> command
) -> compat::expected<void, DesignerError> {
    if (!command) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "Command pointer cannot be null";
        return compat::unexpected(std::move(err));
    }

    // 1. Check whether the incoming command can coalesce with the previous command
    // 檢查是否可與前一項命令進行 Coalescing 合併
    if (m_currentIndex > 0 && m_history[m_currentIndex - 1]->CanMergeWith(*command)) {
        return command->Execute(doc).transform([this, &command]() -> void {
            m_history[m_currentIndex - 1]->MergeWith(*command);
        });
    }

    // 2. Truncate obsolete Redo branch if current index is behind stack end
    // 若當前指標後方存在已撤銷的 Redo 分支，則將其截斷
    if (m_currentIndex < m_history.size()) {
        if (m_savePointIndex > m_currentIndex && m_savePointIndex != kInvalidSavePoint) {
            // Save point belonged to the pruned future branch; mark invalid
            // 存檔點位於被剪除的未來分支中，標記為失效
            m_savePointIndex = kInvalidSavePoint;
        }
        m_history.erase(
            m_history.begin() + static_cast<std::ptrdiff_t>(m_currentIndex),
            m_history.end()
        );
    }

    // 3. Execute the new command / 執行新命令
    return command->Execute(doc).transform([this, &command]() -> void {
        // 4. Push onto history stack / 推入歷史堆疊
        m_history.push_back(std::move(command));
        m_currentIndex++;

        // 5. Enforce maximum stack capacity / 確保未超出最大堆疊長度
        if (m_history.size() > m_maxHistorySize) {
            m_history.erase(m_history.begin());
            m_currentIndex--;
            if (m_savePointIndex != kInvalidSavePoint) {
                if (m_savePointIndex > 0) {
                    m_savePointIndex--;
                } else {
                    m_savePointIndex = kInvalidSavePoint;
                }
            }
        }
    });
}

auto CommandHistoryManager::Undo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    if (!CanUndo()) {
        DesignerError err;
        err.code = DesignerErrorCode::UndoStackEmpty;
        err.message = "Cannot undo: history stack is empty";
        return compat::unexpected(std::move(err));
    }

    return m_history[m_currentIndex - 1]->Undo(doc)
        .transform([this]() -> void {
            m_currentIndex--;
        });
}

auto CommandHistoryManager::Redo(FormDocumentNode& doc) -> compat::expected<void, DesignerError> {
    if (!CanRedo()) {
        DesignerError err;
        err.code = DesignerErrorCode::RedoStackEmpty;
        err.message = "Cannot redo: no forward commands in history";
        return compat::unexpected(std::move(err));
    }

    return m_history[m_currentIndex]->Redo(doc)
        .transform([this]() -> void {
            m_currentIndex++;
        });
}

auto CommandHistoryManager::CanUndo() const noexcept -> bool {
    return m_currentIndex > 0;
}

auto CommandHistoryManager::CanRedo() const noexcept -> bool {
    return m_currentIndex < m_history.size();
}

auto CommandHistoryManager::GetUndoCount() const noexcept -> std::size_t {
    return m_currentIndex;
}

auto CommandHistoryManager::GetRedoCount() const noexcept -> std::size_t {
    return m_history.size() - m_currentIndex;
}

auto CommandHistoryManager::SetSavePoint() noexcept -> void {
    m_savePointIndex = m_currentIndex;
}

auto CommandHistoryManager::IsDirty() const noexcept -> bool {
    return m_currentIndex != m_savePointIndex;
}

auto CommandHistoryManager::Clear() noexcept -> void {
    m_history.clear();
    m_currentIndex = 0;
    m_savePointIndex = 0;
}

auto CommandHistoryManager::GetUndoDescription() const -> std::string {
    if (CanUndo()) {
        return m_history[m_currentIndex - 1]->GetDescription();
    }
    return "";
}

auto CommandHistoryManager::GetRedoDescription() const -> std::string {
    if (CanRedo()) {
        return m_history[m_currentIndex]->GetDescription();
    }
    return "";
}

} // namespace designer
} // namespace cppui
