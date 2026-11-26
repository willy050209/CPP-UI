// filepath: include/ui/designer/surface/SelectionModel.hpp
/**
 * @file SelectionModel.hpp
 * @brief Design surface widget selection state machine and reactive change notification model.
 *        設計表面元件選取狀態機與反應式通知模型。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Design surface selection model managing currently selected widget UUIDs.
/// Supports single selection, multi-selection addition, removal, batch range replacement, and reactive signaling.
/// 設計表面選取模型 (SelectionModel)，負責管理當前畫布上選取的元件 UUID 清單，
/// 支援單選、多選追加、移除、批次框選與狀態異動推播。
/// </summary>
class CPPUI_API SelectionModel {
public:
    /// <summary>
    /// Constructs an empty SelectionModel.
    /// 建構空白的選取模型實例。
    /// </summary>
    SelectionModel();

    /// <summary>
    /// Destroys the SelectionModel (defined out-of-line for complete Impl type).
    /// 解構 SelectionModel（於 .cpp 完整型別處定義）。
    /// </summary>
    ~SelectionModel();

    /// <summary>
    /// Move-constructs a SelectionModel.
    /// 移動建構選取模型。
    /// </summary>
    SelectionModel(SelectionModel&& other) noexcept;

    /// <summary>
    /// Move-assigns a SelectionModel.
    /// 移動賦值選取模型。
    /// </summary>
    /// <returns>Reference to this SelectionModel. / 指向本選取模型之參照。</returns>
    auto operator=(SelectionModel&& other) noexcept -> SelectionModel&;

    SelectionModel(const SelectionModel&) = delete;
    auto operator=(const SelectionModel&) -> SelectionModel& = delete;

    /// <summary>
    /// Sets a single selected item, clearing any previously selected items.
    /// 設定單一選取項目（會清空先前已選取之項目）。
    /// </summary>
    /// <param name="nodeUuid">Node UUID string. / 節點 UUID 字串。</param>
    auto SetSelection(std::string nodeUuid) -> void;

    /// <summary>
    /// Appends an item to the selection (multi-selection mode).
    /// 追加選取項目（多選模式）。
    /// </summary>
    /// <param name="nodeUuid">Node UUID string. / 節點 UUID 字串。</param>
    auto AddToSelection(std::string nodeUuid) -> void;

    /// <summary>
    /// Removes the specified node from the selection list.
    /// 從選取清單中移除指定節點。
    /// </summary>
    /// <param name="nodeUuid">Node UUID string view. / 節點 UUID 字串視圖。</param>
    auto RemoveFromSelection(compat::string_view nodeUuid) -> void;

    /// <summary>
    /// Clears all selection state.
    /// 清空所有選取狀態。
    /// </summary>
    auto ClearSelection() -> void;

    /// <summary>
    /// Batch-sets the selection range (e.g., after rubber-band box selection).
    /// 批次設定選取範圍（例如框選完成後直接置換）。
    /// </summary>
    /// <param name="uuids">List of selected node UUIDs. / 選取節點 UUID 清單。</param>
    auto SetSelectionRange(const std::vector<std::string>& uuids) -> void;

    /// <summary>
    /// Checks whether a specific node is currently selected.
    /// 檢查特定節點是否處於選取狀態。
    /// </summary>
    /// <param name="nodeUuid">Node UUID string view. / 節點 UUID 字串視圖。</param>
    /// <returns>True if selected. / 若已選取回傳 true。</returns>
    COMPAT_NODISCARD auto IsSelected(compat::string_view nodeUuid) const noexcept -> bool;

    /// <summary>
    /// Returns the list of all currently selected node UUIDs.
    /// 取得所有當前選取之節點 UUID 清單。
    /// </summary>
    /// <returns>Const reference to the UUID list. / UUID 清單常數參照。</returns>
    COMPAT_NODISCARD auto GetSelectedUuids() const noexcept -> const std::vector<std::string>&;

    /// <summary>
    /// Returns the primary selected node UUID (typically the most recently selected item).
    /// 取得主要選取之節點 UUID（通常為最後選取或單選之項目）。
    /// </summary>
    /// <returns>Primary selected UUID, or nullopt if empty. / 主要選取 UUID，若無選取則為 nullopt。</returns>
    COMPAT_NODISCARD auto GetPrimarySelection() const -> compat::optional<std::string>;

    /// <summary>
    /// Returns the total count of currently selected widgets.
    /// 取得當前選取之元件總數。
    /// </summary>
    /// <returns>Selection count. / 選取數量。</returns>
    COMPAT_NODISCARD auto GetSelectionCount() const noexcept -> std::size_t;

    /// <summary>
    /// Returns the reactive selection changed signal bus.
    /// 反應式選取變更通知匯流排（推播最新被選取的 UUID 陣列）。
    /// </summary>
    /// <returns>DesignerEvent reference. / DesignerEvent 參照。</returns>
    auto SelectionChangedSignal() noexcept -> DesignerEvent<std::vector<std::string>>&;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace surface
} // namespace designer
} // namespace cppui
