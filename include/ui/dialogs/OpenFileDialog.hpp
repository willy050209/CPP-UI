// filepath: include/ui/dialogs/OpenFileDialog.hpp
/**
 * @file OpenFileDialog.hpp
 * @brief Declares the OpenFileDialog interface and properties for selecting files to open.
 *        定義開啟檔案對話方塊 (OpenFileDialog) 介面與屬性。
 */

#pragma once

#include "ui/dialogs/FileDialog.hpp"
#include <string>
#include <vector>

namespace cppui {
namespace dialogs {

/// <summary>
/// Open file dialog supporting single/multi-file selection, read-only option, file existence validation, and dual-backend dispatch.
/// 開啟檔案對話方塊 (OpenFileDialog)，支援單選或多選檔案、唯讀選項勾選、檔案存在性驗證與雙後端派送。
/// </summary>
class OpenFileDialog : public FileDialog {
public:
    /// <summary>
    /// Constructs an OpenFileDialog with default properties.
    /// 建構具備預設屬性之 OpenFileDialog 實例。
    /// </summary>
    OpenFileDialog();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~OpenFileDialog() override = default;

    /// <summary>
    /// Gets whether multiple file selection is allowed.
    /// 取得是否允許多選檔案。
    /// </summary>
    /// <returns>True if multi-selection is enabled. / 若允許多選傳回 true。</returns>
    COMPAT_NODISCARD auto GetMultiselect() const noexcept -> bool { return m_multiselect; }

    /// <summary>
    /// Sets whether multiple file selection is allowed.
    /// 設定是否允許多選檔案。
    /// </summary>
    /// <param name="multiselect">True to allow multi-selection, false for single selection. / true 允許多選，false 僅單選。</param>
    auto SetMultiselect(bool multiselect) noexcept -> void { m_multiselect = multiselect; }

    /// <summary>
    /// Gets the list of all selected file paths.
    /// 取得已選取之所有檔案路徑清單。
    /// </summary>
    /// <returns>Const reference to selected file paths vector. / 已選取檔案路徑清單之常數引用。</returns>
    COMPAT_NODISCARD auto GetFileNames() const noexcept -> const std::vector<std::string>& { return m_fileNames; }

    /// <summary>
    /// Gets whether the read-only checkbox is shown.
    /// 取得是否顯示「唯讀」核取方塊。
    /// </summary>
    /// <returns>True if shown; otherwise false. / 若顯示傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetShowReadOnly() const noexcept -> bool { return m_showReadOnly; }

    /// <summary>
    /// Sets whether the read-only checkbox is shown.
    /// 設定是否顯示「唯讀」核取方塊。
    /// </summary>
    /// <param name="show">True to show, false to hide. / true 顯示，false 隱藏。</param>
    auto SetShowReadOnly(bool show) noexcept -> void { m_showReadOnly = show; }

    /// <summary>
    /// Gets whether the read-only checkbox is checked.
    /// 取得「唯讀」核取方塊是否被勾選。
    /// </summary>
    /// <returns>True if checked; otherwise false. / 若勾選傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetReadOnlyChecked() const noexcept -> bool { return m_readOnlyChecked; }

    /// <summary>
    /// Sets whether the read-only checkbox is checked.
    /// 設定「唯讀」核取方塊勾選狀態。
    /// </summary>
    /// <param name="check">True to check, false to uncheck. / true 勾選，false 取消勾選。</param>
    auto SetReadOnlyChecked(bool check) noexcept -> void { m_readOnlyChecked = check; }

    /// <summary>
    /// Displays the modal open file dialog.
    /// 顯示強制回應開檔對話框。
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
    // Allow multiple selection flag / 允許多選旗標
    bool m_multiselect = false;
    // Show read-only checkbox flag / 顯示唯讀核取方塊旗標
    bool m_showReadOnly = false;
    // Read-only checkbox checked state / 唯讀核取方塊勾選狀態
    bool m_readOnlyChecked = false;
    // Selected file paths list / 已選取檔案路徑清單
    std::vector<std::string> m_fileNames;
};

} // namespace dialogs
} // namespace cppui
