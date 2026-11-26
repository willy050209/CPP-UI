// filepath: src/pal/wayland/PlatformWindowWayland.hpp
/**
 * @file PlatformWindowWayland.hpp
 * @brief Declares the Linux native Wayland platform window implementation.
 *        宣告 Linux 原生 Wayland 平台視窗實作類別。
 */

#pragma once

#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <wayland-client.h>
#include <wayland-cursor.h>
#include <xkbcommon/xkbcommon.h>
#include "protocol/xdg-shell-client-protocol.h"

#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/core/CoordinateTransform.hpp"

namespace cppui {
namespace pal {
namespace wayland {

/// <summary>
/// Linux native Wayland window implementation supporting xdg_wm_base toplevel surfaces,
/// wl_shm double-buffered software rendering, and non-blocking socket polling.
/// Linux Wayland 原生實體視窗實作類別 (繼承 IPlatformWindow)，
/// 支援 xdg_wm_base Toplevel、wl_shm 雙緩衝軟體渲染與非同步 socket 輪詢。
/// </summary>
class PlatformWindowWayland : public IPlatformWindow {
public:
    /// <summary>
    /// Constructs and initializes a native Wayland window from the given descriptor.
    /// 依據描述符建立並初始化 Wayland 原生視窗。
    /// </summary>
    /// <param name="desc">Window creation descriptor. / 視窗建構描述符。</param>
    /// <exception cref="std::invalid_argument">Thrown when width or height is zero. / 當寬高為 0 時擲出。</exception>
    /// <exception cref="std::runtime_error">Thrown when Wayland display connection or essential globals fail. / 當無法連接 Wayland Display 時擲出。</exception>
    explicit PlatformWindowWayland(const WindowDesc& desc);

    /// <summary>
    /// Destructor releasing Wayland surfaces, shell objects, SHM buffers, and display connection.
    /// 解構子：釋放 Wayland Surface、Shell、SHM 及 Display 連線資源。
    /// </summary>
    ~PlatformWindowWayland() override;

    // Non-copyable / 禁止拷貝
    PlatformWindowWayland(const PlatformWindowWayland&) = delete;
    auto operator=(const PlatformWindowWayland&) -> PlatformWindowWayland& = delete;

    // IPlatformWindow lifecycle control / IPlatformWindow 生命週期控制

    /// <summary>
    /// Shows the Wayland window and requests an initial redraw.
    /// 顯示視窗。
    /// </summary>
    auto Show() -> void override;

    /// <summary>
    /// Hides the Wayland window.
    /// 隱藏視窗。
    /// </summary>
    auto Hide() -> void override;

    /// <summary>
    /// Closes the Wayland window and dispatches a WindowClose event.
    /// 關閉視窗。
    /// </summary>
    auto Close() -> void override;

    /// <summary>
    /// Checks whether the Wayland window is closed.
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
    /// Sets the logical window size and dispatches a WindowResize event if changed.
    /// 設定視窗邏輯尺寸。
    /// </summary>
    /// <param name="width">Logical width. / 邏輯寬度。</param>
    /// <param name="height">Logical height. / 邏輯高度。</param>
    auto SetSize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Gets the physical framebuffer size.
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
    /// Sets the xdg_toplevel window title.
    /// 設定視窗標題。
    /// </summary>
    /// <param name="title">UTF-8 title string view. / 標題文字視圖。</param>
    auto SetTitle(compat::string_view title) -> void override;

    // Native handles / 原生代碼

    /// <summary>
    /// Gets the native Wayland surface pointer (wl_surface*).
    /// 取得原生平台視窗控制代碼 (wl_surface)。
    /// </summary>
    /// <returns>Opaque wl_surface pointer. / wl_surface 指標。</returns>
    COMPAT_NODISCARD auto GetNativeHandle() const noexcept -> void* override {
        return static_cast<void*>(m_surface);
    }

    /// <summary>
    /// Gets the native Wayland display connection pointer (wl_display*).
    /// 取得原生平台顯示伺服器連線 (wl_display)。
    /// </summary>
    /// <returns>Opaque wl_display pointer. / wl_display 指標。</returns>
    COMPAT_NODISCARD auto GetNativeDisplay() const noexcept -> void* {
        return static_cast<void*>(m_display);
    }

    // Event polling and callbacks / 事件輪詢與回呼

