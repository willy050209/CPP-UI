// filepath: include/ui/controls/ProgressBar.hpp
/**
 * @file ProgressBar.hpp
 * @brief ProgressBar control supporting horizontal/vertical orientations,
 *        smooth value fill, step increments, and indeterminate mode.
 *        進度指示條控制項，支援水平/垂直方向、平滑數值填色與步進運算。
 */

#pragma once

#include <functional>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/input/RoutedEvent.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// ProgressBar control supporting value ranges (Min/Max/Value), step increments (Step/Increment),
/// horizontal/vertical orientations, and indeterminate marquee state.
/// 進度指示條控制項 (ProgressBar)
/// 支援數值範圍 (Min/Max/Value)、步進推進 (Step/Increment)、水平或垂直方向與未定狀態。
/// </summary>
class ProgressBar : public Control {
public:
    static const input::RoutedEvent ValueChangedEvent;

    /// <summary>
    /// Constructs a default ProgressBar control (range 0.0 ~ 100.0, initial value 0.0).
    /// 建構預設進度條控制項 (範圍 0.0 ~ 100.0，初始值 0.0)。
    /// </summary>
    ProgressBar();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ProgressBar() override = default;

    /// <summary>
    /// Gets the minimum progress bound (Minimum).
    /// 取得進度下限數值 (Minimum)。
    /// </summary>
    /// <returns>Minimum value. / 最小值。</returns>
    COMPAT_NODISCARD auto GetMinimum() const noexcept -> float { return m_minimum; }

    /// <summary>
    /// Sets the minimum progress bound.
    /// 設定進度下限數值。
    /// </summary>
    /// <param name="min">Minimum value. / 最小值。</param>
    auto SetMinimum(float min) -> void;

    /// <summary>
    /// Gets the maximum progress bound (Maximum).
    /// 取得進度上限數值 (Maximum)。
    /// </summary>
    /// <returns>Maximum value. / 最大值。</returns>
    COMPAT_NODISCARD auto GetMaximum() const noexcept -> float { return m_maximum; }

    /// <summary>
    /// Sets the maximum progress bound.
    /// 設定進度上限數值。
    /// </summary>
    /// <param name="max">Maximum value. / 最大值。</param>
    auto SetMaximum(float max) -> void;

    /// <summary>
    /// Gets the current progress value (Value).
    /// 取得目前進度數值 (Value)。
    /// </summary>
    /// <returns>Current value. / 目前值。</returns>
    COMPAT_NODISCARD auto GetValue() const noexcept -> float { return m_value; }

    /// <summary>
    /// Sets the current progress value (automatically clamped to [Minimum, Maximum]).
    /// 設定目前進度數值 (將自動限制於 [Minimum, Maximum] 範圍)。
    /// </summary>
    /// <param name="val">Target value. / 目標值。</param>
    auto SetValue(float val) -> void;

    /// <summary>
    /// Gets the step increment amount (Step, defaults to 10.0).
    /// 取得步進量數值 (Step，預設為 10.0)。
    /// </summary>
    /// <returns>Step increment value. / 步進值。</returns>
    COMPAT_NODISCARD auto GetStep() const noexcept -> float { return m_step; }

    /// <summary>
    /// Sets the step increment amount.
    /// 設定步進量數值。
    /// </summary>
    /// <param name="step">Step increment value. / 步進值。</param>
    auto SetStep(float step) noexcept -> void { m_step = step; }

    /// <summary>
    /// Advances the progress value by the configured Step amount (WinForms PerformStep equivalent).
    /// 依目前設定之 Step 步進量推進進度值 (對標 WinForms PerformStep)。
    /// </summary>
    auto PerformStep() -> void;

    /// <summary>
    /// Increases the progress value by the specified increment (WinForms Increment equivalent).
    /// 增加指定之進度增量 (對標 WinForms Increment)。
    /// </summary>
    /// <param name="val">Increment value to add. / 欲增加之數值。</param>
    auto Increment(float val) -> void;

    /// <summary>
    /// Gets the ProgressBar layout orientation (Horizontal / Vertical).
    /// 取得進度條配置方向 (Horizontal / Vertical)。
    /// </summary>
    /// <returns>Orientation enum value. / Orientation 列舉值。</returns>
    COMPAT_NODISCARD auto GetOrientation() const noexcept -> layout::Orientation { return m_orientation; }

    /// <summary>
    /// Sets the ProgressBar layout orientation.
    /// 設定進度條配置方向。
    /// </summary>
    /// <param name="orientation">Orientation enum value. / Orientation 列舉值。</param>
    auto SetOrientation(layout::Orientation orientation) -> void;

    /// <summary>
    /// Checks whether indeterminate marquee mode is active.
    /// 檢查是否處於未定跑馬燈狀態 (Indeterminate)。
    /// </summary>
    /// <returns>True if indeterminate, otherwise false. / 若為未定狀態傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsIndeterminate() const noexcept -> bool { return m_isIndeterminate; }

    /// <summary>
    /// Enables or disables indeterminate marquee mode.
    /// 設定是否啟用未定跑馬燈狀態。
    /// </summary>
    /// <param name="indeterminate">True for indeterminate mode, false for determinate value mode. / true 啟用未定態，false 為確定數值態。</param>
    auto SetIndeterminate(bool indeterminate) -> void;

    /// <summary>
    /// Registers a callback invoked when the progress value changes.
    /// 註冊進度數值變更回呼函式。
    /// </summary>
    /// <param name="handler">Callback receiving the updated value. / 回呼常式，接收最新數值。</param>
    auto OnValueChanged(std::function<void(float)> handler) -> void;

    /// <summary>
    /// Measures the desired size of the ProgressBar.
    /// 覆寫排版測量階段，計算進度條期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the progress bar track, fill indicator, and outer border.
    /// 繪製進度條軌道槽與進度填充條。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the ProgressBar.
    /// 套用主題規格代幣至進度條。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 主題常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    // Range, value, orientation, indeterminate flag, and fill color
    // 數值範圍、目前值、配置方向、未定態旗標與進度填充色彩
    float               m_minimum = 0.0f;
    float               m_maximum = 100.0f;
    float               m_value = 0.0f;
    float               m_step = 10.0f;
    layout::Orientation m_orientation = layout::Orientation::Horizontal;
    bool                m_isIndeterminate = false;

    core::Color         m_progressColor{ 0, 160, 255, 255 };
};

} // namespace controls
} // namespace cppui
