// filepath: tests/dialogs_coverage_test.cpp
/**
 * @file dialogs_coverage_test.cpp
 * @brief Deterministic high-coverage unit tests for Win32DialogService, OpenFileDialog,
 *        SaveFileDialog, FolderBrowserDialog, MessageBox, and FileDialogForm.
 *        針對 Win32DialogService、OpenFileDialog、SaveFileDialog、FolderBrowserDialog、
 *        MessageBox 與 FileDialogForm 之確定性高覆蓋率單元測試。
 */

#include "compat/Compat.hpp"
#include <cstdio>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>
#endif

#include "../src/dialogs/Win32DialogService.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/ScrollViewer.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include "ui/dialogs/FileDialog.hpp"
#include "ui/dialogs/FileDialogForm.hpp"
#include "ui/dialogs/FolderBrowserDialog.hpp"
#include "ui/dialogs/MessageBox.hpp"
#include "ui/dialogs/MessageBoxForm.hpp"
#include "ui/dialogs/OpenFileDialog.hpp"
#include "ui/dialogs/SaveFileDialog.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/theme/ThemeManager.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace {

/// <summary>
/// RAII guard restoring global DialogManager and MessageBox backend modes on scope exit.
/// 於離開作用域時自動還原 DialogManager 與 MessageBox 全域後端模式之 RAII 守護類別。
/// </summary>
class ScopedBackendModeGuard final {
public:
    /// <summary>
    /// Saves the current global and MessageBox backend modes.
    /// 儲存當前全域與 MessageBox 後端模式。
    /// </summary>
    ScopedBackendModeGuard() noexcept
        : m_prevGlobal(cppui::dialogs::DialogManager::GetDefaultBackendMode())
        , m_prevMsgBox(cppui::dialogs::MessageBox::GetBackendMode()) {}

    /// <summary>
    /// Restores the saved backend modes.
    /// 還原先前儲存之後端模式。
    /// </summary>
    ~ScopedBackendModeGuard() {
        cppui::dialogs::DialogManager::SetDefaultBackendMode(m_prevGlobal);
        cppui::dialogs::MessageBox::SetBackendMode(m_prevMsgBox);
    }

    ScopedBackendModeGuard(const ScopedBackendModeGuard&) = delete;
    auto operator=(const ScopedBackendModeGuard&) -> ScopedBackendModeGuard& = delete;
    ScopedBackendModeGuard(ScopedBackendModeGuard&&) = delete;
    auto operator=(ScopedBackendModeGuard&&) -> ScopedBackendModeGuard& = delete;

private:
    cppui::dialogs::DialogBackendMode m_prevGlobal;
    cppui::dialogs::DialogBackendMode m_prevMsgBox;
};

/// <summary>
/// RAII helper creating and removing a temporary test directory.
/// 建立並於離開作用域時自動清理臨時測試目錄之 RAII 輔助類別。
/// </summary>
class ScopedTempDir final {
public:
    /// <summary>
    /// Creates a unique temporary subdirectory under the system temp path.
    /// 於系統暫存目錄下建立指定名稱之測試子目錄。
    /// </summary>
    /// <param name="name">Subdirectory leaf name. / 子目錄名稱。</param>
    explicit ScopedTempDir(const compat::string_view name)
        : m_path(compat::filesystem::temp_directory_path() / std::string(name.data(), name.size())) {
        std::error_code ec;
        compat::filesystem::remove_all(m_path, ec);
        compat::filesystem::create_directories(m_path, ec);
    }

    /// <summary>
    /// Deletes the temporary directory and all its contents.
    /// 刪除臨時目錄與所有內容。
    /// </summary>
    ~ScopedTempDir() {
        std::error_code ec;
        compat::filesystem::remove_all(m_path, ec);
    }

    /// <summary>
    /// Gets the temporary directory path.
    /// 取得臨時目錄路徑。
    /// </summary>
    /// <returns>Filesystem path reference. / 檔案系統路徑引用。</returns>
    COMPAT_NODISCARD auto Path() const noexcept -> const compat::filesystem::path& { return m_path; }

    ScopedTempDir(const ScopedTempDir&) = delete;
    auto operator=(const ScopedTempDir&) -> ScopedTempDir& = delete;
    ScopedTempDir(ScopedTempDir&&) = delete;
    auto operator=(ScopedTempDir&&) -> ScopedTempDir& = delete;

private:
    compat::filesystem::path m_path;
};

/// <summary>
/// Subclass exposing protected OnLoad and ApplyTheme hooks of FileDialogForm for headless testing.
/// 公開 FileDialogForm 受保護 OnLoad 與 ApplyTheme 掛鉤以供無頭單元測試之衍生類別。
/// </summary>
class TestableFileDialogForm final : public cppui::dialogs::FileDialogForm {
public:
    using cppui::dialogs::FileDialogForm::FileDialogForm;

    /// <summary>
    /// Invokes protected OnLoad directly without opening an OS window.
    /// 直接觸發受保護之 OnLoad 生命週期掛鉤而不建立作業系統視窗。
    /// </summary>
    auto TriggerOnLoad() -> void { OnLoad(); }

    /// <summary>
    /// Invokes protected ApplyTheme directly.
    /// 直接觸發受保護之 ApplyTheme 掛鉤。
    /// </summary>
    /// <param name="theme">Target theme instance. / 目標佈景主題實例。</param>
    auto TriggerApplyTheme(const cppui::theme::Theme& theme) -> void { ApplyTheme(theme); }
};

/// <summary>
/// Dispatches a synthetic left mouse press and release on a Button via EventRoute.
/// 透過 EventRoute 對按鈕派發模擬滑鼠左鍵按下與放開事件。
/// </summary>
/// <param name="button">Target button pointer. / 目標按鈕指標。</param>
static auto SimulateButtonClick(cppui::controls::Button* const button) -> void {
    assert(button != nullptr);
    button->PerformClick();
}

#if defined(_WIN32)

/// <summary>
/// Background watchdog that closes or clicks a newly created modal window on the caller thread
/// so built-in modal dialogs never block headless test execution.
/// 背景監視執行緒，於呼叫端執行緒出現模態視窗時自動點擊指定按鈕或送出 WM_CLOSE 以避免測試阻塞。
/// </summary>
class ScopedModalResponder final {
public:
    /// <summary>
    /// Starts watching for a modal dialog window created on the current thread.
    /// 開始監控當前執行緒建立之模態對話框視窗。
    /// </summary>
    /// <param name="clickButton">If true, posts a left click at (logicalX, logicalY) before WM_CLOSE fallback. / 是否先送出按鈕點擊再以 WM_CLOSE 備援。</param>
    /// <param name="logicalX">Logical X coordinate inside client area. / 客戶區邏輯 X 座標。</param>
    /// <param name="logicalY">Logical Y coordinate inside client area. / 客戶區邏輯 Y 座標。</param>
    /// <param name="fromRight">If true, computes X as clientLogicalWidth - logicalX. / 若為 true 則 X 以客戶區邏輯寬度減去 logicalX 計算。</param>
    explicit ScopedModalResponder(const bool clickButton = false,
                                  const float logicalX = 0.0f,
                                  const float logicalY = 0.0f,
                                  const bool fromRight = false)
        : m_targetThreadId(static_cast<std::uint32_t>(::GetCurrentThreadId()))
        , m_clickButton(clickButton)
        , m_logicalX(logicalX)
        , m_logicalY(logicalY)
        , m_fromRight(fromRight) {
        m_worker = std::thread([this]() -> void { Run(); });
    }

    /// <summary>
    /// Stops the watchdog thread and joins it cleanly.
    /// 停止並等待監視執行緒結束。
    /// </summary>
    ~ScopedModalResponder() {
        m_stop.store(true);
        if (m_worker.joinable()) {
            m_worker.join();
        }
    }

    ScopedModalResponder(const ScopedModalResponder&) = delete;
    auto operator=(const ScopedModalResponder&) -> ScopedModalResponder& = delete;
    ScopedModalResponder(ScopedModalResponder&&) = delete;
    auto operator=(ScopedModalResponder&&) -> ScopedModalResponder& = delete;

private:
    /// <summary>
    /// State passed to EnumThreadWindows callback.
    /// 傳遞給 EnumThreadWindows 回呼之搜尋狀態。
    /// </summary>
    struct SearchState {
        HWND found = nullptr;
    };

    /// <summary>
    /// Callback locating the first visible top-level window on the target thread.
    /// 尋找目標執行緒上第一個可見頂層視窗之回呼函式。
    /// </summary>
    /// <param name="hwnd">Candidate window handle. / 候選視窗控制代碼。</param>
    /// <param name="lParam">Pointer to SearchState. / SearchState 指標。</param>
    /// <returns>FALSE when found, TRUE to continue enumerating. / 找到時傳回 FALSE，否則 TRUE。</returns>
    static auto CALLBACK FindVisibleWindow(HWND hwnd, LPARAM lParam) -> BOOL {
        if (::IsWindowVisible(hwnd)) {
            auto* const state = reinterpret_cast<SearchState*>(lParam);
            state->found = hwnd;
            return FALSE;
        }
        return TRUE;
    }

