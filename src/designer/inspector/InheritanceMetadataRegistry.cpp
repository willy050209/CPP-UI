// filepath: src/designer/inspector/InheritanceMetadataRegistry.cpp
/**
 * @file InheritanceMetadataRegistry.cpp
 * @brief Implementation of the static inheritance-chain property and event metadata registry.
 *        靜態繼承鏈屬性與事件元資料註冊表實作。
 */

#include "ui/designer/inspector/InheritanceMetadataRegistry.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace cppui {
namespace designer {
namespace inspector {

namespace {

// Inheritance tier property builders
// 繼承層級之屬性定義建構函式
auto CreateVisualProperties() -> std::vector<PropertyDescriptor> {
    return {
        { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
        { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
        { "Opacity", PropertyValue(1.0), PropertyCategory::Appearance, false }
    };
}

auto CreateUIElementProperties() -> std::vector<PropertyDescriptor> {
    auto list = CreateVisualProperties();
    list.push_back({ "Width", PropertyValue(0.0), PropertyCategory::Layout, false });
    list.push_back({ "Height", PropertyValue(0.0), PropertyCategory::Layout, false });
    list.push_back({ "MinWidth", PropertyValue(0.0), PropertyCategory::Layout, false });
    list.push_back({ "MinHeight", PropertyValue(0.0), PropertyCategory::Layout, false });
    list.push_back({ "MaxWidth", PropertyValue(10000.0), PropertyCategory::Layout, false });
    list.push_back({ "MaxHeight", PropertyValue(10000.0), PropertyCategory::Layout, false });
    list.push_back({ "Margin", PropertyValue(core::Thickness(0.0f, 0.0f, 0.0f, 0.0f)), PropertyCategory::Layout, false });
    list.push_back({ "HorizontalAlignment", PropertyValue(layout::HorizontalAlignment::Stretch), PropertyCategory::Layout, false });
    list.push_back({ "VerticalAlignment", PropertyValue(layout::VerticalAlignment::Stretch), PropertyCategory::Layout, false });
    list.push_back({ "Visibility", PropertyValue(layout::Visibility::Visible), PropertyCategory::Common, false });
    list.push_back({ "IsEnabled", PropertyValue(true), PropertyCategory::Common, false });
    return list;
}

auto CreateControlProperties() -> std::vector<PropertyDescriptor> {
    auto list = CreateUIElementProperties();
    list.push_back({ "Background", PropertyValue(core::Color{ 0, 0, 0, 0 }), PropertyCategory::Appearance, false });
    list.push_back({ "Foreground", PropertyValue(core::Color{ 0, 0, 0, 255 }), PropertyCategory::Appearance, false });
    list.push_back({ "Padding", PropertyValue(core::Thickness(0.0f, 0.0f, 0.0f, 0.0f)), PropertyCategory::Layout, false });
    list.push_back({ "FontFamily", PropertyValue(std::string("Segoe UI")), PropertyCategory::Text, false });
    list.push_back({ "FontSize", PropertyValue(14.0), PropertyCategory::Text, false });
    list.push_back({ "FontWeight", PropertyValue(std::int32_t(400)), PropertyCategory::Text, false });
    list.push_back({ "BorderBrush", PropertyValue(core::Color{ 0, 0, 0, 255 }), PropertyCategory::Appearance, false });
    list.push_back({ "BorderThickness", PropertyValue(core::Thickness(1.0f, 1.0f, 1.0f, 1.0f)), PropertyCategory::Appearance, false });
    list.push_back({ "AutoSize", PropertyValue(false), PropertyCategory::Layout, false });
    return list;
}

auto CreateContentControlProperties() -> std::vector<PropertyDescriptor> {
    auto list = CreateControlProperties();
    list.push_back({ "Content", PropertyValue(std::string("")), PropertyCategory::Common, false });
    return list;
}

auto BuildDescriptors(const NodeType type) -> std::vector<PropertyDescriptor> {
    switch (type) {
        case NodeType::Button: {
            return CreateContentControlProperties();
        }
        case NodeType::CheckBox: {
            auto list = CreateContentControlProperties();
            list.push_back({ "IsChecked", PropertyValue(false), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::RadioButton: {
            auto list = CreateContentControlProperties();
            list.push_back({ "IsChecked", PropertyValue(false), PropertyCategory::Behavior, false });
            list.push_back({ "GroupName", PropertyValue(std::string("")), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::TextBox: {
            auto list = CreateControlProperties();
            list.push_back({ "Text", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "Placeholder", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "IsReadOnly", PropertyValue(false), PropertyCategory::Behavior, false });
            list.push_back({ "MaxLength", PropertyValue(std::int32_t(0)), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::TextBlock: {
            auto list = CreateUIElementProperties();
            list.push_back({ "Text", PropertyValue(std::string("")), PropertyCategory::Text, false });
            list.push_back({ "FontFamily", PropertyValue(std::string("Segoe UI")), PropertyCategory::Text, false });
            list.push_back({ "FontSize", PropertyValue(14.0), PropertyCategory::Text, false });
            list.push_back({ "FontWeight", PropertyValue(std::int32_t(400)), PropertyCategory::Text, false });
            list.push_back({ "Foreground", PropertyValue(core::Color{ 0, 0, 0, 255 }), PropertyCategory::Appearance, false });
            list.push_back({ "TextWrapping", PropertyValue(false), PropertyCategory::Text, false });
            return list;
        }
        case NodeType::Slider: {
            auto list = CreateControlProperties();
            list.push_back({ "Minimum", PropertyValue(0.0), PropertyCategory::Behavior, false });
            list.push_back({ "Maximum", PropertyValue(100.0), PropertyCategory::Behavior, false });
            list.push_back({ "Value", PropertyValue(0.0), PropertyCategory::Behavior, false });
            list.push_back({ "Orientation", PropertyValue(layout::Orientation::Horizontal), PropertyCategory::Layout, false });
            return list;
        }
        case NodeType::ProgressBar: {
            auto list = CreateControlProperties();
            list.push_back({ "Minimum", PropertyValue(0.0), PropertyCategory::Behavior, false });
            list.push_back({ "Maximum", PropertyValue(100.0), PropertyCategory::Behavior, false });
            list.push_back({ "Value", PropertyValue(0.0), PropertyCategory::Behavior, false });
            list.push_back({ "Orientation", PropertyValue(layout::Orientation::Horizontal), PropertyCategory::Layout, false });
            return list;
        }
        case NodeType::Border: {
            auto list = CreateUIElementProperties();
            list.push_back({ "Background", PropertyValue(core::Color{ 0, 0, 0, 0 }), PropertyCategory::Appearance, false });
            list.push_back({ "BorderBrush", PropertyValue(core::Color{ 0, 0, 0, 255 }), PropertyCategory::Appearance, false });
            list.push_back({ "BorderThickness", PropertyValue(core::Thickness(1.0f, 1.0f, 1.0f, 1.0f)), PropertyCategory::Appearance, false });
            list.push_back({ "CornerRadius", PropertyValue(0.0), PropertyCategory::Appearance, false });
            list.push_back({ "Padding", PropertyValue(core::Thickness(0.0f, 0.0f, 0.0f, 0.0f)), PropertyCategory::Layout, false });
            return list;
        }
        case NodeType::StackPanel:
        case NodeType::VirtualizingStackPanel: {
            auto list = CreateUIElementProperties();
            list.push_back({ "Orientation", PropertyValue(layout::Orientation::Vertical), PropertyCategory::Layout, false });
            list.push_back({ "Spacing", PropertyValue(0.0), PropertyCategory::Layout, false });
            return list;
        }
        case NodeType::Canvas: {
            return CreateUIElementProperties();
        }
        case NodeType::Grid: {
            auto list = CreateUIElementProperties();
            list.push_back({ "ShowGridLines", PropertyValue(false), PropertyCategory::Appearance, false });
            return list;
        }
        case NodeType::ContentControl:
        case NodeType::ScrollViewer:
        case NodeType::Label:
        case NodeType::MenuItem: {
            return CreateContentControlProperties();
        }
        case NodeType::Popup: {
            auto list = CreateUIElementProperties();
            list.push_back({ "IsOpen", PropertyValue(false), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::ComboBox:
        case NodeType::ListBox: {
            auto list = CreateControlProperties();
            list.push_back({ "SelectedIndex", PropertyValue(std::int32_t(-1)), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::DataGrid: {
            auto list = CreateControlProperties();
            list.push_back({ "CanUserSort", PropertyValue(true), PropertyCategory::Behavior, false });
            list.push_back({ "CanUserResize", PropertyValue(true), PropertyCategory::Behavior, false });
            return list;
        }
        case NodeType::PictureBox: {
            auto list = CreateControlProperties();
            list.push_back({ "Source", PropertyValue(std::string("")), PropertyCategory::Appearance, false });
            return list;
        }
        case NodeType::Separator: {
            auto list = CreateControlProperties();
            list.push_back({ "Orientation", PropertyValue(layout::Orientation::Horizontal), PropertyCategory::Layout, false });
            return list;
        }
        case NodeType::TreeView:
        case NodeType::ContextMenu: {
            return CreateControlProperties();
        }
        case NodeType::Timer: {
            return {
                { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "IntervalMs", PropertyValue(std::int32_t(1000)), PropertyCategory::Behavior, false },
                { "IsEnabled", PropertyValue(true), PropertyCategory::Behavior, false }
            };
        }
        case NodeType::SerialPort: {
            return {
                { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "PortName", PropertyValue(std::string("COM1")), PropertyCategory::Common, false },
                { "BaudRate", PropertyValue(std::int32_t(115200)), PropertyCategory::Behavior, false },
                { "DataBits", PropertyValue(std::int32_t(8)), PropertyCategory::Behavior, false },
                { "Parity", PropertyValue(std::string("None")), PropertyCategory::Behavior, false },
                { "StopBits", PropertyValue(std::string("One")), PropertyCategory::Behavior, false },
                { "FlowControl", PropertyValue(std::string("None")), PropertyCategory::Behavior, false },
                { "ReadTimeoutMs", PropertyValue(std::int32_t(500)), PropertyCategory::Behavior, false },
                { "NewLine", PropertyValue(std::string("\n")), PropertyCategory::Behavior, false },
                { "DtrEnable", PropertyValue(false), PropertyCategory::Behavior, false },
                { "RtsEnable", PropertyValue(false), PropertyCategory::Behavior, false }
            };
        }
        case NodeType::BluetoothPort: {
            return {
                { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "DeviceAddress", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "DeviceName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "Channel", PropertyValue(std::int32_t(1)), PropertyCategory::Behavior, false },
                { "Role", PropertyValue(std::string("Client")), PropertyCategory::Behavior, false },
                { "ReadTimeoutMs", PropertyValue(std::int32_t(500)), PropertyCategory::Behavior, false },
                { "NewLine", PropertyValue(std::string("\n")), PropertyCategory::Behavior, false }
            };
        }
        case NodeType::OpenFileDialog:
        case NodeType::SaveFileDialog: {
            return {
                { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "Title", PropertyValue(std::string("Select File")), PropertyCategory::Common, false },
                { "Filter", PropertyValue(std::string("All Files (*.*)|*.*")), PropertyCategory::Common, false },
                { "InitialDirectory", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "DefaultExtension", PropertyValue(std::string("")), PropertyCategory::Common, false }
            };
        }
        case NodeType::MessageBox: {
            return {
                { "Name", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "MemberName", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "Caption", PropertyValue(std::string("Message")), PropertyCategory::Common, false },
                { "Text", PropertyValue(std::string("")), PropertyCategory::Common, false }
            };
        }
        case NodeType::FormDocument: {
            return {
                { "DocumentKind", PropertyValue(std::string("Form")), PropertyCategory::Common, false },
                { "ResultType", PropertyValue(std::string("")), PropertyCategory::Common, false },
                { "ClassName", PropertyValue(std::string("MainForm")), PropertyCategory::Common, false },
                { "TargetNamespace", PropertyValue(std::string("MyApp")), PropertyCategory::Common, false },
                { "Title", PropertyValue(std::string("Form")), PropertyCategory::Common, false },
                { "Width", PropertyValue(800.0), PropertyCategory::Layout, false },
                { "Height", PropertyValue(600.0), PropertyCategory::Layout, false },
                { "StartPosition", PropertyValue(std::string("CenterScreen")), PropertyCategory::Layout, false },
                { "WindowState", PropertyValue(std::string("Normal")), PropertyCategory::Layout, false },
                { "Background", PropertyValue(core::Color(28, 30, 36)), PropertyCategory::Appearance, false },
                { "Padding", PropertyValue(core::Thickness(16.0f)), PropertyCategory::Layout, false },
                { "DefaultTheme", PropertyValue(std::string("Dark")), PropertyCategory::Appearance, false },
                { "UseMvvm", PropertyValue(true), PropertyCategory::Behavior, false },
                { "UseIoC", PropertyValue(true), PropertyCategory::Behavior, false },
                { "Topmost", PropertyValue(false), PropertyCategory::Behavior, false },
                { "ShowInTaskbar", PropertyValue(true), PropertyCategory::Behavior, false },
                { "AutoSize", PropertyValue(false), PropertyCategory::Layout, false },
                { "AutoSizeMode", PropertyValue(std::string("GrowAndShrink")), PropertyCategory::Layout, false }
            };
        }
    }
    return CreateUIElementProperties();
}

auto CreateUIElementEvents() -> std::vector<EventDescriptor> {
    return {
        { "PointerPressed", "PointerPressed (指標按下)", "Mouse", "void(cppui::input::PointerEventArgs&)", "OnPointerPressed", false },
        { "PointerReleased", "PointerReleased (指標釋放)", "Mouse", "void(cppui::input::PointerEventArgs&)", "OnPointerReleased", false },
        { "PointerMoved", "PointerMoved (指標移動)", "Mouse", "void(cppui::input::PointerEventArgs&)", "OnPointerMoved", false },
        { "KeyDown", "KeyDown (鍵盤按下)", "Keyboard", "void(cppui::input::KeyEventArgs&)", "OnKeyDown", false },
        { "KeyUp", "KeyUp (鍵盤釋放)", "Keyboard", "void(cppui::input::KeyEventArgs&)", "OnKeyUp", false },
        { "GotFocus", "GotFocus (獲得焦點)", "Focus", "void(cppui::input::FocusEventArgs&)", "OnGotFocus", false },
        { "LostFocus", "LostFocus (失去焦點)", "Focus", "void(cppui::input::FocusEventArgs&)", "OnLostFocus", false }
    };
}

auto BuildEvents(const NodeType type) -> std::vector<EventDescriptor> {
    if (type == NodeType::FormDocument) {
        return {
            { "Load", "Load (表單載入初始化)", "Action", "void()", "OnLoad", false },
            { "Shown", "Shown (表單初次顯示)", "Action", "void()", "OnShown", false },
            { "Closing", "Closing (表單即將關閉)", "Action", "void(cppui::app::Form&, cppui::app::FormClosingEventArgs&)", "OnClosing", false },
            { "Closed", "Closed (表單已關閉)", "Action", "void(cppui::app::Form&, cppui::app::FormClosedEventArgs&)", "OnClosed", false },
            { "Activated", "Activated (表單獲得焦點作用中)", "Focus", "void()", "OnActivated", false },
            { "Deactivated", "Deactivated (表單失去焦點)", "Focus", "void()", "OnDeactivate", false }
        };
    }
    if (type == NodeType::Timer) {
        return {
            { "Tick", "Tick (計時器觸發)", "Behavior", "void(cppui::app::Timer&)", "OnTick", false }
        };
    }
    if (type == NodeType::SerialPort || type == NodeType::BluetoothPort) {
        return {
            { "DataReceived", "DataReceived (收到資料)", "Communication", "void(const std::vector<std::uint8_t>&)", "OnDataReceived", false },
            { "ErrorReceived", "ErrorReceived (通訊錯誤)", "Communication", "void(const cppui::io::IoError&)", "OnErrorReceived", false },
            { "ConnectionChanged", "ConnectionChanged (連線狀態變更)", "Communication", "void(bool)", "OnConnectionChanged", false }
        };
    }
    if (type == NodeType::OpenFileDialog || type == NodeType::SaveFileDialog) {
        return {};
    }
    if (type == NodeType::MessageBox) {
        return {};
    }

    auto list = CreateUIElementEvents();

    switch (type) {
        case NodeType::Button:
            list.insert(list.begin(), { "Click", "Click (點擊事件)", "Action", "void(cppui::controls::Button&)", "OnClick", false });
            list.insert(list.begin() + 1, { "Command", "Command (MVVM 命令綁定)", "Action", "ICommand", "Command", true });
            break;
        case NodeType::MenuItem:
            list.insert(list.begin(), { "Click", "Click (點擊事件)", "Action", "void()", "OnClick", false });
            list.insert(list.begin() + 1, { "Command", "Command (MVVM 命令綁定)", "Action", "ICommand", "Command", true });
            break;
        case NodeType::CheckBox:
        case NodeType::RadioButton:
            list.insert(list.begin(), { "CheckedChanged", "CheckedChanged (核取狀態變更)", "Behavior", "void(bool)", "OnCheckedChanged", false });
            list.insert(list.begin() + 1, { "Click", "Click (點擊事件)", "Action", "void()", "OnClick", false });
            break;
        case NodeType::TextBox:
            list.insert(list.begin(), { "TextChanged", "TextChanged (文字變更)", "Text", "void(compat::string_view)", "OnTextChanged", false });
            break;
        case NodeType::Slider:
        case NodeType::ProgressBar:
            list.insert(list.begin(), { "ValueChanged", "ValueChanged (數值變更)", "Behavior", "void(float)", "OnValueChanged", false });
            break;
        case NodeType::ComboBox:
            list.insert(list.begin(), { "SelectionChanged", "SelectionChanged (選取項目變更)", "Behavior", "void(cppui::controls::ComboBox&, std::int32_t)", "AddSelectionChangedHandler", false });
            break;
        case NodeType::ListBox:
            list.insert(list.begin(), { "SelectionChanged", "SelectionChanged (選取項目變更)", "Behavior", "void(std::int32_t)", "OnSelectedIndexChanged", false });
            break;
        case NodeType::DataGrid:
            list.insert(list.begin(), { "SelectionChanged", "SelectionChanged (選取項目變更)", "Behavior", "void(std::int32_t)", "OnSelectedIndexChanged", false });
            list.insert(list.begin() + 1, { "Sort", "Sort (欄位排序)", "Behavior", "void(std::size_t, cppui::controls::DataGridSortDirection)", "OnSort", false });
            break;
        case NodeType::TreeView:
            list.insert(list.begin(), { "SelectedItemChanged", "SelectedItemChanged (節點選取變更)", "Behavior", "void(cppui::controls::TreeViewItem*)", "OnSelectedItemChanged", false });
            break;
        default:
            break;
    }

    return list;
}

constexpr std::array<NodeType, 31> kAllNodeTypes = {
    NodeType::FormDocument, NodeType::Canvas, NodeType::StackPanel, NodeType::VirtualizingStackPanel,
    NodeType::Grid, NodeType::Border, NodeType::ContentControl, NodeType::ScrollViewer, NodeType::Popup,
    NodeType::TreeView, NodeType::ContextMenu, NodeType::MenuItem, NodeType::Button, NodeType::CheckBox,
    NodeType::ComboBox, NodeType::DataGrid, NodeType::Label, NodeType::ListBox, NodeType::PictureBox,
    NodeType::ProgressBar, NodeType::RadioButton, NodeType::Separator, NodeType::Slider, NodeType::TextBlock,
    NodeType::TextBox, NodeType::Timer, NodeType::SerialPort, NodeType::BluetoothPort,
    NodeType::OpenFileDialog, NodeType::SaveFileDialog, NodeType::MessageBox
};

auto GetPropertyMap() -> const std::unordered_map<NodeType, std::vector<PropertyDescriptor>>& {
    static const auto s_map = []() -> std::unordered_map<NodeType, std::vector<PropertyDescriptor>> {
        std::unordered_map<NodeType, std::vector<PropertyDescriptor>> map;
        for (const NodeType t : kAllNodeTypes) {
            map[t] = BuildDescriptors(t);
        }
        return map;
    }();
    return s_map;
}

auto GetEventMap() -> const std::unordered_map<NodeType, std::vector<EventDescriptor>>& {
    static const auto s_map = []() -> std::unordered_map<NodeType, std::vector<EventDescriptor>> {
        std::unordered_map<NodeType, std::vector<EventDescriptor>> map;
        for (const NodeType t : kAllNodeTypes) {
            map[t] = BuildEvents(t);
        }
        return map;
    }();
    return s_map;
}

// Generic declarative intersection helper using fold_left and ranges::any_of
// 通用宣告式交集計算輔助函式，採用 fold_left 與 ranges::any_of
template <typename Item, typename GetListFn, typename GetKeyFn>
auto ComputeIntersectionByKey(
    const std::vector<NodeType>& types,
    GetListFn getList,
    GetKeyFn getKey
) -> std::vector<Item> {
    if (types.empty()) {
        return {};
    }

    return compat::ranges::fold_left(
        types | compat::views::drop(1),
        getList(types[0]),
        [&](const std::vector<Item>& acc, const NodeType t) -> std::vector<Item> {
            if (acc.empty()) {
                return {};
            }
            const auto& currentList = getList(t);
            std::vector<Item> next;
            for (const auto& item : acc | compat::views::filter([&](const Item& candidate) -> bool {
                     return compat::ranges::any_of(currentList, [&](const Item& cur) -> bool {
                         return getKey(cur) == getKey(candidate);
                     });
                 })) {
                next.push_back(item);
            }
            return next;
        }
    );
}

} // anonymous namespace

auto InheritanceMetadataRegistry::GetDescriptorsForType(const NodeType type) -> const std::vector<PropertyDescriptor>& {
    const auto& map = GetPropertyMap();
    if (const auto it = map.find(type); it != map.end()) {
        return it->second;
    }
    static const std::vector<PropertyDescriptor> s_empty;
    return s_empty;
}

auto InheritanceMetadataRegistry::GetEventDescriptorsForType(const NodeType type) -> const std::vector<EventDescriptor>& {
    const auto& map = GetEventMap();
    if (const auto it = map.find(type); it != map.end()) {
        return it->second;
    }
    static const std::vector<EventDescriptor> s_empty;
    return s_empty;
}

auto InheritanceMetadataRegistry::ComputePropertyIntersection(
    const std::vector<NodeType>& types
) -> std::vector<PropertyDescriptor> {
    return ComputeIntersectionByKey<PropertyDescriptor>(
        types,
        [](const NodeType t) -> const std::vector<PropertyDescriptor>& {
            return GetDescriptorsForType(t);
        },
        [](const PropertyDescriptor& d) noexcept -> const std::string& {
            return d.name;
        }
    );
}

auto InheritanceMetadataRegistry::ComputeEventIntersection(
    const std::vector<NodeType>& types
) -> std::vector<EventDescriptor> {
    return ComputeIntersectionByKey<EventDescriptor>(
        types,
        [](const NodeType t) -> const std::vector<EventDescriptor>& {
            return GetEventDescriptorsForType(t);
        },
        [](const EventDescriptor& d) noexcept -> const std::string& {
            return d.eventName;
        }
    );
}

auto InheritanceMetadataRegistry::GetAttachedPropertiesForParent(
    const compat::optional<NodeType> parentType
) -> std::vector<PropertyDescriptor> {
    std::vector<PropertyDescriptor> list;

    if (parentType.has_value()) {
        if (*parentType == NodeType::Canvas) {
            list.push_back({ "Canvas.Left", PropertyValue(0.0), PropertyCategory::Layout, false });
            list.push_back({ "Canvas.Top", PropertyValue(0.0), PropertyCategory::Layout, false });
        } else if (*parentType == NodeType::Grid) {
            list.push_back({ "Grid.Row", PropertyValue(std::int32_t(0)), PropertyCategory::Layout, false });
            list.push_back({ "Grid.Column", PropertyValue(std::int32_t(0)), PropertyCategory::Layout, false });
            list.push_back({ "Grid.RowSpan", PropertyValue(std::int32_t(1)), PropertyCategory::Layout, false });
            list.push_back({ "Grid.ColumnSpan", PropertyValue(std::int32_t(1)), PropertyCategory::Layout, false });
        }
    }

    list.push_back({ "ToolTip.Text", PropertyValue(std::string("")), PropertyCategory::Common, false });
    return list;
}

auto InheritanceMetadataRegistry::GenerateDefaultHandlerName(
    const compat::string_view nodeName,
    const compat::string_view eventName
) -> std::string {
    std::string baseName;
    if (!nodeName.empty()) {
        baseName = std::string(nodeName);
        if (std::islower(static_cast<std::uint8_t>(baseName[0]))) {
            baseName[0] = static_cast<char>(std::toupper(static_cast<std::uint8_t>(baseName[0])));
        }
    }

    if (baseName.empty()) {
        return "On" + std::string(eventName);
    }

    return "On" + baseName + std::string(eventName);
}

auto InheritanceMetadataRegistry::GetFriendlyTypeName(const PropertyValue& val) -> std::string {
    if (val.Is<bool>()) return "bool";
    if (val.Is<std::int32_t>() || val.Is<std::int64_t>()) return "integer";
    if (val.Is<double>()) return "double";
    if (val.Is<std::string>()) return "string";
    if (val.Is<core::Thickness>()) return "Thickness";
    if (val.Is<core::Color>()) return "Color";
    if (val.Is<BrushDescriptor>()) return "Brush";
    if (val.Is<layout::HorizontalAlignment>()) return "HorizontalAlignment";
    if (val.Is<layout::VerticalAlignment>()) return "VerticalAlignment";
    if (val.Is<layout::Orientation>()) return "Orientation";
    if (val.Is<layout::Visibility>()) return "Visibility";
    if (val.Is<ThemeTokenRef>()) return "ThemeToken";
    return std::string(val.GetTypeName());
}

auto InheritanceMetadataRegistry::GetEnumOptions(const compat::string_view propName) -> std::vector<std::string> {
    if (propName == "FontWeight") {
        return { "Thin", "ExtraLight", "Light", "SemiLight", "Normal", "Medium", "SemiBold", "Bold", "ExtraBold", "Black", "ExtraBlack" };
    }
    if (propName == "FontFamily") {
        return { "Segoe UI", "Arial", "Consolas", "Microsoft JhengHei", "Tahoma", "Times New Roman" };
    }
    if (propName == "HorizontalAlignment") {
        return { "Left", "Center", "Right", "Stretch" };
    }
    if (propName == "VerticalAlignment") {
        return { "Top", "Center", "Bottom", "Stretch" };
    }
    if (propName == "Orientation") {
        return { "Horizontal", "Vertical" };
    }
    if (propName == "Visibility") {
        return { "Visible", "Hidden", "Collapsed" };
    }
    if (propName == "StartPosition") {
        return { "CenterScreen", "Manual", "WindowsDefaultLocation" };
    }
    if (propName == "WindowState") {
        return { "Normal", "Maximized", "Minimized" };
    }
    if (propName == "DefaultTheme") {
        return { "Dark", "Light" };
    }
    if (propName == "AutoSizeMode") {
        return { "GrowAndShrink", "GrowOnly" };
    }
    if (propName == "DocumentKind") {
        return { "Form", "Page" };
    }
    if (propName == "BaudRate") {
        return { "9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600" };
    }
    if (propName == "DataBits") {
        return { "5", "6", "7", "8" };
    }
    if (propName == "Parity") {
        return { "None", "Odd", "Even", "Mark", "Space" };
    }
    if (propName == "StopBits") {
        return { "One", "OnePointFive", "Two" };
    }
    if (propName == "FlowControl") {
        return { "None", "HardwareRtsCts", "SoftwareXonXoff" };
    }
    if (propName == "Role") {
        return { "Client", "Server" };
    }
    return {};
}

auto InheritanceMetadataRegistry::GetThemeTokenSuggestions(const compat::string_view propName) -> std::vector<std::string> {
    if (propName == "Background" || propName == "Foreground" || propName == "BorderBrush") {
        return {
            "accentPrimary",
            "accentHover",
            "accentPressed",
            "controlBackground",
            "controlBackgroundHover",
            "surfaceDefault",
            "textPrimary",
            "textSecondary",
            "borderDefault",
            "focusBorder"
        };
    }
    if (propName == "Margin" || propName == "Padding" || propName == "Spacing" ||
        propName == "CornerRadius" || propName == "BorderThickness") {
        return {
            "spacingXs",
            "spacingSm",
            "spacingMd",
            "spacingLg",
            "spacingXl",
            "cornerRadiusSm",
            "cornerRadiusMd",
            "cornerRadiusLg",
            "borderThicknessThin",
            "borderThicknessMedium"
        };
    }
    if (propName == "FontFamily" || propName == "FontSize") {
        return {
            "fontFamilyDefault",
            "fontFamilyMonospace",
            "fontSizeCaption",
            "fontSizeBody",
            "fontSizeSubheading",
            "fontSizeHeading",
            "fontSizeTitle"
        };
    }
    return {};
}

} // namespace inspector
} // namespace designer
} // namespace cppui
