// filepath: src/graphics/ImageFilters.cpp
/**
 * @file ImageFilters.cpp
 * @brief Implements high-performance image processing filters (grayscale, thresholding, blurs, edges).
 *        實作高效能影像處理濾鏡套件 (灰階、二值化、模糊平滑、邊緣偵測)。
 */

#include "ui/graphics/ImageFilters.hpp"
#include "compat/Compat.hpp"
#include "ui/graphics/Convolution.hpp"
#include "ui/graphics/PixelOps.hpp"
#include "ui/graphics/SkiaImageBridge.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace graphics {

namespace {

/// <summary>
/// Computes ITU-R BT.601 luminance using fixed-point integer arithmetic.
/// 以定點整數算術計算 ITU-R BT.601 標準灰階亮度。
/// </summary>
COMPAT_ALWAYS_INLINE static auto LuminanceBT601(
    const std::uint8_t r,
    const std::uint8_t g,
    const std::uint8_t b
) noexcept -> std::uint8_t {
    return static_cast<std::uint8_t>((77 * r + 150 * g + 29 * b + 128) >> 8);
}

/// <summary>
/// Computes ITU-R BT.709 luminance using fixed-point integer arithmetic.
/// 以定點整數算術計算 ITU-R BT.709 標準灰階亮度。
/// </summary>
COMPAT_ALWAYS_INLINE static auto LuminanceBT709(
    const std::uint8_t r,
    const std::uint8_t g,
    const std::uint8_t b
) noexcept -> std::uint8_t {
    return static_cast<std::uint8_t>((54 * r + 183 * g + 19 * b + 128) >> 8);
}

/// <summary>
/// Computes arithmetic mean luminance across RGB channels.
/// 計算 RGB 通道之算術平均亮度。
/// </summary>
COMPAT_ALWAYS_INLINE static auto LuminanceAverage(
    const std::uint8_t r,
    const std::uint8_t g,
    const std::uint8_t b
) noexcept -> std::uint8_t {
    return static_cast<std::uint8_t>((static_cast<std::uint32_t>(r) + g + b) / 3);
}

/// <summary>
/// Computes desaturated lightness luminance (midpoint of min and max RGB components).
/// 計算去飽和明度法亮度 ((max(R,G,B) + min(R,G,B)) / 2)。
/// </summary>
COMPAT_ALWAYS_INLINE static auto LuminanceLightness(
    const std::uint8_t r,
    const std::uint8_t g,
    const std::uint8_t b
) noexcept -> std::uint8_t {
    const std::uint8_t maxVal = (std::max)({ r, g, b });
    const std::uint8_t minVal = (std::min)({ r, g, b });
    return static_cast<std::uint8_t>((static_cast<std::uint32_t>(maxVal) + minVal) / 2);
}

/// <summary>
/// Computes pixel luminance using the specified GrayscaleMethod.
/// 依據指定灰階轉換標準方法計算像素亮度。
/// </summary>
COMPAT_ALWAYS_INLINE static auto ComputePixelLuminance(
    const std::uint32_t p,
    const GrayscaleMethod method
) noexcept -> std::uint8_t {
    const std::uint8_t r = static_cast<std::uint8_t>((p >> 16) & 0xFFU);
    const std::uint8_t g = static_cast<std::uint8_t>((p >> 8) & 0xFFU);
    const std::uint8_t b = static_cast<std::uint8_t>(p & 0xFFU);
    switch (method) {
        case GrayscaleMethod::BT709:
            return LuminanceBT709(r, g, b);
        case GrayscaleMethod::Average:
            return LuminanceAverage(r, g, b);
        case GrayscaleMethod::Lightness:
            return LuminanceLightness(r, g, b);
        case GrayscaleMethod::BT601:
        default:
            return LuminanceBT601(r, g, b);
    }
}

/// <summary>
/// Packs alpha and a grayscale luminance byte into a 32-bit ARGB pixel.
/// 將透明度與灰階亮度打包為 32 位元 ARGB 像素。
/// </summary>
COMPAT_ALWAYS_INLINE static auto PackGrayARGB(
    const std::uint8_t a,
    const std::uint8_t y
) noexcept -> std::uint32_t {
    return (static_cast<std::uint32_t>(a) << 24) |
           (static_cast<std::uint32_t>(y) << 16) |
           (static_cast<std::uint32_t>(y) << 8)  |
           static_cast<std::uint32_t>(y);
}

/// <summary>
/// Extracts a contiguous BT.601 luminance buffer from a source bitmap via declarative range transform.
/// 透過宣告式 range transform 從來源點陣圖抽取連續 BT.601 灰階亮度緩衝區。
/// </summary>
auto ExtractLuminanceBuffer(const Bitmap& bmp) -> std::vector<std::uint8_t> {
    const auto srcSpan = bmp.GetPixelSpan();
    std::vector<std::uint8_t> gray(srcSpan.size());
    compat::ranges::transform(srcSpan, gray.begin(), [](const std::uint32_t p) noexcept -> std::uint8_t {
        return LuminanceBT601(
            static_cast<std::uint8_t>((p >> 16) & 0xFFU),
            static_cast<std::uint8_t>((p >> 8) & 0xFFU),
            static_cast<std::uint8_t>(p & 0xFFU)
        );
    });
    return gray;
}

/// <summary>
/// Finds the median of 9 elements using a branchless sorting network (index 4).
/// 使用 9 元素無分支排序網路找出中位數 (索引 4)。
/// </summary>
COMPAT_ALWAYS_INLINE static auto Median9(std::uint8_t* const arr) noexcept -> std::uint8_t {
    auto MinMax = [](std::uint8_t& a, std::uint8_t& b) noexcept -> void {
        if (a > b) {
            std::swap(a, b);
        }
    };

    MinMax(arr[0], arr[1]); MinMax(arr[3], arr[4]); MinMax(arr[6], arr[7]);
    MinMax(arr[1], arr[2]); MinMax(arr[4], arr[5]); MinMax(arr[7], arr[8]);
    MinMax(arr[0], arr[1]); MinMax(arr[3], arr[4]); MinMax(arr[6], arr[7]);
    MinMax(arr[0], arr[3]); MinMax(arr[3], arr[6]); MinMax(arr[0], arr[3]);
    MinMax(arr[1], arr[4]); MinMax(arr[4], arr[7]); MinMax(arr[1], arr[4]);
    MinMax(arr[2], arr[5]); MinMax(arr[5], arr[8]); MinMax(arr[2], arr[5]);
    MinMax(arr[1], arr[3]); MinMax(arr[5], arr[7]); MinMax(arr[2], arr[6]);
    MinMax(arr[4], arr[6]); MinMax(arr[2], arr[4]); MinMax(arr[2], arr[3]);
    MinMax(arr[4], arr[5]);
    return arr[4];
}

} // anonymous namespace

