// filepath: tests/perf_benchmark_test.cpp
/**
 * @file perf_benchmark_test.cpp
 * @brief Micro-benchmarks and single-frame heap allocation tracking gate covering
 *        10,000-node layout, 50,000-op DisplayList record+replay, and DirtyRectTracker merging.
 *        極致效能微基準測試與單幀動態配置追蹤閘門，涵蓋萬級節點排版、
 *        五萬筆繪製指令錄製與重播，以及高頻髒矩形合併與 P99 延遲統計。
 */

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/diagnostics/DiagnosticsOptions.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <vector>

// Detect whether AddressSanitizer is active; global operator new replacement is skipped under ASan
// 偵測 AddressSanitizer 是否啟用；於 ASan 模式下略過全域 operator new 替換以避免攔截衝突
#if defined(__SANITIZE_ADDRESS__)
#  define CPPUI_BENCH_HAS_ASAN 1
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define CPPUI_BENCH_HAS_ASAN 1
#  else
#    define CPPUI_BENCH_HAS_ASAN 0
#  endif
#else
#  define CPPUI_BENCH_HAS_ASAN 0
#endif

namespace {

// Thread-local allocation counters for single-frame zero-allocation verification
// 執行緒區域動態配置計數器，用於驗證單幀零 Heap 配置
thread_local bool g_trackAllocations = false;
thread_local std::uint64_t g_allocCount = 0;
thread_local std::uint64_t g_allocBytes = 0;

/// <summary>
/// RAII scope enabling thread-local heap allocation counting.
/// 啟用執行緒區域 Heap 配置計數之 RAII 範疇守衛。
/// </summary>
class AllocationScope final {
public:
    AllocationScope() noexcept
        : m_prevEnabled(g_trackAllocations) {
        g_allocCount = 0;
        g_allocBytes = 0;
        g_trackAllocations = true;
    }

    ~AllocationScope() noexcept {
        g_trackAllocations = m_prevEnabled;
    }

    AllocationScope(const AllocationScope&) = delete;
    auto operator=(const AllocationScope&) -> AllocationScope& = delete;

    COMPAT_NODISCARD auto GetCount() const noexcept -> std::uint64_t { return g_allocCount; }
    COMPAT_NODISCARD auto GetBytes() const noexcept -> std::uint64_t { return g_allocBytes; }

private:
    bool m_prevEnabled = false;
};

/// <summary>
/// Percentile latency summary computed from repeated frame timings.
/// 重複幀耗時樣本計算所得之百分位延遲統計摘要。
/// </summary>
struct LatencySummary final {
    double p50Ms = 0.0;
    double p95Ms = 0.0;
    double p99Ms = 0.0;
    double maxMs = 0.0;
};

/// <summary>
/// Computes P50, P95, P99, and Max latencies from unsorted millisecond samples.
/// 從未排序之毫秒耗時樣本計算 P50、P95、P99 與最大值。
/// </summary>
/// <param name="samples">Mutable vector of millisecond timings. / 毫秒耗時樣本容器。</param>
/// <returns>Computed LatencySummary. / 計算後之延遲統計摘要。</returns>
static auto ComputePercentiles(std::vector<double>& samples) -> LatencySummary {
    LatencySummary summary;
    if (samples.empty()) {
        return summary;
    }
    std::sort(samples.begin(), samples.end());
    const auto idxAt = [&samples](const double pct) noexcept -> std::size_t {
        const std::size_t idx = static_cast<std::size_t>(pct * static_cast<double>(samples.size() - 1));
        return (std::min)(idx, samples.size() - 1);
    };
    summary.p50Ms = samples[idxAt(0.50)];
    summary.p95Ms = samples[idxAt(0.95)];
    summary.p99Ms = samples[idxAt(0.99)];
    summary.maxMs = samples.back();
    return summary;
}

} // namespace

#if !CPPUI_BENCH_HAS_ASAN
#if defined(__GNUC__) && !defined(__clang__)
#define CPPUI_BENCH_NOINLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define CPPUI_BENCH_NOINLINE __declspec(noinline)
#else
#define CPPUI_BENCH_NOINLINE
#endif

CPPUI_BENCH_NOINLINE static auto TrackedMalloc(const std::size_t size) -> void* {
    if (g_trackAllocations) {
        ++g_allocCount;
        g_allocBytes += static_cast<std::uint64_t>(size);
    }
    const std::size_t allocSize = (size == 0) ? 1 : size;
    void* const ptr = std::malloc(allocSize);
    if (!ptr) {
        throw std::bad_alloc();
    }
    return ptr;
}

