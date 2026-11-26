// filepath: examples/async_events_example/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the asynchronous events demo demonstrating Application::Post and Dispatcher.
 *        非同步事件與跨執行緒調度範例程式進入點，示範 Application::Post 與 Dispatcher。
 */

#include "AsyncEventForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"

/// <summary>
/// Application entry point launching AsyncEventForm.
/// 應用程式進入點，啟動 AsyncEventForm 示範表單。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    compat::println("==================================================");
    compat::println(" CPPUI Example: Asynchronous Events & Dispatcher  ");
    compat::println("==================================================");

    return cppui::app::Application::Run<async_events_example::AsyncEventForm>();
}
