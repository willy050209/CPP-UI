# CPPUI API 參考文件 (API Reference)

歡迎查閱 **CPPUI** 跨平台高效能現代 C++ UI 框架的官方 API 參考文件。本文件體系比照微軟 **MSDN / Microsoft Learn** 規範編寫，提供完整的型別定義、語法宣告、參數說明、微架構備註與實例程式碼。

---

## 1. 架構分層與模組索引 (Architecture & Module Index)

CPPUI 採用嚴格解耦的分層架構設計，自底向上分為平台抽象層 (PAL)、繪圖與命令錄製層 (Rendering)、核心幾何資料型別 (Core)、排版容器 (Layout)、文字管線 (Text)、路由輸入與焦點中樞 (Input)、核心控制項與排版網格 (Controls & Grid)、宣告式 RAD DSL 與響應式信號 (DSL & Reactive) 以及向下相容層 (Compat)：

```mermaid
graph TD
    subgraph DesignerLayer["視覺化表單設計器層 (cppui::designer)"]
        Proj["ProjectDocument & ProjectSerializer (v2.0.0 / v1.0.0)"]
        AST["FormDocumentNode & WidgetNode (核心領域 AST)"]
        Codegen["FormCodegenPipeline & Emitters (代碼生成)"]
        Surface["DesignSurface & AdornerOverlay (設計表面)"]
        Inspector["InspectorPanel (屬性與事件檢查器)"]
        Preview["LiveCodePreviewPanel & LiveFormRunner (預覽與試運行)"]
        Exporter["ProjectExporter (單/多頁 CMake 專案匯出)"]
    end

    subgraph AppLayer["應用程式與導覽層 (cppui::app)"]
        AppHub["Application / Dispatcher / Form / Timer"]
        Nav["Page / TypedPage / PageHostForm / Navigator"]
    end

    subgraph IoLayer["跨平台硬體通訊層 (cppui::io)"]
        Serial["SerialPort / ISerialTransport"]
        BT["BluetoothPort / IBluetoothTransport"]
    end

    subgraph DSLLayer["宣告式與響應式層 (cppui::dsl & reactive)"]
        Fluent["UIBuilder<T> (Fluent RAD DSL)"]
        Factory["VStack / HStack / Grid / Border / Button / TextBox / PictureBox"]
        Signals["Signal<T> (響應式資料流與單雙向綁定)"]
    end

    subgraph ControlsLayer["核心控制項庫 (cppui::controls)"]
        BaseCtrl["Control (Padding / Border / Background)"]
        ContentCtrl["ContentControl (單一內容容器)"]
        Ctrls["Button / CheckBox / TextBox / TextBlock / PictureBox"]
    end

    subgraph ThemeLayer["主題與設計規格層 (cppui::theme)"]
        ThemeObj["Theme / ColorTokens / TypographyTokens / MetricTokens"]
        ThemeMgr["ThemeManager (全域單例與動態切換)"]
    end

    subgraph GraphicsLayer["進階圖形排程層 (cppui::graphics)"]
        Graphics["Graphics (統一繪圖排程器)"]
        GObjects["Pen / Brush / GraphicsPath / Bitmap"]
        Presets["Pens / Brushes / Colors"]
    end

    subgraph InputLayer["輸入與事件路由層 (cppui::input)"]
        InputMgr["InputManager (事件分流/懸停/捕獲)"]
        FocusMgr["FocusManager (焦點/Tab導航)"]
        Route["EventRoute (隧道/冒泡派發)"]
        EventDef["RoutedEvent / RoutedEventArgs"]
    end

    subgraph LayoutLayer["排版與視覺樹層 (cppui::layout & core)"]
        Tree["Visual / UIElement"]
        Containers["StackPanel / Border / Canvas / Grid"]
        LayoutMgr["LayoutManager (Measure/Arrange)"]
    end

    subgraph TextLayer["文字排版層 (cppui::text)"]
        TextLayout["TextLayout / TextLayoutEngine"]
        Typography["FontManager / TextShaper / BiDi / LineBreaker"]
    end

    subgraph RenderingLayer["繪圖與命令串流層 (cppui::rendering)"]
        DC["DrawingContext (畫布錄製)"]
        DL["DisplayList (指令序列)"]
        Arena["LinearArena (平坦記憶體池)"]
        DLR["DisplayListRenderer (重播光柵器)"]
        IR["IRenderContext / IRenderTarget"]
    end

    subgraph CoreLayer["核心型別層 (cppui::core)"]
        Geo["Point / Size / Rect / Thickness / Color"]
        CT["CoordinateTransform (DIP / 物理轉換)"]
    end

    subgraph PALLayer["平台抽象層 (cppui::pal)"]
        Win["IPlatformWindow (原生視窗)"]
        Loop["RunLoop (訊息泵與重繪調度)"]
        RawEvent["RawInputEvent (滑鼠/鍵盤/DPI)"]
    end

    subgraph CompatLayer["相容性墊片層 (compat)"]
        Compat["compat::string_view / optional / expected / clamp / print"]
        Macros["COMPAT_CONSTEXPR_14 / COMPAT_INLINE_VAR / COMPAT_NODISCARD"]
    end

    Fluent --> Factory
    Factory --> Ctrls
    Factory --> Containers
    Signals --> Ctrls
    Ctrls --> BaseCtrl
    ThemeMgr --> ThemeObj
    ThemeObj --> BaseCtrl
    BaseCtrl --> Tree
    Graphics --> DC
    Graphics --> GObjects
    Ctrls --> GObjects
    Win --> RawEvent
    RawEvent --> InputMgr
    InputMgr --> Tree
    InputMgr --> Route
    Route --> Tree
    Tree --> LayoutMgr
    Tree --> DC
    DC --> DL
    DL --> Arena
    DLR --> DL
    DLR --> IR
    Tree --> TextLayout
    TextLayout --> Typography
    Tree --> Geo
    Win --> CT
    Fluent --> Compat
    AST --> Codegen
    Codegen --> Fluent
    Surface --> Ctrls
    Inspector --> ThemeMgr
    Run --> ControlsLayer
```

