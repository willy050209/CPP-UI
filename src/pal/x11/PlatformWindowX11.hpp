// filepath: src/pal/x11/PlatformWindowX11.hpp
/**
 * @file PlatformWindowX11.hpp
 * @brief Declares the Linux X11 platform window implementation for native X11 and WSLg execution.
 *        宣告用於 Linux 原生 X11 與 WSLg 執行環境之 X11 平台視窗實作類別。
 */

#pragma once

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/core/CoordinateTransform.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/Xresource.h>

// Undefine X11 macros that collide with C++ types, enums, and helpers (e.g., Key::None, IsModifierKey)
// 清除 X11 巨集污染，避免影響 C++ 型別、列舉與輔助函式 (如 Key::None, IsModifierKey, IsFunctionKey 等)
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif
#ifdef Bool
#undef Bool
#endif
#ifdef Success
#undef Success
#endif
#ifdef Always
#undef Always
#endif
#ifdef IsModifierKey
#undef IsModifierKey
#endif
#ifdef IsFunctionKey
#undef IsFunctionKey
#endif
#ifdef IsKeypadKey
#undef IsKeypadKey
#endif
#ifdef IsPrivateKeypadKey
#undef IsPrivateKeypadKey
#endif
#ifdef IsCursorKey
#undef IsCursorKey
#endif
#ifdef IsPFKey
#undef IsPFKey
#endif
#ifdef IsMiscFunctionKey
#undef IsMiscFunctionKey
#endif
#ifdef Font
#undef Font
#endif
#ifdef Cursor
#undef Cursor
#endif

namespace cppui {
namespace pal {
namespace x11 {

/// <summary>
/// Linux X11 native window implementation supporting X11 event polling, XImage blitting, and self-pipe wake-up.
/// Linux X11 原生實體視窗實作類別 (繼承 IPlatformWindow)，支援原生 X11 事件輪詢、雙緩衝 XPutImage 繪製及 Self-pipe 跨執行緒喚醒。
/// </summary>
class PlatformWindowX11 : public IPlatformWindow {
public:
    /// <summary>
    /// Constructs and initializes a native X11 window from the given descriptor.
    /// 依據描述符建立並初始化 X11 原生視窗。
    /// </summary>
    /// <param name="desc">Window creation descriptor. / 視窗建構描述符。</param>
    /// <exception cref="std::invalid_argument">Thrown when width or height is zero. / 當寬高為 0 時擲出。</exception>
    /// <exception cref="std::runtime_error">Thrown when X11 Display connection or window creation fails. / 當無法連接 X11 Display 時擲出。</exception>
    explicit PlatformWindowX11(const WindowDesc& desc);

    /// <summary>
    /// Destructor releasing X11 GC, Window, Display, and self-pipe resources.
    /// 解構子：安全釋放 X11 GC、Window、Display 與 Self-pipe 資源。
    /// </summary>
    ~PlatformWindowX11() override;

    // Non-copyable / 禁止拷貝
    PlatformWindowX11(const PlatformWindowX11&) = delete;
    auto operator=(const PlatformWindowX11&) -> PlatformWindowX11& = delete;

    // IPlatformWindow lifecycle control / IPlatformWindow 生命週期控制

    /// <summary>
    /// Maps and raises the X11 window.
    /// 顯示視窗。
    /// </summary>
    auto Show() -> void override;

    /// <summary>
    /// Unmaps the X11 window.
    /// 隱藏視窗。
    /// </summary>
    auto Hide() -> void override;

    /// <summary>
    /// Closes the X11 window and dispatches a WindowClose event.
    /// 關閉視窗並派發關閉事件。
    /// </summary>
    auto Close() -> void override;

    /// <summary>
    /// Checks whether the X11 window is closed.
    /// 檢查視窗是否已關閉。
    /// </summary>
    /// <returns>True if closed. / 若已關閉傳回 true。</returns>
    COMPAT_NODISCARD auto IsClosed() const noexcept -> bool override { return m_isClosed; }

    // Geometry and title / 幾何與標題

    /// <summary>
    /// Gets the logical window size in points.
    /// 取得視窗邏輯尺寸 (點)。
    /// </summary>
    /// <returns>Logical window size. / 邏輯尺寸。</returns>
    COMPAT_NODISCARD auto GetSize() const noexcept -> core::Size override;

