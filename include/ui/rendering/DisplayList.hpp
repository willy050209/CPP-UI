// filepath: include/ui/rendering/DisplayList.hpp
/**
 * @file DisplayList.hpp
 * @brief Lightweight drawing command stream container supporting binary serialization,
 *        flat arena allocation, and lock-free iterative playback.
 *        輕量繪圖指令串流容器，支援指令二進位序列化、平坦記憶體池與無鎖迭代重播。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/text/TextLayout.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Lightweight drawing command stream container (DisplayList).
/// Encapsulates a contiguous flat arena for high-speed binary serialization and lock-free playback.
/// 輕量繪圖指令串流容器 (DisplayList)。
/// 封裝連續平坦記憶體池，提供指令的高速二進位序列化與無鎖迭代重播。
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
    /// Move constructor transferring command stream and retained layout ownership.
    /// 移動建構子，轉移指令串流與保留排版物件之所有權。
    /// </summary>
    /// <param name="other">Source DisplayList to move from. / 來源右值顯示清單。</param>
    DisplayList(DisplayList&& other) noexcept
        : m_arena(std::move(other.m_arena)),
          m_opCount(other.m_opCount),
          m_retainedLayouts(std::move(other.m_retainedLayouts)) {
        other.m_opCount = 0;
    }

    /// <summary>
    /// Move assignment operator transferring command stream and retained layout ownership.
    /// 移動賦值運算子，轉移指令串流與保留排版物件之所有權。
    /// </summary>
    /// <param name="other">Source DisplayList to move from. / 來源右值顯示清單。</param>
    /// <returns>Reference to this DisplayList. / 自我引用。</returns>
    auto operator=(DisplayList&& other) noexcept -> DisplayList& {
        if (this != &other) {
            m_arena = std::move(other.m_arena);
            m_opCount = other.m_opCount;
            m_retainedLayouts = std::move(other.m_retainedLayouts);
            other.m_opCount = 0;
        }
        return *this;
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

        constexpr std::size_t kRawSize = sizeof(DrawOpHeader) + sizeof(PayloadType);
        constexpr std::size_t kAlignedSize = (kRawSize + 7) & ~static_cast<std::size_t>(7);
        static_assert(kAlignedSize <= std::numeric_limits<std::uint32_t>::max(),
            "DisplayList::PushOp payload size exceeds uint32_t header limit!");

        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(kAlignedSize, 8));

        auto* const header = reinterpret_cast<DrawOpHeader*>(mem);
        header->type = type;
        header->flags = flags;
        header->size = static_cast<std::uint32_t>(kAlignedSize);

        auto* const destPayload = reinterpret_cast<PayloadType*>(mem + sizeof(DrawOpHeader));
        *destPayload = payload;

        ++m_opCount;
    }

    /// <summary>
    /// Serializes a drawing operation with a payload and trailing variable-length binary data (8-byte aligned).
    /// 將帶有變長二進位資料的繪圖操作寫入平坦記憶體池 (保證 8 字節對齊)。
    /// </summary>
    /// <typeparam name="PayloadType">Trivially destructible payload type. / 必須為可平凡解構之負載型別。</typeparam>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="payload">Payload structure to serialize. / 欲序列化之負載結構。</param>
    /// <param name="extraData">Pointer to trailing extra bytes. / 指向附加二進位資料的指標。</param>
    /// <param name="extraBytes">Number of trailing extra bytes. / 附加資料位元組數。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    /// <exception cref="std::length_error">Thrown if total operation size overflows header limits. / 若操作總長度超過標頭上限時擲出例外。</exception>
    template <typename PayloadType>
    auto PushOpWithData(DrawOpType type, const PayloadType& payload, const void* extraData, std::size_t extraBytes, std::uint16_t flags = 0) -> void {
        static_assert(std::is_trivially_destructible<PayloadType>::value,
            "DisplayList::PushOpWithData only supports trivially destructible PayloadType!");

        constexpr std::size_t kBaseSize = sizeof(DrawOpHeader) + sizeof(PayloadType);
        if (COMPAT_UNLIKELY(extraBytes > std::numeric_limits<std::uint32_t>::max() - kBaseSize - 7)) {
            throw std::length_error("DisplayList::PushOpWithData size overflow");
        }

        const std::size_t rawSize = kBaseSize + extraBytes;
        const std::size_t alignedSize = (rawSize + 7) & ~static_cast<std::size_t>(7);
        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(alignedSize, 8));

        auto* const header = reinterpret_cast<DrawOpHeader*>(mem);
        header->type = type;
        header->flags = flags;
        header->size = static_cast<std::uint32_t>(alignedSize);

        auto* const destPayload = reinterpret_cast<PayloadType*>(mem + sizeof(DrawOpHeader));
        *destPayload = payload;

        if (extraData && extraBytes > 0) {
            std::memcpy(mem + sizeof(DrawOpHeader) + sizeof(PayloadType), extraData, extraBytes);
        }

        ++m_opCount;
    }

    /// <summary>
    /// Serializes a header-only operation (e.g., PopClip, PopOpacity, Restore) with 8-byte alignment.
    /// 寫入僅有標頭的操作 (如 PopClip, PopOpacity, Restore，保證 8 字節對齊)。
    /// </summary>
    /// <param name="type">Operation opcode. / 操作指令類型。</param>
    /// <param name="flags">Optional operation flags. / 可選之操作標誌位元。</param>
    auto PushHeaderOnly(DrawOpType type, std::uint16_t flags = 0) -> void {
        constexpr std::size_t kRawSize = sizeof(DrawOpHeader);
        constexpr std::size_t kAlignedSize = (kRawSize + 7) & ~static_cast<std::size_t>(7);
        auto* const mem = static_cast<std::uint8_t*>(m_arena.Allocate(kAlignedSize, 8));

        auto* const header = reinterpret_cast<DrawOpHeader*>(mem);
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
    auto RetainLayout(const text::TextLayout& layout) -> void {
        m_retainedLayouts.push_back(layout);
    }

    /// <summary>
    /// Iterates over all serialized binary drawing operations for playback.
    /// Visitor signature: void(const DrawOpHeader& header, const void* payload).
    /// 遍歷重播所有二進位繪圖操作。
    /// Visitor 簽章: void(const DrawOpHeader& header, const void* payload)。
    /// </summary>
    /// <typeparam name="Visitor">Callable visitor type. / 可呼叫的訪客型別。</typeparam>
    /// <param name="visitor">Visitor callback invoked per operation. / 每筆操作呼叫的訪客回呼。</param>
    template <typename Visitor>
    auto ForEach(Visitor&& visitor) const -> void {
        const std::uint8_t* current = m_arena.GetData();
        const std::uint8_t* const end = current + m_arena.GetUsedBytes();

        while (current < end) {
            const auto* const header = reinterpret_cast<const DrawOpHeader*>(current);
            if (COMPAT_UNLIKELY(header->size == 0)) {
                // Guard against infinite loop on malformed zero-size header
                // 防禦異常零長度標頭造成的無窮迴圈
                break;
            }

            const void* const payload = current + sizeof(DrawOpHeader);
            visitor(*header, payload);

            current += header->size;
        }
    }

    /// <summary>
    /// Resets the command stream in O(1) at frame end while preserving backing buffer capacity.
    /// 幀末 O(1) 重設整個命令流，保留實體緩衝區容量。
    /// </summary>
    auto Clear() noexcept -> void {
        m_arena.Reset();
        m_opCount = 0;
        m_retainedLayouts.clear();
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
    /// Returns a read-only span view over the underlying binary command stream buffer.
    /// 取得命令串流底層連續二進位緩衝區切片視圖 (span)。
    /// </summary>
    /// <returns>Read-only byte span view. / 唯讀 span 緩衝區切片。</returns>
    COMPAT_NODISCARD auto GetBufferSpan() const noexcept -> compat::span<const std::uint8_t> {
        return m_arena.GetSpan();
    }

private:
    // Flat arena storing serialized binary commands / 儲存序列化二進位指令的平坦記憶體池
    LinearArena                   m_arena;
    // Number of recorded commands / 已錄製指令數量
    std::size_t                   m_opCount = 0;
    // Shared references keeping TextLayout handles alive through playback / 維持 TextLayout 控制代碼於重播期間存活的共享參考集合
    std::vector<text::TextLayout> m_retainedLayouts;
};

} // namespace rendering
} // namespace cppui
