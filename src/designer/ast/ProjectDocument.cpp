// filepath: src/designer/ast/ProjectDocument.cpp
/**
 * @file ProjectDocument.cpp
 * @brief Implements ProjectDocument managing multiple Form and Page documents,
 *        unique class naming, startup/active tracking, and reactive signals.
 *        實作多視窗／多頁面專案文件容器 (ProjectDocument)。
 */

#include "ui/designer/ast/ProjectDocument.hpp"
#include "ui/designer/ast/IdentifierValidator.hpp"
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace designer {

namespace {

auto generateUniqueClassName(const ProjectDocument& project, const DocumentKind kind) -> std::string {
    const std::string prefix = (kind == DocumentKind::Page) ? "Page" : "Form";
    std::size_t index = 1U;
    while (true) {
        const std::string candidate = prefix + std::to_string(index++);
        if (!project.FindDocumentByClassName(candidate)) {
            return candidate;
        }
    }
}

} // namespace

struct ProjectDocument::Impl final {
    std::string projectName = "MyCppUIApp";
    std::string defaultNamespace = "MyApp";
    std::vector<std::unique_ptr<FormDocumentNode>> documents;
    std::string activeDocumentId{};
    std::string startupDocumentId{};

    DesignerEvent<DocumentChangedPayload> onAdded;
    DesignerEvent<DocumentChangedPayload> onRemoved;
    DesignerEvent<DocumentChangedPayload> onActiveChanged;
    DesignerEvent<DocumentChangedPayload> onStartupChanged;
};

ProjectDocument::ProjectDocument()
    : m_impl(std::make_unique<Impl>()) {}

ProjectDocument::ProjectDocument(const compat::string_view projectName, const compat::string_view defaultNamespace)
    : m_impl(std::make_unique<Impl>()) {
    SetProjectName(projectName);
    SetDefaultNamespace(defaultNamespace);
}

ProjectDocument::~ProjectDocument() = default;
ProjectDocument::ProjectDocument(ProjectDocument&& other) noexcept = default;
auto ProjectDocument::operator=(ProjectDocument&& other) noexcept -> ProjectDocument& = default;

auto ProjectDocument::GetProjectName() const noexcept -> compat::string_view {
    return m_impl->projectName;
}

auto ProjectDocument::SetProjectName(const compat::string_view name) -> void {
    m_impl->projectName.assign(name.data(), name.size());
}

auto ProjectDocument::GetDefaultNamespace() const noexcept -> compat::string_view {
    return m_impl->defaultNamespace;
}

auto ProjectDocument::SetDefaultNamespace(const compat::string_view ns) -> void {
    m_impl->defaultNamespace.assign(ns.data(), ns.size());
}

auto ProjectDocument::GetDocumentCount() const noexcept -> std::size_t {
    return m_impl->documents.size();
}

auto ProjectDocument::GetDocument(const std::size_t index) noexcept -> FormDocumentNode* {
    if (index >= m_impl->documents.size()) {
        return nullptr;
    }
    return m_impl->documents[index].get();
}

auto ProjectDocument::GetDocument(const std::size_t index) const noexcept -> const FormDocumentNode* {
    if (index >= m_impl->documents.size()) {
        return nullptr;
    }
    return m_impl->documents[index].get();
}

auto ProjectDocument::FindDocumentById(const compat::string_view docId) noexcept -> FormDocumentNode* {
    for (const auto& doc : m_impl->documents) {
        if (doc->GetDocumentId() == docId) {
            return doc.get();
        }
    }
    return nullptr;
}

auto ProjectDocument::FindDocumentById(const compat::string_view docId) const noexcept -> const FormDocumentNode* {
    for (const auto& doc : m_impl->documents) {
        if (doc->GetDocumentId() == docId) {
            return doc.get();
        }
    }
    return nullptr;
}

auto ProjectDocument::FindDocumentByClassName(const compat::string_view className) noexcept -> FormDocumentNode* {
    for (const auto& doc : m_impl->documents) {
        if (doc->GetSettings().className == className) {
            return doc.get();
        }
    }
    return nullptr;
}

auto ProjectDocument::FindDocumentByClassName(const compat::string_view className) const noexcept -> const FormDocumentNode* {
    for (const auto& doc : m_impl->documents) {
        if (doc->GetSettings().className == className) {
            return doc.get();
        }
    }
    return nullptr;
}

auto ProjectDocument::AddDocument(std::unique_ptr<FormDocumentNode> doc) -> compat::expected<std::string, DesignerError> {
    if (!doc) {
        throw std::invalid_argument("ProjectDocument::AddDocument: doc cannot be nullptr.");
    }
    const std::string docId = doc->GetDocumentId();
    const std::string className = doc->GetSettings().className;
    if (className.empty()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "Document className cannot be empty.";
        return compat::unexpected(std::move(err));
    }
    if (FindDocumentById(docId) != nullptr) {
        DesignerError err;
        err.code = DesignerErrorCode::DuplicateIdentifier;
        err.message = "Duplicate document ID: " + docId;
        return compat::unexpected(std::move(err));
    }
    if (FindDocumentByClassName(className) != nullptr) {
        DesignerError err;
        err.code = DesignerErrorCode::DuplicateIdentifier;
        err.message = "Duplicate document className: " + className;
        return compat::unexpected(std::move(err));
    }

    m_impl->documents.push_back(std::move(doc));
    if (m_impl->activeDocumentId.empty()) {
        m_impl->activeDocumentId = docId;
    }
    if (m_impl->startupDocumentId.empty()) {
        m_impl->startupDocumentId = docId;
    }
    m_impl->onAdded.Notify({ docId, className });
    return docId;
}

auto ProjectDocument::CreateDocument(
    const DocumentKind kind,
    const compat::string_view className
) -> compat::expected<std::string, DesignerError> {
    const std::string resolvedName = className.empty()
        ? generateUniqueClassName(*this, kind)
        : std::string(className.data(), className.size());

    const auto validRes = IdentifierValidator::ValidateIdentifier(resolvedName);
    if (!validRes.has_value()) {
        return compat::unexpected(validRes.error());
    }

    FormSettings settings;
    settings.documentKind = kind;
    settings.className = resolvedName;
    settings.targetNamespace = m_impl->defaultNamespace;
    settings.title = resolvedName;
    settings.initialSize = (kind == DocumentKind::Page)
        ? core::Size(640.0f, 480.0f)
        : core::Size(800.0f, 600.0f);

    auto doc = std::make_unique<FormDocumentNode>(std::move(settings));
    auto root = std::make_unique<WidgetNode>(NodeType::Canvas, "rootCanvas");
    doc->SetRoot(std::move(root));
    return AddDocument(std::move(doc));
}

auto ProjectDocument::RemoveDocument(const compat::string_view docId) -> compat::expected<void, DesignerError> {
    if (m_impl->documents.size() <= 1U) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidNode;
        err.message = "Cannot remove the last remaining document in the project.";
        return compat::unexpected(std::move(err));
    }

    const auto it = std::find_if(
        m_impl->documents.begin(),
        m_impl->documents.end(),
        [docId](const std::unique_ptr<FormDocumentNode>& d) noexcept -> bool {
            return d->GetDocumentId() == docId;
        }
    );
    if (it == m_impl->documents.end()) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "Document not found: " + std::string(docId.data(), docId.size());
        return compat::unexpected(std::move(err));
    }

    const std::string removedId = (*it)->GetDocumentId();
    const std::string removedName = (*it)->GetSettings().className;
    m_impl->documents.erase(it);

    const std::string fallbackId = m_impl->documents.front()->GetDocumentId();
    const std::string fallbackName = m_impl->documents.front()->GetSettings().className;
    if (m_impl->activeDocumentId == removedId) {
        m_impl->activeDocumentId = fallbackId;
        m_impl->onActiveChanged.Notify({ fallbackId, fallbackName });
    }
    if (m_impl->startupDocumentId == removedId) {
        m_impl->startupDocumentId = fallbackId;
        m_impl->onStartupChanged.Notify({ fallbackId, fallbackName });
    }
    m_impl->onRemoved.Notify({ removedId, removedName });
    return {};
}

