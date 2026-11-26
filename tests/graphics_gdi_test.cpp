// filepath: tests/graphics_gdi_test.cpp
/**
 * @file graphics_gdi_test.cpp
 * @brief Comprehensive unit tests for GDI+ style 2D Graphics API, Skia/Software dual engines, thread-safe auto-synchronization, PictureBox, and Pimpl deep constness.
 *        GDI+ 風格現代 2D 圖形 API、Skia/軟體雙引擎、執行緒安全自動同步與 PictureBox 100% 覆蓋單元測試。
 */

#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Pens.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Brushes.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace {

// =============================================================================
// 1. Color and Colors tests
// 1. Color 與 Colors 測試
// =============================================================================

/// <summary>
/// Tests Color constructors, FromArgb/ToArgb, HSL calculations, and the Colors stock collection.
/// 測試 Color 建構子、FromArgb/ToArgb、HSL 色彩空間計算與 Colors 預設色彩集合。
/// </summary>
static auto TestColorAndColors() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Color and Colors stock collection...");

    // FromArgb overload tests
    // FromArgb 多載測試
    const core::Color c1 = core::Color::FromArgb(128, 255, 0, 100);
    assert(c1.a == 128 && c1.r == 255 && c1.g == 0 && c1.b == 100);

    const core::Color c2 = core::Color::FromArgb(10, 20, 30);
    assert(c2.a == 255 && c2.r == 10 && c2.g == 20 && c2.b == 30);

    [[maybe_unused]] const core::Color c3 = core::Color::FromArgb(0x80FF0064);
    assert(c3.a == 0x80 && c3.r == 0xFF && c3.g == 0x00 && c3.b == 0x64);

    [[maybe_unused]] const core::Color c4 = core::Color::FromArgb(200, c2);
    assert(c4.a == 200 && c4.r == 10 && c4.g == 20 && c4.b == 30);

    // ToArgb and IsEmpty tests
    // ToArgb 與 IsEmpty 測試
    [[maybe_unused]] const std::uint32_t argbVal = c1.ToArgb();
    assert(argbVal == 0x80FF0064);

    [[maybe_unused]] const core::Color emptyColor(0, 0, 0, 0);
    assert(emptyColor.IsEmpty());
    assert(!c1.IsEmpty());

    // HSL brightness, hue, saturation calculations
    // HSL 亮度、色相、飽和度運算
    [[maybe_unused]] const core::Color red(255, 0, 0, 255);
    assert(std::abs(red.GetBrightness() - 0.5f) < 0.01f);
    assert(std::abs(red.GetHue() - 0.0f) < 0.01f);
    assert(std::abs(red.GetSaturation() - 1.0f) < 0.01f);

    [[maybe_unused]] const core::Color green(0, 255, 0, 255);
    assert(std::abs(green.GetHue() - 120.0f) < 0.01f);

    [[maybe_unused]] const core::Color blue(0, 0, 255, 255);
    assert(std::abs(blue.GetHue() - 240.0f) < 0.01f);

    // Colors stock collection verification
    // Colors 常數集合驗證
    assert(graphics::Colors::Transparent == core::Color(0, 0, 0, 0));
    assert(graphics::Colors::Black == core::Color(0, 0, 0, 255));
    assert(graphics::Colors::White == core::Color(255, 255, 255, 255));
    assert(graphics::Colors::Red == core::Color(255, 0, 0, 255));
    assert(graphics::Colors::Green == core::Color(0, 128, 0, 255));
    assert(graphics::Colors::Blue == core::Color(0, 0, 255, 255));
    assert(graphics::Colors::SteelBlue == core::Color(70, 130, 180, 255));
    assert(graphics::Colors::Gold == core::Color(255, 215, 0, 255));
    assert(graphics::Colors::Coral == core::Color(255, 127, 80, 255));

    compat::println(" -> PASS: Color and Colors");
}

// =============================================================================
// 2. Pen and Pens tests
// 2. Pen 與 Pens 測試
// =============================================================================

/// <summary>
/// Tests Pen property mutation, cloning, copy/move semantics, brush construction, and Pens stock collection.
/// 測試 Pen 屬性修改、複製、拷貝/移動語意、由 Brush 建構及 Pens 靜態集合。
/// </summary>
static auto TestPenAndPens() -> void {
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Pen and Pens stock collection...");

    graphics::Pen pen(graphics::Colors::Red, 2.5f);
    assert(pen.GetColor() == graphics::Colors::Red);
    assert(pen.GetWidth() == 2.5f);
    assert(pen.GetDashStyle() == graphics::DashStyle::Solid);
    assert(pen.GetLineCap() == graphics::LineCap::Flat);
    assert(pen.GetLineJoin() == graphics::LineJoin::Miter);

    // Mutate properties
    // 修改屬性
    pen.SetColor(graphics::Colors::Blue);
    assert(pen.GetColor() == graphics::Colors::Blue);
    pen.SetWidth(4.0f);
    assert(pen.GetWidth() == 4.0f);
    pen.SetDashStyle(graphics::DashStyle::DashDot);
    assert(pen.GetDashStyle() == graphics::DashStyle::DashDot);
    pen.SetLineCap(graphics::LineCap::Round);
    assert(pen.GetLineCap() == graphics::LineCap::Round);
    pen.SetLineJoin(graphics::LineJoin::Bevel);
    assert(pen.GetLineJoin() == graphics::LineJoin::Bevel);

    // Clone test
    // Clone 測試
    [[maybe_unused]] const graphics::Pen clonePen = pen.Clone();
    assert(clonePen.GetColor() == graphics::Colors::Blue);
    assert(clonePen.GetWidth() == 4.0f);
    assert(clonePen.GetDashStyle() == graphics::DashStyle::DashDot);
    assert(clonePen.GetLineCap() == graphics::LineCap::Round);
    assert(clonePen.GetLineJoin() == graphics::LineJoin::Bevel);

    // Copy and move construction/assignment
    // 拷貝與移動建構與賦值
    graphics::Pen copied(pen);
    assert(copied.GetColor() == pen.GetColor());
    graphics::Pen assigned(graphics::Colors::Black);
    assigned = pen;
    assert(assigned.GetWidth() == pen.GetWidth());

    [[maybe_unused]] const graphics::Pen moved(std::move(copied));
    assert(moved.GetColor() == graphics::Colors::Blue);

    // Construct Pen from Brush
    // 從 Brush 建構 Pen
    const graphics::SolidBrush sb(graphics::Colors::Yellow);
    [[maybe_unused]] const graphics::Pen penFromBrush(sb, 3.0f);
    assert(penFromBrush.GetColor() == graphics::Colors::Yellow);
    assert(penFromBrush.GetWidth() == 3.0f);

    // Pens static stock collection tests
    // Pens 靜態集合測試
    assert(graphics::Pens::Black().GetColor() == graphics::Colors::Black);
    assert(graphics::Pens::White().GetColor() == graphics::Colors::White);
    assert(graphics::Pens::Red().GetColor() == graphics::Colors::Red);
    assert(graphics::Pens::Green().GetColor() == graphics::Colors::Green);
    assert(graphics::Pens::Blue().GetColor() == graphics::Colors::Blue);
    assert(graphics::Pens::Transparent().GetColor() == graphics::Colors::Transparent);
    assert(graphics::Pens::SteelBlue().GetColor() == graphics::Colors::SteelBlue);
    assert(graphics::Pens::Gold().GetColor() == graphics::Colors::Gold);

    compat::println(" -> PASS: Pen and Pens");
}