    /// <summary>
    /// Sets the raw input event callback.
    /// 設定原始輸入事件回呼函式。
    /// </summary>
    /// <param name="callback">Event callback delegate. / 事件回呼委派。</param>
    auto SetEventCallback(EventCallback callback) -> void override { m_eventCallback = std::move(callback); }

    /// <summary>
    /// Non-blocking poll of pending Wayland display events.
    /// 非阻塞輪詢原生平台事件佇列。
    /// </summary>
    auto PollEvents() -> void override;

    /// <summary>
    /// Waits for Wayland display events or wake-up pipe signals up to timeoutMs.
    /// 阻塞等待原生平台事件佇列。
    /// </summary>
    /// <param name="timeoutMs">Timeout in milliseconds; -1 waits indefinitely. / 逾時毫秒數，-1 表示無限等待。</param>
    /// <returns>True if events were processed, false on timeout. / 若有事件處理傳回 true，若逾時傳回 false。</returns>
    auto WaitEvents(std::int32_t timeoutMs = -1) -> bool override;

    /// <summary>
    /// Wakes a blocked WaitEvents call via the self-pipe.
    /// 喚醒處於 WaitEvents 等待狀態的原生訊息迴圈。
    /// </summary>
    auto WakeUp() -> void override;

    /// <summary>
    /// Triggers the registered paint callback to redraw the window.
    /// 向原生平台請求觸發視窗重繪。
    /// </summary>
    auto RequestRedraw() -> void override;

    /// <summary>
    /// Sets the paint callback.
    /// 設定重繪渲染回呼函式。
    /// </summary>
    /// <param name="callback">Paint callback delegate. / 重繪回呼委派。</param>
    auto SetPaintCallback(PaintCallback callback) -> void override { m_paintCallback = std::move(callback); }

    /// <summary>
    /// Copies a 32-bit pixel buffer to an available wl_shm buffer and commits the surface.
    /// 將 32-bit BGRA/RGBA 像素緩衝區呈現在視窗表面。
    /// </summary>
    /// <param name="pixelBuffer">Pixel buffer span. / 像素緩衝區 span。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    auto PresentFramebuffer(
        compat::span<const std::uint32_t> pixelBuffer,
        std::uint32_t width,
        std::uint32_t height
    ) -> void override;

    /// <summary>
    /// Records the IME caret anchor rectangle.
    /// 設定 IME 候選字窗錨定矩形。
    /// </summary>
    /// <param name="caretRect">Bounding rectangle of the caret. / 游標所在邊界矩形。</param>
    auto SetImeCompositionWindow(const core::Rect& caretRect) -> void override { m_caretRect = caretRect; }

    /// <summary>
    /// Internal callback invoked by the Wayland registry listener to bind global interfaces.
    /// 內部回呼使用：由 Wayland 註冊表監聽器呼叫以綁定全域介面。
    /// </summary>
    /// <param name="registry">Wayland registry object. / Wayland 註冊表物件。</param>
    /// <param name="name">Numeric global interface name. / 全域介面數值名稱。</param>
    /// <param name="interface">Interface name string. / 介面名稱字串。</param>
    auto OnRegistryGlobal(struct wl_registry* registry, std::uint32_t name, const char* interface) -> void;

private:
    /// <summary>
    /// Represents a double-buffered Wayland shared-memory (wl_shm) pixel buffer.
    /// 代表雙緩衝 Wayland 共享記憶體 (wl_shm) 像素緩衝區。
    /// </summary>
    struct ShmBuffer {
        // Wayland buffer handle / Wayland 緩衝區控制代碼
        struct wl_buffer* buffer = nullptr;
        // Mapped shared-memory pointer / 映射的共享記憶體指標
        void*             data = nullptr;
        // Total byte size of the mapping / 映射區總位元組大小
        std::size_t       size = 0;
        // Whether the compositor currently holds this buffer / 合成器是否正在使用此緩衝區
        bool              isBusy = false;
        // Backing anonymous file descriptor (POSIX C ABI) / 背後匿名檔案描述符
        int               fd = -1;
    };

    /// <summary>
    /// Connects to the Wayland display and initializes core shell objects.
    /// 連接至 Wayland Display 並初始化核心 Shell 物件。
    /// </summary>
    /// <param name="desc">Window creation descriptor. / 視窗建構描述符。</param>
    auto InitWayland(const WindowDesc& desc) -> void;

