// filepath: examples/platform_skia_example/SkiaDemoForm.cpp
/**
 * @file SkiaDemoForm.cpp
 * @brief Implements SkiaDemoForm layout definition using fluent UI DSL.
 *        使用宣告式 Fluent UI DSL 實作 SkiaDemoForm 版面配置。
 */

#include "SkiaDemoForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/dsl/Fluent.hpp"
#include <cstdint>
#include <string>

namespace platform_skia_example {

SkiaDemoForm::SkiaDemoForm() {
    namespace app = cppui::app;
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;
    namespace text = cppui::text;

    SetTitle("CPPUI - Platform Backend Switching (Forced Skia)");
    SetFormSize(820, 520);

    const bool isSkia = (app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);
    const std::string backendName = isSkia ? "Google Skia (m151) 向量核心" : "Win32 原生 GDI / 軟體後端";
    const std::string statusText = isSkia ? "✔ 平台已成功強制切換為 Skia 向量加速引擎" : "⚠ 目前運行於非 Skia 後端";
    const core::Color statusColor = isSkia ? core::Color(60, 210, 120, 255) : core::Color(255, 180, 50, 255);

    SetContent(
        dsl::Border(
            dsl::VStack({
                // 1. Header banner / 1. Header 標題橫幅
                dsl::Border(
                    dsl::VStack({
                        dsl::Label("CPPUI 平台切換實作範例")
                            .FontSize(22.0f)
                            .FontWeight(text::FontWeight::Bold)
                            .Foreground(core::Color(255, 255, 255, 255)),
                        dsl::Label("示範如何以 AppBuilder::UseSkia() 顯式強制切換為 Google Skia 向量渲染管線")
                            .FontSize(13.0f)
                            .Foreground(core::Color(160, 185, 225, 255))
                            .Margin(0.0f, 6.0f, 0.0f, 0.0f)
                    })
                )
                .Background(core::Color(24, 28, 38, 255))
                .BorderBrush(core::Color(45, 54, 75, 255))
                .BorderThickness(0.0f, 0.0f, 0.0f, 1.0f)
                .Padding(24.0f, 18.0f),

                // 2. Main content cards / 2. 主卡片內容區
                dsl::VStack({
                    // Platform backend status card / 後端狀態卡片
                    dsl::Border(
                        dsl::VStack({
                            dsl::Label("渲染後端狀態監測 (Platform Backend Status)")
                                .FontSize(16.0f)
                                .FontWeight(text::FontWeight::SemiBold)
                                .Foreground(core::Color(240, 245, 255, 255)),

                            dsl::HStack({
                                dsl::Label("當前渲染架構：")
                                    .FontSize(14.0f)
                                    .Foreground(core::Color(170, 180, 200, 255)),
                                dsl::Label(backendName)
                                    .FontSize(15.0f)
                                    .FontWeight(text::FontWeight::Bold)
                                    .Foreground(statusColor)
                            }).Spacing(8.0f).Margin(0.0f, 8.0f, 0.0f, 4.0f),

                            dsl::Label(statusText)
                                .FontSize(13.0f)
                                .Foreground(statusColor)
                        })
                    )
                    .Background(core::Color(20, 24, 34, 255))
                    .BorderBrush(core::Color(42, 50, 70, 255))
                    .BorderThickness(1.0f)
                    .CornerRadius(8.0f)
                    .Padding(20.0f),

                    // Technical highlights card / 技術優勢說明卡片
                    dsl::Border(
                        dsl::VStack({
                            dsl::Label("Google Skia 向量渲染核心技術優勢")
                                .FontSize(16.0f)
                                .FontWeight(text::FontWeight::SemiBold)
                                .Foreground(core::Color(240, 245, 255, 255)),

                            dsl::Label("• 跨平台死局終結：擺脫 Win32 GDI 依賴，支援 Windows, Linux, macOS 與 Android。")
                                .FontSize(13.0f)
                                .Foreground(core::Color(170, 180, 200, 255)),

                            dsl::Label("• 向量抗鋸齒加速：支援高品質 MSAA 向量幾何抗鋸齒、貝茲曲線平滑光柵化與 GPU 著色器。")
                                .FontSize(13.0f)
                                .Foreground(core::Color(170, 180, 200, 255)),

                            dsl::Label("• 現代文字排版：Direct2D/HarfBuzz/Skia 複雜文字塑形與多語言排版無縫銜接。")
                                .FontSize(13.0f)
                                .Foreground(core::Color(170, 180, 200, 255)),

                            dsl::Label("• 雙引擎優雅回退：在無 GPU 驅動環境下，自動回退至自研零依賴 CPU 軟體光柵器。")
                                .FontSize(13.0f)
                                .Foreground(core::Color(170, 180, 200, 255))
                        }).Spacing(8.0f)
                    )
                    .Background(core::Color(20, 24, 34, 255))
                    .BorderBrush(core::Color(42, 50, 70, 255))
                    .BorderThickness(1.0f)
                    .CornerRadius(8.0f)
                    .Padding(20.0f),

                    // Action button / 控制按鈕
                    dsl::HStack({
                        dsl::Button("確認並關閉視窗")
                            .Width(180.0f)
                            .Height(38.0f)
                            .Background(core::Color(45, 115, 215, 255))
                            .Foreground(core::Color(255, 255, 255, 255))
                            .CornerRadius(6.0f)
                            .OnClick([this]() -> void {
                                Close();
                            })
                    })
                })
                .Padding(24.0f)
                .Spacing(16.0f)
            })
        )
        .Background(core::Color(14, 17, 24, 255))
        .Get()
    );
}

auto SkiaDemoForm::OnLoad() -> void {
    Form::OnLoad();
    compat::println("[Lifecycle] SkiaDemoForm::OnLoad() 已觸發，當前 PlatformBackend: {}",
                    static_cast<std::int32_t>(cppui::app::Application::GetPlatformBackend()));
}

} // namespace platform_skia_example
