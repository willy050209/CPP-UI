// filepath: tests/designer_ui_coverage_test.cpp
/**
 * @file designer_ui_coverage_test.cpp
 * @brief Comprehensive headless coverage test suite for CPPUI Designer UI and Preview components:
 *        AdornerOverlay, PropertyEditors, LiveFormRunner, LiveCodePreviewPanel,
 *        CodePreviewWindow, InspectorPanel, and DesignSurface.
 *        CPPUI Designer UI 與預覽元件之完整無頭覆蓋率測試套件。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/ComboBox.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/DataGrid.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/controls/Popup.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "ui/controls/RadioButton.hpp"
#include "ui/controls/ScrollViewer.hpp"
#include "ui/controls/Separator.hpp"
#include "ui/controls/Slider.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/VirtualizingStackPanel.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#include <cstdlib>
#endif
#include <fstream>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

/// <summary>
/// Renders a Visual subtree into a fresh DisplayList and returns the recorded operation count.
/// 將視覺節點繪製至新建的 DisplayList 並回傳錄製的繪圖指令數量。
/// </summary>
/// <param name="visual">Target visual node. / 目標視覺節點。</param>
/// <returns>Number of recorded draw operations. / 錄製的繪圖指令數。</returns>
static auto RenderToCount(cppui::core::Visual& visual) -> std::size_t {
    cppui::rendering::DisplayList dl;
    dl.BeginRecord();
    cppui::rendering::DrawingContext dc(dl);
    visual.Render(dc);
    dl.EndRecord();
    return dl.GetOpCount();
}

/// <summary>
/// Helper to construct and raise a PointerEventArgs on a target UIElement.
/// 建立並在目標 UIElement 上觸發 PointerEventArgs 之輔助函式。
/// </summary>
static auto SendPointer(
    cppui::core::UIElement& target,
    const cppui::input::RoutedEvent& evt,
    const cppui::core::Point pos,
    const cppui::pal::RawMouseButton button = cppui::pal::RawMouseButton::Left,
    const cppui::pal::KeyModifiers mods = cppui::pal::KeyModifiers::None,
    const std::int32_t wheelX = 0,
    const std::int32_t wheelY = 0
) -> bool {
    cppui::input::PointerEventArgs args(evt, &target, pos, button, mods, 1, wheelX, wheelY);
    target.RaiseEvent(args);
    return args.IsHandled();
}

/// <summary>
/// Helper to construct and raise a KeyEventArgs on a target UIElement.
/// 建立並在目標 UIElement 上觸發 KeyEventArgs 之輔助函式。
/// </summary>
static auto SendKey(
    cppui::core::UIElement& target,
    const cppui::input::Key key,
    const cppui::pal::KeyModifiers mods = cppui::pal::KeyModifiers::None
) -> bool {
    cppui::input::KeyEventArgs args(cppui::input::StandardEvents::KeyDown, &target, key, 0, false, mods);
    target.RaiseEvent(args);
    return args.IsHandled();
}

/// <summary>
/// Builds a rich multi-widget form AST used across preview and editor tests.
/// 建立包含多種控制項之表單 AST，供預覽與檢查器測試共用。
/// </summary>
static auto BuildRichFormDocument(const std::size_t extraButtons = 0) -> cppui::designer::FormDocumentNode {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.className = "CoverageForm";
    settings.targetNamespace = "CoverageApp";
    settings.title = "Coverage Test Form";
    settings.initialSize = core::Size(900.0f, 650.0f);
    settings.defaultTheme = "Dark";
    settings.startPosition = "CenterScreen";
    settings.windowState = "Normal";
    settings.useMvvm = true;
    settings.useIoC = true;
    settings.topmost = false;
    settings.showInTaskbar = true;
    settings.autoSize = false;
    settings.autoSizeMode = "GrowAndShrink";
    doc.SetSettings(settings);

    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    root->SetProperty("Background", designer::PropertyValue(core::Color(28, 30, 36, 255)));
    root->SetProperty("Padding", designer::PropertyValue(core::Thickness(8.0f)));

    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "submitBtn");
    btn->SetProperty("Content", designer::PropertyValue(std::string("Submit \"Now\"")));
    btn->SetProperty("Background", designer::PropertyValue(core::Color(14, 110, 210, 255)));
    btn->SetProperty("Foreground", designer::PropertyValue(core::Color(255, 255, 255, 255)));
    btn->SetProperty("FontSize", designer::PropertyValue(13.0));
    btn->SetProperty("FontWeight", designer::PropertyValue(std::int32_t(700)));
    btn->SetProperty("Width", designer::PropertyValue(120.0));
    btn->SetProperty("Height", designer::PropertyValue(36.0));
    btn->SetAttachedProperty("Canvas.Left", designer::PropertyValue(20.0));
    btn->SetAttachedProperty("Canvas.Top", designer::PropertyValue(20.0));
    btn->AddEventBinding(designer::EventBindingDescriptor{ "Click", "OnSubmitBtnClick" });
    [[maybe_unused]] const auto r1 = root->AddChild(std::move(btn));
    assert(r1.has_value());

    auto tb = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "inputBox");
    tb->SetProperty("Text", designer::PropertyValue(std::string("Hello")));
    tb->SetProperty("Placeholder", designer::PropertyValue(std::string("Enter text...")));
    tb->SetProperty("IsReadOnly", designer::PropertyValue(false));
    tb->SetProperty("Width", designer::PropertyValue(180.0));
    tb->SetProperty("Height", designer::PropertyValue(32.0));
    tb->SetAttachedProperty("Canvas.Left", designer::PropertyValue(160.0));
    tb->SetAttachedProperty("Canvas.Top", designer::PropertyValue(20.0));
    [[maybe_unused]] const auto r2 = root->AddChild(std::move(tb));
    assert(r2.has_value());

    auto lbl = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "titleLabel");
    lbl->SetProperty("Content", designer::PropertyValue(std::string("Title")));
    lbl->SetAttachedProperty("Canvas.Left", designer::PropertyValue(20.0));
    lbl->SetAttachedProperty("Canvas.Top", designer::PropertyValue(70.0));
    [[maybe_unused]] const auto r3 = root->AddChild(std::move(lbl));
    assert(r3.has_value());

    for (std::size_t i = 0; i < extraButtons; ++i) {
        auto extra = std::make_unique<designer::WidgetNode>(
            designer::NodeType::Button,
            "extraBtn" + std::to_string(i + 1)
        );
        extra->SetProperty("Content", designer::PropertyValue(std::string("Btn ") + std::to_string(i + 1)));
        extra->SetProperty("Width", designer::PropertyValue(100.0));
        extra->SetProperty("Height", designer::PropertyValue(28.0));
        extra->SetAttachedProperty("Canvas.Left", designer::PropertyValue(20.0));
        extra->SetAttachedProperty("Canvas.Top", designer::PropertyValue(static_cast<double>(110 + i * 32)));
        [[maybe_unused]] const auto re = root->AddChild(std::move(extra));
        assert(re.has_value());
    }

    auto gridNode = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "innerGrid");
    gridNode->SetRowDefinitions({
        layout::RowDefinition(layout::GridLength::Pixel(32.0f)),
        layout::RowDefinition(layout::GridLength::Star(1.0f))
    });
    gridNode->SetColumnDefinitions({
        layout::ColumnDefinition(layout::GridLength::Pixel(120.0f)),
        layout::ColumnDefinition(layout::GridLength::Star(1.0f))
    });
    [[maybe_unused]] const auto rg = root->AddChild(std::move(gridNode));
    assert(rg.has_value());

    doc.SetRoot(std::move(root));
    return doc;
}

/// <summary>
/// 1. Covers every line and branch of AdornerOverlay.cpp.
/// 1. 覆蓋 AdornerOverlay.cpp 之所有函式與分支。
/// </summary>
static auto TestAdornerOverlayRendering() -> void {
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 1] AdornerOverlay rendering coverage...");

    rendering::DisplayList dl;
    dl.BeginRecord();
    rendering::DrawingContext dc(dl);

    // RenderGrid: early returns (gridSize <= 2.0f, alpha == 0) and normal dots
    surface::AdornerOverlay::RenderGrid(dc, core::Size(100.0f, 100.0f), 2.0f, core::Color(200, 200, 200, 80));
    surface::AdornerOverlay::RenderGrid(dc, core::Size(100.0f, 100.0f), 1.0f, core::Color(200, 200, 200, 80));
    surface::AdornerOverlay::RenderGrid(dc, core::Size(100.0f, 100.0f), 16.0f, core::Color(200, 200, 200, 0));
    assert(dl.GetOpCount() == 0);

    surface::AdornerOverlay::RenderGrid(dc, core::Size(64.0f, 64.0f), 16.0f, core::Color(200, 200, 200, 80));
    [[maybe_unused]] const std::size_t afterGrid = dl.GetOpCount();
    assert(afterGrid == 9); // 3x3 dots at 16, 32, 48

    // RenderSelection: empty rect early return
    surface::SurfaceOptions opts;
    opts.selectionFillColor = core::Color(0, 120, 215, 0);
    surface::AdornerOverlay::RenderSelection(dc, core::Rect(0.0f, 0.0f, 0.0f, 0.0f), opts, true);
    assert(dl.GetOpCount() == afterGrid);

    // RenderSelection: transparent fill, no handles
    surface::AdornerOverlay::RenderSelection(dc, core::Rect(10.0f, 10.0f, 80.0f, 40.0f), opts, false);
    [[maybe_unused]] const std::size_t afterSelNoHandles = dl.GetOpCount();
    assert(afterSelNoHandles > afterGrid);

    // RenderSelection: opaque fill, with all 8 handles
    opts.selectionFillColor = core::Color(0, 120, 215, 48);
    surface::AdornerOverlay::RenderSelection(dc, core::Rect(20.0f, 20.0f, 100.0f, 50.0f), opts, true);
    [[maybe_unused]] const std::size_t afterSelHandles = dl.GetOpCount();
    assert(afterSelHandles > afterSelNoHandles);

    // RenderSnapGuides: empty, vertical, horizontal
    const std::vector<surface::SnapLine> emptyGuides;
    surface::AdornerOverlay::RenderSnapGuides(dc, emptyGuides);
    assert(dl.GetOpCount() == afterSelHandles);

    const std::vector<surface::SnapLine> guides = {
        surface::SnapLine{ surface::SnapOrientation::Vertical, 50.0f, 0.0f, 200.0f, core::Color(224, 17, 95, 255) },
        surface::SnapLine{ surface::SnapOrientation::Horizontal, 80.0f, 10.0f, 150.0f, core::Color(224, 17, 95, 255) }
    };
    surface::AdornerOverlay::RenderSnapGuides(dc, guides);
    [[maybe_unused]] const std::size_t afterGuides = dl.GetOpCount();
    assert(afterGuides == afterSelHandles + 2);

    // RenderRubberBand: empty rect, transparent fill, translucent fill
    surface::AdornerOverlay::RenderRubberBand(
        dc, core::Rect(0.0f, 0.0f, 0.0f, 0.0f),
        core::Color(0, 120, 215, 255), core::Color(0, 120, 215, 32)
    );
    assert(dl.GetOpCount() == afterGuides);

    surface::AdornerOverlay::RenderRubberBand(
        dc, core::Rect(5.0f, 5.0f, 40.0f, 30.0f),
        core::Color(0, 120, 215, 255), core::Color(0, 120, 215, 0)
    );
    [[maybe_unused]] const std::size_t afterRubberNoFill = dl.GetOpCount();
    assert(afterRubberNoFill == afterGuides + 4);

    surface::AdornerOverlay::RenderRubberBand(
        dc, core::Rect(5.0f, 5.0f, 40.0f, 30.0f),
        core::Color(0, 120, 215, 255), core::Color(0, 120, 215, 64)
    );
    [[maybe_unused]] const std::size_t afterRubberFill = dl.GetOpCount();
    assert(afterRubberFill == afterRubberNoFill + 5);

    // RenderInsertionIndicator
    surface::AdornerOverlay::RenderInsertionIndicator(
        dc, core::Point(10.0f, 20.0f), core::Point(100.0f, 20.0f), core::Color(0, 200, 100, 255)
    );
    assert(dl.GetOpCount() == afterRubberFill + 1);

    dl.EndRecord();
    compat::println("  [PASS] AdornerOverlay coverage complete.");
}

/// <summary>
/// 2. Covers all validation, formatting, and parsing branches of PropertyEditors.cpp.
/// 2. 覆蓋 PropertyEditors.cpp 之所有驗證、格式化與解析分支。
/// </summary>
static auto TestPropertyEditorsAndValidators() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    compat::println("[Test 2] PropertyEditors & PropertyValidators coverage...");

    // ValidateDouble edge cases
    assert(!inspector::PropertyValidators::ValidateDouble("").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("   ").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("nan").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("NaN").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("inf").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("+inf").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("-inf").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("infinity").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("+infinity").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("-infinity").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("12.3abc").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("abc").isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("1e500").isValid); // overflows to inf
    assert(!inspector::PropertyValidators::ValidateDouble("-5.0", 0.0, 10.0).isValid);
    assert(!inspector::PropertyValidators::ValidateDouble("15.0", 0.0, 10.0).isValid);
    assert(inspector::PropertyValidators::ValidateDouble("  5.5  ", 0.0, 10.0).isValid);

    // ValidateInteger edge cases
    assert(!inspector::PropertyValidators::ValidateInteger("").isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("   ").isValid);
    assert(inspector::PropertyValidators::ValidateInteger("+42").isValid);
    assert(inspector::PropertyValidators::ValidateInteger("-42").isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("+abc").isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("99999999999999999999999999").isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("12.5").isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("-10", 0, 100).isValid);
    assert(!inspector::PropertyValidators::ValidateInteger("200", 0, 100).isValid);
    assert(inspector::PropertyValidators::ValidateInteger("50", 0, 100).isValid);

    // ValidateDimension
    assert(inspector::PropertyValidators::ValidateDimension("0").isValid);
    assert(inspector::PropertyValidators::ValidateDimension("256.5").isValid);
    assert(!inspector::PropertyValidators::ValidateDimension("-1").isValid);
    assert(!inspector::PropertyValidators::ValidateDimension("200000").isValid);

    // ValidateThickness
    assert(!inspector::PropertyValidators::ValidateThickness("").isValid);
    assert(!inspector::PropertyValidators::ValidateThickness("   ").isValid);
    assert(!inspector::PropertyValidators::ValidateThickness("1, 2, 3").isValid);
    assert(!inspector::PropertyValidators::ValidateThickness("1, 2, 3, 4, 5").isValid);
    assert(!inspector::PropertyValidators::ValidateThickness("1, -2").isValid);
    assert(inspector::PropertyValidators::ValidateThickness("8").isValid);
    assert(inspector::PropertyValidators::ValidateThickness("4 8").isValid);
    assert(inspector::PropertyValidators::ValidateThickness("1, 2, 3, 4").isValid);

    // ValidateColorHex
    assert(!inspector::PropertyValidators::ValidateColorHex("").isValid);
    assert(!inspector::PropertyValidators::ValidateColorHex("#12").isValid);
    assert(!inspector::PropertyValidators::ValidateColorHex("#12345").isValid);
    assert(!inspector::PropertyValidators::ValidateColorHex("#ZZZZZZ").isValid);
    assert(inspector::PropertyValidators::ValidateColorHex("ABC").isValid);
    assert(inspector::PropertyValidators::ValidateColorHex("#ABCD").isValid);
    assert(inspector::PropertyValidators::ValidateColorHex("#AABBCC").isValid);
    assert(inspector::PropertyValidators::ValidateColorHex("#80AABBCC").isValid);

    // ValidateIdentifier
    assert(inspector::PropertyValidators::ValidateIdentifier("validName_1").isValid);
    assert(!inspector::PropertyValidators::ValidateIdentifier("").isValid);
    assert(!inspector::PropertyValidators::ValidateIdentifier("123bad").isValid);
    assert(!inspector::PropertyValidators::ValidateIdentifier("class").isValid);

    // FormatDisplayString: every type variant
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(1.0), true) == "<Multiple Values>");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue()) == "");
    const auto tokVal = inspector::PropertyEditorModel::CreateThemeTokenValue(
        designer::ThemeTokenType::Color, "accentPrimary"
    );
    assert(inspector::PropertyEditorModel::FormatDisplayString(tokVal) == "@accentPrimary");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(true)) == "True");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(false)) == "False");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(std::int32_t(-7))) == "-7");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(std::int64_t(9000000000LL))) == "9000000000");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(42.0)) == "42");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(42.25)) == "42.25");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(std::string("abc"))) == "abc");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(core::Thickness(5.0f))) == "5");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(core::Thickness(1.0f, 2.0f, 3.0f, 4.0f))) == "1, 2, 3, 4");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(core::Color(255, 0, 128, 255))) == "#FF0080");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(core::Color(255, 0, 128, 128))) == "#FF008080");

    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::HorizontalAlignment::Left)) == "Left");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::HorizontalAlignment::Center)) == "Center");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::HorizontalAlignment::Right)) == "Right");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::HorizontalAlignment::Stretch)) == "Stretch");

    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::VerticalAlignment::Top)) == "Top");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::VerticalAlignment::Center)) == "Center");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::VerticalAlignment::Bottom)) == "Bottom");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::VerticalAlignment::Stretch)) == "Stretch");

    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::Orientation::Horizontal)) == "Horizontal");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::Orientation::Vertical)) == "Vertical");

    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::Visibility::Visible)) == "Visible");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::Visibility::Hidden)) == "Hidden");
    assert(inspector::PropertyEditorModel::FormatDisplayString(designer::PropertyValue(layout::Visibility::Collapsed)) == "Collapsed");

    // Fallback ToString() branch
    [[maybe_unused]] const std::string ptStr = inspector::PropertyEditorModel::FormatDisplayString(
        designer::PropertyValue(core::Point(3.0f, 4.0f))
    );
    assert(!ptStr.empty());

    // ParseBool
    assert(inspector::PropertyEditorModel::ParseBool("TRUE").value().Get<bool>().value() == true);
    assert(inspector::PropertyEditorModel::ParseBool("1").value().Get<bool>().value() == true);
    assert(inspector::PropertyEditorModel::ParseBool("yes").value().Get<bool>().value() == true);
    assert(inspector::PropertyEditorModel::ParseBool("False").value().Get<bool>().value() == false);
    assert(inspector::PropertyEditorModel::ParseBool("0").value().Get<bool>().value() == false);
    assert(inspector::PropertyEditorModel::ParseBool("No").value().Get<bool>().value() == false);
    assert(!inspector::PropertyEditorModel::ParseBool("maybe").has_value());

    // ParseNumber
    assert(inspector::PropertyEditorModel::ParseNumber("+123", true).value().Get<std::int32_t>().value() == 123);
    assert(inspector::PropertyEditorModel::ParseNumber("-45", true).value().Get<std::int32_t>().value() == -45);
    assert(!inspector::PropertyEditorModel::ParseNumber("abc", true).has_value());
    assert(!inspector::PropertyEditorModel::ParseNumber("nan", false).has_value());
    assert(inspector::PropertyEditorModel::ParseNumber("3.14", false).value().Get<double>().value() > 3.0);

    // ParseThickness
    const auto t1 = inspector::PropertyEditorModel::ParseThickness("6");
    assert(t1.has_value() && t1->Get<core::Thickness>().value() == core::Thickness(6.0f));
    const auto t2 = inspector::PropertyEditorModel::ParseThickness("4, 8");
    assert(t2.has_value() && t2->Get<core::Thickness>().value() == core::Thickness(4.0f, 8.0f, 4.0f, 8.0f));
    const auto t4 = inspector::PropertyEditorModel::ParseThickness("1 2 3 4");
    assert(t4.has_value() && t4->Get<core::Thickness>().value() == core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));
    assert(!inspector::PropertyEditorModel::ParseThickness("1, 2, 3").has_value());

    // ParseColor (3, 4, 6, 8 digits + invalid)
    assert(inspector::PropertyEditorModel::ParseColor("#F0A").value().Get<core::Color>().value() == core::Color(255, 0, 170, 255));
    assert(inspector::PropertyEditorModel::ParseColor("F0A8").value().Get<core::Color>().value() == core::Color(255, 0, 170, 136));
    assert(inspector::PropertyEditorModel::ParseColor("#112233").value().Get<core::Color>().value() == core::Color(0x11, 0x22, 0x33, 255));
    assert(inspector::PropertyEditorModel::ParseColor("#11223344").value().Get<core::Color>().value() == core::Color(0x11, 0x22, 0x33, 0x44));
    assert(!inspector::PropertyEditorModel::ParseColor("#12345").has_value());

    // ParseEnum (all properties & all values + unknown)
    assert(inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Left").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Center").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Right").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Stretch").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("VerticalAlignment", "Top").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("VerticalAlignment", "Center").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("VerticalAlignment", "Bottom").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("VerticalAlignment", "Stretch").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("Orientation", "Horizontal").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("Orientation", "Vertical").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("Visibility", "Visible").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("Visibility", "Hidden").has_value());
    assert(inspector::PropertyEditorModel::ParseEnum("Visibility", "Collapsed").has_value());
    const std::vector<std::string> weights = {
        "Thin", "ExtraLight", "Light", "SemiLight", "Normal", "Regular",
        "Medium", "SemiBold", "Bold", "ExtraBold", "Black", "ExtraBlack"
    };
    for (const auto& w : weights) {
        [[maybe_unused]] const auto parsed = inspector::PropertyEditorModel::ParseEnum("FontWeight", w);
        assert(parsed.has_value());
    }
    assert(!inspector::PropertyEditorModel::ParseEnum("FontWeight", "UltraHuge").has_value());
    assert(!inspector::PropertyEditorModel::ParseEnum("UnknownProp", "Val").has_value());

    compat::println("  [PASS] PropertyEditors & PropertyValidators coverage complete.");
}

/// <summary>
/// 3. Covers every widget type and property parser helper in LiveFormRunner.cpp.
/// 3. 覆蓋 LiveFormRunner.cpp 之所有元件型別與屬性解析輔助函式。
/// </summary>
static auto TestLiveFormRunnerAllWidgets() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    compat::println("[Test 3] LiveFormRunner all widgets & helpers coverage...");

    std::string firedUuid;
    std::string firedEvent;
    const auto cb = [&](const std::string& uuid, const std::string& ev) -> void {
        firedUuid = uuid;
        firedEvent = ev;
    };

    // Canvas with child
    {
        designer::WidgetNode canvas(designer::NodeType::Canvas, "cv");
        auto child = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "cvBtn");
        child->SetProperty("Content", designer::PropertyValue(std::string("ClickMe")));
        child->SetProperty("Width", designer::PropertyValue(std::string("140")));
        child->SetProperty("Height", designer::PropertyValue(std::int32_t(40)));
        child->SetProperty("Margin", designer::PropertyValue(core::Thickness(4.0f)));
        child->SetProperty("HorizontalAlignment", designer::PropertyValue(std::string("Left")));
        child->SetProperty("VerticalAlignment", designer::PropertyValue(std::string("Top")));
        child->SetProperty("Visibility", designer::PropertyValue(std::string("Visible")));
        child->SetProperty("IsEnabled", designer::PropertyValue(false));
        child->SetProperty("Opacity", designer::PropertyValue(std::string("0.75")));
        child->SetProperty("Background", designer::PropertyValue(std::string("#112233")));
        child->SetProperty("Foreground", designer::PropertyValue(std::string("invalidColor")));
        child->SetProperty("FontSize", designer::PropertyValue(std::string("badFloat")));
        child->SetProperty("FontFamily", designer::PropertyValue(std::string("Consolas")));
        child->SetProperty("FontWeight", designer::PropertyValue(std::string("SemiBold")));
        child->SetProperty("Padding", designer::PropertyValue(core::Thickness(2.0f)));
        child->SetProperty("BorderBrush", designer::PropertyValue(core::Color(255, 0, 0, 255)));
        child->SetProperty("BorderThickness", designer::PropertyValue(core::Thickness(1.0f)));
        child->SetProperty("CornerRadius", designer::PropertyValue(5.0));
        child->SetProperty("AutoSize", designer::PropertyValue(true));
        child->SetAttachedProperty("Canvas.Left", designer::PropertyValue(15.0));
        child->SetAttachedProperty("Canvas.Top", designer::PropertyValue(25.0));
        const std::string btnUuid = child->GetUuid();
        [[maybe_unused]] const auto ar = canvas.AddChild(std::move(child));
        assert(ar.has_value());

        const auto elem = preview::LiveFormRunner::CreateWidget(canvas, cb);
        const auto cv = std::dynamic_pointer_cast<layout::Canvas>(elem);
        assert(cv != nullptr && cv->GetChildren().size() == 1);
        const auto b = std::dynamic_pointer_cast<controls::Button>(cv->GetChildren()[0]);
        assert(b != nullptr && b->GetText() == "ClickMe" && !b->IsEnabled());
        b->PerformClick();
        assert(firedUuid == btnUuid && firedEvent == "Click");
    }

    // StackPanel (horizontal + spacing) & VirtualizingStackPanel
    {
        designer::WidgetNode sp(designer::NodeType::StackPanel, "sp");
        sp.SetProperty("Orientation", designer::PropertyValue(layout::Orientation::Horizontal));
        sp.SetProperty("Spacing", designer::PropertyValue(8.0));
        sp.SetProperty("HorizontalAlignment", designer::PropertyValue(std::string("Center")));
        sp.SetProperty("VerticalAlignment", designer::PropertyValue(std::string("Bottom")));
        sp.SetProperty("Visibility", designer::PropertyValue(std::string("Hidden")));
        [[maybe_unused]] const auto r = sp.AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "l1"));
        assert(r.has_value());
        assert(std::dynamic_pointer_cast<layout::StackPanel>(preview::LiveFormRunner::CreateWidget(sp)) != nullptr);

        designer::WidgetNode vsp(designer::NodeType::VirtualizingStackPanel, "vsp");
        vsp.SetProperty("HorizontalAlignment", designer::PropertyValue(std::string("Right")));
        vsp.SetProperty("VerticalAlignment", designer::PropertyValue(std::string("Stretch")));
        vsp.SetProperty("Visibility", designer::PropertyValue(std::string("Collapsed")));
        assert(std::dynamic_pointer_cast<layout::VirtualizingStackPanel>(preview::LiveFormRunner::CreateWidget(vsp)) != nullptr);
    }

    // Grid with row/col defs and attached spans
    {
        designer::WidgetNode grid(designer::NodeType::Grid, "g");
        grid.SetRowDefinitions({ layout::RowDefinition(layout::GridLength::Pixel(40.0f)) });
        grid.SetColumnDefinitions({ layout::ColumnDefinition(layout::GridLength::Star(1.0f)) });
        auto item = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "gl");
        item->SetProperty("Content", designer::PropertyValue(std::string("Cell")));
        item->SetProperty("HorizontalAlignment", designer::PropertyValue(std::string("Stretch")));
        item->SetProperty("VerticalAlignment", designer::PropertyValue(std::string("Center")));
        item->SetProperty("Visibility", designer::PropertyValue(layout::Visibility::Hidden));
        item->SetAttachedProperty("Grid.Row", designer::PropertyValue(std::int32_t(0)));
        item->SetAttachedProperty("Grid.Column", designer::PropertyValue(std::int32_t(0)));
        item->SetAttachedProperty("Grid.RowSpan", designer::PropertyValue(std::int32_t(1)));
        item->SetAttachedProperty("Grid.ColumnSpan", designer::PropertyValue(std::int32_t(1)));
        [[maybe_unused]] const auto r = grid.AddChild(std::move(item));
        assert(r.has_value());
        assert(std::dynamic_pointer_cast<layout::Grid>(preview::LiveFormRunner::CreateWidget(grid)) != nullptr);
    }

    // Border with all properties and child
    {
        designer::WidgetNode border(designer::NodeType::Border, "bd");
        border.SetProperty("Background", designer::PropertyValue(core::Color(10, 20, 30, 255)));
        border.SetProperty("BorderBrush", designer::PropertyValue(core::Color(40, 50, 60, 255)));
        border.SetProperty("BorderThickness", designer::PropertyValue(core::Thickness(2.0f)));
        border.SetProperty("CornerRadius", designer::PropertyValue(6.0));
        border.SetProperty("Padding", designer::PropertyValue(core::Thickness(4.0f)));
        border.SetProperty("HorizontalAlignment", designer::PropertyValue(layout::HorizontalAlignment::Left));
        border.SetProperty("VerticalAlignment", designer::PropertyValue(layout::VerticalAlignment::Top));
        border.SetProperty("Visibility", designer::PropertyValue(std::string("Unknown")));
        [[maybe_unused]] const auto r = border.AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Separator, "sep"));
        assert(r.has_value());
        const auto bdElem = std::dynamic_pointer_cast<layout::Border>(preview::LiveFormRunner::CreateWidget(border));
        assert(bdElem != nullptr && bdElem->GetChild() != nullptr);
    }

    // TextBox, TextBlock (Text & Content fallback + all FontWeight variants)
    {
        designer::WidgetNode tb(designer::NodeType::TextBox, "tb");
        tb.SetProperty("Text", designer::PropertyValue(std::string("val")));
        tb.SetProperty("Placeholder", designer::PropertyValue(std::string("hint")));
        tb.SetProperty("IsReadOnly", designer::PropertyValue(true));
        const auto tbElem = std::dynamic_pointer_cast<controls::TextBox>(preview::LiveFormRunner::CreateWidget(tb));
        assert(tbElem != nullptr && tbElem->GetText() == "val" && tbElem->IsReadOnly());

        const std::vector<designer::PropertyValue> weightVals = {
            designer::PropertyValue(std::int32_t(300)),
            designer::PropertyValue(std::int64_t(500)),
            designer::PropertyValue(700.0),
            designer::PropertyValue(std::string("Thin")),
            designer::PropertyValue(std::string("ExtraLight")),
            designer::PropertyValue(std::string("Light")),
            designer::PropertyValue(std::string("SemiLight")),
            designer::PropertyValue(std::string("Normal")),
            designer::PropertyValue(std::string("Regular")),
            designer::PropertyValue(std::string("Medium")),
            designer::PropertyValue(std::string("SemiBold")),
            designer::PropertyValue(std::string("Bold")),
            designer::PropertyValue(std::string("ExtraBold")),
            designer::PropertyValue(std::string("Black")),
            designer::PropertyValue(std::string("ExtraBlack")),
            designer::PropertyValue(std::string("UnknownWeight")),
            designer::PropertyValue(true)
        };
        for (std::size_t i = 0; i < weightVals.size(); ++i) {
            designer::WidgetNode tblk(designer::NodeType::TextBlock, "tblk" + std::to_string(i));
            if (i == 0) {
                tblk.SetProperty("Text", designer::PropertyValue(std::string("HelloText")));
            } else {
                tblk.SetProperty("Content", designer::PropertyValue(std::string("FallbackContent")));
            }
            tblk.SetProperty("Foreground", designer::PropertyValue(core::Color(200, 210, 220, 255)));
            tblk.SetProperty("FontSize", designer::PropertyValue(15.0));
            tblk.SetProperty("FontFamily", designer::PropertyValue(std::string("Arial")));
            tblk.SetProperty("FontWeight", weightVals[i]);
            tblk.SetProperty("HorizontalAlignment", designer::PropertyValue(std::string("Unknown")));
            tblk.SetProperty("VerticalAlignment", designer::PropertyValue(std::string("Unknown")));
            const auto el = std::dynamic_pointer_cast<controls::TextBlock>(preview::LiveFormRunner::CreateWidget(tblk));
            assert(el != nullptr);
        }
    }

    // CheckBox, RadioButton, Slider, ProgressBar
    {
        designer::WidgetNode chk(designer::NodeType::CheckBox, "chk");
        chk.SetProperty("Content", designer::PropertyValue(std::string("Agree")));
        chk.SetProperty("IsChecked", designer::PropertyValue(true));
        const auto chkEl = std::dynamic_pointer_cast<controls::CheckBox>(preview::LiveFormRunner::CreateWidget(chk));
        assert(chkEl != nullptr && chkEl->IsChecked());

        designer::WidgetNode rad(designer::NodeType::RadioButton, "rad");
        rad.SetProperty("Content", designer::PropertyValue(std::string("OptA")));
        rad.SetProperty("IsChecked", designer::PropertyValue(true));
        const auto radEl = std::dynamic_pointer_cast<controls::RadioButton>(preview::LiveFormRunner::CreateWidget(rad));
        assert(radEl != nullptr && radEl->IsChecked());

        designer::WidgetNode sl(designer::NodeType::Slider, "sl");
        sl.SetProperty("Minimum", designer::PropertyValue(10.0));
        sl.SetProperty("Maximum", designer::PropertyValue(50.0));
        sl.SetProperty("Value", designer::PropertyValue(25.0));
        const auto slEl = std::dynamic_pointer_cast<controls::Slider>(preview::LiveFormRunner::CreateWidget(sl));
        assert(slEl != nullptr && std::abs(slEl->GetValue() - 25.0f) < 0.01f);

        designer::WidgetNode pb(designer::NodeType::ProgressBar, "pb");
        pb.SetProperty("Minimum", designer::PropertyValue(0.0));
        pb.SetProperty("Maximum", designer::PropertyValue(200.0));
        pb.SetProperty("Value", designer::PropertyValue(100.0));
        const auto pbEl = std::dynamic_pointer_cast<controls::ProgressBar>(preview::LiveFormRunner::CreateWidget(pb));
        assert(pbEl != nullptr && std::abs(pbEl->GetValue() - 100.0f) < 0.01f);
    }

    // Remaining widget types + ScrollViewer/ContentControl children + default branch
    {
        assert(std::dynamic_pointer_cast<controls::ComboBox>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::ComboBox, "cbx"))) != nullptr);
        assert(std::dynamic_pointer_cast<controls::ListBox>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::ListBox, "lbx"))) != nullptr);
        assert(std::dynamic_pointer_cast<controls::DataGrid>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::DataGrid, "dg"))) != nullptr);
        assert(std::dynamic_pointer_cast<controls::Label>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::Label, "lb"))) != nullptr);
        assert(std::dynamic_pointer_cast<controls::Separator>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::Separator, "sp"))) != nullptr);
        assert(std::dynamic_pointer_cast<controls::Popup>(
            preview::LiveFormRunner::CreateWidget(designer::WidgetNode(designer::NodeType::Popup, "pp"))) != nullptr);

        designer::WidgetNode pic(designer::NodeType::PictureBox, "pic");
        pic.SetProperty("AutoSize", designer::PropertyValue(true));
        const auto picEl = std::dynamic_pointer_cast<controls::PictureBox>(preview::LiveFormRunner::CreateWidget(pic));
        assert(picEl != nullptr && picEl->GetSizeMode() == cppui::graphics::PictureBoxSizeMode::AutoSize);

        designer::WidgetNode sv(designer::NodeType::ScrollViewer, "sv");
        [[maybe_unused]] const auto rsv = sv.AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "svl"));
        assert(rsv.has_value());
        assert(std::dynamic_pointer_cast<controls::ScrollViewer>(preview::LiveFormRunner::CreateWidget(sv)) != nullptr);

        designer::WidgetNode cc(designer::NodeType::ContentControl, "cc");
        [[maybe_unused]] const auto rcc = cc.AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "ccl"));
        assert(rcc.has_value());
        assert(std::dynamic_pointer_cast<controls::ContentControl>(preview::LiveFormRunner::CreateWidget(cc)) != nullptr);

        // Default fallback (TreeView)
        designer::WidgetNode tv(designer::NodeType::TreeView, "tv");
        assert(std::dynamic_pointer_cast<controls::ContentControl>(preview::LiveFormRunner::CreateWidget(tv)) != nullptr);
    }

    // CreateForm: empty doc, AutoSize GrowOnly, AutoSize GrowAndShrink
    {
        designer::FormDocumentNode emptyDoc;
        const auto emptyForm = preview::LiveFormRunner::CreateForm(emptyDoc);
        assert(emptyForm != nullptr);

        designer::FormDocumentNode doc1 = BuildRichFormDocument();
        auto s1 = doc1.GetSettings();
        s1.autoSize = true;
        s1.autoSizeMode = "GrowOnly";
        doc1.SetSettings(s1);
        const auto f1 = preview::LiveFormRunner::CreateForm(doc1);
        assert(f1 != nullptr && f1->GetAutoSize() && f1->GetAutoSizeMode() == cppui::app::AutoSizeMode::GrowOnly);

        auto s2 = doc1.GetSettings();
        s2.autoSize = true;
        s2.autoSizeMode = "GrowAndShrink";
        doc1.SetSettings(s2);
        const auto f2 = preview::LiveFormRunner::CreateForm(doc1);
        assert(f2 != nullptr && f2->GetAutoSize() && f2->GetAutoSizeMode() == cppui::app::AutoSizeMode::GrowAndShrink);
    }

    compat::println("  [PASS] LiveFormRunner coverage complete.");
}

/// <summary>
/// 4. Covers reactive updates, SourceMap lookup, and OnRender in LiveCodePreviewPanel.cpp.
/// 4. 覆蓋 LiveCodePreviewPanel.cpp 之響應式更新、SourceMap 查詢與 OnRender 繪製。
/// </summary>
static auto TestLiveCodePreviewPanel() -> void {
    namespace core = cppui::core;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 4] LiveCodePreviewPanel coverage...");

    // Null document & null selection model paths
    preview::LiveCodePreviewPanel panel(nullptr, nullptr);
    assert(panel.GetDocument() == nullptr);
    assert(panel.GetSelectionModel() == nullptr);
    assert(!panel.GetHighlightedSpan().has_value());
    assert(!panel.GetSpanForNode("missing-uuid").has_value());
    panel.Refresh();
    assert(panel.GetActiveCodeText().empty());

    std::size_t updateCount = 0;
    auto conn = panel.CodeUpdatedSignal().Connect([&](const std::pair<preview::PreviewViewMode, std::string>&) -> void {
        ++updateCount;
    });

    designer::FormDocumentNode doc = BuildRichFormDocument(5);
    surface::SelectionModel sm;
    panel.SetDocument(&doc);
    panel.SetDocument(&doc); // Same pointer no-op branch
    panel.SetSelectionModel(&sm);
    assert(panel.GetDocument() == &doc);
    assert(panel.GetSelectionModel() == &sm);
    assert(updateCount >= 1);

    // No primary selection
    assert(!panel.GetHighlightedSpan().has_value());

    // All 5 view modes + same-mode no-op
    const std::vector<preview::PreviewViewMode> modes = {
        preview::PreviewViewMode::FluentDsl,
        preview::PreviewViewMode::ClassicDesignerHpp,
        preview::PreviewViewMode::ClassicHeader,
        preview::PreviewViewMode::ClassicSource,
        preview::PreviewViewMode::CMakeLists
    };
    for (const auto m : modes) {
        panel.SetViewMode(m);
        panel.SetViewMode(m); // Same mode no-op
        assert(panel.GetViewMode() == m);
        assert(!panel.GetActiveCodeText().empty());
    }

    // Default size (0x0 -> 660x230) OnRender across modes
    assert(RenderToCount(panel) > 0);

    // Explicit compact size (triggers y + lineHeight > h break)
    panel.SetBounds(0.0f, 0.0f, 500.0f, 90.0f);
    panel.Measure(core::Size(500.0f, 90.0f));
    panel.Arrange(core::Rect(0.0f, 0.0f, 500.0f, 90.0f));
    for (const auto m : modes) {
        panel.SetViewMode(m);
        assert(RenderToCount(panel) > 0);
    }

    // Tall viewport so getline loop finishes naturally and hits #include/#pragma///, class/namespace/auto/return
    panel.SetBounds(0.0f, 0.0f, 900.0f, 4000.0f);
    panel.Measure(core::Size(900.0f, 4000.0f));
    panel.Arrange(core::Rect(0.0f, 0.0f, 900.0f, 4000.0f));
    for (const auto m : modes) {
        panel.SetViewMode(m);
        assert(RenderToCount(panel) > 0);
    }

    // Reactive document signals: PropertyChanged, SettingsChanged, NodeAdded, NodeMoved, NodeRemoved
    const std::size_t beforeSignals = updateCount;
    designer::CommandHistoryManager history;
    auto* const root = doc.GetRoot();
    assert(root != nullptr);

    auto newBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "dynBtn");
    const std::string dynUuid = newBtn->GetUuid();
    [[maybe_unused]] const auto rAdd = history.Execute(
        doc, std::make_unique<designer::AddWidgetCommand>(root->GetUuid(), std::move(newBtn))
    );
    assert(rAdd.has_value());
    [[maybe_unused]] const auto rProp = history.Execute(
        doc, std::make_unique<designer::SetPropertyCommand>(dynUuid, "Content", designer::PropertyValue(std::string("Updated")))
    );
    assert(rProp.has_value());

    if (auto* const gridNode = doc.FindByName("innerGrid")) {
        [[maybe_unused]] const auto rMove = history.Execute(
            doc, std::make_unique<designer::MoveWidgetCommand>(dynUuid, gridNode->GetUuid(), 0)
        );
        assert(rMove.has_value());
        [[maybe_unused]] const auto rRem = history.Execute(
            doc, std::make_unique<designer::RemoveWidgetCommand>(gridNode->GetUuid(), dynUuid)
        );
        assert(rRem.has_value());
    }

    auto s = doc.GetSettings();
    s.className.clear(); // Triggers empty className -> "MainFormApp" fallback
    doc.SetSettings(s);
    assert(updateCount > beforeSignals);

    // Valid & invalid SourceMap lookup
    if (const auto* const btn = doc.FindByName("submitBtn")) {
        sm.SetSelection(btn->GetUuid());
        [[maybe_unused]] const auto span = panel.GetHighlightedSpan();
        assert(span.has_value());
    }
    sm.SetSelection("unknown-uuid-123");
    assert(!panel.GetHighlightedSpan().has_value());

    // Detach document (nullptr refresh branch)
    panel.SetDocument(nullptr);
    assert(panel.GetActiveCodeText().empty());

    compat::println("  [PASS] LiveCodePreviewPanel coverage complete.");
}

/// <summary>
/// 5. Covers CodePreviewWindow API and CodeEditorControl tokenizer/render/input paths.
/// 5. 覆蓋 CodePreviewWindow API 與 CodeEditorControl 詞法著色、繪製與互動路徑。
/// </summary>
static auto TestCodePreviewWindow() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 5] CodePreviewWindow coverage...");

    // Null document construction
    preview::CodePreviewWindow win(nullptr, nullptr);
    assert(win.GetViewMode() == preview::PreviewViewMode::FluentDsl);
    assert(win.GetCurrentCode().empty());
    win.RefreshCode();
    win.CopyCodeToClipboard();

    // Rich document with enough widgets to overflow editor height and show scrollbar
    designer::FormDocumentNode doc = BuildRichFormDocument(32);
    surface::SelectionModel sm;
    {
        preview::CodePreviewWindow boundWin(&doc, &sm);
        assert(!boundWin.GetCurrentCode().empty());
    }
    win.SetDocument(&doc);
    assert(!win.GetCurrentCode().empty());

    const auto editor = win.GetContent();
    assert(editor != nullptr);
    editor->Measure(core::Size(960.0f, 700.0f));
    editor->Arrange(core::Rect(0.0f, 0.0f, 960.0f, 700.0f));

    // Render all 5 tabs (covers preprocessor, keywords, types, strings, escapes, numbers, comments, scrollbar)
    const std::vector<preview::PreviewViewMode> modes = {
        preview::PreviewViewMode::FluentDsl,
        preview::PreviewViewMode::ClassicDesignerHpp,
        preview::PreviewViewMode::ClassicHeader,
        preview::PreviewViewMode::ClassicSource,
        preview::PreviewViewMode::CMakeLists
    };
    for (const auto m : modes) {
        win.SetViewMode(m);
        assert(win.GetViewMode() == m);
        assert(RenderToCount(*editor) > 0);
    }

    // Trigger reactive signal refresh via settings change (including empty className fallback)
    auto s = doc.GetSettings();
    s.className.clear();
    doc.SetSettings(s);
    s.className = "CoverageForm";
    doc.SetSettings(s);
    win.RefreshCode();

    // Pointer moved/released when not dragging scrollbar (no-op branches)
    assert(!SendPointer(*editor, input::StandardEvents::PointerMoved, core::Point(200.0f, 200.0f), pal::RawMouseButton::None));
    assert(!SendPointer(*editor, input::StandardEvents::PointerReleased, core::Point(200.0f, 200.0f), pal::RawMouseButton::Left));

    // Wheel delta == 0 (early return), scroll down, scroll up
    assert(!SendPointer(*editor, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, 0));
    win.SetViewMode(preview::PreviewViewMode::ClassicDesignerHpp);
    assert(SendPointer(*editor, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));
    assert(RenderToCount(*editor) > 0);
    assert(SendPointer(*editor, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, 120));

    // Ctrl+Wheel zoom in & zoom out
    assert(SendPointer(*editor, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::Control, 0, 120));
    assert(RenderToCount(*editor) > 0);
    assert(SendPointer(*editor, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::Control, 0, -120));
    assert(RenderToCount(*editor) > 0);

    // Click all 5 tab headers
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(50.0f, 20.0f)));
    assert(win.GetViewMode() == preview::PreviewViewMode::FluentDsl);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(200.0f, 20.0f)));
    assert(win.GetViewMode() == preview::PreviewViewMode::ClassicDesignerHpp);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(380.0f, 20.0f)));
    assert(win.GetViewMode() == preview::PreviewViewMode::ClassicHeader);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(540.0f, 20.0f)));
    assert(win.GetViewMode() == preview::PreviewViewMode::ClassicSource);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(700.0f, 20.0f)));
    assert(win.GetViewMode() == preview::PreviewViewMode::CMakeLists);

    // Switch back to long tab and drag scrollbar track/thumb
    win.SetViewMode(preview::PreviewViewMode::ClassicDesignerHpp);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(952.0f, 100.0f)));
    assert(SendPointer(*editor, input::StandardEvents::PointerMoved, core::Point(952.0f, 300.0f), pal::RawMouseButton::Left));
    assert(RenderToCount(*editor) > 0);
    assert(SendPointer(*editor, input::StandardEvents::PointerReleased, core::Point(952.0f, 300.0f), pal::RawMouseButton::Left));

    // Click copy button (top right: w - 145..w - 10, y: 5..33)
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(880.0f, 18.0f)));

    // Click outside copy/tabs/scrollbar (right of tabs & left of scrollbar, and below tab bar)
    assert(!SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(200.0f, 200.0f)));
    assert(!SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(955.0f, 20.0f)));
    assert(!SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(955.0f, 750.0f)));

    // Detach document: render with 0 lines (no scrollbar) and drag scrollbar track
    win.SetDocument(nullptr);
    assert(win.GetCurrentCode().empty());
    assert(RenderToCount(*editor) > 0);
    assert(SendPointer(*editor, input::StandardEvents::PointerPressed, core::Point(952.0f, 100.0f)));
    assert(SendPointer(*editor, input::StandardEvents::PointerMoved, core::Point(952.0f, 200.0f), pal::RawMouseButton::Left));
    assert(SendPointer(*editor, input::StandardEvents::PointerReleased, core::Point(952.0f, 200.0f), pal::RawMouseButton::Left));

    // Tiny document (short content, no scrollbar)
    designer::FormDocumentNode tinyDoc;
    tinyDoc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "tinyRoot"));
    win.SetDocument(&tinyDoc);
    win.SetViewMode(preview::PreviewViewMode::CMakeLists);
    assert(RenderToCount(*editor) > 0);
    // Detach again
    win.SetDocument(nullptr);
    assert(win.GetCurrentCode().empty());

    compat::println("  [PASS] CodePreviewWindow coverage complete.");
}

/// <summary>
/// 6. Covers InspectorPanel model mutations, rendering, inline editing, dropdowns, and events.
/// 6. 覆蓋 InspectorPanel 模型修改、繪製、行內編輯、下拉選單與事件分頁互動。
/// </summary>
static auto TestInspectorPanelCoverage() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 6] InspectorPanel coverage...");

    // Null document early returns
    {
        inspector::InspectorPanel nullPanel(nullptr, nullptr, nullptr);
        assert(nullPanel.GetInspectedProperties().empty());
        assert(nullPanel.GetInspectedEvents().empty());
        assert(!nullPanel.FindProperty("Width").has_value());
        assert(!nullPanel.ChangeProperty("Width", designer::PropertyValue(100.0)));
        assert(!nullPanel.ChangeAttachedProperty("Canvas.Left", designer::PropertyValue(10.0)));
        assert(!nullPanel.BindEvent("Click", "OnClick"));
        assert(!nullPanel.UnbindEvent("Click"));
        assert(nullPanel.GetDocument() == nullptr);
        assert(nullPanel.GetHistoryManager() == nullptr);
        assert(nullPanel.GetSelectionModel() == nullptr);
    }

    designer::FormDocumentNode doc = BuildRichFormDocument();
    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel panel(&doc, &history, &sm);
    panel.SetBounds(0.0f, 0.0f, 310.0f, 720.0f);
    panel.Measure(core::Size(std::numeric_limits<float>::infinity(), 720.0f));
    panel.Measure(core::Size(310.0f, 720.0f));
    panel.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));
    panel.ApplyTheme(cppui::theme::ThemeManager::Get().GetCurrentTheme());

    std::size_t propSignalCount = 0;
    std::size_t eventSignalCount = 0;
    std::size_t tabSignalCount = 0;
    auto cProp = panel.PropertyChangedSignal().Connect([&](const inspector::PropertyChangePayload&) -> void { ++propSignalCount; });
    auto cEvt = panel.EventChangedSignal().Connect([&](const inspector::EventChangePayload&) -> void { ++eventSignalCount; });
    auto cTab = panel.TabChangedSignal().Connect([&](const inspector::InspectorTab) -> void { ++tabSignalCount; });

    panel.SetFontScale(1.2f);
    assert(std::abs(panel.GetFontScale() - 1.2f) < 0.01f);
    panel.SetFontScale(1.0f);

    // FormDocument root settings: inspect & modify every field
    assert(!panel.GetInspectedProperties().empty());
    assert(RenderToCount(panel) > 0);
    assert(panel.ChangeProperty("ClassName", designer::PropertyValue(std::string("UpdatedForm"))));
    assert(panel.ChangeProperty("TargetNamespace", designer::PropertyValue(std::string("NewNs"))));
    assert(panel.ChangeProperty("Title", designer::PropertyValue(std::string("New Title"))));
    assert(panel.ChangeProperty("Width", designer::PropertyValue(1024.0)));
    assert(panel.ChangeProperty("Width", designer::PropertyValue(std::int32_t(960))));
    assert(!panel.ChangeProperty("Width", designer::PropertyValue(-10.0)));
    assert(!panel.ChangeProperty("Width", designer::PropertyValue(std::string("bad"))));
    assert(panel.ChangeProperty("Height", designer::PropertyValue(768.0)));
    assert(panel.ChangeProperty("Height", designer::PropertyValue(std::int32_t(600))));
    assert(!panel.ChangeProperty("Height", designer::PropertyValue(-5.0)));
    assert(!panel.ChangeProperty("Height", designer::PropertyValue(true)));
    assert(panel.ChangeProperty("DefaultTheme", designer::PropertyValue(std::string("Light"))));
    assert(panel.ChangeProperty("UseMvvm", designer::PropertyValue(false)));
    assert(panel.ChangeProperty("UseIoC", designer::PropertyValue(false)));
    assert(panel.ChangeProperty("Background", designer::PropertyValue(core::Color(20, 22, 28, 255))));
    assert(panel.ChangeProperty("Padding", designer::PropertyValue(core::Thickness(12.0f))));
    assert(panel.ChangeProperty("StartPosition", designer::PropertyValue(std::string("Manual"))));
    assert(panel.ChangeProperty("WindowState", designer::PropertyValue(std::string("Maximized"))));
    assert(panel.ChangeProperty("Topmost", designer::PropertyValue(true)));
    assert(panel.ChangeProperty("ShowInTaskbar", designer::PropertyValue(false)));
    assert(panel.ChangeProperty("AutoSize", designer::PropertyValue(true)));
    assert(panel.ChangeProperty("AutoSizeMode", designer::PropertyValue(std::string("GrowOnly"))));
    assert(!panel.ChangeProperty("NonExistentSetting", designer::PropertyValue(true)));
    assert(!panel.ChangeAttachedProperty("Canvas.Left", designer::PropertyValue(10.0)));
    assert(propSignalCount > 0);

    // FormDocument root events
    assert(!panel.GetInspectedEvents().empty());
    assert(panel.BindEvent("Load", "OnCustomLoad"));
    assert(!panel.AutoBindEvent("Shown").empty());
    assert(panel.UnbindEvent("Load"));
    assert(eventSignalCount >= 3);

    // Single selection rename: Name, MemberName, validation errors, DisplayName preservation
    const auto* const btn = doc.FindByName("submitBtn");
    assert(btn != nullptr);
    const std::string btnUuid = btn->GetUuid();
    sm.SetSelection(btnUuid);

    assert(!panel.ChangeProperty("Name", designer::PropertyValue(std::int32_t(1))));
    assert(!panel.ChangeProperty("Name", designer::PropertyValue(std::string(""))));
    assert(!panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("123bad"))));
    assert(!panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("inputBox")))); // duplicate
    assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("Display Label!")))); // non-identifier DisplayName
    assert(RenderToCount(panel) > 0); // renders "Display Label! (submitBtn)" header
    assert(panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("renamedSubmitBtn"))));
    assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("submitBtn"))));

    // Single selection without HistoryManager
    panel.SetHistoryManager(nullptr);
    assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("tempLabel"))));
    assert(panel.ChangeProperty("Width", designer::PropertyValue(150.0)));
    assert(panel.ChangeAttachedProperty("Canvas.Left", designer::PropertyValue(33.0)));
    panel.SetHistoryManager(&history);

    // ResetPropertyToDefault (intrinsic, attached, missing)
    assert(panel.ResetPropertyToDefault("Width"));
    assert(panel.ResetPropertyToDefault("Canvas.Left"));
    assert(!panel.ResetPropertyToDefault("DoesNotExist"));

    // Multi-selection: batch edit (with & without history), batch rename disallowed, mixed render
    const auto* const tb = doc.FindByName("inputBox");
    assert(tb != nullptr);
    sm.AddToSelection(tb->GetUuid());
    assert(!panel.ChangeProperty("Name", designer::PropertyValue(std::string("nope"))));
    assert(!panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("nope"))));
    assert(panel.ChangeProperty("Width", designer::PropertyValue(200.0)));
    assert(panel.ChangeAttachedProperty("Canvas.Top", designer::PropertyValue(44.0)));
    panel.SetHistoryManager(nullptr);
    assert(panel.ChangeProperty("Height", designer::PropertyValue(40.0)));
    assert(panel.ChangeAttachedProperty("Canvas.Left", designer::PropertyValue(16.0)));
    panel.SetHistoryManager(&history);

    // Force Mixed state render (different Width)
    [[maybe_unused]] const auto rDiff = history.Execute(
        doc, std::make_unique<designer::SetPropertyCommand>(btnUuid, "Width", designer::PropertyValue(180.0))
    );
    assert(rDiff.has_value());
    assert(RenderToCount(panel) > 0);

    // Multi-selection with different parent types
    if (auto* const innerGrid = doc.FindByName("innerGrid")) {
        auto gridBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "gridChildBtn");
        const std::string gridBtnUuid = gridBtn->GetUuid();
        [[maybe_unused]] const auto rg = innerGrid->AddChild(std::move(gridBtn));
        assert(rg.has_value());
        sm.SetSelection(btnUuid);
        sm.AddToSelection(gridBtnUuid);
        assert(!panel.GetInspectedProperties().empty());
    }

    // Back to single Button selection + MVVM Command DataBinding lookup on Events tab
    sm.SetSelection(btnUuid);
    if (auto* const mutableBtn = doc.FindByUuid(btnUuid)) {
        mutableBtn->AddDataBinding(designer::DataBindingDescriptor{ "Command", "SubmitCommand", designer::BindingMode::OneWay });
        mutableBtn->SetProperty("FontWeight", designer::PropertyValue(400.0)); // double FontWeight branch
    }
    assert(panel.GetInspectedEvents().size() > 0);
    assert(RenderToCount(panel) > 0);

    // Test searchTextBox OnTextChanged lambda (visual child 0)
    if (auto* const searchBox = dynamic_cast<cppui::controls::TextBox*>(panel.GetVisualChild(0))) {
        searchBox->SetText("Width");
        assert(panel.GetFilterText() == "Width");
        searchBox->SetText("");
    }

    // Test pointer interactions with single-row filtering for exact hit testing
    auto* const inlineEd = dynamic_cast<cppui::controls::TextBox*>(panel.GetVisualChild(1));

    // 1. Boolean row toggle (IsEnabled)
    panel.SetFilterText("IsEnabled");
    assert(RenderToCount(panel) > 0);
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    assert(RenderToCount(panel) > 0);

    // 2. Color swatch click + hex inline edit commit via Enter & Escape
    panel.SetFilterText("Background");
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(149.0f, 146.0f))); // swatch
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f))); // hex inline edit
    assert(RenderToCount(panel) > 0); // renders active inline edit branch
    if (inlineEd != nullptr) {
        inlineEd->SetText("#224466");
        assert(SendKey(*inlineEd, input::Key::Enter));
    }
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    if (inlineEd != nullptr) {
        assert(SendKey(*inlineEd, input::Key::Escape));
    }

    // 3. Inline edit on double (Width), int32 (FontWeight), Thickness (Padding), string (Content)
    panel.SetFilterText("Width");
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    if (inlineEd != nullptr) {
        inlineEd->SetText("220");
        cppui::input::FocusEventArgs lostEvt(input::StandardEvents::LostFocus, inlineEd, inlineEd, nullptr);
        inlineEd->RaiseEvent(lostEvt); // triggers OnLostFocus commit lambda
    }

    panel.SetFilterText("FontWeight");
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    assert(RenderToCount(panel) > 0); // dropdown open
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 174.0f))); // pick first option

    // Open dropdown and dismiss by clicking outside, then open and dismiss via Escape
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    (void)SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(50.0f, 500.0f));
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    assert(SendKey(panel, input::Key::Escape));

    panel.SetFilterText("Padding");
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    if (inlineEd != nullptr) {
        inlineEd->SetText("4, 6, 4, 6");
        assert(SendKey(panel, input::Key::Enter)); // InspectorPanel::OnKeyDownCore Enter commit
    }

    panel.SetFilterText("Content");
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    if (inlineEd != nullptr) {
        inlineEd->SetText("Clicked!");
        (void)SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(50.0f, 400.0f)); // empty area commits
    }

    // Also test inline edit Escape on InspectorPanel directly
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
    assert(SendKey(panel, input::Key::Escape));

    // Source property text area on PictureBox (NEVER click the right '...' browse button!)
    auto picNode = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "imgBox");
    picNode->SetProperty("Source", designer::PropertyValue(std::string("sample.png")));
    const std::string picUuid = picNode->GetUuid();
    [[maybe_unused]] const auto rPic = doc.GetRoot()->AddChild(std::move(picNode));
    assert(rPic.has_value());
    sm.SetSelection(picUuid);
    panel.SetFilterText("Source");
    assert(RenderToCount(panel) > 0);
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(180.0f, 146.0f))); // left of '...' button
    assert(SendKey(panel, input::Key::Enter));

    // Back to button for Events tab interactions & scrolling
    sm.SetSelection(btnUuid);
    panel.SetFilterText("");

    // Tab switching via pointer clicks
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 56.0f))); // Events tab
    assert(panel.GetCurrentTab() == inspector::InspectorTab::Events);
    assert(tabSignalCount >= 1);
    assert(RenderToCount(panel) > 0);

    // Events tab single-row filter for Click (already bound -> unbind via right 40px, then auto-bind)
    panel.SetFilterText("Click");
    assert(RenderToCount(panel) > 0);
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(285.0f, 146.0f))); // unbind [X]
    assert(RenderToCount(panel) > 0);
    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f))); // auto-bind

    // Wheel scrolling on both tabs (including delta == 0)
    panel.SetFilterText("");
    assert(!SendPointer(panel, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, 0));
    assert(SendPointer(panel, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));
    assert(SendPointer(panel, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, 120));

    assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(50.0f, 56.0f))); // Properties tab
    assert(panel.GetCurrentTab() == inspector::InspectorTab::Properties);
    assert(SendPointer(panel, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));
    assert(RenderToCount(panel) > 0); // scrollbar rendered
    assert(SendPointer(panel, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, 120));

    // Pre-handled PointerPressed early return & TextInputCore
    {
        input::PointerEventArgs handledEvt(input::StandardEvents::PointerPressed, &panel, core::Point(50.0f, 56.0f), pal::RawMouseButton::Left);
        handledEvt.SetHandled(true);
        panel.RaiseEvent(handledEvt);
        input::TextInputEventArgs textEvt(input::StandardEvents::TextInput, &panel, static_cast<std::uint32_t>('a'), "a");
        panel.RaiseEvent(textEvt);
    }

    // Reattach accessors
    panel.SetDocument(&doc);
    panel.SetHistoryManager(&history);
    panel.SetSelectionModel(&sm);
    assert(panel.GetDocument() == &doc);
    assert(panel.GetHistoryManager() == &history);
    assert(panel.GetSelectionModel() == &sm);

    compat::println("  [PASS] InspectorPanel coverage complete.");
}

/// <summary>
/// 7. Covers DesignSurface widget rendering, all 8 resize handles, drag/snap, rubber-band, and 2D scrolling.
/// 7. 覆蓋 DesignSurface 全元件渲染、八向控制點、拖曳吸附、框選與 2D 捲動。
/// </summary>
static auto TestDesignSurfaceCoverage() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 7] DesignSurface coverage...");

    // Null document / history early returns
    {
        surface::DesignSurface emptySurface(nullptr, nullptr);
        assert(emptySurface.GetDocument() == nullptr);
        assert(emptySurface.GetHistoryManager() == nullptr);
        assert(emptySurface.AddNewWidget(designer::NodeType::Button, core::Point(10.0f, 10.0f)).empty());
        assert(!emptySurface.DeleteSelected());
        assert(!emptySurface.Undo());
        assert(!emptySurface.Redo());
        assert(emptySurface.GetNodeBounds("none") == core::Rect(0.0f, 0.0f, 100.0f, 30.0f));
        assert(RenderToCount(emptySurface) > 0); // default 800x520 fallback render
    }

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    rootCanvas->SetProperty("Background", designer::PropertyValue(core::Color(30, 32, 40, 255)));
    rootCanvas->SetProperty("Width", designer::PropertyValue(1000.0));
    rootCanvas->SetProperty("Height", designer::PropertyValue(800.0));
    doc.SetRoot(std::move(rootCanvas));

    designer::CommandHistoryManager history;
    surface::DesignSurface ds(&doc, &history);
    ds.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
    ds.Measure(core::Size(800.0f, 600.0f));
    ds.Arrange(core::Rect(0.0f, 0.0f, 800.0f, 600.0f));
    ds.SetFontScale(1.1f);
    assert(std::abs(ds.GetFontScale() - 1.1f) < 0.01f);
    ds.SetFontScale(1.0f);

    // Add every widget type via AddNewWidget (plus duplicate naming loop)
    const std::vector<designer::NodeType> types = {
        designer::NodeType::Button,
        designer::NodeType::Button,
        designer::NodeType::TextBox,
        designer::NodeType::Label,
        designer::NodeType::TextBlock,
        designer::NodeType::CheckBox,
        designer::NodeType::RadioButton,
        designer::NodeType::ComboBox,
        designer::NodeType::ListBox,
        designer::NodeType::DataGrid,
        designer::NodeType::Slider,
        designer::NodeType::ProgressBar,
        designer::NodeType::PictureBox,
        designer::NodeType::Grid,
        designer::NodeType::StackPanel,
        designer::NodeType::Canvas,
        designer::NodeType::Border,
        designer::NodeType::ScrollViewer,
        designer::NodeType::Separator,
        designer::NodeType::Timer,
        designer::NodeType::SerialPort,
        designer::NodeType::BluetoothPort,
        designer::NodeType::MessageBox,
        designer::NodeType::OpenFileDialog,
        designer::NodeType::SaveFileDialog
    };

    std::string primaryBtnUuid;
    std::string picUuid;
    std::string textBoxUuid;
    for (std::size_t i = 0; i < types.size(); ++i) {
        const float x = 20.0f + static_cast<float>((i % 4) * 180);
        const float y = 20.0f + static_cast<float>((i / 4) * 80);
        const std::string uuid = ds.AddNewWidget(types[i], core::Point(x, y));
        assert(!uuid.empty());
        if (i == 0) primaryBtnUuid = uuid;
        if (types[i] == designer::NodeType::TextBox) textBoxUuid = uuid;
        if (types[i] == designer::NodeType::PictureBox) picUuid = uuid;
    }

    assert(!ds.GetAllNodeBounds().empty());
    assert(ds.GetContentExtent().width >= 800.0f);

    // Configure Visibility / FontWeight / Border / PictureBox variants before rendering
    if (auto* const btnNode = doc.FindByUuid(primaryBtnUuid)) {
        btnNode->SetProperty("Visibility", designer::PropertyValue(std::string("Hidden")));
        btnNode->SetProperty("FontWeight", designer::PropertyValue(std::string("Bold")));
        btnNode->SetProperty("FontSize", designer::PropertyValue(std::int32_t(14)));
        btnNode->SetProperty("AutoSize", designer::PropertyValue(true));
    }
    if (auto* const tbNode = doc.FindByUuid(textBoxUuid)) {
        tbNode->RemoveProperty("Text"); // triggers Placeholder-only branch
        tbNode->SetProperty("Visibility", designer::PropertyValue(std::string("Collapsed")));
        tbNode->SetProperty("FontWeight", designer::PropertyValue(std::int64_t(600)));
    }
    if (auto* const picNode = doc.FindByUuid(picUuid)) {
        // Test nonexistent path branch
        picNode->SetProperty("Source", designer::PropertyValue(std::string("Z:/nonexistent_cppui_cov.png")));
    }

    // Also test corrupt existing file path branch in PictureBox bitmap loader, then clean up
    const compat::filesystem::path badImgPath = compat::filesystem::temp_directory_path() / "cppui_cov_bad_image.png";
    {
        std::ofstream ofs(badImgPath, std::ios::binary);
        ofs << "NOTPNG";
    }
    // Render with nonexistent source first
    assert(RenderToCount(ds) > 0);
    if (auto* const picNode = doc.FindByUuid(picUuid)) {
        picNode->SetProperty("Source", designer::PropertyValue(badImgPath.string()));
    }
    assert(RenderToCount(ds) > 0);
    std::error_code rmEc;
    [[maybe_unused]] const bool removed = compat::filesystem::remove(badImgPath, rmEc);

    // Undo / Redo & DeleteSelected
    assert(ds.Undo());
    assert(ds.Redo());
    ds.GetSelectionModel().SetSelection(primaryBtnUuid);
    assert(ds.GetSelectionModel().IsSelected(primaryBtnUuid));

    // Add a temporary node and delete it
    const std::string tempUuid = ds.AddNewWidget(designer::NodeType::Button, core::Point(500.0f, 500.0f));
    ds.GetSelectionModel().SetSelection(tempUuid);
    assert(ds.DeleteSelected());
    assert(!ds.DeleteSelected()); // empty selection branch

    // Exercise ALL 8 resize handles + AutoSize reset + < 10.0f clamp in isolated canvas area
    ds.SetNodeBounds(primaryBtnUuid, core::Rect(620.0f, 460.0f, 120.0f, 60.0f));
    ds.GetSelectionModel().SetSelection(primaryBtnUuid);
    const std::vector<core::Point> handlePts = {
        core::Point(620.0f, 460.0f), // TopLeft
        core::Point(680.0f, 460.0f), // TopCenter
        core::Point(740.0f, 460.0f), // TopRight
        core::Point(620.0f, 490.0f), // MiddleLeft
        core::Point(740.0f, 490.0f), // MiddleRight
        core::Point(620.0f, 520.0f), // BottomLeft
        core::Point(680.0f, 520.0f), // BottomCenter
        core::Point(740.0f, 520.0f)  // BottomRight
    };
    for (std::size_t i = 0; i < handlePts.size(); ++i) {
        const core::Point hp = handlePts[i];
        // Hover over handle first
        (void)SendPointer(ds, input::StandardEvents::PointerMoved, hp, pal::RawMouseButton::None);
        // Press, drag, release
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, hp));
        assert(ds.GetCurrentDragMode() == surface::DragMode::Resize);
        const core::Point moveTo = (i == 7) ? core::Point(500.0f, 350.0f) : core::Point(hp.x + 12.0f, hp.y + 8.0f);
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, moveTo, pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, moveTo, pal::RawMouseButton::Left));
        assert(ds.GetCurrentDragMode() == surface::DragMode::None);
        ds.SetNodeBounds(primaryBtnUuid, core::Rect(620.0f, 460.0f, 120.0f, 60.0f));
    }

    // Resize without history manager (covers direct AST fallback branch)
    ds.SetHistoryManager(nullptr);
    if (auto* const btnNode = doc.FindByUuid(primaryBtnUuid)) {
        btnNode->SetProperty("AutoSize", designer::PropertyValue(true));
    }
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(740.0f, 520.0f)));
    assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(770.0f, 540.0f), pal::RawMouseButton::Left));
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(770.0f, 540.0f), pal::RawMouseButton::Left));
    ds.SetHistoryManager(&history);

    // Move drag with snapping & active guides render
    surface::SurfaceOptions opts = ds.GetOptions();
    opts.snapToGrid = true;
    opts.snapToGuides = true;
    ds.SetOptions(opts);
    ds.SetNodeBounds(primaryBtnUuid, core::Rect(620.0f, 460.0f, 120.0f, 60.0f));
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(680.0f, 490.0f)));
    assert(ds.GetCurrentDragMode() == surface::DragMode::Move);
    assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(700.0f, 500.0f), pal::RawMouseButton::Left));
    assert(RenderToCount(ds) > 0);
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(700.0f, 500.0f), pal::RawMouseButton::Left));

    // Shift/Ctrl multi-select on node & empty canvas rubber-band
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(700.0f, 500.0f), pal::RawMouseButton::Left, pal::KeyModifiers::Shift));
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(700.0f, 500.0f), pal::RawMouseButton::Left));
    auto* const dsRoot = doc.GetRoot();
    assert(dsRoot != nullptr);
    const core::Rect savedRootBounds = ds.GetNodeBounds(dsRoot->GetUuid());
    ds.SetNodeBounds(dsRoot->GetUuid(), core::Rect(0.0f, 0.0f, 50.0f, 50.0f));
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(780.0f, 580.0f), pal::RawMouseButton::Left, pal::KeyModifiers::Control));
    assert(ds.GetCurrentDragMode() == surface::DragMode::RubberBand);
    assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left));
    assert(!ds.GetRubberBandRect().IsEmpty());
    assert(RenderToCount(ds) > 0); // renders rubber-band and multi-selection (primary + secondary)
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left));
    ds.SetNodeBounds(dsRoot->GetUuid(), savedRootBounds);

    // 2D Scrollbar interactions (shrink surface below content extent so H + V scrollbars appear)
    ds.SetBounds(0.0f, 0.0f, 400.0f, 300.0f);
    ds.Measure(core::Size(400.0f, 300.0f));
    ds.Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
    assert(RenderToCount(ds) > 0);

    // Idle hover over scrollbar tracks
    (void)SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(200.0f, 293.0f), pal::RawMouseButton::None);
    (void)SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(393.0f, 150.0f), pal::RawMouseButton::None);

    // Click H track right then left of thumb
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(350.0f, 293.0f)));
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(5.0f, 293.0f)));
    // Drag H thumb
    ds.SetScrollOffset(0.0f, 0.0f);
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(20.0f, 293.0f)));
    assert(ds.GetCurrentDragMode() == surface::DragMode::ScrollH);
    assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(80.0f, 293.0f), pal::RawMouseButton::Left));
    assert(RenderToCount(ds) > 0); // active ScrollH thumb color
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(80.0f, 293.0f), pal::RawMouseButton::Left));

    // Click V track below then above thumb
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(393.0f, 260.0f)));
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(393.0f, 5.0f)));
    // Drag V thumb
    ds.SetScrollOffset(0.0f, 0.0f);
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(393.0f, 20.0f)));
    assert(ds.GetCurrentDragMode() == surface::DragMode::ScrollV);
    assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(393.0f, 80.0f), pal::RawMouseButton::Left));
    assert(RenderToCount(ds) > 0); // active ScrollV thumb color
    assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(393.0f, 80.0f), pal::RawMouseButton::Left));

    // Click scrollbar corner
    assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(393.0f, 293.0f)));

    // Wheel scrolling: vertical, horizontal, Shift+Wheel
    assert(SendPointer(ds, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 120, -120));
    assert(SendPointer(ds, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, -120, 120));
    assert(SendPointer(ds, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::Shift, 0, -120));
    assert(SendPointer(ds, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::Shift, 0, 120));
    assert(ds.GetScrollOffset().x >= 0.0f && ds.GetScrollOffset().y >= 0.0f);

    // Public OnPointer* wrappers
    {
        input::PointerEventArgs pEvt(input::StandardEvents::PointerMoved, &ds, core::Point(10.0f, 10.0f), pal::RawMouseButton::None);
        ds.OnPointerMoved(pEvt);
        input::PointerEventArgs rEvt(input::StandardEvents::PointerReleased, &ds, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left);
        ds.OnPointerReleased(rEvt);
        input::PointerEventArgs wEvt(input::StandardEvents::PointerWheel, &ds, core::Point(10.0f, 10.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 1, 0, -120);
        ds.OnPointerWheel(wEvt);
    }

    // SetDocument clears selection & bounds cache
    ds.SetDocument(nullptr);
    assert(ds.GetAllNodeBounds().empty());

    compat::println("  [PASS] DesignSurface coverage complete.");
}

/// <summary>
/// 8. Covers remaining branches in InheritanceMetadataRegistry, DesignerHitTest,
///    LiveFormRunner, InspectorPanel, and DesignSurface.
/// 8. 覆蓋 InheritanceMetadataRegistry、DesignerHitTest、LiveFormRunner、
///    InspectorPanel 與 DesignSurface 剩餘分支。
/// </summary>
static auto TestUiBranchCompletions() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 8] UI branch completions (registry, hit-test, runner, inspector, surface)...");

    // --- InheritanceMetadataRegistry.cpp ---
    {
        const auto unknownType = static_cast<designer::NodeType>(9999U);
        assert(inspector::InheritanceMetadataRegistry::GetDescriptorsForType(unknownType).empty());
        assert(inspector::InheritanceMetadataRegistry::GetEventDescriptorsForType(unknownType).empty());
        assert(inspector::InheritanceMetadataRegistry::ComputePropertyIntersection({}).empty());
        assert(inspector::InheritanceMetadataRegistry::ComputeEventIntersection({}).empty());
        assert(inspector::InheritanceMetadataRegistry::ComputePropertyIntersection({ unknownType, designer::NodeType::Button }).empty());
        assert(!inspector::InheritanceMetadataRegistry::ComputeEventIntersection({ designer::NodeType::Button, designer::NodeType::TextBox }).empty());

        assert(!inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(compat::nullopt).empty());
        assert(inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(designer::NodeType::Canvas).size() == 3U);
        assert(inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(designer::NodeType::Grid).size() == 5U);

        assert(inspector::InheritanceMetadataRegistry::GenerateDefaultHandlerName("", "Click") == "OnClick");
        assert(inspector::InheritanceMetadataRegistry::GenerateDefaultHandlerName("submit", "Click") == "OnSubmitClick");

        assert(inspector::InheritanceMetadataRegistry::GetFriendlyTypeName(designer::PropertyValue(designer::BrushDescriptor{})) == "Brush");
        assert(inspector::InheritanceMetadataRegistry::GetFriendlyTypeName(designer::PropertyValue(layout::Orientation::Horizontal)) == "Orientation");
        assert(inspector::InheritanceMetadataRegistry::GetFriendlyTypeName(
            designer::PropertyValue(designer::ThemeTokenRef{ designer::ThemeTokenType::Color, "accentPrimary" })) == "ThemeToken");
        assert(!inspector::InheritanceMetadataRegistry::GetFriendlyTypeName(designer::PropertyValue(core::Point(1.0f, 2.0f))).empty());

        assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("Orientation").size() == 2U);
        assert(!inspector::InheritanceMetadataRegistry::GetThemeTokenSuggestions("FontSize").empty());
        assert(!inspector::InheritanceMetadataRegistry::GetThemeTokenSuggestions("CornerRadius").empty());
        assert(!inspector::InheritanceMetadataRegistry::GetThemeTokenSuggestions("BorderThickness").empty());
        assert(!inspector::InheritanceMetadataRegistry::GetThemeTokenSuggestions("Padding").empty());
        assert(inspector::InheritanceMetadataRegistry::GetThemeTokenSuggestions("UnknownProp").empty());
    }

    // --- DesignerHitTest.cpp ---
    {
        assert(surface::DesignerHitTest::HitTestHandle(core::Rect(0.0f, 0.0f, 0.0f, 0.0f), core::Point(0.0f, 0.0f)) ==
               surface::HandleType::None);

        std::map<std::string, core::Rect> boundsMap;
        designer::WidgetNode* const nullMut = nullptr;
        const designer::WidgetNode* const nullConst = nullptr;
        assert(surface::DesignerHitTest::HitTestNode(nullMut, boundsMap, core::Point(5.0f, 5.0f)) == nullptr);
        assert(surface::DesignerHitTest::HitTestNode(nullConst, boundsMap, core::Point(5.0f, 5.0f)) == nullptr);

        designer::WidgetNode root(designer::NodeType::Canvas, "htRoot");
        auto child = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "htBtn");
        child->SetProperty("Width", designer::PropertyValue(100.0));
        child->SetProperty("Height", designer::PropertyValue(40.0));
        child->SetAttachedProperty("Canvas.Left", designer::PropertyValue(20.0));
        child->SetAttachedProperty("Canvas.Top", designer::PropertyValue(30.0));
        [[maybe_unused]] const core::Rect est = surface::DesignerHitTest::EstimateNodeBounds(*child);
        assert(std::abs(est.x - 20.0f) < 0.01f && std::abs(est.y - 30.0f) < 0.01f);
        assert(std::abs(est.width - 100.0f) < 0.01f && std::abs(est.height - 40.0f) < 0.01f);
        const std::string childUuid = child->GetUuid();
        [[maybe_unused]] const auto r = root.AddChild(std::move(child));
        assert(r.has_value());

        // Test const overload hitting child via EstimateNodeBounds (not in boundsMap) and missing outside
        const designer::WidgetNode* const cRoot = &root;
        assert(surface::DesignerHitTest::HitTestNode(cRoot, boundsMap, core::Point(50.0f, 50.0f)) != nullptr);
        assert(surface::DesignerHitTest::HitTestNode(cRoot, boundsMap, core::Point(500.0f, 500.0f)) == nullptr);
        boundsMap[childUuid] = core::Rect(20.0f, 30.0f, 100.0f, 40.0f);
        assert(surface::DesignerHitTest::HitTestNode(cRoot, boundsMap, core::Point(25.0f, 35.0f)) != nullptr);
    }

    // --- LiveFormRunner.cpp minimal / mismatched property type branches ---
    {
        designer::WidgetNode badVis(designer::NodeType::Label, "badVis");
        badVis.SetProperty("Visibility", designer::PropertyValue(true));
        badVis.SetProperty("HorizontalAlignment", designer::PropertyValue(true));
        badVis.SetProperty("VerticalAlignment", designer::PropertyValue(true));
        badVis.SetProperty("Margin", designer::PropertyValue(true));
        badVis.SetProperty("IsEnabled", designer::PropertyValue(std::string("yes")));
        badVis.SetProperty("Background", designer::PropertyValue(true));
        badVis.SetProperty("Foreground", designer::PropertyValue(true));
        badVis.SetProperty("FontSize", designer::PropertyValue(true));
        badVis.SetProperty("FontFamily", designer::PropertyValue(true));
        badVis.SetProperty("Padding", designer::PropertyValue(true));
        badVis.SetProperty("BorderThickness", designer::PropertyValue(true));
        badVis.SetProperty("AutoSize", designer::PropertyValue(std::string("true")));
        badVis.SetAttachedProperty("Grid.Row", designer::PropertyValue(std::string("0")));
        badVis.SetAttachedProperty("Grid.Column", designer::PropertyValue(std::string("0")));
        badVis.SetAttachedProperty("Grid.RowSpan", designer::PropertyValue(std::string("1")));
        badVis.SetAttachedProperty("Grid.ColumnSpan", designer::PropertyValue(std::string("1")));
        assert(preview::LiveFormRunner::CreateWidget(badVis) != nullptr);

        // Minimal nodes with no properties / no children
        const std::vector<designer::NodeType> minimalTypes = {
            designer::NodeType::StackPanel,
            designer::NodeType::Border,
            designer::NodeType::Button,
            designer::NodeType::TextBox,
            designer::NodeType::TextBlock,
            designer::NodeType::CheckBox,
            designer::NodeType::RadioButton,
            designer::NodeType::Slider,
            designer::NodeType::ProgressBar,
            designer::NodeType::Label,
            designer::NodeType::PictureBox,
            designer::NodeType::ScrollViewer,
            designer::NodeType::ContentControl
        };
        for (std::size_t i = 0; i < minimalTypes.size(); ++i) {
            designer::WidgetNode mn(minimalTypes[i], "min" + std::to_string(i));
            assert(preview::LiveFormRunner::CreateWidget(mn) != nullptr);
        }

        // Wrong property types on container/input controls
        designer::WidgetNode badSp(designer::NodeType::StackPanel, "badSp");
        badSp.SetProperty("Orientation", designer::PropertyValue(true));
        badSp.SetProperty("Spacing", designer::PropertyValue(true));
        assert(preview::LiveFormRunner::CreateWidget(badSp) != nullptr);

        designer::WidgetNode badBd(designer::NodeType::Border, "badBd");
        badBd.SetProperty("BorderThickness", designer::PropertyValue(true));
        badBd.SetProperty("CornerRadius", designer::PropertyValue(true));
        badBd.SetProperty("Padding", designer::PropertyValue(true));
        assert(preview::LiveFormRunner::CreateWidget(badBd) != nullptr);

        designer::WidgetNode badPic(designer::NodeType::PictureBox, "badPic");
        badPic.SetProperty("AutoSize", designer::PropertyValue(false));
        assert(preview::LiveFormRunner::CreateWidget(badPic) != nullptr);

        designer::WidgetNode badTb(designer::NodeType::TextBox, "badTb");
        badTb.SetProperty("Text", designer::PropertyValue(true));
        badTb.SetProperty("Placeholder", designer::PropertyValue(true));
        badTb.SetProperty("IsReadOnly", designer::PropertyValue(std::string("no")));
        assert(preview::LiveFormRunner::CreateWidget(badTb) != nullptr);

        designer::WidgetNode badSl(designer::NodeType::Slider, "badSl");
        badSl.SetProperty("Minimum", designer::PropertyValue(true));
        badSl.SetProperty("Maximum", designer::PropertyValue(true));
        badSl.SetProperty("Value", designer::PropertyValue(true));
        assert(preview::LiveFormRunner::CreateWidget(badSl) != nullptr);

        designer::WidgetNode badPb(designer::NodeType::ProgressBar, "badPb");
        badPb.SetProperty("Minimum", designer::PropertyValue(true));
        badPb.SetProperty("Maximum", designer::PropertyValue(true));
        badPb.SetProperty("Value", designer::PropertyValue(true));
        assert(preview::LiveFormRunner::CreateWidget(badPb) != nullptr);

        designer::WidgetNode badChk(designer::NodeType::CheckBox, "badChk");
        badChk.SetProperty("Content", designer::PropertyValue(true));
        badChk.SetProperty("IsChecked", designer::PropertyValue(std::string("yes")));
        assert(preview::LiveFormRunner::CreateWidget(badChk) != nullptr);

        designer::WidgetNode badRad(designer::NodeType::RadioButton, "badRad");
        badRad.SetProperty("Content", designer::PropertyValue(true));
        badRad.SetProperty("IsChecked", designer::PropertyValue(std::string("yes")));
        assert(preview::LiveFormRunner::CreateWidget(badRad) != nullptr);

        designer::FormDocumentNode badPadDoc;
        auto badPadRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "bpRoot");
        badPadRoot->SetProperty("Padding", designer::PropertyValue(true));
        badPadDoc.SetRoot(std::move(badPadRoot));
        assert(preview::LiveFormRunner::CreateForm(badPadDoc) != nullptr);
    }

    // --- InspectorPanel.cpp branch completions ---
    {
        designer::FormDocumentNode doc = BuildRichFormDocument();
        designer::CommandHistoryManager history;
        surface::SelectionModel sm;
        inspector::InspectorPanel panel(&doc, &history, &sm);
        panel.SetSelectionModel(&sm); // Ensure selectionChanged signal connection is active!

        // Measure with infinite width before Arrange
        panel.Measure(core::Size(std::numeric_limits<float>::infinity(), 720.0f));
        panel.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));

        // FormDocument with bound root event
        assert(panel.BindEvent("Load", "OnDocLoad"));
        [[maybe_unused]] const auto docEvents = panel.GetInspectedEvents();
        assert(!docEvents.empty());
        assert(RenderToCount(panel) > 0);
        // FormDocument with null root -> BindEvent/UnbindEvent return false
        designer::FormDocumentNode nullRootDoc;
        inspector::InspectorPanel nullRootPanel(&nullRootDoc, &history, &sm);
        assert(!nullRootPanel.BindEvent("Load", "X"));
        assert(!nullRootPanel.UnbindEvent("Load"));

        // Trigger SelectionChanged lambda via sm.SetSelection
        const auto* const btn = doc.FindByName("submitBtn");
        assert(btn != nullptr);
        const std::string btnUuid = btn->GetUuid();
        sm.SetSelection(btnUuid);

        // Render all enum variants + int32/double FontWeight values + Point fallback
        auto* const mBtn = doc.FindByUuid(btnUuid);
        assert(mBtn != nullptr);
        const std::vector<layout::Visibility> visList = {
            layout::Visibility::Visible, layout::Visibility::Hidden, layout::Visibility::Collapsed
        };
        const std::vector<layout::HorizontalAlignment> haList = {
            layout::HorizontalAlignment::Left, layout::HorizontalAlignment::Center,
            layout::HorizontalAlignment::Right, layout::HorizontalAlignment::Stretch
        };
        const std::vector<layout::VerticalAlignment> vaList = {
            layout::VerticalAlignment::Top, layout::VerticalAlignment::Center,
            layout::VerticalAlignment::Bottom, layout::VerticalAlignment::Stretch
        };
        const std::vector<std::int32_t> fwInts = { 100, 200, 300, 350, 400, 500, 600, 700, 800, 900, 950, 450 };
        for (std::size_t i = 0; i < fwInts.size(); ++i) {
            mBtn->SetProperty("Visibility", designer::PropertyValue(visList[i % visList.size()]));
            mBtn->SetProperty("HorizontalAlignment", designer::PropertyValue(haList[i % haList.size()]));
            mBtn->SetProperty("VerticalAlignment", designer::PropertyValue(vaList[i % vaList.size()]));
            mBtn->SetProperty("FontWeight", designer::PropertyValue(fwInts[i]));
            assert(RenderToCount(panel) > 0);
        }
        for (const std::int32_t fw : fwInts) {
            mBtn->SetProperty("FontWeight", designer::PropertyValue(static_cast<double>(fw)));
            assert(RenderToCount(panel) > 0);
        }
        // Empty filter branch + non-matching filter
        panel.SetFilterText("ZZZ_NO_MATCH_999");
        assert(panel.GetInspectedProperties().empty());
        assert(panel.GetInspectedEvents().empty());
        panel.SetFilterText("");

        // StackPanel Orientation enum formatting
        auto spNode = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "oriStack");
        const std::string spUuid = spNode->GetUuid();
        [[maybe_unused]] const auto rsp = doc.GetRoot()->AddChild(std::move(spNode));
        assert(rsp.has_value());
        sm.SetSelection(spUuid);
        doc.FindByUuid(spUuid)->SetProperty("Orientation", designer::PropertyValue(layout::Orientation::Horizontal));
        assert(RenderToCount(panel) > 0);
        doc.FindByUuid(spUuid)->SetProperty("Orientation", designer::PropertyValue(layout::Orientation::Vertical));
        assert(RenderToCount(panel) > 0);

        // TextBox MaxLength (int32 non-FontWeight) inline edit + Measure/Arrange while inlineEditor visible
        const auto* const tb = doc.FindByName("inputBox");
        assert(tb != nullptr);
        sm.SetSelection(tb->GetUuid());
        panel.SetFilterText("MaxLength");
        assert(RenderToCount(panel) > 0);
        assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        panel.Measure(core::Size(310.0f, 720.0f));
        panel.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));
        if (auto* const inlineEd = dynamic_cast<cppui::controls::TextBox*>(panel.GetVisualChild(1))) {
            inlineEd->SetText("128");
        }
        assert(SendKey(panel, input::Key::Return));

        // Grid.Row attached property inline edit (triggers ApplyEditedValue attached == true)
        if (auto* const innerGrid = doc.FindByName("innerGrid")) {
            auto gc = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "gcBtn");
            const std::string gcUuid = gc->GetUuid();
            [[maybe_unused]] const auto rgc = innerGrid->AddChild(std::move(gc));
            assert(rgc.has_value());
            sm.SetSelection(gcUuid);
            panel.SetFilterText("Grid.Row");
            assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
            if (auto* const inlineEd = dynamic_cast<cppui::controls::TextBox*>(panel.GetVisualChild(1))) {
                inlineEd->SetText("1");
            }
            assert(SendKey(panel, input::Key::Enter));
            // Commit when editing prop no longer found (filter changes)
            assert(SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
            panel.SetFilterText("ZZZ_NO_MATCH_999");
            panel.SetCurrentTab(inspector::InspectorTab::Events);
            panel.SetCurrentTab(inspector::InspectorTab::Properties);
        }

        // Rename MemberName when DisplayName is absent + Rename without history with DisplayName != Name
        sm.SetSelection(btnUuid);
        doc.FindByUuid(btnUuid)->RemoveProperty("DisplayName");
        assert(panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("submitBtnRenamed2"))));
        panel.SetHistoryManager(nullptr);
        assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("Pretty Label!"))));
        panel.SetHistoryManager(&history);

        // Pre-handled pointer event early return + Events tab click on 2nd row + non-del click on bound row
        panel.SetFilterText("");
        panel.SetCurrentTab(inspector::InspectorTab::Events);
        {
            input::PointerEventArgs handled(input::StandardEvents::PointerPressed, &panel, core::Point(10.0f, 10.0f), pal::RawMouseButton::Left);
            handled.SetHandled(true);
            panel.RaiseEvent(handled);
        }
        // Click 2nd row (curY += rowHeight loop increment)
        (void)SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(200.0f, 168.0f));
        // Click bound row outside delete button (left edge of valRect)
        (void)SendPointer(panel, input::StandardEvents::PointerPressed, core::Point(150.0f, 146.0f));
        // Non-Enter/Escape key
        (void)SendKey(panel, input::Key::A);
    }

    // --- DesignSurface.cpp branch completions ---
    {
        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "dsRoot");
        root->SetProperty("Width", designer::PropertyValue(900.0));
        root->SetProperty("Height", designer::PropertyValue(700.0));
        doc.SetRoot(std::move(root));
        designer::CommandHistoryManager history;
        surface::DesignSurface ds(&doc, &history);

        // Const accessors
        [[maybe_unused]] const surface::DesignSurface& cDs = ds;
        assert(!cDs.GetSelectionModel().GetPrimarySelection().has_value());
        assert(cDs.GetOptions().gridSize > 0.0f);
        assert(cDs.GetActiveGuides().empty());

        // Pre-Arrange zero size fallback
        assert(RenderToCount(ds) > 0);
        // Idle hover with no selection
        (void)SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(100.0f, 100.0f), pal::RawMouseButton::None);
        // Non-left click
        (void)SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(100.0f, 100.0f), pal::RawMouseButton::Right);

        // AddNewWidget with explicit parentUuid
        const std::string pUuid = doc.GetRoot()->GetUuid();
        const std::string b1 = ds.AddNewWidget(designer::NodeType::Button, core::Point(100.0f, 100.0f), pUuid);
        const std::string b2 = ds.AddNewWidget(designer::NodeType::Button, core::Point(100.0f, 220.0f), pUuid);
        assert(!b1.empty() && !b2.empty());

        // Label with Text property + PictureBox empty source + Border with CornerRadius & BorderBrush + FontWeight variants
        const std::string lblUuid = ds.AddNewWidget(designer::NodeType::Label, core::Point(300.0f, 100.0f));
        if (auto* const lblNode = doc.FindByUuid(lblUuid)) {
            lblNode->RemoveProperty("Content");
            lblNode->SetProperty("Text", designer::PropertyValue(std::string("TextOnlyLabel")));
            lblNode->SetProperty("FontWeight", designer::PropertyValue(700.0));
        }
        const std::string picUuid = ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(300.0f, 200.0f));
        if (auto* const picNode = doc.FindByUuid(picUuid)) {
            picNode->SetProperty("Source", designer::PropertyValue(std::string("")));
        }
        const std::string bdUuid = ds.AddNewWidget(designer::NodeType::Border, core::Point(300.0f, 320.0f));
        if (auto* const bdNode = doc.FindByUuid(bdUuid)) {
            bdNode->SetProperty("CornerRadius", designer::PropertyValue(8.0));
            bdNode->SetProperty("BorderBrush", designer::PropertyValue(core::Color(255, 128, 0, 255)));
        }

        const std::vector<std::string> fwStrs = {
            "Thin", "ExtraLight", "Light", "SemiLight", "Medium",
            "SemiBold", "Bold", "ExtraBold", "Black", "ExtraBlack"
        };
        for (const auto& fw : fwStrs) {
            if (auto* const n = doc.FindByUuid(b1)) {
                n->SetProperty("FontWeight", designer::PropertyValue(fw));
            }
            assert(RenderToCount(ds) > 0);
        }

        // Only-V scrollbar & only-H scrollbar layouts
        ds.SetBounds(0.0f, 0.0f, 1200.0f, 200.0f);
        ds.Measure(core::Size(1200.0f, 200.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 1200.0f, 200.0f));
        assert(RenderToCount(ds) > 0);

        ds.SetBounds(0.0f, 0.0f, 200.0f, 1200.0f);
        ds.Measure(core::Size(200.0f, 1200.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 200.0f, 1200.0f));
        assert(RenderToCount(ds) > 0);

        // Full viewport for snap guide + vertical-only move + zero-delta move
        ds.SetBounds(0.0f, 0.0f, 1000.0f, 800.0f);
        ds.Measure(core::Size(1000.0f, 800.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 1000.0f, 800.0f));
        ds.SetNodeBounds(b1, core::Rect(100.0f, 100.0f, 100.0f, 40.0f));
        ds.SetNodeBounds(b2, core::Rect(100.0f, 220.0f, 100.0f, 40.0f));
        ds.GetOptions().snapToGuides = true;
        ds.GetOptions().snapToGrid = false;
        ds.GetOptions().showGrid = false;

        // Vertical-only drag (b1 aligns X with b2 -> activeGuides non-empty!)
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(150.0f, 120.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(151.0f, 150.0f), pal::RawMouseButton::Left));
        assert(RenderToCount(ds) > 0);
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(151.0f, 150.0f), pal::RawMouseButton::Left));

        // Zero-delta click/release on widget
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(150.0f, 150.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(150.0f, 150.0f), pal::RawMouseButton::Left));

        // Empty root doc AddNewWidget returns empty
        designer::FormDocumentNode noRootDoc;
        surface::DesignSurface noRootDs(&noRootDoc, &history);
        assert(noRootDs.AddNewWidget(designer::NodeType::Button, core::Point(10.0f, 10.0f)).empty());
        assert(!noRootDs.Undo());
        assert(!noRootDs.Redo());
    }

    // --- Wave 3 deep branch completions: InspectorPanel + DesignSurface ---
    {
        // 1. InspectorPanel FormDocument wrong-type ChangeProperty + null-root Background/Padding/Events
        designer::FormDocumentNode nullRootDoc;
        auto sZero = nullRootDoc.GetSettings();
        sZero.initialSize = core::Size(0.0f, 0.0f);
        nullRootDoc.SetSettings(sZero);
        designer::CommandHistoryManager hist;
        surface::SelectionModel sm;
        inspector::InspectorPanel ip(&nullRootDoc, &hist, &sm);

        // Zero width Measure / Render / Wheel / Press before SetBounds or Arrange
        ip.Measure(core::Size(0.0f, 0.0f));
        assert(RenderToCount(ip) > 0);
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(50.0f, 56.0f));
        ip.SetCurrentTab(inspector::InspectorTab::Properties);
        ip.SetBounds(0.0f, 0.0f, 310.0f, 720.0f);
        assert(RenderToCount(ip) > 0);
        assert(SendPointer(ip, input::StandardEvents::PointerWheel, core::Point(100.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));
        ip.Measure(core::Size(310.0f, 720.0f));
        ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));

        // Wrong property types for every FormDocument setting
        assert(!ip.ChangeProperty("ClassName", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("TargetNamespace", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("Title", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("DefaultTheme", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("UseMvvm", designer::PropertyValue(std::string("yes"))));
        assert(!ip.ChangeProperty("UseIoC", designer::PropertyValue(std::string("yes"))));
        assert(!ip.ChangeProperty("Background", designer::PropertyValue(core::Color(1, 2, 3, 255))));
        assert(!ip.ChangeProperty("Padding", designer::PropertyValue(core::Thickness(1.0f))));
        assert(!ip.ChangeProperty("StartPosition", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("WindowState", designer::PropertyValue(std::int32_t(1))));
        assert(!ip.ChangeProperty("Topmost", designer::PropertyValue(std::string("yes"))));
        assert(!ip.ChangeProperty("ShowInTaskbar", designer::PropertyValue(std::string("yes"))));
        assert(!ip.ChangeProperty("AutoSize", designer::PropertyValue(std::string("yes"))));
        assert(!ip.ChangeProperty("AutoSizeMode", designer::PropertyValue(std::int32_t(1))));

        // Events tab on null root doc (covers L696 false branch)
        ip.SetCurrentTab(inspector::InspectorTab::Events);
        assert(!ip.GetInspectedEvents().empty());
        assert(RenderToCount(ip) > 0);
        ip.SetCurrentTab(inspector::InspectorTab::Properties);
        // Same-tab no-op + empty filter + already-matching filter
        ip.SetCurrentTab(inspector::InspectorTab::Properties);
        ip.SetFilterText("Width");
        ip.SetFilterText("Width");
        assert(RenderToCount(ip) > 0); // single row -> totalContentH <= scrollTrackH

        // Key Down Enter/Escape when NOT editing
        assert(!SendKey(ip, input::Key::Escape));
        assert(!SendKey(ip, input::Key::Enter));

        // 2. InspectorPanel FontWeight rendering for ALL int32 & double values (filtered to top row!)
        designer::FormDocumentNode doc = BuildRichFormDocument();
        ip.SetDocument(&doc);
        const auto* const btn = doc.FindByName("submitBtn");
        assert(btn != nullptr);
        const std::string btnUuid = btn->GetUuid();
        sm.SetSelection(btnUuid);
        auto* const mBtn = doc.FindByUuid(btnUuid);
        assert(mBtn != nullptr);

        ip.SetFilterText("FontWeight");
        const std::vector<std::int32_t> allFw = { 100, 200, 300, 350, 400, 500, 600, 700, 800, 900, 950, 450 };
        for (const std::int32_t w : allFw) {
            mBtn->SetProperty("FontWeight", designer::PropertyValue(w));
            assert(RenderToCount(ip) > 0);
        }
        for (const std::int32_t w : allFw) {
            mBtn->SetProperty("FontWeight", designer::PropertyValue(static_cast<double>(w)));
            assert(RenderToCount(ip) > 0);
        }

        // Render with DisplayName == "" and DisplayName == Name, and stale selection UUID
        mBtn->SetProperty("DisplayName", designer::PropertyValue(std::string("")));
        ip.SetFilterText("Name");
        assert(RenderToCount(ip) > 0);
        mBtn->SetProperty("DisplayName", designer::PropertyValue(mBtn->GetName()));
        assert(RenderToCount(ip) > 0);
        assert(!ip.ChangeProperty("MemberName", designer::PropertyValue(std::string("inputBox"))));
        sm.AddToSelection("non-existent-uuid-999");
        assert(!ip.GetInspectedProperties().empty());
        sm.SetSelection(btnUuid);

        // Invalid inline edits for double, int32, Thickness, Color
        auto* const inlineEd = dynamic_cast<cppui::controls::TextBox*>(ip.GetVisualChild(1));
        ip.SetFilterText("Width");
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        if (inlineEd != nullptr) { inlineEd->SetText("notANum"); }
        assert(SendKey(ip, input::Key::Enter));

        const auto* const tb = doc.FindByName("inputBox");
        assert(tb != nullptr);
        sm.SetSelection(tb->GetUuid());
        ip.SetFilterText("MaxLength");
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        if (inlineEd != nullptr) { inlineEd->SetText("notAnInt"); }
        assert(SendKey(ip, input::Key::Enter));

        sm.SetSelection(btnUuid);
        ip.SetFilterText("Padding");
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        if (inlineEd != nullptr) { inlineEd->SetText("1,2,3"); }
        assert(SendKey(ip, input::Key::Enter));

        ip.SetFilterText("Background");
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        if (inlineEd != nullptr) { inlineEd->SetText("#ZZZZZZ"); }
        assert(SendKey(ip, input::Key::Enter));

        // Click left column (outside valRect) on non-bool row
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(30.0f, 146.0f));

        // Dropdown click above first item (popupRect.y = 160, relY = pt.y - 162 < 0) and string-enum dropdown (AutoSizeMode)
        sm.ClearSelection();
        ip.SetFilterText("AutoSizeMode");
        assert(RenderToCount(ip) > 0);
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 161.0f))); // inside top 2px border
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 170.0f))); // picks option via PropertyValue(chosen)

        // Scroll past top so rows are culled above contentTop on both tabs
        ip.SetFilterText("");
        sm.SetSelection(btnUuid);
        for (std::size_t i = 0; i < 6; ++i) {
            (void)SendPointer(ip, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120);
        }
        assert(RenderToCount(ip) > 0);
        ip.SetCurrentTab(inspector::InspectorTab::Events);
        (void)SendPointer(ip, input::StandardEvents::PointerWheel, core::Point(150.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120);
        assert(RenderToCount(ip) > 0);
        ip.SetSelectionModel(nullptr);
        assert(ip.GetSelectionModel() == nullptr);
        ip.SetDocument(nullptr);

        // 3. DesignSurface deep branch completions
        designer::FormDocumentNode dsDoc;
        auto s = dsDoc.GetSettings();
        s.initialSize = core::Size(0.0f, 0.0f);
        dsDoc.SetSettings(s);
        auto dsRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "r");
        dsRoot->SetProperty("Width", designer::PropertyValue(std::string("notDouble")));
        dsRoot->SetProperty("Height", designer::PropertyValue(std::string("notDouble")));
        dsRoot->SetProperty("Background", designer::PropertyValue(true));
        dsDoc.SetRoot(std::move(dsRoot));

        designer::CommandHistoryManager dsHist;
        surface::DesignSurface ds(&dsDoc, &dsHist);

        // Add widgets with mismatched property types + directory PictureBox + transparent Border + empty-text TextBox
        const std::string wb = ds.AddNewWidget(designer::NodeType::Button, core::Point(40.0f, 40.0f));
        const std::string wbd = ds.AddNewWidget(designer::NodeType::Border, core::Point(200.0f, 40.0f));
        const std::string wp = ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(360.0f, 40.0f));
        const std::string wt = ds.AddNewWidget(designer::NodeType::TextBox, core::Point(40.0f, 120.0f));
        if (auto* const n = dsDoc.FindByUuid(wb)) {
            n->SetProperty("Visibility", designer::PropertyValue(true));
            n->SetProperty("Background", designer::PropertyValue(true));
            n->SetProperty("Foreground", designer::PropertyValue(true));
            n->SetProperty("FontSize", designer::PropertyValue(true));
            n->SetProperty("FontFamily", designer::PropertyValue(true));
            n->SetProperty("FontWeight", designer::PropertyValue(true));
            n->SetProperty("Content", designer::PropertyValue(true));
            n->SetAttachedProperty("Canvas.Left", designer::PropertyValue(true));
            n->SetAttachedProperty("Canvas.Top", designer::PropertyValue(true));
            n->SetProperty("Width", designer::PropertyValue(std::string("bad")));
            n->SetProperty("Height", designer::PropertyValue(std::string("bad")));
            n->SetProperty("AutoSize", designer::PropertyValue(std::string("bad")));
        }
        if (auto* const n = dsDoc.FindByUuid(wbd)) {
            n->SetProperty("Background", designer::PropertyValue(core::Color(0, 0, 0, 0)));
            n->SetProperty("CornerRadius", designer::PropertyValue(true));
            n->SetProperty("BorderBrush", designer::PropertyValue(true));
        }
        if (auto* const n = dsDoc.FindByUuid(wp)) {
            n->SetProperty("Source", designer::PropertyValue(compat::filesystem::temp_directory_path().string()));
        }
        if (auto* const n = dsDoc.FindByUuid(wt)) {
            n->RemoveProperty("Text");
            n->SetProperty("Placeholder", designer::PropertyValue(true));
        }

        // Viewport width < 800, height in [600, 614) -> triggers L148 (hasH && !hasV && extent.height > curH - SCROLLBAR_SIZE)
        ds.SetBounds(0.0f, 0.0f, 700.0f, 605.0f);
        ds.Measure(core::Size(700.0f, 605.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 700.0f, 605.0f));
        assert(RenderToCount(ds) > 0);

        // Render with Content-less node having Text property with non-string type
        if (auto* const n = dsDoc.FindByUuid(wb)) {
            n->RemoveProperty("Content");
            n->SetProperty("Text", designer::PropertyValue(true));
        }
        assert(RenderToCount(ds) > 0);

        // Undo/Redo to invoke SyncBoundsFromDocument with non-double properties
        ds.SetNodeBounds(wt, core::Rect(40.0f, 120.0f, 120.0f, 30.0f));
        assert(ds.Undo());
        assert(ds.Redo());

        // Control+Click on widget node & Shift+Click on empty canvas
        ds.SetNodeBounds(wb, core::Rect(40.0f, 40.0f, 120.0f, 40.0f));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(80.0f, 60.0f), pal::RawMouseButton::Left, pal::KeyModifiers::Control));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(80.0f, 60.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(600.0f, 500.0f), pal::RawMouseButton::Left, pal::KeyModifiers::Shift));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(600.0f, 500.0f), pal::RawMouseButton::Left));

        // Vertical-only resize (BottomCenter handle) so width unchanged, height changed
        ds.GetSelectionModel().SetSelection(wb);
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(100.0f, 80.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(100.0f, 110.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(100.0f, 110.0f), pal::RawMouseButton::Left));

        // Wheel with deltaX != 0, deltaY == 0
        assert(SendPointer(ds, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 120, 0));

        // Test null-doc GetAllNodeBounds / SetNodeBounds / Undo / Redo / DeleteSelected
        ds.SetDocument(nullptr);
        assert(!ds.Undo());
        assert(!ds.Redo());
        assert(!ds.DeleteSelected());
        // Click corner / non-existent doc empty press
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(100.0f, 100.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(100.0f, 100.0f), pal::RawMouseButton::Left));
    }

    compat::println("  [PASS] UI branch completions complete.");
}

/// <summary>
/// 9. Wave 4 branch completions covering remaining reachable branches across all 9
///    Designer UI, Inspector, Preview, and Surface translation units.
/// 9. Wave 4 分支覆蓋率補強，涵蓋全部 9 個 Designer UI、檢查器、預覽與設計表面實作檔之可達分支。
/// </summary>
static auto TestWave4BranchCompletions() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 9] Wave 4 Designer UI branch completions...");

    // --- 1. SelectionModel.cpp (empty / duplicate / missing UUID paths) ---
    {
        surface::SelectionModel sm;
        sm.SetSelection("");
        assert(sm.GetSelectionCount() == 0);
        sm.AddToSelection("");
        assert(sm.GetSelectionCount() == 0);
        sm.AddToSelection("uuid-a");
        sm.AddToSelection("uuid-a"); // duplicate ignored
        assert(sm.GetSelectionCount() == 1);
        sm.RemoveFromSelection("uuid-missing");
        assert(sm.GetSelectionCount() == 1);
        sm.SetSelectionRange({ "", "uuid-a", "uuid-a", "uuid-b" });
        assert(sm.GetSelectionCount() == 2);
    }

    // --- 2. SnapEngine.cpp (gridSize <= 0, snapToGuides=false, X-only / Y-only grid snap) ---
    {
        assert(std::abs(surface::SnapEngine::SnapToGrid(12.0f, 0.0f, 4.0f) - 12.0f) < 0.001f);
        assert(std::abs(surface::SnapEngine::SnapToGrid(12.0f, -8.0f, 4.0f) - 12.0f) < 0.001f);

        surface::SurfaceOptions opts;
        opts.snapToGuides = false;
        opts.snapToGrid = true;
        opts.gridSize = 10.0f;
        opts.snapThreshold = 3.0f;

        [[maybe_unused]] const auto snapXOnly = surface::SnapEngine::CalculateSnap(core::Rect(11.0f, 15.0f, 20.0f, 20.0f), {}, opts);
        assert(snapXOnly.snappedX && !snapXOnly.snappedY);
        [[maybe_unused]] const auto snapYOnly = surface::SnapEngine::CalculateSnap(core::Rect(15.0f, 11.0f, 20.0f, 20.0f), {}, opts);
        assert(!snapYOnly.snappedX && snapYOnly.snappedY);
    }

    // --- 3. DesignerHitTest.cpp (non-double Canvas.Left / Canvas.Top attached properties) ---
    {
        designer::WidgetNode badPos(designer::NodeType::Button, "htBadPos");
        badPos.SetAttachedProperty("Canvas.Left", designer::PropertyValue(std::string("not-a-double")));
        badPos.SetAttachedProperty("Canvas.Top", designer::PropertyValue(std::string("not-a-double")));
        [[maybe_unused]] const core::Rect est = surface::DesignerHitTest::EstimateNodeBounds(badPos);
        assert(std::abs(est.x) < 0.001f && std::abs(est.y) < 0.001f);
    }

    // --- 4. LiveCodePreviewPanel.cpp (rootless document -> pipeline error branch) ---
    {
        designer::FormDocumentNode rootlessDoc;
        preview::LiveCodePreviewPanel errPanel(&rootlessDoc, nullptr);
        assert(errPanel.GetActiveCodeText().empty());
    }

    // --- 5. PropertyEditors.cpp (NaN via strtod, lone '+', infinity format, thickness, enum mismatches) ---
    {
        assert(!inspector::PropertyValidators::ValidateDouble("+nan").isValid);
        assert(!inspector::PropertyValidators::ValidateDouble("-nan").isValid);
        assert(!inspector::PropertyValidators::ValidateDouble("nan(1)").isValid);
        assert(!inspector::PropertyValidators::ValidateInteger("+").isValid);

        assert(!inspector::PropertyEditorModel::FormatDisplayString(
            designer::PropertyValue(std::numeric_limits<double>::infinity())).empty());
        assert(inspector::PropertyEditorModel::FormatDisplayString(
            designer::PropertyValue(core::Thickness(1.0f, 1.0f, 2.0f, 1.0f))) == "1, 1, 2, 1");
        assert(inspector::PropertyEditorModel::FormatDisplayString(
            designer::PropertyValue(core::Thickness(1.0f, 1.0f, 1.0f, 2.0f))) == "1, 1, 1, 2");

        assert(!inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Invalid").has_value());
        assert(!inspector::PropertyEditorModel::ParseEnum("VerticalAlignment", "Invalid").has_value());
        assert(!inspector::PropertyEditorModel::ParseEnum("Orientation", "Invalid").has_value());
        assert(!inspector::PropertyEditorModel::ParseEnum("Visibility", "Invalid").has_value());
    }

    // --- 6. LiveFormRunner.cpp (non-Control IsEnabled, partial float string, wrong property types) ---
    {
        designer::WidgetNode canvas(designer::NodeType::Canvas, "lfrCanvas");
        canvas.SetProperty("IsEnabled", designer::PropertyValue(true));
        assert(preview::LiveFormRunner::CreateWidget(canvas) != nullptr);

        designer::WidgetNode btn(designer::NodeType::Button, "lfrBtn");
        btn.SetProperty("Width", designer::PropertyValue(std::string("12px")));
        btn.SetProperty("Content", designer::PropertyValue(std::int32_t(42)));
        assert(preview::LiveFormRunner::CreateWidget(btn) != nullptr);

        designer::WidgetNode tb1(designer::NodeType::TextBlock, "lfrTb1");
        tb1.SetProperty("Text", designer::PropertyValue(std::int32_t(42)));
        tb1.SetProperty("FontFamily", designer::PropertyValue(std::int32_t(42)));
        assert(preview::LiveFormRunner::CreateWidget(tb1) != nullptr);

        designer::WidgetNode tb2(designer::NodeType::TextBlock, "lfrTb2");
        tb2.SetProperty("Content", designer::PropertyValue(std::int32_t(42)));
        assert(preview::LiveFormRunner::CreateWidget(tb2) != nullptr);

        designer::WidgetNode lbl(designer::NodeType::Label, "lfrLbl");
        lbl.SetProperty("Content", designer::PropertyValue(std::int32_t(42)));
        assert(preview::LiveFormRunner::CreateWidget(lbl) != nullptr);

        designer::WidgetNode pic(designer::NodeType::PictureBox, "lfrPic");
        pic.SetProperty("AutoSize", designer::PropertyValue(std::string("true")));
        assert(preview::LiveFormRunner::CreateWidget(pic) != nullptr);
    }

    // --- 7. CodePreviewWindow.cpp (rootless doc, pre-Arrange sizing, tiny track height, tokenizer edges) ---
    {
        // Rootless document triggers pipeline.Generate failure branch
        designer::FormDocumentNode rootlessDoc;
        preview::CodePreviewWindow errWin(&rootlessDoc, nullptr);
        assert(errWin.GetCurrentCode().empty());

        // Rich document with custom tokenizer edge-case lines emitted via event handlerName
        designer::FormDocumentNode synDoc = BuildRichFormDocument(35);
        if (auto* const btn = synDoc.FindByName("extraBtn1")) {
            const std::string syntaxPayload =
                "OnSyntaxEdge;\n"
                "/* inline block comment */ std::int32_t _underVar = 0;\n"
                "struct MyHelper { void Run(); };\n"
                "#my_flag 1\n"
                "#include\n"
                "#include \n"
                "#include MY_HEADER\n"
                "#include <unclosed_header\n"
                "\"unclosed_string\n"
                "\"trailing_slash\\\n"
                "0xFF\n"
                "3.14f\n"
                "123\n";
            btn->AddEventBinding(designer::EventBindingDescriptor{ "Click", syntaxPayload });
        }

        preview::CodePreviewWindow synWin(&synDoc, nullptr);
        synWin.SetViewMode(preview::PreviewViewMode::ClassicDesignerHpp);
        assert(synWin.GetCurrentCode().find("/* inline block comment */") != compat::string_view::npos);
        const auto rawEd = synWin.GetContent();
        assert(rawEd != nullptr);

        // Pre-Arrange with 0x0 size (exercises 940.0f / 680.0f fallbacks in Render/Pressed/Moved/Wheel)
        assert(RenderToCount(*rawEd) > 0);
        assert(SendPointer(*rawEd, input::StandardEvents::PointerPressed, core::Point(935.0f, 100.0f)));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerMoved, core::Point(935.0f, 200.0f), pal::RawMouseButton::Left));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerReleased, core::Point(935.0f, 200.0f), pal::RawMouseButton::Left));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));

        // Explicit Width/Height without Arrange (ActualSize == 0x0, GetWidth/GetHeight > 0)
        rawEd->SetWidth(900.0f);
        rawEd->SetHeight(600.0f);
        assert(RenderToCount(*rawEd) > 0);
        assert(SendPointer(*rawEd, input::StandardEvents::PointerPressed, core::Point(895.0f, 100.0f)));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerMoved, core::Point(895.0f, 200.0f), pal::RawMouseButton::Left));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerReleased, core::Point(895.0f, 200.0f), pal::RawMouseButton::Left));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerWheel, core::Point(200.0f, 200.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));

        // Tiny height (scrollTrackH <= 30.0f) skips scrollbar draw & drag math
        rawEd->Measure(core::Size(960.0f, 50.0f));
        rawEd->Arrange(core::Rect(0.0f, 0.0f, 960.0f, 50.0f));
        assert(RenderToCount(*rawEd) > 0);
        assert(SendPointer(*rawEd, input::StandardEvents::PointerPressed, core::Point(955.0f, 44.0f)));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerMoved, core::Point(955.0f, 48.0f), pal::RawMouseButton::Left));
        assert(SendPointer(*rawEd, input::StandardEvents::PointerReleased, core::Point(955.0f, 48.0f), pal::RawMouseButton::Left));
    }

    // --- 8. InspectorPanel.cpp (missing edges, empty/non-string DisplayName, root selection, culling) ---
    {
        designer::FormDocumentNode rootlessDoc;
        designer::CommandHistoryManager hist;
        surface::SelectionModel sm;
        inspector::InspectorPanel rootlessIp(&rootlessDoc, &hist, &sm);
        assert(!rootlessIp.AutoBindEvent("Load").empty());

        designer::FormDocumentNode doc = BuildRichFormDocument();
        inspector::InspectorPanel ip(&doc, &hist, &sm);

        // Width > 0 with Measure(0, 720), Height == 0 wheel, Width > 0 pre-Arrange click
        ip.SetWidth(280.0f);
        ip.Measure(core::Size(0.0f, 720.0f));
        ip.SetHeight(0.0f);
        assert(SendPointer(ip, input::StandardEvents::PointerWheel, core::Point(100.0f, 100.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120));
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(50.0f, 56.0f));

        // Null selectionModel with non-null document
        ip.SetDocument(&doc);
        ip.SetSelectionModel(nullptr);
        assert(!ip.GetInspectedProperties().empty());
        ip.SetSelectionModel(&sm);

        // FormDocument Events filter (matching & non-matching)
        sm.ClearSelection();
        ip.SetFilterText("Load");
        assert(!ip.GetInspectedEvents().empty());
        ip.SetFilterText("ZZZ_NO_MATCH");
        assert(ip.GetInspectedEvents().empty());

        // Null document OnRender header fallback
        ip.SetDocument(nullptr);
        assert(RenderToCount(ip) > 0);
        ip.SetDocument(&doc);

        // SetFilterText when searchTextBox already matches text
        if (auto* const searchBox = dynamic_cast<cppui::controls::TextBox*>(ip.GetVisualChild(0))) {
            searchBox->SetText("Width");
            ip.SetFilterText("Width");
        }

        // inlineEditor key handler: Return and non-Enter/Escape key
        if (auto* const inlineEd = dynamic_cast<cppui::controls::TextBox*>(ip.GetVisualChild(1))) {
            (void)SendKey(*inlineEd, input::Key::Return);
            (void)SendKey(*inlineEd, input::Key::A);
        }

        // Select root Canvas (parent == nullptr)
        sm.SetSelection(doc.GetRoot()->GetUuid());
        ip.SetFilterText("");
        assert(!ip.GetInspectedProperties().empty());

        // Button DisplayName edge cases (non-string & empty) + duplicate Name + no-history matching rename
        const auto* const btn = doc.FindByName("submitBtn");
        assert(btn != nullptr);
        const std::string btnUuid = btn->GetUuid();
        sm.SetSelection(btnUuid);
        auto* const mBtn = doc.FindByUuid(btnUuid);
        assert(mBtn != nullptr);

        mBtn->SetProperty("DisplayName", designer::PropertyValue(std::int32_t(99)));
        assert(!ip.GetInspectedProperties().empty());
        assert(RenderToCount(ip) > 0);
        assert(ip.ChangeProperty("MemberName", designer::PropertyValue(std::string("submitBtnW4a"))));

        mBtn->SetProperty("DisplayName", designer::PropertyValue(std::string("")));
        assert(!ip.GetInspectedProperties().empty());
        assert(ip.ChangeProperty("MemberName", designer::PropertyValue(std::string("submitBtnW4b"))));

        assert(ip.ChangeProperty("Name", designer::PropertyValue(std::string("inputBox")))); // valid id but duplicate: keeps member name

        ip.SetHistoryManager(nullptr);
        assert(ip.ChangeProperty("Name", designer::PropertyValue(std::string("uniqueW4Btn"))));
        ip.SetHistoryManager(&hist);

        // Empty Content & non-standard Point Content rendering (hits FormatValueString empty & fallback)
        ip.SetFilterText("Content");
        mBtn->SetProperty("Content", designer::PropertyValue());
        assert(RenderToCount(ip) > 0);
        mBtn->SetProperty("Content", designer::PropertyValue(core::Point(1.0f, 2.0f)));
        assert(RenderToCount(ip) > 0);

        // PictureBox with non-string Source property
        auto picNode = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picW4");
        picNode->SetProperty("Source", designer::PropertyValue(std::int32_t(123)));
        const std::string picUuid = picNode->GetUuid();
        [[maybe_unused]] const auto rPic = doc.GetRoot()->AddChild(std::move(picNode));
        assert(rPic.has_value());
        sm.SetSelection(picUuid);
        ip.SetFilterText("Source");
        assert(RenderToCount(ip) > 0);

        // Short panel height culls rows below viewport bottom on both Properties and Events tabs
        sm.SetSelection(btnUuid);
        ip.SetFilterText("");
        ip.SetBounds(0.0f, 0.0f, 310.0f, 140.0f);
        ip.Measure(core::Size(310.0f, 140.0f));
        ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 140.0f));
        ip.SetCurrentTab(inspector::InspectorTab::Properties);
        assert(RenderToCount(ip) > 0);
        ip.SetCurrentTab(inspector::InspectorTab::Events);
        assert(RenderToCount(ip) > 0);
    }

    // --- 9. DesignSurface.cpp (pre-Arrange scroll, missing history/root, stale UUIDs, tiny BMP, drag edges) ---
    {
        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "w4Root");
        root->SetProperty("Width", designer::PropertyValue(800.0));
        root->SetProperty("Height", designer::PropertyValue(600.0));
        doc.SetRoot(std::move(root));

        designer::CommandHistoryManager emptyHist;
        surface::DesignSurface ds(&doc, nullptr);

        // Pre-Arrange SetScrollOffset fallback (curW <= 0, curH <= 0)
        ds.SetScrollOffset(10.0f, 10.0f);
        // Non-null document with null historyManager
        assert(ds.AddNewWidget(designer::NodeType::Button, core::Point(10.0f, 10.0f)).empty());
        assert(!ds.DeleteSelected());

        // Non-null historyManager that cannot undo
        ds.SetHistoryManager(&emptyHist);
        assert(!ds.Undo());

        // Rootless document OnRender
        designer::FormDocumentNode rootlessDoc;
        ds.SetDocument(&rootlessDoc);
        assert(RenderToCount(ds) > 0);

        // Main document with full widget variants
        designer::CommandHistoryManager hist;
        ds.SetDocument(&doc);
        ds.SetHistoryManager(&hist);

        const std::string b1 = ds.AddNewWidget(designer::NodeType::Button, core::Point(40.0f, 40.0f));
        const std::string tbEmpty = ds.AddNewWidget(designer::NodeType::TextBox, core::Point(200.0f, 40.0f));
        const std::string tbFilled = ds.AddNewWidget(designer::NodeType::TextBox, core::Point(200.0f, 100.0f));
        const std::string picNonStr = ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(40.0f, 120.0f));
        const std::string picNone = ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(220.0f, 160.0f));
        const std::string picBmp = ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(400.0f, 40.0f));

        if (auto* const n = doc.FindByUuid(b1)) {
            n->RemoveProperty("Visibility");
            n->SetProperty("FontWeight", designer::PropertyValue(std::string("Normal")));
        }
        if (auto* const n = doc.FindByUuid(tbEmpty)) {
            n->RemoveProperty("Text");
            n->RemoveProperty("Placeholder");
        }
        if (auto* const n = doc.FindByUuid(tbFilled)) {
            n->SetProperty("Text", designer::PropertyValue(std::string("FilledText")));
        }
        if (auto* const n = doc.FindByUuid(picNonStr)) {
            n->SetProperty("Source", designer::PropertyValue(std::int32_t(123)));
        }
        if (auto* const n = doc.FindByUuid(picNone)) {
            n->RemoveProperty("Source");
        }

        // Write a tiny valid 1x1 24-bit BMP to test small-rect guard (rect.width/height <= 4.0f)
        const compat::filesystem::path bmpPath = compat::filesystem::temp_directory_path() / "cppui_w4_tiny_1x1.bmp";
        {
            const std::array<std::uint8_t, 58> bmpBytes = {{
                'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
                40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0,
                0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                255, 0, 0, 0
            }};
            std::ofstream ofs(bmpPath, std::ios::binary);
            ofs.write(reinterpret_cast<const char*>(bmpBytes.data()), static_cast<std::streamsize>(bmpBytes.size()));
        }
        if (auto* const n = doc.FindByUuid(picBmp)) {
            n->SetProperty("Source", designer::PropertyValue(bmpPath.string()));
        }

        // Add a stale UUID into boundsMap (not present in document)
        ds.SetNodeBounds("stale-uuid-w4", core::Rect(600.0f, 400.0f, 60.0f, 30.0f));
        ds.SetNodeBounds(picBmp, core::Rect(400.0f, 40.0f, 2.0f, 2.0f));

        // Large viewport: no scrollbars (idle hover + Visible string branch)
        ds.SetBounds(0.0f, 0.0f, 1200.0f, 1200.0f);
        ds.Measure(core::Size(1200.0f, 1200.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 1200.0f, 1200.0f));
        assert(RenderToCount(ds) > 0);
        if (auto* const n = doc.FindByUuid(b1)) {
            n->SetProperty("Visibility", designer::PropertyValue(std::string("Visible")));
        }
        assert(RenderToCount(ds) > 0);
        (void)SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(500.0f, 500.0f), pal::RawMouseButton::None);

        // RubberBand started without move -> Render with empty rubberBandRect
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(900.0f, 900.0f)));
        assert(RenderToCount(ds) > 0);
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(900.0f, 900.0f), pal::RawMouseButton::Left));

        // Horizontal-only scrollbar viewport click on empty canvas
        ds.SetBounds(0.0f, 0.0f, 400.0f, 1200.0f);
        ds.Measure(core::Size(400.0f, 1200.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 400.0f, 1200.0f));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(350.0f, 900.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(350.0f, 900.0f), pal::RawMouseButton::Left));

        // Restore full viewport for stale UUID & resize edge cases
        ds.SetBounds(0.0f, 0.0f, 1200.0f, 1200.0f);
        ds.Measure(core::Size(1200.0f, 1200.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 1200.0f, 1200.0f));

        // Stale UUID resize (exercises !node branches on Pressed/Moved/Released)
        ds.GetSelectionModel().SetSelection("stale-uuid-w4");
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(660.0f, 430.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(680.0f, 450.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(680.0f, 450.0f), pal::RawMouseButton::Left));

        // Resize 10x10 widget inward (clamped back to 10x10 -> unchanged width & height)
        ds.SetNodeBounds(b1, core::Rect(100.0f, 100.0f, 10.0f, 10.0f));
        ds.GetSelectionModel().SetSelection(b1);
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(110.0f, 110.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(102.0f, 102.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(102.0f, 102.0f), pal::RawMouseButton::Left));

        // Resize without historyManager when AutoSize is false
        ds.SetHistoryManager(nullptr);
        if (auto* const n = doc.FindByUuid(b1)) {
            n->SetProperty("AutoSize", designer::PropertyValue(false));
        }
        ds.SetNodeBounds(b1, core::Rect(100.0f, 100.0f, 80.0f, 40.0f));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(180.0f, 140.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(200.0f, 160.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(200.0f, 160.0f), pal::RawMouseButton::Left));
        ds.SetHistoryManager(&hist);

        // Ultra-tiny viewport (travel <= 0) for ScrollH / ScrollV drag guards
        ds.SetBounds(0.0f, 0.0f, 30.0f, 30.0f);
        ds.Measure(core::Size(30.0f, 30.0f));
        ds.Arrange(core::Rect(0.0f, 0.0f, 30.0f, 30.0f));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(5.0f, 23.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(15.0f, 23.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(15.0f, 23.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerPressed, core::Point(23.0f, 5.0f)));
        assert(SendPointer(ds, input::StandardEvents::PointerMoved, core::Point(23.0f, 15.0f), pal::RawMouseButton::Left));
        assert(SendPointer(ds, input::StandardEvents::PointerReleased, core::Point(23.0f, 15.0f), pal::RawMouseButton::Left));

        std::error_code rmEc;
        [[maybe_unused]] const bool removed = compat::filesystem::remove(bmpPath, rmEc);
    }

    // --- 10. InspectorPanel FormatValueString enum & FontWeight value branches ---
    {
        designer::FormDocumentNode enumDoc;
        auto enumRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "enumRoot");
        auto enumBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumBtn");
        auto enumStack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "enumStack");
        const std::string enumBtnUuid = enumBtn->GetUuid();
        const std::string enumStackUuid = enumStack->GetUuid();
        [[maybe_unused]] const auto rEnumBtn = enumRoot->AddChild(std::move(enumBtn));
        [[maybe_unused]] const auto rEnumStack = enumRoot->AddChild(std::move(enumStack));
        assert(rEnumBtn.has_value() && rEnumStack.has_value());
        enumDoc.SetRoot(std::move(enumRoot));

        designer::CommandHistoryManager enumHist;
        surface::SelectionModel enumSm;
        inspector::InspectorPanel enumIp(&enumDoc, &enumHist, &enumSm);
        enumIp.SetBounds(0.0f, 0.0f, 320.0f, 720.0f);
        enumIp.Measure(core::Size(320.0f, 720.0f));
        enumIp.Arrange(core::Rect(0.0f, 0.0f, 320.0f, 720.0f));

        auto* const mBtn = enumDoc.FindByUuid(enumBtnUuid);
        auto* const mStack = enumDoc.FindByUuid(enumStackUuid);
        assert(mBtn != nullptr && mStack != nullptr);

        enumSm.SetSelection(enumBtnUuid);
        const std::array<cppui::layout::Visibility, 3> visVals = {{
            cppui::layout::Visibility::Visible,
            cppui::layout::Visibility::Hidden,
            cppui::layout::Visibility::Collapsed
        }};
        for (const auto v : visVals) {
            mBtn->SetProperty("Visibility", designer::PropertyValue(v));
            enumIp.SetFilterText("Visibility");
            assert(!enumIp.GetInspectedProperties().empty());
            assert(RenderToCount(enumIp) > 0);
        }

        const std::array<cppui::layout::HorizontalAlignment, 4> hVals = {{
            cppui::layout::HorizontalAlignment::Left,
            cppui::layout::HorizontalAlignment::Center,
            cppui::layout::HorizontalAlignment::Right,
            cppui::layout::HorizontalAlignment::Stretch
        }};
        for (const auto h : hVals) {
            mBtn->SetProperty("HorizontalAlignment", designer::PropertyValue(h));
            enumIp.SetFilterText("HorizontalAlignment");
            assert(!enumIp.GetInspectedProperties().empty());
            assert(RenderToCount(enumIp) > 0);
        }

        const std::array<cppui::layout::VerticalAlignment, 4> vVals = {{
            cppui::layout::VerticalAlignment::Top,
            cppui::layout::VerticalAlignment::Center,
            cppui::layout::VerticalAlignment::Bottom,
            cppui::layout::VerticalAlignment::Stretch
        }};
        for (const auto va : vVals) {
            mBtn->SetProperty("VerticalAlignment", designer::PropertyValue(va));
            enumIp.SetFilterText("VerticalAlignment");
            assert(!enumIp.GetInspectedProperties().empty());
            assert(RenderToCount(enumIp) > 0);
        }

        const std::array<std::int32_t, 12> fwVals = {{
            100, 200, 300, 350, 400, 500, 600, 700, 800, 900, 950, 450
        }};
        enumIp.SetFilterText("FontWeight");
        for (const std::int32_t fw : fwVals) {
            mBtn->SetProperty("FontWeight", designer::PropertyValue(fw));
            assert(RenderToCount(enumIp) > 0);
            mBtn->SetProperty("FontWeight", designer::PropertyValue(static_cast<double>(fw)));
            assert(RenderToCount(enumIp) > 0);
        }

        enumSm.SetSelection(enumStackUuid);
        enumIp.SetFilterText("Orientation");
        for (const auto o : { cppui::layout::Orientation::Horizontal, cppui::layout::Orientation::Vertical }) {
            mStack->SetProperty("Orientation", designer::PropertyValue(o));
            assert(!enumIp.GetInspectedProperties().empty());
            assert(RenderToCount(enumIp) > 0);
        }
    }

    // --- 11. InspectorPanel wrong-type FormDocument setters, rootless fallbacks, edge clicks/keys ---
    {
        designer::FormDocumentNode rootless;
        designer::CommandHistoryManager hist;
        surface::SelectionModel sm;
        inspector::InspectorPanel rootlessIp(&rootless, &hist, &sm);
        assert(!rootlessIp.GetInspectedProperties().empty());
        assert(!rootlessIp.UnbindEvent("Load"));
        assert(!rootlessIp.ChangeProperty("Background", designer::PropertyValue(core::Color(0, 0, 0, 255))));
        assert(!rootlessIp.ChangeProperty("Padding", designer::PropertyValue(core::Thickness(4.0f))));

        designer::FormDocumentNode doc = BuildRichFormDocument();
        inspector::InspectorPanel ip(&doc, &hist, &sm);
        ip.SetBounds(0.0f, 0.0f, 320.0f, 720.0f);
        ip.Measure(core::Size(320.0f, 720.0f));
        ip.Arrange(core::Rect(0.0f, 0.0f, 320.0f, 720.0f));

        // Wrong-type ChangeProperty calls on FormDocument root settings
        sm.ClearSelection();
        const designer::PropertyValue wrongInt(std::int32_t(123));
        const designer::PropertyValue wrongStr(std::string("not-a-bool"));
        assert(!ip.ChangeProperty("DocumentKind", wrongInt));
        assert(!ip.ChangeProperty("ResultType", wrongInt));
        assert(!ip.ChangeProperty("ClassName", wrongInt));
        assert(!ip.ChangeProperty("TargetNamespace", wrongInt));
        assert(!ip.ChangeProperty("Title", wrongInt));
        assert(!ip.ChangeProperty("DefaultTheme", wrongInt));
        assert(!ip.ChangeProperty("UseMvvm", wrongInt));
        assert(!ip.ChangeProperty("UseIoC", wrongInt));
        assert(!ip.ChangeProperty("StartPosition", wrongInt));
        assert(!ip.ChangeProperty("WindowState", wrongInt));
        assert(!ip.ChangeProperty("Topmost", wrongStr));
        assert(!ip.ChangeProperty("ShowInTaskbar", wrongStr));
        assert(!ip.ChangeProperty("AutoSize", wrongStr));
        assert(!ip.ChangeProperty("AutoSizeMode", wrongInt));

        // Multi-selection with DisplayName == primary->GetName()
        const auto* const btn = doc.FindByName("submitBtn");
        const auto* const tb = doc.FindByName("inputBox");
        assert(btn != nullptr && tb != nullptr);
        const std::string btnUuid = btn->GetUuid();
        if (auto* const mBtn = doc.FindByUuid(btnUuid)) {
            mBtn->SetProperty("DisplayName", designer::PropertyValue(std::string("submitBtn")));
        }
        sm.SetSelection(btnUuid);
        sm.AddToSelection(tb->GetUuid());
        assert(RenderToCount(ip) > 0);

        // Single selection edge clicks & unhandled keys
        sm.SetSelection(btnUuid);
        ip.SetCurrentTab(inspector::InspectorTab::Properties);
        ip.SetFilterText("FontWeight");
        const auto fwProp = ip.FindProperty("FontWeight");
        assert(fwProp.has_value() && !fwProp->enumOptions.empty());
        // Open dropdown & click top padding (relY < 0.0f inside popupRect: y = 160..162)
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 161.0f)));
        // Open dropdown & click bottom padding (selIdx >= options.size())
        const float popupBottom = 160.0f + static_cast<float>(fwProp->enumOptions.size()) * 24.0f + 4.0f;
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, 146.0f)));
        assert(SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(200.0f, popupBottom - 0.5f)));

        // Non-bool row left column click (rowRect.Contains && !valRect.Contains)
        ip.SetFilterText("Width");
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(40.0f, 146.0f));

        // Events tab bound row non-unbind click & left-column click
        ip.SetCurrentTab(inspector::InspectorTab::Events);
        assert(ip.BindEvent("Click", "OnSubmitBtnClick"));
        ip.SetFilterText("Click");
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(160.0f, 146.0f));
        (void)SendPointer(ip, input::StandardEvents::PointerPressed, core::Point(40.0f, 146.0f));

        // OnKeyDownCore with no active dropdown/edit and unhandled key
        (void)SendKey(ip, input::Key::Escape);
        (void)SendKey(ip, input::Key::Enter);
        (void)SendKey(ip, input::Key::B);
    }

    // --- 12. Wave 6 exact zero-count branch targets (DesignSurface, InspectorPanel, LiveFormRunner, PropertyEditors) ---
    {
        // DesignSurface targets
        designer::FormDocumentNode w6Doc;
        auto w6Root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "w6Root");
        w6Root->SetProperty("Width", designer::PropertyValue(800.0));
        w6Root->SetProperty("Height", designer::PropertyValue(600.0));
        w6Doc.SetRoot(std::move(w6Root));

        designer::CommandHistoryManager w6Hist;
        surface::DesignSurface w6Ds(&w6Doc, &w6Hist);
        w6Ds.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
        w6Ds.Measure(core::Size(800.0f, 600.0f));
        w6Ds.Arrange(core::Rect(0.0f, 0.0f, 800.0f, 600.0f));

        // L304: missing UUID with non-null document
        assert(w6Ds.GetNodeBounds("missing-uuid-w6").width == 100.0f);

        // L679:80, L709:68, L718:68: BMP with width>4 && height<=4, non-string PortName/DeviceName
        const compat::filesystem::path w6BmpPath = compat::filesystem::temp_directory_path() / "cppui_w6_1x1.bmp";
        {
            const std::array<std::uint8_t, 58> bmpBytes = {{
                'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
                40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0,
                0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                0, 128, 255, 0
            }};
            std::ofstream ofs(w6BmpPath, std::ios::binary);
            ofs.write(reinterpret_cast<const char*>(bmpBytes.data()), static_cast<std::streamsize>(bmpBytes.size()));
        }
        const std::string picUuid = w6Ds.AddNewWidget(designer::NodeType::PictureBox, core::Point(20.0f, 20.0f));
        const std::string spUuid = w6Ds.AddNewWidget(designer::NodeType::SerialPort, core::Point(120.0f, 20.0f));
        const std::string btUuid = w6Ds.AddNewWidget(designer::NodeType::BluetoothPort, core::Point(220.0f, 20.0f));
        w6Doc.FindByUuid(picUuid)->SetProperty("Source", designer::PropertyValue(w6BmpPath.string()));
        w6Ds.SetNodeBounds(picUuid, core::Rect(20.0f, 20.0f, 50.0f, 2.0f));
        w6Doc.FindByUuid(spUuid)->SetProperty("PortName", designer::PropertyValue(std::int32_t(123)));
        w6Doc.FindByUuid(btUuid)->SetProperty("DeviceName", designer::PropertyValue(std::int32_t(123)));
        assert(RenderToCount(w6Ds) > 0);
        std::error_code w6RmEc;
        [[maybe_unused]] const bool w6Removed = compat::filesystem::remove(w6BmpPath, w6RmEc);

        // L197-200: SyncBoundsFromDocument with non-double layout properties
        const std::string bUuid = w6Ds.AddNewWidget(designer::NodeType::Button, core::Point(100.0f, 100.0f));
        auto* const bNode = w6Doc.FindByUuid(bUuid);
        assert(bNode != nullptr);
        bNode->SetAttachedProperty("Canvas.Left", designer::PropertyValue(std::int32_t(1)));
        bNode->SetAttachedProperty("Canvas.Top", designer::PropertyValue(std::int32_t(1)));
        bNode->SetProperty("Width", designer::PropertyValue(std::int32_t(1)));
        bNode->SetProperty("Height", designer::PropertyValue(std::int32_t(1)));
        (void)w6Ds.AddNewWidget(designer::NodeType::Button, core::Point(300.0f, 100.0f));
        assert(w6Ds.Undo());
        assert(w6Ds.Redo());

        // L1155 (width unchanged, height changed; zero delta) & L1189 (hadAutoSize with null historyManager)
        w6Ds.SetNodeBounds(bUuid, core::Rect(100.0f, 100.0f, 80.0f, 40.0f));
        w6Ds.GetSelectionModel().SetSelection(bUuid);
        assert(SendPointer(w6Ds, input::StandardEvents::PointerPressed, core::Point(140.0f, 140.0f)));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerMoved, core::Point(140.0f, 160.0f), pal::RawMouseButton::Left));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerReleased, core::Point(140.0f, 160.0f), pal::RawMouseButton::Left));

        assert(SendPointer(w6Ds, input::StandardEvents::PointerPressed, core::Point(180.0f, 160.0f)));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerMoved, core::Point(180.0f, 160.0f), pal::RawMouseButton::Left));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerReleased, core::Point(180.0f, 160.0f), pal::RawMouseButton::Left));

        bNode->SetProperty("AutoSize", designer::PropertyValue(true));
        w6Ds.SetHistoryManager(nullptr);
        assert(SendPointer(w6Ds, input::StandardEvents::PointerPressed, core::Point(180.0f, 160.0f)));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerMoved, core::Point(200.0f, 180.0f), pal::RawMouseButton::Left));
        assert(SendPointer(w6Ds, input::StandardEvents::PointerReleased, core::Point(200.0f, 180.0f), pal::RawMouseButton::Left));
        w6Ds.SetHistoryManager(&w6Hist);

        // InspectorPanel targets
        surface::SelectionModel w6Sm;
        inspector::InspectorPanel w6Ip(&w6Doc, &w6Hist, &w6Sm);
        w6Ip.SetBounds(0.0f, 0.0f, 310.0f, 720.0f);
        w6Ip.Measure(core::Size(310.0f, 720.0f));
        w6Ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));
        w6Sm.ClearSelection();
        assert(w6Ip.ChangeProperty("DocumentKind", designer::PropertyValue(std::string("Form"))));

        // L897: DisplayName differs from GetName(), then set Name back to GetName()
        bNode->SetProperty("DisplayName", designer::PropertyValue(std::string("Fancy Label")));
        w6Sm.SetSelection(bUuid);
        assert(w6Ip.ChangeProperty("Name", designer::PropertyValue(bNode->GetName())));

        // L1228, L1239, L1271: scrolled Events tab header/rows off top & tiny scrollTrackH <= 20
        w6Ip.SetBounds(0.0f, 0.0f, 310.0f, 140.0f);
        w6Ip.Measure(core::Size(310.0f, 140.0f));
        w6Ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 140.0f));
        w6Ip.SetCurrentTab(inspector::InspectorTab::Events);
        for (std::int32_t i = 0; i < 4; ++i) {
            (void)SendPointer(w6Ip, input::StandardEvents::PointerWheel, core::Point(100.0f, 120.0f), pal::RawMouseButton::None, pal::KeyModifiers::None, 0, -120);
        }
        assert(RenderToCount(w6Ip) > 0);

        w6Ip.SetBounds(0.0f, 0.0f, 310.0f, 115.0f);
        w6Ip.Measure(core::Size(310.0f, 115.0f));
        w6Ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 115.0f));
        w6Ip.SetCurrentTab(inspector::InspectorTab::Properties);
        assert(RenderToCount(w6Ip) > 0);

        // L1509:59: PictureBox with non-string Source click
        w6Ip.SetBounds(0.0f, 0.0f, 310.0f, 720.0f);
        w6Ip.Measure(core::Size(310.0f, 720.0f));
        w6Ip.Arrange(core::Rect(0.0f, 0.0f, 310.0f, 720.0f));
        w6Doc.FindByUuid(picUuid)->SetProperty("Source", designer::PropertyValue(std::int32_t(123)));
        w6Sm.SetSelection(picUuid);
        w6Ip.SetFilterText("Source");
        (void)SendPointer(w6Ip, input::StandardEvents::PointerPressed, core::Point(180.0f, 146.0f));

        // L407: Measure(0, 720) and Measure(inf, 720) on fresh InspectorPanel without SetWidth
        inspector::InspectorPanel freshIp(&w6Doc, &w6Hist, &w6Sm);
        freshIp.Measure(core::Size(0.0f, 720.0f));
        freshIp.Measure(core::Size(std::numeric_limits<float>::infinity(), 720.0f));

        // LiveFormRunner::CreatePage targets (L499, L501, L504, L505, L72)
        designer::FormDocumentNode rootlessPageDoc;
        assert(preview::LiveFormRunner::CreatePage(rootlessPageDoc) != nullptr);

        designer::FormDocumentNode pageDoc;
        auto pageRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "pRoot");
        pageRoot->SetProperty("Background", designer::PropertyValue(core::Color(10, 20, 30, 255)));
        pageRoot->SetProperty("Padding", designer::PropertyValue(core::Thickness(8.0f)));
        pageDoc.SetRoot(std::move(pageRoot));
        assert(preview::LiveFormRunner::CreatePage(pageDoc) != nullptr);

        pageDoc.GetRoot()->SetProperty("Background", designer::PropertyValue(std::string("not-a-color")));
        pageDoc.GetRoot()->SetProperty("Padding", designer::PropertyValue(std::int32_t(5)));
        assert(preview::LiveFormRunner::CreatePage(pageDoc) != nullptr);

        // PropertyEditors targets (L339, L413)
        assert(!inspector::PropertyEditorModel::ParseNumber("99999999999999999999999999999", true).has_value());
        assert(inspector::PropertyEditorModel::ParseColor("#11223344").has_value());
        assert(inspector::PropertyEditorModel::ParseColor("#1234").has_value());
        assert(inspector::PropertyEditorModel::ParseColor("#123").has_value());
    }

    compat::println("  [PASS] Wave 4 branch completions complete.");
}

} // anonymous namespace

int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    compat::println("=== Running CPPUI Designer UI Coverage Test Suite ===");

    TestAdornerOverlayRendering();
    TestPropertyEditorsAndValidators();
    TestLiveFormRunnerAllWidgets();
    TestLiveCodePreviewPanel();
    TestCodePreviewWindow();
    TestInspectorPanelCoverage();
    TestDesignSurfaceCoverage();
    TestUiBranchCompletions();
    TestWave4BranchCompletions();

    compat::println("=== All Designer UI Coverage Tests Passed! ===");
    return 0;
}