// -----------------------------------------------------------------------------
// 1. Grayscale Conversion / 灰階轉換
// -----------------------------------------------------------------------------

auto ImageFilters::Grayscale(
    Bitmap& bmp,
    const GrayscaleMethod method,
    const ParallelOptions& options
) -> void {
    PixelOps::ForEach(bmp, [method](std::uint32_t& p) noexcept -> void {
        const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
        const std::uint8_t y = ComputePixelLuminance(p, method);
        p = PackGrayARGB(a, y);
    }, options);
}

auto ImageFilters::ToGrayscale(
    const Bitmap& src,
    const GrayscaleMethod method,
    const ParallelOptions& options
) -> std::shared_ptr<Bitmap> {
    auto clone = src.Clone();
    Grayscale(*clone, method, options);
    return clone;
}

// -----------------------------------------------------------------------------
// 2. Thresholding & Binarization / 二值化
// -----------------------------------------------------------------------------

auto ImageFilters::Threshold(
    Bitmap& bmp,
    const std::uint8_t threshold,
    const ThresholdType type,
    const ParallelOptions& options
) -> void {
    PixelOps::ForEach(bmp, [threshold, type](std::uint32_t& p) noexcept -> void {
        const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
        const std::uint8_t y = LuminanceBT601(
            static_cast<std::uint8_t>((p >> 16) & 0xFFU),
            static_cast<std::uint8_t>((p >> 8) & 0xFFU),
            static_cast<std::uint8_t>(p & 0xFFU)
        );

        std::uint8_t outY = 0;
        switch (type) {
            case ThresholdType::Binary:
                outY = (y > threshold) ? std::uint8_t{255} : std::uint8_t{0};
                break;
            case ThresholdType::BinaryInverted:
                outY = (y > threshold) ? std::uint8_t{0} : std::uint8_t{255};
                break;
            case ThresholdType::Truncate:
                outY = (y > threshold) ? threshold : y;
                break;
            case ThresholdType::ToZero:
                outY = (y > threshold) ? y : std::uint8_t{0};
                break;
        }

        p = PackGrayARGB(a, outY);
    }, options);
}

