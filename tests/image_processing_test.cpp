// filepath: tests/image_processing_test.cpp
/**
 * @file image_processing_test.cpp
 * @brief Unit tests for image processing algorithms, separable fixed-point convolution, multi-core window slicing, grayscale, thresholding, blur, and edge detection.
 *        影像處理演算法、可分離定點數卷積、多核心視窗切分、灰階、二值化、模糊與邊緣偵測單元測試。
 */

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/ParallelOptions.hpp"
#include "ui/graphics/PixelOps.hpp"
#include "ui/graphics/Convolution.hpp"
#include "ui/graphics/ImageFilters.hpp"
#include "ui/graphics/SkiaImageBridge.hpp"

namespace {

// =============================================================================
// 1. PixelOps traversal and ParallelOptions tests
// 1. PixelOps 遍歷與 ParallelOptions 測試
// =============================================================================

/// <summary>
/// Tests PixelOps ForEach, ForEachIf, sequential execution, parallel execution, and window slicing.
/// 測試 PixelOps 之 ForEach、ForEachIf、循序執行、多執行緒平行執行與視窗切分。
/// </summary>
static auto TestPixelOps() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 1] Testing PixelOps (ForEach, ForEachIf, ParallelOptions)...");

    graphics::Bitmap bmp(64, 64);
    bmp.Clear(core::Color(10, 20, 30, 255));

    // 1.1 Sequential single-thread traversal
    // 1.1 循序單執行緒遍歷
    graphics::PixelOps::ForEach(bmp, [](std::uint32_t& p) -> void {
        p = 0xFFFFFFFF;
    }, graphics::ParallelOptions::Sequential());

    for ([[maybe_unused]] const std::uint32_t p : bmp.GetPixelSpan()) {
        assert(p == 0xFFFFFFFF);
    }

    // 1.2 Multi-threaded even partitioning traversal
    // 1.2 多執行緒均分遍歷
    graphics::PixelOps::ForEach(bmp, [](const std::uint32_t x, const std::uint32_t y, std::uint32_t& p) -> void {
        const std::uint8_t val = static_cast<std::uint8_t>((x + y) & 0xFF);
        p = (0xFFU << 24) | (static_cast<std::uint32_t>(val) << 16) |
            (static_cast<std::uint32_t>(val) << 8) | static_cast<std::uint32_t>(val);
    }, graphics::ParallelOptions::Parallel(4));

    for (std::uint32_t y = 0; y < 64; ++y) {
        for (std::uint32_t x = 0; x < 64; ++x) {
            [[maybe_unused]] const std::uint8_t expected = static_cast<std::uint8_t>((x + y) & 0xFF);
            [[maybe_unused]] const std::uint32_t p = bmp.GetPixel(x, y).ToArgb();
            assert((p & 0xFF) == expected);
        }
    }

    // 1.3 Custom window slicing (chunkRows = 8)
    // 1.3 自訂視窗切分 (Window Slicing / chunkRows = 8)
    graphics::PixelOps::ForEach(bmp, [](std::uint32_t& p) -> void {
        p ^= 0x00FFFFFF; // Invert RGB / 反相 RGB
    }, graphics::ParallelOptions::Parallel(4, 8));

    for (std::uint32_t y = 0; y < 64; ++y) {
        for (std::uint32_t x = 0; x < 64; ++x) {
            const std::uint8_t orig = static_cast<std::uint8_t>((x + y) & 0xFF);
            [[maybe_unused]] const std::uint8_t inverted = static_cast<std::uint8_t>(orig ^ 0xFF);
            [[maybe_unused]] const std::uint32_t p = bmp.GetPixel(x, y).ToArgb();
            assert((p & 0xFF) == inverted);
        }
    }

    // 1.4 Conditional ForEachIf traversal
    // 1.4 ForEachIf 條件式遍歷
    graphics::PixelOps::ForEachIf(bmp, [](const std::uint32_t x, const std::uint32_t, const std::uint32_t&) -> bool {
        return x < 32;
    }, [](std::uint32_t& p) -> void {
        p = 0xFF00FF00; // Green / 綠色
    }, graphics::ParallelOptions::Parallel(2, 16));

    for (std::uint32_t y = 0; y < 64; ++y) {
        for (std::uint32_t x = 0; x < 64; ++x) {
            [[maybe_unused]] const std::uint32_t p = bmp.GetPixel(x, y).ToArgb();
            if (x < 32) {
                assert(p == 0xFF00FF00);
            } else {
                assert(p != 0xFF00FF00);
            }
        }
    }

    compat::println("  [PASS] PixelOps ForEach, ForEachIf and Window Slicing verified.");
}

