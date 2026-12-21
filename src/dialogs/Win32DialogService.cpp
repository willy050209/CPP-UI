// filepath: src/dialogs/Win32DialogService.cpp
/**
 * @file Win32DialogService.cpp
 * @brief Implements the Win32 native COM dialog service (IFileOpenDialog, IFileSaveDialog, MessageBoxW).
 *        實作 Win32 原生 COM 對話框服務 (IFileOpenDialog, IFileSaveDialog, MessageBoxW)。
 */

#include "Win32DialogService.hpp"
#include "ui/app/Form.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include <cstddef>
#include <cstdint>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shobjidl.h>
#include <shlwapi.h>

namespace cppui {
namespace dialogs {

namespace {

// Thread-local Win32 OS API hook table (all nullptr in production) / 執行緒區域 Win32 API 掛鉤表 (正式環境全為 nullptr)
thread_local detail::Win32DialogHooks g_win32DialogHooks{};

// Calls hooked or real ::CoInitializeEx / 呼叫掛鉤或真實 ::CoInitializeEx
static auto CallCoInitializeEx(const std::uint32_t coInit) noexcept -> HRESULT {
    if (g_win32DialogHooks.coInitializeEx != nullptr) {
        return static_cast<HRESULT>(g_win32DialogHooks.coInitializeEx(nullptr, coInit));
    }
    return ::CoInitializeEx(nullptr, static_cast<DWORD>(coInit));
}

// Calls hooked or real ::CoUninitialize / 呼叫掛鉤或真實 ::CoUninitialize
static auto CallCoUninitialize() noexcept -> void {
    if (g_win32DialogHooks.coUninitialize != nullptr) {
        g_win32DialogHooks.coUninitialize();
        return;
    }
    ::CoUninitialize();
}

// Calls hooked or real ::CoCreateInstance / 呼叫掛鉤或真實 ::CoCreateInstance
static auto CallCoCreateInstance(const CLSID& clsid, const IID& iid, void** const ppv) noexcept -> HRESULT {
    if (g_win32DialogHooks.coCreateInstance != nullptr) {
        return static_cast<HRESULT>(
            g_win32DialogHooks.coCreateInstance(&clsid, nullptr, static_cast<std::uint32_t>(CLSCTX_INPROC_SERVER), &iid, ppv));
    }
    return ::CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, iid, ppv);
}

// Calls hooked or real ::SHCreateItemFromParsingName / 呼叫掛鉤或真實 ::SHCreateItemFromParsingName
static auto CallSHCreateItemFromParsingName(const wchar_t* const pszPath, void** const ppv) noexcept -> HRESULT {
    if (g_win32DialogHooks.shCreateItemFromParsingName != nullptr) {
        return static_cast<HRESULT>(
            g_win32DialogHooks.shCreateItemFromParsingName(pszPath, nullptr, &IID_IShellItem, ppv));
    }
    return ::SHCreateItemFromParsingName(pszPath, nullptr, IID_IShellItem, ppv);
}

// Calls hooked or real ::CoTaskMemFree / 呼叫掛鉤或真實 ::CoTaskMemFree
static auto CallCoTaskMemFree(void* const pv) noexcept -> void {
    if (g_win32DialogHooks.coTaskMemFree != nullptr) {
        g_win32DialogHooks.coTaskMemFree(pv);
        return;
    }
    ::CoTaskMemFree(pv);
}

// Calls hooked or real ::MessageBoxW / 呼叫掛鉤或真實 ::MessageBoxW
static auto CallMessageBoxW(const HWND hwnd,
                            const wchar_t* const text,
                            const wchar_t* const caption,
                            const UINT type) noexcept -> std::int32_t {
    if (g_win32DialogHooks.messageBoxW != nullptr) {
        return g_win32DialogHooks.messageBoxW(hwnd, text, caption, static_cast<std::uint32_t>(type));
    }
    return static_cast<std::int32_t>(::MessageBoxW(hwnd, text, caption, type));
}

// Converts a UTF-8 string view to UTF-16 std::wstring / UTF-8 轉 Wide String
static auto Utf8ToWide(const compat::string_view utf8) -> std::wstring {
    if (utf8.empty()) {
        return std::wstring();
    }
    const std::int32_t len = static_cast<std::int32_t>(
        ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0));
    if (len <= 0) {
        return std::wstring();
    }
    std::wstring result(static_cast<std::size_t>(len), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &result[0], static_cast<int>(len));
    return result;
}

// Converts a null-terminated UTF-16 string to UTF-8 std::string / Wide String 轉 UTF-8
static auto WideToUtf8(const wchar_t* const wide) -> std::string {
    if (!wide || *wide == L'\0') {
        return std::string();
    }
    const std::int32_t len = static_cast<std::int32_t>(
        ::WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr));
    if (len <= 1) {
        return std::string();
    }
    std::string result(static_cast<std::size_t>(len - 1), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, wide, -1, &result[0], static_cast<int>(len - 1), nullptr, nullptr);
    return result;
}

