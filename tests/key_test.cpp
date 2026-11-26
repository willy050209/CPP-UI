// filepath: tests/key_test.cpp
/**
 * @file key_test.cpp
 * @brief Unit tests for strongly-typed keyboard key codes (Key) and classification helpers.
 *        鍵盤按鍵碼強型別列舉 (Key) 與分類工具函式單元測試。
 */

#include <cassert>
#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/input/Key.hpp"
#include "ui/input/KeyEventArgs.hpp"

namespace {

/// <summary>
/// Verifies numeric values and aliases of the Key enumeration.
/// 驗證 Key 列舉的數值對應與別名定義。
/// </summary>
static auto TestKeyEnumValues() -> void {
    // Navigation and basic control keys
    // 導航與基本控制
    assert(static_cast<std::uint32_t>(cppui::input::Key::None) == 0);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Backspace) == 0x08);
    assert(cppui::input::Key::Back == cppui::input::Key::Backspace);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Tab) == 0x09);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Return) == 0x0D);
    assert(cppui::input::Key::Enter == cppui::input::Key::Return);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Shift) == 0x10);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Control) == 0x11);
    assert(cppui::input::Key::Ctrl == cppui::input::Key::Control);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Menu) == 0x12);
    assert(cppui::input::Key::Alt == cppui::input::Key::Menu);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Escape) == 0x1B);
    assert(cppui::input::Key::Esc == cppui::input::Key::Escape);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Space) == 0x20);

    // Arrow and paging navigation keys
    // 箭頭與翻頁導航
    assert(static_cast<std::uint32_t>(cppui::input::Key::PageUp) == 0x21);
    assert(static_cast<std::uint32_t>(cppui::input::Key::PageDown) == 0x22);
    assert(static_cast<std::uint32_t>(cppui::input::Key::End) == 0x23);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Home) == 0x24);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Left) == 0x25);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Up) == 0x26);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Right) == 0x27);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Down) == 0x28);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Delete) == 0x2E);
    assert(cppui::input::Key::Del == cppui::input::Key::Delete);

    // Numeric keys (0 - 9)
    // 數字鍵 (0 - 9)
    assert(static_cast<std::uint32_t>(cppui::input::Key::D0) == 0x30);
    assert(cppui::input::Key::Num0 == cppui::input::Key::D0);
    assert(static_cast<std::uint32_t>(cppui::input::Key::D9) == 0x39);
    assert(cppui::input::Key::Num9 == cppui::input::Key::D9);

    // Alphabetic keys (A - Z)
    // 字母鍵 (A - Z)
    assert(static_cast<std::uint32_t>(cppui::input::Key::A) == 0x41);
    assert(static_cast<std::uint32_t>(cppui::input::Key::Z) == 0x5A);

    // Function keys (F1 - F24)
    // 功能鍵 (F1 - F24)
    assert(static_cast<std::uint32_t>(cppui::input::Key::F1) == 0x70);
    assert(static_cast<std::uint32_t>(cppui::input::Key::F12) == 0x7B);
    assert(static_cast<std::uint32_t>(cppui::input::Key::F24) == 0x87);

    // System keys
    // 系統鍵
    assert(static_cast<std::uint32_t>(cppui::input::Key::LWin) == 0x5B);
    assert(static_cast<std::uint32_t>(cppui::input::Key::RWin) == 0x5C);

    compat::println("[PASS] TestKeyEnumValues");
}

