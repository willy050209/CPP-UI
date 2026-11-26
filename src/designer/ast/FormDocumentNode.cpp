// filepath: src/designer/ast/FormDocumentNode.cpp
/**
 * @file FormDocumentNode.cpp
 * @brief Implementation of FormDocumentNode and reactive signal change bus encapsulation.
 *        FormDocumentNode 實作與反應式信號封裝。
 */

#include "ui/designer/ast/FormDocumentNode.hpp"
#include <utility>

namespace cppui {
namespace designer {

struct FormDocumentNode::Impl {
    FormSettings m_settings;
    std::unique_ptr<WidgetNode> m_root;

    DesignerEvent<NodeAddedPayload> m_nodeAdded;
    DesignerEvent<NodeRemovedPayload> m_nodeRemoved;
    DesignerEvent<NodeMovedPayload> m_nodeMoved;
    DesignerEvent<PropertyChangedPayload> m_propertyChanged;
    DesignerEvent<FormSettingsChangedPayload> m_settingsChanged;

    explicit Impl(FormSettings settings) : m_settings(std::move(settings)) {}
};

FormDocumentNode::FormDocumentNode()
    : m_impl(std::make_unique<Impl>(FormSettings{})) {}

FormDocumentNode::FormDocumentNode(FormSettings settings)
    : m_impl(std::make_unique<Impl>(std::move(settings))) {}

FormDocumentNode::~FormDocumentNode() = default;

FormDocumentNode::FormDocumentNode(FormDocumentNode&& other) noexcept = default;

auto FormDocumentNode::operator=(FormDocumentNode&& other) noexcept -> FormDocumentNode& = default;

auto FormDocumentNode::GetSettings() const noexcept -> const FormSettings& {
    return m_impl->m_settings;
}

auto FormDocumentNode::SetSettings(FormSettings settings) -> void {
    if (m_impl->m_settings != settings) {
        FormSettings old = m_impl->m_settings;
        m_impl->m_settings = settings;
        m_impl->m_settingsChanged.Notify({ std::move(old), std::move(settings) });
    }
}

auto FormDocumentNode::GetRoot() noexcept -> WidgetNode* {
    return m_impl->m_root.get();
}

auto FormDocumentNode::GetRoot() const noexcept -> const WidgetNode* {
    return m_impl->m_root.get();
}

auto FormDocumentNode::SetRoot(std::unique_ptr<WidgetNode> root) -> void {
    if (root) {
        root->SetParent(nullptr);
    }
    m_impl->m_root = std::move(root);
}

auto FormDocumentNode::TakeRoot() noexcept -> std::unique_ptr<WidgetNode> {
    return std::move(m_impl->m_root);
}

auto FormDocumentNode::FindByUuid(const compat::string_view uuid) noexcept -> WidgetNode* {
    if (m_impl->m_root) {
        return m_impl->m_root->FindByUuid(uuid);
    }
    return nullptr;
}

auto FormDocumentNode::FindByUuid(const compat::string_view uuid) const noexcept -> const WidgetNode* {
    if (m_impl->m_root) {
        return m_impl->m_root->FindByUuid(uuid);
    }
    return nullptr;
}

auto FormDocumentNode::FindByName(const compat::string_view name) noexcept -> WidgetNode* {
    if (m_impl->m_root) {
        return m_impl->m_root->FindByName(name);
    }
    return nullptr;
}

auto FormDocumentNode::FindByName(const compat::string_view name) const noexcept -> const WidgetNode* {
    if (m_impl->m_root) {
        return m_impl->m_root->FindByName(name);
    }
    return nullptr;
}

auto FormDocumentNode::NodeAddedSignal() noexcept -> DesignerEvent<NodeAddedPayload>& {
    return m_impl->m_nodeAdded;
}

auto FormDocumentNode::NodeRemovedSignal() noexcept -> DesignerEvent<NodeRemovedPayload>& {
    return m_impl->m_nodeRemoved;
}

auto FormDocumentNode::NodeMovedSignal() noexcept -> DesignerEvent<NodeMovedPayload>& {
    return m_impl->m_nodeMoved;
}

auto FormDocumentNode::PropertyChangedSignal() noexcept -> DesignerEvent<PropertyChangedPayload>& {
    return m_impl->m_propertyChanged;
}

auto FormDocumentNode::SettingsChangedSignal() noexcept -> DesignerEvent<FormSettingsChangedPayload>& {
    return m_impl->m_settingsChanged;
}

auto FormDocumentNode::Clone(const bool generateNewUuids) const -> std::unique_ptr<FormDocumentNode> {
    auto cloneDoc = std::make_unique<FormDocumentNode>(m_impl->m_settings);
    if (m_impl->m_root) {
        cloneDoc->SetRoot(m_impl->m_root->Clone(generateNewUuids));
    }
    return cloneDoc;
}

} // namespace designer
} // namespace cppui
