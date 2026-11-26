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
#include <string>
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

    compat::ranges::for_each(edges, [&dc, color, strokeWidth](const auto& segment) -> void {
        dc.DrawLine(segment.first, segment.second, color, strokeWidth);
    });
}

} // namespace

// Private Pimpl state / 私有 Pimpl 狀態
struct DirtyRectTracker::Impl final {
    DiagnosticsOptions     options;
    std::vector<TimedRect> dirtyRects;
    float                  currentFps = 60.0f;
    float                  fpsAccumulator = 0.0f;
    std::uint32_t          frameCount = 0;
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

    // 1. Render fading dirty rectangle overlays and prune expired records / 繪製局部重繪區域淡出覆蓋層並淘汰過期紀錄
    if (m_impl->options.enableDirtyRectOverlay && !m_impl->dirtyRects.empty()) {
        const std::uint32_t durationMs = m_impl->options.overlayDurationMs;
        std::vector<TimedRect> surviving;
        surviving.reserve(m_impl->dirtyRects.size());

        auto activeRects = m_impl->dirtyRects | compat::views::filter(
            [&now, durationMs](const TimedRect& tr) noexcept -> bool {
                const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tr.timestamp).count();
                return elapsed < static_cast<std::int64_t>(durationMs);
            }
        );

        compat::ranges::for_each(activeRects, [&dc, &now, durationMs, &surviving](const TimedRect& tr) -> void {
            surviving.push_back(tr);

            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tr.timestamp).count();
            const float rawRatio = (durationMs > 0)
                ? (1.0f - static_cast<float>(elapsed) / static_cast<float>(durationMs))
                : 0.0f;
            const float alphaRatio = compat::clamp(rawRatio, 0.0f, 1.0f);
            const auto fillAlpha = static_cast<std::uint8_t>(alphaRatio * 60.0f);
            const auto strokeAlpha = static_cast<std::uint8_t>(alphaRatio * 200.0f);

            dc.DrawRectangle(tr.rect, core::Color(255, 60, 60, fillAlpha));
            DrawRectOutline(dc, tr.rect, core::Color(255, 30, 30, strokeAlpha), 1.5f);
        });

        m_impl->dirtyRects = std::move(surviving);
    }

    // 2. Render floating FPS counter HUD capsule / 繪製幀率與效能 HUD 懸浮膠囊
    if (m_impl->options.showFpsCounter) {
        const float bannerW = 120.0f;
        const float bannerH = 26.0f;
        const float bannerX = (std::max)(0.0f, windowWidth - bannerW - 12.0f);
        const float bannerY = 12.0f;

        const core::Rect bannerRect(bannerX, bannerY, bannerW, bannerH);
        dc.DrawRoundedRectangle(bannerRect, 4.0f, core::Color(0, 0, 0, 190));

        const std::string fpsText = compat::format("FPS: {:.1f}", static_cast<double>(m_impl->currentFps));
        const text::Font font("Segoe UI", 12.0f);
        dc.DrawText(fpsText, core::Point(bannerX + 12.0f, bannerY + 5.0f), font, core::Color(80, 240, 120, 255));
    }
}

} // namespace diagnostics
} // namespace cppui