auto ImageFilters::ComputeOtsuThreshold(const Bitmap& bmp) -> std::uint8_t {
    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    const std::uint64_t total = static_cast<std::uint64_t>(width) * height;
    if (total == 0) {
        return 128;
    }

    std::uint32_t hist[256] = { 0 };
    PixelOps::ForEach(bmp, [&hist](const std::uint32_t& p) noexcept -> void {
        const std::uint8_t y = LuminanceBT601(
            static_cast<std::uint8_t>((p >> 16) & 0xFFU),
            static_cast<std::uint8_t>((p >> 8) & 0xFFU),
            static_cast<std::uint8_t>(p & 0xFFU)
        );
        hist[y]++;
    });

    float sum = 0.0f;
    for (std::int32_t i = 0; i < 256; ++i) {
        sum += static_cast<float>(i) * static_cast<float>(hist[i]);
    }

    float sumB = 0.0f;
    std::uint64_t wB = 0;
    float maxVariance = 0.0f;
    std::uint8_t bestThreshold = 0;

    for (std::int32_t t = 0; t < 256; ++t) {
        wB += hist[t];
        if (wB == 0) {
            continue;
        }
        const std::uint64_t wF = total - wB;
        if (wF == 0) {
            break;
        }

        sumB += static_cast<float>(t) * static_cast<float>(hist[t]);
        const float mB = sumB / static_cast<float>(wB);
        const float mF = (sum - sumB) / static_cast<float>(wF);

        const float betweenVar = static_cast<float>(wB) * static_cast<float>(wF) * (mB - mF) * (mB - mF);
        if (betweenVar > maxVariance) {
            maxVariance = betweenVar;
            bestThreshold = static_cast<std::uint8_t>(t);
        }
    }

    return bestThreshold;
}

auto ImageFilters::OtsuThreshold(
    Bitmap& bmp,
    const ThresholdType type,
    const ParallelOptions& options
) -> void {
    const std::uint8_t optT = ComputeOtsuThreshold(bmp);
    Threshold(bmp, optT, type, options);
}

auto ImageFilters::AdaptiveThreshold(
    Bitmap& bmp,
    const std::int32_t blockSize,
    const std::int32_t c,
    const bool useGaussian,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (blockSize < 3 || (blockSize % 2 == 0)) {
        throw std::invalid_argument("ImageFilters::AdaptiveThreshold: blockSize must be odd and >= 3");
    }

    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) == std::uint64_t{0}) {
        return;
    }

    // 1. Extract cached luminance buffer / 抽取純灰階亮度快取
    const std::vector<std::uint8_t> gray = ExtractLuminanceBuffer(bmp);

    if (useGaussian) {
        // Use Gaussian blur for local weighted mean / 使用高斯模糊作為局部加權均值
        Bitmap grayBmp(width, height);
        const auto grayMut = grayBmp.GetPixelSpanMut();
        compat::ranges::transform(gray, grayMut.begin(), [](const std::uint8_t g) noexcept -> std::uint32_t {
            return PackGrayARGB(255, g);
        });
        const float sigma = static_cast<float>(blockSize) / 6.0f;
        GaussianBlur(grayBmp, sigma, sigma, options, false);
        const auto meanSpan = grayBmp.GetPixelSpan();

        PixelOps::ForEach(bmp, [c, &meanSpan, width](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
            const std::size_t idx = static_cast<std::size_t>(y) * width + x;
            const std::uint8_t g = LuminanceBT601(
                static_cast<std::uint8_t>((p >> 16) & 0xFFU),
                static_cast<std::uint8_t>((p >> 8) & 0xFFU),
                static_cast<std::uint8_t>(p & 0xFFU)
            );
            const std::uint8_t meanVal = static_cast<std::uint8_t>(meanSpan[idx] & 0xFFU);
            const std::int32_t thresh = static_cast<std::int32_t>(meanVal) - c;
            const std::uint8_t outY = (static_cast<std::int32_t>(g) >= thresh) ? std::uint8_t{255} : std::uint8_t{0};
            const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
            p = PackGrayARGB(a, outY);
        }, options);
        return;
    }

    // Box-mean local adaptive thresholding via 2D Integral Image for O(1) window sum
    // 方框均值局部適應二值化 (以 2D 積分圖達成 O(1) 視窗計算)
    const std::size_t intW = static_cast<std::size_t>(width) + 1;
    const std::size_t intH = static_cast<std::size_t>(height) + 1;
    std::vector<std::uint32_t> integral(intW * intH, 0);

    for (std::uint32_t y = 0; y < height; ++y) {
        std::uint32_t rowSum = 0;
        for (std::uint32_t x = 0; x < width; ++x) {
            rowSum += gray[static_cast<std::size_t>(y) * width + x];
            integral[(static_cast<std::size_t>(y) + 1) * intW + (x + 1)] =
                integral[static_cast<std::size_t>(y) * intW + (x + 1)] + rowSum;
        }
    }

    const std::int32_t rad = blockSize / 2;

    PixelOps::ForEach(bmp, [rad, c, &integral, &gray, intW, width, height](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
        const std::int32_t ix = static_cast<std::int32_t>(x);
        const std::int32_t iy = static_cast<std::int32_t>(y);

        const std::int32_t x1 = (std::max)(std::int32_t{0}, ix - rad);
        const std::int32_t y1 = (std::max)(std::int32_t{0}, iy - rad);
        const std::int32_t x2 = (std::min)(static_cast<std::int32_t>(width) - 1, ix + rad);
        const std::int32_t y2 = (std::min)(static_cast<std::int32_t>(height) - 1, iy + rad);

        const std::uint32_t count = static_cast<std::uint32_t>((x2 - x1 + 1) * (y2 - y1 + 1));
        const std::size_t idxTL = static_cast<std::size_t>(y1) * intW + static_cast<std::size_t>(x1);
        const std::size_t idxTR = static_cast<std::size_t>(y1) * intW + static_cast<std::size_t>(x2 + 1);
        const std::size_t idxBL = static_cast<std::size_t>(y2 + 1) * intW + static_cast<std::size_t>(x1);
        const std::size_t idxBR = static_cast<std::size_t>(y2 + 1) * intW + static_cast<std::size_t>(x2 + 1);

        const std::uint32_t sum = integral[idxBR] - integral[idxBL] - integral[idxTR] + integral[idxTL];
        const std::int32_t meanVal = static_cast<std::int32_t>(sum / count);

        const std::uint8_t curVal = gray[static_cast<std::size_t>(y) * width + x];
        const std::uint8_t outY = (static_cast<std::int32_t>(curVal) >= (meanVal - c)) ? std::uint8_t{255} : std::uint8_t{0};
        const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
        p = PackGrayARGB(a, outY);
    }, options);
}