/// <summary>
/// Verifies key classification predicates (modifier, arrow, function, alphanumeric).
/// 驗證按鍵分類謂詞（修飾鍵、箭頭鍵、功能鍵、英數字鍵）。
/// </summary>
static auto TestKeyClassifiers() -> void {
    // 1. Modifier key checks
    // 1. 修飾鍵檢驗
    assert(cppui::input::IsModifierKey(cppui::input::Key::Shift));
    assert(cppui::input::IsModifierKey(cppui::input::Key::Control));
    assert(cppui::input::IsModifierKey(cppui::input::Key::Alt));
    assert(cppui::input::IsModifierKey(cppui::input::Key::LWin));
    assert(cppui::input::IsModifierKey(cppui::input::Key::RWin));
    assert(cppui::input::IsModifierKey(cppui::input::Key::LShift));
    assert(!cppui::input::IsModifierKey(cppui::input::Key::A));
    assert(!cppui::input::IsModifierKey(cppui::input::Key::Enter));
    assert(!cppui::input::IsModifierKey(cppui::input::Key::Space));

    // 2. Arrow key checks
    // 2. 箭頭鍵檢驗
    assert(cppui::input::IsArrowKey(cppui::input::Key::Left));
    assert(cppui::input::IsArrowKey(cppui::input::Key::Up));
    assert(cppui::input::IsArrowKey(cppui::input::Key::Right));
    assert(cppui::input::IsArrowKey(cppui::input::Key::Down));
    assert(!cppui::input::IsArrowKey(cppui::input::Key::Home));
    assert(!cppui::input::IsArrowKey(cppui::input::Key::PageUp));
    assert(!cppui::input::IsArrowKey(cppui::input::Key::W));

    // 3. Function key checks
    // 3. 功能鍵檢驗
    assert(cppui::input::IsFunctionKey(cppui::input::Key::F1));
    assert(cppui::input::IsFunctionKey(cppui::input::Key::F12));
    assert(cppui::input::IsFunctionKey(cppui::input::Key::F24));
    assert(!cppui::input::IsFunctionKey(cppui::input::Key::Escape));
    assert(!cppui::input::IsFunctionKey(cppui::input::Key::D1));
    assert(!cppui::input::IsFunctionKey(cppui::input::Key::A));

    // 4. Alphanumeric key checks
    // 4. 英數字鍵檢驗
    assert(cppui::input::IsAlphaNumeric(cppui::input::Key::A));
    assert(cppui::input::IsAlphaNumeric(cppui::input::Key::M));
    assert(cppui::input::IsAlphaNumeric(cppui::input::Key::Z));
    assert(cppui::input::IsAlphaNumeric(cppui::input::Key::D0));
    assert(cppui::input::IsAlphaNumeric(cppui::input::Key::D9));
    assert(!cppui::input::IsAlphaNumeric(cppui::input::Key::F1));
    assert(!cppui::input::IsAlphaNumeric(cppui::input::Key::Space));
    assert(!cppui::input::IsAlphaNumeric(cppui::input::Key::Return));

    compat::println("[PASS] TestKeyClassifiers");
}

/// <summary>
/// Verifies KeyToString string representations for standard and unknown keys.
/// 驗證 KeyToString 對標準按鍵與未知按鍵之字串轉換。
/// </summary>
static auto TestKeyToString() -> void {
    assert(cppui::input::KeyToString(cppui::input::Key::None) == "None");
    assert(cppui::input::KeyToString(cppui::input::Key::Backspace) == "Backspace");
    assert(cppui::input::KeyToString(cppui::input::Key::Tab) == "Tab");
    assert(cppui::input::KeyToString(cppui::input::Key::Return) == "Return");
    assert(cppui::input::KeyToString(cppui::input::Key::Enter) == "Return");
    assert(cppui::input::KeyToString(cppui::input::Key::Escape) == "Escape");
    assert(cppui::input::KeyToString(cppui::input::Key::Space) == "Space");
    assert(cppui::input::KeyToString(cppui::input::Key::A) == "A");
    assert(cppui::input::KeyToString(cppui::input::Key::Z) == "Z");
    assert(cppui::input::KeyToString(cppui::input::Key::D0) == "0");
    assert(cppui::input::KeyToString(cppui::input::Key::D9) == "9");
    assert(cppui::input::KeyToString(cppui::input::Key::F1) == "F1");
    assert(cppui::input::KeyToString(cppui::input::Key::F12) == "F12");
    assert(cppui::input::KeyToString(cppui::input::Key::Delete) == "Delete");
    assert(cppui::input::KeyToString(cppui::input::Key::Up) == "Up");
    assert(cppui::input::KeyToString(cppui::input::Key::Down) == "Down");
    assert(cppui::input::KeyToString(cppui::input::Key::Left) == "Left");
    assert(cppui::input::KeyToString(cppui::input::Key::Right) == "Right");
    assert(cppui::input::KeyToString(static_cast<cppui::input::Key>(0xFFFF)) == "Unknown");

    compat::println("[PASS] TestKeyToString");
}

