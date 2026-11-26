// filepath: include/ui/input/ILightDismissable.hpp
/**
 * @file ILightDismissable.hpp
 * @brief Interface for popup controls supporting light-dismiss behavior on outside clicks or Escape.
 *        輕量關閉協定介面 (ILightDismissable)，供浮層控制項實作外部點擊收合與 ESC 關閉機制。
 */

#pragma once

#include "compat/Compat.hpp"

namespace cppui {
namespace core {
class UIElement;
} // namespace core

namespace input {

/// <summary>
/// Light-dismiss protocol interface (ILightDismissable) for popup controls,
/// managed by InputManager for outside-click dismissal and Escape-key closing.
/// 輕量關閉協定介面 (ILightDismissable)，供浮層控制項實作，供 InputManager 進行全域外部點擊收合與 ESC 關閉管理。
/// </summary>
class ILightDismissable {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~ILightDismissable() = default;

    /// <summary>
    /// Queries whether the popup stays open on outside interaction.
    /// 查詢是否鎖定常開。
    /// </summary>
    /// <returns>True if the popup stays open. / 若常開回傳 true。</returns>
    COMPAT_NODISCARD virtual auto StaysOpen() const noexcept -> bool = 0;

    /// <summary>
    /// Gets the anchor placement target UIElement pointer.
    /// 取得錨定目標 UIElement 指標。
    /// </summary>
    /// <returns>Placement target pointer, or nullptr if none. / 目標元件指標，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD virtual auto PlacementTarget() const noexcept -> core::UIElement* = 0;

    /// <summary>
    /// Sets the open or closed state of the popup.
    /// 設定開啟或關閉狀態。
    /// </summary>
    /// <param name="open">True to open; false to close. / true 開啟，false 關閉。</param>
    virtual auto SetIsOpen(bool open) -> void = 0;
};

} // namespace input
} // namespace cppui
