// filepath: include/ui/app/Dispatcher.hpp
/**
 * @file Dispatcher.hpp
 * @brief Declares the UI thread Dispatcher for thread-safe action queuing and marshalling via Pimpl.
 *        宣告 UI 執行緒非同步事件調度器 (Dispatcher)，採用 Pimpl 封裝執行緒安全任務佇列。
 */

#pragma once

#include <functional>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"

namespace cppui {
namespace app {

/// <summary>
/// UI thread asynchronous event dispatcher providing a thread-safe task queue for marshalling actions to the main thread.
/// UI 執行緒非同步事件調度器 (Dispatcher)，提供執行緒安全的任務佇列，支援跨執行緒投遞動作至主執行緒消費執行。
/// </summary>
class Dispatcher {
public:
    /// <summary>
    /// Constructs a Dispatcher bound to the current thread as the initial UI thread.
    /// 建構 Dispatcher 實例並將目前執行緒設為初始 UI 主執行緒。
    /// </summary>
    Dispatcher();

    /// <summary>
    /// Destroys the Dispatcher instance (defined out-of-line for complete Impl type).
    /// 解構 Dispatcher 實例 (於實作檔定義以滿足完整 Impl 型別)。
    /// </summary>
    ~Dispatcher();

    // Disable copy semantics / 禁止拷貝語意
    Dispatcher(const Dispatcher&) = delete;
    auto operator=(const Dispatcher&) -> Dispatcher& = delete;

    /// <summary>
    /// Enqueues an action to be executed asynchronously on the UI thread (aligned with WPF Dispatcher.InvokeAsync).
    /// 以非同步方式在 UI 執行緒上排隊並執行操作 (對標 WPF Dispatcher.InvokeAsync)。
    /// </summary>
    /// <param name="action">Callback to enqueue; must not be empty. / 待排隊調度的回呼函式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    auto InvokeAsync(std::function<void()> action) -> void;

    /// <summary>
    /// Enqueues an action bound to a LifetimeToken to be executed asynchronously on the UI thread.
    /// If the token expires before execution, the task is safely discarded to prevent Use-After-Free.
    /// 以非同步方式在 UI 執行緒上排隊並執行操作，並綁定生命週期權杖；若執行時權杖已失效則自動捨棄以防 Use-After-Free。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="action">Callback to enqueue; must not be empty. / 待排隊調度的回呼函式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    auto InvokeAsync(core::LifetimeToken token, std::function<void()> action) -> void;

    /// <summary>
    /// Convenience alias that posts an action to the UI thread.
    /// 便捷別名：投遞任務至 UI 執行緒。
    /// </summary>
    /// <param name="action">Callback to enqueue; must not be empty. / 待排隊調度的回呼函式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    auto Post(std::function<void()> action) -> void {
        InvokeAsync(std::move(action));
    }

    /// <summary>
    /// Convenience alias that posts a LifetimeToken-guarded action to the UI thread.
    /// 便捷別名：投遞受生命週期權杖保護之任務至 UI 執行緒。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="action">Callback to enqueue; must not be empty. / 待排隊調度的回呼函式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    auto Post(core::LifetimeToken token, std::function<void()> action) -> void {
        InvokeAsync(token, std::move(action));
    }

    /// <summary>
    /// Checks whether the caller is running on the UI main thread (aligned with WPF Dispatcher.CheckAccess).
    /// 檢查呼叫端是否運行於 UI 主執行緒 (對標 WPF Dispatcher.CheckAccess)。
    /// </summary>
    /// <returns>True if on the UI main thread; otherwise false. / 若為 UI 主執行緒傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto CheckAccess() const noexcept -> bool;

    /// <summary>
    /// Drains and executes all pending tasks in the queue (UI thread only).
    /// 消耗並執行佇列中所有待處理的任務 (僅限 UI 執行緒呼叫)。
    /// </summary>
    auto DrainTasks() -> void;

    /// <summary>
    /// Sets the associated main UI thread ID.
    /// 設定關聯的主執行緒 ID。
    /// </summary>
    /// <param name="threadId">Main thread identifier. / 主執行緒 ID。</param>
    auto SetMainThreadId(std::thread::id threadId) noexcept -> void;

    /// <summary>
    /// Clears all pending tasks from the queue.
    /// 清除所有待處理任務。
    /// </summary>
    auto Clear() -> void;

private:
    // Forward declaration of private implementation / 私有實作結構前置宣告
    struct Impl;
    // Pimpl pointer with deep const propagation / 具備深層常數傳播的 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace app
} // namespace cppui
