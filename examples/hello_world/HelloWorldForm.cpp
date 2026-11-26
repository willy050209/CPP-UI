// filepath: examples/hello_world/HelloWorldForm.cpp
/**
 * @file HelloWorldForm.cpp
 * @brief Implements HelloWorldForm layout definition using fluent UI DSL.
 *        使用宣告式 Fluent UI DSL 實作 HelloWorldForm 視窗版面配置。
 */

#include "HelloWorldForm.hpp"
#include "ui/dsl/Fluent.hpp"

HelloWorldForm::HelloWorldForm() {
    namespace dsl = cppui::dsl;
    namespace core = cppui::core;

    SetTitle("CPPUI - Hello World");
    SetFormSize(480, 260);

    SetContent(
        dsl::VStack({
            dsl::Label("Hello, CPPUI World!")
                .FontSize(24.0f)
                .Foreground(core::Colors::White),

            dsl::Label("極簡、高效、現代化的跨平台 C++ UI 框架。")
                .FontSize(14.0f)
                .Foreground(core::Color(160, 160, 160, 255)),

            dsl::Button("關閉視窗")
                .FontSize(14.0f)
                .Padding(core::Thickness(16.0f, 8.0f, 16.0f, 8.0f))
                .Background(core::Color(45, 110, 210, 255))
                .Foreground(core::Colors::White)
                .CornerRadius(6.0f)
                .OnClick([this]() -> void {
                    Close();
                })
        })
        .Padding(core::Thickness(32.0f))
        .Spacing(16.0f)
    );
}
