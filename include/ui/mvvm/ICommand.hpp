// filepath: include/ui/mvvm/ICommand.hpp
/**
 * @file ICommand.hpp
 * @brief Abstract command pattern interface encapsulating UI actions and execution eligibility queries.
 *        命令模式抽象介面，封裝 UI 觸發行為與執行能力狀態查詢。
 */

#pragma once

#include "compat/Compat.hpp"
#include <functional>

namespace cppui {
namespace mvvm {

/// <summary>
/// Abstract command interface (ICommand) encapsulating UI action logic and execution state queries (aligned with WPF/Avalonia ICommand).
/// 命令模式抽象介面 (ICommand)，封裝 UI 行為邏輯與可執行性查詢 (對標 WPF/Avalonia ICommand)。
/// </summary>
class ICommand {
public:
    // Delegate type for CanExecute state change notifications / CanExecute 狀態變更回呼委派
    using CanExecuteChangedHandler = std::function<void()>;

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~ICommand() = default;

    /// <summary>
    /// Checks whether the command can currently execute.
    /// 檢查命令當前是否可執行。
    /// </summary>
    /// <param name="parameter">Optional command execution parameter pointer, defaults to nullptr. / 命令執行參數指標，預設為 nullptr。</param>
    /// <returns>True if the command can execute; otherwise false. / 若可執行傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD virtual auto CanExecute(void* parameter = nullptr) const -> bool = 0;

    /// <summary>
    /// Executes the command action.
    /// 執行命令動作。
    /// </summary>
    /// <param name="parameter">Optional command execution parameter pointer, defaults to nullptr. / 命令執行參數指標，預設為 nullptr。</param>
    virtual auto Execute(void* parameter = nullptr) -> void = 0;

    /// <summary>
    /// Registers a listener for CanExecute state changes.
    /// 註冊 CanExecute 狀態變更監聽器。
    /// </summary>
    /// <param name="handler">Callback function invoked on state change. / 狀態變更回呼函式。</param>
    virtual auto AddCanExecuteChangedHandler(CanExecuteChangedHandler handler) -> void = 0;

    /// <summary>
    /// Broadcasts a notification that CanExecute status has changed.
    /// 廣播通知 CanExecute 狀態已變更。
    /// </summary>
    virtual auto NotifyCanExecuteChanged() -> void = 0;
};

} // namespace mvvm
} // namespace cppui
