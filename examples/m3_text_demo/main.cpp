// filepath: examples/m3_text_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 3 demo illustrating text pipeline, font selection, typography metrics, and hit-testing.
 *        Milestone 3 展示範例，示範文字管線、字型選取、排版度量與雙向命中測試。
 */

#include "../../src/rendering/backend/SoftwareRenderContext.hpp"
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/RunLoop.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/FontManager.hpp"
#include "ui/text/TextLayout.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/// <summary>
/// Application entry point demonstrating typography, BiDi text layout, and interactive hit-testing.
/// 應用程式進入點，展示文字排版、雙向文字與互動式命中測試。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace core = cppui::core;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;

    compat::println("================================================================");
    compat::println(" CPPUI Milestone 3: Text Pipeline, Typography & Hit-Testing Demo");
    compat::println("================================================================");

    // 1. Create window / 1. 建立視窗
    pal::WindowDesc desc;
    desc.title = "CPPUI M3 - Typography, Wrapping & Hit-Testing Demo";
    desc.width = 1000;
    desc.height = 700;
    desc.resizable = true;

    auto window = pal::PlatformWindowFactory::Create(desc);
    if (!window) {
        compat::println(stderr, "Failed to create platform window!");
        return -1;
    }

    // 2. Create software render context / 2. 建立軟體渲染 Context
    auto renderContext = std::make_unique<rendering::SoftwareRenderContext>();
    const core::Size fbSize = window->GetFramebufferSize();
    if (!renderContext->Init(
            window->GetNativeHandle(),
            static_cast<std::uint32_t>(fbSize.width),
            static_cast<std::uint32_t>(fbSize.height))) {
        compat::println(stderr, "Failed to initialize render context!");
        return -1;
    }

    // 3. Obtain system fonts and text layout engine / 3. 取得系統字型與排版引擎
    text::FontManager& fm = text::FontManager::Get();
    const text::FontDescriptor titleFont = fm.GetDefaultChineseFont(24.0f).WithWeight(text::FontWeight::Bold);
    const text::FontDescriptor headingFont = fm.GetDefaultFont(16.0f).WithWeight(text::FontWeight::SemiBold);
    const text::FontDescriptor bodyFont = fm.GetDefaultChineseFont(14.0f);
    const text::FontDescriptor italicFont = fm.GetDefaultFont(13.0f).WithStyle(text::FontStyle::Italic);
    const text::FontDescriptor monoFont = fm.GetDefaultMonospaceFont(13.0f);

    text::TextLayoutEngine& textEngine = text::TextLayoutEngine::Get();

    // Interactive state / 互動狀態
    float dpiScale = window->GetDpiScale();
    core::Point mousePos(0.0f, 0.0f);
    bool isMouseDown = false;
    std::uint32_t currentWidth = static_cast<std::uint32_t>(fbSize.width);
    std::uint32_t currentHeight = static_cast<std::uint32_t>(fbSize.height);

    // Responsive paragraph samples and cached width / 響應式排版段落與自適應寬度快取
    const compat::string_view card1Text =
        "CPPUI 工業級文字管線已全面上線！支援 DirectWrite 原生字形塑形、Unicode UAX #14 斷行規範與多字節 UTF-8 編碼。";
    const compat::string_view centerText =
        "這是一段置中對齊的多行段落 (Center Aligned)，能夠自適應各種控制項寬度約束。";
    const compat::string_view trimSample =
        "這是一段超長文字將會在此邊界被截斷並呈現省略號 (TextTrimming::CharacterEllipsis) 無論長度多長...";
    const compat::string_view bidiSample =
        "Bidirectional Text: Hello مرحبا (Arabic) and שלום (Hebrew) in one line!";
    const compat::string_view interactiveText =
        "【滑鼠命中測試區】請將滑鼠移入此段文字上，或點擊任意字元：CPPUI 會精準計算出當前字元的索引位置，並繪製即時跟隨的插入游標 (Cursor Rect)！Try clicking anywhere inside this box.";

    float lastContentW = -1.0f;
    text::TextLayout card1Layout;
    text::TextLayout centerLayout;
    text::TextLayout trimLayout;
    text::TextLayout bidiLayout;
    text::TextLayout interactiveLayout;

    auto updateLayouts = [&](const float contentW) -> void {
        if (std::abs(contentW - lastContentW) < 1.0f) {
            return;
        }
        lastContentW = contentW;

        card1Layout = textEngine.CreateLayout(
            card1Text, bodyFont, contentW, 400.0f, text::TextAlignment::Left, text::TextWrapping::WordWrap);
        centerLayout = textEngine.CreateLayout(
            centerText, bodyFont, contentW, 400.0f, text::TextAlignment::Center, text::TextWrapping::WordWrap);
        trimLayout = textEngine.CreateLayout(
            trimSample, bodyFont, contentW, 30.0f,
            text::TextAlignment::Left, text::TextWrapping::NoWrap, text::TextTrimming::CharacterEllipsis);
        bidiLayout = textEngine.CreateLayout(
            bidiSample, headingFont, contentW, 60.0f, text::TextAlignment::Left, text::TextWrapping::NoWrap);
        interactiveLayout = textEngine.CreateLayout(
            interactiveText, bodyFont, contentW, 400.0f, text::TextAlignment::Left, text::TextWrapping::WordWrap);
    };

    pal::RunLoop loop;
    loop.AttachWindow(window);

    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        switch (e.type) {
            case pal::RawEventType::MouseMove:
                mousePos = e.mouse.position;
                loop.RequestRedraw();
                break;
            case pal::RawEventType::MouseDown:
                isMouseDown = true;
                mousePos = e.mouse.position;
                loop.RequestRedraw();
                break;
            case pal::RawEventType::MouseUp:
                isMouseDown = false;
                mousePos = e.mouse.position;
                loop.RequestRedraw();
                break;
            case pal::RawEventType::WindowResize: {
                dpiScale = e.window.dpiScale;
                const core::Size resizedFb = window->GetFramebufferSize();
                currentWidth = static_cast<std::uint32_t>(resizedFb.width);
                currentHeight = static_cast<std::uint32_t>(resizedFb.height);
                renderContext->Resize(currentWidth, currentHeight);
                loop.RequestRedraw();
                break;
            }
            case pal::RawEventType::KeyDown:
                if (e.key.virtualKey == 27) {
                    window->Close();
                }
                break;
            case pal::RawEventType::WindowClose:
                window->Close();
                break;
            default:
                break;
        }
    });

    rendering::DisplayList displayList;
    rendering::DrawingContext dc(displayList);
    rendering::DisplayListRenderer renderer;

    compat::println("Entering RunLoop. Move mouse over the interactive text area to inspect hit-testing!");

    const auto startTime = std::chrono::high_resolution_clock::now();

    loop.SetRenderCallback([&]() -> void {
        if (currentWidth == 0 || currentHeight == 0) {
            return;
        }

        const auto now = std::chrono::high_resolution_clock::now();
        const float elapsed = std::chrono::duration<float>(now - startTime).count();

        // 1. Compute responsive two-column layout metrics / 1. 動態計算響應式雙欄佈局 (Responsive Layout)
        constexpr float margin = 24.0f;
        constexpr float gap = 20.0f;
        const core::Size logical = window->GetSize();
        const float availW = (std::max)(500.0f, logical.width - margin * 2.0f);
        const float colWidth = (std::max)(240.0f, (availW - gap) * 0.5f);
        const float cardContentW = (std::max)(100.0f, colWidth - 32.0f);

        updateLayouts(cardContentW);

        const float col1X = margin;
        const float col2X = col1X + colWidth + gap;

        // 2. Reset DisplayList arena / 2. 重設 DisplayList 記憶體池
        displayList.Clear();

        // 3. Draw dark modern backdrop / 3. 繪製深色現代背景
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, logical.width, logical.height), core::Color(28, 30, 36, 255));

        // 4. Draw top title bar / 4. 繪製頂部導航列 / 標題
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, logical.width, 60.0f), core::Color(38, 41, 50, 255));
        dc.DrawText("CPPUI M3 - 文字排版與雙向命中測試展示", core::Point(24.0f, 16.0f), titleFont, core::Colors::White);
        dc.DrawText(
            "DirectWrite Native Engine (60 FPS)",
            core::Point(logical.width - 280.0f, 22.0f),
            monoFont,
            core::Color(160, 180, 210, 255));

        // Card 1: Multi-line word wrapping / 卡片 1：自動折行與基礎樣式 (高度自適應文字行數)
        const float card1H = card1Layout.GetSize().height + 56.0f;
        const core::Rect card1(col1X, 80.0f, colWidth, card1H);
        dc.DrawRoundedRectangle(card1, 8.0f, core::Color(35, 38, 46, 255));
        dc.DrawText("1. 多行自動折行 (WordWrap)", core::Point(card1.x + 16.0f, card1.y + 14.0f), headingFont, core::Colors::SteelBlue);
        dc.DrawTextLayout(card1Layout, core::Point(card1.x + 16.0f, card1.y + 44.0f), core::Color(220, 220, 220, 255));

        // Card 2: Center alignment / 卡片 2：置中對齊
        const float card2H = centerLayout.GetSize().height + 56.0f;
        const core::Rect card2(col1X, card1.y + card1.height + 16.0f, colWidth, card2H);
        dc.DrawRoundedRectangle(card2, 8.0f, core::Color(35, 38, 46, 255));
        dc.DrawText("2. 文字置中對齊 (TextAlignment::Center)", core::Point(card2.x + 16.0f, card2.y + 14.0f), headingFont, core::Colors::SteelBlue);
        dc.DrawTextLayout(centerLayout, core::Point(card2.x + 16.0f, card2.y + 44.0f), core::Color(220, 220, 220, 255));

        // Card 3: Ellipsis trimming and BiDi text / 卡片 3：省略號修剪與雙向文字
        const float card3H = trimLayout.GetSize().height + bidiLayout.GetSize().height + 72.0f;
        const core::Rect card3(col1X, card2.y + card2.height + 16.0f, colWidth, card3H);
        dc.DrawRoundedRectangle(card3, 8.0f, core::Color(35, 38, 46, 255));
        dc.DrawText("3. 省略號裁切與雙向文字 (BiDi)", core::Point(card3.x + 16.0f, card3.y + 14.0f), headingFont, core::Colors::SteelBlue);
        dc.DrawTextLayout(trimLayout, core::Point(card3.x + 16.0f, card3.y + 44.0f), core::Color(255, 200, 100, 255));
        dc.DrawTextLayout(
            bidiLayout,
            core::Point(card3.x + 16.0f, card3.y + 44.0f + trimLayout.GetSize().height + 10.0f),
            core::Color(130, 220, 180, 255));

        // Card 4: Interactive right-column hit-testing box / 卡片 4：右側互動式命中測試專案
        const float col1Bottom = card3.y + card3.height;
        const float rightH = (std::max)(col1Bottom - 80.0f, static_cast<float>(currentHeight) - 80.0f - 48.0f);
        const core::Rect cardInteractive(col2X, 80.0f, colWidth, rightH);
        dc.DrawRoundedRectangle(cardInteractive, 8.0f, core::Color(35, 38, 46, 255));
        dc.DrawText(
            "4. 即時雙向命中測試 (Hit-Testing Demo)",
            core::Point(cardInteractive.x + 16.0f, cardInteractive.y + 14.0f),
            headingFont,
            core::Color(255, 140, 0, 255));

        const core::Point textOrigin(cardInteractive.x + 16.0f, cardInteractive.y + 50.0f);
        dc.DrawTextLayout(interactiveLayout, textOrigin, core::Color(230, 230, 230, 255));

        // Compute mouse coordinates relative to text origin / 計算滑鼠相對於文字起點的局部座標
        const core::Point localMouse(mousePos.x - textOrigin.x, mousePos.y - textOrigin.y);
        const text::TextHitTestResult hit = interactiveLayout.HitTestPoint(localMouse);

        const float infoY = textOrigin.y + interactiveLayout.GetSize().height + 24.0f;

        // Highlight character bounds and draw blinking caret when inside text box / 若滑鼠在文字區域內，繪製高亮反饋與動態游標
        if (hit.isInside) {
            const core::Rect charBox = interactiveLayout.HitTestTextPosition(hit.textPosition);
            dc.DrawRectangle(
                core::Rect(textOrigin.x + charBox.x, textOrigin.y + charBox.y, charBox.width, charBox.height),
                core::Color(0, 150, 255, 50));

            const core::Rect globalCursor(
                textOrigin.x + hit.cursorRect.x,
                textOrigin.y + hit.cursorRect.y,
                2.0f,
                hit.cursorRect.height);

            // Blinking cursor animation (2 Hz) / 閃爍游標動畫 (每秒閃爍 2 次)
            const bool cursorVisible = (std::fmod(elapsed * 2.0f, 1.0f) < 0.5f) || isMouseDown;
            if (cursorVisible) {
                dc.DrawRectangle(globalCursor, core::Color(0, 180, 255, 255));
            }

            const std::string hitInfo = "命中字元索引: " + compat::to_string(hit.textPosition)
                                      + " | 後半字元: " + (hit.isTrailingHit ? "TRUE" : "FALSE");
            dc.DrawText(hitInfo, core::Point(cardInteractive.x + 16.0f, infoY), monoFont, core::Colors::SteelBlue);
        } else {
            dc.DrawText("請將滑鼠移入上方文字段落內測試...", core::Point(cardInteractive.x + 16.0f, infoY), italicFont, core::Colors::Gray);
        }

        // Bottom status bar / 底部狀態列
        dc.DrawRectangle(core::Rect(0.0f, logical.height - 32.0f, logical.width, 32.0f), core::Color(20, 22, 26, 255));
        dc.DrawText(
            "CPPUI M3 Architecture | 0 GC | Zero Memory Leaks | Cross-Compiler Ready",
            core::Point(24.0f, logical.height - 24.0f),
            monoFont,
            core::Color(140, 140, 140, 255));

        // 5. Playback and present software framebuffer / 5. 重播繪製至軟體畫布並呈現
        rendering::IRenderTarget* const target = renderContext->BeginFrame();
        target->SetDpiScale(dpiScale);
        renderer.Render(displayList, target);
        renderContext->EndFrame();

        // Request continuous redraw for 60 FPS caret animation / 持續請求重繪以維持 60 FPS 動畫
        loop.RequestRedraw();
    });

    loop.Run();
    return 0;
}
