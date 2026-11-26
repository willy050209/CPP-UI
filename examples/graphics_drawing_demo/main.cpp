// filepath: examples/graphics_drawing_demo/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the 2D Graphics Drawing and ImageFilters Grayscale demo.
 *        2D 圖形繪製與灰階影像濾鏡範例應用程式進入點。
 */

#include "DrawingDemoForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <cstdint>

/// <summary>
/// Application entry point supporting --grayscale and --capture arguments.
/// 應用程式進入點，支援 --grayscale 與 --capture 命令列參數。
/// </summary>
/// <param name="argc">Argument count. / 引數個數。</param>
/// <param name="argv">Argument vector. / 引數字串陣列。</param>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main(int argc, char* argv[]) {
    bool startGrayscale = false;
    compat::string_view capturePath = "";

    for (std::int32_t i = 1; i < argc; ++i) {
        if (compat::string_view(argv[i]) == "--grayscale") {
            startGrayscale = true;
        } else if (compat::string_view(argv[i]) == "--capture" && i + 1 < argc) {
            capturePath = argv[i + 1];
            ++i;
        }
    }

    if (!capturePath.empty()) {
        graphics_drawing_demo::DrawingDemoForm form(startGrayscale);
        const auto bmp = form.CaptureToBitmap();
        return bmp->Save(capturePath) ? 0 : 1;
    }

    return cppui::app::Application::Run<graphics_drawing_demo::DrawingDemoForm>(startGrayscale);
}
