// filepath: src/pal/wayland/PlatformWindowWayland.cpp
/**
 * @file PlatformWindowWayland.cpp
 * @brief Implements the Linux native Wayland platform window with xdg-shell and wl_shm presentation.
 *        實作 Linux 原生 Wayland 平台視窗，包含 xdg-shell 視窗管理與 wl_shm 幀緩衝區呈現。
 */

#include "PlatformWindowWayland.hpp"

#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <poll.h>
#include <stdexcept>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace cppui {
namespace pal {
namespace wayland {

namespace {

static auto WmBaseHandlePing(
    [[maybe_unused]] void* data,
    struct xdg_wm_base* const wmBase,
    const std::uint32_t serial
) -> void {
    xdg_wm_base_pong(wmBase, serial);
}

static const struct xdg_wm_base_listener s_wmBaseListener = {
    WmBaseHandlePing
};

static auto XdgSurfaceHandleConfigure(
    [[maybe_unused]] void* data,
    struct xdg_surface* const xdgSurface,
    const std::uint32_t serial
) -> void {
    xdg_surface_ack_configure(xdgSurface, serial);
}

static const struct xdg_surface_listener s_xdgSurfaceListener = {
    XdgSurfaceHandleConfigure
};

static auto XdgToplevelHandleConfigure(
    void* const data,
    [[maybe_unused]] struct xdg_toplevel* toplevel,
    const std::int32_t width,
    const std::int32_t height,
    [[maybe_unused]] struct wl_array* states
) -> void {
    auto* const self = static_cast<PlatformWindowWayland*>(data);
    if (self && width > 0 && height > 0) {
        self->SetSize(static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height));
    }
}

static auto XdgToplevelHandleClose(
    void* const data,
    [[maybe_unused]] struct xdg_toplevel* toplevel
) -> void {
    auto* const self = static_cast<PlatformWindowWayland*>(data);
    if (self) {
        self->Close();
    }
}

static const struct xdg_toplevel_listener s_xdgToplevelListener = {
    XdgToplevelHandleConfigure,
    XdgToplevelHandleClose,
    nullptr,
    nullptr
};

static auto RegistryHandleGlobal(
    void* const data,
    struct wl_registry* const registry,
    const std::uint32_t name,
    const char* const interface,
    [[maybe_unused]] std::uint32_t version
) -> void {
    auto* const self = static_cast<PlatformWindowWayland*>(data);
    if (self && interface) {
        self->OnRegistryGlobal(registry, name, interface);
    }
}

static auto RegistryHandleGlobalRemove(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_registry* registry,
    [[maybe_unused]] std::uint32_t name
) -> void {
}

static const struct wl_registry_listener s_registryListener = {
    RegistryHandleGlobal,
    RegistryHandleGlobalRemove
};

} // anonymous namespace

PlatformWindowWayland::PlatformWindowWayland(const WindowDesc& desc) {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowWayland: width and height must be > 0.");
    }
    m_width = desc.width;
    m_height = desc.height;
    m_title.assign(desc.title.data(), desc.title.size());

    InitWayland(desc);
}

PlatformWindowWayland::~PlatformWindowWayland() {
    CleanupWayland();
}

auto PlatformWindowWayland::OnRegistryGlobal(
    struct wl_registry* const registry,
    const std::uint32_t name,
    const char* const interface
) -> void {
    if (std::strcmp(interface, "wl_compositor") == 0) {
        m_compositor = static_cast<struct wl_compositor*>(
            wl_registry_bind(registry, name, &wl_surface_interface, 4)
        );
    } else if (std::strcmp(interface, "wl_shm") == 0) {
        m_shm = static_cast<struct wl_shm*>(
            wl_registry_bind(registry, name, &xdg_wm_base_interface, 1)
        );
    } else if (std::strcmp(interface, "xdg_wm_base") == 0) {
        m_wmBase = static_cast<struct xdg_wm_base*>(
            wl_registry_bind(registry, name, &xdg_wm_base_interface, 1)
        );
        xdg_wm_base_add_listener(m_wmBase, &s_wmBaseListener, this);
    } else if (std::strcmp(interface, "wl_seat") == 0) {
        m_seat = static_cast<struct wl_seat*>(
            wl_registry_bind(registry, name, &xdg_positioner_interface, 5)
        );
    }
}