// -----------------------------------------------------------------------------
// 3. Blur Filters / 模糊平滑濾鏡
// -----------------------------------------------------------------------------

auto ImageFilters::BoxBlur(
    Bitmap& bmp,
    const std::int32_t radius,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (radius < 0) {
        throw std::invalid_argument("ImageFilters::BoxBlur: radius must be >= 0");
    }
    if (radius == 0) {
        return;
    }

    const auto kernel = ConvolutionEngine::CreateBoxKernel(radius, radius);
    Bitmap dst(bmp.GetWidth(), bmp.GetHeight());
    ConvolutionEngine::ConvolveSeparable(bmp, dst, kernel, BorderMode::Replicate, options);
    compat::ranges::copy(dst.GetPixelSpan(), bmp.GetPixelSpanMut().begin());
}

auto ImageFilters::MeanBlur(
    Bitmap& bmp,
    const std::int32_t kernelSize,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (kernelSize < 1 || (kernelSize % 2 == 0)) {
        throw std::invalid_argument("ImageFilters::MeanBlur: kernelSize must be odd and >= 1");
    }
    if (kernelSize == 1) {
        return;
    }
    BoxBlur(bmp, (kernelSize - 1) / 2, options);
}

auto ImageFilters::GaussianBlur(
    Bitmap& bmp,
    const float sigmaX,
    const float sigmaY,
    const ParallelOptions& options,
    const bool preferSkia
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (sigmaX <= 0.0f) {
        throw std::invalid_argument("ImageFilters::GaussianBlur: sigmaX must be > 0");
    }
    const float resolvedSigmaY = (sigmaY <= 0.0f) ? sigmaX : sigmaY;

    if (preferSkia && SkiaImageBridge::IsSkiaAvailable()) {
        if (SkiaImageBridge::TryGaussianBlur(bmp, sigmaX, resolvedSigmaY)) {
            return;
        }
    }

    const auto kernel = ConvolutionEngine::CreateGaussianKernel(sigmaX, resolvedSigmaY);
    Bitmap dst(bmp.GetWidth(), bmp.GetHeight());
    ConvolutionEngine::ConvolveSeparable(bmp, dst, kernel, BorderMode::Replicate, options);
    compat::ranges::copy(dst.GetPixelSpan(), bmp.GetPixelSpanMut().begin());
}

