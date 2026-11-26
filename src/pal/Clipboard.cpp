// filepath: src/pal/Clipboard.cpp
/**
 * @file Clipboard.cpp
 * @brief Implements the global static Clipboard facade with platform backend delegation.
 *        實作全域靜態 Clipboard 門面，依據執行平台委派至對應剪貼簿後端。
 */

#include "ui/pal/IClipboard.hpp"
#include "generic/ClipboardGeneric.hpp"
#if defined(_WIN32) || defined(WIN32)
#include "win32/ClipboardWin32.hpp"
#elif defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND
#include "wayland/ClipboardWayland.hpp"
#elif defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
#include "x11/ClipboardX11.hpp"
#endif

namespace cppui {
namespace pal {

namespace {

/// <summary>
/// Returns the mutable singleton slot holding a custom clipboard override.
/// 取得儲存自訂剪貼簿覆寫實例的可變單例參考。
/// </summary>
/// <returns>Reference to the custom clipboard shared pointer. / 自訂剪貼簿智慧指標參考。</returns>
static auto GetCustomInstance() -> std::shared_ptr<IClipboard>& {
    static std::shared_ptr<IClipboard> s_custom;
    return s_custom;
}

/// <summary>
/// Returns the platform-default clipboard singleton instance.
/// 取得當前平台預設之剪貼簿單例實例。
/// </summary>
/// <returns>Shared pointer to the default clipboard instance. / 預設剪貼簿智慧指標。</returns>
static auto GetDefaultInstance() -> std::shared_ptr<IClipboard> {
#if defined(_WIN32) || defined(WIN32)
    static auto s_default = std::make_shared<ClipboardWin32>();
#elif defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND
    static auto s_default = std::make_shared<wayland::ClipboardWayland>();
#elif defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
    static auto s_default = std::make_shared<x11::ClipboardX11>();
#else
    static auto s_default = std::make_shared<ClipboardGeneric>();
#endif
    return s_default;
}

/// <summary>
/// Resolves the currently active clipboard backend (custom override takes precedence).
/// 解析目前作用中之剪貼簿後端（自訂覆寫實例優先）。
/// </summary>
/// <returns>Pointer to the active IClipboard instance. / 目前作用中之 IClipboard 指標。</returns>
static auto GetActiveClipboard() -> IClipboard* {
    const auto& custom = GetCustomInstance();
    if (custom) {
        return custom.get();
    }
    return GetDefaultInstance().get();
}

} // namespace

auto Clipboard::ContainsText() -> bool {
    const auto* const cb = GetActiveClipboard();
    return cb ? cb->ContainsText() : false;
}

auto Clipboard::GetText() -> std::string {
    const auto* const cb = GetActiveClipboard();
    return cb ? cb->GetText() : std::string();
}

auto Clipboard::SetText(const compat::string_view text) -> void {
    auto* const cb = GetActiveClipboard();
    if (cb) {
        cb->SetText(text);
    }
}

auto Clipboard::Clear() -> void {
    auto* const cb = GetActiveClipboard();
    if (cb) {
        cb->Clear();
    }
}

auto Clipboard::SetCustomClipboard(std::shared_ptr<IClipboard> customClipboard) -> void {
    GetCustomInstance() = std::move(customClipboard);
}

auto Clipboard::GetCurrent() -> IClipboard* {
    return GetActiveClipboard();
}

} // namespace pal
} // namespace cppui