CPPUI_BENCH_NOINLINE static auto TrackedFree(void* const ptr) noexcept -> void {
    std::free(ptr);
}

auto operator new(const std::size_t size) -> void* {
    return TrackedMalloc(size);
}

// Omit top-level const on operator delete parameters so Clang treats them as usual deallocation functions.
// 省略 operator delete 參數之頂層 const，避免 Clang 將其誤判為 non-usual deallocation function。
auto operator delete(void* ptr) noexcept -> void {
    TrackedFree(ptr);
}

auto operator delete(void* ptr, std::size_t) noexcept -> void {
    TrackedFree(ptr);
}

auto operator new[](const std::size_t size) -> void* {
    return TrackedMalloc(size);
}

auto operator delete[](void* ptr) noexcept -> void {
    TrackedFree(ptr);
}

auto operator delete[](void* ptr, std::size_t) noexcept -> void {
    TrackedFree(ptr);
}
#endif

namespace {

/// <summary>
/// Scenario 1: 10,000-node layout Measure & Arrange benchmark across multiple frames.
/// 場景 1：萬級節點 (10,000+) 版面量測與排列多幀微基準測試。
/// </summary>
static auto BenchmarkLayout10kNodes() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;

    constexpr std::size_t kBranches = 100;
    constexpr std::size_t kLeavesPerBranch = 100;
    constexpr std::size_t kFrameCount = 30;

    const auto root = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
    std::vector<std::shared_ptr<core::UIElement>> leaves;
    leaves.reserve(kBranches * kLeavesPerBranch);

    for (std::size_t i = 0; i < kBranches; ++i) {
        const auto branch = std::make_shared<layout::StackPanel>(layout::Orientation::Horizontal);
        for (std::size_t j = 0; j < kLeavesPerBranch; ++j) {
            const auto leaf = std::make_shared<core::UIElement>();
            leaf->SetWidth(12.0f);
            leaf->SetHeight(8.0f);
            branch->AddChild(leaf);
            leaves.push_back(leaf);
        }
        root->AddChild(branch);
    }

    auto& lm = layout::LayoutManager::Get();
    lm.ResetStats();

    // Warm-up pass to establish steady-state buffer capacities
    // 預熱迴圈以穩定內部緩衝區容量
    lm.UpdateLayout(*root, core::Size(1920.0f, 1080.0f));

    std::vector<double> coldFrameMs;
    coldFrameMs.reserve(kFrameCount);
    std::uint64_t steadyDirtyAllocs = 0;

    for (std::size_t f = 0; f < kFrameCount; ++f) {
        // Invalidate root and alternating branches to simulate full tree re-layout without allocating nodes
        // 標記根節點與交錯子分支為髒狀態以模擬全樹重算
        leaves[f % leaves.size()]->SetWidth(12.0f + static_cast<float>(f % 3));
        root->InvalidateMeasure();

        const AllocationScope allocScope;
        const auto t0 = std::chrono::high_resolution_clock::now();
        lm.UpdateLayout(*root, core::Size(1920.0f, 1080.0f));
        const auto t1 = std::chrono::high_resolution_clock::now();

        if (f == kFrameCount - 1) {
            steadyDirtyAllocs = allocScope.GetCount();
        }
        coldFrameMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
    }

    std::vector<double> fullRelayoutMs;
    fullRelayoutMs.reserve(10);
    std::uint64_t fullResizeAllocs = 0;

    for (std::size_t r = 0; r < 10; ++r) {
        const float w = (r % 2 == 0) ? 1600.0f : 1920.0f;
        const float h = (r % 2 == 0) ? 900.0f : 1080.0f;
        root->InvalidateMeasure();

        const AllocationScope fullScope;
        const auto ft0 = std::chrono::high_resolution_clock::now();
        lm.UpdateLayout(*root, core::Size(w, h));
        const auto ft1 = std::chrono::high_resolution_clock::now();

        if (r == 9) {
            fullResizeAllocs = fullScope.GetCount();
        }
        fullRelayoutMs.push_back(std::chrono::duration<double, std::milli>(ft1 - ft0).count());
    }

