// filepath: src/pal/x11/ClipboardX11.cpp
/**
 * @file ClipboardX11.cpp
 * @brief Implements the Linux X11 native clipboard using X11 Selection protocol with memory fallback.
 *        實作 Linux X11 原生剪貼簿，支援 X11 Selection 協定與無頭環境記憶體快取備援。
 */

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11

#include "src/pal/x11/ClipboardX11.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

namespace cppui {
namespace pal {
namespace x11 {

ClipboardX11::ClipboardX11() = default;

ClipboardX11::~ClipboardX11() {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_display) {
        if (m_ownsWindow && m_window) {
            XDestroyWindow(m_display, m_window);
            m_window = 0;
        }
        if (m_ownsDisplay) {
            XCloseDisplay(m_display);
        }
        m_display = nullptr;
    }
}

auto ClipboardX11::SetConnection(Display* const display, const Window window) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (!display || !window) {
        return;
    }

    if (m_display && m_ownsDisplay && m_display != display) {
        if (m_ownsWindow && m_window) {
            XDestroyWindow(m_display, m_window);
        }
        XCloseDisplay(m_display);
    }

    m_display = display;
    m_window = window;
    m_ownsDisplay = false;
    m_ownsWindow = false;

    m_clipboardAtom = XInternAtom(m_display, "CLIPBOARD", False);
    m_utf8StringAtom = XInternAtom(m_display, "UTF8_STRING", False);
    m_targetsAtom = XInternAtom(m_display, "TARGETS", False);
    m_propertyAtom = XInternAtom(m_display, "CPPUI_CLIPBOARD_PROP", False);

    if (m_ownsClipboard) {
        XSetSelectionOwner(m_display, m_clipboardAtom, m_window, CurrentTime);
        XFlush(m_display);
    }

    m_isInitialized = true;
}

auto ClipboardX11::ResetConnection(Display* const display) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_display == display && !m_ownsDisplay) {
        m_display = nullptr;
        m_window = 0;
        m_isInitialized = false;
    }
}

auto ClipboardX11::EnsureInitialized() -> void {
    if (m_isInitialized && m_display && m_window) {
        return;
    }
    m_isInitialized = true;

    if (!m_display) {
        m_display = XOpenDisplay(nullptr);
        if (!m_display) {
            // Fall back to in-memory cache when no X11 Display is available (e.g., headless CI)
            // 無可用 X11 Display (如純無頭 CI 測試環境)，退回純記憶體快取
            return;
        }
        m_ownsDisplay = true;
    }

    m_clipboardAtom = XInternAtom(m_display, "CLIPBOARD", False);
    m_utf8StringAtom = XInternAtom(m_display, "UTF8_STRING", False);
    m_targetsAtom = XInternAtom(m_display, "TARGETS", False);
    m_propertyAtom = XInternAtom(m_display, "CPPUI_CLIPBOARD_PROP", False);

    if (!m_window) {
        const Window root = DefaultRootWindow(m_display);
        m_window = XCreateSimpleWindow(m_display, root, -10, -10, 1, 1, 0, 0, 0);
        m_ownsWindow = true;
        XSelectInput(m_display, m_window, PropertyChangeMask);
        XFlush(m_display);
    }
}

auto ClipboardX11::HandleSelectionRequest(const XSelectionRequestEvent& req) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_display) {
        return;
    }

    XSelectionEvent response = {};
    response.type = SelectionNotify;
    response.display = req.display;
    response.requestor = req.requestor;
    response.selection = req.selection;
    response.target = req.target;
    response.time = req.time;
    response.property = 0; // None (reject by default) / None (預設拒絕)

    if (req.target == m_targetsAtom) {
        Atom supportedTargets[3] = { m_targetsAtom, m_utf8StringAtom, XA_STRING };
        XChangeProperty(
            m_display,
            req.requestor,
            req.property,
            XA_ATOM,
            32,
            PropModeReplace,
            reinterpret_cast<const unsigned char*>(supportedTargets),
            3
        );
        response.property = req.property;
    } else if (req.target == m_utf8StringAtom || req.target == XA_STRING) {
        XChangeProperty(
            m_display,
            req.requestor,
            req.property,
            req.target,
            8,
            PropModeReplace,
            reinterpret_cast<const unsigned char*>(m_localText.data()),
            static_cast<int>(m_localText.size())
        );
        response.property = req.property;
    }

    XSendEvent(m_display, req.requestor, False, 0, reinterpret_cast<XEvent*>(&response));
    XFlush(m_display);
}

