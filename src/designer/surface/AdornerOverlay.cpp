// filepath: src/designer/surface/AdornerOverlay.cpp
/**
 * @file AdornerOverlay.cpp
 * @brief Implementation of design surface adorner overlay rendering routines.
 *        設計表面飾條層繪製器實作。
 */

#include "ui/designer/surface/AdornerOverlay.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>

namespace cppui {
namespace designer {
namespace surface {

namespace {

// Draws a four-edge rectangle outline onto the drawing context
// 於繪圖上下文繪製四邊矩形輪廓線
auto DrawRectOutline(
    rendering::DrawingContext& dc,
    const core::Rect& rect,
    const core::Color color,
    const float strokeWidth
) -> void {
    const float left = rect.x;
    const float top = rect.y;
    const float right = rect.x + rect.width;
    const float bottom = rect.y + rect.height;

    dc.DrawLine(core::Point(left, top), core::Point(right, top), color, strokeWidth);
    dc.DrawLine(core::Point(right, top), core::Point(right, bottom), color, strokeWidth);
    dc.DrawLine(core::Point(right, bottom), core::Point(left, bottom), color, strokeWidth);
    dc.DrawLine(core::Point(left, bottom), core::Point(left, top), color, strokeWidth);
}

} // anonymous namespace

auto AdornerOverlay::RenderGrid(
    rendering::DrawingContext& dc,
    const core::Size& surfaceSize,
    const float gridSize,
    const core::Color gridColor
) -> void {
    if (gridSize <= 2.0f || gridColor.a == 0) {
        return;
    }

    for (float x = gridSize; x < surfaceSize.width; x += gridSize) {
        for (float y = gridSize; y < surfaceSize.height; y += gridSize) {
            dc.DrawRectangle(core::Rect(x, y, 1.0f, 1.0f), gridColor);
        }
    }
}

auto AdornerOverlay::RenderSelection(
    rendering::DrawingContext& dc,
    const core::Rect& bounds,
    const SurfaceOptions& options,
    const bool showHandles
) -> void {
    if (bounds.IsEmpty()) {
        return;
    }

    // 1. Translucent selection fill / 半透明填充背景
    if (options.selectionFillColor.a > 0) {
        dc.DrawRectangle(bounds, options.selectionFillColor);
    }

    // 2. Selection border outline / 邊框四邊線條
    DrawRectOutline(dc, bounds, options.selectionBorderColor, 1.5f);

    // 3. Eight-way resize handle squares / 八向控制點方塊
    if (showHandles) {
        constexpr std::array<HandleType, 8> handles = {
            HandleType::TopLeft,
            HandleType::TopCenter,
            HandleType::TopRight,
            HandleType::MiddleLeft,
            HandleType::MiddleRight,
            HandleType::BottomLeft,
            HandleType::BottomCenter,
            HandleType::BottomRight
        };

        compat::ranges::for_each(handles, [&](const HandleType h) -> void {
            const core::Rect hr = GetHandleRect(bounds, h, options.handleSize);
            dc.DrawRectangle(hr, options.handleColor);
            DrawRectOutline(dc, hr, options.handleBorderColor, 1.0f);
        });
    }
}

auto AdornerOverlay::RenderSnapGuides(
    rendering::DrawingContext& dc,
    const compat::span<const SnapLine> guides
) -> void {
    for (const auto& g : guides) {
        if (g.orientation == SnapOrientation::Vertical) {
            dc.DrawLine(core::Point(g.position, g.start), core::Point(g.position, g.end), g.color, 1.0f);
        } else {
            dc.DrawLine(core::Point(g.start, g.position), core::Point(g.end, g.position), g.color, 1.0f);
        }
    }
}

auto AdornerOverlay::RenderRubberBand(
    rendering::DrawingContext& dc,
    const core::Rect& rect,
    const core::Color borderColor,
    const core::Color fillColor
) -> void {
    if (rect.IsEmpty()) {
        return;
    }

    if (fillColor.a > 0) {
        dc.DrawRectangle(rect, fillColor);
    }

    DrawRectOutline(dc, rect, borderColor, 1.0f);
}

auto AdornerOverlay::RenderInsertionIndicator(
    rendering::DrawingContext& dc,
    const core::Point p1,
    const core::Point p2,
    const core::Color color
) -> void {
    dc.DrawLine(p1, p2, color, 2.0f);
}

} // namespace surface
} // namespace designer
} // namespace cppui
