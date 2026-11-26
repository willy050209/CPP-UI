// filepath: tests/PixelParityTestUtils.hpp
/**
 * @file PixelParityTestUtils.hpp
 * @brief Cross-rendering-backend pixel similarity metrics (MSE, PSNR, SSIM) for pure functional image parity verification.
 *        跨渲染後端像素相似度度量工具 (MSE, PSNR, SSIM)，提供純函數圖像一致性驗證。
 */

#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include "compat/Compat.hpp"

namespace cppui {
namespace test {

/// <summary>
/// Pixel parity comparison result structure.
/// 像素一致性比較結果結構。
/// </summary>
struct ParityResult final {
    double mse = 0.0;
    double psnr = 0.0;
    double ssim = 0.0;
    bool passed = false;
};

/// <summary>
/// Pure-function utility class for cross-backend pixel comparison, PSNR, and SSIM verification.
/// 跨後端像素比較與訊噪比/結構相似度純函數工具類別。
/// </summary>
class PixelParityTestUtils final {
public:
    /// <summary>
    /// Computes Mean Squared Error (MSE) between two pixel buffers.
    /// 計算兩組像素緩衝區之均方誤差 (Mean Squared Error)。
    /// </summary>
    /// <param name="bufA">First 32-bit (ARGB/BGRA) pixel buffer span. / 第一組 32-bit (ARGB/BGRA) 像素緩衝區視圖。</param>
    /// <param name="bufB">Second 32-bit (ARGB/BGRA) pixel buffer span. / 第二組 32-bit (ARGB/BGRA) 像素緩衝區視圖。</param>
    /// <param name="width">Canvas width in pixels. / 畫布寬度 (像素)。</param>
    /// <param name="height">Canvas height in pixels. / 畫布高度 (像素)。</param>
    /// <returns>MSE floating-point value. / MSE 均方誤差浮點數值。</returns>
    /// <exception cref="std::invalid_argument">Thrown when dimensions are zero or buffers are too small. / 當寬高為 0 或緩衝區大小不足時擲出。</exception>
    COMPAT_NODISCARD static auto ComputeMSE(
        const compat::span<const std::uint32_t> bufA,
        const compat::span<const std::uint32_t> bufB,
        const std::uint32_t width,
        const std::uint32_t height
    ) -> double {
        if (width == 0 || height == 0) {
            throw std::invalid_argument("PixelParityTestUtils::ComputeMSE: Dimensions must be greater than zero.");
        }
        const std::size_t totalPixels = static_cast<std::size_t>(width) * height;
        if (bufA.size() < totalPixels || bufB.size() < totalPixels) {
            throw std::invalid_argument("PixelParityTestUtils::ComputeMSE: Buffer size smaller than width * height.");
        }

        double sumSq = 0.0;
        for (std::size_t i = 0; i < totalPixels; ++i) {
            const std::uint32_t pA = bufA[i];
            const std::uint32_t pB = bufB[i];

            const std::int32_t rA = static_cast<std::int32_t>((pA >> 16) & 0xFF);
            const std::int32_t gA = static_cast<std::int32_t>((pA >> 8) & 0xFF);
            const std::int32_t bA = static_cast<std::int32_t>(pA & 0xFF);

            const std::int32_t rB = static_cast<std::int32_t>((pB >> 16) & 0xFF);
            const std::int32_t gB = static_cast<std::int32_t>((pB >> 8) & 0xFF);
            const std::int32_t bB = static_cast<std::int32_t>(pB & 0xFF);

            const std::int32_t dr = rA - rB;
            const std::int32_t dg = gA - gB;
            const std::int32_t db = bA - bB;

            sumSq += static_cast<double>(dr * dr + dg * dg + db * db);
        }

        return sumSq / (3.0 * static_cast<double>(totalPixels));
    }

    /// <summary>
    /// Computes Peak Signal-to-Noise Ratio (PSNR, in dB) between two pixel buffers.
    /// Returns 100.0 dB when buffers are bit-identical (MSE == 0).
    /// 計算兩組像素緩衝區之峰值訊噪比 (Peak Signal-to-Noise Ratio, in dB)。
    /// 若兩緩衝區像素位元級完全一致 (MSE == 0)，回傳 100.0 dB 代表完美一致。
    /// </summary>
    /// <param name="bufA">First pixel buffer span. / 第一組像素緩衝區視圖。</param>
    /// <param name="bufB">Second pixel buffer span. / 第二組像素緩衝區視圖。</param>
    /// <param name="width">Canvas width in pixels. / 畫布寬度 (像素)。</param>
    /// <param name="height">Canvas height in pixels. / 畫布高度 (像素)。</param>
    /// <returns>PSNR value in decibels (dB). / PSNR 數值 (分貝 dB)。</returns>
    /// <exception cref="std::invalid_argument">Thrown when dimensions are zero or buffers are too small. / 當寬高為 0 或緩衝區大小不足時擲出。</exception>
    COMPAT_NODISCARD static auto ComputePSNR(
        const compat::span<const std::uint32_t> bufA,
        const compat::span<const std::uint32_t> bufB,
        const std::uint32_t width,
        const std::uint32_t height
    ) -> double {
        const double mse = ComputeMSE(bufA, bufB, width, height);
        if (mse <= 1e-9) {
            // Bit-identical buffers return theoretical high value
            // 位元完全一致，傳回理論高值
            return 100.0;
        }
        return 10.0 * std::log10((255.0 * 255.0) / mse);
    }

