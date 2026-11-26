// filepath: include/ui/rendering/LinearArena.hpp
/**
 * @file LinearArena.hpp
 * @brief High-efficiency contiguous flat memory pool supporting fast aligned allocation
 *        and zero-overhead O(1) end-of-frame reset.
 *        高效連續平坦記憶體池，提供指令的高速對齊分配與零開銷幀末重設。
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "compat/Compat.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Contiguous flat memory pool slice view (ArenaSpan).
/// Enforces that element type T is trivially destructible; lifetime is managed by LinearArena.
/// 連續平坦記憶體池專屬切片視圖 (ArenaSpan)。
/// 強制約束目標型別 T 具備平凡解構特性，生命週期由 LinearArena 統一管理。
/// </summary>
/// <typeparam name="T">Element type, which must be trivially destructible. / 元素型別，必須為可平凡解構型別。</typeparam>
template <typename T>
class ArenaSpan {
public:
    static_assert(std::is_trivially_destructible<T>::value,
        "ArenaSpan only supports trivially destructible types!");

    /// <summary>
    /// Default constructs an empty ArenaSpan.
    /// 預設建構空的 ArenaSpan。
    /// </summary>
    constexpr ArenaSpan() noexcept : m_data(nullptr), m_size(0) {}

    /// <summary>
    /// Constructs an ArenaSpan from a raw pointer and element count.
    /// 以原始指標與元素數量建構 ArenaSpan。
    /// </summary>
    /// <param name="data">Pointer to contiguous elements. / 指向連續元素記憶體的指標。</param>
    /// <param name="size">Number of elements in the span. / 切片中的元素數量。</param>
    constexpr ArenaSpan(T* data, std::size_t size) noexcept : m_data(data), m_size(size) {}

    /// <summary>
    /// Returns pointer to the underlying contiguous buffer.
    /// 取得底層連續緩衝區指標。
    /// </summary>
    /// <returns>Pointer to first element. / 指向首個元素的指標。</returns>
    COMPAT_NODISCARD constexpr auto data() const noexcept -> T* { return m_data; }

    /// <summary>
    /// Returns the number of elements in the span.
    /// 取得切片中的元素數量。
    /// </summary>
    /// <returns>Element count. / 元素數量。</returns>
    COMPAT_NODISCARD constexpr auto size() const noexcept -> std::size_t { return m_size; }

    /// <summary>
    /// Checks whether the span is empty.
    /// 檢查切片是否為空。
    /// </summary>
    /// <returns>True if size is zero. / 若長度為零傳回 true。</returns>
    COMPAT_NODISCARD constexpr auto empty() const noexcept -> bool { return m_size == 0; }

    /// <summary>
    /// Accesses element at the specified index.
    /// 存取指定索引處的元素。
    /// </summary>
    /// <param name="index">Zero-based element index. / 從零開始的元素索引。</param>
    /// <returns>Reference to the element. / 該元素的參考。</returns>
    constexpr auto operator[](std::size_t index) const noexcept -> T& { return m_data[index]; }

    /// <summary>
    /// Returns iterator to the beginning of the span.
    /// 取得指向切片起始位置的迭代器。
    /// </summary>
    /// <returns>Begin pointer. / 起始指標。</returns>
    COMPAT_NODISCARD constexpr auto begin() const noexcept -> T* { return m_data; }

    /// <summary>
    /// Returns iterator to the end of the span.
    /// 取得指向切片結尾位置的迭代器。
    /// </summary>
    /// <returns>End pointer. / 結尾指標。</returns>
    COMPAT_NODISCARD constexpr auto end() const noexcept -> T* { return m_data + m_size; }

    /// <summary>
    /// Converts this ArenaSpan to a compat::span view.
    /// 將此 ArenaSpan 轉換為 compat::span 視圖。
    /// </summary>
    /// <returns>Compatible span view. / 相容性 span 視圖。</returns>
    COMPAT_NODISCARD auto AsSpan() const noexcept -> compat::span<T> {
        return compat::span<T>(m_data, m_size);
    }

private:
    // Pointer to arena-owned element storage / 指向記憶體池擁有之元素儲存區的指標
    T*          m_data = nullptr;
    // Number of elements / 元素數量
    std::size_t m_size = 0;
};

/// <summary>
/// High-efficiency contiguous flat memory pool (Linear Arena Allocator).
/// Designed for per-frame drawing commands with 8-byte alignment, O(1) pointer bump allocation,
/// and zero-overhead end-of-frame reset.
/// 高效連續平坦記憶體池 (Linear Arena Allocator)。
/// 專為每幀產生的大量繪圖指令設計，具備 8 字節對齊、O(1) 指標分配與零開銷幀末重設。
/// </summary>
class LinearArena {
public:
    // Default initial capacity (256 KB) / 預設初始容量 (256 KB)
    static constexpr std::size_t DEFAULT_CAPACITY = 256 * 1024;

    /// <summary>
    /// Constructs a linear arena with the specified initial capacity.
    /// 建構平坦記憶體池，並配置指定初始容量。
    /// </summary>
    /// <param name="initialCapacity">Initial capacity in bytes. / 初始容量位元組數。</param>
    explicit LinearArena(std::size_t initialCapacity = DEFAULT_CAPACITY) {
        m_capacity = (std::max)(initialCapacity, std::size_t{4096});
        m_buffer.resize(m_capacity);
        m_offset = 0;
    }

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~LinearArena() = default;

    // Copy operations disabled; move operations enabled
    // 禁止拷貝，允許移動
    LinearArena(const LinearArena&) = delete;
    auto operator=(const LinearArena&) -> LinearArena& = delete;

    /// <summary>
    /// Move constructor transferring arena ownership.
    /// 移動建構子，轉移記憶體池所有權。
    /// </summary>
    /// <param name="other">Source arena to move from. / 來源右值記憶體池。</param>
    LinearArena(LinearArena&& other) noexcept
        : m_buffer(std::move(other.m_buffer)),
          m_capacity(other.m_capacity),
          m_offset(other.m_offset) {
        other.m_capacity = 0;
        other.m_offset = 0;
    }

    /// <summary>
    /// Move assignment operator transferring arena ownership.
    /// 移動賦值運算子，轉移記憶體池所有權。
    /// </summary>
    /// <param name="other">Source arena to move from. / 來源右值記憶體池。</param>
    /// <returns>Reference to this arena. / 自我引用。</returns>
    auto operator=(LinearArena&& other) noexcept -> LinearArena& {
        if (this != &other) {
            m_buffer = std::move(other.m_buffer);
            m_capacity = other.m_capacity;
            m_offset = other.m_offset;
            other.m_capacity = 0;
            other.m_offset = 0;
        }
        return *this;
    }

    /// <summary>
    /// Allocates the specified number of bytes with strict address alignment in the flat arena.
    /// 在連續平坦記憶體池中分配指定字節數，保證依 alignment 嚴格對齊絕對位址。
    /// </summary>
    /// <param name="bytes">Number of bytes to allocate. / 欲分配之位元組數。</param>
    /// <param name="alignment">Alignment boundary in bytes (default 8). / 對齊位元組邊界，預設為 8。</param>
    /// <returns>Aligned pointer to allocated memory, or nullptr if bytes is 0. / 已對齊之記憶體指標；若 bytes 為 0 則傳回 nullptr。</returns>
    /// <exception cref="std::length_error">Thrown if requested allocation overflows size_t bounds. / 若請求配置大小發生整數溢位時擲出例外。</exception>
    auto Allocate(std::size_t bytes, std::size_t alignment = 8) -> void* {
        if (COMPAT_UNLIKELY(bytes == 0)) {
            return nullptr;
        }

        // Ensure alignment is a non-zero power of two
        // 確保 alignment 為非零的 2 的次方
        if (COMPAT_UNLIKELY(alignment == 0 || (alignment & (alignment - 1)) != 0)) {
            alignment = alignof(std::max_align_t);
        }

        // Guard against integer overflow using subtraction form
        // 採用減法形式防範整數溢位
        constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
        if (COMPAT_UNLIKELY(alignment > kMaxSize - m_offset ||
                            bytes > kMaxSize - m_offset - alignment)) {
            throw std::length_error("LinearArena::Allocate size overflow");
        }

        // Reserve worst-case alignment padding plus requested size
        // 預留最壞情況對齊填充與所需空間
        const std::size_t worstCaseRequired = m_offset + alignment + bytes;
        if (COMPAT_UNLIKELY(worstCaseRequired > m_capacity)) {
            const std::size_t doubled = (m_capacity <= kMaxSize / 2) ? (m_capacity * 2) : kMaxSize;
            const std::size_t grown = (worstCaseRequired <= kMaxSize - DEFAULT_CAPACITY)
                ? (worstCaseRequired + DEFAULT_CAPACITY)
                : kMaxSize;
            const std::size_t newCapacity = (std::max)(doubled, grown);
            m_buffer.resize(newCapacity);
            m_capacity = newCapacity;
        }

        // Compute strict alignment based on the physical buffer address
        // 基於緩衝區實體指標位址計算嚴格對齊
        const std::uintptr_t baseAddr = reinterpret_cast<std::uintptr_t>(m_buffer.data() + m_offset);
        const std::uintptr_t alignedAddr = (baseAddr + (alignment - 1)) & ~(static_cast<std::uintptr_t>(alignment - 1));
        const std::size_t padding = static_cast<std::size_t>(alignedAddr - baseAddr);

        m_offset = m_offset + padding + bytes;

        return reinterpret_cast<void*>(alignedAddr);
    }

    /// <summary>
    /// Typed allocation helper enforcing trivially destructible constraint on T.
    /// 型別化分配輔助函式，強制約束 T 為可平凡解構之型別。
    /// </summary>
    /// <typeparam name="T">Target type, must be trivially destructible. / 目標型別，必須為可平凡解構型別。</typeparam>
    /// <param name="count">Number of elements (default 1). / 元素數量，預設為 1。</param>
    /// <returns>Pointer to allocated storage for T objects. / 指向已分配型別 T 物件空間之指標。</returns>
    /// <exception cref="std::length_error">Thrown if sizeof(T) * count overflows size_t. / 若元素總位元組數溢位時擲出例外。</exception>
    template <typename T>
    auto Allocate(std::size_t count = 1) -> T* {
        static_assert(std::is_trivially_destructible<T>::value,
            "LinearArena::Allocate only supports trivially destructible types because Reset() does not call destructors!");
        if (COMPAT_UNLIKELY(count > std::numeric_limits<std::size_t>::max() / sizeof(T))) {
            throw std::length_error("LinearArena::Allocate<T> count overflow");
        }
        return static_cast<T*>(Allocate(sizeof(T) * count, alignof(T)));
    }

    /// <summary>
    /// Allocates a typed array in the arena and returns an ArenaSpan view.
    /// 在連續平坦記憶體池中配置型別化陣列，並傳回 ArenaSpan 視圖。
    /// </summary>
    /// <typeparam name="T">Element type, must be trivially destructible. / 元素型別，必須為可平凡解構型別。</typeparam>
    /// <param name="count">Number of elements. / 元素數量。</param>
    /// <returns>ArenaSpan view over the allocated elements. / ArenaSpan 視圖。</returns>
    template <typename T>
    auto AllocateSpan(std::size_t count) -> ArenaSpan<T> {
        static_assert(std::is_trivially_destructible<T>::value,
            "LinearArena::AllocateSpan only supports trivially destructible types!");
        if (count == 0) {
            return ArenaSpan<T>();
        }
        T* const ptr = Allocate<T>(count);
        return ArenaSpan<T>(ptr, count);
    }

    /// <summary>
    /// Deep-copies a string into the arena with null termination and returns a lifetime-bound view.
    /// 在平坦記憶體池中配置並深拷貝含結尾空字元的字串內容，傳回生命週期繫結於 Arena 的字串視圖。
    /// </summary>
    /// <param name="str">Source string view. / 來源字串視圖。</param>
    /// <returns>String view bound to the arena buffer. / 繫結於 Arena 平坦緩衝區之 string_view。</returns>
    /// <exception cref="std::length_error">Thrown if str.size() + 1 overflows size_t. / 若字串長度溢位時擲出例外。</exception>
    auto AllocateString(compat::string_view str) -> compat::string_view {
        if (str.empty()) {
            return compat::string_view();
        }
        if (COMPAT_UNLIKELY(str.size() > std::numeric_limits<std::size_t>::max() - 1)) {
            throw std::length_error("LinearArena::AllocateString length overflow");
        }
        char* const mem = static_cast<char*>(Allocate(str.size() + 1, alignof(char)));
        std::memcpy(mem, str.data(), str.size());
        mem[str.size()] = '\0';
        return compat::string_view(mem, str.size());
    }

    /// <summary>
    /// Resets the allocation offset in O(1) while retaining backing memory for reuse.
    /// 幀末 O(1) 重設偏移指標，保留實體記憶體供下一幀重用。
    /// </summary>
    auto Reset() noexcept -> void {
        m_offset = 0;
    }

    /// <summary>
    /// Returns the number of bytes currently used in the arena.
    /// 取得目前已使用字節數。
    /// </summary>
    /// <returns>Used byte count. / 已使用位元組數。</returns>
    COMPAT_NODISCARD auto GetUsedBytes() const noexcept -> std::size_t {
        return m_offset;
    }

    /// <summary>
    /// Returns the total allocated capacity in bytes.
    /// 取得目前總容量 (字節)。
    /// </summary>
    /// <returns>Total capacity in bytes. / 總容量位元組數。</returns>
    COMPAT_NODISCARD auto GetCapacity() const noexcept -> std::size_t {
        return m_capacity;
    }

    /// <summary>
    /// Returns a const raw pointer to the flat arena buffer.
    /// 取得平坦緩衝區原始資料指標 (常數重載)。
    /// </summary>
    /// <returns>Read-only pointer to buffer. / 平坦緩衝區唯讀指標。</returns>
    COMPAT_NODISCARD auto GetData() const noexcept -> const std::uint8_t* {
        return m_buffer.data();
    }

    /// <summary>
    /// Returns a mutable raw pointer to the flat arena buffer.
    /// 取得平坦緩衝區原始資料指標。
    /// </summary>
    /// <returns>Pointer to buffer. / 平坦緩衝區指標。</returns>
    COMPAT_NODISCARD auto GetData() noexcept -> std::uint8_t* {
        return m_buffer.data();
    }

    /// <summary>
    /// Returns a read-only contiguous span over currently used arena bytes.
    /// 取得目前已使用平坦資料之連續切片視圖 (span, 唯讀)。
    /// </summary>
    /// <returns>Read-only span view. / 唯讀 span 視圖。</returns>
    COMPAT_NODISCARD auto GetSpan() const noexcept -> compat::span<const std::uint8_t> {
        return compat::span<const std::uint8_t>(m_buffer.data(), m_offset);
    }

    /// <summary>
    /// Returns a mutable contiguous span over currently used arena bytes.
    /// 取得目前已使用平坦資料之連續切片視圖 (span, 可寫)。
    /// </summary>
    /// <returns>Mutable span view. / 可寫 span 視圖。</returns>
    COMPAT_NODISCARD auto GetSpan() noexcept -> compat::span<std::uint8_t> {
        return compat::span<std::uint8_t>(m_buffer.data(), m_offset);
    }

private:
    // Contiguous backing byte storage / 連續底層位元組儲存區
    std::vector<std::uint8_t> m_buffer;
    // Current buffer capacity in bytes / 目前緩衝區容量 (位元組)
    std::size_t               m_capacity = 0;
    // Current bump-allocation byte offset / 目前線性分配偏移量 (位元組)
    std::size_t               m_offset = 0;
};

} // namespace rendering
} // namespace cppui
