// filepath: include/ui/designer/preview/CodePreviewWindow.hpp
/**
 * @file CodePreviewWindow.hpp
 * @brief Standalone syntax-highlighted live C++ code preview window for the visual form designer.
 *        視覺化表單設計器獨立即時代碼預覽視窗 (CodePreviewWindow)。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/app/Form.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/surface/SelectionModel.hpp"
#include "ui/designer/preview/LiveCodePreviewPanel.hpp"

namespace cppui {
namespace designer {
namespace preview {

/// <summary>
/// Standalone live code preview window (CodePreviewWindow).
/// Provides syntax highlighting, line numbers, five code format tabs, zoom, and clipboard copy.
/// Encapsulated with deep const-propagating Pimpl idiom.
/// 獨立即時代碼預覽視窗 (CodePreviewWindow)，提供語法高亮、行號顯示、五種架構程式碼分頁切換與代碼複製功能。
/// 採用現代深常數性 Pimpl 慣用法封裝。
/// </summary>
class CPPUI_API CodePreviewWindow : public app::Form {
public:
    /// <summary>
    /// Constructs a standalone CodePreviewWindow instance.
    /// 建構獨立代碼預覽視窗實例。
    /// </summary>
    /// <param name="document">Form document AST root pointer. / 表單文件 AST 根指標。</param>
    /// <param name="selectionModel">Selection model pointer. / 選取模型指標。</param>
    explicit CodePreviewWindow(
        FormDocumentNode* document = nullptr,
        surface::SelectionModel* selectionModel = nullptr
    );

    /// <summary>
    /// Virtual destructor defined in .cpp where Impl is complete.
    /// 虛擬解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~CodePreviewWindow() override;

    CodePreviewWindow(const CodePreviewWindow&) = delete;
    auto operator=(const CodePreviewWindow&) -> CodePreviewWindow& = delete;
    CodePreviewWindow(CodePreviewWindow&&) = delete;
    auto operator=(CodePreviewWindow&&) -> CodePreviewWindow& = delete;

    /// <summary>
    /// Attaches a FormDocumentNode reference, reconnects signals, and regenerates code.
    /// 設定表單文件 AST 參照並重新生成代碼。
    /// </summary>
    /// <param name="document">Form document pointer. / 文件指標。</param>
    auto SetDocument(FormDocumentNode* document) -> void;

    /// <summary>
    /// Switches the active code tab view mode.
    /// 設定當前代碼分頁檢視模式。
    /// </summary>
    /// <param name="mode">Preview view mode. / 預覽模式。</param>
    auto SetViewMode(PreviewViewMode mode) -> void;

    /// <summary>
    /// Returns the currently active preview view mode.
    /// 取得當前檢視模式。
    /// </summary>
    /// <returns>Active PreviewViewMode. / PreviewViewMode 列舉。</returns>
    COMPAT_NODISCARD auto GetViewMode() const noexcept -> PreviewViewMode;

    /// <summary>
    /// Forces immediate code regeneration and re-highlighting.
    /// 強制立即更新並重新著色代碼。
    /// </summary>
    auto RefreshCode() -> void;

    /// <summary>
    /// Returns the plain text code of the currently active tab.
    /// 取得當前分頁之純文字代碼。
    /// </summary>
    /// <returns>Code string view. / 代碼字串視圖。</returns>
    COMPAT_NODISCARD auto GetCurrentCode() const noexcept -> compat::string_view;

    /// <summary>
    /// Copies the currently active tab code to the system clipboard.
    /// 複製當前分頁代碼至系統剪貼簿。
    /// </summary>
    auto CopyCodeToClipboard() -> void;

    struct Impl;

private:
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace preview
} // namespace designer
} // namespace cppui
