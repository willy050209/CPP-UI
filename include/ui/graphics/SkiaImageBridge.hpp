// filepath: include/ui/graphics/SkiaImageBridge.hpp
/**
 * @file SkiaImageBridge.hpp
 * @brief Zero-copy Skia bitmap wrapping and hardware-accelerated image filter interoperability.
 *        Google Skia 點陣圖零拷貝封裝與硬體加速影像濾鏡互通介面。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"

namespace cppui {
namespace graphics {

/// <summary>
/// Google Skia vector acceleration and image filter bridge (SkiaImageBridge).
/// Provides zero-copy memory sharing between Bitmap and SkBitmap, wrapping SkImageFilters hardware acceleration.
/// Google Skia 向量加速與影像濾鏡橋接器 (SkiaImageBridge)。
/// 提供 Bitmap 與 SkBitmap 之零拷貝記憶體共享，並封裝 SkImageFilters 硬體濾鏡加速。
/// </summary>
class SkiaImageBridge {
public:
    /// <summary>
    /// Checks whether native Skia support is available in the current build.
    /// 檢查當前建置環境是否具備原生 Skia 支援。
    /// </summary>
    /// <returns>True if Skia is enabled and linked; otherwise false. / 若啟用且連結 Skia 傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto IsSkiaAvailable() noexcept -> bool;

    /// <summary>
    /// Attempts to execute zero-copy Gaussian blur using the Skia shader pipeline.
    /// 嘗試使用 Skia 向量著色管線執行零拷貝高斯模糊加速。
    /// </summary>
    /// <param name="bmp">Target bitmap to blur in place. / 目標點陣影像。</param>
    /// <param name="sigmaX">Horizontal standard deviation. / X 方向標準差。</param>
    /// <param name="sigmaY">Vertical standard deviation. / Y 方向標準差。</param>
    /// <returns>True on success; false if Skia is unavailable or failed (caller falls back to CPU engine). / 若成功執行傳回 true；若 Skia 未啟用或處理失敗傳回 false (由呼叫端回退至 CPU 引擎)。</returns>
    static auto TryGaussianBlur(Bitmap& bmp, float sigmaX, float sigmaY) -> bool;
};

} // namespace graphics
} // namespace cppui
