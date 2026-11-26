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
#include <utility>
#include <vector>
#include "compat/Compat.hpp"

#if defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define CPPUI_LINEAR_ARENA_ASAN 1
#  endif
#endif
#if !defined(CPPUI_LINEAR_ARENA_ASAN) && defined(__SANITIZE_ADDRESS__)
#  define CPPUI_LINEAR_ARENA_ASAN 1
#endif
#if defined(CPPUI_LINEAR_ARENA_ASAN) && defined(__has_include)
#  if __has_include(<sanitizer/asan_interface.h>)
#    include <sanitizer/asan_interface.h>
#    define CPPUI_HAS_ASAN_POISON 1
#  endif
#endif
#if !defined(CPPUI_HAS_ASAN_POISON)
#  define CPPUI_HAS_ASAN_POISON 0
#endif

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
/// High-efficiency page-chained linear bump-pointer allocator (LinearArena).
/// Pre-allocates contiguous backing pages for O(1) aligned allocation with pointer stability across growth,
/// O(1) end-of-frame reset retaining backing memory, and ASan manual memory poisoning on Reset().
/// 高效分頁鏈結線性記憶體池 (LinearArena)。
/// 預先配置連續記憶體分頁以提供 O(1) 指標遞增分配與擴展指標穩定性、O(1) 幀末重設復用，
/// 並於 AddressSanitizer 建置下在重設時主動執行記憶體毒化標記 (Poisoning) 捕捉跨幀懸空參照。
/// </summary>
class LinearArena {
public:
    // Default initial page capacity (256 KB) / 預設初始分頁容量 (256 KB)
    static constexpr std::size_t DEFAULT_CAPACITY = 256 * 1024;

    /// <summary>
    /// Constructs a linear arena with the specified initial page capacity.
    /// 建構分頁線性記憶體池，並預先配置指定初始分頁容量。
    /// </summary>
    /// <param name="initialCapacity">Initial page capacity in bytes. / 初始分頁容量位元組數。</param>
    explicit LinearArena(std::size_t initialCapacity = DEFAULT_CAPACITY)
        : m_defaultPageSize((std::max)(initialCapacity, std::size_t{4096})) {
        AppendPage(m_defaultPageSize);
    }

    /// <summary>
    /// Destructor that unpoisons all arena pages under ASan before releasing memory.
    /// 解構子，於 ASan 模式下釋放緩衝區前解除所有分頁之毒化標記。
    /// </summary>
    ~LinearArena() noexcept {
        UnpoisonAllPages();
    }

    // Copy operations disabled; move operations enabled
    // 禁止拷貝，允許移動
    LinearArena(const LinearArena&) = delete;
    auto operator=(const LinearArena&) -> LinearArena& = delete;

    /// <summary>
    /// Move constructor transferring arena page ownership without invalidating element addresses.
    /// 移動建構子，轉移分頁記憶體所有權。
    /// </summary>
    /// <param name="other">Source arena to move from. / 來源右值記憶體池。</param>
    LinearArena(LinearArena&& other) noexcept
        : m_pages(std::move(other.m_pages)),
          m_defaultPageSize(other.m_defaultPageSize),
          m_activePageIndex(other.m_activePageIndex),
          m_totalUsedBytes(other.m_totalUsedBytes),
          m_totalCapacity(other.m_totalCapacity) {
        other.m_activePageIndex = 0;
        other.m_totalUsedBytes = 0;
        other.m_totalCapacity = 0;
    }

    /// <summary>
    /// Move assignment operator transferring arena page ownership.
    /// 移動賦值運算子，轉移分頁記憶體所有權。
    /// </summary>
    /// <param name="other">Source arena to move from. / 來源右值記憶體池。</param>
    /// <returns>Reference to this arena. / 自我引用。</returns>
    auto operator=(LinearArena&& other) noexcept -> LinearArena& {
        if (this != &other) {
            UnpoisonAllPages();
            m_pages = std::move(other.m_pages);
            m_defaultPageSize = other.m_defaultPageSize;
            m_activePageIndex = other.m_activePageIndex;
            m_totalUsedBytes = other.m_totalUsedBytes;
            m_totalCapacity = other.m_totalCapacity;
            other.m_activePageIndex = 0;
            other.m_totalUsedBytes = 0;
            other.m_totalCapacity = 0;
        }
        return *this;
    }

    /// <summary>
    /// Indicates whether AddressSanitizer manual memory poisoning is compiled in.
    /// 查詢是否已編譯啟用 AddressSanitizer 手動記憶體毒化檢查。
    /// </summary>
    /// <returns>True if ASan manual poisoning is active. / 若啟用 ASan 毒化檢查則傳回 true。</returns>
    COMPAT_NODISCARD static constexpr auto IsAsanPoisoningEnabled() noexcept -> bool {
        return CPPUI_HAS_ASAN_POISON != 0;
    }

