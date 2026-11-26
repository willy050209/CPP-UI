// filepath: tests/text_pipeline_test.cpp
/**
 * @file text_pipeline_test.cpp
 * @brief Unit tests for the text pipeline covering FontManager, TextShaper, BiDiAnalyzer, LineBreaker, TextLayout, hit-testing, and benchmarks.
 *        文字管線（字型管理器、塑形、BiDi、換行、版面配置、命中測試與基準測試）單元測試。
 */

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/FontManager.hpp"
#include "ui/text/TextShaper.hpp"
#include "ui/text/BiDiAnalyzer.hpp"
#include "ui/text/LineBreaker.hpp"
#include "ui/text/TextLayout.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#include "../src/text/FallbackFontMetrics.hpp"

/// <summary>
/// Entry point executing M3 text pipeline automated tests and benchmarks.
/// 測試進入點，執行 M3 文字管線全自動化單元測試與效能基準測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace text = cppui::text;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    compat::println("=================================================");
    compat::println(" [CPPUI M3] Text Pipeline Full Automated Tests   ");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // 1. FontManager tests
    // 1. FontManager 測試
    // -------------------------------------------------------------------------
    compat::println("[Test 1] FontManager Query & Metrics...");
    text::FontManager& fm = text::FontManager::Get();
    const text::FontDescriptor defFont = fm.GetDefaultFont(16.0f);
    assert(!defFont.GetFamily().empty());
    assert(defFont.GetSize() == 16.0f);

    const text::FontDescriptor zhFont = fm.GetDefaultChineseFont(16.0f);
    assert(!zhFont.GetFamily().empty());

    const text::FontDescriptor monoFont = fm.GetDefaultMonospaceFont(14.0f);
    assert(!monoFont.GetFamily().empty());

    const text::FontMetrics metrics = fm.GetFontMetrics(defFont);
    assert(metrics.ascent > 0.0f);
    assert(metrics.descent > 0.0f);
    assert(metrics.GetLineHeight() > 0.0f);
    compat::println("  [PASS] Default font: {}, Chinese font: {}, Monospace: {}",
                    defFont.GetFamily(), zhFont.GetFamily(), monoFont.GetFamily());
    compat::println("  [PASS] Metrics: ascent={:.1f}, descent={:.1f}, lineHeight={:.1f}",
                    metrics.ascent, metrics.descent, metrics.GetLineHeight());

    // 1.1 Test global default font overrides and reset
    // 1.1 測試全域字型設定與重設
    fm.SetDefaultFontFamily("Inter");
    assert(fm.GetDefaultFont(16.0f).GetFamily() == "Inter");

    fm.SetDefaultChineseFontFamily("Noto Sans TC");
    assert(fm.GetDefaultChineseFont(16.0f).GetFamily() == "Noto Sans TC");

    fm.SetDefaultMonospaceFontFamily("JetBrains Mono");
    assert(fm.GetDefaultMonospaceFont(14.0f).GetFamily() == "JetBrains Mono");

    fm.ResetDefaultFonts();
    assert(fm.GetDefaultFont(16.0f).GetFamily() != "Inter");

    // 1.2 Test Fail-Fast parameter guards
    // 1.2 測試 Fail-Fast 防護
    [[maybe_unused]] bool caughtEmptyFont = false;
    try {
        fm.SetDefaultFontFamily("");
    } catch (const std::invalid_argument&) {
        caughtEmptyFont = true;
    }
    assert(caughtEmptyFont);

    [[maybe_unused]] bool caughtNonExistentFile = false;
    try {
        fm.RegisterFontFile("non_existent_test_font.ttf");
    } catch (const std::invalid_argument&) {
        caughtNonExistentFile = true;
    }
    assert(caughtNonExistentFile);

    // 1.3 Test in-memory font registration
    // 1.3 測試記憶體字型註冊
    const std::uint8_t mockFontData[] = { 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    const compat::span<const std::uint8_t> fontSpan(mockFontData, sizeof(mockFontData));
    fm.RegisterFontFromMemory(fontSpan, "CustomMockFont");
    assert(fm.HasFontFamily("CustomMockFont"));
    [[maybe_unused]] const auto registered = fm.GetRegisteredFontFamilies();
    assert(std::find(registered.begin(), registered.end(), "CustomMockFont") != registered.end());
    compat::println("  [PASS] FontManager unified font loading & custom defaults verified.");

    // -------------------------------------------------------------------------
    // 2. TextShaper character shaping test
    // 2. TextShaper 字符塑形測試
    // -------------------------------------------------------------------------
    compat::println("[Test 2] TextShaper Shaping (Latin, CJK, Emoji)...");
    text::TextShaper shaper;
    const compat::string_view sampleText = "Hello 世界! 🚀";
    const std::vector<text::ShapedRun> runs = shaper.Shape(sampleText, defFont);
    assert(!runs.empty());

    std::size_t totalGlyphs = 0;
    float shapedWidth = 0.0f;
    for (const auto& run : runs) {
        totalGlyphs += run.GetGlyphCount();
        shapedWidth += run.GetTotalWidth();
        [[maybe_unused]] const compat::span<const text::ShapedGlyph> glyphSpan = run.GetGlyphs();
        assert(glyphSpan.size() == run.GetGlyphCount());
    }
    assert(totalGlyphs > 0);
    assert(shapedWidth > 0.0f);
    compat::println("  [PASS] Shaped '{}': {} runs, {} glyphs, totalWidth={:.2f}",
                    sampleText, runs.size(), totalGlyphs, shapedWidth);

    // -------------------------------------------------------------------------
    // 3. BiDiAnalyzer bidirectional text analysis test
    // 3. BiDiAnalyzer 雙向文字分析測試
    // -------------------------------------------------------------------------
    compat::println("[Test 3] BiDiAnalyzer (LTR, RTL, Mixed)...");
    text::BiDiAnalyzer bidi;
    const compat::string_view ltrText = "Hello World 123";
    [[maybe_unused]] const std::vector<text::BiDiRun> ltrRuns = bidi.Analyze(ltrText);
    assert(!ltrRuns.empty());
    assert(ltrRuns[0].isRtl == false);
    assert(bidi.DetectBaseDirection(ltrText) == text::BiDiDirection::LeftToRight);

    // Arabic text (مرحبا)
    // 阿拉伯文 (مرحبا)
    const compat::string_view rtlText = "\xd9\x85\xd8\xb1\xd8\xad\xd8\xa8\xd8\xa7";
    [[maybe_unused]] const std::vector<text::BiDiRun> rtlRuns = bidi.Analyze(rtlText);
    assert(!rtlRuns.empty());
    assert(rtlRuns[0].isRtl == true);
    assert(bidi.DetectBaseDirection(rtlText) == text::BiDiDirection::RightToLeft);

    // Mixed directional runs
    // 混排
    const compat::string_view mixedText = "Welcome مرحبا to CPPUI";
    const std::vector<text::BiDiRun> mixedRuns = bidi.Analyze(mixedText);
    assert(mixedRuns.size() >= 3);
    assert(bidi.DetectBaseDirection(mixedText) == text::BiDiDirection::Mixed);
    compat::println("  [PASS] BiDi analysis detected {} runs in mixed text", mixedRuns.size());

    // -------------------------------------------------------------------------
    // 4. LineBreaker word and break-opportunity test
    // 4. LineBreaker 換行斷詞測試
    // -------------------------------------------------------------------------
    compat::println("[Test 4] LineBreaker Unicode UAX #14 Rules...");
    text::LineBreaker breaker;
    const compat::string_view breakSample = "Hello World\n這是測試，標點符號禁則。";
    const std::vector<text::LineBreak> breaks = breaker.FindBreaks(breakSample);
    assert(!breaks.empty());

    [[maybe_unused]] bool foundMustBreak = false;
    for (const auto& lb : breaks) {
        if (lb.opportunity == text::BreakOpportunity::MustBreak) {
            foundMustBreak = true;
            break;
        }
    }
    assert(foundMustBreak);
    compat::println("  [PASS] LineBreaker identified {} breakpoints (hard break confirmed)", breaks.size());

    // -------------------------------------------------------------------------
    // 5. TextLayoutEngine & TextLayout multiline layout and measurement test
    // 5. TextLayoutEngine & TextLayout 多行排版與度量測試
    // -------------------------------------------------------------------------
    compat::println("[Test 5] TextLayoutEngine Layout Creation & Multiline Wrapping...");
    text::TextLayoutEngine& engine = text::TextLayoutEngine::Get();
    const compat::string_view longText =
        "CPPUI is a modern C++ cross-platform UI framework designed with high performance and zero memory fragmentation in mind. 它具備工業級文字排版能力。";

    // Constrain width to 200px with automatic word wrapping
    // 限制寬度 200px 自動折行
    const text::TextLayout wrapLayout = engine.CreateLayout(
        longText, defFont, 200.0f, 1000.0f,
        text::TextAlignment::Left, text::TextWrapping::WordWrap, text::TextTrimming::None);
    assert(wrapLayout.GetLineCount() > 1);
    assert(wrapLayout.GetSize().width <= 205.0f);
    assert(wrapLayout.GetSize().height > 0.0f);
    compat::println("  [PASS] Wrapped layout: {} lines, size=({:.1f}, {:.1f})",
                    wrapLayout.GetLineCount(), wrapLayout.GetSize().width, wrapLayout.GetSize().height);

    // Character ellipsis trimming
    // 省略號修剪
    [[maybe_unused]] const text::TextLayout trimLayout = engine.CreateLayout(
        longText, defFont, 100.0f, 30.0f,
        text::TextAlignment::Left, text::TextWrapping::NoWrap, text::TextTrimming::CharacterEllipsis);
    assert(trimLayout.GetSize().width > 0.0f);
    compat::println("  [PASS] Trimming layout created successfully");

    // -------------------------------------------------------------------------
    // 6. Bidirectional hit-testing
    // 6. Hit-Testing 雙向命中測試
    // -------------------------------------------------------------------------
    compat::println("[Test 6] Hit-Testing (Point -> Position & Position -> Rect)...");
    const text::TextHitTestResult hit = wrapLayout.HitTestPoint(core::Point(10.0f, 10.0f));
    assert(hit.cursorRect.height > 0.0f);
    assert(hit.cursorRect.width > 0.0f);

    const core::Rect charRect = wrapLayout.HitTestTextPosition(0);
    assert(charRect.height > 0.0f);
    assert(charRect.width > 0.0f);
    compat::println("  [PASS] HitTestPoint(10,10): pos={}, isInside={}, cursorRect=({:.1f},{:.1f},{:.1f},{:.1f})",
                    hit.textPosition, hit.isInside, hit.cursorRect.x, hit.cursorRect.y, hit.cursorRect.width, hit.cursorRect.height);
    compat::println("  [PASS] HitTestTextPosition(0): rect=({:.1f},{:.1f},{:.1f},{:.1f})",
                    charRect.x, charRect.y, charRect.width, charRect.height);

    // -------------------------------------------------------------------------
    // 7. MeasureText performance benchmark (10,000 queries)
    // 7. MeasureText 效能壓測 (10,000 次查詢)
    // -------------------------------------------------------------------------
    compat::println("[Test 7] MeasureText Performance Benchmark...");
    constexpr std::size_t BENCH_ITERATIONS = 10000;
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (std::size_t i = 0; i < BENCH_ITERATIONS; ++i) {
        [[maybe_unused]] const core::Size sz = engine.MeasureText("Performance Measurement String 測試", defFont, 300.0f);
    }
    const auto t1 = std::chrono::high_resolution_clock::now();
    const double totalMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    compat::println("  [PASS] 10,000 MeasureText operations executed in {:.2f} ms ({:.3f} us/op)",
                    totalMs, (totalMs * 1000.0) / static_cast<double>(BENCH_ITERATIONS));

    // -------------------------------------------------------------------------
    // 8. DisplayList rendering integration test
    // 8. DisplayList 渲染整合測試
    // -------------------------------------------------------------------------
    compat::println("[Test 8] DisplayList Text Recording & Playback...");
    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);

    dc.DrawRectangle(core::Rect(0.0f, 0.0f, 400.0f, 300.0f), core::Colors::DarkSlateGray);
    dc.DrawText("CPPUI Rendering Text", core::Point(20.0f, 20.0f), defFont, core::Colors::White);
    dc.DrawTextLayout(wrapLayout, core::Point(20.0f, 60.0f), core::Colors::Yellow);

    assert(dl.GetOpCount() >= 3);

    rendering::SoftwareRenderTarget target;
    target.Resize(400, 300);
    rendering::DisplayListRenderer renderer;
    const rendering::RenderStats stats = renderer.Render(dl, &target);
    assert(stats.renderedOps >= 3);

    // Verify DrawTextLayout actually rasterized non-background pixels (yellow text has high R and G)
    // 驗證 DrawTextLayout 實際光柵化出非背景像素 (黃色文字 R, G 較高)
    const compat::span<const std::uint32_t> pixels = target.GetPixelSpan();
    std::size_t yellowTextPixels = 0;
    for (std::size_t y = 60; y < 200; ++y) {
        for (std::size_t x = 20; x < 250; ++x) {
            const std::uint32_t p = pixels[y * 400 + x];
            const std::uint8_t r = static_cast<std::uint8_t>((p >> 16) & 0xFF);
            const std::uint8_t b = static_cast<std::uint8_t>(p & 0xFF);
            // Yellow text blended over background yields significantly higher R than background and higher R than B
            // 黃色文字混色後 R 會明顯高於背景且高於 B
            if (r > 150 && b < 100) {
                yellowTextPixels++;
            }
        }
    }
    assert(yellowTextPixels > 0);
    compat::println("  [PASS] DisplayList rendered {} ops successfully to target ({} text pixels rasterized)",
                    stats.renderedOps, yellowTextPixels);

    // -------------------------------------------------------------------------
    // 9. Chinese font glyph rasterization verification (PMingLiU / CJK fallback)
    // 9. 中文字型光柵化渲染驗證 (新細明體 PMingLiU / CJK 備援)
    // -------------------------------------------------------------------------
    compat::println("[Test 9] Chinese Font Glyphs Rasterization (PMingLiU / CJK Fallback)...");
    {
        rendering::SoftwareRenderTarget zhTarget;
        zhTarget.Resize(300, 100);
        zhTarget.Clear(core::Colors::Black);

        const text::FontDescriptor zhDesc = fm.GetDefaultChineseFont(16.0f);
        zhTarget.DrawText("繁體中文顯示測試", core::Point(10.0f, 20.0f), zhDesc.GetFamily(), 16.0f, 400, 0, core::Colors::White);

        const compat::span<const std::uint32_t> zhPixels = zhTarget.GetPixelSpan();
        std::size_t whiteTextPixels = 0;
        for (const std::uint32_t px : zhPixels) {
            const std::uint8_t r = static_cast<std::uint8_t>((px >> 16) & 0xFF);
            if (r > 100) {
                whiteTextPixels++;
            }
        }
        assert(whiteTextPixels > 0);
        compat::println("  [PASS] Chinese glyphs rasterized successfully ({} white pixels rendered with font '{}').",
                        whiteTextPixels, zhDesc.GetFamily());
    }

    // -------------------------------------------------------------------------
    // 10. Font metrics normalization and non-truncation cross-engine contract test
    // 10. 字型度量正規化與防截斷跨引擎契約測試 (Metrics Normalization & Parity)
    // -------------------------------------------------------------------------
    compat::println("[Test 10] Text Metrics Normalization & Non-Truncation Contract...");
    {
        const float testSizes[] = { 10.0f, 12.0f, 14.0f, 16.0f, 20.0f, 24.0f, 32.0f };
        for (const float sz : testSizes) {
            const text::FontDescriptor fd = fm.GetDefaultFont(sz);
            [[maybe_unused]] const text::FontMetrics m = fm.GetFontMetrics(fd);

            assert(m.ascent > 0.0f);
            assert(m.descent >= 0.0f);
            assert(m.lineGap >= 0.0f);

            [[maybe_unused]] const float normH = m.GetNormalizedLineHeight();
            assert(normH >= m.ascent + m.descent + m.lineGap);
            assert(normH == std::ceil(m.ascent + m.descent + m.lineGap));

            [[maybe_unused]] const text::FallbackFontMetrics fbm = text::FallbackFontHelper::ComputeMetrics(sz);
            assert(fbm.ascent > 0.0f);
            assert(fbm.descent >= 0.0f);
            assert(fbm.lineGap >= 0.0f);
            assert(fbm.lineHeight == std::ceil(fbm.ascent + fbm.descent + fbm.lineGap));
            assert(fbm.baseline <= fbm.lineHeight);
        }

        // Multiline layout zero-truncation contract test
        // 多行排版零截斷契約測試
        const text::FontDescriptor layoutFont = fm.GetDefaultFont(16.0f);
        const text::FontMetrics layoutM = fm.GetFontMetrics(layoutFont);

        const compat::string_view multiLineSample =
            "First Line\nSecond Line with Descenders (g, p, y, q)\nThird Line: 繁體中文與符號測試 🚀";
        const text::TextLayout layout = text::TextLayoutEngine::Get().CreateLayout(multiLineSample, layoutFont);

        assert(layout.GetLines().size() == 3);
        const float expectedMinHeight = 3.0f * (layoutM.ascent + layoutM.descent);
        assert(layout.GetSize().height >= expectedMinHeight && "Layout height must never truncate lines or descenders!");

        for (const auto& line : layout.GetLines()) {
            assert(line.bounds.height >= layoutM.ascent + layoutM.descent);
            assert(line.baseline <= line.bounds.height);
        }

        [[maybe_unused]] const core::Size measured = text::TextLayoutEngine::Get().MeasureText(multiLineSample, layoutFont);
        assert(measured.height >= layout.GetSize().height);

        compat::println("  [PASS] FontMetrics normalized line heights and multi-line non-truncation verified (3 lines, height: {:.1f} >= {:.1f}).",
                        layout.GetSize().height, expectedMinHeight);
    }

    compat::println("=================================================");
    compat::println(" [CPPUI M3] All Text Pipeline Tests PASSED!     ");
    compat::println("=================================================");
    return 0;
}
