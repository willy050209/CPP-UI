// filepath: include/ui/dialogs/FolderBrowserDialog.hpp
/**
 * @file FolderBrowserDialog.hpp
 * @brief Declares the FolderBrowserDialog interface and properties for selecting directories.
 *        定義資料夾瀏覽對話方塊 (FolderBrowserDialog) 介面與屬性。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/dialogs/FileDialog.hpp"
#include <memory>
#include <string>

namespace cppui {
namespace dialogs {

/// <summary>
/// Folder selection dialog supporting native Win32 IFileOpenDialog (FOS_PICKFOLDERS)
/// and pure CPPUI themed FileDialogForm fallback via dual-backend dispatch.
/// 資料夾選擇對話方塊 (FolderBrowserDialog)，支援 Win32 原生 IFileOpenDialog (FOS_PICKFOLDERS)
/// 與純 CPPUI 佈景主題視窗備援之雙後端派送機制。
/// </summary>
class FolderBrowserDialog : public CommonDialog {
public:
    /// <summary>
    /// Constructs a FolderBrowserDialog with default properties.
    /// 建構具備預設屬性之 FolderBrowserDialog 實例。
    /// </summary>
    FolderBrowserDialog();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~FolderBrowserDialog() override = default;

    /// <summary>
    /// Gets the dialog title string view.
    /// 取得對話框標題字串視圖。
    /// </summary>
    /// <returns>Title string view. / 標題字串視圖。</returns>
    COMPAT_NODISCARD auto GetTitle() const noexcept -> compat::string_view { return m_title; }

    /// <summary>
    /// Sets the dialog title.
    /// 設定對話框標題。
    /// </summary>
    /// <param name="title">Title string view. / 標題文字視圖。</param>
    auto SetTitle(compat::string_view title) -> void;

    /// <summary>
    /// Gets the initial directory path string view.
    /// 取得初始目錄路徑字串視圖。
    /// </summary>
    /// <returns>Initial directory string view. / 初始目錄字串視圖。</returns>
    COMPAT_NODISCARD auto GetInitialDirectory() const noexcept -> compat::string_view { return m_initialDirectory; }

    /// <summary>
    /// Sets the initial directory path.
    /// 設定初始目錄路徑。
    /// </summary>
    /// <param name="dir">Directory path string view. / 目錄路徑文字視圖。</param>
    auto SetInitialDirectory(compat::string_view dir) -> void;

    /// <summary>
    /// Gets the selected folder path string view.
    /// 取得已選取之資料夾路徑字串視圖。
    /// </summary>
    /// <returns>Selected path string view. / 已選取路徑字串視圖。</returns>
    COMPAT_NODISCARD auto GetSelectedPath() const noexcept -> compat::string_view { return m_selectedPath; }

    /// <summary>
    /// Sets the initial or pre-selected folder path.
    /// 設定初始或預選資料夾路徑。
    /// </summary>
    /// <param name="path">Folder path string view. / 資料夾路徑文字視圖。</param>
    auto SetSelectedPath(compat::string_view path) -> void;

    /// <summary>
    /// Gets whether the dialog verifies that the selected directory exists.
    /// 取得是否檢查所選目錄必須存在。
    /// </summary>
    /// <returns>True if checked; otherwise false. / 若檢查傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetCheckPathExists() const noexcept -> bool { return m_checkPathExists; }

    /// <summary>
    /// Sets whether the dialog verifies that the selected directory exists.
    /// 設定是否檢查所選目錄必須存在。
    /// </summary>
    /// <param name="check">True to check, false to allow creating/non-existing paths. / true 檢查，false 不檢查。</param>
    auto SetCheckPathExists(bool check) noexcept -> void { m_checkPathExists = check; }

    /// <summary>
    /// Gets the dialog execution backend mode.
    /// 取得對話框後端模式。
    /// </summary>
    /// <returns>DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetBackendMode() const noexcept -> DialogBackendMode { return m_backendMode; }

    /// <summary>
    /// Sets the dialog execution backend mode.
    /// 設定對話框後端模式。
    /// </summary>
    /// <param name="mode">DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</param>
    auto SetBackendMode(DialogBackendMode mode) noexcept -> void { m_backendMode = mode; }

    /// <summary>
    /// Displays the modal folder selection dialog.
    /// 顯示強制回應資料夾選擇對話框。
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
    std::string m_title;
    std::string m_initialDirectory;
    std::string m_selectedPath;
    bool m_checkPathExists = true;
    DialogBackendMode m_backendMode = DialogBackendMode::Auto;
};

} // namespace dialogs
} // namespace cppui