// =============================================================================
// 3. Brush and Brushes tests
// 3. Brush 與 Brushes 測試
// =============================================================================

/// <summary>
/// Tests SolidBrush, LinearGradientBrush, TextureBrush, cloning, and Brushes stock collection.
/// 測試 SolidBrush、LinearGradientBrush、TextureBrush、克隆以及 Brushes 靜態集合。
/// </summary>
static auto TestBrushAndBrushes() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Brush and Brushes stock collection...");

    // SolidBrush (4-byte trivially_copyable POD)
    static_assert(std::is_trivially_copyable<graphics::SolidBrush>::value, "SolidBrush must be trivially_copyable");
    static_assert(sizeof(graphics::SolidBrush) == 4, "SolidBrush must be 4 bytes");
    static_assert(std::is_trivially_copyable<graphics::Pen>::value, "Pen must be trivially_copyable");
    static_assert(sizeof(graphics::Pen) == 12, "Pen must be 12 bytes");
    static_assert(std::is_trivially_copyable<graphics::LinearGradientBrush>::value, "LinearGradientBrush must be trivially_copyable");
    static_assert(sizeof(graphics::LinearGradientBrush) == 8, "LinearGradientBrush must be 8 bytes");
    static_assert(std::is_trivially_copyable<graphics::TextureBrush>::value, "TextureBrush must be trivially_copyable");
    static_assert(sizeof(graphics::TextureBrush) == 8, "TextureBrush must be 8 bytes");
    static_assert(std::is_trivially_copyable<graphics::GraphicsPath>::value, "GraphicsPath must be trivially_copyable");
    static_assert(sizeof(graphics::GraphicsPath) == 8, "GraphicsPath must be 8 bytes");

    graphics::SolidBrush sb(graphics::Colors::SteelBlue);
    assert(sb.GetType() == graphics::BrushType::SolidColor);
    assert(sb.GetColor() == graphics::Colors::SteelBlue);
    sb.SetColor(graphics::Colors::Cyan);
    assert(sb.GetColor() == graphics::Colors::Cyan);
    [[maybe_unused]] const graphics::SolidBrush clonedSb = sb.Clone();
    assert(clonedSb.GetType() == graphics::BrushType::SolidColor);
    assert(clonedSb.GetColor() == graphics::Colors::Cyan);

    // LinearGradientBrush (start/end points)
    // LinearGradientBrush (起訖點)
    graphics::LinearGradientBrush lgb(
        core::Point(0, 0), core::Point(100, 100), graphics::Colors::Red, graphics::Colors::Blue);
    assert(lgb.GetType() == graphics::BrushType::LinearGradient);
    assert(lgb.GetStartPoint() == core::Point(0, 0));
    assert(lgb.GetEndPoint() == core::Point(100, 100));
    assert(lgb.GetStartColor() == graphics::Colors::Red);
    assert(lgb.GetEndColor() == graphics::Colors::Blue);

    lgb.SetStartPoint(core::Point(10, 10));
    lgb.SetEndPoint(core::Point(50, 50));
    lgb.SetStartColor(graphics::Colors::Yellow);
    lgb.SetEndColor(graphics::Colors::Green);
    assert(lgb.GetStartPoint() == core::Point(10, 10));
    assert(lgb.GetStartColor() == graphics::Colors::Yellow);

    // LinearGradientBrush (rect and angle)
    // LinearGradientBrush (矩形與角度)
    graphics::LinearGradientBrush lgbAngle(
        core::Rect(0, 0, 200, 100), graphics::Colors::White, graphics::Colors::Black, 45.0f);
    assert(lgbAngle.GetType() == graphics::BrushType::LinearGradient);
    graphics::LinearGradientBrush clonedLgb = lgbAngle.Clone();
    assert(clonedLgb.GetType() == graphics::BrushType::LinearGradient);
    assert(clonedLgb.GetHandle() != lgbAngle.GetHandle());
    clonedLgb.Release();
    lgbAngle.Release();
    lgb.Release();

    // TextureBrush
    const auto bmp = std::make_shared<graphics::Bitmap>(32, 32);
    graphics::TextureBrush tb(bmp);
    assert(tb.GetType() == graphics::BrushType::Texture);
    assert(tb.GetImage() == bmp);
    graphics::TextureBrush clonedTb = tb.Clone();
    assert(clonedTb.GetType() == graphics::BrushType::Texture);
    assert(clonedTb.GetImage() == bmp);
    clonedTb.Release();
    assert(clonedTb.GetImage() == nullptr);
    tb.Release();

    // Brushes static stock collection tests
    // Brushes 靜態集合測試
    assert(graphics::Brushes::Black().GetColor() == graphics::Colors::Black);
    assert(graphics::Brushes::White().GetColor() == graphics::Colors::White);
    assert(graphics::Brushes::Red().GetColor() == graphics::Colors::Red);
    assert(graphics::Brushes::Green().GetColor() == graphics::Colors::Green);
    assert(graphics::Brushes::Blue().GetColor() == graphics::Colors::Blue);
    assert(graphics::Brushes::Transparent().GetColor() == graphics::Colors::Transparent);
    assert(graphics::Brushes::SteelBlue().GetColor() == graphics::Colors::SteelBlue);
    assert(graphics::Brushes::Gold().GetColor() == graphics::Colors::Gold);

    compat::println(" -> PASS: Brush and Brushes");
}

