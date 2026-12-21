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

namespace detail {

#if defined(_WIN32)
/// <summary>
/// Internal Win32 OS API hook table for deterministic headless testing of Win32DialogService.
/// When any callback pointer is nullptr, the real Win32/COM API is invoked directly.
/// 供單元測試確定性無頭驗證 Win32DialogService 之內部 Win32 API 掛鉤表。
/// 當任何回呼指標為 nullptr 時，直接呼叫真實 Win32/COM 原生 API。
/// </summary>
struct Win32DialogHooks {
    using IsAvailableFn = auto (*)() noexcept -> bool;
    using CoInitializeExFn = auto (*)(void* reserved, std::uint32_t coInit) noexcept -> std::int32_t;
    using CoUninitializeFn = auto (*)() noexcept -> void;
    using CoCreateInstanceFn = auto (*)(const void* rclsid,
                                        void* pUnkOuter,
                                        std::uint32_t dwClsContext,
                                        const void* riid,
                                        void** ppv) noexcept -> std::int32_t;
    using SHCreateItemFromParsingNameFn = auto (*)(const wchar_t* pszPath,
                                                   void* pbc,
                                                   const void* riid,
                                                   void** ppv) noexcept -> std::int32_t;
    using CoTaskMemFreeFn = auto (*)(void* pv) noexcept -> void;
    using MessageBoxWFn = auto (*)(void* hwnd,
                                   const wchar_t* text,
                                   const wchar_t* caption,
                                   std::uint32_t type) noexcept -> std::int32_t;

    // Optional override for Win32DialogService::IsAvailable / 可選之 IsAvailable 覆寫掛鉤
    IsAvailableFn isAvailable = nullptr;
    // Optional override for ::CoInitializeEx / 可選之 CoInitializeEx 覆寫掛鉤
    CoInitializeExFn coInitializeEx = nullptr;
    // Optional override for ::CoUninitialize / 可選之 CoUninitialize 覆寫掛鉤
    CoUninitializeFn coUninitialize = nullptr;
    // Optional override for ::CoCreateInstance / 可選之 CoCreateInstance 覆寫掛鉤
    CoCreateInstanceFn coCreateInstance = nullptr;
    // Optional override for ::SHCreateItemFromParsingName / 可選之 SHCreateItemFromParsingName 覆寫掛鉤
    SHCreateItemFromParsingNameFn shCreateItemFromParsingName = nullptr;
    // Optional override for ::CoTaskMemFree / 可選之 CoTaskMemFree 覆寫掛鉤
    CoTaskMemFreeFn coTaskMemFree = nullptr;
    // Optional override for ::MessageBoxW / 可選之 MessageBoxW 覆寫掛鉤
    MessageBoxWFn messageBoxW = nullptr;
};

/// <summary>
/// RAII scope guard that installs Win32DialogHooks for the current thread and restores the previous hooks on exit.
/// 在當前執行緒暫時安裝 Win32DialogHooks 並於離開作用域時自動還原先前掛鉤之 RAII 守護類別。
/// </summary>
class ScopedWin32DialogHooks final {
public:
    /// <summary>
    /// Installs the given hook table for the lifetime of this guard.
    /// 安裝指定之掛鉤表直至本守護物件解構。
    /// </summary>
    /// <param name="hooks">Hook table to activate on the current thread. / 要於當前執行緒啟用之掛鉤表。</param>
    explicit ScopedWin32DialogHooks(const Win32DialogHooks& hooks) noexcept;

    /// <summary>
    /// Restores the previously active hook table.
    /// 還原先前啟用之掛鉤表。
    /// </summary>
    ~ScopedWin32DialogHooks();

    ScopedWin32DialogHooks(const ScopedWin32DialogHooks&) = delete;
    auto operator=(const ScopedWin32DialogHooks&) -> ScopedWin32DialogHooks& = delete;
    ScopedWin32DialogHooks(ScopedWin32DialogHooks&&) = delete;
    auto operator=(ScopedWin32DialogHooks&&) -> ScopedWin32DialogHooks& = delete;

private:
    // Saved hook table restored upon destruction / 解構時還原的先前掛鉤表
    Win32DialogHooks m_previous;
};
#endif // defined(_WIN32)

} // namespace detail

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