---

## 2. 命名空間目錄 (Namespaces Directory)

| 命名空間 (Namespace) | 模組標題 | 簡述與職責 | 核心型別導覽 |
| :--- | :--- | :--- | :--- |
| [`cppui::dsl`](namespaces/cppui_dsl.md) | **宣告式 Fluent RAD DSL** | 提供極簡鏈式 UI 建構樣板 `UIBuilder<T>` 與 `VStack`, `HStack`, `Grid`, `Button`, `PictureBox` 等語意化元件工廠函式。 | [`UIBuilder<T>`](namespaces/cppui_dsl.md), `VStack`, `HStack`, `Grid`, `Border`, `Button`, `TextBox`, `CheckBox`, `Label`, `PictureBox` |
| [`cppui::app`](namespaces/cppui_app.md) | **應用程式與視窗中樞** | 封裝生命週期、訊息泵、非同步調度器 (Dispatcher)、表單控制器、解耦畫面導覽 (`Page` / `Navigator` / `PageHostForm`)、UI 計時器 (Timer) 與 Generic Host 應用程式構建器。 | [`Application`](classes/app_application.md), [`Dispatcher`](classes/app_dispatcher.md), [`Form`](classes/app_form.md), [`Page / Navigator`](classes/app_page_and_navigator.md), [`Timer`](classes/app_timer.md), [`AppBuilder`](classes/app_appbuilder.md) |
| [`cppui::io`](namespaces/cppui_io.md) | **跨平台硬體通訊 (Serial / Bluetooth)** | 封裝原生序列埠 (Win32 COM / POSIX `termios`) 與 Classic Bluetooth RFCOMM (Winsock `AF_BTH` / BlueZ `AF_BLUETOOTH`)，支援同步讀寫、裝置探索、DI 測試注入與自動 UI 執行緒背景監聽。 | [`SerialPort`](classes/io_serialport.md), [`BluetoothPort`](classes/io_bluetoothport.md), `ISerialTransport`, `IBluetoothTransport`, `IoUtilities` |
| [`cppui::ioc`](namespaces/cppui_ioc.md) | **依賴反轉 (IoC / DI)** | 提供執行期型別安全之依賴注入容器與服務解析機制。 | [`ServiceCollection`](classes/ioc_servicecollection.md), [`IServiceProvider`](classes/ioc_servicecollection.md) |
| [`cppui::mvvm`](namespaces/cppui_mvvm.md) | **現代 MVVM 架構** | 提供視圖模型屬性通知機制與命令模式委派實作。 | [`ViewModelBase`](classes/mvvm_viewmodelbase.md), [`RelayCommand`](classes/mvvm_relaycommand.md), [`ICommand`](classes/mvvm_relaycommand.md) |
| [`cppui::reactive`](namespaces/cppui_reactive.md) | **響應式資料流與信號** | 提供零依賴、型別安全且具備弱引用生命週期保護之 `Signal<T>` 狀態信號，實現資料到介面的自動同步與綁定。 | [`Signal<T>`](classes/reactive_signal.md) |
| [`cppui::controls`](namespaces/cppui_controls.md) | **核心 UI 控制項庫** | 實作基礎控制項樣式基底 `Control`、單內容容器 `ContentControl`、按鈕 `Button`、單選鈕 `RadioButton`、核取方塊 `CheckBox`、標籤 `Label`、輸入框 `TextBox`、進度條 `ProgressBar`、滑桿 `Slider`、清單方塊 `ListBox`、分隔線 `Separator`、圖片展示框 `PictureBox` 與捲動視區容器 `ScrollViewer`。 | [`Control`](classes/controls_control.md), [`Button`](classes/controls_button.md), [`RadioButton`](classes/controls_radiobutton.md), [`CheckBox`](classes/controls_checkbox.md), [`Label`](classes/controls_label.md), [`TextBox`](classes/controls_textbox.md), [`ProgressBar`](classes/controls_progressbar.md), [`Slider`](classes/controls_slider.md), [`ListBox`](classes/controls_listbox.md), [`Separator`](classes/controls_separator.md), [`PictureBox`](classes/controls_picturebox.md), [`ScrollViewer`](classes/controls_scrollviewer.md) |

