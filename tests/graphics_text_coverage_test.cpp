// filepath: tests/graphics_text_coverage_test.cpp
/**
 * @file graphics_text_coverage_test.cpp
 * @brief Comprehensive, fast, deterministic coverage test suite targeting CPPUI's
 *        Graphics, Rendering, Image Processing, and Text Pipeline subsystems.
 *        涵蓋 CPPUI 圖形、渲染、影像處理與文字管線子系統之高覆蓋率、快速且具決定性之單元測試套件。
 */

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Brushes.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Convolution.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/GraphicsResourcePool.hpp"
#include "ui/graphics/GraphicsTypes.hpp"
#include "ui/graphics/ImageFilters.hpp"
#include "ui/graphics/ParallelOptions.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Pens.hpp"
#include "ui/graphics/PixelOps.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"
#include "ui/text/BiDiAnalyzer.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/FontManager.hpp"
#include "ui/text/LineBreaker.hpp"
#include "ui/text/TextLayout.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/text/TextShaper.hpp"

#include "../src/rendering/backend/SkiaRenderContext.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#include "../src/text/FallbackFontMetrics.hpp"
#include "../src/text/TextLayoutImpl.hpp"
#ifdef _WIN32
#include "../src/text/DirectWriteTextEngine.hpp"
#endif

namespace {

/// <summary>
/// RAII helper that tracks and deletes temporary files created during tests.
/// 追蹤並於離開作用域時自動刪除測試期間建立之暫存檔案的 RAII 守衛。
/// </summary>
class TempFileGuard final {
public:
    /// <summary>
    /// Registers a temporary file path for automatic cleanup on destruction.
    /// 註冊暫存檔案路徑以便於解構時自動清理。
    /// </summary>
    /// <param name="path">Full filesystem path to clean up. / 待清理之檔案路徑。</param>
    /// <returns>The registered path string (UTF-8). / 已註冊之路徑字串。</returns>
    auto Track(const compat::filesystem::path& path) -> std::string {
        m_paths.push_back(path);
        return path.string();
    }

    /// <summary>
    /// Removes all tracked temporary files, ignoring missing-file errors.
    /// 刪除所有已追蹤的暫存檔案並忽略不存在之錯誤。
    /// </summary>
    ~TempFileGuard() noexcept {
        for (const compat::filesystem::path& p : m_paths) {
            std::error_code ec;
            compat::filesystem::remove(p, ec);
        }
    }

private:
    std::vector<compat::filesystem::path> m_paths;
};

/// <summary>
/// Minimal mock IRenderTarget returning nullptr pixel buffer to cover defensive culling branches.
/// 回傳空像素緩衝區指標之模擬 IRenderTarget，用於覆蓋渲染器防禦性剔除分支。
/// </summary>
class NullBufferRenderTarget final : public cppui::rendering::IRenderTarget {
public:
    /// <summary>
    /// Constructs a mock render target with specified dimensions and DPI scale.
    /// 建立具有指定尺寸與 DPI 縮放比例的模擬渲染目標。
    /// </summary>
    /// <param name="width">Target width in pixels. / 寬度像素。</param>
    /// <param name="height">Target height in pixels. / 高度像素。</param>
    /// <param name="dpiScale">DPI scale factor (may be non-positive to test fallback). / DPI 縮放係數。</param>
    NullBufferRenderTarget(const std::uint32_t width, const std::uint32_t height, const float dpiScale) noexcept
        : m_width(width)
        , m_height(height) {
        m_dpiScale = dpiScale;
    }

    /// <summary>Returns the mock target width. / 取得模擬畫布寬度。</summary>
    /// <returns>Width in pixels. / 寬度像素。</returns>
    COMPAT_NODISCARD auto GetWidth() const noexcept -> std::uint32_t override {
        return m_width;
    }

    /// <summary>Returns the mock target height. / 取得模擬畫布高度。</summary>
    /// <returns>Height in pixels. / 高度像素。</returns>
    COMPAT_NODISCARD auto GetHeight() const noexcept -> std::uint32_t override {
        return m_height;
    }

    /// <summary>No-op clear. / 空操作清除。</summary>
    /// <param name="color">Unused clear color. / 未使用之色彩。</param>
    auto Clear([[maybe_unused]] const cppui::core::Color color) -> void override {}

    /// <summary>No-op FillRect. / 空操作填色。</summary>
    /// <param name="rect">Unused rectangle. / 未使用之矩形。</param>
    /// <param name="color">Unused color. / 未使用之色彩。</param>
    auto FillRect([[maybe_unused]] const cppui::core::Rect& rect, [[maybe_unused]] const cppui::core::Color color) -> void override {}

    /// <summary>Always returns nullptr to exercise null-buffer guards. / 永遠傳回 nullptr。</summary>
    /// <returns>Always nullptr. / 永遠傳回 nullptr。</returns>
    auto GetPixelBuffer() noexcept -> std::uint32_t* override {
        return nullptr;
    }

private:
    std::uint32_t m_width{ 0 };
    std::uint32_t m_height{ 0 };
};

/// <summary>
/// Helper that verifies a callable throws the expected exception type.
/// 輔助函式，驗證可呼叫物件是否擲出預期例外型別。
/// </summary>
/// <typeparam name="TException">Expected exception type. / 預期例外型別。</typeparam>
/// <typeparam name="TFn">Callable type. / 可呼叫物件型別。</typeparam>
/// <param name="fn">Callable to execute. / 待執行之函式。</param>
template <typename TException, typename TFn>
static auto ExpectThrows(TFn&& fn) -> void {
    bool caught = false;
    try {
        fn();
    } catch (const TException&) {
        caught = true;
    }
    (void)caught;
    assert(caught);
}

/// <summary>
/// Builds a small deterministic test bitmap containing gradients, diagonal edges, and noise.
/// 建立小型且具決定性之測試點陣圖，內含漸層、水平/垂直/對角邊緣與細節。
/// </summary>
/// <param name="width">Bitmap width. / 寬度。</param>
/// <param name="height">Bitmap height. / 高度。</param>
/// <returns>Populated Bitmap instance. / 填充完成之 Bitmap。</returns>
static auto MakePatternBitmap(const std::uint32_t width, const std::uint32_t height) -> cppui::graphics::Bitmap {
    cppui::graphics::Bitmap bmp(width, height);
    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            const std::uint8_t r = static_cast<std::uint8_t>((x * 255U) / (width > 1 ? width - 1 : 1));
            const std::uint8_t g = static_cast<std::uint8_t>((y * 255U) / (height > 1 ? height - 1 : 1));
            const std::uint8_t b = static_cast<std::uint8_t>(((x + y) % 2 == 0) ? 200U : 40U);
            bmp.SetPixel(x, y, cppui::core::Color(r, g, b, 255));
        }
    }
    return bmp;
}

/// <summary>
/// Builds a bitmap containing horizontal, vertical, 45-degree, and 135-degree high-contrast edges for Canny testing.
/// 建立包含水平、垂直、45 度與 135 度高對比邊緣之點陣圖供 Canny 測試使用。
/// </summary>
/// <returns>Shared bitmap of size 24x24. / 24x24 測試點陣圖。</returns>
static auto MakeEdgePatternBitmap() -> cppui::graphics::Bitmap {
    const std::int32_t size = 24;
    cppui::graphics::Bitmap bmp(static_cast<std::uint32_t>(size), static_cast<std::uint32_t>(size));
    bmp.Clear(cppui::core::Color(0, 0, 0, 255));
    const std::int32_t cx = size / 2;
    const std::int32_t cy = size / 2;
    for (std::int32_t y = 0; y < size; ++y) {
        for (std::int32_t x = 0; x < size; ++x) {
            const std::int32_t dist = std::abs(x - cx) + std::abs(y - cy);
            const bool inSquare = (x >= 3 && x <= 7 && y >= 3 && y <= 7);
            if (dist <= 6 || inSquare) {
                bmp.SetPixel(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), cppui::core::Color(255, 255, 255, 255));
            } else if (dist == 7) {
                // Mid-intensity ring to trigger weak edge hysteresis tracking
                bmp.SetPixel(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), cppui::core::Color(110, 110, 110, 255));
            }
        }
    }
    return bmp;
}

// =============================================================================
// 1. Pens, Pen, Brushes, and Brush coverage tests
// =============================================================================

/// <summary>
/// Exercises every Pens and Brushes stock factory method and all Pen/Brush edge branches.
/// 測試所有 Pens 與 Brushes 靜態工廠方法以及 Pen/Brush 之邊界分支。
/// </summary>
static auto TestPensAndBrushes() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    compat::println("[Coverage] TestPensAndBrushes...");

    // All 28 stock Pens
    const std::array<const gfx::Pen*, 28> allPens = {{
        &gfx::Pens::Transparent(), &gfx::Pens::Black(), &gfx::Pens::White(),
        &gfx::Pens::Red(), &gfx::Pens::Green(), &gfx::Pens::Blue(),
        &gfx::Pens::Yellow(), &gfx::Pens::Cyan(), &gfx::Pens::Magenta(),
        &gfx::Pens::Gray(), &gfx::Pens::LightGray(), &gfx::Pens::DarkGray(),
        &gfx::Pens::Orange(), &gfx::Pens::Purple(), &gfx::Pens::Brown(),
        &gfx::Pens::SteelBlue(), &gfx::Pens::Navy(), &gfx::Pens::Gold(),
        &gfx::Pens::Lime(), &gfx::Pens::Pink(), &gfx::Pens::DarkRed(),
        &gfx::Pens::DarkBlue(), &gfx::Pens::DarkGreen(), &gfx::Pens::Olive(),
        &gfx::Pens::Teal(), &gfx::Pens::Maroon(), &gfx::Pens::Coral(),
        &gfx::Pens::Silver()
    }};
    for (const gfx::Pen* const pen : allPens) {
        (void)pen;
        assert(pen != nullptr);
        assert(pen->GetWidth() == 1.0f);
    }
    assert(gfx::Pens::Yellow().GetColor() == gfx::Colors::Yellow);
    assert(gfx::Pens::Silver().GetColor() == gfx::Colors::Silver);
    assert(gfx::Pens::Coral().GetColor() == gfx::Colors::Coral);

    // All 28 stock Brushes
    const std::array<const gfx::SolidBrush*, 28> allBrushes = {{
        &gfx::Brushes::Transparent(), &gfx::Brushes::Black(), &gfx::Brushes::White(),
        &gfx::Brushes::Red(), &gfx::Brushes::Green(), &gfx::Brushes::Blue(),
        &gfx::Brushes::Yellow(), &gfx::Brushes::Cyan(), &gfx::Brushes::Magenta(),
        &gfx::Brushes::Gray(), &gfx::Brushes::LightGray(), &gfx::Brushes::DarkGray(),
        &gfx::Brushes::Orange(), &gfx::Brushes::Purple(), &gfx::Brushes::Brown(),
        &gfx::Brushes::SteelBlue(), &gfx::Brushes::Navy(), &gfx::Brushes::Gold(),
        &gfx::Brushes::Lime(), &gfx::Brushes::Pink(), &gfx::Brushes::DarkRed(),
        &gfx::Brushes::DarkBlue(), &gfx::Brushes::DarkGreen(), &gfx::Brushes::Olive(),
        &gfx::Brushes::Teal(), &gfx::Brushes::Maroon(), &gfx::Brushes::Coral(),
        &gfx::Brushes::Silver()
    }};
    for (const gfx::SolidBrush* const brush : allBrushes) {
        (void)brush;
        assert(brush != nullptr);
        assert(brush->GetType() == gfx::BrushType::SolidColor);
    }
    assert(gfx::Brushes::Cyan().GetColor() == gfx::Colors::Cyan);
    assert(gfx::Brushes::Maroon().GetColor() == gfx::Colors::Maroon);

    // SolidBrush mutations and equality
    gfx::SolidBrush sb(gfx::Colors::Red);
    sb.SetColor(gfx::Colors::Blue);
    assert(sb.GetColor() == gfx::Colors::Blue);
    assert(sb.Clone() == sb);
    assert(sb != gfx::Brushes::Red());

    // LinearGradientBrush valid + degenerate zero-length + released handle branches
    gfx::LinearGradientBrush grad(core::Point(0.0f, 0.0f), core::Point(10.0f, 0.0f), gfx::Colors::Red, gfx::Colors::Blue);
    grad.SetStartPoint(core::Point(2.0f, 2.0f));
    grad.SetEndPoint(core::Point(12.0f, 2.0f));
    grad.SetStartColor(gfx::Colors::Green);
    grad.SetEndColor(gfx::Colors::Yellow);
    assert(grad.GetStartPoint().x == 2.0f);
    assert(grad.GetEndPoint().x == 12.0f);
    assert(grad.GetStartColor() == gfx::Colors::Green);
    assert(grad.GetEndColor() == gfx::Colors::Yellow);
    assert(grad.GetColorAt(core::Point(7.0f, 2.0f)).a == 255);

    gfx::LinearGradientBrush zeroGrad(core::Point(5.0f, 5.0f), core::Point(5.0f, 5.0f), gfx::Colors::Red, gfx::Colors::Blue);
    assert(zeroGrad.GetColorAt(core::Point(5.0f, 5.0f)) == gfx::Colors::Red);
    zeroGrad.Release();

    gfx::LinearGradientBrush gradClone = grad.Clone();
    const gfx::Brush gradFacade(grad);
    assert(gradFacade.GetRepresentativeColor() == gfx::Colors::Green);

    // TextureBrush valid + null exception + released clone exception
    ExpectThrows<std::invalid_argument>([]() -> void {
        const gfx::TextureBrush badTex(nullptr);
        (void)badTex;
    });
    auto texBmp = std::make_shared<gfx::Bitmap>(4, 4);
    gfx::TextureBrush tex(texBmp);
    gfx::TextureBrush texClone = tex.Clone();
    assert(texClone.GetImage() != nullptr);
    const gfx::Brush texFacade(tex);
    assert(texFacade.GetRepresentativeColor() == core::Color(0, 0, 0, 255));

    // Pen constructors from Brush/LinearGradientBrush/TextureBrush/SolidBrush & exceptions
    ExpectThrows<std::invalid_argument>([&]() -> void {
        const gfx::Pen badPen(gradFacade, -1.0f);
        (void)badPen;
    });
    const gfx::Pen gradPen(grad, 2.0f);
    const gfx::Pen texPen(tex, 3.0f);
    gfx::Pen solidPen(sb, 1.5f);
    assert(gradPen.GetWidth() == 2.0f);
    assert(texPen.GetWidth() == 3.0f);
    assert(solidPen.GetColor() == gfx::Colors::Blue);

    solidPen.SetColor(gfx::Colors::Red);
    solidPen.SetWidth(4.0f);
    solidPen.SetDashStyle(gfx::DashStyle::DashDot);
    solidPen.SetLineCap(gfx::LineCap::Round);
    solidPen.SetLineJoin(gfx::LineJoin::Bevel);
    assert(solidPen.GetDashStyle() == gfx::DashStyle::DashDot);
    assert(solidPen.GetLineCap() == gfx::LineCap::Round);
    assert(solidPen.GetLineJoin() == gfx::LineJoin::Bevel);
    assert(solidPen.Clone() == solidPen);
    assert(solidPen != gradPen);
    ExpectThrows<std::invalid_argument>([&]() -> void {
        solidPen.SetWidth(-0.5f);
    });

    // Release gradient and texture and exercise stale-handle branches
    grad.Release();
    gradClone.Release();
    grad.SetStartPoint(core::Point(0.0f, 0.0f));
    grad.SetEndPoint(core::Point(1.0f, 1.0f));
    grad.SetStartColor(gfx::Colors::White);
    grad.SetEndColor(gfx::Colors::Black);
    assert(grad.GetStartPoint().x == 0.0f);
    assert(grad.GetEndPoint().x == 0.0f);
    assert(grad.GetColorAt(core::Point(0.0f, 0.0f)) == core::Color(0, 0, 0, 255));
    gfx::LinearGradientBrush clonedStale = grad.Clone();
    clonedStale.Release();

    tex.Release();
    texClone.Release();
    assert(tex.GetImage() == nullptr);
    ExpectThrows<std::invalid_argument>([&]() -> void {
        const gfx::TextureBrush badClone = tex.Clone();
        (void)badClone;
    });
}

// =============================================================================
// 2. GraphicsResourcePool and GraphicsPath coverage tests
// =============================================================================

