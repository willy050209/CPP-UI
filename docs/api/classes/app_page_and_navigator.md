# Page、TypedPage、PageHostForm 與 Navigator 導覽架構

CPPUI 將**可設計的 UI 畫面 (`Page`)** 與 **作業系統視窗外殼 (`Form`)** 徹底解耦，使同一個畫面能依呼叫端選項，以 Android 式返回堆疊、原地遮罩浮層或獨立視窗方式呈現，並保證強型別結果回呼「**一次且僅一次**」地送達呼叫端。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::app`](../namespaces/cppui_app.md)
* **標頭檔**：
  * `include/ui/app/NavigationTypes.hpp`
  * `include/ui/app/Page.hpp`
  * `include/ui/app/PageHostForm.hpp`
  * `include/ui/app/Navigator.hpp`
  * 亦已統一匯出於 `#include <ui/App.hpp>`
* **封裝模式**：`Page`、`PageHostForm`、`Navigator` 均採用 `compat::propagate_const<std::unique_ptr<Impl>>` 深常數性 Pimpl 防火牆
* **相容性**：`C++20`, `C++23`

---

## 1. 呈現模式與導覽組態 (`NavigationTypes.hpp`)

### `PresentationMode` 列舉

| 列舉值 | 呈現方式 | 說明 |
| :--- | :--- | :--- |
| `Push` | 推入返回堆疊 | 推入宿主 `Form` 的導覽堆疊並覆蓋當前畫面（Android Back Stack），呼叫 `GoBack()` 時還原前頁。 |
| `Replace` | 原地替換 | 直接替換目前頂端畫面，不保留於返回堆疊。 |
| `ModalOverlay` | 遮罩浮層 | 疊加於 `Form::GetOverlayLayer()` 之上，攔截底層滑鼠／鍵盤／文字輸入，支援 `Escape` 或點擊遮罩取消。 |
| `NewWindow` | 非強制回應新視窗 | 以輕量級 `PageHostForm` 包裝後呼叫 `Show()`，與宿主並存並受 `closeWithOwner` 控制。 |
| `ModalWindow` | 強制回應新視窗 | 以 `PageHostForm` 包裝後呼叫 `ShowDialog(owner)`，可搭配 `Navigator::ShowModal(...)` 同步取得返回值。 |

### `NavigationOptions` / `NavigationContext` / `NavigatingFromEventArgs`

* **`NavigationOptions`**：
  * `PresentationMode mode = PresentationMode::Push`
  * `bool dismissOnBackdropClick = false`（點擊 `ModalOverlay` 背景是否取消）
  * `bool dismissOnEscape = true`（按 `Escape` 是否關閉頂層 `ModalOverlay`）
  * `core::Color backdropColor{ 0, 0, 0, 140 }`
  * `bool closeWithOwner = true`（父視窗關閉時是否自動關閉相依 `NewWindow`）
  * `std::string windowTitle{}`（空字串時採用 `Page::GetTitle()`）
  * `core::Size windowSize{ 0.0f, 0.0f }`（為 `0` 時採用 `Page::GetPreferredSize()`）
  * `FormStartPosition startPosition = FormStartPosition::CenterScreen`
* **`NavigationContext`**：傳入 `OnNavigatedTo` / `OnNavigatedFrom`，包含 `mode` 與 `isBackNavigation`。
* **`NavigatingFromEventArgs`**：傳入 `OnNavigatingFrom`，包含 `mode`、`cancel`（設為 `true` 可攔截離開或關窗）與 `isWindowClose`。

---

## 2. 畫面基底與強型別結果 (`Page.hpp`)

### `Page` 與 `TypedPage<TResult>` / `TypedPage<void>`
* **`Page`** 繼承自 `controls::ContentControl`，提供：
  * 屬性：`GetTitle`/`SetTitle`、`GetPreferredSize`/`SetPreferredSize`、`GetNavigator`、`GetHostForm`、`IsActive`、`IsDismissInProgress`、`HasPendingResult`。
  * 虛擬生命週期掛鉤：`OnNavigatedTo(const NavigationContext&)`、`OnNavigatingFrom(NavigatingFromEventArgs&)`、`OnNavigatedFrom(const NavigationContext&)`。
  * 取消與結算：`Cancel()`、`RequestClose()`、`SettleCancelled()`。
* **`TypedPage<TResult>`**：提供 `Complete(TResult value)`，保證向呼叫端回傳一次 `compat::optional<TResult>`。
* **`TypedPage<void>`**：提供無參數 `Complete()`，保證向呼叫端回傳一次完成狀態 `bool`（`true` 表正常完成、`false` 表取消／返回／關窗）。

### 單次結果結算保證 (`detail::ResultSettlement`)
透過內部執行緒安全原子旗標 `std::atomic<bool> m_settled` 保護，不論頁面經由以下哪一條路徑結束，呼叫端回呼**保證觸發一次且僅一次**：
1. 頁面主動呼叫 `Complete(value)` 或 `Complete()`（送出值或 `true`）。
2. 頁面主動呼叫 `Cancel()` / `RequestClose()`（送出 `compat::nullopt` 或 `false`）。
3. 由返回堆疊彈出（`Navigator::GoBack()`）或關閉浮層（`Navigator::DismissTopOverlay()`）。
4. 使用者點擊 `PageHostForm` 右上角 `X` 關窗（`OnFormClosed` 自動觸發單次取消結算）。
5. 宿主視窗銷毀或 `Navigator` 解構（`HandleOwnerClosed()` / `~Navigator()`）。

