// filepath: include/ui/dialogs/MessageBoxForm.hpp
/**
 * @file MessageBoxForm.hpp
 * @brief Declares the pure CPPUI themed modal message box form (MessageBoxForm).
 *        純 CPPUI 主題渲染之模態訊息對話方塊 (MessageBoxForm) 標頭檔。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include <memory>
#include <string>
#include <vector>

namespace cppui {
namespace controls {
class Button;
class TextBlock;
} // namespace controls

namespace layout {
class StackPanel;
} // namespace layout

namespace dialogs {

/// <summary>
/// Pure CPPUI themed modal message box form following ThemeManager colors with light/dark support and vector glyph icons.
/// 純 CPPUI 佈景主題模態訊息視窗 (MessageBoxForm)，遵循 ThemeManager 主題設定，具備深色/淺色模式切換與向量圖示。
/// </summary>
class MessageBoxForm : public app::Form {
public:
    /// <summary>
    /// Constructs a pure CPPUI message box form.
    /// 建構純 CPPUI 訊息方塊表單。
    /// </summary>
    /// <param name="text">Message text string view. / 提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <param name="icon">Icon enumeration value. / MessageBoxIcon 圖示列舉值。</param>
    /// <param name="defaultButton">Default focused button enumeration value. / MessageBoxDefaultButton 預設焦點按鈕。</param>
    MessageBoxForm(compat::string_view text,
                   compat::string_view caption,
                   MessageBoxButtons buttons = MessageBoxButtons::OK,
                   MessageBoxIcon icon = MessageBoxIcon::None,
                   MessageBoxDefaultButton defaultButton = MessageBoxDefaultButton::Button1);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~MessageBoxForm() override = default;

    /// <summary>
    /// Gets the displayed message text string view.
    /// 取得訊息文字字串視圖。
    /// </summary>
    /// <returns>Message text string view. / 訊息文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetMessageText() const noexcept -> compat::string_view { return m_messageText; }

    /// <summary>
    /// Gets the configured button combination.
    /// 取得按鈕組合選項。
    /// </summary>
    /// <returns>MessageBoxButtons enumeration value. / MessageBoxButtons 列舉值。</returns>
    COMPAT_NODISCARD auto GetButtons() const noexcept -> MessageBoxButtons { return m_buttons; }

    /// <summary>
    /// Gets the configured icon type.
    /// 取得圖示類型。
    /// </summary>
    /// <returns>MessageBoxIcon enumeration value. / MessageBoxIcon 列舉值。</returns>
    COMPAT_NODISCARD auto GetIcon() const noexcept -> MessageBoxIcon { return m_icon; }

    /// <summary>
    /// Programmatically simulates clicking a button (intended for unit tests and headless verification).
    /// 程式化模擬按鈕點擊 (主要用於單元測試與 Headless 驗證)。
    /// </summary>
    /// <param name="result">DialogResult value to simulate. / 欲模擬觸發之 DialogResult 結果。</param>
    auto SimulateButtonClick(app::DialogResult result) -> void;

protected:
    /// <summary>
    /// Form load lifecycle hook.
    /// 視窗初次載入生命週期回呼。
    /// </summary>
    auto OnLoad() -> void override;

    /// <summary>
    /// Applies theme color updates to the message box controls.
    /// 套用主題色彩變更。
    /// </summary>
    /// <param name="theme">Active theme instance. / 目標佈景主題實例。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Builds the message box UI widget hierarchy.
    /// 建構訊息方塊使用者介面元件階層。
    /// </summary>
    auto BuildUI() -> void;

    // Message content and configuration / 訊息內容與組態
    std::string m_messageText;
    std::string m_captionText;
    MessageBoxButtons m_buttons;
    MessageBoxIcon m_icon;
    MessageBoxDefaultButton m_defaultButton;

    // UI control references / UI 元件參照
    std::shared_ptr<controls::TextBlock> m_textBlock;
    std::vector<std::shared_ptr<controls::Button>> m_actionButtons;
};

} // namespace dialogs
} // namespace cppui