    /// <summary>
    /// Allocates the specified number of bytes with strict address alignment using O(1) pointer bumping.
    /// 採用 O(1) 指標遞增於目前分頁或新鏈結分頁分配對齊記憶體，並保證既有指標在擴容期間維持有效。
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

        constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
        if (COMPAT_UNLIKELY(alignment - 1 > kMaxSize - bytes)) {
            throw std::length_error("LinearArena::Allocate size overflow");
        }

        if (COMPAT_UNLIKELY(m_pages.empty())) {
            AppendPage(m_defaultPageSize);
        }

        // Fast path: bump within the currently active page without heap allocation
        // 熱路徑：於當前作用中分頁執行 O(1) 指標對齊遞增，零堆積配置
        for (;;) {
            ArenaPage& active = m_pages[m_activePageIndex];
            const std::uintptr_t baseAddr = reinterpret_cast<std::uintptr_t>(active.storage.data() + active.used);
            const std::uintptr_t alignedAddr = (baseAddr + (alignment - 1)) & ~(static_cast<std::uintptr_t>(alignment - 1));
            const std::size_t padding = static_cast<std::size_t>(alignedAddr - baseAddr);
            const std::size_t remaining = active.storage.size() - active.used;

            if (COMPAT_LIKELY(padding <= remaining && bytes <= remaining - padding)) {
                const std::size_t delta = padding + bytes;
                active.used += delta;
                m_totalUsedBytes += delta;
#if CPPUI_HAS_ASAN_POISON
                ASAN_UNPOISON_MEMORY_REGION(reinterpret_cast<void*>(alignedAddr), bytes);
#endif
                return reinterpret_cast<void*>(alignedAddr);
            }

            // Advance to next pre-allocated page or allocate a chained page
            // 切換至下一個保留分頁或鏈結新分頁
            if (m_activePageIndex + 1 < m_pages.size()) {
                ++m_activePageIndex;
            } else {
                const std::size_t prevPageSize = active.storage.size();
                const std::size_t doubled = (prevPageSize <= kMaxSize / 2) ? (prevPageSize * 2) : kMaxSize;
                const std::size_t minNeeded = bytes + alignment;
                const std::size_t nextCap = (std::max)((std::max)(m_defaultPageSize, doubled), minNeeded);
                AppendPage(nextCap);
                m_activePageIndex = m_pages.size() - 1;
            }
        }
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
    /// Resets all page offsets in O(1) per page while retaining backing memory for zero-alloc reuse.
    /// Under ASan builds, poisons the reset page regions to catch dangling cross-frame references.
    /// 幀末 O(1) 重設所有分頁偏移指標並保留記憶體供下幀復用；於 ASan 建置下主動毒化舊區間捕捉懸空參照。
    /// </summary>
    auto Reset() noexcept -> void {
        if (!m_pages.empty()) {
            const std::size_t resetEnd = (std::min)(m_activePageIndex + 1, m_pages.size());
            for (std::size_t i = 0; i < resetEnd; ++i) {
                if (m_pages[i].used > 0) {
#if CPPUI_HAS_ASAN_POISON
                    ASAN_POISON_MEMORY_REGION(m_pages[i].storage.data(), m_pages[i].storage.size());
#endif
                    m_pages[i].used = 0;
                }
            }
        }
        m_activePageIndex = 0;
        m_totalUsedBytes = 0;
    }

    /// <summary>
    /// Returns the total number of bytes currently used across all arena pages.
    /// 取得目前已使用字節數總和。
    /// </summary>
    /// <returns>Used byte count. / 已使用位元組數。</returns>
    COMPAT_NODISCARD auto GetUsedBytes() const noexcept -> std::size_t {
        return m_totalUsedBytes;
    }

    /// <summary>
    /// Returns the total allocated capacity across all pages in bytes.
    /// 取得目前所有分頁總容量 (位元組)。
    /// </summary>
    /// <returns>Total capacity in bytes. / 總容量位元組數。</returns>
    COMPAT_NODISCARD auto GetCapacity() const noexcept -> std::size_t {
        return m_totalCapacity;
    }

    /// <summary>
    /// Returns the total number of allocated backing pages.
    /// 取得已配置的實體分頁總數。
    /// </summary>
    /// <returns>Page count. / 分頁數量。</returns>
    COMPAT_NODISCARD auto GetPageCount() const noexcept -> std::size_t {
        return m_pages.size();
    }