    /// <summary>
    /// Computes Structural Similarity Index (SSIM in [0, 1]) between two pixel buffers
    /// using ITU-R BT.601 luma weighting and 8x8 sliding local windows.
    /// 計算兩組像素緩衝區之結構相似度 (Structural Similarity Index, SSIM in [0, 1])。
    /// 依據 ITU-R BT.601 亮度加權公式與 8x8 局部窗口滑動運算。
    /// </summary>
    /// <param name="bufA">First pixel buffer span. / 第一組像素緩衝區視圖。</param>
    /// <param name="bufB">Second pixel buffer span. / 第二組像素緩衝區視圖。</param>
    /// <param name="width">Canvas width in pixels. / 畫布寬度 (像素)。</param>
    /// <param name="height">Canvas height in pixels. / 畫布高度 (像素)。</param>
    /// <returns>SSIM similarity in [0.0, 1.0]. / SSIM 相似度數值，範圍介於 0.0 (完全不同) 至 1.0 (完全相同)。</returns>
    /// <exception cref="std::invalid_argument">Thrown when dimensions are zero or buffers are too small. / 當寬高為 0 或緩衝區大小不足時擲出。</exception>
    COMPAT_NODISCARD static auto ComputeSSIM(
        const compat::span<const std::uint32_t> bufA,
        const compat::span<const std::uint32_t> bufB,
        const std::uint32_t width,
        const std::uint32_t height
    ) -> double {
        if (width == 0 || height == 0) {
            throw std::invalid_argument("PixelParityTestUtils::ComputeSSIM: Dimensions must be greater than zero.");
        }
        const std::size_t totalPixels = static_cast<std::size_t>(width) * height;
        if (bufA.size() < totalPixels || bufB.size() < totalPixels) {
            throw std::invalid_argument("PixelParityTestUtils::ComputeSSIM: Buffer size smaller than width * height.");
        }

        // Standard SSIM stability constants: C1 = (K1*L)^2, C2 = (K2*L)^2 where K1=0.01, K2=0.03, L=255
        // 常數定義 (對齊標準 SSIM 規範: C1 = (K1*L)^2, C2 = (K2*L)^2, 其中 K1=0.01, K2=0.03, L=255)
        constexpr double c1 = (0.01 * 255.0) * (0.01 * 255.0); // 6.5025
        constexpr double c2 = (0.03 * 255.0) * (0.03 * 255.0); // 58.5225

        constexpr std::uint32_t kWindowSize = 8;
        if (width < kWindowSize || height < kWindowSize) {
            // Use a single global window when the image is smaller than 8x8
            // 影像小於 8x8 時採用全域單窗口計算
            return ComputeWindowSSIM(bufA, bufB, 0, 0, width, height, width, c1, c2);
        }

        double totalSsim = 0.0;
        std::size_t windowCount = 0;

        for (std::uint32_t y = 0; y + kWindowSize <= height; y += kWindowSize) {
            for (std::uint32_t x = 0; x + kWindowSize <= width; x += kWindowSize) {
                totalSsim += ComputeWindowSSIM(bufA, bufB, x, y, kWindowSize, kWindowSize, width, c1, c2);
                windowCount++;
            }
        }

        return (windowCount > 0) ? (totalSsim / static_cast<double>(windowCount)) : 1.0;
    }

