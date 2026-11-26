// filepath: examples/virtualized_list_demo/main.cpp
/**
 * @file main.cpp
 * @brief UI virtualization and advanced controls showcase (ListBox 100k items, TreeView, DataGrid, TextBox clipboard).
 *        UI 虛擬化與高階展示控制項範例 (ListBox 100k、TreeView、DataGrid、TextBox 剪貼簿)。
 */

#include "compat/Compat.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/DataGrid.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/controls/TreeView.hpp"
#include "ui/layout/StackPanel.hpp"
#include <cstddef>
#include <memory>
#include <string>

namespace {

/// <summary>
/// Main form demonstrating virtualized 100k ListBox, lazy TreeView, DataGrid, and clipboard-enabled TextBox.
/// 展示虛擬化 10 萬筆 ListBox、延遲展開 TreeView、DataGrid 與支援剪貼簿之 TextBox 的主視窗表單。
/// </summary>
class VirtualizedDemoForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs VirtualizedDemoForm and populates showcase controls.
    /// 建構 VirtualizedDemoForm 並填充展示控制項與資料。
    /// </summary>
    VirtualizedDemoForm() {
        namespace app = cppui::app;
        namespace controls = cppui::controls;
        namespace core = cppui::core;
        namespace layout = cppui::layout;

        SetTitle("CppUI P2 Showcase: Virtualization, Controls & Clipboard");
        SetWidth(920.0f);
        SetHeight(650.0f);
        SetAutoSize(true);
        SetAutoSizeMode(app::AutoSizeMode::GrowOnly);

        auto rootPanel = std::make_shared<layout::StackPanel>();
        rootPanel->SetOrientation(layout::Orientation::Vertical);

        auto lblHeader = std::make_shared<controls::Label>("P2 Showcase: Virtualization & Advanced Controls");
        lblHeader->SetMargin(core::Thickness(12.0f, 12.0f, 12.0f, 6.0f));
        rootPanel->AddChild(lblHeader);

        // 1. TextBox supporting native system clipboard / 1. TextBox 支援系統剪貼簿
        auto txtInput = std::make_shared<controls::TextBox>();
        txtInput->SetText("Try Ctrl+C, Ctrl+V, or Right-Click here!");
        txtInput->SetWidth(400.0f);
        txtInput->SetHeight(28.0f);
        txtInput->SetMargin(core::Thickness(12.0f, 4.0f, 12.0f, 8.0f));
        rootPanel->AddChild(txtInput);

        auto columnsPanel = std::make_shared<layout::StackPanel>();
        columnsPanel->SetOrientation(layout::Orientation::Horizontal);
        columnsPanel->SetMargin(core::Thickness(12.0f));

        // 2. Virtualized ListBox with 100,000 items / 2. 虛擬化清單方塊 (100,000 筆資料)
        auto list = std::make_shared<controls::ListBox>();
        list->SetWidth(250.0f);
        list->SetHeight(480.0f);
        list->SetVirtualizationEnabled(true);
        for (std::size_t i = 1; i <= 100000; ++i) {
            list->AddItem("Virtual Record #" + compat::to_string(i));
        }
        columnsPanel->AddChild(list);

        // 3. Hierarchical TreeView with lazy expansion handler / 3. 階層樹狀檢視 (TreeView)
        auto tree = std::make_shared<controls::TreeView>();
        tree->SetWidth(250.0f);
        tree->SetHeight(480.0f);
        tree->SetMargin(core::Thickness(10.0f, 0.0f, 10.0f, 0.0f));

        auto cRoot = tree->AddRootItem("C: Local Disk");
        auto sys = cRoot->AddItem("Windows");
        sys->AddItem("System32");
        sys->AddItem("Fonts");
        auto prog = cRoot->AddItem("Program Files");
        prog->AddItem("CppUI Framework");

        auto dRoot = tree->AddRootItem("D: Projects");
        dRoot->SetExpandingHandler([](controls::TreeViewItem& item) -> void {
            item.AddItem("Repository Alpha");
            item.AddItem("Repository Beta");
        });
        cRoot->SetExpanded(true);
        columnsPanel->AddChild(tree);

        // 4. Multi-column DataGrid / 4. 多欄表格控制項 (DataGrid)
        auto grid = std::make_shared<controls::DataGrid>();
        grid->SetWidth(340.0f);
        grid->SetHeight(480.0f);
        grid->AddColumn("ID", controls::DataGridLength::Pixel(50.0f));
        grid->AddColumn("Component", controls::DataGridLength::Star(2.0f));
        grid->AddColumn("Status", controls::DataGridLength::Auto());

        grid->AddRow({"1", "VirtualizingStackPanel", "Active"});
        grid->AddRow({"2", "Native Clipboard", "Active"});
        grid->AddRow({"3", "TreeView Control", "Active"});
        grid->AddRow({"4", "DataGrid Control", "Active"});
        grid->AddRow({"5", "DevTools Inspector", "Active"});
        columnsPanel->AddChild(grid);

        rootPanel->AddChild(columnsPanel);
        SetContent(rootPanel);
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~VirtualizedDemoForm() override = default;
};

} // namespace

/// <summary>
/// Application entry point building host and running VirtualizedDemoForm.
/// 應用程式進入點，建置宿主並啟動 VirtualizedDemoForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    cppui::app::AppBuilder builder;
    auto app = builder.Build();
    return app.Run<VirtualizedDemoForm>();
}
