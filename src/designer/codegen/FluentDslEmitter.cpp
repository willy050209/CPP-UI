// filepath: src/designer/codegen/FluentDslEmitter.cpp
/**
 * @file FluentDslEmitter.cpp
 * @brief Implementation of FluentDslEmitter transforming widget AST subtrees
 *        into chained declarative Fluent DSL C++ code.
 *        現代 C++ 宣告式 Fluent RAD DSL 發射器實作。
 */

#include "ui/designer/codegen/FluentDslEmitter.hpp"
#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <sstream>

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
        if (th.left == th.top && th.top == th.right && th.right == th.bottom) {
            return formatFloat(th.left);
        }
        if (th.left == th.right && th.top == th.bottom) {
            return "cppui::core::Thickness(" + formatFloat(th.left) + ", " + formatFloat(th.top) + ")";
        }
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

static auto formatPropertyForEmit(const compat::string_view propName, const PropertyValue& val) -> std::string {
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
    return formatPropertyValue(val);
}

} // anonymous namespace

struct FluentDslEmitter::Impl {
    static auto emitNodeInternal(
        const WidgetNode& node,
        const CodegenOptions& options,
        const std::size_t indentLevel
    ) -> std::string {
        std::ostringstream ss;
        const std::string indent = options.GetIndent(indentLevel);

        // Check special factory arguments / 檢查是否有特殊 factory 參數
        bool handledTextInFactory = false;
        bool handledOrientationInFactory = false;
        std::string factoryPrefix;

        const NodeType type = node.GetType();

        if (type == NodeType::Button) {
            const auto textProp = node.GetProperty("Text");
            if (textProp && textProp->Is<std::string>()) {
                factoryPrefix = "Button(\"" + escapeString(textProp->Get<std::string>().value()) + "\")";
                handledTextInFactory = true;
            } else {
                factoryPrefix = "Button()";
            }
        } else if (type == NodeType::Label) {
            const auto textProp = node.GetProperty("Text");
            if (textProp && textProp->Is<std::string>()) {
                factoryPrefix = "Label(\"" + escapeString(textProp->Get<std::string>().value()) + "\")";
                handledTextInFactory = true;
            } else {
                factoryPrefix = "Label()";
            }
        } else if (type == NodeType::TextBlock) {
            const auto textProp = node.GetProperty("Text");
            if (textProp && textProp->Is<std::string>()) {
                factoryPrefix = "TextBlock(\"" + escapeString(textProp->Get<std::string>().value()) + "\")";
                handledTextInFactory = true;
            } else {
                factoryPrefix = "TextBlock()";
            }
        } else if (type == NodeType::CheckBox) {
            const auto textProp = node.GetProperty("Text");
            if (textProp && textProp->Is<std::string>()) {
                factoryPrefix = "CheckBox(\"" + escapeString(textProp->Get<std::string>().value()) + "\")";
                handledTextInFactory = true;
            } else {
                factoryPrefix = "CheckBox()";
            }
        } else if (type == NodeType::RadioButton) {
            const auto textProp = node.GetProperty("Text");
            if (textProp && textProp->Is<std::string>()) {
                factoryPrefix = "RadioButton(\"" + escapeString(textProp->Get<std::string>().value()) + "\")";
                handledTextInFactory = true;
            } else {
                factoryPrefix = "RadioButton()";
            }
        } else if (type == NodeType::TextBox) {
            const auto phProp = node.GetProperty("Placeholder");
            if (phProp && phProp->Is<std::string>()) {
                factoryPrefix = "TextBox(\"" + escapeString(phProp->Get<std::string>().value()) + "\")";
            } else {
                factoryPrefix = "TextBox()";
            }
        } else if (type == NodeType::StackPanel) {
            const auto oriProp = node.GetProperty("Orientation");
            bool isHorizontal = false;
            if (oriProp && oriProp->Is<layout::Orientation>() &&
                oriProp->Get<layout::Orientation>().value() == layout::Orientation::Horizontal) {
                isHorizontal = true;
            }
            handledOrientationInFactory = true;

            const std::string funcName = isHorizontal ? "HStack" : "VStack";
            if (node.GetChildCount() == 0) {
                factoryPrefix = funcName + "({})";
            } else {
                factoryPrefix = funcName + "({\n";
                for (std::size_t i = 0; i < node.GetChildCount(); ++i) {
                    const auto* const child = node.GetChild(i);
                    factoryPrefix += emitNodeInternal(*child, options, indentLevel + 1);
                    if (i + 1 < node.GetChildCount()) {
                        factoryPrefix += ",\n";
                    } else {
                        factoryPrefix += "\n";
                    }
                }
                factoryPrefix += indent + "})";
            }
        } else if (type == NodeType::Grid) {
            if (node.GetChildCount() == 0) {
                factoryPrefix = "Grid({})";
            } else {
                factoryPrefix = "Grid({\n";
                for (std::size_t i = 0; i < node.GetChildCount(); ++i) {
                    const auto* const child = node.GetChild(i);
                    factoryPrefix += emitNodeInternal(*child, options, indentLevel + 1);
                    if (i + 1 < node.GetChildCount()) {
                        factoryPrefix += ",\n";
                    } else {
                        factoryPrefix += "\n";
                    }
                }
                factoryPrefix += indent + "})";
            }
        } else if (type == NodeType::Border) {
            if (node.GetChildCount() == 1) {
                const auto* const child = node.GetChild(0);
                factoryPrefix = "Border(\n" + emitNodeInternal(*child, options, indentLevel + 1) + "\n" + indent + ")";
            } else {
                factoryPrefix = "Border()";
            }
        } else if (type == NodeType::ListBox) {
            factoryPrefix = "ListBox()";
        } else if (type == NodeType::ProgressBar) {
            factoryPrefix = "ProgressBar()";
        } else if (type == NodeType::Slider) {
            factoryPrefix = "Slider()";
        } else if (type == NodeType::Separator) {
            factoryPrefix = "Separator()";
        } else if (type == NodeType::PictureBox) {
            factoryPrefix = "PictureBox()";
        } else {
            factoryPrefix = "cppui::dsl::UIBuilder<" + GetWidgetCppType(type) + ">()";
        }

        ss << indent << factoryPrefix;

        // Collect and deterministically sort properties / 收集並排序屬性
        std::map<std::string, PropertyValue> sortedProps;
        for (const auto& kv : node.GetAllProperties()) {
            sortedProps.insert(kv);
        }

        for (const auto& kv : sortedProps) {
            const std::string& propName = kv.first;
            const PropertyValue& val = kv.second;

            if (handledTextInFactory && propName == "Text") continue;
            if (handledOrientationInFactory && propName == "Orientation") continue;

            if (propName == "AutoSize") {
                if (val.Is<bool>() && val.Get<bool>().value()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".AutoSize(true)";
                }
                continue;
            }

            if (options.elideDefaults && PropertyMetadataRegistry::IsDefaultValue(type, propName, val)) {
                continue;
            }

            // Emit chained property setter / 輸出屬性鏈式呼叫
            std::string setterName = propName;
            if (propName == "IsEnabled") setterName = "Enabled";
            if (propName == "IsChecked") setterName = "Checked";

            ss << "\n" << indent << options.GetIndent(1) << "." << setterName << "(" << formatPropertyForEmit(propName, val) << ")";
        }

        // Attached properties / 附加屬性 (Attached Properties)
        std::map<std::string, PropertyValue> sortedAttached;
        for (const auto& kv : node.GetAllAttachedProperties()) {
            sortedAttached.insert(kv);
        }

        for (const auto& kv : sortedAttached) {
            const std::string& attName = kv.first;
            const PropertyValue& val = kv.second;

            if (attName == "Grid.Row") {
                if (val.Is<std::int32_t>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".Row(" << val.Get<std::int32_t>().value() << ")";
                }
            } else if (attName == "Grid.Column") {
                if (val.Is<std::int32_t>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".Column(" << val.Get<std::int32_t>().value() << ")";
                }
            } else if (attName == "Grid.RowSpan") {
                if (val.Is<std::int32_t>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".RowSpan(" << val.Get<std::int32_t>().value() << ")";
                }
            } else if (attName == "Grid.ColumnSpan") {
                if (val.Is<std::int32_t>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".ColumnSpan(" << val.Get<std::int32_t>().value() << ")";
                }
            } else if (attName == "Canvas.Left") {
                if (val.Is<double>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".Left(" << formatFloat(val.Get<double>().value()) << ")";
                }
            } else if (attName == "Canvas.Top") {
                if (val.Is<double>()) {
                    ss << "\n" << indent << options.GetIndent(1) << ".Top(" << formatFloat(val.Get<double>().value()) << ")";
                }
            }
        }

        return ss.str();
    }
};