auto ImageFilters::MedianBlur(
    Bitmap& bmp,
    const std::int32_t kernelSize,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (kernelSize != 3 && kernelSize != 5) {
        throw std::invalid_argument("ImageFilters::MedianBlur: currently supports kernelSize 3 or 5");
    }

    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) == std::uint64_t{0}) {
        return;
    }

    const Bitmap srcCopy(bmp);
    const auto srcSpan = srcCopy.GetPixelSpan();
    const std::uint32_t* const srcPixels = srcSpan.data();
    const std::int32_t rad = kernelSize / 2;

    PixelOps::ForEach(bmp, [rad, kernelSize, srcPixels, width, height](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) -> void {
        const std::int32_t ix = static_cast<std::int32_t>(x);
        const std::int32_t iy = static_cast<std::int32_t>(y);

        if (kernelSize == 3) {
            std::uint8_t rVals[9];
            std::uint8_t gVals[9];
            std::uint8_t bVals[9];
            std::size_t idx = 0;

            for (std::int32_t dy = -1; dy <= 1; ++dy) {
                const std::int32_t sy = compat::clamp(iy + dy, std::int32_t{0}, static_cast<std::int32_t>(height) - 1);
                for (std::int32_t dx = -1; dx <= 1; ++dx) {
                    const std::int32_t sx = compat::clamp(ix + dx, std::int32_t{0}, static_cast<std::int32_t>(width) - 1);
                    const std::uint32_t px = srcPixels[static_cast<std::size_t>(sy) * width + sx];
                    rVals[idx] = static_cast<std::uint8_t>((px >> 16) & 0xFFU);
                    gVals[idx] = static_cast<std::uint8_t>((px >> 8) & 0xFFU);
                    bVals[idx] = static_cast<std::uint8_t>(px & 0xFFU);
                    ++idx;
                }
            }

            const std::uint8_t rMed = Median9(rVals);
            const std::uint8_t gMed = Median9(gVals);
            const std::uint8_t bMed = Median9(bVals);
            const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
            p = (static_cast<std::uint32_t>(a) << 24) |
                (static_cast<std::uint32_t>(rMed) << 16) |
                (static_cast<std::uint32_t>(gMed) << 8) |
                static_cast<std::uint32_t>(bMed);
        } else {
            // General 5x5 nth_element selection / 5x5 一般排序
            std::vector<std::uint8_t> rVals;
            std::vector<std::uint8_t> gVals;
            std::vector<std::uint8_t> bVals;
            rVals.reserve(25);
            gVals.reserve(25);
            bVals.reserve(25);

            for (std::int32_t dy = -rad; dy <= rad; ++dy) {
                const std::int32_t sy = compat::clamp(iy + dy, std::int32_t{0}, static_cast<std::int32_t>(height) - 1);
                for (std::int32_t dx = -rad; dx <= rad; ++dx) {
                    const std::int32_t sx = compat::clamp(ix + dx, std::int32_t{0}, static_cast<std::int32_t>(width) - 1);
                    const std::uint32_t px = srcPixels[static_cast<std::size_t>(sy) * width + sx];
                    rVals.push_back(static_cast<std::uint8_t>((px >> 16) & 0xFFU));
                    gVals.push_back(static_cast<std::uint8_t>((px >> 8) & 0xFFU));
                    bVals.push_back(static_cast<std::uint8_t>(px & 0xFFU));
                }
            }
            std::nth_element(rVals.begin(), rVals.begin() + 12, rVals.end());
            std::nth_element(gVals.begin(), gVals.begin() + 12, gVals.end());
            std::nth_element(bVals.begin(), bVals.begin() + 12, bVals.end());
            const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
            p = (static_cast<std::uint32_t>(a) << 24) |
                (static_cast<std::uint32_t>(rVals[12]) << 16) |
                (static_cast<std::uint32_t>(gVals[12]) << 8) |
                static_cast<std::uint32_t>(bVals[12]);
        }
    }, options);
}

auto ImageFilters::MotionBlur(
    Bitmap& bmp,
    const std::int32_t length,
    const float angleDegrees,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (length < 1) {
        throw std::invalid_argument("ImageFilters::MotionBlur: length must be >= 1");
    }
    if (length == 1) {
        return;
    }

    const std::int32_t kSize = (length % 2 == 0) ? (length + 1) : length;
    const std::int32_t rad = kSize / 2;

    const float radAngle = angleDegrees * 3.14159265358979323846f / 180.0f;
    const float cosA = std::cos(radAngle);
    const float sinA = std::sin(radAngle);

    Kernel2D kernel;
    kernel.width = kSize;
    kernel.height = kSize;
    kernel.anchorX = rad;
    kernel.anchorY = rad;
    kernel.weights.assign(static_cast<std::size_t>(kSize) * kSize, 0);

    std::int32_t count = 0;
    for (std::int32_t step = -rad; step <= rad; ++step) {
        const std::int32_t kx = compat::clamp(rad + static_cast<std::int32_t>(std::round(step * cosA)), std::int32_t{0}, kSize - 1);
        const std::int32_t ky = compat::clamp(rad + static_cast<std::int32_t>(std::round(step * sinA)), std::int32_t{0}, kSize - 1);
        const std::size_t idx = static_cast<std::size_t>(ky) * kSize + kx;
        if (kernel.weights[idx] == 0) {
            kernel.weights[idx] = 1;
            ++count;
        }
    }
    kernel.divisor = count;

    Bitmap dst(bmp.GetWidth(), bmp.GetHeight());
    ConvolutionEngine::Convolve2D(bmp, dst, kernel, BorderMode::Replicate, options);
    compat::ranges::copy(dst.GetPixelSpan(), bmp.GetPixelSpanMut().begin());
}

