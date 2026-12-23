// filepath: src/pal/win32/PlatformWindowWin32.hpp
/**
 * @file PlatformWindowWin32.hpp
 * @brief Declares the Win32 native platform window implementation for Windows execution.
 *        宣告用於 Windows 原生環境執行之 Win32 平台視窗實作類別。
 */

#pragma once

#ifdef _WIN32

#include <cstddef>
#include <cstdint>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>
#include <chrono>
#include <string>
#include <utility>
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/core/CoordinateTransform.hpp"

namespace cppui {
namespace pal {
namespace win32 {

/// <summary>
/// Win32 native platform window implementation supporting Per-Monitor V2 DPI, IME, and DIB frame presentation.
/// Win32 原生平台視窗實作，支援 Per-Monitor V2 DPI、IME 輸入法定位與 DIB 幀緩衝區繪製。
/// </summary>
class PlatformWindowWin32 : public IPlatformWindow {
public:
    /// <summary>
    /// Constructs and creates a native Win32 window from the given descriptor.
    /// 依據描述符建構並建立原生 Win32 視窗。
    /// </summary>
    /// <param name="desc">Window configuration descriptor. / 視窗組態描述符。</param>
    explicit PlatformWindowWin32(const WindowDesc& desc);

    /// <summary>
    /// Destructor that closes and destroys the Win32 window and device context.
    /// 解構子，關閉並釋放 Win32 視窗與裝置內容資源。
    /// </summary>
    ~PlatformWindowWin32() override;

    // Non-copyable / 禁止拷貝
    PlatformWindowWin32(const PlatformWindowWin32&) = delete;
    auto operator=(const PlatformWindowWin32&) -> PlatformWindowWin32& = delete;

    // IPlatformWindow interface implementation / IPlatformWindow 介面實作

    /// <summary>
    /// Shows and updates the Win32 window.
    /// 顯示並更新 Win32 視窗。
    /// </summary>
    auto Show() -> void override;

    /// <summary>
    /// Hides the Win32 window.
    /// 隱藏 Win32 視窗。
    /// </summary>
    auto Hide() -> void override;

    /// <summary>
    /// Releases the device context and destroys the Win32 window.
    /// 釋放裝置內容並銷毀 Win32 視窗。
    /// </summary>
    auto Close() -> void override;

    /// <summary>
    /// Checks whether the window is closed.
    /// 檢查視窗是否已關閉。
    /// </summary>
    /// <returns>True if closed. / 若已關閉傳回 true。</returns>
    COMPAT_NODISCARD auto IsClosed() const noexcept -> bool override {
        return m_isClosed.load(std::memory_order_acquire);
    }

    /// <summary>
    /// Gets the logical window size in DIPs.
    /// 取得以邏輯像素 (DIP) 表示的視窗尺寸。
    /// </summary>
    /// <returns>Logical window size. / 邏輯視窗尺寸。</returns>
    COMPAT_NODISCARD auto GetSize() const noexcept -> core::Size override;

    /// <summary>
    /// Resizes the window client area given logical DIP dimensions.
    /// 依邏輯尺寸調整視窗客戶區大小。
    /// </summary>
    /// <param name="width">Logical width. / 邏輯寬度。</param>
    /// <param name="height">Logical height. / 邏輯高度。</param>
    auto SetSize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Gets the physical framebuffer size in pixels.
    /// 取得物理像素幀緩衝區尺寸。
    /// </summary>
    /// <returns>Physical pixel size. / 物理像素尺寸。</returns>
    COMPAT_NODISCARD auto GetFramebufferSize() const noexcept -> core::Size override;

    /// <summary>
    /// Gets the current monitor DPI scale factor.
    /// 取得當前螢幕 DPI 縮放比例。
    /// </summary>
    /// <returns>DPI scale factor. / DPI 縮放因子。</returns>
    COMPAT_NODISCARD auto GetDpiScale() const noexcept -> float override { return m_dpiScale; }

