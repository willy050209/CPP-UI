// filepath: src/app/Timer.cpp
/**
 * @file Timer.cpp
 * @brief Implements the Timer component and background TimerScheduler adhering to System.Windows.Forms.Timer semantics.
 *        實作 Timer 元件與背景排程器 TimerScheduler，遵循 System.Windows.Forms.Timer 執行期行為。
 */

#include "ui/app/Timer.hpp"
#include "ui/app/Application.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace cppui {
namespace app {

/// <summary>
/// Shared internal implementation of Timer guarded by mutex and weak_ptr scheduling.
/// Timer 的共享內部實作結構，由互斥鎖與 weak_ptr 排程機制保護。
/// </summary>
struct Timer::Impl : public std::enable_shared_from_this<Timer::Impl> {
    // Synchronizes access to timer properties and handlers / 同步計時器屬性與處理常式存取
    mutable std::mutex m_mutex;
    // Trigger interval in milliseconds / 計時觸發間隔毫秒數
    std::int32_t m_intervalMs = 100;
    // Whether timer is active / 計時器是否啟用
    bool m_enabled = false;
    // User tag pointer / 使用者自訂標籤指標
    void* m_tag = nullptr;
    // Coalesces pending UI ticks to avoid flooding the queue / 合併待處理 Tick 以避免訊息佇列溢位
    std::atomic<bool> m_tickPending{ false };
    // Registered tick callbacks / 已註冊之 Tick 回呼清單
    std::vector<std::function<void(Timer&)>> m_handlers;
    // Owning Timer instance pointer / 所屬 Timer 實例指標
    Timer* m_owner = nullptr;

    // Invokes registered tick handlers on a snapshot / 依快照觸發所有已註冊的 Tick 處理常式
    auto RaiseTick(const bool force = false) -> void {
        std::vector<std::function<void(Timer&)>> handlersCopy;
        Timer* owner = nullptr;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!force && !m_enabled) {
                return;
            }
            handlersCopy = m_handlers;
            owner = m_owner;
        }

        for (const auto& handler : handlersCopy) {
            if (handler) {
                if (owner) {
                    handler(*owner);
                } else {
                    Timer dummy;
                    handler(dummy);
                }
            }
        }
    }
};

namespace {

/// <summary>
/// Singleton background scheduler thread managing active Timer instances.
/// 管理所有啟用中 Timer 實例的單例背景排程執行緒。
/// </summary>
class TimerScheduler final {
public:
    // Returns singleton instance / 取得單例排程器實例
    static auto GetInstance() -> TimerScheduler& {
        static TimerScheduler s_instance;
        return s_instance;
    }

    TimerScheduler() = default;

    ~TimerScheduler() {
        Shutdown();
    }

    // Registers or updates a timer entry in the schedule / 註冊或更新排程中的計時器項目
    auto Register(const std::shared_ptr<Timer::Impl>& impl, const std::int32_t intervalMs) -> void {
        if (!impl) {
            return;
        }
        std::unique_lock<std::mutex> lock(m_mutex);
        EnsureRunning(lock);

        RemoveItemInternal(impl);

        ScheduledItem item;
        item.impl = impl;
        item.intervalMs = intervalMs;
        item.nextDue = std::chrono::steady_clock::now() + std::chrono::milliseconds(intervalMs);
        m_items.push_back(item);

        m_cv.notify_one();
    }

    // Removes a timer entry from the schedule / 從排程中移除指定計時器項目
    auto Unregister(const std::shared_ptr<Timer::Impl>& impl) -> void {
        if (!impl) {
            return;
        }
        std::unique_lock<std::mutex> lock(m_mutex);
        RemoveItemInternal(impl);
        m_cv.notify_one();
    }

    // Stops the background worker thread and joins it / 停止背景工作執行緒並等待其結束
    auto Shutdown() -> void {
        std::thread toJoin;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!m_running && !m_worker.joinable()) {
                return;
            }
            m_stopRequested = true;
            m_items.clear();
            m_cv.notify_all();
            if (m_worker.joinable()) {
                toJoin = std::move(m_worker);
            }
            m_running = false;
        }
        if (toJoin.joinable()) {
            toJoin.join();
        }
    }

