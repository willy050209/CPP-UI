// filepath: src/designer/ast/WidgetNode.cpp
/**
 * @file WidgetNode.cpp
 * @brief Implementation of WidgetNode AST tree node with Pimpl encapsulation and deep constness.
 *        WidgetNode 控制項樹節點實作 (Impl 封裝與深常數性)。
 */

#include "ui/designer/ast/WidgetNode.hpp"
#include "ui/designer/ast/CardinalityValidator.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iterator>
#include <random>
#include <sstream>
#include <utility>

namespace cppui {
namespace designer {

namespace {

static auto generateUuidV4() -> std::string {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<std::uint32_t> dis(0, 0xFFFFFFFF);

    std::array<std::uint32_t, 4> data = {
        dis(gen),
        dis(gen),
        dis(gen),
        dis(gen)
    };

    // Set UUID v4 version and variant bits / 設定 UUID v4 版本與變體
    data[1] = (data[1] & 0xFFFF0FFFU) | 0x00004000U;
    data[2] = (data[2] & 0x3FFFFFFFU) | 0x80000000U;

    std::ostringstream ss;
    ss << std::hex << std::setfill('0')
       << std::setw(8) << data[0] << "-"
       << std::setw(4) << ((data[1] >> 16) & 0xFFFFU) << "-"
       << std::setw(4) << (data[1] & 0xFFFFU) << "-"
       << std::setw(4) << ((data[2] >> 16) & 0xFFFFU) << "-"
       << std::setw(4) << (data[2] & 0xFFFFU)
       << std::setw(8) << data[3];
    return ss.str();
}

} // anonymous namespace

struct WidgetNode::Impl {
    NodeType m_type;
    std::string m_uuid;
    std::string m_name;
    WidgetNode* m_parent = nullptr;

    std::unordered_map<std::string, PropertyValue> m_properties;
    std::unordered_map<std::string, PropertyValue> m_attachedProperties;
    std::vector<std::unique_ptr<WidgetNode>> m_children;

    std::vector<layout::RowDefinition> m_rowDefinitions;
    std::vector<layout::ColumnDefinition> m_columnDefinitions;

    std::vector<EventBindingDescriptor> m_eventBindings;
    std::vector<DataBindingDescriptor> m_dataBindings;

