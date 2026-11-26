// filepath: src/pal/wayland/ClipboardWayland.cpp
/**
 * @file ClipboardWayland.cpp
 * @brief Implements the Linux native Wayland clipboard using wl_data_device_manager protocol.
 *        實作 Linux 原生 Wayland 剪貼簿，使用 wl_data_device_manager 協定與記憶體備援機制。
 */

#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND

#include "src/pal/wayland/ClipboardWayland.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <vector>

namespace cppui {
namespace pal {
namespace wayland {

namespace {

static auto DataSourceTarget(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_source* source,
    [[maybe_unused]] const char* mime_type
) -> void {
}

static auto DataSourceSend(
    void* const data,
    [[maybe_unused]] struct wl_data_source* source,
    const char* const mime_type,
    const std::int32_t fd
) -> void {
    const auto* const clipboard = static_cast<ClipboardWayland*>(data);
    if (clipboard && mime_type) {
        if (std::strcmp(mime_type, "text/plain;charset=utf-8") == 0 ||
            std::strcmp(mime_type, "text/plain") == 0 ||
            std::strcmp(mime_type, "UTF8_STRING") == 0) {
            const auto& text = clipboard->GetCachedText();
            const std::size_t total = text.size();
            const char* const ptr = text.data();
            std::size_t written = 0;
            while (written < total) {
                const ssize_t ret = write(fd, ptr + written, total - written);
                if (ret <= 0) {
                    break;
                }
                written += static_cast<std::size_t>(ret);
            }
        }
    }
    close(fd);
}

static auto DataSourceCancelled(
    void* const data,
    [[maybe_unused]] struct wl_data_source* source
) -> void {
    auto* const clipboard = static_cast<ClipboardWayland*>(data);
    if (clipboard) {
        clipboard->OnDataSourceCancelled();
    }
}

static const struct wl_data_source_listener s_dataSourceListener = {
    DataSourceTarget,
    DataSourceSend,
    DataSourceCancelled
};

static auto DataOfferOffer(
    void* const data,
    [[maybe_unused]] struct wl_data_offer* offer,
    const char* const mime_type
) -> void {
    auto* const clipboard = static_cast<ClipboardWayland*>(data);
    if (clipboard && mime_type) {
        clipboard->OnOfferMimeType(mime_type);
    }
}

static auto DataOfferSourceActions(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_offer* offer,
    [[maybe_unused]] std::uint32_t source_actions
) -> void {
}

static auto DataOfferAction(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_offer* offer,
    [[maybe_unused]] std::uint32_t dnd_action
) -> void {
}

static const struct wl_data_offer_listener s_dataOfferListener = {
    DataOfferOffer,
    DataOfferSourceActions,
    DataOfferAction
};

static auto DataDeviceDataOffer(
    void* const data,
    [[maybe_unused]] struct wl_data_device* device,
    struct wl_data_offer* const id
) -> void {
    auto* const clipboard = static_cast<ClipboardWayland*>(data);
    if (clipboard && id) {
        clipboard->OnDataOffer(id);
    }
}

static auto DataDeviceEnter(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_device* device,
    [[maybe_unused]] std::uint32_t serial,
    [[maybe_unused]] struct wl_surface* surface,
    [[maybe_unused]] wl_fixed_t x,
    [[maybe_unused]] wl_fixed_t y,
    [[maybe_unused]] struct wl_data_offer* id
) -> void {
}

static auto DataDeviceLeave(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_device* device
) -> void {
}

static auto DataDeviceMotion(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_device* device,
    [[maybe_unused]] std::uint32_t time,
    [[maybe_unused]] wl_fixed_t x,
    [[maybe_unused]] wl_fixed_t y
) -> void {
}

static auto DataDeviceDrop(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_data_device* device
) -> void {
}

static auto DataDeviceSelection(
    void* const data,
    [[maybe_unused]] struct wl_data_device* device,
    struct wl_data_offer* const id
) -> void {
    auto* const clipboard = static_cast<ClipboardWayland*>(data);
    if (clipboard) {
        clipboard->OnSelection(id);
    }
}

static const struct wl_data_device_listener s_dataDeviceListener = {
    DataDeviceDataOffer,
    DataDeviceEnter,
    DataDeviceLeave,
    DataDeviceMotion,
    DataDeviceDrop,
    DataDeviceSelection
};

static auto RegistryHandleGlobal(
    void* const data,
    struct wl_registry* const registry,
    const std::uint32_t id,
    const char* const interface,
    [[maybe_unused]] std::uint32_t version
) -> void {
    auto* const cb = static_cast<ClipboardWayland*>(data);
    if (!cb) {
        return;
    }

    if (std::strcmp(interface, wl_data_device_manager_interface.name) == 0) {
        // Bind wl_data_device_manager (version 3) / 綁定 wl_data_device_manager (version 3)
        auto* const mgr = static_cast<struct wl_data_device_manager*>(
            wl_registry_bind(registry, id, &wl_data_device_manager_interface, 3)
        );
        cb->SetWaylandContext(nullptr, nullptr, mgr);
    } else if (std::strcmp(interface, wl_seat_interface.name) == 0) {
        auto* const seat = static_cast<struct wl_seat*>(
            wl_registry_bind(registry, id, &wl_seat_interface, 1)
        );
        cb->SetWaylandContext(nullptr, seat, nullptr);
    }
}

static auto RegistryHandleGlobalRemove(
    [[maybe_unused]] void* data,
    [[maybe_unused]] struct wl_registry* registry,
    [[maybe_unused]] std::uint32_t id
) -> void {
}

static const struct wl_registry_listener s_registryListener = {
    RegistryHandleGlobal,
    RegistryHandleGlobalRemove
};

} // anonymous namespace

ClipboardWayland::ClipboardWayland() = default;

ClipboardWayland::~ClipboardWayland() {
    CleanupWayland();
}

auto ClipboardWayland::CleanupWayland() -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);