    const LatencySummary summary = ComputePercentiles(coldFrameMs);
    const LatencySummary fullSummary = ComputePercentiles(fullRelayoutMs);
    compat::println(
        "[BENCHMARK][Layout 10k Incremental] P50={:.3f} ms, P95={:.3f} ms, P99={:.3f} ms, Max={:.3f} ms, SteadyAllocs={}",
        summary.p50Ms, summary.p95Ms, summary.p99Ms, summary.maxMs, steadyDirtyAllocs
    );
    compat::println(
        "[BENCHMARK][Layout 10k FullResize]  P50={:.3f} ms, P95={:.3f} ms, P99={:.3f} ms, Max={:.3f} ms, SteadyAllocs={}",
        fullSummary.p50Ms, fullSummary.p95Ms, fullSummary.p99Ms, fullSummary.maxMs, fullResizeAllocs
    );
    assert(root->IsMeasureValid() && root->IsArrangeValid());
#if !CPPUI_BENCH_HAS_ASAN
    assert(steadyDirtyAllocs == 0 && "Steady-state incremental 10k layout must perform zero heap allocations!");
    assert(fullResizeAllocs == 0 && "Steady-state full 10k resize layout must perform zero heap allocations!");
#endif
    assert(summary.p99Ms < 10.0);
    assert(fullSummary.p99Ms < 25.0);
}

/// <summary>
/// Scenario 2: Single-frame 50,000 drawing commands record + replay benchmark.
/// 場景 2：單幀五萬筆繪製指令錄製與重播微基準測試。
/// </summary>
static auto BenchmarkDisplayList50kOps() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    namespace rendering = cppui::rendering;

    constexpr std::size_t kOpCount = 50000;
    constexpr std::size_t kFrameCount = 20;

    rendering::SoftwareRenderTarget target;
    target.Resize(1280, 720);
    target.Clear(core::Colors::Black);

    rendering::DisplayList dl(4 * 1024 * 1024);
    rendering::DisplayListRenderer renderer;

    // Warm-up frame so arena reaches steady-state capacity
    // 預熱幀以讓平坦記憶體池達到穩定容量
    {
        rendering::DrawingContext dc(dl);
        for (std::size_t i = 0; i < kOpCount; ++i) {
            const float x = static_cast<float>(i % 1000);
            const float y = static_cast<float>((i / 1000) * 10);
            dc.DrawRectangle(core::Rect(x, y, 8.0f, 8.0f), core::Colors::SteelBlue);
        }
        renderer.Render(dl, &target);
        dl.Clear();
    }

    std::vector<double> recordMs;
    std::vector<double> replayMs;
    recordMs.reserve(kFrameCount);
    replayMs.reserve(kFrameCount);

    std::uint64_t steadyRecordAllocs = 0;
    std::uint64_t steadyReplayAllocs = 0;
    std::uint64_t steadyPrimAllocs = 0;

    for (std::size_t f = 0; f < kFrameCount; ++f) {
        {
            const AllocationScope primScope;
            for (std::size_t i = 0; i < 1000; ++i) {
                const graphics::Pen p(core::Colors::White, 1.5f);
                const graphics::SolidBrush b(core::Colors::Red);
                [[maybe_unused]] const core::Color c = p.GetColor();
                [[maybe_unused]] const core::Color bc = b.GetColor();
            }
            if (f == kFrameCount - 1) {
                steadyPrimAllocs = primScope.GetCount();
            }
        }

        const AllocationScope recScope;
        const auto t0 = std::chrono::high_resolution_clock::now();
        {
            rendering::DrawingContext dc(dl);
            for (std::size_t i = 0; i < kOpCount; ++i) {
                const float x = static_cast<float>(i % 1000);
                const float y = static_cast<float>((i / 1000) * 10);
                dc.DrawRectangle(core::Rect(x, y, 8.0f, 8.0f), core::Colors::SteelBlue);
            }
        }
        const auto t1 = std::chrono::high_resolution_clock::now();
        if (f == kFrameCount - 1) {
            steadyRecordAllocs = recScope.GetCount();
        }
        recordMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());

        const AllocationScope repScope;
        const auto t2 = std::chrono::high_resolution_clock::now();
        [[maybe_unused]] const rendering::RenderStats stats = renderer.Render(dl, &target);
        const auto t3 = std::chrono::high_resolution_clock::now();
        if (f == kFrameCount - 1) {
            steadyReplayAllocs = repScope.GetCount();
        }
        replayMs.push_back(std::chrono::duration<double, std::milli>(t3 - t2).count());

        assert(stats.totalOps == kOpCount);
        dl.Clear();
    }

    const LatencySummary recSummary = ComputePercentiles(recordMs);
    const LatencySummary repSummary = ComputePercentiles(replayMs);
    compat::println(
        "[BENCHMARK][Record 50k] P50={:.3f} ms, P95={:.3f} ms, P99={:.3f} ms, Max={:.3f} ms, Allocs={}, Prim1kAllocs={}",
        recSummary.p50Ms, recSummary.p95Ms, recSummary.p99Ms, recSummary.maxMs, steadyRecordAllocs, steadyPrimAllocs
    );
    compat::println(
        "[BENCHMARK][Replay 50k] P50={:.3f} ms, P95={:.3f} ms, P99={:.3f} ms, Max={:.3f} ms, Allocs={}",
        repSummary.p50Ms, repSummary.p95Ms, repSummary.p99Ms, repSummary.maxMs, steadyReplayAllocs
    );
