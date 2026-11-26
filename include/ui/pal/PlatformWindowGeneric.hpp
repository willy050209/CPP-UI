// filepath: include/ui/pal/PlatformWindowGeneric.hpp
/**
 * @file PlatformWindowGeneric.hpp
 * @brief Declares PlatformWindowGeneric using the Pimpl idiom with deep const propagation
 *        for cross-platform headless and testing environments.
 *        宣告採用具深層常數傳播之 Pimpl 模式實作的 PlatformWindowGeneric，
 *        提供跨平台無頭環境與單元測試虛擬視窗。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Pure C++ cross-platform generic window implementation (Generic PAL Window) using Pimpl encapsulation.
/// Provides an in-memory framebuffer and thread-safe event queue for headless CI, unit tests, and offscreen rendering.
/// 跨平台通用純 C++ 視窗實作 (Generic PAL Window)，採用 Pimpl 封裝。
/// 內建記憶體 Framebuffer 容器與執行緒安全事件佇列，適用於 Headless CI、單元測試與離線渲染。
/// </summary>
class PlatformWindowGeneric : public IPlatformWindow {
public:
    /// <summary>
    /// Constructs a generic virtual window instance from the provided descriptor.
    /// 建構跨平台通用虛擬視窗實例。
    /// </summary>
    /// <param name="desc">Window configuration descriptor. / 視窗組態描述項。</param>
    explicit PlatformWindowGeneric(const WindowDesc& desc = WindowDesc{});

    /// <summary>
    /// Virtual destructor defined in the implementation unit where Impl is a complete type.
    /// 虛擬解構子，於實作檔中定義以滿足完整 Impl 型別需求。
    /// </summary>
    ~PlatformWindowGeneric() override;

    // Non-copyable, movable / 禁止拷貝，允許移動
    PlatformWindowGeneric(const PlatformWindowGeneric&) = delete;
    auto operator=(const PlatformWindowGeneric&) -> PlatformWindowGeneric& = delete;
    PlatformWindowGeneric(PlatformWindowGeneric&&) noexcept;
    auto operator=(PlatformWindowGeneric&&) noexcept -> PlatformWindowGeneric&;

    // Window lifecycle control / 視窗生命週期控制

    /// <summary>
    /// Shows the virtual window and requests a redraw.
    /// 顯示虛擬視窗並請求重繪。
    /// </summary>
    auto Show() -> void override;

    /// <summary>
    /// Hides the virtual window.
    /// 隱藏虛擬視窗。
    /// </summary>
    auto Hide() -> void override;

    /// <summary>
    /// Closes the virtual window and dispatches a WindowClose event.
    /// 關閉虛擬視窗並派發關閉事件。
    /// </summary>
    auto Close() -> void override;

    /// <summary>
    /// Checks whether the virtual window is closed.
    /// 檢查虛擬視窗是否已關閉。
    /// </summary>
    /// <returns>True if closed, otherwise false. / 若已關閉傳回 true。</returns>
    COMPAT_NODISCARD auto IsClosed() const noexcept -> bool override;

    // Geometry and title / 幾何與標題

    /// <summary>
    /// Gets the logical window size.
    /// 取得視窗邏輯尺寸。
    /// </summary>
    /// <returns>Logical window size. / 邏輯尺寸。</returns>
    COMPAT_NODISCARD auto GetSize() const noexcept -> core::Size override;

    /// <summary>
    /// Sets the logical window size and dispatches a resize event.
    /// 設定視窗邏輯尺寸並派發尺寸變更事件。
    /// </summary>
    /// <param name="width">Logical width. / 邏輯寬度。</param>
    /// <param name="height">Logical height. / 邏輯高度。</param>
    auto SetSize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Gets the physical framebuffer size scaled by DPI.
    /// 取得依 DPI 縮放之物理幀緩衝區尺寸。
    /// </summary>
    /// <returns>Physical framebuffer size. / 物理幀緩衝區尺寸。</returns>
    COMPAT_NODISCARD auto GetFramebufferSize() const noexcept -> core::Size override;

    /// <summary>
    /// Gets the current DPI scale factor.
    /// 取得當前 DPI 縮放比例。
    /// </summary>
    /// <returns>DPI scale factor. / DPI 縮放因子。</returns>
    COMPAT_NODISCARD auto GetDpiScale() const noexcept -> float override;

    /// <summary>
    /// Sets the DPI scale factor and dispatches a DpiChanged event if changed.
    /// 設定 DPI 縮放比例，若有變更則派發 DpiChanged 事件。
    /// </summary>
    /// <param name="dpiScale">New DPI scale factor. / DPI 縮放因子。</param>
    auto SetDpiScale(float dpiScale) noexcept -> void;

    /// <summary>
    /// Sets the window title.
    /// 設定視窗標題。
    /// </summary>
    /// <param name="title">UTF-8 title string view. / 標題字串視圖。</param>
    auto SetTitle(compat::string_view title) -> void override;

    /// <summary>
    /// Gets the current window title.
    /// 取得視窗標題。
    /// </summary>
    /// <returns>Title string view. / 標題字串視圖。</returns>
    COMPAT_NODISCARD auto GetTitle() const noexcept -> compat::string_view;

    // Native handle (returns nullptr or an externally injected mock handle)
    // 原生控制代碼 (通用視窗回傳 nullptr 或由外部注入的虛擬控制代碼)

    /// <summary>
    /// Gets the virtual native handle.
    /// 取得虛擬原生控制代碼。
    /// </summary>
    /// <returns>Native handle pointer. / 原生控制代碼指標。</returns>
    COMPAT_NODISCARD auto GetNativeHandle() const noexcept -> void* override;

    /// <summary>
    /// Sets an externally injected virtual native handle.
    /// 設定外部注入的虛擬原生控制代碼。
    /// </summary>
    /// <param name="handle">Virtual native pointer. / 虛擬原生指標。</param>
    auto SetNativeHandle(void* handle) noexcept -> void;

    // Event notification and dispatching / 事件通知與調度

    /// <summary>
    /// Sets the raw input event callback.
    /// 設定原始輸入事件回呼函式。
    /// </summary>
    /// <param name="callback">Event callback delegate. / 事件回呼委派。</param>
    auto SetEventCallback(EventCallback callback) -> void override;

    /// <summary>
    /// Drains queued events and dispatches pending redraws.
    /// 輪詢並派發佇列中之事件與重繪請求。
    /// </summary>
    auto PollEvents() -> void override;

    /// <summary>
    /// Waits for queued events or redraw requests up to the specified timeout.
    /// 阻塞等待事件或重繪請求直到逾時。
    /// </summary>
    /// <param name="timeoutMs">Timeout in milliseconds; -1 waits indefinitely. / 逾時毫秒數，-1 表示無限等待。</param>
    /// <returns>True if not closed and polled, false if closed. / 若視窗未關閉並完成輪詢傳回 true，否則傳回 false。</returns>
    auto WaitEvents(std::int32_t timeoutMs = -1) -> bool override;

    /// <summary>
    /// Wakes up a blocked WaitEvents call.
    /// 喚醒處於等待狀態的 WaitEvents 呼叫。
    /// </summary>
    auto WakeUp() -> void override;

    // Redraw requests / 觸發視窗重繪請求

    /// <summary>
    /// Marks a redraw as pending and wakes waiting threads.
    /// 標記待處理重繪並喚醒等待執行緒。
    /// </summary>
    auto RequestRedraw() -> void override;

    /// <summary>
    /// Sets the paint callback.
    /// 設定重繪渲染回呼函式。
    /// </summary>
    /// <param name="callback">Paint callback delegate. / 重繪回呼委派。</param>
    auto SetPaintCallback(PaintCallback callback) -> void override;

    // Framebuffer presentation / 幀緩衝呈現

    /// <summary>
    /// Copies a 32-bit pixel buffer into the internal framebuffer snapshot.
    /// 將 32-bit 像素緩衝區複製至內部幀緩衝區快照。
    /// </summary>
    /// <param name="pixelBuffer">Source pixel buffer span. / 來源像素緩衝區 span。</param>
    /// <param name="width">Buffer width in pixels. / 緩衝區寬度。</param>
    /// <param name="height">Buffer height in pixels. / 緩衝區高度。</param>
    auto PresentFramebuffer(
        compat::span<const std::uint32_t> pixelBuffer,
        std::uint32_t width,
        std::uint32_t height
    ) -> void override;

    // Cross-platform testing and headless helpers / 跨平台測試與 Headless 專用輔助方法

    /// <summary>
    /// Injects an external raw input event into the queue for dispatch on the next PollEvents() call.
    /// 手動注入外部輸入事件至事件佇列，於下次 PollEvents() 時派發至回呼。
    /// </summary>
    /// <param name="event">Raw input event structure reference. / 原始輸入事件結構引用。</param>
    auto InjectEvent(const RawInputEvent& event) -> void;

    /// <summary>
    /// Gets a read-only view of the stored framebuffer pixels.
    /// 取得當前視窗所保存的 Framebuffer 像素視圖。
    /// </summary>
    /// <returns>Read-only span of 32-bit BGRA/RGBA pixels. / 包含 32-bit BGRA/RGBA 像素之唯讀 span。</returns>
    COMPAT_NODISCARD auto GetFramebufferPixels() const noexcept -> compat::span<const std::uint32_t>;

    /// <summary>
    /// Checks whether a redraw request is pending.
    /// 檢查是否有待處理的重繪請求。
    /// </summary>
    /// <returns>True if a redraw is pending. / 若有待處理重繪傳回 true。</returns>
    COMPAT_NODISCARD auto HasPendingRedraw() const noexcept -> bool;

    /// <summary>
    /// Clears the pending redraw flag.
    /// 清除重繪標記 (通常由測試 harness 或渲染循環呼叫)。
    /// </summary>
    auto ClearRedrawRequest() noexcept -> void;

private:
    // Forward declaration of private implementation / 私有實作前置宣告
    struct Impl;
    // Deep-const Pimpl pointer / 具備深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace pal
} // namespace cppui
