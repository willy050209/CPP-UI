// filepath: include/ui/rendering/DisplayList.hpp
/**
 * @file DisplayList.hpp
 * @brief Lightweight drawing command stream container supporting binary serialization,
 *        flat arena allocation, and lock-free iterative playback.
 *        輕量繪圖指令串流容器，支援指令二進位序列化、平坦記憶體池與無鎖迭代重播。
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Attributes.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/text/TextLayout.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Lifecycle state machine for DisplayList recording, read-only playback, and reset.
/// DisplayList 錄製、唯讀重播與重設生命週期狀態機。
/// </summary>
enum class DisplayListState : std::uint8_t {
    Idle      = 0,
    Recording = 1,
    Sealed    = 2
};

/// <summary>
/// Lightweight drawing command stream container (DisplayList).
/// Encapsulates a page-chained linear arena, an explicit recording/sealed state machine,
/// and lock-free linear playback across active arena pages.
/// 輕量繪圖指令串流容器 (DisplayList)。
/// 封裝分頁鏈結線性記憶體池、明確之錄製／唯讀封存狀態機，以及無鎖線性重播。
/// </summary>
class DisplayList {
public:
    /// <summary>
    /// Constructs a DisplayList with an arena of the specified initial capacity.
    /// 建構顯示清單，配置指定初始容量之平坦記憶體池。
    /// </summary>
    /// <param name="initialCapacity">Initial capacity in bytes. / 初始容量位元組數。</param>
    explicit DisplayList(std::size_t initialCapacity = LinearArena::DEFAULT_CAPACITY)
        : m_arena(initialCapacity) {}

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~DisplayList() = default;

    // Copy operations disabled; move operations enabled
    // 禁止拷貝，允許移動
    DisplayList(const DisplayList&) = delete;
    auto operator=(const DisplayList&) -> DisplayList& = delete;

    /// <summary>
    /// Move constructor transferring command stream, state, and retained layout ownership.
    /// 移動建構子，轉移指令串流、狀態與保留排版物件之所有權。
    /// </summary>
    /// <param name="other">Source DisplayList to move from. / 來源右值顯示清單。</param>
    DisplayList(DisplayList&& other) noexcept
        : m_arena(std::move(other.m_arena)),
          m_opCount(other.m_opCount),
          m_state(other.m_state),
          m_retainedLayouts(std::move(other.m_retainedLayouts)) {
        other.m_opCount = 0;
        other.m_state = DisplayListState::Idle;
    }

    /// <summary>
    /// Move assignment operator transferring command stream, state, and retained layout ownership.
    /// 移動賦值運算子，轉移指令串流、狀態與保留排版物件之所有權。
    /// </summary>
    /// <param name="other">Source DisplayList to move from. / 來源右值顯示清單。</param>
    /// <returns>Reference to this DisplayList. / 自我引用。</returns>
    auto operator=(DisplayList&& other) noexcept -> DisplayList& {
        if (this != &other) {
            m_arena = std::move(other.m_arena);
            m_opCount = other.m_opCount;
            m_state = other.m_state;
            m_retainedLayouts = std::move(other.m_retainedLayouts);
            other.m_opCount = 0;
            other.m_state = DisplayListState::Idle;
        }
        return *this;
    }

    /// <summary>
    /// Explicitly begins a new recording pass from Idle state.
    /// 明確從 Idle 狀態開啟新一輪繪圖指令錄製。
    /// </summary>
    /// <exception cref="std::logic_error">Thrown if already Sealed or already Recording. / 若目前處於已封存或錄製中狀態則擲出例外。</exception>
    auto BeginRecord() -> void {
        if (m_state == DisplayListState::Sealed) {
            throw std::logic_error("DisplayList::BeginRecord cannot start from Sealed state; call Reset() or Clear() first.");
        }
        if (m_state == DisplayListState::Recording) {
            throw std::logic_error("DisplayList::BeginRecord called while already Recording.");
        }
        m_state = DisplayListState::Recording;
    }

    /// <summary>
    /// Transitions the DisplayList into Sealed (immutable read-only) state for playback.
    /// 將顯示清單轉為 Sealed (不可變唯讀重播) 狀態，禁止後續寫入直到重設。
    /// </summary>
    auto EndRecord() noexcept -> void {
        m_state = DisplayListState::Sealed;
    }

    /// <summary>
    /// Alias for EndRecord(): seals the command stream for immutable playback.
    /// EndRecord() 別名：封存顯示清單為唯讀重播狀態。
    /// </summary>
    auto Seal() noexcept -> void {
        EndRecord();
    }

    /// <summary>
    /// Returns the current recording lifecycle state.
    /// 取得目前顯示清單狀態機狀態。
    /// </summary>
    /// <returns>Current lifecycle state. / 目前顯示清單狀態機狀態。</returns>
    COMPAT_NODISCARD auto GetState() const noexcept -> DisplayListState {
        return m_state;
    }

    /// <summary>
    /// Checks whether the DisplayList is currently sealed for read-only playback.
    /// 檢查顯示清單是否處於唯讀封存狀態。
    /// </summary>
    /// <returns>True if sealed for read-only playback, false otherwise. / 若處於唯讀封存狀態則傳回 true。</returns>
    COMPAT_NODISCARD auto IsSealed() const noexcept -> bool {
        return m_state == DisplayListState::Sealed;
    }

    /// <summary>
    /// Reserves storage in the arena for an operation header, PayloadType, and trailing variable-length data,
    /// returning writable pointers directly into the arena (zero intermediate heap buffers).
    /// 直接於線性記憶體池配置標頭、負載與附加資料區段並傳回可寫指標，徹底消除暫存堆積向量配置。
    /// </summary>
    /// <typeparam name="PayloadType">Trivially destructible payload type. / 必須為可平凡解構之負載型別。</typeparam>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="extraBytes">Number of trailing extra bytes. / 附加資料位元組數。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    /// <returns>Pair of pointers to PayloadType and trailing byte region. / 指向負載與附加位元組區段之指標組。</returns>
    /// <exception cref="std::logic_error">Thrown if DisplayList is Sealed. / 若清單已封存則擲出例外。</exception>
    /// <exception cref="std::length_error">Thrown if total operation size overflows header limits. / 若總長度溢位時擲出例外。</exception>
    template <typename PayloadType>
    auto AllocateOpWithData(
        const DrawOpType type,
        const std::size_t extraBytes,
        const std::uint16_t flags = 0
    ) -> std::pair<PayloadType*, std::uint8_t*> {
        static_assert(std::is_trivially_destructible<PayloadType>::value,
            "DisplayList::AllocateOpWithData only supports trivially destructible PayloadType!");
        EnsureWritable();

        constexpr std::size_t kBaseSize = sizeof(DrawOpHeader) + sizeof(PayloadType);
        if (COMPAT_UNLIKELY(extraBytes > std::numeric_limits<std::uint32_t>::max() - kBaseSize - 7)) {
            throw std::length_error("DisplayList::AllocateOpWithData size overflow");
        }

        const std::size_t rawSize = kBaseSize + extraBytes;
        const std::size_t alignedSize = (rawSize + 7) & ~static_cast<std::size_t>(7);
        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(alignedSize, 8));

        auto* const header = ::new (static_cast<void*>(mem)) DrawOpHeader();
        header->type = type;
        header->flags = flags;
        header->size = static_cast<std::uint32_t>(alignedSize);

        auto* const destPayload = ::new (static_cast<void*>(mem + sizeof(DrawOpHeader))) PayloadType;
        std::uint8_t* const extraPtr = (extraBytes > 0) ? (mem + kBaseSize) : nullptr;
        ++m_opCount;
        return { destPayload, extraPtr };
    }

    /// <summary>
    /// Serializes a drawing operation with a fixed-size payload into the flat arena (8-byte aligned).
    /// 將帶有固定負載的繪圖操作寫入平坦記憶體池 (保證 8 字節對齊)。
    /// </summary>
    /// <typeparam name="PayloadType">Trivially destructible payload type. / 必須為可平凡解構之負載型別。</typeparam>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="payload">Payload structure to serialize. / 欲序列化之負載結構。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    template <typename PayloadType>
    auto PushOp(DrawOpType type, const PayloadType& payload, std::uint16_t flags = 0) -> void {
        static_assert(std::is_trivially_destructible<PayloadType>::value,
            "DisplayList::PushOp only supports trivially destructible PayloadType!");
        EnsureWritable();

        constexpr std::size_t kRawSize = sizeof(DrawOpHeader) + sizeof(PayloadType);
        constexpr std::size_t kAlignedSize = (kRawSize + 7) & ~static_cast<std::size_t>(7);
        static_assert(kAlignedSize <= std::numeric_limits<std::uint32_t>::max(),
            "DisplayList::PushOp payload size exceeds uint32_t header limit!");

        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(kAlignedSize, 8));

        auto* const header = ::new (static_cast<void*>(mem)) DrawOpHeader();
        header->type = type;
        header->flags = flags;
        header->size = static_cast<std::uint32_t>(kAlignedSize);

        ::new (static_cast<void*>(mem + sizeof(DrawOpHeader))) PayloadType(payload);

        ++m_opCount;
    }

    /// <summary>
    /// Serializes a drawing operation with a payload and trailing variable-length binary data (8-byte aligned).
    /// 將帶有變長二進位資料的繪圖操作寫入平坦記憶體池 (保證 8 字節對齊)。
    /// </summary>
    /// <typeparam name="PayloadType">Trivially destructible payload type. / 必須為可平凡解構之負載型別。</typeparam>
    /// <typeparam name="ExtraElem">Trivially copyable trailing element type. / 可平凡複製的附加資料元素型別。</typeparam>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="payload">Payload structure to serialize. / 欲序列化之負載結構。</param>
    /// <param name="extraData">Read-only span of trailing elements. / 附加二進位或陣列元素唯讀視圖。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    /// <exception cref="std::logic_error">Thrown if DisplayList is Sealed. / 若清單已封存則擲出例外。</exception>
    /// <exception cref="std::length_error">Thrown if total operation size overflows header limits. / 若操作總長度超過標頭上限時擲出例外。</exception>
    template <typename PayloadType, typename ExtraElem = std::uint8_t>
    auto PushOpWithData(
        const DrawOpType type,
        const PayloadType& payload,
        const compat::span<const ExtraElem> extraData,
        const std::uint16_t flags = 0
    ) -> void {
        static_assert(std::is_trivially_copyable<ExtraElem>::value,
            "DisplayList::PushOpWithData only supports trivially copyable extra elements!");
        const std::size_t extraBytes = extraData.size() * sizeof(ExtraElem);
        const auto allocated = AllocateOpWithData<PayloadType>(type, extraBytes, flags);
        *allocated.first = payload;

        if (!extraData.empty()) {
            std::memcpy(allocated.second, extraData.data(), extraBytes);
        }
    }

    /// <summary>
    /// Serializes a header-only operation (e.g., PopClip, PopOpacity, Restore) with 8-byte alignment.
    /// 寫入僅有標頭的操作 (如 PopClip, PopOpacity, Restore，保證 8 字節對齊)。
    /// </summary>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    /// <exception cref="std::logic_error">Thrown if DisplayList is Sealed. / 若清單已封存則擲出例外。</exception>
    auto PushHeaderOnly(DrawOpType type, std::uint16_t flags = 0) -> void {
        EnsureWritable();
        constexpr std::size_t kRawSize = sizeof(DrawOpHeader);
        constexpr std::size_t kAlignedSize = (kRawSize + 7) & ~static_cast<std::size_t>(7);
        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(kAlignedSize, 8));

        auto* const header = ::new (static_cast<void*>(mem)) DrawOpHeader();
        header->type = type;
        header->flags = flags;
        header->size = static_cast<std::uint32_t>(kAlignedSize);

        ++m_opCount;
    }

    /// <summary>
    /// Retains shared ownership of a TextLayout until this DisplayList is cleared or destroyed.
    /// 保留 TextLayout 共享所有權與生命週期，直到顯示清單重設或解構。
    /// </summary>
    /// <param name="layout">TextLayout reference to retain. / 欲保留的 TextLayout 物件引用。</param>
    /// <exception cref="std::logic_error">Thrown if DisplayList is Sealed. / 若清單已封存則擲出例外。</exception>
    auto RetainLayout(const text::TextLayout& layout) -> void {
        EnsureWritable();
        m_retainedLayouts.push_back(layout);
    }

    /// <summary>
    /// Iterates sequentially over all serialized binary drawing operations across all active arena pages.
    /// Visitor signature: void(const DrawOpHeader& header, const void* payload).
    /// 依序遍歷重播所有作用中記憶體分頁之二進位繪圖操作。
    /// Visitor 簽章: void(const DrawOpHeader& header, const void* payload)。
    /// </summary>
    /// <typeparam name="Visitor">Callable visitor type. / 可呼叫的訪客型別。</typeparam>
    /// <param name="visitor">Visitor callback invoked per operation. / 每筆操作呼叫的訪客回呼。</param>
    template <typename Visitor>
    auto ForEach(Visitor&& visitor) const -> void {
        const std::size_t activePages = m_arena.GetActivePageCount();
        for (std::size_t pageIdx = 0; pageIdx < activePages; ++pageIdx) {
            const compat::span<const std::uint8_t> pageSpan = m_arena.GetPageSpan(pageIdx);
            const std::uint8_t* current = pageSpan.data();
            const std::uint8_t* const end = current + pageSpan.size();

            while (current < end) {
                DrawOpHeader header{};
                std::memcpy(&header, current, sizeof(DrawOpHeader));
                if (COMPAT_UNLIKELY(header.size == 0)) {
                    // Guard against infinite loop on malformed zero-size header
                    // 防禦異常零長度標頭造成的無窮迴圈
                    break;
                }

                const void* const payload = current + sizeof(DrawOpHeader);
                visitor(header, payload);

                current += header.size;
            }
        }
    }

    /// <summary>
    /// Resets the command stream in O(1) at frame end, retaining backing memory and returning state to Idle.
    /// 幀末 O(1) 重設整個命令流、保留底層緩衝區並將狀態機還原為 Idle。
    /// </summary>
    auto Clear() noexcept -> void {
        m_arena.Reset();
        m_opCount = 0;
        m_state = DisplayListState::Idle;
        m_retainedLayouts.clear();
    }

    /// <summary>
    /// Alias for Clear(): resets the DisplayList state machine and arena offset for the next frame.
    /// Clear() 別名：重設顯示清單狀態機與線性池偏移供下一幀復用。
    /// </summary>
    auto Reset() noexcept -> void {
        Clear();
    }

    /// <summary>
    /// Returns the number of recorded drawing operations.
    /// 取得已錄製之操作指令數量。
    /// </summary>
    /// <returns>Operation count. / 操作指令數值。</returns>
    COMPAT_NODISCARD auto GetOpCount() const noexcept -> std::size_t { return m_opCount; }

    /// <summary>
    /// Returns the total bytes currently used in the flat arena.
    /// 取得平坦記憶體池當前已用位元組數。
    /// </summary>
    /// <returns>Used byte count. / 已用位元組數。</returns>
    COMPAT_NODISCARD auto GetTotalBytes() const noexcept -> std::size_t { return m_arena.GetUsedBytes(); }

    /// <summary>
    /// Checks whether the DisplayList contains zero operations.
    /// 檢查顯示清單是否為空。
    /// </summary>
    /// <returns>True if empty. / 若為空傳回 true。</returns>
    COMPAT_NODISCARD auto IsEmpty() const noexcept -> bool { return m_opCount == 0; }

    /// <summary>
    /// Returns a read-only span view over the underlying binary command stream buffer (primary page).
    /// 取得命令串流底層連續二進位緩衝區切片視圖 (span)。
    /// </summary>
    /// <returns>Read-only byte span view. / 唯讀 span 緩衝區切片。</returns>
    COMPAT_NODISCARD auto GetBufferSpan() const noexcept CPPUI_LIFETIMEBOUND -> compat::span<const std::uint8_t> {
        return m_arena.GetSpan();
    }

    /// <summary>
    /// Returns a reusable point scratch buffer owned by the DisplayList to eliminate per-call path flattening allocations.
    /// 取得由 DisplayList 持有之可複用頂點暫存緩衝區，消除每次路徑平坦化之堆積配置。
    /// </summary>
    /// <returns>Mutable point scratch vector whose capacity is retained across Clear(). / 跨幀保留容量之暫存點向量。</returns>
    COMPAT_NODISCARD auto GetScratchPoints() noexcept -> std::vector<core::Point>& {
        return m_scratchPoints;
    }

private:
    auto EnsureWritable() -> void {
        if (COMPAT_UNLIKELY(m_state == DisplayListState::Sealed)) {
            throw std::logic_error("DisplayList cannot accept commands while in Sealed state; call Reset() or Clear() first.");
        }
        m_state = DisplayListState::Recording;
    }

    // Page-chained arena storing serialized binary commands / 儲存序列化二進位指令的分頁線性記憶體池
    LinearArena                   m_arena;
    // Number of recorded commands / 已錄製指令數量
    std::size_t                   m_opCount = 0;
    // Lifecycle state / 錄製與重播狀態機
    DisplayListState              m_state = DisplayListState::Idle;
    // Shared references keeping TextLayout handles alive through playback / 維持 TextLayout 控制代碼於重播期間存活的共享參考集合
    std::vector<text::TextLayout> m_retainedLayouts;
    // Reusable scratch buffer for path flattening during recording / 錄製期間路徑平坦化復用緩衝區
    std::vector<core::Point>      m_scratchPoints;
};

/// <summary>
/// Lock-free double-buffered DisplayList owner decoupling UI command recording
/// from render backend submission via atomic buffer index swapping and zero per-frame allocations.
/// 無鎖雙緩衝 DisplayList 控制器。
/// 透過原子緩衝區索引交換實現「UI 執行緒錄製」與「渲染執行緒重播」之無鎖解耦與零配置復用。
/// </summary>
class DisplayListDoubleBuffer final {
public:
    /// <summary>
    /// Constructs two pre-allocated DisplayList arenas of the specified initial page capacity.
    /// 建構預先配置指定初始容量之雙緩衝 DisplayList 陣列。
    /// </summary>
    /// <param name="initialCapacity">Initial capacity per buffer arena in bytes. / 每組緩衝區初始容量 (位元組)。</param>
    explicit DisplayListDoubleBuffer(std::size_t initialCapacity = LinearArena::DEFAULT_CAPACITY)
        : m_buffers{ DisplayList(initialCapacity), DisplayList(initialCapacity) } {}

    DisplayListDoubleBuffer(const DisplayListDoubleBuffer&) = delete;
    auto operator=(const DisplayListDoubleBuffer&) -> DisplayListDoubleBuffer& = delete;
    DisplayListDoubleBuffer(DisplayListDoubleBuffer&&) = delete;
    auto operator=(DisplayListDoubleBuffer&&) -> DisplayListDoubleBuffer& = delete;
    ~DisplayListDoubleBuffer() = default;

    /// <summary>
    /// Resets the active write DisplayList to Idle and transitions it to Recording state.
    /// Reuses existing arena pages with zero heap allocations.
    /// 重設當前寫入緩衝區並進入 Recording 錄製狀態，零配置復用既有分頁記憶體。
    /// </summary>
    /// <returns>Mutable reference to the write DisplayList. / 可寫之顯示清單參考。</returns>
    auto BeginWrite() -> DisplayList& {
        DisplayList& writeList = GetWriteBuffer();
        writeList.Reset();
        writeList.BeginRecord();
        return writeList;
    }

    /// <summary>
    /// Seals the completed write DisplayList and atomically swaps it to the read slot for backend playback.
    /// 封存已完成錄製的寫入緩衝區並原子交換至讀取槽位，供渲染後端唯讀重播。
    /// </summary>
    /// <returns>Const reference to the newly sealed read DisplayList. / 剛封存之唯讀顯示清單參考。</returns>
    auto EndWriteAndSwap() noexcept -> const DisplayList& {
        const std::size_t writeIdx = m_writeIndex.load(std::memory_order_relaxed);
        m_buffers[writeIdx].Seal();
        const std::size_t nextWriteIdx = 1 - writeIdx;
        m_writeIndex.store(nextWriteIdx, std::memory_order_release);
        return m_buffers[writeIdx];
    }

    /// <summary>
    /// Gets the current producer/UI write DisplayList.
    /// 取得目前寫入端 DisplayList。
    /// </summary>
    COMPAT_NODISCARD auto GetWriteBuffer() noexcept -> DisplayList& {
        return m_buffers[m_writeIndex.load(std::memory_order_acquire)];
    }

    /// <summary>
    /// Gets the latest sealed consumer/render read DisplayList.
    /// 取得最新封存之唯讀渲染端 DisplayList。
    /// </summary>
    COMPAT_NODISCARD auto GetReadBuffer() const noexcept -> const DisplayList& {
        const std::size_t readIdx = 1 - m_writeIndex.load(std::memory_order_acquire);
        return m_buffers[readIdx];
    }

private:
    std::array<DisplayList, 2> m_buffers;
    std::atomic<std::size_t>   m_writeIndex{ 0 };
};

} // namespace rendering
} // namespace cppui
