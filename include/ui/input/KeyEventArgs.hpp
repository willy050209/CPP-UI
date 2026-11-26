// filepath: include/ui/input/KeyEventArgs.hpp
/**
 * @file KeyEventArgs.hpp
 * @brief Routed event arguments for keyboard keys (KeyEventArgs), text input (TextInputEventArgs), and IME composition (ImeCompositionEventArgs).
 *        鍵盤按鍵 (KeyEventArgs)、文字輸入 (TextInputEventArgs) 與 IME 組字 (ImeCompositionEventArgs) 路由事件參數定義。
 */

#pragma once

#include <cstdint>
#include <string>
#include "compat/Compat.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"
#include "ui/input/Key.hpp"

namespace cppui {
namespace input {

/// <summary>
/// Keyboard key routed event arguments (KeyEventArgs).
/// 鍵盤按鍵事件參數 (KeyEventArgs)。
/// </summary>
class KeyEventArgs : public RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    KeyEventArgs() = default;

    /// <summary>
    /// Constructs strongly-typed key event arguments.
    /// 建構強型別按鍵事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="key">Strongly-typed key code. / 強型別按鍵碼。</param>
    /// <param name="scanCode">Hardware scan code (defaults to 0). / 硬體掃描碼，預設為 0。</param>
    /// <param name="isRepeat">Whether auto-repeated from holding key (defaults to false). / 是否為長按重複觸發，預設為 false。</param>
    /// <param name="modifiers">Active keyboard modifier key flags. / 當前按下的鍵盤修飾鍵組合。</param>
    KeyEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        Key key,
        std::uint32_t scanCode = 0,
        bool isRepeat = false,
        pal::KeyModifiers modifiers = pal::KeyModifiers::None
    ) noexcept
        : RoutedEventArgs(routedEvent, source)
        , m_key(key)
        , m_virtualKey(static_cast<std::uint32_t>(key))
        , m_scanCode(scanCode)
        , m_isRepeat(isRepeat)
        , m_modifiers(modifiers) {}

    /// <summary>
    /// Constructs key event arguments from a raw virtual-key code.
    /// 建構完整的按鍵事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="virtualKey">Raw virtual-key code. / 虛擬鍵盤碼。</param>
    /// <param name="scanCode">Hardware scan code (defaults to 0). / 硬體掃描碼，預設為 0。</param>
    /// <param name="isRepeat">Whether auto-repeated from holding key (defaults to false). / 是否為長按重複觸發，預設為 false。</param>
    /// <param name="modifiers">Active keyboard modifier key flags. / 當前按下的鍵盤修飾鍵組合。</param>
    KeyEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        std::uint32_t virtualKey,
        std::uint32_t scanCode = 0,
        bool isRepeat = false,
        pal::KeyModifiers modifiers = pal::KeyModifiers::None
    ) noexcept
        : RoutedEventArgs(routedEvent, source)
        , m_key(static_cast<Key>(virtualKey))
        , m_virtualKey(virtualKey)
        , m_scanCode(scanCode)
        , m_isRepeat(isRepeat)
        , m_modifiers(modifiers) {}

    /// <summary>
    /// Gets the strongly-typed key code.
    /// 取得強型別按鍵碼。
    /// </summary>
    /// <returns>Key enumeration value. / Key 列舉值。</returns>
    COMPAT_NODISCARD auto GetKey() const noexcept -> Key { return m_key; }

    /// <summary>
    /// Gets the raw virtual-key code.
    /// 取得虛擬鍵碼。
    /// </summary>
    /// <returns>Virtual-key integer value. / 虛擬鍵碼整數值。</returns>
    COMPAT_NODISCARD auto GetVirtualKey() const noexcept -> std::uint32_t { return m_virtualKey; }

    /// <summary>
    /// Gets the hardware scan code.
    /// 取得硬體掃描碼。
    /// </summary>
    /// <returns>Scan code integer value. / 掃描碼整數值。</returns>
    COMPAT_NODISCARD auto GetScanCode() const noexcept -> std::uint32_t { return m_scanCode; }

    /// <summary>
    /// Checks whether this event is an auto-repeat from holding the key.
    /// 檢查是否為長按重複觸發。
    /// </summary>
    /// <returns>True if repeat event. / 若為重複觸發傳回 true。</returns>
    COMPAT_NODISCARD auto IsRepeat() const noexcept -> bool { return m_isRepeat; }

    /// <summary>
    /// Gets the keyboard modifier key flags.
    /// 取得鍵盤修飾鍵狀態。
    /// </summary>
    /// <returns>KeyModifiers flag combination. / KeyModifiers 旗標組合。</returns>
    COMPAT_NODISCARD auto GetModifiers() const noexcept -> pal::KeyModifiers { return m_modifiers; }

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
    Key               m_key = Key::None;
    std::uint32_t     m_virtualKey = 0;
    std::uint32_t     m_scanCode = 0;
    bool              m_isRepeat = false;
    pal::KeyModifiers m_modifiers = pal::KeyModifiers::None;
};

