// filepath: src/designer/codegen/FormClassEmitter.cpp
/**
 * @file FormClassEmitter.cpp
 * @brief Implementation of FormClassEmitter generating designer-managed partial headers
 *        and user code-behind header/source templates.
 *        表單 Partial Class / Code-Behind 發射器實作。
 */

#include "ui/designer/codegen/FormClassEmitter.hpp"
#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include "ui/text/Font.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include <vector>

namespace cppui {
namespace designer {
namespace codegen {

namespace {

static auto formatFloat(const double val) -> std::string {
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), "%.4g", val);
    std::string s = buf;
    if (s.find('.') == std::string::npos && s.find('e') == std::string::npos) {
        s += ".0";
    }
    s += "f";
    return s;
}

static auto escapeString(const compat::string_view str) -> std::string {
    std::string res;
    res.reserve(str.size() + 2);
    for (const char c : str) {
        if (c == '"') res += "\\\"";
        else if (c == '\\') res += "\\\\";
        else if (c == '\n') res += "\\n";
        else if (c == '\r') res += "\\r";
        else if (c == '\t') res += "\\t";
        else res += c;
    }
    return res;
}

static auto formatPropertyValue(const PropertyValue& val) -> std::string {
    if (val.Is<bool>()) {
        return val.Get<bool>().value() ? "true" : "false";
    }
    if (val.Is<std::int32_t>()) {
        return std::to_string(val.Get<std::int32_t>().value());
    }
    if (val.Is<std::int64_t>()) {
        return std::to_string(val.Get<std::int64_t>().value()) + "LL";
    }
    if (val.Is<double>()) {
        return formatFloat(val.Get<double>().value());
    }
    if (val.Is<std::string>()) {
        return "\"" + escapeString(val.Get<std::string>().value()) + "\"";
    }
    if (val.Is<core::Point>()) {
        const auto pt = val.Get<core::Point>().value();
        return "cppui::core::Point(" + formatFloat(pt.x) + ", " + formatFloat(pt.y) + ")";
    }
    if (val.Is<core::Size>()) {
        const auto sz = val.Get<core::Size>().value();
        return "cppui::core::Size(" + formatFloat(sz.width) + ", " + formatFloat(sz.height) + ")";
    }
    if (val.Is<core::Rect>()) {
        const auto rc = val.Get<core::Rect>().value();
        return "cppui::core::Rect(" + formatFloat(rc.x) + ", " + formatFloat(rc.y) + ", " +
               formatFloat(rc.width) + ", " + formatFloat(rc.height) + ")";
    }
    if (val.Is<core::Thickness>()) {
        const auto th = val.Get<core::Thickness>().value();
        return "cppui::core::Thickness(" + formatFloat(th.left) + ", " + formatFloat(th.top) + ", " +
               formatFloat(th.right) + ", " + formatFloat(th.bottom) + ")";
    }
    if (val.Is<layout::HorizontalAlignment>()) {
        switch (val.Get<layout::HorizontalAlignment>().value()) {
            case layout::HorizontalAlignment::Left:    return "cppui::layout::HorizontalAlignment::Left";
            case layout::HorizontalAlignment::Center:  return "cppui::layout::HorizontalAlignment::Center";
            case layout::HorizontalAlignment::Right:   return "cppui::layout::HorizontalAlignment::Right";
            case layout::HorizontalAlignment::Stretch: return "cppui::layout::HorizontalAlignment::Stretch";
        }
    }
    if (val.Is<layout::VerticalAlignment>()) {
        switch (val.Get<layout::VerticalAlignment>().value()) {
            case layout::VerticalAlignment::Top:     return "cppui::layout::VerticalAlignment::Top";
            case layout::VerticalAlignment::Center:  return "cppui::layout::VerticalAlignment::Center";
            case layout::VerticalAlignment::Bottom:  return "cppui::layout::VerticalAlignment::Bottom";
            case layout::VerticalAlignment::Stretch: return "cppui::layout::VerticalAlignment::Stretch";
        }
    }
    if (val.Is<layout::Orientation>()) {
        switch (val.Get<layout::Orientation>().value()) {
            case layout::Orientation::Horizontal: return "cppui::layout::Orientation::Horizontal";
            case layout::Orientation::Vertical:   return "cppui::layout::Orientation::Vertical";
        }
    }
    if (val.Is<layout::Visibility>()) {
        switch (val.Get<layout::Visibility>().value()) {
            case layout::Visibility::Visible:   return "cppui::layout::Visibility::Visible";
            case layout::Visibility::Hidden:    return "cppui::layout::Visibility::Hidden";
            case layout::Visibility::Collapsed: return "cppui::layout::Visibility::Collapsed";
        }
    }
    if (val.Is<core::Color>()) {
        const auto c = val.Get<core::Color>().value();
        return "cppui::core::Color(" + std::to_string(c.r) + ", " + std::to_string(c.g) + ", " +
               std::to_string(c.b) + ", " + std::to_string(c.a) + ")";
    }
    if (val.Is<BrushDescriptor>()) {
        const auto brush = val.Get<BrushDescriptor>().value();
        const auto c = brush.color;
        return "cppui::core::Color(" + std::to_string(c.r) + ", " + std::to_string(c.g) + ", " +
               std::to_string(c.b) + ", " + std::to_string(c.a) + ")";
    }
    if (val.Is<ThemeTokenRef>()) {
        const auto token = val.Get<ThemeTokenRef>().value();
        return "cppui::theme::Tokens::" + token.tokenName;
    }
    return "\"\"";
}

static auto formatFontWeightInt(const std::int32_t w) -> std::string {
    switch (w) {
        case 100: return "cppui::text::FontWeight::Thin";
        case 200: return "cppui::text::FontWeight::ExtraLight";
        case 300: return "cppui::text::FontWeight::Light";
        case 350: return "cppui::text::FontWeight::SemiLight";
        case 400: return "cppui::text::FontWeight::Normal";
        case 500: return "cppui::text::FontWeight::Medium";
        case 600: return "cppui::text::FontWeight::SemiBold";
        case 700: return "cppui::text::FontWeight::Bold";
        case 800: return "cppui::text::FontWeight::ExtraBold";
        case 900: return "cppui::text::FontWeight::Black";
        case 950: return "cppui::text::FontWeight::ExtraBlack";
        default:  return "static_cast<cppui::text::FontWeight>(" + std::to_string(w) + ")";
    }
}

static auto formatPropertyForEmit(const std::string& propName, const PropertyValue& val) -> std::string {
    if (propName == "FontWeight") {
        if (val.Is<std::int32_t>()) {
            return formatFontWeightInt(val.Get<std::int32_t>().value());
        }
        if (val.Is<std::int64_t>()) {
            return formatFontWeightInt(static_cast<std::int32_t>(val.Get<std::int64_t>().value()));
        }
        if (val.Is<double>()) {
            return formatFontWeightInt(static_cast<std::int32_t>(std::llround(val.Get<double>().value())));
        }
        if (val.Is<std::string>()) {
            const std::string s = val.Get<std::string>().value();
            if (s == "Thin") return "cppui::text::FontWeight::Thin";
            if (s == "ExtraLight") return "cppui::text::FontWeight::ExtraLight";
            if (s == "Light") return "cppui::text::FontWeight::Light";
            if (s == "SemiLight") return "cppui::text::FontWeight::SemiLight";
            if (s == "Medium") return "cppui::text::FontWeight::Medium";
            if (s == "SemiBold") return "cppui::text::FontWeight::SemiBold";
            if (s == "Bold") return "cppui::text::FontWeight::Bold";
            if (s == "ExtraBold") return "cppui::text::FontWeight::ExtraBold";
            if (s == "Black") return "cppui::text::FontWeight::Black";
            if (s == "ExtraBlack") return "cppui::text::FontWeight::ExtraBlack";
            return "cppui::text::FontWeight::Normal";
        }
    }
    if (propName == "Visibility" && val.Is<std::string>()) {
        const std::string s = val.Get<std::string>().value();
        if (s == "Collapsed") return "cppui::layout::Visibility::Collapsed";
        if (s == "Hidden") return "cppui::layout::Visibility::Hidden";
        return "cppui::layout::Visibility::Visible";
    }
    if (propName == "HorizontalAlignment" && val.Is<std::string>()) {
        const std::string s = val.Get<std::string>().value();
        if (s == "Center") return "cppui::layout::HorizontalAlignment::Center";
        if (s == "Right") return "cppui::layout::HorizontalAlignment::Right";
        if (s == "Stretch") return "cppui::layout::HorizontalAlignment::Stretch";
        return "cppui::layout::HorizontalAlignment::Left";
    }
    if (propName == "VerticalAlignment" && val.Is<std::string>()) {
        const std::string s = val.Get<std::string>().value();
        if (s == "Center") return "cppui::layout::VerticalAlignment::Center";
        if (s == "Bottom") return "cppui::layout::VerticalAlignment::Bottom";
        if (s == "Stretch") return "cppui::layout::VerticalAlignment::Stretch";
        return "cppui::layout::VerticalAlignment::Top";
    }
    if (propName == "Orientation" && val.Is<std::string>()) {
        const std::string s = val.Get<std::string>().value();
        if (s == "Horizontal") return "cppui::layout::Orientation::Horizontal";
        return "cppui::layout::Orientation::Vertical";
    }
    return formatPropertyValue(val);
}

struct NodeCollectInfo {
    const WidgetNode* node = nullptr;
    std::string varName;
    std::string memberName;
    bool isMember = false;
};

struct EventEmitSpec {
    std::string paramsDecl;
    std::string unusedSuppress;
    std::string forwardArgs;
    std::string registrationMethod;
    bool bindOnFormThis = false;
    bool isFormVirtualHook = false;
    std::string formBaseHookName;
    bool skipEmit = false;
};

static auto isNonVisualNodeType(const NodeType type) noexcept -> bool {
    return type == NodeType::Timer ||
           type == NodeType::SerialPort ||
           type == NodeType::BluetoothPort ||
           type == NodeType::OpenFileDialog ||
           type == NodeType::SaveFileDialog ||
           type == NodeType::MessageBox;
}

static auto resolveNodeDisplayLabel(const WidgetNode* const node) -> std::string {
    if (!node) {
        return "";
    }
    if (const auto disp = node->GetProperty("DisplayName");
        disp.has_value() && disp->Is<std::string>() && !disp->Get<std::string>().value().empty()) {
        return disp->Get<std::string>().value();
    }
    return node->GetName();
}

static auto resolveEventEmitSpec(
    const NodeType nodeType,
    const bool isRootNode,
    const compat::string_view eventName
) -> EventEmitSpec {
    if (eventName == "Command") {
        EventEmitSpec spec;
        spec.skipEmit = true;
        return spec;
    }

    // FormDocument lifecycle & closing events bound on root
    // 綁定於根節點之 FormDocument 表單生命週期與關閉事件
    if (isRootNode || nodeType == NodeType::FormDocument) {
        if (eventName == "Load") {
            return { "", "", "", "", true, true, "OnLoad", false };
        }
        if (eventName == "Shown") {
            return { "", "", "", "", true, true, "OnShown", false };
        }
        if (eventName == "Activated") {
            return { "", "", "", "", true, true, "OnActivated", false };
        }
        if (eventName == "Deactivated") {
            return { "", "", "", "", true, true, "OnDeactivate", false };
        }
        if (eventName == "Closing") {
            return {
                "cppui::app::Form& sender, cppui::app::FormClosingEventArgs& e",
                "(void)sender; (void)e; ",
                "sender, e",
                "OnClosing",
                true, false, "", false
            };
        }
        if (eventName == "Closed") {
            return {
                "cppui::app::Form& sender, cppui::app::FormClosedEventArgs& e",
                "(void)sender; (void)e; ",
                "sender, e",
                "OnClosed",
                true, false, "", false
            };
        }
    }

    if (eventName == "Click") {
        if (nodeType == NodeType::Button) {
            return {
                "cppui::controls::Button& sender",
                "(void)sender; ",
                "sender",
                "OnClick",
                false, false, "", false
            };
        }
        return { "", "", "", "OnClick", false, false, "", false };
    }
    if (eventName == "TextChanged") {
        return {
            "compat::string_view text",
            "(void)text; ",
            "text",
            "OnTextChanged",
            false, false, "", false
        };
    }
    if (eventName == "CheckedChanged" || eventName == "Checked" || eventName == "Unchecked") {
        return {
            "bool isChecked",
            "(void)isChecked; ",
            "isChecked",
            "OnCheckedChanged",
            false, false, "", false
        };
    }
    if (eventName == "ValueChanged") {
        return {
            "float value",
            "(void)value; ",
            "value",
            "OnValueChanged",
            false, false, "", false
        };
    }
    if (eventName == "SelectionChanged") {
        if (nodeType == NodeType::ComboBox) {
            return {
                "cppui::controls::ComboBox& sender, std::int32_t selectedIndex",
                "(void)sender; (void)selectedIndex; ",
                "sender, selectedIndex",
                "AddSelectionChangedHandler",
                false, false, "", false
            };
        }
        return {
            "std::int32_t selectedIndex",
            "(void)selectedIndex; ",
            "selectedIndex",
            "OnSelectedIndexChanged",
            false, false, "", false
        };
    }
    if (eventName == "Sort") {
        return {
            "std::size_t columnIndex, cppui::controls::DataGridSortDirection direction",
            "(void)columnIndex; (void)direction; ",
            "columnIndex, direction",
            "OnSort",
            false, false, "", false
        };
    }
    if (eventName == "SelectedItemChanged") {
        return {
            "cppui::controls::TreeViewItem* selectedItem",
            "(void)selectedItem; ",
            "selectedItem",
            "OnSelectedItemChanged",
            false, false, "", false
        };
    }
    if (eventName == "Tick") {
        return {
            "cppui::app::Timer& sender",
            "(void)sender; ",
            "sender",
            "OnTick",
            false, false, "", false
        };
    }
    if (eventName == "DataReceived") {
        return {
            "const std::vector<std::uint8_t>& data",
            "(void)data; ",
            "data",
            "OnDataReceived",
            false, false, "", false
        };
    }
    if (eventName == "ErrorReceived") {
        return {
            "const cppui::io::IoError& error",
            "(void)error; ",
            "error",
            "OnErrorReceived",
            false, false, "", false
        };
    }
    if (eventName == "ConnectionChanged") {
        return {
            "bool connected",
            "(void)connected; ",
            "connected",
            "OnConnectionChanged",
            false, false, "", false
        };
    }
    if (eventName == "PointerPressed" || eventName == "PointerReleased" || eventName == "PointerMoved") {
        return {
            "cppui::input::PointerEventArgs& e",
            "(void)e; ",
            "e",
            "On" + std::string(eventName),
            false, false, "", false
        };
    }
    if (eventName == "KeyDown" || eventName == "KeyUp") {
        return {
            "cppui::input::KeyEventArgs& e",
            "(void)e; ",
            "e",
            "On" + std::string(eventName),
            false, false, "", false
        };
    }
    if (eventName == "GotFocus" || eventName == "LostFocus") {
        return {
            "cppui::input::FocusEventArgs& e",
            "(void)e; ",
            "e",
            "On" + std::string(eventName),
            false, false, "", false
        };
    }

    return { "", "", "", "On" + std::string(eventName), false, false, "", false };
}

static auto collectNodes(
    const WidgetNode* const node,
    std::size_t& autoIndex,
    const CodegenOptions& options,
    std::vector<NodeCollectInfo>& outList
) -> void {
    if (!node) return;

    NodeCollectInfo info;
    info.node = node;
    const std::string& rawName = node->GetName();

    if (!rawName.empty()) {
        info.isMember = true;
        info.memberName = FormatIdentifier(rawName, options.memberNaming);
        info.varName = info.memberName;
    } else {
        info.isMember = false;
        info.varName = "elem" + std::to_string(++autoIndex);
    }

    outList.push_back(info);

    for (std::size_t i = 0; i < node->GetChildCount(); ++i) {
        collectNodes(node->GetChild(i), autoIndex, options, outList);
    }
}

} // anonymous namespace

struct FormClassEmitter::Impl {
    static auto emitDesignerHeaderInternal(
        const FormDocumentNode& document,
        const CodegenOptions& options,
        SourceMap* const outSourceMap
    ) -> std::string {
        std::ostringstream ss;
        const auto& settings = document.GetSettings();
        const bool isPageDoc = (settings.documentKind == DocumentKind::Page);
        std::string defaultBaseClass = "cppui::app::Form";
        if (isPageDoc) {
            const std::string rt = settings.resultType.empty() ? std::string("void") : settings.resultType;
            defaultBaseClass = "cppui::app::TypedPage<" + rt + ">";
        }
        const std::string baseClass = options.customBaseClass.empty() ? defaultBaseClass : options.customBaseClass;
        const std::string className = options.formClassName.empty() ? "MainForm" : options.formClassName;
        const std::string designerClassName = className + "_Designer";

        // Collect all AST nodes in pre-order / 收集所有節點
        std::size_t autoIndex = 0;
        std::vector<NodeCollectInfo> collected;
        const WidgetNode* const root = document.GetRoot();
        if (root) {
            collectNodes(root, autoIndex, options, collected);
        }

        // Collect required control headers and event bindings / 收集需要 include 的標頭檔與事件列表
        struct CollectedEventItem {
            NodeType ownerType;
            bool isRoot = false;
            EventBindingDescriptor ev;
        };
        std::set<std::string> controlHeaders;
        std::vector<CollectedEventItem> allEventBindings;

        for (const auto& item : collected) {
            const NodeType type = item.node->GetType();
            switch (type) {
                case NodeType::Canvas:                 controlHeaders.insert("ui/layout/Canvas.hpp"); break;
                case NodeType::StackPanel:             controlHeaders.insert("ui/layout/StackPanel.hpp"); break;
                case NodeType::VirtualizingStackPanel: controlHeaders.insert("ui/layout/VirtualizingStackPanel.hpp"); break;
                case NodeType::Grid:                   controlHeaders.insert("ui/layout/Grid.hpp"); break;
                case NodeType::Border:                 controlHeaders.insert("ui/layout/Border.hpp"); break;
                case NodeType::ContentControl:         controlHeaders.insert("ui/controls/ContentControl.hpp"); break;
                case NodeType::ScrollViewer:           controlHeaders.insert("ui/controls/ScrollViewer.hpp"); break;
                case NodeType::Popup:                  controlHeaders.insert("ui/controls/Popup.hpp"); break;
                case NodeType::TreeView:               controlHeaders.insert("ui/controls/TreeView.hpp"); break;
                case NodeType::ContextMenu:            controlHeaders.insert("ui/controls/ContextMenu.hpp"); break;
                case NodeType::MenuItem:               controlHeaders.insert("ui/controls/MenuItem.hpp"); break;
                case NodeType::Button:                 controlHeaders.insert("ui/controls/Button.hpp"); break;
                case NodeType::CheckBox:               controlHeaders.insert("ui/controls/CheckBox.hpp"); break;
                case NodeType::ComboBox:               controlHeaders.insert("ui/controls/ComboBox.hpp"); break;
                case NodeType::DataGrid:               controlHeaders.insert("ui/controls/DataGrid.hpp"); break;
                case NodeType::Label:                  controlHeaders.insert("ui/controls/Label.hpp"); break;
                case NodeType::ListBox:                controlHeaders.insert("ui/controls/ListBox.hpp"); break;
                case NodeType::PictureBox:             controlHeaders.insert("ui/controls/PictureBox.hpp"); break;
                case NodeType::ProgressBar:            controlHeaders.insert("ui/controls/ProgressBar.hpp"); break;
                case NodeType::RadioButton:            controlHeaders.insert("ui/controls/RadioButton.hpp"); break;
                case NodeType::Separator:              controlHeaders.insert("ui/controls/Separator.hpp"); break;
                case NodeType::Slider:                 controlHeaders.insert("ui/controls/Slider.hpp"); break;
                case NodeType::TextBlock:              controlHeaders.insert("ui/controls/TextBlock.hpp"); break;
                case NodeType::TextBox:                controlHeaders.insert("ui/controls/TextBox.hpp"); break;
                case NodeType::Timer:                  controlHeaders.insert("ui/app/Timer.hpp"); break;
                case NodeType::SerialPort:             controlHeaders.insert("ui/io/SerialPort.hpp"); break;
                case NodeType::BluetoothPort:          controlHeaders.insert("ui/io/BluetoothPort.hpp"); break;
                case NodeType::OpenFileDialog:         controlHeaders.insert("ui/dialogs/OpenFileDialog.hpp"); break;
                case NodeType::SaveFileDialog:         controlHeaders.insert("ui/dialogs/SaveFileDialog.hpp"); break;
                default: break;
            }

            const bool isRootItem = (item.node == root);
            for (const auto& ev : item.node->GetEventBindings()) {
                allEventBindings.push_back({ type, isRootItem, ev });
            }
        }

        // Emit header preamble / 發射標頭頂部
        ss << "/**\n"
           << " * @file " << className << ".designer.hpp\n"
           << " * @brief DO NOT EDIT: Automatically generated by CPPUI Visual Form Designer.\n"
           << " */\n\n"
           << "#pragma once\n\n"
           << "#include <cstddef>\n"
           << "#include <cstdint>\n"
           << "#include <memory>\n"
           << "#include <string>\n"
           << "#include <vector>\n"
           << "#include \"compat/Compat.hpp\"\n"
           << (isPageDoc ? "#include \"ui/app/Page.hpp\"\n" : "#include \"ui/app/Form.hpp\"\n")
           << "#include \"ui/input/PointerEventArgs.hpp\"\n"
           << "#include \"ui/input/KeyEventArgs.hpp\"\n"
           << "#include \"ui/input/FocusEventArgs.hpp\"\n"
           << "#include \"ui/text/Font.hpp\"\n";

        for (const auto& h : controlHeaders) {
            ss << "#include \"" << h << "\"\n";
        }
        ss << "\n";

        if (!options.rootNamespace.empty()) {
            ss << "namespace " << options.rootNamespace << " {\n\n";
        }

        ss << "/// <summary>\n"
           << "/// " << designerClassName << " 設計器基底類別。\n"
           << "/// 負責定義所有表單視覺元件指標、初始化階層與提供虛擬事件常式宣告。\n"
           << "/// </summary>\n"
           << "class " << designerClassName << " : public " << baseClass << " {\n"
           << "public:\n"
           << "    " << designerClassName << "();\n"
           << "    virtual ~" << designerClassName << "() = default;\n\n"
           << "protected:\n"
           << "    // =========================================================================\n"
           << "    // 控制項成員指標 (Control Members)\n"
           << "    // =========================================================================\n";

        std::size_t currentLine = 35; // Approximate line number estimate / 大約行數估算

        // Emit member pointers / 發射成員指標
        for (const auto& item : collected) {
            if (item.node->GetType() == NodeType::MessageBox) {
                continue;
            }
            if (item.isMember) {
                const std::string cppType = GetWidgetCppType(item.node->GetType());
                ss << "    std::shared_ptr<" << cppType << "> " << item.memberName << ";\n";

                if (outSourceMap) {
                    SymbolInfo sym;
                    sym.nodeUuid = item.node->GetUuid();
                    sym.nodeType = item.node->GetType();
                    sym.memberName = item.memberName;
                    sym.variableName = item.varName;
                    sym.typeName = cppType;
                    sym.spanInDesignerHpp.startLine = currentLine;
                    sym.spanInDesignerHpp.endLine = currentLine;
                    outSourceMap->RegisterSymbol(sym);
                }
                currentLine++;
            }
        }

        ss << "\n"
           << "    // =========================================================================\n"
           << "    // 視覺元件樹初始化 (InitializeComponent)\n"
           << "    // =========================================================================\n"
           << "    void InitializeComponent();\n\n"
           << "    // =========================================================================\n"
           << "    // 虛擬事件處理常式 (Virtual Event Stubs)\n"
           << "    // =========================================================================\n";

        for (const auto& item : allEventBindings) {
            const auto spec = resolveEventEmitSpec(item.ownerType, item.isRoot, item.ev.eventName);
            if (spec.skipEmit) {
                continue;
            }
            ss << "    virtual void " << item.ev.handlerName << "(" << spec.paramsDecl << ") { "
               << spec.unusedSuppress << "}\n";
            if (spec.isFormVirtualHook) {
                ss << "    void " << spec.formBaseHookName << "() override { "
                   << "cppui::app::Form::" << spec.formBaseHookName << "(); "
                   << item.ev.handlerName << "(); }\n";
            }
        }

        ss << "};\n\n";

        // Emit inline constructor and InitializeComponent / 發射建構子與 InitializeComponent inline 實作
        ss << "inline " << designerClassName << "::" << designerClassName << "() {\n"
           << "    // 呼叫 InitializeComponent 建立元件樹\n"
           << "}\n\n";

        ss << "inline void " << designerClassName << "::InitializeComponent() {\n";

        // Configure form or page settings / 設定表單或頁面基本屬性
        ss << "    SetTitle(\"" << escapeString(settings.title) << "\");\n";
        if (isPageDoc) {
            ss << "    SetPreferredSize("
               << formatFloat(static_cast<double>(settings.initialSize.width)) << ", "
               << formatFloat(static_cast<double>(settings.initialSize.height)) << ");\n";
        } else {
            ss << "    SetFormSize(" << static_cast<std::uint32_t>(settings.initialSize.width) << ", "
               << static_cast<std::uint32_t>(settings.initialSize.height) << ");\n";

            if (settings.autoSize) {
                ss << "    SetAutoSize(true);\n";
                if (settings.autoSizeMode == "GrowOnly") {
                    ss << "    SetAutoSizeMode(cppui::app::AutoSizeMode::GrowOnly);\n";
                }
            }
        }
        ss << "\n";

        // 1. Instantiate all widget nodes / 建立所有節點實例
        for (const auto& item : collected) {
            if (item.node->GetType() == NodeType::MessageBox) {
                continue;
            }
            const std::string cppType = GetWidgetCppType(item.node->GetType());
            if (item.isMember) {
                ss << "    " << item.memberName << " = std::make_shared<" << cppType << ">();\n";
            } else {
                ss << "    auto " << item.varName << " = std::make_shared<" << cppType << ">();\n";
            }
        }
        ss << "\n";

        // 2. Apply properties, Grid definitions, attached properties, and events / 設定屬性
        for (const auto& item : collected) {
            const auto* const node = item.node;
            const NodeType type = node->GetType();
            if (type == NodeType::MessageBox) {
                continue;
            }

            std::ostringstream widgetSs;
            const bool isPanelNode = (type == NodeType::Canvas || type == NodeType::StackPanel ||
                                      type == NodeType::VirtualizingStackPanel || type == NodeType::Grid ||
                                      type == NodeType::Popup);
            const bool isNonVisual = isNonVisualNodeType(type);

            // Own properties / 自身屬性
            std::map<std::string, PropertyValue> sortedProps;
            for (const auto& kv : node->GetAllProperties()) {
                sortedProps.insert(kv);
            }

            for (const auto& kv : sortedProps) {
                const std::string& propName = kv.first;
                const PropertyValue& val = kv.second;

                if (propName == "DisplayName" || propName == "Name" || propName == "MemberName") {
                    continue;
                }

                if (isNonVisual) {
                    if (type == NodeType::Timer) {
                        if (propName == "IntervalMs" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetInterval(" << val.Get<std::int32_t>().value() << ");\n";
                        } else if (propName == "IsEnabled" && val.Is<bool>()) {
                            widgetSs << "    " << item.varName << "->SetEnabled(" << (val.Get<bool>().value() ? "true" : "false") << ");\n";
                        }
                    } else if (type == NodeType::SerialPort) {
                        if (propName == "PortName" && val.Is<std::string>()) {
                            widgetSs << "    " << item.varName << "->SetPortName(" << formatPropertyForEmit(propName, val) << ");\n";
                        } else if (propName == "BaudRate" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetBaudRate(" << val.Get<std::int32_t>().value() << "U);\n";
                        } else if (propName == "DataBits" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetDataBits(static_cast<std::uint8_t>(" << val.Get<std::int32_t>().value() << "));\n";
                        } else if (propName == "Parity" && val.Is<std::string>()) {
                            widgetSs << "    " << item.varName << "->SetParity(cppui::io::SerialParity::" << val.Get<std::string>().value() << ");\n";
                        } else if (propName == "StopBits" && val.Is<std::string>()) {
                            widgetSs << "    " << item.varName << "->SetStopBits(cppui::io::SerialStopBits::" << val.Get<std::string>().value() << ");\n";
                        } else if (propName == "FlowControl" && val.Is<std::string>()) {
                            widgetSs << "    " << item.varName << "->SetFlowControl(cppui::io::SerialFlowControl::" << val.Get<std::string>().value() << ");\n";
                        } else if (propName == "ReadTimeoutMs" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetReadTimeoutMs(" << val.Get<std::int32_t>().value() << "U);\n";
                        } else if (propName == "NewLine" && val.Is<std::string>() && !val.Get<std::string>().value().empty()) {
                            widgetSs << "    " << item.varName << "->SetNewLine(" << formatPropertyForEmit(propName, val) << ");\n";
                        } else if (propName == "DtrEnable" && val.Is<bool>()) {
                            widgetSs << "    " << item.varName << "->SetDtrEnable(" << (val.Get<bool>().value() ? "true" : "false") << ");\n";
                        } else if (propName == "RtsEnable" && val.Is<bool>()) {
                            widgetSs << "    " << item.varName << "->SetRtsEnable(" << (val.Get<bool>().value() ? "true" : "false") << ");\n";
                        }
                    } else if (type == NodeType::BluetoothPort) {
                        if (propName == "DeviceAddress" && val.Is<std::string>() && !val.Get<std::string>().value().empty()) {
                            widgetSs << "    " << item.varName << "->SetDeviceAddress(" << formatPropertyForEmit(propName, val) << ");\n";
                        } else if (propName == "DeviceName" && val.Is<std::string>() && !val.Get<std::string>().value().empty()) {
                            widgetSs << "    " << item.varName << "->SetDeviceName(" << formatPropertyForEmit(propName, val) << ");\n";
                        } else if (propName == "Channel" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetChannel(static_cast<std::uint8_t>(" << val.Get<std::int32_t>().value() << "));\n";
                        } else if (propName == "Role" && val.Is<std::string>()) {
                            widgetSs << "    " << item.varName << "->SetRole(cppui::io::BluetoothRole::" << val.Get<std::string>().value() << ");\n";
                        } else if (propName == "ReadTimeoutMs" && val.Is<std::int32_t>()) {
                            widgetSs << "    " << item.varName << "->SetReadTimeoutMs(" << val.Get<std::int32_t>().value() << "U);\n";
                        } else if (propName == "NewLine" && val.Is<std::string>() && !val.Get<std::string>().value().empty()) {
                            widgetSs << "    " << item.varName << "->SetNewLine(" << formatPropertyForEmit(propName, val) << ");\n";
                        }
                    } else if (type == NodeType::OpenFileDialog || type == NodeType::SaveFileDialog) {
                        if (propName == "DefaultExtension") {
                            widgetSs << "    " << item.varName << "->SetDefaultExt(" << formatPropertyForEmit(propName, val) << ");\n";
                        } else if (propName == "Title" || propName == "Filter" || propName == "InitialDirectory") {
                            widgetSs << "    " << item.varName << "->Set" << propName << "(" << formatPropertyForEmit(propName, val) << ");\n";
                        }
                    }
                    continue;
                }

                if (propName == "AutoSize") {
                    if (val.Is<bool>() && val.Get<bool>().value()) {
                        widgetSs << "    " << item.varName << "->SetAutoSize(true);\n";
                    }
                    continue;
                }

                if (isPanelNode) {
                    if (propName == "Background" || propName == "Padding") {
                        if (node == root) {
                            widgetSs << "    Set" << propName << "(" << formatPropertyForEmit(propName, val) << ");\n";
                        }
                        continue;
                    }
                    if (propName == "Foreground" || propName == "FontFamily" ||
                        propName == "FontSize" || propName == "FontWeight") {
                        continue;
                    }
                }

                if (type == NodeType::PictureBox && propName == "Source") {
                    if (val.Is<std::string>() && !val.Get<std::string>().value().empty()) {
                        widgetSs << "    " << item.varName << "->SetImageLocation(" << formatPropertyForEmit(propName, val) << ");\n";
                    }
                    continue;
                }

                if (options.elideDefaults && PropertyMetadataRegistry::IsDefaultValue(type, propName, val)) {
                    continue;
                }

                widgetSs << "    " << item.varName << "->Set" << propName << "(" << formatPropertyForEmit(propName, val) << ");\n";
            }

            // Grid definitions / Grid 定義
            if (type == NodeType::Grid) {
                for (const auto& rowDef : node->GetRowDefinitions()) {
                    const auto& len = rowDef.height;
                    if (len.type == cppui::layout::GridUnitType::Star) {
                        widgetSs << "    " << item.varName << "->AddRowDefinition(cppui::layout::RowDefinition(cppui::layout::GridLength::Star("
                                 << formatFloat(len.value) << ")));\n";
                    } else if (len.type == cppui::layout::GridUnitType::Auto) {
                        widgetSs << "    " << item.varName << "->AddRowDefinition(cppui::layout::RowDefinition(cppui::layout::GridLength::Auto()));\n";
                    } else {
                        widgetSs << "    " << item.varName << "->AddRowDefinition(cppui::layout::RowDefinition(cppui::layout::GridLength::Pixel("
                                 << formatFloat(len.value) << ")));\n";
                    }
                }
                for (const auto& colDef : node->GetColumnDefinitions()) {
                    const auto& len = colDef.width;
                    if (len.type == cppui::layout::GridUnitType::Star) {
                        widgetSs << "    " << item.varName << "->AddColumnDefinition(cppui::layout::ColumnDefinition(cppui::layout::GridLength::Star("
                                 << formatFloat(len.value) << ")));\n";
                    } else if (len.type == cppui::layout::GridUnitType::Auto) {
                        widgetSs << "    " << item.varName << "->AddColumnDefinition(cppui::layout::ColumnDefinition(cppui::layout::GridLength::Auto()));\n";
                    } else {
                        widgetSs << "    " << item.varName << "->AddColumnDefinition(cppui::layout::ColumnDefinition(cppui::layout::GridLength::Pixel("
                                 << formatFloat(len.value) << ")));\n";
                    }
                }
            }

            // Attached properties / 附加屬性
            if (!isNonVisual) {
                for (const auto& kv : node->GetAllAttachedProperties()) {
                    const std::string& attName = kv.first;
                    const PropertyValue& val = kv.second;

                    if (attName == "Grid.Row" && val.Is<std::int32_t>()) {
                        widgetSs << "    cppui::layout::Grid::SetRow(*" << item.varName << ", " << val.Get<std::int32_t>().value() << ");\n";
                    } else if (attName == "Grid.Column" && val.Is<std::int32_t>()) {
                        widgetSs << "    cppui::layout::Grid::SetColumn(*" << item.varName << ", " << val.Get<std::int32_t>().value() << ");\n";
                    } else if (attName == "Grid.RowSpan" && val.Is<std::int32_t>()) {
                        widgetSs << "    cppui::layout::Grid::SetRowSpan(*" << item.varName << ", " << val.Get<std::int32_t>().value() << ");\n";
                    } else if (attName == "Grid.ColumnSpan" && val.Is<std::int32_t>()) {
                        widgetSs << "    cppui::layout::Grid::SetColumnSpan(*" << item.varName << ", " << val.Get<std::int32_t>().value() << ");\n";
                    } else if (attName == "Canvas.Left" && val.Is<double>()) {
                        widgetSs << "    cppui::layout::Canvas::SetLeft(*" << item.varName << ", " << formatFloat(val.Get<double>().value()) << ");\n";
                    } else if (attName == "Canvas.Top" && val.Is<double>()) {
                        widgetSs << "    cppui::layout::Canvas::SetTop(*" << item.varName << ", " << formatFloat(val.Get<double>().value()) << ");\n";
                    }
                }
            }

            // Event bindings / 事件繫結
            const bool isRootItem = (node == root);
            for (const auto& ev : node->GetEventBindings()) {
                const auto spec = resolveEventEmitSpec(type, isRootItem, ev.eventName);
                if (spec.skipEmit || spec.isFormVirtualHook) {
                    continue;
                }
                const std::string targetExpr = spec.bindOnFormThis ? std::string("this") : item.varName;
                widgetSs << "    " << targetExpr << "->" << spec.registrationMethod << "([this](" << spec.paramsDecl << ") {\n"
                         << "        " << ev.handlerName << "(" << spec.forwardArgs << ");\n"
                         << "    });\n";
            }

            const std::string widgetCode = widgetSs.str();
            if (!widgetCode.empty()) {
                const std::string displayLabel = resolveNodeDisplayLabel(node);
                const std::string commentText = displayLabel.empty()
                    ? item.varName
                    : (displayLabel + " (" + item.varName + ")");
                ss << "    //\n"
                   << "    // " << commentText << "\n"
                   << "    //\n"
                   << widgetCode << "\n";
            }
        }

        // 3. Assemble parent-child hierarchy / 建立階層父子關係
        std::map<const WidgetNode*, std::string> nodeToVar;
        for (const auto& item : collected) {
            nodeToVar[item.node] = item.varName;
        }

        for (const auto& item : collected) {
            const auto* const parentNode = item.node;
            if (isNonVisualNodeType(parentNode->GetType())) {
                continue;
            }
            if (parentNode->GetChildCount() > 0) {
                const std::string& parentVar = item.varName;
                if (parentNode->GetType() == NodeType::Border) {
                    const auto* const childNode = parentNode->GetChild(0);
                    if (childNode && !isNonVisualNodeType(childNode->GetType())) {
                        ss << "    " << parentVar << "->SetChild(" << nodeToVar[childNode] << ");\n";
                    }
                } else {
                    for (std::size_t i = 0; i < parentNode->GetChildCount(); ++i) {
                        const auto* const childNode = parentNode->GetChild(i);
                        if (childNode && !isNonVisualNodeType(childNode->GetType())) {
                            ss << "    " << parentVar << "->AddChild(" << nodeToVar[childNode] << ");\n";
                        }
                    }
                }
            }
        }
        ss << "\n";

        // 4. Mount root to Form content / 掛載至 Form 客戶區 Content
        if (root && !isNonVisualNodeType(root->GetType())) {
            ss << "    SetContent(" << nodeToVar[root] << ");\n";
        }

        ss << "}\n\n";

        if (!options.rootNamespace.empty()) {
            ss << "} // namespace " << options.rootNamespace << "\n";
        }

        return ss.str();
    }