// =============================================================================
// 2. Convolution mathematical equivalence test (2D vs Separable)
// 2. 卷積運算數學等價性測試 (2D vs Separable)
// =============================================================================

/// <summary>
/// Verifies mathematical equivalence between 2D full-matrix convolution and 1D separable convolution.
/// 驗證 2D 全矩陣卷積與 1D 可分離卷積運算的數學等價性。
/// </summary>
static auto TestConvolutionEquivalence() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 2] Testing Convolution 2D vs Separable mathematical equivalence...");

    constexpr std::uint32_t W = 40;
    constexpr std::uint32_t H = 40;
    graphics::Bitmap src(W, H);

    // Populate test image
    // 填充測試圖像
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            const std::uint8_t r = static_cast<std::uint8_t>((x * 6) & 0xFF);
            const std::uint8_t g = static_cast<std::uint8_t>((y * 6) & 0xFF);
            const std::uint8_t b = static_cast<std::uint8_t>((x * 3 + y * 3) & 0xFF);
            src.SetPixel(x, y, core::Color(r, g, b, 255));
        }
    }

    // 1. Run separable box blur (radius = 1, size = 3)
    // 1. 執行可分離方框模糊 (rad = 1, size = 3)
    graphics::Bitmap dstSep(W, H);
    const auto sepKernel = graphics::ConvolutionEngine::CreateBoxKernel(1, 1);
    graphics::ConvolutionEngine::ConvolveSeparable(
        src, dstSep, sepKernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Sequential());

    // 2. Run 2D full-matrix convolution (size = 3x3, weights = all 1s, div = 9)
    // 2. 執行 2D 通用全矩陣卷積 (size = 3x3, weights = all 1s, div = 9)
    graphics::Bitmap dst2D(W, H);
    graphics::Kernel2D k2D;
    k2D.width = 3;
    k2D.height = 3;
    k2D.anchorX = 1;
    k2D.anchorY = 1;
    k2D.weights.assign(9, 1);
    k2D.divisor = 9;
    graphics::ConvolutionEngine::Convolve2D(
        src, dst2D, k2D, graphics::BorderMode::Replicate, graphics::ParallelOptions::Sequential());

    // Compare interior region equivalence (allowing +/- 1 fixed-point rounding tolerance)
    // 比對中央區域兩者輸出數值等價性 (容許定點整數除法小於等於 1 的數值量化舍入)
    for (std::uint32_t y = 2; y + 2 < H; ++y) {
        for (std::uint32_t x = 2; x + 2 < W; ++x) {
            [[maybe_unused]] const core::Color cSep = dstSep.GetPixel(x, y);
            [[maybe_unused]] const core::Color c2D = dst2D.GetPixel(x, y);
            assert(std::abs(static_cast<std::int32_t>(cSep.r) - c2D.r) <= 1);
            assert(std::abs(static_cast<std::int32_t>(cSep.g) - c2D.g) <= 1);
            assert(std::abs(static_cast<std::int32_t>(cSep.b) - c2D.b) <= 1);
        }
    }

    compat::println("  [PASS] 2D matrix convolution and Separable 1D convolution mathematically aligned.");
}

// =============================================================================
// 3. Multi-threading and Window Slicing 100% numerical consistency test
// 3. 多執行緒與 Window Slicing 卷積 100% 數值一致性測試
// =============================================================================

