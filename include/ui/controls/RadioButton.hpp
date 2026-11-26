// filepath: include/ui/controls/RadioButton.hpp
/**
 * @file RadioButton.hpp
 * @brief RadioButton control supporting mutually exclusive group selection,
 *        circular vector indicator rendering, and checked state-change events.
 *        單選按鈕控制項，支援群組互斥選取、圓形向量指示標記與狀態變更事件。
 */

#pragma once

#include <functional>
#include <string>
#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// RadioButton control inheriting from Button.
/// Renders a circular selection indicator with a text label and enforces mutual exclusion
/// among siblings in the same parent container or sharing the same GroupName.
/// 單選按鈕控制項 (RadioButton)
/// 繼承自 Button，提供圓形標記與文字標籤，支援同父容器或同 GroupName 互斥選取機制。
/// </summary>
class RadioButton : public Button {
public:
    static const input::RoutedEvent CheckedEvent;
    static const input::RoutedEvent UncheckedEvent;

    /// <summary>
    /// Constructs an empty RadioButton control.
    /// 建構空白單選按鈕控制項。
    /// </summary>
    RadioButton();

    /// <summary>
    /// Constructs a RadioButton control with label text.
    /// 建構帶有標籤文字之單選按鈕控制項。
    /// </summary>
    /// <param name="label">Label text string view. / 標籤文字視圖。</param>
    explicit RadioButton(compat::string_view label);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~RadioButton() override = default;

    /// <summary>
    /// Checks whether this RadioButton is currently selected.
    /// 檢查當前單選按鈕是否被選取。
    /// </summary>
    /// <returns>True if selected, otherwise false. / 若已選取傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsChecked() const noexcept -> bool { return m_isChecked; }

    /// <summary>
    /// Sets the selected state and automatically unchecks other RadioButtons in the same group.
    /// 設定單選按鈕之選取狀態，並自動觸發同群組互斥排他。
    /// </summary>
    /// <param name="checked">True to select, false to deselect. / true 為選取，false 為取消選取。</param>
    auto SetChecked(bool checked) -> void;

    /// <summary>
    /// Gets the RadioButton group name (GroupName).
    /// 取得單選按鈕所屬群組名稱 (GroupName)。
    /// </summary>
    /// <returns>Group name string view. / 群組名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetGroupName() const noexcept -> compat::string_view { return m_groupName; }

    /// <summary>
    /// Sets the RadioButton group name (empty string groups by direct visual parent).
    /// 設定單選按鈕所屬群組名稱 (空字串代表依所屬父容器自動分組)。
    /// </summary>
    /// <param name="name">Group name string view. / 群組名稱字串視圖。</param>
    auto SetGroupName(compat::string_view name) -> void;

    /// <summary>
    /// Registers a callback invoked when selection state changes.
    /// 註冊選取狀態變更回呼函式。
    /// </summary>
    /// <param name="handler">Callback receiving the new checked boolean state. / 回呼常式，接收當前選取狀態布林值。</param>
    auto OnCheckedChanged(std::function<void(bool)> handler) -> void;

    /// <summary>
    /// Measures the combined desired size of the radio circle and label content.
    /// 覆寫尺寸度量，計算圓圈與標籤文字所需期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the label content beside the radio circle.
    /// 覆寫排列階段，佈局圓圈與標籤文字相對位置。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the radio outer circle, inner selection dot, and focus ring.
    /// 繪製單選按鈕外框、選取內核心圓與標籤文字。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the RadioButton.
    /// 套用主題規格代幣至單選按鈕。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 主題常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Unchecks all other RadioButtons belonging to the same exclusion group.
    /// 取消選取同群組內所有其他單選按鈕。
    /// </summary>
    auto ClearOtherRadioButtonsInGroup() -> void;

    // Selection state, group name, geometry metrics, and accent color
    // 選取狀態、群組名稱、幾何度量與勾選色彩
    bool        m_isChecked = false;
    std::string m_groupName;
    float       m_circleRadius = 8.0f;
    float       m_boxSpacing = 8.0f;

    core::Color m_checkColor{ 0, 160, 255, 255 };
};

} // namespace controls
} // namespace cppui
