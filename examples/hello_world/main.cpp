// filepath: examples/hello_world/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the HelloWorld sample demonstrating Application::Run<Form>().
 *        HelloWorld 範例程式進入點，示範 Application::Run<Form>() 啟動流程。
 */

#include "HelloWorldForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <cstdint>

/// <summary>
/// Application entry point supporting --capture snapshot mode.
/// 應用程式進入點，支援 --capture 畫面擷取模式。
/// </summary>
/// <param name="argc">Argument count. / 引數個數。</param>
/// <param name="argv">Argument vector. / 引數字串陣列。</param>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main(int argc, char* argv[]) {
    for (std::int32_t i = 1; i < argc; ++i) {
        if (compat::string_view(argv[i]) == "--capture" && i + 1 < argc) {
            HelloWorldForm form;
            const auto bmp = form.CaptureToBitmap();
            return bmp->Save(argv[i + 1]) ? 0 : 1;
        }
    }
    return cppui::app::Application::Run<HelloWorldForm>();
}