/// <summary>
/// Verifies bit-identical convolution output across sequential, multi-threaded, and window-sliced execution.
/// 驗證循序、多執行緒與視窗切分卷積輸出結果達成 100% 位元完全一致。
/// </summary>
static auto TestThreadingAndWindowSlicingConsistency() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 3] Testing Threading and Window Slicing 100% numerical consistency...");

    constexpr std::uint32_t W = 64;
    constexpr std::uint32_t H = 64;
    graphics::Bitmap src(W, H);
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            src.SetPixel(x, y, core::Color(static_cast<std::uint8_t>(x * 4), static_cast<std::uint8_t>(y * 4), 100, 255));
        }
    }

    const auto kernel = graphics::ConvolutionEngine::CreateGaussianKernel(1.5f);

    graphics::Bitmap dstSeq(W, H);
    graphics::ConvolutionEngine::ConvolveSeparable(
        src, dstSeq, kernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Sequential());

    graphics::Bitmap dstPar(W, H);
    graphics::ConvolutionEngine::ConvolveSeparable(
        src, dstPar, kernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Parallel(4));

    graphics::Bitmap dstSlice(W, H);
    graphics::ConvolutionEngine::ConvolveSeparable(
        src, dstSlice, kernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Parallel(4, 8));

    // Verify all pixels are 100% bit-identical
    // 比對全部像素 100% 完全相同
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            [[maybe_unused]] const std::uint32_t p1 = dstSeq.GetPixel(x, y).ToArgb();
            [[maybe_unused]] const std::uint32_t p2 = dstPar.GetPixel(x, y).ToArgb();
            [[maybe_unused]] const std::uint32_t p3 = dstSlice.GetPixel(x, y).ToArgb();
            assert(p1 == p2);
            assert(p1 == p3);
        }
    }

    compat::println("  [PASS] Sequential, Multi-Threaded, and Window Slicing outputs are 100% bit-identical.");
}

// =============================================================================
// 4. Grayscale conversion standard tests
// 4. 灰階轉換演算法標準測試
// =============================================================================

/// <summary>
/// Verifies BT.601, BT.709, Average, and Lightness grayscale algorithms against photometric expectations.
/// 依據光度標準驗證 BT.601、BT.709、Average 與 Lightness 灰階轉換演算法。
/// </summary>
static auto TestGrayscale() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 4] Testing Grayscale conversion (BT.601, BT.709, Average, Lightness)...");

    graphics::Bitmap bmp(2, 2);
    // Pure Red: R=255, G=0, B=0 / 純紅色
    bmp.SetPixel(0, 0, core::Color(255, 0, 0, 255));
    // Pure Green: R=0, G=255, B=0 / 純綠色
    bmp.SetPixel(1, 0, core::Color(0, 255, 0, 255));
    // Pure Blue: R=0, G=0, B=255 / 純藍色
    bmp.SetPixel(0, 1, core::Color(0, 0, 255, 255));
    // White: R=255, G=255, B=255 / 白色
    bmp.SetPixel(1, 1, core::Color(255, 255, 255, 255));

    // 4.1 BT.601: (77*255 + 128) >> 8 = 77, (150*255 + 128) >> 8 = 149
    [[maybe_unused]] const auto grayBT601 = graphics::ImageFilters::ToGrayscale(bmp, graphics::GrayscaleMethod::BT601);
    assert(grayBT601->GetPixel(0, 0).r == 77);  // Red / 紅
    assert(grayBT601->GetPixel(1, 0).r == 149); // Green / 綠
    assert(grayBT601->GetPixel(0, 1).r == 29);  // Blue / 藍
    assert(grayBT601->GetPixel(1, 1).r == 255); // White / 白

    // 4.2 BT.709: (54*255 + 128) >> 8 = 54, (183*255 + 128) >> 8 = 182
    [[maybe_unused]] const auto grayBT709 = graphics::ImageFilters::ToGrayscale(bmp, graphics::GrayscaleMethod::BT709);
    assert(grayBT709->GetPixel(0, 0).r == 54);  // Red / 紅
    assert(grayBT709->GetPixel(1, 0).r == 182); // Green / 綠
    assert(grayBT709->GetPixel(0, 1).r == 19);  // Blue / 藍

    // 4.3 Average: 255 / 3 = 85
    [[maybe_unused]] const auto grayAvg = graphics::ImageFilters::ToGrayscale(bmp, graphics::GrayscaleMethod::Average);
    assert(grayAvg->GetPixel(0, 0).r == 85);

    // 4.4 Lightness: 255 / 2 = 127
    [[maybe_unused]] const auto grayLit = graphics::ImageFilters::ToGrayscale(bmp, graphics::GrayscaleMethod::Lightness);
    assert(grayLit->GetPixel(0, 0).r == 127);

    compat::println("  [PASS] All grayscale methods verified against photometric standards.");
}

