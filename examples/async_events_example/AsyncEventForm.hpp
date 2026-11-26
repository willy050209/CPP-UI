// filepath: examples/async_events_example/AsyncEventForm.hpp
/**
 * @file AsyncEventForm.hpp
 * @brief Declares AsyncEventForm demonstrating cross-thread asynchronous event dispatching
 *        via Application::Post and Dispatcher with LifetimeToken safety.
 *        宣告 AsyncEventForm，示範透過 Application::Post 與 Dispatcher 結合 LifetimeToken 進行跨執行緒非同步事件調度。
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include "ui/app/Form.hpp"
#include "ui/reactive/Signal.hpp"

namespace async_events_example {

/// <summary>
/// Window form demonstrating asynchronous events and cross-thread UI dispatching.
/// 非同步事件與執行緒調度示範視窗表單。
/// </summary>
class AsyncEventForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs AsyncEventForm and initializes the UI layout.
    /// 建構 AsyncEventForm 並初始化介面佈局。
    /// </summary>
    AsyncEventForm();

    /// <summary>
    /// Destroys AsyncEventForm and ensures the worker thread stops safely.
    /// 解構 AsyncEventForm 實例，確保工作執行緒安全停止。
    /// </summary>
    ~AsyncEventForm() override;

    /// <summary>
    /// Starts the simulated background computation and data transfer task.
    /// 啟動模擬背景耗時計算與資料傳輸任務。
    /// </summary>
    auto StartBackgroundTask() -> void;

    /// <summary>
    /// Requests cancellation and stops the currently running background task.
    /// 請求取消或停止目前正在運行的背景任務。
    /// </summary>
    auto StopBackgroundTask() -> void;

    /// <summary>
    /// Dispatches a one-shot asynchronous event from a background thread to the UI thread.
    /// 從背景執行緒投遞單次即時非同步事件至 UI 執行緒。
    /// </summary>
    auto FireOneShotEvent() -> void;

protected:
    /// <summary>
    /// Lifecycle callback invoked when the form is closing, safely stopping the worker thread.
    /// 視窗即將關閉生命週期回呼，負責安全終止 Worker 執行緒。
    /// </summary>
    /// <param name="e">Form closing event arguments. / 視窗關閉事件參數。</param>
    auto OnFormClosing(cppui::app::FormClosingEventArgs& e) -> void override;

private:
    // Flag indicating whether the worker thread is active / 指示背景工作執行緒是否正在運行的旗標
    std::atomic<bool> m_workerRunning{false};
    // Flag indicating whether cancellation has been requested / 指示是否已請求取消背景任務的旗標
    std::atomic<bool> m_cancelRequested{false};
    // Managed background worker thread handle / 受管理的背景工作執行緒控制代碼
    std::unique_ptr<std::thread> m_workerThread;
    // Monotonic counter for one-shot background events / 單次背景事件的單調遞增計數器
    std::uint32_t m_eventCounter{0};

    // Reactive state signals consumed on the UI thread / 響應式狀態信號 (由主執行緒消費更新，驅動 UI 即時反應)
    cppui::reactive::Signal<std::int32_t> m_progress{0};
    cppui::reactive::Signal<std::string> m_status{"準備就緒，請點擊下方按鈕啟動背景任務。"};
    cppui::reactive::Signal<std::string> m_threadInfo{"執行緒狀態：閒置"};
    cppui::reactive::Signal<std::string> m_logOutput{"[系統] 應用程式已初始化，等待非同步事件觸發。"};
};

} // namespace async_events_example