/// <summary>
/// Exercises GraphicsResourcePool free-list reuse, stale handles, degenerate geometry, ClearAll,
/// concurrent access, and uncovered GraphicsPath facade methods.
/// 測試 GraphicsResourcePool 空閒槽位復用、過期控制碼、退化幾何、ClearAll、多執行緒與 GraphicsPath 包裝方法。
/// </summary>
static auto TestGraphicsResourcePoolAndPaths() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    compat::println("[Coverage] TestGraphicsResourcePoolAndPaths...");

    gfx::GraphicsResourcePool& pool = gfx::GraphicsResourcePool::Get();
    const std::size_t baseActive = pool.GetActiveResourceCount();

    // Gradient create / get / update / release / stale / free-list reuse
    gfx::LinearGradientDesc gdesc;
    gdesc.startPoint = core::Point(0.0f, 0.0f);
    gdesc.endPoint = core::Point(10.0f, 0.0f);
    gdesc.startColor = gfx::Colors::Red;
    gdesc.endColor = gfx::Colors::Blue;
    const std::uint64_t g1 = pool.CreateGradient(gdesc);
    assert(pool.TryGetGradient(g1).has_value());
    [[maybe_unused]] const bool gradUpdated = pool.UpdateGradient(g1, gdesc);
    assert(gradUpdated);
    pool.ReleaseGradient(g1);
    assert(!pool.TryGetGradient(g1).has_value());
    assert(!pool.UpdateGradient(g1, gdesc));
    pool.ReleaseGradient(g1); // Double release
    assert(!pool.TryGetGradient(0).has_value());
    assert(!pool.UpdateGradient(0, gdesc));
    pool.ReleaseGradient(0);
    // Out-of-range index handle
    const std::uint64_t badIdxHandle = gfx::ResourceHandle::Pack(999999U, 1U).raw;
    assert(!pool.TryGetGradient(badIdxHandle).has_value());
    assert(!pool.UpdateGradient(badIdxHandle, gdesc));
    pool.ReleaseGradient(badIdxHandle);
    // Reuse from free list
    const std::uint64_t g2 = pool.CreateGradient(gdesc);
    assert(pool.TryGetGradient(g2).has_value());
    pool.ReleaseGradient(g2);

    // Texture null exception, stale, out-of-range, free-list reuse
    ExpectThrows<std::invalid_argument>([&]() -> void {
        const std::uint64_t bad = pool.CreateTexture(nullptr);
        (void)bad;
    });
    auto bmp = std::make_shared<gfx::Bitmap>(4, 4);
    const std::uint64_t t1 = pool.CreateTexture(bmp);
    assert(pool.TryGetTexture(t1) != nullptr);
    pool.ReleaseTexture(t1);
    assert(pool.TryGetTexture(t1) == nullptr);
    pool.ReleaseTexture(t1);
    assert(pool.TryGetTexture(0) == nullptr);
    pool.ReleaseTexture(0);
    assert(pool.TryGetTexture(badIdxHandle) == nullptr);
    pool.ReleaseTexture(badIdxHandle);
    const std::uint64_t t2 = pool.CreateTexture(bmp);
    assert(pool.TryGetTexture(t2) != nullptr);
    pool.ReleaseTexture(t2);

    // Path stale / invalid handle guards across all Path* methods
    std::vector<core::Point> flatOut;
    const std::array<core::Point, 3> tri = {{
        core::Point(0.0f, 0.0f),
        core::Point(20.0f, 0.0f),
        core::Point(10.0f, 20.0f)
    }};
    const std::array<core::Point, 2> seg = {{
        core::Point(0.0f, 0.0f),
        core::Point(10.0f, 10.0f)
    }};
    const std::array<core::Point, 1> single = {{ core::Point(1.0f, 1.0f) }};

    for (const std::uint64_t invalid : { std::uint64_t{0}, badIdxHandle }) {
        pool.PathAddLine(invalid, core::Point(0.0f, 0.0f), core::Point(1.0f, 1.0f));
        pool.PathAddLines(invalid, compat::span<const core::Point>(seg.data(), seg.size()));
        pool.PathAddRectangle(invalid, core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
        pool.PathAddRoundedRectangle(invalid, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 2.0f);
        pool.PathAddEllipse(invalid, core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
        pool.PathAddArc(invalid, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 0.0f, 90.0f);
        pool.PathAddBezier(invalid, single[0], single[0], single[0], single[0]);
        pool.PathAddCurve(invalid, compat::span<const core::Point>(tri.data(), tri.size()));
        pool.PathAddPolygon(invalid, compat::span<const core::Point>(tri.data(), tri.size()));
        pool.PathAddPath(invalid, invalid, true);
        pool.PathCloseFigure(invalid);
        pool.PathCloseAllFigures(invalid);
        pool.PathStartFigure(invalid);
        pool.PathReset(invalid);
        assert(pool.PathGetFillMode(invalid) == gfx::FillMode::Alternate);
        pool.PathSetFillMode(invalid, gfx::FillMode::Winding);
        assert(pool.PathGetBounds(invalid).IsEmpty());
        assert(pool.PathGetPointCount(invalid) == 0);
        assert(pool.PathGetPoints(invalid).empty());
        assert(pool.PathGetTypes(invalid).empty());
        pool.PathFlattenInto(invalid, 0.25f, flatOut);
        assert(!pool.PathIsVisible(invalid, core::Point(0.0f, 0.0f)));
        assert(!pool.PathIsOutlineVisible(invalid, core::Point(0.0f, 0.0f), 2.0f));
        pool.PathTransform(invalid, 1.0f, 0.0f, 0.0f, 1.0f, 5.0f, 5.0f);
        pool.ReleasePath(invalid);
        const std::uint64_t clonedInvalid = pool.ClonePath(invalid);
        pool.ReleasePath(clonedInvalid);
    }

    // Exercise valid path operations + degenerate geometries + self AddPath + CloseAllFigures
    gfx::GraphicsPath emptyPath(gfx::FillMode::Winding);
    assert(emptyPath.GetFillMode() == gfx::FillMode::Winding);
    assert(emptyPath.GetBounds().IsEmpty());
    assert(!emptyPath.IsVisible(0.0f, 0.0f));
    assert(!emptyPath.IsOutlineVisible(core::Point(0.0f, 0.0f), gfx::Pens::Black()));
    emptyPath.FlattenInto(0.25f, flatOut);
    emptyPath.AddPath(emptyPath, true); // self empty
    emptyPath.AddLines(compat::span<const core::Point>(single.data(), single.size()));
    emptyPath.AddCurve(compat::span<const core::Point>(single.data(), single.size()));
    emptyPath.AddCurve(compat::span<const core::Point>(seg.data(), seg.size()));
    emptyPath.AddPolygon(compat::span<const core::Point>(seg.data(), seg.size()));
    emptyPath.AddRoundedRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 0.0f);
    // Degenerate zero-length segment for DistSqToSegment + flat Bezier
    emptyPath.Reset();
    emptyPath.AddLine(core::Point(5.0f, 5.0f), core::Point(5.0f, 5.0f));
    assert(emptyPath.IsOutlineVisible(core::Point(5.0f, 5.0f), gfx::Pen(gfx::Colors::Black, 4.0f)));
    assert(!emptyPath.IsOutlineVisible(core::Point(50.0f, 50.0f), gfx::Pen(gfx::Colors::Black, 2.0f)));
    emptyPath.AddBezier(core::Point(0.0f, 0.0f), core::Point(3.0f, 0.0f), core::Point(6.0f, 0.0f), core::Point(9.0f, 0.0f));
    emptyPath.FlattenInto(10.0f, flatOut);

    // Polygon path constructor & multi-figure CloseAllFigures / AddPath / GetPathPoints / GetPathTypes
    gfx::GraphicsPath polyPath(compat::span<const core::Point>(tri.data(), tri.size()), gfx::FillMode::Alternate);
    gfx::GraphicsPath emptyPolyPath(compat::span<const core::Point>(), gfx::FillMode::Alternate);
    assert(emptyPolyPath.GetPointCount() == 0);
    polyPath.AddPath(emptyPolyPath, false); // distinct empty src
    polyPath.StartFigure();
    polyPath.AddEllipse(10.0f, 10.0f, 20.0f, 10.0f);
    polyPath.AddPath(polyPath, true);  // self non-empty with connect
    polyPath.AddPath(polyPath, false); // self non-empty without connect
    emptyPolyPath.AddLine(core::Point(0.0f, 0.0f), core::Point(5.0f, 0.0f));
    emptyPolyPath.AddPath(polyPath, true); // distinct non-empty with connect
    polyPath.CloseAllFigures();
    assert(!polyPath.GetPathPoints().empty());
    assert(polyPath.GetPathTypes().size() == polyPath.GetPointCount());
    polyPath.Transform(1.0f, 0.0f, 0.0f, 1.0f, 2.0f, 3.0f);
    assert(polyPath.GetBounds().width > 0.0f);

    // Stale slot mismatch (released path handle)
    const std::uint64_t staleHandle = emptyPath.GetHandle();
    emptyPath.Release();
    assert(pool.PathGetPointCount(staleHandle) == 0);
    pool.ReleasePath(staleHandle);
    polyPath.Release();
    emptyPolyPath.Release();

    // High-curvature Bezier exceeding depth > 10, chained Bezier, empty rect/arc guards, and cache-hit paths
    gfx::GraphicsPath cachePath;
    const std::uint64_t cacheHandle = cachePath.GetHandle();
    pool.PathAddRectangle(cacheHandle, core::Rect(0.0f, 0.0f, 0.0f, 10.0f));
    pool.PathAddRoundedRectangle(cacheHandle, core::Rect(0.0f, 0.0f, 0.0f, 10.0f), 2.0f);
    pool.PathAddEllipse(cacheHandle, core::Rect(0.0f, 0.0f, 0.0f, 10.0f));
    pool.PathAddArc(cacheHandle, core::Rect(0.0f, 0.0f, 0.0f, 10.0f), 0.0f, 90.0f);
    pool.PathAddArc(cacheHandle, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 0.0f, 0.0f);

    cachePath.AddBezier(
        core::Point(0.0f, 0.0f),
        core::Point(0.0f, 100000.0f),
        core::Point(100000.0f, -100000.0f),
        core::Point(100000.0f, 0.0f)
    );
    // Chained Bezier starting exactly at previous endpoint hits open-figure continuation branch
    cachePath.AddBezier(
        core::Point(100000.0f, 0.0f),
        core::Point(100010.0f, 20.0f),
        core::Point(100020.0f, -20.0f),
        core::Point(100030.0f, 0.0f)
    );
    cachePath.FlattenInto(0.001f, flatOut);
    [[maybe_unused]] const core::Rect boundsFirst = cachePath.GetBounds();
    [[maybe_unused]] const core::Rect boundsCached = cachePath.GetBounds();
    assert(!boundsCached.IsEmpty());
    cachePath.FlattenInto(0.001f, flatOut); // hits cachedFlatPoints branch
    [[maybe_unused]] const bool visCached = cachePath.IsVisible(core::Point(50000.0f, 0.0f));
    [[maybe_unused]] const bool outVisCached = cachePath.IsOutlineVisible(core::Point(0.0f, 0.0f), gfx::Pen(gfx::Colors::Black, 4.0f));
    assert(outVisCached);
    (void)visCached;
    cachePath.Release();

    // Multi-threaded concurrent create / read / release stress (lightweight)
    std::atomic<bool> ok{ true };
    auto worker = [&]() -> void {
        for (std::int32_t i = 0; i < 40; ++i) {
            const std::uint64_t h = pool.CreatePath(gfx::FillMode::Alternate);
            pool.PathAddRectangle(h, core::Rect(0.0f, 0.0f, 8.0f, 8.0f));
            if (pool.PathGetPointCount(h) == 0) {
                ok.store(false);
            }
            pool.ReleasePath(h);
        }
    };
    std::thread th1(worker);
    std::thread th2(worker);
    th1.join();
    th2.join();
    assert(ok.load());

    // Exercise GetActiveResourceCount() and ClearAll() only when count equals baseline
    assert(pool.GetActiveResourceCount() == baseActive);
    if (baseActive == 0) {
        const std::uint64_t dg = pool.CreateGradient(gdesc);
        const std::uint64_t dt = pool.CreateTexture(bmp);
        const std::uint64_t dp = pool.CreatePath(gfx::FillMode::Alternate);
        assert(pool.GetActiveResourceCount() == 3);
        pool.ReleaseGradient(dg);
        pool.ReleaseTexture(dt);
        pool.ReleasePath(dp);
        pool.ClearAll();
        assert(pool.GetActiveResourceCount() == 0);
    }
}

// =============================================================================
// 3. Bitmap coverage tests
// =============================================================================

/// <summary>
/// Covers Bitmap filename deduction, copy assignment branches, moved-from guards,
/// Crop Clone bounds clipping, all RotateFlip modes, and Save formats with temp cleanup.
/// 涵蓋 Bitmap 副檔名推斷、賦值運算子分支、移動後防禦、裁切複製邊界、全部 RotateFlip 模式與存檔格式。
/// </summary>
static auto TestBitmapCoverage() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    compat::println("[Coverage] TestBitmapCoverage...");

    TempFileGuard tmp;
    const compat::filesystem::path tempDir = compat::filesystem::temp_directory_path();

    // Filename ctor edge cases and extension deduction
    ExpectThrows<std::invalid_argument>([]() -> void {
        const gfx::Bitmap emptyName("");
        (void)emptyName;
    });
    const std::vector<std::string> extSamples = {
        "sample.bmp", "sample.png", "sample.jpg", "sample.jpeg",
        "sample.gif", "sample.webp", "sample.heic", "sample.heif",
        "sample.tif", "sample.tiff", "sample.unknown", "noext",
        "dir.with.dot/noext", "dir.with.dot\\noext", ".bmp", "file.",
        "SAMPLE.BMP", "SAMPLE.PNG", "SAMPLE.JPG", "SAMPLE.JPEG",
        "SAMPLE.GIF", "SAMPLE.WEBP", "SAMPLE.HEIC", "SAMPLE.HEIF",
        "SAMPLE.TIF", "SAMPLE.TIFF"
    };
    for (const std::string& name : extSamples) {
        const gfx::Bitmap loaded(name);
        assert(loaded.GetWidth() > 0 && loaded.GetHeight() > 0);
    }

    // Copy assignment branches: self-assign, normal, from moved-from, to moved-from
    gfx::Bitmap b1 = MakePatternBitmap(6, 4);
    gfx::Bitmap b2(2, 2);
    // Self-assignment
    gfx::Bitmap* const b1Ptr = &b1;
    b1 = *b1Ptr;
    assert(b1.GetWidth() == 6);
    // Normal assignment
    b2 = b1;
    assert(b2.GetWidth() == 6 && b2.GetHeight() == 4);

    // Move b1 out -> exercise all defensive guards on moved-from bitmap
    gfx::Bitmap movedTo(std::move(b1));
    assert(movedTo.GetWidth() == 6);
    assert(b1.GetWidth() == 0);
    assert(b1.GetHeight() == 0);
    assert(b1.GetStride() == 0);
    assert(b1.GetPixelSpan().empty());
    assert(b1.GetPixelSpanMut().empty());
    assert(b1.LockBits(core::Rect(0.0f, 0.0f, 1.0f, 1.0f), 0) == nullptr);
    b1.UnlockBits();
    b1.Clear(gfx::Colors::Black);
    b1.RotateFlip(gfx::RotateFlipType::Rotate90FlipNone);
    assert(!b1.Save(tmp.Track(tempDir / "cppui_cov_moved.bmp"), gfx::ImageFormat::Bmp));
    ExpectThrows<std::out_of_range>([&]() -> void {
        (void)b1.GetPixel(0, 0);
    });
    ExpectThrows<std::out_of_range>([&]() -> void {
        b1.SetPixel(0, 0, gfx::Colors::Red);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        (void)b1.Clone();
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        (void)b1.Clone(core::Rect(0.0f, 0.0f, 2.0f, 2.0f), gfx::PixelFormat::Format32bppArgb);
    });

    // Assign valid bitmap into moved-from destination
    b1 = movedTo;
    assert(b1.GetWidth() == 6);
    // Assign moved-from source into valid destination
    gfx::Bitmap emptyMoved(std::move(movedTo));
    b2 = movedTo;
    assert(b2.GetWidth() == 0);
    (void)emptyMoved;

    // Clone(rect, format) invalid rect + out-of-bounds partial crop + completely outside crop
    const gfx::Bitmap src = MakePatternBitmap(8, 6);
    ExpectThrows<std::out_of_range>([&]() -> void {
        (void)src.GetPixel(8, 0);
    });
    ExpectThrows<std::out_of_range>([&]() -> void {
        (void)src.GetPixel(0, 6);
    });
    ExpectThrows<std::out_of_range>([&]() -> void {
        gfx::Bitmap mutSrc = src;
        mutSrc.SetPixel(8, 0, gfx::Colors::Red);
    });
    ExpectThrows<std::out_of_range>([&]() -> void {
        gfx::Bitmap mutSrc = src;
        mutSrc.SetPixel(0, 6, gfx::Colors::Red);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        (void)src.Clone(core::Rect(0.0f, 0.0f, 0.0f, 4.0f), gfx::PixelFormat::Format32bppArgb);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        (void)src.Clone(core::Rect(0.0f, 0.0f, 4.0f, 0.0f), gfx::PixelFormat::Format32bppArgb);
    });
    const auto partial = src.Clone(core::Rect(-2.0f, -2.0f, 12.0f, 10.0f), gfx::PixelFormat::Format32bppArgb);
    assert(partial->GetWidth() == 12 && partial->GetHeight() == 10);
    const auto outside = src.Clone(core::Rect(100.0f, 100.0f, 4.0f, 4.0f), gfx::PixelFormat::Format32bppArgb);
    assert(outside->GetWidth() == 4 && outside->GetHeight() == 4);

    // All RotateFlipType enum values on non-square bitmap
    const std::array<gfx::RotateFlipType, 7> rotModes = {{
        gfx::RotateFlipType::RotateNoneFlipNone,
        gfx::RotateFlipType::Rotate90FlipNone,
        gfx::RotateFlipType::Rotate180FlipNone,
        gfx::RotateFlipType::Rotate270FlipNone,
        gfx::RotateFlipType::RotateNoneFlipX,
        gfx::RotateFlipType::RotateNoneFlipY,
        gfx::RotateFlipType::RotateNoneFlipXY
    }};
    for (const gfx::RotateFlipType mode : rotModes) {
        gfx::Bitmap r = MakePatternBitmap(5, 3);
        r.RotateFlip(mode);
        assert(r.GetWidth() > 0 && r.GetHeight() > 0);
    }

    // Save: empty filename, no ext, unsupported explicit formats, valid BMP
    assert(!src.Save("", gfx::ImageFormat::Bmp));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_noext"), gfx::ImageFormat::Auto));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.png"), gfx::ImageFormat::Png));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.jpg"), gfx::ImageFormat::Jpeg));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.gif"), gfx::ImageFormat::Gif));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.webp"), gfx::ImageFormat::Webp));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.heif"), gfx::ImageFormat::Heif));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.tiff"), gfx::ImageFormat::Tiff));
    assert(!src.Save(tmp.Track(tempDir / "cppui_cov_test.xyz"), gfx::ImageFormat::Auto));
    const std::string bmpPath = tmp.Track(tempDir / "cppui_cov_save_ok.bmp");
    [[maybe_unused]] const bool savedOk = src.Save(bmpPath, gfx::ImageFormat::Bmp);
    assert(savedOk);
    assert(compat::filesystem::exists(bmpPath));
    // Auto-deduced extensions + unwritable BMP path + invalid explicit ImageFormat enum
    [[maybe_unused]] const bool savePng = src.Save(tmp.Track(tempDir / "cppui_cov_auto.png"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveJpg = src.Save(tmp.Track(tempDir / "cppui_cov_auto.jpg"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveGif = src.Save(tmp.Track(tempDir / "cppui_cov_auto.gif"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveWebp = src.Save(tmp.Track(tempDir / "cppui_cov_auto.webp"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveHeic = src.Save(tmp.Track(tempDir / "cppui_cov_auto.heic"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveTif = src.Save(tmp.Track(tempDir / "cppui_cov_auto.tif"), gfx::ImageFormat::Auto);
    [[maybe_unused]] const bool saveBadDir = src.Save("Z:/nonexistent_cppui_dir_xyz/fail.bmp", gfx::ImageFormat::Bmp);
    [[maybe_unused]] const bool saveBadEnum = src.Save(tmp.Track(tempDir / "cppui_cov_badenum.bin"), static_cast<gfx::ImageFormat>(99));
    assert(!savePng && !saveJpg && !saveGif && !saveWebp && !saveHeic && !saveTif && !saveBadDir && !saveBadEnum);
}

// =============================================================================
// 4. ConvolutionEngine and ImageFilters coverage tests
// =============================================================================

/// <summary>
/// Covers ConvolutionEngine border modes, parallel chunking, kernel factories, error paths,
/// and all ImageFilters operators including 5x5 median, Gaussian adaptive threshold, and Canny sectors.
/// 涵蓋 ConvolutionEngine 邊界模式、平行切分、核心工廠、錯誤路徑與全部 ImageFilters 濾鏡分支。
/// </summary>
static auto TestConvolutionAndImageFilters() -> void {
    namespace gfx = cppui::graphics;
    compat::println("[Coverage] TestConvolutionAndImageFilters...");

    const gfx::Bitmap src = MakePatternBitmap(16, 16);
    const gfx::Bitmap tiny1x1 = MakePatternBitmap(1, 1);
    const gfx::ParallelOptions parEven = gfx::ParallelOptions::Parallel(2, 0);
    const gfx::ParallelOptions parFixed = gfx::ParallelOptions::Parallel(2, 4);

    // Kernel factories and invalid arguments
    ExpectThrows<std::invalid_argument>([]() -> void {
        (void)gfx::ConvolutionEngine::CreateGaussianKernel(0.0f);
    });
    ExpectThrows<std::invalid_argument>([]() -> void {
        (void)gfx::ConvolutionEngine::CreateBoxKernel(-1);
    });
    const gfx::SeparableKernel gauss = gfx::ConvolutionEngine::CreateGaussianKernel(1.0f, 1.5f);
    const gfx::SeparableKernel box = gfx::ConvolutionEngine::CreateBoxKernel(2, -1);
    const gfx::SeparableKernel sobelX = gfx::ConvolutionEngine::CreateSobelKernelX();
    const gfx::SeparableKernel sobelY = gfx::ConvolutionEngine::CreateSobelKernelY();
    const gfx::SeparableKernel prewittX = gfx::ConvolutionEngine::CreatePrewittKernelX();
    const gfx::SeparableKernel prewittY = gfx::ConvolutionEngine::CreatePrewittKernelY();

    // ConvolveSeparable border modes (Replicate, Reflect, Constant) + 1x1 Reflect + parallel slicing
    gfx::Bitmap dstSmall(4, 4);
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::ConvolveSeparable(src, dstSmall, box, gfx::BorderMode::Reflect, parEven);
    });
    gfx::Bitmap dst(16, 16);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, box, gfx::BorderMode::Reflect, parEven);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, gauss, gfx::BorderMode::Constant, parFixed);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, sobelX, gfx::BorderMode::Replicate);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, sobelY, gfx::BorderMode::Reflect);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, prewittX, gfx::BorderMode::Constant);
    gfx::ConvolutionEngine::ConvolveSeparable(src, dst, prewittY, gfx::BorderMode::Replicate);

    gfx::Bitmap dst1(1, 1);
    gfx::ConvolutionEngine::ConvolveSeparable(tiny1x1, dst1, box, gfx::BorderMode::Reflect);

    // ConvolveSeparable invalid arguments
    gfx::Bitmap movedSrc = MakePatternBitmap(2, 2);
    gfx::Bitmap movedSink(std::move(movedSrc));
    (void)movedSink;
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::ConvolveSeparable(movedSrc, dst, box);
    });
    gfx::SeparableKernel badSep = box;
    badSep.vWeights.clear();
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::ConvolveSeparable(src, dst, badSep);
    });
    badSep = box;
    badSep.vDivisor = 0;
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::ConvolveSeparable(src, dst, badSep);
    });

    // Convolve2D valid border modes + parallel + invalid arguments
    gfx::Kernel2D k2d;
    k2d.width = 3;
    k2d.height = 3;
    k2d.anchorX = 1;
    k2d.anchorY = 1;
    k2d.weights = { 0, -1, 0, -1, 5, -1, 0, -1, 0 };
    k2d.divisor = 1;
    k2d.offset = 0;
    gfx::ConvolutionEngine::Convolve2D(src, dst, k2d, gfx::BorderMode::Reflect, parEven);
    gfx::ConvolutionEngine::Convolve2D(src, dst, k2d, gfx::BorderMode::Constant, parFixed);

    gfx::Kernel2D badK2d = k2d;
    badK2d.width = 0;
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::Convolve2D(src, dst, badK2d);
    });
    badK2d = k2d;
    badK2d.weights.pop_back();
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::Convolve2D(src, dst, badK2d);
    });
    badK2d = k2d;
    badK2d.divisor = 0;
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::ConvolutionEngine::Convolve2D(src, dst, badK2d);
    });

    // ImageFilters: Grayscale / ToGrayscale all methods + parallel
    for (const gfx::GrayscaleMethod method : {
             gfx::GrayscaleMethod::BT601,
             gfx::GrayscaleMethod::BT709,
             gfx::GrayscaleMethod::Average,
             gfx::GrayscaleMethod::Lightness }) {
        const auto g = gfx::ImageFilters::ToGrayscale(src, method, parFixed);
        assert(g->GetWidth() == 16);
    }

    // Threshold all types
    for (const gfx::ThresholdType ttype : {
             gfx::ThresholdType::Binary,
             gfx::ThresholdType::BinaryInverted,
             gfx::ThresholdType::Truncate,
             gfx::ThresholdType::ToZero }) {
        gfx::Bitmap t = src;
        gfx::ImageFilters::Threshold(t, 128, ttype);
    }

    // Otsu on empty/moved bitmap & normal bitmap
    assert(gfx::ImageFilters::ComputeOtsuThreshold(movedSrc) == 128);
    gfx::Bitmap otsu = src;
    gfx::ImageFilters::OtsuThreshold(otsu, gfx::ThresholdType::Binary);

    // AdaptiveThreshold: error path, box mean, Gaussian mean
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::AdaptiveThreshold(tmp, 4, 2);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::AdaptiveThreshold(tmp, 1, 2);
    });
    gfx::Bitmap adaptGauss = src;
    gfx::ImageFilters::AdaptiveThreshold(adaptGauss, 5, 2, true);
    gfx::ImageFilters::AdaptiveThreshold(movedSrc, 3, 2, false);

    // BoxBlur & MeanBlur & GaussianBlur
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::BoxBlur(tmp, -1);
    });
    gfx::Bitmap bb = src;
    gfx::ImageFilters::BoxBlur(bb, 0);
    gfx::ImageFilters::BoxBlur(bb, 1);

    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::MeanBlur(tmp, 2);
    });
    gfx::Bitmap mb = src;
    gfx::ImageFilters::MeanBlur(mb, 1);
    gfx::ImageFilters::MeanBlur(mb, 3);

    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::GaussianBlur(tmp, 0.0f);
    });
    gfx::Bitmap gb = src;
    gfx::ImageFilters::GaussianBlur(gb, 1.0f, 1.2f, gfx::ParallelOptions::Sequential(), true);
    gfx::ImageFilters::GaussianBlur(gb, 1.0f, 0.0f, gfx::ParallelOptions::Sequential(), false);

    // MedianBlur: error path, 3x3, 5x5, empty
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::MedianBlur(tmp, 7);
    });
    gfx::Bitmap med = src;
    gfx::ImageFilters::MedianBlur(med, 3);
    gfx::ImageFilters::MedianBlur(med, 5);
    gfx::ImageFilters::MedianBlur(movedSrc, 3);

    // MotionBlur: error path, length==1, angled lengths
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::MotionBlur(tmp, 0, 45.0f);
    });
    gfx::Bitmap mot = src;
    gfx::ImageFilters::MotionBlur(mot, 1, 0.0f);
    gfx::ImageFilters::MotionBlur(mot, 5, 45.0f);
    gfx::ImageFilters::MotionBlur(mot, 5, 135.0f);

    // BilateralFilter: error paths, valid, empty
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::BilateralFilter(tmp, 0, 10.0f, 10.0f);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::BilateralFilter(tmp, 1, 0.0f, 10.0f);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::BilateralFilter(tmp, 1, 10.0f, 0.0f);
    });
    gfx::Bitmap bilat = src;
    gfx::ImageFilters::BilateralFilter(bilat, 1, 25.0f, 2.0f);
    gfx::ImageFilters::BilateralFilter(movedSrc, 1, 25.0f, 2.0f);

    // PixelOps: empty, single-row, sequential, parallel even & fixed slice across mutable/const ForEach & ForEachIf
    gfx::Bitmap pBmp = MakePatternBitmap(8, 8);
    const gfx::Bitmap& cpBmp = pBmp;
    gfx::Bitmap pOneRow = MakePatternBitmap(8, 1);
    const gfx::Bitmap& cMovedSrc = movedSrc;
    std::atomic<std::uint64_t> pixelSum{ 0 };
    const auto incPixel = [](std::uint32_t, std::uint32_t, std::uint32_t& px) noexcept -> void {
        px ^= 0x00010101U;
    };
    const auto readPixel = [&](std::uint32_t, std::uint32_t, const std::uint32_t px) noexcept -> void {
        pixelSum.fetch_add(px & 0xFFU, std::memory_order_relaxed);
    };
    const auto isEvenCoord = [](const std::uint32_t x, const std::uint32_t y, std::uint32_t) noexcept -> bool {
        return ((x + y) & 1U) == 0U;
    };
    const gfx::ParallelOptions seqOpt = gfx::ParallelOptions::Sequential();
    const gfx::ParallelOptions parSliceOpt = gfx::ParallelOptions::Parallel(2, 3);
    gfx::PixelOps::ForEach(movedSrc, incPixel, seqOpt);
    gfx::PixelOps::ForEach(cMovedSrc, readPixel, seqOpt);
    gfx::PixelOps::ForEach(pOneRow, incPixel, parEven);
    gfx::PixelOps::ForEach(pBmp, incPixel, parEven);
    gfx::PixelOps::ForEach(pBmp, incPixel, parSliceOpt);
    gfx::PixelOps::ForEach(cpBmp, readPixel, seqOpt);
    gfx::PixelOps::ForEach(cpBmp, readPixel, parEven);
    gfx::PixelOps::ForEach(cpBmp, readPixel, parSliceOpt);
    gfx::PixelOps::ForEachIf(movedSrc, isEvenCoord, incPixel, seqOpt);
    gfx::PixelOps::ForEachIf(cMovedSrc, isEvenCoord, readPixel, seqOpt);
    gfx::PixelOps::ForEachIf(pBmp, isEvenCoord, incPixel, seqOpt);
    gfx::PixelOps::ForEachIf(pBmp, isEvenCoord, incPixel, parEven);
    gfx::PixelOps::ForEachIf(pBmp, isEvenCoord, incPixel, parSliceOpt);
    gfx::PixelOps::ForEachIf(cpBmp, isEvenCoord, readPixel, seqOpt);
    gfx::PixelOps::ForEachIf(cpBmp, isEvenCoord, readPixel, parEven);
    gfx::PixelOps::ForEachIf(cpBmp, isEvenCoord, readPixel, parSliceOpt);
    (void)pixelSum.load();

    // DetectEdges all operators + empty
    for (const gfx::EdgeOperator op : {
             gfx::EdgeOperator::Sobel,
             gfx::EdgeOperator::Prewitt,
             gfx::EdgeOperator::Scharr,
             gfx::EdgeOperator::Laplacian }) {
        gfx::Bitmap ed = src;
        gfx::ImageFilters::DetectEdges(ed, op);
    }
    gfx::ImageFilters::DetectEdges(movedSrc, gfx::EdgeOperator::Sobel);

    // Canny: error path, empty, sigma=0, sigma>0 on diamond/square pattern (all 4 gradient sectors + hysteresis)
    ExpectThrows<std::invalid_argument>([&]() -> void {
        gfx::Bitmap tmp = src;
        gfx::ImageFilters::Canny(tmp, 150, 50);
    });
    gfx::ImageFilters::Canny(movedSrc, 50, 150);
    gfx::Bitmap cannyNoBlur = MakeEdgePatternBitmap();
    gfx::ImageFilters::Canny(cannyNoBlur, 40, 120, 0.0f);
    gfx::Bitmap cannyBlur = MakeEdgePatternBitmap();
    gfx::ImageFilters::Canny(cannyBlur, 40, 120, 0.8f);
}

