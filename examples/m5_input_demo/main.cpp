// filepath: examples/m5_input_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 5 demo illustrating pointer events, routed events, and focus navigation.
 *        Milestone 5 展示範例，示範指標事件、雙向路由事件 (Tunneling/Bubbling) 與焦點導航。
 */

#include "../../src/rendering/backend/SoftwareRenderContext.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/core/Visual.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/InputTypes.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/text/Font.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace demo {

/// <summary>
/// Custom interactive button control supporting hover highlight, pressed feedback, and focus ring.
/// 自訂互動按鈕元件，具備 Hover 變光、Pressed 下壓、Focus Ring 霓虹外框與點擊回呼。
/// </summary>
class ModernButton : public cppui::layout::Border {
public:
    /// <summary>
    /// Constructs a ModernButton with state-dependent background colors.
    /// 建構 ModernButton 並設定不同互動狀態的背景色。
    /// </summary>
    /// <param name="text">Button label text view. / 按鈕顯示文字視圖。</param>
    /// <param name="normalBg">Default background color. / 預設背景色彩。</param>
    /// <param name="hoverBg">Hover state background color. / 滑鼠懸停背景色彩。</param>
    /// <param name="pressedBg">Pressed state background color. / 按下狀態背景色彩。</param>
    ModernButton(
        const compat::string_view text,
        const cppui::core::Color normalBg,
        const cppui::core::Color hoverBg,
        const cppui::core::Color pressedBg)
        : m_normalBg(normalBg), m_hoverBg(hoverBg), m_pressedBg(pressedBg) {
        namespace controls = cppui::controls;
        namespace core = cppui::core;
        namespace input = cppui::input;
        namespace layout = cppui::layout;
        namespace textNs = cppui::text;

        SetBackground(normalBg);
        SetBorderBrush(core::Color(60, 70, 90, 255));
        SetBorderThickness(core::Thickness(1.0f));
        SetCornerRadius(6.0f);
        SetPadding(core::Thickness(16.0f, 10.0f, 16.0f, 10.0f));
        SetFocusable(true);
        SetTabStop(true);

        m_textBlock = std::make_shared<controls::TextBlock>(text);
        m_textBlock->SetFontSize(14.0f);
        m_textBlock->SetFontWeight(textNs::FontWeight::SemiBold);
        m_textBlock->SetForeground(core::Color(240, 245, 255, 255));
        m_textBlock->SetHorizontalAlignment(layout::HorizontalAlignment::Center);
        m_textBlock->SetVerticalAlignment(layout::VerticalAlignment::Center);
        // Let pointer events pass through to the parent button border / 穿透至按鈕主體
        m_textBlock->SetHitTestVisible(false);
        SetChild(m_textBlock);

        OnPointerEntered([this](input::PointerEventArgs&) -> void {
            m_isHovered = true;
            if (!m_isPressed) {
                SetBackground(m_hoverBg);
            }
            InvalidateVisual();
        });

        OnPointerExited([this](input::PointerEventArgs&) -> void {
            m_isHovered = false;
            m_isPressed = false;
            SetBackground(m_normalBg);
            InvalidateVisual();
        });

        OnPointerPressed([this](input::PointerEventArgs& e) -> void {
            if (e.IsLeftButton()) {
                m_isPressed = true;
                SetBackground(m_pressedBg);
                InvalidateVisual();
            }
        });

        OnPointerReleased([this](input::PointerEventArgs& e) -> void {
            if (e.IsLeftButton()) {
                m_isPressed = false;
                SetBackground(m_isHovered ? m_hoverBg : m_normalBg);
                InvalidateVisual();
            }
        });
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~ModernButton() override = default;

    /// <summary>
    /// Updates the displayed button label text.
    /// 更新按鈕顯示文字。
    /// </summary>
    /// <param name="text">New label text view. / 新的按鈕標籤文字視圖。</param>
    auto SetText(const compat::string_view text) -> void {
        if (m_textBlock) {
            m_textBlock->SetText(text);
        }
    }

    /// <summary>
    /// Renders the button border and draws an outer neon focus ring when focused.
    /// 繪製按鈕邊框與背景，若擁有焦點則外擴繪製醒目現代霓虹 Focus Ring。
    /// </summary>
    /// <param name="dc">Active DrawingContext. / 繪圖上下文。</param>
    auto OnRender(cppui::rendering::DrawingContext& dc) -> void override {
        cppui::layout::Border::OnRender(dc);

        if (IsFocused()) {
            const cppui::core::Rect ringRect(
                -2.0f, -2.0f, m_visualBounds.width + 4.0f, m_visualBounds.height + 4.0f);
            dc.DrawRoundedRectangle(ringRect, GetCornerRadius() + 2.0f, cppui::core::Color(70, 160, 255, 220));
        }
    }

private:
    // Normal background color / 常態背景色
    cppui::core::Color m_normalBg;
    // Hover background color / 懸停背景色
    cppui::core::Color m_hoverBg;
    // Pressed background color / 按下背景色
    cppui::core::Color m_pressedBg;
    // Pointer hover state flag / 指標懸停狀態旗標
    bool m_isHovered{false};
    // Pointer pressed state flag / 指標按下狀態旗標
    bool m_isPressed{false};
    // Inner label text block / 內部文字標籤控制項
    std::shared_ptr<cppui::controls::TextBlock> m_textBlock;
};

/// <summary>
/// Custom live keyboard text input control supporting focus highlight, UTF-8 backspace, and caret rendering.
/// 自訂即時鍵盤輸入元件，支援聚焦、字元打字即時回顯、UTF-8 Backspace 退格與光標顯示。
/// </summary>
class ModernTextInput : public cppui::layout::Border {
public:
    /// <summary>
    /// Constructs a ModernTextInput with the specified placeholder text.
    /// 建構 ModernTextInput 並設定預設提示文字。
    /// </summary>
    /// <param name="placeholder">Placeholder text displayed when empty. / 空白時顯示之提示文字。</param>
    explicit ModernTextInput(const compat::string_view placeholder)
        : m_placeholder(placeholder.data(), placeholder.size()) {
        namespace controls = cppui::controls;
        namespace core = cppui::core;
        namespace input = cppui::input;

        SetBackground(core::Color(18, 20, 26, 255));
        SetBorderBrush(core::Color(50, 60, 75, 255));
        SetBorderThickness(core::Thickness(1.5f));
        SetCornerRadius(6.0f);
        SetPadding(core::Thickness(14.0f, 10.0f, 14.0f, 10.0f));
        SetFocusable(true);
        SetTabStop(true);

        m_textBlock = std::make_shared<controls::TextBlock>(m_placeholder);
        m_textBlock->SetFontSize(14.0f);
        m_textBlock->SetFontFamily("Consolas");
        // Placeholder text color / 提示文字色彩
        m_textBlock->SetForeground(core::Color(120, 135, 155, 255));
        m_textBlock->SetHitTestVisible(false);
        SetChild(m_textBlock);

        OnGotFocus([this](input::FocusEventArgs&) -> void {
            SetBorderBrush(cppui::core::Color(0, 200, 255, 255));
            UpdateDisplay();
            InvalidateVisual();
        });

        OnLostFocus([this](input::FocusEventArgs&) -> void {
            SetBorderBrush(cppui::core::Color(50, 60, 75, 255));
            UpdateDisplay();
            InvalidateVisual();
        });

        OnTextInput([this](input::TextInputEventArgs& e) -> void {
            // Ignore ASCII control characters / 忽略控制字元
            if (e.GetCodepoint() >= 32U) {
                m_content.append(e.GetText().data(), e.GetText().size());
                UpdateDisplay();
                InvalidateVisual();
            }
        });

        OnKeyDown([this](input::KeyEventArgs& e) -> void {
            if (e.GetVirtualKey() == 0x08) { // Backspace
                if (!m_content.empty()) {
                    // Pop trailing UTF-8 continuation bytes then leading byte / 處理 UTF-8 多字節退格
                    while (!m_content.empty() && (static_cast<std::uint8_t>(m_content.back()) & 0xC0U) == 0x80U) {
                        m_content.pop_back();
                    }
                    if (!m_content.empty()) {
                        m_content.pop_back();
                    }
                    UpdateDisplay();
                    InvalidateVisual();
                }
            } else if (e.GetVirtualKey() == 0x0D) { // Enter clears input / Enter 清空重設
                m_content.clear();
                UpdateDisplay();
                InvalidateVisual();
            }
        });
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~ModernTextInput() override = default;

    /// <summary>
    /// Renders the text input border and outer focus ring when focused.
    /// 繪製輸入框邊框與聚焦外框光暈。
    /// </summary>
    /// <param name="dc">Active DrawingContext. / 繪圖上下文。</param>
    auto OnRender(cppui::rendering::DrawingContext& dc) -> void override {
        cppui::layout::Border::OnRender(dc);

        if (IsFocused()) {
            const cppui::core::Rect ringRect(
                -2.0f, -2.0f, m_visualBounds.width + 4.0f, m_visualBounds.height + 4.0f);
            dc.DrawRoundedRectangle(ringRect, GetCornerRadius() + 2.0f, cppui::core::Color(0, 210, 255, 200));
        }
    }

    /// <summary>
    /// Gets the current text content as a string view.
    /// 取得目前輸入文字內容視圖。
    /// </summary>
    /// <returns>Current text content string view. / 目前文字內容字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view {
        return m_content;
    }

private:
    /// <summary>
    /// Synchronizes the inner TextBlock content and color with focus and text state.
    /// 依據聚焦與輸入內容狀態更新內部 TextBlock 顯示與色彩。
    /// </summary>
    auto UpdateDisplay() -> void {
        if (m_content.empty()) {
            m_textBlock->SetText(IsFocused() ? "│" : m_placeholder);
            m_textBlock->SetForeground(cppui::core::Color(120, 135, 155, 255));
        } else {
            m_textBlock->SetText(m_content + (IsFocused() ? "│" : ""));
            m_textBlock->SetForeground(cppui::core::Color(245, 250, 255, 255));
        }
    }

