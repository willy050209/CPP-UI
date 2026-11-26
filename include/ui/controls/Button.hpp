// filepath: include/ui/controls/Button.hpp
/**
 * @file Button.hpp
 * @brief Interactive Button control with click routing, visual interaction states,
 *        keyboard activation, DialogResult integration, and MVVM ICommand execution.
 *        互動式按鈕控制項，提供點擊路由事件、滑鼠與焦點狀態機、鍵盤觸發、
 *        DialogResult 整合與 MVVM ICommand 命令執行。
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/app/FormEventArgs.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"

namespace cppui {
namespace mvvm {
class ICommand;
} // namespace mvvm

namespace controls {

class Button;

/// <summary>
/// Routed event arguments for button click events (ClickEventArgs).
/// 按鈕點擊路由事件參數 (ClickEventArgs)。
/// </summary>
class ClickEventArgs : public input::RoutedEventArgs {
public:
    /// <summary>
    /// Constructs click event arguments from the originating Button.
    /// 建構點擊事件參數。
    /// </summary>
    /// <param name="source">Source Button that raised the click. / 引發點擊之按鈕來源物件。</param>
    explicit ClickEventArgs(Button* source) noexcept;
};

using ClickEventHandler = std::function<void(Button&)>;

/// <summary>
/// Interactive button control (Button).
/// Implements hover, pressed, focused neon border, and Space/Enter keyboard activation
/// state machine, raising the Click routed event.
/// 互動式按鈕控制項 (Button)
/// 實作完整的滑鼠懸停、按壓、獲焦霓虹外框與鍵盤空白鍵/Enter觸發狀態機，提供 Click 路由事件。
/// </summary>
class Button : public ContentControl {
public:
    static const input::RoutedEvent ClickEvent;

    /// <summary>
    /// Constructs an empty Button control.
    /// 建構空白按鈕控制項。
    /// </summary>
    Button();

    /// <summary>
    /// Constructs a Button control with caption text.
    /// 建構帶有標題文字之按鈕控制項。
    /// </summary>
    /// <param name="text">Initial button caption string view. / 按鈕初始標題文字視圖。</param>
    explicit Button(compat::string_view text);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~Button() override = default;

    /// <summary>
    /// Checks whether the button is currently pressed (Pressed).
    /// 檢查按鈕當前是否處於下壓狀態 (Pressed)。
    /// </summary>
    /// <returns>True if pressed, otherwise false. / 若正在下壓則回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsPressed() const noexcept -> bool { return m_isPressed; }

    /// <summary>
    /// Checks whether the pointer is currently hovering over the button (Hovered).
    /// 檢查滑鼠指標當前是否懸停於按鈕上方 (Hovered)。
    /// </summary>
    /// <returns>True if hovered, otherwise false. / 若正在懸停則回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsHovered() const noexcept -> bool { return m_isHovered; }

    /// <summary>
    /// Checks whether the button is enabled for interaction.
    /// 檢查按鈕是否處於可用啟用狀態。
    /// </summary>
    /// <returns>True if enabled, false if disabled. / 若啟用則回傳 true，禁用回傳 false。</returns>
    COMPAT_NODISCARD auto IsEnabled() const noexcept -> bool override { return Control::IsEnabled(); }

    /// <summary>
    /// Sets whether the button is enabled (Enabled).
    /// 設定按鈕是否可用 (Enabled)。
    /// </summary>
    /// <param name="enabled">True to enable, false to disable. / true 啟用，false 停用。</param>
    auto SetEnabled(bool enabled) -> void override;

    /// <summary>
    /// Sets the default button background color and derives hover/pressed shade feedback.
    /// 設定按鈕預設背景色彩，並自動衍生懸停與下壓時之明暗視覺回饋。
    /// </summary>
    /// <param name="bg">Background color. / 背景色彩。</param>
    auto SetBackground(core::Color bg) -> void override;

    /// <summary>
    /// Sets the background color used when the pointer hovers over the button.
    /// 設定滑鼠懸停時之背景色彩。
    /// </summary>
    /// <param name="color">Hover background color. / 懸停背景色。</param>
    auto SetHoverBackground(core::Color color) -> void;

    /// <summary>
    /// Sets the background color used while the button is pressed.
    /// 設定滑鼠下壓時之背景色彩。
    /// </summary>
    /// <param name="color">Pressed background color. / 下壓背景色。</param>
    auto SetPressedBackground(core::Color color) -> void;

    /// <summary>
    /// Sets the border brush color used when the button has keyboard focus.
    /// 設定獲得鍵盤焦點時之外框筆刷色彩。
    /// </summary>
    /// <param name="color">Focused border color. / 焦點外框色。</param>
    auto SetFocusBorderBrush(core::Color color) -> void;

    /// <summary>
    /// Programmatically triggers the button click event (WinForms/WPF PerformClick equivalent).
    /// 程式化觸發按鈕點擊事件 (對標 WinForms / WPF PerformClick)。
    /// </summary>
    auto PerformClick() -> void { RaiseClick(); }

    /// <summary>
    /// Checks whether this button acts as the default accept button (triggered by Enter).
    /// 檢查此按鈕是否為預設確認按鈕 (按 Enter 自動觸發)。
    /// </summary>
    /// <returns>True if default accept button, otherwise false. / 若為預設按鈕傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsDefault() const noexcept -> bool { return m_isDefault; }

    /// <summary>
    /// Sets whether this button acts as the default accept button.
    /// 設定此按鈕是否為預設確認按鈕。
    /// </summary>
    /// <param name="isDefault">True for default accept button. / true 表示為預設確認按鈕。</param>
    auto SetIsDefault(bool isDefault) noexcept -> void { m_isDefault = isDefault; }

    /// <summary>
    /// Checks whether this button acts as the default cancel button (triggered by Esc).
    /// 檢查此按鈕是否為預設取消按鈕 (按 Esc 自動觸發)。
    /// </summary>
    /// <returns>True if cancel button, otherwise false. / 若為取消按鈕傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsCancel() const noexcept -> bool { return m_isCancel; }

    /// <summary>
    /// Sets whether this button acts as the default cancel button.
    /// 設定此按鈕是否為預設取消按鈕。
    /// </summary>
    /// <param name="isCancel">True for cancel button. / true 表示為取消按鈕。</param>
    auto SetIsCancel(bool isCancel) noexcept -> void { m_isCancel = isCancel; }

    /// <summary>
    /// Gets the DialogResult code associated with clicking this button.
    /// 取得點擊此按鈕時所設定之對話框結果代碼 (DialogResult)。
    /// </summary>
    /// <returns>DialogResult enum value. / 對話框結果列舉值。</returns>
    COMPAT_NODISCARD auto GetDialogResult() const noexcept -> app::DialogResult { return m_dialogResult; }

    /// <summary>
    /// Sets the DialogResult code returned when this button is clicked.
    /// 設定點擊此按鈕時所關聯之對話框結果代碼。
    /// </summary>
    /// <param name="result">DialogResult enum value. / 對話框結果列舉值。</param>
    auto SetDialogResult(app::DialogResult result) noexcept -> void { m_dialogResult = result; }

    /// <summary>
    /// Registers a click event handler receiving a Button reference.
    /// 註冊按鈕點擊事件處理常式 (攜帶按鈕引用)。
    /// </summary>
    /// <param name="handler">Click event callback. / 事件回呼常式。</param>
    auto OnClick(ClickEventHandler handler) -> void;

    /// <summary>
    /// Registers a parameterless click event handler.
    /// 註冊無參數按鈕點擊事件處理常式。
    /// </summary>
    /// <param name="handler">Click event callback. / 事件回呼常式。</param>
    auto OnClick(std::function<void()> handler) -> void;

    /// <summary>
    /// Binds an MVVM ICommand to the button.
    /// 綁定 MVVM 命令 (ICommand) 至按鈕。
    /// </summary>
    /// <param name="command">Command instance smart pointer; must not be nullptr. / 命令實例智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when command is nullptr. / 當 command 為 nullptr 時擲出。</exception>
    auto SetCommand(std::shared_ptr<mvvm::ICommand> command) -> void;

    /// <summary>
    /// Gets the currently bound MVVM ICommand pointer.
    /// 取得當前繫結之 MVVM 命令實例指標。
    /// </summary>
    /// <returns>ICommand pointer, or nullptr if unbound. / ICommand 實例指標，若未繫結則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetCommand() const noexcept -> std::shared_ptr<mvvm::ICommand> { return m_command; }

    /// <summary>
    /// Gets the horizontal alignment of the button's inner content.
    /// 取得按鈕內容之水平對齊方式。
    /// </summary>
    /// <returns>HorizontalAlignment enum value. / HorizontalAlignment 水平對齊列舉。</returns>
    COMPAT_NODISCARD auto GetHorizontalContentAlignment() const noexcept -> layout::HorizontalAlignment {
        return m_horizontalContentAlignment;
    }

    /// <summary>
    /// Sets the horizontal alignment of the button's inner content.
    /// 設定按鈕內容之水平對齊方式。
    /// </summary>
    /// <param name="alignment">HorizontalAlignment enum value. / HorizontalAlignment 水平對齊列舉。</param>
    auto SetHorizontalContentAlignment(layout::HorizontalAlignment alignment) -> void;

    /// <summary>
    /// Gets the vertical alignment of the button's inner content.
    /// 取得按鈕內容之垂直對齊方式。
    /// </summary>
    /// <returns>VerticalAlignment enum value. / VerticalAlignment 垂直對齊列舉。</returns>
    COMPAT_NODISCARD auto GetVerticalContentAlignment() const noexcept -> layout::VerticalAlignment {
        return m_verticalContentAlignment;
    }

    /// <summary>
    /// Sets the vertical alignment of the button's inner content.
    /// 設定按鈕內容之垂直對齊方式。
    /// </summary>
    /// <param name="alignment">VerticalAlignment enum value. / VerticalAlignment 垂直對齊列舉。</param>
    auto SetVerticalContentAlignment(layout::VerticalAlignment alignment) -> void;

    /// <summary>
    /// Arranges the content element inside the padded area according to content alignment.
    /// 覆寫排版排列階段，將內容元件依對齊方式排列於按鈕內部內距區域。
    /// </summary>
    /// <param name="finalSize">Final allocated size for this button. / 配置給按鈕之最終尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the button visual appearance and interactive state feedback.
    /// 繪製按鈕視覺外觀與當前互動狀態效果。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the button.
    /// 套用主題規格代幣至按鈕。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 欲套用之 Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

protected:
    /// <summary>
    /// Raises the Click routed event, executes the bound command, and propagates DialogResult.
    /// 觸發 Click 路由事件並執行繫結命令。
    /// </summary>
    auto RaiseClick() -> void;

    /// <summary>
    /// Updates effective background and border colors based on Hover/Pressed/Enabled states.
    /// 依據當前 Hover/Pressed/Enabled 狀態更新實際呈現之背景與外框色彩。
    /// </summary>
    auto UpdateEffectiveColors() -> void;

    // Interactive state and dialog role flags / 互動狀態與對話框角色旗標
    bool        m_isPressed = false;
    bool        m_isHovered = false;
    bool        m_isDefault = false;
    bool        m_isCancel  = false;
    app::DialogResult m_dialogResult = app::DialogResult::None;
    layout::HorizontalAlignment m_horizontalContentAlignment = layout::HorizontalAlignment::Center;
    layout::VerticalAlignment   m_verticalContentAlignment   = layout::VerticalAlignment::Center;
    std::shared_ptr<mvvm::ICommand> m_command;

    // State-dependent background and border colors / 各互動狀態之背景與邊框色彩
    core::Color m_normalBackground{ 45, 52, 70, 255 };
    core::Color m_hoverBackground{ 60, 75, 105, 255 };
    core::Color m_pressedBackground{ 32, 40, 58, 255 };
    core::Color m_disabledBackground{ 35, 38, 45, 255 };

    core::Color m_normalBorder{ 70, 80, 100, 255 };
    // Neon blue focus border / 獲焦時藍色霓虹框
    core::Color m_focusBorder{ 0, 160, 255, 255 };
};

} // namespace controls
} // namespace cppui