auto ImageFilters::BilateralFilter(
    Bitmap& bmp,
    const std::int32_t radius,
    const float sigmaColor,
    const float sigmaSpace,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (radius < 1 || sigmaColor <= 0.0f || sigmaSpace <= 0.0f) {
        throw std::invalid_argument("ImageFilters::BilateralFilter: radius must be >= 1 and sigmas > 0");
    }

    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) == std::uint64_t{0}) {
        return;
    }

    const Bitmap srcCopy(bmp);
    const auto srcSpan = srcCopy.GetPixelSpan();
    const std::uint32_t* const srcPixels = srcSpan.data();

    // 1. Precompute spatial weight table / 預先建立空間權重表格
    const std::int32_t kSize = 2 * radius + 1;
    std::vector<float> spaceWeights(static_cast<std::size_t>(kSize) * kSize);
    const float twoSpaceSq = 2.0f * sigmaSpace * sigmaSpace;
    for (std::int32_t dy = -radius; dy <= radius; ++dy) {
        for (std::int32_t dx = -radius; dx <= radius; ++dx) {
            const float distSq = static_cast<float>(dx * dx + dy * dy);
            spaceWeights[static_cast<std::size_t>(dy + radius) * kSize + static_cast<std::size_t>(dx + radius)] =
                std::exp(-distSq / twoSpaceSq);
        }
    }

    // 2. Precompute intensity difference LUT (0-255) / 預先建立強度差異 LUT (0~255)
    float colorLUT[256];
    const float twoColorSq = 2.0f * sigmaColor * sigmaColor;
    for (std::int32_t diff = 0; diff < 256; ++diff) {
        colorLUT[diff] = std::exp(-static_cast<float>(diff * diff) / twoColorSq);
    }

    // 3. Apply edge-preserving bilateral filtering / 執行保邊濾波
    PixelOps::ForEach(bmp, [=, &spaceWeights, &colorLUT](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
        const std::int32_t ix = static_cast<std::int32_t>(x);
        const std::int32_t iy = static_cast<std::int32_t>(y);

        const std::uint32_t centerPixel = srcPixels[static_cast<std::size_t>(y) * width + x];
        const std::int32_t cr = static_cast<std::int32_t>((centerPixel >> 16) & 0xFFU);
        const std::int32_t cg = static_cast<std::int32_t>((centerPixel >> 8) & 0xFFU);
        const std::int32_t cb = static_cast<std::int32_t>(centerPixel & 0xFFU);
        const std::int32_t cLum = (77 * cr + 150 * cg + 29 * cb + 128) >> 8;

        float sumR = 0.0f;
        float sumG = 0.0f;
        float sumB = 0.0f;
        float totalWeight = 0.0f;

        for (std::int32_t dy = -radius; dy <= radius; ++dy) {
            const std::int32_t sy = compat::clamp(iy + dy, std::int32_t{0}, static_cast<std::int32_t>(height) - 1);
            for (std::int32_t dx = -radius; dx <= radius; ++dx) {
                const std::int32_t sx = compat::clamp(ix + dx, std::int32_t{0}, static_cast<std::int32_t>(width) - 1);
                const std::uint32_t np = srcPixels[static_cast<std::size_t>(sy) * width + sx];

                const std::int32_t nr = static_cast<std::int32_t>((np >> 16) & 0xFFU);
                const std::int32_t ng = static_cast<std::int32_t>((np >> 8) & 0xFFU);
                const std::int32_t nb = static_cast<std::int32_t>(np & 0xFFU);
                const std::int32_t nLum = (77 * nr + 150 * ng + 29 * nb + 128) >> 8;

                const std::int32_t lumDiff = std::abs(cLum - nLum);
                const float w = spaceWeights[static_cast<std::size_t>(dy + radius) * kSize + static_cast<std::size_t>(dx + radius)] * colorLUT[lumDiff];

                sumR += static_cast<float>(nr) * w;
                sumG += static_cast<float>(ng) * w;
                sumB += static_cast<float>(nb) * w;
                totalWeight += w;
            }
        }

        if (totalWeight > 0.0f) {
            const std::uint8_t outR = static_cast<std::uint8_t>(compat::clamp(static_cast<std::int32_t>(std::round(sumR / totalWeight)), std::int32_t{0}, std::int32_t{255}));
            const std::uint8_t outG = static_cast<std::uint8_t>(compat::clamp(static_cast<std::int32_t>(std::round(sumG / totalWeight)), std::int32_t{0}, std::int32_t{255}));
            const std::uint8_t outB = static_cast<std::uint8_t>(compat::clamp(static_cast<std::int32_t>(std::round(sumB / totalWeight)), std::int32_t{0}, std::int32_t{255}));
            const std::uint8_t a = static_cast<std::uint8_t>((p >> 24) & 0xFFU);
            p = (static_cast<std::uint32_t>(a) << 24) |
                (static_cast<std::uint32_t>(outR) << 16) |
                (static_cast<std::uint32_t>(outG) << 8) |
                static_cast<std::uint32_t>(outB);
        }
    }, options);
}

// -----------------------------------------------------------------------------
// 4. Edge Detection / 邊緣偵測
// -----------------------------------------------------------------------------

