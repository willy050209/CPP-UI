# 確保測試程式在任何建置模式 (包含 Release) 下均能維持 assert 契約驗證，並消除 NDEBUG 導致的 unused-variable 警告與 D9025 旗標覆蓋警告
foreach(flag_var
    CMAKE_CXX_FLAGS_RELEASE
    CMAKE_CXX_FLAGS_RELWITHDEBINFO
    CMAKE_C_FLAGS_RELEASE
    CMAKE_C_FLAGS_RELWITHDEBINFO
)
    if(DEFINED ${flag_var})
        string(REGEX REPLACE "(^| )[-/]DNDEBUG($| )" " " ${flag_var} "${${flag_var}}")
    endif()
endforeach()

# 基礎冒煙測試
add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE cppui_headers)
add_test(NAME SmokeTest COMMAND smoke_test)

# PAL 與後端單元測試
add_executable(pal_test pal_test.cpp)
target_link_libraries(pal_test PRIVATE cppui_core)
add_test(NAME PalTest COMMAND pal_test)

# M2 DisplayList 與 Arena 測試
add_executable(display_list_test display_list_test.cpp)
target_link_libraries(display_list_test PRIVATE cppui_core)
add_test(NAME DisplayListTest COMMAND display_list_test)

# 極致效能微基準與單幀零配置回歸測試
add_executable(perf_benchmark_test perf_benchmark_test.cpp)
target_link_libraries(perf_benchmark_test PRIVATE cppui_core)
add_test(NAME PerfBenchmarkTest COMMAND perf_benchmark_test)

# M3 文字管線與排版測試
add_executable(text_pipeline_test text_pipeline_test.cpp)
target_link_libraries(text_pipeline_test PRIVATE cppui_core)
add_test(NAME TextPipelineTest COMMAND text_pipeline_test)

# M4 視覺樹與雙階段排版引擎測試
add_executable(layout_engine_test layout_engine_test.cpp)
target_link_libraries(layout_engine_test PRIVATE cppui_core)
add_test(NAME LayoutEngineTest COMMAND layout_engine_test)

# M5 輸入分發、焦點管理與路由事件測試
add_executable(input_events_test input_events_test.cpp)
target_link_libraries(input_events_test PRIVATE cppui_core)
add_test(NAME InputEventsTest COMMAND input_events_test)

# 坐標轉換管理類別測試
add_executable(coordinate_transform_test coordinate_transform_test.cpp)
target_link_libraries(coordinate_transform_test PRIVATE cppui_headers)
add_test(NAME CoordinateTransformTest COMMAND coordinate_transform_test)

# High-DPI 渲染縮放比例與排版等比放大測試
add_executable(dpi_scaling_test dpi_scaling_test.cpp)
target_link_libraries(dpi_scaling_test PRIVATE cppui_core)
add_test(NAME DpiScalingTest COMMAND dpi_scaling_test)

# M6 核心控制項與網格排版測試
add_executable(controls_test controls_test.cpp)
target_link_libraries(controls_test PRIVATE cppui_core)
add_test(NAME ControlsTest COMMAND controls_test)

# M6 宣告式 Fluent RAD DSL 與響應式信號測試
add_executable(fluent_dsl_test fluent_dsl_test.cpp)
target_link_libraries(fluent_dsl_test PRIVATE cppui_core)
add_test(NAME FluentDslTest COMMAND fluent_dsl_test)

# 跨平台通用 PAL 視窗測試 (無顯卡/Headless/事件注入/離線 Framebuffer)
add_executable(pal_crossplatform_test pal_crossplatform_test.cpp)
target_link_libraries(pal_crossplatform_test PRIVATE cppui_core)
add_test(NAME PalCrossPlatformTest COMMAND pal_crossplatform_test)

# Linux X11 實體視窗測試
if(CPPUI_HAS_X11)
    add_executable(pal_x11_test pal_x11_test.cpp)
    target_link_libraries(pal_x11_test PRIVATE cppui_core)
    add_test(NAME PalX11Test COMMAND pal_x11_test)
endif()

# Skia 向量繪圖核心與雙引擎測試
add_executable(skia_backend_test skia_backend_test.cpp)
target_link_libraries(skia_backend_test PRIVATE cppui_core)
add_test(NAME SkiaBackendTest COMMAND skia_backend_test)

# M7 依賴反轉 (IoC) 容器測試
add_executable(ioc_container_test ioc_container_test.cpp)
target_link_libraries(ioc_container_test PRIVATE cppui_core)
add_test(NAME IoCContainerTest COMMAND ioc_container_test)

