// filepath: include/ui/core/LifetimeToken.hpp
/**
 * @file LifetimeToken.hpp
 * @brief Lightweight thread-safe lifetime token for preventing Use-After-Free in
 *        asynchronous callbacks, dispatchers, timers, and reactive signal subscriptions.
 *        輕量級執行緒安全生命週期權杖 (LifetimeToken)，用於防範非同步回呼與訊號訂閱之 Use-After-Free。
 */

#pragma once

#include <atomic>
#include <memory>
#include <utility>
#include "compat/Compat.hpp"

namespace cppui {
namespace core {

/// <summary>
/// Lightweight thread-safe lifetime token backed by std::shared_ptr&lt;std::atomic&lt;bool&gt;&gt;.
/// Owning objects (such as UIElement or Form) call Invalidate() upon destruction so async
/// tasks, timers, and signal callbacks can verify IsAlive() before execution.
/// 輕量級執行緒安全生命週期權杖 (LifetimeToken)，底層由 std::shared_ptr&lt;std::atomic&lt;bool&gt;&gt; 實作。
/// 當所屬物件 (如 UIElement、Form) 解構時主動呼叫 Invalidate()，
/// 非同步任務、定時器或響應式信號於回呼前檢驗 IsAlive()，徹底杜絕 Use-After-Free 崩潰。
/// </summary>
class LifetimeToken {
public:
    /// <summary>
    /// Default constructor creating an empty token not associated with any lifetime.
    /// 預設建構子，建立空權杖 (未關聯任何生命週期)。
    /// </summary>
    LifetimeToken() noexcept = default;

    /// <summary>
    /// Constructs a token from an existing shared atomic boolean handle.
    /// 以現有原子旗標共享指標建構權杖。
    /// </summary>
    /// <param name="alive">Shared pointer holding the alive flag. / 持有存活狀態之 atomic bool 共享指標。</param>
    explicit LifetimeToken(std::shared_ptr<std::atomic<bool>> alive) noexcept
        : m_alive(std::move(alive)) {}

    /// <summary>
    /// Checks whether the associated object is still alive.
    /// 檢查所關聯之物件是否仍處於存活狀態。
    /// </summary>
    /// <returns>True if alive; false if invalid or destroyed. / 若關聯物件存活回傳 true；若無效或已銷毀則回傳 false。</returns>
    COMPAT_NODISCARD auto IsAlive() const noexcept -> bool {
        return m_alive && m_alive->load(std::memory_order_acquire);
    }

    /// <summary>
    /// Boolean conversion operator, equivalent to IsAlive().
    /// 布林運算子，等同於 IsAlive()。
    /// </summary>
    /// <returns>True if alive. / 若存活回傳 true。</returns>
    COMPAT_NODISCARD explicit operator bool() const noexcept {
        return IsAlive();
    }

    /// <summary>
    /// Invalidates the current token, marking the associated object as destroyed.
    /// 使當前權杖失效 (標記為已銷毀)。
    /// </summary>
    auto Invalidate() noexcept -> void {
        if (m_alive) {
            m_alive->store(false, std::memory_order_release);
        }
    }

    /// <summary>
    /// Checks whether the token holds a valid lifetime handle regardless of alive state.
    /// 檢查當前權杖是否關聯了有效的生命週期控制代碼 (不論其是否存活)。
    /// </summary>
    /// <returns>True if a non-null handle is held. / 若持有有效控制代碼回傳 true。</returns>
    COMPAT_NODISCARD auto HasHandle() const noexcept -> bool {
        return m_alive != nullptr;
    }

    /// <summary>
    /// Returns the underlying shared pointer handle.
    /// 取得底層共享指標控制代碼。
    /// </summary>
    /// <returns>Const reference to the underlying std::shared_ptr. / 底層 std::shared_ptr 常數參考。</returns>
    COMPAT_NODISCARD auto GetHandle() const noexcept -> const std::shared_ptr<std::atomic<bool>>& {
        return m_alive;
    }

    /// <summary>
    /// Static factory method creating a new token initialized to alive (true).
    /// 靜態工廠方法：建立初始狀態為存活 (true) 之全新權杖。
    /// </summary>
    /// <returns>A newly created LifetimeToken instance. / 全新 LifetimeToken 實例。</returns>
    COMPAT_NODISCARD static auto Create() -> LifetimeToken {
        return LifetimeToken(std::make_shared<std::atomic<bool>>(true));
    }

private:
    // Shared atomic flag tracking object liveness / 追蹤物件存活狀態之共享原子旗標
    std::shared_ptr<std::atomic<bool>> m_alive;
};

} // namespace core
} // namespace cppui