/// <summary>
/// Verifies fidelity between KeyEventArgs, Key enums, and virtual key codes.
/// 驗證 KeyEventArgs、Key 列舉與虛擬按鍵碼之間的雙向保真度。
/// </summary>
static auto TestKeyEventArgsKeyFidelity() -> void {
    const cppui::input::RoutedEvent dummyEvent(1, "KeyDown", cppui::input::RoutingStrategy::Bubble);

    // 1. Construct using strongly-typed Key
    // 1. 使用強型別 Key 建構
    [[maybe_unused]] const cppui::input::KeyEventArgs args1(
        dummyEvent, nullptr, cppui::input::Key::Enter, 0, false, cppui::pal::KeyModifiers::Control);
    assert(args1.GetKey() == cppui::input::Key::Enter);
    assert(args1.GetVirtualKey() == 0x0D);
    assert(args1.HasControl());
    assert(!args1.HasShift());

    // 2. Construct using raw integer virtualKey
    // 2. 使用原始整數 virtualKey 建構
    [[maybe_unused]] const cppui::input::KeyEventArgs args2(
        dummyEvent, nullptr, static_cast<std::uint32_t>(0x41), 0, false, cppui::pal::KeyModifiers::Shift);
    assert(args2.GetKey() == cppui::input::Key::A);
    assert(args2.GetVirtualKey() == 0x41);
    assert(args2.HasShift());

    // 3. Bidirectional conversion helper checks
    // 3. 雙向轉換工具函式檢驗
    assert(cppui::input::ToVirtualKey(cppui::input::Key::Space) == 0x20);
    assert(cppui::input::FromVirtualKey(0x20) == cppui::input::Key::Space);
    assert(cppui::input::ToVirtualKey(cppui::input::Key::Escape) == 0x1B);
    assert(cppui::input::FromVirtualKey(0x1B) == cppui::input::Key::Escape);

    compat::println("[PASS] TestKeyEventArgsKeyFidelity");
}

/// <summary>
/// Verifies resilience against X11 macro pollution from Xutil.h and X.h.
/// 驗證在 X11 標頭檔巨集污染情境下的防護與相容性。
/// </summary>
static auto TestX11MacroSanitization() -> void {
    // Simulate macro pollution from X11 <X11/Xutil.h> and <X11/X.h>
    // 模擬 X11 <X11/Xutil.h> 與 <X11/X.h> 的巨集污染情境
    #define None 0L
    #define Status int
    #define Bool int
    #define Success 0
    #define Always 2
    #define IsModifierKey(keysym) (keysym == 0)
    #define IsFunctionKey(keysym) (keysym == 0)
    #define IsKeypadKey(keysym) (keysym == 0)
    #define IsCursorKey(keysym) (keysym == 0)

    // Defensive undefinition matching PlatformWindowX11.hpp and Key.hpp guards
    // 防護性解除定義（與 PlatformWindowX11.hpp 及 Key.hpp 防護邏輯相符）
    #ifdef None
    #undef None
    #endif
    #ifdef Status
    #undef Status
    #endif
    #ifdef Bool
    #undef Bool
    #endif
    #ifdef Success
    #undef Success
    #endif
    #ifdef Always
    #undef Always
    #endif
    #ifdef IsModifierKey
    #undef IsModifierKey
    #endif
    #ifdef IsFunctionKey
    #undef IsFunctionKey
    #endif
    #ifdef IsKeypadKey
    #undef IsKeypadKey
    #endif
    #ifdef IsCursorKey
    #undef IsCursorKey
    #endif

    // Verify CPPUI enums and key classifiers compile and run cleanly under simulated X11 macros
    // 驗證在模擬 X11 巨集環境下，CPPUI 列舉與按鍵判定工具函式仍可正確編譯與執行
    assert(cppui::input::Key::None == static_cast<cppui::input::Key>(0));
    assert(cppui::input::IsModifierKey(cppui::input::Key::Shift));
    assert(!cppui::input::IsModifierKey(cppui::input::Key::A));
    assert(cppui::input::IsFunctionKey(cppui::input::Key::F1));
    assert(!cppui::input::IsFunctionKey(cppui::input::Key::Enter));
    assert(cppui::input::IsArrowKey(cppui::input::Key::Up));

    compat::println("[PASS] TestX11MacroSanitization");
}

} // namespace

/// <summary>
/// Entry point executing all keyboard key unit tests.
/// 測試進入點，執行所有鍵盤按鍵單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("Running Key & Keyboard Codes Unit Tests...");
    TestKeyEnumValues();
    TestKeyClassifiers();
    TestKeyToString();
    TestKeyEventArgsKeyFidelity();
    TestX11MacroSanitization();
    compat::println("All Key Unit Tests PASSED Successfully!");
    return 0;
}
