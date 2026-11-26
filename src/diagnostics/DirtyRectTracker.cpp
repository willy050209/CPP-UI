// filepath: src/diagnostics/DirtyRectTracker.cpp
/**
 * @file DirtyRectTracker.cpp
 * @brief Implements DirtyRectTracker using Pimpl encapsulation, declarative ranges filtering,
 *        and FPS/dirty-rect HUD rendering.
 *        實作局部重繪區域追蹤器（採用 Pimpl 封裝），提供宣告式區域過濾與 FPS HUD 繪製。
 */

#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/text/Font.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <utility>
#include <vector>

namespace cppui {
namespace diagnostics {

namespace {

// Timestamped dirty rectangle record / 帶時間戳記的重繪矩形紀錄
struct TimedRect final {
    core::Rect                            rect;
    std::chrono::steady_clock::time_point timestamp;
};

// Draws a four-edge rectangular outline without duplicating DrawLine calls / 繪製矩形四邊外框線條
static auto DrawRectOutline(
    rendering::DrawingContext& dc,
    const core::Rect& rect,
    const core::Color color,
    const float strokeWidth
) -> void {
    const std::array<std::pair<core::Point, core::Point>, 4> edges = {{
        { core::Point(rect.x, rect.y),        core::Point(rect.Right(), rect.y) },
        { core::Point(rect.x, rect.Bottom()), core::Point(rect.Right(), rect.Bottom()) },
        { core::Point(rect.x, rect.y),        core::Point(rect.x, rect.Bottom()) },
        { core::Point(rect.Right(), rect.y),  core::Point(rect.Right(), rect.Bottom()) }
    }};

    for (const auto& segment : edges) {
        dc.DrawLine(segment.first, segment.second, color, strokeWidth);
    }
}

COMPAT_NODISCARD auto IntersectOrPassRect(
    const core::Rect& r,
    const core::Rect& viewport
) noexcept -> core::Rect {
    if (viewport.width <= 0.0f || viewport.height <= 0.0f) {
        return r;
    }
    const float x0 = (std::max)(r.x, viewport.x);
    const float y0 = (std::max)(r.y, viewport.y);
    const float x1 = (std::min)(r.Right(), viewport.Right());
    const float y1 = (std::min)(r.Bottom(), viewport.Bottom());
    if (x1 <= x0 || y1 <= y0) {
        return core::Rect();
    }
    return core::Rect(x0, y0, x1 - x0, y1 - y0);
}

COMPAT_NODISCARD auto RectsTouchOrOverlap(const core::Rect& a, const core::Rect& b) noexcept -> bool {
    return a.x <= b.Right() && a.Right() >= b.x && a.y <= b.Bottom() && a.Bottom() >= b.y;
}

COMPAT_NODISCARD auto UnionRects(const core::Rect& a, const core::Rect& b) noexcept -> core::Rect {
    const float x0 = (std::min)(a.x, b.x);
    const float y0 = (std::min)(a.y, b.y);
    const float x1 = (std::max)(a.Right(), b.Right());
    const float y1 = (std::max)(a.Bottom(), b.Bottom());
    return core::Rect(x0, y0, x1 - x0, y1 - y0);
}

} // namespace

// Private Pimpl state / 私有 Pimpl 狀態
struct DirtyRectTracker::Impl final {
    static constexpr std::size_t kDefaultReserveCapacity = 512;

    DiagnosticsOptions     options;
    std::vector<TimedRect> dirtyRects;
    std::vector<core::Rect> mergedRects;
    float                  currentFps = 60.0f;
    float                  fpsAccumulator = 0.0f;
    std::uint32_t          frameCount = 0;

