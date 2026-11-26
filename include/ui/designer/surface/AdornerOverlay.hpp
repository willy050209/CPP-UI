// filepath: include/ui/designer/surface/AdornerOverlay.hpp
/**
 * @file AdornerOverlay.hpp
 * @brief Design surface adorner renderer for selection boxes, eight-way handles, snap guides, rubber-band boxes, and insertion lines.
 *        設計表面飾條層（八向控制框、智慧對齊導引線、框選框與插入指示線）繪製器。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/designer/surface/SurfaceTypes.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Adorner overlay renderer recording selection frames, handles, snap guides, and rubber-band boxes into a DrawingContext.
/// 飾條繪製器 (AdornerOverlay)，負責將選取框、Handle 方塊、吸附導引線與框選框錄製至 DrawingContext。
/// </summary>
class CPPUI_API AdornerOverlay {
public:
    /// <summary>
    /// Renders the canvas background grid dots.
    /// 繪製畫布背景網格 (Grid Dots)。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖錄製上下文。</param>
    /// <param name="surfaceSize">Total canvas surface size. / 畫布總體尺寸。</param>
    /// <param name="gridSize">Grid spacing in DIP. / 網格間距 (DIP)。</param>
    /// <param name="gridColor">Grid dot color. / 網格色彩。</param>
    static auto RenderGrid(
        rendering::DrawingContext& dc,
        const core::Size& surfaceSize,
        float gridSize,
        core::Color gridColor
    ) -> void;

    /// <summary>
    /// Renders a selection border and optional eight-way resize handles.
    /// 繪製單一或群組選取框與八向 Resize 控制點。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖錄製上下文。</param>
    /// <param name="bounds">Selection bounding rectangle. / 選取邊界矩形。</param>
    /// <param name="options">Surface options configuration. / 表面選項組態。</param>
    /// <param name="showHandles">Whether to draw eight-way handles (false for secondary multi-selections). / 是否繪製八向控制柄（多選時副選項可設為 false）。</param>
    static auto RenderSelection(
        rendering::DrawingContext& dc,
        const core::Rect& bounds,
        const SurfaceOptions& options,
        bool showHandles = true
    ) -> void;

    /// <summary>
    /// Renders currently active smart alignment snap guide lines.
    /// 繪製當前啟動之智慧吸附導引線。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖錄製上下文。</param>
    /// <param name="guides">Span of active snap guides. / 吸附導引線清單。</param>
    static auto RenderSnapGuides(
        rendering::DrawingContext& dc,
        compat::span<const SnapLine> guides
    ) -> void;

    /// <summary>
    /// Renders the rectangular rubber-band selection box dragged by the pointer.
    /// 繪製滑鼠拉出之矩形框選框 (Rubber-band selection box)。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖錄製上下文。</param>
    /// <param name="rect">Rubber-band rectangle. / 框選矩形。</param>
    /// <param name="borderColor">Border color. / 邊框色彩。</param>
    /// <param name="fillColor">Fill color. / 填色色彩。</param>
    static auto RenderRubberBand(
        rendering::DrawingContext& dc,
        const core::Rect& rect,
        core::Color borderColor,
        core::Color fillColor
    ) -> void;

    /// <summary>
    /// Renders a container drop insertion indicator line.
    /// 繪製容器插入點之導引線 (Drop Insertion Indicator)。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖錄製上下文。</param>
    /// <param name="p1">Indicator start point. / 插入指示線起點。</param>
    /// <param name="p2">Indicator end point. / 插入指示線終點。</param>
    /// <param name="color">Indicator color. / 指示線色彩。</param>
    static auto RenderInsertionIndicator(
        rendering::DrawingContext& dc,
        core::Point p1,
        core::Point p2,
        core::Color color
    ) -> void;
};

} // namespace surface
} // namespace designer
} // namespace cppui
