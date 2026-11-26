// filepath: src/mvvm/RelayCommand.cpp
/**
 * @file RelayCommand.cpp
 * @brief Implements RelayCommand construction, execution, eligibility checks, and change notifications.
 *        實作 RelayCommand 的建構、執行、可執行性檢查與狀態變更通知。
 */

#include "ui/mvvm/RelayCommand.hpp"
#include <utility>

namespace cppui {
namespace mvvm {

RelayCommand::RelayCommand(ExecuteFunc execute, CanExecuteFunc canExecute)
    : m_execute(std::move(execute)), m_canExecute(std::move(canExecute)) {
}

RelayCommand::RelayCommand(std::function<void()> execute, std::function<bool()> canExecute) {
    // Wrap parameterless callbacks into parameterized delegates
    // 將無參數回呼包裝為具參數委派
    if (execute) {
        m_execute = [exec = std::move(execute)](void*) -> void { exec(); };
    }
    if (canExecute) {
        m_canExecute = [canExec = std::move(canExecute)](void*) -> bool { return canExec(); };
    }
}

auto RelayCommand::CanExecute(void* const parameter) const -> bool {
    if (m_canExecute) {
        return m_canExecute(parameter);
    }
    return true;
}

auto RelayCommand::Execute(void* const parameter) -> void {
    // Invoke action only when command is currently executable
    // 僅在命令當前可執行時觸發動作
    if (CanExecute(parameter) && m_execute) {
        m_execute(parameter);
    }
}

auto RelayCommand::AddCanExecuteChangedHandler(CanExecuteChangedHandler handler) -> void {
    if (handler) {
        m_handlers.push_back(std::move(handler));
    }
}

auto RelayCommand::NotifyCanExecuteChanged() -> void {
    // Broadcast state change to all valid registered listeners
    // 向所有有效之已註冊監聽器廣播狀態變更
    for (const auto& handler : m_handlers) {
        if (handler) {
            handler();
        }
    }
}

} // namespace mvvm
} // namespace cppui
