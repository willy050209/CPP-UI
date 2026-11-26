// filepath: include/ui/theme/ThemeManager.hpp
/**
 * @file ThemeManager.hpp
 * @brief Declares the central ThemeManager singleton hub for global theme dispatch and listener registration.
 *        Employs Pimpl with compat::propagate_const to guarantee deep constness and ABI stability.
 *        宣告全域主題管理器中樞 ThemeManager 單例，提供主題切換、事件分發與監聽器管理。
 *        採用結合 compat::propagate_const 之 Pimpl 慣用語法確保深常數性與 ABI 穩定性。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include "compat/Compat.hpp"
#include "Theme.hpp"

namespace cppui {
namespace theme {

/// <summary>
/// Central global theme manager singleton (ThemeManager) providing active theme caching, mode switching, and change event dispatch.
/// 全域主題管理器中樞 (ThemeManager)，提供進程唯一的設計主題快取、即時亮暗模式切換與全域主題變更事件分發。
/// </summary>
class ThemeManager {
public:
    // Callback delegate invoked when the active theme changes / 當作用中主題變更時觸發之回呼委派
    using ThemeChangedHandler = std::function<void(const Theme&)>;

    /// <summary>
    /// Retrieves the process-wide ThemeManager singleton instance.
    /// 取得全域 ThemeManager 單例實例。
    /// </summary>
    /// <returns>Reference to the ThemeManager singleton. / ThemeManager 單例引用。</returns>
    static auto Get() -> ThemeManager&;

    /// <summary>
    /// Gets a const reference to the currently active global theme.
    /// 取得當前全域啟用的主題實例常數引用。
    /// </summary>
    /// <returns>Const reference to the current Theme. / 當前 Theme 常數引用。</returns>
    COMPAT_NODISCARD auto GetCurrentTheme() const noexcept -> const Theme&;

    /// <summary>
    /// Sets and applies a global theme instance and broadcasts change notifications to all listeners.
    /// 設定並套用全域主題實例，並自動向所有已註冊監聽器廣播變更。
    /// </summary>
    /// <param name="theme">Theme instance to apply. / 欲設定的主題實例。</param>
    auto SetTheme(const Theme& theme) -> void;

    /// <summary>
    /// Switches the global theme quickly by ThemeMode (Dark, Light, HighContrast, or Custom).
    /// 依據模式快速切換全域主題 (Dark, Light, HighContrast 或 Custom)。
    /// </summary>
    /// <param name="mode">Target theme mode enumeration value. / 欲切換之主題模式列舉值。</param>
    auto SetThemeMode(ThemeMode mode) -> void;

    /// <summary>
    /// Registers a theme change notification callback handler.
    /// 註冊主題變更通知回呼函式。
    /// </summary>
    /// <param name="handler">Non-empty callback handler function. / 回呼處理常式，不可為空。</param>
    /// <returns>Unique registration identifier used for unregistration. / 該註冊項目之唯一識別碼 (ID)，可用於取消註冊。</returns>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto AddThemeChangedHandler(ThemeChangedHandler handler) -> std::size_t;

    /// <summary>
    /// Unregisters a previously registered theme change handler by its identifier.
    /// 依據識別碼取消已註冊之主題變更回呼。
    /// </summary>
    /// <param name="handlerId">Identifier returned by AddThemeChangedHandler. / 欲移除之識別碼。</param>
    auto RemoveThemeChangedHandler(std::size_t handlerId) -> void;

    /// <summary>
    /// Actively broadcasts a theme change notification with the current theme to all registered listeners.
    /// 主動向所有註冊之監聽器廣播當前主題變更通知。
    /// </summary>
    auto NotifyThemeChanged() -> void;

    ThemeManager(const ThemeManager&) = delete;
    auto operator=(const ThemeManager&) -> ThemeManager& = delete;
    ThemeManager(ThemeManager&&) = delete;
    auto operator=(ThemeManager&&) -> ThemeManager& = delete;

private:
    ThemeManager();
    ~ThemeManager();

    // Forward declaration of private implementation / 私有實作前置宣告
    struct Impl;
    // Deep-const Pimpl handle isolating theme state and listeners / 隔離主題狀態與監聽器列表之深常數 Pimpl 控制代碼
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace theme
} // namespace cppui
