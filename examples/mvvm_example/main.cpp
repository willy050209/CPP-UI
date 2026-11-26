// filepath: examples/mvvm_example/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the MVVM counter sample demonstrating Application::Run<CounterForm>(viewModel).
 *        MVVM 計數器範例進入點，示範 Application::Run<CounterForm>(viewModel) 啟動流程。
 */

#include "ui/app/Application.hpp"
#include "viewmodels/CounterViewModel.hpp"
#include "views/CounterForm.hpp"
#include <memory>

/// <summary>
/// Application entry point instantiating CounterViewModel and running CounterForm.
/// 應用程式進入點，建立 CounterViewModel 並啟動 CounterForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    auto viewModel = std::make_shared<CounterViewModel>();
    return cppui::app::Application::Run<CounterForm>(viewModel);
}
