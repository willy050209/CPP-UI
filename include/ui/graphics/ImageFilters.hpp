// filepath: include/ui/graphics/ImageFilters.hpp
/**
 * @file ImageFilters.hpp
 * @brief Complete suite of high-performance image processing filters (grayscale, thresholding, blurs, edges).
 *        高效能影像處理濾鏡完整套件 (灰階、二值化、模糊平滑、邊緣偵測)。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/ParallelOptions.hpp"

namespace cppui {
namespace graphics {

// Grayscale conversion luminance weight standards (GrayscaleMethod)
// 灰階轉換演算法標準權重模式列舉 (GrayscaleMethod)
enum class GrayscaleMethod : std::uint8_t {
    BT601 = 0,     // ITU-R BT.601: (77R + 150G + 29B) >> 8
    BT709 = 1,     // ITU-R BT.709: (54R + 183G + 19B) >> 8
    Average = 2,   // Arithmetic mean: (R + G + B) / 3 / 算術平均法
    Lightness = 3  // Desaturated lightness: (max(R,G,B) + min(R,G,B)) / 2 / 去飽和明度法
};

// Binary thresholding operation modes (ThresholdType)
// 二值化運算門檻模式列舉 (ThresholdType)
enum class ThresholdType : std::uint8_t {
    Binary = 0,         // v > T ? 255 : 0
    BinaryInverted = 1, // v > T ? 0 : 255
    Truncate = 2,       // v > T ? T : v
    ToZero = 3          // v > T ? v : 0
};

// Edge detection operators (EdgeOperator)
// 邊緣偵測算子列舉 (EdgeOperator)
enum class EdgeOperator : std::uint8_t {
    Sobel = 0,
    Prewitt = 1,
    Scharr = 2,
    Laplacian = 3
};

/// <summary>
/// High-performance image processing filter suite (ImageFilters).
/// Covers color space conversion, adaptive thresholding, six smoothing/blur filters, and edge detection
/// with fixed-point arithmetic and ParallelOptions support.
/// 高效能影像濾鏡與運算套件 (ImageFilters)。
/// 涵蓋色彩空間轉換、自適應二值化、六大模糊平滑演算法與邊緣偵測，全面支援定點數與 ParallelOptions。
/// </summary>
class ImageFilters {
public:
    // -------------------------------------------------------------------------
    // 1. Grayscale Conversion / 灰階轉換
    // -------------------------------------------------------------------------

    /// <summary>
    /// Converts a bitmap to grayscale in place.
    /// 就地將點陣影像轉為灰階 (In-place)。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="method">Grayscale luminance method. / 灰階轉換標準方法。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    static auto Grayscale(
        Bitmap& bmp,
        GrayscaleMethod method = GrayscaleMethod::BT601,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Pure function variant: converts a source bitmap to a new grayscale Bitmap copy.
    /// 純函數版本：將來源點陣影像轉為灰階並傳回新 Bitmap 實例副本。
    /// </summary>
    /// <param name="src">Read-only source bitmap. / 來源唯讀點陣影像。</param>
    /// <param name="method">Grayscale luminance method. / 灰階轉換標準方法。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <returns>Shared pointer to the converted grayscale Bitmap. / 轉換後之新 Bitmap 共享指標。</returns>
    COMPAT_NODISCARD static auto ToGrayscale(
        const Bitmap& src,
        GrayscaleMethod method = GrayscaleMethod::BT601,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> std::shared_ptr<Bitmap>;

    // -------------------------------------------------------------------------
    // 2. Thresholding & Binarization / 二值化
    // -------------------------------------------------------------------------

    /// <summary>
    /// Applies global binary thresholding using a constant threshold.
    /// 依據指定常數閥值執行全域二值化。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="threshold">Threshold value (0-255). / 門檻值 (0~255)。</param>
    /// <param name="type">Thresholding mode. / 二值化型態。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    static auto Threshold(
        Bitmap& bmp,
        std::uint8_t threshold,
        ThresholdType type = ThresholdType::Binary,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Computes the optimal global threshold maximizing between-class variance via Otsu's method.
    /// 依據大津法 (Otsu's method) 計算最大類間變異數之全圖自動最佳門檻。
    /// </summary>
    /// <param name="bmp">Source bitmap. / 來源點陣影像。</param>
    /// <returns>Computed optimal threshold (0-255). / 計算得出之最佳二值化門檻數值 (0~255)。</returns>
    COMPAT_NODISCARD static auto ComputeOtsuThreshold(const Bitmap& bmp) -> std::uint8_t;

    /// <summary>
    /// Applies automatic binarization using Otsu's optimal threshold.
    /// 執行大津法自動二值化 (Otsu Binarization)。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="type">Thresholding mode. / 二值化型態。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    static auto OtsuThreshold(
        Bitmap& bmp,
        ThresholdType type = ThresholdType::Binary,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies local adaptive thresholding across a neighborhood window.
    /// 執行局部自適應二值化 (Adaptive Thresholding)。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="blockSize">Neighborhood window size (must be odd and >= 3). / 局部鄰域視窗大小 (必須為奇數且 >= 3)。</param>
    /// <param name="c">Constant offset subtracted from the local mean. / 從局部均值扣除之常數偏移量。</param>
    /// <param name="useGaussian">Whether to use Gaussian weights instead of box mean. / 是否以局部高斯加權替代方框均值。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when blockSize is even or < 3. / 若 blockSize 為偶數或小於 3 擲出例外。</exception>
    static auto AdaptiveThreshold(
        Bitmap& bmp,
        std::int32_t blockSize,
        std::int32_t c,
        bool useGaussian = false,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    // -------------------------------------------------------------------------
    // 3. Blur Filters / 模糊平滑濾鏡
    // -------------------------------------------------------------------------

    /// <summary>
    /// Applies box blur using separable 1D convolution.
    /// 執行方框模糊 (Box Blur)，內部以可分離 1D 核心高速計算。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="radius">Blur radius in pixels (must be >= 0). / 模糊半徑 (像素距離，必須 >= 0)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when radius < 0. / 若 radius < 0 擲出例外。</exception>
    static auto BoxBlur(
        Bitmap& bmp,
        std::int32_t radius,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies mean/average blur with the specified kernel size.
    /// 執行均值模糊 (Mean / Average Blur)。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="kernelSize">Kernel size (must be odd and >= 1). / 卷積核尺寸 (必須為奇數且 >= 1)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when kernelSize is even or < 1. / 若 kernelSize 為偶數或小於 1 擲出例外。</exception>
    static auto MeanBlur(
        Bitmap& bmp,
        std::int32_t kernelSize,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies Gaussian blur, optionally delegating to Skia acceleration when available.
    /// 執行高斯模糊 (Gaussian Blur)。支援 Skia 硬體加速優先切換。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="sigmaX">Horizontal standard deviation (must be > 0). / X 方向標準差 (必須 > 0)。</param>
    /// <param name="sigmaY">Vertical standard deviation (<= 0 defaults to sigmaX). / Y 方向標準差 (<= 0 代表等於 sigmaX)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <param name="preferSkia">Whether to prefer Skia SIMD/hardware acceleration when available. / 若 Skia 可用時是否優先啟用 Skia SIMD/硬體加速。</param>
    /// <exception cref="std::invalid_argument">Thrown when sigmaX <= 0. / 若 sigmaX <= 0 擲出例外。</exception>
    static auto GaussianBlur(
        Bitmap& bmp,
        float sigmaX,
        float sigmaY = 0.0f,
        const ParallelOptions& options = ParallelOptions::Sequential(),
        bool preferSkia = true
    ) -> void;

    /// <summary>
    /// Applies median blur to remove salt-and-pepper noise.
    /// 執行中值模糊 (Median Blur)，有效濾除胡椒鹽雜訊。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="kernelSize">Neighborhood kernel size (3 or 5). / 鄰域核尺寸 (3 或 5，必須為奇數)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when kernelSize is not 3 or 5. / 若 kernelSize 非 3 或 5 擲出例外。</exception>
    static auto MedianBlur(
        Bitmap& bmp,
        std::int32_t kernelSize = 3,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies directional motion blur simulating linear camera or object motion.
    /// 執行動態模糊 (Motion Blur)，模擬線性方向運動造成的拖影。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="length">Motion blur length in pixels (must be >= 1). / 動態拖影長度 (像素，必須 >= 1)。</param>
    /// <param name="angleDegrees">Motion angle in degrees (0-360). / 運動方向角度 (0~360 度)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when length < 1. / 若 length < 1 擲出例外。</exception>
    static auto MotionBlur(
        Bitmap& bmp,
        std::int32_t length,
        float angleDegrees,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies edge-preserving bilateral filtering combining spatial and color distance weights.
    /// 執行雙邊濾波 (Bilateral Filter)，結合空間與色彩距離達成保邊平滑。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="radius">Spatial filter radius (must be >= 1). / 濾波空間半徑 (必須 >= 1)。</param>
    /// <param name="sigmaColor">Color intensity standard deviation (must be > 0). / 色彩強度標準差 (必須 > 0)。</param>
    /// <param name="sigmaSpace">Spatial distance standard deviation (must be > 0). / 空間距離標準差 (必須 > 0)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when radius < 1 or sigmas <= 0. / 若參數範圍不合法擲出例外。</exception>
    static auto BilateralFilter(
        Bitmap& bmp,
        std::int32_t radius,
        float sigmaColor,
        float sigmaSpace,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    // -------------------------------------------------------------------------
    // 4. Edge Detection / 邊緣偵測
    // -------------------------------------------------------------------------

    /// <summary>
    /// Applies first- or second-order gradient edge detection (Sobel, Prewitt, Scharr, Laplacian).
    /// 執行一階或二階微分梯度邊緣偵測 (Sobel, Prewitt, Scharr, Laplacian)。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="op">Edge operator type. / 邊緣算子種類。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    static auto DetectEdges(
        Bitmap& bmp,
        EdgeOperator op = EdgeOperator::Sobel,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Applies multi-stage Canny edge detection (Gaussian smoothing, Sobel gradient, NMS, hysteresis).
    /// 執行 Canny 多階段邊緣偵測演算法。
    /// 包含高斯濾波、Sobel 梯度強度/方向計算、非極大值抑制 (NMS) 與雙門檻遲滯追蹤。
    /// </summary>
    /// <param name="bmp">Target bitmap. / 目標點陣影像。</param>
    /// <param name="lowThreshold">Low hysteresis threshold. / 低門檻值。</param>
    /// <param name="highThreshold">High hysteresis threshold (must be >= lowThreshold). / 高門檻值 (必須 >= lowThreshold)。</param>
    /// <param name="gaussianSigma">Pre-smoothing Gaussian sigma (defaults to 1.0f). / 前置平滑之高斯標準差 (預設 1.0f)。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when lowThreshold > highThreshold. / 若 lowThreshold > highThreshold 擲出例外。</exception>
    static auto Canny(
        Bitmap& bmp,
        std::uint8_t lowThreshold,
        std::uint8_t highThreshold,
        float gaussianSigma = 1.0f,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;
};

} // namespace graphics
} // namespace cppui