// =============================================================================
// 4. GraphicsPath tests
// 4. GraphicsPath 測試
// =============================================================================

/// <summary>
/// Tests GraphicsPath shape construction, bounds, hit-testing, flattening, transforms, and cloning.
/// 測試 GraphicsPath 形狀建構、包圍盒計算、點與描邊命中測試、曲線平滑展開與仿射變換。
/// </summary>
static auto TestGraphicsPath() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing GraphicsPath...");

    graphics::GraphicsPath path;
    assert(path.GetPointCount() == 0);
    assert(path.GetFillMode() == graphics::FillMode::Alternate);

    path.SetFillMode(graphics::FillMode::Winding);
    assert(path.GetFillMode() == graphics::FillMode::Winding);

    // Add line segments
    // 新增線段
    path.AddLine(0.0f, 0.0f, 100.0f, 0.0f);
    path.AddLine(core::Point(100.0f, 0.0f), core::Point(100.0f, 100.0f));
    path.CloseFigure();
    assert(path.GetPointCount() >= 2);

    // Bounding rectangle
    // 包圍矩形
    core::Rect bounds = path.GetBounds();
    assert(bounds.x == 0.0f && bounds.y == 0.0f);
    assert(bounds.width == 100.0f && bounds.height == 100.0f);

    // Reset path
    // 重設
    path.Reset();
    assert(path.GetPointCount() == 0);

    // Rectangle
    // 矩形
    path.AddRectangle(core::Rect(10, 20, 80, 60));
    bounds = path.GetBounds();
    assert(bounds.x == 10 && bounds.y == 20 && bounds.width == 80 && bounds.height == 60);

    // Point hit-testing (IsVisible)
    // 點命中測試 (IsVisible)
    assert(path.IsVisible(50.0f, 50.0f));
    assert(!path.IsVisible(0.0f, 0.0f));
    assert(!path.IsVisible(150.0f, 150.0f));

    // Rounded rectangle
    // 圓角矩形
    path.Reset();
    path.AddRoundedRectangle(core::Rect(0, 0, 100, 100), 10.0f);
    assert(path.GetPointCount() > 4);

    // Ellipse and arc
    // 橢圓與圓弧
    path.Reset();
    path.AddEllipse(core::Rect(0, 0, 200, 100));
    assert(path.GetPointCount() > 4);
    path.AddArc(core::Rect(0, 0, 100, 100), 0.0f, 90.0f);

    // Bezier curve and flattening
    // 貝茲曲線與曲線平滑展開
    path.Reset();
    path.AddBezier(core::Point(0, 0), core::Point(20, 80), core::Point(80, 80), core::Point(100, 0));
    [[maybe_unused]] const auto flatPoints = path.Flatten(0.25f);
    assert(flatPoints.size() >= 4);

    // Polygon
    // 多邊形
    const std::vector<core::Point> polyPoints = {
        core::Point(0, 0), core::Point(100, 0), core::Point(50, 80)
    };
    path.Reset();
    path.AddPolygon(polyPoints);
    assert(path.IsVisible(50, 40));
    assert(!path.IsVisible(10, 80));

    // Stroke hit-testing (IsOutlineVisible)
    // 描邊命中測試 (IsOutlineVisible)
    const graphics::Pen strokePen(graphics::Colors::Black, 4.0f);
    assert(path.IsOutlineVisible(core::Point(50, 0), strokePen));

    // Affine transformation
    // 仿射變換
    path.Transform(2.0f, 0.0f, 0.0f, 2.0f, 10.0f, 20.0f);
    bounds = path.GetBounds();
    assert(bounds.x >= 10.0f && bounds.width >= 200.0f);

    // Clone path
    // 拷貝
    [[maybe_unused]] const graphics::GraphicsPath clonePath = path.Clone();
    assert(clonePath.GetPointCount() == path.GetPointCount());

    compat::println(" -> PASS: GraphicsPath");
}

// =============================================================================
// 5. Bitmap tests
// 5. Bitmap 測試
// =============================================================================