    /// <summary>
    /// Sets the Win32 window title using UTF-8 to UTF-16 conversion.
    /// 設定視窗標題（透過 UTF-8 轉 UTF-16）。
    /// </summary>
    /// <param name="title">UTF-8 title string view. / 標題文字視圖。</param>
    auto SetTitle(compat::string_view title) -> void override;

    /// <summary>
    /// Gets the native HWND as an opaque pointer.
    /// 取得原生 HWND 視窗控制代碼。
    /// </summary>
    /// <returns>Opaque HWND pointer. / 原生 HWND 指標。</returns>
    COMPAT_NODISCARD auto GetNativeHandle() const noexcept -> void* override {
        return static_cast<void*>(m_hwnd.load(std::memory_order_acquire));
    }

    /// <summary>
    /// Sets the raw input event callback.
    /// 設定原始輸入事件回呼函式。
    /// </summary>
    /// <param name="callback">Event callback delegate. / 事件回呼委派。</param>
    auto SetEventCallback(EventCallback callback) -> void override {
        m_eventCallback = std::move(callback);
    }

    /// <summary>
    /// Polls and dispatches pending Win32 messages without blocking.
    /// 非阻塞輪詢並派發待處理的 Win32 訊息。
    /// </summary>
    auto PollEvents() -> void override;

    /// <summary>
    /// Waits for Win32 input messages up to the given timeout.
    /// 阻塞等待 Win32 輸入訊息直到逾時。
    /// </summary>
    /// <param name="timeoutMs">Timeout in milliseconds; -1 waits indefinitely. / 逾時毫秒數，-1 表示無限等待。</param>
    /// <returns>True if input messages were processed. / 若有處理訊息傳回 true。</returns>
    auto WaitEvents(std::int32_t timeoutMs = -1) -> bool override;

    /// <summary>
    /// Posts a wake-up application message to unblock WaitEvents.
    /// 投遞自訂喚醒訊息以解除 WaitEvents 阻塞狀態。
    /// </summary>
    auto WakeUp() -> void override;

    /// <summary>
    /// Invalidates the Win32 client area to schedule a WM_PAINT redraw.
    /// 使客戶區無效以排程 WM_PAINT 重繪。
    /// </summary>
    auto RequestRedraw() -> void override;

    /// <summary>
    /// Sets the paint callback invoked during WM_PAINT and resize.
    /// 設定於 WM_PAINT 與調整大小時呼叫的重繪回呼。
    /// </summary>
    /// <param name="callback">Paint callback delegate. / 重繪回呼委派。</param>
    auto SetPaintCallback(PaintCallback callback) -> void override {
        m_paintCallback = std::move(callback);
    }

    /// <summary>
    /// Presents a 32-bit pixel buffer to the Win32 window via StretchDIBits.
    /// 透過 StretchDIBits 將 32-bit 像素緩衝區呈現至 Win32 視窗。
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
    /// Updates the IMM32 composition and candidate window position from the logical caret rect.
    /// 依據邏輯游標矩形更新 IMM32 組字與候選字窗位置。
    /// </summary>
    /// <param name="caretRect">Logical caret bounding rectangle. / 游標所在邏輯邊界矩形。</param>
    auto SetImeCompositionWindow(const core::Rect& caretRect) -> void override;

    /// <summary>
    /// Gets the underlying Win32 HWND handle.
    /// 取得底層 Win32 HWND 控制代碼。
    /// </summary>
    /// <returns>Win32 HWND handle. / Win32 HWND 控制代碼。</returns>
    COMPAT_NODISCARD auto GetHwnd() const noexcept -> HWND {
        return m_hwnd.load(std::memory_order_acquire);
    }

