// filepath: include/ui/diagnostics/DirtyRectTracker.hpp
/**
 * @file DirtyRectTracker.hpp
 * @brief Declares DirtyRectTracker for tracking invalidated regions and rendering FPS/dirty-rect overlays
 *        using Pimpl encapsulation.
 *        宣告局部重繪區域追蹤器與 FPS 統計疊加層（採用 Pimpl 封裝）。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Attributes.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/diagnostics/DiagnosticsOptions.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace cppui {
namespace diagnostics {

/// <summary>
/// Dirty rectangle tracker recording invalidated bounds and rendering translucent fade-out overlays and FPS HUD.
/// 局部重繪區域追蹤器 (DirtyRectTracker)，追蹤無效化邊界並在幀繪製末端疊加半透明閃爍高亮與 FPS 統計。
/// </summary>
class DirtyRectTracker {
public:
    /// <summary>
    /// Gets the global DirtyRectTracker singleton instance.
    /// 取得 DirtyRectTracker 單例。
    /// </summary>
    /// <returns>Reference to the singleton instance. / 單例引用。</returns>
    static auto Get() noexcept -> DirtyRectTracker&;

    /// <summary>
    /// Sets global diagnostics options.
    /// 設定全域診斷選項。
    /// </summary>
    /// <param name="options">Diagnostics options configuration. / 診斷選項。</param>
    auto SetOptions(const DiagnosticsOptions& options) -> void;

    /// <summary>
    /// Gets the current global diagnostics options.
    /// 取得全域診斷選項。
    /// </summary>
    /// <returns>Const reference to DiagnosticsOptions. / 診斷選項常數引用。</returns>
    COMPAT_NODISCARD auto GetOptions() const noexcept -> const DiagnosticsOptions&;

    /// <summary>
    /// Records an invalidated dirty rectangle if overlay tracking is enabled.
    /// 記錄重繪區域。
    /// </summary>
    /// <param name="rect">Invalidated rectangular bounds. / 無效化矩形區域。</param>
    auto RecordDirtyRect(const core::Rect& rect) -> void;

    /// <summary>
    /// Clears all recorded dirty rectangles.
    /// 清除所有歷史記錄之重繪區域。
    /// </summary>
    auto ClearDirtyRects() -> void;

    /// <summary>
    /// Gets the number of currently tracked dirty rectangles.
    /// 取得記錄的重繪區域數量。
    /// </summary>
    /// <returns>Number of tracked rectangles. / 矩形數量。</returns>
    COMPAT_NODISCARD auto GetDirtyRectCount() const noexcept -> std::size_t;

    /// <summary>
    /// Pre-reserves internal tracking and merge buffers to prevent per-frame heap allocations.
    /// 預先配置內部追蹤與合併緩衝區容量，消除單幀動態配置。
    /// </summary>
    /// <param name="capacity">Expected maximum rectangle count per frame. / 預估單幀最大矩形數量。</param>
    auto Preallocate(std::size_t capacity) -> void;

    /// <summary>
    /// Clips and merges recorded dirty rectangles in-place using retained capacity buffers (zero steady-state allocs).
    /// 使用保留容量緩衝區執行就地裁剪、排序與聯集合併，消除暫存容器配置抖動。
    /// </summary>
    /// <param name="viewportBounds">Optional viewport clip bounds (ignored if empty). / 選用之視口裁切邊界。</param>
    /// <returns>Read-only span over merged non-overlapping rectangles. / 合併後之唯讀矩形切片。</returns>
    auto MergeDirtyRects(const core::Rect& viewportBounds = core::Rect()) CPPUI_LIFETIMEBOUND -> compat::span<const core::Rect>;

    /// <summary>
    /// Returns the most recently merged dirty rectangles without copying.
    /// 取得最近一次合併後之重繪矩形切片（零拷貝唯讀視圖）。
    /// </summary>
    /// <returns>Read-only span view over merged rectangles. / 唯讀矩形切片視圖。</returns>
    COMPAT_NODISCARD auto GetMergedDirtyRects() const noexcept CPPUI_LIFETIMEBOUND -> compat::span<const core::Rect>;

    /// <summary>
    /// Renders diagnostic overlays (dirty-rect fade-out boxes and FPS HUD) onto the drawing context.
    /// 於繪圖上下文渲染診斷覆蓋層 (含重繪高亮框與 FPS 計數器)。
    /// </summary>
    /// <param name="dc">Target drawing context. / 繪圖上下文。</param>
    /// <param name="windowWidth">Viewport window width in pixels. / 視窗寬度。</param>
    /// <param name="windowHeight">Viewport window height in pixels. / 視窗高度。</param>
    auto RenderOverlay(rendering::DrawingContext& dc, float windowWidth, float windowHeight) -> void;

    /// <summary>
    /// Updates the frame rate statistics using the elapsed frame time.
    /// 更新幀率統計。
    /// </summary>
    /// <param name="frameDeltaSeconds">Elapsed frame time in seconds. / 單幀經過秒數。</param>
    auto UpdateFps(float frameDeltaSeconds) -> void;

    /// <summary>
    /// Gets the current estimated frames per second (FPS).
    /// 取得當前每秒幀數 (FPS)。
    /// </summary>
    /// <returns>Estimated FPS value. / 目前 FPS 估算值。</returns>
    COMPAT_NODISCARD auto GetCurrentFps() const noexcept -> float;

private:
    DirtyRectTracker();
    ~DirtyRectTracker();

    DirtyRectTracker(const DirtyRectTracker&) = delete;
    auto operator=(const DirtyRectTracker&) -> DirtyRectTracker& = delete;

    struct Impl;
    // Deep-const Pimpl pointer / 具深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace diagnostics
} // namespace cppui