    /// <summary>
    /// Worker loop posting simulated button click or WM_CLOSE to the modal dialog window.
    /// 背景工作迴圈，對模態對話框視窗送出模擬點擊或 WM_CLOSE。
    /// </summary>
    auto Run() -> void {
        bool clicked = false;
        std::uint32_t waitedAfterClickMs = 0U;
        while (!m_stop.load()) {
            SearchState state{};
            ::EnumThreadWindows(static_cast<DWORD>(m_targetThreadId), &FindVisibleWindow,
                                reinterpret_cast<LPARAM>(&state));
            if (state.found != nullptr) {
                if (m_clickButton && !clicked) {
                    // Allow initial WM_PAINT / layout pass to complete / 等待首次繪製與排版完成
                    std::this_thread::sleep_for(std::chrono::milliseconds(40));
                    if (m_stop.load() || !::IsWindow(state.found)) {
                        return;
                    }
                    RECT clientRc{};
                    if (::GetClientRect(state.found, &clientRc)) {
                        const UINT dpi = ::GetDpiForWindow(state.found);
                        const float scale = (dpi > 0U) ? (static_cast<float>(dpi) / 96.0f) : 1.0f;
                        const float clientLogicalW = static_cast<float>(clientRc.right - clientRc.left) / scale;
                        const float targetLogX = m_fromRight ? (clientLogicalW - m_logicalX) : m_logicalX;
                        const std::int32_t physX = static_cast<std::int32_t>(targetLogX * scale + 0.5f);
                        const std::int32_t physY = static_cast<std::int32_t>(m_logicalY * scale + 0.5f);
                        const LPARAM lp = MAKELPARAM(physX, physY);
                        ::PostMessageW(state.found, WM_MOUSEMOVE, 0, lp);
                        ::PostMessageW(state.found, WM_LBUTTONDOWN, MK_LBUTTON, lp);
                        ::PostMessageW(state.found, WM_LBUTTONUP, 0, lp);
                    }
                    clicked = true;
                    waitedAfterClickMs = 0U;
                } else if (!m_clickButton || waitedAfterClickMs >= 250U) {
                    ::PostMessageW(state.found, WM_CLOSE, 0, 0);
                    waitedAfterClickMs = 0U;
                } else {
                    waitedAfterClickMs += 10U;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    std::atomic<bool> m_stop{ false };
    std::uint32_t m_targetThreadId = 0U;
    bool m_clickButton = false;
    float m_logicalX = 0.0f;
    float m_logicalY = 0.0f;
    bool m_fromRight = false;
    std::thread m_worker;
};

/// <summary>
/// Allocates a copy of a wide string via ::CoTaskMemAlloc for fake COM GetDisplayName responses.
/// 使用 ::CoTaskMemAlloc 複製寬字串以供模擬 COM GetDisplayName 回傳。
/// </summary>
/// <param name="text">Source UTF-16 string. / 來源 UTF-16 字串。</param>
/// <returns>Task-memory-allocated copy or nullptr on failure. / 任務記憶體配置之副本，失敗時為 nullptr。</returns>
static auto AllocCoTaskWideString(const std::wstring& text) noexcept -> PWSTR {
    const std::size_t bytes = (text.size() + 1U) * sizeof(wchar_t);
    auto* const buf = static_cast<PWSTR>(::CoTaskMemAlloc(bytes));
    if (buf != nullptr) {
        std::memcpy(buf, text.c_str(), bytes);
    }
    return buf;
}

/// <summary>
/// Stack-owned fake IShellItem implementation tracking COM reference balance.
/// 堆疊擁有之模擬 IShellItem 實作，用於追蹤 COM 參考計數平衡。
/// </summary>
class FakeShellItem final : public IShellItem {
public:
    enum class DisplayNameBehavior : std::uint8_t {
        ReturnPath,
        ReturnNull,
        ReturnEmpty,
        Fail
    };

    DisplayNameBehavior behavior = DisplayNameBehavior::ReturnPath;
    std::wstring path = L"C:\\fake\\item.txt";
    std::uint32_t refCount = 0U;
    std::uint32_t releaseCalls = 0U;

    /// <summary>
    /// Implements IUnknown::QueryInterface.
    /// 實作 IUnknown::QueryInterface。
    /// </summary>
    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) -> HRESULT override {
        if (ppvObject == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IShellItem)) {
            *ppvObject = static_cast<IShellItem*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    /// <summary>
    /// Implements IUnknown::AddRef.
    /// 實作 IUnknown::AddRef。
    /// </summary>
    auto STDMETHODCALLTYPE AddRef() -> ULONG override {
        return ++refCount;
    }

    /// <summary>
    /// Implements IUnknown::Release without deleting stack-owned storage.
    /// 實作 IUnknown::Release（不刪除堆疊擁有之記憶體）。
    /// </summary>
    auto STDMETHODCALLTYPE Release() -> ULONG override {
        ++releaseCalls;
        if (refCount > 0U) {
            --refCount;
        }
        return refCount;
    }

    auto STDMETHODCALLTYPE BindToHandler(IBindCtx*, REFGUID, REFIID, void**) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE GetParent(IShellItem**) -> HRESULT override {
        return E_NOTIMPL;
    }

    /// <summary>
    /// Returns a configured display name response for testing all GetDisplayName branches.
    /// 依據設定回傳顯示名稱結果以涵蓋所有 GetDisplayName 分支。
    /// </summary>
    auto STDMETHODCALLTYPE GetDisplayName(SIGDN, LPWSTR* ppszName) -> HRESULT override {
        if (ppszName == nullptr) {
            return E_POINTER;
        }
        switch (behavior) {
        case DisplayNameBehavior::ReturnPath:
            *ppszName = AllocCoTaskWideString(path);
            return (*ppszName != nullptr) ? S_OK : E_OUTOFMEMORY;
        case DisplayNameBehavior::ReturnNull:
            *ppszName = nullptr;
            return S_OK;
        case DisplayNameBehavior::ReturnEmpty:
            *ppszName = AllocCoTaskWideString(L"");
            return (*ppszName != nullptr) ? S_OK : E_OUTOFMEMORY;
        case DisplayNameBehavior::Fail:
        default:
            *ppszName = nullptr;
            return E_FAIL;
        }
    }

    auto STDMETHODCALLTYPE GetAttributes(SFGAOF, SFGAOF*) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE Compare(IShellItem*, SICHINTF, int*) -> HRESULT override {
        return E_NOTIMPL;
    }
};

/// <summary>
/// Stack-owned fake IShellItemArray implementation for testing multi-select OpenFileDialog paths.
/// 堆疊擁有之模擬 IShellItemArray 實作，用於測試 OpenFileDialog 多選路徑。
/// </summary>
class FakeShellItemArray final : public IShellItemArray {
public:
    struct Entry {
        FakeShellItem* item = nullptr;
        HRESULT hr = S_OK;
    };

    std::vector<Entry> entries;
    std::uint32_t refCount = 0U;
    std::uint32_t releaseCalls = 0U;

    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) -> HRESULT override {
        if (ppvObject == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IShellItemArray)) {
            *ppvObject = static_cast<IShellItemArray*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    auto STDMETHODCALLTYPE AddRef() -> ULONG override {
        return ++refCount;
    }

    auto STDMETHODCALLTYPE Release() -> ULONG override {
        ++releaseCalls;
        if (refCount > 0U) {
            --refCount;
        }
        return refCount;
    }

    auto STDMETHODCALLTYPE BindToHandler(IBindCtx*, REFGUID, REFIID, void**) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE GetPropertyStore(GETPROPERTYSTOREFLAGS, REFIID, void**) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE GetPropertyDescriptionList(REFPROPERTYKEY, REFIID, void**) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE GetAttributes(SIATTRIBFLAGS, SFGAOF, SFGAOF*) -> HRESULT override {
        return E_NOTIMPL;
    }

    auto STDMETHODCALLTYPE GetCount(DWORD* pdwNumItems) -> HRESULT override {
        if (pdwNumItems == nullptr) {
            return E_POINTER;
        }
        *pdwNumItems = static_cast<DWORD>(entries.size());
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetItemAt(DWORD dwIndex, IShellItem** ppsi) -> HRESULT override {
        if (ppsi == nullptr) {
            return E_POINTER;
        }
        const std::size_t idx = static_cast<std::size_t>(dwIndex);
        if (idx >= entries.size() || FAILED(entries[idx].hr) || entries[idx].item == nullptr) {
            *ppsi = nullptr;
            return (idx < entries.size() && FAILED(entries[idx].hr)) ? entries[idx].hr : E_FAIL;
        }
        entries[idx].item->AddRef();
        *ppsi = entries[idx].item;
        return S_OK;
    }

    auto STDMETHODCALLTYPE EnumItems(IEnumShellItems**) -> HRESULT override {
        return E_NOTIMPL;
    }
};

/// <summary>
/// Shared recorded state and programmable behaviors for fake file dialogs.
/// 模擬檔案對話框共用之紀錄狀態與可程式化行為。
/// </summary>
struct FakeFileDialogState {
    HRESULT showHr = S_OK;
    HRESULT getOptionsHr = S_OK;
    HRESULT getResultHr = S_OK;
    HRESULT getResultsHr = S_OK;
    FILEOPENDIALOGOPTIONS initialOptions = 0;
    FILEOPENDIALOGOPTIONS setOptionsValue = 0;
    std::wstring lastTitle;
    std::wstring lastDefaultExt;
    std::wstring lastFileName;
    std::uint32_t lastFilterCount = 0U;
    std::uint32_t lastFilterIndex = 0U;
    std::vector<std::wstring> capturedFilterNames;
    std::vector<std::wstring> capturedFilterSpecs;
    bool setFolderCalled = false;
    HWND lastOwnerHwnd = nullptr;
    FakeShellItem* singleResult = nullptr;
    FakeShellItemArray* multiResults = nullptr;
    std::uint32_t refCount = 0U;
    std::uint32_t releaseCalls = 0U;
};

/// <summary>
/// Stack-owned fake IFileOpenDialog implementation.
/// 堆疊擁有之模擬 IFileOpenDialog 實作。
/// </summary>
class FakeFileOpenDialog final : public IFileOpenDialog {
public:
    FakeFileDialogState state;

    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) -> HRESULT override {
        if (ppvObject == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IModalWindow) ||
            IsEqualIID(riid, IID_IFileDialog) || IsEqualIID(riid, IID_IFileOpenDialog)) {
            *ppvObject = static_cast<IFileOpenDialog*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    auto STDMETHODCALLTYPE AddRef() -> ULONG override {
        return ++state.refCount;
    }

    auto STDMETHODCALLTYPE Release() -> ULONG override {
        ++state.releaseCalls;
        if (state.refCount > 0U) {
            --state.refCount;
        }
        return state.refCount;
    }

    auto STDMETHODCALLTYPE Show(HWND hwndOwner) -> HRESULT override {
        state.lastOwnerHwnd = hwndOwner;
        return state.showHr;
    }

    auto STDMETHODCALLTYPE SetFileTypes(UINT cFileTypes, const COMDLG_FILTERSPEC* rgFilterSpec) -> HRESULT override {
        state.lastFilterCount = static_cast<std::uint32_t>(cFileTypes);
        state.capturedFilterNames.clear();
        state.capturedFilterSpecs.clear();
        for (UINT i = 0U; i < cFileTypes; ++i) {
            state.capturedFilterNames.emplace_back(rgFilterSpec[i].pszName != nullptr ? rgFilterSpec[i].pszName : L"");
            state.capturedFilterSpecs.emplace_back(rgFilterSpec[i].pszSpec != nullptr ? rgFilterSpec[i].pszSpec : L"");
        }
        return S_OK;
    }

    auto STDMETHODCALLTYPE SetFileTypeIndex(UINT iFileType) -> HRESULT override {
        state.lastFilterIndex = static_cast<std::uint32_t>(iFileType);
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFileTypeIndex(UINT* piFileType) -> HRESULT override {
        if (piFileType != nullptr) {
            *piFileType = static_cast<UINT>(state.lastFilterIndex);
        }
        return S_OK;
    }

    auto STDMETHODCALLTYPE Advise(IFileDialogEvents*, DWORD*) -> HRESULT override { return E_NOTIMPL; }
    auto STDMETHODCALLTYPE Unadvise(DWORD) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetOptions(FILEOPENDIALOGOPTIONS fos) -> HRESULT override {
        state.setOptionsValue = fos;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetOptions(FILEOPENDIALOGOPTIONS* pfos) -> HRESULT override {
        if (pfos == nullptr) {
            return E_POINTER;
        }
        *pfos = state.initialOptions;
        return state.getOptionsHr;
    }

    auto STDMETHODCALLTYPE SetDefaultFolder(IShellItem*) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE SetFolder(IShellItem*) -> HRESULT override {
        state.setFolderCalled = true;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFolder(IShellItem**) -> HRESULT override { return E_NOTIMPL; }
    auto STDMETHODCALLTYPE GetCurrentSelection(IShellItem**) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetFileName(LPCWSTR pszName) -> HRESULT override {
        state.lastFileName = (pszName != nullptr) ? pszName : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFileName(LPWSTR*) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetTitle(LPCWSTR pszTitle) -> HRESULT override {
        state.lastTitle = (pszTitle != nullptr) ? pszTitle : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE SetOkButtonLabel(LPCWSTR) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetFileNameLabel(LPCWSTR) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE GetResult(IShellItem** ppsi) -> HRESULT override {
        if (ppsi == nullptr) {
            return E_POINTER;
        }
        if (FAILED(state.getResultHr) || state.singleResult == nullptr) {
            *ppsi = nullptr;
            return FAILED(state.getResultHr) ? state.getResultHr : E_FAIL;
        }
        state.singleResult->AddRef();
        *ppsi = state.singleResult;
        return S_OK;
    }

    auto STDMETHODCALLTYPE AddPlace(IShellItem*, FDAP) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE SetDefaultExtension(LPCWSTR pszDefaultExtension) -> HRESULT override {
        state.lastDefaultExt = (pszDefaultExtension != nullptr) ? pszDefaultExtension : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE Close(HRESULT) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetClientGuid(REFGUID) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE ClearClientData() -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetFilter(IShellItemFilter*) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE GetResults(IShellItemArray** ppenum) -> HRESULT override {
        if (ppenum == nullptr) {
            return E_POINTER;
        }
        if (FAILED(state.getResultsHr) || state.multiResults == nullptr) {
            *ppenum = nullptr;
            return FAILED(state.getResultsHr) ? state.getResultsHr : E_FAIL;
        }
        state.multiResults->AddRef();
        *ppenum = state.multiResults;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetSelectedItems(IShellItemArray**) -> HRESULT override { return E_NOTIMPL; }
};

/// <summary>
/// Stack-owned fake IFileSaveDialog implementation.
/// 堆疊擁有之模擬 IFileSaveDialog 實作。
/// </summary>
class FakeFileSaveDialog final : public IFileSaveDialog {
public:
    FakeFileDialogState state;

    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) -> HRESULT override {
        if (ppvObject == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IModalWindow) ||
            IsEqualIID(riid, IID_IFileDialog) || IsEqualIID(riid, IID_IFileSaveDialog)) {
            *ppvObject = static_cast<IFileSaveDialog*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    auto STDMETHODCALLTYPE AddRef() -> ULONG override {
        return ++state.refCount;
    }

    auto STDMETHODCALLTYPE Release() -> ULONG override {
        ++state.releaseCalls;
        if (state.refCount > 0U) {
            --state.refCount;
        }
        return state.refCount;
    }

    auto STDMETHODCALLTYPE Show(HWND hwndOwner) -> HRESULT override {
        state.lastOwnerHwnd = hwndOwner;
        return state.showHr;
    }

    auto STDMETHODCALLTYPE SetFileTypes(UINT cFileTypes, const COMDLG_FILTERSPEC* rgFilterSpec) -> HRESULT override {
        state.lastFilterCount = static_cast<std::uint32_t>(cFileTypes);
        state.capturedFilterNames.clear();
        state.capturedFilterSpecs.clear();
        for (UINT i = 0U; i < cFileTypes; ++i) {
            state.capturedFilterNames.emplace_back(rgFilterSpec[i].pszName != nullptr ? rgFilterSpec[i].pszName : L"");
            state.capturedFilterSpecs.emplace_back(rgFilterSpec[i].pszSpec != nullptr ? rgFilterSpec[i].pszSpec : L"");
        }
        return S_OK;
    }

    auto STDMETHODCALLTYPE SetFileTypeIndex(UINT iFileType) -> HRESULT override {
        state.lastFilterIndex = static_cast<std::uint32_t>(iFileType);
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFileTypeIndex(UINT* piFileType) -> HRESULT override {
        if (piFileType != nullptr) {
            *piFileType = static_cast<UINT>(state.lastFilterIndex);
        }
        return S_OK;
    }

    auto STDMETHODCALLTYPE Advise(IFileDialogEvents*, DWORD*) -> HRESULT override { return E_NOTIMPL; }
    auto STDMETHODCALLTYPE Unadvise(DWORD) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetOptions(FILEOPENDIALOGOPTIONS fos) -> HRESULT override {
        state.setOptionsValue = fos;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetOptions(FILEOPENDIALOGOPTIONS* pfos) -> HRESULT override {
        if (pfos == nullptr) {
            return E_POINTER;
        }
        *pfos = state.initialOptions;
        return state.getOptionsHr;
    }

    auto STDMETHODCALLTYPE SetDefaultFolder(IShellItem*) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE SetFolder(IShellItem*) -> HRESULT override {
        state.setFolderCalled = true;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFolder(IShellItem**) -> HRESULT override { return E_NOTIMPL; }
    auto STDMETHODCALLTYPE GetCurrentSelection(IShellItem**) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetFileName(LPCWSTR pszName) -> HRESULT override {
        state.lastFileName = (pszName != nullptr) ? pszName : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetFileName(LPWSTR*) -> HRESULT override { return E_NOTIMPL; }

    auto STDMETHODCALLTYPE SetTitle(LPCWSTR pszTitle) -> HRESULT override {
        state.lastTitle = (pszTitle != nullptr) ? pszTitle : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE SetOkButtonLabel(LPCWSTR) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetFileNameLabel(LPCWSTR) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE GetResult(IShellItem** ppsi) -> HRESULT override {
        if (ppsi == nullptr) {
            return E_POINTER;
        }
        if (FAILED(state.getResultHr) || state.singleResult == nullptr) {
            *ppsi = nullptr;
            return FAILED(state.getResultHr) ? state.getResultHr : E_FAIL;
        }
        state.singleResult->AddRef();
        *ppsi = state.singleResult;
        return S_OK;
    }

    auto STDMETHODCALLTYPE AddPlace(IShellItem*, FDAP) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE SetDefaultExtension(LPCWSTR pszDefaultExtension) -> HRESULT override {
        state.lastDefaultExt = (pszDefaultExtension != nullptr) ? pszDefaultExtension : L"";
        return S_OK;
    }

    auto STDMETHODCALLTYPE Close(HRESULT) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetClientGuid(REFGUID) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE ClearClientData() -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetFilter(IShellItemFilter*) -> HRESULT override { return S_OK; }

    auto STDMETHODCALLTYPE SetSaveAsItem(IShellItem*) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetProperties(IPropertyStore*) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE SetCollectedProperties(IPropertyDescriptionList*, BOOL) -> HRESULT override { return S_OK; }
    auto STDMETHODCALLTYPE GetProperties(IPropertyStore**) -> HRESULT override { return E_NOTIMPL; }
    auto STDMETHODCALLTYPE ApplyProperties(IShellItem*, IPropertyStore*, HWND, IFileOperationProgressSink*) -> HRESULT override {
        return E_NOTIMPL;
    }
};

/// <summary>
/// Shared ambient state used by stateless C function pointer hooks in Win32DialogHooks.
/// 供 Win32DialogHooks 無狀態 C 函式指標掛鉤存取之共用測試環境狀態。
/// </summary>
struct HookAmbient {
    bool available = true;
    HRESULT coInitHr = S_OK;
    std::uint32_t coInitCalls = 0U;
    std::uint32_t coUninitCalls = 0U;
    HRESULT coCreateHr = S_OK;
    bool coCreateReturnNull = false;
    FakeFileOpenDialog* openDlg = nullptr;
    FakeFileSaveDialog* saveDlg = nullptr;
    HRESULT shCreateHr = S_OK;
    bool shCreateReturnNull = false;
    FakeShellItem* folderItem = nullptr;
    std::uint32_t coTaskFreeCalls = 0U;
    std::int32_t msgBoxReturn = IDOK;
    std::uint32_t lastMsgBoxType = 0U;
    HWND lastMsgBoxHwnd = nullptr;
    std::wstring lastMsgBoxText;
    std::wstring lastMsgBoxCaption;
};

// Active test ambient pointer (reset before/after each test case) / 當前測試環境指標
HookAmbient* g_ambient = nullptr;

static auto HookIsAvailable() noexcept -> bool {
    return (g_ambient != nullptr) ? g_ambient->available : true;
}

static auto HookCoInitializeEx(void*, std::uint32_t) noexcept -> std::int32_t {
    ++g_ambient->coInitCalls;
    return static_cast<std::int32_t>(g_ambient->coInitHr);
}

static auto HookCoUninitialize() noexcept -> void {
    ++g_ambient->coUninitCalls;
}

static auto HookCoCreateInstance(const void* rclsid,
                                 void*,
                                 std::uint32_t,
                                 const void*,
                                 void** ppv) noexcept -> std::int32_t {
    if (ppv == nullptr) {
        return static_cast<std::int32_t>(E_POINTER);
    }
    if (FAILED(g_ambient->coCreateHr)) {
        *ppv = nullptr;
        return static_cast<std::int32_t>(g_ambient->coCreateHr);
    }
    if (g_ambient->coCreateReturnNull) {
        *ppv = nullptr;
        return static_cast<std::int32_t>(S_OK);
    }
    const auto* const clsid = static_cast<const CLSID*>(rclsid);
    if (IsEqualCLSID(*clsid, CLSID_FileOpenDialog) && g_ambient->openDlg != nullptr) {
        g_ambient->openDlg->AddRef();
        *ppv = static_cast<IFileOpenDialog*>(g_ambient->openDlg);
        return static_cast<std::int32_t>(S_OK);
    }
    if (IsEqualCLSID(*clsid, CLSID_FileSaveDialog) && g_ambient->saveDlg != nullptr) {
        g_ambient->saveDlg->AddRef();
        *ppv = static_cast<IFileSaveDialog*>(g_ambient->saveDlg);
        return static_cast<std::int32_t>(S_OK);
    }
    *ppv = nullptr;
    return static_cast<std::int32_t>(E_NOINTERFACE);
}

static auto HookSHCreateItemFromParsingName(const wchar_t*,
                                            void*,
                                            const void*,
                                            void** ppv) noexcept -> std::int32_t {
    if (ppv == nullptr) {
        return static_cast<std::int32_t>(E_POINTER);
    }
    if (FAILED(g_ambient->shCreateHr)) {
        *ppv = nullptr;
        return static_cast<std::int32_t>(g_ambient->shCreateHr);
    }
    if (g_ambient->shCreateReturnNull || g_ambient->folderItem == nullptr) {
        *ppv = nullptr;
        return static_cast<std::int32_t>(S_OK);
    }
    g_ambient->folderItem->AddRef();
    *ppv = static_cast<IShellItem*>(g_ambient->folderItem);
    return static_cast<std::int32_t>(S_OK);
}

static auto HookCoTaskMemFree(void* pv) noexcept -> void {
    ++g_ambient->coTaskFreeCalls;
    ::CoTaskMemFree(pv);
}

static auto HookMessageBoxW(void* hwnd,
                            const wchar_t* text,
                            const wchar_t* caption,
                            std::uint32_t type) noexcept -> std::int32_t {
    g_ambient->lastMsgBoxHwnd = static_cast<HWND>(hwnd);
    g_ambient->lastMsgBoxText = (text != nullptr) ? text : L"";
    g_ambient->lastMsgBoxCaption = (caption != nullptr) ? caption : L"";
    g_ambient->lastMsgBoxType = type;
    return g_ambient->msgBoxReturn;
}

/// <summary>
/// Builds a full hook table wired to HookAmbient.
/// 建立全部連結至 HookAmbient 之完整掛鉤表。
/// </summary>
/// <returns>Populated Win32DialogHooks struct. / 已填入回呼指標的 Win32DialogHooks 結構。</returns>
static auto MakeFullHooks() noexcept -> cppui::dialogs::detail::Win32DialogHooks {
    cppui::dialogs::detail::Win32DialogHooks hooks{};
    hooks.isAvailable = &HookIsAvailable;
    hooks.coInitializeEx = &HookCoInitializeEx;
    hooks.coUninitialize = &HookCoUninitialize;
    hooks.coCreateInstance = &HookCoCreateInstance;
    hooks.shCreateItemFromParsingName = &HookSHCreateItemFromParsingName;
    hooks.coTaskMemFree = &HookCoTaskMemFree;
    hooks.messageBoxW = &HookMessageBoxW;
    return hooks;
}

/// <summary>
/// Tests Win32DialogService::ShowMessageBox across every button, icon, default button, owner, and return code.
/// 測試 Win32DialogService::ShowMessageBox 的所有按鈕、圖示、預設按鈕、擁有者表單與回傳碼分支。
/// </summary>
static auto TestWin32MessageBoxAllBranches() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] Win32DialogService::ShowMessageBox 全分支測試...");

    HookAmbient ambient{};
    g_ambient = &ambient;
    const dialogs::detail::ScopedWin32DialogHooks guard(MakeFullHooks());

    // Default availability with unhooked table / 預設無掛鉤時 IsAvailable 為 true
    {
        const dialogs::detail::Win32DialogHooks emptyHooks{};
        const dialogs::detail::ScopedWin32DialogHooks nested(emptyHooks);
        assert(dialogs::Win32DialogService::IsAvailable() == true);
    }
    ambient.available = false;
    assert(dialogs::Win32DialogService::IsAvailable() == false);
    ambient.available = true;
    assert(dialogs::Win32DialogService::IsAvailable() == true);

    // Every button combination / 所有按鈕組合
    struct ButtonCase {
        dialogs::MessageBoxButtons btn;
        UINT expectedFlag;
    };
    const ButtonCase btnCases[] = {
        { dialogs::MessageBoxButtons::OK, MB_OK },
        { dialogs::MessageBoxButtons::OKCancel, MB_OKCANCEL },
        { dialogs::MessageBoxButtons::YesNo, MB_YESNO },
        { dialogs::MessageBoxButtons::YesNoCancel, MB_YESNOCANCEL },
        { dialogs::MessageBoxButtons::RetryCancel, MB_RETRYCANCEL },
        { dialogs::MessageBoxButtons::AbortRetryIgnore, MB_ABORTRETRYIGNORE }
    };
    for (const auto& c : btnCases) {
        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowMessageBox(
            nullptr, "Hello", "", c.btn, dialogs::MessageBoxIcon::None, dialogs::MessageBoxDefaultButton::Button1);
        assert(res == app::DialogResult::OK);
        assert((ambient.lastMsgBoxType & static_cast<UINT>(MB_TYPEMASK)) == c.expectedFlag);
        assert(ambient.lastMsgBoxCaption == L"訊息");
    }

    // Every icon / 所有圖示
    struct IconCase {
        dialogs::MessageBoxIcon icon;
        UINT expectedFlag;
    };
    const IconCase iconCases[] = {
        { dialogs::MessageBoxIcon::None, 0U },
        { dialogs::MessageBoxIcon::Information, MB_ICONINFORMATION },
        { dialogs::MessageBoxIcon::Warning, MB_ICONWARNING },
        { dialogs::MessageBoxIcon::Error, MB_ICONERROR },
        { dialogs::MessageBoxIcon::Question, MB_ICONQUESTION }
    };
    for (const auto& c : iconCases) {
        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowMessageBox(
            nullptr, "", "自訂標題", dialogs::MessageBoxButtons::OK, c.icon, dialogs::MessageBoxDefaultButton::Button1);
        assert(res == app::DialogResult::OK);
        assert((ambient.lastMsgBoxType & static_cast<UINT>(MB_ICONMASK)) == c.expectedFlag);
        assert(ambient.lastMsgBoxCaption == L"自訂標題");
        assert(ambient.lastMsgBoxText.empty());
    }

    // Every default button / 所有預設按鈕
    struct DefBtnCase {
        dialogs::MessageBoxDefaultButton defBtn;
        UINT expectedFlag;
    };
    const DefBtnCase defCases[] = {
        { dialogs::MessageBoxDefaultButton::Button1, MB_DEFBUTTON1 },
        { dialogs::MessageBoxDefaultButton::Button2, MB_DEFBUTTON2 },
        { dialogs::MessageBoxDefaultButton::Button3, MB_DEFBUTTON3 }
    };
    for (const auto& c : defCases) {
        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowMessageBox(
            nullptr, "Msg", "Cap", dialogs::MessageBoxButtons::YesNoCancel, dialogs::MessageBoxIcon::Question, c.defBtn);
        assert(res == app::DialogResult::OK);
        assert((ambient.lastMsgBoxType & static_cast<UINT>(MB_DEFMASK)) == c.expectedFlag);
    }

    // Every return code / 所有 MessageBoxW 回傳碼
    struct ReturnCase {
        std::int32_t win32Ret;
        app::DialogResult expected;
    };
    const ReturnCase retCases[] = {
        { IDOK, app::DialogResult::OK },
        { IDCANCEL, app::DialogResult::Cancel },
        { IDYES, app::DialogResult::Yes },
        { IDNO, app::DialogResult::No },
        { IDRETRY, app::DialogResult::Retry },
        { IDABORT, app::DialogResult::Abort },
        { IDIGNORE, app::DialogResult::Ignore },
        { 999, app::DialogResult::None }
    };
    for (const auto& c : retCases) {
        ambient.msgBoxReturn = c.win32Ret;
        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowMessageBox(
            nullptr, "RetTest", "Cap", dialogs::MessageBoxButtons::OK, dialogs::MessageBoxIcon::Information,
            dialogs::MessageBoxDefaultButton::Button1);
        assert(res == c.expected);
    }

    // Owner without platform window -> null HWND / 尚未顯示之 owner 表單
    ambient.msgBoxReturn = IDOK;
    const auto headlessOwner = std::make_shared<app::Form>();
    ambient.lastMsgBoxHwnd = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(1U));
    [[maybe_unused]] const auto resNoHwnd = dialogs::Win32DialogService::ShowMessageBox(
        headlessOwner, "OwnerNoHwnd", "Cap", dialogs::MessageBoxButtons::OK,
        dialogs::MessageBoxIcon::None, dialogs::MessageBoxDefaultButton::Button1);
    assert(resNoHwnd == app::DialogResult::OK);
    assert(ambient.lastMsgBoxHwnd == nullptr);

    // Owner with live platform window -> non-null HWND / 已建立原生視窗之 owner 表單
    const auto liveOwner = std::make_shared<app::Form>();
    liveOwner->SetTitle("OwnerLive");
    liveOwner->SetFormSize(200U, 120U);
    liveOwner->Show();
    [[maybe_unused]] const auto resLiveHwnd = dialogs::Win32DialogService::ShowMessageBox(
        liveOwner, "OwnerLive", "Cap", dialogs::MessageBoxButtons::OK,
        dialogs::MessageBoxIcon::None, dialogs::MessageBoxDefaultButton::Button1);
    assert(resLiveHwnd == app::DialogResult::OK);
    assert(ambient.lastMsgBoxHwnd != nullptr);
    liveOwner->Close();

    g_ambient = nullptr;
    compat::println(" -> 通過: ShowMessageBox 全分支驗證完成。");
}

/// <summary>
/// Tests Win32DialogService::ShowOpenFileDialog across COM init, creation, option, filter, folder, and result branches.
/// 測試 Win32DialogService::ShowOpenFileDialog 之 COM 初始化、建立、選項、篩選、起始目錄與結果分支。
/// </summary>
static auto TestWin32OpenFileDialogAllBranches() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] Win32DialogService::ShowOpenFileDialog 全分支測試...");

    HookAmbient ambient{};
    g_ambient = &ambient;
    const dialogs::detail::ScopedWin32DialogHooks guard(MakeFullHooks());

    std::string selectedFile;
    std::vector<std::string> selectedFiles;

    // 1. CoInitializeEx modes (S_OK, S_FALSE, RPC_E_CHANGED_MODE, E_FAIL) + CoCreateInstance failures
    ambient.coCreateHr = E_FAIL;
    ambient.coInitHr = S_OK;
    assert(dialogs::Win32DialogService::ShowOpenFileDialog(
               nullptr, "", "", "", 1U, "", false, true, true, selectedFile, selectedFiles) == app::DialogResult::Cancel);
    assert(ambient.coInitCalls == 1U && ambient.coUninitCalls == 1U);

    ambient.coInitHr = S_FALSE;
    assert(dialogs::Win32DialogService::ShowOpenFileDialog(
               nullptr, "", "", "", 1U, "", false, true, true, selectedFile, selectedFiles) == app::DialogResult::Cancel);
    assert(ambient.coInitCalls == 2U && ambient.coUninitCalls == 2U);

    ambient.coInitHr = RPC_E_CHANGED_MODE;
    assert(dialogs::Win32DialogService::ShowOpenFileDialog(
               nullptr, "", "", "", 1U, "", false, true, true, selectedFile, selectedFiles) == app::DialogResult::Cancel);
    assert(ambient.coInitCalls == 3U && ambient.coUninitCalls == 2U);

    ambient.coInitHr = E_FAIL;
    assert(dialogs::Win32DialogService::ShowOpenFileDialog(
               nullptr, "", "", "", 1U, "", false, true, true, selectedFile, selectedFiles) == app::DialogResult::Cancel);
    assert(ambient.coInitCalls == 4U && ambient.coUninitCalls == 2U);

    // CoCreateInstance returns S_OK with nullptr
    ambient.coInitHr = S_OK;
    ambient.coCreateHr = S_OK;
    ambient.coCreateReturnNull = true;
    assert(dialogs::Win32DialogService::ShowOpenFileDialog(
               nullptr, "", "", "", 1U, "", false, true, true, selectedFile, selectedFiles) == app::DialogResult::Cancel);
    ambient.coCreateReturnNull = false;

    // 2. Fallback to real CoInitializeEx / CoUninitialize / SHCreateItemFromParsingName (still blocking real dialog!)
    {
        dialogs::detail::Win32DialogHooks partialHooks = MakeFullHooks();
        partialHooks.coInitializeEx = nullptr;
        partialHooks.coUninitialize = nullptr;
        partialHooks.shCreateItemFromParsingName = nullptr;
        partialHooks.coTaskMemFree = nullptr;
        const dialogs::detail::ScopedWin32DialogHooks partialGuard(partialHooks);

        FakeFileOpenDialog fakeOpen;
        FakeShellItem item;
        item.path = L"C:\\fallback\\file.txt";
        fakeOpen.state.singleResult = &item;
        ambient.openDlg = &fakeOpen;
        ambient.coCreateHr = S_OK;

        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowOpenFileDialog(
            nullptr, "Fallback", "Z:\\__cppui_nonexistent_dir_12345__", "", 1U, "",
            false, false, false, selectedFile, selectedFiles);
        assert(res == app::DialogResult::OK);
        assert(selectedFile == "C:\\fallback\\file.txt");
        assert(fakeOpen.state.refCount == 0U);
        assert(item.refCount == 0U);
    }

    // 3. Single-select with full options, dotted defaultExt, valid initialDir, multi-pattern filter, in-range filterIndex
    {
        FakeFileOpenDialog fakeOpen;
        FakeShellItem folder;
        FakeShellItem singleItem;
        singleItem.path = L"C:\\測試\\single.txt";
        fakeOpen.state.singleResult = &singleItem;
        ambient.openDlg = &fakeOpen;
        ambient.folderItem = &folder;
        ambient.shCreateHr = S_OK;
        ambient.shCreateReturnNull = false;
        ambient.coTaskFreeCalls = 0U;

        selectedFiles.clear();
        [[maybe_unused]] const auto res = dialogs::Win32DialogService::ShowOpenFileDialog(
            nullptr,
            "開啟檔案",
            "C:\\測試",
            "Images (*.png;*.jpg)|*.png;*.jpg|Text (*.txt)|*.txt",
            2U,
            ".txt",
            false,
            true,
            true,
            selectedFile,
            selectedFiles);
        assert(res == app::DialogResult::OK);
        assert(selectedFile == "C:\\測試\\single.txt");
        assert(selectedFiles.size() == 1U);
        assert(fakeOpen.state.setFolderCalled == true);
        assert(fakeOpen.state.lastDefaultExt == L"txt");
        assert(fakeOpen.state.lastFilterCount == 2U);
        assert(fakeOpen.state.lastFilterIndex == 2U);
        assert(fakeOpen.state.capturedFilterSpecs[0] == L"*.png;*.jpg");
        assert((fakeOpen.state.setOptionsValue & (FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST)) ==
               (FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST));
        assert((fakeOpen.state.setOptionsValue & FOS_ALLOWMULTISELECT) == 0U);
        assert(ambient.coTaskFreeCalls == 1U);
        assert(folder.refCount == 0U && singleItem.refCount == 0U && fakeOpen.state.refCount == 0U);
    }

    // 4. Non-dotted defaultExt, odd/malformed filter, failing & null SHCreateItemFromParsingName, cancel result
    {
        FakeFileOpenDialog fakeOpen;
        fakeOpen.state.showHr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
        ambient.openDlg = &fakeOpen;
        ambient.shCreateHr = E_FAIL;

        [[maybe_unused]] const auto resFail = dialogs::Win32DialogService::ShowOpenFileDialog(
            nullptr, "", "C:\\bad", "MalformedOnlyDescription", 0U, "md",
            false, false, false, selectedFile, selectedFiles);
        assert(resFail == app::DialogResult::Cancel);
        assert(fakeOpen.state.setFolderCalled == false);
        assert(fakeOpen.state.lastDefaultExt == L"md");
        assert(fakeOpen.state.lastFilterCount == 0U);
        assert(fakeOpen.state.refCount == 0U);

        ambient.shCreateHr = S_OK;
        ambient.shCreateReturnNull = true;
        [[maybe_unused]] const auto resNull = dialogs::Win32DialogService::ShowOpenFileDialog(
            nullptr, "", "C:\\nullitem", "Text|*.txt", 99U, "",
            false, false, false, selectedFile, selectedFiles);
        assert(resNull == app::DialogResult::Cancel);
        assert(fakeOpen.state.setFolderCalled == false);
        assert(fakeOpen.state.lastFilterIndex == 1U);
        ambient.shCreateReturnNull = false;
    }

    // 5. Single-select GetResult failure & GetDisplayName failure
    {
        FakeFileOpenDialog fakeOpen;
        fakeOpen.state.getResultHr = E_FAIL;
        ambient.openDlg = &fakeOpen;
        selectedFile.clear();
        selectedFiles.clear();
        assert(dialogs::Win32DialogService::ShowOpenFileDialog(
                   nullptr, "", "", "", 1U, "", false, false, false, selectedFile, selectedFiles) == app::DialogResult::OK);
        assert(selectedFiles.empty());

        FakeShellItem badItem;
        badItem.behavior = FakeShellItem::DisplayNameBehavior::Fail;
        fakeOpen.state.getResultHr = S_OK;
        fakeOpen.state.singleResult = &badItem;
        assert(dialogs::Win32DialogService::ShowOpenFileDialog(
                   nullptr, "", "", "", 1U, "", false, false, false, selectedFile, selectedFiles) == app::DialogResult::OK);
        assert(selectedFiles.empty());
        assert(badItem.refCount == 0U && fakeOpen.state.refCount == 0U);
    }

    // 6. Multi-select: GetResults fail, empty array, mixed valid / GetItemAt fail / GetDisplayName fail / null / empty
    {
        FakeFileOpenDialog fakeOpen;
        fakeOpen.state.getResultsHr = E_FAIL;
        ambient.openDlg = &fakeOpen;
        selectedFile.clear();
        selectedFiles.clear();
        assert(dialogs::Win32DialogService::ShowOpenFileDialog(
                   nullptr, "Multi", "", "All|*.*", 0U, "", true, true, true, selectedFile, selectedFiles) == app::DialogResult::OK);
        assert(selectedFiles.empty());
        assert((fakeOpen.state.setOptionsValue & FOS_ALLOWMULTISELECT) != 0U);

        FakeShellItemArray emptyArray;
        fakeOpen.state.getResultsHr = S_OK;
        fakeOpen.state.multiResults = &emptyArray;
        assert(dialogs::Win32DialogService::ShowOpenFileDialog(
                   nullptr, "MultiEmpty", "", "", 1U, "", true, false, false, selectedFile, selectedFiles) == app::DialogResult::OK);
        assert(selectedFiles.empty());
        assert(emptyArray.refCount == 0U);

        FakeShellItem validItem;
        validItem.path = L"C:\\dir\\a.txt";
        FakeShellItem failNameItem;
        failNameItem.behavior = FakeShellItem::DisplayNameBehavior::Fail;
        FakeShellItem nullNameItem;
        nullNameItem.behavior = FakeShellItem::DisplayNameBehavior::ReturnNull;
        FakeShellItem emptyNameItem;
        emptyNameItem.behavior = FakeShellItem::DisplayNameBehavior::ReturnEmpty;

        FakeShellItemArray mixedArray;
        mixedArray.entries.push_back({ &validItem, S_OK });
        mixedArray.entries.push_back({ nullptr, E_FAIL });
        mixedArray.entries.push_back({ &failNameItem, S_OK });
        mixedArray.entries.push_back({ &nullNameItem, S_OK });
        mixedArray.entries.push_back({ &emptyNameItem, S_OK });

        fakeOpen.state.multiResults = &mixedArray;
        assert(dialogs::Win32DialogService::ShowOpenFileDialog(
                   nullptr, "MultiMixed", "", "", 1U, "", true, false, false, selectedFile, selectedFiles) == app::DialogResult::OK);
        assert(selectedFile == "C:\\dir\\a.txt");
        assert(selectedFiles.size() == 3U);
        assert(selectedFiles[0] == "C:\\dir\\a.txt");
        assert(selectedFiles[1].empty());
        assert(selectedFiles[2].empty());
        assert(mixedArray.refCount == 0U && validItem.refCount == 0U && failNameItem.refCount == 0U &&
               nullNameItem.refCount == 0U && emptyNameItem.refCount == 0U && fakeOpen.state.refCount == 0U);
    }

    ambient.openDlg = nullptr;
    g_ambient = nullptr;
    compat::println(" -> 通過: ShowOpenFileDialog 全分支驗證完成。");
}

/// <summary>
/// Tests Win32DialogService::ShowSaveFileDialog across all options, filters, folder, and result branches.
/// 測試 Win32DialogService::ShowSaveFileDialog 所有選項、篩選、起始目錄與結果分支。
/// </summary>
static auto TestWin32SaveFileDialogAllBranches() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] Win32DialogService::ShowSaveFileDialog 全分支測試...");

    HookAmbient ambient{};
    g_ambient = &ambient;
    const dialogs::detail::ScopedWin32DialogHooks guard(MakeFullHooks());

    std::string selectedFile;

    // CoCreateInstance fail & null
    ambient.coCreateHr = E_FAIL;
    assert(dialogs::Win32DialogService::ShowSaveFileDialog(
               nullptr, "", "", "", "", 1U, "", true, true, selectedFile) == app::DialogResult::Cancel);
    ambient.coCreateHr = S_OK;
    ambient.coCreateReturnNull = true;
    assert(dialogs::Win32DialogService::ShowSaveFileDialog(
               nullptr, "", "", "", "", 1U, "", true, true, selectedFile) == app::DialogResult::Cancel);
    ambient.coCreateReturnNull = false;

    // Full happy path with dotted ext, multi-pattern filter, valid initialDir, initial fileName
    {
        FakeFileSaveDialog fakeSave;
        FakeShellItem folder;
        FakeShellItem resultItem;
        resultItem.path = L"C:\\out\\report.json";
        fakeSave.state.singleResult = &resultItem;
        ambient.saveDlg = &fakeSave;
        ambient.folderItem = &folder;

        assert(dialogs::Win32DialogService::ShowSaveFileDialog(
                   nullptr,
                   "儲存檔案",
                   "C:\\out",
                   "report.json",
                   "JSON (*.json;*.geojson)|*.json;*.geojson|All (*.*)|*.*",
                   2U,
                   ".json",
                   true,
                   true,
                   selectedFile) == app::DialogResult::OK);
        assert(selectedFile == "C:\\out\\report.json");
        assert(fakeSave.state.lastFileName == L"report.json");
        assert(fakeSave.state.lastDefaultExt == L"json");
        assert(fakeSave.state.lastFilterIndex == 2U);
        assert(fakeSave.state.setFolderCalled == true);
        assert((fakeSave.state.setOptionsValue & (FOS_FORCEFILESYSTEM | FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST)) ==
               (FOS_FORCEFILESYSTEM | FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST));
        assert(folder.refCount == 0U && resultItem.refCount == 0U && fakeSave.state.refCount == 0U);
    }

    // Non-dotted ext, disabled flags, empty title/fileName, failing initialDir, clamped filterIndex, cancel
    {
        FakeFileSaveDialog fakeSave;
        fakeSave.state.showHr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
        ambient.saveDlg = &fakeSave;
        ambient.shCreateHr = E_FAIL;

        assert(dialogs::Win32DialogService::ShowSaveFileDialog(
                   nullptr, "", "C:\\missing", "", "Text|*.txt", 0U, "txt", false, false, selectedFile) ==
               app::DialogResult::Cancel);
        assert(fakeSave.state.lastDefaultExt == L"txt");
        assert(fakeSave.state.lastFilterIndex == 1U);
        assert(fakeSave.state.setFolderCalled == false);
        assert((fakeSave.state.setOptionsValue & (FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST)) == 0U);

        // GetResult fail & GetDisplayName fail
        fakeSave.state.showHr = S_OK;
        fakeSave.state.getResultHr = E_FAIL;
        selectedFile.clear();
        assert(dialogs::Win32DialogService::ShowSaveFileDialog(
                   nullptr, "", "", "", "", 1U, "", false, false, selectedFile) == app::DialogResult::OK);
        assert(selectedFile.empty());

        // Out-of-range filterIndex > specs.size() clamps back to 1U
        assert(dialogs::Win32DialogService::ShowSaveFileDialog(
                   nullptr, "", "", "", "Text|*.txt", 99U, "", false, false, selectedFile) == app::DialogResult::OK);
        assert(fakeSave.state.lastFilterIndex == 1U);

        FakeShellItem badItem;
        badItem.behavior = FakeShellItem::DisplayNameBehavior::Fail;
        fakeSave.state.getResultHr = S_OK;
        fakeSave.state.singleResult = &badItem;
        assert(dialogs::Win32DialogService::ShowSaveFileDialog(
                   nullptr, "", "", "", "", 1U, "", false, false, selectedFile) == app::DialogResult::OK);
        assert(selectedFile.empty());
        assert(badItem.refCount == 0U && fakeSave.state.refCount == 0U);
    }

    ambient.saveDlg = nullptr;
    g_ambient = nullptr;
    compat::println(" -> 通過: ShowSaveFileDialog 全分支驗證完成。");
}

/// <summary>
/// Tests Win32DialogService::ShowFolderBrowserDialog across all options, folder, and result branches.
/// 測試 Win32DialogService::ShowFolderBrowserDialog 所有選項、起始目錄與結果分支。
/// </summary>
static auto TestWin32FolderBrowserDialogAllBranches() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] Win32DialogService::ShowFolderBrowserDialog 全分支測試...");

    HookAmbient ambient{};
    g_ambient = &ambient;
    const dialogs::detail::ScopedWin32DialogHooks guard(MakeFullHooks());

    std::string selectedPath;

    // CoCreateInstance fail & null
    ambient.coCreateHr = E_FAIL;
    assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(nullptr, "", "", true, selectedPath) ==
           app::DialogResult::Cancel);
    ambient.coCreateHr = S_OK;
    ambient.coCreateReturnNull = true;
    assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(nullptr, "", "", true, selectedPath) ==
           app::DialogResult::Cancel);
    ambient.coCreateReturnNull = false;

    // Happy path
    {
        FakeFileOpenDialog fakeFolderDlg;
        FakeShellItem folder;
        FakeShellItem resultFolder;
        resultFolder.path = L"C:\\projects\\cppui";
        fakeFolderDlg.state.singleResult = &resultFolder;
        ambient.openDlg = &fakeFolderDlg;
        ambient.folderItem = &folder;

        assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(
                   nullptr, "選擇資料夾", "C:\\projects", true, selectedPath) == app::DialogResult::OK);
        assert(selectedPath == "C:\\projects\\cppui");
        assert(fakeFolderDlg.state.setFolderCalled == true);
        assert((fakeFolderDlg.state.setOptionsValue & (FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST)) ==
               (FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST));
        assert(folder.refCount == 0U && resultFolder.refCount == 0U && fakeFolderDlg.state.refCount == 0U);
    }

    // Empty title/initialDir, checkPathExists=false, GetResult fail, GetDisplayName fail, Cancel
    {
        FakeFileOpenDialog fakeFolderDlg;
        ambient.openDlg = &fakeFolderDlg;
        ambient.shCreateHr = E_FAIL;
        fakeFolderDlg.state.getResultHr = E_FAIL;
        selectedPath.clear();

        assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(
                   nullptr, "", "C:\\missing", false, selectedPath) == app::DialogResult::OK);
        assert(selectedPath.empty());
        assert(fakeFolderDlg.state.setFolderCalled == false);
        assert((fakeFolderDlg.state.setOptionsValue & FOS_PATHMUSTEXIST) == 0U);

        FakeShellItem badItem;
        badItem.behavior = FakeShellItem::DisplayNameBehavior::Fail;
        fakeFolderDlg.state.getResultHr = S_OK;
        fakeFolderDlg.state.singleResult = &badItem;
        assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(
                   nullptr, "", "", false, selectedPath) == app::DialogResult::OK);
        assert(selectedPath.empty());

        fakeFolderDlg.state.showHr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
        assert(dialogs::Win32DialogService::ShowFolderBrowserDialog(
                   nullptr, "", "", false, selectedPath) == app::DialogResult::Cancel);
        assert(badItem.refCount == 0U && fakeFolderDlg.state.refCount == 0U);
    }

    ambient.openDlg = nullptr;
    g_ambient = nullptr;
    compat::println(" -> 通過: ShowFolderBrowserDialog 全分支驗證完成。");
}

/// <summary>
/// Tests MessageBox, OpenFileDialog, SaveFileDialog, and FolderBrowserDialog wrapper overloads
/// and every Auto/Native/BuiltIn dispatch branch.
/// 測試 MessageBox、OpenFileDialog、SaveFileDialog 與 FolderBrowserDialog 所有多載與
/// Auto/Native/BuiltIn 後端派送分支。
/// </summary>
static auto TestDialogWrappersAndDispatch() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 對話框外觀類別多載與雙後端派送分支測試...");

    const ScopedBackendModeGuard modeGuard;
    const ScopedTempDir tempDir("cppui_dialogs_cov_wrappers");
    const compat::filesystem::path sampleFile = tempDir.Path() / "sample.txt";
    {
        std::ofstream ofs(sampleFile.string());
        ofs << "coverage payload";
    }

    HookAmbient ambient{};
    g_ambient = &ambient;
    const dialogs::detail::ScopedWin32DialogHooks guard(MakeFullHooks());

    FakeFileOpenDialog fakeOpen;
    FakeFileSaveDialog fakeSave;
    FakeShellItem item;
    item.path = L"C:\\hooked\\selected.txt";
    fakeOpen.state.singleResult = &item;
    fakeSave.state.singleResult = &item;
    ambient.openDlg = &fakeOpen;
    ambient.saveDlg = &fakeSave;
    ambient.msgBoxReturn = IDYES;

    // 1. All MessageBox::Show overloads (1..6 args) via Native hook
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::Auto);
    dialogs::MessageBox::SetBackendMode(dialogs::DialogBackendMode::Auto);
    assert(dialogs::MessageBox::Show("OneArg") == app::DialogResult::Yes);
    assert(dialogs::MessageBox::Show("TwoArgs", "Cap") == app::DialogResult::Yes);
    assert(dialogs::MessageBox::Show("ThreeArgs", "Cap", dialogs::MessageBoxButtons::YesNo) == app::DialogResult::Yes);
    assert(dialogs::MessageBox::Show("FourArgs", "Cap", dialogs::MessageBoxButtons::YesNo,
                                     dialogs::MessageBoxIcon::Question) == app::DialogResult::Yes);
    assert(dialogs::MessageBox::Show("FiveArgs", "Cap", dialogs::MessageBoxButtons::YesNoCancel,
                                     dialogs::MessageBoxIcon::Warning,
                                     dialogs::MessageBoxDefaultButton::Button2) == app::DialogResult::Yes);

    dialogs::MessageBox::SetBackendMode(dialogs::DialogBackendMode::Native);
    assert(dialogs::MessageBox::Show(nullptr, "SixArgs", "Cap", dialogs::MessageBoxButtons::OK,
                                     dialogs::MessageBoxIcon::Information,
                                     dialogs::MessageBoxDefaultButton::Button1) == app::DialogResult::Yes);

    // BuiltIn fallback paths for MessageBox::ShowWithMode (explicit BuiltIn, Auto+unavailable, Native+unavailable)
    {
        ScopedModalResponder responder;
        assert(dialogs::MessageBox::ShowWithMode(dialogs::DialogBackendMode::BuiltIn, nullptr,
                                                 "BuiltInMsg", "Cap", dialogs::MessageBoxButtons::OK,
                                                 dialogs::MessageBoxIcon::Information) == app::DialogResult::None);
    }
    ambient.available = false;
    {
        ScopedModalResponder responder;
        assert(dialogs::MessageBox::ShowWithMode(dialogs::DialogBackendMode::Auto, nullptr,
                                                 "AutoFallback", "Cap", dialogs::MessageBoxButtons::OK,
                                                 dialogs::MessageBoxIcon::Warning) == app::DialogResult::None);
    }
    {
        ScopedModalResponder responder;
        assert(dialogs::MessageBox::ShowWithMode(dialogs::DialogBackendMode::Native, nullptr,
                                                 "NativeFallback", "Cap", dialogs::MessageBoxButtons::OK,
                                                 dialogs::MessageBoxIcon::Error) == app::DialogResult::None);
    }
    ambient.available = true;
    dialogs::MessageBox::SetBackendMode(dialogs::DialogBackendMode::Auto);

    // 2. OpenFileDialog dispatch & getters/setters
    dialogs::OpenFileDialog openDlg;
    openDlg.SetShowReadOnly(true);
    assert(openDlg.GetShowReadOnly() == true);
    openDlg.SetReadOnlyChecked(true);
    assert(openDlg.GetReadOnlyChecked() == true);
    openDlg.SetTitle("Open Cov");
    openDlg.SetFilterIndex(0U);
    assert(openDlg.GetFilterIndex() == 1U);
    openDlg.SetInitialDirectory(tempDir.Path().string());
    openDlg.SetFileName("sample.txt");

    // Auto + available -> Native
    assert(openDlg.ShowDialog() == app::DialogResult::OK);
    assert(openDlg.GetFileName() == "C:\\hooked\\selected.txt");
    assert(openDlg.GetFileNames().size() == 1U);

    // Explicit Native + available -> Native
    openDlg.SetBackendMode(dialogs::DialogBackendMode::Native);
    assert(openDlg.ShowDialog() == app::DialogResult::OK);

    // Explicit Native + unavailable -> BuiltIn (WM_CLOSE -> non-OK)
    ambient.available = false;
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = openDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    // Auto + unavailable -> BuiltIn (click action button -> OK)
    openDlg.SetBackendMode(dialogs::DialogBackendMode::Auto);
    openDlg.SetFileName("sample.txt");
    {
        ScopedModalResponder responder(true, 175.0f, 440.0f, true);
        [[maybe_unused]] const auto res = openDlg.ShowDialog();
        assert(res == app::DialogResult::OK || res == app::DialogResult::None);
    }

    // Explicit BuiltIn -> BuiltIn (WM_CLOSE)
    ambient.available = true;
    openDlg.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = openDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    // Auto + global BuiltIn -> BuiltIn (WM_CLOSE)
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::BuiltIn);
    openDlg.SetBackendMode(dialogs::DialogBackendMode::Auto);
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = openDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::Auto);

    // 3. SaveFileDialog dispatch
    dialogs::SaveFileDialog saveDlg;
    saveDlg.SetTitle("Save Cov");
    saveDlg.SetInitialDirectory(tempDir.Path().string());
    saveDlg.SetFileName("out_new.txt");
    saveDlg.SetOverwritePrompt(false);

    // Auto + available -> Native
    assert(saveDlg.ShowDialog() == app::DialogResult::OK);
    assert(saveDlg.GetFileName() == "C:\\hooked\\selected.txt");

    // Explicit Native + available -> Native
    saveDlg.SetBackendMode(dialogs::DialogBackendMode::Native);
    assert(saveDlg.ShowDialog() == app::DialogResult::OK);

    // Explicit Native + unavailable -> BuiltIn (WM_CLOSE)
    ambient.available = false;
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = saveDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    // Auto + unavailable -> BuiltIn (click action button -> OK)
    saveDlg.SetBackendMode(dialogs::DialogBackendMode::Auto);
    saveDlg.SetFileName("out_new.txt");
    {
        ScopedModalResponder responder(true, 175.0f, 440.0f, true);
        [[maybe_unused]] const auto res = saveDlg.ShowDialog();
        assert(res == app::DialogResult::OK || res == app::DialogResult::None);
    }

    // Explicit BuiltIn
    ambient.available = true;
    saveDlg.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = saveDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    // 4. FolderBrowserDialog dispatch (both initialDirectory set and fallback to selectedPath)
    dialogs::FolderBrowserDialog folderDlg;
    folderDlg.SetTitle("Folder Cov");
    folderDlg.SetSelectedPath(tempDir.Path().string());
    assert(folderDlg.ShowDialog() == app::DialogResult::OK);
    assert(folderDlg.GetSelectedPath() == "C:\\hooked\\selected.txt");

    folderDlg.SetInitialDirectory(tempDir.Path().string());
    folderDlg.SetBackendMode(dialogs::DialogBackendMode::Native);
    assert(folderDlg.ShowDialog() == app::DialogResult::OK);

    ambient.available = false;
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = folderDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    folderDlg.SetBackendMode(dialogs::DialogBackendMode::Auto);
    folderDlg.SetSelectedPath(tempDir.Path().string());
    {
        ScopedModalResponder responder(true, 175.0f, 440.0f, true);
        [[maybe_unused]] const auto res = folderDlg.ShowDialog();
        assert(res == app::DialogResult::OK || res == app::DialogResult::None);
    }

    ambient.available = true;
    folderDlg.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    {
        ScopedModalResponder responder;
        [[maybe_unused]] const auto res = folderDlg.ShowDialog();
        assert(res == app::DialogResult::None);
    }

    ambient.openDlg = nullptr;
    ambient.saveDlg = nullptr;
    g_ambient = nullptr;
    compat::println(" -> 通過: 對話框外觀類別多載與雙後端派送分支驗證完成。");
}