# M7 現代 MVVM 架構測試
add_executable(mvvm_test mvvm_test.cpp)
target_link_libraries(mvvm_test PRIVATE cppui_core)
add_test(NAME MvvmTest COMMAND mvvm_test)

# M7 Application 與 Form 視窗生命週期測試
add_executable(app_form_test app_form_test.cpp)
target_link_libraries(app_form_test PRIVATE cppui_core)
add_test(NAME AppFormTest COMMAND app_form_test)

# M8 GDI+ 圖形 API、Skia 加速、執行緒安全自動同步與 PictureBox 測試
add_executable(graphics_gdi_test graphics_gdi_test.cpp)
target_link_libraries(graphics_gdi_test PRIVATE cppui_core)
add_test(NAME GraphicsGdiTest COMMAND graphics_gdi_test)

# 範例功能全自動測試 (平台切換、非同步事件、心臟線與漸層繪圖)
add_executable(example_features_test example_features_test.cpp)
target_link_libraries(example_features_test PRIVATE cppui_core)
add_test(NAME ExampleFeaturesTest COMMAND example_features_test)

# Control 類別規格對標與全功能單元測試
add_executable(control_class_test control_class_test.cpp)
target_link_libraries(control_class_test PRIVATE cppui_core)
add_test(NAME ControlClassTest COMMAND control_class_test)

# 主題與設計代幣 (Theme & Design Tokens) 單元測試
add_executable(theme_test theme_test.cpp)
target_link_libraries(theme_test PRIVATE cppui_core)
add_test(NAME ThemeTest COMMAND theme_test)

# 影像處理演算法、可分離定點數卷積與濾鏡套件單元測試
add_executable(image_processing_test image_processing_test.cpp)
target_link_libraries(image_processing_test PRIVATE cppui_core)
add_test(NAME ImageProcessingTest COMMAND image_processing_test)

# 對話框系統 (MessageBox, OpenFileDialog, SaveFileDialog) 單元測試
add_executable(dialogs_test dialogs_test.cpp)
target_link_libraries(dialogs_test PRIVATE cppui_core)
add_test(NAME DialogsTest COMMAND dialogs_test)

# Timer 計時器 (對標 System.Windows.Forms.Timer) 單元測試
add_executable(timer_test timer_test.cpp)
target_link_libraries(timer_test PRIVATE cppui_core)
add_test(NAME TimerTest COMMAND timer_test)

# 文字輸入法 (IME) 與組字管線單元測試
add_executable(ime_test ime_test.cpp)
target_link_libraries(ime_test PRIVATE cppui_core)
add_test(NAME ImeTest COMMAND ime_test)

# 彈出層 (OverlayLayer, Popup, ToolTip, ContextMenu, ComboBox) 單元測試
add_executable(popup_test popup_test.cpp)
target_link_libraries(popup_test PRIVATE cppui_core)
add_test(NAME PopupTest COMMAND popup_test)

# 系統原生剪貼簿 (IClipboard, ClipboardWin32, ClipboardGeneric, TextBox 整合) 單元測試
add_executable(clipboard_test clipboard_test.cpp)
target_link_libraries(clipboard_test PRIVATE cppui_core)
add_test(NAME ClipboardTest COMMAND clipboard_test)

# UI 虛擬化 (VirtualizingStackPanel, ListBox 虛擬化) 單元測試
add_executable(virtualization_test virtualization_test.cpp)
target_link_libraries(virtualization_test PRIVATE cppui_core)
add_test(NAME VirtualizationTest COMMAND virtualization_test)

# 樹狀檢視 (TreeView, TreeViewItem, 延遲載入) 單元測試
add_executable(treeview_test treeview_test.cpp)
target_link_libraries(treeview_test PRIVATE cppui_core)
add_test(NAME TreeViewTest COMMAND treeview_test)

# 表格控制項 (DataGrid, Auto/Pixel/Star 欄寬, 排序, 斑馬線) 單元測試
add_executable(datagrid_test datagrid_test.cpp)
target_link_libraries(datagrid_test PRIVATE cppui_core)
add_test(NAME DataGridTest COMMAND datagrid_test)

# 診斷與 DevTools (DirtyRectTracker, VisualTreeInspector) 單元測試
add_executable(diagnostics_test diagnostics_test.cpp)
target_link_libraries(diagnostics_test PRIVATE cppui_core)
add_test(NAME DiagnosticsTest COMMAND diagnostics_test)

# 鍵盤碼 (Key 列舉、分類工具與轉換) 單元測試
add_executable(key_test key_test.cpp)
target_link_libraries(key_test PRIVATE cppui_headers)
add_test(NAME KeyTest COMMAND key_test)

