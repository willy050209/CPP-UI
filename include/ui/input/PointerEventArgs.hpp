// filepath: include/ui/input/PointerEventArgs.hpp
/**
 * @file PointerEventArgs.hpp
 * @brief Mouse and pointer routed event arguments including window coordinates, button states, modifiers, and local projection.
 *        滑鼠與指標路由事件參數定義，包含視窗座標、按鍵狀態、修飾鍵與局部座標投影。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/Visual.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"

namespace cppui {
namespace input {

/// <summary>
/// Mouse and pointer routed event arguments (PointerEventArgs).
/// 滑鼠與指標事件參數 (PointerEventArgs)。
/// </summary>
class PointerEventArgs : public RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    PointerEventArgs() = default;

    /// <summary>
    /// Constructs full pointer event arguments.
    /// 建構完整的指標事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="windowPosition">Client-area pixel coordinates relative to window. / 相對於視窗客戶區之像素座標。</param>
    /// <param name="button">Mouse button that triggered the event. / 觸發之滑鼠按鈕。</param>
    /// <param name="modifiers">Active keyboard modifier flags. / 當前按下的鍵盤修飾鍵組合。</param>
    /// <param name="clickCount">Multi-click count. / 連擊次數。</param>
    /// <param name="wheelDeltaX">Horizontal scroll delta. / 水平滾輪滾動量。</param>
    /// <param name="wheelDeltaY">Vertical scroll delta. / 垂直滾輪滾動量。</param>
    PointerEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        core::Point windowPosition,
        pal::RawMouseButton button = pal::RawMouseButton::None,
        pal::KeyModifiers modifiers = pal::KeyModifiers::None,
        std::int32_t clickCount = 1,
        std::int32_t wheelDeltaX = 0,
        std::int32_t wheelDeltaY = 0
    ) noexcept
        : RoutedEventArgs(routedEvent, source)
        , m_windowPosition(windowPosition)
        , m_button(button)
        , m_modifiers(modifiers)
        , m_clickCount(clickCount)
        , m_wheelDeltaX(wheelDeltaX)
        , m_wheelDeltaY(wheelDeltaY) {}

    /// <summary>
    /// Gets the raw coordinates relative to the window client area.
    /// 取得相對於視窗客戶區的原生座標點。
    /// </summary>
    /// <returns>Window pixel coordinates. / 視窗像素座標點。</returns>
    COMPAT_NODISCARD auto GetWindowPosition() const noexcept -> core::Point {
        return m_windowPosition;
    }

    /// <summary>
    /// Gets the local coordinates relative to a specified visual node, or window coordinates if nullptr.
    /// 取得相對於指定視覺節點的局部座標；若傳入 nullptr 則回傳視窗根節點座標。
    /// </summary>
    /// <param name="relativeTo">Target visual node pointer (defaults to nullptr). / 目標視覺節點指標，預設為 nullptr。</param>
    /// <returns>Local coordinates. / 局部座標點。</returns>
    COMPAT_NODISCARD auto GetPosition(const core::Visual* relativeTo = nullptr) const -> core::Point {
        if (!relativeTo) {
            return m_windowPosition;
        }
        return relativeTo->PointToClient(m_windowPosition);
    }

    /// <summary>
    /// Gets the mouse button that triggered the event.
    /// 取得觸發之滑鼠按鍵。
    /// </summary>
    /// <returns>RawMouseButton enumeration value. / RawMouseButton 列舉值。</returns>
    COMPAT_NODISCARD auto GetButton() const noexcept -> pal::RawMouseButton { return m_button; }

    /// <summary>
    /// Gets the keyboard modifier key flags.
    /// 取得鍵盤修飾鍵狀態。
    /// </summary>
    /// <returns>KeyModifiers flag combination. / KeyModifiers 旗標組合。</returns>
    COMPAT_NODISCARD auto GetModifiers() const noexcept -> pal::KeyModifiers { return m_modifiers; }

    /// <summary>
    /// Gets the multi-click count.
    /// 取得連擊次數。
    /// </summary>
    /// <returns>Click count integer. / 連擊次數整數值。</returns>
    COMPAT_NODISCARD auto GetClickCount() const noexcept -> std::int32_t { return m_clickCount; }

    /// <summary>
    /// Gets the horizontal mouse wheel delta.
    /// 取得水平滾輪滾動量。
    /// </summary>
    /// <returns>Horizontal scroll delta. / 水平滾動差值。</returns>
    COMPAT_NODISCARD auto GetWheelDeltaX() const noexcept -> std::int32_t { return m_wheelDeltaX; }

    /// <summary>
    /// Gets the vertical mouse wheel delta.
    /// 取得垂直滾輪滾動量。
    /// </summary>
    /// <returns>Vertical scroll delta. / 垂直滾動差值。</returns>
    COMPAT_NODISCARD auto GetWheelDeltaY() const noexcept -> std::int32_t { return m_wheelDeltaY; }

    /// <summary>
    /// Checks whether the left mouse button triggered the event.
    /// 檢查是否為滑鼠左鍵。
    /// </summary>
    /// <returns>True if left button. / 若為左鍵傳回 true。</returns>
    COMPAT_NODISCARD auto IsLeftButton() const noexcept -> bool { return m_button == pal::RawMouseButton::Left; }

    /// <summary>
    /// Checks whether the right mouse button triggered the event.
    /// 檢查是否為滑鼠右鍵。
    /// </summary>
    /// <returns>True if right button. / 若為右鍵傳回 true。</returns>
    COMPAT_NODISCARD auto IsRightButton() const noexcept -> bool { return m_button == pal::RawMouseButton::Right; }

    /// <summary>
    /// Checks whether the middle mouse button triggered the event.
    /// 檢查是否為滑鼠中鍵。
    /// </summary>
    /// <returns>True if middle button. / 若為中鍵傳回 true。</returns>
    COMPAT_NODISCARD auto IsMiddleButton() const noexcept -> bool { return m_button == pal::RawMouseButton::Middle; }

    /// <summary>
    /// Checks whether the Control modifier key is pressed.
    /// 檢查是否按下 Control 鍵。
    /// </summary>
    /// <returns>True if pressed. / 若按下傳回 true。</returns>
    COMPAT_NODISCARD auto HasControl() const noexcept -> bool { return pal::HasModifier(m_modifiers, pal::KeyModifiers::Control); }

    /// <summary>
    /// Checks whether the Shift modifier key is pressed.
    /// 檢查是否按下 Shift 鍵。
    /// </summary>
    /// <returns>True if pressed. / 若按下傳回 true。</returns>
    COMPAT_NODISCARD auto HasShift() const noexcept -> bool { return pal::HasModifier(m_modifiers, pal::KeyModifiers::Shift); }

    /// <summary>
    /// Checks whether the Alt modifier key is pressed.
    /// 檢查是否按下 Alt 鍵。
    /// </summary>
    /// <returns>True if pressed. / 若按下傳回 true。</returns>
    COMPAT_NODISCARD auto HasAlt() const noexcept -> bool { return pal::HasModifier(m_modifiers, pal::KeyModifiers::Alt); }

private:
    core::Point          m_windowPosition{ 0.0f, 0.0f };
    pal::RawMouseButton  m_button = pal::RawMouseButton::None;
    pal::KeyModifiers    m_modifiers = pal::KeyModifiers::None;
    std::int32_t         m_clickCount = 1;
    std::int32_t         m_wheelDeltaX = 0;
    std::int32_t         m_wheelDeltaY = 0;
};

} // namespace input
} // namespace cppui