auto ProjectDocument::GetActiveDocumentId() const noexcept -> compat::string_view {
    return m_impl->activeDocumentId;
}

auto ProjectDocument::GetActiveDocument() noexcept -> FormDocumentNode* {
    return FindDocumentById(m_impl->activeDocumentId);
}

auto ProjectDocument::GetActiveDocument() const noexcept -> const FormDocumentNode* {
    return FindDocumentById(m_impl->activeDocumentId);
}

auto ProjectDocument::SetActiveDocument(const compat::string_view docId) -> compat::expected<void, DesignerError> {
    FormDocumentNode* const doc = FindDocumentById(docId);
    if (!doc) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "Active document not found: " + std::string(docId.data(), docId.size());
        return compat::unexpected(std::move(err));
    }
    if (m_impl->activeDocumentId != doc->GetDocumentId()) {
        m_impl->activeDocumentId = doc->GetDocumentId();
        m_impl->onActiveChanged.Notify({ m_impl->activeDocumentId, doc->GetSettings().className });
    }
    return {};
}

auto ProjectDocument::GetStartupDocumentId() const noexcept -> compat::string_view {
    return m_impl->startupDocumentId;
}

auto ProjectDocument::GetStartupDocument() noexcept -> FormDocumentNode* {
    return FindDocumentById(m_impl->startupDocumentId);
}

auto ProjectDocument::GetStartupDocument() const noexcept -> const FormDocumentNode* {
    return FindDocumentById(m_impl->startupDocumentId);
}

auto ProjectDocument::SetStartupDocument(const compat::string_view docId) -> compat::expected<void, DesignerError> {
    FormDocumentNode* const doc = FindDocumentById(docId);
    if (!doc) {
        DesignerError err;
        err.code = DesignerErrorCode::NodeNotFound;
        err.message = "Startup document not found: " + std::string(docId.data(), docId.size());
        return compat::unexpected(std::move(err));
    }
    if (m_impl->startupDocumentId != doc->GetDocumentId()) {
        m_impl->startupDocumentId = doc->GetDocumentId();
        m_impl->onStartupChanged.Notify({ m_impl->startupDocumentId, doc->GetSettings().className });
    }
    return {};
}

auto ProjectDocument::DocumentAddedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>& {
    return m_impl->onAdded;
}

auto ProjectDocument::DocumentRemovedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>& {
    return m_impl->onRemoved;
}

auto ProjectDocument::ActiveDocumentChangedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>& {
    return m_impl->onActiveChanged;
}

auto ProjectDocument::StartupDocumentChangedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>& {
    return m_impl->onStartupChanged;
}

} // namespace designer
} // namespace cppui
