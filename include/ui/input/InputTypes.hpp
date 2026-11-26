// filepath: include/ui/input/InputTypes.hpp
/**
 * @file InputTypes.hpp
 * @brief Enumerations for the input system (RoutingStrategy, FocusNavigationDirection).
 *        輸入系統列舉型別定義 (RoutingStrategy, FocusNavigationDirection)。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/pal/RawInputEvent.hpp"

namespace cppui {
namespace input {

/// <summary>
/// Event propagation strategy along the visual tree.
/// 路由事件傳播策略。
/// </summary>
enum class RoutingStrategy : std::uint8_t {
    // Tunneling strategy: propagates from Root down to Target (typically Preview* events).
    // 隧道策略：自根節點 (Root) 向下傳遞至目標節點 (Target)，通常為 Preview* 事件。
    Tunnel,
    // Bubbling strategy: propagates from Target up to Root (standard interactive events).
    // 冒泡策略：自目標節點 (Target) 向上傳遞至根節點 (Root)，通常為常規互動事件。
    Bubble,
    // Direct strategy: dispatched directly to the target node without tree propagation (e.g., PointerEntered, GotFocus).
    // 直接策略：不進行樹狀傳播，直接發送給目標節點 (例如 PointerEntered, GotFocus)。
    Direct
};

/// <summary>
/// Keyboard focus navigation direction.
/// 焦點導航方向。
/// </summary>
enum class FocusNavigationDirection : std::uint8_t {
    // Tab key: navigate forward to the next focusable element.
    // Tab 鍵：順向導航至下一個焦點元件。
    Next,
    // Shift + Tab key: navigate backward to the previous focusable element.
    // Shift + Tab 鍵：逆向導航至上一個焦點元件。
    Previous
};

} // namespace input
} // namespace cppui