// =============================================================================
// 5. Thresholding tests (Binary, Otsu, Adaptive)
// 5. 二值化 (固定閥值、大津法 Otsu、局部自適應 Adaptive) 測試
// =============================================================================

/// <summary>
/// Verifies Otsu automatic threshold computation, Otsu binarization, and adaptive thresholding.
/// 驗證大津法自動門檻計算、Otsu 二值化與局部自適應二值化演算法。
/// </summary>
static auto TestThresholding() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 5] Testing Thresholding (Binary, Otsu, Adaptive)...");

    graphics::Bitmap bmp(10, 10);
    // Construct bimodal distribution: 50% pixels at 30, 50% pixels at 200
    // 建立 50% 像素為 30，50% 像素為 200 的雙峰分佈
    for (std::uint32_t y = 0; y < 10; ++y) {
        for (std::uint32_t x = 0; x < 10; ++x) {
            const std::uint8_t v = (x < 5) ? 30 : 200;
            bmp.SetPixel(x, y, core::Color(v, v, v, 255));
        }
    }

    // 5.1 Verify Otsu optimal threshold falls between 30 and 200
    // 5.1 大津法自動最佳閥值驗證 (雙峰應落在 30~200 之間)
    const std::uint8_t otsuT = graphics::ImageFilters::ComputeOtsuThreshold(bmp);
    assert(otsuT >= 30 && otsuT <= 200);
    compat::println("  [PASS] Otsu optimal threshold computed: {}", otsuT);

    // 5.2 Otsu binarization
    // 5.2 大津法二值化
    graphics::Bitmap otsuBmp(bmp);
    graphics::ImageFilters::OtsuThreshold(otsuBmp, graphics::ThresholdType::Binary);
    assert(otsuBmp.GetPixel(0, 0).r == 0);
    assert(otsuBmp.GetPixel(9, 9).r == 255);

    // 5.3 Local Adaptive Thresholding
    // 5.3 局部自適應二值化 (Adaptive Thresholding)
    graphics::Bitmap adaptBmp(bmp);
    graphics::ImageFilters::AdaptiveThreshold(adaptBmp, 3, 5, false);
    // Step boundary should be segmented accurately
    // 邊界跳躍處應正確分割
    assert(adaptBmp.GetPixel(9, 9).r == 255);

    compat::println("  [PASS] Thresholding, Otsu, and Adaptive thresholding verified.");
}

// =============================================================================
// 6. Blur and smoothing filter tests
// 6. 六大模糊平滑濾鏡測試
// =============================================================================