/// <summary>
/// RAII guard for apartment-threaded COM initialization.
/// 單執行緒套間 COM 初始化之 RAII 守護結構。
/// </summary>
struct ScopedCom final {
    HRESULT hr = E_FAIL;
    ScopedCom() noexcept {
        hr = CallCoInitializeEx(static_cast<std::uint32_t>(COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
    }
    ~ScopedCom() {
        if (SUCCEEDED(hr)) {
            CallCoUninitialize();
        }
    }
};

// Extracts the native HWND from an optional owner Form / 從可選的擁有者表單擷取原生 HWND
static auto ExtractHwnd(const std::shared_ptr<app::Form>& owner) -> HWND {
    if (owner && owner->GetPlatformWindow()) {
        return static_cast<HWND>(owner->GetPlatformWindow()->GetNativeHandle());
    }
    return nullptr;
}

} // namespace

namespace detail {

ScopedWin32DialogHooks::ScopedWin32DialogHooks(const Win32DialogHooks& hooks) noexcept
    : m_previous(g_win32DialogHooks) {
    g_win32DialogHooks = hooks;
}

ScopedWin32DialogHooks::~ScopedWin32DialogHooks() {
    g_win32DialogHooks = m_previous;
}

} // namespace detail

auto Win32DialogService::IsAvailable() noexcept -> bool {
    if (g_win32DialogHooks.isAvailable != nullptr) {
        return g_win32DialogHooks.isAvailable();
    }
    return true;
}

auto Win32DialogService::ShowMessageBox(
    std::shared_ptr<app::Form> owner,
    const compat::string_view text,
    const compat::string_view caption,
    const MessageBoxButtons buttons,
    const MessageBoxIcon icon,
    const MessageBoxDefaultButton defaultButton) -> app::DialogResult {

    const std::wstring wText = Utf8ToWide(text);
    const std::wstring wCaption = Utf8ToWide(caption.empty() ? "訊息" : caption);

    UINT uType = 0;

    // Map button flags / 按鈕對應
    switch (buttons) {
    case MessageBoxButtons::OK:
        uType |= MB_OK;
        break;
    case MessageBoxButtons::OKCancel:
        uType |= MB_OKCANCEL;
        break;
    case MessageBoxButtons::YesNo:
        uType |= MB_YESNO;
        break;
    case MessageBoxButtons::YesNoCancel:
        uType |= MB_YESNOCANCEL;
        break;
    case MessageBoxButtons::RetryCancel:
        uType |= MB_RETRYCANCEL;
        break;
    case MessageBoxButtons::AbortRetryIgnore:
        uType |= MB_ABORTRETRYIGNORE;
        break;
    }

    // Map icon flags / 圖示對應
    switch (icon) {
    case MessageBoxIcon::Information:
        uType |= MB_ICONINFORMATION;
        break;
    case MessageBoxIcon::Warning:
        uType |= MB_ICONWARNING;
        break;
    case MessageBoxIcon::Error:
        uType |= MB_ICONERROR;
        break;
    case MessageBoxIcon::Question:
        uType |= MB_ICONQUESTION;
        break;
    case MessageBoxIcon::None:
    default:
        break;
    }

    // Map default button flags / 預設按鈕對應
    switch (defaultButton) {
    case MessageBoxDefaultButton::Button1:
        uType |= MB_DEFBUTTON1;
        break;
    case MessageBoxDefaultButton::Button2:
        uType |= MB_DEFBUTTON2;
        break;
    case MessageBoxDefaultButton::Button3:
        uType |= MB_DEFBUTTON3;
        break;
    }

    const HWND hwnd = ExtractHwnd(owner);
    const std::int32_t ret = CallMessageBoxW(hwnd, wText.c_str(), wCaption.c_str(), uType);

    switch (ret) {
    case IDOK:     return app::DialogResult::OK;
    case IDCANCEL: return app::DialogResult::Cancel;
    case IDYES:    return app::DialogResult::Yes;
    case IDNO:     return app::DialogResult::No;
    case IDRETRY:  return app::DialogResult::Retry;
    case IDABORT:  return app::DialogResult::Abort;
    case IDIGNORE: return app::DialogResult::Ignore;
    default:       return app::DialogResult::None;
    }
}

auto Win32DialogService::ShowOpenFileDialog(
    std::shared_ptr<app::Form> owner,
    const compat::string_view title,
    const compat::string_view initialDir,
    const compat::string_view filter,
    const std::uint32_t filterIndex,
    const compat::string_view defaultExt,
    const bool multiselect,
    const bool checkFileExists,
    const bool checkPathExists,
    std::string& outSelectedFile,
    std::vector<std::string>& outSelectedFiles) -> app::DialogResult {

    const ScopedCom com;
    void* rawFileOpen{};
    HRESULT hr = CallCoCreateInstance(CLSID_FileOpenDialog, IID_IFileOpenDialog, &rawFileOpen);
    auto* const pFileOpen = static_cast<IFileOpenDialog*>(rawFileOpen);
    if (FAILED(hr) || !pFileOpen) {
        return app::DialogResult::Cancel;
    }

    // Configure option flags / 設定選項旗標
    FILEOPENDIALOGOPTIONS opt = 0;
    pFileOpen->GetOptions(&opt);
    opt |= FOS_FORCEFILESYSTEM;
    if (checkFileExists) {
        opt |= FOS_FILEMUSTEXIST;
    }
    if (checkPathExists) {
        opt |= FOS_PATHMUSTEXIST;
    }
    if (multiselect) {
        opt |= FOS_ALLOWMULTISELECT;
    }
    pFileOpen->SetOptions(opt);

    // Dialog title / 標題
    if (!title.empty()) {
        const std::wstring wTitle = Utf8ToWide(title);
        pFileOpen->SetTitle(wTitle.c_str());
    }

    // Default extension / 預設副檔名
    if (!defaultExt.empty()) {
        const std::wstring wExt = Utf8ToWide(defaultExt);
        if (!wExt.empty() && wExt[0] == L'.') {
            pFileOpen->SetDefaultExtension(wExt.c_str() + 1);
        } else {
            pFileOpen->SetDefaultExtension(wExt.c_str());
        }
    }

    // Initial folder (use explicit IID_IShellItem to avoid Clang __uuidof extension token warning)
    // 起始目錄 (顯式使用 IID_IShellItem 以避免 Clang __uuidof 語言擴充警告)
    if (!initialDir.empty()) {
        const std::wstring wDir = Utf8ToWide(initialDir);
        void* rawFolder{};
        if (SUCCEEDED(CallSHCreateItemFromParsingName(wDir.c_str(), &rawFolder)) && rawFolder != nullptr) {
            auto* const pFolder = static_cast<IShellItem*>(rawFolder);
            pFileOpen->SetFolder(pFolder);
            pFolder->Release();
        }
    }

    // Build COMDLG_FILTERSPEC array / 解析篩選器規格
    const auto filterItems = DialogUtilities::ParseFilterString(filter);
    std::vector<std::wstring> nameHolders;
    std::vector<std::wstring> specHolders;
    std::vector<COMDLG_FILTERSPEC> specs;

    nameHolders.reserve(filterItems.size());
    specHolders.reserve(filterItems.size());
    specs.reserve(filterItems.size());

    for (const auto& item : filterItems) {
        nameHolders.push_back(Utf8ToWide(item.description));
        std::string specCombined;
        for (std::size_t k = 0; k < item.patterns.size(); ++k) {
            if (k > 0) {
                specCombined.push_back(';');
            }
            specCombined.append(item.patterns[k]);
        }
        specHolders.push_back(Utf8ToWide(specCombined));

        COMDLG_FILTERSPEC fs{};
        fs.pszName = nameHolders.back().c_str();
        fs.pszSpec = specHolders.back().c_str();
        specs.push_back(fs);
    }

    if (!specs.empty()) {
        pFileOpen->SetFileTypes(static_cast<UINT>(specs.size()), specs.data());
        const UINT idx = (filterIndex > 0 && filterIndex <= specs.size()) ? static_cast<UINT>(filterIndex) : 1U;
        pFileOpen->SetFileTypeIndex(idx);
    }

    const HWND hwnd = ExtractHwnd(owner);
    hr = pFileOpen->Show(hwnd);

    if (SUCCEEDED(hr)) {
        outSelectedFiles.clear();
        if (multiselect) {
            IShellItemArray* pItems = nullptr;
            if (SUCCEEDED(pFileOpen->GetResults(&pItems))) {
                DWORD count = 0;
                pItems->GetCount(&count);
                for (DWORD i = 0; i < count; ++i) {
                    IShellItem* pItem = nullptr;
                    if (SUCCEEDED(pItems->GetItemAt(i, &pItem))) {
                        PWSTR pszPath = nullptr;
                        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath))) {
                            const std::string pathUtf8 = WideToUtf8(pszPath);
                            outSelectedFiles.push_back(pathUtf8);
                            CallCoTaskMemFree(pszPath);
                        }
                        pItem->Release();
                    }
                }
                pItems->Release();
            }
            if (!outSelectedFiles.empty()) {
                outSelectedFile = outSelectedFiles[0];
            }
        } else {
            IShellItem* pItem = nullptr;
            if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                PWSTR pszPath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath))) {
                    outSelectedFile = WideToUtf8(pszPath);
                    outSelectedFiles.push_back(outSelectedFile);
                    CallCoTaskMemFree(pszPath);
                }
                pItem->Release();
            }
        }
        pFileOpen->Release();
        return app::DialogResult::OK;
    }

    pFileOpen->Release();
    return app::DialogResult::Cancel;
}