private:
    // Scheduled timer record / 排程計時器紀錄結構
    struct ScheduledItem final {
        std::weak_ptr<Timer::Impl> impl;
        std::chrono::steady_clock::time_point nextDue;
        std::int32_t intervalMs = 100;
    };

    // Removes expired or matching entries while holding m_mutex / 在持有互斥鎖下移除已失效或符合之項目
    auto RemoveItemInternal(const std::shared_ptr<Timer::Impl>& target) -> void {
        m_items.erase(
            std::remove_if(m_items.begin(), m_items.end(),
                [&target](const ScheduledItem& item) -> bool {
                    const auto sp = item.impl.lock();
                    return !sp || sp == target;
                }),
            m_items.end());
    }

    // Starts the worker thread lazily if not running / 若工作執行緒尚未啟動則惰性啟動之
    auto EnsureRunning(std::unique_lock<std::mutex>& lock) -> void {
        if (m_stopRequested) {
            if (m_worker.joinable()) {
                lock.unlock();
                m_worker.join();
                lock.lock();
            }
            m_stopRequested = false;
            m_running = false;
        }

        if (!m_running) {
            m_running = true;
            m_worker = std::thread([this]() -> void { ThreadProc(); });
        }
    }

    // Background scheduler loop dispatching ticks onto the UI thread / 背景排程迴圈，將 Tick 派送至 UI 執行緒
    auto ThreadProc() -> void {
        std::unique_lock<std::mutex> lock(m_mutex);
        while (!m_stopRequested) {
            if (m_items.empty()) {
                m_cv.wait(lock, [this]() -> bool { return m_stopRequested || !m_items.empty(); });
                continue;
            }

            const auto now = std::chrono::steady_clock::now();
            const auto earliestIt = std::min_element(
                m_items.begin(), m_items.end(),
                [](const ScheduledItem& a, const ScheduledItem& b) -> bool {
                    return a.nextDue < b.nextDue;
                });

            if (earliestIt == m_items.end()) {
                continue;
            }

            if (earliestIt->nextDue <= now) {
                const auto item = *earliestIt;
                const auto sp = item.impl.lock();

                if (!sp) {
                    m_items.erase(earliestIt);
                    continue;
                }

                earliestIt->nextDue = now + std::chrono::milliseconds(earliestIt->intervalMs);

                bool enabled = false;
                {
                    std::lock_guard<std::mutex> itemLock(sp->m_mutex);
                    enabled = sp->m_enabled;
                }

                if (enabled) {
                    bool expected = false;
                    if (sp->m_tickPending.compare_exchange_strong(expected, true)) {
                        std::weak_ptr<Timer::Impl> weakImpl = sp;
                        // Release scheduler lock before posting to avoid lock-order inversion
                        // 派送前釋放排程器鎖，避免與 Application/Dispatcher 互斥鎖形成鎖序反轉
                        lock.unlock();
                        try {
                            Application::Post([weakImpl]() -> void {
                                if (const auto live = weakImpl.lock()) {
                                    live->m_tickPending = false;
                                    live->RaiseTick();
                                }
                            });
                        } catch (...) {
                            sp->m_tickPending = false;
                        }
                        lock.lock();
                        continue;
                    }
                } else {
                    m_items.erase(earliestIt);
                }
            } else {
                const auto wakeTime = earliestIt->nextDue;
                m_cv.wait_until(lock, wakeTime);
            }
        }
        m_running = false;
    }

    // Scheduler synchronization primitives and state / 排程器同步原語與狀態
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::thread m_worker;
    std::vector<ScheduledItem> m_items;
    bool m_running = false;
    bool m_stopRequested = false;
};

// One-time exit hook registration guard / 單次退出掛鉤註冊旗標
static std::once_flag s_exitHookOnce;

// Registers TimerScheduler shutdown with Application::AddExitHandler / 向 Application 註冊退出時關閉排程器
static auto EnsureExitHook() -> void {
    std::call_once(s_exitHookOnce, []() -> void {
        Application::AddExitHandler([]() -> void {
            TimerScheduler::GetInstance().Shutdown();
        });
    });
}

} // anonymous namespace

Timer::Timer()
    : m_impl(std::make_shared<Impl>()) {
    EnsureExitHook();
    m_impl->m_owner = this;
}

