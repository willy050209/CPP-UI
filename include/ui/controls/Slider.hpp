// filepath: include/ui/controls/Slider.hpp
/**
 * @file Slider.hpp
 * @brief Slider range control supporting horizontal/vertical orientations, thumb dragging,
 *        keyboard navigation, and ValueChanged routed events.
 *        數值滑桿控制項，支援水平/垂直方向、滑塊抓取拖曳、鍵盤導航與數值變更事件。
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
/// Range drag slider control (Slider / TrackBar).
/// Provides a track and draggable Thumb supporting pointer drag, track click,
/// and keyboard arrow/page-key fine adjustments.
/// 數值範圍拖曳滑桿控制項 (Slider / TrackBar)
/// 提供軌道與滑塊 (Thumb)，支援滑鼠拖曳、軌道跳躍點選與鍵盤方向鍵微調。
/// </summary>
class Slider : public Control {
public:
    static const input::RoutedEvent ValueChangedEvent;

    /// <summary>
    /// Constructs a default Slider control (range 0.0 ~ 100.0, initial value 0.0).
    /// 建構預設滑桿控制項 (範圍 0.0 ~ 100.0，初始值 0.0)。
    /// </summary>
    Slider();

    /// <summary>
    /// Constructs a Slider control with an initial range and value.
    /// 建構具備初始範圍與數值之滑桿控制項。
    /// </summary>
    /// <param name="min">Minimum value. / 最小值。</param>
    /// <param name="max">Maximum value. / 最大值。</param>
    /// <param name="value">Initial value. / 初始值。</param>
    Slider(float min, float max, float value);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~Slider() override = default;

    /// <summary>
    /// Gets the minimum bound value (Minimum).
    /// 取得數值下限 (Minimum)。
    /// </summary>
    /// <returns>Minimum value. / 最小值。</returns>
    COMPAT_NODISCARD auto GetMinimum() const noexcept -> float { return m_minimum; }

    /// <summary>
    /// Sets the minimum bound value.
    /// 設定數值下限。
    /// </summary>
    /// <param name="min">Minimum value. / 最小值。</param>
    auto SetMinimum(float min) -> void;

    /// <summary>
    /// Gets the maximum bound value (Maximum).
    /// 取得數值上限 (Maximum)。
    /// </summary>
    /// <returns>Maximum value. / 最大值。</returns>
    COMPAT_NODISCARD auto GetMaximum() const noexcept -> float { return m_maximum; }

    /// <summary>
    /// Sets the maximum bound value.
    /// 設定數值上限。
    /// </summary>
    /// <param name="max">Maximum value. / 最大值。</param>
    auto SetMaximum(float max) -> void;

    /// <summary>
    /// Gets the current slider value (Value).
    /// 取得目前數值 (Value)。
    /// </summary>
    /// <returns>Current value. / 目前數值。</returns>
    COMPAT_NODISCARD auto GetValue() const noexcept -> float { return m_value; }

    /// <summary>
    /// Sets the current slider value (automatically clamped to [Minimum, Maximum]).
    /// 設定目前數值 (將自動限制於 [Minimum, Maximum] 範圍)。
    /// </summary>
    /// <param name="val">Target value. / 目標數值。</param>
    auto SetValue(float val) -> void;

    /// <summary>
    /// Gets the small step increment used for arrow keys (defaults to 1.0).
    /// 取得方向鍵小步進量 (SmallChange，預設為 1.0)。
    /// </summary>
    /// <returns>Small change step amount. / 微調步進量。</returns>
    COMPAT_NODISCARD auto GetSmallChange() const noexcept -> float { return m_smallChange; }

    /// <summary>
    /// Sets the small step increment used for arrow keys.
    /// 設定方向鍵小步進量。
    /// </summary>
    /// <param name="change">Small change step amount. / 微調步進量。</param>
    auto SetSmallChange(float change) noexcept -> void { m_smallChange = change; }

    /// <summary>
    /// Gets the large step increment used for PageUp/PageDown keys (defaults to 10.0).
    /// 取得翻頁鍵大步進量 (LargeChange，預設為 10.0)。
    /// </summary>
    /// <returns>Large change step amount. / 粗調步進量。</returns>
    COMPAT_NODISCARD auto GetLargeChange() const noexcept -> float { return m_largeChange; }

    /// <summary>
    /// Sets the large step increment used for PageUp/PageDown keys.
    /// 設定翻頁鍵大步進量。
    /// </summary>
    /// <param name="change">Large change step amount. / 粗調步進量。</param>
    auto SetLargeChange(float change) noexcept -> void { m_largeChange = change; }

    /// <summary>
    /// Gets the slider layout orientation (Horizontal / Vertical).
    /// 取得滑桿配置方向 (Horizontal / Vertical)。
    /// </summary>
    /// <returns>Orientation enum value. / Orientation 列舉值。</returns>
    COMPAT_NODISCARD auto GetOrientation() const noexcept -> layout::Orientation { return m_orientation; }

    /// <summary>
    /// Sets the slider layout orientation.
    /// 設定滑桿配置方向。
    /// </summary>
    /// <param name="orientation">Orientation enum value. / Orientation 列舉值。</param>
    auto SetOrientation(layout::Orientation orientation) -> void;

    /// <summary>
    /// Registers a callback invoked when the slider value changes.
    /// 註冊數值變更回呼函式。
    /// </summary>
    /// <param name="handler">Callback receiving the updated value. / 回呼常式，接收最新數值。</param>
    auto OnValueChanged(std::function<void(float)> handler) -> void;

    /// <summary>
    /// Measures the desired size of the Slider.
    /// 覆寫排版測量階段，計算滑桿期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the slider track, active highlight segment, draggable Thumb, and focus ring.
    /// 繪製滑桿軌道、進度高亮槽與拖曳旋鈕 (Thumb)。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the Slider.
    /// 套用主題規格代幣至滑桿。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 主題常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Registers pointer and keyboard input handlers for dragging and stepping.
    /// 註冊滑鼠拖曳與鍵盤步進之事件處理常式。
    /// </summary>
    auto InitializeHandlers() -> void;

    /// <summary>
    /// Updates the slider value from a local pointer coordinate.
    /// 依局部游標座標更新滑桿數值。
    /// </summary>
    /// <param name="pos">Local pointer coordinate. / 局部游標座標。</param>
    auto UpdateValueFromPosition(core::Point pos) -> void;

    /// <summary>
    /// Computes the bounding rectangle of the draggable Thumb in local coordinates.
    /// 計算拖曳旋鈕 (Thumb) 於局部座標中之邊界矩形。
    /// </summary>
    /// <returns>Thumb bounding rectangle. / 旋鈕邊界矩形。</returns>
    COMPAT_NODISCARD auto GetThumbRect() const noexcept -> core::Rect;

    // Value range, step increments, and orientation / 數值範圍、步進增量與配置方向
    float               m_minimum = 0.0f;
    float               m_maximum = 100.0f;
    float               m_value = 0.0f;
    float               m_smallChange = 1.0f;
    float               m_largeChange = 10.0f;
    layout::Orientation m_orientation = layout::Orientation::Horizontal;

    // Thumb geometry and interaction state / 旋鈕半徑與互動狀態
    float               m_thumbRadius = 7.0f;
    bool                m_isDragging = false;
    bool                m_isHovered = false;

    // Track and thumb colors / 軌道與旋鈕色彩
    core::Color         m_trackColor{ 45, 52, 65, 255 };
    core::Color         m_activeTrackColor{ 0, 160, 255, 255 };
    core::Color         m_thumbColor{ 240, 245, 255, 255 };
};

} // namespace controls
} // namespace cppui
