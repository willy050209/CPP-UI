// filepath: include/ui/controls/CheckBox.hpp
/**
 * @file CheckBox.hpp
 * @brief CheckBox control supporting checked/unchecked/indeterminate states,
 *        vector check mark rendering, and routed state-change events.
 *        核取方塊控制項，支援勾選狀態切換、勾選標記繪製與狀態變更路由事件。
 */

#pragma once

#include <cstdint>
#include <functional>
#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// CheckBox check state enumeration (aligned with .NET CheckState).
/// 核取方塊勾選狀態列舉 (CheckState，對標 .NET CheckState)。
/// </summary>
enum class CheckState : std::uint32_t {
    Unchecked     = 0,
    Checked       = 1,
    Indeterminate = 2
};

/// <summary>
/// CheckBox control supporting two-state and three-state toggling, vector mark drawing,
/// custom label content, and Checked / Unchecked / Indeterminate routed events.
/// 核取方塊控制項 (CheckBox)
/// 具備打勾狀態切換、三態未定模式、勾選標記向量繪製、自訂標籤與 Checked / Unchecked / Indeterminate 路由事件。
/// </summary>
class CheckBox : public Button {
public:
    using CheckState = cppui::controls::CheckState;

    static const input::RoutedEvent CheckedEvent;
    static const input::RoutedEvent UncheckedEvent;
    static const input::RoutedEvent IndeterminateEvent;

    /// <summary>
    /// Constructs an empty CheckBox control.
    /// 建構空白核取方塊控制項。
    /// </summary>
    CheckBox();

    /// <summary>
    /// Constructs a CheckBox control with label text.
    /// 建構帶有標籤文字之核取方塊控制項。
    /// </summary>
    /// <param name="label">Label text string view. / 標籤文字視圖。</param>
    explicit CheckBox(compat::string_view label);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~CheckBox() override = default;

    /// <summary>
    /// Checks whether the CheckBox is currently in the Checked state.
    /// 檢查當前是否處於勾選狀態。
    /// </summary>
    /// <returns>True if checked, otherwise false. / 若已勾選回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsChecked() const noexcept -> bool { return m_checkState == CheckState::Checked; }

    /// <summary>
    /// Sets the checked state and raises Checked or Unchecked events when changed.
    /// 設定核取方塊之勾選狀態，並視情況觸發 Checked 或 Unchecked 事件。
    /// </summary>
    /// <param name="checked">True to check, false to uncheck. / true 為勾選，false 為取消勾選。</param>
    auto SetChecked(bool checked) -> void;

    /// <summary>
    /// Checks whether three-state (indeterminate) mode is enabled.
    /// 檢查是否支援未定 (三態) 勾選模式。
    /// </summary>
    /// <returns>True if three-state is enabled, otherwise false. / 若支援三態傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsThreeState() const noexcept -> bool { return m_isThreeState; }

    /// <summary>
    /// Enables or disables three-state checking mode.
    /// 設定是否啟用三態勾選模式。
    /// </summary>
    /// <param name="threeState">True for three-state, false for two-state. / true 為啟用三態，false 為標準雙態。</param>
    auto SetIsThreeState(bool threeState) noexcept -> void { m_isThreeState = threeState; }

    /// <summary>
    /// Gets the current three-state CheckState value.
    /// 取得目前三態勾選狀態 (CheckState)。
    /// </summary>
    /// <returns>CheckState enum value. / CheckState 列舉值。</returns>
    COMPAT_NODISCARD auto GetCheckState() const noexcept -> CheckState { return m_checkState; }

    /// <summary>
    /// Sets the current three-state CheckState value.
    /// 設定目前三態勾選狀態。
    /// </summary>
    /// <param name="state">CheckState enum value. / CheckState 列舉值。</param>
    auto SetCheckState(CheckState state) -> void;

    /// <summary>
    /// Toggles the current check state (cycles Unchecked -> Checked -> Indeterminate in three-state mode).
    /// 反轉目前勾選狀態 (雙態時切換，三態時循環 Unchecked -> Checked -> Indeterminate)。
    /// </summary>
    auto Toggle() -> void;

    /// <summary>
    /// Registers a callback invoked when checked state changes between Checked and Unchecked.
    /// 註冊勾選狀態變更回呼函式。
    /// </summary>
    /// <param name="handler">Callback receiving the new checked boolean state. / 狀態變更回呼函式，接受目前勾選狀態。</param>
    auto OnCheckedChanged(std::function<void(bool)> handler) -> void;

    /// <summary>
    /// Registers a callback invoked when entering the Indeterminate state.
    /// 註冊未定狀態事件回呼函式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼常式。</param>
    auto OnIndeterminate(std::function<void()> handler) -> void;

    /// <summary>
    /// Measures the combined desired size of the check box and label content.
    /// 覆寫尺寸度量，計算方塊與文字之綜合期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the label content beside the check box square.
    /// 覆寫排列階段，佈局方塊與文字相對位置。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the check box border, vector check/indeterminate mark, and focus ring.
    /// 繪製核取方塊外框、勾選狀態標記與文字。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the CheckBox.
    /// 套用主題規格代幣至核取方塊。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 欲套用之 Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    // Check state, dimensions, and accent color / 勾選狀態、尺寸與勾選填色
    CheckState  m_checkState = CheckState::Unchecked;
    bool        m_isThreeState = false;
    float       m_boxSize = 18.0f;
    float       m_boxSpacing = 8.0f;

    // Blue check fill color / 勾選時藍色填色
    core::Color m_checkColor{ 0, 160, 255, 255 };
};

} // namespace controls
} // namespace cppui