Timer::Timer(const std::int32_t intervalMs)
    : m_impl(std::make_shared<Impl>()) {
    if (intervalMs <= 0) {
        throw std::invalid_argument("Timer::Timer: interval must be greater than 0.");
    }
    EnsureExitHook();
    m_impl->m_owner = this;
    m_impl->m_intervalMs = intervalMs;
}

Timer::~Timer() {
    if (m_impl) {
        Stop();
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_owner = nullptr;
    }
}

Timer::Timer(Timer&& other) noexcept
    : m_impl(std::move(other.m_impl)) {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_owner = this;
    }
}

auto Timer::operator=(Timer&& other) noexcept -> Timer& {
    if (this != &other) {
        Stop();
        m_impl = std::move(other.m_impl);
        if (m_impl) {
            std::lock_guard<std::mutex> lock(m_impl->m_mutex);
            m_impl->m_owner = this;
        }
    }
    return *this;
}

auto Timer::GetInterval() const noexcept -> std::int32_t {
    if (!m_impl) {
        return 100;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    return m_impl->m_intervalMs;
}

auto Timer::SetInterval(const std::int32_t intervalMs) -> void {
    if (intervalMs <= 0) {
        throw std::invalid_argument("Timer::SetInterval: interval must be greater than 0.");
    }
    if (!m_impl) {
        return;
    }

    bool wasEnabled = false;
    {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_intervalMs = intervalMs;
        wasEnabled = m_impl->m_enabled;
    }

    if (wasEnabled) {
        TimerScheduler::GetInstance().Register(compat::get_underlying(m_impl), intervalMs);
    }
}

auto Timer::IsEnabled() const noexcept -> bool {
    if (!m_impl) {
        return false;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    return m_impl->m_enabled;
}

auto Timer::SetEnabled(const bool enabled) -> void {
    if (!m_impl) {
        return;
    }

    std::int32_t interval = 100;
    {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        if (m_impl->m_enabled == enabled) {
            return;
        }
        m_impl->m_enabled = enabled;
        interval = m_impl->m_intervalMs;
    }

    if (enabled) {
        TimerScheduler::GetInstance().Register(compat::get_underlying(m_impl), interval);
    } else {
        TimerScheduler::GetInstance().Unregister(compat::get_underlying(m_impl));
    }
}

auto Timer::Start() -> void {
    SetEnabled(true);
}

auto Timer::Stop() -> void {
    SetEnabled(false);
}

auto Timer::Restart() -> void {
    Stop();
    Start();
}

auto Timer::PerformTick() -> void {
    if (m_impl) {
        m_impl->RaiseTick(true);
    }
}

auto Timer::GetTag() const noexcept -> void* {
    if (!m_impl) {
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    return m_impl->m_tag;
}

auto Timer::SetTag(void* const tag) noexcept -> void {
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    m_impl->m_tag = tag;
}

auto Timer::OnTick(TickHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("Timer::OnTick: handler cannot be empty.");
    }
    AddTickHandler(std::move(handler));
}

auto Timer::OnTick(TickWithSenderHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("Timer::OnTick: handler cannot be empty.");
    }
    AddTickHandler(std::move(handler));
}

auto Timer::AddTickHandler(TickHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("Timer::AddTickHandler: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    m_impl->m_handlers.push_back([h = std::move(handler)](Timer&) -> void {
        h();
    });
}

auto Timer::AddTickHandler(const core::LifetimeToken token, TickHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("Timer::AddTickHandler: handler cannot be empty.");
    }
    AddTickHandler([token, h = std::move(handler)]() -> void {
        if (token.IsAlive()) {
            h();
        }
    });
}

auto Timer::AddTickHandler(TickWithSenderHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("Timer::AddTickHandler: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    m_impl->m_handlers.push_back(std::move(handler));
}

auto Timer::ClearTickHandlers() noexcept -> void {
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    m_impl->m_handlers.clear();
}

auto Timer::GetTickHandlerCount() const noexcept -> std::size_t {
    if (!m_impl) {
        return 0;
    }
    std::lock_guard<std::mutex> lock(m_impl->m_mutex);
    return m_impl->m_handlers.size();
}

} // namespace app
} // namespace cppui