    /// <summary>
    /// Releases all Wayland buffers, surfaces, globals, and self-pipe handles.
    /// 釋放所有 Wayland 緩衝區、表面、全域物件與 Self-pipe 控制代碼。
    /// </summary>
    auto CleanupWayland() -> void;

    /// <summary>
    /// Selects and resizes the next SHM backbuffer for the requested dimensions.
    /// 取得並調整符合指定尺寸的下一組 SHM 後端緩衝區。
    /// </summary>
    /// <param name="width">Requested width in pixels. / 請求寬度。</param>
    /// <param name="height">Requested height in pixels. / 請求高度。</param>
    /// <returns>Pointer to the prepared ShmBuffer. / 準備就緒之 ShmBuffer 指標。</returns>
    COMPAT_NODISCARD auto GetAvailableBuffer(std::uint32_t width, std::uint32_t height) -> ShmBuffer*;

    /// <summary>
    /// Allocates and maps a wl_shm buffer of the given dimensions.
    /// 配置並映射指定尺寸的 wl_shm 緩衝區。
    /// </summary>
    /// <param name="shmBuf">Target ShmBuffer slot. / 目標 ShmBuffer 欄位。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    auto CreateShmBuffer(ShmBuffer& shmBuf, std::uint32_t width, std::uint32_t height) -> void;

    /// <summary>
    /// Unmaps and destroys a wl_shm buffer and closes its backing file descriptor.
    /// 解除映射並銷毀 wl_shm 緩衝區，關閉對應檔案描述符。
    /// </summary>
    /// <param name="shmBuf">Target ShmBuffer slot. / 目標 ShmBuffer 欄位。</param>
    auto DestroyShmBuffer(ShmBuffer& shmBuf) -> void;

    /// <summary>
    /// Dispatches a RawInputEvent to the registered callback.
    /// 將原始輸入事件派發至已註冊之回呼函式。
    /// </summary>
    /// <param name="event">Raw input event to dispatch. / 待派發之原始輸入事件。</param>
    auto DispatchEvent(const RawInputEvent& event) -> void;

    /// <summary>
    /// Returns the current steady-clock timestamp in milliseconds.
    /// 取得目前單調時鐘之時間戳記（毫秒）。
    /// </summary>
    /// <returns>Timestamp in milliseconds. / 毫秒時間戳。</returns>
    COMPAT_NODISCARD auto GetCurrentTimestampMs() const noexcept -> std::uint64_t;

    // Wayland global objects / Wayland 全域物件
    struct wl_display*    m_display = nullptr;
    struct wl_registry*   m_registry = nullptr;
    struct wl_compositor* m_compositor = nullptr;
    struct wl_shm*        m_shm = nullptr;
    struct xdg_wm_base*   m_wmBase = nullptr;
    struct wl_seat*       m_seat = nullptr;

    // Window-specific Wayland objects / 視窗專屬物件
    struct wl_surface*    m_surface = nullptr;
    struct xdg_surface*   m_xdgSurface = nullptr;
    struct xdg_toplevel*  m_xdgToplevel = nullptr;

    // Input devices and xkbcommon state / 輸入設備與 xkbcommon 狀態
    struct wl_pointer*    m_pointer = nullptr;
    struct wl_keyboard*   m_keyboard = nullptr;
    struct xkb_context*   m_xkbContext = nullptr;
    struct xkb_keymap*    m_xkbKeymap = nullptr;
    struct xkb_state*     m_xkbState = nullptr;

    // Double-buffered SHM surfaces / 雙緩衝 SHM 表面
    ShmBuffer             m_buffers[2];
    std::size_t           m_currentBufferIndex = 0;

    // Window state and configuration / 狀態與設定
    std::uint32_t         m_width = 800;
    std::uint32_t         m_height = 600;
    float                 m_dpiScale = 1.0f;
    std::string           m_title;
    bool                  m_isClosed = false;
    bool                  m_isVisible = false;
    bool                  m_isConfigured = false;
    core::Rect            m_caretRect{ 0.0f, 0.0f, 0.0f, 0.0f };

    // Registered event and paint callbacks / 已註冊之事件與繪製回呼
    EventCallback         m_eventCallback;
    PaintCallback         m_paintCallback;
    // POSIX self-pipe file descriptors for WaitEvents wake-up / 用於喚醒 WaitEvents 的 Self-pipe 檔案描述符
    int                   m_wakePipe[2] = { -1, -1 };
};

} // namespace wayland
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_WAYLAND
