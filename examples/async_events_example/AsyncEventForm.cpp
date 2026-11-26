// filepath: examples/async_events_example/AsyncEventForm.cpp
/**
 * @file AsyncEventForm.cpp
 * @brief Implements AsyncEventForm layout and multi-threaded background task dispatching logic.
 *        實作 AsyncEventForm 介面佈局與多執行緒背景任務調度邏輯。
 */

#include "AsyncEventForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/dsl/Fluent.hpp"
#include <chrono>
#include <sstream>

namespace async_events_example {

AsyncEventForm::AsyncEventForm() {
    namespace dsl = cppui::dsl;
    namespace core = cppui::core;
    namespace text = cppui::text;

    SetTitle("CPPUI - Asynchronous Events & Dispatcher Demo");
    SetFormSize(860, 580);

    SetContent(
        dsl::Border(
            dsl::VStack({
                // 1. Header banner area / 1. 標題橫幅區域
                dsl::Border(
                    dsl::VStack({
                        dsl::Label("CPPUI 非同步事件調度範例 (Async Events & Dispatcher)")
                            .FontSize(20.0f)
                            .FontWeight(text::FontWeight::Bold)
                            .Foreground(core::Color(255, 255, 255, 255)),
                        dsl::Label("展示背景 Worker 執行緒如何透過 Application::Post 安全投遞任務，實現無鎖 UI 狀態同步")
                            .FontSize(13.0f)
                            .Foreground(core::Color(150, 185, 230, 255))
                            .Margin(0.0f, 6.0f, 0.0f, 0.0f)
                    })
                )
                .Background(core::Color(22, 26, 36, 255))
                .BorderBrush(core::Color(45, 54, 75, 255))
                .BorderThickness(0.0f, 0.0f, 0.0f, 1.0f)
                .Padding(24.0f, 16.0f),

                // 2. Main card workspace / 2. 主卡片工作區
                dsl::VStack({
                    // Task progress and status card / 進度與狀態卡片
                    dsl::Border(
                        dsl::VStack({
                            dsl::Label("任務執行進度 (Task Progress)")
                                .FontSize(15.0f)
                                .FontWeight(text::FontWeight::SemiBold)
                                .Foreground(core::Color(230, 240, 255, 255)),

                            // Progress percentage label / 進度文字顯示
                            dsl::Label("目前進度: 0%")
                                .FontSize(26.0f)
                                .FontWeight(text::FontWeight::Bold)
                                .Foreground(core::Color(70, 215, 130, 255))
                                .Margin(0.0f, 4.0f, 0.0f, 6.0f)
                                .BindText(m_progress, [](const std::int32_t val) -> std::string {
                                    return "目前進度: " + compat::to_string(val) + "%";
                                }),

                            // Status description label / 狀態說明標籤
                            dsl::Label("狀態訊息")
                                .FontSize(14.0f)
                                .Foreground(core::Color(255, 205, 90, 255))
                                .BindText(m_status, [](const std::string& s) -> std::string {
                                    return "狀態: " + s;
                                }),

                            // Worker thread affinity info / 執行緒資訊
                            dsl::Label("執行緒狀態")
                                .FontSize(12.0f)
                                .FontFamily("Consolas")
                                .Foreground(core::Color(140, 160, 190, 255))
                                .Margin(0.0f, 4.0f, 0.0f, 0.0f)
                                .BindText(m_threadInfo, [](const std::string& info) -> std::string {
                                    return info;
                                })
                        }).Spacing(6.0f)
                    )
                    .Background(core::Color(19, 23, 32, 255))
                    .BorderBrush(core::Color(38, 46, 64, 255))
                    .BorderThickness(1.0f)
                    .CornerRadius(8.0f)
                    .Padding(20.0f),

                    // Dispatcher event log card / 事件日誌卡片
                    dsl::Border(
                        dsl::VStack({
                            dsl::Label("非同步事件接收日誌 (Dispatcher Event Stream)")
                                .FontSize(14.0f)
                                .FontWeight(text::FontWeight::SemiBold)
                                .Foreground(core::Color(210, 225, 245, 255)),

                            dsl::Label("")
                                .FontSize(12.0f)
                                .FontFamily("Consolas")
                                .Foreground(core::Color(120, 200, 255, 255))
                                .BindText(m_logOutput, [](const std::string& log) -> std::string {
                                    return log;
                                })
                        }).Spacing(8.0f)
                    )
                    .Background(core::Color(16, 19, 27, 255))
                    .BorderBrush(core::Color(35, 42, 58, 255))
                    .BorderThickness(1.0f)
                    .CornerRadius(8.0f)
                    .Padding(16.0f),

                    // Action buttons row / 操作按鈕列
                    dsl::HStack({
                        dsl::Button("啟動背景非同步任務")
                            .Width(200.0f)
                            .Height(38.0f)
                            .Background(core::Color(45, 120, 220, 255))
                            .Foreground(core::Color(255, 255, 255, 255))
                            .CornerRadius(6.0f)
                            .OnClick([this]() -> void {
                                StartBackgroundTask();
                            }),

                        dsl::Button("停止 / 取消任務")
                            .Width(160.0f)
                            .Height(38.0f)
                            .Background(core::Color(190, 55, 65, 255))
                            .Foreground(core::Color(255, 255, 255, 255))
                            .CornerRadius(6.0f)
                            .OnClick([this]() -> void {
                                StopBackgroundTask();
                            }),

                        dsl::Button("發送單次背景事件")
                            .Width(180.0f)
                            .Height(38.0f)
                            .Background(core::Color(55, 145, 100, 255))
                            .Foreground(core::Color(255, 255, 255, 255))
                            .CornerRadius(6.0f)
                            .OnClick([this]() -> void {
                                FireOneShotEvent();
                            })
                    }).Spacing(12.0f)
                })
                .Padding(24.0f)
                .Spacing(16.0f)
            })
        )
        .Background(core::Color(13, 16, 22, 255))
        .Get()
    );
}

AsyncEventForm::~AsyncEventForm() {
    StopBackgroundTask();
}

auto AsyncEventForm::StartBackgroundTask() -> void {
    if (m_workerRunning.load()) {
        m_status = "背景任務已在執行中，請勿重複啟動！";
        return;
    }

    // Ensure any previous worker thread is cleaned up / 確保舊執行緒已清理
    StopBackgroundTask();

    m_cancelRequested = false;
    m_workerRunning = true;
    m_progress = 0;
    m_status = "背景工作進行中...";
    m_logOutput = "[事件] 已從 UI 主執行緒派生背景 Worker 執行緒。";

    const auto token = GetLifetimeToken();
    m_workerThread = std::make_unique<std::thread>([this, token]() -> void {
        std::stringstream ss;
        ss << std::this_thread::get_id();
        const std::string workerTid = ss.str();

        // CheckAccess from a background thread must return false / 背景執行緒呼叫 CheckAccess 必然回傳 false
        const bool isUIThread = cppui::app::Application::CheckAccess();
        compat::println("[Worker Thread {}] 任務啟動，CheckAccess() = {}", workerTid, isUIThread);

        for (std::int32_t step = 1; step <= 100; ++step) {
            if (m_cancelRequested.load()) {
                break;
            }

            // Simulate background workload / 模擬工作負荷
            std::this_thread::sleep_for(std::chrono::milliseconds(30));

            // Marshal progress update back to UI thread safely via LifetimeToken / 透過 Application::Post 封送回 UI 執行緒 (受 LifetimeToken 保護)
            cppui::app::Application::Post(token, [this, step, workerTid]() -> void {
                m_progress = step;
                m_status = "背景計算進度中... (" + compat::to_string(step) + "%)";
                m_threadInfo = "Worker TID: " + workerTid + " | UI 調度親和性: PASS (已於主執行緒執行)";
                if (step % 25 == 0 || step == 100) {
                    m_logOutput = "[Post 回呼] 主執行緒已接收並更新進度: " + compat::to_string(step) + "%";
                }
            });
        }

        const bool wasCancelled = m_cancelRequested.load();
        cppui::app::Application::Post(token, [this, wasCancelled]() -> void {
            m_workerRunning = false;
            if (wasCancelled) {
                m_status = "任務已由使用者手動取消。";
                m_logOutput = "[事件] 背景任務已中斷退出。";
            } else {
                m_status = "任務順利完成！進度達 100%。";
                m_logOutput = "[事件] 背景任務已圓滿結束。";
            }
        });
    });
}

auto AsyncEventForm::StopBackgroundTask() -> void {
    if (m_workerRunning.load()) {
        m_cancelRequested = true;
    }
    if (m_workerThread && m_workerThread->joinable()) {
        m_workerThread->join();
    }
    m_workerThread.reset();
    m_workerRunning = false;
}

auto AsyncEventForm::FireOneShotEvent() -> void {
    m_eventCounter++;
    const std::uint32_t currentEventId = m_eventCounter;
    const auto token = GetLifetimeToken();

    // Launch a transient background thread guarded by LifetimeToken to prevent UAF / 啟動暫時性背景執行緒投遞單次事件 (受 LifetimeToken 保護，視窗關閉時任務自動略過，杜絕 UAF)
    std::thread([this, token, currentEventId]() -> void {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        cppui::app::Application::Post(token, [this, currentEventId]() -> void {
            m_status = "已接收單次背景事件 #" + compat::to_string(currentEventId);
            m_logOutput = "[OneShot] 單次背景事件 #" + compat::to_string(currentEventId) + " 已由主執行緒消費處理！";
        });
    }).detach();
}

auto AsyncEventForm::OnFormClosing(cppui::app::FormClosingEventArgs& e) -> void {
    Form::OnFormClosing(e);
    StopBackgroundTask();
    compat::println("[Lifecycle] AsyncEventForm 視窗關閉，所有非同步工作已清理完畢。");
}

} // namespace async_events_example