    /// <summary>
    /// Executes cross-backend parity assertion checks against minimum PSNR and SSIM thresholds.
    /// 執行跨後端一致性斷言檢查，驗證 PSNR 與 SSIM 是否達標。
    /// </summary>
    /// <param name="bufA">First pixel buffer span. / 第一組像素緩衝區視圖。</param>
    /// <param name="bufB">Second pixel buffer span. / 第二組像素緩衝區視圖。</param>
    /// <param name="width">Canvas width in pixels. / 畫布寬度 (像素)。</param>
    /// <param name="height">Canvas height in pixels. / 畫布高度 (像素)。</param>
    /// <param name="minPsnr">Minimum required PSNR (dB). / 最低要求 PSNR (dB)。</param>
    /// <param name="minSsim">Minimum required SSIM [0, 1]. / 最低要求 SSIM [0, 1]。</param>
    /// <returns>ParityResult statistics structure. / ParityResult 統計結構。</returns>
    /// <exception cref="std::invalid_argument">Thrown when dimensions are zero or buffers are too small. / 當寬高為 0 或緩衝區大小不足時擲出。</exception>
    COMPAT_NODISCARD static auto VerifyParity(
        const compat::span<const std::uint32_t> bufA,
        const compat::span<const std::uint32_t> bufB,
        const std::uint32_t width,
        const std::uint32_t height,
        const double minPsnr,
        const double minSsim
    ) -> ParityResult {
        const double mse = ComputeMSE(bufA, bufB, width, height);
        const double psnr = ComputePSNR(bufA, bufB, width, height);
        const double ssim = ComputeSSIM(bufA, bufB, width, height);

        ParityResult res;
        res.mse = mse;
        res.psnr = psnr;
        res.ssim = ssim;
        res.passed = (psnr >= minPsnr) && (ssim >= minSsim);
        return res;
    }

private:
    /// <summary>
    /// Computes SSIM for a single local window.
    /// 計算單一局部窗口之 SSIM。
    /// </summary>
    COMPAT_NODISCARD static auto ComputeWindowSSIM(
        const compat::span<const std::uint32_t> bufA,
        const compat::span<const std::uint32_t> bufB,
        const std::uint32_t startX,
        const std::uint32_t startY,
        const std::uint32_t winW,
        const std::uint32_t winH,
        const std::uint32_t stride,
        const double c1,
        const double c2
    ) noexcept -> double {
        const std::size_t n = static_cast<std::size_t>(winW) * winH;
        if (n == 0) {
            return 1.0;
        }

        double sumX = 0.0;
        double sumY = 0.0;

        for (std::uint32_t wy = 0; wy < winH; ++wy) {
            const std::size_t rowOffset = static_cast<std::size_t>(startY + wy) * stride + startX;
            for (std::uint32_t wx = 0; wx < winW; ++wx) {
                const std::uint32_t pA = bufA[rowOffset + wx];
                const std::uint32_t pB = bufB[rowOffset + wx];

                const double lumaA = 0.299 * static_cast<double>((pA >> 16) & 0xFF) +
                                     0.587 * static_cast<double>((pA >> 8) & 0xFF) +
                                     0.114 * static_cast<double>(pA & 0xFF);
                const double lumaB = 0.299 * static_cast<double>((pB >> 16) & 0xFF) +
                                     0.587 * static_cast<double>((pB >> 8) & 0xFF) +
                                     0.114 * static_cast<double>(pB & 0xFF);

                sumX += lumaA;
                sumY += lumaB;
            }
        }

        const double muX = sumX / static_cast<double>(n);
        const double muY = sumY / static_cast<double>(n);

        double varX = 0.0;
        double varY = 0.0;
        double covXY = 0.0;

        for (std::uint32_t wy = 0; wy < winH; ++wy) {
            const std::size_t rowOffset = static_cast<std::size_t>(startY + wy) * stride + startX;
            for (std::uint32_t wx = 0; wx < winW; ++wx) {
                const std::uint32_t pA = bufA[rowOffset + wx];
                const std::uint32_t pB = bufB[rowOffset + wx];

                const double lumaA = 0.299 * static_cast<double>((pA >> 16) & 0xFF) +
                                     0.587 * static_cast<double>((pA >> 8) & 0xFF) +
                                     0.114 * static_cast<double>(pA & 0xFF);
                const double lumaB = 0.299 * static_cast<double>((pB >> 16) & 0xFF) +
                                     0.587 * static_cast<double>((pB >> 8) & 0xFF) +
                                     0.114 * static_cast<double>(pB & 0xFF);

                const double dx = lumaA - muX;
                const double dy = lumaB - muY;

                varX += dx * dx;
                varY += dy * dy;
                covXY += dx * dy;
            }
        }

        const double sigmaX2 = varX / static_cast<double>(n);
        const double sigmaY2 = varY / static_cast<double>(n);
        const double sigmaXY = covXY / static_cast<double>(n);

        const double numerator = (2.0 * muX * muY + c1) * (2.0 * sigmaXY + c2);
        const double denominator = (muX * muX + muY * muY + c1) * (sigmaX2 + sigmaY2 + c2);

        if (denominator <= 0.0) {
            return 1.0;
        }
        return numerator / denominator;
    }
};

} // namespace test
} // namespace cppui
