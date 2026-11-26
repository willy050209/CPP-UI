// filepath: include/ui/pal/RunLoop.hpp
/**
 * @file RunLoop.hpp
 * @brief Main-thread low-latency event loop managing event polling, redraw dispatch, and idle waiting.
 *        主執行緒低延遲事件循環，管理事件輪詢、畫面重繪與低延遲等待。
 */

#pragma once

#include <functional>
#include <memory>
#include <utility>
#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Main-thread low-latency event loop coordinating window event polling and frame rendering.
/// 主執行緒低延遲事件循環 (RunLoop)，協調視窗事件輪詢與畫面渲染。
/// </summary>
class RunLoop {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    RunLoop() = default;

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~RunLoop() = default;

    // Non-copyable / 禁止拷貝
    RunLoop(const RunLoop&) = delete;
    auto operator=(const RunLoop&) -> RunLoop& = delete;

    /// <summary>
    /// Attaches a platform window controlled by this run loop.
    /// 綁定受控視窗。
    /// </summary>
    /// <param name="window">Shared pointer to the platform window. / 平台視窗智慧指標。</param>
    auto AttachWindow(std::shared_ptr<IPlatformWindow> window) -> void {
        m_window = std::move(window);
        UpdateWindowPaintHook();
    }

    /// <summary>
    /// Sets the render callback invoked whenever a frame redraw occurs.
    /// 設定渲染回呼函式 (每次畫面刷新時觸發)。
    /// </summary>
    /// <param name="callback">Render callback delegate. / 渲染回呼委派。</param>
    auto SetRenderCallback(std::function<void()> callback) -> void {
        m_renderCallback = std::move(callback);
        UpdateWindowPaintHook();
    }

    /// <summary>
    /// Requests a redraw on the next loop iteration.
    /// 請求下一幀重繪。
    /// </summary>
    auto RequestRedraw() noexcept -> void {
        m_needsRedraw = true;
        if (m_window) {
            m_window->RequestRedraw();
        }
    }

    /// <summary>
    /// Stops the event loop.
    /// 終止事件循環。
    /// </summary>
    auto Stop() noexcept -> void {
        m_running = false;
    }

    /// <summary>
    /// Queries whether the event loop is currently running.
    /// 查詢是否正在運行。
    /// </summary>
    /// <returns>True if running, otherwise false. / 若正運行中傳回 true。</returns>
    COMPAT_NODISCARD auto IsRunning() const noexcept -> bool {
        return m_running;
    }

    /// <summary>
    /// Runs the main-thread event loop until stopped or the attached window closes.
    /// 啟動主執行緒事件循環，直到被停止或受控視窗關閉為止。
    /// </summary>
    auto Run() -> void {
        m_running = true;

        while (m_running) {
            if (m_window && m_window->IsClosed()) {
                m_running = false;
                break;
            }

            // 1. Process native platform events / 1. 處理系統原生訊息
            if (m_window) {
                m_window->PollEvents();
            }

            // 2. Execute rendering when a redraw is pending / 2. 若有重繪需求，執行渲染
            if (m_needsRedraw) {
                m_needsRedraw = false;
                if (m_renderCallback) {
                    m_renderCallback();
                }
            }

            // 3. Low-latency wait to avoid 100% CPU spinning / 3. 低延遲休眠避免 100% CPU 空轉
            if (!m_needsRedraw && m_window) {
                // Wait up to 16ms (~60 FPS interval) / 等待最多 16ms (對應約 60 FPS 的間隔)
                m_window->WaitEvents(16);
            }
        }
    }

private:
    /// <summary>
    /// Synchronizes the attached window's paint callback with the current render callback.
    /// 同步受控視窗的重繪回呼與目前的渲染回呼。
    /// </summary>
    auto UpdateWindowPaintHook() -> void {
        if (m_window && m_renderCallback) {
            m_window->SetPaintCallback([this]() -> void {
                if (m_renderCallback) {
                    m_renderCallback();
                }
            });
        }
    }

    // Controlled platform window / 受控平台視窗
    std::shared_ptr<IPlatformWindow> m_window = nullptr;
    // Frame render callback / 畫面渲染回呼
    std::function<void()>            m_renderCallback;
    // Loop running flag / 循環運行狀態旗標
    bool                             m_running = false;
    // Pending redraw flag / 待重繪旗標
    bool                             m_needsRedraw = true;
};

} // namespace pal
} // namespace cppui
