// filepath: include/ui/pal/PlatformWindowFactory.hpp
/**
 * @file PlatformWindowFactory.hpp
 * @brief Declares the factory class for creating platform-specific native or generic headless windows.
 *        宣告負責建立特定平台原生視窗或通用無頭視窗之工廠類別。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Cross-platform window factory responsible for instantiating native or generic virtual windows.
/// 跨平台視窗工廠 (PlatformWindowFactory)，負責根據作業系統環境與配置建立對應的原生視窗或通用虛擬視窗。
/// </summary>
class PlatformWindowFactory {
public:
    /// <summary>
    /// Creates the optimal native window for the current operating system, falling back gracefully where applicable.
    /// 依據當前作業系統建立最適的原生視窗實例 (Windows 上為 Win32，Linux 依序嘗試 Wayland/X11，其他系統為 Generic)。
    /// </summary>
    /// <param name="desc">Window creation descriptor; width and height must be greater than zero. / 視窗建構描述符，寬高必須大於 0。</param>
    /// <returns>Shared pointer to the created window instance. / 已建立之視窗實例智慧指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown when desc.width or desc.height is zero. / 當 desc.width 或 desc.height 為 0 時擲出。</exception>
    COMPAT_NODISCARD static auto Create(const WindowDesc& desc = WindowDesc{}) -> std::shared_ptr<IPlatformWindow>;

    /// <summary>
    /// Explicitly creates a pure C++ cross-platform generic window for headless CI, unit tests, and offscreen rendering.
    /// 明確建立純 C++ 跨平台通用視窗 (適用於 Headless CI、單元測試、無顯卡環境)。
    /// </summary>
    /// <param name="desc">Window creation descriptor; width and height must be greater than zero. / 視窗建構描述符，寬高必須大於 0。</param>
    /// <returns>Shared pointer to the created generic window instance. / 已建立之視窗實例智慧指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown when desc.width or desc.height is zero. / 當 desc.width 或 desc.height 為 0 時擲出。</exception>
    COMPAT_NODISCARD static auto CreateGeneric(const WindowDesc& desc = WindowDesc{}) -> std::shared_ptr<IPlatformWindow>;

    /// <summary>
    /// Explicitly creates a Linux X11 native window.
    /// 明確建立 Linux X11 原生實體視窗 (適用於 WSLg、Linux 桌面環境)。
    /// </summary>
    /// <param name="desc">Window creation descriptor; width and height must be greater than zero. / 視窗建構描述符，寬高必須大於 0。</param>
    /// <returns>Shared pointer to the created X11 window instance. / 已建立之 X11 視窗實例智慧指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown when desc.width or desc.height is zero. / 當 desc.width 或 desc.height 為 0 時擲出。</exception>
    /// <exception cref="std::runtime_error">Thrown when X11 support is not compiled or DISPLAY connection fails. / 當 X11 支援未編譯或無法連接 DISPLAY 時擲出。</exception>
    COMPAT_NODISCARD static auto CreateX11(const WindowDesc& desc = WindowDesc{}) -> std::shared_ptr<IPlatformWindow>;

    /// <summary>
    /// Explicitly creates a Linux Wayland native window.
    /// 明確建立 Linux Wayland 原生實體視窗 (適用於 GNOME、KDE 現代 Linux 桌面環境)。
    /// </summary>
    /// <param name="desc">Window creation descriptor; width and height must be greater than zero. / 視窗建構描述符，寬高必須大於 0。</param>
    /// <returns>Shared pointer to the created Wayland window instance. / 已建立之 Wayland 視窗實例智慧指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown when desc.width or desc.height is zero. / 當 desc.width 或 desc.height 為 0 時擲出。</exception>
    /// <exception cref="std::runtime_error">Thrown when Wayland support is not compiled or WAYLAND_DISPLAY connection fails. / 當 Wayland 支援未編譯或無法連接 WAYLAND_DISPLAY 時擲出。</exception>
    COMPAT_NODISCARD static auto CreateWayland(const WindowDesc& desc = WindowDesc{}) -> std::shared_ptr<IPlatformWindow>;
};

} // namespace pal
} // namespace cppui