# 視窗自動適配內容尺寸 (Form AutoSize & SizeToContent) 單元測試
add_executable(autosize_test autosize_test.cpp)
target_link_libraries(autosize_test PRIVATE cppui_core)
add_test(NAME AutoSizeTest COMMAND autosize_test)

# 安全性與記憶體安全 (LinearArena 對齊、LifetimeToken UAF 防禦、Bitmap 溢位防護) 單元測試
add_executable(security_safety_test security_safety_test.cpp)
target_link_libraries(security_safety_test PRIVATE cppui_core)
add_test(NAME SecuritySafetyTest COMMAND security_safety_test)

# 可靠性與跨平台穩定性 (EventRoute UAF、LightDismiss 迭代器防護、LayoutManager 震盪防護、幾何消毒) 單元測試
add_executable(reliability_stability_test reliability_stability_test.cpp)
target_link_libraries(reliability_stability_test PRIVATE cppui_core)
add_test(NAME ReliabilityStabilityTest COMMAND reliability_stability_test)

# 便利性與開發者體驗 (頂層聚合標頭 ui/CppUI.hpp 與子系統完備性) 單元測試
add_executable(usability_integration_test usability_integration_test.cpp)
target_link_libraries(usability_integration_test PRIVATE cppui_core)
add_test(NAME UsabilityIntegrationTest COMMAND usability_integration_test)

# 覆蓋率補強單元測試 (Controls / Graphics & Text / Platform & App)
add_executable(controls_coverage_test controls_coverage_test.cpp)
target_link_libraries(controls_coverage_test PRIVATE cppui_core)
add_test(NAME ControlsCoverageTest COMMAND controls_coverage_test)

add_executable(graphics_text_coverage_test graphics_text_coverage_test.cpp)
target_link_libraries(graphics_text_coverage_test PRIVATE cppui_core)
add_test(NAME GraphicsTextCoverageTest COMMAND graphics_text_coverage_test)

add_executable(platform_app_coverage_test platform_app_coverage_test.cpp)
target_link_libraries(platform_app_coverage_test PRIVATE cppui_core)
add_test(NAME PlatformAppCoverageTest COMMAND platform_app_coverage_test)

add_executable(dialogs_coverage_test dialogs_coverage_test.cpp)
target_link_libraries(dialogs_coverage_test PRIVATE cppui_core)
add_test(NAME DialogsCoverageTest COMMAND dialogs_coverage_test)

# 跨平台序列埠 (SerialPort) 與藍牙 RFCOMM (BluetoothPort) 單元與虛擬序列埠測試
add_executable(io_serial_bluetooth_test io_serial_bluetooth_test.cpp)
target_link_libraries(io_serial_bluetooth_test PRIVATE cppui_core)
add_test(NAME IoSerialBluetoothTest COMMAND io_serial_bluetooth_test)

# 畫面與視窗解耦 (Page / Navigator / PageHostForm) 與強型別返回值測試
add_executable(navigation_page_test navigation_page_test.cpp)
target_link_libraries(navigation_page_test PRIVATE cppui_core)
add_test(NAME NavigationPageTest COMMAND navigation_page_test)

# 獨立實體藍牙 RFCOMM 雙向連線驗證 CLI（不納入無硬體預設 CTest）
add_executable(bluetooth_hardware_probe bluetooth_hardware_probe.cpp)
target_link_libraries(bluetooth_hardware_probe PRIVATE cppui_core)