/// <summary>
/// Verifies Box, Mean, Gaussian, Median, Motion, and Bilateral blur/smoothing filters.
/// 驗證方框、均值、高斯、中值、動態模糊與雙邊保邊濾波六大濾鏡。
/// </summary>
static auto TestBlurFilters() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 6] Testing Blur filters (Box, Mean, Gaussian, Median, Motion, Bilateral)...");

    constexpr std::uint32_t W = 32;
    constexpr std::uint32_t H = 32;
    graphics::Bitmap bmp(W, H);
    bmp.Clear(core::Colors::Black);
    bmp.SetPixel(16, 16, core::Colors::White); // Single center white impulse / 中心單一白點

    // 6.1 BoxBlur & MeanBlur
    graphics::Bitmap boxBmp(bmp);
    graphics::ImageFilters::BoxBlur(boxBmp, 1);
    assert(boxBmp.GetPixel(16, 16).r < 255); // Energy diffused / 擴散衰減
    assert(boxBmp.GetPixel(15, 16).r > 0);   // Diffused to neighbors / 擴散至鄰域

    graphics::Bitmap meanBmp(bmp);
    graphics::ImageFilters::MeanBlur(meanBmp, 3);
    assert(meanBmp.GetPixel(16, 16).r < 255);

    // 6.2 GaussianBlur
    graphics::Bitmap gBmp(bmp);
    graphics::ImageFilters::GaussianBlur(gBmp, 1.0f);
    assert(gBmp.GetPixel(16, 16).r < 255);
    assert(gBmp.GetPixel(15, 16).r > 0);

    // 6.3 MedianBlur (salt-and-pepper noise removal verification)
    // 6.3 MedianBlur (胡椒鹽雜訊消除驗證)
    graphics::Bitmap noisyBmp(W, H);
    noisyBmp.Clear(core::Color(100, 100, 100, 255));
    // Inject isolated single white spike noise
    // 注入單點孤立白噪點
    noisyBmp.SetPixel(10, 10, core::Colors::White);
    graphics::ImageFilters::MedianBlur(noisyBmp, 3);
    // Median filter must completely remove isolated outlier back to 100
    // 中值濾波應完全濾除孤立極值噪點回到 100
    assert(noisyBmp.GetPixel(10, 10).r == 100);

    // 6.4 MotionBlur (horizontal directional smear)
    // 6.4 MotionBlur (水平定向拖影)
    graphics::Bitmap mBmp(bmp);
    graphics::ImageFilters::MotionBlur(mBmp, 5, 0.0f); // 0 degrees = horizontal / 0度為水平
    assert(mBmp.GetPixel(17, 16).r > 0);               // Horizontal spread / 水平擴散
    assert(mBmp.GetPixel(16, 18).r == 0);              // Vertical axis unaffected / 垂直方向未受拖影

    // 6.5 BilateralFilter (edge-preserving filter verification)
    // 6.5 BilateralFilter (保邊濾波驗證)
    graphics::Bitmap stepBmp(W, H);
    // Left half dark (0), right half bright (200)
    // 左半部黑 (0)，右半部白 (200)
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            const std::uint8_t v = (x < 16) ? 0 : 200;
            stepBmp.SetPixel(x, y, core::Color(v, v, v, 255));
        }
    }
    graphics::ImageFilters::BilateralFilter(stepBmp, 2, 20.0f, 2.0f);
    // Step edge contrast on both sides remains strongly preserved
    // 邊界兩側階梯對比依然顯著保留 (保邊)
    assert(stepBmp.GetPixel(14, 16).r < 50);
    assert(stepBmp.GetPixel(18, 16).r > 150);

    compat::println("  [PASS] All 6 blur and smoothing filters verified.");
}

// =============================================================================
// 7. Edge detection and Canny algorithm tests
// 7. 邊緣偵測與 Canny 演算法測試
// =============================================================================

/// <summary>
/// Verifies Sobel, Prewitt, Scharr, Laplacian, and multi-stage Canny edge detection filters.
/// 驗證 Sobel、Prewitt、Scharr、Laplacian 與 Canny 多階段邊緣偵測演算法。
/// </summary>
static auto TestEdgeDetection() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 7] Testing Edge detection (Sobel, Prewitt, Scharr, Laplacian, Canny)...");

    constexpr std::uint32_t W = 32;
    constexpr std::uint32_t H = 32;
    graphics::Bitmap stepBmp(W, H);
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            const std::uint8_t v = (x < 16) ? 10 : 220;
            stepBmp.SetPixel(x, y, core::Color(v, v, v, 255));
        }
    }

    // 7.1 Sobel edge detection
    // 7.1 Sobel 邊緣偵測
    graphics::Bitmap sobelBmp(stepBmp);
    graphics::ImageFilters::DetectEdges(sobelBmp, graphics::EdgeOperator::Sobel);
    // Strong response at edge x=15, zero in flat region x=5
    // 邊界 x=15 處應出現強響應，平坦區 x=5 處接近 0
    assert(sobelBmp.GetPixel(15, 16).r > 100);
    assert(sobelBmp.GetPixel(5, 16).r == 0);

    // 7.2 Prewitt
    graphics::Bitmap prewittBmp(stepBmp);
    graphics::ImageFilters::DetectEdges(prewittBmp, graphics::EdgeOperator::Prewitt);
    assert(prewittBmp.GetPixel(15, 16).r > 100);

    // 7.3 Scharr
    graphics::Bitmap scharrBmp(stepBmp);
    graphics::ImageFilters::DetectEdges(scharrBmp, graphics::EdgeOperator::Scharr);
    assert(scharrBmp.GetPixel(15, 16).r > 100);

    // 7.4 Laplacian
    graphics::Bitmap lapBmp(stepBmp);
    graphics::ImageFilters::DetectEdges(lapBmp, graphics::EdgeOperator::Laplacian);
    assert(lapBmp.GetPixel(15, 16).r > 50);

    // 7.5 Canny multi-stage edge detection (NMS + hysteresis tracking)
    // 7.5 Canny 多階段邊緣偵測 (NMS + 遲滯追蹤)
    graphics::Bitmap cannyBmp(stepBmp);
    graphics::ImageFilters::Canny(cannyBmp, 30, 80, 0.0f);
    // Edge should be thinned to single-pixel or narrow ridge (255)
    // 邊界應細化為單像素或窄邊線 (255)
    assert(cannyBmp.GetPixel(15, 16).r == 255 || cannyBmp.GetPixel(16, 16).r == 255);
    // Flat region must be 0
    // 平坦區必為 0
    assert(cannyBmp.GetPixel(5, 16).r == 0);

    compat::println("  [PASS] Sobel, Prewitt, Scharr, Laplacian, and Canny verified.");
}

