// filepath: src/designer/surface/SelectionModel.cpp
/**
 * @file SelectionModel.cpp
 * @brief Implementation of the design surface selection state machine with Pimpl and zero-allocation lookups.
 *        設計表面選取模型實作，採用 Pimpl 封裝與零配置透明雜湊查詢。
 */

#include "ui/designer/surface/SelectionModel.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <functional>
#include <unordered_set>
#include <utility>

namespace cppui {
namespace designer {
namespace surface {

namespace {

// Transparent hash functor enabling zero-allocation string_view lookups
// 透明雜湊函式物件，支援對 unordered_set 進行零配置 string_view 查詢
struct StringHash final {
    using is_transparent = void;

    [[nodiscard]] auto operator()(const compat::string_view sv) const noexcept -> std::size_t {
        return std::hash<compat::string_view>{}(sv);
    }
};

} // anonymous namespace

struct SelectionModel::Impl final {
    // Ordered list of selected widget UUIDs (back is primary) / 依序排列之選取節點 UUID 清單（尾端為主要選取）
    std::vector<std::string> selectedUuids;
    // Fast lookup set with transparent string_view hashing / 支援透明 string_view 查詢之快速雜湊集合
    std::unordered_set<std::string, StringHash, std::equal_to<>> selectedSet;
    // Reactive change bus / 反應式選取變更訊號匯流排
    DesignerEvent<std::vector<std::string>> selectionChangedSignal;

    auto NotifyChanged() -> void {
        selectionChangedSignal.Notify(selectedUuids);
    }
};

SelectionModel::SelectionModel() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor and move operations where Impl is complete
// 於 Impl 為完整型別處定義解構子與移動操作
SelectionModel::~SelectionModel() = default;
SelectionModel::SelectionModel(SelectionModel&& other) noexcept = default;
auto SelectionModel::operator=(SelectionModel&& other) noexcept -> SelectionModel& = default;

auto SelectionModel::SetSelection(std::string nodeUuid) -> void {
    if (m_impl->selectedUuids.size() == 1 && m_impl->selectedUuids[0] == nodeUuid) {
        return; // Unchanged / 無變更
    }

    m_impl->selectedUuids.clear();
    m_impl->selectedSet.clear();

    if (!nodeUuid.empty()) {
        m_impl->selectedSet.insert(nodeUuid);
        m_impl->selectedUuids.push_back(std::move(nodeUuid));
    }

    m_impl->NotifyChanged();
}

auto SelectionModel::AddToSelection(std::string nodeUuid) -> void {
    if (nodeUuid.empty() || m_impl->selectedSet.find(nodeUuid) != m_impl->selectedSet.end()) {
        return;
    }

    m_impl->selectedSet.insert(nodeUuid);
    m_impl->selectedUuids.push_back(std::move(nodeUuid));
    m_impl->NotifyChanged();
}

auto SelectionModel::RemoveFromSelection(const compat::string_view nodeUuid) -> void {
    const auto it = m_impl->selectedSet.find(nodeUuid);
    if (it == m_impl->selectedSet.end()) {
        return;
    }

    m_impl->selectedSet.erase(it);
    auto& uuids = m_impl->selectedUuids;
    uuids.erase(std::remove(uuids.begin(), uuids.end(), nodeUuid), uuids.end());

    m_impl->NotifyChanged();
}

auto SelectionModel::ClearSelection() -> void {
    if (m_impl->selectedUuids.empty()) {
        return;
    }

    m_impl->selectedUuids.clear();
    m_impl->selectedSet.clear();
    m_impl->NotifyChanged();
}

auto SelectionModel::SetSelectionRange(const std::vector<std::string>& uuids) -> void {
    m_impl->selectedUuids.clear();
    m_impl->selectedSet.clear();

    for (const auto& id : uuids) {
        if (!id.empty() && m_impl->selectedSet.insert(id).second) {
            m_impl->selectedUuids.push_back(id);
        }
    }

    m_impl->NotifyChanged();
}

auto SelectionModel::IsSelected(const compat::string_view nodeUuid) const noexcept -> bool {
    return m_impl->selectedSet.find(nodeUuid) != m_impl->selectedSet.end();
}

auto SelectionModel::GetSelectedUuids() const noexcept -> const std::vector<std::string>& {
    return m_impl->selectedUuids;
}

auto SelectionModel::GetPrimarySelection() const -> compat::optional<std::string> {
    if (m_impl->selectedUuids.empty()) {
        return compat::nullopt;
    }
    return m_impl->selectedUuids.back();
}

auto SelectionModel::GetSelectionCount() const noexcept -> std::size_t {
    return m_impl->selectedUuids.size();
}

auto SelectionModel::SelectionChangedSignal() noexcept -> DesignerEvent<std::vector<std::string>>& {
    return m_impl->selectionChangedSignal;
}

} // namespace surface
} // namespace designer
} // namespace cppui