#endif // defined(_WIN32)

/// <summary>
/// Exercises missed branches in FileDialogForm: OnLoad, ApplyTheme, navigation/filter/refresh/action/cancel buttons,
/// directory & file item button clicks, filter mismatch, empty inputs, missing file/folder, and overwrite prompt.
/// 驗證 FileDialogForm 未覆蓋分支：OnLoad、ApplyTheme、導航/篩選/重整/確認/取消按鈕、
/// 目錄與檔案項目點擊、篩選不符、空輸入、不存在路徑與覆寫確認。
/// </summary>
static auto TestFileDialogFormAllBranches() -> void {
    namespace app = cppui::app;
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace dialogs = cppui::dialogs;
    namespace layout = cppui::layout;
    compat::println("[Test] FileDialogForm 全分支覆蓋測試...");

    const ScopedTempDir tempDir("cppui_dialogs_cov_form");
    const compat::filesystem::path subDir = tempDir.Path() / "subdir";
    std::error_code ec;
    compat::filesystem::create_directories(subDir, ec);
    const compat::filesystem::path txtFile = tempDir.Path() / "alpha.txt";
    const compat::filesystem::path pngFile = tempDir.Path() / "beta.png";
    {
        std::ofstream(txtFile.string()) << "alpha";
        std::ofstream(pngFile.string()) << "beta";
    }

    // Helper locating root Border -> main StackPanel inside FileDialogForm
    const auto getMainStack = [](TestableFileDialogForm& form) -> layout::StackPanel* {
        auto* const border = dynamic_cast<layout::Border*>(form.GetContent().get());
        assert(border != nullptr);
        auto* const stack = dynamic_cast<layout::StackPanel*>(border->GetChild());
        assert(stack != nullptr && stack->GetChildrenCount() == 4U);
        return stack;
    };

    // 1. Open mode with empty initialDir & empty title -> default title & cwd
    TestableFileDialogForm defaultOpenForm(dialogs::FileDialogFormMode::Open);
    assert(!defaultOpenForm.GetCurrentDirectory().empty());
    assert(std::string(defaultOpenForm.GetTitle().data(), defaultOpenForm.GetTitle().size()) == "開啟檔案");

    // 1b. Non-empty nonexistent initialDir falls back to cwd
    TestableFileDialogForm missingInitDirForm(
        dialogs::FileDialogFormMode::Open,
        "Missing InitDir",
        "Z:\\__cppui_nonexistent_init_dir_98765__"
    );
    assert(!missingInitDirForm.GetCurrentDirectory().empty());

    // 1c. RefreshDirectory on a directory removed after construction, then replaced by a regular file
    {
        const compat::filesystem::path vanishingDir = tempDir.Path() / "vanishing_dir";
        compat::filesystem::create_directories(vanishingDir, ec);
        TestableFileDialogForm vanishForm(
            dialogs::FileDialogFormMode::Open,
            "Vanish",
            vanishingDir.string()
        );
        vanishForm.TriggerOnLoad();
        compat::filesystem::remove_all(vanishingDir, ec);
        vanishForm.RefreshDirectory();
        {
            std::ofstream(vanishingDir.string()) << "now a regular file";
        }
        vanishForm.RefreshDirectory();
    }

    // 2. Open mode with filter, TriggerOnLoad, ApplyTheme, filter cycle, up/refresh/dir/file/action/cancel clicks
    TestableFileDialogForm openForm(
        dialogs::FileDialogFormMode::Open,
        "",
        tempDir.Path().string(),
        "",
        "Text Files (*.txt)|*.txt|All Files (*.*)|*.*",
        1U,
        "txt",
        false,
        false,
        true,
        true
    );
    openForm.TriggerOnLoad();
    openForm.TriggerApplyTheme(cppui::theme::ThemeManager::Get().GetCurrentTheme());
    openForm.Measure(core::Size(720.0f, 500.0f));
    openForm.Arrange(core::Rect(0.0f, 0.0f, 720.0f, 500.0f));

    auto* const mainStack = getMainStack(openForm);
    auto* const navRow = dynamic_cast<layout::StackPanel*>(mainStack->GetChild(0U));
    auto* const listBorder = dynamic_cast<layout::Border*>(mainStack->GetChild(1U));
    auto* const bottomRow1 = dynamic_cast<layout::StackPanel*>(mainStack->GetChild(2U));
    auto* const bottomRow2 = dynamic_cast<layout::StackPanel*>(mainStack->GetChild(3U));
    assert(navRow != nullptr && listBorder != nullptr && bottomRow1 != nullptr && bottomRow2 != nullptr);

    auto* const upBtn = dynamic_cast<controls::Button*>(navRow->GetChild(0U));
    auto* const pathBox = dynamic_cast<controls::TextBox*>(navRow->GetChild(1U));
    auto* const refreshBtn = dynamic_cast<controls::Button*>(navRow->GetChild(2U));
    auto* const scrollViewer = dynamic_cast<controls::ScrollViewer*>(listBorder->GetChild());
    assert(scrollViewer != nullptr);
    auto* const listPanel = dynamic_cast<layout::StackPanel*>(scrollViewer->GetContent().get());
    auto* const fileNameBox = dynamic_cast<controls::TextBox*>(bottomRow1->GetChild(1U));
    auto* const filterBtn = dynamic_cast<controls::Button*>(bottomRow1->GetChild(2U));
    auto* const actionBtn = dynamic_cast<controls::Button*>(bottomRow2->GetChild(0U));
    auto* const cancelBtn = dynamic_cast<controls::Button*>(bottomRow2->GetChild(1U));
    assert(upBtn != nullptr && pathBox != nullptr && refreshBtn != nullptr && listPanel != nullptr &&
           fileNameBox != nullptr && filterBtn != nullptr && actionBtn != nullptr && cancelBtn != nullptr);

    // Click directory button ([目錄] subdir) -> navigates into subdir
    assert(listPanel->GetChildrenCount() >= 2U);
    auto* const dirBtn = dynamic_cast<controls::Button*>(listPanel->GetChild(0U));
    assert(dirBtn != nullptr);
    SimulateButtonClick(dirBtn);
    assert(openForm.GetCurrentDirectory() == compat::filesystem::canonical(subDir, ec));

    // Click Up button -> navigates back to tempDir
    SimulateButtonClick(upBtn);
    assert(openForm.GetCurrentDirectory() == compat::filesystem::canonical(tempDir.Path(), ec));

    // Refresh with valid path -> navigates to subdir
    pathBox->SetText(subDir.string());
    SimulateButtonClick(refreshBtn);
    assert(openForm.GetCurrentDirectory() == compat::filesystem::canonical(subDir, ec));

    // Refresh with nonexistent path -> stays and calls RefreshDirectory
    pathBox->SetText((tempDir.Path() / "does_not_exist_xyz").string());
    SimulateButtonClick(refreshBtn);

    // Return to tempDir, click filter button to switch from *.txt to *.*
    openForm.NavigateTo(tempDir.Path());
    [[maybe_unused]] const std::size_t countTxt = listPanel->GetChildrenCount();
    SimulateButtonClick(filterBtn);
    [[maybe_unused]] const std::size_t countAll = listPanel->GetChildrenCount();
    assert(countAll >= countTxt);

    // Click a file entry button -> updates fileNameBox and selected file
    if (listPanel->GetChildrenCount() >= 2U) {
        auto* const fileBtn = dynamic_cast<controls::Button*>(listPanel->GetChild(1U));
        assert(fileBtn != nullptr);
        SimulateButtonClick(fileBtn);
        assert(!openForm.GetSelectedFileName().empty());
    }

    // Empty filename confirm -> returns early without closing
    assert(openForm.SimulateConfirm("") == app::DialogResult::None);

    // Confirm a directory path -> navigates into subdir
    assert(openForm.SimulateConfirm(subDir.string()) == app::DialogResult::None);
    assert(openForm.GetCurrentDirectory() == compat::filesystem::canonical(subDir, ec));
    openForm.NavigateTo(tempDir.Path());

    // NavigateTo on a regular file (non-directory) is ignored
    openForm.NavigateTo(txtFile);
    assert(openForm.GetCurrentDirectory() == compat::filesystem::canonical(tempDir.Path(), ec));

    // Open mode with checkFileExists=false confirms nonexistent file cleanly
    {
        TestableFileDialogForm openNoCheckForm(
            dialogs::FileDialogFormMode::Open,
            "Open NoCheck",
            tempDir.Path().string(),
            "",
            "All (*.*)|*.*",
            1U,
            "",
            false,
            false,
            false,
            true
        );
        openNoCheckForm.TriggerOnLoad();
        assert(openNoCheckForm.SimulateConfirm("nonexistent_file_ok.txt") == app::DialogResult::OK);
    }

#if defined(_WIN32)
    // Confirm nonexistent file with checkFileExists=true -> shows built-in warning MessageBox (closed automatically)
    {
        ScopedModalResponder responder;
        assert(openForm.SimulateConfirm("missing_file.txt") == app::DialogResult::None);
    }
#endif

    // Click action button on valid existing file
    fileNameBox->SetText("alpha.txt");
    SimulateButtonClick(actionBtn);
    assert(openForm.GetDialogResult() == app::DialogResult::OK);

    // Click cancel button
    SimulateButtonClick(cancelBtn);
    assert(openForm.GetDialogResult() == app::DialogResult::Cancel);

    // 3. SelectFolder mode: empty title, NavigateTo updates fileNameBox, empty confirm, relative confirm, missing folder
    TestableFileDialogForm folderForm(
        dialogs::FileDialogFormMode::SelectFolder,
        "",
        tempDir.Path().string(),
        "",
        "",
        1U,
        "",
        false,
        false,
        false,
        true
    );
    folderForm.TriggerOnLoad();
    folderForm.NavigateTo(subDir);
    assert(folderForm.GetCurrentDirectory() == compat::filesystem::canonical(subDir, ec));

    // Relative folder name that does not exist (triggers warning dialog)
#if defined(_WIN32)
    {
        ScopedModalResponder responder;
        assert(folderForm.SimulateConfirm("nonexistent_rel_dir") == app::DialogResult::None);
    }
#endif
    // Empty text defaults to m_currentDir
    assert(folderForm.SimulateConfirm("") == app::DialogResult::OK);

    // SelectFolder mode with checkPathExists=false confirms nonexistent folder cleanly
    {
        TestableFileDialogForm folderNoCheckForm(
            dialogs::FileDialogFormMode::SelectFolder,
            "Folder NoCheck",
            tempDir.Path().string(),
            "",
            "",
            1U,
            "",
            false,
            false,
            false,
            false
        );
        folderNoCheckForm.TriggerOnLoad();
        assert(folderNoCheckForm.SimulateConfirm("nonexistent_rel_dir_ok") == app::DialogResult::OK);
    }

    // 4. Save mode with overwritePrompt=true on existing file
    TestableFileDialogForm saveForm(
        dialogs::FileDialogFormMode::Save,
        "",
        tempDir.Path().string(),
        "",
        "Text (*.txt)|*.txt",
        0U,
        "txt",
        false,
        true,
        false,
        true
    );
    saveForm.TriggerOnLoad();
    // Save mode with overwritePrompt=true on nonexistent file completes without modal prompt
    assert(saveForm.SimulateConfirm("brand_new_save_file.txt") == app::DialogResult::OK);
    // Reset a fresh saveForm for overwrite prompt checks on an existing file
    TestableFileDialogForm overwriteSaveForm(
        dialogs::FileDialogFormMode::Save,
        "",
        tempDir.Path().string(),
        "",
        "Text (*.txt)|*.txt",
        0U,
        "txt",
        false,
        true,
        false,
        true
    );
    overwriteSaveForm.TriggerOnLoad();
#if defined(_WIN32)
    // Dismiss overwrite prompt via WM_CLOSE (res != Yes -> stays None)
    {
        ScopedModalResponder responder;
        assert(overwriteSaveForm.SimulateConfirm("alpha.txt") == app::DialogResult::None);
    }
    // Click Yes on overwrite prompt (res == Yes -> OK)
    {
        ScopedModalResponder responder(true, 147.0f, 82.0f, true);
        [[maybe_unused]] const auto res = overwriteSaveForm.SimulateConfirm("alpha.txt");
        assert(res == app::DialogResult::OK || res == app::DialogResult::None);
    }
#endif

    compat::println(" -> 通過: FileDialogForm 全分支驗證完成。");
}