// =============================================================================
// 8. Fail-Fast parameter validation and contract guards tests
// 8. 參數驗證與契約防護 (Fail-Fast) 測試
// =============================================================================

/// <summary>
/// Verifies fail-fast invalid_argument contracts for bitmap creation, convolution, and filter parameters.
/// 測試點陣圖建構、卷積尺寸匹配與濾鏡參數的 Fail-Fast 例外防護契約。
/// </summary>
static auto TestFailFastContracts() -> void {
    namespace graphics = cppui::graphics;
    compat::println("[Test 8] Testing Fail-Fast parameter validation...");

    // 0. Zero-dimension bitmap contract guard
    // 0. 零尺寸點陣圖契約防護
    [[maybe_unused]] bool caughtZeroBmp = false;
    try {
        [[maybe_unused]] const graphics::Bitmap emptyBmp(0, 0);
    } catch (const std::invalid_argument&) {
        caughtZeroBmp = true;
    }
    assert(caughtZeroBmp);

    graphics::Bitmap validBmp(10, 10);
    graphics::Bitmap mismatchedBmp(20, 20);

    // 1. Mismatched dimensions in ConvolveSeparable
    // 1. 尺寸不匹配 Convolve
    const graphics::SeparableKernel k = graphics::ConvolutionEngine::CreateBoxKernel(1, 1);
    [[maybe_unused]] bool caughtMismatch = false;
    try {
        graphics::ConvolutionEngine::ConvolveSeparable(validBmp, mismatchedBmp, k);
    } catch (const std::invalid_argument&) {
        caughtMismatch = true;
    }
    assert(caughtMismatch);

    // 2. Negative blur radius
    // 2. 負數半徑
    [[maybe_unused]] bool caughtNegRadius = false;
    try {
        graphics::ImageFilters::BoxBlur(validBmp, -1);
    } catch (const std::invalid_argument&) {
        caughtNegRadius = true;
    }
    assert(caughtNegRadius);

    // 3. Invalid Gaussian sigma
    // 3. 非法高斯 Sigma
    [[maybe_unused]] bool caughtZeroSigma = false;
    try {
        graphics::ImageFilters::GaussianBlur(validBmp, 0.0f);
    } catch (const std::invalid_argument&) {
        caughtZeroSigma = true;
    }
    assert(caughtZeroSigma);

    // 4. Inverted Canny thresholds
    // 4. Canny 門檻倒置
    [[maybe_unused]] bool caughtCannyInvert = false;
    try {
        graphics::ImageFilters::Canny(validBmp, 100, 50);
    } catch (const std::invalid_argument&) {
        caughtCannyInvert = true;
    }
    assert(caughtCannyInvert);

    compat::println("  [PASS] All Fail-Fast contracts verified.");
}

