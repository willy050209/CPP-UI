# cppui::app 命名空間

- **標頭檔目錄**: `include/ui/app/`

---

## 概述

`cppui::app` 命名空間提供 CPPUI 框架的現代化應用程式生命週期管理、訊息調度、表單視窗控制器以及 Generic Host 應用程式構建器。此層級封裝底層平台訊息泵與視窗事件，為應用程式提供如 .NET `System.Windows.Forms.Application`、`System.Windows.Forms.Form` 與現代 `HostApplicationBuilder` 般簡潔、直覺且具備依賴注入支持的開發體驗。

---

## 包含型別與類別

| 型別名稱 | 標頭檔 | 說明 |
| :--- | :--- | :--- |
| [`Application`](../classes/app_application.md) | `Application.hpp` | 密封型靜態應用程式中樞，負責主訊息循環調度、全域狀態管理與 IoC 依賴反轉容器對接。 |
| [`Dispatcher`](../classes/app_dispatcher.md) | `Dispatcher.hpp` | UI 執行緒非同步事件調度器，支援執行緒安全任務派發與執行緒親和性判定。 |
| [`Form`](../classes/app_form.md) | `Form.hpp` | 現代桌面頂層視窗控制器，封裝底層平台視窗、雙階段排版、延遲建立 `Navigator` 與完整生命週期事件。 |
| [`Page` / `TypedPage<TResult>`](../classes/app_page_and_navigator.md#2-畫面基底與強型別結果-pagehpp) | `Page.hpp` | 與作業系統視窗外殼解耦之可設計畫面基底與強型別單次結果回傳頁面（含 `TypedPage<void>` 特化）。 |
| [`PageHostForm`](../classes/app_page_and_navigator.md#3-輕量級視窗外殼-pagehostformhpp) | `PageHostForm.hpp` | 輕量級 `Form` 外殼，於 `NewWindow` / `ModalWindow` 模式下承載 `Page` 並保證生命週期與單次結果結算。 |
| [`Navigator`](../classes/app_page_and_navigator.md#4-統一導覽控制器-navigatorhpp) | `Navigator.hpp` | 統一導覽控制器，管理 Android 式返回堆疊、輸入攔截式 `ModalOverlay`、相依子視窗追蹤與同步 `ShowModal`。 |
| [`PresentationMode`](../classes/app_page_and_navigator.md#presentationmode-列舉) | `NavigationTypes.hpp` | 頁面呈現模式列舉 (`Push`, `Replace`, `ModalOverlay`, `NewWindow`, `ModalWindow`)。 |
| [`NavigationOptions`](../classes/app_page_and_navigator.md#navigationoptions--navigationcontext--navigatingfromeventargs) | `NavigationTypes.hpp` | 頁面呈現、遮罩背景點擊/`Escape` 關閉、隨父視窗關閉與視窗標題尺寸覆寫組態。 |
| [`NavigationContext`](../classes/app_page_and_navigator.md#navigationoptions--navigationcontext--navigatingfromeventargs) | `NavigationTypes.hpp` | 傳入 `Page::OnNavigatedTo` / `OnNavigatedFrom` 之導覽上下文資訊。 |
| [`NavigatingFromEventArgs`](../classes/app_page_and_navigator.md#navigationoptions--navigationcontext--navigatingfromeventargs) | `NavigationTypes.hpp` | 傳入 `Page::OnNavigatingFrom` 之離開攔截事件參數（支援 `cancel = true` 取消離開或關窗）。 |
| [`Timer`](../classes/app_timer.md) | `Timer.hpp` | 在使用者自訂間隔內週期性觸發事件之 UI 執行緒親和性計時器 (對標 WinForms Timer)。 |
| [`AppBuilder`](../classes/app_appbuilder.md) | `AppBuilder.hpp` | 應用程式 Host 構建器，提供鏈式服務配置、渲染平台選擇與依賴注入容器註冊。 |
| [`AppHost`](../classes/app_appbuilder.md) | `AppBuilder.hpp` | 構建完成之應用程式宿主，負責解析目標 Form 並啟動主循環。 |
| [`FormClosingEventArgs`](../classes/app_formeventargs.md) | `FormEventArgs.hpp` | 表單即將關閉事件參數，支援藉由 `Cancel = true` 攔截取消關閉行為。 |
| [`FormClosedEventArgs`](../classes/app_formeventargs.md) | `FormEventArgs.hpp` | 表單完成關閉事件參數。 |
| [`PlatformBackend`](../classes/app_application.md#platformbackend) | `PlatformBackend.hpp` | 渲染後端平台列舉 (`Win32`, `Skia`)。 |
| [`ShutdownMode`](../classes/app_application.md#shutdownmode) | `Application.hpp` | 應用程式終止策略列舉 (`OnMainWindowClose`, `OnLastWindowClose`, `OnExplicitShutdown`)。 |
| [`DialogResult`](../classes/app_formeventargs.md) | `FormEventArgs.hpp` | 模態對話方塊回傳結果列舉 (`None`, `OK`, `Cancel`, `Yes`, `No` 等)。 |
| [`WindowState`](../classes/app_formeventargs.md) | `FormEventArgs.hpp` | 視窗呈現狀態列舉 (`Normal`, `Minimized`, `Maximized`)。 |
| [`FormStartPosition`](../classes/app_formeventargs.md) | `FormEventArgs.hpp` | 視窗初始呈現位置列舉 (`CenterScreen`, `Manual`, `WindowsDefault`)。 |

---

## 典型使用模式

### 1. 直覺極簡啟動
```cpp
#include "ui/app/Application.hpp"
#include "MyForm.hpp"

int main() {
    return cppui::app::Application::Run(new MyForm());
}
```

### 2. 現代 Generic Host 與 IoC 注入啟動
```cpp
#include "ui/app/Application.hpp"
#include "ui/app/AppBuilder.hpp"
#include "MyForm.hpp"

int main() {
    auto builder = cppui::app::Application::CreateBuilder();
    builder.UseSkia(); // 切換為 Skia 向量繪圖核心後端
    builder.Services().AddSingleton<IMyService, MyServiceImpl>();
    builder.Services().AddTransient<MyForm>();

    auto app = builder.Build();
    return app.Run<MyForm>();
}
```

### 3. 非同步事件調度 (Dispatcher Post)
```cpp
#include "ui/app/Application.hpp"
#include <thread>

void FetchDataInBackground() {
    std::thread([]() {
        auto data = DownloadNetworkData();

        // 跨執行緒安全切回 UI 主執行緒
        cppui::app::Application::Post([data]() {
            myGrid->UpdateContent(data);
        });
    }).detach();
}
```

### 4. UI 執行緒週期性計時器 (Timer)
```cpp
#include "ui/app/Timer.hpp"

// 建立 1000ms 間隔的計時器
auto timer = std::make_shared<cppui::app::Timer>(1000);

timer->OnTick([](cppui::app::Timer& sender) {
    // 此回呼保證運行於 UI 主執行緒，可直接安全更新 UI
    UpdateLiveStatus();
});

timer->Start();
```

### 5. 解耦頁面與多模式導覽 (Page & Navigator)
```cpp
#include "ui/App.hpp"

auto form = std::make_shared<cppui::app::Form>();
form->SetRootPage(std::make_shared<HomePage>());

// 以遮罩浮層呈現設定頁並接收單次強型別返回值
cppui::app::NavigationOptions opts;
opts.mode = cppui::app::PresentationMode::ModalOverlay;
opts.dismissOnEscape = true;

form->GetNavigator().Navigate<std::string>(
    std::make_shared<SettingsPage>(),
    opts,
    [](compat::optional<std::string> selectedProfile) {
        if (selectedProfile) {
            // 僅於正常呼叫 Complete() 時有值；取消、返回或按 Escape 時為 compat::nullopt
        }
    }
);
```

