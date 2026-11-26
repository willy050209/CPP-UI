// filepath: src/graphics/Convolution.cpp
/**
 * @file Convolution.cpp
 * @brief Implements high-performance separable and 2D convolution with fixed-point arithmetic and window slicing.
 *        實作高效能可分離與二維定點數卷積運算引擎，支援無分支邊界分區與視窗分塊平行排程。
 */

#include "ui/graphics/Convolution.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace cppui {
namespace graphics {

namespace {

/// <summary>
/// Clamps a coordinate to [0, limit - 1].
/// 將座標鉗位至 [0, limit - 1] 範圍內。
/// </summary>
COMPAT_ALWAYS_INLINE static auto ClampCoord(const std::int32_t val, const std::int32_t limit) noexcept -> std::int32_t {
    return compat::clamp(val, std::int32_t{0}, limit - std::int32_t{1});
}

/// <summary>
/// Mirrors an out-of-bounds coordinate across image borders.
/// 將越界座標依影像邊界進行鏡射映射。
/// </summary>
COMPAT_ALWAYS_INLINE static auto ReflectCoord(std::int32_t val, const std::int32_t limit) noexcept -> std::int32_t {
    if (limit <= 1) {
        return 0;
    }
    while (val < 0 || val >= limit) {
        if (val < 0) {
            val = -val;
        } else if (val >= limit) {
            val = 2 * limit - 2 - val;
        }
    }
    return val;
}

/// <summary>
/// Resolves a possibly out-of-bounds coordinate according to the active BorderMode.
/// 依指定邊界模式解析可能越界的像素座標；Constant 模式越界時傳回 -1。
/// </summary>
COMPAT_ALWAYS_INLINE static auto ResolveCoord(
    const std::int32_t val,
    const std::int32_t limit,
    const BorderMode mode
) noexcept -> std::int32_t {
    if (val >= 0 && val < limit) {
        return val;
    }
    switch (mode) {
        case BorderMode::Replicate:
            return ClampCoord(val, limit);
        case BorderMode::Reflect:
            return ReflectCoord(val, limit);
        case BorderMode::Constant:
        default:
            return -1;
    }
}

/// <summary>
/// Clamps and packs four 8-bit ARGB channels into a 32-bit unsigned pixel.
/// 將四個 ARGB 通道鉗位至 [0, 255] 並打包為 32 位元無號像素。
/// </summary>
COMPAT_ALWAYS_INLINE static auto PackARGB(
    const std::int32_t a,
    const std::int32_t r,
    const std::int32_t g,
    const std::int32_t b
) noexcept -> std::uint32_t {
    const std::uint8_t ca = static_cast<std::uint8_t>(compat::clamp(a, std::int32_t{0}, std::int32_t{255}));
    const std::uint8_t cr = static_cast<std::uint8_t>(compat::clamp(r, std::int32_t{0}, std::int32_t{255}));
    const std::uint8_t cg = static_cast<std::uint8_t>(compat::clamp(g, std::int32_t{0}, std::int32_t{255}));
    const std::uint8_t cb = static_cast<std::uint8_t>(compat::clamp(b, std::int32_t{0}, std::int32_t{255}));
    return (static_cast<std::uint32_t>(ca) << 24) |
           (static_cast<std::uint32_t>(cr) << 16) |
           (static_cast<std::uint32_t>(cg) << 8)  |
           static_cast<std::uint32_t>(cb);
}

/// <summary>
/// Accumulates weighted ARGB channels for a single pixel sample.
/// 累計單一取樣像素的加權 ARGB 通道總和。
/// </summary>
COMPAT_ALWAYS_INLINE static auto AccumulateWeightedPixel(
    const std::uint32_t px,
    const std::int32_t w,
    std::int32_t& sumA,
    std::int32_t& sumR,
    std::int32_t& sumG,
    std::int32_t& sumB
) noexcept -> void {
    sumA += w * static_cast<std::int32_t>((px >> 24) & 0xFFU);
    sumR += w * static_cast<std::int32_t>((px >> 16) & 0xFFU);
    sumG += w * static_cast<std::int32_t>((px >> 8) & 0xFFU);
    sumB += w * static_cast<std::int32_t>(px & 0xFFU);
}

/// <summary>
/// Validates source and destination bitmaps for convolution operations.
/// 驗證卷積運算之來源與目標點陣圖維度與安全上限。
/// </summary>
auto ValidateConvolutionBitmaps(
    const Bitmap& src,
    const Bitmap& dst,
    const char* const callerName
) -> void {
    const std::uint32_t width = src.GetWidth();
    const std::uint32_t height = src.GetHeight();

    if (width == 0 || height == 0) {
        throw std::invalid_argument(std::string(callerName) + ": source bitmap has zero dimensions");
    }
    if (width > Bitmap::MAX_DIMENSION || height > Bitmap::MAX_DIMENSION ||
        (static_cast<std::uint64_t>(width) * height > Bitmap::MAX_PIXELS)) {
        throw std::invalid_argument(std::string(callerName) + ": bitmap dimensions exceed safety limit");
    }
    if (dst.GetWidth() != width || dst.GetHeight() != height) {
        throw std::invalid_argument(std::string(callerName) + ": destination bitmap dimensions must match source");
    }
}

/// <summary>
/// Dispatches row-sliced tasks sequentially or across a pool of worker threads.
/// 依 ParallelOptions 循序或多執行緒切片派送列運算任務。
/// </summary>
template <typename TaskFn>
static auto DispatchRowSlices(
    const std::uint32_t height,
    const ParallelOptions& options,
    TaskFn&& task
) -> void {
    if (height == 0) {
        return;
    }
    if (options.mode == ExecutionMode::SingleThread || options.threadCount <= 1 || height <= 1) {
        task(std::uint32_t{0}, height);
        return;
    }

    struct RowChunk {
        std::uint32_t y0;
        std::uint32_t y1;
    };
    std::vector<RowChunk> chunks;

    const std::uint32_t chunkRows = options.sliceHeight;
    if (chunkRows == 0) {
        const std::uint32_t rowsPerThread = (height + options.threadCount - 1) / options.threadCount;
        for (std::uint32_t y = 0; y < height; y += rowsPerThread) {
            chunks.push_back({ y, (std::min)(y + rowsPerThread, height) });
        }
    } else {
        for (std::uint32_t y = 0; y < height; y += chunkRows) {
            chunks.push_back({ y, (std::min)(y + chunkRows, height) });
        }
    }

    std::atomic<std::size_t> chunkIndex{ 0 };
    const std::size_t totalChunks = chunks.size();
    const std::uint32_t workerCount = (std::min)(options.threadCount, static_cast<std::uint32_t>(totalChunks));

    auto worker = [&]() -> void {
        while (true) {
            const std::size_t idx = chunkIndex.fetch_add(1, std::memory_order_relaxed);
            if (idx >= totalChunks) {
                break;
            }
            task(chunks[idx].y0, chunks[idx].y1);
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(workerCount - 1);
    for (std::uint32_t i = 1; i < workerCount; ++i) {
        threads.emplace_back(worker);
    }

    worker();

    compat::ranges::for_each(threads, [](std::thread& th) -> void {
        if (th.joinable()) {
            th.join();
        }
    });
}

} // anonymous namespace

auto ConvolutionEngine::ConvolveSeparable(
    const Bitmap& src,
    Bitmap& dst,
    const SeparableKernel& kernel,
    const BorderMode borderMode,
    const ParallelOptions& options
) -> void {
    // Fail-fast validation / 快速失敗參數驗證
    ValidateConvolutionBitmaps(src, dst, "ConvolutionEngine::ConvolveSeparable");
    if (kernel.hWeights.empty() || kernel.vWeights.empty()) {
        throw std::invalid_argument("ConvolutionEngine::ConvolveSeparable: kernel weights cannot be empty");
    }
    if (kernel.hDivisor <= 0 || kernel.vDivisor <= 0) {
        throw std::invalid_argument("ConvolutionEngine::ConvolveSeparable: divisors must be positive");
    }

    const std::uint32_t width = src.GetWidth();
    const std::uint32_t height = src.GetHeight();
    const auto srcSpan = src.GetPixelSpan();
    const std::uint32_t* const srcPixels = srcSpan.data();
    const auto dstSpan = dst.GetPixelSpanMut();
    std::uint32_t* const dstPixels = dstSpan.data();

    std::vector<std::uint32_t> temp(static_cast<std::size_t>(width) * height);
    std::uint32_t* const tempPixels = temp.data();

    const std::int32_t radX = kernel.radiusX;
    const std::int32_t kSizeX = static_cast<std::int32_t>(kernel.hWeights.size());
    const std::int32_t* const hW = kernel.hWeights.data();
    const std::int32_t hDiv = kernel.hDivisor;

    // Pass 1: Horizontal 1D convolution (src -> temp) with branch-free interior loop
    // 階段 1：水平 1D 卷積 (src -> temp)，逐列切割無分支加速
    DispatchRowSlices(height, options, [=](const std::uint32_t y0, const std::uint32_t y1) -> void {
        for (std::uint32_t y = y0; y < y1; ++y) {
            const std::size_t rowOffset = static_cast<std::size_t>(y) * width;
            const std::uint32_t* const srcRow = srcPixels + rowOffset;
            std::uint32_t* const tempRow = tempPixels + rowOffset;

            std::int32_t x = 0;
            const std::int32_t leftEnd = (std::min)(radX, static_cast<std::int32_t>(width));

            // Left border zone with border mode handling / 左側邊界區
            for (; x < leftEnd; ++x) {
                std::int32_t sumA = 0;
                std::int32_t sumR = 0;
                std::int32_t sumG = 0;
                std::int32_t sumB = 0;
                for (std::int32_t k = 0; k < kSizeX; ++k) {
                    const std::int32_t sx = ResolveCoord(x - radX + k, static_cast<std::int32_t>(width), borderMode);
                    if (sx >= 0) {
                        AccumulateWeightedPixel(srcRow[sx], hW[k], sumA, sumR, sumG, sumB);
                    }
                }
                tempRow[x] = PackARGB(sumA / hDiv, sumR / hDiv, sumG / hDiv, sumB / hDiv);
            }

            // Interior branch-free zone / 中央無分支區
            const std::int32_t centerEnd = static_cast<std::int32_t>(width) - radX;
            for (; x < centerEnd; ++x) {
                std::int32_t sumA = 0;
                std::int32_t sumR = 0;
                std::int32_t sumG = 0;
                std::int32_t sumB = 0;
                const std::uint32_t* const p = srcRow + (x - radX);
                for (std::int32_t k = 0; k < kSizeX; ++k) {
                    AccumulateWeightedPixel(p[k], hW[k], sumA, sumR, sumG, sumB);
                }
                tempRow[x] = PackARGB(sumA / hDiv, sumR / hDiv, sumG / hDiv, sumB / hDiv);
            }

            // Right border zone / 右側邊界區
            for (; x < static_cast<std::int32_t>(width); ++x) {
                std::int32_t sumA = 0;
                std::int32_t sumR = 0;
                std::int32_t sumG = 0;
                std::int32_t sumB = 0;
                for (std::int32_t k = 0; k < kSizeX; ++k) {
                    const std::int32_t sx = ResolveCoord(x - radX + k, static_cast<std::int32_t>(width), borderMode);
                    if (sx >= 0) {
                        AccumulateWeightedPixel(srcRow[sx], hW[k], sumA, sumR, sumG, sumB);
                    }
                }
                tempRow[x] = PackARGB(sumA / hDiv, sumR / hDiv, sumG / hDiv, sumB / hDiv);
            }
        }
    });

    const std::int32_t radY = kernel.radiusY;
    const std::int32_t kSizeY = static_cast<std::int32_t>(kernel.vWeights.size());
    const std::int32_t* const vW = kernel.vWeights.data();
    const std::int32_t vDiv = kernel.vDivisor;

    // Pass 2: Vertical 1D convolution (temp -> dst) preserving row-major cache locality
    // 階段 2：垂直 1D 卷積 (temp -> dst)，維持 Row-major 連續存取優化
    DispatchRowSlices(height, options, [=](const std::uint32_t y0, const std::uint32_t y1) -> void {
        for (std::uint32_t y = y0; y < y1; ++y) {
            std::uint32_t* const dstRow = dstPixels + static_cast<std::size_t>(y) * width;
            const std::int32_t iy = static_cast<std::int32_t>(y);

            if (iy >= radY && iy < static_cast<std::int32_t>(height) - radY) {
                // Vertical interior branch-free zone / 垂直中央無分支區
                for (std::uint32_t x = 0; x < width; ++x) {
                    std::int32_t sumA = 0;
                    std::int32_t sumR = 0;
                    std::int32_t sumG = 0;
                    std::int32_t sumB = 0;
                    for (std::int32_t k = 0; k < kSizeY; ++k) {
                        const std::int32_t sy = iy - radY + k;
                        AccumulateWeightedPixel(tempPixels[static_cast<std::size_t>(sy) * width + x], vW[k], sumA, sumR, sumG, sumB);
                    }
                    dstRow[x] = PackARGB(sumA / vDiv, sumR / vDiv, sumG / vDiv, sumB / vDiv);
                }
            } else {
                // Top and bottom border zones / 頂部與底部邊界區
                for (std::uint32_t x = 0; x < width; ++x) {
                    std::int32_t sumA = 0;
                    std::int32_t sumR = 0;
                    std::int32_t sumG = 0;
                    std::int32_t sumB = 0;
                    for (std::int32_t k = 0; k < kSizeY; ++k) {
                        const std::int32_t sy = ResolveCoord(iy - radY + k, static_cast<std::int32_t>(height), borderMode);
                        if (sy >= 0) {
                            AccumulateWeightedPixel(tempPixels[static_cast<std::size_t>(sy) * width + x], vW[k], sumA, sumR, sumG, sumB);
                        }
                    }
                    dstRow[x] = PackARGB(sumA / vDiv, sumR / vDiv, sumG / vDiv, sumB / vDiv);
                }
            }
        }
    });
}

auto ConvolutionEngine::Convolve2D(
    const Bitmap& src,
    Bitmap& dst,
    const Kernel2D& kernel,
    const BorderMode borderMode,
    const ParallelOptions& options
) -> void {
    // Fail-fast validation / 快速失敗參數驗證
    ValidateConvolutionBitmaps(src, dst, "ConvolutionEngine::Convolve2D");
    if (kernel.width <= 0 || kernel.height <= 0 || kernel.weights.empty()) {
        throw std::invalid_argument("ConvolutionEngine::Convolve2D: invalid kernel geometry or empty weights");
    }
    const std::uint64_t requiredKernelWeights = static_cast<std::uint64_t>(kernel.width) * kernel.height;
    if (kernel.weights.size() < static_cast<std::size_t>(requiredKernelWeights)) {
        throw std::invalid_argument("ConvolutionEngine::Convolve2D: kernel weights count does not match kernel dimensions");
    }
    if (kernel.divisor == 0) {
        throw std::invalid_argument("ConvolutionEngine::Convolve2D: kernel divisor cannot be zero");
    }

    const std::uint32_t width = src.GetWidth();
    const std::uint32_t height = src.GetHeight();
    const auto srcSpan = src.GetPixelSpan();
    const std::uint32_t* const srcPixels = srcSpan.data();
    const auto dstSpan = dst.GetPixelSpanMut();
    std::uint32_t* const dstPixels = dstSpan.data();

    const std::int32_t kw = kernel.width;
    const std::int32_t kh = kernel.height;
    const std::int32_t ax = kernel.anchorX;
    const std::int32_t ay = kernel.anchorY;
    const std::int32_t div = kernel.divisor;
    const std::int32_t offset = kernel.offset;
    const std::int32_t* const kW = kernel.weights.data();

    DispatchRowSlices(height, options, [=](const std::uint32_t y0, const std::uint32_t y1) -> void {
        for (std::uint32_t y = y0; y < y1; ++y) {
            std::uint32_t* const dstRow = dstPixels + static_cast<std::size_t>(y) * width;
            const std::int32_t iy = static_cast<std::int32_t>(y);
            const bool isInsideY = (iy >= ay && iy < static_cast<std::int32_t>(height) - (kh - 1 - ay));

            for (std::uint32_t x = 0; x < width; ++x) {
                const std::int32_t ix = static_cast<std::int32_t>(x);
                const bool isInsideX = (ix >= ax && ix < static_cast<std::int32_t>(width) - (kw - 1 - ax));

                std::int32_t sumA = 0;
                std::int32_t sumR = 0;
                std::int32_t sumG = 0;
                std::int32_t sumB = 0;

                if (isInsideY && isInsideX) {
                    // Interior branch-free kernel loop / 完全中央無分支核心
                    std::size_t wIdx = 0;
                    for (std::int32_t ky = 0; ky < kh; ++ky) {
                        const std::uint32_t* const rowPtr = srcPixels + static_cast<std::size_t>(iy - ay + ky) * width + (ix - ax);
                        for (std::int32_t kx = 0; kx < kw; ++kx) {
                            AccumulateWeightedPixel(rowPtr[kx], kW[wIdx++], sumA, sumR, sumG, sumB);
                        }
                    }
                } else {
                    // Border-guarded loop / 邊緣保護區
                    std::size_t wIdx = 0;
                    for (std::int32_t ky = 0; ky < kh; ++ky) {
                        const std::int32_t sy = ResolveCoord(iy - ay + ky, static_cast<std::int32_t>(height), borderMode);
                        for (std::int32_t kx = 0; kx < kw; ++kx) {
                            const std::int32_t sx = ResolveCoord(ix - ax + kx, static_cast<std::int32_t>(width), borderMode);
                            const std::int32_t w = kW[wIdx++];
                            if (sy >= 0 && sx >= 0) {
                                AccumulateWeightedPixel(srcPixels[static_cast<std::size_t>(sy) * width + sx], w, sumA, sumR, sumG, sumB);
                            }
                        }
                    }
                }

                dstRow[x] = PackARGB((sumA / div) + offset, (sumR / div) + offset, (sumG / div) + offset, (sumB / div) + offset);
            }
        }
    });
}

auto ConvolutionEngine::CreateGaussianKernel(const float sigmaX, const float sigmaY) -> SeparableKernel {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (sigmaX <= 0.0f) {
        throw std::invalid_argument("ConvolutionEngine::CreateGaussianKernel: sigmaX must be > 0");
    }
    const float resolvedSigmaY = (sigmaY <= 0.0f) ? sigmaX : sigmaY;

    auto Build1DKernel = [](const float sigma, std::int32_t& outRadius, std::int32_t& outDivisor) -> std::vector<std::int32_t> {
        outRadius = (std::max)(std::int32_t{1}, static_cast<std::int32_t>(std::ceil(sigma * 3.0f)));
        const std::int32_t kSize = 2 * outRadius + 1;
        std::vector<float> fWeights(static_cast<std::size_t>(kSize));
        const float twoSigmaSq = 2.0f * sigma * sigma;
        float sumF = 0.0f;

        for (std::int32_t i = 0; i < kSize; ++i) {
            const float dist = static_cast<float>(i - outRadius);
            const float w = std::exp(-(dist * dist) / twoSigmaSq);
            fWeights[static_cast<std::size_t>(i)] = w;
            sumF += w;
        }

        // Fixed-point scaling with 4096 precision / 定點數縮放：放大至 4096 精度
        const float scale = 4096.0f / sumF;
        std::vector<std::int32_t> iWeights(static_cast<std::size_t>(kSize));
        std::int32_t sumI = 0;

        for (std::int32_t i = 0; i < kSize; ++i) {
            const std::int32_t val = (std::max)(std::int32_t{1}, static_cast<std::int32_t>(std::round(fWeights[static_cast<std::size_t>(i)] * scale)));
            iWeights[static_cast<std::size_t>(i)] = val;
            sumI += val;
        }

        outDivisor = sumI;
        return iWeights;
    };

    SeparableKernel k;
    k.hWeights = Build1DKernel(sigmaX, k.radiusX, k.hDivisor);
    k.vWeights = Build1DKernel(resolvedSigmaY, k.radiusY, k.vDivisor);
    return k;
}

auto ConvolutionEngine::CreateBoxKernel(const std::int32_t radiusX, const std::int32_t radiusY) -> SeparableKernel {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (radiusX < 0) {
        throw std::invalid_argument("ConvolutionEngine::CreateBoxKernel: radiusX must be >= 0");
    }
    const std::int32_t resolvedRadiusY = (radiusY < 0) ? radiusX : radiusY;

    SeparableKernel k;
    k.radiusX = radiusX;
    k.radiusY = resolvedRadiusY;
    k.hWeights.assign(static_cast<std::size_t>(2 * radiusX + 1), 1);
    k.vWeights.assign(static_cast<std::size_t>(2 * resolvedRadiusY + 1), 1);
    k.hDivisor = 2 * radiusX + 1;
    k.vDivisor = 2 * resolvedRadiusY + 1;
    return k;
}

auto ConvolutionEngine::CreateSobelKernelX() -> SeparableKernel {
    SeparableKernel k;
    k.radiusX = 1;
    k.radiusY = 1;
    k.hWeights = { -1, 0, 1 };
    k.vWeights = { 1, 2, 1 };
    k.hDivisor = 1;
    k.vDivisor = 1;
    return k;
}

auto ConvolutionEngine::CreateSobelKernelY() -> SeparableKernel {
    SeparableKernel k;
    k.radiusX = 1;
    k.radiusY = 1;
    k.hWeights = { 1, 2, 1 };
    k.vWeights = { -1, 0, 1 };
    k.hDivisor = 1;
    k.vDivisor = 1;
    return k;
}

auto ConvolutionEngine::CreatePrewittKernelX() -> SeparableKernel {
    SeparableKernel k;
    k.radiusX = 1;
    k.radiusY = 1;
    k.hWeights = { -1, 0, 1 };
    k.vWeights = { 1, 1, 1 };
    k.hDivisor = 1;
    k.vDivisor = 1;
    return k;
}

auto ConvolutionEngine::CreatePrewittKernelY() -> SeparableKernel {
    SeparableKernel k;
    k.radiusX = 1;
    k.radiusY = 1;
    k.hWeights = { 1, 1, 1 };
    k.vWeights = { -1, 0, 1 };
    k.hDivisor = 1;
    k.vDivisor = 1;
    return k;
}

} // namespace graphics
} // namespace cppui