// =============================================================================
// 5. LinearArena and DrawingContext coverage tests
// =============================================================================

/// <summary>
/// Exercises LinearArena multi-page reuse, move semantics, overflow guards, views,
/// and DrawingContext early-returns, overflow offset stack, and RAII guards.
/// 測試 LinearArena 多分頁復用、移動語意、溢位防護、視圖以及 DrawingContext 早退、溢位偏移堆疊與 RAII 守衛。
/// </summary>
static auto TestLinearArenaAndDrawingContext() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    namespace ren = cppui::rendering;
    compat::println("[Coverage] TestLinearArenaAndDrawingContext...");

    // ArenaSpan default + populated (store results outside assert for Release/NDEBUG coverage)
    const ren::ArenaSpan<std::int32_t> emptySpan;
    [[maybe_unused]] const bool spanEmpty = emptySpan.empty();
    [[maybe_unused]] const std::size_t spanSize = emptySpan.size();
    [[maybe_unused]] const std::int32_t* const spanData = emptySpan.data();
    assert(spanEmpty && spanSize == 0 && spanData == nullptr);

    // LinearArena allocation, alignment fallback, overflow guards, paging & reset reuse
    ren::LinearArena arena(4096);
    (void)ren::LinearArena::IsAsanPoisoningEnabled();
    assert(arena.Allocate(0, 8) == nullptr);
    void* const weirdAlign = arena.Allocate(16, 3); // Non-power-of-two fallback
    assert(weirdAlign != nullptr);
    void* const zeroAlign = arena.Allocate(16, 0);
    assert(zeroAlign != nullptr);

    ExpectThrows<std::length_error>([&]() -> void {
        (void)arena.Allocate((std::numeric_limits<std::size_t>::max)(), 16);
    });
    ExpectThrows<std::length_error>([&]() -> void {
        (void)arena.Allocate<std::uint64_t>((std::numeric_limits<std::size_t>::max)());
    });

    assert(arena.AllocateSpan<std::int32_t>(0).empty());
    const ren::ArenaSpan<std::int32_t> intSpan = arena.AllocateSpan<std::int32_t>(4);
    intSpan[0] = 42;
    assert(intSpan.AsSpan().size() == 4);
    assert(intSpan.begin() + 4 == intSpan.end());

    assert(arena.AllocateString("").empty());
    const compat::string_view copiedStr = arena.AllocateString("cppui");
    assert(copiedStr == "cppui");

    // Trigger page growth, Reset(), then reuse second pre-allocated page
    void* const big1 = arena.Allocate(5000, 16);
    assert(big1 != nullptr);
    assert(arena.GetPageCount() >= 2);
    assert(arena.GetActivePageCount() >= 2);
    assert(arena.GetCapacity() >= 8192);
    assert(arena.GetData() != nullptr);
    assert(!arena.GetSpan().empty());
    const ren::LinearArena& cArena = arena;
    assert(cArena.GetData() != nullptr);
    assert(!cArena.GetSpan().empty());
    assert(!cArena.GetPageSpan(0).empty());
    assert(cArena.GetPageSpan(999).empty());

    arena.Reset();
    assert(arena.GetUsedBytes() == 0);
    assert(arena.GetActivePageCount() == 0);
    // Re-allocate across retained page 0 and page 1
    assert(arena.Allocate(4096, 8) != nullptr);
    assert(arena.Allocate(2048, 8) != nullptr);

    // Move constructor and move assignment + moved-from GetData/GetSpan guards
    ren::LinearArena movedArena(std::move(arena));
    [[maybe_unused]] const bool movedDataEmpty = (arena.GetSpan().empty() && arena.GetData() == nullptr);
    const ren::LinearArena& cMovedArena = arena;
    [[maybe_unused]] const bool cMovedDataEmpty = (cMovedArena.GetSpan().empty() && cMovedArena.GetData() == nullptr);
    assert(movedDataEmpty && cMovedDataEmpty);
    ren::LinearArena movedArena2(4096);
    movedArena2 = std::move(movedArena);
    ren::LinearArena* const selfPtr = &movedArena2;
    movedArena2 = std::move(*selfPtr);
    assert(movedArena2.GetCapacity() >= 8192);

    // DisplayList move semantics, BeginRecord state machine exceptions, GetBufferSpan, and DoubleBuffer
    ren::DisplayList moveDl1;
    moveDl1.BeginRecord();
    ExpectThrows<std::logic_error>([&]() -> void {
        moveDl1.BeginRecord();
    });
    moveDl1.PushHeaderOnly(ren::DrawOpType::PushOpacity);
    [[maybe_unused]] const compat::span<const std::uint8_t> dlSpan = moveDl1.GetBufferSpan();
    assert(!dlSpan.empty());
    moveDl1.EndRecord();
    ExpectThrows<std::logic_error>([&]() -> void {
        moveDl1.BeginRecord();
    });
    ren::DisplayList moveDl2(std::move(moveDl1));
    ren::DisplayList moveDl3;
    moveDl3 = std::move(moveDl2);
    ren::DisplayList* const dlSelfPtr = &moveDl3;
    moveDl3 = std::move(*dlSelfPtr);
    assert(moveDl3.GetOpCount() == 1);

    ren::DisplayListDoubleBuffer doubleBuf(4096);
    ren::DisplayList& writeDl = doubleBuf.BeginWrite();
    writeDl.PushHeaderOnly(ren::DrawOpType::PushOpacity);
    const ren::DisplayList& swappedReadDl = doubleBuf.EndWriteAndSwap();
    const ren::DisplayList& currentReadDl = doubleBuf.GetReadBuffer();
    [[maybe_unused]] const bool dbOk = (swappedReadDl.GetOpCount() == 1 && currentReadDl.GetOpCount() == 1);
    assert(dbOk);

    // DrawingContext overloads, early-returns, overflow offset stack (>64), and RAII guards
    ren::DisplayList dl;
    ren::DrawingContext dc(dl);
    const core::Rect emptyRect(0.0f, 0.0f, 0.0f, 0.0f);
    const core::Color transparent(0, 0, 0, 0);

    dc.DrawRectangle(emptyRect, gfx::Colors::Red);
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), transparent);
    dc.DrawRectangle(core::Rect(1.0f, 1.0f, 10.0f, 10.0f), gfx::Brushes::Red());
    dc.DrawRoundedRectangle(emptyRect, 2.0f, gfx::Colors::Red);
    dc.DrawRoundedRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 2.0f, transparent);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f), transparent, 1.0f);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f), gfx::Colors::Red, 0.0f);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f), gfx::Pens::Red());

    const cppui::text::FontDescriptor emptyFont("", 12.0f);
    dc.DrawText("", core::Point(0.0f, 0.0f), emptyFont, gfx::Colors::Black);
    dc.DrawText("x", core::Point(0.0f, 0.0f), emptyFont, transparent);
    dc.DrawText("x", core::Point(0.0f, 0.0f), emptyFont, gfx::Colors::Black);

    const cppui::text::TextLayout emptyLayout;
    dc.DrawTextLayout(emptyLayout, core::Point(0.0f, 0.0f), gfx::Colors::Black);

    dc.DrawEllipse(emptyRect, gfx::Colors::Red, 1.0f);
    dc.DrawEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), transparent, 1.0f);
    dc.DrawEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red, 0.0f);
    dc.FillEllipse(emptyRect, gfx::Colors::Red);
    dc.FillEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), transparent);

    gfx::GraphicsPath shortPath;
    dc.DrawPath(nullptr, gfx::Colors::Red, 1.0f);
    dc.DrawPath(&shortPath, transparent, 1.0f);
    dc.DrawPath(&shortPath, gfx::Colors::Red, 0.0f);
    dc.DrawPath(&shortPath, gfx::Colors::Red, 1.0f); // < 2 points
    dc.FillPath(nullptr, gfx::Colors::Red, 0);
    dc.FillPath(&shortPath, gfx::Colors::Red, 0); // < 3 points

    gfx::GraphicsPath triPath;
    triPath.AddRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
    dc.FillPath(&triPath, gfx::Colors::Green, 0);
    dc.DrawImage(nullptr, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 1.0f);
    const gfx::Bitmap dummyBmp(4, 4);
    dc.DrawImage(&dummyBmp, emptyRect, core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 1.0f);
    dc.DrawImage(&dummyBmp, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 0.0f);

    // PopOffset at depth 0 + overflow past 64 levels
    dc.PopOffset();
    for (std::int32_t i = 0; i < 70; ++i) {
        dc.PushOffset(core::Point(1.0f, 2.0f));
    }
    assert(dc.GetCurrentOffset().x == 70.0f);
    assert(dc.GetCurrentOffset().y == 140.0f);
    for (std::int32_t i = 0; i < 70; ++i) {
        dc.PopOffset();
    }
    assert(dc.GetCurrentOffset().x == 0.0f);

    // RAII guards
    {
        ren::DrawingContext::AutoOffset autoOff(dc, core::Point(5.0f, 5.0f));
        ren::DrawingContext::AutoClip autoClip(dc, core::Rect(0.0f, 0.0f, 20.0f, 20.0f));
        ren::DrawingContext::AutoOpacity autoOp(dc, 0.5f);
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, 5.0f, 5.0f), gfx::Colors::Blue);
    }
    triPath.Release();
    shortPath.Release();
}

// =============================================================================
// 6. Graphics coverage tests
// =============================================================================