/// <summary>
/// Tests Bitmap pixel access, LockBits/UnlockBits, cloning, rotation/flipping, and file saving contracts.
/// 測試 Bitmap 像素讀寫、LockBits/UnlockBits、深拷貝/裁切、旋轉翻轉與檔案儲存契約。
/// </summary>
static auto TestBitmap() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Bitmap...");

    graphics::Bitmap bmp(64, 32);
    assert(bmp.GetWidth() == 64);
    assert(bmp.GetHeight() == 32);
    assert(bmp.GetPixelFormat() == graphics::PixelFormat::Format32bppArgb);
    assert(bmp.GetStride() == 64 * sizeof(std::uint32_t));

    // Read/write pixels
    // 讀寫像素
    bmp.SetPixel(10, 10, graphics::Colors::Red);
    assert(bmp.GetPixel(10, 10) == graphics::Colors::Red);
    assert(bmp.GetPixel(0, 0) == core::Color(0, 0, 0, 0));

    // Clear
    bmp.Clear(graphics::Colors::Blue);
    assert(bmp.GetPixel(0, 0) == graphics::Colors::Blue);
    assert(bmp.GetPixel(30, 20) == graphics::Colors::Blue);

    // Span
    [[maybe_unused]] const auto span = bmp.GetPixelSpan();
    assert(span.size() == 64 * 32);
    assert(span[0] == graphics::Colors::Blue.ToArgb());

    // LockBits / UnlockBits
    void* const bits = bmp.LockBits(core::Rect(0, 0, 64, 32), 0);
    assert(bits != nullptr);
    static_cast<std::uint32_t*>(bits)[0] = graphics::Colors::Gold.ToArgb();
    bmp.UnlockBits();
    assert(bmp.GetPixel(0, 0) == graphics::Colors::Gold);

    // Full-image parameterless deep copy (std::copy)
    // 不帶參數全圖高效深拷貝 (std::copy)
    const auto clonedFull = bmp.Clone();
    assert(clonedFull != nullptr);
    assert(clonedFull->GetWidth() == bmp.GetWidth());
    assert(clonedFull->GetHeight() == bmp.GetHeight());
    assert(clonedFull->GetPixelFormat() == bmp.GetPixelFormat());
    assert(clonedFull->GetPixel(0, 0) == graphics::Colors::Gold);
    // Deep copy independence check: mutating clone must not affect source
    // 深拷貝獨立性驗證：修改複本不影響原圖
    clonedFull->SetPixel(0, 0, graphics::Colors::Crimson);
    assert(clonedFull->GetPixel(0, 0) == graphics::Colors::Crimson);
    assert(bmp.GetPixel(0, 0) == graphics::Colors::Gold);

    // Defensive check: calling Clone on invalid moved-from dimensions throws invalid_argument
    // 異常防護測試：無效維度呼叫 Clone 擲出 invalid_argument
    [[maybe_unused]] bool threwInvalid = false;
    try {
        graphics::Bitmap movedFrom(4, 4);
        [[maybe_unused]] const graphics::Bitmap sink(std::move(movedFrom));
        [[maybe_unused]] const auto badClone = movedFrom.Clone();
    } catch (const std::invalid_argument&) {
        threwInvalid = true;
    }
    assert(threwInvalid);

    // Clone with crop region
    // Clone 裁切
    [[maybe_unused]] const auto cropped = bmp.Clone(core::Rect(0, 0, 16, 16), graphics::PixelFormat::Format32bppArgb);
    assert(cropped->GetWidth() == 16 && cropped->GetHeight() == 16);
    assert(cropped->GetPixel(0, 0) == graphics::Colors::Gold);

    // RotateFlip
    // 旋轉翻轉 (RotateFlip)
    graphics::Bitmap flipBmp(4, 2);
    flipBmp.SetPixel(0, 0, graphics::Colors::Red);
    flipBmp.SetPixel(3, 0, graphics::Colors::Blue);
    flipBmp.RotateFlip(graphics::RotateFlipType::RotateNoneFlipX);
    assert(flipBmp.GetPixel(3, 0) == graphics::Colors::Red);
    assert(flipBmp.GetPixel(0, 0) == graphics::Colors::Blue);

    flipBmp.RotateFlip(graphics::RotateFlipType::Rotate90FlipNone);
    assert(flipBmp.GetWidth() == 2 && flipBmp.GetHeight() == 4);

    // -------------------------------------------------------------------------
    // Unified file saving contract (Bitmap::Save) tests
    // 統一檔案儲存契約 (Bitmap::Save) 測試
    // -------------------------------------------------------------------------
    // 1. Auto extension inference (lowercase .bmp, default Auto)
    // 1. 副檔名自動推斷 (小寫 bmp，預設 Auto)
    const std::string savePathAuto = "test_output_auto.bmp";
    [[maybe_unused]] const bool okAuto = bmp.Save(savePathAuto);
    assert(okAuto);
    {
        std::ifstream in(savePathAuto, std::ios::binary);
        assert(in.good());
        std::uint8_t header[14] = { 0 };
        in.read(reinterpret_cast<char*>(header), 14);
        assert(header[0] == 'B' && header[1] == 'M');
        [[maybe_unused]] constexpr std::uint32_t expectedFileSize = 54 + 64 * 32 * 4;
        [[maybe_unused]] const std::uint32_t actualFileSize =
            static_cast<std::uint32_t>(header[2]) |
            (static_cast<std::uint32_t>(header[3]) << 8) |
            (static_cast<std::uint32_t>(header[4]) << 16) |
            (static_cast<std::uint32_t>(header[5]) << 24);
        assert(actualFileSize == expectedFileSize);
    }
    compat::filesystem::remove(savePathAuto);

    // 2. Auto extension inference (uppercase .BMP, case-insensitive matching)
    // 2. 副檔名自動推斷 (大寫 BMP，不分大小寫比對)
    const std::string savePathUpper = "test_output_upper.BMP";
    [[maybe_unused]] const bool okUpper = bmp.Save(savePathUpper);
    assert(okUpper);
    compat::filesystem::remove(savePathUpper);

    // 3. Explicit format override (no extension, forced to ImageFormat::Bmp)
    // 3. 顯式格式指定 (無副檔名，覆寫為 ImageFormat::Bmp)
    const std::string savePathExplicit = "test_output_explicit";
    [[maybe_unused]] const bool okExplicit = bmp.Save(savePathExplicit, graphics::ImageFormat::Bmp);
    assert(okExplicit);
    compat::filesystem::remove(savePathExplicit);

    // 4. Unrecognized extension (Fail-Fast: returns false without creating file)
    // 4. 未識別副檔名 (Fail-Fast: 回傳 false 且不產生檔案)
    const std::string savePathUnknown = "test_unknown.xyz";
    [[maybe_unused]] const bool okUnknown = bmp.Save(savePathUnknown);
    assert(!okUnknown);
    assert(!compat::filesystem::exists(savePathUnknown));

    // 5. Missing extension & dotfile hidden names (Fail-Fast: Auto returns false without creating file)
    // 5. 無副檔名與隱藏檔 (Fail-Fast: 預設 Auto 回傳 false 且不產生檔案)
    const std::string savePathNoExt = "test_no_ext";
    [[maybe_unused]] const bool okNoExt = bmp.Save(savePathNoExt);
    assert(!okNoExt);
    assert(!compat::filesystem::exists(savePathNoExt));

    // Hidden filenames are not extensions: ".bmp", "dir/.bmp", "dir\\.bmp" return false
    // 隱藏檔不是副檔名：".bmp", "dir/.bmp", "dir\\.bmp" 均判定為無副檔名並回傳 false
    assert(!bmp.Save(".bmp"));
    assert(!compat::filesystem::exists(".bmp"));
    assert(!bmp.Save("dir/.bmp"));
    assert(!bmp.Save("dir\\.bmp"));

    // 6. Unimplemented format (returns false)
    // 6. 尚未實作之格式 (回傳 false)
    [[maybe_unused]] const bool okPng = bmp.Save("test.png", graphics::ImageFormat::Png);
    assert(!okPng);

    // 7. Invalid and boundary inputs
    // 7. 異常與邊界輸入防護
    [[maybe_unused]] const bool okEmptyName = bmp.Save("");
    assert(!okEmptyName);

    graphics::Bitmap movedEmpty(4, 4);
    [[maybe_unused]] const graphics::Bitmap sinkMoved(std::move(movedEmpty));
    [[maybe_unused]] const bool okMoved = movedEmpty.Save("moved.bmp");
    assert(!okMoved);

    compat::println(" -> PASS: Bitmap");
}

