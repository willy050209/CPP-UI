// filepath: src/theme/ThemeManager.cpp
/**
 * @file ThemeManager.cpp
 * @brief Implements the ThemeManager singleton for global theme dispatch and listener management using modern Pimpl.
 *        實作 ThemeManager 單例之全域主題分發與監聽器管理，採用結合深常數傳播之現代 Pimpl 慣用語法。
 */

#include "ui/theme/ThemeManager.hpp"
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace theme {

/// <summary>
/// Private implementation state for ThemeManager.
/// ThemeManager 之私有實作狀態結構。
/// </summary>
struct ThemeManager::Impl final {
    // Active global theme instance / 當前啟用之全域主題實例
    Theme m_currentTheme;
    // Monotonically increasing listener ID counter / 單調遞增之監聽器識別碼計數器
    std::size_t m_nextHandlerId = 1;
    // Registered handler pairs (ID, callback) / 已註冊之監聽器配對 (ID, 回呼)
    std::vector<std::pair<std::size_t, ThemeChangedHandler>> m_handlers;

    /// <summary>
    /// Initializes the implementation with the default Dark theme.
    /// 以預設暗色主題初始化實作狀態。
    /// </summary>
    Impl() : m_currentTheme(Theme::Dark()) {}
};

auto ThemeManager::Get() -> ThemeManager& {
    static ThemeManager instance;
    return instance;
}

ThemeManager::ThemeManager()
    : m_impl(std::make_unique<Impl>()) {
}

ThemeManager::~ThemeManager() = default;

auto ThemeManager::GetCurrentTheme() const noexcept -> const Theme& {
    return m_impl->m_currentTheme;
}

auto ThemeManager::SetTheme(const Theme& theme) -> void {
    m_impl->m_currentTheme = theme;
    NotifyThemeChanged();
}

auto ThemeManager::SetThemeMode(const ThemeMode mode) -> void {
    switch (mode) {
        case ThemeMode::Dark:
            SetTheme(Theme::Dark());
            break;
        case ThemeMode::Light:
            SetTheme(Theme::Light());
            break;
        case ThemeMode::HighContrast:
            SetTheme(Theme::HighContrast());
            break;
        case ThemeMode::Custom:
            m_impl->m_currentTheme.SetMode(ThemeMode::Custom);
            NotifyThemeChanged();
            break;
    }
}

auto ThemeManager::AddThemeChangedHandler(ThemeChangedHandler handler) -> std::size_t {
    // Fail-fast check for null callback / 提早驗證回呼函式不可為空
    if (!handler) {
        throw std::invalid_argument("ThemeManager::AddThemeChangedHandler: handler cannot be null.");
    }
    const std::size_t id = m_impl->m_nextHandlerId++;
    m_impl->m_handlers.emplace_back(id, std::move(handler));
    return id;
}

auto ThemeManager::RemoveThemeChangedHandler(const std::size_t handlerId) -> void {
    // Declaratively erase matching handler entries by ID / 依識別碼以宣告式方法移除符合之監聽器項目
    auto& handlers = m_impl->m_handlers;
    handlers.erase(
        std::remove_if(
            handlers.begin(),
            handlers.end(),
            [handlerId](const std::pair<std::size_t, ThemeChangedHandler>& item) noexcept -> bool {
                return item.first == handlerId;
            }
        ),
        handlers.end()
    );
}

auto ThemeManager::NotifyThemeChanged() -> void {
    // Snapshot handlers before dispatching to prevent iterator invalidation on re-entrant unregistration
    // 分發前先複製監聽器快照，防止回呼期間取消註冊導致迭代器失效
    const auto handlersCopy = m_impl->m_handlers;
    for (const auto& item : handlersCopy) {
        if (item.second) {
            item.second(m_impl->m_currentTheme);
        }
    }
}

} // namespace theme
} // namespace cppui
