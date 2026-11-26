// filepath: include/ui/app/Timer.hpp
/**
 * @file Timer.hpp
 * @brief Declares the Timer component that raises periodic Tick events at user-defined intervals (aligned with System.Windows.Forms.Timer).
 *        計時器元件標頭檔，在使用者定義的間隔內週期性觸發事件 (對標 System.Windows.Forms.Timer)。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"

namespace cppui {
namespace app {

/// <summary>
/// Timer component that periodically raises Tick events on the UI thread at a configured interval (aligned with System.Windows.Forms.Timer).
/// 在使用者自訂間隔內於 UI 執行緒週期性觸發 Tick 事件之計時器元件 (對標 System.Windows.Forms.Timer)。
/// </summary>
class Timer {
public:
    // Tick callback without sender / 無參數之 Tick 回呼委派
    using TickHandler = std::function<void()>;
    // Tick callback receiving Timer reference / 接收 Timer 引用之 Tick 回呼委派
    using TickWithSenderHandler = std::function<void(Timer&)>;

    /// <summary>
    /// Constructs a default Timer (100 ms interval, disabled).
    /// 建構預設計時器 (預設間隔 100 毫秒，未啟用)。
    /// </summary>
    Timer();

    /// <summary>
    /// Constructs a Timer with the specified interval in milliseconds (initially disabled).
    /// 建構具備指定間隔之計時器 (未啟用)。
    /// </summary>
    /// <param name="intervalMs">Trigger interval in milliseconds; must be greater than 0. / 計時觸發間隔毫秒數，必須大於 0。</param>
    /// <exception cref="std::invalid_argument">Thrown when intervalMs is less than or equal to 0. / 當 intervalMs 小於或等於 0 時擲出。</exception>
    explicit Timer(std::int32_t intervalMs);

    /// <summary>
    /// Destroys the Timer, automatically stopping it and releasing scheduling resources.
    /// 解構子，自動停止計時器並釋放排程資源。
    /// </summary>
    ~Timer();

    // Disable copy semantics / 禁止拷貝
    Timer(const Timer&) = delete;
    auto operator=(const Timer&) -> Timer& = delete;

    // Support move semantics / 支援移動語意
    Timer(Timer&& other) noexcept;
    auto operator=(Timer&& other) noexcept -> Timer&;

    /// <summary>
    /// Gets the timer interval in milliseconds.
    /// 取得計時期間隔時間 (毫秒)。
    /// </summary>
    /// <returns>Interval in milliseconds. / 間隔毫秒數。</returns>
    COMPAT_NODISCARD auto GetInterval() const noexcept -> std::int32_t;

    /// <summary>
    /// Sets the timer interval in milliseconds.
    /// 設定計時期間隔時間 (毫秒)。
    /// </summary>
    /// <param name="intervalMs">Interval in milliseconds; must be greater than 0. / 間隔毫秒數，必須大於 0。</param>
    /// <exception cref="std::invalid_argument">Thrown when intervalMs is less than or equal to 0. / 當 intervalMs 小於或等於 0 時擲出。</exception>
    auto SetInterval(std::int32_t intervalMs) -> void;

    /// <summary>
    /// Checks whether the timer is currently enabled and running.
    /// 檢查計時器是否處於啟用執行狀態。
    /// </summary>
    /// <returns>True if enabled; otherwise false. / 若已啟用傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsEnabled() const noexcept -> bool;

    /// <summary>
    /// Enables or disables the timer (true calls Start(), false calls Stop()).
    /// 設定計時器之啟用狀態；設定為 true 等同於呼叫 Start()，false 等同於呼叫 Stop()。
    /// </summary>
    /// <param name="enabled">True to enable, false to disable. / true 啟用計時器，false 停用計時器。</param>
    auto SetEnabled(bool enabled) -> void;

    /// <summary>
    /// Starts the timer (aligned with WinForms Timer.Start()).
    /// 啟動計時器 (對標 WinForms Timer.Start())。
    /// </summary>
    auto Start() -> void;

    /// <summary>
    /// Stops the timer (aligned with WinForms Timer.Stop()).
    /// 停止計時器 (對標 WinForms Timer.Stop())。
    /// </summary>
    auto Stop() -> void;

    /// <summary>
    /// Restarts the timer by stopping and starting it again to reset the countdown.
    /// 重新啟動計時器 (重設間隔倒數並開始計時)。
    /// </summary>
    auto Restart() -> void;

    /// <summary>
    /// Programmatically forces a single Tick event immediately (useful for unit tests or forced refreshes).
    /// 立即以程式碼強制觸發一次 Tick 事件 (可用於單元測試或強制刷新)。
    /// </summary>
    auto PerformTick() -> void;

    /// <summary>
    /// Gets the custom user data pointer (Tag).
    /// 取得自訂標籤指標或使用者資料 (Tag)。
    /// </summary>
    /// <returns>User-defined data pointer. / 使用者自訂資料指標。</returns>
    COMPAT_NODISCARD auto GetTag() const noexcept -> void*;

    /// <summary>
    /// Sets the custom user data pointer (Tag).
    /// 設定自訂標籤指標或使用者資料 (Tag)。
    /// </summary>
    /// <param name="tag">User-defined data pointer. / 使用者自訂資料指標。</param>
    auto SetTag(void* tag) noexcept -> void;

    /// <summary>
    /// Registers a parameterless Tick event handler.
    /// 註冊無參數之 Tick 事件處理常式。
    /// </summary>
    /// <param name="handler">Callback handler; must not be empty. / 回呼常式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnTick(TickHandler handler) -> void;

    /// <summary>
    /// Registers a Tick event handler that receives the Timer reference.
    /// 註冊接收 Timer 引用之 Tick 事件處理常式。
    /// </summary>
    /// <param name="handler">Callback handler; must not be empty. / 回呼常式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnTick(TickWithSenderHandler handler) -> void;

    /// <summary>
    /// Registers a parameterless Tick event handler (aligned with WinForms timer.Tick += handler).
    /// 註冊無參數之 Tick 事件處理常式 (對標 WinForms timer.Tick += handler)。
    /// </summary>
    /// <param name="handler">Callback handler; must not be empty. / 回呼常式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto AddTickHandler(TickHandler handler) -> void;

    /// <summary>
    /// Registers a parameterless Tick event handler guarded by a LifetimeToken.
    /// When the target object is destroyed, the callback is automatically skipped.
    /// 註冊受生命週期權杖保護之無參數 Tick 事件處理常式；當目標物件解構時，回呼常式自動失效不予觸發。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="handler">Callback handler; must not be empty. / 回呼常式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto AddTickHandler(core::LifetimeToken token, TickHandler handler) -> void;

    /// <summary>
    /// Registers a Tick event handler that receives the Timer reference.
    /// 註冊接收 Timer 引用之 Tick 事件處理常式。
    /// </summary>
    /// <param name="handler">Callback handler; must not be empty. / 回呼常式，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto AddTickHandler(TickWithSenderHandler handler) -> void;

    /// <summary>
    /// Clears all registered Tick event handlers.
    /// 清除所有已註冊之 Tick 事件處理常式。
    /// </summary>
    auto ClearTickHandlers() noexcept -> void;

    /// <summary>
    /// Gets the number of currently registered Tick handlers.
    /// 取得目前已註冊之 Tick 處理常式數量。
    /// </summary>
    /// <returns>Total number of handlers. / 處理常式總數。</returns>
    COMPAT_NODISCARD auto GetTickHandlerCount() const noexcept -> std::size_t;

    // Forward declaration of shared implementation / 共享實作結構前置宣告
    struct Impl;

private:
    // Shared Pimpl with deep const propagation / 具備深層常數傳播的共享 Pimpl 指標
    compat::propagate_const<std::shared_ptr<Impl>> m_impl;
};

} // namespace app

namespace controls {
    // Re-export Timer in controls namespace / 於 controls 命名空間重新匯出 Timer 別名
    using Timer = cppui::app::Timer;
} // namespace controls
} // namespace cppui
