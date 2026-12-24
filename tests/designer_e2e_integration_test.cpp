// filepath: tests/designer_e2e_integration_test.cpp
/**
 * @file designer_e2e_integration_test.cpp
 * @brief End-to-end integration tests for CPPUI Designer Phase 5 covering live code preview,
 *        SourceMap highlighting, live form instantiation, theme switching, lossless JSON serialization,
 *        CMake project export, incremental user code preservation, and AutoSize reflection.
 *        CPPUI Designer 階段 5 即時代碼預覽、匯出與端到端整合 (E2E Integration) 測試套件。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/DataGrid.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <system_error>

namespace {

/// <summary>
/// Builds a standard Admin management form AST for E2E integration tests.
/// 輔助函式：建立標準 Admin 管理表單 AST 供端到端整合測試使用。
/// </summary>
/// <returns>Constructed FormDocumentNode AST. / 建構完成之 FormDocumentNode AST。</returns>
static auto BuildAdminFormAst() -> cppui::designer::FormDocumentNode {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.className = "AdminForm";
    settings.targetNamespace = "AdminApp";
    settings.title = "CPPUI Admin Management System";
    settings.initialSize = core::Size(1024.0f, 768.0f);
    doc.SetSettings(settings);

    // Build 3x2 Grid root container
    // 建立 3x2 Grid 根容器
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    rootGrid->SetRowDefinitions({
        layout::RowDefinition(layout::GridLength::Pixel(50.0f)),
        layout::RowDefinition(layout::GridLength::Star(1.0f)),
        layout::RowDefinition(layout::GridLength::Pixel(40.0f))
    });
    rootGrid->SetColumnDefinitions({
        layout::ColumnDefinition(layout::GridLength::Pixel(220.0f)),
        layout::ColumnDefinition(layout::GridLength::Star(1.0f))
    });

    // Sidebar StackPanel (Row 0, Col 0, RowSpan 3)
    // 側邊欄 StackPanel (Row 0, Col 0, RowSpan 3)
    auto sidebar = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "sidebarPanel");
    sidebar->SetAttachedProperty("Grid.Row", designer::PropertyValue(std::int32_t(0)));
    sidebar->SetAttachedProperty("Grid.Column", designer::PropertyValue(std::int32_t(0)));
    sidebar->SetAttachedProperty("Grid.RowSpan", designer::PropertyValue(std::int32_t(3)));
    sidebar->SetProperty("Spacing", designer::PropertyValue(10.0));

    auto navLabel = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "navTitle");
    navLabel->SetProperty("Content", designer::PropertyValue(std::string("Navigation Menu")));

    auto dashBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "dashBtn");
    dashBtn->SetProperty("Content", designer::PropertyValue(std::string("Dashboard")));
    dashBtn->AddEventBinding(designer::EventBindingDescriptor{ "Click", "OnDashBtnClick" });

    auto userBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "userBtn");
    userBtn->SetProperty("Content", designer::PropertyValue(std::string("User Accounts")));
    userBtn->AddEventBinding(designer::EventBindingDescriptor{ "Click", "OnUserBtnClick" });

    static_cast<void>(sidebar->AddChild(std::move(navLabel)));
    static_cast<void>(sidebar->AddChild(std::move(dashBtn)));
    static_cast<void>(sidebar->AddChild(std::move(userBtn)));

    // Top search bar (Row 0, Col 1)
    // 頂部搜尋欄 (Row 0, Col 1)
    auto searchBox = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "searchBox");
    searchBox->SetAttachedProperty("Grid.Row", designer::PropertyValue(std::int32_t(0)));
    searchBox->SetAttachedProperty("Grid.Column", designer::PropertyValue(std::int32_t(1)));
    searchBox->SetProperty("Placeholder", designer::PropertyValue(std::string("Search records...")));

    // Center DataGrid (Row 1, Col 1)
    // 中央表格 (Row 1, Col 1)
    auto dataGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::DataGrid, "userDataGrid");
    dataGrid->SetAttachedProperty("Grid.Row", designer::PropertyValue(std::int32_t(1)));
    dataGrid->SetAttachedProperty("Grid.Column", designer::PropertyValue(std::int32_t(1)));

    // Bottom status ProgressBar (Row 2, Col 1)
    // 底部狀態進度條 (Row 2, Col 1)
    auto progressBar = std::make_unique<designer::WidgetNode>(designer::NodeType::ProgressBar, "loadProgressBar");
    progressBar->SetAttachedProperty("Grid.Row", designer::PropertyValue(std::int32_t(2)));
    progressBar->SetAttachedProperty("Grid.Column", designer::PropertyValue(std::int32_t(1)));
    progressBar->SetProperty("Value", designer::PropertyValue(65.0));

    static_cast<void>(rootGrid->AddChild(std::move(sidebar)));
    static_cast<void>(rootGrid->AddChild(std::move(searchBox)));
    static_cast<void>(rootGrid->AddChild(std::move(dataGrid)));
    static_cast<void>(rootGrid->AddChild(std::move(progressBar)));

    doc.SetRoot(std::move(rootGrid));
    return doc;
}

/// <summary>
/// 1. Verifies Admin Form AST assembly, root cardinality, and node lookup.
/// 1. 驗證 Admin 表單 AST 組裝、根節點結構與節點查詢。
/// </summary>
static auto TestAdminFormAssembly() -> void {
    namespace designer = cppui::designer;
    compat::println("[Test 1] Complete Admin Form AST Assembly & Hierarchy Verification...");

    const designer::FormDocumentNode doc = BuildAdminFormAst();
    assert(doc.GetSettings().className == "AdminForm");
    assert(doc.GetSettings().targetNamespace == "AdminApp");
    assert(doc.GetSettings().title == "CPPUI Admin Management System");

    [[maybe_unused]] const auto* const root = doc.GetRoot();
    assert(root != nullptr);
    assert(root->GetType() == designer::NodeType::Grid);
    assert(root->GetChildCount() == 4);

    [[maybe_unused]] const auto* const dashBtn = doc.FindByName("dashBtn");
    assert(dashBtn != nullptr);
    assert(dashBtn->GetProperty("Content")->Get<std::string>().value() == "Dashboard");
    assert(dashBtn->GetEventBindings().size() == 1);
    assert(dashBtn->GetEventBindings()[0].handlerName == "OnDashBtnClick");

    compat::println("  [PASS] Admin Form AST assembly and cardinality verified.");
}

/// <summary>
/// 2. Verifies LiveCodePreviewPanel across all 5 view modes and SourceMap line highlighting.
/// 2. 驗證 LiveCodePreviewPanel 五種預覽檢視模式與 SourceMap 同步高亮。
/// </summary>
static auto TestLiveCodePreviewAndSourceMap() -> void {
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 2] Live Code Preview & SourceMap Synchronous Tracking...");

    designer::FormDocumentNode doc = BuildAdminFormAst();
    surface::SelectionModel sm;
    preview::LiveCodePreviewPanel previewPanel(&doc, &sm);

    // 1. Verify all 5 preview view modes
    // 1. 驗證 5 種預覽檢視模式
    previewPanel.SetViewMode(preview::PreviewViewMode::FluentDsl);
    assert(!previewPanel.GetActiveCodeText().empty());
    assert(previewPanel.GetActiveCodeText().find("Grid") != std::string::npos);

    previewPanel.SetViewMode(preview::PreviewViewMode::ClassicDesignerHpp);
    assert(!previewPanel.GetActiveCodeText().empty());
    assert(previewPanel.GetActiveCodeText().find("InitializeComponent") != std::string::npos);
    assert(previewPanel.GetActiveCodeText().find("dashBtn") != std::string::npos);

    previewPanel.SetViewMode(preview::PreviewViewMode::ClassicHeader);
    assert(!previewPanel.GetActiveCodeText().empty());
    assert(previewPanel.GetActiveCodeText().find("class AdminForm") != std::string::npos);

    previewPanel.SetViewMode(preview::PreviewViewMode::ClassicSource);
    assert(!previewPanel.GetActiveCodeText().empty());
    assert(previewPanel.GetActiveCodeText().find("OnDashBtnClick") != std::string::npos);

    previewPanel.SetViewMode(preview::PreviewViewMode::CMakeLists);
    assert(!previewPanel.GetActiveCodeText().empty());
    assert(previewPanel.GetActiveCodeText().find("cmake_minimum_required(VERSION 3.23)") != std::string::npos);
    assert(previewPanel.GetActiveCodeText().find("FetchContent_Declare(") != std::string::npos);
    assert(previewPanel.GetActiveCodeText().find("add_executable") != std::string::npos);
    assert(previewPanel.GetActiveCodeText().find("CppUI::CppUI") != std::string::npos);

    // 2. Verify SourceMap line span highlighting
    // 2. 驗證 SourceMap 行號高亮
    previewPanel.SetViewMode(preview::PreviewViewMode::ClassicDesignerHpp);
    const auto* const dashBtn = doc.FindByName("dashBtn");
    assert(dashBtn != nullptr);

    sm.SetSelection(dashBtn->GetUuid());
    [[maybe_unused]] const auto span = previewPanel.GetHighlightedSpan();
    assert(span.has_value());
    assert(span->startLine > 0);
    assert(span->endLine >= span->startLine);

    compat::println("  [PASS] Live Code Preview across 5 modes and SourceMap line highlighting verified.");
}

/// <summary>
/// 3. Verifies LiveFormRunner instantiation and interactive button event routing.
/// 3. 驗證 LiveFormRunner 即時表單實例化與互動事件路由。
/// </summary>
static auto TestLiveFormInstantiationAndInteraction() -> void {
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    compat::println("[Test 3] Live Form Instantiation & Interactive Event Routing...");

    const designer::FormDocumentNode doc = BuildAdminFormAst();

    std::string triggeredUuid;
    std::string triggeredEvent;

    const auto eventCallback = [&](const std::string& uuid, const std::string& ev) -> void {
        triggeredUuid = uuid;
        triggeredEvent = ev;
    };

    const auto form = preview::LiveFormRunner::CreateForm(doc, eventCallback);
    assert(form != nullptr);
    assert(form->GetTitle() == "CPPUI Admin Management System");
    assert(form->GetFormSize().width == 1024.0f);
    assert(form->GetFormSize().height == 768.0f);

    // Verify live control tree structure
    // 驗證真實控制項樹結構
    const auto content = form->GetContent();
    assert(content != nullptr);

    const auto grid = std::dynamic_pointer_cast<layout::Grid>(content);
    assert(grid != nullptr);
    assert(grid->GetChildren().size() == 4);

    // Retrieve Button inside sidebar StackPanel
    // 取得側邊欄內的按鈕
    const auto sidebar = std::dynamic_pointer_cast<layout::StackPanel>(grid->GetChildren()[0]);
    assert(sidebar != nullptr);
    assert(sidebar->GetChildren().size() == 3);

    const auto btn = std::dynamic_pointer_cast<controls::Button>(sidebar->GetChildren()[1]);
    assert(btn != nullptr);
    assert(btn->GetText() == "Dashboard");

    // Simulate real button click
    // 模擬真實按鈕點擊
    [[maybe_unused]] const auto* const dashBtnNode = doc.FindByName("dashBtn");
    assert(dashBtnNode != nullptr);

    btn->PerformClick();
    assert(triggeredUuid == dashBtnNode->GetUuid());
    assert(triggeredEvent == "Click");

    compat::println("  [PASS] Live Form instantiation and interactive event routing verified.");
}

/// <summary>
/// 4. Verifies Dark/Light ThemeManager switching parity with a live instantiated Form.
/// 4. 驗證即時表單執行期間 ThemeManager 亮/暗主題切換一致性。
/// </summary>
static auto TestThemeSwitchingInLiveForm() -> void {
    namespace theme = cppui::theme;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    compat::println("[Test 4] Theme Switching Parity in Live Form...");

    const designer::FormDocumentNode doc = BuildAdminFormAst();
    [[maybe_unused]] const auto form = preview::LiveFormRunner::CreateForm(doc);
    assert(form != nullptr);

    // Verify Dark theme
    // 驗證暗色主題
    theme::ThemeManager::Get().SetTheme(theme::Theme::Dark());
    assert(theme::ThemeManager::Get().GetCurrentTheme().GetMode() == theme::ThemeMode::Dark);

    // Switch to Light theme
    // 切換為亮色主題
    theme::ThemeManager::Get().SetTheme(theme::Theme::Light());
    assert(theme::ThemeManager::Get().GetCurrentTheme().GetMode() == theme::ThemeMode::Light);

    // Restore default Dark theme
    // 還原為預設暗色
    theme::ThemeManager::Get().SetTheme(theme::Theme::Dark());

    compat::println("  [PASS] Theme switching in Live Form verified.");
}

/// <summary>
/// 5. Verifies lossless .cppui.json project serialization and round-trip loading.
/// 5. 驗證 .cppui.json 專案無損序列化與往返載入。
/// </summary>
static auto TestLosslessProjectSerialization() -> void {
    namespace designer = cppui::designer;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Test 5] Lossless Project Serialization & Round-Trip (.cppui.json)...");

    const designer::FormDocumentNode doc = BuildAdminFormAst();

    const auto tempPath = compat::filesystem::temp_directory_path() / "test_admin_form.cppui.json";
    [[maybe_unused]] const bool saveOk = exporter::ProjectExporter::SaveProjectJson(doc, tempPath.string());
    assert(saveOk);

    auto loadRes = exporter::ProjectExporter::LoadProjectJson(tempPath.string());
    assert(loadRes.has_value());

    const auto loadedDoc = std::move(*loadRes);
    assert(loadedDoc != nullptr);
    assert(loadedDoc->GetSettings().className == "AdminForm");
    assert(loadedDoc->GetSettings().title == "CPPUI Admin Management System");

    [[maybe_unused]] const auto* const root = loadedDoc->GetRoot();
    assert(root != nullptr);
    assert(root->GetType() == designer::NodeType::Grid);
    assert(root->GetChildCount() == 4);

    [[maybe_unused]] const auto* const btn = loadedDoc->FindByName("dashBtn");
    assert(btn != nullptr);
    assert(btn->GetProperty("Content")->Get<std::string>().value() == "Dashboard");
    assert(btn->GetEventBindings().size() == 1);
    assert(btn->GetEventBindings()[0].handlerName == "OnDashBtnClick");

    compat::filesystem::remove(tempPath);
    compat::println("  [PASS] Lossless project serialization & round-trip verified.");
}

/// <summary>
/// 6. Verifies full CMake project directory export and generated file structure integrity.
/// 6. 驗證完整 CMake 專案目錄匯出與生成檔案結構完整性。
/// </summary>
static auto TestCMakeProjectExportDirectory() -> void {
    namespace designer = cppui::designer;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Test 6] Full CMake Project Directory Export & File Integrity...");

    const designer::FormDocumentNode doc = BuildAdminFormAst();

    const auto exportDir = compat::filesystem::temp_directory_path() / "cppui_e2e_export_test";
    compat::filesystem::remove_all(exportDir);

    exporter::ProjectExportOptions opts;
    opts.outputDirectory = exportDir.string();
    opts.projectName = "AdminSystem";
    opts.formClassName = "AdminForm";
    opts.targetNamespace = "AdminApp";

    [[maybe_unused]] const auto res = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(res.success);

    // Verify integrity of all generated key files
    // 驗證生成的關鍵檔案完整性
    assert(compat::filesystem::exists(exportDir / "CMakeLists.txt"));
    assert(compat::filesystem::exists(exportDir / ".gitignore"));
    assert(compat::filesystem::exists(exportDir / "include" / "AdminApp" / "AdminForm.designer.hpp"));
    assert(compat::filesystem::exists(exportDir / "include" / "AdminApp" / "AdminForm.hpp"));
    assert(compat::filesystem::exists(exportDir / "src" / "AdminForm.cpp"));
    assert(compat::filesystem::exists(exportDir / "src" / "main.cpp"));
    assert(compat::filesystem::exists(exportDir / "assets"));

    // Verify generated CMakeLists.txt is standalone and C++23 FetchContent-ready
    // 驗證產出之 CMakeLists.txt 具備完整獨立結構與 C++23 FetchContent 設定
    {
        std::ifstream cmakeIn((exportDir / "CMakeLists.txt").string());
        const std::string cmakeText(
            (std::istreambuf_iterator<char>(cmakeIn)),
            std::istreambuf_iterator<char>()
        );
        (void)cmakeText;
        assert(cmakeText.find("cmake_minimum_required(VERSION 3.23)") != std::string::npos);
        assert(cmakeText.find("project(AdminSystem LANGUAGES CXX)") != std::string::npos);
        assert(cmakeText.find("set(CMAKE_CXX_STANDARD 23)") != std::string::npos);
        assert(cmakeText.find("FetchContent_MakeAvailable(cppui)") != std::string::npos);
        assert(cmakeText.find("include/AdminApp/AdminForm.hpp") != std::string::npos);
        assert(cmakeText.find("src/AdminForm.cpp") != std::string::npos);
        assert(cmakeText.find("target_link_libraries(AdminSystem PRIVATE CppUI::CppUI)") != std::string::npos);
    }

    // Verify generated src/main.cpp invokes Application::Run without invalid instantiation
    // 驗證產出之 src/main.cpp 呼叫靜態 Application::Run 且不實例化已刪除的建構子
    {
        std::ifstream mainIn((exportDir / "src" / "main.cpp").string());
        const std::string mainText(
            (std::istreambuf_iterator<char>(mainIn)),
            std::istreambuf_iterator<char>()
        );
        (void)mainText;
        assert(mainText.find("cppui::app::Application::Run(form)") != std::string::npos);
        assert(mainText.find("Application app;") == std::string::npos);
    }

    compat::println("  [PASS] CMake project export directory structure and file integrity verified.");
}

/// <summary>
/// 7. Verifies incremental user code preservation and new event stub appending on re-export.
/// 7. 驗證增量匯出時使用者既有業務程式碼保留與新事件函式樁附加。
/// </summary>
static auto TestIncrementalUserCodeProtection() -> void {
    namespace designer = cppui::designer;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Test 7] Incremental User Code Protection & Stub Preservation...");

    designer::FormDocumentNode doc = BuildAdminFormAst();
    const auto exportDir = compat::filesystem::temp_directory_path() / "cppui_e2e_export_test";

    exporter::ProjectExportOptions opts;
    opts.outputDirectory = exportDir.string();
    opts.projectName = "AdminSystem";
    opts.formClassName = "AdminForm";
    opts.targetNamespace = "AdminApp";
    opts.incrementalUserCode = true;

    // 1. Simulate user writing custom business logic in AdminForm.cpp
    // 1. 模擬使用者在 AdminForm.cpp 中編寫了客製業務邏輯
    const auto cppPath = exportDir / "src" / "AdminForm.cpp";
    std::ofstream out(cppPath.string(), std::ios::app);
    out << "\n// === Custom User Business Logic ===\n"
        << "std::int32_t g_customUserCounter = 42;\n"
        << "void CustomUserHelper() {}\n";
    out.close();

    // 2. Add a new event binding OnExportReportClick to AST
    // 2. 在 AST 中新增一個全新事件綁定 OnExportReportClick
    auto* const userBtn = doc.FindByName("userBtn");
    assert(userBtn != nullptr);
    userBtn->AddEventBinding(designer::EventBindingDescriptor{ "RightClick", "OnExportReportClick" });

    // 3. Re-export project
    // 3. 再次執行匯出
    [[maybe_unused]] const auto res = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(res.success);

    // 4. Read AdminForm.cpp to verify existing custom code is intact and new stub is appended
    // 4. 讀取 AdminForm.cpp 驗證既有程式碼完整保留且追加了新 Stub
    std::string content;
    {
        std::ifstream in(cppPath.string());
        content.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }

    assert(content.find("std::int32_t g_customUserCounter = 42;") != std::string::npos);
    assert(content.find("void CustomUserHelper() {}") != std::string::npos);
    assert(content.find("OnExportReportClick") != std::string::npos);

    // 5. Verify valid custom CMakeLists.txt / main.cpp are preserved when overwriteBuildFiles is false
    // 5. 驗證有效之客製化 CMakeLists.txt 與 main.cpp 在 overwriteBuildFiles 為 false 時會被保留
    {
        std::ofstream cmakeCustom((exportDir / "CMakeLists.txt").string(), std::ios::app);
        cmakeCustom << "# Custom user CMake comment\n";
    }
    {
        std::ofstream mainCustom((exportDir / "src" / "main.cpp").string(), std::ios::app);
        mainCustom << "// Custom main.cpp comment\n";
    }
    [[maybe_unused]] const auto preserveRes = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(preserveRes.success);
    {
        std::ifstream cmakeCheck((exportDir / "CMakeLists.txt").string());
        const std::string text((std::istreambuf_iterator<char>(cmakeCheck)), std::istreambuf_iterator<char>());
        (void)text;
        assert(text.find("# Custom user CMake comment") != std::string::npos);
    }
    {
        std::ifstream mainCheck((exportDir / "src" / "main.cpp").string());
        const std::string text((std::istreambuf_iterator<char>(mainCheck)), std::istreambuf_iterator<char>());
        (void)text;
        assert(text.find("// Custom main.cpp comment") != std::string::npos);
    }

    // 6. Verify legacy broken CMakeLists.txt & main.cpp are auto-repaired on re-export
    // 6. 驗證舊版損毀之 CMakeLists.txt 與 main.cpp 在重新匯出時會自動修復
    {
        std::ofstream brokenCMake((exportDir / "CMakeLists.txt").string(), std::ios::trunc);
        brokenCMake << "add_executable(AdminForm AdminForm.hpp AdminForm.cpp main.cpp)\n"
                    << "target_link_libraries(AdminForm PRIVATE cppui)\n";
    }
    {
        std::ofstream brokenMain((exportDir / "src" / "main.cpp").string(), std::ios::trunc);
        brokenMain << "int main() {\n    cppui::app::Application app;\n    return app.Run(nullptr);\n}\n";
    }
    [[maybe_unused]] const auto repairRes = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(repairRes.success);
    {
        std::ifstream cmakeRepaired((exportDir / "CMakeLists.txt").string());
        const std::string text((std::istreambuf_iterator<char>(cmakeRepaired)), std::istreambuf_iterator<char>());
        (void)text;
        assert(text.find("cmake_minimum_required(VERSION 3.23)") != std::string::npos);
    }
    {
        std::ifstream mainRepaired((exportDir / "src" / "main.cpp").string());
        const std::string text((std::istreambuf_iterator<char>(mainRepaired)), std::istreambuf_iterator<char>());
        (void)text;
        assert(text.find("cppui::app::Application::Run(form)") != std::string::npos);
        assert(text.find("Application app;") == std::string::npos);
    }

    // 7. Verify overwriteBuildFiles forces clean regeneration
    // 7. 驗證 overwriteBuildFiles = true 會強制還原建置檔
    {
        std::ofstream cmakeCustom2((exportDir / "CMakeLists.txt").string(), std::ios::app);
        cmakeCustom2 << "# Temp comment to overwrite\n";
    }
    opts.overwriteBuildFiles = true;
    [[maybe_unused]] const auto overwriteRes = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(overwriteRes.success);
    {
        std::ifstream cmakeOverwritten((exportDir / "CMakeLists.txt").string());
        const std::string text((std::istreambuf_iterator<char>(cmakeOverwritten)), std::istreambuf_iterator<char>());
        (void)text;
        assert(text.find("# Temp comment to overwrite") == std::string::npos);
    }

    std::error_code ec;
    compat::filesystem::remove_all(exportDir, ec);
    compat::println("  [PASS] Incremental user code protection and stub appending verified.");
}

/// <summary>
/// 8. Verifies LiveFormRunner control styling, typography, and visibility property reflection.
/// 8. 驗證 LiveFormRunner 控制項樣式、字型與可見性屬性反射。
/// </summary>
static auto TestLiveFormRunnerStylingAndVisibility() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    namespace text = cppui::text;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    compat::println("[Test 8] LiveFormRunner Control Styling & Visibility Reflection...");

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.title = "StylingTest";
    settings.initialSize = core::Size(600.0f, 400.0f);
    doc.SetSettings(settings);

    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    root->SetProperty("Background", designer::PropertyValue(core::Color(30, 40, 50, 255)));

    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "styledBtn");
    btn->SetProperty("Content", designer::PropertyValue(std::string("Click Me")));
    btn->SetProperty("Background", designer::PropertyValue(core::Color(255, 0, 0, 255)));
    btn->SetProperty("Foreground", designer::PropertyValue(core::Color(0, 255, 0, 255)));
    btn->SetProperty("FontSize", designer::PropertyValue(18.0));
    btn->SetProperty("FontFamily", designer::PropertyValue(std::string("Arial")));
    btn->SetProperty("FontWeight", designer::PropertyValue(std::int32_t(700)));
    btn->SetProperty("Visibility", designer::PropertyValue(layout::Visibility::Collapsed));

    static_cast<void>(root->AddChild(std::move(btn)));
    doc.SetRoot(std::move(root));

    const auto form = preview::LiveFormRunner::CreateForm(doc);
    assert(form != nullptr);
    assert(form->GetTitle() == "StylingTest");
    assert(form->GetBackground() == core::Color(30, 40, 50, 255));

    const auto canvas = std::dynamic_pointer_cast<layout::Canvas>(form->GetContent());
    assert(canvas != nullptr);
    assert(canvas->GetChildrenCount() == 1);

    [[maybe_unused]] const auto* const childBtn = dynamic_cast<controls::Button*>(canvas->GetChild(0));
    assert(childBtn != nullptr);
    assert(childBtn->GetVisibility() == layout::Visibility::Collapsed);
    assert(childBtn->GetBackground() == core::Color(255, 0, 0, 255));
    assert(childBtn->GetForeground() == core::Color(0, 255, 0, 255));
    assert(childBtn->GetFontSize() == 18.0f);
    assert(childBtn->GetFontFamily() == "Arial");
    assert(childBtn->GetFontWeight() == text::FontWeight::Bold);

    compat::println("  [PASS] LiveFormRunner styling & visibility reflection verified.");
}

/// <summary>
/// 9. Verifies LiveFormRunner support for Form AutoSize/AutoSizeMode, control AutoSize, and PictureBox SizeMode::AutoSize.
/// 9. 驗證 LiveFormRunner 對 Form 的 AutoSize/AutoSizeMode、控制項 AutoSize 以及 PictureBox SizeMode::AutoSize 支援。
/// </summary>
static auto TestLiveFormRunnerAutoSizeSupport() -> void {
    namespace core = cppui::core;
    namespace app = cppui::app;
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    namespace graphics = cppui::graphics;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    compat::println("[Test 9] LiveFormRunner AutoSize & PictureBox SizeMode Reflection...");

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.title = "AutoSizeLiveTest";
    settings.initialSize = core::Size(500.0f, 350.0f);
    settings.autoSize = true;
    settings.autoSizeMode = "GrowOnly";
    doc.SetSettings(settings);

    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");

    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "autoBtn");
    btn->SetProperty("Content", designer::PropertyValue(std::string("Auto Button")));
    btn->SetProperty("AutoSize", designer::PropertyValue(true));

    auto pb = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "autoPb");
    pb->SetProperty("AutoSize", designer::PropertyValue(true));

    static_cast<void>(root->AddChild(std::move(btn)));
    static_cast<void>(root->AddChild(std::move(pb)));
    doc.SetRoot(std::move(root));

    const auto form = preview::LiveFormRunner::CreateForm(doc);
    assert(form != nullptr);
    assert(form->GetAutoSize() == true);
    assert(form->GetAutoSizeMode() == app::AutoSizeMode::GrowOnly);

    const auto canvas = std::dynamic_pointer_cast<layout::Canvas>(form->GetContent());
    assert(canvas != nullptr);
    assert(canvas->GetChildrenCount() == 2);

    [[maybe_unused]] const auto* const childBtn = dynamic_cast<controls::Button*>(canvas->GetChild(0));
    assert(childBtn != nullptr);
    assert(childBtn->GetAutoSize() == true);

    [[maybe_unused]] const auto* const childPb = dynamic_cast<controls::PictureBox*>(canvas->GetChild(1));
    assert(childPb != nullptr);
    assert(childPb->GetAutoSize() == true);
    assert(childPb->GetSizeMode() == graphics::PictureBoxSizeMode::AutoSize);

    compat::println("  [PASS] LiveFormRunner AutoSize and PictureBox size mode verified.");
}

/// <summary>
/// 10. Verifies PictureBox asset copying during ProjectExporter::ExportProject and FontWeight round-trip safety.
/// 10. 驗證 PictureBox 匯出時自動複製圖片至 assets/ 與 FontWeight 經 JSON 往返後不產生 400.0f 編譯錯誤。
/// </summary>
static auto TestPictureBoxAssetExportAndFontWeightRoundTrip() -> void {
    namespace designer = cppui::designer;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Test 10] PictureBox Asset Export & FontWeight JSON Round-Trip...");

    const compat::filesystem::path tempRoot = compat::filesystem::temp_directory_path() / "cppui_pb_export_test";
    const compat::filesystem::path exportDir = tempRoot / "out_proj";
    std::error_code ec;
    compat::filesystem::remove_all(tempRoot, ec);
    compat::filesystem::create_directories(tempRoot, ec);

    const compat::filesystem::path srcImg = tempRoot / "sample_logo.png";
    {
        std::ofstream imgOut(srcImg.string(), std::ios::binary);
        imgOut << "FAKEPNGDATA";
    }

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.className = "MediaForm";
    settings.targetNamespace = "MediaApp";
    doc.SetSettings(settings);

    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "mainCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btnOk");
    btn->SetProperty("Content", designer::PropertyValue(std::string("確定")));
    btn->SetProperty("FontWeight", designer::PropertyValue(std::int32_t(400)));

    auto pb = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "logoBox");
    pb->SetProperty("Source", designer::PropertyValue(srcImg.string()));

    static_cast<void>(root->AddChild(std::move(btn)));
    static_cast<void>(root->AddChild(std::move(pb)));
    doc.SetRoot(std::move(root));

    // Round-trip via FormSerializer (numbers deserialize as double)
    // 經由 FormSerializer 反序列化（數字變為 double）
    const auto jsonRes = designer::FormSerializer::Serialize(doc);
    assert(jsonRes.has_value());
    auto deserRes = designer::FormSerializer::Deserialize(*jsonRes);
    assert(deserRes.has_value());

    exporter::ProjectExportOptions opts;
    opts.outputDirectory = exportDir.string();
    opts.projectName = "MediaExportApp";
    opts.formClassName = "MediaForm";
    opts.targetNamespace = "MediaApp";

    const auto expRes = exporter::ProjectExporter::ExportProject(*deserRes.value(), opts);
    assert(expRes.success);
    assert(compat::filesystem::exists(exportDir / "assets" / "sample_logo.png", ec));

    std::ifstream designerHpp((exportDir / "include" / "MediaApp" / "MediaForm.designer.hpp").string());
    const std::string headerCode((std::istreambuf_iterator<char>(designerHpp)), std::istreambuf_iterator<char>());
    assert(headerCode.find("SetImageLocation(\"assets/sample_logo.png\")") != std::string::npos);
    assert(headerCode.find("SetFontWeight(400.0f)") == std::string::npos);

    std::ifstream cmakeFile((exportDir / "CMakeLists.txt").string());
    const std::string cmakeText((std::istreambuf_iterator<char>(cmakeFile)), std::istreambuf_iterator<char>());
    assert(cmakeText.find("copy_directory") != std::string::npos);
    (void)headerCode;
    (void)cmakeText;

    compat::filesystem::remove_all(tempRoot, ec);
    compat::println("  [PASS] PictureBox asset copy, relative path rewrite, and FontWeight round-trip verified.");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=== CPPUI Designer Phase 5 E2E Integration Test Suite ===");

    TestAdminFormAssembly();
    TestLiveCodePreviewAndSourceMap();
    TestLiveFormInstantiationAndInteraction();
    TestThemeSwitchingInLiveForm();
    TestLosslessProjectSerialization();
    TestCMakeProjectExportDirectory();
    TestIncrementalUserCodeProtection();
    TestLiveFormRunnerStylingAndVisibility();
    TestLiveFormRunnerAutoSizeSupport();
    TestPictureBoxAssetExportAndFontWeightRoundTrip();

    compat::println("=== All Phase 5 E2E Integration Tests Passed Successfully! ===");
    return 0;
}
