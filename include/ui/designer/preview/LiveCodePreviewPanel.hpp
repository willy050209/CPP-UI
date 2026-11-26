// filepath: include/ui/designer/preview/LiveCodePreviewPanel.hpp
/**
 * @file LiveCodePreviewPanel.hpp
 * @brief Embedded live code preview panel reacting to AST changes and mapping SourceMap spans.
 *        CPPUI Designer 即時代碼預覽面板 (LiveCodePreviewPanel)。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/controls/Control.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/surface/SelectionModel.hpp"
#include "ui/designer/codegen/CodegenTypes.hpp"

namespace cppui {
namespace designer {
namespace preview {

/// <summary>
/// Live code preview tab view mode enumeration.
/// 即時代碼預覽檢視模式列舉 (PreviewViewMode)。
/// </summary>
enum class PreviewViewMode : std::uint8_t {
    FluentDsl          = 0, // Declarative Fluent DSL snippet / 宣告式 Fluent DSL 代碼片段
    ClassicDesignerHpp = 1, // MainForm.designer.hpp declarations & init / 設計器成員宣告與初始化
    ClassicHeader      = 2, // MainForm.hpp user logic header / 使用者邏輯標頭檔
    ClassicSource      = 3, // MainForm.cpp user implementation / 使用者實作檔
    CMakeLists         = 4  // CMakeLists.txt build script / 構建腳本
};

/// <summary>
/// Live code preview panel control (LiveCodePreviewPanel).
/// Subscribes to AST change signals, regenerates five code formats in real time,
/// and supports SourceMap bidirectional line-range highlighting for selected controls.
/// Encapsulated with deep const-propagating Pimpl idiom.
/// 即時代碼預覽面板主控制項 (LiveCodePreviewPanel)。
/// 訂閱 AST 領域模型異動匯流排，即時重構 5 種代碼格式，
/// 並透過 SourceMap 雙向索引實現當前選取控制項之行號自動高亮定位。
/// 採用現代深常數性 Pimpl 模式封裝。
/// </summary>
class CPPUI_API LiveCodePreviewPanel : public controls::Control {
public:
    /// <summary>
    /// Constructs a LiveCodePreviewPanel instance.
    /// 建構即時代碼預覽面板實例。
    /// </summary>
    /// <param name="document">Form document AST root pointer. / 表單文件 AST 根指標。</param>
    /// <param name="selectionModel">Selection model pointer. / 選取模型指標。</param>
    explicit LiveCodePreviewPanel(
        FormDocumentNode* document = nullptr,
        surface::SelectionModel* selectionModel = nullptr
    );

    /// <summary>
    /// Virtual destructor defined in .cpp where Impl is complete.
    /// 虛擬解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~LiveCodePreviewPanel() override;

    LiveCodePreviewPanel(const LiveCodePreviewPanel&) = delete;
    auto operator=(const LiveCodePreviewPanel&) -> LiveCodePreviewPanel& = delete;
    LiveCodePreviewPanel(LiveCodePreviewPanel&&) = delete;
    auto operator=(LiveCodePreviewPanel&&) -> LiveCodePreviewPanel& = delete;

    // --- External Model Attachment / 外部模型關聯掛載 ---

    /// <summary>
    /// Attaches a FormDocumentNode and subscribes to AST mutation signals.
    /// 設定表單文件 AST 並訂閱異動訊號。
    /// </summary>
    /// <param name="document">Form document pointer. / 表單文件指標。</param>
    auto SetDocument(FormDocumentNode* document) -> void;

    /// <summary>
    /// Returns the attached FormDocumentNode pointer.
    /// 取得目前連結之表單文件指標。
    /// </summary>
    /// <returns>FormDocumentNode pointer. / 表單文件指標。</returns>
    COMPAT_NODISCARD auto GetDocument() const noexcept -> FormDocumentNode*;

    /// <summary>
    /// Attaches a SelectionModel for SourceMap span lookup.
    /// 設定選取模型以支援 SourceMap 行號查詢。
    /// </summary>
    /// <param name="selectionModel">Selection model pointer. / 選取模型指標。</param>
    auto SetSelectionModel(surface::SelectionModel* selectionModel) -> void;

    /// <summary>
    /// Returns the attached SelectionModel pointer.
    /// 取得目前連結之選取模型指標。
    /// </summary>
    /// <returns>SelectionModel pointer. / 選取模型指標。</returns>
    COMPAT_NODISCARD auto GetSelectionModel() const noexcept -> surface::SelectionModel*;

    // --- View Mode & Code Access / 檢視模式與代碼存取 ---

    /// <summary>
    /// Sets the active preview view mode.
    /// 設定當前檢視模式。
    /// </summary>
    /// <param name="mode">Preview view mode enumeration. / 檢視模式列舉。</param>
    auto SetViewMode(PreviewViewMode mode) -> void;

    /// <summary>
    /// Returns the active preview view mode.
    /// 取得當前檢視模式。
    /// </summary>
    /// <returns>Current PreviewViewMode. / 當前檢視模式。</returns>
    COMPAT_NODISCARD auto GetViewMode() const noexcept -> PreviewViewMode;

    /// <summary>
    /// Returns the generated code text for the active view mode.
    /// 取得當前檢視模式下生成的代碼文字。
    /// </summary>
    /// <returns>Const reference to active code text. / 作用中代碼文字常數參照。</returns>
    COMPAT_NODISCARD auto GetActiveCodeText() const noexcept -> const std::string&;

    /// <summary>
    /// Forces immediate regeneration of all code formats and updates cache.
    /// 強制立即重新生成全格式代碼並更新快取。
    /// </summary>
    auto Refresh() -> void;

    // --- SourceMap Bidirectional Line Highlighting / SourceMap 雙向行號高亮 ---

    /// <summary>
    /// Returns the code line span in ClassicDesignerHpp for the primary selected node.
    /// 依據當前選取之節點取得在 ClassicDesignerHpp 中的代碼行號高亮範圍。
    /// </summary>
    /// <returns>SourceSpan if selected and mapped, otherwise nullopt. / 若有選取且映射成功回傳行號範圍，否則回傳 nullopt。</returns>
    COMPAT_NODISCARD auto GetHighlightedSpan() const -> compat::optional<codegen::SourceSpan>;

    /// <summary>
    /// Queries the code line span in ClassicDesignerHpp for a specific node UUID.
    /// 查詢指定 UUID 節點在 ClassicDesignerHpp 中的行號範圍。
    /// </summary>
    /// <param name="nodeUuid">Immutable node UUID view. / 節點不可變 UUID。</param>
    /// <returns>SourceSpan if mapped, otherwise nullopt. / 行號範圍，若不存在為 nullopt。</returns>
    COMPAT_NODISCARD auto GetSpanForNode(compat::string_view nodeUuid) const -> compat::optional<codegen::SourceSpan>;

    // --- Reactive Notification Bus / 反應式通知通道 ---

    /// <summary>
    /// Returns the code updated signal channel carrying the active view mode and code text.
    /// 代碼重新生成完成通知通道（傳遞當前檢視模式與最新代碼）。
    /// </summary>
    /// <returns>DesignerEvent reference. / 事件通道參照。</returns>
    auto CodeUpdatedSignal() noexcept -> DesignerEvent<std::pair<PreviewViewMode, std::string>>&;

protected:
    /// <summary>
    /// Renders the lightweight inline code preview panel.
    /// 繪製簡要即時代碼預覽面板。
    /// </summary>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace preview
} // namespace designer
} // namespace cppui
