// filepath: include/ui/dialogs/SaveFileDialog.hpp
/**
 * @file SaveFileDialog.hpp
 * @brief Declares the SaveFileDialog interface and properties for selecting a save file path.
 *        定義儲存檔案對話方塊 (SaveFileDialog) 介面與屬性。
 */

#pragma once

#include "ui/dialogs/FileDialog.hpp"

namespace cppui {
namespace dialogs {

/// <summary>
/// Save file dialog supporting overwrite prompt, create prompt, automatic default extension completion, and dual-backend dispatch.
/// 儲存檔案對話方塊 (SaveFileDialog)，支援覆寫提示、新建提示、預設副檔名自動補齊與雙後端派送。
/// </summary>
class SaveFileDialog : public FileDialog {
public:
    /// <summary>
    /// Constructs a SaveFileDialog with default properties.
    /// 建構具備預設屬性之 SaveFileDialog 實例。
    /// </summary>
    SaveFileDialog();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~SaveFileDialog() override = default;

    /// <summary>
    /// Gets whether an overwrite prompt is shown when the target file already exists.
    /// 取得若檔案已存在時是否顯示覆寫提示訊息。
    /// </summary>
    /// <returns>True if overwrite prompt is enabled. / 若啟用覆寫提示傳回 true。</returns>
    COMPAT_NODISCARD auto GetOverwritePrompt() const noexcept -> bool { return m_overwritePrompt; }

    /// <summary>
    /// Sets whether an overwrite prompt is shown when the target file already exists.
    /// 設定若檔案已存在時是否顯示覆寫提示訊息。
    /// </summary>
    /// <param name="prompt">True to prompt for confirmation, false to overwrite directly. / true 提示確認，false 直接覆寫。</param>
    auto SetOverwritePrompt(bool prompt) noexcept -> void { m_overwritePrompt = prompt; }

    /// <summary>
    /// Gets whether a confirmation prompt is shown when creating a non-existent file.
    /// 取得若檔案不存在時是否提示建立新檔案。
    /// </summary>
    /// <returns>True if create prompt is enabled. / 若啟用新建提示傳回 true。</returns>
    COMPAT_NODISCARD auto GetCreatePrompt() const noexcept -> bool { return m_createPrompt; }

    /// <summary>
    /// Sets whether a confirmation prompt is shown when creating a non-existent file.
    /// 設定若檔案不存在時是否提示建立新檔案。
    /// </summary>
    /// <param name="prompt">True to prompt for confirmation, false otherwise. / true 提示確認，false 不提示。</param>
    auto SetCreatePrompt(bool prompt) noexcept -> void { m_createPrompt = prompt; }

    /// <summary>
    /// Displays the modal save file dialog.
    /// 顯示強制回應存檔對話框。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <returns>Dialog operation result. / 操作結果 DialogResult。</returns>
    auto ShowDialog(std::shared_ptr<app::Form> owner = nullptr) -> app::DialogResult override;

    /// <summary>
    /// Resets the dialog properties to default values.
    /// 重設對話框為預設值。
    /// </summary>
    auto Reset() -> void override;

private:
    // Prompt before overwriting an existing file / 覆寫已存在檔案前是否提示
    bool m_overwritePrompt = true;
    // Prompt before creating a new file / 建立新檔案前是否提示
    bool m_createPrompt = false;
};

} // namespace dialogs
} // namespace cppui