此外，所有 `Navigate` 皆提供 `core::LifetimeToken callerToken` 多載，當呼叫端已提前銷毀時自動略過回呼，徹底杜絕懸空回呼。

---

## 3. 輕量級視窗外殼 (`PageHostForm.hpp`)

`PageHostForm` 繼承自 `app::Form`，於 `NewWindow` 與 `ModalWindow` 模式下包裝任意未啟用之 `Page`：
* `GetHostedPage()`：取得所承載的 `Page` 指標。
* `Show()` / `ShowDialog(owner)`：首次顯示時觸發 `OnNavigatedTo`；若於 `OnNavigatedTo` 內同步完成結算，`ShowDialog` 會立即返回。
* `OnFormClosing(e)`：轉發至 `Page::OnNavigatingFrom`（由 `Complete()`/`Cancel()` 主動觸發之關閉不重複攔截）。
* `OnFormClosed(e)`：通知 `Page::OnNavigatedFrom`、解除掛載、以 `nullopt`/`false` 單次結算未完成結果，並通知所屬 `Navigator` 移除追蹤。
* `SetOwningNavigator(Navigator*)`、`SetCloseWithOwner(bool)`、`ShouldCloseWithOwner()`、`CloseByOwner()`。

---

## 4. 統一導覽控制器 (`Navigator.hpp`)

每個 `Form` 透過 `Form::GetNavigator()` 延遲建立一個專屬 `Navigator` 實例：
* **返回堆疊管理**：`SetRootPage(page)`、`GetCurrentPage()`、`GetBackStackDepth()`、`CanGoBack()`、`GoBack()`。
* **浮層與輸入攔截**：`GetOverlayCount()`、`HasActiveOverlay()`、`DismissTopOverlay()`、`HandleOverlayRawInput(e)`（在 `ModalOverlay` 啟用時阻斷底層輸入並處理 `Escape` 取消）。
* **視窗追蹤與宿主掛鉤**：`GetOpenWindowCount()`、`HandleOwnerClosing(e)`、`HandleOwnerClosed()`。
* **導覽與模態便利方法**：
  * `Navigate(std::shared_ptr<TypedPage<TResult>>, options, [callerToken], onResult)`
  * `Navigate(std::shared_ptr<Page>, options, [callerToken], onResult / onDone)`
  * `ShowModal(std::shared_ptr<TypedPage<TResult>>, options)` $\rightarrow$ 同步回傳 `compat::optional<TResult>`
  * `ShowModal(std::shared_ptr<Page>, options)` $\rightarrow$ 同步回傳 `bool`

---

## 5. 完整範例：同一 `Page` 多模式呈現

```cpp
#include <ui/App.hpp>
#include <ui/dsl/Fluent.hpp>
#include <compat/Compat.hpp>
#include <memory>
#include <string>

class RenamePage : public cppui::app::TypedPage<std::string> {
public:
    RenamePage() {
        SetTitle("重新命名");
        SetPreferredSize(360.0f, 180.0f);

        auto input = cppui::dsl::TextBox().Placeholder("輸入新名稱...").Build();
        auto okBtn = cppui::dsl::Button("確定").OnClick([this, input]() {
            Complete(std::string(input->GetText()));
        }).Build();
        auto cancelBtn = cppui::dsl::Button("取消").OnClick([this]() {
            Cancel();
        }).Build();

        SetContent(
            cppui::dsl::VStack({
                input,
                cppui::dsl::HStack({ okBtn, cancelBtn }).Spacing(8.0f).Build()
            }).Spacing(12.0f).Padding(16.0f).Build()
        );
    }
};

void PresentRenameDialog(std::shared_ptr<cppui::app::Form> mainForm) {
    auto& nav = mainForm->GetNavigator();

    // 1. Android 式推入返回堆疊
    nav.Navigate<std::string>(
        std::make_shared<RenamePage>(),
        cppui::app::NavigationOptions{ cppui::app::PresentationMode::Push },
        [](compat::optional<std::string> name) {
            if (name) {
                compat::println("Push 結果: {}", *name);
            }
        }
    );

    // 2. 原地遮罩浮層 (攔截底層輸入，Escape 可取消)
    cppui::app::NavigationOptions overlayOpts;
    overlayOpts.mode = cppui::app::PresentationMode::ModalOverlay;
    overlayOpts.dismissOnBackdropClick = true;
    nav.Navigate<std::string>(
        std::make_shared<RenamePage>(),
        overlayOpts,
        [](compat::optional<std::string> name) {
            compat::println("Overlay 是否完成: {}", name.has_value());
        }
    );

    // 3. 同步強制回應新視窗 (直接回傳 optional<std::string>)
    const auto modalResult = nav.ShowModal<std::string>(std::make_shared<RenamePage>());
    if (modalResult) {
        compat::println("ModalWindow 結果: {}", *modalResult);
    }
}
```

---

## 請參閱 (See Also)
* [`cppui::app` 命名空間](../namespaces/cppui_app.md)
* [`Form` 類別參考](app_form.md)
* [`cppui::designer` 多頁面專案文件](../namespaces/cppui_designer.md)
