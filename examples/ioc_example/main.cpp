// filepath: examples/ioc_example/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the IoC container sample demonstrating dependency injection and host bootstrapping.
 *        IoC 相依性注入容器範例進入點，示範服務註冊與應用程式宿主啟動。
 */

#include "services/ConsoleLogger.hpp"
#include "services/OrderService.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"
#include "viewmodels/OrderViewModel.hpp"
#include "views/OrderForm.hpp"
#include <memory>

/// <summary>
/// Application entry point configuring IoC dependencies and launching OrderForm.
/// 應用程式進入點，配置 IoC 依賴注入並啟動 OrderForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    auto builder = cppui::app::Application::CreateBuilder();

    // 1. Register Singleton logger service / 1. 註冊 Singleton 日誌服務
    builder.Services().AddSingleton<ILogger, ConsoleLogger>();

    // 2. Register Transient business service with injected ILogger / 2. 註冊 Transient 業務服務（由 IoC 工廠自動注入 ILogger）
    builder.Services().AddTransient<IOrderService>([](cppui::ioc::IServiceProvider& sp) -> std::shared_ptr<IOrderService> {
        return std::make_shared<OrderService>(sp.GetRequiredService<ILogger>());
    });

    // 3. Register ViewModel and Form / 3. 註冊 ViewModel 與 Form
    builder.Services().AddTransient<OrderViewModel>([](cppui::ioc::IServiceProvider& sp) -> std::shared_ptr<OrderViewModel> {
        return std::make_shared<OrderViewModel>(sp.GetRequiredService<IOrderService>());
    });

    builder.Services().AddTransient<OrderForm>([](cppui::ioc::IServiceProvider& sp) -> std::shared_ptr<OrderForm> {
        return std::make_shared<OrderForm>(sp.GetRequiredService<OrderViewModel>());
    });

    // 4. Build Host and run application / 4. 構建 Host 並啟動應用程式
    auto app = builder.Build();
    return app.Run<OrderForm>();
}
