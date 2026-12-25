// filepath: src/pal/x11/PlatformWindowX11.cpp
/**
 * @file PlatformWindowX11.cpp
 * @brief Implements the Linux X11 native platform window with event loop, DPI probing, and framebuffer blitting.
 *        實作 Linux X11 原生平台視窗，包含事件迴圈、DPI 探測與幀緩衝區繪製。
 */

#include "PlatformWindowX11.hpp"
#include "ClipboardX11.hpp"

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <poll.h>
#include <stdexcept>
#include <unistd.h>

namespace cppui {
namespace pal {
namespace x11 {

PlatformWindowX11::PlatformWindowX11(const WindowDesc& desc)
    : m_isClosed(false)
    , m_isVisible(false)
    , m_pendingRedraw(false)
    , m_dpiScale(1.0f)
    , m_width(desc.width)
    , m_height(desc.height)
    , m_title(desc.title.data(), desc.title.size()) {
    if (desc.width == 0 || desc.height == 0) {
        throw std::invalid_argument("PlatformWindowX11: Window dimensions must be greater than zero.");
    }

    m_display = XOpenDisplay(nullptr);
    if (!m_display) {
        throw std::runtime_error("PlatformWindowX11: Failed to open X11 Display. Please verify DISPLAY environment variable.");
    }

    m_screen = DefaultScreen(m_display);
    const Window root = RootWindow(m_display, m_screen);
    m_visual = DefaultVisual(m_display, m_screen);
    m_depth = DefaultDepth(m_display, m_screen);

    XSetWindowAttributes swa = {};
    swa.background_pixel = BlackPixel(m_display, m_screen);
    swa.event_mask = ExposureMask | StructureNotifyMask
                   | KeyPressMask | KeyReleaseMask
                   | ButtonPressMask | ButtonReleaseMask
                   | PointerMotionMask | EnterWindowMask | LeaveWindowMask
                   | FocusChangeMask;

    m_window = XCreateWindow(
        m_display, root,
        0, 0, m_width, m_height,
        0, m_depth, InputOutput, m_visual,
        CWBackPixel | CWEventMask, &swa
    );

    if (!m_window) {
        XCloseDisplay(m_display);
        m_display = nullptr;
        throw std::runtime_error("PlatformWindowX11: Failed to create X11 Window.");
    }

    m_gc = XCreateGC(m_display, m_window, 0, nullptr);
    if (!m_gc) {
        XDestroyWindow(m_display, m_window);
        m_window = 0;
        XCloseDisplay(m_display);
        m_display = nullptr;
        throw std::runtime_error("PlatformWindowX11: Failed to create X11 GC.");
    }

    m_wmDeleteWindow = XInternAtom(m_display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(m_display, m_window, &m_wmDeleteWindow, 1);

    m_netWmName = XInternAtom(m_display, "_NET_WM_NAME", False);
    m_utf8String = XInternAtom(m_display, "UTF8_STRING", False);

    // Initialize cross-thread wake-up self-pipe / 初始化跨執行緒喚醒 Self-Pipe
    if (pipe(m_wakePipe) == 0) {
        fcntl(m_wakePipe[0], F_SETFL, O_NONBLOCK);
        fcntl(m_wakePipe[1], F_SETFL, O_NONBLOCK);
    }

    QueryDpiScale();
    SetTitle(desc.title);

    // Share X11 Display and Window connection with ClipboardX11
    // 共享 X11 Display 與 Window 連線至 ClipboardX11
    if (auto* const clipboard = dynamic_cast<ClipboardX11*>(GetClipboard())) {
        clipboard->SetConnection(m_display, m_window);
    }

    if (desc.visible) {
        Show();
    }
}

PlatformWindowX11::~PlatformWindowX11() {
    if (auto* const clipboard = dynamic_cast<ClipboardX11*>(GetClipboard())) {
        clipboard->ResetConnection(m_display);
    }

    if (m_wakePipe[0] != -1) {
        close(m_wakePipe[0]);
        m_wakePipe[0] = -1;
    }
    if (m_wakePipe[1] != -1) {
        close(m_wakePipe[1]);
        m_wakePipe[1] = -1;
    }

    if (m_display) {
        if (m_gc) {
            XFreeGC(m_display, m_gc);
            m_gc = nullptr;
        }
        if (m_window) {
            XDestroyWindow(m_display, m_window);
            m_window = 0;
        }
        XCloseDisplay(m_display);
        m_display = nullptr;
    }
}

auto PlatformWindowX11::GetClipboard() const noexcept -> IClipboard* {
    return Clipboard::GetCurrent();
}

auto PlatformWindowX11::Show() -> void {
    if (!m_display || m_isClosed) {
        return;
    }
    m_isVisible = true;
    XMapRaised(m_display, m_window);
    XFlush(m_display);
    RequestRedraw();
}

auto PlatformWindowX11::Hide() -> void {
    if (!m_display || m_isClosed) {
        return;
    }
    m_isVisible = false;
    XUnmapWindow(m_display, m_window);
    XFlush(m_display);
}

auto PlatformWindowX11::Close() -> void {
    if (m_isClosed) {
        return;
    }
    m_isClosed = true;
    m_isVisible = false;
    if (m_display && m_window) {
        XUnmapWindow(m_display, m_window);
        XFlush(m_display);
    }
    DispatchEvent(RawInputEvent::MakeClose(GetCurrentTimestampMs()));
}

auto PlatformWindowX11::GetSize() const noexcept -> core::Size {
    return core::Size(static_cast<float>(m_width), static_cast<float>(m_height));
}

auto PlatformWindowX11::SetSize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (width == 0 || height == 0) {
        return;
    }
    m_width = width;
    m_height = height;
    if (m_display && m_window) {
        XResizeWindow(m_display, m_window, width, height);
        XFlush(m_display);
    }
    DispatchEvent(RawInputEvent::MakeResize(m_width, m_height, m_dpiScale, GetCurrentTimestampMs()));
    RequestRedraw();
}

auto PlatformWindowX11::GetFramebufferSize() const noexcept -> core::Size {
    return core::Size(static_cast<float>(m_width) * m_dpiScale, static_cast<float>(m_height) * m_dpiScale);
}

auto PlatformWindowX11::SetTitle(const compat::string_view title) -> void {
    m_title.assign(title.data(), title.size());
    if (!m_display || !m_window) {
        return;
    }

    XStoreName(m_display, m_window, m_title.c_str());
    if (m_netWmName && m_utf8String) {
        XChangeProperty(
            m_display, m_window, m_netWmName, m_utf8String, 8,
            PropModeReplace, reinterpret_cast<const unsigned char*>(m_title.c_str()),
            static_cast<int>(m_title.size())
        );
    }
    XFlush(m_display);
}

auto PlatformWindowX11::PollEvents() -> void {
    if (!m_display || m_isClosed) {
        return;
    }

    // Drain self-wake pipe buffer / 清空自喚醒 pipe 緩衝區
    if (m_wakePipe[0] != -1) {
        char buf[64];
        while (read(m_wakePipe[0], buf, sizeof(buf)) > 0) {}
    }

    while (XPending(m_display) > 0) {
        XEvent ev;
        XNextEvent(m_display, &ev);
        HandleXEvent(ev);
        if (m_isClosed) {
            break;
        }
    }

    if (m_pendingRedraw && !m_isClosed) {
        m_pendingRedraw = false;
        const auto paintCallback = m_paintCallback;
        if (paintCallback) {
            paintCallback();
        }
    }
}

auto PlatformWindowX11::WaitEvents(const std::int32_t timeoutMs) -> bool {
    if (!m_display || m_isClosed) {
        return false;
    }

    if (XPending(m_display) > 0 || m_pendingRedraw) {
        PollEvents();
        return true;
    }

    struct pollfd fds[2];
    fds[0].fd = ConnectionNumber(m_display);
    fds[0].events = POLLIN;
    fds[0].revents = 0;

    nfds_t nfds = 1;
    if (m_wakePipe[0] != -1) {
        fds[1].fd = m_wakePipe[0];
        fds[1].events = POLLIN;
        fds[1].revents = 0;
        nfds = 2;
    }

    const int ret = poll(fds, nfds, static_cast<int>(timeoutMs));
    if (ret > 0) {
        PollEvents();
        return true;
    }
    return false;
}

auto PlatformWindowX11::WakeUp() -> void {
    if (m_wakePipe[1] != -1) {
        const char sig = 1;
        [[maybe_unused]] const ssize_t written = write(m_wakePipe[1], &sig, 1);
    }
}

auto PlatformWindowX11::RequestRedraw() -> void {
    m_pendingRedraw = true;
    WakeUp();
}

auto PlatformWindowX11::PresentFramebuffer(
    const compat::span<const std::uint32_t> pixelBuffer,
    const std::uint32_t width,
    const std::uint32_t height
) -> void {
    if (!m_display || !m_window || !m_gc || pixelBuffer.empty() || width == 0 || height == 0) {
        return;
    }
    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    if (w > (std::numeric_limits<std::size_t>::max)() / h || pixelBuffer.size() < (w * h)) {
        return;
    }

    XImage* const img = XCreateImage(
        m_display,
        m_visual,
        static_cast<unsigned int>(m_depth),
        ZPixmap,
        0,
        const_cast<char*>(reinterpret_cast<const char*>(pixelBuffer.data())),
        width,
        height,
        32,
        0
    );

    if (img) {
        XPutImage(m_display, m_window, m_gc, img, 0, 0, 0, 0, width, height);
        // Prevent XDestroyImage from freeing caller-owned external pixel buffer
        // 避免 XDestroyImage 釋放非其分配之外部緩衝區
        img->data = nullptr;
        XDestroyImage(img);
        XFlush(m_display);
    }

    m_pendingRedraw = false;
}

auto PlatformWindowX11::HandleXEvent(const XEvent& event) -> void {
    const std::uint64_t ts = GetCurrentTimestampMs();

    switch (event.type) {
        case ConfigureNotify: {
            if (event.xconfigure.width > 0 && event.xconfigure.height > 0) {
                if (event.xconfigure.width != static_cast<int>(m_width) ||
                    event.xconfigure.height != static_cast<int>(m_height)) {
                    m_width = static_cast<std::uint32_t>(event.xconfigure.width);
                    m_height = static_cast<std::uint32_t>(event.xconfigure.height);
                    DispatchEvent(RawInputEvent::MakeResize(m_width, m_height, m_dpiScale, ts));
                    RequestRedraw();
                }
            }
            break;
        }

        case Expose: {
            if (event.xexpose.count == 0) {
                RequestRedraw();
            }
            break;
        }

        case MotionNotify: {
            const core::Point physPt(static_cast<float>(event.xmotion.x), static_cast<float>(event.xmotion.y));
            const core::Point logPt = m_coordTransform.ToLogical(physPt);
            const KeyModifiers mods = ConvertModifiers(event.xmotion.state);
            DispatchEvent(RawInputEvent::MakeMouseMove(physPt, physPt, logPt, mods, ts));
            break;
        }

        case ButtonPress: {
            const core::Point physPt(static_cast<float>(event.xbutton.x), static_cast<float>(event.xbutton.y));
            const core::Point logPt = m_coordTransform.ToLogical(physPt);
            const KeyModifiers mods = ConvertModifiers(event.xbutton.state);

            if (event.xbutton.button == 1) {
                DispatchEvent(RawInputEvent::MakeMouseDown(physPt, physPt, logPt, RawMouseButton::Left, 1, mods, ts));
            } else if (event.xbutton.button == 2) {
                DispatchEvent(RawInputEvent::MakeMouseDown(physPt, physPt, logPt, RawMouseButton::Middle, 1, mods, ts));
            } else if (event.xbutton.button == 3) {
                DispatchEvent(RawInputEvent::MakeMouseDown(physPt, physPt, logPt, RawMouseButton::Right, 1, mods, ts));
            } else if (event.xbutton.button == 4) {
                DispatchEvent(RawInputEvent::MakeMouseWheel(physPt, physPt, logPt, 120, 0, mods, ts));
            } else if (event.xbutton.button == 5) {
                DispatchEvent(RawInputEvent::MakeMouseWheel(physPt, physPt, logPt, -120, 0, mods, ts));
            }
            break;
        }

        case ButtonRelease: {
            const core::Point physPt(static_cast<float>(event.xbutton.x), static_cast<float>(event.xbutton.y));
            const core::Point logPt = m_coordTransform.ToLogical(physPt);
            const KeyModifiers mods = ConvertModifiers(event.xbutton.state);

            if (event.xbutton.button == 1) {
                DispatchEvent(RawInputEvent::MakeMouseUp(physPt, physPt, logPt, RawMouseButton::Left, mods, ts));
            } else if (event.xbutton.button == 2) {
                DispatchEvent(RawInputEvent::MakeMouseUp(physPt, physPt, logPt, RawMouseButton::Middle, mods, ts));
            } else if (event.xbutton.button == 3) {
                DispatchEvent(RawInputEvent::MakeMouseUp(physPt, physPt, logPt, RawMouseButton::Right, mods, ts));
            }
            break;
        }

        case KeyPress: {
            char textBuf[32] = {};
            KeySym keysym = 0;
            XComposeStatus compose = {};
            XLookupString(const_cast<XKeyEvent*>(&event.xkey), textBuf, sizeof(textBuf) - 1, &keysym, &compose);
            const std::uint32_t vk = static_cast<std::uint32_t>(keysym);
            const KeyModifiers mods = ConvertModifiers(event.xkey.state);

            RawInputEvent downEvt;
            downEvt.type = RawEventType::KeyDown;
            downEvt.timestampMs = ts;
            downEvt.modifiers = mods;
            downEvt.key.virtualKey = vk;
            downEvt.key.scanCode = static_cast<std::uint32_t>(event.xkey.keycode);
            downEvt.key.isRepeat = false;
            DispatchEvent(downEvt);

            if (textBuf[0] != '\0') {
                RawInputEvent textEvt;
                textEvt.type = RawEventType::TextInput;
                textEvt.timestampMs = ts;
                textEvt.text.codepoint = static_cast<std::uint8_t>(textBuf[0]);
                DispatchEvent(textEvt);
            }
            break;
        }

        case KeyRelease: {
            const KeySym keysym = XLookupKeysym(const_cast<XKeyEvent*>(&event.xkey), 0);
            const std::uint32_t vk = static_cast<std::uint32_t>(keysym);
            const KeyModifiers mods = ConvertModifiers(event.xkey.state);

            RawInputEvent upEvt;
            upEvt.type = RawEventType::KeyUp;
            upEvt.timestampMs = ts;
            upEvt.modifiers = mods;
            upEvt.key.virtualKey = vk;
            upEvt.key.scanCode = static_cast<std::uint32_t>(event.xkey.keycode);
            DispatchEvent(upEvt);
            break;
        }

        case ClientMessage: {
            if (static_cast<Atom>(event.xclient.data.l[0]) == m_wmDeleteWindow) {
                Close();
            }
            break;
        }

        case FocusIn: {
            RawInputEvent focusEvt;
            focusEvt.type = RawEventType::WindowFocusGained;
            focusEvt.timestampMs = ts;
            DispatchEvent(focusEvt);
            break;
        }

        case FocusOut: {
            RawInputEvent focusEvt;
            focusEvt.type = RawEventType::WindowFocusLost;
            focusEvt.timestampMs = ts;
            DispatchEvent(focusEvt);
            break;
        }

        case SelectionRequest: {
            if (auto* const clipboard = dynamic_cast<ClipboardX11*>(GetClipboard())) {
                clipboard->HandleSelectionRequest(event.xselectionrequest);
            }
            break;
        }

        case SelectionClear: {
            if (auto* const clipboard = dynamic_cast<ClipboardX11*>(GetClipboard())) {
                clipboard->HandleSelectionClear(event.xselectionclear);
            }
            break;
        }

        case SelectionNotify: {
            if (auto* const clipboard = dynamic_cast<ClipboardX11*>(GetClipboard())) {
                clipboard->HandleSelectionNotify(event.xselection);
            }
            break;
        }

        default:
            break;
    }
}

auto PlatformWindowX11::DispatchEvent(const RawInputEvent& event) -> void {
    const auto callback = m_eventCallback;
    if (callback) {
        callback(event);
    }
}

auto PlatformWindowX11::QueryDpiScale() -> void {
    if (!m_display) {
        m_dpiScale = 1.0f;
        m_coordTransform.SetDpiScale(1.0f);
        return;
    }

    float dpi = 96.0f;
    char* const resourceString = XResourceManagerString(m_display);
    if (resourceString) {
        XrmDatabase db = XrmGetStringDatabase(resourceString);
        if (db) {
            XrmValue value;
            char* type = nullptr;
            if (XrmGetResource(db, "Xft.dpi", "Xft.Dpi", &type, &value) && value.addr) {
                try {
                    dpi = std::stof(value.addr);
                } catch (...) {
                    dpi = 96.0f;
                }
            }
            XrmDestroyDatabase(db);
        }
    }

    m_dpiScale = std::max(1.0f, dpi / 96.0f);
    m_coordTransform.SetDpiScale(m_dpiScale);
}

auto PlatformWindowX11::ConvertModifiers(const std::uint32_t state) const noexcept -> KeyModifiers {
    KeyModifiers mods = KeyModifiers::None;
    if (state & ControlMask) {
        mods = mods | KeyModifiers::Control;
    }
    if (state & ShiftMask) {
        mods = mods | KeyModifiers::Shift;
    }
    if (state & Mod1Mask) {
        mods = mods | KeyModifiers::Alt;
    }
    if (state & Mod4Mask) {
        mods = mods | KeyModifiers::Meta;
    }
    if (state & LockMask) {
        mods = mods | KeyModifiers::CapsLock;
    }
    return mods;
}

auto PlatformWindowX11::GetCurrentTimestampMs() const noexcept -> std::uint64_t {
    const auto now = std::chrono::steady_clock::now();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()
    );
}

} // namespace x11
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_X11