    /// <summary>
    /// Resizes the X11 window and dispatches a WindowResize event.
    /// 設定視窗邏輯尺寸。
    /// </summary>
    /// <param name="width">Logical width. / 邏輯寬度。</param>
    /// <param name="height">Logical height. / 邏輯高度。</param>
    auto SetSize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Gets the physical pixel framebuffer size.
    /// 取得像素幀緩衝區實體尺寸 (實體像素)。
    /// </summary>
    /// <returns>Physical framebuffer size. / 實體尺寸。</returns>
    COMPAT_NODISCARD auto GetFramebufferSize() const noexcept -> core::Size override;

    /// <summary>
    /// Gets the current monitor High-DPI scale factor.
    /// 取得當前螢幕 High-DPI 縮放比例。
    /// </summary>
    /// <returns>DPI scale factor. / DPI 縮放因子。</returns>
    COMPAT_NODISCARD auto GetDpiScale() const noexcept -> float override { return m_dpiScale; }

    /// <summary>
    /// Sets the X11 window title using both legacy and _NET_WM_NAME UTF-8 properties.
    /// 設定視窗標題。
    /// </summary>
    /// <param name="title">UTF-8 title string view. / 標題文字視圖。</param>
    auto SetTitle(compat::string_view title) -> void override;

    /// <summary>
    /// Gets the native X11 Window ID encoded as an opaque pointer.
    /// 取得原生平台視窗控制代碼 (X11 Window ID)。
    /// </summary>
    /// <returns>Opaque native handle pointer. / 原生控制代碼指標。</returns>
    COMPAT_NODISCARD auto GetNativeHandle() const noexcept -> void* override {
        return reinterpret_cast<void*>(static_cast<std::uintptr_t>(m_window));
    }

    /// <summary>
    /// Gets the clipboard interface associated with this window.
    /// 取得視窗關聯之剪貼簿介面指標。
    /// </summary>
    /// <returns>IClipboard pointer. / IClipboard 指標。</returns>
    COMPAT_NODISCARD auto GetClipboard() const noexcept -> IClipboard*;

    // Events and callback delegates / 事件與回呼委派

    /// <summary>
    /// Sets the raw input event callback.
    /// 設定原始輸入事件回呼函式。
    /// </summary>
    /// <param name="callback">Event callback delegate. / 事件回呼委派。</param>
    auto SetEventCallback(EventCallback callback) -> void override {
        m_eventCallback = std::move(callback);
    }

    /// <summary>
    /// Non-blocking poll of the X11 event queue and self-pipe.
    /// 非阻塞輪詢原生 X11 事件佇列。
    /// </summary>
    auto PollEvents() -> void override;

    /// <summary>
    /// Blocks waiting for X11 events or wake-up signals up to timeoutMs.
    /// 阻塞等待原生 X11 事件佇列 (低 CPU 消耗休眠)。
    /// </summary>
    /// <param name="timeoutMs">Timeout in milliseconds; -1 waits indefinitely. / 逾時毫秒數，-1 表示無限等待。</param>
    /// <returns>True if events were processed, false on timeout. / 若有事件處理傳回 true，逾時傳回 false。</returns>
    auto WaitEvents(std::int32_t timeoutMs = -1) -> bool override;

    /// <summary>
    /// Wakes a blocked WaitEvents call via the self-pipe.
    /// 喚醒處於 WaitEvents 等待狀態的事件迴圈 (支援跨執行緒調用)。
    /// </summary>
    auto WakeUp() -> void override;

    /// <summary>
    /// Marks a redraw as pending and wakes the event loop.
    /// 向 X11 請求觸發視窗重繪。
    /// </summary>
    auto RequestRedraw() -> void override;

    /// <summary>
    /// Sets the paint callback invoked during redraws.
    /// 設定重繪渲染回呼函式。
    /// </summary>
    /// <param name="callback">Paint callback delegate. / 重繪回呼委派。</param>
    auto SetPaintCallback(PaintCallback callback) -> void override {
        m_paintCallback = std::move(callback);
    }

    /// <summary>
    /// Blits a 32-bit pixel buffer to the X11 window surface via XPutImage.
    /// 將 32-bit BGRA/RGBA 像素緩衝區呈現在 X11 視窗表面。
    /// </summary>
    /// <param name="pixelBuffer">Pixel buffer span. / 像素緩衝區 span。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    auto PresentFramebuffer(
        compat::span<const std::uint32_t> pixelBuffer,
        std::uint32_t width,
        std::uint32_t height
    ) -> void override;

    // X11-specific native accessors / X11 特有原生存取器

