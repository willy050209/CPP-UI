// filepath: include/ui/graphics/Convolution.hpp
/**
 * @file Convolution.hpp
 * @brief Separable and 2D convolution kernel definitions and execution engine with fixed-point arithmetic.
 *        可分離與二維通用定點數卷積核定義及高效能運算引擎。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/ParallelOptions.hpp"

namespace cppui {
namespace graphics {

// Border pixel handling mode for convolution (BorderMode)
// 卷積邊界外像素處理模式列舉 (BorderMode)
enum class BorderMode : std::uint8_t {
    Replicate = 0, // Clamp coordinates to nearest border pixel / 重複邊緣像素 (Clamp 至邊界)
    Reflect   = 1, // Mirror coordinates across border / 鏡射邊緣像素 (Mirror)
    Constant  = 2  // Use constant zero/transparent pixel outside bounds / 常數邊緣像素 (預設全透明/黑色)
};

/// <summary>
/// 1D fixed-point separable convolution kernel (SeparableKernel).
/// Decomposes 2D convolution into horizontal and vertical 1D passes satisfying K = v * h^T.
/// 1D 定點數可分離卷積核 (SeparableKernel)。
/// 水平與垂直 1D 核拆解，滿足 K = v * h^T。
/// </summary>
struct SeparableKernel {
    // Horizontal fixed-point integer weights / 水平定點數整數權重
    std::vector<std::int32_t> hWeights;
    // Vertical fixed-point integer weights / 垂直定點數整數權重
    std::vector<std::int32_t> vWeights;
    // Horizontal normalization divisor (must be > 0) / 水平標準化除數 (必須 > 0)
    std::int32_t hDivisor{ 1 };
    // Vertical normalization divisor (must be > 0) / 垂直標準化除數 (必須 > 0)
    std::int32_t vDivisor{ 1 };
    // Horizontal radius (kernel length is 2 * radiusX + 1) / 水平半徑 (核長度為 2 * radiusX + 1)
    std::int32_t radiusX{ 0 };
    // Vertical radius (kernel length is 2 * radiusY + 1) / 垂直半徑 (核長度為 2 * radiusY + 1)
    std::int32_t radiusY{ 0 };
};

/// <summary>
/// General 2D fixed-point convolution kernel (Kernel2D).
/// 2D 通用定點數卷積核 (Kernel2D)。
/// </summary>
struct Kernel2D {
    // Kernel width / 核寬度
    std::int32_t width{ 0 };
    // Kernel height / 核高度
    std::int32_t height{ 0 };
    // Anchor X coordinate (defaults to width / 2) / 錨點 X 座標 (預設 width / 2)
    std::int32_t anchorX{ 0 };
    // Anchor Y coordinate (defaults to height / 2) / 錨點 Y 座標 (預設 height / 2)
    std::int32_t anchorY{ 0 };
    // Kernel weight array of size width * height / 權重陣列 (大小為 width * height)
    std::vector<std::int32_t> weights;
    // Normalization divisor (must be != 0) / 標準化除數 (必須 != 0)
    std::int32_t divisor{ 1 };
    // Constant bias offset added to result / 偏置常數 (加至結果)
    std::int32_t offset{ 0 };
};

/// <summary>
/// High-performance fixed-point convolution execution engine (ConvolutionEngine).
/// Integrates separable kernel decomposition, fixed-point integer arithmetic, branch-free interior tiling,
/// row-major cache locality, and window-sliced parallel execution.
/// 高效能定點數卷積運算引擎 (ConvolutionEngine)。
/// 整合演算法拆解 (可分離核)、定點整數算術、消除分支邊界分割、Row-major 快取優化與視窗分塊平行化。
/// </summary>
class ConvolutionEngine {
public:
    /// <summary>
    /// Executes separable 2D convolution using horizontal and vertical 1D passes.
    /// 執行可分離二維卷積 (水平 1D + 垂直 1D 分塊無分支運算)。
    /// </summary>
    /// <param name="src">Source bitmap. / 來源點陣影像。</param>
    /// <param name="dst">Destination bitmap (dimensions must match source). / 目標點陣影像 (尺寸必須與來源一致)。</param>
    /// <param name="kernel">Separable fixed-point kernel. / 可分離定點數卷積核。</param>
    /// <param name="borderMode">Border pixel handling mode. / 邊界處理模式。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when dimensions mismatch or kernel parameters are invalid. / 若來源或目標尺寸不符或參數非法擲出例外。</exception>
    static auto ConvolveSeparable(
        const Bitmap& src,
        Bitmap& dst,
        const SeparableKernel& kernel,
        BorderMode borderMode = BorderMode::Replicate,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Executes general 2D matrix convolution with fixed-point multiply-accumulate.
    /// 執行通用二維矩陣卷積 (定點整數乘加與無分支邊界分區)。
    /// </summary>
    /// <param name="src">Source bitmap. / 來源點陣影像。</param>
    /// <param name="dst">Destination bitmap (dimensions must match source). / 目標點陣影像 (尺寸必須與來源一致)。</param>
    /// <param name="kernel">General 2D fixed-point kernel. / 通用二維定點數卷積核。</param>
    /// <param name="borderMode">Border pixel handling mode. / 邊界處理模式。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when dimensions mismatch or kernel parameters are invalid. / 若來源或目標尺寸不符或參數非法擲出例外。</exception>
    static auto Convolve2D(
        const Bitmap& src,
        Bitmap& dst,
        const Kernel2D& kernel,
        BorderMode borderMode = BorderMode::Replicate,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void;

    /// <summary>
    /// Creates a standard 1D fixed-point separable Gaussian kernel.
    /// 建立標準 1D 高斯定點數可分離卷積核。
    /// </summary>
    /// <param name="sigmaX">Horizontal standard deviation (must be > 0). / 水平標準差 (必須 > 0)。</param>
    /// <param name="sigmaY">Vertical standard deviation (<= 0 defaults to sigmaX). / 垂直標準差 (<= 0 則等於 sigmaX)。</param>
    /// <returns>Configured SeparableKernel. / SeparableKernel 結構實例。</returns>
    /// <exception cref="std::invalid_argument">Thrown when sigmaX <= 0. / 若 sigmaX <= 0 擲出例外。</exception>
    COMPAT_NODISCARD static auto CreateGaussianKernel(float sigmaX, float sigmaY = 0.0f) -> SeparableKernel;

    /// <summary>
    /// Creates a standard 1D fixed-point separable box blur kernel.
    /// 建立標準 1D 方框模糊 (Box Blur) 定點數可分離卷積核。
    /// </summary>
    /// <param name="radiusX">Horizontal radius (must be >= 0). / 水平半徑 (必須 >= 0)。</param>
    /// <param name="radiusY">Vertical radius (< 0 defaults to radiusX). / 垂直半徑 (若小於 0 則等於 radiusX)。</param>
    /// <returns>Configured SeparableKernel. / SeparableKernel 結構實例。</returns>
    /// <exception cref="std::invalid_argument">Thrown when radiusX < 0. / 若 radiusX < 0 擲出例外。</exception>
    COMPAT_NODISCARD static auto CreateBoxKernel(std::int32_t radiusX, std::int32_t radiusY = -1) -> SeparableKernel;

    /// <summary>
    /// Creates a separable Sobel X-gradient kernel.
    /// 建立 Sobel X 方向梯度可分離卷積核。
    /// </summary>
    /// <returns>Sobel X SeparableKernel. / Sobel X 卷積核。</returns>
    COMPAT_NODISCARD static auto CreateSobelKernelX() -> SeparableKernel;

    /// <summary>
    /// Creates a separable Sobel Y-gradient kernel.
    /// 建立 Sobel Y 方向梯度可分離卷積核。
    /// </summary>
    /// <returns>Sobel Y SeparableKernel. / Sobel Y 卷積核。</returns>
    COMPAT_NODISCARD static auto CreateSobelKernelY() -> SeparableKernel;

    /// <summary>
    /// Creates a separable Prewitt X-gradient kernel.
    /// 建立 Prewitt X 方向梯度可分離卷積核。
    /// </summary>
    /// <returns>Prewitt X SeparableKernel. / Prewitt X 卷積核。</returns>
    COMPAT_NODISCARD static auto CreatePrewittKernelX() -> SeparableKernel;

    /// <summary>
    /// Creates a separable Prewitt Y-gradient kernel.
    /// 建立 Prewitt Y 方向梯度可分離卷積核。
    /// </summary>
    /// <returns>Prewitt Y SeparableKernel. / Prewitt Y 卷積核。</returns>
    COMPAT_NODISCARD static auto CreatePrewittKernelY() -> SeparableKernel;
};

} // namespace graphics
} // namespace cppui
