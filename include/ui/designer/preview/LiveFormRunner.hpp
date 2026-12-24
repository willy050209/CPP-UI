// filepath: include/ui/designer/preview/LiveFormRunner.hpp
/**
 * @file LiveFormRunner.hpp
 * @brief AST-to-live UIElement instantiation factory and live modal preview runner.
 *        CPPUI Designer AST 表單實例化工廠與真實試運行模式 (LiveFormRunner)。
 */

#pragma once

#include <functional>
#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/app/Form.hpp"
#include "ui/app/Page.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/ast/WidgetNode.hpp"

namespace cppui {
namespace designer {
namespace preview {

/// <summary>
/// Live run event callback delegate type (passing triggered node UUID and event name).
/// 即時運行事件回呼函式型別（傳遞觸發之節點 UUID 與事件名稱）。
/// </summary>
using LiveEventCallback = std::function<void(const std::string& nodeUuid, const std::string& eventName)>;

/// <summary>
/// Live form instantiation and preview runner (LiveFormRunner).
/// Instantiates a clean runtime UIElement tree and app::Form free of design-time adorners,
/// supporting interactive clicks, FocusManager navigation, popups, AutoSize, and theme switching.
/// 即時表單實例化與試運行器 (LiveFormRunner)，提供零設計期干擾的純淨真實 UIElement 控制項樹實例化工廠，
/// 支援使用者直接進行按鈕點擊、FocusManager 焦點導覽、彈出層測試、AutoSize 與主題即時切換。
/// </summary>
class CPPUI_API LiveFormRunner {
public:
    /// <summary>
    /// Recursively instantiates a WidgetNode and its subtree into real CppUI UIElement objects.
    /// 將單一 WidgetNode（及其子樹）遞迴轉換為真實的 CppUI UIElement 元件實例。
    /// </summary>
    /// <param name="node">AST widget node reference. / AST 節點參考。</param>
    /// <param name="eventCallback">Optional event notification callback. / 可選之事件觸發回呼函式。</param>
    /// <returns>Instantiated UIElement shared pointer. / 實例化之 UIElement 智慧指標。</returns>
    COMPAT_NODISCARD static auto CreateWidget(
        const WidgetNode& node,
        LiveEventCallback eventCallback = nullptr
    ) -> std::shared_ptr<core::UIElement>;

    /// <summary>
    /// Assembles a decoupled runtime app::Page from a FormDocumentNode AST.
    /// 依據 AST 根節點組裝解耦之真實 app::Page 畫面實例（不含視窗外殼）。
    /// </summary>
    /// <param name="doc">Document AST reference. / 文件 AST。</param>
    /// <param name="eventCallback">Optional event notification callback. / 可選之事件觸發回呼函式。</param>
    /// <returns>Instantiated Page shared pointer. / 實例化之 Page 智慧指標。</returns>
    COMPAT_NODISCARD static auto CreatePage(
        const FormDocumentNode& doc,
        LiveEventCallback eventCallback = nullptr
    ) -> std::shared_ptr<app::Page>;

    /// <summary>
    /// Assembles a complete runtime app::Form window from a FormDocumentNode AST.
    /// When doc is a Page document, automatically wraps it inside app::PageHostForm.
    /// 依據表單文件 AST 根節點組裝真實 app::Form 視窗；若文件為 Page 則自動以 PageHostForm 包裝。
    /// </summary>
    /// <param name="doc">Form document AST reference. / 表單文件 AST。</param>
    /// <param name="eventCallback">Optional event notification callback. / 可選之事件觸發回呼函式。</param>
    /// <returns>Instantiated Form shared pointer. / 實例化之 Form 智慧指標。</returns>
    COMPAT_NODISCARD static auto CreateForm(
        const FormDocumentNode& doc,
        LiveEventCallback eventCallback = nullptr
    ) -> std::shared_ptr<app::Form>;

    /// <summary>
    /// Launches the live preview form as a modal dialog.
    /// 以模態方式啟動真實表單試運行視窗 (Live Run Modal)。
    /// </summary>
    /// <param name="doc">Form document AST reference. / 表單文件 AST。</param>
    /// <param name="owner">Optional owner form pointer. / 可選之父表單指標。</param>
    /// <param name="eventCallback">Optional event notification callback. / 可選之事件回呼函式。</param>
    /// <returns>DialogResult from the modal session. / 對話框操作結果。</returns>
    static auto RunModal(
        const FormDocumentNode& doc,
        std::shared_ptr<app::Form> owner = nullptr,
        LiveEventCallback eventCallback = nullptr
    ) -> app::DialogResult;
};

} // namespace preview
} // namespace designer
} // namespace cppui
