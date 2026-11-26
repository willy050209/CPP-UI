// filepath: src/pal/win32/PlatformWindowWin32.cpp
/**
 * @file PlatformWindowWin32.cpp
 * @brief Implements the native Win32 PlatformWindow for message dispatching,
 *        DPI awareness, IME composition, and DIB frame presentation.
 *        實作原生 Win32 平台視窗，負責訊息派發、DPI 感知、IME 組字與幀緩衝區呈現。
 */

#ifdef _WIN32

#include "PlatformWindowWin32.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <windowsx.h>
#include <shellscalingapi.h>
#include <imm.h>

namespace cppui {
namespace pal {
namespace win32 {

namespace {

// Registered Win32 window class name / 註冊的 Win32 視窗類別名稱
constexpr const wchar_t* WINDOW_CLASS_NAME = L"CPPUI_PlatformWindowClass";
// Custom message used to wake WaitEvents / 用於喚醒 WaitEvents 的自訂訊息
constexpr UINT WM_APP_DISPATCH = WM_APP + 101;
// Tracks whether the Win32 window class has been registered / 追蹤視窗類別是否已完成註冊
bool g_classRegistered = false;

/// <summary>
/// Enables Per-Monitor V2 DPI awareness once per process.
/// 每個行程執行一次以啟用 Per-Monitor V2 高 DPI 感知模式。
/// </summary>
static auto EnableHighDpiAwareness() -> void {
    static bool s_dpiConfigured = false;
    if (!s_dpiConfigured) {
        s_dpiConfigured = true;
        // Prefer Per-Monitor V2 DPI awareness / 優先嘗試 Per-Monitor V2
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
}

/// <summary>
/// Converts a UTF-8 string view to a UTF-16 std::wstring.
/// 將 UTF-8 字串視圖轉換為 UTF-16 寬字串。
/// </summary>
/// <param name="utf8Str">Input UTF-8 string view. / 輸入 UTF-8 字串視圖。</param>
/// <returns>Converted UTF-16 string. / 轉換後的 UTF-16 字串。</returns>
static auto Utf8ToUtf16(const compat::string_view utf8Str) -> std::wstring {
    if (utf8Str.empty()) {
        return L"";
    }
    const int len = MultiByteToWideChar(
        CP_UTF8, 0, utf8Str.data(), static_cast<int>(utf8Str.length()), nullptr, 0
    );
    if (len <= 0) {
        return L"";
    }
    std::wstring result(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, utf8Str.data(), static_cast<int>(utf8Str.length()), &result[0], len
    );
    return result;
}

/// <summary>
/// Converts a UTF-16 wide character span to a UTF-8 std::string.
/// 將 UTF-16 寬字元區間轉換為 UTF-8 字串。
/// </summary>
/// <param name="wideStr">Input UTF-16 span. / 輸入 UTF-16 區間。</param>
/// <returns>Converted UTF-8 string. / 轉換後的 UTF-8 字串。</returns>
static auto Utf16ToUtf8(const compat::span<const wchar_t> wideStr) -> std::string {
    if (wideStr.empty()) {
        return "";
    }
    const int len = WideCharToMultiByte(
        CP_UTF8, 0, wideStr.data(), static_cast<int>(wideStr.size()), nullptr, 0, nullptr, nullptr
    );
    if (len <= 0) {
        return "";
    }
    std::string result(static_cast<std::size_t>(len), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wideStr.data(), static_cast<int>(wideStr.size()), &result[0], len, nullptr, nullptr
    );
    return result;
}

} // namespace

PlatformWindowWin32::PlatformWindowWin32(const WindowDesc& desc)
    : m_width(desc.width), m_height(desc.height) {
    EnableHighDpiAwareness();

    const HINSTANCE hInstance = GetModuleHandleW(nullptr);

    if (!g_classRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        wc.lpfnWndProc = PlatformWindowWin32::WndProcThunk;
        wc.hInstance = hInstance;
        wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
        // Avoid white flash by letting the render backend paint the full surface
        // 避免 GDI 閃爍白屏，由後端完全覆蓋繪製
        wc.hbrBackground = nullptr;
        wc.lpszClassName = WINDOW_CLASS_NAME;

        RegisterClassExW(&wc);
        g_classRegistered = true;
    }

    DWORD style = WS_OVERLAPPEDWINDOW;
    if (!desc.resizable) {
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    if (!desc.decorated) {
        style = WS_POPUP;
    }

    // Probe initial system DPI and convert logical DIPs to physical pixels
    // 探測初始系統 DPI 並將邏輯 DIP 換算為物理像素
    UINT initDpi = 96;
    using PFN_GetDpiForSystem = UINT(WINAPI*)();
    const HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        const auto pfnGetDpiForSystem = reinterpret_cast<PFN_GetDpiForSystem>(
            GetProcAddress(hUser32, "GetDpiForSystem")
        );
        if (pfnGetDpiForSystem) {
            initDpi = pfnGetDpiForSystem();
        }
    }
    m_dpiScale = (initDpi > 0) ? (static_cast<float>(initDpi) / 96.0f) : 1.0f;
    m_coordTransform.SetDpiScale(m_dpiScale);

    const std::uint32_t physW = static_cast<std::uint32_t>(std::round(static_cast<float>(desc.width) * m_dpiScale));
    const std::uint32_t physH = static_cast<std::uint32_t>(std::round(static_cast<float>(desc.height) * m_dpiScale));
    m_width = physW;
    m_height = physH;

    // Compute outer window rectangle matching desired client physical dimensions
    // 計算符合客戶區物理寬高的視窗幾何邊界
    RECT rc = { 0, 0, static_cast<LONG>(m_width), static_cast<LONG>(m_height) };
    AdjustWindowRectEx(&rc, style, FALSE, 0);

    const int windowWidth = rc.right - rc.left;
    const int windowHeight = rc.bottom - rc.top;

    int posX = CW_USEDEFAULT;
    int posY = CW_USEDEFAULT;
    if (desc.centerScreen) {
        const int screenW = GetSystemMetrics(SM_CXSCREEN);
        const int screenH = GetSystemMetrics(SM_CYSCREEN);
        posX = (std::max)(0, (screenW - windowWidth) / 2);
        posY = (std::max)(0, (screenH - windowHeight) / 2);
    }

    const std::wstring wideTitle = Utf8ToUtf16(desc.title);

    m_hwnd = CreateWindowExW(
        0,
        WINDOW_CLASS_NAME,
        wideTitle.c_str(),
        style,
        posX, posY,
        windowWidth, windowHeight,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    if (m_hwnd) {
        m_hdc = GetDC(m_hwnd);
        SetWindowLongPtrW(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        UpdateDpiScale();

        RECT clientRc = {};
        if (GetClientRect(m_hwnd, &clientRc)) {
            m_width = static_cast<std::uint32_t>(clientRc.right - clientRc.left);
            m_height = static_cast<std::uint32_t>(clientRc.bottom - clientRc.top);
        }

        if (desc.visible) {
            Show();
        }
    }
}

PlatformWindowWin32::~PlatformWindowWin32() {
    Close();
}

auto PlatformWindowWin32::Show() -> void {
    if (m_hwnd && !m_isClosed) {
        ShowWindow(m_hwnd, SW_SHOW);
        UpdateWindow(m_hwnd);
    }
}

auto PlatformWindowWin32::Hide() -> void {
    if (m_hwnd && !m_isClosed) {
        ShowWindow(m_hwnd, SW_HIDE);
    }
}

auto PlatformWindowWin32::Close() -> void {
    if (m_hwnd) {
        m_isClosed = true;
        if (m_hdc) {
            ReleaseDC(m_hwnd, m_hdc);
            m_hdc = nullptr;
        }
        const HWND hwnd = m_hwnd;
        m_hwnd = nullptr;
        DestroyWindow(hwnd);
    } else {
        m_isClosed = true;
    }
}

auto PlatformWindowWin32::GetSize() const noexcept -> core::Size {
    // Return size in logical DIPs accounting for DPI scaling
    // 傳回以邏輯像素表示的尺寸 (考量 DPI 縮放)
    return m_coordTransform.ToLogical(core::Size(
        static_cast<float>(m_width),
        static_cast<float>(m_height)
    ));
}

auto PlatformWindowWin32::GetFramebufferSize() const noexcept -> core::Size {
    // Return physical pixel dimensions / 傳回物理像素尺寸
    return core::Size(static_cast<float>(m_width), static_cast<float>(m_height));
}

auto PlatformWindowWin32::SetSize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (!m_hwnd || m_isClosed) {
        return;
    }
    const std::uint32_t physW = static_cast<std::uint32_t>(std::round(static_cast<float>(width) * m_dpiScale));
    const std::uint32_t physH = static_cast<std::uint32_t>(std::round(static_cast<float>(height) * m_dpiScale));
    m_width = physW;
    m_height = physH;

    RECT rc = { 0, 0, static_cast<LONG>(physW), static_cast<LONG>(physH) };
    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(m_hwnd, GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(m_hwnd, GWL_EXSTYLE));
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);

    SetWindowPos(
        m_hwnd,
        nullptr,
        0, 0,
        rc.right - rc.left,
        rc.bottom - rc.top,
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE
    );
}

auto PlatformWindowWin32::SetTitle(const compat::string_view title) -> void {
    if (!m_hwnd || m_isClosed) {
        return;
    }
    const std::wstring wideTitle = Utf8ToUtf16(title);
    SetWindowTextW(m_hwnd, wideTitle.c_str());
}

auto PlatformWindowWin32::PollEvents() -> void {
    if (!m_hwnd || m_isClosed) {
        return;
    }

    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

auto PlatformWindowWin32::WaitEvents(const std::int32_t timeoutMs) -> bool {
    if (!m_hwnd || m_isClosed) {
        return false;
    }

    const DWORD timeout = (timeoutMs < 0) ? INFINITE : static_cast<DWORD>(timeoutMs);
    const DWORD result = MsgWaitForMultipleObjectsEx(0, nullptr, timeout, QS_ALLINPUT, MWMO_ALERTABLE);

    if (result == WAIT_OBJECT_0) {
        PollEvents();
        return true;
    }
    return false;
}

auto PlatformWindowWin32::WakeUp() -> void {
    if (m_hwnd && !m_isClosed) {
        PostMessageW(m_hwnd, WM_APP_DISPATCH, 0, 0);
    }
}

auto PlatformWindowWin32::RequestRedraw() -> void {
    if (m_hwnd && !m_isClosed) {
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

auto PlatformWindowWin32::PresentFramebuffer(
    const compat::span<const std::uint32_t> pixelBuffer,
    const std::uint32_t width,
    const std::uint32_t height
) -> void {
    if (!m_hwnd || pixelBuffer.empty() || width == 0 || height == 0) {
        return;
    }
    const HDC hdc = ::GetDC(m_hwnd);
    if (!hdc) {
        return;
    }

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = static_cast<LONG>(width);
    bmi.bmiHeader.biHeight = -static_cast<LONG>(height); // Top-down / 由上而下掃描線
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    ::StretchDIBits(
        hdc,
        0, 0, static_cast<int>(width), static_cast<int>(height),
        0, 0, static_cast<int>(width), static_cast<int>(height),
        pixelBuffer.data(),
        &bmi,
        DIB_RGB_COLORS,
        SRCCOPY
    );
    ::ReleaseDC(m_hwnd, hdc);
}

auto PlatformWindowWin32::SetImeCompositionWindow(const core::Rect& caretRect) -> void {
    if (!m_hwnd || m_isClosed) {
        return;
    }
    const HIMC hIMC = ImmGetContext(m_hwnd);
    if (hIMC) {
        COMPOSITIONFORM cf{};
        cf.dwStyle = CFS_POINT;
        cf.ptCurrentPos.x = static_cast<LONG>(caretRect.x * m_dpiScale);
        cf.ptCurrentPos.y = static_cast<LONG>((caretRect.y + caretRect.height) * m_dpiScale);
        ImmSetCompositionWindow(hIMC, &cf);

        CANDIDATEFORM cdf{};
        cdf.dwIndex = 0;
        cdf.dwStyle = CFS_CANDIDATEPOS;
        cdf.ptCurrentPos = cf.ptCurrentPos;
        ImmSetCandidateWindow(hIMC, &cdf);

        ImmReleaseContext(m_hwnd, hIMC);
    }
}

auto PlatformWindowWin32::UpdateDpiScale() -> void {
    if (m_hwnd) {
        const UINT dpi = GetDpiForWindow(m_hwnd);
        m_dpiScale = (dpi > 0) ? (static_cast<float>(dpi) / 96.0f) : 1.0f;
        m_coordTransform.SetDpiScale(m_dpiScale);
    }
}

auto PlatformWindowWin32::QueryCurrentModifiers() const noexcept -> KeyModifiers {
    KeyModifiers mods = KeyModifiers::None;
    if (GetKeyState(VK_CONTROL) & 0x8000) {
        mods = mods | KeyModifiers::Control;
    }
    if (GetKeyState(VK_SHIFT) & 0x8000) {
        mods = mods | KeyModifiers::Shift;
    }
    if (GetKeyState(VK_MENU) & 0x8000) {
        mods = mods | KeyModifiers::Alt;
    }
    if ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) {
        mods = mods | KeyModifiers::Meta;
    }
    return mods;
}

auto PlatformWindowWin32::GetCurrentTimestampMs() const noexcept -> std::uint64_t {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
}

auto PlatformWindowWin32::DispatchEvent(const RawInputEvent& event) -> void {
    if (m_eventCallback) {
        m_eventCallback(event);
    }
}

auto CALLBACK PlatformWindowWin32::WndProcThunk(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) -> LRESULT {
    if (msg == WM_NCCREATE) {
        const auto* const cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        if (cs && cs->lpCreateParams) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            auto* const self = reinterpret_cast<PlatformWindowWin32*>(cs->lpCreateParams);
            self->m_hwnd = hwnd;
        }
    }
    auto* const self = reinterpret_cast<PlatformWindowWin32*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

auto PlatformWindowWin32::HandleMessage(
    const UINT msg,
    const WPARAM wParam,
    LPARAM lParam
) -> LRESULT {
    const std::uint64_t ts = GetCurrentTimestampMs();
    const KeyModifiers mods = QueryCurrentModifiers();

    switch (msg) {
        case WM_MOUSEMOVE: {
            const std::int32_t x = GET_X_LPARAM(lParam);
            const std::int32_t y = GET_Y_LPARAM(lParam);

            if (!m_isTrackingMouse) {
                TRACKMOUSEEVENT tme = {};
                tme.cbSize = sizeof(TRACKMOUSEEVENT);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = m_hwnd;
                TrackMouseEvent(&tme);
                m_isTrackingMouse = true;

                RawInputEvent enterEvt;
                enterEvt.type = RawEventType::MouseEnter;
                enterEvt.timestampMs = ts;
                DispatchEvent(enterEvt);
            }

            const core::Point physicalPos(static_cast<float>(x), static_cast<float>(y));
            const core::Point logicalPos = m_coordTransform.ToLogical(physicalPos);
            // Client layout space aligns with Logical DIP space / 客戶區排版空間與邏輯 DIP 空間對齊
            const core::Point clientPos = logicalPos;
            DispatchEvent(RawInputEvent::MakeMouseMove(clientPos, physicalPos, logicalPos, mods, ts));
            return 0;
        }

        case WM_MOUSELEAVE: {
            m_isTrackingMouse = false;
            RawInputEvent leaveEvt;
            leaveEvt.type = RawEventType::MouseLeave;
            leaveEvt.timestampMs = ts;
            DispatchEvent(leaveEvt);
            return 0;
        }

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN: {
            SetCapture(m_hwnd);
            const std::int32_t x = GET_X_LPARAM(lParam);
            const std::int32_t y = GET_Y_LPARAM(lParam);
            const core::Point physicalPos(static_cast<float>(x), static_cast<float>(y));
            const core::Point logicalPos = m_coordTransform.ToLogical(physicalPos);
            const core::Point clientPos = logicalPos;

            RawMouseButton btn = RawMouseButton::Left;
            if (msg == WM_RBUTTONDOWN) {
                btn = RawMouseButton::Right;
            } else if (msg == WM_MBUTTONDOWN) {
                btn = RawMouseButton::Middle;
            }

            DispatchEvent(RawInputEvent::MakeMouseDown(clientPos, physicalPos, logicalPos, btn, 1, mods, ts));
            return 0;
        }

        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP: {
            ReleaseCapture();
            const std::int32_t x = GET_X_LPARAM(lParam);
            const std::int32_t y = GET_Y_LPARAM(lParam);
            const core::Point physicalPos(static_cast<float>(x), static_cast<float>(y));
            const core::Point logicalPos = m_coordTransform.ToLogical(physicalPos);
            const core::Point clientPos = logicalPos;

            RawMouseButton btn = RawMouseButton::Left;
            if (msg == WM_RBUTTONUP) {
                btn = RawMouseButton::Right;
            } else if (msg == WM_MBUTTONUP) {
                btn = RawMouseButton::Middle;
            }

            DispatchEvent(RawInputEvent::MakeMouseUp(clientPos, physicalPos, logicalPos, btn, mods, ts));
            return 0;
        }

        case WM_MOUSEWHEEL: {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(m_hwnd, &pt);
            const core::Point physicalPos(static_cast<float>(pt.x), static_cast<float>(pt.y));
            const core::Point logicalPos = m_coordTransform.ToLogical(physicalPos);
            const core::Point clientPos = logicalPos;
            const std::int32_t deltaY = GET_WHEEL_DELTA_WPARAM(wParam);

            DispatchEvent(RawInputEvent::MakeMouseWheel(clientPos, physicalPos, logicalPos, deltaY, 0, mods, ts));
            return 0;
        }

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            RawInputEvent e;
            e.type = RawEventType::KeyDown;
            e.timestampMs = ts;
            e.modifiers = mods;
            e.key.virtualKey = static_cast<std::uint32_t>(wParam);
            e.key.scanCode = static_cast<std::uint32_t>((lParam >> 16) & 0xFF);
            e.key.isRepeat = (lParam & (static_cast<LPARAM>(1) << 30)) != 0;
            DispatchEvent(e);
            return 0;
        }

        case WM_KEYUP:
        case WM_SYSKEYUP: {
            RawInputEvent e;
            e.type = RawEventType::KeyUp;
            e.timestampMs = ts;
            e.modifiers = mods;
            e.key.virtualKey = static_cast<std::uint32_t>(wParam);
            e.key.scanCode = static_cast<std::uint32_t>((lParam >> 16) & 0xFF);
            DispatchEvent(e);
            return 0;
        }

        case WM_CHAR: {
            RawInputEvent e;
            e.type = RawEventType::TextInput;
            e.timestampMs = ts;
            e.text.codepoint = static_cast<std::uint32_t>(wParam);
            DispatchEvent(e);
            return 0;
        }

        case WM_IME_SETCONTEXT: {
            lParam &= ~ISC_SHOWUICOMPOSITIONWINDOW;
            return DefWindowProcW(m_hwnd, msg, wParam, lParam);
        }

        case WM_IME_STARTCOMPOSITION: {
            return DefWindowProcW(m_hwnd, msg, wParam, lParam);
        }

        case WM_IME_COMPOSITION: {
            const HIMC hIMC = ImmGetContext(m_hwnd);
            if (hIMC) {
                if (lParam & GCS_RESULTSTR) {
                    const LONG reqBytes = ImmGetCompositionStringW(hIMC, GCS_RESULTSTR, nullptr, 0);
                    if (reqBytes > 0) {
                        std::vector<wchar_t> wideBuf(static_cast<std::size_t>(reqBytes) / sizeof(wchar_t));
                        ImmGetCompositionStringW(hIMC, GCS_RESULTSTR, wideBuf.data(), static_cast<DWORD>(reqBytes));
                        const std::string utf8Result = Utf16ToUtf8(
                            compat::span<const wchar_t>(wideBuf.data(), wideBuf.size())
                        );
                        DispatchEvent(RawInputEvent::MakeImeComposition(utf8Result, 0, true, ts));
                    }
                }
                if (lParam & GCS_COMPSTR) {
                    const LONG reqBytes = ImmGetCompositionStringW(hIMC, GCS_COMPSTR, nullptr, 0);
                    std::string utf8Comp;
                    if (reqBytes > 0) {
                        std::vector<wchar_t> wideBuf(static_cast<std::size_t>(reqBytes) / sizeof(wchar_t));
                        ImmGetCompositionStringW(hIMC, GCS_COMPSTR, wideBuf.data(), static_cast<DWORD>(reqBytes));
                        utf8Comp = Utf16ToUtf8(
                            compat::span<const wchar_t>(wideBuf.data(), wideBuf.size())
                        );
                    }
                    std::int32_t cursor = 0;
                    if (lParam & GCS_CURSORPOS) {
                        const LONG cur = ImmGetCompositionStringW(hIMC, GCS_CURSORPOS, nullptr, 0);
                        if (cur >= 0) {
                            cursor = static_cast<std::int32_t>(cur);
                        }
                    }
                    DispatchEvent(RawInputEvent::MakeImeComposition(utf8Comp, cursor, false, ts));
                }
                ImmReleaseContext(m_hwnd, hIMC);
            }
            return 0;
        }

        case WM_IME_ENDCOMPOSITION: {
            DispatchEvent(RawInputEvent::MakeImeEndComposition(ts));
            return DefWindowProcW(m_hwnd, msg, wParam, lParam);
        }

        case WM_SIZE: {
            m_width = static_cast<std::uint32_t>(LOWORD(lParam));
            m_height = static_cast<std::uint32_t>(HIWORD(lParam));
            DispatchEvent(RawInputEvent::MakeResize(m_width, m_height, m_dpiScale, ts));
            if (m_paintCallback && m_width > 0 && m_height > 0) {
                m_paintCallback();
            }
            return 0;
        }

        case WM_DPICHANGED: {
            UpdateDpiScale();
            const auto* const prc = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(
                m_hwnd,
                nullptr,
                prc->left, prc->top,
                prc->right - prc->left,
                prc->bottom - prc->top,
                SWP_NOZORDER | SWP_NOACTIVATE
            );
            RECT clientRc = {};
            if (GetClientRect(m_hwnd, &clientRc)) {
                m_width = static_cast<std::uint32_t>(clientRc.right - clientRc.left);
                m_height = static_cast<std::uint32_t>(clientRc.bottom - clientRc.top);
            }
            DispatchEvent(RawInputEvent::MakeDpiChange(m_dpiScale, m_width, m_height, ts));
            DispatchEvent(RawInputEvent::MakeResize(m_width, m_height, m_dpiScale, ts));
            if (m_paintCallback && m_width > 0 && m_height > 0) {
                m_paintCallback();
            }
            return 0;
        }

        case WM_SETFOCUS: {
            RawInputEvent e;
            e.type = RawEventType::WindowFocusGained;
            e.timestampMs = ts;
            DispatchEvent(e);
            return 0;
        }

        case WM_KILLFOCUS: {
            RawInputEvent e;
            e.type = RawEventType::WindowFocusLost;
            e.timestampMs = ts;
            DispatchEvent(e);
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            [[maybe_unused]] const HDC hdc = BeginPaint(m_hwnd, &ps);
            if (m_paintCallback && m_width > 0 && m_height > 0) {
                m_paintCallback();
            }
            EndPaint(m_hwnd, &ps);
            return 0;
        }

        case WM_CLOSE: {
            if (m_eventCallback) {
                DispatchEvent(RawInputEvent::MakeClose(ts));
            } else {
                Close();
            }
            return 0;
        }

        case WM_DESTROY: {
            m_isClosed = true;
            return 0;
        }

        case WM_APP_DISPATCH: {
            return 0;
        }

        default:
            break;
    }

    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
}

} // namespace win32
} // namespace pal
} // namespace cppui

#endif // _WIN32