    // Placeholder text / 空白提示文字
    std::string m_placeholder;
    // Current UTF-8 input content / 目前 UTF-8 輸入內容
    std::string m_content;
    // Inner TextBlock rendering the text or caret / 負責呈現文字與游標的內部 TextBlock
    std::shared_ptr<cppui::controls::TextBlock> m_textBlock;
};

} // namespace demo

/// <summary>
/// Application entry point for Milestone 5 input, routed events, and focus navigation demo.
/// Milestone 5 輸入管線、路由事件與焦點導航示範主程式進入點。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;

    compat::println("=================================================");
    compat::println(" [CPPUI M5] Input & Routed Events Interactive Demo");
    compat::println("=================================================");

    pal::WindowDesc desc;
    desc.title = "CPPUI M5 - 路由事件、游標追蹤與焦點管理系統";
    desc.width = 1180;
    desc.height = 780;
    desc.resizable = true;

    auto window = pal::PlatformWindowFactory::Create(desc);
    if (!window) {
        compat::println(stderr, "Failed to create platform window!");
        return -1;
    }
    window->Show();

    rendering::SoftwareRenderTarget target;
    rendering::DisplayListRenderer renderer;

    std::uint32_t currentWidth = desc.width;
    std::uint32_t currentHeight = desc.height;
    const core::Size initialFbSize = window->GetFramebufferSize();
    const float initialDpiScale = window->GetDpiScale();
    target.Resize(static_cast<std::uint32_t>(initialFbSize.width), static_cast<std::uint32_t>(initialFbSize.height));
    target.SetDpiScale(initialDpiScale);

    // Construct visual tree root / 建立視覺樹根節點
    auto rootBorder = std::make_shared<layout::Border>();
    rootBorder->SetBackground(core::Color(22, 24, 30, 255));
    rootBorder->SetBorderBrush(core::Color(45, 50, 62, 255));
    rootBorder->SetBorderThickness(core::Thickness(1.0f));
    rootBorder->SetPadding(core::Thickness(20.0f));

    auto mainStack = std::make_shared<layout::StackPanel>();
    mainStack->SetOrientation(layout::Orientation::Vertical);
    mainStack->SetSpacing(16.0f);
    rootBorder->SetChild(mainStack);

    // Header bar / 標題列
    auto headerPanel = std::make_shared<layout::StackPanel>();
    headerPanel->SetOrientation(layout::Orientation::Horizontal);
    headerPanel->SetSpacing(12.0f);

    auto titleBlock = std::make_shared<controls::TextBlock>("CPPUI M5 - 路由事件與焦點管理系統");
    titleBlock->SetFontSize(22.0f);
    titleBlock->SetFontWeight(text::FontWeight::Bold);
    titleBlock->SetForeground(core::Color(255, 255, 255, 255));

    auto subTitleBlock = std::make_shared<controls::TextBlock>(
        "(Tunneling 隧道 | Bubbling 冒泡 | Tab 導航 | Focus Ring 光暈 | Handled 阻斷)");
    subTitleBlock->SetFontSize(13.0f);
    subTitleBlock->SetVerticalAlignment(layout::VerticalAlignment::Center);
    subTitleBlock->SetForeground(core::Color(130, 150, 180, 255));

    headerPanel->AddChild(titleBlock);
    headerPanel->AddChild(subTitleBlock);
    mainStack->AddChild(headerPanel);

    // Two-column layout container / 雙欄版面容器
    auto contentPanel = std::make_shared<layout::StackPanel>();
    contentPanel->SetOrientation(layout::Orientation::Horizontal);
    contentPanel->SetSpacing(20.0f);
    mainStack->AddChild(contentPanel);

    const float colW = (static_cast<float>(currentWidth) - 40.0f - 20.0f) * 0.5f;

    // Left column: interactive controls / 左欄：互動控制項與展示區
    auto leftColBorder = std::make_shared<layout::Border>();
    leftColBorder->SetWidth(colW);
    leftColBorder->SetBackground(core::Color(28, 32, 40, 255));
    leftColBorder->SetBorderBrush(core::Color(45, 50, 65, 255));
    leftColBorder->SetBorderThickness(core::Thickness(1.0f));
    leftColBorder->SetCornerRadius(8.0f);
    leftColBorder->SetPadding(core::Thickness(16.0f));

    auto leftColStack = std::make_shared<layout::StackPanel>();
    leftColStack->SetOrientation(layout::Orientation::Vertical);
    leftColStack->SetSpacing(16.0f);
    leftColBorder->SetChild(leftColStack);

    // Right column: live event route log inspector / 右欄：即時事件路由日誌檢視面板
    auto rightColBorder = std::make_shared<layout::Border>();
    rightColBorder->SetWidth(colW);
    rightColBorder->SetBackground(core::Color(18, 20, 25, 255));
    rightColBorder->SetBorderBrush(core::Color(40, 45, 60, 255));
    rightColBorder->SetBorderThickness(core::Thickness(1.0f));
    rightColBorder->SetCornerRadius(8.0f);
    rightColBorder->SetPadding(core::Thickness(16.0f));

    auto rightColStack = std::make_shared<layout::StackPanel>();
    rightColStack->SetOrientation(layout::Orientation::Vertical);
    rightColStack->SetSpacing(10.0f);
    rightColBorder->SetChild(rightColStack);

    auto inspectorTitle = std::make_shared<controls::TextBlock>("📡 即時事件路由傳播日誌 (Event Route Inspector)");
    inspectorTitle->SetFontSize(15.0f);
    inspectorTitle->SetFontWeight(text::FontWeight::SemiBold);
    inspectorTitle->SetForeground(core::Color(0, 210, 255, 255));
    rightColStack->AddChild(inspectorTitle);

    // Log entry slots (keep recent entries) / 日誌項目容器
    std::vector<std::shared_ptr<controls::TextBlock>> logBlocks;
    for (std::int32_t i = 0; i < 9; ++i) {
        auto tb = std::make_shared<controls::TextBlock>(
            i == 0 ? "系統就緒，請在左側點擊按鈕或按下 Tab 鍵切換焦點..." : "");
        tb->SetFontSize(12.0f);
        tb->SetFontFamily("Consolas");
        tb->SetForeground(i == 0 ? core::Color(140, 155, 175, 255) : core::Color(180, 195, 215, 255));
        logBlocks.push_back(tb);
        rightColStack->AddChild(tb);
    }

    auto appendLog = [&](const compat::string_view line) -> void {
        for (std::size_t i = logBlocks.size() - 1; i > 0; --i) {
            logBlocks[i]->SetText(logBlocks[i - 1]->GetText());
        }
        logBlocks[0]->SetText(line);
        window->RequestRedraw();
    };

    // Left column section 1: Interactive button group / 左欄內容 1：互動式按鈕組
    auto card1 = std::make_shared<layout::Border>();
    card1->SetBackground(core::Color(36, 40, 52, 255));
    card1->SetCornerRadius(6.0f);
    card1->SetPadding(core::Thickness(14.0f));

    auto card1Stack = std::make_shared<layout::StackPanel>();
    card1Stack->SetOrientation(layout::Orientation::Vertical);
    card1Stack->SetSpacing(10.0f);
    card1->SetChild(card1Stack);

    auto c1Title = std::make_shared<controls::TextBlock>("1. 互動按鈕群組 (Hover 狀態、Pressed 反饋、冒泡點擊)");
    c1Title->SetFontSize(14.0f);
    c1Title->SetFontWeight(text::FontWeight::SemiBold);
    c1Title->SetForeground(core::Color(255, 255, 255, 255));
    card1Stack->AddChild(c1Title);

    auto btnRow = std::make_shared<layout::StackPanel>();
    btnRow->SetOrientation(layout::Orientation::Horizontal);
    btnRow->SetSpacing(12.0f);
    card1Stack->AddChild(btnRow);

    std::int32_t likeCount = 0;
    std::int32_t rocketCount = 0;

    auto btnLike = std::make_shared<demo::ModernButton>(
        "👍 讚數: 0",
        core::Color(45, 75, 130, 255),
        core::Color(60, 100, 175, 255),
        core::Color(35, 60, 105, 255));
    btnLike->SetTabIndex(1);

    auto btnRocket = std::make_shared<demo::ModernButton>(
        "🚀 發射: 0",
        core::Color(130, 60, 45, 255),
        core::Color(175, 80, 60, 255),
        core::Color(105, 45, 35, 255));
    btnRocket->SetTabIndex(2);

    auto btnReset = std::make_shared<demo::ModernButton>(
        "⚡ 重設",
        core::Color(50, 55, 70, 255),
        core::Color(70, 75, 95, 255),
        core::Color(40, 45, 55, 255));
    btnReset->SetTabIndex(3);

    btnLike->OnPointerReleased([&](input::PointerEventArgs&) -> void {
        likeCount++;
        btnLike->SetText("👍 讚數: " + compat::to_string(likeCount));
        appendLog("[Click Bubble] Target: btnLike | 讚數累計: " + compat::to_string(likeCount));
    });

    btnRocket->OnPointerReleased([&](input::PointerEventArgs&) -> void {
        rocketCount++;
        btnRocket->SetText("🚀 發射: " + compat::to_string(rocketCount));
        appendLog("[Click Bubble] Target: btnRocket | 火箭發射: " + compat::to_string(rocketCount));
    });

    btnReset->OnPointerReleased([&](input::PointerEventArgs&) -> void {
        likeCount = 0;
        rocketCount = 0;
        btnLike->SetText("👍 讚數: 0");
        btnRocket->SetText("🚀 發射: 0");
        appendLog("[Click Bubble] Target: btnReset | 計數器已全數歸零");
    });

    btnRow->AddChild(btnLike);
    btnRow->AddChild(btnRocket);
    btnRow->AddChild(btnReset);
    leftColStack->AddChild(card1);

    // Left column section 2: Keyboard focus navigation / 左欄內容 2：鍵盤焦點導航與 Tab 順序說明
    auto card2 = std::make_shared<layout::Border>();
    card2->SetBackground(core::Color(36, 40, 52, 255));
    card2->SetCornerRadius(6.0f);
    card2->SetPadding(core::Thickness(14.0f));

    auto card2Stack = std::make_shared<layout::StackPanel>();
    card2Stack->SetOrientation(layout::Orientation::Vertical);
    card2Stack->SetSpacing(10.0f);
    card2->SetChild(card2Stack);

    auto c2Title = std::make_shared<controls::TextBlock>("2. Tab 鍵盤導航 (按 [Tab] / [Shift+Tab] 切換焦點)");
    c2Title->SetFontSize(14.0f);
    c2Title->SetFontWeight(text::FontWeight::SemiBold);
    c2Title->SetForeground(core::Color(255, 255, 255, 255));
    card2Stack->AddChild(c2Title);

    auto tabTip = std::make_shared<controls::TextBlock>(
        "焦點將依 TabIndex: 1(讚) -> 2(火箭) -> 3(重設) -> 4(輸入框) -> 5(阻斷開關) 循環導航！");
    tabTip->SetFontSize(12.0f);
    tabTip->SetForeground(core::Color(160, 180, 205, 255));
    card2Stack->AddChild(tabTip);
    leftColStack->AddChild(card2);

    // Left column section 3: Live text input control / 左欄內容 3：即時文字打字輸入盒
    auto card3 = std::make_shared<layout::Border>();
    card3->SetBackground(core::Color(36, 40, 52, 255));
    card3->SetCornerRadius(6.0f);
    card3->SetPadding(core::Thickness(14.0f));

    auto card3Stack = std::make_shared<layout::StackPanel>();
    card3Stack->SetOrientation(layout::Orientation::Vertical);
    card3Stack->SetSpacing(10.0f);
    card3->SetChild(card3Stack);

    auto c3Title = std::make_shared<controls::TextBlock>("3. 即時鍵盤文字輸入 (TextInput 路由事件)");
    c3Title->SetFontSize(14.0f);
    c3Title->SetFontWeight(text::FontWeight::SemiBold);
    c3Title->SetForeground(core::Color(255, 255, 255, 255));
    card3Stack->AddChild(c3Title);

    auto inputControl = std::make_shared<demo::ModernTextInput>("點擊此處獲焦，支援中英文打字與 Backspace 退格...");
    inputControl->SetTabIndex(4);
    card3Stack->AddChild(inputControl);
    leftColStack->AddChild(card3);

    // Left column section 4: Routed event handled short-circuit switch / 左欄內容 4：事件短路阻斷測試開關
    auto card4 = std::make_shared<layout::Border>();
    card4->SetBackground(core::Color(36, 40, 52, 255));
    card4->SetCornerRadius(6.0f);
    card4->SetPadding(core::Thickness(14.0f));

    auto card4Stack = std::make_shared<layout::StackPanel>();
    card4Stack->SetOrientation(layout::Orientation::Vertical);
    card4Stack->SetSpacing(10.0f);
    card4->SetChild(card4Stack);

    auto c4Title = std::make_shared<controls::TextBlock>("4. 事件短路傳播測試 (Handled Short-Circuiting)");
    c4Title->SetFontSize(14.0f);
    c4Title->SetFontWeight(text::FontWeight::SemiBold);
    c4Title->SetForeground(core::Color(255, 255, 255, 255));
    card4Stack->AddChild(c4Title);

    bool interceptEnabled = false;
    auto btnToggleIntercept = std::make_shared<demo::ModernButton>(
        "狀態: [正常冒泡傳播] (點擊切換為 Preview 攔截)",
        core::Color(40, 50, 65, 255),
        core::Color(60, 75, 95, 255),
        core::Color(30, 40, 55, 255));
    btnToggleIntercept->SetTabIndex(5);

    btnToggleIntercept->OnPointerReleased([&](input::PointerEventArgs&) -> void {
        interceptEnabled = !interceptEnabled;
        if (interceptEnabled) {
            btnToggleIntercept->SetText("狀態: [已啟用 Preview 攔截！] (讚/火箭按鈕事件將被阻斷)");
            appendLog("[Intercept] 已開啟 PreviewPointerPressed 攔截阻斷模式！");
        } else {
            btnToggleIntercept->SetText("狀態: [正常冒泡傳播] (點擊切換為 Preview 攔截)");
            appendLog("[Intercept] 已關閉攔截，恢復正常雙向事件傳播！");
        }
    });

    // Register PreviewPointerPressed interceptor on card1 / 於 Card1 註冊 PreviewPointerPressed 攔截器
    card1->AddHandler(input::StandardEvents::PreviewPointerPressed, [&](input::RoutedEventArgs& e) -> void {
        if (interceptEnabled) {
            e.SetHandled(true);
            appendLog("[Preview Intercepted!] Card1 攔截了 PreviewPointerPressed 並標記 Handled=true！");
        }
    });

    card4Stack->AddChild(btnToggleIntercept);
    leftColStack->AddChild(card4);

    // Footer status bar / 狀態列 (Footer)
    auto footerBorder = std::make_shared<layout::Border>();
    footerBorder->SetBackground(core::Color(18, 20, 24, 255));
    footerBorder->SetBorderBrush(core::Color(36, 40, 50, 255));
    footerBorder->SetBorderThickness(core::Thickness(1.0f));
    footerBorder->SetCornerRadius(4.0f);
    footerBorder->SetPadding(core::Thickness(14.0f, 8.0f, 14.0f, 8.0f));

    auto statusText = std::make_shared<controls::TextBlock>(
        "【輸入管線即時狀態】 焦點元件: None | 游標狀態: Active | 路由中樞: Running");
    statusText->SetFontSize(12.0f);
    statusText->SetFontFamily("Consolas");
    statusText->SetForeground(core::Color(140, 160, 180, 255));
    footerBorder->SetChild(statusText);
    mainStack->AddChild(footerBorder);

    contentPanel->AddChild(leftColBorder);
    contentPanel->AddChild(rightColBorder);

    // Layout and render callback / 視窗排版與繪製回呼
    auto updateLayoutAndRender = [&]() -> void {
        const core::Size availSize(static_cast<float>(currentWidth), static_cast<float>(currentHeight));
        layout::LayoutManager::Get().UpdateLayout(*rootBorder, availSize);

        target.Clear(core::Color(22, 24, 30, 255));
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        rootBorder->Render(dc);
        renderer.Render(dl, &target);

        // Refresh footer focused element status / 刷新狀態列字串
        core::UIElement* const foc = input::FocusManager::Get().GetFocusedElement();
        compat::string_view focName = "None";
        if (foc == btnLike.get()) {
            focName = "btnLike (讚數)";
        } else if (foc == btnRocket.get()) {
            focName = "btnRocket (火箭)";
        } else if (foc == btnReset.get()) {
            focName = "btnReset (重設)";
        } else if (foc == inputControl.get()) {
            focName = "inputControl (輸入框)";
        } else if (foc == btnToggleIntercept.get()) {
            focName = "btnToggleIntercept (阻斷開關)";
        }

        statusText->SetText(compat::format(
            "【輸入管線即時狀態】 焦點元件: {} | 視窗解析度: {}x{}",
            focName, currentWidth, currentHeight));
    };

    window->SetPaintCallback([&]() -> void {
        updateLayoutAndRender();
        const core::Size fb = window->GetFramebufferSize();
        window->PresentFramebuffer(
            target.GetPixelSpan(),
            static_cast<std::uint32_t>(fb.width),
            static_cast<std::uint32_t>(fb.height));
    });

    // Platform raw input event bridging / 平台原生事件接駁
    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::WindowClose) {
            window->Close();
            return;
        }
        if (e.type == pal::RawEventType::WindowResize) {
            currentWidth = e.window.width;
            currentHeight = e.window.height;
            const core::Size resizedFb = window->GetFramebufferSize();
            const float dpiScale = window->GetDpiScale();
            target.Resize(static_cast<std::uint32_t>(resizedFb.width), static_cast<std::uint32_t>(resizedFb.height));
            target.SetDpiScale(dpiScale);

            const float newColW = (std::max)(340.0f, (static_cast<float>(currentWidth) - 40.0f - 20.0f) * 0.5f);
            leftColBorder->SetWidth(newColW);
            rightColBorder->SetWidth(newColW);
            rightColBorder->SetHeight((std::max)(420.0f, static_cast<float>(currentHeight) - 220.0f));
            window->RequestRedraw();
            return;
        }

        input::InputManager::Get().ProcessRawEvent(*rootBorder, e);
        window->RequestRedraw();
    });

    updateLayoutAndRender();
    window->RequestRedraw();

    compat::println("M5 Input Demo 視窗已成功啟動！請在視窗中進行滑鼠與鍵盤互動...");

    // Main event loop / 主訊息迴圈
    while (!window->IsClosed()) {
        window->WaitEvents(16);
    }

    compat::println("M5 Input Demo 結束執行。");
    return 0;
}
