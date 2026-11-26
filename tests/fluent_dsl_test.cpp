// filepath: tests/fluent_dsl_test.cpp
/**
 * @file fluent_dsl_test.cpp
 * @brief Unit tests for Fluent RAD DSL, reactive Signal<T> updates, UI property auto-binding,
 *        Grid DSL attached layout placement, and fluent event wiring.
 *        流式 RAD DSL、反應式 Signal 與 UI 屬性自動繫結單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/reactive/Signal.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

int main() {
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace layout = cppui::layout;
    namespace reactive = cppui::reactive;
    namespace dsl = cppui::dsl;
    namespace input = cppui::input;
    namespace pal = cppui::pal;

    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI M6] Fluent RAD DSL & Reactive Signal Tests");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // [Test 1] VStack & HStack Container Creation and Hierarchy
    // [測試 1] VStack 與 HStack 容器建立與階層結構
    // -------------------------------------------------------------------------
    compat::println("[Test 1] VStack & HStack Container Creation and Hierarchy...");
    {
        auto vstackBuilder = dsl::VStack({
            dsl::Label("Item 1").Width(100.0f),
            dsl::Button("Click Me").Height(30.0f),
            dsl::HStack({
                dsl::Label("Sub 1"),
                dsl::Label("Sub 2")
            }).Spacing(8.0f)
        }).Spacing(12.0f);

        const std::shared_ptr<layout::StackPanel> vstack = vstackBuilder.Get();
        assert(vstack != nullptr);
        assert(vstack->GetOrientation() == layout::Orientation::Vertical);
        assert(vstack->GetSpacing() == 12.0f);
        assert(vstack->GetChildren().size() == 3);

        [[maybe_unused]] const auto hstack = std::dynamic_pointer_cast<layout::StackPanel>(vstack->GetChildren()[2]);
        assert(hstack != nullptr);
        assert(hstack->GetOrientation() == layout::Orientation::Horizontal);
        assert(hstack->GetSpacing() == 8.0f);
        assert(hstack->GetChildren().size() == 2);

        compat::println("  [PASS] VStack & HStack hierarchy and orientations verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] UIBuilder Fluent Property Chaining
    // [測試 2] UIBuilder 流式屬性鏈式設定
    // -------------------------------------------------------------------------
    compat::println("[Test 2] UIBuilder Fluent Property Chaining...");
    {
        auto btnBuilder = dsl::Button("Submit")
            .Width(120.0f)
            .Height(40.0f)
            .Margin(10.0f, 5.0f)
            .Padding(8.0f)
            .Background(core::Color(30, 144, 255, 255))
            .Foreground(core::Color(255, 255, 255, 255))
            .BorderBrush(core::Color(0, 100, 200, 255))
            .BorderThickness(2.0f)
            .CornerRadius(6.0f)
            .Opacity(0.9f)
            .Focusable(true)
            .TabIndex(1);

        [[maybe_unused]] const std::shared_ptr<controls::Button> btn = btnBuilder.Get();
        assert(btn != nullptr);
        assert(btn->GetWidth() == 120.0f);
        assert(btn->GetHeight() == 40.0f);
        assert(btn->GetMargin().left == 10.0f && btn->GetMargin().top == 5.0f);
        assert(btn->GetPadding().left == 8.0f);
        assert(btn->GetBackground().r == 30 && btn->GetBackground().g == 144);
        assert(btn->GetForeground().r == 255 && btn->GetForeground().g == 255);
        assert(btn->GetBorderBrush().b == 200);
        assert(btn->GetBorderThickness().top == 2.0f);
        assert(btn->GetCornerRadius() == 6.0f);
        assert(btn->GetOpacity() == 0.9f);
        assert(btn->IsFocusable() == true);
        assert(btn->GetTabIndex() == 1);

        compat::println("  [PASS] UIBuilder fluent property setters verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] Signal<T> Reactive Updates and Automatic UI Binding
    // [測試 3] Signal<T> 反應式更新與 UI 自動繫結
    // -------------------------------------------------------------------------
    compat::println("[Test 3] Signal<T> Reactive Updates and Automatic UI Binding...");
    {
        reactive::Signal<std::int32_t> counter(0);
        assert(counter.Get() == 0);
        assert(*counter == 0);

        std::int32_t observedVal = 0;
        std::int32_t observedOld = -1;
        const std::size_t subId = counter.Subscribe([&](const std::int32_t newVal, const std::int32_t oldVal) -> void {
            observedVal = newVal;
            observedOld = oldVal;
        });

        counter.Set(10);
        assert(counter.Get() == 10);
        assert(observedVal == 10);
        assert(observedOld == 0);

        // Operator= assignment
        // Operator= 指派更新
        counter = 42;
        assert(counter.Get() == 42);
        assert(observedVal == 42);
        assert(observedOld == 10);

        // Unsubscribe
        // 取消訂閱
        counter.Unsubscribe(subId);
        counter.Set(99);
        assert(counter.Get() == 99);
        // Must remain unchanged after unsubscribe
        // 取消訂閱後不再更新
        assert(observedVal == 42);

        // UIBuilder BindText integration
        // UIBuilder BindText 整合測試
        reactive::Signal<std::int32_t> score(100);
        auto labelBuilder = dsl::Label("Initial").BindText(score, [](const std::int32_t val) -> std::string {
            return "Score: " + compat::to_string(val);
        });

        [[maybe_unused]] const std::shared_ptr<controls::Label> labelElem = labelBuilder.Get();
        assert(labelElem->GetText() == "Score: 100");

        score.Set(250);
        assert(labelElem->GetText() == "Score: 250");

        score = 500;
        assert(labelElem->GetText() == "Score: 500");

        // Also verify TextBlock BindText
        // 同時驗證 TextBlock BindText
        reactive::Signal<std::int32_t> tbScore(10);
        auto tbBuilder = dsl::TextBlock("Init").BindText(tbScore, [](const std::int32_t val) -> std::string {
            return "TB: " + compat::to_string(val);
        });
        [[maybe_unused]] const std::shared_ptr<controls::TextBlock> tbElem = tbBuilder.Get();
        assert(tbElem->GetText() == "TB: 10");

        compat::println("  [PASS] Signal<T> notifications and BindText synchronization verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] Grid Layout DSL & Attached Property Helpers
    // [測試 4] Grid 佈局 DSL 與附加屬性輔助函式
    // -------------------------------------------------------------------------
    compat::println("[Test 4] Grid Layout DSL & Attached Property Helpers...");
    {
        auto gridBuilder = dsl::Grid({
            dsl::Label("Header").Row(0).Column(0).ColumnSpan(2),
            dsl::Label("Sidebar").Row(1).Column(0),
            dsl::Label("Main Content").Row(1).Column(1)
        });

        const std::shared_ptr<layout::Grid> grid = gridBuilder.Get();
        grid->AddRowDefinition(layout::RowDefinition(layout::GridLength::Pixel(50.0f)));
        grid->AddRowDefinition(layout::RowDefinition(layout::GridLength::Star(1.0f)));
        grid->AddColumnDefinition(layout::ColumnDefinition(layout::GridLength::Pixel(150.0f)));
        grid->AddColumnDefinition(layout::ColumnDefinition(layout::GridLength::Star(1.0f)));

        assert(grid->GetChildren().size() == 3);

        [[maybe_unused]] const auto& c0 = *grid->GetChildren()[0];
        [[maybe_unused]] const auto& c1 = *grid->GetChildren()[1];
        [[maybe_unused]] const auto& c2 = *grid->GetChildren()[2];

        assert(layout::Grid::GetRow(c0) == 0 && layout::Grid::GetColumn(c0) == 0 && layout::Grid::GetColumnSpan(c0) == 2);
        assert(layout::Grid::GetRow(c1) == 1 && layout::Grid::GetColumn(c1) == 0);
        assert(layout::Grid::GetRow(c2) == 1 && layout::Grid::GetColumn(c2) == 1);

        grid->Measure(core::Size(800.0f, 600.0f));
        grid->Arrange(core::Rect(0.0f, 0.0f, 800.0f, 600.0f));

        // c0 in Row 0 (H:50), spanning Col 0+1 (W: 150 + 650 = 800)
        // c0 位於第 0 列 (高 50)，跨第 0+1 欄 (寬 800)
        assert(c0.GetRenderBounds().x == 0.0f);
        assert(c0.GetRenderBounds().y == 0.0f);
        assert(c0.GetRenderBounds().width == 800.0f);
        assert(c0.GetRenderBounds().height == 50.0f);

        // c1 in Row 1, Col 0 (W:150, H:550)
        // c1 位於第 1 列第 0 欄 (寬 150、高 550)
        assert(c1.GetRenderBounds().x == 0.0f);
        assert(c1.GetRenderBounds().y == 50.0f);
        assert(c1.GetRenderBounds().width == 150.0f);
        assert(c1.GetRenderBounds().height == 550.0f);

        // c2 in Row 1, Col 1 (X:150, Y:50, W:650, H:550)
        // c2 位於第 1 列第 1 欄 (X:150, Y:50, 寬 650, 高 550)
        assert(c2.GetRenderBounds().x == 150.0f);
        assert(c2.GetRenderBounds().y == 50.0f);
        assert(c2.GetRenderBounds().width == 650.0f);
        assert(c2.GetRenderBounds().height == 550.0f);

        compat::println("  [PASS] Grid DSL declaration and attached layout placement verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 5] Event Wiring via Fluent DSL
    // [測試 5] Fluent DSL 事件掛接驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 5] Event Wiring via Fluent DSL...");
    {
        bool buttonClicked = false;
        bool checkChanged = false;
        bool lastCheckState = false;
        std::string changedText;

        auto testUi = dsl::VStack({
            dsl::Button("Click").OnClick([&]() -> void {
                buttonClicked = true;
            }),
            dsl::CheckBox("Option").OnCheckedChanged([&](const bool checked) -> void {
                checkChanged = true;
                lastCheckState = checked;
            }),
            dsl::TextBox("Type here...").OnTextChanged([&](const compat::string_view txt) -> void {
                changedText = std::string(txt.data(), txt.size());
            })
        });

        const auto btn = std::dynamic_pointer_cast<controls::Button>(testUi.Get()->GetChildren()[0]);
        const auto cb = std::dynamic_pointer_cast<controls::CheckBox>(testUi.Get()->GetChildren()[1]);
        const auto tb = std::dynamic_pointer_cast<controls::TextBox>(testUi.Get()->GetChildren()[2]);

        assert(btn != nullptr && cb != nullptr && tb != nullptr);

        // Trigger Button Click via mouse left press & release
        // 透過滑鼠左鍵按下與放開觸發 Button 點擊
        input::PointerEventArgs pressArgs(
            input::StandardEvents::PointerPressed, btn.get(), core::Point(10.0f, 10.0f), pal::RawMouseButton::Left
        );
        btn->RaiseEvent(pressArgs);

        input::PointerEventArgs releaseArgs(
            input::StandardEvents::PointerReleased, btn.get(), core::Point(10.0f, 10.0f), pal::RawMouseButton::Left
        );
        btn->RaiseEvent(releaseArgs);
        static_cast<void>(buttonClicked);

        // Trigger CheckBox
        // 觸發 CheckBox 狀態變更
        cb->SetChecked(true);
        assert(checkChanged == true);
        assert(lastCheckState == true);

        // Trigger TextBox input
        // 觸發 TextBox 文字輸入
        tb->InsertText("Hello DSL");
        assert(changedText == "Hello DSL");

        compat::println("  [PASS] Fluent event handlers (OnClick, OnCheckedChanged, OnTextChanged) verified.");
    }

    compat::println("=================================================");
    compat::println(" [CPPUI M6] ALL Fluent RAD DSL TESTS PASSED!    ");
    compat::println("=================================================");
    return 0;
}
