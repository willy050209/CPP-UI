// filepath: include/ui/designer/ast/ProjectDocument.hpp
/**
 * @file ProjectDocument.hpp
 * @brief Declares ProjectDocument managing multiple Form and Page documents within a single Designer project.
 *        宣告多視窗／多頁面專案容器 (ProjectDocument)，統一管理複數 Form 與 Page 文件及啟動頁設定。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Event payload emitted when a document is added, removed, activated, or set as startup.
/// 多頁面專案文件變更通知載荷。
/// </summary>
struct DocumentChangedPayload {
    std::string documentId;
    std::string className;
};

/// <summary>
/// Multi-window / multi-page Visual Form Designer project container.
/// Holds an ordered list of FormDocumentNode instances (each typed as Form or Page),
/// tracks active and startup document IDs, and broadcasts reactive notifications.
/// 多視窗／多頁面設計器專案根模型 (ProjectDocument)，管理多份 Form/Page 文件、
/// 作用中分頁與啟動視窗/頁面識別碼。
/// </summary>
class CPPUI_API ProjectDocument {
public:
    /// <summary>
    /// Constructs an empty ProjectDocument with default project name and namespace.
    /// 建構空白多頁面專案文件。
    /// </summary>
    ProjectDocument();

    /// <summary>
    /// Constructs a ProjectDocument with explicit project name and namespace.
    /// 以指定專案名稱與命名空間建構多頁面專案文件。
    /// </summary>
    /// <param name="projectName">Project name. / 專案名稱。</param>
    /// <param name="defaultNamespace">Default C++ namespace. / 預設 C++ 命名空間。</param>
    ProjectDocument(compat::string_view projectName, compat::string_view defaultNamespace);

    /// <summary>
    /// Destroys the ProjectDocument (defined in .cpp where Impl is complete).
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~ProjectDocument();

    ProjectDocument(ProjectDocument&& other) noexcept;
    auto operator=(ProjectDocument&& other) noexcept -> ProjectDocument&;

    ProjectDocument(const ProjectDocument&) = delete;
    auto operator=(const ProjectDocument&) -> ProjectDocument& = delete;

    // --- Project Metadata / 專案中繼資料 ---

    /// <summary>
    /// Gets the project name.
    /// 取得專案名稱。
    /// </summary>
    /// <returns>Project name string view. / 專案名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetProjectName() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the project name.
    /// 設定專案名稱。
    /// </summary>
    /// <param name="name">New project name. / 新專案名稱。</param>
    auto SetProjectName(compat::string_view name) -> void;

    /// <summary>
    /// Gets the default C++ namespace applied to newly created documents.
    /// 取得預設 C++ 命名空間。
    /// </summary>
    /// <returns>Namespace string view. / 命名空間字串視圖。</returns>
    COMPAT_NODISCARD auto GetDefaultNamespace() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the default C++ namespace.
    /// 設定預設 C++ 命名空間。
    /// </summary>
    /// <param name="ns">New namespace string. / 新命名空間。</param>
    auto SetDefaultNamespace(compat::string_view ns) -> void;

    // --- Document Collection Management / 文件集合管理 ---

    /// <summary>
    /// Gets the total number of documents in this project.
    /// 取得專案內文件總數。
    /// </summary>
    /// <returns>Document count. / 文件數量。</returns>
    COMPAT_NODISCARD auto GetDocumentCount() const noexcept -> std::size_t;

    /// <summary>
    /// Gets a mutable pointer to the document at index, or nullptr if out of range.
    /// 依索引取得可變文件指標，越界回傳 nullptr。
    /// </summary>
    /// <param name="index">Zero-based index. / 索引。</param>
    /// <returns>Document pointer or nullptr. / 文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetDocument(std::size_t index) noexcept -> FormDocumentNode*;

    /// <summary>
    /// Gets a const pointer to the document at index, or nullptr if out of range.
    /// 依索引取得唯讀文件指標，越界回傳 nullptr。
    /// </summary>
    /// <param name="index">Zero-based index. / 索引。</param>
    /// <returns>Const document pointer or nullptr. / 唯讀文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetDocument(std::size_t index) const noexcept -> const FormDocumentNode*;

    /// <summary>
    /// Finds a mutable document by persistent document ID.
    /// 依文件識別碼搜尋文件。
    /// </summary>
    /// <param name="docId">Document identifier. / 文件識別碼。</param>
    /// <returns>Document pointer or nullptr. / 文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindDocumentById(compat::string_view docId) noexcept -> FormDocumentNode*;

    /// <summary>
    /// Finds a const document by persistent document ID.
    /// 依文件識別碼唯讀搜尋文件。
    /// </summary>
    /// <param name="docId">Document identifier. / 文件識別碼。</param>
    /// <returns>Const document pointer or nullptr. / 唯讀文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindDocumentById(compat::string_view docId) const noexcept -> const FormDocumentNode*;

    /// <summary>
    /// Finds a mutable document by class name.
    /// 依 C++ 類別名稱搜尋文件。
    /// </summary>
    /// <param name="className">Class name string. / 類別名稱。</param>
    /// <returns>Document pointer or nullptr. / 文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindDocumentByClassName(compat::string_view className) noexcept -> FormDocumentNode*;

    /// <summary>
    /// Finds a const document by class name.
    /// 依 C++ 類別名稱唯讀搜尋文件。
    /// </summary>
    /// <param name="className">Class name string. / 類別名稱。</param>
    /// <returns>Const document pointer or nullptr. / 唯讀文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindDocumentByClassName(compat::string_view className) const noexcept -> const FormDocumentNode*;

    /// <summary>
    /// Adds an existing FormDocumentNode into the project, validating ID and class name uniqueness.
    /// 加入既有文件至專案，並檢查識別碼與類別名稱唯一性。
    /// </summary>
    /// <param name="doc">Non-null document unique_ptr. / 非空文件智慧指標。</param>
    /// <returns>Assigned document ID or DesignerError. / 加入後之文件 ID 或錯誤資訊。</returns>
    /// <exception cref="std::invalid_argument">Thrown when doc is nullptr. / 當 doc 為 nullptr 時擲出。</exception>
    auto AddDocument(std::unique_ptr<FormDocumentNode> doc) -> compat::expected<std::string, DesignerError>;

    /// <summary>
    /// Creates a new Form or Page document with an initial Canvas root and unique class name.
    /// 建立包含初始 Canvas 根容器與唯一類別名稱之新 Form 或 Page 文件。
    /// </summary>
    /// <param name="kind">Document kind (Form or Page). / 文件類型。</param>
    /// <param name="className">Optional explicit class name (empty auto-generates FormN/PageN). / 選填類別名稱。</param>
    /// <returns>Created document ID or DesignerError. / 新建文件 ID 或錯誤資訊。</returns>
    auto CreateDocument(
        DocumentKind kind,
        compat::string_view className = ""
    ) -> compat::expected<std::string, DesignerError>;

    /// <summary>
    /// Removes a document by ID; refuses to remove the last remaining document.
    /// 依識別碼移除文件；不允許移除最後一份文件。
    /// </summary>
    /// <param name="docId">Target document ID. / 目標文件 ID。</param>
    /// <returns>Empty expected on success or DesignerError. / 成功回傳空 expected 或錯誤資訊。</returns>
    auto RemoveDocument(compat::string_view docId) -> compat::expected<void, DesignerError>;

    // --- Active & Startup Tracking / 作用中與啟動文件 ---

    /// <summary>
    /// Gets the currently active document ID.
    /// 取得目前作用中文件 ID。
    /// </summary>
    /// <returns>Active document ID string view. / 作用中文件 ID。</returns>
    COMPAT_NODISCARD auto GetActiveDocumentId() const noexcept -> compat::string_view;

    /// <summary>
    /// Gets a mutable pointer to the currently active document.
    /// 取得目前作用中文件指標。
    /// </summary>
    /// <returns>Active document pointer or nullptr. / 作用中文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetActiveDocument() noexcept -> FormDocumentNode*;

    /// <summary>
    /// Gets a const pointer to the currently active document.
    /// 取得目前作用中唯讀文件指標。
    /// </summary>
    /// <returns>Const active document pointer or nullptr. / 作用中唯讀文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetActiveDocument() const noexcept -> const FormDocumentNode*;

    /// <summary>
    /// Switches the active document by ID.
    /// 依 ID 切換目前作用中文件。
    /// </summary>
    /// <param name="docId">Target document ID. / 目標文件 ID。</param>
    /// <returns>Empty expected on success or DesignerError. / 成功或錯誤資訊。</returns>
    auto SetActiveDocument(compat::string_view docId) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Gets the configured startup document ID.
    /// 取得啟動文件 ID。
    /// </summary>
    /// <returns>Startup document ID string view. / 啟動文件 ID。</returns>
    COMPAT_NODISCARD auto GetStartupDocumentId() const noexcept -> compat::string_view;

    /// <summary>
    /// Gets a mutable pointer to the startup document.
    /// 取得啟動文件指標。
    /// </summary>
    /// <returns>Startup document pointer or nullptr. / 啟動文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetStartupDocument() noexcept -> FormDocumentNode*;

    /// <summary>
    /// Gets a const pointer to the startup document.
    /// 取得啟動唯讀文件指標。
    /// </summary>
    /// <returns>Const startup document pointer or nullptr. / 啟動唯讀文件指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetStartupDocument() const noexcept -> const FormDocumentNode*;

    /// <summary>
    /// Sets the startup document by ID.
    /// 依 ID 指定啟動文件。
    /// </summary>
    /// <param name="docId">Target document ID. / 目標文件 ID。</param>
    /// <returns>Empty expected on success or DesignerError. / 成功或錯誤資訊。</returns>
    auto SetStartupDocument(compat::string_view docId) -> compat::expected<void, DesignerError>;

    // --- Reactive Signals / 反應式信號 ---

    /// <summary>
    /// Gets the document-added signal channel.
    /// 取得文件新增信號通道。
    /// </summary>
    auto DocumentAddedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>&;

    /// <summary>
    /// Gets the document-removed signal channel.
    /// 取得文件移除信號通道。
    /// </summary>
    auto DocumentRemovedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>&;

    /// <summary>
    /// Gets the active-document-changed signal channel.
    /// 取得作用中文件切換信號通道。
    /// </summary>
    auto ActiveDocumentChangedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>&;

    /// <summary>
    /// Gets the startup-document-changed signal channel.
    /// 取得啟動文件變更信號通道。
    /// </summary>
    auto StartupDocumentChangedSignal() noexcept -> DesignerEvent<DocumentChangedPayload>&;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace designer
} // namespace cppui