#if !CPPUI_BENCH_HAS_ASAN
    assert(steadyPrimAllocs == 0 && "1k Pen + SolidBrush stack construction must perform zero heap allocations!");
    assert(steadyRecordAllocs == 0 && "Single-frame 50k DisplayList recording must perform zero heap allocations!");
    assert(steadyReplayAllocs == 0 && "Single-frame 50k DisplayList replay must perform zero heap allocations!");
#endif
    assert(recSummary.p99Ms < 5.0);
    assert(repSummary.p99Ms < 25.0);
}

/// <summary>
/// Scenario 3: High-frequency DirtyRectTracker recording and overlay rendering benchmark.
/// 場景 3：高頻髒矩形記錄與疊加層渲染微基準測試。
/// </summary>
static auto BenchmarkDirtyRectTracker() -> void {
    namespace core = cppui::core;
    namespace diagnostics = cppui::diagnostics;
    namespace rendering = cppui::rendering;

    constexpr std::size_t kDirtyCount = 500;
    constexpr std::size_t kFrameCount = 30;

    auto& tracker = diagnostics::DirtyRectTracker::Get();
    diagnostics::DiagnosticsOptions opts;
    opts.enableDirtyRectOverlay = true;
    opts.showFpsCounter = true;
    opts.overlayDurationMs = 500;
    tracker.SetOptions(opts);
    tracker.ClearDirtyRects();

    rendering::DisplayList dl(1024 * 1024);

    // Warm up capacity
    // 預熱內部容量
    for (std::size_t i = 0; i < kDirtyCount; ++i) {
        const float fi = static_cast<float>((i * 17) % 1000);
        tracker.RecordDirtyRect(core::Rect(fi, static_cast<float>((i * 13) % 600), 32.0f, 24.0f));
    }
    {
        rendering::DrawingContext dc(dl);
        tracker.RenderOverlay(dc, 1280.0f, 720.0f);
        dl.Clear();
    }

    std::vector<double> dirtyMs;
    dirtyMs.reserve(kFrameCount);
    std::uint64_t steadyDirtyAllocs = 0;

    for (std::size_t f = 0; f < kFrameCount; ++f) {
        tracker.ClearDirtyRects();
        const AllocationScope dirtyScope;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (std::size_t i = 0; i < kDirtyCount; ++i) {
            const float fi = static_cast<float>((i * 17 + f) % 1000);
            tracker.RecordDirtyRect(core::Rect(fi, static_cast<float>((i * 13) % 600), 32.0f, 24.0f));
        }
        [[maybe_unused]] const compat::span<const core::Rect> merged =
            tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 1280.0f, 720.0f));
        rendering::DrawingContext dc(dl);
        tracker.RenderOverlay(dc, 1280.0f, 720.0f);
        const auto t1 = std::chrono::high_resolution_clock::now();

        if (f == kFrameCount - 1) {
            steadyDirtyAllocs = dirtyScope.GetCount();
        }
        dirtyMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        dl.Clear();
    }

    tracker.ClearDirtyRects();
    opts.enableDirtyRectOverlay = false;
    opts.showFpsCounter = false;
    tracker.SetOptions(opts);

    const LatencySummary summary = ComputePercentiles(dirtyMs);
    compat::println(
        "[BENCHMARK][DirtyRect 500] P50={:.3f} ms, P95={:.3f} ms, P99={:.3f} ms, Max={:.3f} ms, SteadyAllocs={}",
        summary.p50Ms, summary.p95Ms, summary.p99Ms, summary.maxMs, steadyDirtyAllocs
    );
#if !CPPUI_BENCH_HAS_ASAN
    assert(steadyDirtyAllocs == 0 && "Steady-state DirtyRect Merge+Overlay must perform zero heap allocations!");
#endif
    assert(summary.p99Ms < 2.0);
}

} // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    compat::println("==============================================================");
    compat::println(" [CPPUI Perf] Micro-Benchmarks & Single-Frame Alloc Gate");
    compat::println("==============================================================");

    BenchmarkLayout10kNodes();
    BenchmarkDisplayList50kOps();
    BenchmarkDirtyRectTracker();

    compat::println("[PASS] PerfBenchmarkTest baseline execution completed.");
    return 0;
}