# -----------------------------------------------------------------------------
# CPPUI Visual Form Designer 核心領域模型單元測試套件
# -----------------------------------------------------------------------------
if(CPPUI_BUILD_DESIGNER)
    add_executable(designer_ast_model_test designer_ast_model_test.cpp)
    target_link_libraries(designer_ast_model_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerAstModelTest COMMAND designer_ast_model_test)

    add_executable(designer_property_signal_test designer_property_signal_test.cpp)
    target_link_libraries(designer_property_signal_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerPropertySignalTest COMMAND designer_property_signal_test)

    add_executable(designer_command_undo_test designer_command_undo_test.cpp)
    target_link_libraries(designer_command_undo_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerCommandUndoTest COMMAND designer_command_undo_test)

    add_executable(designer_serialization_test designer_serialization_test.cpp)
    target_link_libraries(designer_serialization_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerSerializationTest COMMAND designer_serialization_test)

    add_executable(designer_codegen_test designer_codegen_test.cpp)
    target_link_libraries(designer_codegen_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerCodegenTest COMMAND designer_codegen_test)

    add_executable(designer_surface_test designer_surface_test.cpp)
    target_link_libraries(designer_surface_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerSurfaceTest COMMAND designer_surface_test)

    add_executable(designer_inspector_test designer_inspector_test.cpp)
    target_link_libraries(designer_inspector_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerInspectorTest COMMAND designer_inspector_test)

    add_executable(designer_e2e_integration_test designer_e2e_integration_test.cpp)
    target_link_libraries(designer_e2e_integration_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerE2eIntegrationTest COMMAND designer_e2e_integration_test)

    add_executable(designer_core_coverage_test designer_core_coverage_test.cpp)
    target_link_libraries(designer_core_coverage_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerCoreCoverageTest COMMAND designer_core_coverage_test)

    add_executable(designer_ui_coverage_test designer_ui_coverage_test.cpp)
    target_link_libraries(designer_ui_coverage_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerUiCoverageTest COMMAND designer_ui_coverage_test)

    add_executable(designer_multipage_test designer_multipage_test.cpp)
    target_link_libraries(designer_multipage_test PRIVATE cppui_designer_core cppui_core)
    add_test(NAME DesignerMultiPageTest COMMAND designer_multipage_test)
endif()

# -----------------------------------------------------------------------------
# AddressSanitizer (ASan) 測試執行時 DLL 自動部署與環境注入
# -----------------------------------------------------------------------------
if(ASAN_DLL)
    add_custom_target(copy_asan_runtime ALL
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ASAN_DLL}"
            "$<TARGET_FILE_DIR:smoke_test>"
            DEPENDS smoke_test
        COMMENT "Deploying AddressSanitizer runtime DLL to test directory"
    )
endif()

set(CPPUI_ALL_TESTS
    SmokeTest PalTest DisplayListTest TextPipelineTest LayoutEngineTest
    InputEventsTest CoordinateTransformTest DpiScalingTest ControlsTest FluentDslTest
    PalCrossPlatformTest SkiaBackendTest IoCContainerTest MvvmTest
    AppFormTest GraphicsGdiTest ExampleFeaturesTest ControlClassTest
    ThemeTest ImageProcessingTest DialogsTest TimerTest ImeTest PopupTest
    ClipboardTest VirtualizationTest TreeViewTest DataGridTest DiagnosticsTest
    KeyTest AutoSizeTest SecuritySafetyTest ReliabilityStabilityTest UsabilityIntegrationTest
    ControlsCoverageTest GraphicsTextCoverageTest PlatformAppCoverageTest DialogsCoverageTest
    IoSerialBluetoothTest NavigationPageTest
)
if(CPPUI_HAS_X11)
    list(APPEND CPPUI_ALL_TESTS PalX11Test)
endif()
if(CPPUI_BUILD_DESIGNER)
    list(APPEND CPPUI_ALL_TESTS
        DesignerAstModelTest DesignerPropertySignalTest
        DesignerCommandUndoTest DesignerSerializationTest
        DesignerCodegenTest DesignerSurfaceTest DesignerInspectorTest
        DesignerE2eIntegrationTest DesignerCoreCoverageTest DesignerUiCoverageTest
        DesignerMultiPageTest
    )
endif()

if(ASAN_DLL_DIR)
    set_property(TEST ${CPPUI_ALL_TESTS} APPEND PROPERTY
        ENVIRONMENT "PATH=${ASAN_DLL_DIR};$ENV{PATH}"
    )
endif()

# -----------------------------------------------------------------------------
# Coverage 獨立 profraw 路徑隔離，避免並行執行覆寫根目錄 default.profraw
# -----------------------------------------------------------------------------
if(CPPUI_ENABLE_COVERAGE)
    set_property(TEST ${CPPUI_ALL_TESTS} APPEND PROPERTY
        ENVIRONMENT "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/coverage/profraw/%p_%m.profraw"
    )
endif()

# -----------------------------------------------------------------------------
# Windows CTest 資源鎖定：避免並行測試競爭全域剪貼簿或 Win32 視窗資源
# -----------------------------------------------------------------------------
if(WIN32)
    set_tests_properties(
        ClipboardTest ControlsCoverageTest PlatformAppCoverageTest UsabilityIntegrationTest
        PROPERTIES RESOURCE_LOCK "win32_clipboard;win32_gui"
    )
    set_tests_properties(
        AppFormTest DialogsTest DialogsCoverageTest PalTest
        ExampleFeaturesTest ImeTest TimerTest NavigationPageTest
        PROPERTIES RESOURCE_LOCK "win32_gui"
    )
endif()