/// <summary>
/// Covers Graphics exception paths, moved-from defensive branches, transforms (including rotation),
/// clipping, batch DrawRectangles/FillRectangles, typed brush overloads, and offline Bitmap flushing.
/// 涵蓋 Graphics 例外路徑、移動後防禦分支、變換(含旋轉)、剪裁、批次矩形、型別化畫刷重載與離線點陣圖輸出。
/// </summary>
static auto TestGraphicsCoverage() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    namespace ren = cppui::rendering;
    compat::println("[Coverage] TestGraphicsCoverage...");

    ExpectThrows<std::invalid_argument>([]() -> void {
        auto g = gfx::Graphics::FromImage(nullptr);
        (void)g;
    });

    // Moved-from Graphics defensive branches
    ren::DisplayList dl;
    ren::DrawingContext dc(dl);
    gfx::Graphics gValid = gfx::Graphics::FromDrawingContext(dc);
    gfx::Graphics gMoved(std::move(gValid));
    const std::array<core::Rect, 2> rects = {{
        core::Rect(2.0f, 2.0f, 8.0f, 8.0f),
        core::Rect(12.0f, 2.0f, 8.0f, 8.0f)
    }};
    const std::array<core::Point, 4> pts = {{
        core::Point(0.0f, 0.0f), core::Point(10.0f, 0.0f),
        core::Point(10.0f, 10.0f), core::Point(0.0f, 10.0f)
    }};
    gfx::GraphicsPath path;
    path.AddRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
    auto bmp = std::make_shared<gfx::Bitmap>(4, 4);
    const cppui::text::FontDescriptor font = cppui::text::FontManager::Get().GetDefaultFont(12.0f);

    assert(gValid.Save() == 0);
    gValid.Restore(0);
    gValid.TranslateTransform(1.0f, 1.0f);
    gValid.ScaleTransform(2.0f, 2.0f);
    gValid.RotateTransform(15.0f);
    gValid.ResetTransform();
    gValid.SetClip(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
    gValid.SetClip(path);
    gValid.ResetClip();
    assert(gValid.GetClipBounds().IsEmpty());
    gValid.SetSmoothingMode(gfx::SmoothingMode::AntiAlias);
    gValid.SetInterpolationMode(gfx::InterpolationMode::Bilinear);
    gValid.Clear(gfx::Colors::Black);
    gValid.DrawLine(gfx::Pens::Red(), core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f));
    gValid.DrawLines(gfx::Pens::Red(), compat::span<const core::Point>(pts.data(), pts.size()));
    gValid.DrawRectangle(gfx::Pens::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f));
    gValid.FillRectangle(gfx::Brushes::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f));
    gValid.DrawRoundedRectangle(gfx::Pens::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f), 1.0f);
    gValid.FillRoundedRectangle(gfx::Brushes::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f), 1.0f);
    gValid.DrawEllipse(gfx::Pens::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f));
    gValid.FillEllipse(gfx::Brushes::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f));
    gValid.DrawArc(gfx::Pens::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f), 0.0f, 90.0f);
    gValid.DrawPie(gfx::Pens::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f), 0.0f, 90.0f);
    gValid.FillPie(gfx::Brushes::Red(), core::Rect(0.0f, 0.0f, 5.0f, 5.0f), 0.0f, 90.0f);
    gValid.DrawPolygon(gfx::Pens::Red(), compat::span<const core::Point>(pts.data(), pts.size()));
    gValid.FillPolygon(gfx::Brushes::Red(), compat::span<const core::Point>(pts.data(), pts.size()));
    gValid.DrawBezier(gfx::Pens::Red(), pts[0], pts[1], pts[2], pts[3]);
    gValid.DrawBeziers(gfx::Pens::Red(), compat::span<const core::Point>(pts.data(), pts.size()));
    gValid.DrawCurve(gfx::Pens::Red(), compat::span<const core::Point>(pts.data(), pts.size()));
    gValid.DrawPath(gfx::Pens::Red(), path);
    gValid.FillPath(gfx::Brushes::Red(), path);
    gValid.DrawImage(bmp, core::Rect(0.0f, 0.0f, 4.0f, 4.0f));
    gValid.DrawImageUnscaled(bmp, core::Point(0.0f, 0.0f));
    gValid.DrawString("hi", font, gfx::Brushes::Red(), core::Point(0.0f, 0.0f));

    // Active Graphics: exercise each individual transform axis for HasPathTransform, plus clip/reset/batch rects
    gMoved.SetClip(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));
    gMoved.SetClip(path);
    [[maybe_unused]] const core::Rect clipBounds = gMoved.GetClipBounds();
    assert(!clipBounds.IsEmpty());
    gMoved.ResetClip();
    gMoved.TranslateTransform(10.0f, 0.0f);
    gMoved.DrawPath(gfx::Pens::Green(), path);
    gMoved.ResetTransform();
    gMoved.TranslateTransform(0.0f, 5.0f);
    gMoved.DrawPath(gfx::Pens::Green(), path);
    gMoved.ResetTransform();
    gMoved.ScaleTransform(1.5f, 1.0f);
    gMoved.DrawPath(gfx::Pens::Green(), path);
    gMoved.ResetTransform();
    gMoved.ScaleTransform(1.0f, 1.5f);
    gMoved.DrawPath(gfx::Pens::Green(), path);
    gMoved.ResetTransform();
    gMoved.TranslateTransform(10.0f, 5.0f);
    gMoved.ScaleTransform(1.5f, 1.5f);
    gMoved.RotateTransform(30.0f);
    gMoved.DrawLine(gfx::Pens::Blue(), 0.0f, 0.0f, 20.0f, 10.0f);
    gMoved.DrawPath(gfx::Pens::Green(), path); // hits ResolveTransformedPath
    gMoved.FillPath(gfx::Brushes::Blue(), path);
    gMoved.ResetTransform();

    gMoved.DrawRectangles(gfx::Pens::Black(), compat::span<const core::Rect>(rects.data(), rects.size()));
    gMoved.FillRectangles(gfx::Brushes::Yellow(), compat::span<const core::Rect>(rects.data(), rects.size()));
    gMoved.DrawRectangles(gfx::Pens::Black(), compat::span<const core::Rect>());
    gMoved.FillRectangles(gfx::Brushes::Yellow(), compat::span<const core::Rect>());
    [[maybe_unused]] const gfx::SmoothingMode sm = gMoved.GetSmoothingMode();
    [[maybe_unused]] const gfx::InterpolationMode im = gMoved.GetInterpolationMode();
    [[maybe_unused]] const gfx::SmoothingMode smEmpty = gValid.GetSmoothingMode();
    [[maybe_unused]] const gfx::InterpolationMode imEmpty = gValid.GetInterpolationMode();
    (void)sm;
    (void)im;
    (void)smEmpty;
    (void)imEmpty;

    // Empty-rect & null-image early-return branches
    const core::Rect emptyRect(0.0f, 0.0f, 0.0f, 0.0f);
    gMoved.DrawRectangle(gfx::Pens::Black(), emptyRect);
    gMoved.FillRectangle(gfx::Brushes::Black(), emptyRect);
    gMoved.FillRoundedRectangle(gfx::Brushes::Black(), emptyRect, 2.0f);
    gMoved.DrawEllipse(gfx::Pens::Black(), emptyRect);
    gMoved.FillEllipse(gfx::Brushes::Black(), emptyRect);
    gMoved.DrawImage(nullptr, 1.0f, 2.0f);
    gMoved.DrawImage(bmp, 1.0f, 2.0f);
    gMoved.DrawImage(bmp, emptyRect);

    // Move assignment and self-move assignment on Graphics
    gfx::Graphics gMoveDst = gfx::Graphics::FromDrawingContext(dc);
    gMoveDst = std::move(gMoved);
    gfx::Graphics* const gSelfPtr = &gMoveDst;
    gMoveDst = std::move(*gSelfPtr);
    gfx::Graphics& gActive = gMoveDst;

    // Typed brush overloads and StateScope
    {
        gfx::Graphics::StateScope scope(gActive);
        gActive.FillRectangle(gfx::Brushes::Cyan(), 1.0f, 1.0f, 5.0f, 5.0f);
        gActive.FillRoundedRectangle(gfx::Brushes::Magenta(), core::Rect(2.0f, 2.0f, 8.0f, 8.0f), 2.0f);
        gActive.FillEllipse(gfx::Brushes::Orange(), 2.0f, 2.0f, 8.0f, 8.0f);
        gActive.FillPie(gfx::Brushes::Purple(), core::Rect(2.0f, 2.0f, 8.0f, 8.0f), 0.0f, 120.0f);
        gActive.FillPolygon(gfx::Brushes::Teal(), compat::span<const core::Point>(pts.data(), pts.size()));
        gActive.DrawString("cov", font, gfx::Brushes::Black(), core::Rect(0.0f, 0.0f, 50.0f, 20.0f));
    }

    // Early-return edge cases
    gActive.DrawLines(gfx::Pens::Black(), compat::span<const core::Point>(pts.data(), 1));
    gActive.DrawPolygon(gfx::Pens::Black(), compat::span<const core::Point>(pts.data(), 2));
    gActive.FillPolygon(gfx::Brushes::Black(), compat::span<const core::Point>(pts.data(), 2));
    gActive.DrawBeziers(gfx::Pens::Black(), compat::span<const core::Point>(pts.data(), 3));
    gActive.DrawCurve(gfx::Pens::Black(), compat::span<const core::Point>(pts.data(), 1));
    gActive.DrawImage(nullptr, core::Rect(0.0f, 0.0f, 4.0f, 4.0f));
    gActive.DrawImageUnscaled(nullptr, core::Point(0.0f, 0.0f));
    gActive.DrawString("", font, gfx::Brushes::Black(), core::Point(0.0f, 0.0f));
    (void)gActive.MeasureString("", font);

    // Offline Bitmap-backed Graphics flushing all primitives (hits BitmapRenderTarget::Clear, FillRect, DrawText, etc.)
    auto targetBmp = std::make_shared<gfx::Bitmap>(48, 48);
    {
        gfx::Graphics gImg = gfx::Graphics::FromImage(targetBmp);
        gImg.Clear(gfx::Colors::White);
        gImg.SetClip(core::Rect(0.0f, 0.0f, 40.0f, 40.0f));
        gImg.ResetClip();
        gImg.FillRectangle(gfx::Brushes::Red(), core::Rect(2.0f, 2.0f, 12.0f, 12.0f));
        gImg.FillRectangle(gfx::SolidBrush(core::Color(0, 0, 255, 128)), core::Rect(4.0f, 4.0f, 12.0f, 12.0f));
        gImg.DrawImage(bmp, 16.0f, 2.0f, 8.0f, 8.0f);
        gImg.DrawString("Hi", font, gfx::Brushes::Black(), core::Point(2.0f, 20.0f));
        gImg.Flush();
    }
    path.Release();
}

// =============================================================================
// 7. DisplayListRenderer, SoftwareRenderContext, and SkiaRenderContext tests
// =============================================================================