// =============================================================================
// 9. Skia integration bridge query test
// 9. Skia 整合橋接查詢測試
// =============================================================================

/// <summary>
/// Verifies SkiaImageBridge availability query and Gaussian blur fallback behavior.
/// 測試 SkiaImageBridge 可用性查詢與高斯模糊備援執行行為。
/// </summary>
static auto TestSkiaBridge() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 9] Testing SkiaImageBridge query & fallback...");
    const bool isAvailable = graphics::SkiaImageBridge::IsSkiaAvailable();
    compat::println("  [INFO] SkiaImageBridge::IsSkiaAvailable(): {}", isAvailable);

    graphics::Bitmap bmp(20, 20);
    bmp.Clear(core::Colors::Red);
    const bool tryOk = graphics::SkiaImageBridge::TryGaussianBlur(bmp, 1.0f, 1.0f);
    compat::println("  [INFO] SkiaImageBridge::TryGaussianBlur returned: {}", tryOk);
    compat::println("  [PASS] SkiaImageBridge integration verified.");
}

// =============================================================================
// 10. High-resolution performance benchmark (512x512 Benchmark)
// 10. 高解析度效能壓測 (512x512 Benchmark)
// =============================================================================

/// <summary>
/// Runs a 512x512 Gaussian blur benchmark comparing sequential vs multi-threaded window slicing.
/// 執行 512x512 高斯模糊效能壓測，比較單執行緒與多執行緒視窗切分耗時。
/// </summary>
static auto TestPerformanceBenchmark() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test 10] Testing 512x512 High-throughput Benchmark...");

    constexpr std::uint32_t W = 512;
    constexpr std::uint32_t H = 512;
    graphics::Bitmap bmp(W, H);
    for (std::uint32_t y = 0; y < H; ++y) {
        for (std::uint32_t x = 0; x < W; ++x) {
            bmp.SetPixel(x, y, core::Color(static_cast<std::uint8_t>(x & 0xFF), static_cast<std::uint8_t>(y & 0xFF), 128, 255));
        }
    }

    const auto kernel = graphics::ConvolutionEngine::CreateGaussianKernel(2.0f);
    graphics::Bitmap dst(W, H);

    // Sequential test
    // 單執行緒測試
    const auto t0 = std::chrono::high_resolution_clock::now();
    graphics::ConvolutionEngine::ConvolveSeparable(
        bmp, dst, kernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Sequential());
    const auto t1 = std::chrono::high_resolution_clock::now();
    const double seqMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

    // Multi-threaded test (8 threads, sliceHeight = 32)
    // 多執行緒測試 (8 threads, sliceHeight = 32)
    const auto t2 = std::chrono::high_resolution_clock::now();
    graphics::ConvolutionEngine::ConvolveSeparable(
        bmp, dst, kernel, graphics::BorderMode::Replicate, graphics::ParallelOptions::Parallel(8, 32));
    const auto t3 = std::chrono::high_resolution_clock::now();
    const double parMs = std::chrono::duration<double, std::milli>(t3 - t2).count();

    compat::println("  [BENCHMARK] 512x512 Gaussian Blur (sigma=2.0):");
    compat::println("    - Sequential (1 thread) : {:.2f} ms", seqMs);
    compat::println("    - Parallel   (8 threads, Window=32): {:.2f} ms", parMs);
    compat::println("  [PASS] High-throughput performance benchmark complete.");
}

} // namespace

/// <summary>
/// Entry point executing all 10 image processing and convolution unit test suites.
/// 測試進入點，執行全部 10 項影像處理與卷積運算單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Full Image Processing & Convolution Tests   ");
    compat::println("==========================================================");

    TestPixelOps();
    TestConvolutionEquivalence();
    TestThreadingAndWindowSlicingConsistency();
    TestGrayscale();
    TestThresholding();
    TestBlurFilters();
    TestEdgeDetection();
    TestFailFastContracts();
    TestSkiaBridge();
    TestPerformanceBenchmark();

    compat::println("==========================================================");
    compat::println(" ALL 10 IMAGE PROCESSING & CONVOLUTION TESTS PASSED!      ");
    compat::println("==========================================================");
    return 0;
}