auto Win32DialogService::ShowSaveFileDialog(
    std::shared_ptr<app::Form> owner,
    const compat::string_view title,
    const compat::string_view initialDir,
    const compat::string_view fileName,
    const compat::string_view filter,
    const std::uint32_t filterIndex,
    const compat::string_view defaultExt,
    const bool overwritePrompt,
    const bool checkPathExists,
    std::string& outSelectedFile) -> app::DialogResult {

    const ScopedCom com;
    void* rawFileSave{};
    HRESULT hr = CallCoCreateInstance(CLSID_FileSaveDialog, IID_IFileSaveDialog, &rawFileSave);
    auto* const pFileSave = static_cast<IFileSaveDialog*>(rawFileSave);
    if (FAILED(hr) || !pFileSave) {
        return app::DialogResult::Cancel;
    }

    // Configure save dialog options / 設定存檔選項旗標
    FILEOPENDIALOGOPTIONS opt = 0;
    pFileSave->GetOptions(&opt);
    opt |= FOS_FORCEFILESYSTEM;
    if (overwritePrompt) {
        opt |= FOS_OVERWRITEPROMPT;
    }
    if (checkPathExists) {
        opt |= FOS_PATHMUSTEXIST;
    }
    pFileSave->SetOptions(opt);

    if (!title.empty()) {
        const std::wstring wTitle = Utf8ToWide(title);
        pFileSave->SetTitle(wTitle.c_str());
    }

    if (!fileName.empty()) {
        const std::wstring wName = Utf8ToWide(fileName);
        pFileSave->SetFileName(wName.c_str());
    }

    if (!defaultExt.empty()) {
        const std::wstring wExt = Utf8ToWide(defaultExt);
        if (!wExt.empty() && wExt[0] == L'.') {
            pFileSave->SetDefaultExtension(wExt.c_str() + 1);
        } else {
            pFileSave->SetDefaultExtension(wExt.c_str());
        }
    }

    // Initial folder (use explicit IID_IShellItem to avoid Clang __uuidof extension token warning)
    // 起始目錄 (顯式使用 IID_IShellItem 以避免 Clang __uuidof 語言擴充警告)
    if (!initialDir.empty()) {
        const std::wstring wDir = Utf8ToWide(initialDir);
        void* rawFolder{};
        if (SUCCEEDED(CallSHCreateItemFromParsingName(wDir.c_str(), &rawFolder)) && rawFolder != nullptr) {
            auto* const pFolder = static_cast<IShellItem*>(rawFolder);
            pFileSave->SetFolder(pFolder);
            pFolder->Release();
        }
    }

    const auto filterItems = DialogUtilities::ParseFilterString(filter);
    std::vector<std::wstring> nameHolders;
    std::vector<std::wstring> specHolders;
    std::vector<COMDLG_FILTERSPEC> specs;

    nameHolders.reserve(filterItems.size());
    specHolders.reserve(filterItems.size());
    specs.reserve(filterItems.size());

    for (const auto& item : filterItems) {
        nameHolders.push_back(Utf8ToWide(item.description));
        std::string specCombined;
        for (std::size_t k = 0; k < item.patterns.size(); ++k) {
            if (k > 0) {
                specCombined.push_back(';');
            }
            specCombined.append(item.patterns[k]);
        }
        specHolders.push_back(Utf8ToWide(specCombined));

        COMDLG_FILTERSPEC fs{};
        fs.pszName = nameHolders.back().c_str();
        fs.pszSpec = specHolders.back().c_str();
        specs.push_back(fs);
    }

    if (!specs.empty()) {
        pFileSave->SetFileTypes(static_cast<UINT>(specs.size()), specs.data());
        const UINT idx = (filterIndex > 0 && filterIndex <= specs.size()) ? static_cast<UINT>(filterIndex) : 1U;
        pFileSave->SetFileTypeIndex(idx);
    }

    const HWND hwnd = ExtractHwnd(owner);
    hr = pFileSave->Show(hwnd);

    if (SUCCEEDED(hr)) {
        IShellItem* pItem = nullptr;
        if (SUCCEEDED(pFileSave->GetResult(&pItem))) {
            PWSTR pszPath = nullptr;
            if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath))) {
                outSelectedFile = WideToUtf8(pszPath);
                CallCoTaskMemFree(pszPath);
            }
            pItem->Release();
        }
        pFileSave->Release();
        return app::DialogResult::OK;
    }

    pFileSave->Release();
    return app::DialogResult::Cancel;
}

