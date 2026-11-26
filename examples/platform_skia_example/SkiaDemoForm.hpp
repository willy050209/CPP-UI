// filepath: examples/platform_skia_example/SkiaDemoForm.hpp
/**
 * @file SkiaDemoForm.hpp
 * @brief Declares SkiaDemoForm illustrating forced Google Skia platform backend switching.
 *        宣告 SkiaDemoForm，示範強制切換至 Google Skia 平台渲染後端。
 */

#pragma once

#include "ui/app/Form.hpp"

namespace platform_skia_example {

/// <summary>
/// Demo window form showcasing forced Google Skia backend selection.
/// 平台切換 (強制使用 Skia) 示範視窗表單。
/// </summary>
class SkiaDemoForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs SkiaDemoForm and initializes the UI layout.
    /// 建構 SkiaDemoForm 並初始化介面佈局。
    /// </summary>
    SkiaDemoForm();

    /// <summary>
    /// Default virtual destructor.
    /// 解構 SkiaDemoForm 實例。
    /// </summary>
    ~SkiaDemoForm() override = default;

    /// <summary>
    /// Form load lifecycle callback logging the active platform backend.
    /// 視窗加載生命週期事件回呼，輸出目前啟用之平台渲染後端。
    /// </summary>
    auto OnLoad() -> void override;
};

} // namespace platform_skia_example