    /// <summary>
    /// Gets the cached Win32 HDC device context handle.
    /// 取得快取之 Win32 HDC 裝置內容控制代碼。
    /// </summary>
    /// <returns>Win32 HDC handle. / Win32 HDC 控制代碼。</returns>
    COMPAT_NODISCARD auto GetHdc() const noexcept -> HDC { return m_hdc; }

private:
    /// <summary>
    /// Static Win32 window procedure thunk routing messages to the owning instance.
    /// 靜態 Win32 視窗訊息轉發函式，將訊息路由至對應物件實例。
    /// </summary>
    /// <param name="hwnd">Window handle. / 視窗控制代碼。</param>
    /// <param name="msg">Win32 message ID. / 訊息識別碼。</param>
    /// <param name="wParam">First message parameter. / 第一訊息參數。</param>
    /// <param name="lParam">Second message parameter. / 第二訊息參數。</param>
    /// <returns>Message processing result. / 訊息處理結果。</returns>
    static auto CALLBACK WndProcThunk(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT;

    /// <summary>
    /// Instance Win32 message handler translating OS messages to RawInputEvent callbacks.
    /// 物件實例訊息處理函式，將系統訊息轉譯為 RawInputEvent 回呼。
    /// </summary>
    /// <param name="hwnd">Window handle receiving the message. / 接收訊息之視窗控制代碼。</param>
    /// <param name="msg">Win32 message ID. / 訊息識別碼。</param>
    /// <param name="wParam">First message parameter. / 第一訊息參數。</param>
    /// <param name="lParam">Second message parameter. / 第二訊息參數。</param>
    /// <returns>Message processing result. / 訊息處理結果。</returns>
    auto HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT;

    /// <summary>
    /// Dispatches a translated raw input event to the registered callback.
    /// 將轉譯後的原始輸入事件派發至已註冊的回呼函式。
    /// </summary>
    /// <param name="event">Raw input event to dispatch. / 待派發之原始輸入事件。</param>
    auto DispatchEvent(const RawInputEvent& event) -> void;

    /// <summary>
    /// Queries the current keyboard modifier state from Win32 key state APIs.
    /// 查詢目前的鍵盤修飾鍵狀態。
    /// </summary>
    /// <returns>Active KeyModifiers bitmask. / 目前作用中的修飾鍵旗標。</returns>
    COMPAT_NODISCARD auto QueryCurrentModifiers() const noexcept -> KeyModifiers;

    /// <summary>
    /// Returns the current steady-clock timestamp in milliseconds.
    /// 取得目前單調時鐘之時間戳記（毫秒）。
    /// </summary>
    /// <returns>Timestamp in milliseconds. / 毫秒時間戳。</returns>
    COMPAT_NODISCARD auto GetCurrentTimestampMs() const noexcept -> std::uint64_t;

    /// <summary>
    /// Refreshes the DPI scale factor from the window's monitor.
    /// 從視窗所在螢幕更新 DPI 縮放比例。
    /// </summary>
    auto UpdateDpiScale() -> void;

    // Native Win32 window handle (atomic for cross-thread WakeUp safety) / 原生 Win32 視窗控制代碼（原子型別確保跨執行緒喚醒安全）
    std::atomic<HWND>         m_hwnd{ nullptr };
    // Cached Win32 device context handle / 快取的裝置內容控制代碼
    HDC                       m_hdc = nullptr;
    // Closed state flag (atomic for cross-thread WakeUp safety) / 關閉狀態旗標（原子型別確保跨執行緒喚醒安全）
    std::atomic<bool>         m_isClosed{ false };
    // Whether TrackMouseEvent(TME_LEAVE) is active / 是否正在追蹤滑鼠離開事件
    bool                      m_isTrackingMouse = false;
    // Current DPI scale factor / 目前 DPI 縮放比例
    float                     m_dpiScale = 1.0f;
    // Coordinate space converter / 座標空間轉換器
    core::CoordinateTransform m_coordTransform{ 1.0f };
    // Client width in physical pixels / 客戶區物理像素寬度
    std::uint32_t             m_width = 800;
    // Client height in physical pixels / 客戶區物理像素高度
    std::uint32_t             m_height = 600;
    // Registered input event callback / 已註冊之輸入事件回呼
    EventCallback             m_eventCallback;
    // Registered paint callback / 已註冊之繪製回呼
    PaintCallback             m_paintCallback;
};

} // namespace win32
} // namespace pal
} // namespace cppui

#endif // _WIN32