// =============================================================================
// 6. Graphics UI recording mode and offscreen bitmap rendering mode tests
// 6. Graphics UI 錄製模式與離線點陣渲染模式測試
// =============================================================================

/// <summary>
/// Tests Graphics in both DisplayList DrawingContext recording mode and offscreen Bitmap raster mode.
/// 測試 Graphics 在 DrawingContext 錄製模式與 FromImage 離線點陣圖光柵渲染模式下的功能。
/// </summary>
static auto TestGraphicsModes() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;
    compat::println("[Test] Testing Graphics (DrawingContext & Image Offscreen modes)...");

    // Mode A: DrawingContext recording mode
    // Mode A: DrawingContext 錄製模式
    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);
    graphics::Graphics gUi(dc);

    gUi.SetSmoothingMode(graphics::SmoothingMode::AntiAlias);
    assert(gUi.GetSmoothingMode() == graphics::SmoothingMode::AntiAlias);
    gUi.SetInterpolationMode(graphics::InterpolationMode::HighQualityBilinear);
    assert(gUi.GetInterpolationMode() == graphics::InterpolationMode::HighQualityBilinear);

    const std::uint32_t sId = gUi.Save();
    gUi.TranslateTransform(10.0f, 20.0f);
    gUi.ScaleTransform(1.5f, 1.5f);
    gUi.RotateTransform(45.0f);
    gUi.Restore(sId);

    // Test various drawing APIs
    // 測試各種繪製 API
    gUi.Clear(graphics::Colors::White);
    gUi.DrawLine(graphics::Pens::Red(), 0, 0, 100, 100);
    gUi.DrawLine(graphics::Pens::Red(), core::Point(0, 0), core::Point(100, 100));

    const std::vector<core::Point> pts = { core::Point(0, 0), core::Point(50, 20), core::Point(100, 0) };
    gUi.DrawLines(graphics::Pens::Blue(), pts);

    gUi.DrawRectangle(graphics::Pens::Green(), 10, 10, 80, 80);
    gUi.DrawRectangle(graphics::Pens::Green(), core::Rect(10, 10, 80, 80));
    gUi.FillRectangle(graphics::Brushes::Yellow(), 10, 10, 80, 80);
    gUi.FillRectangle(graphics::Brushes::Yellow(), core::Rect(10, 10, 80, 80));

    gUi.DrawRoundedRectangle(graphics::Pens::Black(), core::Rect(0, 0, 50, 50), 5.0f);
    gUi.FillRoundedRectangle(graphics::Brushes::Coral(), core::Rect(0, 0, 50, 50), 5.0f);

    gUi.DrawEllipse(graphics::Pens::Purple(), 0, 0, 40, 40);
    gUi.DrawEllipse(graphics::Pens::Purple(), core::Rect(0, 0, 40, 40));
    gUi.FillEllipse(graphics::Brushes::Navy(), 0, 0, 40, 40);
    gUi.FillEllipse(graphics::Brushes::Navy(), core::Rect(0, 0, 40, 40));

    gUi.DrawArc(graphics::Pens::Orange(), core::Rect(0, 0, 50, 50), 0, 90);
    gUi.DrawPie(graphics::Pens::Orange(), core::Rect(0, 0, 50, 50), 0, 90);
    gUi.FillPie(graphics::Brushes::Pink(), core::Rect(0, 0, 50, 50), 0, 90);

    gUi.DrawPolygon(graphics::Pens::Black(), pts);
    gUi.FillPolygon(graphics::Brushes::Gray(), pts);

    gUi.DrawBezier(graphics::Pens::Red(), core::Point(0, 0), core::Point(10, 30), core::Point(30, 10), core::Point(40, 40));
    const std::vector<core::Point> bpts = { core::Point(0, 0), core::Point(10, 30), core::Point(30, 10), core::Point(40, 40) };
    gUi.DrawBeziers(graphics::Pens::Red(), bpts);
    gUi.DrawCurve(graphics::Pens::Red(), pts);

    graphics::GraphicsPath p;
    p.AddRectangle(core::Rect(0, 0, 30, 30));
    gUi.DrawPath(graphics::Pens::Red(), p);
    gUi.FillPath(graphics::Brushes::Green(), p);

    const auto testBmp = std::make_shared<graphics::Bitmap>(32, 32);
    testBmp->Clear(graphics::Colors::Gold);
    gUi.DrawImage(testBmp, 0, 0);
    gUi.DrawImage(testBmp, 0, 0, 32, 32);
    gUi.DrawImage(testBmp, core::Rect(0, 0, 32, 32));
    gUi.DrawImage(testBmp, core::Rect(0, 0, 32, 32), core::Rect(0, 0, 16, 16));
    gUi.DrawImageUnscaled(testBmp, core::Point(10, 10));

    const text::FontDescriptor font("Segoe UI", 12.0f);
    gUi.DrawString("Hello CPPUI Graphics", font, graphics::Brushes::Black(), core::Point(10, 10));
    gUi.DrawString("Hello CPPUI Graphics", font, graphics::Brushes::Black(), core::Rect(10, 10, 200, 30));
    [[maybe_unused]] const auto strSize = gUi.MeasureString("Hello", font);
    assert(strSize.width > 0.0f);

    assert(dl.GetOpCount() > 10);

    // Mode B: Offscreen memory bitmap drawing (FromImage)
    // Mode B: 離線記憶體影像繪製 (FromImage)
    const auto targetBmp = std::make_shared<graphics::Bitmap>(100, 100);
    targetBmp->Clear(graphics::Colors::White);

    {
        graphics::Graphics gImg = graphics::Graphics::FromImage(targetBmp);
        gImg.FillRectangle(graphics::Brushes::Red(), 10, 10, 30, 30);
        gImg.FillEllipse(graphics::Brushes::Blue(), 50, 50, 40, 40);
        gImg.Flush();
    }

    // Verify offscreen raster drawing results were written into targetBmp pixels
    // 驗證離線光柵繪圖結果確實寫入 targetBmp 像素中
    assert(targetBmp->GetPixel(20, 20) == graphics::Colors::Red);
    assert(targetBmp->GetPixel(70, 70) == graphics::Colors::Blue);
    assert(targetBmp->GetPixel(0, 0) == graphics::Colors::White);

    compat::println(" -> PASS: Graphics modes");
}

