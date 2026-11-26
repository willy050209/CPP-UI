// filepath: include/ui/rendering/DrawingContext.hpp
/**
 * @file DrawingContext.hpp
 * @brief Drawing context recording interface that serializes geometric and text commands
 *        into a DisplayList without directly triggering GPU or CPU rasterization.
 *        繪圖上下文錄製介面，將圖元與文字繪製命令序列化至 DisplayList，不直接觸發 GPU 或 CPU 光柵化。
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextLayout.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/GraphicsResourcePool.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Pen.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Public canvas recording interface (DrawingContext).
/// UI controls emit pure scalar draw commands here, serializing operations into DisplayList.
/// 公開畫布錄製抽象介面 (DrawingContext)。
/// UI 控制項在此產生純量繪製命令，將操作序列化寫入 DisplayList，不直接觸發 GPU/光柵化。
/// </summary>
class DrawingContext {
public:
    /// <summary>
    /// Constructs a DrawingContext bound to the target DisplayList.
    /// 建構畫布錄製上下文並綁定目標顯示清單。
    /// </summary>
    /// <param name="displayList">Target DisplayList reference. / 目標顯示清單引用。</param>
    explicit DrawingContext(DisplayList& displayList) noexcept
        : m_displayList(displayList) {}

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~DrawingContext() = default;

    /// <summary>
    /// Records a filled rectangle drawing command using a SolidBrush value.
    /// 使用純色畫刷值錄製填色矩形繪製指令。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="brush">Solid fill brush value. / 純色填色畫刷值。</param>
    auto DrawRectangle(const core::Rect& rect, const graphics::SolidBrush& brush) -> void {
        DrawRectangle(rect, brush.GetColor());
    }

    /// <summary>
    /// Records a filled rectangle drawing command.
    /// 繪製填色矩形。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="color">Fill color. / 填色色彩。</param>
    auto DrawRectangle(const core::Rect& rect, core::Color color) -> void {
        if (rect.IsEmpty() || color.a == 0) {
            return;
        }
        const core::Rect offsetRect(rect.x + m_currentOffset.x, rect.y + m_currentOffset.y, rect.width, rect.height);
        const DrawRectOp op{ offsetRect, color };
        m_displayList.PushOp(DrawOpType::DrawRectangle, op);
    }

    /// <summary>
    /// Records a filled rounded rectangle drawing command.
    /// 繪製圓角矩形。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="radius">Corner radius in DIPs. / 圓角半徑數值。</param>
    /// <param name="color">Fill color. / 填色色彩。</param>
    auto DrawRoundedRectangle(const core::Rect& rect, float radius, core::Color color) -> void {
        if (rect.IsEmpty() || color.a == 0) {
            return;
        }
        const core::Rect offsetRect(rect.x + m_currentOffset.x, rect.y + m_currentOffset.y, rect.width, rect.height);
        const DrawRoundedRectOp op{ offsetRect, radius, color };
        m_displayList.PushOp(DrawOpType::DrawRoundedRectangle, op);
    }

    /// <summary>
    /// Records a line segment drawing command using a Pen value.
    /// 使用畫筆值錄製線段繪製指令。
    /// </summary>
    /// <param name="p1">Start point coordinates. / 起點座標。</param>
    /// <param name="p2">End point coordinates. / 終點座標。</param>
    /// <param name="pen">Stroke pen value. / 描邊畫筆值。</param>
    auto DrawLine(core::Point p1, core::Point p2, const graphics::Pen& pen) -> void {
        DrawLine(p1, p2, pen.GetColor(), pen.GetWidth());
    }

    /// <summary>
    /// Records a line segment drawing command.
    /// 繪製線段。
    /// </summary>
    /// <param name="p1">Start point coordinates. / 起點座標。</param>
    /// <param name="p2">End point coordinates. / 終點座標。</param>
    /// <param name="color">Stroke color. / 線條色彩。</param>
    /// <param name="strokeWidth">Line thickness (default 1.0f). / 線條粗細，預設為 1.0f。</param>
    auto DrawLine(core::Point p1, core::Point p2, core::Color color, float strokeWidth = 1.0f) -> void {
        if (color.a == 0 || strokeWidth <= 0.0f) {
            return;
        }
        const core::Point op1(p1.x + m_currentOffset.x, p1.y + m_currentOffset.y);
        const core::Point op2(p2.x + m_currentOffset.x, p2.y + m_currentOffset.y);
        const DrawLineOp op{ op1, op2, color, strokeWidth };
        m_displayList.PushOp(DrawOpType::DrawLine, op);
    }

    /// <summary>
    /// Records a single-line plain text drawing command directly into the flat arena (zero heap allocation).
    /// 直接將單行純文字與字型名稱寫入線性記憶體池 (單幀零堆積配置)。
    /// </summary>
    /// <param name="text">UTF-8 text string view. / 文字字串視圖。</param>
    /// <param name="origin">Text baseline origin. / 文字基準原點。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="color">Text color. / 文字色彩。</param>
    auto DrawText(compat::string_view text, core::Point origin, const text::FontDescriptor& font, core::Color color) -> void {
        if (text.empty() || color.a == 0) {
            return;
        }
        const std::uint32_t familyLength = static_cast<std::uint32_t>(font.GetFamily().size());
        const std::uint32_t textLength = static_cast<std::uint32_t>(text.size());
        const std::size_t totalExtra = static_cast<std::size_t>(familyLength) + static_cast<std::size_t>(textLength);

        const auto allocated = m_displayList.AllocateOpWithData<DrawTextOp>(DrawOpType::DrawText, totalExtra);
        DrawTextOp& op = *allocated.first;
        op.origin = core::Point(origin.x + m_currentOffset.x, origin.y + m_currentOffset.y);
        op.color = color;
        op.fontSize = font.GetSize();
        op.fontWeight = static_cast<std::uint16_t>(font.GetWeight());
        op.fontStyle = static_cast<std::uint8_t>(font.GetStyle());
        op.reserved = 0;
        op.familyLength = familyLength;
        op.textLength = textLength;

        if (familyLength > 0) {
            std::memcpy(allocated.second, font.GetFamily().data(), familyLength);
        }
        if (textLength > 0) {
            std::memcpy(allocated.second + familyLength, text.data(), textLength);
        }
    }

    /// <summary>
    /// Records a multi-line TextLayout drawing command and retains layout ownership.
    /// 繪製多行排版 TextLayout 並保留排版物件生命週期。
    /// </summary>
    /// <param name="layout">TextLayout object reference. / TextLayout 物件引用。</param>
    /// <param name="origin">Text layout origin. / 文字基準原點。</param>
    /// <param name="color">Text fill color. / 文字填色。</param>
    auto DrawTextLayout(const text::TextLayout& layout, core::Point origin, core::Color color) -> void {
        if (layout.GetLineCount() == 0 || color.a == 0) {
            return;
        }
        m_displayList.RetainLayout(layout);
        DrawTextLayoutOp op;
        op.origin = core::Point(origin.x + m_currentOffset.x, origin.y + m_currentOffset.y);
        op.color = color;
        op.nativeLayoutHandle = layout.GetNativeHandle();
        m_displayList.PushOp(DrawOpType::DrawTextLayout, op);
    }

    /// <summary>
    /// Records a stroked ellipse drawing command.
    /// 繪製橢圓邊框。
    /// </summary>
    /// <param name="rect">Bounding rectangle. / 外接矩形邊界。</param>
    /// <param name="color">Stroke color. / 邊框色彩。</param>
    /// <param name="strokeWidth">Stroke thickness (default 1.0f). / 邊框粗細。</param>
    auto DrawEllipse(const core::Rect& rect, core::Color color, float strokeWidth = 1.0f) -> void {
        if (rect.IsEmpty() || color.a == 0 || strokeWidth <= 0.0f) {
            return;
        }
        const core::Rect offsetRect(rect.x + m_currentOffset.x, rect.y + m_currentOffset.y, rect.width, rect.height);
        const DrawEllipseOp op{ offsetRect, color, strokeWidth };
        m_displayList.PushOp(DrawOpType::DrawEllipse, op);
    }

    /// <summary>
    /// Records a filled ellipse drawing command.
    /// 填滿橢圓內部。
    /// </summary>
    /// <param name="rect">Bounding rectangle. / 外接矩形邊界。</param>
    /// <param name="color">Fill color. / 填滿色彩。</param>
    auto FillEllipse(const core::Rect& rect, core::Color color) -> void {
        if (rect.IsEmpty() || color.a == 0) {
            return;
        }
        const core::Rect offsetRect(rect.x + m_currentOffset.x, rect.y + m_currentOffset.y, rect.width, rect.height);
        const FillEllipseOp op{ offsetRect, color };
        m_displayList.PushOp(DrawOpType::FillEllipse, op);
    }

    /// <summary>
    /// Records a stroked geometry path outline drawing command.
    /// 描繪幾何路徑輪廓。
    /// </summary>
    /// <param name="pathPtr">Pointer to GraphicsPath. / 幾何路徑指針。</param>
    /// <param name="color">Outline color. / 輪廓色彩。</param>
    /// <param name="strokeWidth">Stroke width (default 1.0f). / 描邊粗細。</param>
    auto DrawPath(const void* pathPtr, core::Color color, float strokeWidth = 1.0f) -> void {
        if (!pathPtr || color.a == 0 || strokeWidth <= 0.0f) {
            return;
        }
        const auto* const path = static_cast<const graphics::GraphicsPath*>(pathPtr);
        std::vector<core::Point>& scratchPoints = m_displayList.GetScratchPoints();
        path->FlattenInto(0.25f, scratchPoints);
        if (scratchPoints.size() < 2) {
            return;
        }

        DrawPathOp op;
        op.color = color;
        op.strokeWidth = strokeWidth;
        op.pointCount = static_cast<std::uint32_t>(scratchPoints.size());
        op.pathHandle = path->GetHandle();
        m_displayList.PushOpWithData(
            DrawOpType::DrawPath,
            op,
            compat::span<const core::Point>(scratchPoints.data(), scratchPoints.size())
        );
    }

    /// <summary>
    /// Records a filled geometry path drawing command supporting gradient brush or fallback solid color.
    /// 填滿幾何路徑內部 (支援漸層畫刷與退回純色)。
    /// </summary>
    /// <param name="pathPtr">Pointer to GraphicsPath. / 幾何路徑指針。</param>
    /// <param name="brushPtr">Pointer to Brush (e.g., LinearGradientBrush). / 畫刷指針。</param>
    /// <param name="fallbackColor">Fallback solid fill color. / 備用填滿色彩。</param>
    /// <param name="fillMode">Fill rule mode (0 = EvenOdd, 1 = Winding). / 填色模式。</param>
    auto FillPath(const void* pathPtr, const void* brushPtr, core::Color fallbackColor, std::uint8_t fillMode = 0) -> void {
        if (!pathPtr) {
            return;
        }
        const auto* const path = static_cast<const graphics::GraphicsPath*>(pathPtr);
        std::vector<core::Point>& scratchPoints = m_displayList.GetScratchPoints();
        path->FlattenInto(0.25f, scratchPoints);
        if (scratchPoints.size() < 3) {
            return;
        }

        FillPathOp op;
        op.color = fallbackColor;
        op.fillMode = fillMode;
        op.hasGradient = 0;
        op.reserved = 0;
        op.pointCount = static_cast<std::uint32_t>(scratchPoints.size());
        op.bounds = path->GetBounds();
        op.pathHandle = path->GetHandle();
        op.brushHandle = 0;

        if (brushPtr) {
            const auto* const brush = static_cast<const graphics::Brush*>(brushPtr);
            op.brushHandle = brush->GetHandle();
            if (brush->GetType() == graphics::BrushType::LinearGradient) {
                const auto gradDesc = graphics::GraphicsResourcePool::Get().TryGetGradient(brush->GetHandle());
                if (gradDesc) {
                    op.hasGradient = 1;
                    op.gradStart = gradDesc->startPoint;
                    op.gradEnd = gradDesc->endPoint;
                    op.gradStartColor = gradDesc->startColor;
                    op.gradEndColor = gradDesc->endColor;
                }
            }
        }

        m_displayList.PushOpWithData(
            DrawOpType::FillPath,
            op,
            compat::span<const core::Point>(scratchPoints.data(), scratchPoints.size())
        );
    }

    /// <summary>
    /// Records a filled geometry path drawing command with a solid color.
    /// 填滿幾何路徑內部 (純色)。
    /// </summary>
    /// <param name="pathPtr">Pointer to GraphicsPath. / 幾何路徑指針。</param>
    /// <param name="color">Fill color. / 填滿色彩。</param>
    /// <param name="fillMode">Fill rule mode (0 = EvenOdd, 1 = Winding). / 填色模式。</param>
    auto FillPath(const void* pathPtr, core::Color color, std::uint8_t fillMode = 0) -> void {
        FillPath(pathPtr, nullptr, color, fillMode);
    }

    /// <summary>
    /// Records a bitmap image drawing command.
    /// 繪製點陣影像。
    /// </summary>
    /// <param name="bitmapPtr">Pointer to source Bitmap. / 點陣影像指針。</param>
    /// <param name="destRect">Destination draw rectangle. / 目標繪製矩形。</param>
    /// <param name="srcRect">Source image crop rectangle. / 來源影像裁切矩形。</param>
    /// <param name="opacity">Opacity multiplier (0.0f ~ 1.0f). / 不透明度 (0.0f ~ 1.0f)。</param>
    auto DrawImage(const void* bitmapPtr, const core::Rect& destRect, const core::Rect& srcRect, float opacity = 1.0f) -> void {
        if (!bitmapPtr || destRect.IsEmpty() || opacity <= 0.0f) {
            return;
        }
        const core::Rect offsetDest(destRect.x + m_currentOffset.x, destRect.y + m_currentOffset.y, destRect.width, destRect.height);
        const DrawImageOp op{ offsetDest, srcRect, bitmapPtr, opacity };
        m_displayList.PushOp(DrawOpType::DrawImage, op);
    }

    /// <summary>
    /// Pushes a local clipping rectangle onto the render state stack.
    /// 壓入局部剪裁矩形 (Clip Rect)。
    /// </summary>
    /// <param name="rect">Clipping rectangle. / 剪裁矩形。</param>
    auto PushClip(const core::Rect& rect) -> void {
        const core::Rect offsetRect(rect.x + m_currentOffset.x, rect.y + m_currentOffset.y, rect.width, rect.height);
        const PushClipRectOp op{ offsetRect };
        m_displayList.PushOp(DrawOpType::PushClipRect, op);
    }

    /// <summary>
    /// Pops the top clipping rectangle from the render state stack.
    /// 彈出局部剪裁矩形。
    /// </summary>
    auto PopClip() -> void {
        m_displayList.PushHeaderOnly(DrawOpType::PopClip);
    }

    /// <summary>
    /// Pushes an opacity multiplier (0.0f ~ 1.0f) onto the render state stack.
    /// 壓入透明度 (0.0f ~ 1.0f)。
    /// </summary>
    /// <param name="opacity">Opacity value. / 不透明度值。</param>
    auto PushOpacity(float opacity) -> void {
        const PushOpacityOp op{ opacity };
        m_displayList.PushOp(DrawOpType::PushOpacity, op);
    }

    /// <summary>
    /// Pops the top opacity multiplier from the render state stack.
    /// 彈出透明度。
    /// </summary>
    auto PopOpacity() -> void {
        m_displayList.PushHeaderOnly(DrawOpType::PopOpacity);
    }

    /// <summary>
    /// Pushes a local coordinate translation offset onto the context stack (zero heap allocation up to 64 levels).
    /// 壓入局部坐標偏移量 (64 層內零堆積配置)。
    /// </summary>
    /// <param name="offset">Translation offset vector. / 坐標偏移向量。</param>
    auto PushOffset(core::Point offset) -> void {
        if (COMPAT_LIKELY(m_offsetDepth < kInlineOffsetCapacity)) {
            m_inlineOffsets[m_offsetDepth] = offset;
        } else {
            m_overflowOffsets.push_back(offset);
        }
        ++m_offsetDepth;
        m_currentOffset.x += offset.x;
        m_currentOffset.y += offset.y;
    }

    /// <summary>
    /// Pops the most recent coordinate translation offset from the context stack.
    /// 彈出局部坐標偏移量。
    /// </summary>
    auto PopOffset() -> void {
        if (m_offsetDepth == 0) {
            return;
        }
        --m_offsetDepth;
        core::Point popped{};
        if (COMPAT_LIKELY(m_offsetDepth < kInlineOffsetCapacity)) {
            popped = m_inlineOffsets[m_offsetDepth];
        } else {
            popped = m_overflowOffsets.back();
            m_overflowOffsets.pop_back();
        }
        m_currentOffset.x -= popped.x;
        m_currentOffset.y -= popped.y;
    }

    /// <summary>
    /// Returns the accumulated coordinate offset currently active in the context.
    /// 取得當前累積坐標偏移量。
    /// </summary>
    /// <returns>Current offset vector. / 坐標偏移向量。</returns>
    COMPAT_NODISCARD auto GetCurrentOffset() const noexcept -> core::Point {
        return m_currentOffset;
    }

    /// <summary>
    /// RAII guard for automatic coordinate offset push and pop.
    /// RAII 坐標偏移自動彈出守衛。
    /// </summary>
    class AutoOffset {
    public:
        /// <summary>
        /// Pushes the given offset onto the DrawingContext upon construction.
        /// 建構時將指定偏移量壓入繪圖上下文。
        /// </summary>
        /// <param name="dc">Target DrawingContext. / 目標繪圖上下文。</param>
        /// <param name="offset">Offset vector. / 坐標偏移向量。</param>
        AutoOffset(DrawingContext& dc, core::Point offset) : m_dc(dc) {
            m_dc.PushOffset(offset);
        }

        /// <summary>
        /// Pops the offset from the DrawingContext upon destruction.
        /// 解構時從繪圖上下文彈出偏移量。
        /// </summary>
        ~AutoOffset() {
            m_dc.PopOffset();
        }

    private:
        // Referenced drawing context / 引用的繪圖上下文
        DrawingContext& m_dc;
    };

    /// <summary>
    /// RAII guard for automatic clipping rectangle push and pop.
    /// RAII 剪裁矩形自動彈出守衛。
    /// </summary>
    class AutoClip {
    public:
        /// <summary>
        /// Pushes the given clip rectangle onto the DrawingContext upon construction.
        /// 建構時將指定剪裁矩形壓入繪圖上下文。
        /// </summary>
        /// <param name="dc">Target DrawingContext. / 目標繪圖上下文。</param>
        /// <param name="rect">Clipping rectangle. / 剪裁矩形。</param>
        AutoClip(DrawingContext& dc, const core::Rect& rect) : m_dc(dc) {
            m_dc.PushClip(rect);
        }

        /// <summary>
        /// Pops the clip rectangle from the DrawingContext upon destruction.
        /// 解構時從繪圖上下文彈出剪裁矩形。
        /// </summary>
        ~AutoClip() {
            m_dc.PopClip();
        }

    private:
        // Referenced drawing context / 引用的繪圖上下文
        DrawingContext& m_dc;
    };

    /// <summary>
    /// RAII guard for automatic opacity push and pop.
    /// RAII 透明度自動彈出守衛。
    /// </summary>
    class AutoOpacity {
    public:
        /// <summary>
        /// Pushes the given opacity factor onto the DrawingContext upon construction.
        /// 建構時將指定不透明度壓入繪圖上下文。
        /// </summary>
        /// <param name="dc">Target DrawingContext. / 目標繪圖上下文。</param>
        /// <param name="opacity">Opacity value. / 不透明度值。</param>
        AutoOpacity(DrawingContext& dc, float opacity) : m_dc(dc) {
            m_dc.PushOpacity(opacity);
        }

        /// <summary>
        /// Pops the opacity factor from the DrawingContext upon destruction.
        /// 解構時從繪圖上下文彈出不透明度。
        /// </summary>
        ~AutoOpacity() {
            m_dc.PopOpacity();
        }

    private:
        // Referenced drawing context / 引用的繪圖上下文
        DrawingContext& m_dc;
    };

private:
    static constexpr std::size_t kInlineOffsetCapacity = 64;

    // Target display list receiving serialized commands / 接收序列化指令的目標顯示清單
    DisplayList&                           m_displayList;
    // Current accumulated translation offset / 當前累積平移偏移量
    core::Point                            m_currentOffset{ 0.0f, 0.0f };
    // Inline fixed-capacity stack eliminating heap allocations in common trees / 內聯固定容量偏移堆疊
    std::array<core::Point, kInlineOffsetCapacity> m_inlineOffsets{};
    std::size_t                            m_offsetDepth{ 0 };
    // Rare overflow fallback when tree nesting exceeds 64 levels / 超過 64 層深度時之罕見溢位後備向量
    std::vector<core::Point>               m_overflowOffsets;
};

} // namespace rendering
} // namespace cppui
