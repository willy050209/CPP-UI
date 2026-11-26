// filepath: src/pal/PlatformWindowFactory.cpp
/**
 * @file PlatformWindowFactory.cpp
 * @brief Implements PlatformWindowFactory with fail-fast dimension validation and backend selection.
 *        實作 PlatformWindowFactory，包含快速失敗尺寸驗證與各平台視窗後端選擇邏輯。
 */

#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/PlatformWindowGeneric.hpp"
#include <cstdlib>
#include <stdexcept>

#ifdef _WIN32
#include "win32/PlatformWindowWin32.hpp"
#endif

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
#include "x11/PlatformWindowX11.hpp"
#endif

#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND
#include "wayland/PlatformWindowWayland.hpp"
#endif

namespace cppui {
namespace pal {

auto PlatformWindowFactory::Create(const WindowDesc& desc) -> std::shared_ptr<IPlatformWindow> {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowFactory::Create: Window dimensions must be greater than zero.");
    }
#ifdef _WIN32
    return std::make_shared<win32::PlatformWindowWin32>(desc);
#else
#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND
    const char* const waylandDisplay = std::getenv("WAYLAND_DISPLAY");
    if (waylandDisplay && waylandDisplay[0] != '\0') {
        try {
            return std::make_shared<wayland::PlatformWindowWayland>(desc);
        } catch (...) {
            // Gracefully fall back to X11/Generic when Wayland connection fails
            // Wayland 連線失敗時優雅後退至 X11 或 Generic
        }
    }
#endif
#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
    const char* const displayEnv = std::getenv("DISPLAY");
    if (displayEnv && displayEnv[0] != '\0') {
        try {
            return std::make_shared<x11::PlatformWindowX11>(desc);
        } catch (...) {
            // Gracefully fall back to in-memory Generic window when X11 is unavailable
            // X11 連線失敗或無伺服器時優雅後退至純記憶體 Generic 視窗
        }
    }
#endif
    return std::make_shared<PlatformWindowGeneric>(desc);
#endif
}

auto PlatformWindowFactory::CreateGeneric(const WindowDesc& desc) -> std::shared_ptr<IPlatformWindow> {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowFactory::CreateGeneric: Window dimensions must be greater than zero.");
    }
    return std::make_shared<PlatformWindowGeneric>(desc);
}

auto PlatformWindowFactory::CreateX11([[maybe_unused]] const WindowDesc& desc) -> std::shared_ptr<IPlatformWindow> {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowFactory::CreateX11: Window dimensions must be greater than zero.");
    }
#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
    return std::make_shared<x11::PlatformWindowX11>(desc);
#else
    throw std::runtime_error("PlatformWindowFactory::CreateX11: X11 backend is not compiled in this build.");
#endif
}

auto PlatformWindowFactory::CreateWayland([[maybe_unused]] const WindowDesc& desc) -> std::shared_ptr<IPlatformWindow> {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowFactory::CreateWayland: Window dimensions must be greater than zero.");
    }
#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND
    return std::make_shared<wayland::PlatformWindowWayland>(desc);
#else
    throw std::runtime_error("PlatformWindowFactory::CreateWayland: Wayland backend is not compiled in this build.");
#endif
}

} // namespace pal
} // namespace cppui
