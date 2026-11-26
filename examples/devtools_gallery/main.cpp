// filepath: examples/devtools_gallery/main.cpp
/**
 * @file main.cpp
 * @brief Visual diagnostics and Visual Tree Inspector (DevTools) showcase demo.
 *        視覺化診斷工具與 Visual Tree Inspector (DevTools) 展示範例。
 */

#include "compat/Compat.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/diagnostics/VisualTreeInspector.hpp"
#include "ui/layout/StackPanel.hpp"
#include <memory>

namespace {

/// <summary>
/// Main form demonstrating the DevTools visual tree inspector and element picker.
/// 展示 DevTools 視覺樹檢視器與元件選取器的主視窗表單。
/// </summary>
class DevToolsDemoForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs DevToolsDemoForm and initializes diagnostic controls.
    /// 建構 DevToolsDemoForm 並初始化診斷展示控制項。
    /// </summary>
    DevToolsDemoForm() {
        namespace app = cppui::app;
        namespace controls = cppui::controls;
        namespace core = cppui::core;
        namespace diagnostics = cppui::diagnostics;
        namespace layout = cppui::layout;

        SetTitle("CppUI DevTools Gallery [Press F12 to inspect]");
        SetWidth(720.0f);
        SetHeight(520.0f);
        SetAutoSize(true);
        SetAutoSizeMode(app::AutoSizeMode::GrowOnly);

        auto rootPanel = std::make_shared<layout::StackPanel>();
        rootPanel->SetOrientation(layout::Orientation::Vertical);
        rootPanel->SetMargin(core::Thickness(20.0f));

        auto lblTitle = std::make_shared<controls::Label>("Visual Tree Inspector & Diagnostics Demo");
        rootPanel->AddChild(lblTitle);

        auto lblHelp = std::make_shared<controls::Label>(
            "Press F12 to toggle DevTools overlay. Click buttons below to test Dirty Rect flashing.");
        lblHelp->SetMargin(core::Thickness(0.0f, 6.0f, 0.0f, 16.0f));
        rootPanel->AddChild(lblHelp);

        auto btnToggleInspector = std::make_shared<controls::Button>("Toggle DevTools Inspector (F12)");
        btnToggleInspector->SetWidth(280.0f);
        btnToggleInspector->SetHeight(32.0f);
        btnToggleInspector->SetMargin(core::Thickness(0.0f, 0.0f, 0.0f, 10.0f));
        btnToggleInspector->OnClick([this]() -> void {
            diagnostics::VisualTreeInspector::Get().Toggle();
            InvalidateVisual();
        });
        rootPanel->AddChild(btnToggleInspector);

        auto btnPicker = std::make_shared<controls::Button>("Enable Element Picker (Eyedropper)");
        btnPicker->SetWidth(280.0f);
        btnPicker->SetHeight(32.0f);
        btnPicker->SetMargin(core::Thickness(0.0f, 0.0f, 0.0f, 10.0f));
        btnPicker->OnClick([this]() -> void {
            diagnostics::VisualTreeInspector::Get().EnablePickerMode(true);
            InvalidateVisual();
        });
        rootPanel->AddChild(btnPicker);

        auto txtSample = std::make_shared<controls::TextBox>();
        txtSample->SetText("Editable Text for Inspection");
        txtSample->SetWidth(280.0f);
        txtSample->SetHeight(30.0f);
        rootPanel->AddChild(txtSample);

        SetContent(rootPanel);
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~DevToolsDemoForm() override = default;
};

} // namespace

/// <summary>
/// Application entry point configuring diagnostics options and running DevToolsDemoForm.
/// 應用程式進入點，組態診斷選項並啟動 DevToolsDemoForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    cppui::diagnostics::DiagnosticsOptions diagOpts;
    diagOpts.enableDirtyRectOverlay = true;
    diagOpts.showFpsCounter = true;
    diagOpts.enableVisualTreeInspector = true;

    cppui::app::AppBuilder builder;
    builder.WithDiagnostics(diagOpts);
    auto app = builder.Build();
    return app.Run<DevToolsDemoForm>();
}
