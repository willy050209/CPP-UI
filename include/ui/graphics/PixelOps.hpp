// filepath: include/ui/graphics/PixelOps.hpp
/**
 * @file PixelOps.hpp
 * @brief High-performance sequential and parallel pixel traversal algorithms with user-controlled threading.
 *        高效能循序與並行像素遍歷演算法，具備使用者可控之執行緒與切片排程。
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/ParallelOptions.hpp"

namespace cppui {
namespace graphics {

namespace detail {

template <std::size_t N>
struct priority_tag : priority_tag<N - 1> {};

template <>
struct priority_tag<0> {};

/// <summary>
/// Assigns an ARGB value to a mutable pixel reference.
/// 將 ARGB 數值寫入可變像素參考。
/// </summary>
/// <typeparam name="Dest">Mutable pixel element type. / 可變像素元素型別。</typeparam>
/// <param name="dest">Destination pixel reference. / 目標像素參考。</param>
/// <param name="val">Packed 32-bit ARGB color value. / 打包之 32 位元 ARGB 色彩值。</param>
template <typename Dest>
COMPAT_ALWAYS_INLINE static auto AssignColorToPixel(Dest& dest, std::uint32_t val)
    -> typename std::enable_if<!std::is_const<Dest>::value>::type {
    dest = val;
}

/// <summary>
/// No-op overload when destination pixel is const-qualified.
/// 唯讀目的端像素之空操作重載。
/// </summary>
/// <typeparam name="Dest">Const-qualified pixel element type. / 唯讀像素元素型別。</typeparam>
/// <param name="dest">Const pixel reference (unused). / 唯讀像素參考 (未使用)。</param>
/// <param name="val">Packed 32-bit ARGB color value (unused). / ARGB 色彩值 (未使用)。</param>
template <typename Dest>
COMPAT_ALWAYS_INLINE static auto AssignColorToPixel(
    [[maybe_unused]] Dest& dest,
    [[maybe_unused]] std::uint32_t val
) -> typename std::enable_if<std::is_const<Dest>::value>::type {
    // Read-only destination: no-op / 唯讀目的端：空操作
}

// InvokePixelOp overload chain ordered from highest to lowest priority
// InvokePixelOp 重載鏈 (由優先權由高至低比對)
template <typename F, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePixelOpImpl(
    F&& f,
    [[maybe_unused]] std::uint32_t x,
    [[maybe_unused]] std::uint32_t y,
    P& pixel,
    priority_tag<4>
) -> decltype(f(pixel), void()) {
    f(pixel);
}

template <typename F, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePixelOpImpl(
    F&& f,
    std::uint32_t x,
    std::uint32_t y,
    P& pixel,
    priority_tag<3>
) -> decltype(f(x, y, pixel), void()) {
    f(x, y, pixel);
}

template <typename F, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePixelOpImpl(
    F&& f,
    std::uint32_t x,
    std::uint32_t y,
    P& pixel,
    priority_tag<2>
) -> decltype(f(x, y, std::declval<core::Color&>()), void()) {
    core::Color c = core::Color::FromArgb(pixel);
    f(x, y, c);
    AssignColorToPixel(pixel, c.ToArgb());
}

template <typename F, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePixelOpImpl(
    F&& f,
    std::uint32_t x,
    std::uint32_t y,
    P& pixel,
    priority_tag<1>
) -> decltype(f(x, y, std::declval<const core::Color&>()), void()) {
    const core::Color c = core::Color::FromArgb(pixel);
    f(x, y, c);
}

/// <summary>
/// Dispatches a pixel callback matching the user functor signature.
/// 依使用者函式簽章派送像素回呼。
/// </summary>
/// <typeparam name="F">Functor type. / 函式物件型別。</typeparam>
/// <typeparam name="P">Pixel element type. / 像素元素型別。</typeparam>
/// <param name="f">Pixel operation functor. / 像素操作函式。</param>
/// <param name="x">Pixel X coordinate. / 像素 X 座標。</param>
/// <param name="y">Pixel Y coordinate. / 像素 Y 座標。</param>
/// <param name="pixel">Pixel reference. / 像素參考。</param>
template <typename F, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePixelOp(F&& f, std::uint32_t x, std::uint32_t y, P& pixel) -> void {
    InvokePixelOpImpl(std::forward<F>(f), x, y, pixel, priority_tag<4>{});
}

// InvokePred overload chain
// InvokePred 重載鏈
template <typename Pred, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePredImpl(
    Pred&& pred,
    [[maybe_unused]] std::uint32_t x,
    [[maybe_unused]] std::uint32_t y,
    const P& pixel,
    priority_tag<3>
) -> decltype(static_cast<bool>(pred(pixel))) {
    return static_cast<bool>(pred(pixel));
}

template <typename Pred, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePredImpl(
    Pred&& pred,
    std::uint32_t x,
    std::uint32_t y,
    const P& pixel,
    priority_tag<2>
) -> decltype(static_cast<bool>(pred(x, y, pixel))) {
    return static_cast<bool>(pred(x, y, pixel));
}

template <typename Pred, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePredImpl(
    Pred&& pred,
    std::uint32_t x,
    std::uint32_t y,
    const P& pixel,
    priority_tag<1>
) -> decltype(static_cast<bool>(pred(x, y, core::Color::FromArgb(pixel)))) {
    return static_cast<bool>(pred(x, y, core::Color::FromArgb(pixel)));
}

/// <summary>
/// Dispatches a pixel predicate matching the user predicate signature.
/// 依使用者謂詞簽章派送像素條件判斷。
/// </summary>
/// <typeparam name="Pred">Predicate functor type. / 謂詞函式型別。</typeparam>
/// <typeparam name="P">Pixel element type. / 像素元素型別。</typeparam>
/// <param name="pred">Predicate functor. / 條件謂詞。</param>
/// <param name="x">Pixel X coordinate. / 像素 X 座標。</param>
/// <param name="y">Pixel Y coordinate. / 像素 Y 座標。</param>
/// <param name="pixel">Pixel reference. / 像素參考。</param>
/// <returns>Boolean predicate result. / 布林判定結果。</returns>
template <typename Pred, typename P>
COMPAT_ALWAYS_INLINE static auto InvokePred(Pred&& pred, std::uint32_t x, std::uint32_t y, const P& pixel) -> bool {
    return InvokePredImpl(std::forward<Pred>(pred), x, y, pixel, priority_tag<3>{});
}

/// <summary>
/// Executes a pixel operation over a contiguous range of scanline rows [y0, y1).
/// 對連續掃描列區間 [y0, y1) 執行像素操作。
/// </summary>
/// <typeparam name="P">Pixel element type. / 像素元素型別。</typeparam>
/// <typeparam name="F">Operation functor type. / 操作函式型別。</typeparam>
/// <param name="pixels">Pixel buffer pointer. / 像素緩衝區指標。</param>
/// <param name="width">Image width in pixels. / 影像寬度。</param>
/// <param name="y0">Inclusive start row. / 起始列 (含)。</param>
/// <param name="y1">Exclusive end row. / 結束列 (不含)。</param>
/// <param name="func">Operation functor. / 操作函式。</param>
template <typename P, typename F>
static auto ExecuteRowRange(P* pixels, std::uint32_t width, std::uint32_t y0, std::uint32_t y1, F&& func) -> void {
    for (std::uint32_t y = y0; y < y1; ++y) {
        const std::size_t rowOffset = static_cast<std::size_t>(y) * width;
        for (std::uint32_t x = 0; x < width; ++x) {
            InvokePixelOp(func, x, y, pixels[rowOffset + x]);
        }
    }
}

/// <summary>
/// Executes a conditional pixel operation over a contiguous range of scanline rows [y0, y1).
/// 對連續掃描列區間 [y0, y1) 執行附帶條件篩選之像素操作。
/// </summary>
/// <typeparam name="P">Pixel element type. / 像素元素型別。</typeparam>
/// <typeparam name="Pred">Predicate functor type. / 謂詞函式型別。</typeparam>
/// <typeparam name="F">Operation functor type. / 操作函式型別。</typeparam>
/// <param name="pixels">Pixel buffer pointer. / 像素緩衝區指標。</param>
/// <param name="width">Image width in pixels. / 影像寬度。</param>
/// <param name="y0">Inclusive start row. / 起始列 (含)。</param>
/// <param name="y1">Exclusive end row. / 結束列 (不含)。</param>
/// <param name="pred">Condition predicate. / 條件謂詞。</param>
/// <param name="func">Operation functor. / 操作函式。</param>
template <typename P, typename Pred, typename F>
static auto ExecuteRowRangeIf(
    P* pixels,
    std::uint32_t width,
    std::uint32_t y0,
    std::uint32_t y1,
    Pred&& pred,
    F&& func
) -> void {
    for (std::uint32_t y = y0; y < y1; ++y) {
        const std::size_t rowOffset = static_cast<std::size_t>(y) * width;
        for (std::uint32_t x = 0; x < width; ++x) {
            if (InvokePred(pred, x, y, pixels[rowOffset + x])) {
                InvokePixelOp(func, x, y, pixels[rowOffset + x]);
            }
        }
    }
}

} // namespace detail

/// <summary>
/// High-performance pixel traversal and conditional operator (PixelOps).
/// Provides zero-overhead polymorphic functor invocation controlled by ParallelOptions
/// for single/multi-threaded and window-sliced execution.
/// 高效能像素遍歷與條件運算器 (PixelOps)。
/// 提供零開銷的多型函式物件調用，並全面由 ParallelOptions 決定單/多執行緒與視窗分塊排程。
/// </summary>
class PixelOps {
public:
    /// <summary>
    /// Traverses all pixels of a mutable bitmap and applies the given operation.
    /// 高速遍歷可變點陣圖形所有像素點並套用操作方法。
    /// </summary>
    /// <typeparam name="Func">Operation function or lambda type. / 操作函式或 Lambda 運算式。</typeparam>
    /// <param name="bmp">Target mutable bitmap. / 目標點陣圖實例。</param>
    /// <param name="func">Pixel operation functor. / 像素操作函數。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    template <typename Func>
    static auto ForEach(
        Bitmap& bmp,
        Func&& func,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void {
        const std::uint32_t width = bmp.GetWidth();
        const std::uint32_t height = bmp.GetHeight();
        if (width == 0 || height == 0) {
            return;
        }

        const auto span = bmp.GetPixelSpanMut();
        if (span.size() < static_cast<std::size_t>(static_cast<std::uint64_t>(width) * height)) {
            return;
        }
        std::uint32_t* const pixels = span.data();

        if (options.mode == ExecutionMode::SingleThread || options.threadCount <= 1 || height <= 1) {
            detail::ExecuteRowRange(pixels, width, 0, height, func);
            return;
        }

        ExecuteParallel(pixels, width, height, options, [&func, pixels, width](std::uint32_t y0, std::uint32_t y1) -> void {
            detail::ExecuteRowRange(pixels, width, y0, y1, func);
        });
    }

    /// <summary>
    /// Traverses all pixels of a read-only bitmap and applies the given observer operation.
    /// 高速遍歷唯讀點陣圖形所有像素點。
    /// </summary>
    /// <typeparam name="Func">Observer function or lambda type. / 讀取函式或 Lambda 運算式。</typeparam>
    /// <param name="bmp">Source read-only bitmap. / 來源點陣圖實例。</param>
    /// <param name="func">Pixel observer functor. / 像素操作函數。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    template <typename Func>
    static auto ForEach(
        const Bitmap& bmp,
        Func&& func,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void {
        const std::uint32_t width = bmp.GetWidth();
        const std::uint32_t height = bmp.GetHeight();
        if (width == 0 || height == 0) {
            return;
        }

        const auto span = bmp.GetPixelSpan();
        if (span.size() < static_cast<std::size_t>(static_cast<std::uint64_t>(width) * height)) {
            return;
        }
        const std::uint32_t* const pixels = span.data();

        if (options.mode == ExecutionMode::SingleThread || options.threadCount <= 1 || height <= 1) {
            detail::ExecuteRowRange(pixels, width, 0, height, func);
            return;
        }

        ExecuteParallel(pixels, width, height, options, [&func, pixels, width](std::uint32_t y0, std::uint32_t y1) -> void {
            detail::ExecuteRowRange(pixels, width, y0, y1, func);
        });
    }

    /// <summary>
    /// Conditionally traverses all pixels of a mutable bitmap where the predicate holds true.
    /// 附帶條件篩選之像素遍歷（僅在符合條件時執行操作）。
    /// </summary>
    /// <typeparam name="Pred">Predicate functor type. / 判定條件謂詞函式。</typeparam>
    /// <typeparam name="Func">Operation functor type. / 操作函式。</typeparam>
    /// <param name="bmp">Target mutable bitmap. / 目標點陣圖實例。</param>
    /// <param name="pred">Condition predicate. / 條件謂詞。</param>
    /// <param name="func">Pixel operation functor. / 像素操作函數。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    template <typename Pred, typename Func>
    static auto ForEachIf(
        Bitmap& bmp,
        Pred&& pred,
        Func&& func,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void {
        const std::uint32_t width = bmp.GetWidth();
        const std::uint32_t height = bmp.GetHeight();
        if (width == 0 || height == 0) {
            return;
        }

        const auto span = bmp.GetPixelSpanMut();
        if (span.size() < static_cast<std::size_t>(static_cast<std::uint64_t>(width) * height)) {
            return;
        }
        std::uint32_t* const pixels = span.data();

        if (options.mode == ExecutionMode::SingleThread || options.threadCount <= 1 || height <= 1) {
            detail::ExecuteRowRangeIf(pixels, width, 0, height, pred, func);
            return;
        }

        ExecuteParallel(pixels, width, height, options, [&pred, &func, pixels, width](std::uint32_t y0, std::uint32_t y1) -> void {
            detail::ExecuteRowRangeIf(pixels, width, y0, y1, pred, func);
        });
    }

    /// <summary>
    /// Conditionally traverses all pixels of a read-only bitmap where the predicate holds true.
    /// 附帶條件篩選之唯讀像素遍歷。
    /// </summary>
    /// <typeparam name="Pred">Predicate functor type. / 判定條件謂詞函式。</typeparam>
    /// <typeparam name="Func">Observer functor type. / 讀取函式。</typeparam>
    /// <param name="bmp">Source read-only bitmap. / 來源點陣圖實例。</param>
    /// <param name="pred">Condition predicate. / 條件謂詞。</param>
    /// <param name="func">Pixel observer functor. / 像素讀取函數。</param>
    /// <param name="options">Parallelism and window slicing options. / 平行運算與視窗切分選項。</param>
    template <typename Pred, typename Func>
    static auto ForEachIf(
        const Bitmap& bmp,
        Pred&& pred,
        Func&& func,
        const ParallelOptions& options = ParallelOptions::Sequential()
    ) -> void {
        const std::uint32_t width = bmp.GetWidth();
        const std::uint32_t height = bmp.GetHeight();
        if (width == 0 || height == 0) {
            return;
        }

        const auto span = bmp.GetPixelSpan();
        if (span.size() < static_cast<std::size_t>(static_cast<std::uint64_t>(width) * height)) {
            return;
        }
        const std::uint32_t* const pixels = span.data();

        if (options.mode == ExecutionMode::SingleThread || options.threadCount <= 1 || height <= 1) {
            detail::ExecuteRowRangeIf(pixels, width, 0, height, pred, func);
            return;
        }

        ExecuteParallel(pixels, width, height, options, [&pred, &func, pixels, width](std::uint32_t y0, std::uint32_t y1) -> void {
            detail::ExecuteRowRangeIf(pixels, width, y0, y1, pred, func);
        });
    }

private:
    /// <summary>
    /// Schedules row-sliced pixel work across a pool of worker threads.
    /// 將列切片之像素處理工作排程至多個工作執行緒並行執行。
    /// </summary>
    /// <typeparam name="P">Pixel pointer type. / 像素指標型別。</typeparam>
    /// <typeparam name="TaskFn">Row range task functor type. / 列區間任務函式型別。</typeparam>
    /// <param name="pixels">Unused pixel pointer parameter for type deduction. / 未使用之像素指標參數。</param>
    /// <param name="width">Unused image width parameter. / 未使用之影像寬度參數。</param>
    /// <param name="height">Image height in scanlines. / 影像高度列數。</param>
    /// <param name="options">Parallel execution options. / 平行運算選項。</param>
    /// <param name="task">Task functor accepting [y0, y1). / 接受 [y0, y1) 區間的任務函式。</param>
    template <typename P, typename TaskFn>
    static auto ExecuteParallel(
        [[maybe_unused]] P* pixels,
        [[maybe_unused]] std::uint32_t width,
        const std::uint32_t height,
        const ParallelOptions& options,
        TaskFn&& task
    ) -> void {
        struct RowChunk {
            std::uint32_t y0;
            std::uint32_t y1;
        };
        std::vector<RowChunk> chunks;

        const std::uint32_t chunkRows = options.sliceHeight;
        if (chunkRows == 0) {
            // Divide height evenly across requested threads / 均分切塊
            const std::uint32_t rowsPerThread = (height + options.threadCount - 1) / options.threadCount;
            for (std::uint32_t y = 0; y < height; y += rowsPerThread) {
                chunks.push_back({ y, (std::min)(y + rowsPerThread, height) });
            }
        } else {
            // User-specified window slicing / 使用者自訂視窗列切分 (Window Slicing)
            for (std::uint32_t y = 0; y < height; y += chunkRows) {
                chunks.push_back({ y, (std::min)(y + chunkRows, height) });
            }
        }

        std::atomic<std::size_t> chunkIndex{ 0 };
        const std::size_t totalChunks = chunks.size();
        const std::uint32_t workerCount = (std::min)(options.threadCount, static_cast<std::uint32_t>(totalChunks));

        auto worker = [&]() -> void {
            while (true) {
                const std::size_t idx = chunkIndex.fetch_add(1, std::memory_order_relaxed);
                if (idx >= totalChunks) {
                    break;
                }
                task(chunks[idx].y0, chunks[idx].y1);
            }
        };

        std::vector<std::thread> threads;
        threads.reserve(workerCount - 1);
        for (std::uint32_t i = 1; i < workerCount; ++i) {
            threads.emplace_back(worker);
        }

        // Current thread also participates in processing / 當前執行緒亦參與處理
        worker();

        compat::ranges::for_each(threads, [](std::thread& th) -> void {
            if (th.joinable()) {
                th.join();
            }
        });
    }
};

} // namespace graphics
} // namespace cppui
