// filepath: tools/designer/DesignerMainWindow.hpp
/**
 * @file DesignerMainWindow.hpp
 * @brief Main IDE window for the official standalone CPPUI visual form designer.
 *        CPPUI 官方獨立視覺化表單設計器主視窗 (DesignerMainWindow)。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/app/Form.hpp"

namespace cppui {
namespace designer {
class FormDocumentNode;
class ProjectDocument;

namespace tool {

/// <summary>
/// Main window of the official CPPUI visual form designer (DesignerMainWindow).
/// Integrates the top toolbar, left toolbox and hierarchy tree, center design surface,
/// and right type-safe property/event inspector using deep const-propagating Pimpl.
/// CPPUI 官方視覺化表單設計器主視窗 (DesignerMainWindow)。
/// 整合頂部工具列、左側控制項工具箱與階層樹、中央視覺化設計畫布、
/// 以及右側型別安全屬性與事件檢查器。採用現代 Pimpl 慣用法與深常數性封裝。
/// </summary>
class DesignerMainWindow : public app::Form {
public:
    /// <summary>
    /// Constructs a DesignerMainWindow instance.
    /// 建構設計器主視窗實例。
    /// </summary>
    DesignerMainWindow();

    /// <summary>
    /// Destroys the DesignerMainWindow (defined in .cpp where Impl is complete).
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~DesignerMainWindow() override;

    DesignerMainWindow(const DesignerMainWindow&) = delete;
    auto operator=(const DesignerMainWindow&) -> DesignerMainWindow& = delete;
    DesignerMainWindow(DesignerMainWindow&&) = delete;
    auto operator=(DesignerMainWindow&&) -> DesignerMainWindow& = delete;

    /// <summary>
    /// Returns the active form/page document AST instance.
    /// 取得設計器當前作用中之表單/頁面文件實例。
    /// </summary>
    /// <returns>FormDocumentNode reference. / FormDocumentNode 參照。</returns>
    COMPAT_NODISCARD auto GetDocument() noexcept -> FormDocumentNode&;

    /// <summary>
    /// Returns the multi-window / multi-page ProjectDocument instance.
    /// 取得設計器多視窗／多頁面專案文件實例。
    /// </summary>
    /// <returns>ProjectDocument reference. / ProjectDocument 參照。</returns>
    COMPAT_NODISCARD auto GetProject() noexcept -> ProjectDocument&;

    /// <summary>
    /// Launches live preview execution mode (Live Run).
    /// 觸發真實試運行模式 (Live Run)。
    /// </summary>
    auto TriggerLiveRun() -> void;

    /// <summary>
    /// Toggles between Dark and Light UI themes.
    /// 觸發切換深色/淺色主題。
    /// </summary>
    auto ToggleTheme() -> void;

    /// <summary>
    /// Opens the standalone live code preview window.
    /// 觸發彈出獨立即時代碼預覽視窗。
    /// </summary>
    auto TriggerCodePreview() -> void;

    /// <summary>
    /// Exports the current form document as a standalone CMake project.
    /// 觸發專案 CMake 匯出。
    /// </summary>
    auto TriggerExportProject() -> void;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace tool
} // namespace designer
} // namespace cppui