    Impl() {
        dirtyRects.reserve(kDefaultReserveCapacity);
        mergedRects.reserve(kDefaultReserveCapacity);
    }
};

auto DirtyRectTracker::Get() noexcept -> DirtyRectTracker& {
    static DirtyRectTracker s_instance;
    return s_instance;
}

DirtyRectTracker::DirtyRectTracker()
    : m_impl(std::make_unique<Impl>()) {}

DirtyRectTracker::~DirtyRectTracker() = default;

auto DirtyRectTracker::SetOptions(const DiagnosticsOptions& options) -> void {
    m_impl->options = options;
    if (!m_impl->options.enableDirtyRectOverlay) {
        m_impl->dirtyRects.clear();
    }
}

auto DirtyRectTracker::GetOptions() const noexcept -> const DiagnosticsOptions& {
    return m_impl->options;
}

auto DirtyRectTracker::RecordDirtyRect(const core::Rect& rect) -> void {
    if (!m_impl->options.enableDirtyRectOverlay) {
        return;
    }
    if (rect.width <= 0.0f || rect.height <= 0.0f) {
        return;
    }

    m_impl->dirtyRects.push_back(TimedRect{ rect, std::chrono::steady_clock::now() });
}

auto DirtyRectTracker::ClearDirtyRects() -> void {
    m_impl->dirtyRects.clear();
}

auto DirtyRectTracker::GetDirtyRectCount() const noexcept -> std::size_t {
    return m_impl->dirtyRects.size();
}

auto DirtyRectTracker::Preallocate(const std::size_t capacity) -> void {
    m_impl->dirtyRects.reserve(capacity);
    m_impl->mergedRects.reserve(capacity);
}

auto DirtyRectTracker::MergeDirtyRects(const core::Rect& viewportBounds) -> compat::span<const core::Rect> {
    std::vector<core::Rect>& merged = m_impl->mergedRects;
    merged.clear();

    for (const TimedRect& entry : m_impl->dirtyRects) {
        const core::Rect clipped = IntersectOrPassRect(entry.rect, viewportBounds);
        if (clipped.width > 0.0f && clipped.height > 0.0f) {
            merged.push_back(clipped);
        }
    }

    if (merged.size() <= 1) {
        return compat::span<const core::Rect>(merged.data(), merged.size());
    }

    std::sort(
        merged.begin(),
        merged.end(),
        [](const core::Rect& lhs, const core::Rect& rhs) noexcept -> bool {
            if (lhs.x != rhs.x) {
                return lhs.x < rhs.x;
            }
            return lhs.y < rhs.y;
        }
    );

    // Compact overlapping or adjacent dirty regions in-place without extra heap allocations
    // 就地合併重疊或相鄰之重繪矩形，零額外堆積配置
    std::size_t writeIdx = 0;
    for (std::size_t i = 0; i < merged.size(); ++i) {
        const core::Rect& cand = merged[i];
        bool coalesced = false;
        for (std::size_t j = 0; j < writeIdx; ++j) {
            if (RectsTouchOrOverlap(merged[j], cand)) {
                merged[j] = UnionRects(merged[j], cand);
                coalesced = true;
                break;
            }
        }
        if (!coalesced) {
            merged[writeIdx] = cand;
            ++writeIdx;
        }
    }
    merged.resize(writeIdx);

    return compat::span<const core::Rect>(merged.data(), merged.size());
}

auto DirtyRectTracker::GetMergedDirtyRects() const noexcept -> compat::span<const core::Rect> {
    return compat::span<const core::Rect>(m_impl->mergedRects.data(), m_impl->mergedRects.size());
}

auto DirtyRectTracker::UpdateFps(const float frameDeltaSeconds) -> void {
    if (frameDeltaSeconds <= 0.0f) {
        return;
    }
    m_impl->fpsAccumulator += frameDeltaSeconds;
    m_impl->frameCount++;

    if (m_impl->fpsAccumulator >= 0.5f) {
        m_impl->currentFps = static_cast<float>(m_impl->frameCount) / m_impl->fpsAccumulator;
        m_impl->frameCount = 0;
        m_impl->fpsAccumulator = 0.0f;
    }
}

auto DirtyRectTracker::GetCurrentFps() const noexcept -> float {
    return m_impl->currentFps;
}

auto DirtyRectTracker::RenderOverlay(
    rendering::DrawingContext& dc,
    const float windowWidth,
    const float windowHeight
) -> void {
    if (windowWidth <= 0.0f || windowHeight <= 0.0f) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();

    // 1. Render fading dirty rectangle overlays and prune expired records in-place (zero allocations)
    // 繪製局部重繪區域淡出覆蓋層並就地淘汰過期紀錄（零堆積配置）
    if (m_impl->options.enableDirtyRectOverlay && !m_impl->dirtyRects.empty()) {
        const std::uint32_t durationMs = m_impl->options.overlayDurationMs;
        std::size_t writeIdx = 0;
        const std::size_t total = m_impl->dirtyRects.size();

        for (std::size_t i = 0; i < total; ++i) {
            const TimedRect tr = m_impl->dirtyRects[i];
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tr.timestamp).count();
            if (elapsed >= static_cast<std::int64_t>(durationMs)) {
                continue;
            }

            m_impl->dirtyRects[writeIdx] = tr;
            ++writeIdx;

            const float rawRatio = (durationMs > 0)
                ? (1.0f - static_cast<float>(elapsed) / static_cast<float>(durationMs))
                : 0.0f;
            const float alphaRatio = compat::clamp(rawRatio, 0.0f, 1.0f);
            const auto fillAlpha = static_cast<std::uint8_t>(alphaRatio * 60.0f);
            const auto strokeAlpha = static_cast<std::uint8_t>(alphaRatio * 200.0f);

            dc.DrawRectangle(tr.rect, core::Color(255, 60, 60, fillAlpha));
            DrawRectOutline(dc, tr.rect, core::Color(255, 30, 30, strokeAlpha), 1.5f);
        }

        m_impl->dirtyRects.resize(writeIdx);
    }

    // 2. Render floating FPS counter HUD capsule with stack-formatted string (zero heap alloc)
    // 繪製幀率與效能 HUD 懸浮膠囊（使用堆疊字元緩衝區避免堆積配置）
    if (m_impl->options.showFpsCounter) {
        const float bannerW = 120.0f;
        const float bannerH = 26.0f;
        const float bannerX = (std::max)(0.0f, windowWidth - bannerW - 12.0f);
        const float bannerY = 12.0f;

        const core::Rect bannerRect(bannerX, bannerY, bannerW, bannerH);
        dc.DrawRoundedRectangle(bannerRect, 4.0f, core::Color(0, 0, 0, 190));

        std::array<char, 32> fpsBuffer{};
        const std::int32_t written = static_cast<std::int32_t>(std::snprintf(
            fpsBuffer.data(),
            fpsBuffer.size(),
            "FPS: %.1f",
            static_cast<double>(m_impl->currentFps)
        ));
        const std::size_t fpsLen = (written > 0)
            ? (std::min)(static_cast<std::size_t>(written), fpsBuffer.size() - 1)
            : 0;
        const text::Font font("Segoe UI", 12.0f);
        dc.DrawText(
            compat::string_view(fpsBuffer.data(), fpsLen),
            core::Point(bannerX + 12.0f, bannerY + 5.0f),
            font,
            core::Color(80, 240, 120, 255)
        );
    }
}

} // namespace diagnostics
} // namespace cppui