auto Win32DialogService::ShowFolderBrowserDialog(
    std::shared_ptr<app::Form> owner,
    const compat::string_view title,
    const compat::string_view initialDir,
    const bool checkPathExists,
    std::string& outSelectedPath) -> app::DialogResult {

    const ScopedCom com;
    void* rawFolderDlg{};
    HRESULT hr = CallCoCreateInstance(CLSID_FileOpenDialog, IID_IFileOpenDialog, &rawFolderDlg);
    auto* const pFolderDlg = static_cast<IFileOpenDialog*>(rawFolderDlg);
    if (FAILED(hr) || !pFolderDlg) {
        return app::DialogResult::Cancel;
    }

    FILEOPENDIALOGOPTIONS opt = 0;
    pFolderDlg->GetOptions(&opt);
    opt |= FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM;
    if (checkPathExists) {
        opt |= FOS_PATHMUSTEXIST;
    }
    pFolderDlg->SetOptions(opt);

    if (!title.empty()) {
        const std::wstring wTitle = Utf8ToWide(title);
        pFolderDlg->SetTitle(wTitle.c_str());
    }

    if (!initialDir.empty()) {
        const std::wstring wDir = Utf8ToWide(initialDir);
        void* rawFolder{};
        if (SUCCEEDED(CallSHCreateItemFromParsingName(wDir.c_str(), &rawFolder)) && rawFolder != nullptr) {
            auto* const pFolder = static_cast<IShellItem*>(rawFolder);
            pFolderDlg->SetFolder(pFolder);
            pFolder->Release();
        }
    }

    const HWND hwnd = ExtractHwnd(owner);
    hr = pFolderDlg->Show(hwnd);

    if (SUCCEEDED(hr)) {
        IShellItem* pItem = nullptr;
        if (SUCCEEDED(pFolderDlg->GetResult(&pItem))) {
            PWSTR pszPath = nullptr;
            if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath))) {
                outSelectedPath = WideToUtf8(pszPath);
                CallCoTaskMemFree(pszPath);
            }
            pItem->Release();
        }
        pFolderDlg->Release();
        return app::DialogResult::OK;
    }

    pFolderDlg->Release();
    return app::DialogResult::Cancel;
}

} // namespace dialogs
} // namespace cppui

