// filepath: src/layout/LayoutManager.cpp
/**
 * @file LayoutManager.cpp
 * @brief Implements LayoutManager using Pimpl encapsulation, retained SoA flat node buffers,
 *        and an iterative convergence loop with oscillation cycle protection.
 *        實作 LayoutManager（採用 Pimpl 封裝），以保留容量之 SoA 平坦節點緩衝區與迭代式收斂迴圈協調排版。
 */

#include "ui/layout/LayoutManager.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace cppui {
namespace layout {

namespace {

/// <summary>
/// Structure-of-Arrays (SoA) flat index cache for dirty layout nodes inside LayoutManager::Impl.
/// Retains heap capacity across frames to minimize pointer chasing and eliminate per-frame allocations.
/// 專用於 LayoutManager 內部之數據導向 SoA 平坦節點緩衝區，跨幀保留容量以降低快取失誤與配置抖動。
/// </summary>
struct SoaLayoutBuffers final {
    static constexpr std::size_t kInitialNodeCapacity = 512;

    std::vector<core::UIElement*> elements;
    std::vector<std::int32_t>     parentIndices;
    std::vector<std::uint32_t>    childCounts;
    std::vector<float>            minWidths;
    std::vector<float>            maxWidths;
    std::vector<float>            minHeights;
    std::vector<float>            maxHeights;
    std::vector<core::Size>       desiredSizes;
    std::vector<core::Rect>       finalBounds;
    std::vector<std::uint8_t>     dirtyFlags;

    // Reusable explicit DFS stack replacing recursive flattening / 取代遞迴之顯式可複用遍歷堆疊
    std::vector<std::pair<core::UIElement*, std::int32_t>> workStack;

    SoaLayoutBuffers() {
        Reserve(kInitialNodeCapacity);
        workStack.reserve(128);
    }

    auto Reserve(const std::size_t capacity) -> void {
        elements.reserve(capacity);
        parentIndices.reserve(capacity);
        childCounts.reserve(capacity);
        minWidths.reserve(capacity);
        maxWidths.reserve(capacity);
        minHeights.reserve(capacity);
        maxHeights.reserve(capacity);
        desiredSizes.reserve(capacity);
        finalBounds.reserve(capacity);
        dirtyFlags.reserve(capacity);
    }

    auto Clear() noexcept -> void {
        elements.clear();
        parentIndices.clear();
        childCounts.clear();
        minWidths.clear();
        maxWidths.clear();
        minHeights.clear();
        maxHeights.clear();
        desiredSizes.clear();
        finalBounds.clear();
        dirtyFlags.clear();
    }

    /// <summary>
    /// Iteratively flattens dirty subtrees into contiguous SoA arrays, pruning clean branches in O(depth).
    /// 以迭代方式收集無效化子樹至 SoA 平坦陣列（自動跳過已乾淨子樹）。
    /// </summary>
    auto CaptureDirtySubtree(core::UIElement& root, const bool fullPass) -> void {
        Clear();
        workStack.clear();
        workStack.emplace_back(&root, std::int32_t{-1});

        while (!workStack.empty()) {
            const auto [elem, parentIdx] = workStack.back();
            workStack.pop_back();
            if (!elem) {
                continue;
            }

            const bool measureDirty = !elem->IsMeasureValid();
            const bool arrangeDirty = !elem->IsArrangeValid();
            const std::uint8_t flags =
                (measureDirty ? std::uint8_t{1} : std::uint8_t{0}) |
                (arrangeDirty ? std::uint8_t{2} : std::uint8_t{0});

            const auto nodeIdx = static_cast<std::int32_t>(elements.size());
            const std::size_t childCount = elem->GetVisualChildrenCount();

            elements.push_back(elem);
            parentIndices.push_back(parentIdx);
            childCounts.push_back(static_cast<std::uint32_t>(childCount));
            minWidths.push_back(elem->GetMinWidth());
            maxWidths.push_back(elem->GetMaxWidth());
            minHeights.push_back(elem->GetMinHeight());
            maxHeights.push_back(elem->GetMaxHeight());
            desiredSizes.push_back(elem->GetDesiredSize());
            finalBounds.push_back(elem->GetRenderBounds());
            dirtyFlags.push_back(flags);

            // Traverse children when this node is dirty or fullPass is requested (clean subtrees pruned in O(1))
            // 若當前節點存在排版無效或為完整遍歷，展開其子節點
            if (fullPass || flags != 0) {
                for (std::size_t i = childCount; i > 0; --i) {
                    auto* const childElem = dynamic_cast<core::UIElement*>(elem->GetVisualChild(i - 1));
                    if (childElem) {
                        workStack.emplace_back(childElem, nodeIdx);
                    }
                }
            }
        }
    }

