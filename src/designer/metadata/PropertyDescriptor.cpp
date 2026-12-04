// filepath: src/designer/metadata/PropertyDescriptor.cpp
/**
 * @file PropertyDescriptor.cpp
 * @brief Implementation of PropertyMetadataRegistry global descriptor registry.
 *        PropertyMetadataRegistry 註冊表實作。
 */

#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include <array>
#include <unordered_map>

namespace cppui {
namespace designer {

namespace {

static auto createCommonDescriptors() -> std::vector<PropertyDescriptor> {
    return {
        { "Width", PropertyValue(0.0), PropertyCategory::Layout, false },
        { "Height", PropertyValue(0.0), PropertyCategory::Layout, false },
        { "Margin", PropertyValue(core::Thickness(0.0f, 0.0f, 0.0f, 0.0f)), PropertyCategory::Layout, false },
        { "HorizontalAlignment", PropertyValue(layout::HorizontalAlignment::Stretch), PropertyCategory::Layout, false },
        { "VerticalAlignment", PropertyValue(layout::VerticalAlignment::Stretch), PropertyCategory::Layout, false },
        { "Visibility", PropertyValue(layout::Visibility::Visible), PropertyCategory::Common, false },
        { "IsEnabled", PropertyValue(true), PropertyCategory::Common, false },
        { "AutoSize", PropertyValue(false), PropertyCategory::Layout, false }
    };
}

static auto buildDescriptorsForType(const NodeType type) -> std::vector<PropertyDescriptor> {
    std::vector<PropertyDescriptor> list = createCommonDescriptors();

    switch (type) {
        case NodeType::Button:
            list.push_back({ "Content", PropertyValue(std::string("")), PropertyCategory::Common, false });
            list.push_back({ "FontSize", PropertyValue(14.0), PropertyCategory::Text, false });
            list.push_back({ "FontFamily", PropertyValue(std::string("Segoe UI")), PropertyCategory::Text, false });
            list.push_back({ "FontWeight", PropertyValue(std::int32_t(400)), PropertyCategory::Text, false });
            break;

        case NodeType::TextBlock:
            list.push_back({ "Text", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "FontSize", PropertyValue(14.0), PropertyCategory::Text, false });
            list.push_back({ "FontFamily", PropertyValue(std::string("Segoe UI")), PropertyCategory::Text, false });
            list.push_back({ "FontWeight", PropertyValue(std::int32_t(400)), PropertyCategory::Text, false });
            break;

        case NodeType::TextBox:
            list.push_back({ "Text", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "Placeholder", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "FontSize", PropertyValue(14.0), PropertyCategory::Text, false });
            list.push_back({ "FontFamily", PropertyValue(std::string("Segoe UI")), PropertyCategory::Text, false });
            list.push_back({ "FontWeight", PropertyValue(std::int32_t(400)), PropertyCategory::Text, false });
            list.push_back({ "IsReadOnly", PropertyValue(false), PropertyCategory::Behavior, false });
            break;

        case NodeType::CheckBox:
        case NodeType::RadioButton:
            list.push_back({ "Content", PropertyValue(std::string("")), PropertyCategory::Common, false });
            list.push_back({ "IsChecked", PropertyValue(false), PropertyCategory::Behavior, false });
            if (type == NodeType::RadioButton) {
                list.push_back({ "GroupName", PropertyValue(std::string("")), PropertyCategory::Behavior, false });
            }
            break;

        case NodeType::Slider:
        case NodeType::ProgressBar:
            list.push_back({ "Minimum", PropertyValue(0.0), PropertyCategory::Behavior, false });
            list.push_back({ "Maximum", PropertyValue(100.0), PropertyCategory::Behavior, false });
            list.push_back({ "Value", PropertyValue(0.0), PropertyCategory::Behavior, false });
            break;

        case NodeType::Border:
            list.push_back({ "BorderThickness", PropertyValue(core::Thickness(1.0f, 1.0f, 1.0f, 1.0f)), PropertyCategory::Appearance, false });
            list.push_back({ "CornerRadius", PropertyValue(0.0), PropertyCategory::Appearance, false });
            list.push_back({ "Padding", PropertyValue(core::Thickness(0.0f, 0.0f, 0.0f, 0.0f)), PropertyCategory::Layout, false });
            break;

        case NodeType::StackPanel:
            list.push_back({ "Orientation", PropertyValue(layout::Orientation::Vertical), PropertyCategory::Layout, false });
            list.push_back({ "Spacing", PropertyValue(0.0), PropertyCategory::Layout, false });
            break;

        default:
            break;
    }

    return list;
}

static auto getGlobalRegistry() -> const std::unordered_map<NodeType, std::vector<PropertyDescriptor>>& {
    static const auto registry = []() -> std::unordered_map<NodeType, std::vector<PropertyDescriptor>> {
        std::unordered_map<NodeType, std::vector<PropertyDescriptor>> map;
        constexpr std::array<NodeType, 25> allTypes = {
            NodeType::FormDocument, NodeType::Canvas, NodeType::StackPanel, NodeType::VirtualizingStackPanel,
            NodeType::Grid, NodeType::Border, NodeType::ContentControl, NodeType::ScrollViewer, NodeType::Popup,
            NodeType::TreeView, NodeType::ContextMenu, NodeType::MenuItem, NodeType::Button, NodeType::CheckBox,
            NodeType::ComboBox, NodeType::DataGrid, NodeType::Label, NodeType::ListBox, NodeType::PictureBox,
            NodeType::ProgressBar, NodeType::RadioButton, NodeType::Separator, NodeType::Slider, NodeType::TextBlock,
            NodeType::TextBox
        };
        for (const NodeType t : allTypes) {
            map[t] = buildDescriptorsForType(t);
        }
        return map;
    }();
    return registry;
}

} // anonymous namespace

auto PropertyMetadataRegistry::GetDescriptors(const NodeType type) -> const std::vector<PropertyDescriptor>& {
    const auto& reg = getGlobalRegistry();
    const auto it = reg.find(type);
    if (it != reg.end()) {
        return it->second;
    }
    static const std::vector<PropertyDescriptor> s_empty;
    return s_empty;
}

auto PropertyMetadataRegistry::GetDefaultValue(
    const NodeType type,
    const compat::string_view propName
) -> compat::optional<PropertyValue> {
    const auto& descriptors = GetDescriptors(type);
    const auto it = compat::ranges::find_if(
        descriptors,
        [propName](const PropertyDescriptor& desc) noexcept -> bool {
            return desc.name == propName;
        }
    );
    if (it != descriptors.end()) {
        return it->defaultValue;
    }
    return compat::nullopt;
}

auto PropertyMetadataRegistry::IsDefaultValue(
    const NodeType type,
    const compat::string_view propName,
    const PropertyValue& value
) -> bool {
    const auto defVal = GetDefaultValue(type, propName);
    if (!defVal.has_value()) {
        return false;
    }
    return *defVal == value;
}

} // namespace designer
} // namespace cppui
