// filepath: include/ui/dialogs/FileDialogForm.hpp
/**
 * @file FileDialogForm.hpp
 * @brief Declares the pure CPPUI themed file selection dialog window (FileDialogForm).
 *        純 CPPUI 主題渲染之檔案選擇對話方塊視窗 (FileDialogForm) 標頭檔。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace cppui {
namespace controls {
class Button;
class TextBox;
class TextBlock;
class ScrollViewer;
} // namespace controls

namespace layout {
class StackPanel;
class Border;
} // namespace layout

namespace dialogs {

/// <summary>
/// Operating mode of FileDialogForm (Open, Save, or SelectFolder).
/// 檔案對話框操作類型 (Open、Save 或 SelectFolder)。
/// </summary>
enum class FileDialogFormMode : std::uint8_t {
    Open,
    Save,
    SelectFolder
};

/// <summary>
/// Pure CPPUI themed file selection window supporting directory browsing, wildcard filtering, theme switching, and programmatic test simulation.
/// 純 CPPUI 佈景主題檔案選擇視窗 (FileDialogForm)，實作目錄瀏覽、萬用字元過濾、深淺主題切換與程式化模擬介面。
/// </summary>
class FileDialogForm : public app::Form {
public:
    /// <summary>
    /// Constructs a pure CPPUI file selection form.
    /// 建構純 CPPUI 檔案選擇表單。
    /// </summary>
    /// <param name="mode">Operating mode (Open or Save). / FileDialogFormMode 操作模式 (Open 或 Save)。</param>
    /// <param name="title">Dialog title string view. / 對話框標題文字視圖。</param>
    /// <param name="initialDir">Initial directory path string view. / 起始目錄路徑文字視圖。</param>
    /// <param name="fileName">Initial file name string view. / 初始檔案名稱文字視圖。</param>
    /// <param name="filter">File filter string view. / 檔案篩選器字串視圖。</param>
    /// <param name="filterIndex">Initial 1-based filter index. / 初始篩選器 1-based 索引。</param>
    /// <param name="defaultExt">Default extension string view. / 預設副檔名字串視圖。</param>
    /// <param name="multiselect">Whether multi-selection is enabled. / 是否允許多選。</param>
    /// <param name="overwritePrompt">Whether to prompt before overwriting an existing file when saving. / 若為存檔且檔案存在時是否提示覆寫。</param>
    /// <param name="checkFileExists">Whether to verify file existence. / 是否檢查檔案必須存在。</param>
    /// <param name="checkPathExists">Whether to verify directory existence. / 是否檢查目錄路徑必須存在。</param>
    FileDialogForm(FileDialogFormMode mode,
                   compat::string_view title = "",
                   compat::string_view initialDir = "",
                   compat::string_view fileName = "",
                   compat::string_view filter = "",
                   std::uint32_t filterIndex = 1,
                   compat::string_view defaultExt = "",
                   bool multiselect = false,
                   bool overwritePrompt = true,
                   bool checkFileExists = false,
                   bool checkPathExists = true);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~FileDialogForm() override = default;

    /// <summary>
    /// Gets the primary selected file full path string view.
    /// 取得選取之主要檔案完整路徑字串視圖。
    /// </summary>
    /// <returns>Selected file path string view. / 選取檔案路徑字串視圖。</returns>
    COMPAT_NODISCARD auto GetSelectedFileName() const noexcept -> compat::string_view { return m_selectedFileName; }

    /// <summary>
    /// Gets a const reference to all selected file full paths.
    /// 取得選取之所有檔案完整路徑清單引用。
    /// </summary>
    /// <returns>Vector of selected file paths. / 選取檔案路徑清單。</returns>
    COMPAT_NODISCARD auto GetSelectedFileNames() const noexcept -> const std::vector<std::string>& { return m_selectedFileNames; }

    /// <summary>
    /// Gets the directory currently being browsed.
    /// 取得當前瀏覽之目錄路徑。
    /// </summary>
    /// <returns>Current directory path reference. / 當前目錄路徑引用。</returns>
    COMPAT_NODISCARD auto GetCurrentDirectory() const noexcept -> const compat::filesystem::path& { return m_currentDir; }

    /// <summary>
    /// Gets whether multi-selection is allowed.
    /// 取得是否允許多選。
    /// </summary>
    /// <returns>True if multi-selection is enabled. / 若允許多選傳回 true。</returns>
    COMPAT_NODISCARD auto GetMultiselect() const noexcept -> bool { return m_multiselect; }

    /// <summary>
    /// Gets whether directory path existence is verified.
    /// 取得是否檢查目錄路徑必須存在。
    /// </summary>
    /// <returns>True if path checking is enabled. / 若檢查目錄存在傳回 true。</returns>
    COMPAT_NODISCARD auto GetCheckPathExists() const noexcept -> bool { return m_checkPathExists; }

    /// <summary>
    /// Navigates to the specified directory and refreshes the item listing.
    /// 切換當前目錄並重新整理清單。
    /// </summary>
    /// <param name="path">Target directory path. / 欲切換之目錄路徑。</param>
    auto NavigateTo(const compat::filesystem::path& path) -> void;

    /// <summary>
    /// Reloads the file listing for the current directory.
    /// 重新載入當前目錄之檔案清單。
    /// </summary>
    auto RefreshDirectory() -> void;

    /// <summary>
    /// Programmatically sets the selected file name and simulates confirming the dialog (intended for unit tests and headless verification).
    /// 程式化設定選定檔案並模擬觸發確認動作 (主要用於單元測試與 Headless 驗證)。
    /// </summary>
    /// <param name="fileName">File name or path to select. / 欲選取之檔案名稱或路徑。</param>
    /// <returns>Resulting DialogResult. / 操作結果 DialogResult。</returns>
    auto SimulateConfirm(compat::string_view fileName) -> app::DialogResult;

    /// <summary>
    /// Programmatically simulates clicking Cancel.
    /// 程式化模擬點擊取消。
    /// </summary>
    auto SimulateCancel() -> void;

protected:
    /// <summary>
    /// Form load lifecycle hook.
    /// 表單載入生命週期掛鉤。
    /// </summary>
    auto OnLoad() -> void override;

    /// <summary>
    /// Applies theme color updates to dialog controls.
    /// 套用主題色彩變更。
    /// </summary>
    /// <param name="theme">Active theme instance. / 目標佈景主題實例。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Builds the dialog UI widget tree.
    /// 建構對話框使用者介面元件樹。
    /// </summary>
    auto BuildUI() -> void;

    /// <summary>
    /// Validates and commits the confirm action.
    /// 驗證並提交確認動作。
    /// </summary>
    auto OnConfirmAction() -> void;

    /// <summary>
    /// Populates directory and file buttons for the current directory.
    /// 填充目前目錄之資料夾與檔案按鈕清單。
    /// </summary>
    auto PopulateDirectoryItems() -> void;

    // Dialog mode and filesystem state / 對話框模式與檔案系統狀態
    FileDialogFormMode m_mode;
    compat::filesystem::path m_currentDir;
    std::string m_selectedFileName;
    std::vector<std::string> m_selectedFileNames;
    std::string m_defaultExt;
    bool m_multiselect = false;
    bool m_overwritePrompt = true;
    bool m_checkFileExists = false;
    bool m_checkPathExists = true;

    // Parsed filter list and active filter index / 已解析篩選器清單與目前索引
    std::vector<FileFilterItem> m_filterItems;
    std::size_t m_currentFilterIndex = 0;

    // UI control references / UI 元件參照
    std::shared_ptr<controls::TextBox> m_pathBox;
    std::shared_ptr<controls::TextBox> m_fileNameBox;
    std::shared_ptr<controls::ScrollViewer> m_scrollViewer;
    std::shared_ptr<layout::StackPanel> m_fileListPanel;
    std::shared_ptr<controls::Button> m_actionButton;
    std::shared_ptr<controls::Button> m_cancelButton;
    std::shared_ptr<controls::Button> m_upButton;
    std::shared_ptr<controls::Button> m_refreshButton;
    std::shared_ptr<controls::Button> m_filterButton;
};

} // namespace dialogs
} // namespace cppui
