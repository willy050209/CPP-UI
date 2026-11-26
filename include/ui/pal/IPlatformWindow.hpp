// filepath: include/ui/pal/IPlatformWindow.hpp
/**
 * @file IPlatformWindow.hpp
 * @brief Declares the IPlatformWindow platform abstraction layer interface and WindowDesc configuration struct.
 *        宣告 IPlatformWindow 跨平台視窗抽象層介面與 WindowDesc 組態描述結構。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/pal/RawInputEvent.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Window creation descriptor specifying initial geometry, title, and window chrome flags.
/// 視窗建構描述符，指定初始尺寸、標題與視窗外觀旗標。
/// </summary>
struct WindowDesc {
    // Initial window title (UTF-8) / 初始視窗標題
    compat::string_view title = "CPPUI Window";
    // Initial logical width in points / 初始邏輯寬度
    std::uint32_t width = 800;
    // Initial logical height in points / 初始邏輯高度
    std::uint32_t height = 600;
    // Whether the window can be resized by the user / 是否允許使用者調整大小
    bool resizable = true;
    // Whether the window is shown immediately upon creation / 建立時是否立即顯示
    bool visible = true;
    // Whether the window has native titlebar and borders / 是否顯示原生標題列與邊框
    bool decorated = true;
    // Whether to center the window on the primary screen / 是否置中於主螢幕
    bool centerScreen = true;
};

/// <summary>
/// Cross-platform abstract window interface (PAL).
/// 跨平台抽象視窗介面 (PAL)。
/// </summary>
class IPlatformWindow {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IPlatformWindow() = default;

    // Window lifecycle control / 視窗生命週期控制

    /// <summary>
    /// Shows the window on screen.
    /// 顯示視窗。
    /// </summary>
    virtual auto Show() -> void = 0;

    /// <summary>
    /// Hides the window from screen.
    /// 隱藏視窗。
    /// </summary>
    virtual auto Hide() -> void = 0;

    /// <summary>
    /// Closes the window and releases native resources.
    /// 關閉視窗。
    /// </summary>
    virtual auto Close() -> void = 0;

    /// <summary>
    /// Checks whether the window has been closed.
    /// 檢查視窗是否已關閉。
    /// </summary>
    /// <returns>True if closed, otherwise false. / 若已關閉傳回 true。</returns>
    COMPAT_NODISCARD virtual auto IsClosed() const noexcept -> bool = 0;

    // Geometry and title / 幾何與標題

    /// <summary>
    /// Gets the logical window size in device-independent points.
    /// 取得視窗邏輯尺寸 (點)。
    /// </summary>
    /// <returns>Logical window size. / Size 邏輯尺寸。</returns>
    COMPAT_NODISCARD virtual auto GetSize() const noexcept -> core::Size = 0;

    /// <summary>
    /// Sets the logical window size.
    /// 設定視窗邏輯尺寸。
    /// </summary>
    /// <param name="width">Logical width. / 邏輯寬度。</param>
    /// <param name="height">Logical height. / 邏輯高度。</param>
    virtual auto SetSize(std::uint32_t width, std::uint32_t height) -> void = 0;

    /// <summary>
    /// Gets the physical framebuffer pixel dimensions.
    /// 取得像素幀緩衝區實體尺寸 (實體像素)。
    /// </summary>
    /// <returns>Physical framebuffer size. / Size 實體尺寸。</returns>
    COMPAT_NODISCARD virtual auto GetFramebufferSize() const noexcept -> core::Size = 0;

    /// <summary>
    /// Gets the current monitor High-DPI scale factor.
    /// 取得當前螢幕 High-DPI 縮放比例。
    /// </summary>
    /// <returns>DPI scale factor (e.g., 1.0f, 1.25f, 2.0f). / DPI 縮放因子。</returns>
    COMPAT_NODISCARD virtual auto GetDpiScale() const noexcept -> float = 0;

    /// <summary>
    /// Sets the window title text.
    /// 設定視窗標題。
    /// </summary>
    /// <param name="title">UTF-8 title string view. / 標題文字視圖。</param>
    virtual auto SetTitle(compat::string_view title) -> void = 0;

    // Native window handle (e.g., Win32 HWND, Cocoa NSWindow, Wayland wl_surface)
    // 原生控制代碼 (例如 Win32 HWND, Cocoa NSWindow, Wayland wl_surface)

    /// <summary>
    /// Gets the underlying native platform window handle.
    /// 取得原生平台視窗控制代碼 (如 HWND)。
    /// </summary>
    /// <returns>Opaque native handle pointer. / 原生指標/代碼。</returns>
    COMPAT_NODISCARD virtual auto GetNativeHandle() const noexcept -> void* = 0;

    // Event notification callbacks / 事件通知回呼

    // Raw input event callback delegate / 事件通知回呼委派
    using EventCallback = std::function<void(const RawInputEvent&)>;

    /// <summary>
    /// Sets the raw input event callback.
    /// 設定原始輸入事件回呼函式。
    /// </summary>
    /// <param name="callback">Event callback delegate. / 事件回呼委派。</param>
    virtual auto SetEventCallback(EventCallback callback) -> void = 0;

    // Message polling and waiting / 訊息輪詢與等待

    /// <summary>
    /// Non-blocking poll of the native platform event queue.
    /// 非阻塞輪詢原生平台事件佇列。
    /// </summary>
    virtual auto PollEvents() -> void = 0;

    /// <summary>
    /// Blocking wait on the native platform event queue up to the given timeout.
    /// 阻塞等待原生平台事件佇列。
    /// </summary>
    /// <param name="timeoutMs">Timeout in milliseconds; -1 means wait indefinitely. / 逾時毫秒數，-1 表示無限等待。</param>
    /// <returns>True if events were processed, false on timeout. / 若有事件處理傳回 true，若逾時傳回 false。</returns>
    virtual auto WaitEvents(std::int32_t timeoutMs = -1) -> bool = 0;

    /// <summary>
    /// Wakes up a blocked WaitEvents call across threads.
    /// 喚醒處於 WaitEvents 等待狀態的原生訊息迴圈 (支援跨執行緒調用)。
    /// </summary>
    virtual auto WakeUp() -> void = 0;

    /// <summary>
    /// Requests the native platform to schedule a window redraw.
    /// 向原生平台請求觸發視窗重繪。
    /// </summary>
    virtual auto RequestRedraw() -> void = 0;

    // Immediate paint callback delegate / 即時重繪渲染回呼委派
    using PaintCallback = std::function<void()>;

    /// <summary>
    /// Sets the paint callback invoked when the window needs redrawing.
    /// 設定重繪渲染回呼函式。
    /// </summary>
    /// <param name="callback">Paint callback delegate. / 重繪回呼委派。</param>
    virtual auto SetPaintCallback(PaintCallback callback) -> void = 0;

    /// <summary>
    /// Presents a 32-bit BGRA/RGBA pixel buffer to the window surface (span overload).
    /// 將 32-bit BGRA/RGBA 像素緩衝區呈現在視窗表面 (span 多載)。
    /// </summary>
    /// <param name="pixelBuffer">Pixel buffer span. / 像素緩衝區 span。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    virtual auto PresentFramebuffer(
        compat::span<const std::uint32_t> pixelBuffer,
        std::uint32_t width,
        std::uint32_t height
    ) -> void = 0;

    /// <summary>
    /// Convenience raw-pointer overload forwarding to PresentFramebuffer(span, ...).
    /// 幀緩衝呈現 raw 指標便利多載。
    /// </summary>
    /// <param name="pixelBuffer">Pixel buffer pointer. / 像素緩衝區指標。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    auto PresentFramebuffer(
        const std::uint32_t* pixelBuffer,
        std::uint32_t width,
        std::uint32_t height
    ) -> void {
        if (pixelBuffer && width > 0 && height > 0) {
            PresentFramebuffer(
                compat::span<const std::uint32_t>(pixelBuffer, static_cast<std::size_t>(width) * height),
                width,
                height
            );
        }
    }

    /// <summary>
    /// Sets the IME candidate and composition anchor rectangle in logical pixels relative to the client area.
    /// 設定 IME 候選字窗與組字視窗之錨定矩形（以邏輯像素為單位，相對於視窗客戶區左上角）。
    /// </summary>
    /// <param name="caretRect">Bounding rectangle of the caret. / 游標所在邊界矩形。</param>
    virtual auto SetImeCompositionWindow([[maybe_unused]] const core::Rect& caretRect) -> void {}
};

} // namespace pal
} // namespace cppui