    Impl(const NodeType type, std::string uuid, std::string name)
        : m_type(type), m_uuid(std::move(uuid)), m_name(std::move(name)) {}
};

WidgetNode::WidgetNode(const NodeType type, std::string name)
    : m_impl(std::make_unique<Impl>(type, generateUuidV4(), std::move(name))) {}

WidgetNode::WidgetNode(const NodeType type, std::string uuid, std::string name)
    : m_impl(std::make_unique<Impl>(type, std::move(uuid), std::move(name))) {}

WidgetNode::~WidgetNode() = default;

WidgetNode::WidgetNode(WidgetNode&& other) noexcept = default;

auto WidgetNode::operator=(WidgetNode&& other) noexcept -> WidgetNode& = default;

auto WidgetNode::GetType() const noexcept -> NodeType {
    return m_impl->m_type;
}

auto WidgetNode::GetUuid() const noexcept -> const std::string& {
    return m_impl->m_uuid;
}

auto WidgetNode::GetName() const noexcept -> const std::string& {
    return m_impl->m_name;
}

auto WidgetNode::SetName(std::string name) -> void {
    m_impl->m_name = std::move(name);
}

auto WidgetNode::GetCategory() const noexcept -> ContainerCategory {
    return GetContainerCategory(m_impl->m_type);
}

auto WidgetNode::SetProperty(std::string name, PropertyValue value) -> void {
    m_impl->m_properties[std::move(name)] = std::move(value);
}

auto WidgetNode::GetProperty(const compat::string_view name) const -> compat::optional<PropertyValue> {
    const auto it = m_impl->m_properties.find(std::string(name));
    if (it != m_impl->m_properties.end()) {
        return it->second;
    }
    return compat::nullopt;
}

auto WidgetNode::RemoveProperty(const compat::string_view name) -> bool {
    return m_impl->m_properties.erase(std::string(name)) > 0;
}

auto WidgetNode::GetAllProperties() const noexcept -> const std::unordered_map<std::string, PropertyValue>& {
    return m_impl->m_properties;
}

auto WidgetNode::SetAttachedProperty(std::string name, PropertyValue value) -> void {
    m_impl->m_attachedProperties[std::move(name)] = std::move(value);
}

auto WidgetNode::GetAttachedProperty(const compat::string_view name) const -> compat::optional<PropertyValue> {
    const auto it = m_impl->m_attachedProperties.find(std::string(name));
    if (it != m_impl->m_attachedProperties.end()) {
        return it->second;
    }
    return compat::nullopt;
}

auto WidgetNode::RemoveAttachedProperty(const compat::string_view name) -> bool {
    return m_impl->m_attachedProperties.erase(std::string(name)) > 0;
}

auto WidgetNode::GetAllAttachedProperties() const noexcept -> const std::unordered_map<std::string, PropertyValue>& {
    return m_impl->m_attachedProperties;
}

auto WidgetNode::GetParent() noexcept -> WidgetNode* {
    return m_impl->m_parent;
}

auto WidgetNode::GetParent() const noexcept -> const WidgetNode* {
    return m_impl->m_parent;
}

auto WidgetNode::SetParent(WidgetNode* const parent) noexcept -> void {
    m_impl->m_parent = parent;
}

auto WidgetNode::GetChildCount() const noexcept -> std::size_t {
    return m_impl->m_children.size();
}

auto WidgetNode::GetChild(const std::size_t index) noexcept -> WidgetNode* {
    if (index >= m_impl->m_children.size()) {
        return nullptr;
    }
    return m_impl->m_children[index].get();
}

auto WidgetNode::GetChild(const std::size_t index) const noexcept -> const WidgetNode* {
    if (index >= m_impl->m_children.size()) {
        return nullptr;
    }
    return m_impl->m_children[index].get();
}

auto WidgetNode::GetChildren() const noexcept -> const std::vector<std::unique_ptr<WidgetNode>>& {
    return m_impl->m_children;
}

auto WidgetNode::AddChild(std::unique_ptr<WidgetNode> child) -> compat::expected<void, DesignerError> {
    if (!child) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "Child pointer cannot be null";
        return compat::unexpected(std::move(err));
    }
    return CardinalityValidator::CanAddChild(*this, child->GetType())
        .transform([this, &child]() -> void {
            child->SetParent(this);
            m_impl->m_children.push_back(std::move(child));
        });
}

auto WidgetNode::InsertChild(std::size_t index, std::unique_ptr<WidgetNode> child) -> compat::expected<void, DesignerError> {
    if (!child) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "Child pointer cannot be null";
        return compat::unexpected(std::move(err));
    }
    return CardinalityValidator::CanAddChild(*this, child->GetType())
        .transform([this, index, &child]() -> void {
            const std::size_t clampedIndex = (index > m_impl->m_children.size())
                ? m_impl->m_children.size()
                : index;
            child->SetParent(this);
            m_impl->m_children.insert(
                m_impl->m_children.begin() + static_cast<std::ptrdiff_t>(clampedIndex),
                std::move(child)
            );
        });
}

auto WidgetNode::RemoveChild(const std::size_t index) -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError> {
    if (index >= m_impl->m_children.size()) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "Child index out of bounds during RemoveChild";
        return compat::unexpected(std::move(err));
    }
    auto node = std::move(m_impl->m_children[index]);
    node->SetParent(nullptr);
    m_impl->m_children.erase(m_impl->m_children.begin() + static_cast<std::ptrdiff_t>(index));
    return node;
}

auto WidgetNode::RemoveChildByUuid(const compat::string_view uuid) -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError> {
    const auto it = compat::ranges::find_if(
        m_impl->m_children,
        [uuid](const std::unique_ptr<WidgetNode>& child) noexcept -> bool {
            return child->GetUuid() == uuid;
        }
    );
    if (it != m_impl->m_children.end()) {
        const auto index = static_cast<std::size_t>(std::distance(m_impl->m_children.begin(), it));
        return RemoveChild(index);
    }
    DesignerError err;
    err.code = DesignerErrorCode::NodeNotFound;
    err.message = "Node with specified UUID not found in children";
    return compat::unexpected(std::move(err));
}

auto WidgetNode::IndexOfChild(const WidgetNode* const child) const noexcept -> compat::optional<std::size_t> {
    if (!child) {
        return compat::nullopt;
    }
    const auto it = compat::ranges::find_if(
        m_impl->m_children,
        [child](const std::unique_ptr<WidgetNode>& entry) noexcept -> bool {
            return entry.get() == child;
        }
    );
    if (it != m_impl->m_children.end()) {
        return static_cast<std::size_t>(std::distance(m_impl->m_children.begin(), it));
    }
    return compat::nullopt;
}

auto WidgetNode::GetRowDefinitions() const noexcept -> const std::vector<layout::RowDefinition>& {
    return m_impl->m_rowDefinitions;
}

auto WidgetNode::SetRowDefinitions(std::vector<layout::RowDefinition> defs) -> void {
    m_impl->m_rowDefinitions = std::move(defs);
}

auto WidgetNode::GetColumnDefinitions() const noexcept -> const std::vector<layout::ColumnDefinition>& {
    return m_impl->m_columnDefinitions;
}

