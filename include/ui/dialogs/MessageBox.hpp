// filepath: include/ui/dialogs/MessageBox.hpp
/**
 * @file MessageBox.hpp
 * @brief Declares the modal MessageBox facade API and static Show overloads.
 *        定義模態訊息對話方塊 (MessageBox) 外觀 API 與靜態呼叫方法。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/FormEventArgs.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include <memory>

namespace cppui {
namespace app {
class Form;
} // namespace app

namespace dialogs {

/// <summary>
/// Modal message box facade (MessageBox) providing standard informational, warning, error, and confirmation dialogs.
/// 模態訊息對話方塊 (MessageBox)，提供顯示提示訊息、警告、錯誤與使用者確認等標準互動對話框功能。
/// </summary>
class MessageBox {
public:
    /// <summary>
    /// Displays a message box with the specified text (empty caption, single OK button).
    /// 顯示包含指定訊息文字之訊息方塊 (預設標題為空，單一 OK 按鈕)。
    /// </summary>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(compat::string_view text) -> app::DialogResult;

    /// <summary>
    /// Displays a message box with the specified text and caption (single OK button).
    /// 顯示包含指定訊息文字與標題之訊息方塊 (預設單一 OK 按鈕)。
    /// </summary>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(compat::string_view text, compat::string_view caption) -> app::DialogResult;

    /// <summary>
    /// Displays a message box with the specified text, caption, and button set.
    /// 顯示包含指定訊息、標題與指定按鈕組合之訊息方塊。
    /// </summary>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(compat::string_view text,
                     compat::string_view caption,
                     MessageBoxButtons buttons) -> app::DialogResult;

    /// <summary>
    /// Displays a message box with the specified text, caption, button set, and icon.
    /// 顯示包含指定訊息、標題、按鈕組合與圖示之訊息方塊。
    /// </summary>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <param name="icon">Icon enumeration value. / MessageBoxIcon 圖示列舉值。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(compat::string_view text,
                     compat::string_view caption,
                     MessageBoxButtons buttons,
                     MessageBoxIcon icon) -> app::DialogResult;

    /// <summary>
    /// Displays a message box with the specified text, caption, button set, icon, and default focused button.
    /// 顯示包含指定訊息、標題、按鈕組合、圖示與預設焦點按鈕之訊息方塊。
    /// </summary>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <param name="icon">Icon enumeration value. / MessageBoxIcon 圖示列舉值。</param>
    /// <param name="defaultButton">Default focused button enumeration value. / MessageBoxDefaultButton 預設按鈕列舉值。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(compat::string_view text,
                     compat::string_view caption,
                     MessageBoxButtons buttons,
                     MessageBoxIcon icon,
                     MessageBoxDefaultButton defaultButton) -> app::DialogResult;

    /// <summary>
    /// Displays a message box owned by the specified parent form.
    /// 顯示擁有指定主控表單之訊息方塊。
    /// </summary>
    /// <param name="owner">Owner form shared_ptr (may be nullptr). / 主控擁有者表單 shared_ptr (可為 nullptr)。</param>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <param name="icon">Icon enumeration value. / MessageBoxIcon 圖示列舉值。</param>
    /// <param name="defaultButton">Default focused button enumeration value. / MessageBoxDefaultButton 預設按鈕列舉值。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto Show(std::shared_ptr<app::Form> owner,
                     compat::string_view text,
                     compat::string_view caption = "",
                     MessageBoxButtons buttons = MessageBoxButtons::OK,
                     MessageBoxIcon icon = MessageBoxIcon::None,
                     MessageBoxDefaultButton defaultButton = MessageBoxDefaultButton::Button1) -> app::DialogResult;

    /// <summary>
    /// Displays a message box using an explicitly specified backend mode for this call.
    /// 針對特定呼叫明確指定後端模式之完整簽章方法。
    /// </summary>
    /// <param name="mode">Backend mode (Auto, Native, BuiltIn). / 指定之後端模式 (Auto, Native, BuiltIn)。</param>
    /// <param name="owner">Owner form shared_ptr (may be nullptr). / 主控擁有者表單 shared_ptr (可為 nullptr)。</param>
    /// <param name="text">Message text string view. / 欲顯示之提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration value. / MessageBoxButtons 按鈕組合列舉值。</param>
    /// <param name="icon">Icon enumeration value. / MessageBoxIcon 圖示列舉值。</param>
    /// <param name="defaultButton">Default focused button enumeration value. / MessageBoxDefaultButton 預設按鈕列舉值。</param>
    /// <returns>User action DialogResult. / 使用者操作之 DialogResult 結果。</returns>
    static auto ShowWithMode(DialogBackendMode mode,
                             std::shared_ptr<app::Form> owner,
                             compat::string_view text,
                             compat::string_view caption = "",
                             MessageBoxButtons buttons = MessageBoxButtons::OK,
                             MessageBoxIcon icon = MessageBoxIcon::None,
                             MessageBoxDefaultButton defaultButton = MessageBoxDefaultButton::Button1) -> app::DialogResult;

    /// <summary>
    /// Sets the default backend mode used by MessageBox.
    /// 設定 MessageBox 預設使用之後端模式。
    /// </summary>
    /// <param name="mode">DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</param>
    static auto SetBackendMode(DialogBackendMode mode) noexcept -> void;

    /// <summary>
    /// Gets the default backend mode used by MessageBox.
    /// 取得 MessageBox 預設使用之後端模式。
    /// </summary>
    /// <returns>DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</returns>
    COMPAT_NODISCARD static auto GetBackendMode() noexcept -> DialogBackendMode;
};

} // namespace dialogs
} // namespace cppui
