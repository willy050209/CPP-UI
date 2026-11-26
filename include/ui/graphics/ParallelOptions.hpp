// filepath: include/ui/graphics/ParallelOptions.hpp
/**
 * @file ParallelOptions.hpp
 * @brief Execution modes, thread counts, and window slicing options for image processing and convolution.
 *        影像處理與卷積運算之執行模式、執行緒數量及視窗切片配置選項。
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <thread>
#include "compat/Compat.hpp"

namespace cppui {
namespace graphics {

// Execution threading mode for image processing and convolution (ExecutionMode)
// 影像處理與卷積運算之執行緒模式列舉 (ExecutionMode)
enum class ExecutionMode : std::uint8_t {
    SingleThread = 0, // Sequential single-thread execution with zero thread overhead / 單執行緒循序執行 (保證零執行緒建立與切換開銷)
    MultiThread  = 1  // Multi-thread parallel execution / 多執行緒並行執行
};

/// <summary>
/// Parallelization and window-slicing configuration for image operations (ParallelOptions).
/// Explicitly controlled by the caller without implicit black-box heuristics.
/// 影像運算並行化與視窗分塊配置參數結構 (ParallelOptions)。
/// 完全由呼叫端明確指定，不進行系統黑盒子隱式干預。
/// </summary>
struct ParallelOptions {
    // Execution mode / 執行模式
    ExecutionMode mode{ ExecutionMode::SingleThread };
    // Worker thread count (0 selects hardware concurrency) / 工作執行緒數量 (0 代表自動採用硬體核心數)
    std::uint32_t threadCount{ 1 };
    // Row slicing height (0 divides evenly by height, >0 uses fixed chunk rows) / 列切分視窗大小 (0 代表高度均分，>0 代表自訂固定大小區塊)
    std::uint32_t sliceHeight{ 0 };

    /// <summary>
    /// Constructs a standard sequential single-thread configuration.
    /// 建構標準單執行緒循序執行配置。
    /// </summary>
    /// <returns>Configured ParallelOptions instance. / 已配置之 ParallelOptions 物件。</returns>
    COMPAT_NODISCARD static auto Sequential() noexcept -> ParallelOptions {
        ParallelOptions opt;
        opt.mode = ExecutionMode::SingleThread;
        opt.threadCount = 1;
        opt.sliceHeight = 0;
        return opt;
    }

    /// <summary>
    /// Constructs a multi-threaded parallel configuration with custom thread count and slice height.
    /// 建構多執行緒並行配置，可自訂執行緒數與視窗切分列高。
    /// </summary>
    /// <param name="threads">Worker thread count (0 auto-detects hardware concurrency). / 工作執行緒數 (傳入 0 代表自動依硬體並行核心數設定)。</param>
    /// <param name="chunkRows">Row slice height (0 divides evenly, >0 uses fixed chunk rows). / 視窗切分列高 (傳入 0 代表由高度均分，大於 0 代表以固定列高切割 Work Chunk)。</param>
    /// <returns>Configured ParallelOptions instance. / 已配置之 ParallelOptions 物件。</returns>
    COMPAT_NODISCARD static auto Parallel(std::uint32_t threads = 0, std::uint32_t chunkRows = 0) noexcept -> ParallelOptions {
        ParallelOptions opt;
        opt.mode = ExecutionMode::MultiThread;
        const std::uint32_t hw = static_cast<std::uint32_t>(std::thread::hardware_concurrency());
        opt.threadCount = (threads == 0) ? (std::max)(std::uint32_t{1}, hw) : threads;
        opt.sliceHeight = chunkRows;
        return opt;
    }
};

} // namespace graphics
} // namespace cppui