auto WidgetNode::SetColumnDefinitions(std::vector<layout::ColumnDefinition> defs) -> void {
    m_impl->m_columnDefinitions = std::move(defs);
}

auto WidgetNode::GetEventBindings() const noexcept -> const std::vector<EventBindingDescriptor>& {
    return m_impl->m_eventBindings;
}

auto WidgetNode::AddEventBinding(EventBindingDescriptor binding) -> void {
    const auto it = compat::ranges::find_if(
        m_impl->m_eventBindings,
        [&binding](const EventBindingDescriptor& entry) noexcept -> bool {
            return entry.eventName == binding.eventName;
        }
    );
    if (it != m_impl->m_eventBindings.end()) {
        *it = std::move(binding);
        return;
    }
    m_impl->m_eventBindings.push_back(std::move(binding));
}

auto WidgetNode::RemoveEventBinding(const compat::string_view eventName) -> bool {
    const auto it = compat::ranges::find_if(
        m_impl->m_eventBindings,
        [eventName](const EventBindingDescriptor& entry) noexcept -> bool {
            return entry.eventName == eventName;
        }
    );
    if (it != m_impl->m_eventBindings.end()) {
        m_impl->m_eventBindings.erase(it);
        return true;
    }
    return false;
}

auto WidgetNode::GetDataBindings() const noexcept -> const std::vector<DataBindingDescriptor>& {
    return m_impl->m_dataBindings;
}

auto WidgetNode::AddDataBinding(DataBindingDescriptor binding) -> void {
    const auto it = compat::ranges::find_if(
        m_impl->m_dataBindings,
        [&binding](const DataBindingDescriptor& entry) noexcept -> bool {
            return entry.propertyName == binding.propertyName;
        }
    );
    if (it != m_impl->m_dataBindings.end()) {
        *it = std::move(binding);
        return;
    }
    m_impl->m_dataBindings.push_back(std::move(binding));
}

auto WidgetNode::RemoveDataBinding(const compat::string_view propertyName) -> bool {
    const auto it = compat::ranges::find_if(
        m_impl->m_dataBindings,
        [propertyName](const DataBindingDescriptor& entry) noexcept -> bool {
            return entry.propertyName == propertyName;
        }
    );
    if (it != m_impl->m_dataBindings.end()) {
        m_impl->m_dataBindings.erase(it);
        return true;
    }
    return false;
}

auto WidgetNode::FindByUuid(const compat::string_view uuid) noexcept -> WidgetNode* {
    if (m_impl->m_uuid == uuid) {
        return this;
    }
    for (auto& child : m_impl->m_children) {
        if (auto* const found = child->FindByUuid(uuid)) {
            return found;
        }
    }
    return nullptr;
}

auto WidgetNode::FindByUuid(const compat::string_view uuid) const noexcept -> const WidgetNode* {
    if (m_impl->m_uuid == uuid) {
        return this;
    }
    for (const auto& child : m_impl->m_children) {
        if (const auto* const found = child->FindByUuid(uuid)) {
            return found;
        }
    }
    return nullptr;
}

auto WidgetNode::FindByName(const compat::string_view name) noexcept -> WidgetNode* {
    if (m_impl->m_name == name) {
        return this;
    }
    for (auto& child : m_impl->m_children) {
        if (auto* const found = child->FindByName(name)) {
            return found;
        }
    }
    return nullptr;
}

auto WidgetNode::FindByName(const compat::string_view name) const noexcept -> const WidgetNode* {
    if (m_impl->m_name == name) {
        return this;
    }
    for (const auto& child : m_impl->m_children) {
        if (const auto* const found = child->FindByName(name)) {
            return found;
        }
    }
    return nullptr;
}

auto WidgetNode::Clone(const bool generateNewUuids) const -> std::unique_ptr<WidgetNode> {
    std::string newUuid = generateNewUuids ? generateUuidV4() : m_impl->m_uuid;
    auto clone = std::make_unique<WidgetNode>(m_impl->m_type, std::move(newUuid), m_impl->m_name);

    clone->m_impl->m_properties = m_impl->m_properties;
    clone->m_impl->m_attachedProperties = m_impl->m_attachedProperties;
    clone->m_impl->m_rowDefinitions = m_impl->m_rowDefinitions;
    clone->m_impl->m_columnDefinitions = m_impl->m_columnDefinitions;
    clone->m_impl->m_eventBindings = m_impl->m_eventBindings;
    clone->m_impl->m_dataBindings = m_impl->m_dataBindings;

    for (const auto& child : m_impl->m_children) {
        auto childClone = child->Clone(generateNewUuids);
        childClone->SetParent(clone.get());
        clone->m_impl->m_children.push_back(std::move(childClone));
    }

    return clone;
}

} // namespace designer
} // namespace cppui