    static auto emitUserHeaderInternal(
        const FormDocumentNode& document,
        const CodegenOptions& options
    ) -> std::string {
        std::ostringstream ss;
        const std::string className = options.formClassName.empty() ? "MainForm" : options.formClassName;
        const std::string designerClassName = className + "_Designer";

        ss << "/**\n"
           << " * @file " << className << ".hpp\n"
           << " * @brief User custom form class declaration.\n"
           << " */\n\n"
           << "#pragma once\n\n"
           << "#include \"" << className << ".designer.hpp\"\n\n";

        if (!options.rootNamespace.empty()) {
            ss << "namespace " << options.rootNamespace << " {\n\n";
        }

        ss << "class " << className << " : public " << designerClassName << " {\n"
           << "public:\n"
           << "    " << className << "();\n"
           << "    ~" << className << "() override = default;\n\n"
           << "protected:\n";

        // Collect all virtual event handlers / 收集所有事件虛擬常式
        std::size_t autoIdx = 0;
        std::vector<NodeCollectInfo> collected;
        const WidgetNode* const root = document.GetRoot();
        if (root) {
            collectNodes(root, autoIdx, options, collected);
        }

        for (const auto& item : collected) {
            const bool isRootItem = (item.node == root);
            for (const auto& ev : item.node->GetEventBindings()) {
                const auto spec = resolveEventEmitSpec(item.node->GetType(), isRootItem, ev.eventName);
                if (spec.skipEmit) {
                    continue;
                }
                ss << "    void " << ev.handlerName << "(" << spec.paramsDecl << ") override;\n";
            }
        }

        ss << "};\n\n";

        if (!options.rootNamespace.empty()) {
            ss << "} // namespace " << options.rootNamespace << "\n";
        }

        return ss.str();
    }

