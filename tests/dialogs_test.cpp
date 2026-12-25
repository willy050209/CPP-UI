// filepath: tests/dialogs_test.cpp
/**
 * @file dialogs_test.cpp
 * @brief Unit tests for dialog modules (MessageBox, OpenFileDialog, SaveFileDialog,
 *        DialogUtilities, MessageBoxForm, and FileDialogForm).
 *        對話框模組 (MessageBox, OpenFileDialog, SaveFileDialog) 單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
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
#include "ui/layout/StackPanel.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace {

/// <summary>
/// Verifies file filter string parsing algorithm (ParseFilterString).
/// 測試檔案篩選器字串解析演算法。
/// </summary>
static auto TestFilterParser() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試檔案篩選器字串解析 (ParseFilterString)...");

    // 1. Empty string
    // 1. 空字串
    [[maybe_unused]] const auto emptyRes = dialogs::DialogUtilities::ParseFilterString("");
    assert(emptyRes.empty());

    // 2. Single standard filter entry
    // 2. 標準單一項目
    [[maybe_unused]] const auto singleRes = dialogs::DialogUtilities::ParseFilterString("Text Files (*.txt)|*.txt");
    assert(singleRes.size() == 1);
    assert(singleRes[0].description == "Text Files (*.txt)");
    assert(singleRes[0].patterns.size() == 1);
    assert(singleRes[0].patterns[0] == "*.txt");

    // 3. Multiple filter entries and multiple extensions
    // 3. 多重篩選項目與多重副檔名
    [[maybe_unused]] const auto multiRes = dialogs::DialogUtilities::ParseFilterString(
        "Text Files (*.txt)|*.txt|Image Files (*.png;*.jpg)|*.png;*.jpg|All Files (*.*)|*.*"
    );
    assert(multiRes.size() == 3);
    assert(multiRes[0].description == "Text Files (*.txt)");
    assert(multiRes[0].patterns[0] == "*.txt");

    assert(multiRes[1].description == "Image Files (*.png;*.jpg)");
    assert(multiRes[1].patterns.size() == 2);
    assert(multiRes[1].patterns[0] == "*.png");
    assert(multiRes[1].patterns[1] == "*.jpg");

    assert(multiRes[2].description == "All Files (*.*)");
    assert(multiRes[2].patterns.size() == 1);
    assert(multiRes[2].patterns[0] == "*.*");

    // 4. Leading/trailing whitespace tolerance
    // 4. 前後空白容錯
    [[maybe_unused]] const auto spaceRes = dialogs::DialogUtilities::ParseFilterString("  Logs (*.log)  |  *.log ; *.txt  ");
    assert(spaceRes.size() == 1);
    assert(spaceRes[0].description == "Logs (*.log)");
    assert(spaceRes[0].patterns.size() == 2);
    assert(spaceRes[0].patterns[0] == "*.log");
    assert(spaceRes[0].patterns[1] == "*.txt");

    compat::println(" -> 通過: 篩選器解析正確。");
}

/// <summary>
/// Verifies filename wildcard and filter pattern matching (MatchesPattern &amp; MatchesFilter).
/// 測試檔名萬用字元與篩選條件匹配演算法。
/// </summary>
static auto TestPatternAndFilterMatching() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試萬用字元與樣式比對 (MatchesPattern & MatchesFilter)...");

    // 1. Wildcard *.* and *
    // 1. *.* 與 *
    assert(dialogs::DialogUtilities::MatchesPattern("foo.txt", "*.*") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("foo", "*") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("foo.tar.gz", "*.*") == true);

    // 2. Exact and case-insensitive extension matching
    // 2. 副檔名精確與大小寫不敏感匹配
    assert(dialogs::DialogUtilities::MatchesPattern("document.txt", "*.txt") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("DOCUMENT.TXT", "*.txt") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("document.TXT", "*.txt") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("document.pdf", "*.txt") == false);

    // 3. Single-character '?' wildcard
    // 3. 問號萬用字元
    assert(dialogs::DialogUtilities::MatchesPattern("data1.log", "data?.log") == true);
    assert(dialogs::DialogUtilities::MatchesPattern("data12.log", "data?.log") == false);

    // 4. Composite filter item check
    // 4. 複合樣式篩選項檢驗
    dialogs::FileFilterItem item;
    item.description = "Images";
    item.patterns = { "*.png", "*.jpg", "*.jpeg" };

    assert(dialogs::DialogUtilities::MatchesFilter("pic.png", item) == true);
    assert(dialogs::DialogUtilities::MatchesFilter("photo.JPG", item) == true);
    assert(dialogs::DialogUtilities::MatchesFilter("banner.jpeg", item) == true);
    assert(dialogs::DialogUtilities::MatchesFilter("vector.svg", item) == false);

    compat::println(" -> 通過: 樣式比對符合預期。");
}

/// <summary>
/// Verifies pure-function default extension appending (EnsureExtension).
/// 測試路徑預設副檔名補齊純函數。
/// </summary>
static auto TestEnsureExtension() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試預設副檔名補齊 (EnsureExtension)...");

    assert(dialogs::DialogUtilities::EnsureExtension("test", "txt") == "test.txt");
    assert(dialogs::DialogUtilities::EnsureExtension("test", ".txt") == "test.txt");
    assert(dialogs::DialogUtilities::EnsureExtension("test.txt", "txt") == "test.txt");
    assert(dialogs::DialogUtilities::EnsureExtension("test.dat", "txt") == "test.dat");
    assert(dialogs::DialogUtilities::EnsureExtension("dir.sub/file", "txt") == "dir.sub/file.txt");
    assert(dialogs::DialogUtilities::EnsureExtension("dir.sub/file.png", "txt") == "dir.sub/file.png");

    compat::println(" -> 通過: 副檔名補齊正確。");
}

/// <summary>
/// Verifies human-readable file size formatting (FormatFileSize).
/// 測試檔案大小易讀字串格式化。
/// </summary>
static auto TestFormatFileSize() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試檔案大小格式化 (FormatFileSize)...");

    assert(dialogs::DialogUtilities::FormatFileSize(512ULL) == "512 B");
    assert(dialogs::DialogUtilities::FormatFileSize(1024ULL) == "1.0 KB");
    assert(dialogs::DialogUtilities::FormatFileSize(1024ULL * 1024ULL * 2ULL) == "2.00 MB");
    assert(dialogs::DialogUtilities::FormatFileSize(1024ULL * 1024ULL * 1024ULL * 3ULL) == "3.00 GB");

    compat::println(" -> 通過: 大小格式化符合預期。");
}

/// <summary>
/// Verifies FileDialog, OpenFileDialog, and SaveFileDialog properties and Reset contracts.
/// 測試 FileDialog、OpenFileDialog 與 SaveFileDialog 基本屬性與重設契約。
/// </summary>
static auto TestFileDialogPropertiesAndReset() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試 FileDialog 家族屬性與 Reset 契約...");

    // OpenFileDialog
    dialogs::OpenFileDialog openDlg;
    assert(openDlg.GetCheckFileExists() == true);
    assert(openDlg.GetMultiselect() == false);
    assert(openDlg.GetFilterIndex() == 1);
    assert(openDlg.GetBackendMode() == dialogs::DialogBackendMode::Auto);

    openDlg.SetTitle("自訂開檔標題");
    openDlg.SetInitialDirectory("/custom/dir");
    openDlg.SetFileName("my_file.txt");
    openDlg.SetFilter("Text Files (*.txt)|*.txt");
    openDlg.SetFilterIndex(2);
    openDlg.SetMultiselect(true);
    openDlg.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);

    assert(openDlg.GetTitle() == "自訂開檔標題");
    assert(openDlg.GetInitialDirectory() == "/custom/dir");
    assert(openDlg.GetFileName() == "my_file.txt");
    assert(openDlg.GetFilter() == "Text Files (*.txt)|*.txt");
    assert(openDlg.GetFilterIndex() == 2);
    assert(openDlg.GetMultiselect() == true);
    assert(openDlg.GetBackendMode() == dialogs::DialogBackendMode::BuiltIn);

    openDlg.Reset();
    assert(openDlg.GetTitle().empty());
    assert(openDlg.GetInitialDirectory().empty());
    assert(openDlg.GetFileName().empty());
    assert(openDlg.GetFilter().empty());
    assert(openDlg.GetFilterIndex() == 1);
    assert(openDlg.GetMultiselect() == false);
    assert(openDlg.GetCheckFileExists() == true);
    assert(openDlg.GetBackendMode() == dialogs::DialogBackendMode::Auto);

    // SaveFileDialog
    dialogs::SaveFileDialog saveDlg;
    assert(saveDlg.GetOverwritePrompt() == true);
    assert(saveDlg.GetCreatePrompt() == false);
    assert(saveDlg.GetFilterIndex() == 1);

    saveDlg.SetDefaultExt("json");
    saveDlg.SetOverwritePrompt(false);
    saveDlg.SetCreatePrompt(true);

    assert(saveDlg.GetDefaultExt() == "json");
    assert(saveDlg.GetOverwritePrompt() == false);
    assert(saveDlg.GetCreatePrompt() == true);

    saveDlg.Reset();
    assert(saveDlg.GetDefaultExt().empty());
    assert(saveDlg.GetOverwritePrompt() == true);
    assert(saveDlg.GetCreatePrompt() == false);

    compat::println(" -> 通過: 屬性與 Reset 重設行為完全正確。");
}

/// <summary>
/// Verifies global DialogManager and MessageBox backend mode switching.
/// 測試對話框後端模式切換機制。
/// </summary>
static auto TestDialogBackendModeSwitching() -> void {
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試後端切換 (DialogManager & MessageBox 後端)...");

    // Global default backend mode
    // 全域模式設定
    assert(dialogs::DialogManager::GetDefaultBackendMode() == dialogs::DialogBackendMode::Auto);
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::BuiltIn);
    assert(dialogs::DialogManager::GetDefaultBackendMode() == dialogs::DialogBackendMode::BuiltIn);
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::Native);
    assert(dialogs::DialogManager::GetDefaultBackendMode() == dialogs::DialogBackendMode::Native);
    dialogs::DialogManager::SetDefaultBackendMode(dialogs::DialogBackendMode::Auto);

    // MessageBox backend mode
    // MessageBox 後端設定
    assert(dialogs::MessageBox::GetBackendMode() == dialogs::DialogBackendMode::Auto);
    dialogs::MessageBox::SetBackendMode(dialogs::DialogBackendMode::BuiltIn);
    assert(dialogs::MessageBox::GetBackendMode() == dialogs::DialogBackendMode::BuiltIn);
    dialogs::MessageBox::SetBackendMode(dialogs::DialogBackendMode::Auto);

    compat::println(" -> 通過: 後端模式切換正確無誤。");
}

/// <summary>
/// Verifies themed built-in MessageBoxForm construction and simulated button clicks.
/// 測試純 CPPUI 主題 MessageBoxForm 視窗建構與模擬按鈕點擊結果。
/// </summary>
static auto TestMessageBoxFormBuiltIn() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試純 CPPUI MessageBoxForm 建立與按鈕操作...");

    // 1. OK mode
    // 1. OK 模式
    dialogs::MessageBoxForm okBox(
        "操作已成功完成！", "通知", dialogs::MessageBoxButtons::OK, dialogs::MessageBoxIcon::Information
    );
    assert(okBox.GetMessageText() == "操作已成功完成！");
    assert(okBox.GetButtons() == dialogs::MessageBoxButtons::OK);
    assert(okBox.GetIcon() == dialogs::MessageBoxIcon::Information);
    assert(okBox.GetDialogResult() == app::DialogResult::None);

    okBox.SimulateButtonClick(app::DialogResult::OK);
    assert(okBox.GetDialogResult() == app::DialogResult::OK);

    // 2. YesNo mode
    // 2. YesNo 模式
    dialogs::MessageBoxForm yesNoBox(
        "是否確定要刪除此檔案？", "確認", dialogs::MessageBoxButtons::YesNo, dialogs::MessageBoxIcon::Question
    );
    assert(yesNoBox.GetButtons() == dialogs::MessageBoxButtons::YesNo);
    yesNoBox.SimulateButtonClick(app::DialogResult::No);
    assert(yesNoBox.GetDialogResult() == app::DialogResult::No);

    // 3. RetryCancel mode
    // 3. RetryCancel 模式
    dialogs::MessageBoxForm retryBox(
        "連線失敗，是否重試？", "錯誤", dialogs::MessageBoxButtons::RetryCancel, dialogs::MessageBoxIcon::Error
    );
    retryBox.SimulateButtonClick(app::DialogResult::Retry);
    assert(retryBox.GetDialogResult() == app::DialogResult::Retry);

    compat::println(" -> 通過: MessageBoxForm 程式化行為正確。");
}

/// <summary>
/// Verifies themed built-in FileDialogForm directory traversal and file selection outcomes.
/// 測試純 CPPUI 主題 FileDialogForm 檔案瀏覽與操作結果。
/// </summary>
static auto TestFileDialogFormBuiltIn() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試純 CPPUI FileDialogForm 目錄走訪與檔案選取...");

    // Set up temporary test directory
    // 建立臨時測試環境
    const compat::filesystem::path tempDir = compat::filesystem::temp_directory_path() / "cppui_dialog_test";
    std::error_code ec;
    compat::filesystem::create_directories(tempDir, ec);

    const compat::filesystem::path file1 = tempDir / "doc1.txt";
    const compat::filesystem::path file2 = tempDir / "photo.png";

    {
        std::ofstream ofs1(file1.string());
        ofs1 << "Hello CPPUI File Dialog!";
        std::ofstream ofs2(file2.string());
        ofs2 << "Binary PNG Data";
    }

    // 1. Open file mode
    // 1. 開啟檔案模式 (Open)
    dialogs::FileDialogForm openForm(
        dialogs::FileDialogFormMode::Open,
        "測試開啟",
        tempDir.string(),
        "",
        "Text Files (*.txt)|*.txt|All Files (*.*)|*.*",
        1,
        "txt",
        false,
        false,
        true, // checkFileExists
        true
    );

    assert(openForm.GetCurrentDirectory() == tempDir);

    // Simulate confirming an existing file
    // 模擬確認現有檔案
    [[maybe_unused]] const auto openRes = openForm.SimulateConfirm("doc1.txt");
    assert(openRes == app::DialogResult::OK);
    assert(openForm.GetSelectedFileName() == file1.string());
    assert(openForm.GetSelectedFileNames().size() == 1);
    assert(openForm.GetSelectedFileNames()[0] == file1.string());

    // 2. Save file mode (auto-appends default extension)
    // 2. 儲存檔案模式 (Save) - 自動補齊副檔名
    dialogs::FileDialogForm saveForm(
        dialogs::FileDialogFormMode::Save,
        "測試儲存",
        tempDir.string(),
        "",
        "Text Files (*.txt)|*.txt",
        1,
        "txt",
        false,
        false, // Disable overwrite prompt for direct test verification / 不提示覆寫以供直接驗證
        false,
        true
    );

    [[maybe_unused]] const auto saveRes = saveForm.SimulateConfirm("new_document");
    assert(saveRes == app::DialogResult::OK);
    const compat::filesystem::path expectedSavePath = tempDir / "new_document.txt";
    assert(saveForm.GetSelectedFileName() == expectedSavePath.string());

    // 3. Cancel action
    // 3. 取消動作
    dialogs::FileDialogForm cancelForm(
        dialogs::FileDialogFormMode::Open,
        "測試取消",
        tempDir.string(),
        "",
        "*.*",
        1,
        ""
    );
    cancelForm.SimulateCancel();
    assert(cancelForm.GetDialogResult() == app::DialogResult::Cancel);

    // Clean up temporary directory
    // 清理臨時目錄
    compat::filesystem::remove_all(tempDir, ec);

    compat::println(" -> 通過: FileDialogForm 程式化走訪與選取完全正確。");
}

/// <summary>
/// Verifies folder navigation and Button self-destruction safety inside OnClick (anti-UAF).
/// 測試資料夾瀏覽切換與按鈕點擊解構安全性 (防範 UAF)。
/// </summary>
static auto TestFolderNavigationAndClickSafety() -> void {
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace layout = cppui::layout;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試資料夾切換導航與 Click 回呼解構安全性 (防範 UAF)...");

    const compat::filesystem::path tempDir = compat::filesystem::temp_directory_path() / "cppui_folder_nav_test";
    const compat::filesystem::path subDir = tempDir / "child_folder";
    std::error_code ec;
    compat::filesystem::create_directories(subDir, ec);

    std::error_code canonEc;
    [[maybe_unused]] compat::filesystem::path expectedTempDir = compat::filesystem::canonical(tempDir, canonEc);
    if (canonEc) {
        expectedTempDir = tempDir;
        canonEc.clear();
    }
    [[maybe_unused]] compat::filesystem::path expectedSubDir = compat::filesystem::canonical(subDir, canonEc);
    if (canonEc) {
        expectedSubDir = subDir;
    }

    std::ofstream((subDir / "nested.txt").string()) << "Nested Content";

    dialogs::FileDialogForm form(
        dialogs::FileDialogFormMode::Open,
        "導航測試",
        tempDir.string(),
        "",
        "*.*"
    );

    assert(form.GetCurrentDirectory() == tempDir || form.GetCurrentDirectory() == expectedTempDir);

    // 1. Navigate into child directory
    // 1. 切換至子目錄
    form.NavigateTo(subDir);
    assert(form.GetCurrentDirectory() == expectedSubDir);

    // 2. Navigate back to parent directory
    // 2. 切換回父目錄
    form.NavigateTo(tempDir);
    assert(form.GetCurrentDirectory() == expectedTempDir);

    // 3. Test Button clearing its own parent container inside OnClick (UAF regression scenario)
    // 3. 測試按鈕於 OnClick 中清除自身所屬容器子元件 (模擬原先引發 UAF 的時序)
    const auto panel = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
    const auto btn = std::make_shared<controls::Button>("SelfDestruct");
    btn->SetWidth(100.0f);
    btn->SetHeight(30.0f);
    panel->AddChild(btn);

    panel->Measure(core::Size(200.0f, 200.0f));
    panel->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));

    bool clickInvoked = false;
    btn->OnClick([&panel, &clickInvoked]() -> void {
        clickInvoked = true;
        // Clear children! If Button accesses `this` after RaiseClick, UAF occurs
        // 清空按鈕！如果 Button 在 RaiseClick 後存取 this，將會引發 UAF 崩潰
        panel->ClearChildren();
    });

    // Simulate mouse press
    // 模擬滑鼠按下
    input::PointerEventArgs pressArgs(
        input::StandardEvents::PointerPressed,
        btn.get(),
        core::Point(10.0f, 10.0f),
        pal::RawMouseButton::Left,
        pal::KeyModifiers::None
    );
    input::EventRoute pressRoute(btn.get());
    pressRoute.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, pressArgs);

    // Simulate mouse release
    // 模擬滑鼠放開
    input::PointerEventArgs releaseArgs(
        input::StandardEvents::PointerReleased,
        btn.get(),
        core::Point(10.0f, 10.0f),
        pal::RawMouseButton::Left,
        pal::KeyModifiers::None
    );
    input::EventRoute releaseRoute(btn.get());
    releaseRoute.Dispatch(input::StandardEvents::PreviewPointerReleased, input::StandardEvents::PointerReleased, releaseArgs);

    assert(clickInvoked == true);
    assert(panel->GetChildrenCount() == 0);

    compat::filesystem::remove_all(tempDir, ec);

    compat::println(" -> 通過: 資料夾切換與 Button 於 Click 中安全解構無 UAF。");
}

/// <summary>
/// Verifies FolderBrowserDialog properties and FileDialogForm SelectFolder mode.
/// 測試 FolderBrowserDialog 屬性與 FileDialogForm SelectFolder 模式。
/// </summary>
static auto TestFolderBrowserDialogAndSelectFolderMode() -> void {
    namespace app = cppui::app;
    namespace dialogs = cppui::dialogs;
    compat::println("[Test] 測試 FolderBrowserDialog 與 FileDialogForm SelectFolder 模式...");

    dialogs::FolderBrowserDialog fbd;
    fbd.SetTitle("選擇匯出資料夾");
    fbd.SetInitialDirectory("C:\\Temp");
    fbd.SetSelectedPath("C:\\Temp\\Out");
    fbd.SetCheckPathExists(false);
    fbd.SetBackendMode(dialogs::DialogBackendMode::BuiltIn);

    assert(fbd.GetTitle() == "選擇匯出資料夾");
    assert(fbd.GetInitialDirectory() == "C:\\Temp");
    assert(fbd.GetSelectedPath() == "C:\\Temp\\Out");
    assert(fbd.GetCheckPathExists() == false);
    assert(fbd.GetBackendMode() == dialogs::DialogBackendMode::BuiltIn);

    fbd.Reset();
    assert(fbd.GetTitle().empty());
    assert(fbd.GetSelectedPath().empty());
    assert(fbd.GetCheckPathExists() == true);

    const compat::filesystem::path tempDir = compat::filesystem::temp_directory_path() / "cppui_select_folder_test";
    const compat::filesystem::path subDir = tempDir / "export_target";
    std::error_code ec;
    compat::filesystem::create_directories(subDir, ec);

    dialogs::FileDialogForm folderForm(
        dialogs::FileDialogFormMode::SelectFolder,
        "選擇匯出目標",
        tempDir.string(),
        subDir.string(),
        "",
        1U,
        "",
        false,
        false,
        false,
        true
    );

    [[maybe_unused]] const auto res = folderForm.SimulateConfirm(subDir.string());
    assert(res == app::DialogResult::OK);
    assert(folderForm.GetSelectedFileName() == subDir.string());

    compat::filesystem::remove_all(tempDir, ec);
    compat::println(" -> 通過: FolderBrowserDialog 與 SelectFolder 模式驗證成功。");
}

} // anonymous namespace

int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println("      CPPUI 對話框系統模組單元測試套件          ");
    compat::println("=================================================");

    TestFilterParser();
    TestPatternAndFilterMatching();
    TestEnsureExtension();
    TestFormatFileSize();
    TestFileDialogPropertiesAndReset();
    TestDialogBackendModeSwitching();
    TestMessageBoxFormBuiltIn();
    TestFileDialogFormBuiltIn();
    TestFolderNavigationAndClickSafety();
    TestFolderBrowserDialogAndSelectFolderMode();

    compat::println("=================================================");
    compat::println("所有對話框系統單元測試均成功通過 (100% Passed)！");
    compat::println("=================================================");
    return 0;
}
