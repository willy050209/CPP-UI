// filepath: examples/hello_world/HelloWorldForm.hpp
/**
 * @file HelloWorldForm.hpp
 * @brief Declares HelloWorldForm displaying a simple greeting and a close button.
 *        宣告 HelloWorldForm，展示簡易問候訊息與關閉視窗按鈕。
 */

#pragma once

#include "ui/app/Form.hpp"

/// <summary>
/// Sample Hello World desktop window form.
/// 示範用 Hello World 桌面視窗表單。
/// </summary>
class HelloWorldForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs HelloWorldForm and initializes the UI layout.
    /// 建構 HelloWorldForm 並初始化介面佈局。
    /// </summary>
    HelloWorldForm();

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~HelloWorldForm() override = default;
};
