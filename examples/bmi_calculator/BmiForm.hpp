// filepath: examples/bmi_calculator/BmiForm.hpp
/**
 * @file BmiForm.hpp
 * @brief Declares the BmiForm interactive health calculator UI.
 *        宣告 BmiForm 互動式健康計算機視窗表單。
 */

#pragma once

#include <memory>
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/TextBox.hpp"

namespace bmi_calculator {

/// <summary>
/// Modern interactive BMI (Body Mass Index) calculator window form.
/// 現代化 BMI 身體質量指數計算機視窗表單。
/// </summary>
class BmiForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs BmiForm and initializes UI controls and layout.
    /// 建構 BmiForm 並初始化介面控制項與佈局。
    /// </summary>
    /// <param name="populateSample">Whether to prefill sample data and calculate BMI. / 是否預先填入示範數據並執行計算。</param>
    explicit BmiForm(bool populateSample = false);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~BmiForm() override = default;

private:
    /// <summary>
    /// Executes BMI calculation and updates UI labels.
    /// 執行 BMI 計算並更新介面顯示。
    /// </summary>
    auto CalculateBmi() -> void;

    /// <summary>
    /// Resets all input fields and result labels to their initial state.
    /// 重設所有輸入方塊與結果標籤。
    /// </summary>
    auto ResetFields() -> void;

    // Height input text box / 身高輸入方塊
    std::shared_ptr<cppui::controls::TextBox> m_heightBox;
    // Weight input text box / 體重輸入方塊
    std::shared_ptr<cppui::controls::TextBox> m_weightBox;
    // Calculated BMI value label / 計算結果數值標籤
    std::shared_ptr<cppui::controls::Label> m_resultValueLabel;
    // Health category classification label / 體位判定標籤
    std::shared_ptr<cppui::controls::Label> m_resultCategoryLabel;
    // Health recommendation message label / 健康建議說明標籤
    std::shared_ptr<cppui::controls::Label> m_adviceLabel;
    // Calculate BMI action button / 計算 BMI 按鈕
    std::shared_ptr<cppui::controls::Button> m_calcButton;
    // Reset fields action button / 重設清除按鈕
    std::shared_ptr<cppui::controls::Button> m_resetButton;
};

} // namespace bmi_calculator
