// filepath: examples/m6_fluent_rad_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 6 demo illustrating fluent RAD DSL, Grid layout, and reactive signals.
 *        Milestone 6 展示範例，示範宣告式 Fluent RAD DSL、Grid 網格排版與響應式信號綁定。
 */

#include "../../src/rendering/backend/SoftwareRenderContext.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/core/Visual.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/reactive/Signal.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/// <summary>
/// Application entry point for Milestone 6 Fluent RAD DSL and reactive UI showcase.
/// Milestone 6 Fluent RAD DSL 與響應式介面示範程式進入點。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;
    namespace reactive = cppui::reactive;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;

    compat::println("=================================================");
    compat::println(" [CPPUI M6] Fluent RAD DSL & Reactive UI Demo   ");
    compat::println("=================================================");

    // 1. Create window / 1. 建立視窗
    std::uint32_t currentWidth = 840;
    std::uint32_t currentHeight = 640;
    pal::WindowDesc desc;
    desc.title = "CPPUI M6 - Fluent RAD DSL & Reactive Controls Demo";
    desc.width = currentWidth;
    desc.height = currentHeight;
    desc.resizable = true;

    auto window = pal::PlatformWindowFactory::Create(desc);
    if (!window) {
        compat::println("[Error] 無法建立平台原生視窗！");
        return 1;
    }
    window->Show();

    rendering::SoftwareRenderTarget target;
    const core::Size initialFbSize = window->GetFramebufferSize();
    const float initialDpiScale = window->GetDpiScale();
    target.Resize(static_cast<std::uint32_t>(initialFbSize.width), static_cast<std::uint32_t>(initialFbSize.height));
    target.SetDpiScale(initialDpiScale);
    rendering::DisplayListRenderer renderer;

    // 2. Declare reactive state signals / 2. 宣告響應式狀態 (Reactive Signals)
    reactive::Signal<std::int32_t> clickCounter(0);
    reactive::Signal<std::string> statusMessage("歡迎使用 CPPUI M6 Fluent RAD DSL 宣告式介面！");

    // 3. Construct modern desktop UI hierarchy via Fluent RAD DSL / 3. 使用 Fluent RAD DSL 宣告現代化桌面 UI 階層架構
    auto rootBorder = dsl::Border(
        dsl::VStack({
            // Header banner / Header 區域
            dsl::Border(
                dsl::HStack({
                    dsl::Label("CPPUI M6")
                        .FontSize(20.0f)
                        .FontWeight(text::FontWeight::Bold)
                        .Foreground(core::Color(255, 255, 255, 255)),
                    dsl::Label("Fluent RAD DSL & Reactive Signals")
                        .FontSize(14.0f)
                        .Foreground(core::Color(130, 160, 200, 255))
                        .Margin(12.0f, 4.0f, 0.0f, 0.0f)
                })
            )
            .Background(core::Color(28, 32, 42, 255))
            .BorderBrush(core::Color(45, 52, 68, 255))
            .BorderThickness(0.0f, 0.0f, 0.0f, 1.0f)
            .Padding(20.0f, 14.0f),

            // Main workspace Grid / 主工作區 (Grid 排版: 左側計數器與表單、右側網格展示)
            dsl::Grid({
                // Grid Col 0: Reactive counter & text input / 左側卡片: 響應式計數器與文字輸入
                dsl::Border(
                    dsl::VStack({
                        dsl::Label("響應式狀態管理 (Reactive Counter)")
                            .FontSize(16.0f)
                            .FontWeight(text::FontWeight::SemiBold)
                            .Foreground(core::Color(230, 240, 255, 255)),

                        dsl::Label("點擊次數: 0")
                            .FontSize(18.0f)
                            .FontWeight(text::FontWeight::Bold)
                            .Foreground(core::Color(80, 200, 120, 255))
                            .Margin(0.0f, 6.0f)
                            .BindText(clickCounter, [](const std::int32_t count) -> std::string {
                                return "點擊次數: " + compat::to_string(count);
                            }),

                        dsl::HStack({
                            dsl::Button("+1 增加")
                                .Width(90.0f)
                                .Height(34.0f)
                                .Background(core::Color(40, 110, 200, 255))
                                .Foreground(core::Color(255, 255, 255, 255))
                                .CornerRadius(4.0f)
                                .OnClick([&]() -> void {
                                    clickCounter = clickCounter.Get() + 1;
                                    statusMessage = "點擊計數已增加至: " + compat::to_string(clickCounter.Get());
                                    window->RequestRedraw();
                                }),

                            dsl::Button("-1 減少")
                                .Width(90.0f)
                                .Height(34.0f)
                                .Background(core::Color(60, 70, 85, 255))
                                .Foreground(core::Color(240, 240, 240, 255))
                                .CornerRadius(4.0f)
                                .OnClick([&]() -> void {
                                    clickCounter = clickCounter.Get() - 1;
                                    statusMessage = "點擊計數已減少至: " + compat::to_string(clickCounter.Get());
                                    window->RequestRedraw();
                                }),

                            dsl::Button("重設")
                                .Width(70.0f)
                                .Height(34.0f)
                                .Background(core::Color(180, 50, 50, 255))
                                .Foreground(core::Color(255, 255, 255, 255))
                                .CornerRadius(4.0f)
                                .OnClick([&]() -> void {
                                    clickCounter = 0;
                                    statusMessage = "點擊計數已重設為 0！";
                                    window->RequestRedraw();
                                })
                        }).Spacing(8.0f),

                        dsl::Label("即時文字編輯 (TextBox & Focus Ring)")
                            .FontSize(15.0f)
                            .FontWeight(text::FontWeight::SemiBold)
                            .Foreground(core::Color(230, 240, 255, 255))
                            .Margin(0.0f, 16.0f, 0.0f, 4.0f),

                        dsl::TextBox("請輸入您的姓名或帳號...")
                            .Height(36.0f)
                            .Padding(8.0f, 6.0f)
                            .CornerRadius(4.0f)
                            .OnTextChanged([&](const compat::string_view txt) -> void {
                                const std::string s(txt.data(), txt.size());
                                statusMessage = "輸入內容變更為: [" + s + "]";
                                window->RequestRedraw();
                            }),

                        dsl::CheckBox("啟用進階除錯日誌模式")
                            .Margin(0.0f, 10.0f, 0.0f, 0.0f)
                            .OnCheckedChanged([&](const bool checked) -> void {
                                statusMessage = checked ? "已開啟除錯日誌模式！" : "已關閉除錯日誌模式。";
                                window->RequestRedraw();
                            })
                    }).Spacing(10.0f)
                )
                .Row(0).Column(0)
                .Background(core::Color(25, 28, 36, 255))
                .BorderBrush(core::Color(45, 52, 68, 255))
                .BorderThickness(1.0f)
                .CornerRadius(8.0f)
                .Padding(16.0f)
                .Margin(16.0f),

                // Grid Col 1: Multi-cell grid showcase / 右側卡片: Grid 網格佈局展示
                dsl::Border(
                    dsl::VStack({
                        dsl::Label("多儲存格網格佈局 (Grid Multi-Cell)")
                            .FontSize(16.0f)
                            .FontWeight(text::FontWeight::SemiBold)
                            .Foreground(core::Color(230, 240, 255, 255)),

                        dsl::Label("Grid 支援 Pixel、Auto 與比例權重 Star (*) 多維行列排版。")
                            .FontSize(12.0f)
                            .Foreground(core::Color(140, 155, 175, 255)),

                        dsl::Grid({
                            dsl::Border(dsl::Label("Cell [0, 0]").HorizontalAlignment(layout::HorizontalAlignment::Center))
                                .Row(0).Column(0)
                                .Background(core::Color(40, 50, 70, 255))
                                .CornerRadius(4.0f).Padding(6.0f),

                            dsl::Border(dsl::Label("Cell [0, 1]").HorizontalAlignment(layout::HorizontalAlignment::Center))
                                .Row(0).Column(1)
                                .Background(core::Color(45, 58, 82, 255))
                                .CornerRadius(4.0f).Padding(6.0f),

                            dsl::Border(dsl::Label("Cell [1, 0..1] (Span 2)").HorizontalAlignment(layout::HorizontalAlignment::Center))
                                .Row(1).Column(0).ColumnSpan(2)
                                .Background(core::Color(32, 70, 60, 255))
                                .CornerRadius(4.0f).Padding(6.0f)
                        })
                        .Margin(0.0f, 10.0f)
                        .Height(120.0f)
                    }).Spacing(10.0f)
                )
                .Row(0).Column(1)
                .Background(core::Color(25, 28, 36, 255))
                .BorderBrush(core::Color(45, 52, 68, 255))
                .BorderThickness(1.0f)
                .CornerRadius(8.0f)
                .Padding(16.0f)
                .Margin(0.0f, 16.0f, 16.0f, 16.0f)
            })
            .Height(460.0f),

            // Footer status bar bound to signal / Footer 狀態列 (自動綁定 Signal)
            dsl::Border(
                dsl::Label("狀態: 歡迎使用 CPPUI M6！")
                    .FontSize(12.0f)
                    .FontFamily("Consolas")
                    .Foreground(core::Color(130, 160, 200, 255))
                    .BindText(statusMessage, [](const std::string& msg) -> std::string {
                        return "狀態: " + msg;
                    })
            )
            .Background(core::Color(18, 20, 26, 255))
            .BorderBrush(core::Color(35, 40, 52, 255))
            .BorderThickness(0.0f, 1.0f, 0.0f, 0.0f)
            .Padding(16.0f, 8.0f)
        })
    )
    .Background(core::Color(15, 17, 23, 255))
    .Get();

    // Configure row and column definitions on main Grid / 設定主 Grid 的欄列定義
    if (auto* const vstack = dynamic_cast<layout::StackPanel*>(rootBorder->GetChild())) {
        if (vstack->GetChildren().size() >= 2) {
            if (const auto mainGrid = std::dynamic_pointer_cast<layout::Grid>(vstack->GetChildren()[1])) {
                mainGrid->AddColumn(layout::GridLength::Star(1.0f));
                mainGrid->AddColumn(layout::GridLength::Star(1.0f));
                mainGrid->AddRow(layout::GridLength::Star(1.0f));
            }
        }
    }

    // Layout and render callback / 視窗排版與繪製回呼
    auto updateLayoutAndRender = [&]() -> void {
        const core::Size availSize(static_cast<float>(currentWidth), static_cast<float>(currentHeight));
        layout::LayoutManager::Get().UpdateLayout(*rootBorder, availSize);

        target.Clear(core::Color(15, 17, 23, 255));
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        rootBorder->Render(dc);
        renderer.Render(dl, &target);
    };

    window->SetPaintCallback([&]() -> void {
        updateLayoutAndRender();
        const core::Size fb = window->GetFramebufferSize();
        window->PresentFramebuffer(
            target.GetPixelSpan(),
            static_cast<std::uint32_t>(fb.width),
            static_cast<std::uint32_t>(fb.height));
    });

    // Platform raw event bridging / 平台原生事件接駁
    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::WindowClose) {
            window->Close();
            return;
        }
        if (e.type == pal::RawEventType::WindowResize) {
            currentWidth = e.window.width;
            currentHeight = e.window.height;
            const core::Size resizedFb = window->GetFramebufferSize();
            const float dpiScale = window->GetDpiScale();
            target.Resize(static_cast<std::uint32_t>(resizedFb.width), static_cast<std::uint32_t>(resizedFb.height));
            target.SetDpiScale(dpiScale);
            window->RequestRedraw();
            return;
        }

        input::InputManager::Get().ProcessRawEvent(*rootBorder, e);
        window->RequestRedraw();
    });

    updateLayoutAndRender();
    window->RequestRedraw();

    compat::println("M6 Fluent RAD Demo 視窗啟動成功！請體驗 Fluent DSL 控制項互動與響應式資料流。");

    // Main message loop / 主訊息迴圈
    while (!window->IsClosed()) {
        window->WaitEvents(16);
    }

    compat::println("M6 Fluent RAD Demo 結束執行。");
    return 0;
}
