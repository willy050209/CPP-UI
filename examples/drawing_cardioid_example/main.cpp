// filepath: examples/drawing_cardioid_example/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the cardioid and linear gradient drawing example.
 *        心臟線與線性漸層繪圖示範應用程式進入點。
 */

#include "CardioidForm.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"

/// <summary>
/// Application entry point launching CardioidForm.
/// 應用程式進入點，啟動 CardioidForm 示範表單。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    compat::println("==================================================");
    compat::println(" CPPUI Example: GDI+ Graphics (Cardioid & Gradient)");
    compat::println("==================================================");

    return cppui::app::Application::Run<drawing_cardioid_example::CardioidForm>();
}