auto ClipboardX11::HandleSelectionClear([[maybe_unused]] const XSelectionClearEvent& clr) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_ownsClipboard = false;
}

auto ClipboardX11::HandleSelectionNotify([[maybe_unused]] const XSelectionEvent& notify) -> void {
}

auto ClipboardX11::ProcessPendingEvents() const -> void {
    if (!m_display || !m_window) {
        return;
    }

    while (XPending(m_display) > 0) {
        XEvent event;
        XNextEvent(m_display, &event);

        if (event.type == SelectionRequest) {
            const_cast<ClipboardX11*>(this)->HandleSelectionRequest(event.xselectionrequest);
        } else if (event.type == SelectionClear) {
            const_cast<ClipboardX11*>(this)->HandleSelectionClear(event.xselectionclear);
        } else if (event.type == SelectionNotify) {
            const_cast<ClipboardX11*>(this)->HandleSelectionNotify(event.xselection);
        }
    }
}

auto ClipboardX11::ContainsText() const -> bool {
    const std::lock_guard<std::mutex> lock(m_mutex);
    const_cast<ClipboardX11*>(this)->EnsureInitialized();

    if (!m_display || !m_window) {
        return !m_localText.empty();
    }

    ProcessPendingEvents();

    const Window owner = XGetSelectionOwner(m_display, m_clipboardAtom);
    if (owner == 0) {
        return false;
    }
    if (owner == m_window) {
        return !m_localText.empty();
    }
    return true;
}

auto ClipboardX11::GetText() const -> std::string {
    const std::lock_guard<std::mutex> lock(m_mutex);
    const_cast<ClipboardX11*>(this)->EnsureInitialized();

    if (!m_display || !m_window) {
        return m_localText;
    }

    ProcessPendingEvents();

    const Window owner = XGetSelectionOwner(m_display, m_clipboardAtom);
    if (owner == 0) {
        return std::string();
    }
    if (owner == m_window && m_ownsClipboard) {
        return m_localText;
    }

    // Request conversion to UTF8_STRING from the selection owner
    // 向選取項擁有者請求轉換為 UTF8_STRING
    XConvertSelection(m_display, m_clipboardAtom, m_utf8StringAtom, m_propertyAtom, m_window, CurrentTime);
    XFlush(m_display);

    const auto startTime = std::chrono::steady_clock::now();
    constexpr auto timeout = std::chrono::milliseconds(200);

    while (std::chrono::steady_clock::now() - startTime < timeout) {
        XEvent event;
        if (XCheckTypedWindowEvent(m_display, m_window, SelectionNotify, &event)) {
            if (event.xselection.property == 0) {
                break;
            }

            Atom actualType = 0;
            int actualFormat = 0; // XGetWindowProperty C ABI / X11 C ABI 參數
            unsigned long nitems = 0; // XGetWindowProperty C ABI / X11 C ABI 參數
            unsigned long bytesAfter = 0; // XGetWindowProperty C ABI / X11 C ABI 參數
            unsigned char* propData = nullptr;

            XGetWindowProperty(
                m_display,
                m_window,
                m_propertyAtom,
                0,
                1024 * 1024,
                False,
                AnyPropertyType,
                &actualType,
                &actualFormat,
                &nitems,
                &bytesAfter,
                &propData
            );

            if (propData) {
                std::string result(reinterpret_cast<char*>(propData), static_cast<std::size_t>(nitems));
                XFree(propData);
                XDeleteProperty(m_display, m_window, m_propertyAtom);
                return result;
            }
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    return m_localText;
}

auto ClipboardX11::SetText(const compat::string_view text) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    EnsureInitialized();

    m_localText.assign(text.data(), text.size());

    if (!m_display || !m_window) {
        return;
    }

    XSetSelectionOwner(m_display, m_clipboardAtom, m_window, CurrentTime);
    XFlush(m_display);
    m_ownsClipboard = true;
}

auto ClipboardX11::Clear() -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    EnsureInitialized();

    m_localText.clear();

    if (m_display && m_window && m_ownsClipboard) {
        XSetSelectionOwner(m_display, m_clipboardAtom, 0, CurrentTime);
        XFlush(m_display);
        m_ownsClipboard = false;
    }
}

} // namespace x11
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_X11