    if (m_currentOffer) {
        wl_data_offer_destroy(m_currentOffer);
        m_currentOffer = nullptr;
    }
    if (m_dataSource) {
        wl_data_source_destroy(m_dataSource);
        m_dataSource = nullptr;
    }
    if (m_dataDevice) {
        wl_data_device_destroy(m_dataDevice);
        m_dataDevice = nullptr;
    }
    if (m_dataDeviceManager) {
        wl_data_device_manager_destroy(m_dataDeviceManager);
        m_dataDeviceManager = nullptr;
    }
    if (m_seat) {
        wl_seat_destroy(m_seat);
        m_seat = nullptr;
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
    if (m_ownsDisplay && m_display) {
        wl_display_disconnect(m_display);
        m_display = nullptr;
        m_ownsDisplay = false;
    }
}

auto ClipboardWayland::EnsureInitialized() -> void {
    if (m_isInitialized) {
        return;
    }
    m_isInitialized = true;

    if (!m_display) {
        m_display = wl_display_connect(nullptr);
        if (!m_display) {
            // Headless CI or no Wayland compositor: degrade gracefully to in-memory cache
            // 無頭 CI 或無 Wayland 伺服器，自動降級為純記憶體快取
            return;
        }
        m_ownsDisplay = true;

        m_registry = wl_display_get_registry(m_display);
        wl_registry_add_listener(m_registry, &s_registryListener, this);
        wl_display_roundtrip(m_display);
    }

    if (m_dataDeviceManager && m_seat && !m_dataDevice) {
        m_dataDevice = wl_data_device_manager_get_data_device(m_dataDeviceManager, m_seat);
        wl_data_device_add_listener(m_dataDevice, &s_dataDeviceListener, this);
        wl_display_roundtrip(m_display);
    }
}

auto ClipboardWayland::SetWaylandContext(
    struct wl_display* const display,
    struct wl_seat* const seat,
    struct wl_data_device_manager* const dataDeviceManager
) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (display) {
        if (m_ownsDisplay && m_display && m_display != display) {
            wl_display_disconnect(m_display);
            m_ownsDisplay = false;
        }
        m_display = display;
    }
    if (seat) {
        m_seat = seat;
    }
    if (dataDeviceManager) {
        m_dataDeviceManager = dataDeviceManager;
    }

    if (m_display && m_dataDeviceManager && m_seat && !m_dataDevice) {
        m_dataDevice = wl_data_device_manager_get_data_device(m_dataDeviceManager, m_seat);
        wl_data_device_add_listener(m_dataDevice, &s_dataDeviceListener, this);
        wl_display_flush(m_display);
    }
    m_isInitialized = true;
}

auto ClipboardWayland::ResetWaylandContext(struct wl_display* const display) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_display == display && !m_ownsDisplay) {
        if (m_currentOffer) {
            wl_data_offer_destroy(m_currentOffer);
            m_currentOffer = nullptr;
        }
        if (m_dataSource) {
            wl_data_source_destroy(m_dataSource);
            m_dataSource = nullptr;
        }
        if (m_dataDevice) {
            wl_data_device_destroy(m_dataDevice);
            m_dataDevice = nullptr;
        }
        m_display = nullptr;
        m_seat = nullptr;
        m_dataDeviceManager = nullptr;
        m_isInitialized = false;
    }
}

