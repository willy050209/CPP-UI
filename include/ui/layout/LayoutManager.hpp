// filepath: include/ui/layout/LayoutManager.hpp
/**
 * @file LayoutManager.hpp
 * @brief Top-level layout coordinator orchestrating Measure/Arrange convergence passes
 *        and oscillation cycle defense via Pimpl encapsulation.
 *        頂層排版調度管理器，協調 Measure 與 Arrange 排版週期、震盪防護與統計追蹤（採用 Pimpl 封裝）。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Top-level layout coordinator managing Measure and Arrange cycles with convergence limits and oscillation defense.
/// 頂層排版調度管理器 (LayoutManager)，負責協調 Measure 與 Arrange 雙階段排版週期，具備收斂迭代上限與震盪迴圈防護。
/// </summary>
class LayoutManager {
public:
    // Default maximum layout convergence iterations (128) / 預設最大排版收斂迭代次數 (128)
    static COMPAT_INLINE_VAR constexpr std::uint32_t kDefaultMaxLayoutIterations = 128;

    /// <summary>
    /// Layout pass execution statistics structure.
    /// 排版次數統計資訊結構。
    /// </summary>
    struct LayoutStats {
        // Total Measure passes executed / 累計 Measure 次數
        std::uint64_t totalMeasures = 0;
        // Total Arrange passes executed / 累計 Arrange 次數
        std::uint64_t totalArranges = 0;
        // Total detected oscillation loop events / 累計偵測到的排版震盪次數
        std::uint64_t totalOscillations = 0;
    };

    /// <summary>
    /// Gets the global singleton instance of LayoutManager.
    /// 取得排版管理器全域單例。
    /// </summary>
    /// <returns>Reference to the LayoutManager singleton. / LayoutManager 引用。</returns>
    static auto Get() -> LayoutManager&;

    /// <summary>
    /// Constructs a LayoutManager instance.
    /// 建構 LayoutManager 實例。
    /// </summary>
    LayoutManager();

    /// <summary>
    /// Destroys the LayoutManager instance.
    /// 解構 LayoutManager 實例。
    /// </summary>
    ~LayoutManager();

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    LayoutManager(LayoutManager&&) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <returns>Reference to this LayoutManager. / 本身實例引用。</returns>
    auto operator=(LayoutManager&&) noexcept -> LayoutManager&;

    LayoutManager(const LayoutManager&) = delete;
    auto operator=(const LayoutManager&) -> LayoutManager& = delete;

    /// <summary>
    /// Executes top-level root layout updates until convergence or the iteration limit is reached.
    /// 執行頂層根節點排版更新，持續迭代直到排版收斂或達到安全上限。
    /// </summary>
    /// <param name="root">Root element of the layout tree. / 排版樹根節點引用。</param>
    /// <param name="rootSize">Available root size bounds. / 可用根尺寸邊界。</param>
    auto UpdateLayout(core::UIElement& root, core::Size rootSize) -> void;

    /// <summary>
    /// Gets the current layout statistics.
    /// 取得當前排版統計資訊。
    /// </summary>
    /// <returns>LayoutStats snapshot. / LayoutStats 結構。</returns>
    COMPAT_NODISCARD auto GetStats() const noexcept -> LayoutStats;

    /// <summary>
    /// Resets all layout statistics counters to zero.
    /// 重置排版統計數據為零。
    /// </summary>
    auto ResetStats() noexcept -> void;

    /// <summary>
    /// Gets the maximum allowed layout convergence iterations.
    /// 取得最大排版收斂迭代次數。
    /// </summary>
    /// <returns>Maximum iteration threshold. / 迭代次數上限。</returns>
    COMPAT_NODISCARD auto GetMaxIterations() const noexcept -> std::uint32_t;

    /// <summary>
    /// Sets the maximum allowed layout convergence iterations.
    /// 設定最大排版收斂迭代次數。
    /// </summary>
    /// <param name="maxIterations">Maximum iteration threshold. / 迭代次數上限。</param>
    auto SetMaxIterations(std::uint32_t maxIterations) noexcept -> void;

private:
    struct Impl;
    // Deep-const Pimpl pointer / 具深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace layout
} // namespace cppui