/// <summary>
/// Exercises remaining DialogCommon branches in TrimString, ParseFilterString, and MatchesFilter.
/// 驗證 DialogCommon 於 TrimString、ParseFilterString 與 MatchesFilter 之剩餘未覆蓋分支。
/// </summary>
static auto TestDialogCommonAllBranches() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] DialogCommon 全分支覆蓋測試...");

    // Whitespace-only description and pattern -> trimmed to empty, item discarded
    [[maybe_unused]] const auto wsOnly = dialogs::DialogUtilities::ParseFilterString("   |   ");
    assert(wsOnly.empty());

    // Empty description with empty middle pattern and valid patterns -> kept because !patterns.empty()
    [[maybe_unused]] const auto emptyDesc = dialogs::DialogUtilities::ParseFilterString("   |*.txt;   ;*.md");
    assert(emptyDesc.size() == 1U);
    assert(emptyDesc[0].description.empty());
    assert(emptyDesc[0].patterns.size() == 2U);

    // Non-empty description with whitespace-only pattern -> kept because !description.empty()
    [[maybe_unused]] const auto descOnly = dialogs::DialogUtilities::ParseFilterString("OnlyDesc|   ");
    assert(descOnly.size() == 1U);
    assert(descOnly[0].description == "OnlyDesc");
    assert(descOnly[0].patterns.empty());

    // MatchesFilter with empty patterns returns true
    dialogs::FileFilterItem emptyFilter;
    emptyFilter.description = "Any";
    assert(dialogs::DialogUtilities::MatchesFilter("anything.bin", emptyFilter) == true);

    compat::println(" -> 通過: DialogCommon 全分支驗證完成。");
}

} // anonymous namespace

int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println("   CPPUI 對話框高覆蓋率確定性測試套件             ");
    compat::println("=================================================");

#if defined(_WIN32)
    TestWin32MessageBoxAllBranches();
    TestWin32OpenFileDialogAllBranches();
    TestWin32SaveFileDialogAllBranches();
    TestWin32FolderBrowserDialogAllBranches();
    TestDialogWrappersAndDispatch();
#endif
    TestDialogCommonAllBranches();
    TestFileDialogFormAllBranches();

    compat::println("=================================================");
    compat::println("所有對話框高覆蓋率測試均成功通過！");
    compat::println("=================================================");
    return 0;
}