auto ImageFilters::DetectEdges(
    Bitmap& bmp,
    const EdgeOperator op,
    const ParallelOptions& options
) -> void {
    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) == std::uint64_t{0}) {
        return;
    }

    const std::vector<std::uint8_t> gray = ExtractLuminanceBuffer(bmp);

    auto getGray = [&](const std::int32_t x, const std::int32_t y) noexcept -> std::int32_t {
        const std::int32_t cx = compat::clamp(x, std::int32_t{0}, static_cast<std::int32_t>(width) - 1);
        const std::int32_t cy = compat::clamp(y, std::int32_t{0}, static_cast<std::int32_t>(height) - 1);
        return static_cast<std::int32_t>(gray[static_cast<std::size_t>(cy) * width + static_cast<std::size_t>(cx)]);
    };

    if (op == EdgeOperator::Laplacian) {
        PixelOps::ForEach(bmp, [&](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
            const std::int32_t ix = static_cast<std::int32_t>(x);
            const std::int32_t iy = static_cast<std::int32_t>(y);
            const std::int32_t val = getGray(ix, iy - 1) + getGray(ix - 1, iy) +
                                     getGray(ix + 1, iy) + getGray(ix, iy + 1) -
                                     4 * getGray(ix, iy);
            const std::uint8_t mag = static_cast<std::uint8_t>(compat::clamp(std::abs(val), std::int32_t{0}, std::int32_t{255}));
            p = PackGrayARGB(255, mag);
        }, options);
        return;
    }

    PixelOps::ForEach(bmp, [&](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
        const std::int32_t ix = static_cast<std::int32_t>(x);
        const std::int32_t iy = static_cast<std::int32_t>(y);

        const std::int32_t p00 = getGray(ix - 1, iy - 1);
        const std::int32_t p01 = getGray(ix,     iy - 1);
        const std::int32_t p02 = getGray(ix + 1, iy - 1);
        const std::int32_t p10 = getGray(ix - 1, iy);
        const std::int32_t p12 = getGray(ix + 1, iy);
        const std::int32_t p20 = getGray(ix - 1, iy + 1);
        const std::int32_t p21 = getGray(ix,     iy + 1);
        const std::int32_t p22 = getGray(ix + 1, iy + 1);

        std::int32_t gx = 0;
        std::int32_t gy = 0;

        if (op == EdgeOperator::Prewitt) {
            gx = (-p00 + p02) + (-p10 + p12) + (-p20 + p22);
            gy = (-p00 - p01 - p02) + (p20 + p21 + p22);
        } else if (op == EdgeOperator::Scharr) {
            gx = (3 * (-p00 + p02) + 10 * (-p10 + p12) + 3 * (-p20 + p22)) / 2;
            gy = ((-3 * p00 - 10 * p01 - 3 * p02) + (3 * p20 + 10 * p21 + 3 * p22)) / 2;
        } else {
            gx = (-p00 + p02) + 2 * (-p10 + p12) + (-p20 + p22);
            gy = (-p00 - 2 * p01 - p02) + (p20 + 2 * p21 + p22);
        }

        const std::int32_t mag = static_cast<std::int32_t>(std::round(std::sqrt(static_cast<float>(gx * gx + gy * gy))));
        const std::uint8_t outM = static_cast<std::uint8_t>(compat::clamp(mag, std::int32_t{0}, std::int32_t{255}));
        p = PackGrayARGB(255, outM);
    }, options);
}

