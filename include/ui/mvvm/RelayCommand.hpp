// filepath: include/ui/mvvm/RelayCommand.hpp
/**
 * @file RelayCommand.hpp
 * @brief Lightweight lambda delegate command implementation supporting callable Execute and CanExecute callbacks.
 *        輕量 Lambda 委派命令實作，支援以可呼叫物件定義 Execute 與 CanExecute。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ICommand.hpp"
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace cppui {
namespace mvvm {

/// <summary>
/// Lightweight delegate command implementation (RelayCommand) allowing lambda callbacks for Execute and CanExecute.
/// 輕量 Lambda 委派命令實作 (RelayCommand)，允許直接以 Lambda 函式定義 Execute 與 CanExecute。
/// </summary>
class RelayCommand : public ICommand {
public:
    // Parameterized execution callback delegate / 具參數之執行回呼委派
    using ExecuteFunc = std::function<void(void*)>;

    // Parameterized execution eligibility predicate delegate / 具參數之可執行性判斷委派
    using CanExecuteFunc = std::function<bool(void*)>;

    /// <summary>
    /// Constructs a parameterized delegate command.
    /// 建構具參數的委派命令。
    /// </summary>
    /// <param name="execute">Execution callback function. / 執行回呼函式。</param>
    /// <param name="canExecute">Execution eligibility predicate, defaults to nullptr (always true). / 可執行性判斷函式，預設為 nullptr (即永遠為 true)。</param>
    explicit RelayCommand(ExecuteFunc execute, CanExecuteFunc canExecute = nullptr);

    /// <summary>
    /// Constructs a parameterless delegate command.
    /// 建構無參數的委派命令。
    /// </summary>
    /// <param name="execute">Parameterless execution callback function. / 無參數執行回呼函式。</param>
    /// <param name="canExecute">Parameterless eligibility predicate, defaults to nullptr (always true). / 無參數判斷函式，預設為 nullptr (即永遠為 true)。</param>
    explicit RelayCommand(std::function<void()> execute, std::function<bool()> canExecute = nullptr);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~RelayCommand() override = default;

    /// <summary>
    /// Checks whether the command can currently execute.
    /// 檢查命令當前是否可執行。
    /// </summary>
    /// <param name="parameter">Optional execution parameter pointer. / 執行參數指標。</param>
    /// <returns>True if executable; otherwise false. / 若可執行傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto CanExecute(void* parameter = nullptr) const -> bool override;

    /// <summary>
    /// Executes the command if CanExecute returns true.
    /// 若 CanExecute 回傳 true 則執行命令。
    /// </summary>
    /// <param name="parameter">Optional execution parameter pointer. / 執行參數指標。</param>
    auto Execute(void* parameter = nullptr) -> void override;

    /// <summary>
    /// Registers a listener for CanExecute state changes.
    /// 註冊 CanExecute 狀態變更監聽器。
    /// </summary>
    /// <param name="handler">Callback invoked on state change. / 狀態變更回呼函式。</param>
    auto AddCanExecuteChangedHandler(CanExecuteChangedHandler handler) -> void override;

    /// <summary>
    /// Broadcasts a notification that CanExecute status has changed.
    /// 廣播通知 CanExecute 狀態已變更。
    /// </summary>
    auto NotifyCanExecuteChanged() -> void override;

    /// <summary>
    /// Convenience static factory constructing a RelayCommand in-place as a shared_ptr.
    /// 便捷靜態工廠方法：原地建構 RelayCommand 並回傳 shared_ptr。
    /// </summary>
    /// <typeparam name="Args">Forwarded constructor argument types. / 轉發建構引數型別。</typeparam>
    /// <param name="args">Constructor arguments. / 建構子引數。</param>
    /// <returns>Shared pointer to the created RelayCommand instance. / RelayCommand 的 shared_ptr 實例。</returns>
    template <typename... Args>
    COMPAT_NODISCARD static auto Create(Args&&... args) -> std::shared_ptr<RelayCommand> {
        return std::make_shared<RelayCommand>(std::forward<Args>(args)...);
    }

private:
    // Stored execution callback / 儲存之執行回呼
    ExecuteFunc m_execute;
    // Stored eligibility predicate / 儲存之可執行性判斷回呼
    CanExecuteFunc m_canExecute;
    // Registered CanExecuteChanged listeners / 已註冊之 CanExecuteChanged 監聽器列表
    std::vector<CanExecuteChangedHandler> m_handlers;
};

/// <summary>
/// Convenience namespace factory constructing a parameterized RelayCommand.
/// 便捷命名空間工廠函數：建構具備參數的 RelayCommand。
/// </summary>
/// <param name="execute">Execution callback function. / 執行回呼函式。</param>
/// <param name="canExecute">Execution eligibility predicate. / 可執行性判斷函式。</param>
/// <returns>Shared pointer to the created RelayCommand instance. / RelayCommand 的 shared_ptr 實例。</returns>
COMPAT_NODISCARD inline auto MakeCommand(
    RelayCommand::ExecuteFunc execute,
    RelayCommand::CanExecuteFunc canExecute = nullptr
) -> std::shared_ptr<RelayCommand> {
    return std::make_shared<RelayCommand>(std::move(execute), std::move(canExecute));
}

/// <summary>
/// Convenience namespace factory constructing a parameterless RelayCommand.
/// 便捷命名空間工廠函數：建構無參數的 RelayCommand。
/// </summary>
/// <param name="execute">Parameterless execution callback function. / 無參數執行回呼函式。</param>
/// <param name="canExecute">Parameterless eligibility predicate. / 無參數判斷函式。</param>
/// <returns>Shared pointer to the created RelayCommand instance. / RelayCommand 的 shared_ptr 實例。</returns>
COMPAT_NODISCARD inline auto MakeCommand(
    std::function<void()> execute,
    std::function<bool()> canExecute = nullptr
) -> std::shared_ptr<RelayCommand> {
    return std::make_shared<RelayCommand>(std::move(execute), std::move(canExecute));
}

} // namespace mvvm
} // namespace cppui
