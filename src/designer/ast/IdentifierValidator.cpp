// filepath: src/designer/ast/IdentifierValidator.cpp
/**
 * @file IdentifierValidator.cpp
 * @brief Implementation of C++ identifier validation, keyword protection, and name disambiguation.
 *        C++ 識別字合法性、關鍵字防護與命名消歧義實作。
 */

#include "ui/designer/ast/IdentifierValidator.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <utility>

namespace cppui {
namespace designer {

namespace {

static auto getCppKeywords() -> const std::unordered_set<std::string>& {
    static const std::unordered_set<std::string> s_keywords = {
        "alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel", "atomic_commit",
        "atomic_noexcept", "auto", "bitand", "bitor", "bool", "break", "case", "catch",
        "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await",
        "co_return", "co_yield", "decltype", "default", "delete", "do", "double",
        "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float",
        "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace",
        "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
        "private", "protected", "public", "reflexpr", "register", "reinterpret_cast",
        "requires", "return", "short", "signed", "sizeof", "static", "static_assert",
        "static_cast", "struct", "switch", "synchronized", "template", "this",
        "thread_local", "throw", "true", "try", "typedef", "typeid", "typename",
        "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t",
        "while", "xor", "xor_eq"
    };
    return s_keywords;
}

static auto getFrameworkReservedMembers() -> const std::unordered_set<std::string>& {
    static const std::unordered_set<std::string> s_reserved = {
        "SetTitle", "GetTitle", "SetSize", "GetSize", "Show", "Close",
        "OnPaint", "OnKeyDown", "OnKeyUp", "OnPointerPressed", "OnPointerReleased",
        "OnPointerMoved", "Measure", "Arrange", "Invalidate", "UpdateLayout",
        "GetDesiredSize", "GetRenderSize", "GetParent", "SetParent", "AddChild",
        "RemoveChild", "FindByName", "FindByUuid"
    };
    return s_reserved;
}

// Pure recursive check ensuring no node in the subtree uses the candidate name
// 純遞迴檢查以確保子樹中無節點重複使用候選名稱
static auto isNodeNameUnique(
    const WidgetNode* node,
    const compat::string_view name,
    const compat::string_view excludeUuid
) noexcept -> bool {
    if (!node) {
        return true;
    }
    if (node->GetName() == name && node->GetUuid() != excludeUuid) {
        return false;
    }
    return compat::ranges::all_of(
        node->GetChildren(),
        [name, excludeUuid](const std::unique_ptr<WidgetNode>& child) noexcept -> bool {
            return isNodeNameUnique(child.get(), name, excludeUuid);
        }
    );
}

static auto getBaseNameForType(const NodeType type) -> std::string {
    switch (type) {
        case NodeType::Canvas:                 return "canvas";
        case NodeType::StackPanel:             return "stackPanel";
        case NodeType::VirtualizingStackPanel: return "virtualizingStackPanel";
        case NodeType::Grid:                   return "grid";
        case NodeType::Border:                 return "border";
        case NodeType::ContentControl:         return "contentControl";
        case NodeType::ScrollViewer:           return "scrollViewer";
        case NodeType::Popup:                  return "popup";
        case NodeType::TreeView:               return "treeView";
        case NodeType::ContextMenu:            return "contextMenu";
        case NodeType::MenuItem:               return "menuItem";
        case NodeType::Button:                 return "button";
        case NodeType::CheckBox:               return "checkBox";
        case NodeType::ComboBox:               return "comboBox";
        case NodeType::DataGrid:               return "dataGrid";
        case NodeType::Label:                  return "label";
        case NodeType::ListBox:                return "listBox";
        case NodeType::PictureBox:             return "pictureBox";
        case NodeType::ProgressBar:            return "progressBar";
        case NodeType::RadioButton:            return "radioButton";
        case NodeType::Separator:              return "separator";
        case NodeType::Slider:                 return "slider";
        case NodeType::TextBlock:              return "textBlock";
        case NodeType::TextBox:                return "textBox";
        default:                               return "widget";
    }
}

// Tail-recursive unique name generator with counter accumulator
// 帶計數器累加器之尾遞迴唯一名稱產生器
static auto generateUniqueNameLoop(
    const FormDocumentNode& doc,
    const std::string& base,
    const std::int32_t counter
) -> std::string {
    std::string candidate = base + std::to_string(counter);
    if (IdentifierValidator::IsUniqueInDocument(doc, candidate)) {
        return candidate;
    }
    return generateUniqueNameLoop(doc, base, counter + 1);
}

} // anonymous namespace

auto IdentifierValidator::ValidateIdentifier(const compat::string_view name) -> compat::expected<void, DesignerError> {
    if (name.empty()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidIdentifier;
        err.message = "Identifier name cannot be empty";
        return compat::unexpected(std::move(err));
    }

    // 1. First character must be a letter or underscore / 首字元必須為字母或底線
    const char first = name.front();
    if (!std::isalpha(static_cast<std::uint8_t>(first)) && first != '_') {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidIdentifier;
        err.message = "Identifier must start with a letter or an underscore";
        return compat::unexpected(std::move(err));
    }

    // 2. Subsequent characters must be alphanumeric or underscore / 後續字元必須為英數字或底線
    const auto tail = name.substr(1);
    const auto invalidIt = compat::ranges::find_if(tail, [](const char ch) noexcept -> bool {
        return !std::isalnum(static_cast<std::uint8_t>(ch)) && ch != '_';
    });
    if (invalidIt != tail.end()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidIdentifier;
        err.message = "Identifier contains invalid character: " + std::string(1, *invalidIt);
        return compat::unexpected(std::move(err));
    }

    const std::string nameStr(name);

    // 3. Check collision against C++ keywords / 檢查是否與 C++ 關鍵字衝突
    if (getCppKeywords().count(nameStr) > 0) {
        DesignerError err;
        err.code = DesignerErrorCode::ReservedKeywordCollision;
        err.message = "Identifier '" + nameStr + "' collides with a C++ reserved keyword";
        return compat::unexpected(std::move(err));
    }

    // 4. Check collision against CppUI core members / 檢查是否與 CppUI 核心成員衝突
    if (getFrameworkReservedMembers().count(nameStr) > 0) {
        DesignerError err;
        err.code = DesignerErrorCode::FrameworkMemberCollision;
        err.message = "Identifier '" + nameStr + "' collides with a CppUI framework member method";
        return compat::unexpected(std::move(err));
    }

    return {};
}

auto IdentifierValidator::IsUniqueInDocument(
    const FormDocumentNode& doc,
    const compat::string_view name,
    const compat::string_view excludeUuid
) noexcept -> bool {
    const WidgetNode* root = doc.GetRoot();
    if (!root) {
        return true;
    }
    return isNodeNameUnique(root, name, excludeUuid);
}

auto IdentifierValidator::GenerateUniqueName(
    const FormDocumentNode& doc,
    const NodeType type
) -> std::string {
    const std::string base = getBaseNameForType(type);
    return generateUniqueNameLoop(doc, base, 1);
}

} // namespace designer
} // namespace cppui