auto ImageFilters::Canny(
    Bitmap& bmp,
    const std::uint8_t lowThreshold,
    const std::uint8_t highThreshold,
    const float gaussianSigma,
    const ParallelOptions& options
) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (lowThreshold > highThreshold) {
        throw std::invalid_argument("ImageFilters::Canny: lowThreshold cannot be greater than highThreshold");
    }

    const std::uint32_t width = bmp.GetWidth();
    const std::uint32_t height = bmp.GetHeight();
    if (static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) == std::uint64_t{0}) {
        return;
    }

    // 1. Gaussian noise reduction / 高斯濾波降噪
    if (gaussianSigma > 0.0f) {
        GaussianBlur(bmp, gaussianSigma, gaussianSigma, options, false);
    }

    // 2. Convert to grayscale luminance / 轉灰階
    const std::vector<std::uint8_t> gray = ExtractLuminanceBuffer(bmp);

    // 3. Sobel gradient magnitude and quantized direction / Sobel 梯度大小與方向
    std::vector<float> mag(static_cast<std::size_t>(width) * height, 0.0f);
    std::vector<std::uint8_t> sector(static_cast<std::size_t>(width) * height, 0);

    for (std::uint32_t y = 1; y + 1 < height; ++y) {
        for (std::uint32_t x = 1; x + 1 < width; ++x) {
            const std::int32_t p00 = gray[static_cast<std::size_t>(y - 1) * width + (x - 1)];
            const std::int32_t p01 = gray[static_cast<std::size_t>(y - 1) * width + x];
            const std::int32_t p02 = gray[static_cast<std::size_t>(y - 1) * width + (x + 1)];
            const std::int32_t p10 = gray[static_cast<std::size_t>(y) * width + (x - 1)];
            const std::int32_t p12 = gray[static_cast<std::size_t>(y) * width + (x + 1)];
            const std::int32_t p20 = gray[static_cast<std::size_t>(y + 1) * width + (x - 1)];
            const std::int32_t p21 = gray[static_cast<std::size_t>(y + 1) * width + x];
            const std::int32_t p22 = gray[static_cast<std::size_t>(y + 1) * width + (x + 1)];

            const std::int32_t gx = (-p00 + p02) + 2 * (-p10 + p12) + (-p20 + p22);
            const std::int32_t gy = (-p00 - 2 * p01 - p02) + (p20 + 2 * p21 + p22);

            const float g = std::sqrt(static_cast<float>(gx * gx + gy * gy));
            const std::size_t idx = static_cast<std::size_t>(y) * width + x;
            mag[idx] = g;

            // Quantize gradient angle into 4 sectors (0, 45, 90, 135 deg) / 梯度方向量化為 4 個主軸
            float angle = std::atan2(static_cast<float>(gy), static_cast<float>(gx)) * 180.0f / 3.14159265358979323846f;
            if (angle < 0.0f) {
                angle += 180.0f;
            }

            if (angle < 22.5f || angle >= 157.5f) {
                sector[idx] = 0; // Horizontal (0 deg) / 水平
            } else if (angle < 67.5f) {
                sector[idx] = 1; // Diagonal (45 deg) / 對角
            } else if (angle < 112.5f) {
                sector[idx] = 2; // Vertical (90 deg) / 垂直
            } else {
                sector[idx] = 3; // Anti-diagonal (135 deg) / 反對角
            }
        }
    }

    // 4. Non-Maximum Suppression (NMS) / 非極大值抑制
    std::vector<std::uint8_t> nms(static_cast<std::size_t>(width) * height, 0);

    for (std::uint32_t y = 1; y + 1 < height; ++y) {
        for (std::uint32_t x = 1; x + 1 < width; ++x) {
            const std::size_t idx = static_cast<std::size_t>(y) * width + x;
            const float m = mag[idx];
            if (m < static_cast<float>(lowThreshold)) {
                continue;
            }

            float m1 = 0.0f;
            float m2 = 0.0f;
            switch (sector[idx]) {
                case 0: // Horizontal / 水平
                    m1 = mag[idx - 1];
                    m2 = mag[idx + 1];
                    break;
                case 1: // 45 deg
                    m1 = mag[static_cast<std::size_t>(y - 1) * width + (x + 1)];
                    m2 = mag[static_cast<std::size_t>(y + 1) * width + (x - 1)];
                    break;
                case 2: // 90 deg
                    m1 = mag[static_cast<std::size_t>(y - 1) * width + x];
                    m2 = mag[static_cast<std::size_t>(y + 1) * width + x];
                    break;
                case 3: // 135 deg
                    m1 = mag[static_cast<std::size_t>(y - 1) * width + (x - 1)];
                    m2 = mag[static_cast<std::size_t>(y + 1) * width + (x + 1)];
                    break;
            }

            if (m >= m1 && m >= m2) {
                nms[idx] = static_cast<std::uint8_t>(compat::clamp(static_cast<std::int32_t>(std::round(m)), std::int32_t{0}, std::int32_t{255}));
            }
        }
    }

    // 5. Hysteresis Thresholding / 雙門檻遲滯追蹤
    std::vector<std::uint8_t> edges(static_cast<std::size_t>(width) * height, 0);
    std::queue<std::size_t> strongQueue;

    for (std::size_t i = 0; i < nms.size(); ++i) {
        if (nms[i] >= highThreshold) {
            edges[i] = 255;
            strongQueue.push(i);
        }
    }

    const std::int32_t dx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    const std::int32_t dy[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

    while (!strongQueue.empty()) {
        const std::size_t cur = strongQueue.front();
        strongQueue.pop();

        const std::int32_t cx = static_cast<std::int32_t>(cur % width);
        const std::int32_t cy = static_cast<std::int32_t>(cur / width);

        for (std::int32_t d = 0; d < 8; ++d) {
            const std::int32_t nx = cx + dx[d];
            const std::int32_t ny = cy + dy[d];
            if (nx >= 0 && nx < static_cast<std::int32_t>(width) &&
                ny >= 0 && ny < static_cast<std::int32_t>(height)) {
                const std::size_t nIdx = static_cast<std::size_t>(ny) * width + static_cast<std::size_t>(nx);
                if (edges[nIdx] == 0 && nms[nIdx] >= lowThreshold) {
                    edges[nIdx] = 255;
                    strongQueue.push(nIdx);
                }
            }
        }
    }

    // Write back to target Bitmap / 寫回目標 Bitmap
    PixelOps::ForEach(bmp, [&edges, width](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) noexcept -> void {
        const std::uint8_t val = edges[static_cast<std::size_t>(y) * width + x];
        p = PackGrayARGB(255, val);
    }, options);
}

} // namespace graphics
} // namespace cppui
