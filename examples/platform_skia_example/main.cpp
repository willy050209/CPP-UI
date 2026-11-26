// filepath: examples/platform_skia_example/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the platform switching sample demonstrating AppBuilder::UseSkia().
 *        平台渲染後端切換範例程式進入點，示範透過 AppBuilder::UseSkia() 強制啟用 Skia 渲染引擎。
 */

#include "SkiaDemoForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"

/// <summary>
/// Application entry point configuring forced Skia backend and launching SkiaDemoForm.
/// 應用程式進入點，組態強制 Skia 後端並啟動 SkiaDemoForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    compat::println("==================================================");
    compat::println(" CPPUI Example: Platform Switching (Forced Skia)  ");
    compat::println("==================================================");

    // Create application builder / 建立應用程式建構器
    auto builder = cppui::app::Application::CreateBuilder();

    // Explicitly force Google Skia vector rendering backend / 顯式宣告：強制使用 Google Skia 向量加速渲染後端
    builder.UseSkia();

    // Register form in IoC container / 註冊表單至 IoC 容器
    builder.Services().AddTransient<platform_skia_example::SkiaDemoForm>();

    // Build host and launch main window loop / 構建 Host 宿主並啟動視窗循環
    auto host = builder.Build();
    return host.Run<platform_skia_example::SkiaDemoForm>();
}