/// <summary>
/// Covers DisplayListRenderer opcodes (DrawEllipse, DrawImage, FillPath zero-length gradient),
/// DPI scaling, >64 overflow stacks, null/zero targets, and Software/Skia render contexts.
/// 涵蓋 DisplayListRenderer 全部指令、DPI 縮放、超過 64 層堆疊、空目標以及軟體與 Skia 渲染上下文。
/// </summary>
static auto TestRenderingBackends() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    namespace ren = cppui::rendering;
    compat::println("[Coverage] TestRenderingBackends...");

    ren::DisplayListRenderer renderer;
    ren::DisplayList dl;
    ren::DrawingContext dc(dl);

    // Null and zero-sized targets
    assert(renderer.Render(dl, nullptr).totalOps == 0);
    ren::SoftwareRenderTarget zeroTarget;
    assert(renderer.Render(dl, &zeroTarget).totalOps == 0);

    // Build a comprehensive DisplayList exercising every opcode & culling branch
    const gfx::Bitmap imgOpaque = MakePatternBitmap(8, 8);
    gfx::Bitmap imgAlpha(8, 8);
    imgAlpha.Clear(core::Color(100, 150, 200, 128));
    // Use moved-from bitmap for 0x0 image culling check
    gfx::Bitmap imgMovedSrc(4, 4);
    gfx::Bitmap imgMovedDst(std::move(imgMovedSrc));
    (void)imgMovedDst;

    gfx::GraphicsPath triPath;
    triPath.AddRectangle(core::Rect(4.0f, 4.0f, 20.0f, 20.0f));
    gfx::LinearGradientBrush zeroGrad(core::Point(5.0f, 5.0f), core::Point(5.0f, 5.0f), gfx::Colors::Red, gfx::Colors::Blue);
    const gfx::Brush zeroGradBrush(zeroGrad);

    const cppui::text::FontDescriptor font = cppui::text::FontManager::Get().GetDefaultFont(12.0f);
    const cppui::text::TextLayout layout = cppui::text::TextLayoutEngine::Get().CreateLayout("Line1\nLine2", font, 100.0f, 100.0f);

    // Pop at depth 1 (no-op guard)
    dc.PopClip();
    dc.PopOpacity();

    dc.DrawRectangle(core::Rect(2.0f, 2.0f, 16.0f, 16.0f), gfx::Colors::Red);
    dc.DrawRoundedRectangle(core::Rect(4.0f, 4.0f, 16.0f, 16.0f), 4.0f, gfx::Colors::Green);
    dc.DrawRoundedRectangle(core::Rect(4.0f, 4.0f, 8.0f, 8.0f), 0.25f, gfx::Colors::Green);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(30.0f, 30.0f), gfx::Colors::Blue, 1.5f);
    dc.DrawLine(core::Point(0.0f, 5.0f), core::Point(20.0f, 5.0f), gfx::Colors::Red, 1.0f);
    dc.DrawLine(core::Point(5.0f, 0.0f), core::Point(5.0f, 20.0f), gfx::Colors::Green, 1.0f);
    dc.DrawEllipse(core::Rect(5.0f, 5.0f, 20.0f, 16.0f), gfx::Colors::Yellow, 1.0f);
    dc.FillEllipse(core::Rect(8.0f, 8.0f, 16.0f, 12.0f), core::Color(255, 0, 255, 180));
    dc.DrawPath(&triPath, gfx::Colors::Cyan, 1.0f);
    dc.FillPath(&triPath, &zeroGradBrush, gfx::Colors::Red, 0);
    gfx::LinearGradientBrush spanGrad(core::Point(8.0f, 8.0f), core::Point(18.0f, 18.0f), gfx::Colors::Red, gfx::Colors::Blue);
    const gfx::Brush spanGradBrush(spanGrad);
    dc.FillPath(&triPath, &spanGradBrush, gfx::Colors::Red, 0);
    dc.FillPath(&triPath, nullptr, core::Color(0, 255, 0, 255), 1);
    dc.DrawImage(&imgOpaque, core::Rect(2.0f, 2.0f, 12.0f, 12.0f), core::Rect(0.0f, 0.0f, 8.0f, 8.0f), 1.0f);
    dc.DrawImage(&imgAlpha, core::Rect(-2.0f, -2.0f, 16.0f, 16.0f), core::Rect(0.0f, 0.0f, 8.0f, 8.0f), 0.7f);
    dc.DrawImage(&imgMovedSrc, core::Rect(0.0f, 0.0f, 4.0f, 4.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 1.0f);
    dc.DrawImage(&imgOpaque, core::Rect(2000.0f, 2000.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 8.0f, 8.0f), 1.0f);
    dc.DrawText("Hi\n中", core::Point(2.0f, 2.0f), font, gfx::Colors::White);
    dc.DrawTextLayout(layout, core::Point(2.0f, 18.0f), gfx::Colors::White);

    // Zero-opacity culling branch for all primitives
    dc.PushOpacity(0.0f);
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
    dc.DrawRoundedRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 2.0f, gfx::Colors::Red);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(10.0f, 10.0f), gfx::Colors::Red, 1.0f);
    dc.DrawEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red, 1.0f);
    dc.FillEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
    dc.DrawPath(&triPath, gfx::Colors::Red, 1.0f);
    dc.FillPath(&triPath, gfx::Colors::Red, 0);
    dc.DrawImage(&imgOpaque, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 8.0f, 8.0f), 1.0f);
    dc.DrawText("culled", core::Point(0.0f, 0.0f), font, gfx::Colors::Red);
    dc.DrawTextLayout(layout, core::Point(0.0f, 0.0f), gfx::Colors::Red);
    dc.PopOpacity();

    // Disjoint clip -> empty intersection culling across all primitives
    dc.PushClip(core::Rect(500.0f, 500.0f, 10.0f, 10.0f));
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
    dc.DrawRoundedRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 2.0f, gfx::Colors::Red);
    dc.DrawLine(core::Point(0.0f, 5.0f), core::Point(10.0f, 5.0f), gfx::Colors::Red, 1.0f);
    dc.DrawLine(core::Point(5.0f, 0.0f), core::Point(5.0f, 10.0f), gfx::Colors::Red, 1.0f);
    dc.DrawEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red, 1.0f);
    dc.FillEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
    dc.FillPath(&triPath, gfx::Colors::Red, 0);
    dc.DrawImage(&imgOpaque, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 8.0f, 8.0f), 1.0f);
    dc.DrawText("culled", core::Point(0.0f, 0.0f), font, gfx::Colors::Red);
    dc.DrawTextLayout(layout, core::Point(0.0f, 0.0f), gfx::Colors::Red);
    dc.PopClip();

    // Overflow InlineStateStack (> 64 levels)
    for (std::int32_t i = 0; i < 68; ++i) {
        dc.PushClip(core::Rect(0.0f, 0.0f, 100.0f, 100.0f));
        dc.PushOpacity(0.99f);
    }
    dc.DrawRectangle(core::Rect(1.0f, 1.0f, 4.0f, 4.0f), gfx::Colors::White);
    for (std::int32_t i = 0; i < 68; ++i) {
        dc.PopOpacity();
        dc.PopClip();
    }

    // Unknown DrawOpType (default branch)
    dl.PushHeaderOnly(static_cast<ren::DrawOpType>(255));

    // Render with SoftwareRenderTarget at dpiScale = 1.0f and 2.0f
    ren::SoftwareRenderTarget swTarget;
    swTarget.Resize(64, 64);
    swTarget.Clear(gfx::Colors::Black);
    swTarget.SetDpiScale(1.0f);
    const ren::RenderStats stats1 = renderer.Render(dl, &swTarget);
    assert(stats1.renderedOps > 0 && stats1.culledOps > 0);
    swTarget.SetDpiScale(2.0f);
    const ren::RenderStats stats2 = renderer.Render(dl, &swTarget);
    assert(stats2.renderedOps > 0);

    // Render with NullBufferRenderTarget and non-positive DPI scale (hits fallback & !pixels guards)
    NullBufferRenderTarget nullTarget(64, 64, 0.0f);
    const ren::RenderStats statsNull = renderer.Render(dl, &nullTarget);
    assert(statsNull.totalOps == stats1.totalOps);

    // SoftwareRenderTarget direct edge cases (empty clip, out-of-bounds bbox culling, italic style, zero target)
    const ren::SoftwareRenderTarget& cSwTarget = swTarget;
    assert(cSwTarget.GetPixelBuffer() != nullptr);
    assert(!swTarget.GetPixelSpan().empty());
    assert(!cSwTarget.GetPixelSpan().empty());
    zeroTarget.FillRect(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
    zeroTarget.DrawText("z", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
    zeroTarget.DrawTextLayout(layout.GetNativeHandle(), core::Point(0.0f, 0.0f), gfx::Colors::White);
    swTarget.FillRect(core::Rect(0.0f, 0.0f, 0.0f, 10.0f), gfx::Colors::Red);
    swTarget.FillRect(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Color(255, 0, 0, 0));
    swTarget.FillRect(core::Rect(2.0f, 2.0f, 10.0f, 10.0f), core::Color(255, 0, 0, 128));
    swTarget.FillRect(core::Rect(500.0f, 500.0f, 10.0f, 10.0f), gfx::Colors::Red);
    swTarget.DrawText("", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
    swTarget.DrawText("abc", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, core::Color(0, 0, 0, 0));
    swTarget.DrawText("abc", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, core::Rect(500.0f, 500.0f, 10.0f, 10.0f));
    swTarget.DrawText("abc", core::Point(500.0f, 500.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
    swTarget.DrawText("A\n中文", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 700, 2, gfx::Colors::White, core::Rect(0.0f, 0.0f, 32.0f, 32.0f));
    swTarget.DrawTextLayout(nullptr, core::Point(0.0f, 0.0f), gfx::Colors::White);
    swTarget.DrawTextLayout(layout.GetNativeHandle(), core::Point(0.0f, 0.0f), core::Color(255, 255, 255, 0));
    swTarget.DrawTextLayout(layout.GetNativeHandle(), core::Point(0.0f, 0.0f), gfx::Colors::White, core::Rect(500.0f, 500.0f, 10.0f, 10.0f));
    swTarget.DrawTextLayout(layout.GetNativeHandle(), core::Point(500.0f, 500.0f), gfx::Colors::White);

    spanGrad.Release();

    // SoftwareRenderContext & SkiaRenderContext lifecycle (headless, hwnd = nullptr)
    ren::SoftwareRenderContext swCtx;
    [[maybe_unused]] const bool swOk = swCtx.Init(nullptr, 32, 32);
    assert(swOk);
    swCtx.Resize(32, 32); // same-size no-op
    swCtx.Resize(48, 36);
    assert(swCtx.BeginFrame() != nullptr);
    swCtx.EndFrame();
    swCtx.Destroy();

    ren::SkiaRenderContext skCtx;
    [[maybe_unused]] const bool skOk = skCtx.Init(nullptr, 32, 32);
    assert(skOk);
    skCtx.Resize(32, 32); // same-size no-op
    skCtx.Resize(48, 36);
    assert(skCtx.BeginFrame() != nullptr);
    skCtx.EndFrame();
    skCtx.Destroy();

    zeroGrad.Release();
    triPath.Release();
}

// =============================================================================
// 8. Text pipeline coverage tests
// =============================================================================

/// <summary>
/// Covers FontManager, BiDiAnalyzer, LineBreaker, TextShaper, TextLayout, TextLayoutEngine,
/// and DirectWriteTextEngine (on Windows) across alignment, wrapping, trimming, styles, and errors.
/// 涵蓋 FontManager、BiDiAnalyzer、LineBreaker、TextShaper、TextLayout、TextLayoutEngine 與 DirectWriteTextEngine。
/// </summary>
static auto TestTextPipelineCoverage() -> void {
    namespace core = cppui::core;
    namespace txt = cppui::text;
    compat::println("[Coverage] TestTextPipelineCoverage...");

    // FontManager error paths, lookups, ResolveFontFilePath, overrides & reset
    txt::FontManager& fm = txt::FontManager::Get();
    ExpectThrows<std::invalid_argument>([&]() -> void { fm.SetDefaultFontFamily(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { fm.SetDefaultChineseFontFamily(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { fm.SetDefaultMonospaceFontFamily(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { (void)fm.RegisterFontFile(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { (void)fm.RegisterFontFile("nonexistent_cppui_font_xyz.ttf"); });
    ExpectThrows<std::invalid_argument>([&]() -> void { (void)fm.RegisterFontFromMemory({}, "EmptyFont"); });
    const std::array<std::uint8_t, 4> dummyFontBytes = {{ 0, 1, 2, 3 }};
    ExpectThrows<std::invalid_argument>([&]() -> void {
        (void)fm.RegisterFontFromMemory(compat::span<const std::uint8_t>(dummyFontBytes.data(), dummyFontBytes.size()), "");
    });
    [[maybe_unused]] const bool memRegOk = fm.RegisterFontFromMemory(
        compat::span<const std::uint8_t>(dummyFontBytes.data(), dummyFontBytes.size()),
        "CppUICovMemFont"
    );
    (void)memRegOk;
    [[maybe_unused]] const bool hasEmpty = fm.HasFontFamily("");
    [[maybe_unused]] const bool hasMissing = fm.HasFontFamily("CppUI_NonExistent_FontFamily_XYZ");
    assert(!hasEmpty && !hasMissing);
    (void)fm.GetRegisteredFontFamilies();
    (void)fm.ResolveFontFilePath("");
    (void)fm.ResolveFontFilePath("PMingLiU");
    (void)fm.ResolveFontFilePath("Microsoft JhengHei");
    (void)fm.ResolveFontFilePath("Noto Sans CJK TC");
    (void)fm.ResolveFontFilePath("WenQuanYi Micro Hei");
    (void)fm.ResolveFontFilePath("UnknownFontFamilyXYZ");

    fm.SetDefaultFontFamily("Segoe UI");
    fm.SetDefaultChineseFontFamily("Microsoft JhengHei UI");
    fm.SetDefaultMonospaceFontFamily("Consolas");
    assert(fm.GetDefaultFont(14.0f).GetFamily() == "Segoe UI");
    assert(fm.GetDefaultChineseFont(14.0f).GetFamily() == "Microsoft JhengHei UI");
    assert(fm.GetDefaultMonospaceFont(14.0f).GetFamily() == "Consolas");
    fm.ResetDefaultFonts();

    // Register an existing system font path if ResolveFontFilePath found one (Windows safe, deterministic)
    const std::string resolvedFont = fm.ResolveFontFilePath("Microsoft JhengHei");
    if (!resolvedFont.empty()) {
        (void)fm.RegisterFontFile(resolvedFont, "CppUICovFontAlias");
        (void)fm.RegisterFontFile(resolvedFont, "");
        assert(fm.ResolveFontFilePath("CppUICovFontAlias") == resolvedFont);
    }

    // BiDiAnalyzer: empty, Hebrew, Arabic, Arabic presentation forms, CJK, Hiragana, Hangul, Greek/Cyrillic
    const txt::BiDiAnalyzer bidi;
    assert(bidi.Analyze("").empty());
    assert(bidi.DetectBaseDirection("") == txt::BiDiDirection::LeftToRight);
    assert(!bidi.Analyze("\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D").empty());              // Hebrew
    assert(!bidi.Analyze("\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7").empty());      // Arabic
    assert(!bidi.Analyze("\xEF\xBA\x8D\xEF\xBA\x8E").empty());                      // Arabic Presentation Forms
    assert(!bidi.Analyze("\xE4\xB8\xAD\xE6\x96\x87").empty());                      // CJK Unified
    assert(!bidi.Analyze("\xE3\x90\x80").empty());                                  // CJK Ext A
    assert(!bidi.Analyze("\xE3\x81\x82").empty());                                  // Hiragana
    assert(!bidi.Analyze("\xED\x95\x9C").empty());                                  // Hangul
    assert(!bidi.Analyze("\xCE\x91\xD0\x90").empty());                              // Greek & Cyrillic
    assert(bidi.DetectBaseDirection("Hello") == txt::BiDiDirection::LeftToRight);
    assert(bidi.DetectBaseDirection("\xD9\x85\xD8\xB1\xD8\xAD") == txt::BiDiDirection::RightToLeft);
    assert(bidi.DetectBaseDirection("Hi \xD9\x85\xD8\xB1") == txt::BiDiDirection::Mixed);
    assert(!bidi.Analyze("Hi \xD9\x85\xD8\xB1", txt::BiDiDirection::RightToLeft).empty());

    // FontDescriptor mutators & immutable With* helpers (Font.hpp coverage)
    txt::FontDescriptor descMut("Segoe UI", 12.0f);
    descMut.SetStretch(txt::FontStretch::Condensed);
    const txt::FontDescriptor descSized = descMut.WithSize(16.0f);
    const txt::FontDescriptor descWeighted = descSized.WithWeight(txt::FontWeight::Bold);
    const txt::FontDescriptor descStyled = descWeighted.WithStyle(txt::FontStyle::Italic);
    assert(descStyled.GetStretch() == txt::FontStretch::Condensed);
    assert(descStyled.GetSize() == 16.0f);
    assert(descStyled.GetWeight() == txt::FontWeight::Bold);
    assert(descStyled.GetStyle() == txt::FontStyle::Italic);

    // FallbackFontHelper direct coverage (all UTF-8 lengths, truncated/invalid bytes, all fullwidth ranges)
    [[maybe_unused]] const txt::FallbackFontMetrics fmTiny = txt::FallbackFontHelper::ComputeMetrics(4.0f);
    [[maybe_unused]] const txt::FallbackFontMetrics fmStd = txt::FallbackFontHelper::ComputeMetrics(14.0f);
    [[maybe_unused]] const txt::FallbackFontMetrics fmBig = txt::FallbackFontHelper::ComputeMetrics(24.0f);
    assert(fmTiny.lineHeight >= fmTiny.charHeight);
    assert(fmStd.scale == 1 && fmBig.scale >= 2);
    std::size_t consumed = 0;
    assert(txt::FallbackFontHelper::DecodeUtf8(nullptr, 5, consumed) == 0 && consumed == 0);
    assert(txt::FallbackFontHelper::DecodeUtf8("a", 0, consumed) == 0 && consumed == 0);
    assert(txt::FallbackFontHelper::DecodeUtf8("A", 1, consumed) == 'A' && consumed == 1);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xC3\xA9", 2, consumed) == 0x00E9U && consumed == 2);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xC3", 1, consumed) == 0xC3U && consumed == 1);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xE4\xB8\xAD", 3, consumed) == 0x4E2DU && consumed == 3);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xE4\xB8", 2, consumed) == 0xE4U && consumed == 1);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xF0\xA0\x80\x80", 4, consumed) == 0x20000U && consumed == 4);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xF0\xA0\x80", 3, consumed) == 0xF0U && consumed == 1);
    assert(txt::FallbackFontHelper::DecodeUtf8("\xFF", 1, consumed) == 0xFFU && consumed == 1);

    assert(txt::FallbackFontHelper::IsFullwidth(0x4E00U));
    assert(txt::FallbackFontHelper::IsFullwidth(0x3400U));
    assert(txt::FallbackFontHelper::IsFullwidth(0x20000U));
    assert(txt::FallbackFontHelper::IsFullwidth(0x3001U));
    assert(txt::FallbackFontHelper::IsFullwidth(0x3042U));
    assert(txt::FallbackFontHelper::IsFullwidth(0xAC00U));
    assert(txt::FallbackFontHelper::IsFullwidth(0xFF01U));
    assert(!txt::FallbackFontHelper::IsFullwidth('A'));
    assert(!txt::FallbackFontHelper::IsFullwidth(0x100000U));
    [[maybe_unused]] const float advFull = txt::FallbackFontHelper::ComputeCharAdvance(0x4E00U, fmStd);
    [[maybe_unused]] const float advHalf = txt::FallbackFontHelper::ComputeCharAdvance('A', fmStd);
    assert(advFull > advHalf);

    // TextLayout::Impl pure-C++ fallback hit-testing & width measurement (nativeLayout == nullptr)
    {
        txt::TextLayout::Impl fbEmpty;
        fbEmpty.font = descMut;
        const txt::TextHitTestResult emptyPt = fbEmpty.HitTestPoint(core::Point(5.0f, 5.0f));
        const core::Rect emptyPos = fbEmpty.HitTestTextPosition(0);
        assert(!emptyPt.isInside && emptyPos.width > 0.0f);

        txt::TextLayout::Impl fbImpl;
        fbImpl.font = txt::FontDescriptor("Segoe UI", 14.0f);
        fbImpl.text = "Hello\n\xE4\xB8\xAD\xE6\x96\x87";
        txt::TextLine line0;
        line0.startIndex = 0;
        line0.length = 5;
        line0.bounds = core::Rect(10.0f, 0.0f, 40.0f, 18.0f);
        line0.baseline = 11.0f;
        txt::TextLine line1;
        line1.startIndex = 6;
        line1.length = 6;
        line1.bounds = core::Rect(10.0f, 18.0f, 32.0f, 18.0f);
        line1.baseline = 11.0f;
        fbImpl.lines.push_back(line0);
        fbImpl.lines.push_back(line1);

        [[maybe_unused]] const float wSub = txt::TextLayout::Impl::MeasureWidthRange(fbImpl.text, 0, 100, fmStd);
        [[maybe_unused]] const float wZero = txt::TextLayout::Impl::MeasureWidthRange(fbImpl.text, 2, 2, fmStd);
        assert(wSub > 0.0f && wZero == 0.0f);

        [[maybe_unused]] const txt::TextHitTestResult hitLeftIn = fbImpl.HitTestPoint(core::Point(5.0f, 5.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitAbove = fbImpl.HitTestPoint(core::Point(5.0f, -5.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitFirstHalf = fbImpl.HitTestPoint(core::Point(12.0f, 5.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitMid = fbImpl.HitTestPoint(core::Point(30.0f, 5.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitRightOut = fbImpl.HitTestPoint(core::Point(80.0f, 5.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitBelow = fbImpl.HitTestPoint(core::Point(20.0f, 50.0f));
        [[maybe_unused]] const txt::TextHitTestResult hitCjk = fbImpl.HitTestPoint(core::Point(20.0f, 22.0f));
        assert(hitLeftIn.isInside && !hitAbove.isInside && hitFirstHalf.textPosition == 0);
        assert(hitMid.textPosition > 0 && !hitRightOut.isInside && !hitBelow.isInside && hitCjk.textPosition >= 6);

        [[maybe_unused]] const core::Rect pos0 = fbImpl.HitTestTextPosition(0);
        [[maybe_unused]] const core::Rect pos3 = fbImpl.HitTestTextPosition(3);
        [[maybe_unused]] const core::Rect pos9 = fbImpl.HitTestTextPosition(9);
        [[maybe_unused]] const core::Rect posEnd = fbImpl.HitTestTextPosition(99);
        assert(pos3.x > pos0.x && pos9.y >= 18.0f && posEnd.y >= 18.0f);
    }

    // LineBreaker: empty, CRLF, tab, all ASCII & CJK line-start/line-end prohibited punctuation, Ext A/B, Kana, Hangul
    const txt::LineBreaker lb;
    assert(lb.FindBreaks("").empty());
    assert(!lb.FindBreaks("a,b.c!d?e:f;g)h]i}j>k(l[m{n<o\r\np\nq r\ts").empty());
    assert(!lb.FindBreaks(
        "\xE3\x80\x8C\xE4\xB8\xAD\xE3\x80\x81\xE4\xB8\xAD\xE3\x80\x82\xE4\xB8\xAD\xEF\xBC\x8C\xE4\xB8\xAD\xEF\xBC\x8E"
        "\xE4\xB8\xAD\xEF\xBC\x81\xE4\xB8\xAD\xEF\xBC\x9F\xE4\xB8\xAD\xEF\xBC\x9A\xE4\xB8\xAD\xEF\xBC\x9B"
        "\xE4\xB8\xAD\xE3\x80\x8D\xE4\xB8\xAD\xE3\x80\x8F\xE4\xB8\xAD\xE3\x80\x91\xE4\xB8\xAD\xEF\xBC\x89"
        "(\xE4\xB8\xAD[\xE4\xB8\xAD{\xE4\xB8\xAD<\xE4\xB8\xAD\xE3\x80\x8E\xE4\xB8\xAD\xE3\x80\x90\xE4\xB8\xAD\xEF\xBC\x88"
        "\xE3\x90\x80\xF0\xA0\x80\x80\xE3\x81\x82\xED\x95\x9C" "A"
    ).empty());

    // TextShaper: empty, Latin, CJK, RTL, italic/oblique
    const txt::TextShaper shaper;
    const txt::FontDescriptor fReg = fm.GetDefaultFont(14.0f);
    const txt::FontDescriptor fItalic(fReg.GetFamily(), 14.0f, txt::FontWeight::Regular, txt::FontStyle::Italic);
    const txt::FontDescriptor fOblique(fReg.GetFamily(), 14.0f, txt::FontWeight::Bold, txt::FontStyle::Oblique);
    assert(shaper.Shape("", fReg).empty());
    assert(!shaper.Shape("Hello \xE4\xB8\xAD\xE6\x96\x87", fItalic).empty());
    assert(!shaper.Shape("Test", fOblique).empty());

    // TextLayout empty copy/move/getters
    txt::TextLayout emptyLayout;
    txt::TextLayout emptyCopy(emptyLayout);
    emptyCopy = emptyLayout;
    assert(emptyCopy.GetLineCount() == 0);
    assert(emptyCopy.GetLines().empty());
    assert(emptyCopy.GetText().empty());
    (void)emptyCopy.GetFont();
    assert(emptyCopy.GetNativeHandle() == nullptr);
    (void)emptyCopy.HitTestPoint(core::Point(0.0f, 0.0f));
    (void)emptyCopy.HitTestTextPosition(0);

    // TextLayoutEngine: all alignments, wrappings, trimmings, empty, multi-line, RTL, CJK
    const txt::TextLayoutEngine& engine = txt::TextLayoutEngine::Get();
    assert(engine.MeasureText("", fReg).height > 0.0f);
    const txt::TextLayout emptyCreated = engine.CreateLayout("", fReg, 100.0f, 50.0f);
    (void)emptyCreated;

    for (const txt::TextAlignment align : {
             txt::TextAlignment::Left,
             txt::TextAlignment::Center,
             txt::TextAlignment::Right,
             txt::TextAlignment::Justify }) {
        const txt::TextLayout l = engine.CreateLayout(
            "Hello world\n\xE4\xB8\xAD\xE6\x96\x87 \xD9\x85\xD8\xB1",
            fReg, 80.0f, 200.0f, align, txt::TextWrapping::CharacterWrap, txt::TextTrimming::WordEllipsis);
        assert(l.GetLineCount() >= 1);
        assert(!l.GetText().empty());
        assert(l.GetFont().GetSize() == 14.0f);
        (void)l.HitTestPoint(core::Point(-5.0f, 2.0f));
        (void)l.HitTestPoint(core::Point(20.0f, 5.0f));
        (void)l.HitTestPoint(core::Point(200.0f, 200.0f));
        (void)l.HitTestTextPosition(0);
        (void)l.HitTestTextPosition(5);
        (void)l.HitTestTextPosition(999);
    }

    const txt::TextLayout noWrap = engine.CreateLayout(
        "Long unbroken text for trimming test", fItalic, 40.0f, 30.0f,
        txt::TextAlignment::Left, txt::TextWrapping::NoWrap, txt::TextTrimming::CharacterEllipsis);
    assert(noWrap.GetLineCount() >= 1);
    txt::TextLayout assignedLayout;
    assignedLayout = noWrap;
    assert(assignedLayout.GetLineCount() == noWrap.GetLineCount());

    // >16 lines to trigger DirectWrite ERROR_INSUFFICIENT_BUFFER dynamic resize in TextLayoutEngine
    std::string manyLines;
    for (std::int32_t i = 0; i < 20; ++i) {
        if (i > 0) {
            manyLines.push_back('\n');
        }
        manyLines.append("Line ");
        manyLines.append(std::to_string(i));
    }
    const txt::TextLayout tallLayout = engine.CreateLayout(manyLines, fReg, 200.0f, 800.0f);
    assert(tallLayout.GetLineCount() >= 20);

#ifdef _WIN32
    // DirectWriteTextEngine edge cases
    [[maybe_unused]] const std::wstring emptyWide = txt::DirectWriteTextEngine::Utf8ToUtf16("");
    [[maybe_unused]] const std::string emptyUtf8 = txt::DirectWriteTextEngine::Utf16ToUtf8(compat::span<const wchar_t>());
    assert(emptyWide.empty() && emptyUtf8.empty());
    const std::wstring wide = txt::DirectWriteTextEngine::Utf8ToUtf16("Hello \xE4\xB8\xAD\xE6\x96\x87");
    const std::string backUtf8 = txt::DirectWriteTextEngine::Utf16ToUtf8(compat::span<const wchar_t>(wide.data(), wide.size()));
    assert(backUtf8 == "Hello \xE4\xB8\xAD\xE6\x96\x87");

    txt::DirectWriteTextEngine& dwrite = txt::DirectWriteTextEngine::Get();
    (void)dwrite.GetFontMetrics(fItalic);
    (void)dwrite.GetFontMetrics(fOblique);
    (void)dwrite.GetFontMetrics(txt::FontDescriptor("CppUI_NoSuchFont_XYZ_123", 14.0f));
    IDWriteTextLayout* const dwEmptyLayout = dwrite.CreateNativeTextLayout(
        "", fReg, 0.0f, 0.0f,
        txt::TextAlignment::Left, txt::TextWrapping::NoWrap, txt::TextTrimming::None);
    if (dwEmptyLayout != nullptr) {
        dwEmptyLayout->Release();
    }
    IDWriteTextLayout* const dwLayout = dwrite.CreateNativeTextLayout(
        "DirectWrite test", fOblique, 120.0f, 60.0f,
        txt::TextAlignment::Justify, txt::TextWrapping::CharacterWrap, txt::TextTrimming::CharacterEllipsis);
    if (dwLayout != nullptr) {
        dwLayout->Release();
    }
#endif
}

// =============================================================================
// 9. Wave 3 targeted branch coverage tests (fallback text, DirtyRect, Geometry, etc.)
// =============================================================================

/// <summary>
/// Exercises forced pure-C++ fallback text layout and rendering seams, DirtyRectTracker,
/// Color HSL helpers, Bitmap/Convolution/PixelOps edge cases, DisplayListRenderer short-circuits,
/// FontManager/BiDiAnalyzer/TextLayout moved-from guards, and GraphicsResourcePool edge paths.
/// 測試純 C++ 備援文字排版與渲染測試接縫、DirtyRectTracker、色彩 HSL、點陣圖與卷積邊界、
/// DisplayListRenderer 短路分支以及字型/雙向分析/資源池邊界。
/// </summary>
static auto TestWave3ExtraCoverage() -> void {
    namespace core = cppui::core;
    namespace diag = cppui::diagnostics;
    namespace gfx = cppui::graphics;
    namespace ren = cppui::rendering;
    namespace txt = cppui::text;
    compat::println("[Coverage] TestWave3ExtraCoverage...");

    // --- 1. Color::GetHue() / GetSaturation() (Geometry.hpp) ---
    {
        const core::Color gray(128, 128, 128, 255);
        const core::Color red(255, 0, 0, 255);
        const core::Color crimsonWrap(255, 0, 128, 255); // rf == maxVal, gf < bf -> +360 wrap
        const core::Color green(0, 255, 0, 255);
        const core::Color blue(0, 0, 255, 255);
        const core::Color darkChroma(60, 20, 10, 255);   // lightness <= 0.5f
        const core::Color lightChroma(240, 200, 220, 255); // lightness > 0.5f

        assert(gray.GetHue() == 0.0f && gray.GetSaturation() == 0.0f);
        assert(red.GetHue() == 0.0f && red.GetSaturation() > 0.9f);
        assert(crimsonWrap.GetHue() > 300.0f && crimsonWrap.GetHue() < 360.0f);
        assert(green.GetHue() > 119.0f && green.GetHue() < 121.0f);
        assert(blue.GetHue() > 239.0f && blue.GetHue() < 241.0f);
        assert(darkChroma.GetSaturation() > 0.0f);
        assert(lightChroma.GetSaturation() > 0.0f);
        (void)gray.GetHue();
        (void)gray.GetSaturation();
        (void)red.GetHue();
        (void)red.GetSaturation();
        (void)crimsonWrap.GetHue();
        (void)green.GetHue();
        (void)blue.GetHue();
        (void)darkChroma.GetSaturation();
        (void)lightChroma.GetSaturation();
    }

    // --- 2. TextLayout moved-from null m_impl guards (TextLayout.cpp) ---
    {
        txt::TextLayout srcLayout;
        txt::TextLayout dstLayout(std::move(srcLayout));
        (void)dstLayout;
        [[maybe_unused]] const core::Size movedSize = srcLayout.GetSize();
        [[maybe_unused]] const std::size_t movedLineCount = srcLayout.GetLineCount();
        [[maybe_unused]] const compat::span<const txt::TextLine> movedLines = srcLayout.GetLines();
        [[maybe_unused]] const txt::TextHitTestResult movedHitPt = srcLayout.HitTestPoint(core::Point(0.0f, 0.0f));
        [[maybe_unused]] const core::Rect movedHitPos = srcLayout.HitTestTextPosition(0);
        [[maybe_unused]] const compat::string_view movedText = srcLayout.GetText();
        [[maybe_unused]] const txt::FontDescriptor& movedFont = srcLayout.GetFont();
        [[maybe_unused]] const void* const movedNative = srcLayout.GetNativeHandle();
        assert(movedSize.width == 0.0f);
        assert(movedLineCount == 0);
        assert(movedLines.empty());
        assert(movedHitPt.textPosition == 0);
        assert(movedHitPos.width == 0.0f);
        assert(movedText.empty());
        assert(movedFont.GetFamily() == txt::FontDescriptor().GetFamily());
        assert(movedNative == nullptr);
    }

    // --- 3. Forced pure-C++ fallback text layout (TextLayoutEngine.cpp + TextLayoutImpl.hpp) ---
    {
        txt::detail::ScopedForceFallbackTextLayout guard(true);
        const txt::TextLayoutEngine& engine = txt::TextLayoutEngine::Get();
        const txt::FontDescriptor font("Segoe UI", 14.0f);

        // Empty text
        const txt::TextLayout emptyFb = engine.CreateLayout("", font, 100.0f, 100.0f);
        [[maybe_unused]] const txt::TextHitTestResult emptyFbPt = emptyFb.HitTestPoint(core::Point(5.0f, 5.0f));
        [[maybe_unused]] const core::Rect emptyFbPos = emptyFb.HitTestTextPosition(0);
        assert(emptyFb.GetLineCount() == 1);
        assert(!emptyFbPt.isInside);
        assert(emptyFbPos.width > 0.0f);

        // Left, Center, Right, Justify with wrapping & narrow maxWidth
        const std::string mixed = "Hello World\n\xE4\xB8\xAD\xE6\x96\x87\xC3\xA9" "ABC";
        for (const txt::TextAlignment align : {
                 txt::TextAlignment::Left,
                 txt::TextAlignment::Center,
                 txt::TextAlignment::Right,
                 txt::TextAlignment::Justify }) {
            const txt::TextLayout l = engine.CreateLayout(
                mixed, font, 40.0f, 200.0f, align, txt::TextWrapping::WordWrap, txt::TextTrimming::None);
            assert(l.GetLineCount() >= 2);
            (void)l.HitTestPoint(core::Point(-2.0f, -5.0f));
            (void)l.HitTestPoint(core::Point(-2.0f, 4.0f));
            (void)l.HitTestPoint(core::Point(5.0f, 4.0f));
            (void)l.HitTestPoint(core::Point(200.0f, 4.0f));
            (void)l.HitTestPoint(core::Point(10.0f, 500.0f));
            (void)l.HitTestTextPosition(0);
            (void)l.HitTestTextPosition(3);
            (void)l.HitTestTextPosition(999);
        }

        // NoWrap, maxWidth <= 0, maxWidth >= 1e8f, and narrower-than-one-glyph maxWidth
        const txt::TextLayout noWrapFb = engine.CreateLayout(
            "One\nTwo", font, 20.0f, 100.0f,
            txt::TextAlignment::Center, txt::TextWrapping::NoWrap, txt::TextTrimming::None);
        const txt::TextLayout zeroMaxW = engine.CreateLayout(
            "ZeroMaxW", font, 0.0f, 100.0f,
            txt::TextAlignment::Right, txt::TextWrapping::WordWrap, txt::TextTrimming::None);
        const txt::TextLayout hugeMaxW = engine.CreateLayout(
            "HugeMaxW", font, 1e9f, 100.0f,
            txt::TextAlignment::Center, txt::TextWrapping::WordWrap, txt::TextTrimming::None);
        const txt::TextLayout tinyMaxW = engine.CreateLayout(
            "XY\xE4\xB8\xAD", font, 1.0f, 200.0f,
            txt::TextAlignment::Left, txt::TextWrapping::CharacterWrap, txt::TextTrimming::None);
        assert(noWrapFb.GetLineCount() == 2);
        assert(zeroMaxW.GetLineCount() == 1);
        assert(hugeMaxW.GetLineCount() == 1);
        assert(tinyMaxW.GetLineCount() >= 3);
    }

    // --- 4. Forced pure-C++ fallback text rendering (SoftwareRenderContext.cpp) ---
    {
        ren::detail::ScopedForceFallbackTextRender renderGuard(true);
        ren::SoftwareRenderTarget sw;
        sw.Resize(64, 64);
        sw.Clear(gfx::Colors::Black);

        // ASCII (scale 1 & scale >= 2), newlines, fullwidth CJK, non-ASCII non-fullwidth ('é'), alpha blending
        const core::Color semiWhite(255, 255, 255, 180);
        const core::Rect innerClip(10.0f, 10.0f, 36.0f, 36.0f);
        sw.DrawText("Ab\n\xE4\xB8\xAD\xC3\xA9", core::Point(12.0f, 12.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
        sw.DrawText("Z", core::Point(14.0f, 14.0f), "Segoe UI", 24.0f, 700, 0, semiWhite);

        // Clipping on top/left/bottom/right edges for ASCII 8x8 glyphs and CJK fullwidth boxes
        sw.DrawText("Hi", core::Point(6.0f, 6.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::Red, innerClip);
        sw.DrawText("Hi", core::Point(42.0f, 42.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::Green, innerClip);
        sw.DrawText("\xE4\xB8\xAD", core::Point(4.0f, 4.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::Blue, innerClip);
        sw.DrawText("\xE4\xB8\xAD", core::Point(38.0f, 38.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::Yellow, innerClip);

        // DrawTextLayout fallback via TextLayout::Impl (tall line yOffset, clamped len, out-of-range startIndex)
        txt::TextLayout::Impl impl;
        impl.font = txt::FontDescriptor("Segoe UI", 12.0f);
        impl.text = "Hello\n\xE4\xB8\xAD\xE6\x96\x87";
        txt::TextLine l0;
        l0.startIndex = 0;
        l0.length = 5;
        l0.bounds = core::Rect(2.0f, 2.0f, 50.0f, 28.0f); // taller than charHeight -> exercises yOffset
        txt::TextLine l1;
        l1.startIndex = 6;
        l1.length = 100; // clamped against text.size() - startIndex
        l1.bounds = core::Rect(2.0f, 32.0f, 50.0f, 10.0f); // <= charHeight
        txt::TextLine l2;
        l2.startIndex = 999; // >= text.size() -> skipped
        l2.length = 2;
        l2.bounds = core::Rect(2.0f, 48.0f, 20.0f, 12.0f);
        impl.lines.push_back(l0);
        impl.lines.push_back(l1);
        impl.lines.push_back(l2);

        sw.DrawTextLayout(&impl, core::Point(0.0f, 0.0f), gfx::Colors::White, core::Rect(0.0f, 0.0f, 64.0f, 64.0f));
        sw.DrawTextLayout(&impl, core::Point(0.0f, 0.0f), gfx::Colors::White);
    }

    // --- 5. DirtyRectTracker (DirtyRectTracker.cpp) ---
    {
        diag::DirtyRectTracker& tracker = diag::DirtyRectTracker::Get();
        const diag::DiagnosticsOptions savedOpts = tracker.GetOptions();
        tracker.Preallocate(16);

        diag::DiagnosticsOptions opts = savedOpts;
        opts.enableDirtyRectOverlay = true;
        opts.showFpsCounter = true;
        opts.overlayDurationMs = 5000;
        tracker.SetOptions(opts);
        tracker.ClearDirtyRects();

        // Zero/negative dimension guards
        tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 0.0f, 10.0f));
        tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 10.0f, 0.0f));
        assert(tracker.GetDirtyRectCount() == 0);

        // Single rect merge
        tracker.RecordDirtyRect(core::Rect(10.0f, 10.0f, 20.0f, 20.0f));
        [[maybe_unused]] const std::size_t m1 = tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 100.0f, 100.0f)).size();
        assert(m1 == 1);
        // Empty viewport pass-through
        [[maybe_unused]] const std::size_t m2 = tracker.MergeDirtyRects(core::Rect()).size();
        assert(m2 == 1);
        // Outside viewport + non-overlapping on X and Y + overlapping coalesce
        tracker.RecordDirtyRect(core::Rect(200.0f, 200.0f, 10.0f, 10.0f)); // clipped empty
        tracker.RecordDirtyRect(core::Rect(15.0f, 15.0f, 25.0f, 25.0f));   // overlaps first
        tracker.RecordDirtyRect(core::Rect(10.0f, 60.0f, 15.0f, 15.0f));   // same X, disjoint Y
        tracker.RecordDirtyRect(core::Rect(60.0f, 10.0f, 15.0f, 15.0f));   // disjoint X, same Y
        [[maybe_unused]] const std::size_t m3 = tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 100.0f, 100.0f)).size();
        assert(m3 >= 2);
        assert(!tracker.GetMergedDirtyRects().empty());

        tracker.UpdateFps(0.0f);
        tracker.UpdateFps(-0.1f);
        tracker.UpdateFps(0.6f);
        assert(tracker.GetCurrentFps() > 0.0f);

        ren::DisplayList dl;
        ren::DrawingContext dc(dl);
        tracker.RenderOverlay(dc, 0.0f, 100.0f);
        tracker.RenderOverlay(dc, 100.0f, 0.0f);
        tracker.RenderOverlay(dc, 320.0f, 240.0f);

        // overlayDurationMs == 0 triggers pruning branch
        opts.overlayDurationMs = 0;
        tracker.SetOptions(opts);
        tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
        tracker.RenderOverlay(dc, 320.0f, 240.0f);

        // Disabled overlay clears existing rects and rejects new ones
        opts.enableDirtyRectOverlay = false;
        opts.showFpsCounter = false;
        tracker.SetOptions(opts);
        tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
        assert(tracker.GetDirtyRectCount() == 0);
        tracker.RenderOverlay(dc, 320.0f, 240.0f);

        tracker.ClearDirtyRects();
        tracker.SetOptions(savedOpts);
    }

    // --- 6. FontManager Chinese/alias lookups & relative filename registration ---
    {
        txt::FontManager& fm = txt::FontManager::Get();
        const std::vector<compat::string_view> aliases = {
            "MingLiU",
            "\xE6\x96\xB0\xE7\xB4\xB0\xE6\x98\x8E\xE9\xAB\x94",         // 新細明體
            "\xE7\xB4\xB0\xE6\x98\x8E\xE9\xAB\x94",                     // 細明體
            "Microsoft JhengHei UI",
            "\xE5\xBE\xAE\xE8\xBB\x9F\xE6\xAD\xA3\xE9\xBB\x91\xE9\xAB\x94", // 微軟正黑體
            "Noto Sans CJK",
            "Noto Sans",
            "Noto Serif CJK TC",
            "\xE6\x96\x87\xE6\xB3\x89\xE9\xA9\x9B\xE5\xBE\xAE\xE7\xB1\xB3\xE9\xBB\x91", // 文泉驛微米黑
            "\xE6\x96\x87\xE6\xB3\x89\xE9\xA9\xBF\xE5\xBE\xAE\xE7\xB1\xB3\xE9\xBB\x91"  // 文泉驿微米黑
        };
        for (const compat::string_view alias : aliases) {
            (void)fm.ResolveFontFilePath(alias);
        }
        // Empty familyName after registration (hits registeredFiles fallback predicate)
        (void)fm.ResolveFontFilePath("");
        // Relative file in cwd without slash/extension (covers sep==npos & dot==npos in RegisterFontFile)
        TempFileGuard tmp;
        const compat::filesystem::path relFontPath = compat::filesystem::path("cppui_cov_dummy_font_noext");
        {
            std::ofstream out(relFontPath, std::ios::binary);
            if (out.is_open()) {
                const char zero = '\0';
                out.write(&zero, 1);
            }
        }
        (void)tmp.Track(relFontPath);
        if (compat::filesystem::exists(relFontPath)) {
            (void)fm.RegisterFontFile("cppui_cov_dummy_font_noext", "");
        }
    }

    // --- 7. BiDiAnalyzer extra ranges (Arabic Presentation Form A & Extended Latin) ---
    {
        const txt::BiDiAnalyzer bidi;
        assert(bidi.DetectBaseDirection("\xEF\xAD\x90") == txt::BiDiDirection::RightToLeft); // U+FB50
        assert(bidi.DetectBaseDirection("\xC3\xA9") == txt::BiDiDirection::LeftToRight);     // U+00E9
        assert(!bidi.Analyze("\xC3\xA9\xEF\xAD\x90\xC3\xA9").empty());
    }

    // --- 8. Bitmap validation & Auto-extension edge cases ---
    {
        ExpectThrows<std::invalid_argument>([]() -> void {
            const gfx::Bitmap bad(0, 10);
            (void)bad;
        });
        ExpectThrows<std::invalid_argument>([]() -> void {
            const gfx::Bitmap bad(10, 0);
            (void)bad;
        });
        ExpectThrows<std::invalid_argument>([]() -> void {
            const gfx::Bitmap bad(gfx::Bitmap::MAX_DIMENSION + 1U, 1U);
            (void)bad;
        });
        ExpectThrows<std::invalid_argument>([]() -> void {
            const std::array<std::uint32_t, 2> tiny = {{ 0U, 0U }};
            const gfx::Bitmap bad(4, 4, compat::span<const std::uint32_t>(tiny.data(), tiny.size()));
            (void)bad;
        });

        const gfx::Bitmap bmp(4, 4);
        TempFileGuard tmp;
        const compat::filesystem::path tempDir = compat::filesystem::temp_directory_path();
        assert(!bmp.Save(tmp.Track(tempDir / "dir.with.dot/noext"), gfx::ImageFormat::Auto));
        assert(!bmp.Save("dir.with.dot\\noext", gfx::ImageFormat::Auto));
        assert(!bmp.Save(".bmp", gfx::ImageFormat::Auto));
        assert(!bmp.Save("file.", gfx::ImageFormat::Auto));
        assert(!bmp.Save("dir/.bmp", gfx::ImageFormat::Auto));
        assert(!bmp.Save(tmp.Track(tempDir / "cppui_cov.JPEG"), gfx::ImageFormat::Auto));
        assert(!bmp.Save(tmp.Track(tempDir / "cppui_cov.HEIF"), gfx::ImageFormat::Auto));
        assert(!bmp.Save(tmp.Track(tempDir / "cppui_cov.TIFF"), gfx::ImageFormat::Auto));
        [[maybe_unused]] const bool savedUpperBmp = bmp.Save(tmp.Track(tempDir / "cppui_cov.BMP"), gfx::ImageFormat::Auto);
        assert(savedUpperBmp);
    }

    // --- 9. Convolution, ImageFilters & PixelOps extra parallel/even branches ---
    {
        const gfx::Bitmap src = MakePatternBitmap(12, 12);
        const gfx::Bitmap row1 = MakePatternBitmap(12, 1);
        gfx::Bitmap dst1(12, 1);
        const gfx::ParallelOptions parOneThread = gfx::ParallelOptions::Parallel(1, 0);
        const gfx::ParallelOptions parTwoThreads = gfx::ParallelOptions::Parallel(2, 0);
        const gfx::SeparableKernel box = gfx::ConvolutionEngine::CreateBoxKernel(1);
        gfx::ConvolutionEngine::ConvolveSeparable(row1, dst1, box, gfx::BorderMode::Replicate, parTwoThreads);
        gfx::ConvolutionEngine::ConvolveSeparable(row1, dst1, box, gfx::BorderMode::Replicate, parOneThread);

        // Even motion blur length (length % 2 == 0)
        gfx::Bitmap mot = src;
        gfx::ImageFilters::MotionBlur(mot, 4, 30.0f);

        // Radial gradient bitmap for Canny to hit all 4 gradient sectors & angle wrap
        gfx::Bitmap radial(24, 24);
        for (std::uint32_t y = 0; y < 24; ++y) {
            for (std::uint32_t x = 0; x < 24; ++x) {
                const float dx = static_cast<float>(x) - 11.5f;
                const float dy = static_cast<float>(y) - 11.5f;
                const float dist = std::sqrt(dx * dx + dy * dy);
                const std::uint8_t v = (dist < 7.0f) ? std::uint8_t{255} : std::uint8_t{0};
                radial.SetPixel(x, y, core::Color(v, v, v, 255));
            }
        }
        gfx::ImageFilters::Canny(radial, 30, 100, 0.5f);

        // PixelOps single-row parallel & single-thread in Parallel mode
        gfx::Bitmap mutRow = row1;
        const gfx::Bitmap& cRow = row1;
        std::atomic<std::uint64_t> acc{ 0 };
        const auto mutFn = [](std::uint32_t, std::uint32_t, std::uint32_t& px) noexcept -> void { px ^= 1U; };
        const auto constFn = [&](std::uint32_t, std::uint32_t, const std::uint32_t px) noexcept -> void {
            acc.fetch_add(px & 1U, std::memory_order_relaxed);
        };
        const auto pred = [](const std::uint32_t x, std::uint32_t, std::uint32_t) noexcept -> bool {
            return (x & 1U) == 0U;
        };
        gfx::PixelOps::ForEach(mutRow, mutFn, parOneThread);
        gfx::PixelOps::ForEach(cRow, constFn, parOneThread);
        gfx::PixelOps::ForEach(cRow, constFn, parTwoThreads);
        gfx::PixelOps::ForEachIf(mutRow, pred, mutFn, parOneThread);
        gfx::PixelOps::ForEachIf(mutRow, pred, mutFn, parTwoThreads);
        gfx::PixelOps::ForEachIf(cRow, pred, constFn, parOneThread);
        gfx::PixelOps::ForEachIf(cRow, pred, constFn, parTwoThreads);
        (void)acc.load();
    }

    // --- 10. DisplayListRenderer short-circuit & raw malformed-op guards ---
    {
        ren::DisplayList dl;
        ren::DrawingContext dc(dl);
        gfx::GraphicsPath path;
        path.AddRectangle(core::Rect(2.0f, 2.0f, 10.0f, 10.0f));
        const gfx::Bitmap bmp(4, 4);

        // X overlaps (0..10), Y is disjoint (200..210) -> exercises IntersectRect bottom <= top!
        dc.PushClip(core::Rect(0.0f, 200.0f, 10.0f, 10.0f));
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
        dc.DrawRoundedRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 3.0f, gfx::Colors::Red);
        dc.DrawEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red, 1.0f);
        dc.FillEllipse(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
        dc.FillPath(&path, gfx::Colors::Red, 0);
        dc.DrawImage(&bmp, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 1.0f);
        dc.PopClip();

        // Raw ops with invalid/empty counts & null bitmapPtr
        ren::DrawPathOp badDrawPath{};
        badDrawPath.color = gfx::Colors::Red;
        badDrawPath.pointCount = 1;
        dl.PushOp(ren::DrawOpType::DrawPath, badDrawPath);

        ren::FillPathOp badFillPath{};
        badFillPath.color = gfx::Colors::Red;
        badFillPath.pointCount = 2;
        dl.PushOp(ren::DrawOpType::FillPath, badFillPath);

        ren::FillEllipseOp zeroEllipse{};
        zeroEllipse.rect = core::Rect(0.0f, 0.0f, 0.0f, 10.0f);
        zeroEllipse.color = gfx::Colors::Red;
        dl.PushOp(ren::DrawOpType::FillEllipse, zeroEllipse);

        ren::DrawImageOp nullImg{};
        nullImg.bitmapPtr = nullptr;
        nullImg.destRect = core::Rect(0.0f, 0.0f, 10.0f, 10.0f);
        nullImg.srcRect = core::Rect(0.0f, 0.0f, 4.0f, 4.0f);
        nullImg.opacity = 1.0f;
        dl.PushOp(ren::DrawOpType::DrawImage, nullImg);

        ren::DrawImageOp zeroDestImg{};
        zeroDestImg.bitmapPtr = &bmp;
        zeroDestImg.destRect = core::Rect(0.0f, 0.0f, 0.0f, 10.0f);
        zeroDestImg.srcRect = core::Rect(0.0f, 0.0f, 4.0f, 4.0f);
        zeroDestImg.opacity = 1.0f;
        dl.PushOp(ren::DrawOpType::DrawImage, zeroDestImg);

        // Render against software target (dpiScale 1.0f) and NullBufferRenderTarget
        ren::DisplayListRenderer renderer;
        ren::SoftwareRenderTarget sw;
        sw.Resize(32, 32);
        sw.Clear(gfx::Colors::Black);
        (void)renderer.Render(dl, &sw);

        NullBufferRenderTarget nullTarget(32, 32, 1.0f);
        (void)renderer.Render(dl, &nullTarget);
        path.Release();
    }

    // --- 11. GraphicsResourcePool edge branches ---
    {
        gfx::GraphicsResourcePool& pool = gfx::GraphicsResourcePool::Get();
        const std::uint64_t h1 = pool.CreatePath(gfx::FillMode::Alternate);
        const std::uint64_t h2 = pool.CreatePath(gfx::FillMode::Alternate);
        // HitTestOutline with penWidth < 2.0f -> halfW < 1.0f clamped to 1.0f
        pool.PathAddLine(h1, core::Point(0.0f, 0.0f), core::Point(10.0f, 0.0f));
        [[maybe_unused]] const bool hitThin = pool.PathIsOutlineVisible(h1, core::Point(5.0f, 0.5f), 0.5f);
        assert(hitThin);
        // PathAddBezier continuing exactly from open figure endpoint
        pool.PathAddBezier(
            h1, core::Point(10.0f, 0.0f), core::Point(12.0f, 2.0f), core::Point(14.0f, -2.0f), core::Point(16.0f, 0.0f));
        // PathAddPolygon with < 3 points (early return inside AppendPolygon)
        const std::array<core::Point, 2> shortPoly = {{ core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f) }};
        pool.PathAddPolygon(h1, compat::span<const core::Point>(shortPoly.data(), shortPoly.size()));
        // PathAddArc starting at exact previous endpoint of open figure
        const core::Rect arcRect(0.0f, 0.0f, 20.0f, 20.0f);
        pool.PathAddLine(h2, core::Point(0.0f, 0.0f), core::Point(20.0f, 10.0f));
        pool.PathAddArc(h2, arcRect, 0.0f, 90.0f);
        // PathAddPath with connect=true on closed figure
        pool.PathCloseFigure(h1);
        pool.PathAddPath(h1, h2, true);
        pool.PathAddPath(h1, h1, true);
        pool.ReleasePath(h1);
        pool.ReleasePath(h2);
    }
}

// =============================================================================
// 10. Wave 4 surgical branch coverage tests (all 22 target files)
// =============================================================================

/// <summary>
/// Exercises remaining reachable branches across Pen, FontDescriptor, ParallelOptions,
/// DisplayList, DrawingContext, LinearArena, SoftwareRenderTarget/Context, SkiaRenderContext,
/// DisplayListRenderer, Graphics, GraphicsResourcePool, Bitmap, Convolution, ImageFilters,
/// PixelOps, FontManager, BiDiAnalyzer, LineBreaker, TextLayoutEngine, and TextLayout::Impl.
/// 針對 22 個目標檔案中剩餘可達分支進行精準覆蓋測試。
/// </summary>
static auto TestWave4BranchCoverage() -> void {
    namespace core = cppui::core;
    namespace gfx = cppui::graphics;
    namespace ren = cppui::rendering;
    namespace txt = cppui::text;
    compat::println("[Coverage] TestWave4BranchCoverage...");

    // --- 1. Pen.hpp operator== (all 4 remaining fields) ---
    {
        const gfx::Pen base(gfx::Colors::Red, 1.0f);
        gfx::Pen diffW = base;
        diffW.SetWidth(2.0f);
        gfx::Pen diffDash = base;
        diffDash.SetDashStyle(gfx::DashStyle::Dash);
        gfx::Pen diffCap = base;
        diffCap.SetLineCap(gfx::LineCap::Round);
        gfx::Pen diffJoin = base;
        diffJoin.SetLineJoin(gfx::LineJoin::Bevel);
        [[maybe_unused]] const bool penChecks = (base != diffW) && (base != diffDash) && (base != diffCap) && (base != diffJoin);
        assert(penChecks);
    }

    // --- 2. Font.hpp operator== (all 4 remaining fields) ---
    {
        const txt::FontDescriptor base("Segoe UI", 12.0f, txt::FontWeight::Regular, txt::FontStyle::Normal, txt::FontStretch::Normal);
        const txt::FontDescriptor diffSize = base.WithSize(14.0f);
        const txt::FontDescriptor diffWeight = base.WithWeight(txt::FontWeight::Bold);
        const txt::FontDescriptor diffStyle = base.WithStyle(txt::FontStyle::Italic);
        const txt::FontDescriptor sameAsBase = base;
        txt::FontDescriptor diffStretch = base;
        diffStretch.SetStretch(txt::FontStretch::Condensed);
        [[maybe_unused]] const bool fontChecks =
            (base != diffSize) && (base != diffWeight) && (base != diffStyle) && (base != diffStretch) && (base == sameAsBase);
        assert(fontChecks);
    }

    // --- 3. ParallelOptions.hpp (threads == 0 auto hardware concurrency branch) ---
    {
        const gfx::ParallelOptions autoPar = gfx::ParallelOptions::Parallel(0, 0);
        [[maybe_unused]] const bool autoOk = (autoPar.threadCount >= 1U);
        assert(autoOk);
    }

    // --- 4. DisplayList.hpp & DrawingContext.hpp (empty extraData, alpha==0 layout, stale gradient) ---
    {
        ren::DisplayList dl;
        ren::DrawingContext dc(dl);
        const ren::DrawPathOp emptyPathOp{};
        const ren::FillPathOp emptyFillOp{};
        dl.PushOpWithData<ren::DrawPathOp, core::Point>(ren::DrawOpType::DrawPath, emptyPathOp, compat::span<const core::Point>());
        dl.PushOpWithData<ren::FillPathOp, core::Point>(ren::DrawOpType::FillPath, emptyFillOp, compat::span<const core::Point>());
        const auto textAlloc = dl.AllocateOpWithData<ren::DrawTextOp>(ren::DrawOpType::DrawText, 0);
        *textAlloc.first = ren::DrawTextOp{};
        (void)textAlloc.second;

        // PopClip / PopOpacity at root depth (depth <= 1) in DisplayListRenderer::InlineStateStack
        dl.PushHeaderOnly(ren::DrawOpType::PopClip);
        dl.PushHeaderOnly(ren::DrawOpType::PopOpacity);

        // DrawingContext::DrawTextLayout with non-empty layout and color.a == 0
        const txt::FontDescriptor font = txt::FontManager::Get().GetDefaultFont(12.0f);
        const txt::TextLayout nonEmptyLayout = txt::TextLayoutEngine::Get().CreateLayout("Hi", font, 100.0f, 50.0f);
        dc.DrawTextLayout(nonEmptyLayout, core::Point(0.0f, 0.0f), core::Color(0, 0, 0, 0));

        // DrawingContext::FillPath with released/stale LinearGradientBrush (!gradDesc)
        gfx::GraphicsPath path;
        path.AddRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f));
        gfx::LinearGradientBrush staleGrad(core::Point(0.0f, 0.0f), core::Point(10.0f, 10.0f), gfx::Colors::Red, gfx::Colors::Blue);
        const gfx::Brush staleGradBrush(staleGrad);
        staleGrad.Release();
        dc.FillPath(&path, &staleGradBrush, gfx::Colors::Red, 0);
        path.Release();

        // Render with non-empty clip + out-of-clip primitives, fractional FillEllipse, and 4-edge Bresenham clip
        ren::DisplayList clipDl;
        ren::DrawingContext clipDc(clipDl);
        gfx::GraphicsPath outsidePath;
        outsidePath.AddRectangle(core::Rect(30.0f, 30.0f, 10.0f, 10.0f));
        clipDc.PushClip(core::Rect(0.0f, 0.0f, 20.0f, 20.0f));
        clipDc.DrawRectangle(core::Rect(30.0f, 30.0f, 10.0f, 10.0f), gfx::Colors::Red);
        clipDc.DrawRoundedRectangle(core::Rect(30.0f, 30.0f, 10.0f, 10.0f), 4.0f, gfx::Colors::Green);
        clipDc.DrawLine(core::Point(30.0f, 30.0f), core::Point(50.0f, 30.0f), gfx::Colors::Blue, 1.0f);
        clipDc.DrawLine(core::Point(30.0f, 30.0f), core::Point(30.0f, 50.0f), gfx::Colors::Yellow, 1.0f);
        clipDc.DrawEllipse(core::Rect(30.0f, 30.0f, 10.0f, 10.0f), gfx::Colors::Cyan, 1.0f);
        clipDc.FillPath(&outsidePath, gfx::Colors::Magenta, 0);
        // Fractional ellipse triggers ratio < 0.0f scanline branch
        clipDc.FillEllipse(core::Rect(2.0f, 0.9f, 6.0f, 1.2f), gfx::Colors::White);
        // Diagonal lines crossing all 4 clip edges
        clipDc.DrawLine(core::Point(-5.0f, 5.0f), core::Point(25.0f, 15.0f), gfx::Colors::White, 1.0f);
        clipDc.DrawLine(core::Point(5.0f, -5.0f), core::Point(15.0f, 25.0f), gfx::Colors::White, 1.0f);
        clipDc.PopClip();
        outsidePath.Release();

        ren::DisplayListRenderer renderer;
        ren::SoftwareRenderTarget sw;
        sw.Resize(64, 64);
        sw.Clear(gfx::Colors::Black);
        (void)renderer.Render(dl, &sw);
        (void)renderer.Render(clipDl, &sw);

        // Target with width > 0 and height == 0 hits DisplayListRenderer (195:28),
        // SoftwareRenderTarget::FillRect (169:29), DrawText (736:41), DrawTextLayout (1053:48)
        ren::SoftwareRenderTarget zeroH;
        zeroH.Resize(32, 0);
        (void)renderer.Render(clipDl, &zeroH);
        zeroH.FillRect(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
        zeroH.DrawText("z", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
        zeroH.DrawTextLayout(nonEmptyLayout.GetNativeHandle(), core::Point(0.0f, 0.0f), gfx::Colors::White);
    }

    // --- 5. LinearArena.hpp (moved-from Reset and AllocateSpan<T>(0)) ---
    {
        ren::LinearArena a(1024);
        ren::LinearArena b(std::move(a));
        (void)b;
        a.Reset();
        [[maybe_unused]] const bool emptyU8 = b.AllocateSpan<std::uint8_t>(0).empty();
        [[maybe_unused]] const bool emptyPt = b.AllocateSpan<core::Point>(0).empty();
        assert(emptyU8 && emptyPt);
    }

    // --- 6. SoftwareRenderContext.cpp & SkiaRenderContext.cpp ---
    {
        ren::SoftwareRenderTarget sw;
        sw.Resize(64, 64);
        sw.Clear(gfx::Colors::Black);
        const txt::FontDescriptor font = txt::FontManager::Get().GetDefaultFont(12.0f);
        const txt::TextLayout layout = txt::TextLayoutEngine::Get().CreateLayout("Hi", font, 100.0f, 50.0f);

        // dpiScale <= 0.0f fallback
        sw.SetDpiScale(0.0f);
        sw.DrawText("Hi", core::Point(2.0f, 2.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White);
        sw.DrawTextLayout(layout.GetNativeHandle(), core::Point(2.0f, 20.0f), gfx::Colors::White);

        // clipTop >= clipBottom (X overlaps, Y disjoint) and dstX0+textW <= clipLeft / dstY0+textH <= clipTop
        sw.SetDpiScale(1.0f);
        const core::Rect fullClip(0.0f, 0.0f, 64.0f, 64.0f);
        const core::Rect yDisjointClip(0.0f, 500.0f, 64.0f, 10.0f);
        sw.DrawText("Hi", core::Point(0.0f, 0.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, yDisjointClip);
        sw.DrawText("Hi", core::Point(-500.0f, 5.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, fullClip);
        sw.DrawText("Hi", core::Point(5.0f, -500.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, fullClip);
        sw.DrawTextLayout(layout.GetNativeHandle(), core::Point(0.0f, 0.0f), gfx::Colors::White, yDisjointClip);
        sw.DrawTextLayout(layout.GetNativeHandle(), core::Point(-500.0f, 5.0f), gfx::Colors::White, fullClip);
        sw.DrawTextLayout(layout.GetNativeHandle(), core::Point(5.0f, -500.0f), gfx::Colors::White, fullClip);

        // Fallback text: control chars (< 32) and CJK box crossing clipBottom & clipRight
        {
            ren::detail::ScopedForceFallbackTextRender fbGuard(true);
            const core::Rect innerClip(10.0f, 10.0f, 36.0f, 36.0f); // right=46, bottom=46
            sw.DrawText("\r\t\x01", core::Point(12.0f, 12.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, innerClip);
            sw.DrawText("\xE4\xB8\xAD", core::Point(38.0f, 44.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, innerClip);
            sw.DrawText("\xE4\xB8\xAD", core::Point(44.0f, 20.0f), "Segoe UI", 12.0f, 400, 0, gfx::Colors::White, innerClip);
        }

        // Same-width, different-height Resize on both contexts
        ren::SoftwareRenderContext swCtx;
        [[maybe_unused]] const bool swInit = swCtx.Init(nullptr, 48, 36);
        assert(swInit);
        swCtx.Resize(48, 60);
        swCtx.Destroy();

        ren::SkiaRenderContext skCtx;
        [[maybe_unused]] const bool skInit = skCtx.Init(nullptr, 48, 36);
        assert(skInit);
        skCtx.Resize(48, 60);
        skCtx.Destroy();
    }

    // --- 7. Graphics.cpp (empty Flush, unmatched Restore, null image 3-arg DrawImage) ---
    {
        auto targetBmp = std::make_shared<gfx::Bitmap>(16, 16);
        gfx::Graphics gImg = gfx::Graphics::FromImage(targetBmp);
        gImg.Flush(); // 0 ops recorded
        const std::uint32_t sid = gImg.Save();
        (void)sid;
        gImg.Restore(99999U); // unmatched stateId drains stack
        gImg.DrawImage(nullptr, core::Rect(0.0f, 0.0f, 4.0f, 4.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f));
    }

    // --- 8. GraphicsResourcePool.cpp (active slot generation mismatch, open-figure continuations, empty close) ---
    {
        gfx::GraphicsResourcePool& pool = gfx::GraphicsResourcePool::Get();
        gfx::LinearGradientDesc gdesc;
        gdesc.startPoint = core::Point(0.0f, 0.0f);
        gdesc.endPoint = core::Point(10.0f, 0.0f);
        gdesc.startColor = gfx::Colors::Red;
        gdesc.endColor = gfx::Colors::Blue;
        const std::uint64_t gOld = pool.CreateGradient(gdesc);
        pool.ReleaseGradient(gOld);
        const std::uint64_t gNew = pool.CreateGradient(gdesc); // reuses slot, active==true, gen+1
        assert(!pool.TryGetGradient(gOld).has_value());
        assert(!pool.UpdateGradient(gOld, gdesc));
        pool.ReleaseGradient(gOld);
        pool.ReleaseGradient(gNew);

        auto texBmp = std::make_shared<gfx::Bitmap>(4, 4);
        const std::uint64_t tOld = pool.CreateTexture(texBmp);
        pool.ReleaseTexture(tOld);
        const std::uint64_t tNew = pool.CreateTexture(texBmp);
        assert(pool.TryGetTexture(tOld) == nullptr);
        pool.ReleaseTexture(tOld);
        pool.ReleaseTexture(tNew);

        const std::uint64_t pOld = pool.CreatePath(gfx::FillMode::Alternate);
        pool.ReleasePath(pOld);
        const std::uint64_t pNew = pool.CreatePath(gfx::FillMode::Alternate);
        assert(pool.PathGetPointCount(pOld) == 0);
        pool.ReleasePath(pOld);
        // Empty PathCloseFigure
        pool.PathCloseFigure(pNew);
        // PathAddPath with valid dst and invalid src
        pool.PathAddPath(pNew, pOld, true);
        // Open-figure continuations (matching & non-matching endpoints)
        pool.PathAddLine(pNew, core::Point(0.0f, 0.0f), core::Point(10.0f, 10.0f));
        pool.PathAddLine(pNew, core::Point(10.0f, 10.0f), core::Point(20.0f, 10.0f)); // matches back
        pool.PathAddLine(pNew, core::Point(5.0f, 5.0f), core::Point(15.0f, 15.0f));   // differs from back
        const std::array<core::Point, 2> contLines = {{ core::Point(15.0f, 15.0f), core::Point(25.0f, 15.0f) }};
        const std::array<core::Point, 2> discLines = {{ core::Point(1.0f, 1.0f), core::Point(2.0f, 2.0f) }};
        pool.PathAddLines(pNew, compat::span<const core::Point>(contLines.data(), contLines.size()));
        pool.PathAddLines(pNew, compat::span<const core::Point>(discLines.data(), discLines.size()));
        // PathAddArc on open figure with non-matching start endpoint
        pool.PathAddArc(pNew, core::Rect(0.0f, 0.0f, 20.0f, 20.0f), 0.0f, 90.0f);
        pool.ReleasePath(pNew);
    }

    // --- 9. Bitmap.cpp (height > MAX_DIMENSION) ---
    {
        ExpectThrows<std::invalid_argument>([]() -> void {
            const gfx::Bitmap bad(1U, gfx::Bitmap::MAX_DIMENSION + 1U);
            (void)bad;
        });
    }

    // --- 10. Convolution.cpp (mismatched height, single-thread & 1-row DispatchRowSlices, invalid kernel) ---
    {
        const gfx::Bitmap src = MakePatternBitmap(8, 8);
        const gfx::Bitmap row1 = MakePatternBitmap(8, 1);
        gfx::Bitmap dstRow1(8, 1);
        gfx::Bitmap dstMismatchH(8, 9);
        gfx::Bitmap dstOk(8, 8);
        gfx::Kernel2D k2d;
        k2d.width = 3;
        k2d.height = 3;
        k2d.anchorX = 1;
        k2d.anchorY = 1;
        k2d.weights = { 0, 0, 0, 0, 1, 0, 0, 0, 0 };
        k2d.divisor = 1;
        k2d.offset = 0;

        ExpectThrows<std::invalid_argument>([&]() -> void {
            gfx::ConvolutionEngine::Convolve2D(src, dstMismatchH, k2d);
        });
        gfx::Kernel2D badH = k2d;
        badH.height = 0;
        ExpectThrows<std::invalid_argument>([&]() -> void {
            gfx::ConvolutionEngine::Convolve2D(src, dstOk, badH);
        });
        gfx::Kernel2D emptyW = k2d;
        emptyW.weights.clear();
        ExpectThrows<std::invalid_argument>([&]() -> void {
            gfx::ConvolutionEngine::Convolve2D(src, dstOk, emptyW);
        });
        gfx::ConvolutionEngine::Convolve2D(src, dstOk, k2d, gfx::BorderMode::Replicate, gfx::ParallelOptions::Parallel(1, 0));
        gfx::ConvolutionEngine::Convolve2D(row1, dstRow1, k2d, gfx::BorderMode::Replicate, gfx::ParallelOptions::Parallel(2, 0));
    }

    // --- 11. ImageFilters.cpp & PixelOps.hpp (parallel chunking sweep across lambdas) ---
    {
        const gfx::Bitmap src = MakePatternBitmap(12, 12);
        const gfx::Bitmap row1 = MakePatternBitmap(12, 1);
        const gfx::ParallelOptions par1 = gfx::ParallelOptions::Parallel(1, 0);
        const gfx::ParallelOptions par2Even = gfx::ParallelOptions::Parallel(2, 0);
        const gfx::ParallelOptions par2Slice = gfx::ParallelOptions::Parallel(2, 4);
        const gfx::ParallelOptions parAuto = gfx::ParallelOptions::Parallel(0, 0);
        const gfx::ParallelOptions parBigSlice = gfx::ParallelOptions::Parallel(2, 100);

        ExpectThrows<std::invalid_argument>([&]() -> void {
            gfx::Bitmap tmp = src;
            gfx::ImageFilters::AdaptiveThreshold(tmp, 6, 2);
        });

        for (const gfx::ParallelOptions& opt : { par1, par2Even, par2Slice, parAuto }) {
            (void)gfx::ImageFilters::ToGrayscale(src, gfx::GrayscaleMethod::BT601, opt);
            gfx::Bitmap t = src;
            gfx::ImageFilters::Threshold(t, 128, gfx::ThresholdType::Binary, opt);
            gfx::Bitmap a = src;
            gfx::ImageFilters::AdaptiveThreshold(a, 3, 2, false, opt);
            gfx::Bitmap g = src;
            gfx::ImageFilters::GaussianBlur(g, 1.0f, 1.0f, opt, true);
            gfx::Bitmap m = src;
            gfx::ImageFilters::MedianBlur(m, 3, opt);
            gfx::Bitmap b = src;
            gfx::ImageFilters::BilateralFilter(b, 1, 20.0f, 2.0f, opt);
            gfx::Bitmap e = src;
            gfx::ImageFilters::DetectEdges(e, gfx::EdgeOperator::Sobel, opt);
            gfx::Bitmap c = src;
            gfx::ImageFilters::Canny(c, 40, 120, 0.0f, opt);
        }

        // Single-row parallel fallback across ImageFilters lambdas
        (void)gfx::ImageFilters::ToGrayscale(row1, gfx::GrayscaleMethod::BT601, par2Even);
        gfx::Bitmap r1t = row1;
        gfx::ImageFilters::Threshold(r1t, 128, gfx::ThresholdType::Binary, par2Even);
        gfx::Bitmap r1a = row1;
        gfx::ImageFilters::AdaptiveThreshold(r1a, 3, 2, false, par2Even);
        gfx::Bitmap r1m = row1;
        gfx::ImageFilters::MedianBlur(r1m, 3, par2Even);
        gfx::Bitmap r1b = row1;
        gfx::ImageFilters::BilateralFilter(r1b, 1, 20.0f, 2.0f, par2Even);
        gfx::Bitmap r1e = row1;
        gfx::ImageFilters::DetectEdges(r1e, gfx::EdgeOperator::Sobel, par2Even);
        gfx::Bitmap r1c = row1;
        gfx::ImageFilters::Canny(r1c, 40, 120, 0.0f, par2Even);

        // PixelOps big slice (chunkRows >= height) & auto thread count
        gfx::Bitmap pxBmp = MakePatternBitmap(8, 8);
        const auto noopMut = [](std::uint32_t, std::uint32_t, std::uint32_t& px) noexcept -> void { px ^= 0U; };
        const auto truePred = [](std::uint32_t, std::uint32_t, std::uint32_t) noexcept -> bool { return true; };
        gfx::PixelOps::ForEach(pxBmp, noopMut, parBigSlice);
        gfx::PixelOps::ForEachIf(pxBmp, truePred, noopMut, parBigSlice);
        gfx::PixelOps::ForEachIf(pxBmp, truePred, noopMut, parAuto);
    }

    // --- 12. FontManager.cpp (real in-memory font registration & duplicate alias guard) ---
    {
        txt::FontManager& fm = txt::FontManager::Get();
        const std::string resolvedFont = fm.ResolveFontFilePath("Microsoft JhengHei");
        if (!resolvedFont.empty()) {
            (void)fm.RegisterFontFile(resolvedFont, "CppUICovFontAlias");
        }
#ifdef _WIN32
        const compat::filesystem::path smallFont("C:\\Windows\\Fonts\\MTEXTRA.TTF");
        if (compat::filesystem::exists(smallFont)) {
            std::ifstream in(smallFont, std::ios::binary | std::ios::ate);
            if (in.is_open()) {
                const std::streamsize sz = in.tellg();
                if (sz > 0 && sz < 1024 * 1024) {
                    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(sz));
                    in.seekg(0, std::ios::beg);
                    if (in.read(static_cast<char*>(static_cast<void*>(bytes.data())), sz)) {
                        const compat::span<const std::uint8_t> spanBytes(bytes.data(), bytes.size());
                        (void)fm.RegisterFontFromMemory(spanBytes, "CppUICovRealMemFont");
                        (void)fm.RegisterFontFromMemory(spanBytes, "CppUICovRealMemFont"); // duplicate family branch
                    }
                }
            }
        }
#endif
    }

    // --- 13. BiDiAnalyzer.cpp & LineBreaker.cpp (codepoints > 0xFEFF / > 0xD7AF) ---
    {
        const txt::BiDiAnalyzer bidi;
        assert(bidi.DetectBaseDirection("\xEF\xBC\x81") == txt::BiDiDirection::LeftToRight); // U+FF01 > 0xFEFF
        const txt::LineBreaker lb;
        assert(!lb.FindBreaks("\xEF\xBC\x81\xE4\xB8\xAD").empty()); // U+FF01 > 0xD7AF
    }

    // --- 14. TextLayoutEngine.cpp & TextLayoutImpl.hpp (fallback short wrap, trailing newline, HitTest edge) ---
    {
        txt::detail::ScopedForceFallbackTextLayout guard(true);
        const txt::TextLayoutEngine& engine = txt::TextLayoutEngine::Get();
        const txt::FontDescriptor font("Segoe UI", 14.0f);
        const txt::TextLayout noOverflow = engine.CreateLayout(
            "Hi", font, 200.0f, 100.0f,
            txt::TextAlignment::Left, txt::TextWrapping::WordWrap, txt::TextTrimming::None);
        const txt::TextLayout trailingNl = engine.CreateLayout(
            "A\n", font, 200.0f, 100.0f,
            txt::TextAlignment::Left, txt::TextWrapping::WordWrap, txt::TextTrimming::None);
        [[maybe_unused]] const bool fbCountsOk = (noOverflow.GetLineCount() == 1 && trailingNl.GetLineCount() == 1);
        assert(fbCountsOk);

        txt::TextLayout::Impl impl;
        impl.font = font;
        impl.text = "HelloWorld";
        txt::TextLine l0;
        l0.startIndex = 5;
        l0.length = 5;
        l0.bounds = core::Rect(10.0f, 10.0f, 50.0f, 18.0f);
        impl.lines.push_back(l0);
        // pt.y < targetLine->bounds.Top() with relX inside width
        [[maybe_unused]] const txt::TextHitTestResult aboveInsideX = impl.HitTestPoint(core::Point(15.0f, 2.0f));
        assert(!aboveInsideX.isInside);
        // pos < l0.startIndex hits lineIt predicate false branch
        [[maybe_unused]] const core::Rect beforeStart = impl.HitTestTextPosition(0);
        assert(beforeStart.width > 0.0f);
    }

    // --- 15. Bitmap moved-from guards, out-of-bounds Clone, RotateFlip modes, Save errors ---
    {
        gfx::Bitmap alive = MakePatternBitmap(4, 4);
        gfx::Bitmap movedDst(std::move(alive));
        assert(alive.GetPixelSpanMut().empty());
        assert(alive.LockBits(core::Rect(0.0f, 0.0f, 2.0f, 2.0f), 0U) == nullptr);
        alive.UnlockBits();
        alive.RotateFlip(gfx::RotateFlipType::Rotate90FlipNone);
        assert(!alive.Save("", gfx::ImageFormat::Bmp));
        assert(!alive.Save("cppui_moved_noext", gfx::ImageFormat::Auto));
        assert(!alive.Save("cppui_moved.png", gfx::ImageFormat::Png));
        assert(!alive.Save("cppui_moved.jpg", gfx::ImageFormat::Jpeg));
        ExpectThrows<std::invalid_argument>([&]() -> void {
            (void)alive.Clone();
        });
        ExpectThrows<std::invalid_argument>([&]() -> void {
            (void)alive.Clone(core::Rect(0.0f, 0.0f, 2.0f, 2.0f), gfx::PixelFormat::Format32bppArgb);
        });

        // Clone with negative origin and extent exceeding source bounds (hits sy/sx skip branches)
        const auto paddedClone = movedDst.Clone(core::Rect(-1.0f, -1.0f, 6.0f, 6.0f), gfx::PixelFormat::Format32bppArgb);
        assert(paddedClone != nullptr && paddedClone->GetWidth() == 6U && paddedClone->GetHeight() == 6U);

        // Copy-assign from valid into moved-from, and from moved-from into valid
        alive = movedDst;
        assert(alive.GetWidth() == 4U && alive.GetHeight() == 4U);
        gfx::Bitmap emptySrc = MakePatternBitmap(2, 2);
        gfx::Bitmap sink(std::move(emptySrc));
        (void)sink;
        alive = emptySrc;
        assert(alive.GetWidth() == 0U && alive.GetHeight() == 0U);

        // All 7 RotateFlipType modes on a non-square bitmap
        const std::array<gfx::RotateFlipType, 7> modes = {{
            gfx::RotateFlipType::RotateNoneFlipNone,
            gfx::RotateFlipType::Rotate90FlipNone,
            gfx::RotateFlipType::Rotate180FlipNone,
            gfx::RotateFlipType::Rotate270FlipNone,
            gfx::RotateFlipType::RotateNoneFlipX,
            gfx::RotateFlipType::RotateNoneFlipY,
            gfx::RotateFlipType::RotateNoneFlipXY
        }};
        for (const gfx::RotateFlipType mode : modes) {
            gfx::Bitmap rectBmp = MakePatternBitmap(3, 2);
            rectBmp.RotateFlip(mode);
            assert(rectBmp.GetWidth() > 0U && rectBmp.GetHeight() > 0U);
        }
    }

    // --- 16. SoftwareRenderTarget DrawText/DrawTextLayout Win32 + fallback culling & clipping ---
    {
        ren::SoftwareRenderTarget rt;
        rt.Resize(64, 64);
        const txt::FontDescriptor font("Segoe UI", 14.0f);
        const txt::TextLayoutEngine& engine = txt::TextLayoutEngine::Get();
        const txt::TextLayout bigLayout = engine.CreateLayout("Hello World", font, 10000.0f, 10000.0f);
        const txt::TextLayout smallLayout = engine.CreateLayout("Small", font, 100.0f, 40.0f);

        // Zero DPI scale fallback on both DrawText and DrawTextLayout
        rt.SetDpiScale(0.0f);
        rt.DrawText("Dpi0", core::Point(2.0f, 2.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White);
        rt.DrawTextLayout(smallLayout.GetNativeHandle(), core::Point(2.0f, 2.0f), gfx::Colors::White);
        rt.SetDpiScale(1.0f);

        // Native DrawText clip-out on X/Y, all 4 bbox cull edges, and partially clipped italic draw
        rt.DrawText("Hi", core::Point(2.0f, 2.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White, core::Rect(200.0f, 0.0f, 10.0f, 10.0f));
        rt.DrawText("Hi", core::Point(2.0f, 2.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White, core::Rect(0.0f, 200.0f, 10.0f, 10.0f));
        rt.DrawText("Hi", core::Point(500.0f, 10.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White);
        rt.DrawText("Hi", core::Point(-500.0f, 10.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White);
        rt.DrawText("Hi", core::Point(10.0f, 500.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White);
        rt.DrawText("Hi", core::Point(10.0f, -500.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White);
        rt.DrawText("Hello", core::Point(-4.0f, -4.0f), "Segoe UI", 14.0f, 400, 2, gfx::Colors::White, core::Rect(0.0f, 0.0f, 24.0f, 24.0f));

        // Native DrawTextLayout (>8000 layout dims, partial clip, all 4 bbox cull edges, X/Y clip-out)
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(2.0f, 2.0f), gfx::Colors::White);
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(-4.0f, -4.0f), gfx::Colors::White, core::Rect(0.0f, 0.0f, 20.0f, 20.0f));
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(500.0f, 10.0f), gfx::Colors::White);
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(-500.0f, 10.0f), gfx::Colors::White);
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(10.0f, 500.0f), gfx::Colors::White);
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(10.0f, -500.0f), gfx::Colors::White);
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(2.0f, 2.0f), gfx::Colors::White, core::Rect(200.0f, 0.0f, 10.0f, 10.0f));
        rt.DrawTextLayout(bigLayout.GetNativeHandle(), core::Point(2.0f, 2.0f), gfx::Colors::White, core::Rect(0.0f, 200.0f, 10.0f, 10.0f));
        rt.DrawTextLayout(smallLayout.GetNativeHandle(), core::Point(2.0f, 2.0f), gfx::Colors::White);

        // Pure-C++ fallback DrawText & DrawTextLayout clipping / line-height branches
        {
            ren::detail::ScopedForceFallbackTextRender guard(true);
            rt.DrawText("A\x01\n\xE4\xB8\xAD", core::Point(-2.0f, -2.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White, core::Rect(0.0f, 0.0f, 12.0f, 12.0f));
            rt.DrawText("Z\xE4\xB8\xAD", core::Point(56.0f, 56.0f), "Segoe UI", 14.0f, 400, 0, gfx::Colors::White, core::Rect(0.0f, 0.0f, 64.0f, 64.0f));

            txt::TextLayout::Impl fbImpl;
            fbImpl.font = font;
            fbImpl.text = "Hi\nLo";
            txt::TextLine l0;
            l0.startIndex = 0;
            l0.length = 2;
            l0.bounds = core::Rect(0.0f, 0.0f, 20.0f, 40.0f);
            txt::TextLine l1;
            l1.startIndex = 3;
            l1.length = 2;
            l1.bounds = core::Rect(0.0f, 40.0f, 20.0f, 6.0f);
            txt::TextLine l2;
            l2.startIndex = 99;
            l2.length = 2;
            l2.bounds = core::Rect(0.0f, 46.0f, 20.0f, 12.0f);
            fbImpl.lines.push_back(l0);
            fbImpl.lines.push_back(l1);
            fbImpl.lines.push_back(l2);
            rt.DrawTextLayout(&fbImpl, core::Point(0.0f, 0.0f), gfx::Colors::White);
        }
    }

    // --- 17. Wave 6 exact zero-count branch targets (Bitmap, DisplayListRenderer, GraphicsPath, ImageFilters) ---
    {
        // Bitmap targets
        gfx::Bitmap movedSrc = MakePatternBitmap(4, 4);
        gfx::Bitmap sinkBmp(std::move(movedSrc));
        assert(movedSrc.GetPixelFormat() == gfx::PixelFormat::Format32bppArgb);
        gfx::Bitmap zeroCopy(movedSrc);
        ExpectThrows<std::invalid_argument>([&]() -> void { (void)zeroCopy.Clone(); });
        assert(!zeroCopy.Save("cppui_zero.bmp", gfx::ImageFormat::Bmp));
        ExpectThrows<std::out_of_range>([&]() -> void { sinkBmp.SetPixel(999U, 0U, gfx::Colors::Red); });
        ExpectThrows<std::out_of_range>([&]() -> void { sinkBmp.SetPixel(0U, 999U, gfx::Colors::Red); });

        const compat::filesystem::path upperPath = compat::filesystem::temp_directory_path() / "CPPUI_W6_UPPER.BMP";
        [[maybe_unused]] const bool savedUpper = sinkBmp.Save(upperPath.string(), gfx::ImageFormat::Auto);
        assert(savedUpper);
        std::error_code upperRmEc;
        [[maybe_unused]] const bool removedUpper = compat::filesystem::remove(upperPath, upperRmEc);

        // DisplayListRenderer targets (zero-size bitmap, clipped-out image, zero opacity)
        ren::DisplayList dl;
        dl.BeginRecord();
        ren::DrawingContext dc(dl);
        dc.DrawImage(&zeroCopy, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 10.0f, 10.0f), 1.0f);
        dc.PushClip(core::Rect(500.0f, 500.0f, 10.0f, 10.0f));
        dc.DrawImage(&sinkBmp, core::Rect(0.0f, 0.0f, 10.0f, 10.0f), core::Rect(0.0f, 0.0f, 4.0f, 4.0f), 1.0f);
        dc.PopClip();
        dc.PushOpacity(0.0f);
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, 10.0f, 10.0f), gfx::Colors::Red);
        dc.DrawText("x", core::Point(0.0f, 0.0f), txt::FontDescriptor("Segoe UI", 12.0f), gfx::Colors::White);
        dc.PopOpacity();
        dl.EndRecord();
        ren::SoftwareRenderTarget dlTarget;
        dlTarget.Resize(32, 32);
        ren::DisplayListRenderer dlRenderer;
        dlRenderer.Render(dl, &dlTarget);

        // GraphicsResourcePool targets (continuous AddLine/AddLines/AddBezier, short AddClosedCurve, AddPath)
        gfx::GraphicsPath connPath;
        connPath.AddLine(core::Point(0.0f, 0.0f), core::Point(10.0f, 0.0f));
        connPath.AddLine(core::Point(10.0f, 0.0f), core::Point(10.0f, 10.0f));
        const std::array<core::Point, 2> contPts = {{ core::Point(10.0f, 10.0f), core::Point(20.0f, 10.0f) }};
        connPath.AddLines(contPts);
        connPath.AddBezier(core::Point(20.0f, 10.0f), core::Point(25.0f, 5.0f), core::Point(30.0f, 15.0f), core::Point(35.0f, 10.0f));
        const std::array<core::Point, 2> shortPoly = {{ core::Point(0.0f, 0.0f), core::Point(5.0f, 5.0f) }};
        connPath.AddPolygon(shortPoly);
        gfx::GraphicsPath extraPath;
        extraPath.AddLine(core::Point(40.0f, 10.0f), core::Point(50.0f, 10.0f));
        connPath.AddPath(extraPath, false);
        connPath.AddPath(extraPath, true);
        connPath.Release();
        extraPath.Release();

        // ImageFilters targets (MeanBlur kernelSize=0, border-edge Canny)
        ExpectThrows<std::invalid_argument>([&]() -> void {
            gfx::Bitmap b = MakePatternBitmap(4, 4);
            gfx::ImageFilters::MeanBlur(b, 0);
        });
        gfx::Bitmap borderBmp(5, 5);
        borderBmp.Clear(gfx::Colors::Black);
        for (std::uint32_t i = 0U; i < 5U; ++i) {
            borderBmp.SetPixel(i, 0U, gfx::Colors::White);
            borderBmp.SetPixel(i, 4U, gfx::Colors::White);
            borderBmp.SetPixel(0U, i, gfx::Colors::White);
            borderBmp.SetPixel(4U, i, gfx::Colors::White);
        }
        gfx::ImageFilters::Canny(borderBmp, 20, 60, 0.0f);
    }
}

/// <summary>
/// Exercises FontManager alias resolution, default font overrides, and DirectWriteTextEngine
/// formatting options before custom font files are registered.
/// 在註冊自訂字型檔前測試 FontManager 別名解析、預設字型覆寫與 DirectWriteTextEngine 排版選項。
/// </summary>
static auto TestFontManagerAndDirectWriteExtraBranches() -> void {
    namespace txt = cppui::text;
    compat::println("[Coverage] TestFontManagerAndDirectWriteExtraBranches...");

    txt::FontManager& fm = txt::FontManager::Get();
    assert(!fm.HasFontFamily(""));
    assert(!fm.HasFontFamily("CppUINonExistentFamilyXYZ"));

    const char* const aliases[] = {
        "PMingLiU", "MingLiU", "新細明體", "細明體",
        "Microsoft JhengHei UI", "Microsoft JhengHei", "微軟正黑體",
        "Noto Sans CJK TC", "Noto Sans CJK", "Noto Sans", "Noto Serif CJK TC",
        "WenQuanYi Micro Hei", "文泉驛微米黑", "文泉驿微米黑",
        "CppUINonExistentFamilyXYZ", ""
    };
    for (const char* const alias : aliases) {
        (void)fm.ResolveFontFilePath(alias);
    }

    fm.SetDefaultFontFamily("Arial");
    fm.SetDefaultChineseFontFamily("PMingLiU");
    fm.SetDefaultMonospaceFontFamily("Consolas");
    assert(fm.GetDefaultFont(12.0f).GetFamily() == "Arial");
    assert(fm.GetDefaultChineseFont(12.0f).GetFamily() == "PMingLiU");
    assert(fm.GetDefaultMonospaceFont(12.0f).GetFamily() == "Consolas");
    fm.ResetDefaultFonts();
    (void)fm.GetDefaultFont(12.0f);
    (void)fm.GetDefaultChineseFont(12.0f);
    (void)fm.GetDefaultMonospaceFont(12.0f);

#ifdef _WIN32
    txt::DirectWriteTextEngine& dw = txt::DirectWriteTextEngine::Get();
    assert(txt::DirectWriteTextEngine::Utf8ToUtf16("").empty());
    assert(txt::DirectWriteTextEngine::Utf16ToUtf8(compat::span<const wchar_t>{}).empty());

    const txt::FontDescriptor italicFont("Segoe UI", 14.0f, txt::FontWeight::Normal, txt::FontStyle::Italic);
    const txt::FontDescriptor obliqueFont("Segoe UI", 14.0f, txt::FontWeight::Normal, txt::FontStyle::Oblique);
    (void)dw.GetOrCreateTextFormat(italicFont);
    (void)dw.GetOrCreateTextFormat(italicFont); // cache hit
    (void)dw.GetOrCreateTextFormat(obliqueFont);

    const txt::TextAlignment aligns[] = {
        txt::TextAlignment::Left, txt::TextAlignment::Center, txt::TextAlignment::Right, txt::TextAlignment::Justify
    };
    const txt::TextWrapping wraps[] = {
        txt::TextWrapping::NoWrap, txt::TextWrapping::WordWrap, txt::TextWrapping::CharacterWrap
    };
    const txt::TextTrimming trims[] = {
        txt::TextTrimming::None, txt::TextTrimming::CharacterEllipsis, txt::TextTrimming::WordEllipsis
    };
    for (std::size_t i = 0U; i < 4U; ++i) {
        IDWriteTextLayout* const pLayout = dw.CreateNativeTextLayout(
            "Sample text for formatting",
            italicFont,
            (i == 0U) ? 0.0f : 120.0f,
            (i == 0U) ? 0.0f : 40.0f,
            aligns[i],
            wraps[i % 3U],
            trims[i % 3U]
        );
        if (pLayout != nullptr) {
            pLayout->Release();
        }
    }
#endif
}

} // anonymous namespace

/// <summary>
/// Test executable entry point running all graphics, rendering, and text coverage suites.
/// 測試執行檔進入點，依序執行所有圖形、渲染與文字覆蓋率測試套件。
/// </summary>
/// <returns>Zero on success. / 全部通過回傳 0。</returns>
int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    compat::println("=====================================================");
    compat::println(" [CPPUI] Graphics, Rendering & Text Coverage Tests   ");
    compat::println("=====================================================");

    compat::println("  [1/8] Pens & Brushes...");
    TestPensAndBrushes();
    compat::println("  [2/8] GraphicsResourcePool & Paths...");
    TestGraphicsResourcePoolAndPaths();
    compat::println("  [3/8] Bitmap...");
    TestBitmapCoverage();
    compat::println("  [4/8] Convolution & ImageFilters...");
    TestConvolutionAndImageFilters();
    compat::println("  [5/8] LinearArena & DrawingContext...");
    TestLinearArenaAndDrawingContext();
    compat::println("  [6/8] Graphics...");
    TestGraphicsCoverage();
    compat::println("  [7/8] Rendering Backends...");
    TestRenderingBackends();
    compat::println("  [8/10] Text Pipeline...");
    TestTextPipelineCoverage();
    compat::println("  [9/10] Wave 3 Extra Coverage...");
    TestWave3ExtraCoverage();
    compat::println("  [9b/10] FontManager & DirectWrite Extra Branches...");
    TestFontManagerAndDirectWriteExtraBranches();
    compat::println("  [10/10] Wave 4 Branch Coverage...");
    TestWave4BranchCoverage();

    compat::println("[PASS] All graphics, rendering & text coverage tests passed!");
    return 0;
}