/// <summary>
/// Keyboard text input routed event arguments (TextInputEventArgs).
/// 鍵盤文字輸入事件參數 (TextInputEventArgs)。
/// </summary>
class TextInputEventArgs : public RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    TextInputEventArgs() = default;

    /// <summary>
    /// Constructs text input event arguments.
    /// 建構文字輸入事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="codepoint">UTF-32 Unicode codepoint. / UTF-32 Unicode 碼點。</param>
    /// <param name="text">UTF-8 text string view. / UTF-8 文字字串視圖。</param>
    TextInputEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        std::uint32_t codepoint,
        compat::string_view text
    )
        : RoutedEventArgs(routedEvent, source)
        , m_codepoint(codepoint)
        , m_text(text.data(), text.size()) {}

    /// <summary>
    /// Gets the Unicode codepoint.
    /// 取得 Unicode 碼點。
    /// </summary>
    /// <returns>Unicode codepoint value. / Unicode 碼點數值。</returns>
    COMPAT_NODISCARD auto GetCodepoint() const noexcept -> std::uint32_t { return m_codepoint; }

    /// <summary>
    /// Gets the input text string view.
    /// 取得輸入文字字串視圖。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view {
        return compat::string_view(m_text.data(), m_text.size());
    }

private:
    std::uint32_t m_codepoint = 0;
    std::string   m_text;
};

/// <summary>
/// IME composition and result routed event arguments (ImeCompositionEventArgs).
/// IME 輸入法組字/定稿事件參數 (ImeCompositionEventArgs)。
/// </summary>
class ImeCompositionEventArgs : public RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ImeCompositionEventArgs() = default;

    /// <summary>
    /// Constructs IME composition event arguments.
    /// 建構 IME 組字事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="compositionText">UTF-8 composition or committed text view. / 組字或定稿之 UTF-8 文字視圖。</param>
    /// <param name="cursorPosition">Caret offset within the composition string. / 組字串內之游標位置。</param>
    /// <param name="isCommitted">Whether the text is committed (true for committed, false for composing). / 是否為已定稿確認文字 (true 代表定稿，false 代表組字中)。</param>
    ImeCompositionEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        compat::string_view compositionText,
        std::int32_t cursorPosition,
        bool isCommitted
    )
        : RoutedEventArgs(routedEvent, source)
        , m_compositionText(compositionText.data(), compositionText.size())
        , m_cursorPosition(cursorPosition)
        , m_isCommitted(isCommitted) {}

    /// <summary>
    /// Gets the composition or committed text view.
    /// 取得組字或定稿之文字視圖。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetCompositionText() const noexcept -> compat::string_view {
        return compat::string_view(m_compositionText.data(), m_compositionText.size());
    }

    /// <summary>
    /// Gets the caret character offset within the composition string.
    /// 取得組字游標字元偏移位置。
    /// </summary>
    /// <returns>Caret character index. / 游標字元索引。</returns>
    COMPAT_NODISCARD auto GetCursorPosition() const noexcept -> std::int32_t {
        return m_cursorPosition;
    }

    /// <summary>
    /// Checks whether the composition text has been committed.
    /// 檢查該組字文字是否已定稿確認。
    /// </summary>
    /// <returns>True if committed; false while composing. / 若已確認定稿傳回 true，否則為組字中傳回 false。</returns>
    COMPAT_NODISCARD auto IsCommitted() const noexcept -> bool {
        return m_isCommitted;
    }

private:
    std::string  m_compositionText;
    std::int32_t m_cursorPosition = 0;
    bool         m_isCommitted = false;
};

} // namespace input
} // namespace cppui