    /// <summary>
    /// Refreshes post-layout SoA DesiredSize and FinalBounds linearly after convergence.
    /// 排版收斂後線性回寫 SoA 之期望尺寸與最終邊界框。
    /// </summary>
    auto SyncPostLayoutOutputs() noexcept -> void {
        const std::size_t count = elements.size();
        for (std::size_t i = 0; i < count; ++i) {
            const core::UIElement* const elem = elements[i];
            desiredSizes[i] = elem->GetDesiredSize();
            finalBounds[i] = elem->GetRenderBounds();
            dirtyFlags[i] =
                ((!elem->IsMeasureValid()) ? std::uint8_t{1} : std::uint8_t{0}) |
                ((!elem->IsArrangeValid()) ? std::uint8_t{2} : std::uint8_t{0});
        }
    }
};

} // namespace

// Private implementation state hidden from header consumers / 隱藏於實作檔之私有狀態
struct LayoutManager::Impl final {
    LayoutStats      stats;
    std::uint32_t    maxIterations = kDefaultMaxLayoutIterations;
    SoaLayoutBuffers soa;
    core::Size       lastRootSize{ -1.0f, -1.0f };
    core::UIElement* lastRoot = nullptr;
};

auto LayoutManager::Get() -> LayoutManager& {
    static LayoutManager instance;
    return instance;
}

LayoutManager::LayoutManager()
    : m_impl(std::make_unique<Impl>()) {}

LayoutManager::~LayoutManager() = default;

LayoutManager::LayoutManager(LayoutManager&&) noexcept = default;

auto LayoutManager::operator=(LayoutManager&&) noexcept -> LayoutManager& = default;

auto LayoutManager::UpdateLayout(core::UIElement& root, const core::Size rootSize) -> void {
    const bool rootChanged = (m_impl->lastRoot != &root) ||
        (m_impl->lastRootSize.width != rootSize.width) ||
        (m_impl->lastRootSize.height != rootSize.height);
    m_impl->lastRoot = &root;
    m_impl->lastRootSize = rootSize;

    // Populate flat SoA snapshot only for invalidated branches (or root resize)
    // 僅針對無效化分支（或根視窗尺寸改變）填充平坦 SoA 快照
    if (rootChanged || !root.IsMeasureValid() || !root.IsArrangeValid()) {
        m_impl->soa.CaptureDirtySubtree(root, rootChanged);
    }

    // Iterative layout convergence loop bounded by maxIterations (no recursion overhead)
    // 受 maxIterations 上限約束之純迭代式排版收斂迴圈，無遞迴堆疊開銷
    std::uint32_t completedIterations = 0;
    const core::Rect rootBounds(0.0f, 0.0f, rootSize.width, rootSize.height);

    while (completedIterations < m_impl->maxIterations) {
        const bool wasMeasureDirty = !root.IsMeasureValid();
        root.Measure(rootSize);
        if (wasMeasureDirty) {
            m_impl->stats.totalMeasures++;
        }

        const bool wasArrangeDirty = !root.IsArrangeValid();
        root.Arrange(rootBounds);
        if (wasArrangeDirty) {
            m_impl->stats.totalArranges++;
        }

        ++completedIterations;
        if (root.IsMeasureValid() && root.IsArrangeValid()) {
            break;
        }
    }

    if (!m_impl->soa.elements.empty()) {
        m_impl->soa.SyncPostLayoutOutputs();
    }

    if (completedIterations >= m_impl->maxIterations && (!root.IsMeasureValid() || !root.IsArrangeValid())) {
        m_impl->stats.totalOscillations++;
        compat::println(
            "Warning: Layout oscillation detected in root element after reaching iteration limit ({})",
            m_impl->maxIterations
        );
    }
}

auto LayoutManager::GetStats() const noexcept -> LayoutManager::LayoutStats {
    return m_impl->stats;
}

auto LayoutManager::ResetStats() noexcept -> void {
    m_impl->stats = LayoutStats{};
}

auto LayoutManager::GetMaxIterations() const noexcept -> std::uint32_t {
    return m_impl->maxIterations;
}

auto LayoutManager::SetMaxIterations(const std::uint32_t maxIterations) noexcept -> void {
    m_impl->maxIterations = maxIterations;
}

} // namespace layout
} // namespace cppui
