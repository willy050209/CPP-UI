# FolderBrowserDialog 類別 (cppui::dialogs::FolderBrowserDialog)

資料夾選擇對話方塊，繼承自 [`CommonDialog`](dialogs_filedialog.md#1-commondialog-抽象基底類別)。遵循 CPPUI 雙後端混合派送架構：Windows 下預設優先採用原生 COM `IFileOpenDialog`（啟用 `FOS_PICKFOLDERS`），Linux/WSL 或 `BuiltIn` 測試模式下透明切換為純 CPPUI 佈景主題視窗 (`FileDialogForm`)。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::dialogs`](../namespaces/cppui_dialogs.md)
* **標頭檔**：`#include <ui/dialogs/FolderBrowserDialog.hpp>`（已納入 `#include <ui/Dialogs.hpp>`）
* **繼承關係**：繼承自 [`CommonDialog`](dialogs_filedialog.md#1-commondialog-抽象基底類別)
* **相容性**：`C++20`, `C++23`

---

## 語法 (Syntax)

```cpp
namespace cppui {
namespace dialogs {

class FolderBrowserDialog : public CommonDialog {
public:
    FolderBrowserDialog();
    ~FolderBrowserDialog() override = default;

    COMPAT_NODISCARD auto GetTitle() const noexcept -> compat::string_view;
    auto SetTitle(compat::string_view title) -> void;

    COMPAT_NODISCARD auto GetInitialDirectory() const noexcept -> compat::string_view;
    auto SetInitialDirectory(compat::string_view dir) -> void;

    COMPAT_NODISCARD auto GetSelectedPath() const noexcept -> compat::string_view;
    auto SetSelectedPath(compat::string_view path) -> void;

    COMPAT_NODISCARD auto GetCheckPathExists() const noexcept -> bool;
    auto SetCheckPathExists(bool check) noexcept -> void;

    COMPAT_NODISCARD auto GetBackendMode() const noexcept -> DialogBackendMode;
    auto SetBackendMode(DialogBackendMode mode) noexcept -> void;

    auto ShowDialog(std::shared_ptr<app::Form> owner = nullptr) -> app::DialogResult override;
    auto Reset() -> void override;
};

} // namespace dialogs
} // namespace cppui
```

---

## 屬性與方法說明

| 方法 | 說明 |
| :--- | :--- |
| `GetTitle()` / `SetTitle(title)` | 取得或設定對話框視窗標題。 |
| `GetInitialDirectory()` / `SetInitialDirectory(dir)` | 取得或設定開啟時定位的起始目錄路徑。 |
| `GetSelectedPath()` / `SetSelectedPath(path)` | 取得使用者最終確認的資料夾路徑，或於開啟前指定預選路徑。 |
| `GetCheckPathExists()` / `SetCheckPathExists(check)` | 預設為 `true`；指定是否檢查所選目錄必須存在。 |
| `GetBackendMode()` / `SetBackendMode(mode)` | 取得或設定後端派送模式（`Auto`、`Native`、`BuiltIn`）。 |
| `ShowDialog(owner)` | 顯示強制回應資料夾選擇對話框，確認回傳 `DialogResult::OK`，取消回傳 `DialogResult::Cancel`。 |
| `Reset()` | 將所有屬性重設為預設值。 |

---

## 雙後端行為說明

* **Windows (`Auto` / `Native`)**：呼叫 COM `IFileOpenDialog` 並設定 `FOS_PICKFOLDERS`，提供完整的 Windows 原生資料夾瀏覽體驗。
* **Linux / WSL / `BuiltIn`**：透過純 CPPUI 佈景主題視窗 [`FileDialogForm`](dialogs_filedialogform.md) 呈現，自動套用當前 `ThemeManager` 主題色彩並支援 CI 無阻塞測試。

---

## 範例程式碼 (Example)

```cpp
#include <ui/Dialogs.hpp>
#include <compat/Compat.hpp>

void ChooseExportFolder(std::shared_ptr<cppui::app::Form> owner) {
    cppui::dialogs::FolderBrowserDialog dialog;
    dialog.SetTitle("選擇 CMake 專案匯出目錄");
    dialog.SetInitialDirectory(".");
    dialog.SetCheckPathExists(true);

    if (dialog.ShowDialog(owner) == cppui::app::DialogResult::OK) {
        compat::println("已選取匯出目錄: {}", dialog.GetSelectedPath());
    }
}
```

---

## 請參閱 (See Also)
* [`cppui::dialogs` 命名空間](../namespaces/cppui_dialogs.md)
* [`OpenFileDialog`](dialogs_openfiledialog.md) / [`SaveFileDialog`](dialogs_savefiledialog.md)
* [`對話方塊與檔案選取器實戰指南`](../guides/dialogs_and_file_picker_guide.md)
