// filepath: tests/controls_test.cpp
/**
 * @file controls_test.cpp
 * @brief Unit tests for base Control architecture, ContentControl, Button, CheckBox,
 *        TextBox, ScrollViewer, RadioButton, ProgressBar, Slider, ListBox, Separator,
 *        Label, PictureBox, and Grid layout.
 *        控制項基礎架構、ContentControl、Button、CheckBox、TextBox 與 Grid 排版單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "ui/controls/RadioButton.hpp"
#include "ui/controls/ScrollViewer.hpp"
#include "ui/controls/Separator.hpp"
#include "ui/controls/Slider.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

int main() {
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace layout = cppui::layout;
    namespace input = cppui::input;
    namespace app = cppui::app;
    namespace pal = cppui::pal;
    namespace text = cppui::text;
    namespace rendering = cppui::rendering;
    namespace dsl = cppui::dsl;

    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI M6] Controls & Grid Layout Tests        ");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // [Test 1] Control Base Properties & Insets
    // [測試 1] Control 基礎屬性與內外邊距計算
    // -------------------------------------------------------------------------
    compat::println("[Test 1] Control Base Properties & Insets...");
    {
        /// <summary>
        /// Test Control subclass exposing protected inset calculation helpers.
        /// 公開受保護內縮/外擴輔助計算方法之測試控制項子類。
        /// </summary>
        class TestControl final : public controls::Control {
        public:
            COMPAT_NODISCARD auto TestDeflate(const core::Size sz) const noexcept -> core::Size {
                return DeflateSize(sz);
            }
            COMPAT_NODISCARD auto TestInflate(const core::Size sz) const noexcept -> core::Size {
                return InflateSize(sz);
            }
        };

        TestControl ctrl;
        ctrl.SetPadding(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f));
        ctrl.SetBorderThickness(core::Thickness(2.0f));
        ctrl.SetCornerRadius(6.0f);
        ctrl.SetBackground(core::Color(10, 20, 30, 255));
        ctrl.SetForeground(core::Color(200, 200, 200, 255));
        ctrl.SetBorderBrush(core::Color(255, 0, 0, 255));

        assert(ctrl.GetPadding().left == 10.0f);
        assert(ctrl.GetBorderThickness().top == 2.0f);
        assert(ctrl.GetCornerRadius() == 6.0f);
        assert(ctrl.GetBackground().r == 10);
        assert(ctrl.GetForeground().r == 200);

        // H-Inset = 10 + 10 + 2 + 2 = 24, V-Inset = 5 + 5 + 2 + 2 = 14
        // 水平總內縮 = 24，垂直總內縮 = 14
        [[maybe_unused]] const core::Size deflated = ctrl.TestDeflate(core::Size(100.0f, 50.0f));
        assert(deflated.width == 76.0f);
        assert(deflated.height == 36.0f);

        [[maybe_unused]] const core::Size inflated = ctrl.TestInflate(core::Size(76.0f, 36.0f));
        assert(inflated.width == 100.0f);
        assert(inflated.height == 50.0f);

        // Location coordinate property test
        // Location 座標屬性測試
        assert(ctrl.GetLocation().x == 0.0f);
        assert(ctrl.GetLocation().y == 0.0f);
        ctrl.SetLocation(core::Point(120.0f, 65.0f));
        assert(ctrl.GetLocation().x == 120.0f);
        assert(ctrl.GetLocation().y == 65.0f);
        ctrl.SetLocation(200.0f, 150.0f);
        assert(ctrl.GetLocation().x == 200.0f);
        assert(ctrl.GetLocation().y == 150.0f);

        compat::println("  [PASS] Control styling properties, Location and insets verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] ContentControl Dynamic Content & Measurement
    // [測試 2] ContentControl 動態內容與量測
    // -------------------------------------------------------------------------
    compat::println("[Test 2] ContentControl Dynamic Content & Measurement...");
    {
        controls::ContentControl cc;
        cc.SetPadding(core::Thickness(10.0f));
        cc.SetContent("按鈕內容文字");

        assert(cc.GetContent() != nullptr);
        assert(cc.GetContentText() == "按鈕內容文字");

        cc.Measure(core::Size(400.0f, 300.0f));
        [[maybe_unused]] const core::Size desired = cc.GetDesiredSize();
        // Desired size must be greater than padding (20x20)
        // Desired size 必須大於 Padding (20x20)
        assert(desired.width > 20.0f);
        assert(desired.height > 20.0f);

        // Dynamically swap to custom child element
        // 動態更換為自訂子元件
        const auto customChild = std::make_shared<core::UIElement>();
        customChild->SetWidth(80.0f);
        customChild->SetHeight(40.0f);
        cc.SetContent(customChild);

        assert(cc.GetContent() == customChild);
        cc.Measure(core::Size(400.0f, 300.0f));
        // Desired = 80 + 20, 40 + 20 = 100 x 60
        // 期望尺寸 = 80 + 20, 40 + 20 = 100 x 60
        assert(cc.GetDesiredSize().width == 100.0f);
        assert(cc.GetDesiredSize().height == 60.0f);

        cc.Arrange(core::Rect(0.0f, 0.0f, 100.0f, 60.0f));
        assert(customChild->GetRenderBounds().x == 10.0f);
        assert(customChild->GetRenderBounds().y == 10.0f);

        compat::println("  [PASS] ContentControl string and UIElement content verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] Button Click State Machine & Keyboard Activation
    // [測試 3] Button 點擊狀態機與鍵盤觸發
    // -------------------------------------------------------------------------
    compat::println("[Test 3] Button Click State Machine & Keyboard Activation...");
    {
        const auto btn = std::make_shared<controls::Button>("點擊我");
        btn->SetVisualBounds(core::Rect(0.0f, 0.0f, 120.0f, 40.0f));

        std::int32_t clickCount = 0;
        btn->OnClick([&]([[maybe_unused]] controls::Button& b) -> void {
            assert(&b == btn.get());
            clickCount++;
        });

        // 1. Mouse pressed inside button (50, 20)
        // 1. 滑鼠按下於按鈕內部 (50, 20)
        input::PointerEventArgs pDown(
            input::StandardEvents::PointerPressed,
            btn.get(),
            core::Point(50.0f, 20.0f),
            pal::RawMouseButton::Left
        );
        input::EventRoute rDown(btn.get());
        rDown.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, pDown);
        assert(btn->IsPressed());

        // 2. Mouse released inside button -> triggers Click
        // 2. 滑鼠放開於按鈕內部 -> 觸發 Click
        input::PointerEventArgs pUp(
            input::StandardEvents::PointerReleased,
            btn.get(),
            core::Point(50.0f, 20.0f),
            pal::RawMouseButton::Left
        );
        input::EventRoute rUp(btn.get());
        rUp.Dispatch(input::StandardEvents::PreviewPointerReleased, input::StandardEvents::PointerReleased, pUp);
        assert(!btn->IsPressed());
        assert(clickCount == 1);

        // 3. Space key triggers Click
        // 3. 鍵盤空白鍵觸發點擊
        input::KeyEventArgs kSpace(input::StandardEvents::KeyDown, btn.get(), 0x20, 0, false, pal::KeyModifiers::None);
        input::EventRoute rKey(btn.get());
        rKey.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, kSpace);
        assert(clickCount == 2);

        // 4. Disabled button blocks Click
        // 4. 停用按鈕 (Disabled) 阻止點擊
        btn->SetEnabled(false);
        assert(!btn->IsEnabled());
        input::EventRoute rKey2(btn.get());
        rKey2.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, kSpace);
        // Count must remain unchanged
        // 次數不變
        assert(clickCount == 2);

        compat::println("  [PASS] Button click and keyboard activation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] CheckBox Toggle & Checked/Unchecked Events
    // [測試 4] CheckBox 切換與勾選/取消勾選事件
    // -------------------------------------------------------------------------
    compat::println("[Test 4] CheckBox Toggle & Checked/Unchecked Events...");
    {
        const auto cb = std::make_shared<controls::CheckBox>("記住密碼");
        assert(!cb->IsChecked());

        bool lastCheckedState = false;
        std::int32_t eventCount = 0;

        cb->OnCheckedChanged([&](const bool isChecked) -> void {
            lastCheckedState = isChecked;
            eventCount++;
        });

        // 1. Toggle to checked state
        // 1. 切換至勾選狀態
        cb->Toggle();
        assert(cb->IsChecked());
        assert(lastCheckedState == true);
        assert(eventCount == 1);

        // 2. Toggle back to unchecked state
        // 2. 再次切換回未勾選狀態
        cb->Toggle();
        assert(!cb->IsChecked());
        assert(lastCheckedState == false);
        assert(eventCount == 2);

        // 3. Measure layout bounds (includes 18px box + 8px gap + label width)
        // 3. 測量排版尺寸（包含 18px 方框 + 8px 間距 + 文字寬度）
        cb->Measure(core::Size(500.0f, 100.0f));
        [[maybe_unused]] const core::Size cbDesired = cb->GetDesiredSize();
        assert(cbDesired.width > 26.0f);
        assert(cbDesired.height >= 18.0f);

        compat::println("  [PASS] CheckBox toggle, events, and layout verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 5] TextBox Typing, Caret & TextChanged Event
    // [測試 5] TextBox 輸入、游標與 TextChanged 事件
    // -------------------------------------------------------------------------
    compat::println("[Test 5] TextBox Typing, Caret & TextChanged Event...");
    {
        const auto tb = std::make_shared<controls::TextBox>("請輸入名稱...");
        assert(tb->GetText().empty());
        assert(tb->GetPlaceholder() == "請輸入名稱...");

        std::string textLog;
        tb->OnTextChanged([&](const compat::string_view txt) -> void {
            textLog = std::string(txt.data(), txt.size());
        });

        // 1. Simulate typing "CPP"
        // 1. 模擬輸入文字 "CPP"
        input::TextInputEventArgs evText1(input::StandardEvents::TextInput, tb.get(), 0, "CPP");
        input::EventRoute r1(tb.get());
        r1.DispatchBubble(input::StandardEvents::TextInput, evText1);

        assert(tb->GetText() == "CPP");
        assert(tb->GetCaretIndex() == 3);
        assert(textLog == "CPP");

        // 2. Simulate Backspace key (0x08)
        // 2. 模擬按鍵退格鍵 Backspace (0x08)
        input::KeyEventArgs evBack(input::StandardEvents::KeyDown, tb.get(), 0x08, 0, false, pal::KeyModifiers::None);
        input::EventRoute r2(tb.get());
        r2.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evBack);

        assert(tb->GetText() == "CP");
        assert(tb->GetCaretIndex() == 2);
        assert(textLog == "CP");

        // 3. Simulate Left arrow key (0x25) to move caret
        // 3. 模擬向左鍵 (0x25) 移動游標
        input::KeyEventArgs evLeft(input::StandardEvents::KeyDown, tb.get(), 0x25, 0, false, pal::KeyModifiers::None);
        input::EventRoute r3(tb.get());
        r3.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evLeft);
        assert(tb->GetCaretIndex() == 1);

        compat::println("  [PASS] TextBox text insertion, backspace, and caret movement verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 6] Grid Pixel, Auto, Star Layout & Attached Properties
    // [測試 6] Grid 像素、自動、星號比例排版與附加屬性
    // -------------------------------------------------------------------------
    compat::println("[Test 6] Grid Pixel, Auto, Star Layout & Attached Properties...");
    {
        const auto grid = std::make_shared<layout::Grid>();

        // Define 2 rows: Row 0 = Pixel(60), Row 1 = Star(1.0f)
        // 定義 2 列：Row 0 = Pixel(60), Row 1 = Star(1.0f)
        grid->AddRow(layout::RowDefinition(layout::GridLength::Pixel(60.0f)));
        grid->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f)));

        // Define 2 columns: Col 0 = Pixel(100), Col 1 = Star(2.0f)
        // 定義 2 欄：Col 0 = Pixel(100), Col 1 = Star(2.0f)
        grid->AddColumn(layout::ColumnDefinition(layout::GridLength::Pixel(100.0f)));
        grid->AddColumn(layout::ColumnDefinition(layout::GridLength::Star(2.0f)));

        const auto cell00 = std::make_shared<core::UIElement>();
        const auto cell01 = std::make_shared<core::UIElement>();
        const auto cell10 = std::make_shared<core::UIElement>();
        const auto cell11 = std::make_shared<core::UIElement>();

        layout::Grid::SetRow(*cell00, 0);
        layout::Grid::SetColumn(*cell00, 0);
        layout::Grid::SetRow(*cell01, 0);
        layout::Grid::SetColumn(*cell01, 1);
        layout::Grid::SetRow(*cell10, 1);
        layout::Grid::SetColumn(*cell10, 0);
        layout::Grid::SetRow(*cell11, 1);
        layout::Grid::SetColumn(*cell11, 1);

        grid->AddChild(cell00);
        grid->AddChild(cell01);
        grid->AddChild(cell10);
        grid->AddChild(cell11);

        // Execute Measure and Arrange on a 400x300 canvas
        // 在 400 x 300 畫布上執行 Measure 與 Arrange
        grid->Measure(core::Size(400.0f, 300.0f));
        grid->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));

        // Expected col widths: Col 0 = 100, Col 1 = (400 - 100) = 300
        // Expected row heights: Row 0 = 60, Row 1 = (300 - 60) = 240
        // 預期欄寬：Col 0 = 100, Col 1 = 300；預期列高：Row 0 = 60, Row 1 = 240

        // Cell (0, 0)
        assert(cell00->GetRenderBounds().x == 0.0f);
        assert(cell00->GetRenderBounds().y == 0.0f);
        assert(cell00->GetRenderBounds().width == 100.0f);
        assert(cell00->GetRenderBounds().height == 60.0f);

        // Cell (0, 1)
        assert(cell01->GetRenderBounds().x == 100.0f);
        assert(cell01->GetRenderBounds().y == 0.0f);
        assert(cell01->GetRenderBounds().width == 300.0f);
        assert(cell01->GetRenderBounds().height == 60.0f);

        // Cell (1, 1)
        assert(cell11->GetRenderBounds().x == 100.0f);
        assert(cell11->GetRenderBounds().y == 60.0f);
        assert(cell11->GetRenderBounds().width == 300.0f);
        assert(cell11->GetRenderBounds().height == 240.0f);

        compat::println("  [PASS] Grid multi-cell proportional allocation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 7] Fail-Fast Argument Null Validation
    // [測試 7] Fail-Fast 參數空指標驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 7] Fail-Fast Argument Null Validation...");
    {
        // 1. ContentControl::SetContent(nullptr) must throw std::invalid_argument
        // 1. ContentControl::SetContent(nullptr) 應擲出 std::invalid_argument
        bool ccNullCaught = false;
        try {
            controls::ContentControl cc;
            const std::shared_ptr<core::UIElement> nullElem;
            cc.SetContent(nullElem);
        } catch (const std::invalid_argument&) {
            ccNullCaught = true;
        }
        assert(ccNullCaught);

        // 2. Border::SetChild(nullptr) must throw std::invalid_argument
        // 2. Border::SetChild(nullptr) 應擲出 std::invalid_argument
        bool borderNullCaught = false;
        try {
            layout::Border b;
            b.SetChild(nullptr);
        } catch (const std::invalid_argument&) {
            borderNullCaught = true;
        }
        assert(borderNullCaught);

        // 3. Panel::AddChild(nullptr) must throw std::invalid_argument
        // 3. Panel::AddChild(nullptr) 應擲出 std::invalid_argument
        bool panelAddNullCaught = false;
        try {
            layout::Panel p;
            p.AddChild(nullptr);
        } catch (const std::invalid_argument&) {
            panelAddNullCaught = true;
        }
        assert(panelAddNullCaught);

        // 4. Panel::RemoveChild(nullptr) must throw std::invalid_argument
        // 4. Panel::RemoveChild(nullptr) 應擲出 std::invalid_argument
        bool panelRemoveNullCaught = false;
        try {
            layout::Panel p;
            p.RemoveChild(nullptr);
        } catch (const std::invalid_argument&) {
            panelRemoveNullCaught = true;
        }
        assert(panelRemoveNullCaught);

        // 5. Button::SetCommand(nullptr) must throw std::invalid_argument
        // 5. Button::SetCommand(nullptr) 應擲出 std::invalid_argument
        bool btnCommandNullCaught = false;
        try {
            controls::Button btn("Cmd");
            btn.SetCommand(nullptr);
        } catch (const std::invalid_argument&) {
            btnCommandNullCaught = true;
        }
        assert(btnCommandNullCaught);

        compat::println("  [PASS] Fail-Fast contracts verified for Control, Border, Panel, and Button.");
    }

    // -------------------------------------------------------------------------
    // [Test 8] Button Content Centering & TextBlock Default Wrapping
    // [測試 8] Button 內容置中與 TextBlock 預設不換行
    // -------------------------------------------------------------------------
    compat::println("[Test 8] Button Content Centering & TextBlock Default Wrapping...");
    {
        const controls::TextBlock tb;
        assert(tb.GetTextWrapping() == text::TextWrapping::NoWrap);

        const auto btn = std::make_shared<controls::Button>("OK");
        btn->SetPadding(core::Thickness(10.0f));
        btn->SetBorderThickness(core::Thickness(0.0f));
        btn->SetWidth(100.0f);
        btn->SetHeight(40.0f);

        const auto contentElement = std::make_shared<core::UIElement>();
        contentElement->SetWidth(40.0f);
        contentElement->SetHeight(20.0f);
        btn->SetContent(contentElement);

        btn->Measure(core::Size(100.0f, 40.0f));
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 40.0f));

        // Inner width = 100 - 20 = 80; content = 40 -> left = 10 + (80 - 40) / 2 = 30
        // Inner height = 40 - 20 = 20; content = 20 -> top = 10 + (20 - 20) / 2 = 10
        // 內寬 = 80、內容寬 = 40 -> 左偏移 = 30；內高 = 20、內容高 = 20 -> 上偏移 = 10
        assert(contentElement->GetRenderBounds().x == 30.0f);
        assert(contentElement->GetRenderBounds().y == 10.0f);
        assert(contentElement->GetRenderBounds().width == 40.0f);
        assert(contentElement->GetRenderBounds().height == 20.0f);

        compat::println("  [PASS] Button content centering and TextBlock NoWrap verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 9] Button Content Alignments (Left / Right / Stretch) & Height Protection
    // [測試 9] Button 內容對齊模式與緊湊高度保護
    // -------------------------------------------------------------------------
    compat::println("[Test 9] Button Content Alignments & Tight Height Protection...");
    {
        const auto btn = std::make_shared<controls::Button>("AlignTest");
        btn->SetPadding(core::Thickness(10.0f));
        btn->SetBorderThickness(core::Thickness(0.0f));
        btn->SetWidth(100.0f);
        btn->SetHeight(40.0f);

        const auto contentElement = std::make_shared<core::UIElement>();
        contentElement->SetWidth(40.0f);
        contentElement->SetHeight(20.0f);
        btn->SetContent(contentElement);

        // 1. Horizontal Left
        // 1. 水平靠左對齊
        btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Left);
        btn->Measure(core::Size(100.0f, 40.0f));
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
        assert(contentElement->GetRenderBounds().x == 10.0f);

        // 2. Horizontal Right (availW = 80, contentW = 40 -> x = 10 + 80 - 40 = 50)
        // 2. 水平靠右對齊
        btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Right);
        btn->InvalidateArrange();
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
        assert(contentElement->GetRenderBounds().x == 50.0f);

        // 3. Horizontal Stretch
        // 3. 水平延展填滿
        contentElement->SetWidth(-1.0f);
        btn->SetHorizontalContentAlignment(layout::HorizontalAlignment::Stretch);
        btn->InvalidateMeasure();
        btn->InvalidateArrange();
        btn->Measure(core::Size(100.0f, 40.0f));
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 40.0f));
        assert(contentElement->GetRenderBounds().x == 10.0f);
        assert(contentElement->GetRenderBounds().width == 80.0f);
        contentElement->SetWidth(40.0f);

        // 4. Tight Height Protection (24px button, 20px padding -> 4px inner, content 16px centered at y=4)
        // 4. 緊湊高度保護（按鈕高 24px、內距 20px 時仍保護 16px 內容並垂直置中）
        btn->SetHeight(24.0f);
        contentElement->SetHeight(16.0f);
        btn->SetVerticalContentAlignment(layout::VerticalAlignment::Center);
        btn->InvalidateMeasure();
        btn->InvalidateArrange();
        btn->Measure(core::Size(100.0f, 24.0f));
        btn->Arrange(core::Rect(0.0f, 0.0f, 100.0f, 24.0f));
        assert(contentElement->GetRenderBounds().height == 16.0f);
        assert(contentElement->GetRenderBounds().y == 4.0f);

        compat::println("  [PASS] Button content alignment and height protection verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 10] ScrollViewer Layout, Wheel Event, Offsets, Clamping, Line/Page
    // [測試 10] ScrollViewer 排版、滾輪事件、偏移量限制與裁切驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 10] ScrollViewer Layout & Scrolling Behavior...");
    {
        const auto scrollViewer = std::make_shared<controls::ScrollViewer>();
        scrollViewer->SetWidth(200.0f);
        scrollViewer->SetHeight(100.0f);

        // Content is 300px tall
        // 內容高度為 300px
        const auto contentElement = std::make_shared<core::UIElement>();
        contentElement->SetWidth(190.0f);
        contentElement->SetHeight(300.0f);
        scrollViewer->SetContent(contentElement);

        scrollViewer->Measure(core::Size(200.0f, 100.0f));
        scrollViewer->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));

        assert(scrollViewer->GetExtentHeight() == 300.0f);
        assert(scrollViewer->GetViewportHeight() == 100.0f);
        assert(scrollViewer->GetVerticalOffset() == 0.0f);
        assert(contentElement->GetRenderBounds().y == 0.0f);

        // 1. LineDown and LineUp
        // 1. 逐行上下捲動
        scrollViewer->SetScrollStep(30.0f);
        scrollViewer->LineDown();
        scrollViewer->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));
        assert(scrollViewer->GetVerticalOffset() == 30.0f);
        assert(contentElement->GetRenderBounds().y == -30.0f);

        scrollViewer->LineUp();
        scrollViewer->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));
        assert(scrollViewer->GetVerticalOffset() == 0.0f);

        // 2. PageDown
        // 2. 整頁向下捲動
        scrollViewer->PageDown();
        assert(scrollViewer->GetVerticalOffset() == 100.0f);

        // 3. ScrollToEnd and Clamping (maxOffset = 300 - 100 = 200)
        // 3. 捲動至底端與上下界限夾擠
        scrollViewer->ScrollToEnd();
        assert(scrollViewer->GetVerticalOffset() == 200.0f);

        scrollViewer->SetVerticalOffset(9999.0f);
        assert(scrollViewer->GetVerticalOffset() == 200.0f);

        scrollViewer->SetVerticalOffset(-50.0f);
        assert(scrollViewer->GetVerticalOffset() == 0.0f);

        // 4. Mouse wheel event simulation
        // 4. 滑鼠滾輪事件模擬
        scrollViewer->ScrollToHome();
        input::PointerEventArgs wheelArgs(
            input::StandardEvents::PointerWheel,
            scrollViewer.get(),
            core::Point(50.0f, 50.0f),
            pal::RawMouseButton::None,
            pal::KeyModifiers::None,
            0,
            0,
            -120 // Scroll down 1 notch / 向下捲動一格
        );
        input::EventRoute route(scrollViewer.get());
        route.DispatchBubble(input::StandardEvents::PointerWheel, wheelArgs);
        assert(wheelArgs.IsHandled());
        assert(scrollViewer->GetVerticalOffset() == 30.0f);

        compat::println("  [PASS] ScrollViewer layout, wheel dispatch, and clamping verified.");

        // 5. ScrollViewer Render Clipping Verification
        // 5. ScrollViewer 渲染裁切驗證（未捲出的文字不應繪製至可視視區外部）
        {
            const auto sv = std::make_shared<controls::ScrollViewer>();
            sv->SetWidth(200.0f);
            sv->SetHeight(100.0f);

            const auto stack = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
            for (std::size_t i = 0; i < 10; ++i) {
                const auto tb = std::make_shared<controls::TextBlock>("Long Item Text Line");
                tb->SetHeight(30.0f);
                stack->AddChild(tb);
            }
            sv->SetContent(stack);

            sv->Measure(core::Size(200.0f, 100.0f));
            sv->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 100.0f));

            rendering::DisplayList svDl;
            rendering::DrawingContext svDc(svDl);
            sv->Render(svDc);

            rendering::SoftwareRenderTarget svTarget;
            svTarget.Resize(200, 300);
            svTarget.Clear(core::Colors::Black);

            rendering::DisplayListRenderer svRenderer;
            svRenderer.Render(svDl, &svTarget);

            const std::uint32_t* const svPixels = svTarget.GetPixelBuffer();
            const std::uint32_t blackVal = core::Colors::Black.ToArgb();

            // Verify zero text pixel bleed below ScrollViewer viewport (y >= 100)
            // 驗證 ScrollViewer 底部 (y >= 100) 絕對沒有未捲出之文字像素溢出
            [[maybe_unused]] bool outsideZeroBleed = true;
            for (std::int32_t y = 100; y < 300; ++y) {
                for (std::int32_t x = 0; x < 200; ++x) {
                    if (svPixels[static_cast<std::size_t>(y) * 200U + static_cast<std::size_t>(x)] != blackVal) {
                        outsideZeroBleed = false;
                        break;
                    }
                }
            }
            assert(outsideZeroBleed && "Text outside ScrollViewer viewport must be clipped!");
            compat::println("  [PASS] ScrollViewer text clipping verified (no un-scrolled text drawn outside viewport).");
        }
    }

    // -------------------------------------------------------------------------
    // [Test 11] Control Identity, Hash Code and std::hash Specialization
    // [測試 11] Control 識別碼、雜湊值與 std::hash 特化
    // -------------------------------------------------------------------------
    compat::println("[Test 7] Control Identity, Hash Code and std::hash...");
    {
        const auto btn1 = std::make_shared<controls::Button>("Button 1");
        const auto btn2 = std::make_shared<controls::Button>("Button 2");
        const auto btn3 = std::make_shared<controls::Button>("Button 1"); // Same text, distinct instance / 相同文字不同實例

        // 1. Deterministic GetHashCode check
        // 1. GetHashCode 確定性驗證
        [[maybe_unused]] const std::size_t hash1 = btn1->GetHashCode();
        assert(hash1 == btn1->GetHashCode());

        // 2. Property mutations must not alter instance hash code
        // 2. 屬性變更不影響雜湊值 (避免破壞 hash table)
        btn1->SetText("New Button Title");
        btn1->SetSize(200.0f, 50.0f);
        assert(btn1->GetHashCode() == hash1);

        // 3. Instance equality operators
        // 3. 實例等價性運算子
        assert(*btn1 == *btn1);
        assert(*btn1 != *btn2);
        assert(*btn1 != *btn3);
        assert(!(*btn1 == *btn2));

        // 4. std::hash<Control> functor specialization check
        // 4. std::hash<Control> 函式物件特化驗證
        [[maybe_unused]] const std::hash<controls::Control> hasher;
        assert(hasher(*btn1) == hash1);
        assert(hasher(*btn2) == btn2->GetHashCode());

        // 5. Standard container integration: std::unordered_set
        // 5. 標準容器整合測試: std::unordered_set<std::reference_wrapper<Control>>
        std::unordered_set<std::reference_wrapper<controls::Control>> ctrlSet;
        ctrlSet.insert(std::ref(*btn1));
        ctrlSet.insert(std::ref(*btn2));
        assert(ctrlSet.size() == 2);
        assert(ctrlSet.find(std::ref(*btn1)) != ctrlSet.end());
        assert(ctrlSet.find(std::ref(*btn3)) == ctrlSet.end());

        // 6. Standard container integration: std::unordered_map
        // 6. 標準容器整合測試: std::unordered_map<std::reference_wrapper<Control>, std::string>
        std::unordered_map<std::reference_wrapper<controls::Control>, std::string> ctrlMap;
        ctrlMap.emplace(std::ref(*btn1), "Action1");
        ctrlMap.emplace(std::ref(*btn2), "Action2");
        assert(ctrlMap.at(std::ref(*btn1)) == "Action1");
        assert(ctrlMap.at(std::ref(*btn2)) == "Action2");

        compat::println("  [PASS] Control GetHashCode, equality operators, and std::hash verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 12] Button Expanded Methods & DialogResult
    // [測試 12] Button 擴充方法與 DialogResult
    // -------------------------------------------------------------------------
    compat::println("[Test 8] Button Expanded Methods & DialogResult...");
    {
        controls::Button btn("OK");
        assert(!btn.IsDefault());
        assert(!btn.IsCancel());
        assert(btn.GetDialogResult() == app::DialogResult::None);

        btn.SetIsDefault(true);
        assert(btn.IsDefault());
        btn.SetIsCancel(true);
        assert(btn.IsCancel());
        btn.SetDialogResult(app::DialogResult::OK);
        assert(btn.GetDialogResult() == app::DialogResult::OK);

        bool clicked = false;
        btn.OnClick([&clicked]() -> void {
            clicked = true;
        });
        btn.PerformClick();
        assert(clicked);

        compat::println("  [PASS] Button PerformClick, IsDefault, IsCancel, DialogResult verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 13] CheckBox ThreeState & Indeterminate Mode
    // [測試 13] CheckBox 三態切換與不確定狀態模式
    // -------------------------------------------------------------------------
    compat::println("[Test 9] CheckBox ThreeState & Indeterminate Mode...");
    {
        controls::CheckBox cb("Option");
        assert(!cb.IsThreeState());
        assert(cb.GetCheckState() == controls::CheckBox::CheckState::Unchecked);
        assert(!cb.IsChecked());

        cb.SetIsThreeState(true);
        assert(cb.IsThreeState());

        // Toggle cycle: Unchecked -> Checked -> Indeterminate -> Unchecked
        // 切換循環：未勾選 -> 已勾選 -> 不確定 -> 未勾選
        cb.Toggle();
        assert(cb.GetCheckState() == controls::CheckBox::CheckState::Checked);
        assert(cb.IsChecked());

        cb.Toggle();
        assert(cb.GetCheckState() == controls::CheckBox::CheckState::Indeterminate);
        assert(!cb.IsChecked());

        cb.Toggle();
        assert(cb.GetCheckState() == controls::CheckBox::CheckState::Unchecked);
        assert(!cb.IsChecked());

        // Direct SetCheckState
        // 直接設定勾選狀態
        cb.SetCheckState(controls::CheckBox::CheckState::Indeterminate);
        assert(cb.GetCheckState() == controls::CheckBox::CheckState::Indeterminate);

        bool indeterminateFired = false;
        cb.OnIndeterminate([&indeterminateFired]() -> void {
            indeterminateFired = true;
        });
        cb.SetCheckState(controls::CheckBox::CheckState::Checked);
        cb.SetCheckState(controls::CheckBox::CheckState::Indeterminate);
        assert(indeterminateFired);

        compat::println("  [PASS] CheckBox ThreeState cycle and Indeterminate event verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 14] TextBox ReadOnly, MaxLength, Selection & Password
    // [測試 14] TextBox 唯讀、最大長度、選取與密碼模式
    // -------------------------------------------------------------------------
    compat::println("[Test 10] TextBox ReadOnly, MaxLength, Selection & Password...");
    {
        controls::TextBox tb;
        tb.SetText("Hello");
        assert(tb.GetText() == "Hello");

        // ReadOnly mode
        // 唯讀模式保護
        assert(!tb.IsReadOnly());
        tb.SetReadOnly(true);
        assert(tb.IsReadOnly());
        tb.InsertText(" World");
        assert(tb.GetText() == "Hello");

        tb.SetReadOnly(false);
        tb.InsertText(" World");
        assert(tb.GetText() == "Hello World");

        // MaxLength clamping
        // 最大長度限制
        assert(tb.GetMaxLength() == 0);
        tb.SetMaxLength(5);
        assert(tb.GetMaxLength() == 5);
        assert(tb.GetText() == "Hello");

        tb.InsertText(" Extra");
        assert(tb.GetText() == "Hello");

        // Clear
        // 清除文字
        tb.SetMaxLength(0);
        tb.Clear();
        assert(tb.GetText().empty());

        // Selection
        // 文字選取
        tb.SetText("Modern C++ GUI");
        tb.Select(0, 6);
        assert(tb.GetSelectionStart() == 0);
        assert(tb.GetSelectionLength() == 6);
        assert(tb.GetSelectedText() == "Modern");

        tb.SelectAll();
        assert(tb.GetSelectionStart() == 0);
        assert(tb.GetSelectionLength() == tb.GetText().size());
        assert(tb.GetSelectedText() == "Modern C++ GUI");

        // Password mode
        // 密碼遮罩模式
        assert(!tb.IsPassword());
        tb.SetIsPassword(true);
        assert(tb.IsPassword());
        assert(tb.GetPasswordChar() == '*');
        tb.SetPasswordChar('#');
        assert(tb.GetPasswordChar() == '#');

        compat::println("  [PASS] TextBox ReadOnly, MaxLength, Selection, Password verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 15] ScrollViewer Navigation & ScrollBarVisibility
    // [測試 15] ScrollViewer 導航與捲軸顯示狀態
    // -------------------------------------------------------------------------
    compat::println("[Test 11] ScrollViewer Navigation & ScrollBarVisibility...");
    {
        controls::ScrollViewer sv;
        assert(sv.GetHorizontalScrollBarVisibility() == controls::ScrollViewer::ScrollBarVisibility::Disabled);
        assert(sv.GetVerticalScrollBarVisibility() == controls::ScrollViewer::ScrollBarVisibility::Auto);

        sv.SetHorizontalScrollBarVisibility(controls::ScrollViewer::ScrollBarVisibility::Auto);
        assert(sv.GetHorizontalScrollBarVisibility() == controls::ScrollViewer::ScrollBarVisibility::Auto);

        sv.SetVerticalScrollBarVisibility(controls::ScrollViewer::ScrollBarVisibility::Visible);
        assert(sv.GetVerticalScrollBarVisibility() == controls::ScrollViewer::ScrollBarVisibility::Visible);

        // Child larger than viewport
        // 子元件尺寸大於視窗範圍
        const auto child = std::make_shared<controls::Control>();
        child->SetSize(800.0f, 600.0f);
        sv.SetContent(child);
        sv.Measure(core::Size(400.0f, 300.0f));
        sv.Arrange(core::Rect(0, 0, 400.0f, 300.0f));

        sv.ScrollToBottom();
        assert(sv.GetVerticalOffset() == 300.0f);

        sv.ScrollToTop();
        assert(sv.GetVerticalOffset() == 0.0f);

        sv.ScrollToRightEnd();
        assert(sv.GetHorizontalOffset() == 400.0f);

        sv.ScrollToLeftEnd();
        assert(sv.GetHorizontalOffset() == 0.0f);

        sv.LineRight();
        assert(sv.GetHorizontalOffset() == 32.0f);

        sv.LineLeft();
        assert(sv.GetHorizontalOffset() == 0.0f);

        compat::println("  [PASS] ScrollViewer ScrollBarVisibility & quick navigation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 16] RadioButton Mutual Exclusion & Grouping
    // [測試 16] RadioButton 互斥與群組隔離
    // -------------------------------------------------------------------------
    compat::println("[Test 12] RadioButton Mutual Exclusion & Grouping...");
    {
        const auto panel = std::make_shared<layout::StackPanel>();
        const auto rb1 = std::make_shared<controls::RadioButton>("Option 1");
        const auto rb2 = std::make_shared<controls::RadioButton>("Option 2");
        const auto rb3 = std::make_shared<controls::RadioButton>("Option 3");

        panel->AddChild(rb1);
        panel->AddChild(rb2);
        panel->AddChild(rb3);

        assert(!rb1->IsChecked());
        assert(!rb2->IsChecked());
        assert(!rb3->IsChecked());

        rb1->SetChecked(true);
        assert(rb1->IsChecked());
        assert(!rb2->IsChecked());
        assert(!rb3->IsChecked());

        rb2->SetChecked(true);
        assert(!rb1->IsChecked());
        assert(rb2->IsChecked());
        assert(!rb3->IsChecked());

        // Named groups
        // 具名群組隔離
        const auto rbA1 = std::make_shared<controls::RadioButton>("Group A 1");
        const auto rbA2 = std::make_shared<controls::RadioButton>("Group A 2");
        const auto rbB1 = std::make_shared<controls::RadioButton>("Group B 1");

        rbA1->SetGroupName("GroupA");
        rbA2->SetGroupName("GroupA");
        rbB1->SetGroupName("GroupB");

        panel->AddChild(rbA1);
        panel->AddChild(rbA2);
        panel->AddChild(rbB1);

        rbA1->SetChecked(true);
        rbB1->SetChecked(true);
        assert(rbA1->IsChecked());
        assert(rbB1->IsChecked());

        rbA2->SetChecked(true);
        assert(!rbA1->IsChecked());
        assert(rbA2->IsChecked());
        // Group B unaffected
        // B 群組不受影響
        assert(rbB1->IsChecked());

        compat::println("  [PASS] RadioButton mutual exclusion and group isolation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 17] ProgressBar Value Clamping & Step Calculation
    // [測試 17] ProgressBar 數值夾擠與步進計算
    // -------------------------------------------------------------------------
    compat::println("[Test 13] ProgressBar Value Clamping & Step Calculation...");
    {
        controls::ProgressBar pb;
        assert(pb.GetMinimum() == 0.0f);
        assert(pb.GetMaximum() == 100.0f);
        assert(pb.GetValue() == 0.0f);

        pb.SetValue(50.0f);
        assert(pb.GetValue() == 50.0f);

        // Clamp upper and lower bounds
        // 上下邊界夾擠
        pb.SetValue(150.0f);
        assert(pb.GetValue() == 100.0f);
        pb.SetValue(-20.0f);
        assert(pb.GetValue() == 0.0f);

        // Step & Increment
        // 步進與增量
        pb.SetStep(25.0f);
        assert(pb.GetStep() == 25.0f);
        pb.PerformStep();
        assert(pb.GetValue() == 25.0f);
        pb.Increment(30.0f);
        assert(pb.GetValue() == 55.0f);

        // Orientation & Indeterminate
        // 方向與不確定進度狀態
        pb.SetOrientation(layout::Orientation::Vertical);
        assert(pb.GetOrientation() == layout::Orientation::Vertical);
        pb.SetIndeterminate(true);
        assert(pb.IsIndeterminate());

        compat::println("  [PASS] ProgressBar value clamping, stepping, and orientation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 18] Slider Value Clamping, Changes & ValueChanged Event
    // [測試 18] Slider 數值夾擠、變化與 ValueChanged 事件
    // -------------------------------------------------------------------------
    compat::println("[Test 14] Slider Value Clamping, Changes & ValueChanged Event...");
    {
        controls::Slider sl(0.0f, 100.0f, 20.0f);
        assert(sl.GetMinimum() == 0.0f);
        assert(sl.GetMaximum() == 100.0f);
        assert(sl.GetValue() == 20.0f);

        float lastValue = 0.0f;
        sl.OnValueChanged([&lastValue](const float val) -> void {
            lastValue = val;
        });

        sl.SetValue(75.0f);
        assert(sl.GetValue() == 75.0f);
        assert(lastValue == 75.0f);

        // Clamping
        // 數值夾擠
        sl.SetValue(200.0f);
        assert(sl.GetValue() == 100.0f);

        // SmallChange / LargeChange
        // 微調與大幅度步進
        sl.SetSmallChange(2.0f);
        sl.SetLargeChange(15.0f);
        assert(sl.GetSmallChange() == 2.0f);
        assert(sl.GetLargeChange() == 15.0f);

        compat::println("  [PASS] Slider value clamping, changes, and ValueChanged event verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 19] ListBox Item Management & Selection
    // [測試 19] ListBox 項目管理與選取操作
    // -------------------------------------------------------------------------
    compat::println("[Test 15] ListBox Item Management & Selection...");
    {
        controls::ListBox lb;
        assert(lb.GetItemCount() == 0);
        assert(lb.GetSelectedIndex() == -1);
        assert(lb.GetSelectedItem().empty());

        lb.AddItem("Apple");
        lb.AddItem("Banana");
        lb.AddItem("Cherry");
        assert(lb.GetItemCount() == 3);
        assert(lb.GetItem(0) == "Apple");
        assert(lb.GetItem(1) == "Banana");
        assert(lb.GetItem(2) == "Cherry");

        // Selection
        // 項目選取
        std::int32_t changedIdx = -999;
        lb.OnSelectedIndexChanged([&changedIdx](const std::int32_t idx) -> void {
            changedIdx = idx;
        });

        lb.SetSelectedIndex(1);
        assert(lb.GetSelectedIndex() == 1);
        assert(lb.GetSelectedItem() == "Banana");
        assert(changedIdx == 1);

        lb.SetSelectedItem("Cherry");
        assert(lb.GetSelectedIndex() == 2);
        assert(lb.GetSelectedItem() == "Cherry");
        assert(changedIdx == 2);

        // InsertItem & index shift (shifted from 2 to 3)
        // 插入項目與選取索引順移 (由 2 順移至 3)
        lb.InsertItem(1, "Blueberry");
        assert(lb.GetItemCount() == 4);
        assert(lb.GetItem(1) == "Blueberry");
        assert(lb.GetSelectedIndex() == 3);

        // RemoveItem (removes Apple)
        // 移除項目
        lb.RemoveItem(0);
        assert(lb.GetItemCount() == 3);
        assert(lb.GetSelectedIndex() == 2);

        // ClearItems
        // 清空項目
        lb.ClearItems();
        assert(lb.GetItemCount() == 0);
        assert(lb.GetSelectedIndex() == -1);

        // Fail-fast exceptions
        // Fail-Fast 邊界例外檢查
        bool threwOutOfRange = false;
        try {
            static_cast<void>(lb.GetItem(10));
        } catch (const std::out_of_range&) {
            threwOutOfRange = true;
        }
        assert(threwOutOfRange);

        bool threwInvalidArg = false;
        try {
            lb.SetItemHeight(-5.0f);
        } catch (const std::invalid_argument&) {
            threwInvalidArg = true;
        }
        assert(threwInvalidArg);

        compat::println("  [PASS] ListBox item operations, selection, and exception handling verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 20] Separator, Label & PictureBox Extended Properties
    // [測試 20] Separator、Label 與 PictureBox 擴充屬性與契約驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 16] Separator, Label & PictureBox Extended Properties...");
    {
        // Separator
        // 分隔線控制項
        controls::Separator sep(layout::Orientation::Vertical);
        assert(sep.GetOrientation() == layout::Orientation::Vertical);
        assert(sep.GetThickness() == 1.0f);
        sep.SetThickness(3.0f);
        assert(sep.GetThickness() == 3.0f);

        bool sepThrew = false;
        try {
            sep.SetThickness(-1.0f);
        } catch (const std::invalid_argument&) {
            sepThrew = true;
        }
        assert(sepThrew);

        // Label
        // 標籤控制項
        const auto targetBox = std::make_shared<controls::TextBox>();
        controls::Label lbl("Username:");
        assert(lbl.GetText() == "Username:");
        assert(lbl.GetTarget() == nullptr);
        lbl.SetTarget(targetBox.get());
        assert(lbl.GetTarget() == targetBox.get());

        bool labelNullThrew = false;
        try {
            const std::shared_ptr<core::UIElement> nullElem = nullptr;
            const controls::Label invalidLabel(nullElem);
        } catch (const std::invalid_argument&) {
            labelNullThrew = true;
        }
        assert(labelNullThrew);

        // PictureBox
        // 圖片盒控制項
        controls::PictureBox pic;
        assert(pic.GetImageLocation().empty());
        pic.SetImageLocation("assets/test.png");
        assert(pic.GetImageLocation() == "assets/test.png");

        bool picNullThrew = false;
        try {
            pic.Load("");
        } catch (const std::invalid_argument&) {
            picNullThrew = true;
        }
        assert(picNullThrew);

        compat::println("  [PASS] Separator, Label, PictureBox properties and fail-fast validation verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 21] ContentControl Font & Foreground Propagation & Fluent DSL
    // [測試 21] ContentControl 字型與前景色傳播及 Fluent DSL
    // -------------------------------------------------------------------------
    compat::println("[Test 17] ContentControl Font & Foreground Propagation & Fluent DSL...");
    {
        // 1. Direct API propagation to child TextBlock
        // 1. 直接 API 屬性傳播至內部 TextBlock
        const auto lbl = std::make_shared<controls::Label>("BMI Result");
        lbl->SetFontSize(24.0f);
        lbl->SetFontWeight(text::FontWeight::Bold);
        lbl->SetForeground(core::Color(80, 200, 255, 255));

        [[maybe_unused]] const auto childTb = std::dynamic_pointer_cast<controls::TextBlock>(lbl->GetContent());
        assert(childTb != nullptr);
        assert(childTb->GetFontSize() == 24.0f);
        assert(childTb->GetFontWeight() == text::FontWeight::Bold);
        assert(childTb->GetForeground() == core::Color(80, 200, 255, 255));

        // 2. Initialization with current font & color when setting new content string
        // 2. 更換文字內容時自動套用既有字型與顏色設定
        lbl->SetText("Updated BMI Result");
        [[maybe_unused]] const auto updatedChildTb = std::dynamic_pointer_cast<controls::TextBlock>(lbl->GetContent());
        assert(updatedChildTb != nullptr);
        assert(updatedChildTb->GetFontSize() == 24.0f);
        assert(updatedChildTb->GetFontWeight() == text::FontWeight::Bold);
        assert(updatedChildTb->GetForeground() == core::Color(80, 200, 255, 255));

        // 3. Fluent DSL font styling on Label (Control)
        // 3. Fluent DSL 鏈式字型樣式設定
        const auto builder = dsl::Label("Title Label")
            .FontSize(20.0f)
            .FontWeight(text::FontWeight::Bold)
            .Foreground(core::Colors::White);

        const std::shared_ptr<controls::Label> dslLabel = builder.Get();
        assert(dslLabel != nullptr);
        [[maybe_unused]] const auto dslChildTb = std::dynamic_pointer_cast<controls::TextBlock>(dslLabel->GetContent());
        assert(dslChildTb != nullptr);
        assert(dslChildTb->GetFontSize() == 20.0f);
        assert(dslChildTb->GetFontWeight() == text::FontWeight::Bold);
        assert(dslChildTb->GetForeground() == core::Colors::White);

        // 4. Defensive TextBox caret clamping and out-of-range protection
        // 4. TextBox 游標越界夾擠防禦
        const auto tb = std::make_shared<controls::TextBox>();
        tb->SetCaretIndex(999);
        assert(tb->GetCaretIndex() == 0);
        tb->InsertText("Hello");
        assert(tb->GetText() == "Hello");
        assert(tb->GetCaretIndex() == 5);
        tb->SetCaretIndex(999);
        assert(tb->GetCaretIndex() == 5);

        compat::println("  [PASS] ContentControl font propagation, Fluent DSL, and TextBox clamping verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 22] TextBox Mouse Drag Selection, Multi-Click, Keyboard Range & Visual Highlight
    // [測試 22] TextBox 滑鼠拖曳選取、連擊選詞、鍵盤選取範圍與視覺高亮
    // -------------------------------------------------------------------------
    compat::println("[Test 18] TextBox Mouse Selection, Multi-Click & Keyboard Selection...");
    {
        const auto tb = std::make_shared<controls::TextBox>();
        tb->SetText("Hello World Modern GUI");
        tb->Measure(core::Size(400.0f, 40.0f));
        tb->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 40.0f));

        // 1. Mouse drag selection with capture (click near left edge at (10, 15))
        // 1. 滑鼠左鍵單擊並拖曳框選 (點擊於左側靠近開頭 (10, 15))
        input::PointerEventArgs pDown(
            input::StandardEvents::PointerPressed,
            tb.get(),
            core::Point(10.0f, 15.0f),
            pal::RawMouseButton::Left
        );
        input::EventRoute rDown(tb.get());
        rDown.DispatchBubble(input::StandardEvents::PointerPressed, pDown);
        assert(tb->HasMouseCapture());
        assert(tb->GetCaretIndex() == 0);
        assert(tb->GetSelectionLength() == 0);

        // Drag right to (80, 15)
        // 拖曳向右至 (80, 15)
        input::PointerEventArgs pMove(
            input::StandardEvents::PointerMoved,
            tb.get(),
            core::Point(80.0f, 15.0f),
            pal::RawMouseButton::Left
        );
        input::EventRoute rMove(tb.get());
        rMove.DispatchBubble(input::StandardEvents::PointerMoved, pMove);
        assert(tb->GetSelectionStart() == 0);
        assert(tb->GetSelectionLength() > 0);
        assert(tb->GetCaretIndex() == tb->GetSelectionLength());

        // Release mouse capture
        // 放開滑鼠釋放捕獲
        input::PointerEventArgs pUp(
            input::StandardEvents::PointerReleased,
            tb.get(),
            core::Point(80.0f, 15.0f),
            pal::RawMouseButton::Left
        );
        input::EventRoute rUp(tb.get());
        rUp.DispatchBubble(input::StandardEvents::PointerReleased, pUp);
        assert(!tb->HasMouseCapture());

        // 2. Multi-Click Selection: double-click "World"
        // 2. 多擊選取：雙擊單詞 "World"
        const float worldX = 10.0f + 55.0f;
        input::PointerEventArgs pDblClick(
            input::StandardEvents::PointerPressed,
            tb.get(),
            core::Point(worldX, 15.0f),
            pal::RawMouseButton::Left,
            pal::KeyModifiers::None,
            2
        );
        input::EventRoute rDbl(tb.get());
        rDbl.DispatchBubble(input::StandardEvents::PointerPressed, pDblClick);
        assert(tb->GetSelectedText() == "World");

        // Triple-click selects all
        // 三擊全選
        input::PointerEventArgs pTriClick(
            input::StandardEvents::PointerPressed,
            tb.get(),
            core::Point(worldX, 15.0f),
            pal::RawMouseButton::Left,
            pal::KeyModifiers::None,
            3
        );
        input::EventRoute rTri(tb.get());
        rTri.DispatchBubble(input::StandardEvents::PointerPressed, pTriClick);
        assert(tb->GetSelectedText() == "Hello World Modern GUI");
        assert(tb->GetSelectionStart() == 0);
        assert(tb->GetSelectionLength() == tb->GetText().size());

        // 3. Keyboard Shift selection extension (Shift + Arrows / Home / End)
        // 3. 鍵盤 Shift 擴展選取 (Shift + Arrows / Home / End)
        tb->SetText("ABCDEFG");
        tb->SetCaretIndex(2); // Before 'C' / 位於 'C' 之前
        assert(tb->GetCaretIndex() == 2);
        assert(tb->GetSelectionLength() == 0);

        // Shift + Right -> select "C"
        // Shift + Right -> 選取 "C"
        input::KeyEventArgs evShiftRight(input::StandardEvents::KeyDown, tb.get(), 0x27, 0, false, pal::KeyModifiers::Shift);
        input::EventRoute rSR(tb.get());
        rSR.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evShiftRight);
        assert(tb->GetCaretIndex() == 3);
        assert(tb->GetSelectedText() == "C");

        // Shift + Right again -> select "CD"
        // 再次 Shift + Right -> 選取 "CD"
        input::KeyEventArgs evShiftRight2(input::StandardEvents::KeyDown, tb.get(), 0x27, 0, false, pal::KeyModifiers::Shift);
        input::EventRoute rSR2(tb.get());
        rSR2.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evShiftRight2);
        assert(tb->GetCaretIndex() == 4);
        assert(tb->GetSelectedText() == "CD");

        // Left without Shift -> collapse caret to selection start (2)
        // 無 Shift 的 Left -> 折疊游標至選取開頭 (2)
        input::KeyEventArgs evLeft(input::StandardEvents::KeyDown, tb.get(), 0x25, 0, false, pal::KeyModifiers::None);
        input::EventRoute rLeft(tb.get());
        rLeft.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evLeft);
        assert(tb->GetCaretIndex() == 2);
        assert(tb->GetSelectionLength() == 0);

        // Shift + End -> select "CDEFG"
        // Shift + End -> 選取 "CDEFG"
        input::KeyEventArgs evShiftEnd(input::StandardEvents::KeyDown, tb.get(), 0x23, 0, false, pal::KeyModifiers::Shift);
        input::EventRoute rSEnd(tb.get());
        rSEnd.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evShiftEnd);
        assert(tb->GetCaretIndex() == 7);
        assert(tb->GetSelectedText() == "CDEFG");

        // Shift + Home -> select "AB"
        // Shift + Home -> 選取 "AB"
        input::KeyEventArgs evShiftHome(input::StandardEvents::KeyDown, tb.get(), 0x24, 0, false, pal::KeyModifiers::Shift);
        input::EventRoute rSHome(tb.get());
        rSHome.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evShiftHome);
        assert(tb->GetCaretIndex() == 0);
        assert(tb->GetSelectedText() == "AB");

        // Ctrl + A -> select all
        // Ctrl + A -> 全選
        input::KeyEventArgs evCtrlA(input::StandardEvents::KeyDown, tb.get(), 'A', 0, false, pal::KeyModifiers::Control);
        input::EventRoute rCtrlA(tb.get());
        rCtrlA.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evCtrlA);
        assert(tb->GetSelectedText() == "ABCDEFG");

        // 4. Delete and replace over selection
        // 4. 選取狀態下的退格/刪除與文字替換
        input::KeyEventArgs evBack(input::StandardEvents::KeyDown, tb.get(), 0x08, 0, false, pal::KeyModifiers::None);
        input::EventRoute rBack(tb.get());
        rBack.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evBack);
        assert(tb->GetText().empty());
        assert(tb->GetCaretIndex() == 0);

        // Set new text and replace selected "World"
        // 設定新文字並選取部分進行輸入替換
        tb->SetText("Hello World");
        tb->Select(6, 5);
        assert(tb->GetSelectedText() == "World");

        input::TextInputEventArgs evInput(input::StandardEvents::TextInput, tb.get(), 0, "Universe");
        input::EventRoute rInput(tb.get());
        rInput.DispatchBubble(input::StandardEvents::TextInput, evInput);
        assert(tb->GetText() == "Hello Universe");
        assert(tb->GetCaretIndex() == 14);
        assert(tb->GetSelectionLength() == 0);

        // Select "Universe" and delete with Delete key
        // 選取 "Universe" 並以 Delete 鍵刪除
        tb->Select(6, 8);
        assert(tb->GetSelectedText() == "Universe");
        input::KeyEventArgs evDel(input::StandardEvents::KeyDown, tb.get(), 0x2E, 0, false, pal::KeyModifiers::None);
        input::EventRoute rDel(tb.get());
        rDel.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, evDel);
        assert(tb->GetText() == "Hello ");
        assert(tb->GetCaretIndex() == 6);
        assert(tb->GetSelectionLength() == 0);

        // 5. Selection color customization & visual rendering pipeline
        // 5. 選取色彩自訂與渲染管線執行
        const core::Color customSelColor(255, 100, 50, 160);
        tb->SetSelectionColor(customSelColor);
        assert(tb->GetSelectionColor() == customSelColor);

        tb->SelectAll();
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        tb->Render(dc);

        // 6. UTF-8 multi-byte CJK word double-click selection
        // 6. UTF-8 多位元組中文字詞雙擊選取
        tb->SetText("哈囉 世界 CPPUI");
        tb->Measure(core::Size(400.0f, 40.0f));
        tb->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 40.0f));

        // Double-click first multi-byte CJK word "哈囉" (6 bytes)
        // 雙擊首個多位元組中文字詞 "哈囉" (6 bytes)
        const float cjkX = 10.0f + 20.0f;
        input::PointerEventArgs pCjkDbl(
            input::StandardEvents::PointerPressed,
            tb.get(),
            core::Point(cjkX, 15.0f),
            pal::RawMouseButton::Left,
            pal::KeyModifiers::None,
            2
        );
        input::EventRoute rCjkDbl(tb.get());
        rCjkDbl.DispatchBubble(input::StandardEvents::PointerPressed, pCjkDbl);
        assert(tb->GetSelectedText() == "哈囉");
        assert(tb->GetSelectionStart() == 0);
        assert(tb->GetSelectionLength() == 6);

        compat::println("  [PASS] TextBox mouse drag, multi-click, keyboard selection, and visual highlight verified.");
    }

    compat::println("=================================================");
    compat::println(" ALL M6 CONTROLS & GRID TESTS PASSED!            ");
    compat::println("=================================================");
    return 0;
}
