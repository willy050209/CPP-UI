// filepath: include/ui/input/RoutedEvent.hpp
/**
 * @file RoutedEvent.hpp
 * @brief Routed event metadata descriptor and standard global event constants.
 *        路由事件元資料描述項與全域標準事件常數定義。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/input/InputTypes.hpp"

namespace cppui {
namespace input {

/// <summary>
/// Routed event metadata descriptor.
/// 路由事件元資料描述符。
/// </summary>
class RoutedEvent {
public:
    /// <summary>
    /// Constructs a routed event descriptor.
    /// 建構路由事件描述項。
    /// </summary>
    /// <param name="id">Unique integer identifier. / 唯一整數識別碼。</param>
    /// <param name="name">Event name string pointer. / 事件名稱字串指標。</param>
    /// <param name="strategy">Routing propagation strategy (Direct/Tunnel/Bubble). / 路由傳播策略 (Direct/Tunnel/Bubble)。</param>
    constexpr RoutedEvent(std::uint32_t id, const char* name, RoutingStrategy strategy) noexcept
        : m_id(id), m_name(name), m_strategy(strategy) {}

    /// <summary>
    /// Gets the event identifier.
    /// 取得事件識別碼。
    /// </summary>
    /// <returns>Identifier integer value. / 識別碼整數值。</returns>
    COMPAT_NODISCARD constexpr auto GetId() const noexcept -> std::uint32_t { return m_id; }

    /// <summary>
    /// Gets the event name string pointer.
    /// 取得事件名稱字串指標。
    /// </summary>
    /// <returns>Name string pointer. / 字串指標。</returns>
    COMPAT_NODISCARD constexpr auto GetName() const noexcept -> const char* { return m_name; }

    /// <summary>
    /// Gets the routing propagation strategy.
    /// 取得路由傳播策略。
    /// </summary>
    /// <returns>RoutingStrategy enumeration value. / RoutingStrategy 列舉值。</returns>
    COMPAT_NODISCARD constexpr auto GetStrategy() const noexcept -> RoutingStrategy { return m_strategy; }

    /// <summary>
    /// Equality comparison operator.
    /// 相等比較運算子。
    /// </summary>
    /// <param name="other">Another routed event. / 另一個路由事件。</param>
    /// <returns>True if identifiers match. / 若識別碼相同傳回 true。</returns>
    COMPAT_NODISCARD constexpr auto operator==(const RoutedEvent& other) const noexcept -> bool {
        return m_id == other.m_id;
    }

    /// <summary>
    /// Inequality comparison operator.
    /// 不相等比較運算子。
    /// </summary>
    /// <param name="other">Another routed event. / 另一個路由事件。</param>
    /// <returns>True if identifiers differ. / 若識別碼不同傳回 true。</returns>
    COMPAT_NODISCARD constexpr auto operator!=(const RoutedEvent& other) const noexcept -> bool {
        return m_id != other.m_id;
    }

private:
    std::uint32_t   m_id;
    const char*     m_name;
    RoutingStrategy m_strategy;
};

// Predefined standard global routed event constants
// 全域預定義標準路由事件常數
namespace StandardEvents {
    COMPAT_INLINE_VAR constexpr RoutedEvent PreviewPointerPressed(1, "PreviewPointerPressed", RoutingStrategy::Tunnel);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerPressed(2, "PointerPressed", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent PreviewPointerReleased(3, "PreviewPointerReleased", RoutingStrategy::Tunnel);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerReleased(4, "PointerReleased", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent PreviewPointerMoved(5, "PreviewPointerMoved", RoutingStrategy::Tunnel);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerMoved(6, "PointerMoved", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerWheel(7, "PointerWheel", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerEntered(8, "PointerEntered", RoutingStrategy::Direct);
    COMPAT_INLINE_VAR constexpr RoutedEvent PointerExited(9, "PointerExited", RoutingStrategy::Direct);

    COMPAT_INLINE_VAR constexpr RoutedEvent PreviewKeyDown(10, "PreviewKeyDown", RoutingStrategy::Tunnel);
    COMPAT_INLINE_VAR constexpr RoutedEvent KeyDown(11, "KeyDown", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent PreviewKeyUp(12, "PreviewKeyUp", RoutingStrategy::Tunnel);
    COMPAT_INLINE_VAR constexpr RoutedEvent KeyUp(13, "KeyUp", RoutingStrategy::Bubble);
    COMPAT_INLINE_VAR constexpr RoutedEvent TextInput(14, "TextInput", RoutingStrategy::Bubble);

    COMPAT_INLINE_VAR constexpr RoutedEvent GotFocus(15, "GotFocus", RoutingStrategy::Direct);
    COMPAT_INLINE_VAR constexpr RoutedEvent LostFocus(16, "LostFocus", RoutingStrategy::Direct);
    COMPAT_INLINE_VAR constexpr RoutedEvent ImeComposition(17, "ImeComposition", RoutingStrategy::Bubble);
} // namespace StandardEvents

} // namespace input
} // namespace cppui