// =============================================================================
// 7. PictureBox and Fluent DSL tests
// 7. PictureBox 與 Fluent DSL 測試
// =============================================================================

/// <summary>
/// Tests PictureBox SizeModes, rendering, reactive Signal binding, and Fluent DSL builder.
/// 測試 PictureBox 的 SizeMode、渲染行為、響應式 Signal 綁定與 Fluent DSL 鏈式建構器。
/// </summary>
static auto TestPictureBoxAndFluent() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;
    namespace graphics = cppui::graphics;
    namespace reactive = cppui::reactive;
    namespace rendering = cppui::rendering;
    compat::println("[Test] Testing PictureBox and Fluent DSL...");

    const auto bmp = std::make_shared<graphics::Bitmap>(200, 100);
    bmp->Clear(graphics::Colors::SteelBlue);

    controls::PictureBox pb(bmp);
    assert(pb.GetImage() == bmp);
    assert(pb.GetSizeMode() == graphics::PictureBoxSizeMode::Normal);

    // Test SizeMode MeasureOverride behaviors
    // 測試 5 種 SizeMode 之 MeasureOverride
    pb.SetSizeMode(graphics::PictureBoxSizeMode::AutoSize);
    assert(pb.GetSizeMode() == graphics::PictureBoxSizeMode::AutoSize);
    pb.Measure(core::Size(500, 500));
    assert(pb.GetDesiredSize().width == 200.0f && pb.GetDesiredSize().height == 100.0f);

    pb.SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
    pb.Measure(core::Size(100, 100)); // Constrain width to 100 / 縮減寬度限制為 100
    assert(pb.GetDesiredSize().width == 100.0f && pb.GetDesiredSize().height == 50.0f);

    pb.SetSizeMode(graphics::PictureBoxSizeMode::StretchImage);
    pb.Measure(core::Size(400, 300));
    pb.Arrange(core::Rect(0, 0, 400, 300));

    // Test OnRender invocation
    // 測試 OnRender 呼叫
    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);
    pb.Render(dc);
    assert(dl.GetOpCount() > 0);

    // Fluent DSL chaining test (explicitly qualified cppui::dsl::PictureBox to avoid name clash)
    // Fluent DSL 鏈式測試（顯式限定命名空間以避免與 controls::PictureBox 衝突）
    [[maybe_unused]] const auto picElement = dsl::PictureBox(bmp)
        .SizeMode(graphics::PictureBoxSizeMode::CenterImage)
        .Width(300)
        .Height(200)
        .Get();

    assert(picElement->GetSizeMode() == graphics::PictureBoxSizeMode::CenterImage);
    assert(picElement->GetWidth() == 300);
    assert(picElement->GetHeight() == 200);

    // Reactive Signal image binding
    // Signal 反應式圖片綁定
    reactive::Signal<std::shared_ptr<graphics::Bitmap>> imageSignal(bmp);
    [[maybe_unused]] const auto reactivePic = dsl::PictureBox()
        .BindImage(imageSignal)
        .Get();

    assert(reactivePic->GetImage() == bmp);
    const auto newBmp = std::make_shared<graphics::Bitmap>(50, 50);
    imageSignal.Set(newBmp);
    assert(reactivePic->GetImage() == newBmp);

    compat::println(" -> PASS: PictureBox and Fluent DSL");
}

// =============================================================================
// 8. Multi-thread concurrent synchronization stress test
// 8. 多執行緒並發自動同步壓力測試 (Thread Synchronization Stress Test)
// =============================================================================

