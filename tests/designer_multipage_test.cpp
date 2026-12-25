// filepath: tests/designer_multipage_test.cpp
/**
 * @file designer_multipage_test.cpp
 * @brief Unit and integration tests for multi-window / multi-page ProjectDocument,
 *        v2.0.0 ProjectSerializer (plus v1.0.0 backward compatibility), Page codegen,
 *        multi-page ProjectExporter, Inspector metadata, and LiveFormRunner::CreatePage.
 *        多視窗／多頁面設計器專案模型、v2/v1 序列化、程式碼生成、多頁匯出與預覽測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/app/PageHostForm.hpp"

namespace {

using cppui::designer::DocumentKind;
using cppui::designer::FormDocumentNode;
using cppui::designer::FormSerializer;
using cppui::designer::FormSettings;
using cppui::designer::NodeType;
using cppui::designer::ProjectDocument;
using cppui::designer::ProjectSerializer;
using cppui::designer::PropertyValue;
using cppui::designer::WidgetNode;
using cppui::designer::codegen::CodegenOptions;
using cppui::designer::codegen::FormClassEmitter;
using cppui::designer::exporter::ProjectExporter;
using cppui::designer::exporter::ProjectExportOptions;
using cppui::designer::inspector::InheritanceMetadataRegistry;
using cppui::designer::inspector::InspectorPanel;
using cppui::designer::preview::LiveFormRunner;

/// <summary>
/// RAII temporary directory guard removed on scope exit.
/// 離開作用域自動刪除暫存目錄之 RAII 守衛。
/// </summary>
struct TempDirGuard final {
    compat::filesystem::path path;
    explicit TempDirGuard(const std::string& name)
        : path(compat::filesystem::temp_directory_path() / name) {
        std::error_code ec;
        compat::filesystem::remove_all(path, ec);
        compat::filesystem::create_directories(path, ec);
    }
    ~TempDirGuard() {
        std::error_code ec;
        compat::filesystem::remove_all(path, ec);
    }
};

/// <summary>
/// Helper reading an entire file into a string.
/// 讀取完整檔案文字之輔助函式。
/// </summary>
static auto ReadTextFile(const compat::filesystem::path& filePath) -> std::string {
    std::ifstream ifs(filePath.string(), std::ios::in | std::ios::binary);
    assert(ifs.is_open());
    std::ostringstream ss;
    ss << ifs.rdbuf();
    return ss.str();
}

/// <summary>
/// Tests ProjectDocument CRUD, uniqueness guards, active/startup tracking, and reactive signals.
/// 測試 ProjectDocument 新增/刪除、唯一性檢查、作用中/啟動文件追蹤與反應式信號。
/// </summary>
static auto TestProjectDocumentLifecycle() -> void {
    ProjectDocument project("DemoSuite", "DemoApp");
    assert(project.GetProjectName() == "DemoSuite");
    assert(project.GetDefaultNamespace() == "DemoApp");
    assert(project.GetDocumentCount() == 0U);
    assert(project.GetDocument(0U) == nullptr);
    assert(project.GetActiveDocument() == nullptr);
    assert(project.GetStartupDocument() == nullptr);

    // Null guard
    bool threw = false;
    try {
        (void)project.AddDocument(nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // Reactive signal counters
    std::size_t addedCount = 0U;
    std::size_t removedCount = 0U;
    std::size_t activeCount = 0U;
    std::size_t startupCount = 0U;
    const auto c1 = project.DocumentAddedSignal().Connect([&](const auto&) -> void { ++addedCount; });
    const auto c2 = project.DocumentRemovedSignal().Connect([&](const auto&) -> void { ++removedCount; });
    const auto c3 = project.ActiveDocumentChangedSignal().Connect([&](const auto&) -> void { ++activeCount; });
    const auto c4 = project.StartupDocumentChangedSignal().Connect([&](const auto&) -> void { ++startupCount; });
    (void)c1; (void)c2; (void)c3; (void)c4;

    // Auto-generated names
    const auto formId = project.CreateDocument(DocumentKind::Form);
    assert(formId.has_value());
    const auto page1Id = project.CreateDocument(DocumentKind::Page);
    assert(page1Id.has_value());
    const auto page2Id = project.CreateDocument(DocumentKind::Page, "UserPickerPage");
    assert(page2Id.has_value());
    assert(project.GetDocumentCount() == 3U);
    assert(addedCount == 3U);

    assert(project.FindDocumentByClassName("Form1") != nullptr);
    assert(project.FindDocumentByClassName("Page1") != nullptr);
    assert(project.FindDocumentByClassName("UserPickerPage") != nullptr);
    assert(project.FindDocumentByClassName("Missing") == nullptr);
    assert(project.FindDocumentById("missing-id") == nullptr);

    // Invalid identifier & duplicate class name guards
    assert(!project.CreateDocument(DocumentKind::Page, "123Invalid").has_value());
    assert(!project.CreateDocument(DocumentKind::Page, "Page1").has_value());

    // Empty className & duplicate ID guards via AddDocument
    FormSettings emptySettings;
    emptySettings.className.clear();
    assert(!project.AddDocument(std::make_unique<FormDocumentNode>(emptySettings)).has_value());
    auto dupIdDoc = std::make_unique<FormDocumentNode>();
    dupIdDoc->SetDocumentId(*formId);
    assert(!project.AddDocument(std::move(dupIdDoc)).has_value());

    // Const lookups
    const ProjectDocument& constRef = project;
    assert(constRef.GetDocument(1U) != nullptr);
    assert(constRef.GetDocument(99U) == nullptr);
    assert(constRef.FindDocumentById(*page1Id) != nullptr);
    assert(constRef.FindDocumentById("nope") == nullptr);
    assert(constRef.FindDocumentByClassName("Page1") != nullptr);
    assert(constRef.FindDocumentByClassName("nope") == nullptr);
    assert(constRef.GetActiveDocument() != nullptr);
    assert(constRef.GetStartupDocument() != nullptr);

    // Active & startup switching + missing ID errors
    assert(!project.SetActiveDocument("nope").has_value());
    assert(!project.SetStartupDocument("nope").has_value());
    assert(project.SetActiveDocument(*page2Id).has_value());
    assert(project.SetStartupDocument(*page2Id).has_value());
    assert(activeCount == 1U && startupCount == 1U);
    assert(project.GetActiveDocumentId() == *page2Id);
    assert(project.GetStartupDocumentId() == *page2Id);

    // Remove active/startup falls back to first remaining document
    assert(!project.RemoveDocument("nope").has_value());
    assert(project.RemoveDocument(*page2Id).has_value());
    assert(removedCount == 1U);
    assert(project.GetActiveDocumentId() == *formId);
    assert(project.GetStartupDocumentId() == *formId);

    // Cannot remove the last remaining document
    assert(project.RemoveDocument(*page1Id).has_value());
    assert(!project.RemoveDocument(*formId).has_value());

    compat::println("[PASS] TestProjectDocumentLifecycle");
}

/// <summary>
/// Tests v2.0.0 ProjectSerializer round-trip, v1.0.0 backward compatibility, and malformed inputs.
/// 測試 v2.0.0 多頁面序列化往返、v1.0.0 單表單向下相容與損毀輸入容錯。
/// </summary>
static auto TestProjectSerializerRoundTripAndCompat() -> void {
    // 1. v2.0.0 multi-document round-trip
    ProjectDocument proj("MultiDemo", "MultiApp");
    const auto mainId = proj.CreateDocument(DocumentKind::Form, "MainForm").value();
    const auto pickerId = proj.CreateDocument(DocumentKind::Page, "PickerPage").value();
    auto* const pickerDoc = proj.FindDocumentById(pickerId);
    FormSettings pickerSettings = pickerDoc->GetSettings();
    pickerSettings.resultType = "std::string";
    pickerSettings.title = "Select Item";
    pickerSettings.initialSize = cppui::core::Size(360.0f, 240.0f);
    pickerDoc->SetSettings(pickerSettings);
    auto okBtn = std::make_unique<WidgetNode>(NodeType::Button, "btnOk");
    okBtn->SetProperty("Content", PropertyValue(std::string("Confirm")));
    assert(pickerDoc->GetRoot()->AddChild(std::move(okBtn)).has_value());
    assert(proj.SetStartupDocument(pickerId).has_value());
    assert(proj.SetActiveDocument(mainId).has_value());

    const auto ser1 = ProjectSerializer::Serialize(proj);
    assert(ser1.has_value());
    assert(ser1->find("\"schemaVersion\": \"2.0.0\"") != std::string::npos);

    const auto deser = ProjectSerializer::Deserialize(*ser1);
    assert(deser.has_value());
    assert((*deser)->GetDocumentCount() == 2U);
    assert((*deser)->GetProjectName() == "MultiDemo");
    assert((*deser)->GetStartupDocument()->GetSettings().className == "PickerPage");
    assert((*deser)->GetStartupDocument()->GetSettings().documentKind == DocumentKind::Page);
    assert((*deser)->GetStartupDocument()->GetSettings().resultType == "std::string");
    assert((*deser)->GetActiveDocument()->GetSettings().className == "MainForm");

    const auto ser2 = ProjectSerializer::Serialize(**deser);
    assert(ser2.has_value() && *ser1 == *ser2);

    // 2. Legacy v1.0.0 single-form .cppui.json backward compatibility
    FormSettings legacySettings;
    legacySettings.className = "LegacyForm";
    legacySettings.targetNamespace = "LegacyApp";
    FormDocumentNode legacyDoc(legacySettings);
    legacyDoc.SetRoot(std::make_unique<WidgetNode>(NodeType::Canvas, "legacyCanvas"));
    const auto v1Json = FormSerializer::Serialize(legacyDoc);
    assert(v1Json.has_value());
    assert(v1Json->find("\"schemaVersion\": \"1.0.0\"") != std::string::npos);
    assert(v1Json->find("documentKind") == std::string::npos); // elided for Form!
    assert(v1Json->find("resultType") == std::string::npos);   // elided when empty!

    const auto upgraded = ProjectSerializer::Deserialize(*v1Json);
    assert(upgraded.has_value());
    assert((*upgraded)->GetDocumentCount() == 1U);
    assert((*upgraded)->GetDocument(0U)->GetSettings().className == "LegacyForm");
    assert((*upgraded)->GetDocument(0U)->GetSettings().documentKind == DocumentKind::Form);

    // 3. Malformed / invalid JSON fault tolerance
    assert(!ProjectSerializer::Deserialize("{").has_value());
    assert(!ProjectSerializer::Deserialize("[]").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"root": null})").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"schemaVersion":"2.0.0","documents":[]})").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"schemaVersion":"2.0.0","documents":[{"schemaVersion":"1.0.0","root":{"type":"BadType","uuid":"1","id":"x"}}]})").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"schemaVersion":"2.0.0","documents":[{"schemaVersion":"1.0.0","formSettings":{"className":"Same"},"root":null},{"schemaVersion":"1.0.0","formSettings":{"className":"Same"},"root":null}]})").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"schemaVersion":"1.0.0","root":{"type":"BadNode","uuid":"1","id":"x"}})").has_value());
    assert(!ProjectSerializer::Deserialize(R"({"schemaVersion":"1.0.0","formSettings":{"className":""},"root":null})").has_value());

    compat::println("[PASS] TestProjectSerializerRoundTripAndCompat");
}

/// <summary>
/// Tests Page codegen (void & typed TResult), Inspector DocumentKind/ResultType,
/// LiveFormRunner::CreatePage, and multi-page ProjectExporter (Form & Page startup).
/// 測試 Page 程式碼生成、Inspector 屬性、LiveFormRunner::CreatePage 與多頁專案匯出。
/// </summary>
static auto TestCodegenInspectorPreviewAndExporter() -> void {
    // 1. Inspector DocumentKind & ResultType metadata
    const auto kindOptions = InheritanceMetadataRegistry::GetEnumOptions("DocumentKind");
    assert(kindOptions.size() == 2U && kindOptions[0] == "Form" && kindOptions[1] == "Page");

    FormDocumentNode doc;
    doc.SetRoot(std::make_unique<WidgetNode>(NodeType::Canvas, "rootCanvas"));
    cppui::designer::CommandHistoryManager hist;
    cppui::designer::surface::SelectionModel sm;
    InspectorPanel panel(&doc, &hist, &sm);
    assert(panel.FindProperty("DocumentKind").has_value());
    assert(panel.FindProperty("ResultType").has_value());
    assert(!panel.ChangeProperty("DocumentKind", PropertyValue(std::string("InvalidKind"))));
    assert(panel.ChangeProperty("DocumentKind", PropertyValue(std::string("Page"))));
    assert(panel.ChangeProperty("ResultType", PropertyValue(std::string("std::string"))));
    assert(doc.GetSettings().documentKind == DocumentKind::Page);
    assert(doc.GetSettings().resultType == "std::string");
    assert(panel.FindProperty("DocumentKind")->currentValue.Get<std::string>().value_or("") == "Page");
    assert(panel.FindProperty("ResultType")->currentValue.Get<std::string>().value_or("") == "std::string");

    // 2. FormClassEmitter for TypedPage<std::string> and TypedPage<void>
    FormClassEmitter emitter;
    CodegenOptions opts;
    opts.formClassName = "PickerPage";
    opts.rootNamespace = "DemoApp";
    const std::string typedHdr = emitter.EmitDesignerHeader(doc, opts);
    assert(typedHdr.find("#include \"ui/app/Page.hpp\"") != std::string::npos);
    assert(typedHdr.find("class PickerPage_Designer : public cppui::app::TypedPage<std::string>") != std::string::npos);
    assert(typedHdr.find("SetPreferredSize(") != std::string::npos);
    assert(typedHdr.find("SetFormSize(") == std::string::npos);

    FormSettings voidSettings = doc.GetSettings();
    voidSettings.resultType.clear();
    doc.SetSettings(voidSettings);
    const std::string voidHdr = emitter.EmitDesignerHeader(doc, opts);
    assert(voidHdr.find("class PickerPage_Designer : public cppui::app::TypedPage<void>") != std::string::npos);

    // 3. LiveFormRunner::CreatePage & CreateForm auto-wrapping in PageHostForm
    auto page = LiveFormRunner::CreatePage(doc);
    assert(page != nullptr);
    assert(page->GetPreferredSize().width == doc.GetSettings().initialSize.width);
    auto wrappedForm = LiveFormRunner::CreateForm(doc);
    assert(std::dynamic_pointer_cast<cppui::app::PageHostForm>(wrappedForm) != nullptr);

    // 4. Multi-page ProjectExporter (Form startup + Page startup + JSON save/load)
    TempDirGuard tmpDir("cppui_multipage_export_test");
    ProjectDocument project("MultiExportApp", "ExportNs");
    const auto mainId = project.CreateDocument(DocumentKind::Form, "MainForm").value();
    const auto pageId = project.CreateDocument(DocumentKind::Page, "DetailPage").value();
    auto* const detailDoc = project.FindDocumentById(pageId);
    FormSettings ds = detailDoc->GetSettings();
    ds.resultType = "std::int32_t";
    detailDoc->SetSettings(ds);

    const auto jsonPath = tmpDir.path / "project.cppui.json";
    assert(ProjectExporter::SaveMultiPageProjectJson(project, jsonPath.string()));
    const auto loaded = ProjectExporter::LoadMultiPageProjectJson(jsonPath.string());
    assert(loaded.has_value() && (*loaded)->GetDocumentCount() == 2U);
    assert(!ProjectExporter::LoadMultiPageProjectJson((tmpDir.path / "missing.json").string()).has_value());

    ProjectExportOptions expOpts;
    expOpts.outputDirectory = (tmpDir.path / "out_form").string();
    expOpts.projectName = "MultiExportApp";
    expOpts.targetNamespace = "ExportNs";
    expOpts.overwriteBuildFiles = true;
    const auto resForm = ProjectExporter::ExportMultiPageProject(project, expOpts);
    assert(resForm.success);
    const std::string cmakeText = ReadTextFile(compat::filesystem::path(expOpts.outputDirectory) / "CMakeLists.txt");
    assert(cmakeText.find("MainForm.hpp") != std::string::npos);
    assert(cmakeText.find("DetailPage.hpp") != std::string::npos);
    const std::string mainCppForm = ReadTextFile(compat::filesystem::path(expOpts.outputDirectory) / "src" / "main.cpp");
    assert(mainCppForm.find("ExportNs::MainForm") != std::string::npos);

    // Switch startup to Page -> main.cpp wraps it in PageHostForm
    assert(project.SetStartupDocument(pageId).has_value());
    expOpts.outputDirectory = (tmpDir.path / "out_page").string();
    const auto resPage = ProjectExporter::ExportMultiPageProject(project, expOpts);
    assert(resPage.success);
    const std::string mainCppPage = ReadTextFile(compat::filesystem::path(expOpts.outputDirectory) / "src" / "main.cpp");
    assert(mainCppPage.find("cppui::app::PageHostForm") != std::string::npos);
    assert(mainCppPage.find("ExportNs::DetailPage") != std::string::npos);

    // Re-exporting triggers incremental user source merge cleanly
    const auto resSecond = ProjectExporter::ExportMultiPageProject(project, expOpts);
    assert(resSecond.success);

    // Empty ProjectDocument export fails cleanly
    const ProjectDocument emptyProject;
    assert(!ProjectExporter::ExportMultiPageProject(emptyProject, expOpts).success);

    (void)mainId;
    compat::println("[PASS] TestCodegenInspectorPreviewAndExporter");
}

/// <summary>
/// Exercises remaining branches across ProjectExporter (single & multi-page, asset collisions,
/// legacy repair, malformed MergeUserSource stubs, and empty namespaces).
/// 補齊 ProjectExporter 單頁/多頁匯出、資源檔名衝突、舊檔自動修復與合併異常 Stub 之分支。
/// </summary>
static auto TestProjectExporterAllBranches() -> void {
    TempDirGuard tmpDir("cppui_exporter_branches_test");

    // 1. Create two distinct image files with the SAME leaf filename to trigger collision suffixing
    const auto dirA = tmpDir.path / "dirA";
    const auto dirB = tmpDir.path / "dirB";
    std::error_code ec;
    compat::filesystem::create_directories(dirA, ec);
    compat::filesystem::create_directories(dirB, ec);
    const auto imgA = dirA / "logo.png";
    const auto imgB = dirB / "logo.png";
    {
        std::ofstream(imgA.string(), std::ios::binary) << "PNG_A";
        std::ofstream(imgB.string(), std::ios::binary) << "PNG_B";
    }

    FormDocumentNode doc;
    doc.SetRoot(std::make_unique<WidgetNode>(NodeType::Canvas, "RootCanvas"));
    auto picA = std::make_unique<WidgetNode>(NodeType::PictureBox, "picA");
    picA->SetProperty("Source", PropertyValue(imgA.string()));
    auto picADup = std::make_unique<WidgetNode>(NodeType::PictureBox, "picADup");
    picADup->SetProperty("Source", PropertyValue(imgA.string()));
    auto picB = std::make_unique<WidgetNode>(NodeType::PictureBox, "picB");
    picB->SetProperty("Source", PropertyValue(imgB.string()));
    auto picMissing = std::make_unique<WidgetNode>(NodeType::PictureBox, "picMissing");
    picMissing->SetProperty("Source", PropertyValue((tmpDir.path / "does_not_exist.png").string()));
    auto picEmpty = std::make_unique<WidgetNode>(NodeType::PictureBox, "picEmpty");
    picEmpty->SetProperty("Source", PropertyValue(std::string("")));
    assert(doc.GetRoot()->AddChild(std::move(picA)).has_value());
    assert(doc.GetRoot()->AddChild(std::move(picADup)).has_value());
    assert(doc.GetRoot()->AddChild(std::move(picB)).has_value());
    assert(doc.GetRoot()->AddChild(std::move(picMissing)).has_value());
    assert(doc.GetRoot()->AddChild(std::move(picEmpty)).has_value());

    // 2. Single-page ExportProject with options disabled + asset copy + collision handling
    const auto singleOut = tmpDir.path / "single";
    ProjectExportOptions sOpts;
    sOpts.outputDirectory = singleOut.string();
    sOpts.projectName = "SingleApp";
    sOpts.targetNamespace = "";
    sOpts.formClassName = "ExportForm";
    sOpts.generateCMakeLists = false;
    sOpts.generateGitignore = false;
    sOpts.generateMainCpp = false;
    const auto sRes1 = ProjectExporter::ExportProject(doc, sOpts);
    assert(sRes1.success);
    assert(compat::filesystem::exists(singleOut / "assets" / "logo.png"));
    assert(compat::filesystem::exists(singleOut / "assets" / "logo_1.png"));

    // 3. Re-export with legacy broken CMakeLists.txt & main.cpp -> auto-repair triggered
    {
        std::ofstream((singleOut / "CMakeLists.txt").string()) << "target_link_libraries(app PRIVATE cppui)\n";
        std::ofstream((singleOut / "src" / "main.cpp").string())
            << "int main() { cppui::app::Application app; return app.Run(nullptr); }\n";
    }
    sOpts.generateCMakeLists = true;
    sOpts.generateGitignore = true;
    sOpts.generateMainCpp = true;
    sOpts.overwriteBuildFiles = false;
    sOpts.incrementalUserCode = false;
    const auto sRes2 = ProjectExporter::ExportProject(doc, sOpts);
    assert(sRes2.success);
    assert(sRes2.updatedFiles.size() >= 2U);

    // Re-export again when files are already repaired and gitignore exists
    const auto sRes3 = ProjectExporter::ExportProject(doc, sOpts);
    assert(sRes3.success);

    // 4. Multi-page export with empty namespace, fallback projectName/targetNamespace,
    //    overwriteDesignerHpp=false, incrementalUserCode=false, generate*=false
    ProjectDocument emptyNsProj("FallbackProj", "");
    assert(emptyNsProj.CreateDocument(DocumentKind::Form, "HomeForm").has_value());
    const auto mpOut = tmpDir.path / "mp_empty_ns";
    ProjectExportOptions mpOpts;
    mpOpts.outputDirectory = mpOut.string();
    mpOpts.projectName = "";
    mpOpts.targetNamespace = "";
    mpOpts.overwriteDesignerHpp = false;
    mpOpts.overwriteBuildFiles = false;
    mpOpts.incrementalUserCode = false;
    assert(ProjectExporter::ExportMultiPageProject(emptyNsProj, mpOpts).success);
    assert(compat::filesystem::exists(mpOut / "include" / "HomeForm.hpp"));

    // Re-export same dir with generateCMakeLists/generateMainCpp=false
    mpOpts.generateCMakeLists = false;
    mpOpts.generateMainCpp = false;
    assert(ProjectExporter::ExportMultiPageProject(emptyNsProj, mpOpts).success);

    // Re-export with overwriteBuildFiles=true and generate*=true
    mpOpts.generateCMakeLists = true;
    mpOpts.generateMainCpp = true;
    mpOpts.overwriteBuildFiles = true;
    assert(ProjectExporter::ExportMultiPageProject(emptyNsProj, mpOpts).success);

    // 5. MergeUserSource edge cases: malformed stubs, constructor skip, brace fallback, EOF fallback
    assert(ProjectExporter::MergeUserSource("", "void MyForm::NoParen", "MyForm").empty());
    assert(ProjectExporter::MergeUserSource("", "void MyForm::NoBrace(int x)", "MyForm").empty());
    assert(ProjectExporter::MergeUserSource("", "void MyForm::NoCloseBrace(int x) {", "MyForm").empty());
    const std::string generated =
        "MyForm::MyForm() {}\n"
        "void MyForm::ValidNew(int x) {\n    return;\n}\n";
    const std::string existingWithBrace = "class Dummy {\n};";
    const std::string mergedBrace = ProjectExporter::MergeUserSource(existingWithBrace, generated, "MyForm");
    assert(mergedBrace.find("MyForm::ValidNew") != std::string::npos);

    const std::string existingNoBrace = "// no closing brace at all";
    const std::string mergedEof = ProjectExporter::MergeUserSource(existingNoBrace, generated, "MyForm");
    assert(mergedEof.find("MyForm::ValidNew") != std::string::npos);

    const std::string existingSame = "void MyForm::ValidNew(int x) {}";
    assert(ProjectExporter::MergeUserSource(existingSame, generated, "MyForm") == existingSame);

    // 6. Save/Load single-page project JSON failure on missing file
    assert(!ProjectExporter::LoadProjectJson((tmpDir.path / "missing_single.json").string()).has_value());

    compat::println("[PASS] TestProjectExporterAllBranches");
}

} // namespace

/// <summary>
/// Test executable entry point for multi-page Designer integration.
/// 測試執行檔進入點。
/// </summary>
int main() {
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Multi-Page Designer Integration Suite       ");
    compat::println("==========================================================");

    TestProjectDocumentLifecycle();
    TestProjectSerializerRoundTripAndCompat();
    TestCodegenInspectorPreviewAndExporter();
    TestProjectExporterAllBranches();

    compat::println("==========================================================");
    compat::println(" ALL MULTI-PAGE DESIGNER TESTS PASSED!                    ");
    compat::println("==========================================================");
    return 0;
}
