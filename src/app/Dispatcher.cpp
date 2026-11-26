// filepath: src/app/Dispatcher.cpp
/**
 * @file Dispatcher.cpp
 * @brief Implements the UI thread Dispatcher using Pimpl with fail-fast validation and thread-safe execution.
 *        透過 Pimpl 實作 UI 執行緒 Dispatcher，具備快速失敗參數驗證與執行緒安全任務派送。
 */

#include "ui/app/Dispatcher.hpp"
#include "ui/app/Application.hpp"
#include <mutex>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace app {

/// <summary>
/// Private Pimpl state holding the thread-safe task queue and UI thread identity.
/// 私有 Pimpl 狀態結構，封裝執行緒安全任務佇列與 UI 主執行緒識別碼。
/// </summary>
struct Dispatcher::Impl final {
    // Queued callback paired with an optional lifetime guard / 排隊回呼與可選生命週期權杖項目
    struct TaskEntry final {
        std::function<void()> action;
        core::LifetimeToken   token;
    };

    // Mutex synchronizing access to the task queue / 同步任務佇列存取之互斥鎖
    mutable std::mutex m_mutex;
    // FIFO queue of pending UI tasks / 待執行 UI 任務之先進先出佇列
    std::queue<TaskEntry> m_queue;
    // Main UI thread identifier / UI 主執行緒 ID
    std::thread::id m_mainThreadId;
    // Whether m_mainThreadId has been assigned / 是否已設定主執行緒 ID
    bool m_hasMainThreadId{false};
};

Dispatcher::Dispatcher()
    : m_impl(std::make_unique<Impl>()) {
    m_impl->m_mainThreadId = std::this_thread::get_id();
    m_impl->m_hasMainThreadId = true;
}

// Out-of-line destructor defined where Impl is complete / 於 Impl 為完整型別處定義解構子
Dispatcher::~Dispatcher() = default;

auto Dispatcher::InvokeAsync(std::function<void()> action) -> void {
    InvokeAsync(core::LifetimeToken{}, std::move(action));
}

auto Dispatcher::InvokeAsync(core::LifetimeToken token, std::function<void()> action) -> void {
    if (!action) {
        throw std::invalid_argument("Dispatcher::InvokeAsync: action cannot be empty.");
    }

    {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_queue.push(Impl::TaskEntry{ std::move(action), std::move(token) });
    }

    Application::WakeUpUIThread();
}

auto Dispatcher::CheckAccess() const noexcept -> bool {
    if (!m_impl->m_hasMainThreadId) {
        return true;
    }
    return std::this_thread::get_id() == m_impl->m_mainThreadId;
}

auto Dispatcher::DrainTasks() -> void {
    std::vector<Impl::TaskEntry> tasks;
    {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        while (!m_impl->m_queue.empty()) {
            tasks.push_back(std::move(m_impl->m_queue.front()));
            m_impl->m_queue.pop();
        }
    }

    for (const auto& task : tasks) {
        if (task.action) {
            // Verify lifetime token before invocation to prevent Use-After-Free / 若任務關聯了生命週期權杖，檢查其所屬物件是否仍存活以防 Use-After-Free
            if (task.token.HasHandle() && !task.token.IsAlive()) {
                continue;
            }
            try {
                task.action();
            } catch (...) {
                // Defensively absorb task exceptions to protect the UI message loop / 防禦性捕捉任務異常，防止中斷 UI 訊息迴圈
            }
        }
    }
}

auto Dispatcher::SetMainThreadId(const std::thread::id threadId) noexcept -> void {
    m_impl->m_mainThreadId = threadId;
    m_impl->m_hasMainThreadId = true;
}

auto Dispatcher::Clear() -> void {
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    std::queue<Impl::TaskEntry> empty;
    std::swap(m_impl->m_queue, empty);
}

} // namespace app
} // namespace cppui