    /// <summary>
    /// Returns the number of pages that contain allocated bytes in the current frame.
    /// 取得本幀包含已使用資料之分頁數量。
    /// </summary>
    /// <returns>Active page count. / 本幀使用分頁數。</returns>
    COMPAT_NODISCARD auto GetActivePageCount() const noexcept -> std::size_t {
        return m_totalUsedBytes == 0 ? 0 : (m_activePageIndex + 1);
    }

    /// <summary>
    /// Returns a read-only span over the used bytes of a specific arena page.
    /// 取得指定索引分頁中已使用區間之唯讀切片視圖。
    /// </summary>
    /// <param name="pageIndex">Zero-based page index. / 分頁索引。</param>
    /// <returns>Read-only byte span for the page. / 該分頁之唯讀位元組 span。</returns>
    COMPAT_NODISCARD auto GetPageSpan(const std::size_t pageIndex) const noexcept -> compat::span<const std::uint8_t> {
        if (pageIndex >= m_pages.size()) {
            return {};
        }
        return compat::span<const std::uint8_t>(m_pages[pageIndex].storage.data(), m_pages[pageIndex].used);
    }

    /// <summary>
    /// Returns a const raw pointer to the primary arena page buffer.
    /// 取得主分頁緩衝區原始資料指標 (常數重載)。
    /// </summary>
    /// <returns>Read-only pointer to first page buffer, or nullptr if empty. / 主分頁唯讀指標。</returns>
    COMPAT_NODISCARD auto GetData() const noexcept -> const std::uint8_t* {
        return m_pages.empty() ? nullptr : m_pages[0].storage.data();
    }

    /// <summary>
    /// Returns a mutable raw pointer to the primary arena page buffer.
    /// 取得主分頁緩衝區原始資料指標。
    /// </summary>
    /// <returns>Pointer to first page buffer, or nullptr if empty. / 主分頁緩衝區指標。</returns>
    COMPAT_NODISCARD auto GetData() noexcept -> std::uint8_t* {
        return m_pages.empty() ? nullptr : m_pages[0].storage.data();
    }

    /// <summary>
    /// Returns a read-only contiguous span over currently used bytes in the primary page.
    /// 取得主分頁已使用資料之連續切片視圖 (span, 唯讀)。
    /// </summary>
    /// <returns>Read-only span view. / 唯讀 span 視圖。</returns>
    COMPAT_NODISCARD auto GetSpan() const noexcept -> compat::span<const std::uint8_t> {
        if (m_pages.empty()) {
            return {};
        }
        return compat::span<const std::uint8_t>(m_pages[0].storage.data(), m_pages[0].used);
    }

    /// <summary>
    /// Returns a mutable contiguous span over currently used bytes in the primary page.
    /// 取得主分頁已使用資料之連續切片視圖 (span, 可寫)。
    /// </summary>
    /// <returns>Mutable span view. / 可寫 span 視圖。</returns>
    COMPAT_NODISCARD auto GetSpan() noexcept -> compat::span<std::uint8_t> {
        if (m_pages.empty()) {
            return {};
        }
        return compat::span<std::uint8_t>(m_pages[0].storage.data(), m_pages[0].used);
    }

private:
    struct ArenaPage final {
        std::vector<std::uint8_t> storage;
        std::size_t               used{ 0 };
    };

    auto AppendPage(const std::size_t pageBytes) -> void {
        ArenaPage page;
        page.storage.resize(pageBytes);
        page.used = 0;
#if CPPUI_HAS_ASAN_POISON
        ASAN_POISON_MEMORY_REGION(page.storage.data(), page.storage.size());
#endif
        m_totalCapacity += pageBytes;
        m_pages.push_back(std::move(page));
    }

    auto UnpoisonAllPages() noexcept -> void {
#if CPPUI_HAS_ASAN_POISON
        for (ArenaPage& page : m_pages) {
            if (!page.storage.empty()) {
                ASAN_UNPOISON_MEMORY_REGION(page.storage.data(), page.storage.size());
            }
        }
#endif
    }

    // Chained backing memory pages / 鏈結分頁底層儲存區
    std::vector<ArenaPage> m_pages;
    // Minimum default page size for initial/new pages / 預設最小分頁大小
    std::size_t            m_defaultPageSize{ DEFAULT_CAPACITY };
    // Index of the currently active allocation page / 當前作用中配置分頁索引
    std::size_t            m_activePageIndex{ 0 };
    // Total used bytes across all pages / 所有分頁累積已使用位元組數
    std::size_t            m_totalUsedBytes{ 0 };
    // Total capacity across all allocated pages / 所有分頁總容量 (位元組)
    std::size_t            m_totalCapacity{ 0 };
};

} // namespace rendering
} // namespace cppui
