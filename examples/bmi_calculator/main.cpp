// filepath: examples/bmi_calculator/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the BMI Calculator sample application with CLI capture and sample flags.
 *        BMI 計算機範例應用程式進入點，支援命令列擷圖與示範數據模式。
 */

#include "BmiForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <cstdint>

/// <summary>
/// Application entry point supporting --capture and --sample arguments.
/// 應用程式進入點，支援 --capture 與 --sample 命令列參數。
/// </summary>
/// <param name="argc">Argument count. / 引數個數。</param>
/// <param name="argv">Argument vector. / 引數字串陣列。</param>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main(int argc, char* argv[]) {
    bool sample = false;
    for (std::int32_t i = 1; i < argc; ++i) {
        if (compat::string_view(argv[i]) == "--capture" && i + 1 < argc) {
            bmi_calculator::BmiForm form(true);
            const auto bmp = form.CaptureToBitmap();
            return bmp->Save(argv[i + 1]) ? 0 : 1;
        }
        if (compat::string_view(argv[i]) == "--sample") {
            sample = true;
        }
    }
    return cppui::app::Application::Run<bmi_calculator::BmiForm>(sample);
}