#else // !defined(_WIN32)

namespace cppui {
namespace dialogs {

auto Win32DialogService::IsAvailable() noexcept -> bool {
    return false;
}

auto Win32DialogService::ShowMessageBox(
    std::shared_ptr<app::Form>,
    const compat::string_view,
    const compat::string_view,
    const MessageBoxButtons,
    const MessageBoxIcon,
    const MessageBoxDefaultButton) -> app::DialogResult {
    return app::DialogResult::None;
}

auto Win32DialogService::ShowOpenFileDialog(
    std::shared_ptr<app::Form>,
    const compat::string_view,
    const compat::string_view,
    const compat::string_view,
    const std::uint32_t,
    const compat::string_view,
    const bool,
    const bool,
    const bool,
    std::string&,
    std::vector<std::string>&) -> app::DialogResult {
    return app::DialogResult::None;
}

auto Win32DialogService::ShowSaveFileDialog(
    std::shared_ptr<app::Form>,
    const compat::string_view,
    const compat::string_view,
    const compat::string_view,
    const compat::string_view,
    const std::uint32_t,
    const compat::string_view,
    const bool,
    const bool,
    std::string&) -> app::DialogResult {
    return app::DialogResult::None;
}

auto Win32DialogService::ShowFolderBrowserDialog(
    std::shared_ptr<app::Form>,
    const compat::string_view,
    const compat::string_view,
    const bool,
    std::string&) -> app::DialogResult {
    return app::DialogResult::None;
}

} // namespace dialogs
} // namespace cppui

#endif // defined(_WIN32)