FluentDslEmitter::FluentDslEmitter() : m_impl(std::make_unique<Impl>()) {}
FluentDslEmitter::~FluentDslEmitter() = default;
FluentDslEmitter::FluentDslEmitter(FluentDslEmitter&& other) noexcept = default;
auto FluentDslEmitter::operator=(FluentDslEmitter&& other) noexcept -> FluentDslEmitter& = default;

auto FluentDslEmitter::EmitNode(
    const WidgetNode& node,
    const CodegenOptions& options,
    const std::size_t indentLevel
) const -> std::string {
    return m_impl->emitNodeInternal(node, options, indentLevel);
}

auto FluentDslEmitter::EmitDocument(
    const FormDocumentNode& document,
    const CodegenOptions& options
) const -> std::string {
    const WidgetNode* const root = document.GetRoot();
    if (!root) {
        return "// Empty Document\n";
    }

    std::ostringstream ss;
    ss << "/**\n"
       << " * Automatically generated by CPPUI Visual Form Designer.\n"
       << " */\n\n"
       << "#include \"ui/dsl/Fluent.hpp\"\n\n";

    if (!options.rootNamespace.empty()) {
        ss << "namespace " << options.rootNamespace << " {\n\n";
    }

    ss << "inline auto BuildFormUI() {\n"
       << "    return " << m_impl->emitNodeInternal(*root, options, 1).substr(options.GetIndent(1).size()) << ";\n"
       << "}\n\n";

    if (!options.rootNamespace.empty()) {
        ss << "} // namespace " << options.rootNamespace << "\n";
    }

    return ss.str();
}

} // namespace codegen
} // namespace designer
} // namespace cppui
