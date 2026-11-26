// filepath: src/layout/LayoutManager.cpp
/**
 * @file LayoutManager.cpp
 * @brief Implements LayoutManager using Pimpl encapsulation and a bounded tail-recursive
 *        convergence loop with oscillation cycle protection.
 *        實作 LayoutManager（採用 Pimpl 封裝），以受限尾遞迴收斂迴圈協調排版並防禦震盪。
 */

#include "ui/layout/LayoutManager.hpp"

namespace cppui {
namespace layout {

namespace {

// Stack-safe tail-recursive layout convergence loop bounded by maxIterations
// 受 maxIterations 上限約束之堆疊安全尾遞迴排版收斂迴圈
static auto RunLayoutLoop(
    core::UIElement& root,
    const core::Size rootSize,
    const std::uint32_t iteration,
    const std::uint32_t maxIterations,
    LayoutManager::LayoutStats& stats
) -> std::uint32_t {
    const bool wasMeasureDirty = !root.IsMeasureValid();
    root.Measure(rootSize);
    if (wasMeasureDirty) {
        stats.totalMeasures++;
    }

    const bool wasArrangeDirty = !root.IsArrangeValid();
    root.Arrange(core::Rect(0.0f, 0.0f, rootSize.width, rootSize.height));
    if (wasArrangeDirty) {
        stats.totalArranges++;
    }

    const std::uint32_t nextIteration = iteration + 1;
    if ((!root.IsMeasureValid() || !root.IsArrangeValid()) && nextIteration < maxIterations) {
        // Pure tail call for convergence pass / 純尾呼叫進行下一輪收斂迭代
        return RunLayoutLoop(root, rootSize, nextIteration, maxIterations, stats);
    }

    return nextIteration;
}

} // namespace

// Private implementation state hidden from header consumers / 隱藏於實作檔之私有狀態
struct LayoutManager::Impl final {
    LayoutStats   stats;
    std::uint32_t maxIterations = kDefaultMaxLayoutIterations;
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
    const std::uint32_t completedIterations = RunLayoutLoop(
        root,
        rootSize,
        0,
        m_impl->maxIterations,
        m_impl->stats
    );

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
