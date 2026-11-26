// filepath: include/ui/dialogs/FileDialog.hpp
/**
 * @file FileDialog.hpp
 * @brief Declares the abstract CommonDialog and FileDialog base classes with common file dialog properties.
 *        定義通用檔案對話框抽象基底類別 (FileDialog) 與共通屬性。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/FormEventArgs.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include <cstdint>
#include <memory>
#include <string>

namespace cppui {
namespace app {
class Form;
} // namespace app

namespace dialogs {

/// <summary>
/// Abstract base class for common modal dialogs (CommonDialog).
/// 通用對話框抽象基底類別 (CommonDialog)。
/// </summary>
class CommonDialog {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~CommonDialog() = default;

    /// <summary>
    /// Displays the dialog box modally.
    /// 以模態方式顯示對話方塊。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <returns>Dialog operation result. / 操作結果 DialogResult。</returns>
    virtual auto ShowDialog(std::shared_ptr<app::Form> owner = nullptr) -> app::DialogResult = 0;

    /// <summary>
    /// Resets all dialog properties to their default values.
    /// 重設對話框所有屬性為預設值。
    /// </summary>
    virtual auto Reset() -> void = 0;
};

/// <summary>
/// Common base class for file selection dialogs (FileDialog), encapsulating filter, initial directory, default extension, existence checks, and backend mode.
/// 檔案對話框通用基底類別 (FileDialog)，封裝篩選器、起始目錄、預設副檔名、檔案檢查與後端模式等通用屬性。
/// </summary>
class FileDialog : public CommonDialog {
public:
    /// <summary>
    /// Constructs a FileDialog with default properties.
    /// 建構具備預設屬性之 FileDialog 實例。
    /// </summary>
    FileDialog();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~FileDialog() override = default;

    // --- Property Accessors / 屬性存取介面 ---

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
    /// 取得初始目錄字串視圖。
    /// </summary>
    /// <returns>Initial directory string view. / 初始目錄字串視圖。</returns>
    COMPAT_NODISCARD auto GetInitialDirectory() const noexcept -> compat::string_view { return m_initialDirectory; }

    /// <summary>
    /// Sets the initial directory path.
    /// 設定初始目錄。
    /// </summary>
    /// <param name="dir">Directory path string view. / 目錄路徑文字視圖。</param>
    auto SetInitialDirectory(compat::string_view dir) -> void;

    /// <summary>
    /// Gets the selected file name or path string view.
    /// 取得選取之檔案名稱或路徑字串視圖。
    /// </summary>
    /// <returns>Selected file path string view. / 檔案路徑字串視圖。</returns>
    COMPAT_NODISCARD auto GetFileName() const noexcept -> compat::string_view { return m_fileName; }

    /// <summary>
    /// Sets the file name or initial file path.
    /// 設定檔案名稱或初始路徑。
    /// </summary>
    /// <param name="name">File name string view. / 檔案名稱文字視圖。</param>
    auto SetFileName(compat::string_view name) -> void;

    /// <summary>
    /// Gets the file filter string view.
    /// 取得檔案篩選字串視圖。
    /// </summary>
    /// <returns>Filter string view. / 篩選字串視圖。</returns>
    COMPAT_NODISCARD auto GetFilter() const noexcept -> compat::string_view { return m_filter; }

    /// <summary>
    /// Sets the file filter string (e.g. "Text Files (*.txt)|*.txt|All Files (*.*)|*.*").
    /// 設定檔案篩選字串 (例如 "Text Files (*.txt)|*.txt|All Files (*.*)|*.*")。
    /// </summary>
    /// <param name="filter">Filter format string view. / 篩選器格式字串視圖。</param>
    auto SetFilter(compat::string_view filter) -> void;

    /// <summary>
    /// Gets the currently selected 1-based filter index.
    /// 取得目前選定之篩選條件索引 (1-based)。
    /// </summary>
    /// <returns>1-based filter index. / 1-based 篩選索引。</returns>
    COMPAT_NODISCARD auto GetFilterIndex() const noexcept -> std::uint32_t { return m_filterIndex; }

    /// <summary>
    /// Sets the currently selected 1-based filter index (clamped to at least 1).
    /// 設定目前選定之篩選條件索引 (1-based)。
    /// </summary>
    /// <param name="index">1-based index value. / 1-based 索引數值。</param>
    auto SetFilterIndex(std::uint32_t index) noexcept -> void { m_filterIndex = (index == 0) ? 1 : index; }

    /// <summary>
    /// Gets the default file extension string view.
    /// 取得預設副檔名字串視圖。
    /// </summary>
    /// <returns>Default extension string view. / 預設副檔名字串視圖。</returns>
    COMPAT_NODISCARD auto GetDefaultExt() const noexcept -> compat::string_view { return m_defaultExt; }

    /// <summary>
    /// Sets the default file extension.
    /// 設定預設副檔名。
    /// </summary>
    /// <param name="ext">Extension string view (with or without leading dot). / 副檔名字串視圖 (可包含或不包含開頭點號)。</param>
    auto SetDefaultExt(compat::string_view ext) -> void;

    /// <summary>
    /// Gets whether the dialog verifies that the specified file exists.
    /// 取得是否檢查檔案必須存在。
    /// </summary>
    /// <returns>True if checked; otherwise false. / 若檢查傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetCheckFileExists() const noexcept -> bool { return m_checkFileExists; }

    /// <summary>
    /// Sets whether the dialog verifies that the specified file exists.
    /// 設定是否檢查檔案必須存在。
    /// </summary>
    /// <param name="check">True to check, false to skip. / true 檢查，false 略過。</param>
    auto SetCheckFileExists(bool check) noexcept -> void { m_checkFileExists = check; }

    /// <summary>
    /// Gets whether the dialog verifies that the specified path exists.
    /// 取得是否檢查路徑必須存在。
    /// </summary>
    /// <returns>True if checked; otherwise false. / 若檢查傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetCheckPathExists() const noexcept -> bool { return m_checkPathExists; }

    /// <summary>
    /// Sets whether the dialog verifies that the specified path exists.
    /// 設定是否檢查路徑必須存在。
    /// </summary>
    /// <param name="check">True to check, false to skip. / true 檢查，false 略過。</param>
    auto SetCheckPathExists(bool check) noexcept -> void { m_checkPathExists = check; }

    /// <summary>
    /// Gets whether the dialog restores the current working directory before closing.
    /// 取得關閉對話框時是否復原當前工作目錄。
    /// </summary>
    /// <returns>True if restored; otherwise false. / 若復原傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto GetRestoreDirectory() const noexcept -> bool { return m_restoreDirectory; }

    /// <summary>
    /// Sets whether the dialog restores the current working directory before closing.
    /// 設定關閉對話框時是否復原當前工作目錄。
    /// </summary>
    /// <param name="restore">True to restore, false otherwise. / true 復原，false 不復原。</param>
    auto SetRestoreDirectory(bool restore) noexcept -> void { m_restoreDirectory = restore; }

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
    /// Resets all dialog properties to their initial default values.
    /// 重設對話框為初始預設值。
    /// </summary>
    auto Reset() -> void override;

protected:
    // Dialog title / 對話框標題
    std::string m_title;
    // Initial browsing directory / 起始瀏覽目錄
    std::string m_initialDirectory;
    // Primary selected file path / 主要選取檔案路徑
    std::string m_fileName;
    // Filter specification string / 檔案篩選字串
    std::string m_filter;
    // 1-based selected filter index / 1-based 篩選條件索引
    std::uint32_t m_filterIndex = 1;
    // Default file extension / 預設副檔名
    std::string m_defaultExt;
    // Verify file existence flag / 檢查檔案存在旗標
    bool m_checkFileExists = false;
    // Verify path existence flag / 檢查路徑存在旗標
    bool m_checkPathExists = true;
    // Restore working directory flag / 復原工作目錄旗標
    bool m_restoreDirectory = false;
    // Backend dispatch mode / 後端派送模式
    DialogBackendMode m_backendMode = DialogBackendMode::Auto;
};

} // namespace dialogs
} // namespace cppui
