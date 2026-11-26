// filepath: tests/theme_test.cpp
/**
 * @file theme_test.cpp
 * @brief Unit tests for centralized theme system (Design Tokens, ThemeManager) and control theme inheritance.
 *        集中式主題系統 (Design Tokens / ThemeManager) 與控制項繼承單元測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include "compat/Compat.hpp"
#include "ui/theme/ThemeTypes.hpp"
#include "ui/theme/ColorTokens.hpp"
#include "ui/theme/TypographyTokens.hpp"
#include "ui/theme/MetricTokens.hpp"
#include "ui/theme/Theme.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/TextBlock.hpp"

/// <summary>
/// Entry point executing centralized theme, design token, and control theming unit tests.
/// 測試進入點，執行集中式主題、設計代幣與控制項主題繼承單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace theme = cppui::theme;
    namespace core = cppui::core;
    namespace controls = cppui::controls;

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Centralized Theme & Design Tokens Test      ");
    compat::println("==========================================================");

    // -------------------------------------------------------------------------
    // [Test 1] Default Dark, Light, and HighContrast theme token specifications
    // [Test 1] 預設 Dark 與 Light 主題代幣規格驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 1] Theme Default Tokens & Color Modes...");
    {
        [[maybe_unused]] const theme::Theme dark = theme::Theme::Dark();
        assert(dark.GetMode() == theme::ThemeMode::Dark);
        assert(dark.Colors().windowBackground.r == 24);
        assert(dark.Colors().windowBackground.g == 26);
        assert(dark.Colors().windowBackground.b == 32);
        assert(dark.Colors().accentPrimary.r == 0);
        assert(dark.Colors().accentPrimary.g == 122);
        assert(dark.Colors().accentPrimary.b == 255);
        assert(dark.Metrics().cornerRadiusSmall == 3.0f);
        assert(dark.Typography().fontSizeBody == 14.0f);

        [[maybe_unused]] const theme::Theme light = theme::Theme::Light();
        assert(light.GetMode() == theme::ThemeMode::Light);
        assert(light.Colors().windowBackground.r == 234);
        assert(light.Colors().windowBackground.g == 236);
        assert(light.Colors().windowBackground.b == 240);
        assert(light.Colors().textPrimary.r == 25);
        assert(light.Colors().textPrimary.g == 30);
        assert(light.Colors().textPrimary.b == 40);

        [[maybe_unused]] const theme::Theme hc = theme::Theme::HighContrast();
        assert(hc.GetMode() == theme::ThemeMode::HighContrast);
        assert(hc.Colors().windowBackground.r == 0 && hc.Colors().windowBackground.g == 0);
        assert(hc.Colors().accentPrimary.r == 0 && hc.Colors().accentPrimary.g == 255 && hc.Colors().accentPrimary.b == 255);

        compat::println("[PASS] Default Dark/Light/HighContrast token specifications verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] Fluent theme customization and Fail-Fast validation
    // [Test 2] 鏈式客製設定與 Fail-Fast 防護
    // -------------------------------------------------------------------------
    compat::println("[Test 2] Fluent Theme Customization & Fail-Fast Validation...");
    {
        const theme::Theme custom = theme::Theme::Dark()
            .WithAccent(core::Color(255, 60, 80, 255), core::Color(230, 40, 60, 255), core::Color(200, 20, 40, 255))
            .WithFontFamily("Inter")
            .WithCornerRadius(8.0f);

        assert(custom.Colors().accentPrimary == core::Color(255, 60, 80, 255));
        assert(custom.Typography().fontFamily == "Inter");
        assert(custom.Metrics().cornerRadiusMedium == 8.0f);
        assert(custom.Metrics().cornerRadiusSmall == 4.0f);
        assert(custom.Metrics().cornerRadiusLarge == 12.0f);

        // Fail-Fast: empty font family name must throw std::invalid_argument
        // Fail-Fast: 空字型名稱必須擲出 std::invalid_argument
        [[maybe_unused]] bool caughtEmptyFamily = false;
        try {
            auto invalidTheme = theme::Theme::Dark();
            [[maybe_unused]] const auto& invalidRef = invalidTheme.WithFontFamily("");
        } catch (const std::invalid_argument&) {
            caughtEmptyFamily = true;
        }
        assert(caughtEmptyFamily);
        compat::println("[PASS] Fluent customization and empty family fail-fast verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] ThemeManager singleton, mode switching, and event subscription
    // [Test 3] ThemeManager 單例、狀態切換與事件監聽
    // -------------------------------------------------------------------------
    compat::println("[Test 3] ThemeManager Singleton, Mode Switching & Event Dispatch...");
    {
        theme::ThemeManager& tm = theme::ThemeManager::Get();
        tm.SetThemeMode(theme::ThemeMode::Dark);
        assert(tm.GetCurrentTheme().GetMode() == theme::ThemeMode::Dark);

        // Fail-Fast: null handler must throw std::invalid_argument
        // Fail-Fast: 空監聽器必須擲出 std::invalid_argument
        [[maybe_unused]] bool caughtNullHandler = false;
        try {
            tm.AddThemeChangedHandler(nullptr);
        } catch (const std::invalid_argument&) {
            caughtNullHandler = true;
        }
        assert(caughtNullHandler);

        [[maybe_unused]] bool eventFired = false;
        [[maybe_unused]] theme::ThemeMode notifiedMode = theme::ThemeMode::Dark;
        const std::size_t subId = tm.AddThemeChangedHandler([&](const theme::Theme& t) -> void {
            eventFired = true;
            notifiedMode = t.GetMode();
        });

        tm.SetThemeMode(theme::ThemeMode::Light);
        assert(eventFired);
        assert(notifiedMode == theme::ThemeMode::Light);
        assert(tm.GetCurrentTheme().GetMode() == theme::ThemeMode::Light);

        // Unsubscribe handler
        // 取消註冊
        eventFired = false;
        tm.RemoveThemeChangedHandler(subId);
        tm.SetThemeMode(theme::ThemeMode::Dark);
        assert(!eventFired); // Should no longer receive notifications / 不應再收到通知
        compat::println("[PASS] ThemeManager event dispatch & handler lifecycle verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] Dynamic control theme inheritance and switching
    // [Test 4] 控制項自動主題繼承與動態切換
    // -------------------------------------------------------------------------
    compat::println("[Test 4] Controls Dynamic Theme Inheritance & Application...");
    {
        theme::ThemeManager& tm = theme::ThemeManager::Get();
        tm.SetThemeMode(theme::ThemeMode::Dark);

        controls::Button btn("Theme Button");
        assert(btn.GetCornerRadius() == tm.GetCurrentTheme().Metrics().cornerRadiusSmall);
        assert(btn.GetFontFamily() == tm.GetCurrentTheme().Typography().fontFamily);
        assert(btn.GetFontSize() == tm.GetCurrentTheme().Typography().fontSizeBody);

        controls::TextBox tb;
        assert(tb.GetPlaceholderColor() == tm.GetCurrentTheme().Colors().textPlaceholder);
        assert(tb.GetFontFamily() == tm.GetCurrentTheme().Typography().fontFamily);

        controls::CheckBox cb("Theme CheckBox");
        assert(cb.GetCornerRadius() == tm.GetCurrentTheme().Metrics().cornerRadiusSmall);

        controls::TextBlock textBlock("Theme TextBlock");
        assert(textBlock.GetFont().GetFamily() == tm.GetCurrentTheme().Typography().fontFamily);

        // Dynamically switch to Light theme
        // 動態切換至 Light 主題
        tm.SetThemeMode(theme::ThemeMode::Light);
        btn.ApplyTheme(tm.GetCurrentTheme());
        tb.ApplyTheme(tm.GetCurrentTheme());
        cb.ApplyTheme(tm.GetCurrentTheme());
        textBlock.ApplyTheme(tm.GetCurrentTheme());

        assert(tb.GetPlaceholderColor() == tm.GetCurrentTheme().Colors().textPlaceholder);

        // Restore default Dark mode
        // 復原為預設暗色
        tm.SetThemeMode(theme::ThemeMode::Dark);
        compat::println("[PASS] Controls theme application verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 5] ThemeManager Pimpl and deep constness verification
    // [Test 5] ThemeManager Pimpl 與深常數性 (Deep Constness) 驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 5] ThemeManager Deep Constness via Pimpl...");
    {
        theme::ThemeManager& tm = theme::ThemeManager::Get();
        tm.SetThemeMode(theme::ThemeMode::Dark);

        const theme::ThemeManager& constTm = tm;
        [[maybe_unused]] const theme::Theme& currentTheme = constTm.GetCurrentTheme();
        assert(currentTheme.GetMode() == theme::ThemeMode::Dark);
        compat::println("[PASS] ThemeManager deep constness verified.");
    }

    compat::println("All theme and design token tests passed successfully!");
    return 0;
}
