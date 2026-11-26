// filepath: src/rendering/backend/SkiaRenderTarget.hpp
/**
 * @file SkiaRenderTarget.hpp
 * @brief Google Skia vector canvas implementation of IRenderTarget wrapping SkSurface and SkCanvas.
 *        基於 Google Skia 向量畫布之渲染目標實作，封裝 SkSurface 與 SkCanvas。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
#include "ui/rendering/backend/IRenderContext.hpp"

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include "include/core/SkColor.h"
#include "include/core/SkRect.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPixmap.h"

namespace cppui {
namespace rendering {

/// <summary>
/// Google Skia vector canvas render target (SkiaRenderTarget).
/// Wraps SkSurface and SkCanvas to provide hardware/raster vector drawing and pixel readback.
/// 基於 Google Skia 向量畫布之渲染目標 (SkiaRenderTarget)。
/// 封裝 SkSurface 與 SkCanvas，提供高速向量圖元繪製與像素讀取。
/// </summary>
class SkiaRenderTarget : public IRenderTarget {
public:
    /// <summary>
    /// Constructs a SkiaRenderTarget from an existing SkSurface.
    /// 從既有的 SkSurface 建構 SkiaRenderTarget。
    /// </summary>
    /// <param name="surface">Skia surface smart pointer. / Skia 畫布表面智慧指標。</param>
    explicit SkiaRenderTarget(sk_sp<SkSurface> surface)
        : m_surface(std::move(surface)) {
        if (m_surface) {
            m_canvas = m_surface->getCanvas();
            m_width = static_cast<std::uint32_t>(m_surface->width());
            m_height = static_cast<std::uint32_t>(m_surface->height());
            m_pixels.resize(static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height), 0);
        }
    }

    /// <summary>
    /// Returns the render target width in pixels.
    /// 取得畫布寬度 (像素)。
    /// </summary>
    /// <returns>Width in pixels. / 寬度像素值。</returns>
    COMPAT_NODISCARD auto GetWidth() const noexcept -> std::uint32_t override { return m_width; }

    /// <summary>
    /// Returns the render target height in pixels.
    /// 取得畫布高度 (像素)。
    /// </summary>
    /// <returns>Height in pixels. / 高度像素值。</returns>
    COMPAT_NODISCARD auto GetHeight() const noexcept -> std::uint32_t override { return m_height; }

    /// <summary>
    /// Clears the SkCanvas with the specified color.
    /// 使用指定色彩清除 SkCanvas 畫布。
    /// </summary>
    /// <param name="color">Background clear color. / 背景色彩。</param>
    auto Clear(core::Color color) -> void override {
        if (m_canvas) {
            m_canvas->clear(SkColorSetARGB(color.a, color.r, color.g, color.b));
        }
    }

    /// <summary>
    /// Fills a rectangle on the SkCanvas with anti-aliased solid color.
    /// 於 SkCanvas 上以反鋸齒純色填滿矩形區域。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="color">Fill color. / 填色色彩。</param>
    auto FillRect(const core::Rect& rect, core::Color color) -> void override {
        if (m_canvas) {
            SkPaint paint;
            paint.setColor(SkColorSetARGB(color.a, color.r, color.g, color.b));
            paint.setStyle(SkPaint::kFill_Style);
            paint.setAntiAlias(true);
            m_canvas->drawRect(SkRect::MakeXYWH(rect.x, rect.y, rect.width, rect.height), paint);
        }
    }

    /// <summary>
    /// Synchronizes pixels from the SkSurface and returns the CPU pixel buffer pointer.
    /// 從 SkSurface 同步像素並回傳 CPU 像素緩衝區指標。
    /// </summary>
    /// <returns>Pointer to BGRA8888 pixel buffer. / 指向 BGRA8888 像素緩衝區的指標。</returns>
    auto GetPixelBuffer() noexcept -> std::uint32_t* override {
        SyncPixels();
        return m_pixels.data();
    }

    /// <summary>
    /// Returns the underlying SkCanvas pointer.
    /// 取得底層 SkCanvas 指標。
    /// </summary>
    /// <returns>Opaque pointer to SkCanvas. / 指向 SkCanvas 的指標。</returns>
    auto GetSkCanvas() noexcept -> void* override {
        return static_cast<void*>(m_canvas);
    }

    /// <summary>
    /// Returns the typed SkCanvas pointer.
    /// 取得具型別之 SkCanvas 指標。
    /// </summary>
    /// <returns>SkCanvas pointer. / SkCanvas 指標。</returns>
    COMPAT_NODISCARD auto GetCanvas() const noexcept -> SkCanvas* {
        return m_canvas;
    }

    /// <summary>
    /// Returns the underlying SkSurface smart pointer.
    /// 取得底層 SkSurface 智慧指標。
    /// </summary>
    /// <returns>SkSurface reference-counted handle. / SkSurface 共享指標。</returns>
    COMPAT_NODISCARD auto GetSurface() const noexcept -> sk_sp<SkSurface> {
        return m_surface;
    }

    /// <summary>
    /// Reads back rendered pixels from SkSurface into the local CPU buffer.
    /// 將 SkSurface 已渲染像素讀回本地 CPU 緩衝區。
    /// </summary>
    auto SyncPixels() -> void {
        if (m_surface && !m_pixels.empty()) {
            const SkImageInfo info = SkImageInfo::Make(
                static_cast<std::int32_t>(m_width),
                static_cast<std::int32_t>(m_height),
                kBGRA_8888_SkColorType,
                kPremul_SkAlphaType
            );
            m_surface->readPixels(
                info,
                m_pixels.data(),
                static_cast<std::size_t>(m_width) * sizeof(std::uint32_t),
                0,
                0
            );
        }
    }

private:
    // Owned Skia surface / 擁有的 Skia 表面物件
    sk_sp<SkSurface>           m_surface;
    // Non-owning canvas pointer retrieved from m_surface / 從 m_surface 取得之畫布指標
    SkCanvas*                  m_canvas = nullptr;
    // Target width in pixels / 畫布寬度 (像素)
    std::uint32_t              m_width = 0;
    // Target height in pixels / 畫布高度 (像素)
    std::uint32_t              m_height = 0;
    // CPU readback pixel buffer / CPU 讀回像素緩衝區
    std::vector<std::uint32_t> m_pixels;
};

} // namespace rendering
} // namespace cppui

#endif // CPPUI_HAS_SKIA