| [`cppui::graphics`](namespaces/cppui_graphics.md) | **進階向量與點陣圖形 (GDI+ 風格 API)** | 提供解耦式一級圖形物件（`Pen`, `Brush`, `GraphicsPath`, `Bitmap`）、預定義樣式清單（`Pens`, `Brushes`, `Colors`）、多執行緒讀寫鎖保護與統一排程繪圖器 `Graphics`。 | [`Graphics`](classes/graphics_graphics.md), [`Pen`](classes/graphics_objects.md#1-pen-類別), [`Brush`](classes/graphics_objects.md#2-brush-類別族), [`GraphicsPath`](classes/graphics_objects.md#3-graphicspath-類別), [`Bitmap`](classes/graphics_objects.md#4-bitmap-類別), [`Pens`](classes/graphics_objects.md#5-pens-常數集合), [`Brushes`](classes/graphics_objects.md#6-brushes-常數集合) |
| [`cppui::core`](namespaces/cppui_core.md) | **核心幾何與色彩** | 提供 2D 坐標、尺寸、矩形邊界、厚度與 RGBA 顏色等基礎 POD 數值型別，座標轉換中樞 [`CoordinateTransform`](classes/core_coordinatetransform.md)，以及視覺樹根基 [`Visual`](classes/core_visual.md) 與排版核心 [`UIElement`](classes/core_uielement.md)。 | [`Visual`](classes/core_visual.md), [`UIElement`](classes/core_uielement.md), [`CoordinateTransform`](classes/core_coordinatetransform.md), [`Point`](classes/core_point.md), [`Size`](classes/core_size.md), [`Rect`](classes/core_rect.md), [`Color`](classes/core_color.md), [`Thickness`](classes/core_thickness.md) |
| [`cppui::input`](namespaces/cppui_input.md) | **輸入管線與路由事件** | 實作微軟 WPF / Avalonia 風格之雙向（隧道 Tunneling + 冒泡 Bubbling）事件路由系統、游標懸停追蹤、指標捕獲與鍵盤 Tab 焦點巡訪中樞。 | [`RoutedEvent`](classes/input_routedevent.md), [`RoutedEventArgs`](classes/input_routedeventargs.md), [`EventRoute`](classes/input_eventroute.md), [`PointerEventArgs`](classes/input_pointereventargs.md), [`KeyEventArgs`](classes/input_keyeventargs.md), [`FocusManager`](classes/input_focusmanager.md), [`InputManager`](classes/input_inputmanager.md) |
| [`cppui::layout`](namespaces/cppui_layout.md) | **排版容器與調度** | 提供雙階段微架構排版管線容器（`Grid`、`StackPanel`、`Border`、`Canvas`）與頂層排版調度管理器 `LayoutManager`。 | [`Grid`](classes/layout_grid.md), [`Panel`](classes/layout_panel.md), [`StackPanel`](classes/layout_stackpanel.md), [`Border`](classes/layout_border.md), [`Canvas`](classes/layout_canvas.md), [`LayoutManager`](classes/layout_layoutmanager.md) |
| [`cppui::pal`](namespaces/cppui_pal.md) | **平台抽象層 (PAL)** | 封裝作業系統原生視窗生命週期、主執行緒低延遲事件循環 (RunLoop)、跨平台記憶體通用視窗與統一輸入事件模型。 | [`IPlatformWindow`](classes/pal_iplatformwindow.md), [`PlatformWindowGeneric`](classes/pal_platformwindowgeneric.md), [`PlatformWindowFactory`](classes/pal_platformwindowfactory.md), [`RunLoop`](classes/pal_runloop.md), [`RawInputEvent`](classes/pal_rawinputevent.md) |
| [`cppui::rendering`](namespaces/cppui_rendering.md) | **繪圖與渲染管線** | 實作高效命令錄製架構，透過自研二進位 DisplayList 與連續平坦 LinearArena 徹底隔離 UI 與光柵化後端，支援 Google Skia (m151) 向量核心與純 C++ 軟體回退。 | [`DrawingContext`](classes/rendering_drawingcontext.md), [`DisplayList`](classes/rendering_displaylist.md), [`DisplayListRenderer`](classes/rendering_displaylistrenderer.md), [`LinearArena`](classes/rendering_lineararena.md), [`DrawOp`](classes/rendering_drawop.md), [`SkiaRenderContext`](classes/rendering_skiarendercontext.md) |
| [`cppui::text`](namespaces/cppui_text.md) | **文字排版與塑形管線** | 雙軌架構文字引擎，支援系統字型匹配、OpenType 字形塑形、BiDi 雙向分析、UAX #14 斷行、多行折行、省略號與雙向命中測試。 | [`FontDescriptor`](classes/text_font.md), [`FontManager`](classes/text_fontmanager.md), [`TextShaper`](classes/text_textshaper.md), [`BiDiAnalyzer`](classes/text_bidianalyzer.md), [`LineBreaker`](classes/text_linebreaker.md), [`TextLayout`](classes/text_textlayout.md), [`TextLayoutEngine`](classes/text_textlayoutengine.md) |
| [`cppui::theme`](namespaces/cppui_theme.md) | **集中式主題與設計規格** | 提供設計代幣 (`ColorTokens`, `TypographyTokens`, `MetricTokens`)、語意主題 (`Theme`)、單例管理與動態切換廣播器 (`ThemeManager`)，支援深淺色與高對比模式。 | [`Theme`](classes/theme_theme.md), [`ThemeManager`](classes/theme_thememanager.md), [`ColorTokens`](classes/theme_tokens.md#1-colortokens-色彩代幣), [`TypographyTokens`](classes/theme_tokens.md#2-typographytokens-排版代幣), [`MetricTokens`](classes/theme_tokens.md#3-metricstokens-度量代幣) |
| [`cppui::dialogs`](namespaces/cppui_dialogs.md) | **桌面對話方塊系統** | 封裝模態訊息方塊 (`MessageBox`)、開檔 (`OpenFileDialog`)、存檔 (`SaveFileDialog`)、資料夾選擇 (`FolderBrowserDialog`)、純 CPPUI 主題視窗與雙後端派送架構。 | [`MessageBox`](classes/dialogs_messagebox.md), [`OpenFileDialog`](classes/dialogs_openfiledialog.md), [`SaveFileDialog`](classes/dialogs_savefiledialog.md), [`FolderBrowserDialog`](classes/dialogs_folderbrowserdialog.md), [`FileDialogForm`](classes/dialogs_filedialogform.md), [`DialogManager`](classes/dialogs_dialogcommon.md) |
| [`cppui::designer`](namespaces/cppui_designer.md) | **視覺化表單設計器核心體系** | 涵蓋多視窗／多頁面 `ProjectDocument`、v2.0.0 序列化（相容 v1.0.0）、核心 AST 領域模型（含非視覺 `SerialPort` / `BluetoothPort`）、多目標程式碼生成管線、視覺化畫布設計表面、屬性檢查器、即時代碼預覽、實例試運行與 CMake 專案匯出。 | `ProjectDocument`, `ProjectSerializer`, [`WidgetNode`](namespaces/cppui_designer.md#widgetnode-類別), [`FormDocumentNode`](namespaces/cppui_designer.md#formdocumentnode-類別), `DesignSurface`, `InspectorPanel`, `LiveCodePreviewPanel`, `LiveFormRunner`, `ProjectExporter` |
| [`compat`](namespaces/compat.md) | **向下相容與微架構層** | 提供零依賴現代 C++ Polyfill 墊片與微架構巨集，透過 `compat::ranges` / `compat::views` / `compat::filesystem` / `compat::from_chars` 支援 CPPUI 全專案於 **C++20 / C++23** 建置。<br>- [視圖與管道 (`compat::views`)](namespaces/compat_views.md)<br>- [範圍與演算法 (`compat::ranges`)](namespaces/compat_ranges.md)<br>- [錯誤處理 (`compat::expected`)](namespaces/compat_expected.md)<br>- [格式化與終端 (`compat::format/print`)](namespaces/compat_format_print.md) | `compat::string_view`, `compat::span`, `compat::views::*`, `compat::optional`, `compat::expected`, `compat::filesystem`, `compat::from_chars`, `compat::format`, `compat::print` |

---

## 3. 核心類別快速索引 (Type Quick Reference)

### 現代應用程式與 MVVM (Milestone 7 & 8 Application, Form, Dispatcher, IoC & MVVM)
* [`Application`](classes/app_application.md)：應用程式密封靜態中樞，支援 `Application::Run(new Form1())` 極簡進入點、訊息泵循環、`DoEvents()`、`Post(action)` 非同步投遞、渲染平台切換 (`PlatformBackend`)、視窗清單管理與依賴注入中繼。
* [`Dispatcher`](classes/app_dispatcher.md)：UI 執行緒非同步事件調度器，支援跨執行緒安全任務派發 (`Post` / `InvokeAsync`) 與執行緒親和性判定 (`CheckAccess`)。
* [`Form`](classes/app_form.md)：桌面視窗基底類別，繼承自 `ContentControl`，封裝原生視窗與渲染管線（支援 Win32 軟體與 Skia 後端），具備 `OnLoad`、`OnShown`、支援取消關閉之 `OnFormClosing`、`OnFormClosed`、模態 `ShowDialog()` 與延遲建立之 `GetNavigator()`。
* [`Page` / `TypedPage<TResult>` / `PageHostForm` / `Navigator`](classes/app_page_and_navigator.md)：解耦畫面與視窗外殼，支援 5 種呈現模式（`Push`、`Replace`、`ModalOverlay`、`NewWindow`、`ModalWindow`）與保證單次觸發的強型別可選返回值回呼。
* [`Timer`](classes/app_timer.md)：UI 執行緒週期性計時器，對標 `System.Windows.Forms.Timer`，具備 `Interval` 毫秒間隔、`Tick` 事件派發、`PerformTick` 程式化測試與防堆疊合流機制。
* [`AppBuilder` / `AppHost`](classes/app_appbuilder.md)：現代 Generic Host 應用程式構建器，支援鏈式相依服務配置、平台切換 (`UseSkia()` / `UseWin32()`) 與表單自動解析啟動。
* [`FormClosingEventArgs` / `DialogResult`](classes/app_formeventargs.md)：表單生命週期事件引數（支援 `Cancel = true` 攔截取消）與視窗狀態列舉。
* [`ServiceCollection`](classes/ioc_servicecollection.md) 與 [`IServiceProvider`](classes/ioc_iserviceprovider.md)：依賴反轉 (IoC) 容器，支援 Transient 與 Singleton 生命週期之服務工廠與實例註冊。
* [`ViewModelBase`](classes/mvvm_viewmodelbase.md)：MVVM 視圖模型基底，提供 `SetProperty` 差異偵測與屬性變更通知，並具備背景執行緒自動封送 (Thread Marshalling) 至主執行緒能力。
* [`ICommand`](classes/mvvm_icommand.md) 與 [`RelayCommand`](classes/mvvm_relaycommand.md)：命令模式純虛擬介面與 Lambda 委派實作，提供 `MakeCommand` 與 `RelayCommand::Create` 簡潔工廠，與 `Button` 之 `IsEnabled` 狀態機自動連動。

### 桌面對話方塊系統 (Dialogs & File Pickers)
* [`MessageBox`](classes/dialogs_messagebox.md)：靜態模態訊息方塊外觀 API，支援 6 種按鈕組合、5 種圖示、焦點預設按鈕、雙後端切換與純 CPPUI 主題視窗 `MessageBoxForm`。
* [`CommonDialog`](classes/dialogs_filedialog.md#1-commondialog-抽象基底類別) 與 [`FileDialog`](classes/dialogs_filedialog.md#2-filedialog-通用檔案對話框基底)：通用檔案對話框抽象基底，封裝標題、起始路徑、篩選器、預設副檔名、檢查旗標與 `ShowDialog(owner)`。
* [`OpenFileDialog`](classes/dialogs_openfiledialog.md)：開啟檔案對話方塊，支援單選/多選 (`Multiselect`)、唯讀選項與檔案存在性檢查，底層透明銜接 COM `IFileOpenDialog` 與純 CPPUI 主題瀏覽視窗。
* [`SaveFileDialog`](classes/dialogs_savefiledialog.md)：儲存檔案對話方塊，支援副檔名自動補齊 (`DefaultExt`)、檔案存在時覆寫提示 (`OverwritePrompt`) 與雙後端派送。
* [`FolderBrowserDialog`](classes/dialogs_folderbrowserdialog.md)：資料夾選擇對話方塊，Windows 優先採用原生 COM `IFileOpenDialog` (`FOS_PICKFOLDERS`)，Linux/WSL 與測試模式退回純 CPPUI `FileDialogForm`。
* [`FileDialogForm`](classes/dialogs_filedialogform.md)：純 CPPUI Form 佈景主題檔案瀏覽總管，支援目錄導航、即時篩選器切換、格式化大小顯示、深淺主題自適應與單元測試程式化模擬 (`SimulateConfirm`)。
* [`DialogUtilities`](classes/dialogs_dialogcommon.md#1-dialogutilities-靜態純函數工具) 與 [`DialogManager`](classes/dialogs_dialogcommon.md#2-dialogmanager-全域服務管理)：提供篩選器解析 (`ParseFilterString`)、萬用字元比對 (`MatchesPattern`)、副檔名補齊、大小格式化純函數與全域後端模式管理器。

### 跨平台硬體通訊 (Hardware I/O: SerialPort & BluetoothPort)
* [`SerialPort`](classes/io_serialport.md)：非視覺跨平台序列埠元件（Win32 COM / Linux POSIX `termios`），支援同步讀寫、`ListAvailablePorts()` 與受 `LifetimeToken` 保護之自動 UI 執行緒背景接收派送。
* [`BluetoothPort`](classes/io_bluetoothport.md)：非視覺跨平台 Classic Bluetooth RFCOMM 元件（Winsock `AF_BTH` / BlueZ `AF_BLUETOOTH`），支援 Client/Server 雙角色、配對清單/鄰近裝置探索與自動 UI 執行緒背景接收。

### 核心控制項與排版網格 (Milestone 6 & 8 Controls & Grid)
* [`Control`](classes/controls_control.md)：控制項抽象基底，提供 Location 幾何坐標、Padding、Background、Foreground、BorderBrush、BorderThickness、CornerRadius 與 Deflate/Inflate 邊界度量。
* [`ContentControl`](classes/controls_contentcontrol.md)：單內容控制項容器，支援動態文字字串與任意 `UIElement` 自訂子元件。
* [`Button`](classes/controls_button.md)：互動式按鈕，具備 Hover、Pressed、Disabled、獲焦霓虹外框、空白鍵/Enter 狀態機、對話方塊結果 (`DialogResult`)、`PerformClick` 與 `Command` 綁定，發布 `ClickEvent`。
* [`RadioButton`](classes/controls_radiobutton.md)：單選按鈕控制項，繼承自 Button，支援圓形標記、同容器/同群組名互斥選取與 `CheckedEvent`/`UncheckedEvent`。
* [`CheckBox`](classes/controls_checkbox.md)：核取方塊，具備向量抗鋸齒對稱勾號繪製、狀態切換、三態 (`Indeterminate`) 與 `CheckedEvent`/`UncheckedEvent`/`IndeterminateEvent`。
* [`Label`](classes/controls_label.md)：標籤控制項，支援文字/內容呈現與目標控制項 (`Target`) 焦點轉移關聯。
* [`TextBox`](classes/controls_textbox.md)：單行文字編輯框，支援輸入、退格、Delete、方向鍵左右移動、Home/End、Placeholder、唯讀 (`IsReadOnly`)、最大長度限制 (`MaxLength`)、選取文字 (`SelectAll`/`Select`)、密碼遮罩 (`PasswordChar`)、焦點外框與 `TextChangedEvent`。
* [`TextBlock`](classes/controls_textblock.md)：高效能唯讀純文字/多行文字展示元件。
* [`ProgressBar`](classes/controls_progressbar.md)：進度指示條控制項，支援水平/垂直方向、Min/Max/Value 範圍限制、`PerformStep`、`Increment`、未定跑馬燈與 `ValueChangedEvent`。
* [`Slider`](classes/controls_slider.md)：數值滑桿控制項，支援滑塊拖曳、軌道點選跳轉、方向鍵微調 (`SmallChange`)、翻頁粗調 (`LargeChange`) 與 `ValueChangedEvent`。
* [`ListBox`](classes/controls_listbox.md)：清單方塊控制項，支援項目增刪 (`AddItem`/`InsertItem`/`RemoveItem`/`ClearItems`)、單選索引 (`SelectedIndex`/`SelectedItem`)、鍵盤方向鍵導航與 `SelectedIndexChangedEvent`。
* [`Separator`](classes/controls_separator.md)：分隔線控制項，支援水平與垂直方向、線條厚度與樣式設定。
* [`PictureBox`](classes/controls_picturebox.md)：圖片展示控制項，支援 5 種尺寸縮放模式 (`Normal`, `StretchImage`, `AutoSize`, `CenterImage`, `Zoom`)、檔案路徑載入 (`Load`/`ImageLocation`)，並提供 Fluent DSL 鏈式構建與響應式信號綁定。
* [`ScrollViewer`](classes/controls_scrollviewer.md)：捲動視區容器，預設啟用邊界剪裁 (`ClipToBounds = true`)，支援水平/垂直卷軸可見性策略 (`ScrollBarVisibility`)、方向滾動捷徑 (`ScrollToTop`/`ScrollToBottom`/`ScrollToLeftEnd`/`ScrollToRightEnd`/`LineLeft`/`LineRight`)、滾輪、滑塊拖曳、PageUp/Down、鍵盤導航與置頂自適應卷軸呈現。
* [`Grid`](classes/layout_grid.md)：多儲存格網格排版容器，支援 Pixel、Auto、Star (*) 行列比例求解與 `SetRow` / `SetColumn` / `SetRowSpan` / `SetColumnSpan` 附加屬性。
* [`Signal<T>`](classes/reactive_signal.md)：輕量響應式屬性信號樣板，支援值變更推播與弱引用安全的控制項屬性自動綁定。


### GDI+ 風格圖形、卷積與影像處理 (Advanced Graphics, Convolution & Image Processing)
* [`Graphics`](classes/graphics_graphics.md)：核心圖形排程器，支援雙模式建構（`FromDrawingContext` UI 模式與 `FromImage` 離線記憶體位圖模式）、幾何圖元/路徑/影像/文字繪製、變換矩陣、剪裁區域與 `StateScope` RAII 狀態守衛。
* [`Pen`](classes/graphics_pen.md) 與 [`Pens`](classes/graphics_pens.md)：一級畫筆物件，封裝描邊顏色、寬度、`DashStyle`、`LineCap`、`LineJoin`，內建 `std::shared_mutex` 執行緒同步與常用標準畫筆靜態集合。
* [`Brush`](classes/graphics_brush.md) 與 [`Brushes`](classes/graphics_brushes.md)：抽象畫刷基底與具體衍生類別（`SolidBrush`、`LinearGradientBrush`、`TextureBrush`），支援多型複製、執行緒同步與常用純色畫刷靜態集合。
* [`GraphicsPath`](classes/graphics_path.md)：複合幾何路徑，支援線段、矩形、圓角矩形、橢圓、圓弧、三次貝茲曲線、Catmull-Rom 曲線、平整化 (`Flatten`) 與射線命中測試。
* [`Bitmap`](classes/graphics_bitmap.md)：32-bit ARGB/BGRA 點陣影像緩衝區，支援像素讀寫、記憶體鎖定 (`LockBits`)、區域裁切、90° 步進旋轉翻轉 (`RotateFlip`) 與執行緒同步。
* [`ParallelOptions`](classes/graphics_paralleloptions.md)：影像處理與卷積運算之並行控制結構，提供單執行緒 (`Sequential`)、多執行緒 (`Parallel`) 以及視窗分塊列切分 (`sliceHeight` / Window Slicing)。
* [`PixelOps`](classes/graphics_pixelops.md)：零抽象開銷之高效像素遍歷演算法，提供 `ForEach`、`ForEachIf` 並支援多型 Lambda 參數形式與自訂視窗分塊排程。
* [`ConvolutionEngine`](classes/graphics_convolution.md)：高效能定點數卷積運算引擎，支援 1D 可分離卷積 ($K = v \cdot h^T$)、2D 通用卷積、定點整數算術、三區無分支邊界分塊與 Row-major 快取優化。
* [`ImageFilters`](classes/graphics_imagefilters.md)：全方位影像濾鏡套裝（灰階轉換、全域/大津/自適應二值化、6種模糊平滑濾鏡、邊緣偵測與 Canny 多階段邊緣偵測）。
* [`SkiaImageBridge`](classes/graphics_skiaimagebridge.md)：Google Skia 零拷貝點陣圖包裝與向量著色/硬體平滑濾鏡加速橋接器。
* [`Colors`](classes/graphics_colors.md)：對標 GDI+ 完整 140+ 種標準現代色彩常數。


### 輸入事件與焦點 (Input & Routed Events System)
* [`RoutedEvent`](classes/input_routedevent.md)：路由事件標識元與傳播策略（Tunnel, Bubble, Direct），包含 `StandardEvents` 集合。
* [`RoutedEventArgs`](classes/input_routedeventargs.md)：路由事件參數基底，支援 `SetHandled(true)` 傳播短路。
* [`EventRoute`](classes/input_eventroute.md)：路由管線執行器，依序執行「由根向葉隧道派發」與「由葉向根冒泡派發」。
* [`PointerEventArgs`](classes/input_pointereventargs.md)：指標事件參數，提供客戶區座標、局部座標轉換 (`GetPosition`)、按鍵與滾輪數值。
* [`KeyEventArgs` / `TextInputEventArgs`](classes/input_keyeventargs.md)：實體按鍵（VirtualKey/ScanCode）與文字合成輸入參數。
* [`FocusEventArgs`](classes/input_focuseventargs.md)：焦點轉移參數，提供 `GetOldFocus` 與 `GetNewFocus`。
* [`FocusManager`](classes/input_focusmanager.md)：全域焦點中樞，提供 Tab / Shift+Tab 鍵盤導航與解構保護。
* [`InputManager`](classes/input_inputmanager.md)：輸入中樞，連接 PAL 與視覺樹，管理 Hover 狀態與指標捕獲 (Pointer Capture)。

### 視覺樹與排版 (Visual Tree & Layout Engine)
* [`Visual`](classes/core_visual.md)：視覺樹基底類別，維護親緣關係、局部位移、邊界、座標轉換 (`PointToScreen`)、反向 Z-Order 命中測試與指令流派發。
* [`UIElement`](classes/core_uielement.md)：具備 Margin、Alignment、Min/Max 幾何約束，`Measure` / `Arrange` 雙階段排版管線、髒標記追蹤、事件註冊 (`AddHandler`)、焦點屬性與 `DataContext` 視覺樹繼承。
* [`Panel`](classes/layout_panel.md)：多子元件排版容器抽象基底。
* [`StackPanel`](classes/layout_stackpanel.md)：垂直/水平流式排版容器，支援 Spacing 間距與 Collapsed 忽略。
* [`Border`](classes/layout_border.md)：裝飾容器，支援 BorderBrush、BorderThickness、CornerRadius、Background 與 Padding 內縮。
* [`Canvas`](classes/layout_canvas.md)：絕對定位畫布容器，支援 `Canvas::SetLeft` 與 `Canvas::SetTop` 附加屬性。
* [`LayoutManager`](classes/layout_layoutmanager.md)：頂層視窗排版調度器，支援雙階段管線執行與度量統計。
* [`TextBlock`](classes/controls_textblock.md)：文字展示控制項，橋接 M3 文字排版管線並實作顏色修改之純 Visual 髒標記隔離。

### 幾何與數值 (Core Types)
* [`CoordinateTransform`](classes/core_coordinatetransform.md)：坐標轉換類別，提供物理像素與設備無關邏輯像素（DIP）的雙向安全換算。
* [`Point`](classes/core_point.md)：2D 浮點數坐標結構。
* [`Size`](classes/core_size.md)：2D 寬高尺寸結構。
* [`Rect`](classes/core_rect.md)：2D 矩形區域結構，支援交集運算 (`Intersect`) 與點包含測試 (`Contains`)。
* [`Color`](classes/core_color.md)：32-bit RGBA 顏色結構，包含 `Colors` 預設調色盤常數。
* [`Thickness`](classes/core_thickness.md)：邊界厚度結構，用於 Margin / Padding / Border 測量，提供 `Horizontal()` 與 `Vertical()` 輔助方法。

### 平台與視窗 (Platform & Windowing)
* [`IPlatformWindow`](classes/pal_iplatformwindow.md)：跨平台原生視窗抽象介面。
* [`PlatformWindowGeneric`](classes/pal_platformwindowgeneric.md)：跨平台純 C++ 記憶體通用視窗，支援 Headless 離線渲染與事件注入。
* [`PlatformWindowX11`](classes/pal_platformwindowx11.md)：Linux X11 原生視窗實作，整合 Xlib 事件泵、共享記憶體/影像繪製緩衝區 (`PresentFramebuffer`)、管道執行緒喚醒機制與 DPI 感知。
* [`PlatformWindowFactory`](classes/pal_platformwindowfactory.md)：原生與通用視窗實例建構工廠（自動偵測 Win32 / Linux X11 / Generic）。
* [`RunLoop`](classes/pal_runloop.md)：主執行緒低延遲事件循環與重繪驅動器。
* [`RawInputEvent`](classes/pal_rawinputevent.md)：平台統一原生事件封裝（滑鼠客戶區排版坐標、物理坐標、邏輯坐標、鍵盤、視窗幾何、DPI 變更）。

### 集中式主題與設計規格 (Theme & Design Tokens)
* [`Theme`](classes/theme_theme.md)：語意主題配置，封裝色彩、排版與度量代幣，提供 `Dark()`、`Light()`、`HighContrast()` 預設工廠與 Fluent 鏈式自訂 (`WithAccent`, `WithFontFamily`, `WithCornerRadius`)。
* [`ThemeManager`](classes/theme_thememanager.md)：全域主題單例中樞，支援執行期動態模式切換 (`SetMode`, `SetCustomTheme`)、觀察者事件監聽 (`AddThemeChangedHandler`) 與所有開啟視窗之自動重繪通知。
* [`ThemeTokens`](classes/theme_tokens.md)：設計代幣集合，包含 `ColorTokens`（背景、表面、文字、強調色、邊框）、`TypographyTokens`（字級與字重）與 `MetricTokens`（圓角半徑與間距）。

### 繪圖與命令錄製 (Rendering Pipeline)
* [`DrawingContext`](classes/rendering_drawingcontext.md)：公開畫布錄製介面，提供矩形、圓角矩形、線段繪製與剪裁棧操作。
* [`DisplayList`](classes/rendering_displaylist.md)：二進位繪圖命令串流容器，提供 $O(1)$ 重設與連續記憶體迭代。
* [`DisplayListRenderer`](classes/rendering_displaylistrenderer.md)：命令重播器，負責 Clip Stack 與 Opacity Stack 狀態機維護並分發至後端。
* [`SkiaRenderContext`](classes/rendering_skiarendercontext.md)：Google Skia (m151) 向量繪圖核心後端，具備雙引擎無縫優雅回退能力。
* [`LinearArena`](classes/rendering_lineararena.md)：高速連續平坦記憶體池，保證 8 字節對齊與零鎖定指標位移分配。
* [`DrawOp`](classes/rendering_drawop.md)：二進位命令協定（`DrawOpHeader` 與各負載結構）。
* [`IRenderContext`](classes/rendering_irendercontext.md)：渲染後端介面與雙緩衝光柵化目標 (`IRenderTarget`)。

### 文字排版與字型 (Text Pipeline & Typography)
* [`FontDescriptor`](classes/text_font.md)：字型規格與樣式描述（字號、粗細 `FontWeight`、傾斜 `FontStyle`、字型度量 `FontMetrics`）。
* [`FontManager`](classes/text_fontmanager.md)：系統字型匹配與動態註冊中樞，支援 TTF/OTF 檔案註冊 (`RegisterFontFile`)、記憶體字型載入 (`RegisterFontFromMemory`) 與預設字族管理 (`SetDefaultFontFamily`)。
* [`TextShaper`](classes/text_textshaper.md)：OpenType 字符塑形器與連續塑形切片 (`ShapedRun`, `ShapedGlyph`)。
* [`BiDiAnalyzer`](classes/text_bidianalyzer.md)：Unicode UAX #9 雙向文字段落分析器（LTR / RTL 區段切分與視覺重排）。
* [`LineBreaker`](classes/text_linebreaker.md)：Unicode UAX #14 換行斷詞分析器（支援 CJK 標點禁則規範）。
* [`TextLayout`](classes/text_textlayout.md)：多行排版模型，支援多行折行、居中/靠右對齊、省略號裁切與雙向精準命中測試 (`HitTestPoint`, `HitTestTextPosition`)。
* [`TextLayoutEngine`](classes/text_textlayoutengine.md)：高階排版求解器與每秒百萬次高速文字度量工廠 (`MeasureText`)。

---

## 4. 實戰與概念指南 (Guides & Tutorials)

* [**CPPUI 官方獨立視覺化表單設計器使用手冊 (Visual Form Designer User Guide)**](guides/visual_form_designer_user_guide.md)：詳細介紹官方獨立工具 `cppui-designer` 的介面佈局、工具箱、畫布拖曳、智慧吸附導引線、屬性與事件檢查器、即時代碼預覽、試運行與 CMake 專案匯出工作流。
* [**視覺化表單設計器核心架構與 API 參考 (Visual Form Designer)**](namespaces/cppui_designer.md)：深入介紹五階段表單設計器核心體系，涵蓋 AST 領域模型、程式碼生成管道、視覺化畫布設計表面、屬性檢查器、即時代碼預覽、試運行與 CMake 專案增量匯出。
* [**表單設計器系統規格書 (Design Spec 06: Form Designer)**](../specs/06_visual_form_designer_architecture.md)：詳細記載階段 1 至 5 的微架構決策、深常數性 Pimpl 封裝、SnapEngine 對齊導引線求解與使用者代碼保護策略。
* [**對話方塊與檔案選取器實戰指南 (Dialogs and File Pickers Guide)**](guides/dialogs_and_file_picker_guide.md)：詳解 MessageBox、OpenFileDialog、SaveFileDialog 在 Auto/Native/BuiltIn 模式下的最佳實踐、深淺主題自適應、覆寫確認與 CI 無阻塞單元測試策略。
* [**主題與樣式系統指南 (Theme and Styling System Guide)**](guides/theme_and_styling_system.md)：詳解集中式設計代幣、深色/淺色/高對比模式切換、品牌主題客製化、控制項顯式覆寫機制與自訂控制項主題套用實踐。
* [**GDI+ 風格圖形 API 與 PictureBox 控制項實戰指南**](guides/gdi_plus_graphics_guide.md)：詳解解耦圖形管線架構、Skia 向量加速與 CPU 軟體光柵雙引擎、多執行緒讀寫鎖並發防護、PictureBox 5 種縮放模式與 Skia BSD 授權聲明。
* [**現代 MVVM 與依賴反轉 (IoC) 架構指南**](guides/mvvm_and_ioc_architecture.md)：深入探討 `Application::Run`、`Form` 生命週期狀態機、取消關閉機制、`ServiceCollection` 依賴注入與 `ViewModelBase` / `RelayCommand` 雙向綁定。
* [**宣告式 Fluent RAD DSL 與響應式信號開發指南**](guides/fluent_rad_dsl_and_signals.md)：詳解以 `< 50` 行程式碼使用 `VStack`, `HStack`, `Grid`, `Button`, `TextBox` 與 `Signal<T>` 快速宣告桌面 UI、自動雙向資料綁定與事件串接。
* [**跨平台抽象架構指南**](guides/cross_platform_architecture.md)：詳解 PAL 視窗抽象、Linux X11 原生視窗支援、純 C++ 記憶體視窗、無外部依賴文字多行排版與 8x8 ASCII 軟體光柵字模庫。
* [**Skia 向量渲染管線指南**](guides/skia_rendering_pipeline.md)：介紹 Google Skia (m151) 向量繪圖核心整合、DisplayList 指令原生回放與雙引擎優雅回退機制。
* [**快速入門 (Quickstart)**](guides/quickstart.md)：使用高階 `Application` 與 `Form` 建立第一個原生視窗、透過 Fluent DSL 排版介面並啟動 60 FPS 訊息泵。
* [**建立我的第一個 BMI 計算機程式 (Tutorial: BMI Calculator)**](guides/tutorial_bmi_calculator.md)：從零開始打造現代深色卡片介面之健康指數計算機，涵蓋輸入驗證 (`compat::parse`)、體位判定與動態色彩回饋。
* [**2D 圖形繪圖與影像濾鏡教學 (Tutorial: Graphics & Drawing)**](guides/tutorial_graphics_drawing.md)：掌握 GDI+ 風格 2D 向量繪圖 (`Graphics`)、漸層畫刷、幾何路徑、圖片載入/繪製與高效能灰階影像濾鏡 (`ImageFilters`)。
* [**輸入管線、路由事件與焦點管理實戰指南**](guides/input_and_routed_events.md)：深入探討雙向路由事件體系（Tunneling + Bubbling）、`e.Handled` 短路阻斷、游標懸停追蹤、指標捕獲與鍵盤 TabIndex 尋路演算法。
* [**高分屏 DPI 與座標轉換指南**](guides/dpi_and_coordinates.md)：說明設備獨立像素 (DIP)、物理像素、客戶區排版空間與 `CoordinateTransform` 類別的最佳實踐。
* [**DisplayList 二進位錄製深度解析**](guides/display_list_recording.md)：深入探討命令錄製架構、記憶體池重用、Clip Stack 矩形剪裁與每秒數千萬次操作之微架構調優。
* [**工業級文字排版與雙向命中測試指南**](guides/text_shaping_and_layout.md)：詳解文字塑形、多行折行、動態字型檔案與記憶體載入管線、CJK 標點禁則、省略號裁切與文字編輯器游標定位技術。
* [**雙階段排版管線與髒標記追蹤指南**](guides/layout_pipeline_and_dirty_tracking.md)：詳解 Measure / Arrange 雙階段排版微架構、容器約束、對齊求解與精確髒標記隔離機制。

---

## 5. C++ 標準與編譯器相容性契約 (Compatibility Matrix)

CPPUI 完整專案（含 `cppui_designer_core` / `cppui-designer`、19 個範例與全測試套件）預設採用 **C++23**，並透過 [CPP-Compat](https://github.com/willy050209/CPP-Compat) 完整相容 **C++20**（可使用 `-DCMAKE_CXX_STANDARD=20` 覆蓋）：

| 平台 / 編譯器 | C++20 | C++23 | 備註 |
| :--- | :---: | :---: | :--- |
| **Windows MSVC (`cl.exe 19.52`)** | ✔ **52/52 PASS** (`12.22s`, 0 警告) | ✔ **52/52 PASS** (`9.62s`, 0 警告) | `COMPAT_FORCE_SELF_IMPLEMENTATION=1` C++20 探測 9 檔全過 |
| **WSL Clang++ (`18.1.3` + GCC 14 libstdc++)** | ✔ **53/53 PASS** (`1.98s`, 0 警告) | —（已於前期以 ASan+UBSan 驗證） | 預設搭 GCC 16 libstdc++ 會有 `__builtin_popcountg` 標頭不相容 |
| **WSL G++ (`16.0.1`)** | ✔ **53/53 PASS** (`2.15s`, 0 警告) | ✔ **53/53 PASS** (0 警告) | `DialogsCoverageTest` 單獨重跑通過（避免並行共享暫存檔碰撞） |
| **Raspberry Pi 4 (`aarch64` / `g++ 14.2`)** | ⏳ 待補測（本次略過） | ✔ **53/53 PASS** (前期驗證) | 本次依指示暫緩連線，待後續補測 C++20 |

> **語言層級門檻**：公開標頭 `AppBuilder.hpp`、`Form.hpp`、`Navigator.hpp` 保留 4 處 C++20 `requires` 約束，因此實際最低支援標準為 **C++20**（不支援 C++17 / C++14）。