auto ClipboardWayland::OnDataSourceCancelled() noexcept -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_dataSource) {
        wl_data_source_destroy(m_dataSource);
        m_dataSource = nullptr;
    }
}

auto ClipboardWayland::OnDataOffer(struct wl_data_offer* const offer) noexcept -> void {
    wl_data_offer_add_listener(offer, &s_dataOfferListener, this);
}

auto ClipboardWayland::OnSelection(struct wl_data_offer* const offer) noexcept -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_currentOffer && m_currentOffer != offer) {
        wl_data_offer_destroy(m_currentOffer);
    }
    m_currentOffer = offer;
    m_offerHasText = false;
}

auto ClipboardWayland::OnOfferMimeType(const compat::string_view mimeType) noexcept -> void {
    if (mimeType == "text/plain;charset=utf-8" ||
        mimeType == "text/plain" ||
        mimeType == "UTF8_STRING") {
        m_offerHasText = true;
    }
}

auto ClipboardWayland::ContainsText() const -> bool {
    const std::lock_guard<std::mutex> lock(m_mutex);
    const_cast<ClipboardWayland*>(this)->EnsureInitialized();

    if (!m_display || !m_dataDevice) {
        return !m_localText.empty();
    }

    wl_display_dispatch_pending(m_display);

    if (m_dataSource) {
        return !m_localText.empty();
    }
    if (m_currentOffer) {
        return m_offerHasText;
    }
    return !m_localText.empty();
}

auto ClipboardWayland::GetText() const -> std::string {
    const std::lock_guard<std::mutex> lock(m_mutex);
    const_cast<ClipboardWayland*>(this)->EnsureInitialized();

    if (!m_display || !m_dataDevice) {
        return m_localText;
    }

    wl_display_dispatch_pending(m_display);

    if (m_dataSource) {
        return m_localText;
    }

    if (m_currentOffer && m_offerHasText) {
        int fds[2]; // POSIX pipe file descriptors / POSIX pipe 檔案描述符
        if (pipe(fds) == 0) {
            wl_data_offer_receive(m_currentOffer, "text/plain;charset=utf-8", fds[1]);
            close(fds[1]);
            wl_display_flush(m_display);

            struct pollfd pfd;
            pfd.fd = fds[0];
            pfd.events = POLLIN;
            pfd.revents = 0;

            std::string result;
            char buffer[1024];

            while (poll(&pfd, 1, 200) > 0) {
                const ssize_t bytes = read(fds[0], buffer, sizeof(buffer));
                if (bytes <= 0) {
                    break;
                }
                result.append(buffer, static_cast<std::size_t>(bytes));
            }
            close(fds[0]);

            if (!result.empty()) {
                m_localText = result;
                return result;
            }
        }
    }

    return m_localText;
}

auto ClipboardWayland::SetText(const compat::string_view text) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    EnsureInitialized();

    m_localText.assign(text.data(), text.size());

    if (!m_display || !m_dataDeviceManager || !m_dataDevice) {
        return;
    }

    if (m_dataSource) {
        wl_data_source_destroy(m_dataSource);
        m_dataSource = nullptr;
    }

    m_dataSource = wl_data_device_manager_create_data_source(m_dataDeviceManager);
    if (!m_dataSource) {
        return;
    }

    wl_data_source_add_listener(m_dataSource, &s_dataSourceListener, this);
    wl_data_source_offer(m_dataSource, "text/plain;charset=utf-8");
    wl_data_source_offer(m_dataSource, "text/plain");
    wl_data_source_offer(m_dataSource, "UTF8_STRING");

    wl_data_device_set_selection(m_dataDevice, m_dataSource, 0);
    wl_display_flush(m_display);
}

auto ClipboardWayland::Clear() -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    EnsureInitialized();

    m_localText.clear();

    if (m_display && m_dataDevice) {
        if (m_dataSource) {
            wl_data_source_destroy(m_dataSource);
            m_dataSource = nullptr;
        }
        wl_data_device_set_selection(m_dataDevice, nullptr, 0);
        wl_display_flush(m_display);
    }
}

} // namespace wayland
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_WAYLAND