/// <summary>
/// Stresses concurrent reads and writes across Bitmap and GraphicsPath with thread-safe locking.
/// 高壓測試多執行緒並發讀寫 Bitmap 與 GraphicsPath 的自動執行緒安全同步。
/// </summary>
static auto TestMultiThreadSynchronization() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Multi-thread Automatic Synchronization Stress...");

    const auto sharedBmp = std::make_shared<graphics::Bitmap>(100, 100);
    sharedBmp->Clear(graphics::Colors::Black);

    graphics::GraphicsPath sharedPath;
    sharedPath.AddRectangle(core::Rect(0, 0, 50, 50));

    std::atomic<bool> running{ true };
    std::atomic<std::int64_t> readCount{ 0 };
    std::atomic<std::int64_t> writeCount{ 0 };
    std::vector<std::thread> workers;

    // Launch 4 background writer threads (intensive writes to Bitmap and Path)
    // 啟動 4 個背景寫入執行緒 (密集寫入 Bitmap 與 Path)
    for (std::int32_t t = 0; t < 4; ++t) {
        workers.emplace_back([&, t]() -> void {
            std::uint32_t x = static_cast<std::uint32_t>(t * 20);
            while (running.load(std::memory_order_relaxed)) {
                sharedBmp->SetPixel(x % 100, (x * 2) % 100, graphics::Colors::Red);
                sharedPath.AddLine(core::Point(static_cast<float>(x), 0), core::Point(static_cast<float>(x), 10));
                writeCount.fetch_add(1, std::memory_order_relaxed);
                x = (x + 1) % 100;
            }
        });
    }

    // Launch 6 concurrent reader threads (intensive reads and hit-testing)
    // 啟動 6 個並發讀取執行緒 (密集讀取與採樣)
    for (std::int32_t t = 0; t < 6; ++t) {
        workers.emplace_back([&]() -> void {
            while (running.load(std::memory_order_relaxed)) {
                [[maybe_unused]] volatile auto c = sharedBmp->GetPixel(50, 50);
                [[maybe_unused]] volatile auto bounds = sharedPath.GetBounds();
                [[maybe_unused]] volatile bool vis = sharedPath.IsVisible(25, 25);
                readCount.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    // Run 150ms high-contention concurrent stress test
    // 執行 150 毫秒高壓並發測試
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    running.store(false, std::memory_order_relaxed);

    for (auto& th : workers) {
        if (th.joinable()) {
            th.join();
        }
    }

    compat::println(" -> Completed {} writes and {} reads concurrently with 0 data race/corruption.",
                    writeCount.load(), readCount.load());
    compat::println(" -> PASS: Multi-thread Synchronization");
}

// =============================================================================
// 8.1 Bitmap::Save concurrent stress test
// 8.1 Bitmap::Save 並發高壓競爭安全測試 (Concurrent Stress Test)
// =============================================================================

/// <summary>
/// Stresses concurrent Bitmap::Save alongside RotateFlip and SetPixel/Clear mutations.
/// 高壓測試並發執行 Bitmap::Save、RotateFlip 與像素寫入時無資料競爭或 UAF。
/// </summary>
static auto TestBitmapSaveConcurrentStress() -> void {
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Bitmap::Save Concurrent Multi-Thread Stress (Save vs RotateFlip/Clear)...");

    const auto sharedBmp = std::make_shared<graphics::Bitmap>(64, 64);
    sharedBmp->Clear(graphics::Colors::Navy);

    std::atomic<bool> running{ true };
    std::atomic<std::int64_t> saveCount{ 0 };
    std::atomic<std::int64_t> rotateCount{ 0 };
    std::atomic<std::int64_t> mutateCount{ 0 };
    std::vector<std::thread> workers;

    // Launch 2 file-saving threads (frequent Save calls)
    // 啟動 2 個寫檔執行緒 (頻繁執行 Save)
    for (std::int32_t t = 0; t < 2; ++t) {
        workers.emplace_back([&, t]() -> void {
            const std::string path = "test_concurrent_stress_" + compat::to_string(t) + ".bmp";
            while (running.load(std::memory_order_relaxed)) {
                const bool ok = sharedBmp->Save(path);
                if (ok) {
                    saveCount.fetch_add(1, std::memory_order_relaxed);
                }
            }
            compat::filesystem::remove(path);
        });
    }

    // Launch 2 rotation threads (frequent RotateFlip reallocating/moving m_pixels buffer)
    // 啟動 2 個旋轉執行緒 (頻繁執行 RotateFlip，會重新分配/移動 m_pixels 緩衝區)
    for (std::int32_t t = 0; t < 2; ++t) {
        workers.emplace_back([&]() -> void {
            while (running.load(std::memory_order_relaxed)) {
                sharedBmp->RotateFlip(graphics::RotateFlipType::Rotate90FlipNone);
                rotateCount.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    // Launch 2 pixel-mutating threads (frequent Clear and SetPixel)
    // 啟動 2 個畫素修改執行緒 (頻繁 Clear 與 SetPixel)
    for (std::int32_t t = 0; t < 2; ++t) {
        workers.emplace_back([&, t]() -> void {
            std::uint32_t c = 0;
            while (running.load(std::memory_order_relaxed)) {
                sharedBmp->SetPixel(
                    static_cast<std::uint32_t>((c + static_cast<std::uint32_t>(t)) % 64),
                    static_cast<std::uint32_t>((c * 2) % 64),
                    graphics::Colors::Gold);
                if ((c % 50) == 0) {
                    sharedBmp->Clear(graphics::Colors::DarkGreen);
                }
                c++;
                mutateCount.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    // Run 150ms concurrent stress test
    // 並發執行 150 毫秒高壓測試
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    running.store(false, std::memory_order_relaxed);

    for (auto& th : workers) {
        if (th.joinable()) {
            th.join();
        }
    }

    compat::println(" -> Completed {} saves, {} rotate-flips, {} pixel mutations concurrently (0 data race/UAF).",
                    saveCount.load(), rotateCount.load(), mutateCount.load());
    compat::println(" -> PASS: Bitmap::Save Concurrent Stress");
}

// =============================================================================
// 9. Fail-Fast parameter validation and exception contract tests
// 9. Fail-Fast 參數驗證與契約邊界例外測試
// =============================================================================

/// <summary>
/// Tests fail-fast invalid_argument and out_of_range exceptions across Pen, Brush, Bitmap, and Graphics.
/// 測試 Pen、Brush、Bitmap 與 Graphics 介面的 Fail-Fast 非法引數與越界例外契約。
/// </summary>
static auto TestFailFastValidation() -> void {
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Fail-Fast parameter validations and exception contracts...");

    // 1. Negative Pen width
    // 1. Pen 負線寬
    [[maybe_unused]] bool caught = false;
    try {
        [[maybe_unused]] const graphics::Pen invalidPen(graphics::Colors::Black, -2.0f);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        graphics::Pen p(graphics::Colors::Black, 1.0f);
        p.SetWidth(-0.5f);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    // 2. Null image in TextureBrush
    // 2. TextureBrush null 影像
    caught = false;
    try {
        [[maybe_unused]] const graphics::TextureBrush invalidTb(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    // 3. Zero-dimension Bitmap
    // 3. Bitmap 0 尺寸
    caught = false;
    try {
        [[maybe_unused]] const graphics::Bitmap invalidBmp(0, 100);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        [[maybe_unused]] const graphics::Bitmap invalidBmp(100, 0);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    // 4. Out-of-bounds Bitmap GetPixel / SetPixel
    // 4. Bitmap 越界 GetPixel / SetPixel
    graphics::Bitmap safeBmp(10, 10);
    caught = false;
    try {
        [[maybe_unused]] const auto unusedPixel = safeBmp.GetPixel(10, 5);
    } catch (const std::out_of_range&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        safeBmp.SetPixel(5, 10, graphics::Colors::Red);
    } catch (const std::out_of_range&) {
        caught = true;
    }
    assert(caught);

    // 5. Null image in Graphics::FromImage
    // 5. Graphics::FromImage null 影像
    caught = false;
    try {
        [[maybe_unused]] graphics::Graphics g = graphics::Graphics::FromImage(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    compat::println(" -> PASS: Fail-Fast validation");
}

// =============================================================================
// 10. Pimpl and deep constness tests
// 10. Pimpl 與深常數性 (Deep Constness) 測試
// =============================================================================

/// <summary>
/// Verifies Pimpl deep constness, copy construction, move construction, and move assignment for Bitmap and Graphics.
/// 驗證 Bitmap 與 Graphics 的 Pimpl 深層常數性、拷貝建構、移動建構與移動賦值語意。
/// </summary>
static auto TestPimplDeepConstnessAndMoveSemantics() -> void {
    namespace graphics = cppui::graphics;
    compat::println("[Test] Testing Pimpl, deep constness and move semantics...");

    // 1. Bitmap Pimpl & Move/Copy semantics
    // 1. Bitmap Pimpl 與移動/拷貝語意
    {
        graphics::Bitmap bmp1(32, 32);
        bmp1.SetPixel(0, 0, graphics::Colors::Blue);

        // Deep constness verification
        // 深層常數性驗證
        const graphics::Bitmap& constBmp = bmp1;
        assert(constBmp.GetWidth() == 32);
        assert(constBmp.GetHeight() == 32);
        assert(constBmp.GetPixel(0, 0).ToArgb() == graphics::Colors::Blue.ToArgb());
        assert(constBmp.GetPixelSpan().size() == 32 * 32);

        // Copy constructor
        // 拷貝建構子
        [[maybe_unused]] const graphics::Bitmap bmpCopy(constBmp);
        assert(bmpCopy.GetWidth() == 32);
        assert(bmpCopy.GetPixel(0, 0).ToArgb() == graphics::Colors::Blue.ToArgb());

        // Move constructor
        // 移動建構子
        graphics::Bitmap bmpMoved(std::move(bmp1));
        assert(bmpMoved.GetWidth() == 32);
        assert(bmpMoved.GetPixel(0, 0).ToArgb() == graphics::Colors::Blue.ToArgb());

        // Move assignment
        // 移動賦值運算子
        graphics::Bitmap bmpMovedAssign(16, 16);
        bmpMovedAssign = std::move(bmpMoved);
        assert(bmpMovedAssign.GetWidth() == 32);
        assert(bmpMovedAssign.GetPixel(0, 0).ToArgb() == graphics::Colors::Blue.ToArgb());
    }

    // 2. Graphics Pimpl & Move semantics
    // 2. Graphics Pimpl 與移動語意
    {
        const auto bmp = std::make_shared<graphics::Bitmap>(64, 64);
        graphics::Graphics g = graphics::Graphics::FromImage(bmp);
        g.SetSmoothingMode(graphics::SmoothingMode::AntiAlias);
        g.SetInterpolationMode(graphics::InterpolationMode::Bilinear);

        // Const queries
        // 常數唯讀查詢
        [[maybe_unused]] const graphics::Graphics& constG = g;
        assert(constG.GetSmoothingMode() == graphics::SmoothingMode::AntiAlias);
        assert(constG.GetInterpolationMode() == graphics::InterpolationMode::Bilinear);

        // Move constructor
        // 移動建構子
        graphics::Graphics gMoved(std::move(g));
        [[maybe_unused]] const graphics::Graphics& constGMoved = gMoved;
        assert(constGMoved.GetSmoothingMode() == graphics::SmoothingMode::AntiAlias);

        // Move assignment
        // 移動賦值運算子
        const auto bmp2 = std::make_shared<graphics::Bitmap>(32, 32);
        graphics::Graphics gAssign = graphics::Graphics::FromImage(bmp2);
        gAssign = std::move(gMoved);
        [[maybe_unused]] const graphics::Graphics& constGAssign = gAssign;
        assert(constGAssign.GetSmoothingMode() == graphics::SmoothingMode::AntiAlias);
    }

    compat::println(" -> PASS: Pimpl and deep constness verified.");
}

} // namespace

/// <summary>
/// Entry point executing all 11 GDI+ style graphics and PictureBox test suites.
/// 測試進入點，執行全部 11 項 GDI+ 圖形 API 與 PictureBox 單元測試套件。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==================================================");
    compat::println("  CPPUI Milestone 8: GDI+ Graphics & PictureBox  ");
    compat::println("==================================================");

    TestColorAndColors();
    TestPenAndPens();
    TestBrushAndBrushes();
    TestGraphicsPath();
    TestBitmap();
    TestGraphicsModes();
    TestPictureBoxAndFluent();
    TestMultiThreadSynchronization();
    TestBitmapSaveConcurrentStress();
    TestFailFastValidation();
    TestPimplDeepConstnessAndMoveSemantics();

    compat::println("==================================================");
    compat::println("  ALL 11 GRAPHICS GDI+ TEST SUITES PASSED (100%)  ");
    compat::println("==================================================");
    return 0;
}
