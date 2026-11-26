// filepath: src/rendering/DisplayListRenderer.cpp
/**
 * @file DisplayListRenderer.cpp
 * @brief Implements DisplayList command stream playback for both Google Skia and CPU software backends.
 *        實作 DisplayList 指令串流重播器，支援 Google Skia 與 CPU 軟體光柵化雙後端。
 */

#include "ui/rendering/DisplayListRenderer.hpp"
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Brush.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkRRect.h"
#include "include/core/SkRect.h"
#include "include/core/SkColor.h"
#include "include/core/SkPath.h"
#include "include/core/SkImage.h"
#include "include/effects/SkGradientShader.h"
#endif

#ifdef DrawText
#undef DrawText
#endif

namespace cppui {
namespace rendering {

namespace {

/// <summary>
/// Safely reads a serialized vertex Point at index from trailing op byte storage.
/// 安全地從指令尾端連續位元組區段讀取指定索引之頂點座標。
/// </summary>
/// <param name="base">Start address of packed Point array bytes. / 連續頂點位元組緩衝區起始位址。</param>
/// <param name="index">Zero-based vertex index. / 頂點索引。</param>
/// <returns>Deserialized core::Point value. / 讀取之頂點座標值。</returns>
COMPAT_NODISCARD static auto ReadOpPoint(const std::uint8_t* const base, const std::size_t index) noexcept -> core::Point {
    core::Point pt{};
    std::memcpy(&pt, base + index * sizeof(core::Point), sizeof(core::Point));
    return pt;
}

/// <summary>
/// Computes the axis-aligned intersection of two rectangles.
/// 計算兩個軸對齊矩形的交集區域。
/// </summary>
/// <param name="a">First rectangle. / 第一個矩形。</param>
/// <param name="b">Second rectangle. / 第二個矩形。</param>
/// <returns>Intersected rectangle or empty rect if disjoint. / 相交矩形，若無重疊傳回空矩形。</returns>
COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto IntersectRect(const core::Rect& a, const core::Rect& b) noexcept -> core::Rect {
    const float left   = (std::max)(a.Left(), b.Left());
    const float top    = (std::max)(a.Top(), b.Top());
    const float right  = (std::min)(a.Right(), b.Right());
    const float bottom = (std::min)(a.Bottom(), b.Bottom());

    if (right <= left || bottom <= top) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }
    return core::Rect(left, top, right - left, bottom - top);
}

/// <summary>
/// Scales a color's alpha channel by the accumulated opacity factor.
/// 依累積不透明度係數縮放色彩的 Alpha 通道。
/// </summary>
/// <param name="c">Input color. / 輸入色彩。</param>
/// <param name="opacity">Opacity multiplier [0.0f, 1.0f]. / 不透明度乘數。</param>
/// <returns>Color with modulated alpha. / 調整不透明度後的色彩。</returns>
COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto ApplyOpacity(const core::Color c, const float opacity) noexcept -> core::Color {
    if (opacity >= 1.0f) {
        return c;
    }
    if (opacity <= 0.0f) {
        return core::Color(c.r, c.g, c.b, 0);
    }
    const std::uint8_t a = static_cast<std::uint8_t>(static_cast<float>(c.a) * opacity);
    return core::Color(c.r, c.g, c.b, a);
}

/// <summary>
/// Rasterizes a clipped line segment using Bresenham's algorithm into a 32-bit pixel buffer.
/// 使用 Bresenham 演算法將裁切後的線段光柵化至 32-bit 像素緩衝區。
/// </summary>
/// <param name="pixels">Destination pixel buffer. / 目標像素緩衝區。</param>
/// <param name="stride">Row stride in pixels. / 每行像素跨度。</param>
/// <param name="x0">Start X coordinate. / 起點 X 座標。</param>
/// <param name="y0">Start Y coordinate. / 起點 Y 座標。</param>
/// <param name="x1">End X coordinate. / 終點 X 座標。</param>
/// <param name="y1">End Y coordinate. / 終點 Y 座標。</param>
/// <param name="clip">Active clipping rectangle. / 作用中剪裁矩形。</param>
/// <param name="pixelValue">Packed 32-bit ARGB color value. / 封裝的 32-bit ARGB 像素值。</param>
static auto DrawBresenhamLine(
    std::uint32_t* const pixels,
    const std::uint32_t stride,
    std::int32_t x0,
    std::int32_t y0,
    const std::int32_t x1,
    const std::int32_t y1,
    const core::Rect& clip,
    const std::uint32_t pixelValue
) noexcept -> void {
    const std::int32_t dx = std::abs(x1 - x0);
    const std::int32_t dy = -std::abs(y1 - y0);
    const std::int32_t sx = (x0 < x1) ? 1 : -1;
    const std::int32_t sy = (y0 < y1) ? 1 : -1;
    std::int32_t err = dx + dy;

    const std::int32_t clipLeft   = static_cast<std::int32_t>(clip.Left());
    const std::int32_t clipTop    = static_cast<std::int32_t>(clip.Top());
    const std::int32_t clipRight  = static_cast<std::int32_t>(clip.Right());
    const std::int32_t clipBottom = static_cast<std::int32_t>(clip.Bottom());

    while (true) {
        if (x0 >= clipLeft && x0 < clipRight && y0 >= clipTop && y0 < clipBottom) {
            pixels[static_cast<std::size_t>(y0) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x0)] = pixelValue;
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const std::int32_t e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/// <summary>
/// Inline fixed-capacity state stack (64 levels on stack) with rare vector overflow fallback,
/// ensuring zero heap allocations during normal DisplayList playback.
/// 內聯固定容量狀態堆疊 (64 層堆疊零配置，超過時退回向量)，確保重播熱路徑單幀零堆積配置。
/// </summary>
template <typename T, std::size_t N = 64>
struct InlineStateStack final {
    std::array<T, N> inlineItems{};
    std::size_t      depth{ 0 };
    std::vector<T>   overflowItems;

    auto Push(const T& value) -> void {
        if (COMPAT_LIKELY(depth < N)) {
            inlineItems[depth] = value;
        } else {
            overflowItems.push_back(value);
        }
        ++depth;
    }

    auto Pop() noexcept -> void {
        if (depth <= 1) {
            return;
        }
        --depth;
        if (COMPAT_UNLIKELY(depth >= N) && !overflowItems.empty()) {
            overflowItems.pop_back();
        }
    }

    COMPAT_NODISCARD auto Back() const noexcept -> const T& {
        if (COMPAT_LIKELY(depth <= N)) {
            return inlineItems[depth - 1];
        }
        return overflowItems.back();
    }

    COMPAT_NODISCARD auto Size() const noexcept -> std::size_t {
        return depth;
    }
};

} // anonymous namespace

auto DisplayListRenderer::Render(const DisplayList& displayList, IRenderTarget* const target) -> RenderStats {
    RenderStats stats;
    if (!target) {
        return stats;
    }

    const float targetW = static_cast<float>(target->GetWidth());
    const float targetH = static_cast<float>(target->GetHeight());
    if (targetW <= 0.0f || targetH <= 0.0f) {
        return stats;
    }

    float dpiScale = target->GetDpiScale();
    if (dpiScale <= 0.0f) {
        dpiScale = 1.0f;
    }

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    if (void* const canvasPtr = target->GetSkCanvas()) {
        auto* const skCanvas = static_cast<SkCanvas*>(canvasPtr);
        skCanvas->save();
        if (std::abs(dpiScale - 1.0f) > 0.0001f) {
            skCanvas->scale(dpiScale, dpiScale);
        }
        InlineStateStack<core::Rect, 64> clipStack;
        const float logW = targetW / dpiScale;
        const float logH = targetH / dpiScale;
        clipStack.Push(core::Rect(0.0f, 0.0f, logW, logH));

        displayList.ForEach([&](const DrawOpHeader& header, const void* const payload) -> void {
            ++stats.totalOps;
            switch (header.type) {
                case DrawOpType::PushClipRect: {
                    const auto* const op = static_cast<const PushClipRectOp*>(payload);
                    const core::Rect newClip = IntersectRect(clipStack.Back(), op->rect);
                    clipStack.Push(newClip);
                    skCanvas->save();
                    skCanvas->clipRect(SkRect::MakeXYWH(op->rect.x, op->rect.y, op->rect.width, op->rect.height), SkClipOp::kIntersect, true);
                    break;
                }
                case DrawOpType::PopClip: {
                    if (clipStack.Size() > 1) {
                        clipStack.Pop();
                    }
                    skCanvas->restore();
                    break;
                }
                case DrawOpType::PushOpacity: {
                    const auto* const op = static_cast<const PushOpacityOp*>(payload);
                    skCanvas->saveLayerAlphaf(nullptr, op->opacity);
                    break;
                }
                case DrawOpType::PopOpacity: {
                    skCanvas->restore();
                    break;
                }
                case DrawOpType::DrawRectangle: {
                    const auto* const op = static_cast<const DrawRectOp*>(payload);
                    SkPaint paint;
                    paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                    paint.setStyle(SkPaint::kFill_Style);
                    paint.setAntiAlias(true);
                    skCanvas->drawRect(SkRect::MakeXYWH(op->rect.x, op->rect.y, op->rect.width, op->rect.height), paint);
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawRoundedRectangle: {
                    const auto* const op = static_cast<const DrawRoundedRectOp*>(payload);
                    SkPaint paint;
                    paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                    paint.setStyle(SkPaint::kFill_Style);
                    paint.setAntiAlias(true);
                    skCanvas->drawRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(op->rect.x, op->rect.y, op->rect.width, op->rect.height), op->radius, op->radius), paint);
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawLine: {
                    const auto* const op = static_cast<const DrawLineOp*>(payload);
                    SkPaint paint;
                    paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                    paint.setStrokeWidth(op->strokeWidth);
                    paint.setStyle(SkPaint::kStroke_Style);
                    paint.setAntiAlias(true);
                    skCanvas->drawLine(op->p1.x, op->p1.y, op->p2.x, op->p2.y, paint);
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawText: {
                    const auto* const op = static_cast<const DrawTextOp*>(payload);
                    const auto* const extraBytes = static_cast<const std::uint8_t*>(payload) + sizeof(DrawTextOp);
                    const auto* const extraData = static_cast<const char*>(static_cast<const void*>(extraBytes));
                    const compat::string_view family(extraData, op->familyLength);
                    const compat::string_view text(extraData + op->familyLength, op->textLength);
                    target->DrawText(text, op->origin, family, op->fontSize, op->fontWeight, op->fontStyle, op->color, clipStack.back());
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawTextLayout: {
                    const auto* const op = static_cast<const DrawTextLayoutOp*>(payload);
                    target->DrawTextLayout(op->nativeLayoutHandle, op->origin, op->color, clipStack.back());
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawEllipse: {
                    const auto* const op = static_cast<const DrawEllipseOp*>(payload);
                    SkPaint paint;
                    paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                    paint.setStrokeWidth(op->strokeWidth);
                    paint.setStyle(SkPaint::kStroke_Style);
                    paint.setAntiAlias(true);
                    skCanvas->drawOval(SkRect::MakeXYWH(op->rect.x, op->rect.y, op->rect.width, op->rect.height), paint);
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::FillEllipse: {
                    const auto* const op = static_cast<const FillEllipseOp*>(payload);
                    SkPaint paint;
                    paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                    paint.setStyle(SkPaint::kFill_Style);
                    paint.setAntiAlias(true);
                    skCanvas->drawOval(SkRect::MakeXYWH(op->rect.x, op->rect.y, op->rect.width, op->rect.height), paint);
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawPath: {
                    const auto* const op = static_cast<const DrawPathOp*>(payload);
                    if (op->pointCount >= 2) {
                        const auto* const pointsBytes = static_cast<const std::uint8_t*>(payload) + sizeof(DrawPathOp);
                        SkPaint paint;
                        paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                        paint.setStrokeWidth(op->strokeWidth);
                        paint.setStyle(SkPaint::kStroke_Style);
                        paint.setAntiAlias(true);
                        SkPath skPath;
                        const core::Point firstPt = ReadOpPoint(pointsBytes, 0);
                        skPath.moveTo(firstPt.x, firstPt.y);
                        for (std::size_t i = 1; i < op->pointCount; ++i) {
                            const core::Point pt = ReadOpPoint(pointsBytes, i);
                            skPath.lineTo(pt.x, pt.y);
                        }
                        skCanvas->drawPath(skPath, paint);
                    }
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::FillPath: {
                    const auto* const op = static_cast<const FillPathOp*>(payload);
                    if (op->pointCount >= 3) {
                        const auto* const pointsBytes = static_cast<const std::uint8_t*>(payload) + sizeof(FillPathOp);
                        SkPaint paint;
                        paint.setStyle(SkPaint::kFill_Style);
                        paint.setAntiAlias(true);
                        if (op->hasGradient) {
                            const SkPoint pts[2] = {
                                SkPoint::Make(op->gradStart.x, op->gradStart.y),
                                SkPoint::Make(op->gradEnd.x, op->gradEnd.y)
                            };
                            const SkColor colors[2] = {
                                SkColorSetARGB(op->gradStartColor.a, op->gradStartColor.r, op->gradStartColor.g, op->gradStartColor.b),
                                SkColorSetARGB(op->gradEndColor.a, op->gradEndColor.r, op->gradEndColor.g, op->gradEndColor.b)
                            };
                            paint.setShader(SkGradientShader::MakeLinear(pts, colors, nullptr, 2, SkTileMode::kClamp));
                        } else {
                            paint.setColor(SkColorSetARGB(op->color.a, op->color.r, op->color.g, op->color.b));
                        }
                        SkPath skPath;
                        skPath.setFillType(op->fillMode == 0 ? SkPathFillType::kEvenOdd : SkPathFillType::kWinding);
                        const core::Point firstPt = ReadOpPoint(pointsBytes, 0);
                        skPath.moveTo(firstPt.x, firstPt.y);
                        for (std::size_t i = 1; i < op->pointCount; ++i) {
                            const core::Point pt = ReadOpPoint(pointsBytes, i);
                            skPath.lineTo(pt.x, pt.y);
                        }
                        skPath.close();
                        skCanvas->drawPath(skPath, paint);
                    }
                    ++stats.renderedOps;
                    break;
                }
                case DrawOpType::DrawImage: {
                    const auto* const op = static_cast<const DrawImageOp*>(payload);
                    if (op->bitmapPtr) {
                        const auto* const bmp = static_cast<const graphics::Bitmap*>(op->bitmapPtr);
                        const SkImageInfo info = SkImageInfo::MakeN32Premul(
                            static_cast<std::int32_t>(bmp->GetWidth()),
                            static_cast<std::int32_t>(bmp->GetHeight())
                        );
                        const auto span = bmp->GetPixelSpan();
                        const SkPixmap pixmap(info, span.data(), bmp->GetStride());
                        const sk_sp<SkImage> skImg = SkImages::RasterFromPixmapCopy(pixmap);
                        if (skImg) {
                            SkPaint paint;
                            paint.setAlphaf(op->opacity);
                            const SkRect dst = SkRect::MakeXYWH(op->destRect.x, op->destRect.y, op->destRect.width, op->destRect.height);
                            const SkRect src = SkRect::MakeXYWH(op->srcRect.x, op->srcRect.y, op->srcRect.width, op->srcRect.height);
                            skCanvas->drawImageRect(skImg, src, dst, SkSamplingOptions(SkFilterMode::kLinear), &paint, SkCanvas::kFast_SrcRectConstraint);
                        }
                    }
                    ++stats.renderedOps;
                    break;
                }
                default:
                    break;
            }
        });
        skCanvas->restore();
        return stats;
    }
#endif

    // Initialize stack-allocated state stacks (zero per-frame heap allocation up to 64 nested levels)
    // 狀態棧初始化 (64 層堆疊零堆積配置)
    InlineStateStack<core::Rect, 64> clipStack;
    clipStack.Push(core::Rect(0.0f, 0.0f, targetW, targetH));

    InlineStateStack<float, 64> opacityStack;
    opacityStack.Push(1.0f);

    const auto toPhysRect = [dpiScale](const core::Rect& r) noexcept -> core::Rect {
        return core::Rect(r.x * dpiScale, r.y * dpiScale, r.width * dpiScale, r.height * dpiScale);
    };
    const auto toPhysPoint = [dpiScale](const core::Point& p) noexcept -> core::Point {
        return core::Point(p.x * dpiScale, p.y * dpiScale);
    };

    displayList.ForEach([&](const DrawOpHeader& header, const void* const payload) -> void {
        ++stats.totalOps;

        const core::Rect currentClip = clipStack.Back();
        const float currentOpacity   = opacityStack.Back();

        switch (header.type) {
            case DrawOpType::PushClipRect: {
                const auto* const op = static_cast<const PushClipRectOp*>(payload);
                const core::Rect physRect = (dpiScale != 1.0f) ? toPhysRect(op->rect) : op->rect;
                const core::Rect newClip = IntersectRect(currentClip, physRect);
                clipStack.Push(newClip);
                break;
            }

            case DrawOpType::PopClip: {
                if (clipStack.Size() > 1) {
                    clipStack.Pop();
                }
                break;
            }

            case DrawOpType::PushOpacity: {
                const auto* const op = static_cast<const PushOpacityOp*>(payload);
                const float newOpacity = compat::clamp(currentOpacity * op->opacity, 0.0f, 1.0f);
                opacityStack.Push(newOpacity);
                break;
            }

            case DrawOpType::PopOpacity: {
                if (opacityStack.Size() > 1) {
                    opacityStack.Pop();
                }
                break;
            }

            case DrawOpType::DrawRectangle: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const op = static_cast<const DrawRectOp*>(payload);
                const core::Rect physRect = (dpiScale != 1.0f) ? toPhysRect(op->rect) : op->rect;
                const core::Rect visibleRect = IntersectRect(physRect, currentClip);
                if (visibleRect.IsEmpty()) {
                    ++stats.culledOps;
                    break;
                }

                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                target->FillRect(visibleRect, finalColor);
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawRoundedRectangle: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const op = static_cast<const DrawRoundedRectOp*>(payload);
                const core::Rect physRect = (dpiScale != 1.0f) ? toPhysRect(op->rect) : op->rect;
                const core::Rect visibleRect = IntersectRect(physRect, currentClip);
                if (visibleRect.IsEmpty()) {
                    ++stats.culledOps;
                    break;
                }

                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                const float physRadius = (dpiScale != 1.0f) ? (op->radius * dpiScale) : op->radius;

                if (physRadius <= 0.5f) {
                    target->FillRect(visibleRect, finalColor);
                } else {
                    // Software rounded rectangle rasterization directly into target pixel buffer
                    // 軟體光柵化圓角矩形 (直接在 target 像素緩衝區上進行圓形遮罩判斷)
                    std::uint32_t* const pixels = target->GetPixelBuffer();
                    if (!pixels) {
                        ++stats.culledOps;
                        break;
                    }
                    const std::uint32_t stride = target->GetWidth();
                    const std::uint32_t pixelValue = (static_cast<std::uint32_t>(finalColor.a) << 24) |
                                                     (static_cast<std::uint32_t>(finalColor.r) << 16) |
                                                     (static_cast<std::uint32_t>(finalColor.g) << 8)  |
                                                     static_cast<std::uint32_t>(finalColor.b);

                    const std::int32_t x0 = static_cast<std::int32_t>(visibleRect.Left());
                    const std::int32_t y0 = static_cast<std::int32_t>(visibleRect.Top());
                    const std::int32_t x1 = static_cast<std::int32_t>(visibleRect.Right());
                    const std::int32_t y1 = static_cast<std::int32_t>(visibleRect.Bottom());

                    const float r = (std::min)({ physRadius, physRect.width * 0.5f, physRect.height * 0.5f });
                    const float rSq = r * r;

                    const float cxLeft   = physRect.Left() + r;
                    const float cxRight  = physRect.Right() - r;
                    const float cyTop    = physRect.Top() + r;
                    const float cyBottom = physRect.Bottom() - r;

                    for (std::int32_t y = y0; y < y1; ++y) {
                        const float py = static_cast<float>(y) + 0.5f;
                        for (std::int32_t x = x0; x < x1; ++x) {
                            const float px = static_cast<float>(x) + 0.5f;
                            bool inside = true;

                            if (px < cxLeft && py < cyTop) {
                                const float dx = px - cxLeft;
                                const float dy = py - cyTop;
                                inside = (dx * dx + dy * dy <= rSq);
                            } else if (px > cxRight && py < cyTop) {
                                const float dx = px - cxRight;
                                const float dy = py - cyTop;
                                inside = (dx * dx + dy * dy <= rSq);
                            } else if (px < cxLeft && py > cyBottom) {
                                const float dx = px - cxLeft;
                                const float dy = py - cyBottom;
                                inside = (dx * dx + dy * dy <= rSq);
                            } else if (px > cxRight && py > cyBottom) {
                                const float dx = px - cxRight;
                                const float dy = py - cyBottom;
                                inside = (dx * dx + dy * dy <= rSq);
                            }

                            if (inside) {
                                pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x)] = pixelValue;
                            }
                        }
                    }
                }
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawLine: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const op = static_cast<const DrawLineOp*>(payload);
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);

                const core::Point p1 = (dpiScale != 1.0f) ? toPhysPoint(op->p1) : op->p1;
                const core::Point p2 = (dpiScale != 1.0f) ? toPhysPoint(op->p2) : op->p2;
                const float strokeWidth = (dpiScale != 1.0f) ? (op->strokeWidth * dpiScale) : op->strokeWidth;

                // Fast path for horizontal or vertical lines via FillRect
                // 水平或垂直直線最佳化為 FillRect
                if (std::abs(p1.y - p2.y) < 0.001f) {
                    const float left = (std::min)(p1.x, p2.x);
                    const float w    = std::abs(p2.x - p1.x);
                    const float top  = p1.y - strokeWidth * 0.5f;
                    const core::Rect lineRect(left, top, w, strokeWidth);
                    const core::Rect visibleRect = IntersectRect(lineRect, currentClip);
                    if (!visibleRect.IsEmpty()) {
                        target->FillRect(visibleRect, finalColor);
                    }
                } else if (std::abs(p1.x - p2.x) < 0.001f) {
                    const float top  = (std::min)(p1.y, p2.y);
                    const float h    = std::abs(p2.y - p1.y);
                    const float left = p1.x - strokeWidth * 0.5f;
                    const core::Rect lineRect(left, top, strokeWidth, h);
                    const core::Rect visibleRect = IntersectRect(lineRect, currentClip);
                    if (!visibleRect.IsEmpty()) {
                        target->FillRect(visibleRect, finalColor);
                    }
                } else {
                    // Bresenham rasterization for diagonal line segments
                    // Bresenham 傾斜線段光柵化
                    std::uint32_t* const pixels = target->GetPixelBuffer();
                    if (!pixels) {
                        ++stats.culledOps;
                        break;
                    }
                    const std::uint32_t stride = target->GetWidth();
                    const std::uint32_t pixelValue = (static_cast<std::uint32_t>(finalColor.a) << 24) |
                                                     (static_cast<std::uint32_t>(finalColor.r) << 16) |
                                                     (static_cast<std::uint32_t>(finalColor.g) << 8)  |
                                                     static_cast<std::uint32_t>(finalColor.b);

                    DrawBresenhamLine(
                        pixels,
                        stride,
                        static_cast<std::int32_t>(p1.x),
                        static_cast<std::int32_t>(p1.y),
                        static_cast<std::int32_t>(p2.x),
                        static_cast<std::int32_t>(p2.y),
                        currentClip,
                        pixelValue
                    );
                }

                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawText: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const DrawTextOp*>(payload);
                const auto* const extraBytes = static_cast<const std::uint8_t*>(payload) + sizeof(DrawTextOp);
                const auto* const extraData = static_cast<const char*>(static_cast<const void*>(extraBytes));
                const compat::string_view family(extraData, op->familyLength);
                const compat::string_view text(extraData + op->familyLength, op->textLength);

                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                target->DrawText(text, op->origin, family, op->fontSize, op->fontWeight, op->fontStyle, finalColor, currentClip);
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawTextLayout: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const DrawTextLayoutOp*>(payload);
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                target->DrawTextLayout(op->nativeLayoutHandle, op->origin, finalColor, currentClip);
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawEllipse: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const DrawEllipseOp*>(payload);
                const core::Rect physRect = (dpiScale != 1.0f) ? toPhysRect(op->rect) : op->rect;
                const core::Rect visibleRect = IntersectRect(physRect, currentClip);
                if (visibleRect.IsEmpty()) {
                    ++stats.culledOps;
                    break;
                }
                std::uint32_t* const pixels = target->GetPixelBuffer();
                if (!pixels) {
                    ++stats.culledOps;
                    break;
                }
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                const std::uint32_t stride = target->GetWidth();
                const std::uint32_t pixelValue = finalColor.ToArgb();

                const float cx = physRect.x + physRect.width * 0.5f;
                const float cy = physRect.y + physRect.height * 0.5f;
                const float rx = physRect.width * 0.5f;
                const float ry = physRect.height * 0.5f;
                constexpr std::int32_t kSteps = 64;
                for (std::int32_t i = 0; i < kSteps; ++i) {
                    const float theta1 = (static_cast<float>(i) * 2.0f * 3.14159265f) / static_cast<float>(kSteps);
                    const float theta2 = (static_cast<float>(i + 1) * 2.0f * 3.14159265f) / static_cast<float>(kSteps);
                    const std::int32_t x1 = static_cast<std::int32_t>(cx + rx * std::cos(theta1));
                    const std::int32_t y1 = static_cast<std::int32_t>(cy + ry * std::sin(theta1));
                    const std::int32_t x2 = static_cast<std::int32_t>(cx + rx * std::cos(theta2));
                    const std::int32_t y2 = static_cast<std::int32_t>(cy + ry * std::sin(theta2));

                    DrawBresenhamLine(pixels, stride, x1, y1, x2, y2, currentClip, pixelValue);
                }
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::FillEllipse: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const FillEllipseOp*>(payload);
                const core::Rect physRect = (dpiScale != 1.0f) ? toPhysRect(op->rect) : op->rect;
                const core::Rect visibleRect = IntersectRect(physRect, currentClip);
                if (visibleRect.IsEmpty()) {
                    ++stats.culledOps;
                    break;
                }
                std::uint32_t* const pixels = target->GetPixelBuffer();
                if (!pixels) {
                    ++stats.culledOps;
                    break;
                }
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                const std::uint32_t stride = target->GetWidth();
                const std::uint32_t pixelValue = finalColor.ToArgb();

                const float cx = physRect.x + physRect.width * 0.5f;
                const float cy = physRect.y + physRect.height * 0.5f;
                const float rx = physRect.width * 0.5f;
                const float ry = physRect.height * 0.5f;
                if (rx <= 0.0f || ry <= 0.0f) {
                    break;
                }

                const std::int32_t y0 = static_cast<std::int32_t>(visibleRect.Top());
                const std::int32_t y1 = static_cast<std::int32_t>(visibleRect.Bottom());

                for (std::int32_t y = y0; y < y1; ++y) {
                    const float py = static_cast<float>(y) + 0.5f;
                    const float dy = py - cy;
                    const float ratio = 1.0f - (dy * dy) / (ry * ry);
                    if (ratio >= 0.0f) {
                        const float dx = rx * std::sqrt(ratio);
                        const std::int32_t xStart = (std::max)(static_cast<std::int32_t>(cx - dx), static_cast<std::int32_t>(visibleRect.Left()));
                        const std::int32_t xEnd   = (std::min)(static_cast<std::int32_t>(cx + dx + 1.0f), static_cast<std::int32_t>(visibleRect.Right()));
                        for (std::int32_t x = xStart; x < xEnd; ++x) {
                            pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x)] = pixelValue;
                        }
                    }
                }
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawPath: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const DrawPathOp*>(payload);
                if (op->pointCount < 2) {
                    ++stats.culledOps;
                    break;
                }
                std::uint32_t* const pixels = target->GetPixelBuffer();
                if (!pixels) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const pointsBytes = static_cast<const std::uint8_t*>(payload) + sizeof(DrawPathOp);
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                const std::uint32_t stride = target->GetWidth();
                const std::uint32_t pixelValue = finalColor.ToArgb();

                for (std::size_t i = 0; i + 1 < op->pointCount; ++i) {
                    const core::Point p1 = ReadOpPoint(pointsBytes, i);
                    const core::Point p2 = ReadOpPoint(pointsBytes, i + 1);
                    DrawBresenhamLine(
                        pixels,
                        stride,
                        static_cast<std::int32_t>(p1.x * dpiScale),
                        static_cast<std::int32_t>(p1.y * dpiScale),
                        static_cast<std::int32_t>(p2.x * dpiScale),
                        static_cast<std::int32_t>(p2.y * dpiScale),
                        currentClip,
                        pixelValue
                    );
                }
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::FillPath: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const FillPathOp*>(payload);
                if (op->pointCount < 3) {
                    ++stats.culledOps;
                    break;
                }

                const core::Rect physBounds = (dpiScale != 1.0f) ? toPhysRect(op->bounds) : op->bounds;
                const core::Rect visibleRect = IntersectRect(physBounds, currentClip);
                if (visibleRect.IsEmpty()) {
                    ++stats.culledOps;
                    break;
                }
                std::uint32_t* const pixels = target->GetPixelBuffer();
                if (!pixels) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const pointsBytes = static_cast<const std::uint8_t*>(payload) + sizeof(FillPathOp);
                const core::Color finalColor = ApplyOpacity(op->color, currentOpacity);
                const std::uint32_t stride = target->GetWidth();
                const std::uint32_t pixelValue = finalColor.ToArgb();

                const std::int32_t y0 = static_cast<std::int32_t>(visibleRect.Top());
                const std::int32_t y1 = static_cast<std::int32_t>(visibleRect.Bottom());
                const std::int32_t x0 = static_cast<std::int32_t>(visibleRect.Left());
                const std::int32_t x1 = static_cast<std::int32_t>(visibleRect.Right());

                const core::Point gStart = (dpiScale != 1.0f) ? toPhysPoint(op->gradStart) : op->gradStart;
                const core::Point gEnd   = (dpiScale != 1.0f) ? toPhysPoint(op->gradEnd) : op->gradEnd;
                const float gdx = gEnd.x - gStart.x;
                const float gdy = gEnd.y - gStart.y;
                float glenSq = gdx * gdx + gdy * gdy;
                if (glenSq <= 0.00001f) {
                    glenSq = 1.0f;
                }

                for (std::int32_t y = y0; y < y1; ++y) {
                    const float py = static_cast<float>(y) + 0.5f;
                    for (std::int32_t x = x0; x < x1; ++x) {
                        const float px = static_cast<float>(x) + 0.5f;

                        // Ray-casting crossing count against inline polygon vertices
                        // 射線交叉點計算 (針對內聯多邊形頂點)
                        std::int32_t crossings = 0;
                        for (std::size_t i = 0, j = op->pointCount - 1; i < op->pointCount; j = i++) {
                            const core::Point pt1 = ReadOpPoint(pointsBytes, i);
                            const core::Point pt2 = ReadOpPoint(pointsBytes, j);
                            const float p1x = pt1.x * dpiScale;
                            const float p1y = pt1.y * dpiScale;
                            const float p2x = pt2.x * dpiScale;
                            const float p2y = pt2.y * dpiScale;
                            if (((p1y > py) != (p2y > py)) &&
                                (px < (p2x - p1x) * (py - p1y) / (p2y - p1y + 0.000001f) + p1x)) {
                                ++crossings;
                            }
                        }

                        if ((crossings % 2) != 0) {
                            if (op->hasGradient) {
                                float t = ((px - gStart.x) * gdx + (py - gStart.y) * gdy) / glenSq;
                                t = compat::clamp(t, 0.0f, 1.0f);
                                const std::uint8_t a = static_cast<std::uint8_t>(static_cast<float>(op->gradStartColor.a) + t * (static_cast<float>(op->gradEndColor.a) - static_cast<float>(op->gradStartColor.a)));
                                const std::uint8_t r = static_cast<std::uint8_t>(static_cast<float>(op->gradStartColor.r) + t * (static_cast<float>(op->gradEndColor.r) - static_cast<float>(op->gradStartColor.r)));
                                const std::uint8_t g = static_cast<std::uint8_t>(static_cast<float>(op->gradStartColor.g) + t * (static_cast<float>(op->gradEndColor.g) - static_cast<float>(op->gradStartColor.g)));
                                const std::uint8_t b = static_cast<std::uint8_t>(static_cast<float>(op->gradStartColor.b) + t * (static_cast<float>(op->gradEndColor.b) - static_cast<float>(op->gradStartColor.b)));
                                const core::Color gradCol = ApplyOpacity(core::Color(r, g, b, a), currentOpacity);
                                pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x)] = gradCol.ToArgb();
                            } else {
                                pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x)] = pixelValue;
                            }
                        }
                    }
                }
                ++stats.renderedOps;
                break;
            }

            case DrawOpType::DrawImage: {
                if (currentClip.IsEmpty() || currentOpacity <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }
                const auto* const op = static_cast<const DrawImageOp*>(payload);
                if (!op->bitmapPtr) {
                    ++stats.culledOps;
                    break;
                }

                const auto* const bmp = static_cast<const graphics::Bitmap*>(op->bitmapPtr);
                if (bmp->GetWidth() == 0 || bmp->GetHeight() == 0) {
                    ++stats.culledOps;
                    break;
                }

                const core::Rect physDest = (dpiScale != 1.0f) ? toPhysRect(op->destRect) : op->destRect;
                const core::Rect visibleRect = IntersectRect(physDest, currentClip);
                if (visibleRect.IsEmpty() || physDest.width <= 0.0f || physDest.height <= 0.0f) {
                    ++stats.culledOps;
                    break;
                }

                std::uint32_t* const pixels = target->GetPixelBuffer();
                if (!pixels) {
                    ++stats.culledOps;
                    break;
                }
                const std::uint32_t stride = target->GetWidth();
                const float totalOpacity = currentOpacity * op->opacity;

                const std::int32_t y0 = static_cast<std::int32_t>(visibleRect.Top());
                const std::int32_t y1 = static_cast<std::int32_t>(visibleRect.Bottom());
                const std::int32_t x0 = static_cast<std::int32_t>(visibleRect.Left());
                const std::int32_t x1 = static_cast<std::int32_t>(visibleRect.Right());

                const float maxSrcX = static_cast<float>(bmp->GetWidth() - 1);
                const float maxSrcY = static_cast<float>(bmp->GetHeight() - 1);

                for (std::int32_t y = y0; y < y1; ++y) {
                    const float v = (static_cast<float>(y) - physDest.y) / physDest.height;
                    const float syF = op->srcRect.y + v * op->srcRect.height;
                    const std::uint32_t sy = static_cast<std::uint32_t>(compat::clamp(syF, 0.0f, maxSrcY));

                    for (std::int32_t x = x0; x < x1; ++x) {
                        const float u = (static_cast<float>(x) - physDest.x) / physDest.width;
                        const float sxF = op->srcRect.x + u * op->srcRect.width;
                        const std::uint32_t sx = static_cast<std::uint32_t>(compat::clamp(sxF, 0.0f, maxSrcX));

                        const core::Color srcColor = ApplyOpacity(bmp->GetPixel(sx, sy), totalOpacity);
                        const std::size_t dstIdx = static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(x);

                        if (srcColor.a == 255) {
                            pixels[dstIdx] = srcColor.ToArgb();
                        } else if (srcColor.a > 0) {
                            const std::uint32_t bgArgb = pixels[dstIdx];
                            const core::Color bgColor = core::Color::FromArgb(bgArgb);
                            const float alpha = static_cast<float>(srcColor.a) / 255.0f;
                            const float invAlpha = 1.0f - alpha;
                            const std::uint8_t outR = static_cast<std::uint8_t>(static_cast<float>(srcColor.r) * alpha + static_cast<float>(bgColor.r) * invAlpha);
                            const std::uint8_t outG = static_cast<std::uint8_t>(static_cast<float>(srcColor.g) * alpha + static_cast<float>(bgColor.g) * invAlpha);
                            const std::uint8_t outB = static_cast<std::uint8_t>(static_cast<float>(srcColor.b) * alpha + static_cast<float>(bgColor.b) * invAlpha);
                            const core::Color outColor(outR, outG, outB, 255);
                            pixels[dstIdx] = outColor.ToArgb();
                        }
                    }
                }
                ++stats.renderedOps;
                break;
            }

            default:
                break;
        }
    });

    return stats;
}

} // namespace rendering
} // namespace cppui