    static auto emitUserSourceInternal(
        const FormDocumentNode& document,
        const CodegenOptions& options
    ) -> std::string {
        std::ostringstream ss;
        const std::string className = options.formClassName.empty() ? "MainForm" : options.formClassName;

        const std::string headerIncludePath = options.rootNamespace.empty()
            ? (className + ".hpp")
            : (options.rootNamespace + "/" + className + ".hpp");

        ss << "/**\n"
           << " * @file " << className << ".cpp\n"
           << " * @brief User custom form class implementation.\n"
           << " */\n\n"
           << "#include \"" << headerIncludePath << "\"\n\n";

        if (!options.rootNamespace.empty()) {
            ss << "namespace " << options.rootNamespace << " {\n\n";
        }

        ss << className << "::" << className << "() {\n"
           << "    InitializeComponent();\n"
           << "}\n\n";

        // Collect and emit event handler skeletons / 收集並實作事件常式骨架
        std::size_t autoIdx = 0;
        std::vector<NodeCollectInfo> collected;
        const WidgetNode* const root = document.GetRoot();
        if (root) {
            collectNodes(root, autoIdx, options, collected);
        }

        for (const auto& item : collected) {
            const bool isRootItem = (item.node == root);
            for (const auto& ev : item.node->GetEventBindings()) {
                const auto spec = resolveEventEmitSpec(item.node->GetType(), isRootItem, ev.eventName);
                if (spec.skipEmit) {
                    continue;
                }
                ss << "void " << className << "::" << ev.handlerName << "(" << spec.paramsDecl << ") {\n";
                if (!spec.unusedSuppress.empty()) {
                    ss << "    " << spec.unusedSuppress << "\n";
                }
                ss << "    // TODO: Handle " << ev.handlerName << "\n"
                   << "}\n\n";
            }
        }

        if (!options.rootNamespace.empty()) {
            ss << "} // namespace " << options.rootNamespace << "\n";
        }

        return ss.str();
    }
};

FormClassEmitter::FormClassEmitter() : m_impl(std::make_unique<Impl>()) {}
FormClassEmitter::~FormClassEmitter() = default;
FormClassEmitter::FormClassEmitter(FormClassEmitter&& other) noexcept = default;
auto FormClassEmitter::operator=(FormClassEmitter&& other) noexcept -> FormClassEmitter& = default;

auto FormClassEmitter::EmitDesignerHeader(
    const FormDocumentNode& document,
    const CodegenOptions& options,
    SourceMap* const outSourceMap
) const -> std::string {
    return m_impl->emitDesignerHeaderInternal(document, options, outSourceMap);
}

auto FormClassEmitter::EmitUserHeader(
    const FormDocumentNode& document,
    const CodegenOptions& options
) const -> std::string {
    return m_impl->emitUserHeaderInternal(document, options);
}

auto FormClassEmitter::EmitUserSource(
    const FormDocumentNode& document,
    const CodegenOptions& options
) const -> std::string {
    return m_impl->emitUserSourceInternal(document, options);
}

} // namespace codegen
} // namespace designer
} // namespace cppui
