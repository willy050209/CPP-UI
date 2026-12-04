// filepath: src/dialogs/Win32DialogService.hpp
/**
 * @file Win32DialogService.hpp
 * @brief Declares the Win32 native COM dialog service interface.
 *        定義 Win32 原生 COM 對話框服務介面。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/FormEventArgs.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace cppui {
namespace app {
class Form;
} // namespace app

namespace dialogs {

/// <summary>
/// Win32 native COM dialog service encapsulating IFileOpenDialog, IFileSaveDialog, and MessageBoxW.
/// Win32 原生 COM 對話框服務類別 (Win32DialogService)，封裝 IFileOpenDialog、IFileSaveDialog 與 MessageBoxW 原生呼叫。
/// </summary>
class Win32DialogService {
public:
    /// <summary>
    /// Checks whether the current platform and environment support native Win32 dialogs.
    /// 檢查當前平台與環境是否支援原生 Win32 對話框。
    /// </summary>
    /// <returns>True if supported; otherwise false. / 若支援傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto IsAvailable() noexcept -> bool;

    /// <summary>
    /// Displays the native Windows MessageBoxW dialog.
    /// 顯示原生 Windows MessageBox。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <param name="text">Message text string view. / 提示訊息文字視圖。</param>
    /// <param name="caption">Window caption string view. / 視窗標題文字視圖。</param>
    /// <param name="buttons">Button combination enumeration. / 按鈕組合列舉。</param>
    /// <param name="icon">Icon enumeration. / 圖示列舉。</param>
    /// <param name="defaultButton">Default focused button enumeration. / 預設焦點按鈕列舉。</param>
    /// <returns>Dialog operation result. / 對話框操作結果。</returns>
    static auto ShowMessageBox(
        std::shared_ptr<app::Form> owner,
        compat::string_view text,
        compat::string_view caption,
        MessageBoxButtons buttons,
        MessageBoxIcon icon,
        MessageBoxDefaultButton defaultButton) -> app::DialogResult;

    /// <summary>
    /// Displays the native Windows IFileOpenDialog COM dialog.
    /// 顯示原生 Windows IFileOpenDialog。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <param name="title">Dialog title string view. / 對話框標題文字視圖。</param>
    /// <param name="initialDir">Initial directory string view. / 起始目錄路徑視圖。</param>
    /// <param name="filter">File filter string view. / 檔案篩選字串視圖。</param>
    /// <param name="filterIndex">1-based initial filter index. / 1-based 初始篩選索引。</param>
    /// <param name="defaultExt">Default extension string view. / 預設副檔名字串視圖。</param>
    /// <param name="multiselect">Allow multiple file selection. / 是否允許多選。</param>
    /// <param name="checkFileExists">Verify selected file exists. / 是否檢查檔案必須存在。</param>
    /// <param name="checkPathExists">Verify selected path exists. / 是否檢查路徑必須存在。</param>
    /// <param name="outSelectedFile">Output primary selected file path. / 輸出主要選取檔案路徑。</param>
    /// <param name="outSelectedFiles">Output list of all selected file paths. / 輸出所有選取檔案路徑清單。</param>
    /// <returns>Dialog operation result. / 對話框操作結果。</returns>
    static auto ShowOpenFileDialog(
        std::shared_ptr<app::Form> owner,
        compat::string_view title,
        compat::string_view initialDir,
        compat::string_view filter,
        std::uint32_t filterIndex,
        compat::string_view defaultExt,
        bool multiselect,
        bool checkFileExists,
        bool checkPathExists,
        std::string& outSelectedFile,
        std::vector<std::string>& outSelectedFiles) -> app::DialogResult;

    /// <summary>
    /// Displays the native Windows IFileSaveDialog COM dialog.
    /// 顯示原生 Windows IFileSaveDialog。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <param name="title">Dialog title string view. / 對話框標題文字視圖。</param>
    /// <param name="initialDir">Initial directory string view. / 起始目錄路徑視圖。</param>
    /// <param name="fileName">Initial file name string view. / 初始檔案名稱視圖。</param>
    /// <param name="filter">File filter string view. / 檔案篩選字串視圖。</param>
    /// <param name="filterIndex">1-based initial filter index. / 1-based 初始篩選索引。</param>
    /// <param name="defaultExt">Default extension string view. / 預設副檔名字串視圖。</param>
    /// <param name="overwritePrompt">Prompt before overwriting an existing file. / 檔案存在時是否提示覆寫。</param>
    /// <param name="checkPathExists">Verify target directory exists. / 是否檢查路徑必須存在。</param>
    /// <param name="outSelectedFile">Output selected save file path. / 輸出選取之存檔路徑。</param>
    /// <returns>Dialog operation result. / 對話框操作結果。</returns>
    static auto ShowSaveFileDialog(
        std::shared_ptr<app::Form> owner,
        compat::string_view title,
        compat::string_view initialDir,
        compat::string_view fileName,
        compat::string_view filter,
        std::uint32_t filterIndex,
        compat::string_view defaultExt,
        bool overwritePrompt,
        bool checkPathExists,
        std::string& outSelectedFile) -> app::DialogResult;

    /// <summary>
    /// Displays the native Windows IFileOpenDialog configured with FOS_PICKFOLDERS.
    /// 顯示原生 Windows 資料夾選擇對話方塊 (IFileOpenDialog + FOS_PICKFOLDERS)。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <param name="title">Dialog title string view. / 對話框標題文字視圖。</param>
    /// <param name="initialDir">Initial directory string view. / 起始目錄路徑視圖。</param>
    /// <param name="checkPathExists">Verify selected folder exists. / 是否檢查資料夾必須存在。</param>
    /// <param name="outSelectedPath">Output selected folder path. / 輸出選取之資料夾路徑。</param>
    /// <returns>Dialog operation result. / 對話框操作結果。</returns>
    static auto ShowFolderBrowserDialog(
        std::shared_ptr<app::Form> owner,
        compat::string_view title,
        compat::string_view initialDir,
        bool checkPathExists,
        std::string& outSelectedPath) -> app::DialogResult;
};

} // namespace dialogs
} // namespace cppui
