// filepath: src/graphics/SkiaImageBridge.cpp
/**
 * @file SkiaImageBridge.cpp
 * @brief Implements zero-copy Skia integration and hardware-accelerated Gaussian blur when CPPUI_HAS_SKIA is active.
 *        實作 Skia 零拷貝整合與硬體加速高斯模糊（於 CPPUI_HAS_SKIA 啟用時生效）。
 */

#include "ui/graphics/SkiaImageBridge.hpp"

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkSurface.h"
#include "include/effects/SkImageFilters.h"
#endif

namespace cppui {
namespace graphics {

auto SkiaImageBridge::IsSkiaAvailable() noexcept -> bool {
#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    return true;
#else
    return false;
#endif
}

auto SkiaImageBridge::TryGaussianBlur(
    [[maybe_unused]] Bitmap& bmp,
    [[maybe_unused]] float sigmaX,
    [[maybe_unused]] float sigmaY
) -> bool {
#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (width == 0 || height == 0 || sigmaX <= 0.0f) {
        return false;
    }
    const float resolvedSigmaY = (sigmaY <= 0.0f) ? sigmaX : sigmaY;

    const auto pixelSpan = bmp.GetPixelSpanMut();
    std::uint32_t* const rawPixels = pixelSpan.data();
    if (!rawPixels) {
        return false;
    }

    // Install existing contiguous pixel buffer into SkBitmap with zero copy
    // 零拷貝以 SkBitmap 安裝現有連續記憶體緩衝區
    const SkImageInfo info = SkImageInfo::Make(
        static_cast<int>(width),
        static_cast<int>(height),
        kBGRA_8888_SkColorType,
        kPremul_SkAlphaType
    );
    SkBitmap srcBitmap;
    if (!srcBitmap.installPixels(info, rawPixels, bmp.GetStride())) {
        return false;
    }

    const sk_sp<SkImage> srcImage = srcBitmap.asImage();
    if (!srcImage) {
        return false;
    }

    const sk_sp<SkSurface> surface = SkSurface::MakeRaster(info);
    if (!surface) {
        return false;
    }

    SkCanvas* const canvas = surface->getCanvas();
    if (!canvas) {
        return false;
    }

    SkPaint paint;
    paint.setImageFilter(SkImageFilters::Blur(sigmaX, resolvedSigmaY, nullptr));
    canvas->drawImage(srcImage, 0.0f, 0.0f, SkSamplingOptions(), &paint);

    // Read blurred pixels back into original buffer
    // 讀回至原始像素緩衝區
    if (!surface->readPixels(info, rawPixels, bmp.GetStride(), 0, 0)) {
        return false;
    }

    return true;
#else
    return false;
#endif
}

} // namespace graphics
} // namespace cppui
