// filepath: include/ui/designer/inspector/InspectorPanel.hpp
/**
 * @file InspectorPanel.hpp
 * @brief Property and event inspector control supporting multi-selection intersection, mixed states,
 *        context-aware attached properties, theme tokens, event auto-naming, and MacroCommand Undo/Redo.
 *        CPPUI Designer 屬性與事件檢查器主控制項 (InspectorPanel)。
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/controls/Control.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/commands/CommandHistoryManager.hpp"
#include "ui/designer/surface/SelectionModel.hpp"
#include "ui/designer/inspector/InspectorTypes.hpp"

namespace cppui {
namespace designer {
namespace inspector {

/// <summary>
/// Reactive payload emitted when a property is modified in the inspector.
/// 屬性變更通知載荷 (PropertyChangePayload)。
/// </summary>
struct PropertyChangePayload {
    // Modified property name / 變更之屬性名稱
    std::string propertyName;
    // New property value / 新屬性值
    PropertyValue value;
};

/// <summary>
/// Reactive payload emitted when an event binding is modified in the inspector.
/// 事件變更通知載荷 (EventChangePayload)。
/// </summary>
struct EventChangePayload {
    // Modified event name / 變更之事件名稱
    std::string eventName;
    // Bound handler name or empty if unbound / 綁定之處理常式名稱（解除綁定時為空）
    std::string handlerName;
};

/// <summary>
/// Property and event inspector main control (InspectorPanel).
/// Encapsulates single/multi-selection property intersection, mixed value state machine,
/// context-aware attached properties, theme token integration, event auto-naming, and batch MacroCommand Undo/Redo.
/// Uses modern Pimpl with deep const propagation (compat::propagate_const) for ABI stability.
/// 屬性與事件檢查器主控制項 (InspectorPanel)。
/// 封裝單選/多選屬性交集計算、多重數值 (Mixed) 狀態機、動態附加屬性感測、
/// 主題 Token 整合、事件自動命名與批次 MacroCommand Undo/Redo 連動。
/// 採用現代 Pimpl 慣用法與深常數性指標 (compat::propagate_const) 確保 ABI 穩定性。
/// </summary>
class CPPUI_API InspectorPanel : public controls::Control {
public:
    /// <summary>
    /// Constructs an InspectorPanel instance.
    /// 建構檢查器面板實例。
    /// </summary>
    /// <param name="document">Form document AST root pointer. / 表單文件 AST 根指標。</param>
    /// <param name="historyManager">Undo/Redo command history manager pointer. / Undo/Redo 歷史命令管理員指標。</param>
    /// <param name="selectionModel">Canvas selection model pointer. / 畫布選取狀態模型指標。</param>
    explicit InspectorPanel(
        FormDocumentNode* document = nullptr,
        CommandHistoryManager* historyManager = nullptr,
        surface::SelectionModel* selectionModel = nullptr
    );

    /// <summary>
    /// Virtual destructor defined in .cpp where Impl is complete.
    /// 虛擬解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~InspectorPanel() override;

    InspectorPanel(const InspectorPanel&) = delete;
    auto operator=(const InspectorPanel&) -> InspectorPanel& = delete;
    InspectorPanel(InspectorPanel&&) = delete;
    auto operator=(InspectorPanel&&) -> InspectorPanel& = delete;

    // --- External Model Attachments / 外部模型關聯掛載 ---

    /// <summary>
    /// Attaches a FormDocumentNode to the inspector.
    /// 設定檢查器連結之表單文件。
    /// </summary>
    /// <param name="document">Form document AST pointer. / 表單文件指標。</param>
    auto SetDocument(FormDocumentNode* document) -> void;

    /// <summary>
    /// Returns the attached FormDocumentNode pointer.
    /// 取得目前連結之表單文件指標。
    /// </summary>
    /// <returns>FormDocumentNode pointer. / 表單文件指標。</returns>
    COMPAT_NODISCARD auto GetDocument() const noexcept -> FormDocumentNode*;

    /// <summary>
    /// Attaches a CommandHistoryManager to the inspector.
    /// 設定 Undo/Redo 歷史命令管理員。
    /// </summary>
    /// <param name="historyManager">History manager pointer. / 命令歷史管理員指標。</param>
    auto SetHistoryManager(CommandHistoryManager* historyManager) -> void;

    /// <summary>
    /// Returns the attached CommandHistoryManager pointer.
    /// 取得目前連結之歷史命令管理員指標。
    /// </summary>
    /// <returns>CommandHistoryManager pointer. / 命令歷史管理員指標。</returns>
    COMPAT_NODISCARD auto GetHistoryManager() const noexcept -> CommandHistoryManager*;

    /// <summary>
    /// Attaches a SelectionModel and subscribes to selection changes.
    /// 設定選取模型並訂閱選取異動訊號。
    /// </summary>
    /// <param name="selectionModel">Selection model pointer. / 選取模型指標。</param>
    auto SetSelectionModel(surface::SelectionModel* selectionModel) -> void;

    /// <summary>
    /// Returns the attached SelectionModel pointer.
    /// 取得目前連結之選取模型指標。
    /// </summary>
    /// <returns>SelectionModel pointer. / 選取模型指標。</returns>
    COMPAT_NODISCARD auto GetSelectionModel() const noexcept -> surface::SelectionModel*;

    // --- Tab & Filter Management / 分頁與搜尋篩選 ---

    /// <summary>
    /// Switches the active inspector tab (Properties or Events).
    /// 切換作用中檢查器分頁（屬性或事件）。
    /// </summary>
    /// <param name="tab">Target tab enumeration. / 目標分頁列舉。</param>
    auto SetCurrentTab(InspectorTab tab) -> void;

    /// <summary>
    /// Returns the currently active inspector tab.
    /// 取得當前作用中之分頁模式。
    /// </summary>
    /// <returns>Active InspectorTab. / 作用中 InspectorTab。</returns>
    COMPAT_NODISCARD auto GetCurrentTab() const noexcept -> InspectorTab;

    /// <summary>
    /// Sets the search filter text and updates the search TextBox.
    /// 設定搜尋過濾文字並同步更新搜尋輸入框。
    /// </summary>
    /// <param name="filter">Filter text view. / 過濾關鍵字視圖。</param>
    auto SetFilterText(compat::string_view filter) -> void;

    /// <summary>
    /// Returns the current search filter text.
    /// 取得目前搜尋過濾文字。
    /// </summary>
    /// <returns>Const reference to filter text. / 過濾字串常數參照。</returns>
    COMPAT_NODISCARD auto GetFilterText() const noexcept -> const std::string&;

    // --- Property & Event Queries / 屬性與事件清單查詢 (依當前選取與搜尋條件動態計算) ---

    /// <summary>
    /// Computes and returns the inspected properties for current selection and filter.
    /// 取得目前選取節點之受檢屬性清單（已依分類排序、附加屬性注入與搜尋過濾）。
    /// </summary>
    /// <returns>Vector of InspectedProperty items. / 受檢屬性清單。</returns>
    COMPAT_NODISCARD auto GetInspectedProperties() const -> std::vector<InspectedProperty>;

    /// <summary>
    /// Computes and returns the inspected events and commands for current selection and filter.
    /// 取得目前選取節點之受檢事件與 Command 清單。
    /// </summary>
    /// <returns>Vector of EventBindingState items. / 事件綁定狀態清單。</returns>
    COMPAT_NODISCARD auto GetInspectedEvents() const -> std::vector<EventBindingState>;

    /// <summary>
    /// Finds a specific inspected property by name.
    /// 取得指定名稱之受檢屬性。
    /// </summary>
    /// <param name="name">Property name to search. / 欲尋找之屬性名稱。</param>
    /// <returns>InspectedProperty if found, otherwise nullopt. / 找到回傳受檢屬性，否則為 nullopt。</returns>
    COMPAT_NODISCARD auto FindProperty(compat::string_view name) const -> compat::optional<InspectedProperty>;

    // --- Property Modification & Undo/Redo Integration / 屬性修改與 Undo/Redo 整合 ---

    /// <summary>
    /// Modifies a property on selected nodes (or FormDocument when selection is empty).
    /// Aggregates multi-node edits into a single MacroCommand on the history stack.
    /// 修改目前選取節點之屬性數值；多選狀態下自動聚合為單一 MacroCommand 推入歷史堆疊。
    /// </summary>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <param name="newValue">New property value. / 新屬性值。</param>
    /// <returns>True if applied successfully. / 若成功套用傳回 true。</returns>
    auto ChangeProperty(compat::string_view propName, const PropertyValue& newValue) -> bool;

    /// <summary>
    /// Modifies an attached property (e.g., Canvas.Left, Grid.Row) on selected nodes.
    /// 修改目前選取節點之附加屬性數值（如 Canvas.Left, Grid.Row）。
    /// </summary>
    /// <param name="propName">Attached property name. / 附加屬性名稱。</param>
    /// <param name="newValue">New property value. / 新屬性值。</param>
    /// <returns>True if applied successfully. / 若成功套用傳回 true。</returns>
    auto ChangeAttachedProperty(compat::string_view propName, const PropertyValue& newValue) -> bool;

    /// <summary>
    /// Resets the specified property back to its metadata default value.
    /// 將指定屬性重設為其預設值 (Reset to Default)。
    /// </summary>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <returns>True if reset succeeded. / 若成功重設傳回 true。</returns>
    auto ResetPropertyToDefault(compat::string_view propName) -> bool;

    // --- Event Binding Operations / 事件綁定操作 ---

    /// <summary>
    /// Binds an event handler name to the specified event on selected nodes.
    /// 為目前選取節點綁定事件處理常式名稱。
    /// </summary>
    /// <param name="eventName">Event name. / 事件名稱。</param>
    /// <param name="handlerName">Custom or suggested handler name. / 自訂或建議之處理常式名稱。</param>
    /// <returns>True if binding succeeded. / 若成功綁定傳回 true。</returns>
    auto BindEvent(compat::string_view eventName, compat::string_view handlerName) -> bool;

    /// <summary>
    /// Unbinds the specified event on selected nodes.
    /// 解除目前選取節點指定事件之綁定。
    /// </summary>
    /// <param name="eventName">Event name. / 事件名稱。</param>
    /// <returns>True if unbinding succeeded. / 若成功解除傳回 true。</returns>
    auto UnbindEvent(compat::string_view eventName) -> bool;

    /// <summary>
    /// Auto-generates a standard handler name and binds it to the event (e.g. "OnSubmitBtnClick").
    /// 自動為目前選取節點生成標準命名之處理常式並完成綁定（例如 "OnSubmitBtnClick"）。
    /// </summary>
    /// <param name="eventName">Event name. / 事件名稱。</param>
    /// <returns>Generated handler name, or empty if binding failed. / 生成的處理常式名稱。</returns>
    auto AutoBindEvent(compat::string_view eventName) -> std::string;

    // --- Reactive Event Signal Channels / 響應式事件通知通道 (DesignerEvent) ---

    /// <summary>
    /// Returns the property changed reactive signal channel.
    /// 屬性值變更通知事件通道。
    /// </summary>
    /// <returns>DesignerEvent reference. / 事件通道參照。</returns>
    auto PropertyChangedSignal() noexcept -> DesignerEvent<PropertyChangePayload>&;

    /// <summary>
    /// Returns the event binding changed reactive signal channel.
    /// 事件綁定變更通知事件通道。
    /// </summary>
    /// <returns>DesignerEvent reference. / 事件通道參照。</returns>
    auto EventChangedSignal() noexcept -> DesignerEvent<EventChangePayload>&;

    /// <summary>
    /// Returns the active tab changed reactive signal channel.
    /// 分頁切換通知事件通道。
    /// </summary>
    /// <returns>DesignerEvent reference. / 事件通道參照。</returns>
    auto TabChangedSignal() noexcept -> DesignerEvent<InspectorTab>&;

    /// <summary>
    /// Sets the inspector font zoom scale factor.
    /// 設定檢查器字體縮放比例。
    /// </summary>
    /// <param name="scale">Zoom scale factor (default 1.0f). / 縮放倍率 (預設 1.0f)。</param>
    auto SetFontScale(float scale) -> void;

    /// <summary>
    /// Returns the current inspector font zoom scale factor.
    /// 取得檢查器當前字體縮放比例。
    /// </summary>
    /// <returns>Zoom scale factor. / 縮放倍率。</returns>
    COMPAT_NODISCARD auto GetFontScale() const noexcept -> float;

    /// <summary>
    /// Measures child controls during the layout measure pass.
    /// 覆寫排版測量階段，計算子元件期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 元件期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the search TextBox and inline property editor during layout arrangement.
    /// 覆寫排版排列階段，定位搜尋輸入框與動態行內屬性編輯器。
    /// </summary>
    /// <param name="finalSize">Final arranged size. / 最終配置尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Applies theme tokens to the inspector and its child controls.
    /// 套用主題規格代幣至檢查器及其子控制項。
    /// </summary>
    /// <param name="theme">Theme reference to apply. / 欲套用之 Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

protected:
    /// <summary>
    /// Renders inspector header, tabs, categorized rows, scrollbar, and dropdown overlay.
    /// 繪製檢查器標頭、分頁列、分類屬性與事件清單、捲軸與下拉選單。
    /// </summary>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Core pointer pressed handler for tab switching, inline editing, and dropdown selection.
    /// 核心指標按下處理常式，支援分頁切換、行內編輯與下拉選單。
    /// </summary>
    auto OnPointerPressedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer wheel handler for vertical scrolling.
    /// 核心指標滾輪處理常式，支援垂直捲動。
    /// </summary>
    auto OnPointerWheelCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core key down handler for Escape and Enter during inline editing.
    /// 核心按鍵按下處理常式，處理行內編輯之 Escape 與 Enter。
    /// </summary>
    auto OnKeyDownCore(input::KeyEventArgs& e) -> void override;

    /// <summary>
    /// Core text input handler.
    /// 核心文字輸入處理常式。
    /// </summary>
    auto OnTextInputCore(input::TextInputEventArgs& e) -> void override;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace inspector
} // namespace designer
} // namespace cppui
