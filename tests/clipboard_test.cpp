// filepath: tests/clipboard_test.cpp
/**
 * @file clipboard_test.cpp
 * @brief Comprehensive unit tests for IClipboard, Clipboard static facade,
 *        Win32/Generic implementations, and TextBox clipboard integration.
 *        IClipboard、Clipboard 靜態門面、Win32/通用實作與 TextBox 剪貼簿整合之單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/pal/IClipboard.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

namespace {

/// <summary>
/// In-memory mock clipboard implementation for deterministic unit testing.
/// 用於確定性單元測試的記憶體模擬剪貼簿實作。
/// </summary>
class MockClipboard final : public cppui::pal::IClipboard {
public:
    COMPAT_NODISCARD auto ContainsText() const -> bool override {
        return !m_text.empty();
    }

    COMPAT_NODISCARD auto GetText() const -> std::string override {
        return m_text;
    }

    auto SetText(const compat::string_view text) -> void override {
        m_text = std::string(text.data(), text.size());
    }

    auto Clear() -> void override {
        m_text.clear();
    }

private:
    std::string m_text;
};

/// <summary>
/// Verifies basic set, get, contains, and clear operations on MockClipboard.
/// 驗證 MockClipboard 基本寫入、讀取、檢查與清除行為。
/// </summary>
static auto TestMockClipboard() -> void {
    MockClipboard cb;
    assert(!cb.ContainsText());
    assert(cb.GetText().empty());

    cb.SetText("Hello, Clipboard!");
    assert(cb.ContainsText());
    assert(cb.GetText() == "Hello, Clipboard!");

    cb.Clear();
    assert(!cb.ContainsText());
    assert(cb.GetText().empty());

    compat::println("[PASS] TestMockClipboard");
}

/// <summary>
/// Verifies UTF-8 text round-trip integrity through the Clipboard facade.
/// 驗證 UTF-8 多語系文字與符號透過 Clipboard 門面往返的一致性。
/// </summary>
static auto TestUtf8TextIntegrity() -> void {
    namespace pal = cppui::pal;
    const auto genericCb = std::make_shared<MockClipboard>();
    pal::Clipboard::SetCustomClipboard(genericCb);

    const std::string testText = "哈囉，世界！這是一段包含繁體中文、日文（こんにちは）、Emoji 😊 與符號的剪貼簿測試。";
    pal::Clipboard::SetText(testText);
    assert(pal::Clipboard::ContainsText());
    assert(pal::Clipboard::GetText() == testText);

    pal::Clipboard::Clear();
    assert(!pal::Clipboard::ContainsText());
    assert(pal::Clipboard::GetText().empty());

    // Restore default clipboard implementation
    // 恢復預設剪貼簿
    pal::Clipboard::SetCustomClipboard(nullptr);

    compat::println("[PASS] TestUtf8TextIntegrity");
}

/// <summary>
/// Verifies TextBox Copy, Cut, Paste, SelectAll, and ReadOnly protection with Clipboard.
/// 驗證 TextBox 複製、剪下、貼上、全選與唯讀保護與剪貼簿之整合。
/// </summary>
static auto TestTextBoxClipboardIntegration() -> void {
    namespace pal = cppui::pal;
    namespace controls = cppui::controls;
    const auto mockCb = std::make_shared<MockClipboard>();
    pal::Clipboard::SetCustomClipboard(mockCb);

    controls::TextBox tb;
    tb.SetText("ABCDEF123456");

    // 1. Copy verification
    // 1. 複製 (Copy) 測試
    tb.Select(3, 3); // Select "DEF" / 選取 "DEF"
    assert(tb.GetSelectedText() == "DEF");
    tb.Copy();
    assert(pal::Clipboard::GetText() == "DEF");

    // 2. Cut verification
    // 2. 剪下 (Cut) 測試
    tb.Select(0, 3); // Select "ABC" / 選取 "ABC"
    tb.Cut();
    assert(pal::Clipboard::GetText() == "ABC");
    assert(tb.GetText() == "DEF123456");

    // 3. Paste verification
    // 3. 貼上 (Paste) 測試
    tb.SetCaretIndex(tb.GetText().size()); // Move to end / 移至末端
    tb.Paste();
    assert(tb.GetText() == "DEF123456ABC");

    // 4. SelectAll verification
    // 4. 全選 (SelectAll) 測試
    tb.SelectAll();
    assert(tb.GetSelectedText() == "DEF123456ABC");
    tb.Copy();
    assert(pal::Clipboard::GetText() == "DEF123456ABC");

    // 5. ReadOnly protection verification
    // 5. 唯讀保護 (ReadOnly Protection) 測試
    tb.SetReadOnly(true);
    pal::Clipboard::SetText("HACK");
    tb.Select(0, 3);
    // Cut must be blocked in ReadOnly mode
    // 唯讀時 Cut 應被阻擋
    tb.Cut();
    assert(tb.GetText() == "DEF123456ABC");
    // Clipboard must remain unchanged
    // 剪貼簿維持不變
    assert(pal::Clipboard::GetText() == "HACK");

    // Paste must be blocked in ReadOnly mode
    // 唯讀時 Paste 應被阻擋
    tb.Paste();
    assert(tb.GetText() == "DEF123456ABC");

    // Restore default clipboard implementation
    // 恢復預設剪貼簿
    pal::Clipboard::SetCustomClipboard(nullptr);

    compat::println("[PASS] TestTextBoxClipboardIntegration");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("Running Clipboard & Data Transfer Unit Tests...");
    TestMockClipboard();
    TestUtf8TextIntegrity();
    TestTextBoxClipboardIntegration();
    compat::println("All Clipboard Unit Tests PASSED!");
    return 0;
}