auto PlatformWindowWayland::InitWayland(const WindowDesc& desc) -> void {
    m_display = wl_display_connect(nullptr);
    if (!m_display) {
        throw std::runtime_error("PlatformWindowWayland: Unable to connect to Wayland display.");
    }

    if (pipe(m_wakePipe) == 0) {
        const int flags = fcntl(m_wakePipe[0], F_GETFL, 0);
        fcntl(m_wakePipe[0], F_SETFL, flags | O_NONBLOCK);
    }

    m_registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(m_registry, &s_registryListener, this);
    wl_display_roundtrip(m_display);

    if (!m_compositor || !m_shm || !m_wmBase) {
        CleanupWayland();
        throw std::runtime_error("PlatformWindowWayland: Missing essential Wayland globals.");
    }

    m_surface = wl_compositor_create_surface(m_compositor);
    m_xdgSurface = xdg_wm_base_get_xdg_surface(m_wmBase, m_surface);
    xdg_surface_add_listener(m_xdgSurface, &s_xdgSurfaceListener, this);

    m_xdgToplevel = xdg_surface_get_toplevel(m_xdgSurface);
    xdg_toplevel_add_listener(m_xdgToplevel, &s_xdgToplevelListener, this);
    xdg_toplevel_set_title(m_xdgToplevel, m_title.c_str());
    xdg_toplevel_set_app_id(m_xdgToplevel, "cppui_application");

    wl_surface_commit(m_surface);
    wl_display_roundtrip(m_display);

    if (desc.visible) {
        Show();
    }
}

auto PlatformWindowWayland::CleanupWayland() -> void {
    for (std::size_t i = 0; i < 2; ++i) {
        DestroyShmBuffer(m_buffers[i]);
    }

    if (m_xdgToplevel) {
        xdg_toplevel_destroy(m_xdgToplevel);
        m_xdgToplevel = nullptr;
    }
    if (m_xdgSurface) {
        xdg_surface_destroy(m_xdgSurface);
        m_xdgSurface = nullptr;
    }
    if (m_surface) {
        wl_surface_destroy(m_surface);
        m_surface = nullptr;
    }
    if (m_wmBase) {
        xdg_wm_base_destroy(m_wmBase);
        m_wmBase = nullptr;
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
    if (m_display) {
        wl_display_disconnect(m_display);
        m_display = nullptr;
    }

    if (m_wakePipe[0] != -1) {
        close(m_wakePipe[0]);
        m_wakePipe[0] = -1;
    }
    if (m_wakePipe[1] != -1) {
        close(m_wakePipe[1]);
        m_wakePipe[1] = -1;
    }
}

auto PlatformWindowWayland::Show() -> void {
    if (m_isClosed) {
        return;
    }
    m_isVisible = true;
    RequestRedraw();
}

auto PlatformWindowWayland::Hide() -> void {
    m_isVisible = false;
}

auto PlatformWindowWayland::Close() -> void {
    if (m_isClosed) {
        return;
    }
    m_isClosed = true;
    m_isVisible = false;
    DispatchEvent(RawInputEvent::MakeClose(GetCurrentTimestampMs()));
}

auto PlatformWindowWayland::GetSize() const noexcept -> core::Size {
    return core::Size(static_cast<float>(m_width), static_cast<float>(m_height));
}

auto PlatformWindowWayland::SetSize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (width == 0 || height == 0) {
        return;
    }
    if (m_width != width || m_height != height) {
        m_width = width;
        m_height = height;
        RawInputEvent e;
        e.type = RawEventType::WindowResize;
        e.timestampMs = GetCurrentTimestampMs();
        e.window.width = width;
        e.window.height = height;
        DispatchEvent(e);
        RequestRedraw();
    }
}

auto PlatformWindowWayland::GetFramebufferSize() const noexcept -> core::Size {
    return core::Size(static_cast<float>(m_width), static_cast<float>(m_height));
}

auto PlatformWindowWayland::SetTitle(const compat::string_view title) -> void {
    m_title.assign(title.data(), title.size());
    if (m_xdgToplevel) {
        xdg_toplevel_set_title(m_xdgToplevel, m_title.c_str());
    }
}

auto PlatformWindowWayland::PollEvents() -> void {
    if (!m_display || m_isClosed) {
        return;
    }
    wl_display_dispatch_pending(m_display);
    wl_display_flush(m_display);
}

auto PlatformWindowWayland::WaitEvents(const std::int32_t timeoutMs) -> bool {
    if (!m_display || m_isClosed) {
        return false;
    }

    wl_display_flush(m_display);

    struct pollfd pfd[2];
    pfd[0].fd = wl_display_get_fd(m_display);
    pfd[0].events = POLLIN;
    pfd[0].revents = 0;

    pfd[1].fd = m_wakePipe[0];
    pfd[1].events = POLLIN;
    pfd[1].revents = 0;

    const int ret = poll(pfd, 2, static_cast<int>(timeoutMs));
    if (ret > 0) {
        if (pfd[0].revents & POLLIN) {
            wl_display_dispatch(m_display);
        }
        if (pfd[1].revents & POLLIN) {
            char dummy[64];
            while (read(m_wakePipe[0], dummy, sizeof(dummy)) > 0) {}
        }
        return true;
    }
    return false;
}