    /// <summary>
    /// Gets the underlying X11 Display pointer.
    /// 取得底層 X11 Display 指標。
    /// </summary>
    /// <returns>Display pointer. / Display 指標。</returns>
    COMPAT_NODISCARD auto GetDisplay() const noexcept -> Display* { return m_display; }

    /// <summary>
    /// Gets the underlying X11 Window ID.
    /// 取得底層 X11 Window ID。
    /// </summary>
    /// <returns>Window ID. / Window ID。</returns>
    COMPAT_NODISCARD auto GetX11Window() const noexcept -> Window { return m_window; }

private:
    /// <summary>
    /// Processes a single XEvent and translates it to PAL events or clipboard requests.
    /// 處理單一 XEvent 並轉譯為 PAL 事件或剪貼簿請求。
    /// </summary>
    /// <param name="event">X11 event structure. / X11 事件結構。</param>
    auto HandleXEvent(const XEvent& event) -> void;

    /// <summary>
    /// Dispatches a RawInputEvent to the registered event callback.
    /// 將原始輸入事件派發至已註冊之回呼函式。
    /// </summary>
    /// <param name="event">Raw input event to dispatch. / 待派發之原始輸入事件。</param>
    auto DispatchEvent(const RawInputEvent& event) -> void;

    /// <summary>
    /// Queries Xft.dpi from the X resource database to determine DPI scaling.
    /// 從 X 資源資料庫查詢 Xft.dpi 以計算 DPI 縮放比例。
    /// </summary>
    auto QueryDpiScale() -> void;

    /// <summary>
    /// Converts an X11 modifier state mask into KeyModifiers flags.
    /// 將 X11 修飾鍵狀態遮罩轉換為 KeyModifiers 旗標。
    /// </summary>
    /// <param name="state">X11 modifier bitmask. / X11 修飾鍵狀態遮罩。</param>
    /// <returns>Converted KeyModifiers flags. / 轉換後之 KeyModifiers 旗標。</returns>
    COMPAT_NODISCARD auto ConvertModifiers(std::uint32_t state) const noexcept -> KeyModifiers;

    /// <summary>
    /// Returns the current steady-clock timestamp in milliseconds.
    /// 取得目前單調時鐘之時間戳記（毫秒）。
    /// </summary>
    /// <returns>Timestamp in milliseconds. / 毫秒時間戳。</returns>
    COMPAT_NODISCARD auto GetCurrentTimestampMs() const noexcept -> std::uint64_t;

    // X11 display connection / X11 Display 連線指標
    Display*                  m_display = nullptr;
    // X11 window ID / X11 視窗 ID
    Window                    m_window = 0;
    // X11 graphics context / X11 繪圖環境控制代碼
    GC                        m_gc = nullptr;
    // X11 visual / X11 Visual 指標
    Visual*                   m_visual = nullptr;
    // X11 color depth (C ABI int) / X11 色深
    int                       m_depth = 24;
    // X11 default screen index (C ABI int) / X11 預設螢幕索引
    int                       m_screen = 0;
    // WM_DELETE_WINDOW atom / WM_DELETE_WINDOW Atom
    Atom                      m_wmDeleteWindow = 0;
    // _NET_WM_NAME atom / _NET_WM_NAME Atom
    Atom                      m_netWmName = 0;
    // UTF8_STRING atom / UTF8_STRING Atom
    Atom                      m_utf8String = 0;

    // POSIX self-pipe file descriptors for cross-thread wake-up / 跨執行緒喚醒用 Self-pipe 檔案描述符
    int                       m_wakePipe[2] = { -1, -1 };
    // Window closed flag / 視窗關閉狀態旗標
    bool                      m_isClosed = false;
    // Window visibility flag / 視窗可見狀態旗標
    bool                      m_isVisible = false;
    // Pending redraw flag / 待處理重繪旗標
    bool                      m_pendingRedraw = false;
    // Current DPI scale factor / 目前 DPI 縮放比例
    float                     m_dpiScale = 1.0f;
    // Coordinate space converter / 座標空間轉換器
    core::CoordinateTransform m_coordTransform{ 1.0f };
    // Window width in pixels / 視窗寬度 (像素)
    std::uint32_t             m_width = 800;
    // Window height in pixels / 視窗高度 (像素)
    std::uint32_t             m_height = 600;
    // Cached UTF-8 window title / 快取之 UTF-8 視窗標題
    std::string               m_title;

    // Registered input event callback / 已註冊之輸入事件回呼
    EventCallback             m_eventCallback;
    // Registered paint callback / 已註冊之繪製回呼
    PaintCallback             m_paintCallback;
};

} // namespace x11
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_X11