auto PlatformWindowWayland::WakeUp() -> void {
    if (m_wakePipe[1] != -1) {
        const char ch = 1;
        [[maybe_unused]] const ssize_t written = write(m_wakePipe[1], &ch, 1);
    }
}

auto PlatformWindowWayland::RequestRedraw() -> void {
    const auto paintCallback = m_paintCallback;
    if (paintCallback) {
        paintCallback();
    }
}

auto PlatformWindowWayland::CreateShmBuffer(
    ShmBuffer& shmBuf,
    const std::uint32_t width,
    const std::uint32_t height
) -> void {
    DestroyShmBuffer(shmBuf);

    const std::size_t stride = static_cast<std::size_t>(width) * 4;
    shmBuf.size = stride * height;

    char filename[] = "/tmp/cppui-shm-XXXXXX";
    shmBuf.fd = mkstemp(filename);
    if (shmBuf.fd < 0) {
        return;
    }
    unlink(filename);

    if (ftruncate(shmBuf.fd, static_cast<off_t>(shmBuf.size)) < 0) {
        close(shmBuf.fd);
        shmBuf.fd = -1;
        return;
    }

    shmBuf.data = mmap(nullptr, shmBuf.size, PROT_READ | PROT_WRITE, MAP_SHARED, shmBuf.fd, 0);
    if (shmBuf.data == MAP_FAILED) {
        shmBuf.data = nullptr;
        close(shmBuf.fd);
        shmBuf.fd = -1;
        return;
    }

    struct wl_shm_pool* const pool = wl_shm_create_pool(m_shm, shmBuf.fd, static_cast<std::int32_t>(shmBuf.size));
    shmBuf.buffer = wl_shm_pool_create_buffer(
        pool, 0, static_cast<std::int32_t>(width), static_cast<std::int32_t>(height),
        static_cast<std::int32_t>(stride), WL_SHM_FORMAT_ARGB8888
    );
    wl_shm_pool_destroy(pool);
}

auto PlatformWindowWayland::DestroyShmBuffer(ShmBuffer& shmBuf) -> void {
    if (shmBuf.buffer) {
        wl_buffer_destroy(shmBuf.buffer);
        shmBuf.buffer = nullptr;
    }
    if (shmBuf.data) {
        munmap(shmBuf.data, shmBuf.size);
        shmBuf.data = nullptr;
    }
    if (shmBuf.fd >= 0) {
        close(shmBuf.fd);
        shmBuf.fd = -1;
    }
    shmBuf.isBusy = false;
    shmBuf.size = 0;
}

auto PlatformWindowWayland::GetAvailableBuffer(
    const std::uint32_t width,
    const std::uint32_t height
) -> PlatformWindowWayland::ShmBuffer* {
    m_currentBufferIndex = (m_currentBufferIndex + 1) % 2;
    auto& buf = m_buffers[m_currentBufferIndex];

    const std::size_t neededSize = static_cast<std::size_t>(width) * height * 4;
    if (buf.size != neededSize || !buf.buffer) {
        CreateShmBuffer(buf, width, height);
    }
    return &buf;
}

auto PlatformWindowWayland::PresentFramebuffer(
    const compat::span<const std::uint32_t> pixelBuffer,
    const std::uint32_t width,
    const std::uint32_t height
) -> void {
    if (!m_surface || m_isClosed || pixelBuffer.empty() || width == 0 || height == 0) {
        return;
    }
    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    const std::size_t maxSize = (std::numeric_limits<std::size_t>::max)();
    if (w > maxSize / h) {
        return;
    }
    const std::size_t pixelCount = w * h;
    if (pixelCount > maxSize / sizeof(std::uint32_t) || pixelBuffer.size() < pixelCount) {
        return;
    }

    ShmBuffer* const shmBuf = GetAvailableBuffer(width, height);
    if (!shmBuf || !shmBuf->data || !shmBuf->buffer) {
        return;
    }

    std::memcpy(shmBuf->data, pixelBuffer.data(), pixelCount * sizeof(std::uint32_t));

    wl_surface_attach(m_surface, shmBuf->buffer, 0, 0);
    wl_surface_damage_buffer(m_surface, 0, 0, static_cast<std::int32_t>(width), static_cast<std::int32_t>(height));
    wl_surface_commit(m_surface);
    wl_display_flush(m_display);
}

auto PlatformWindowWayland::DispatchEvent(const RawInputEvent& event) -> void {
    const auto callback = m_eventCallback;
    if (callback) {
        callback(event);
    }
}

auto PlatformWindowWayland::GetCurrentTimestampMs() const noexcept -> std::uint64_t {
    const auto now = std::chrono::steady_clock::now();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()
    );
}

} // namespace wayland
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_WAYLAND
