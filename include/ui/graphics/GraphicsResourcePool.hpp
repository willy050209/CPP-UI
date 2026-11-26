// filepath: include/ui/graphics/GraphicsResourcePool.hpp
/**
 * @file GraphicsResourcePool.hpp
 * @brief Centralized generational SlotMap resource pool managing heavy 2D graphics payloads
 *        (LinearGradientBrush, TextureBrush, GraphicsPath) behind immutable 64-bit handles.
 *        集中式世代索引資源池 (SlotMap)，以不可變 64 位元控制碼管理漸層畫刷、紋理畫刷與幾何路徑資源。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Bitmap;

/// <summary>
/// Compact 64-bit generational resource handle encoding a 32-bit slot index and 32-bit generation.
/// 緊湊 64 位元世代索引控制碼，編碼 32 位元槽位索引與 32 位元世代計數。
/// </summary>
struct ResourceHandle final {
    // Packed 64-bit handle value (0 represents null/invalid) / 封裝 64 位元控制碼 (0 代表無效空值)
    std::uint64_t raw = 0;

    /// <summary>
    /// Checks whether the handle is non-null.
    /// 檢查控制碼是否非空。
    /// </summary>
    /// <returns>True if non-zero. / 若非零傳回 true。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto IsValid() const noexcept -> bool {
        return raw != 0;
    }

    /// <summary>
    /// Extracts the 32-bit slot index from the packed handle.
    /// 自封裝控制碼擷取 32 位元槽位索引。
    /// </summary>
    /// <returns>Zero-based slot index. / 槽位索引。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetIndex() const noexcept -> std::uint32_t {
        return static_cast<std::uint32_t>(raw & 0xFFFFFFFFULL);
    }

    /// <summary>
    /// Extracts the 32-bit generation tag from the packed handle.
    /// 自封裝控制碼擷取 32 位元世代標籤。
    /// </summary>
    /// <returns>Generation counter (>= 1 for valid handles). / 世代計數。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetGeneration() const noexcept -> std::uint32_t {
        return static_cast<std::uint32_t>(raw >> 32U);
    }

    /// <summary>
    /// Packs a slot index and generation tag into a 64-bit ResourceHandle.
    /// 將槽位索引與世代標籤封裝為 64 位元 ResourceHandle。
    /// </summary>
    /// <param name="index">Slot index. / 槽位索引。</param>
    /// <param name="generation">Generation counter. / 世代計數。</param>
    /// <returns>Packed ResourceHandle. / 封裝後之 ResourceHandle。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR auto Pack(
        const std::uint32_t index,
        const std::uint32_t generation
    ) noexcept -> ResourceHandle {
        return ResourceHandle{
            (static_cast<std::uint64_t>(generation) << 32U) | static_cast<std::uint64_t>(index)
        };
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator==(const ResourceHandle& other) const noexcept -> bool {
        return raw == other.raw;
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator!=(const ResourceHandle& other) const noexcept -> bool {
        return raw != other.raw;
    }
};

static_assert(sizeof(ResourceHandle) == 8, "ResourceHandle must be 8 bytes");
static_assert(alignof(ResourceHandle) == 8, "ResourceHandle must be 8-byte aligned");
static_assert(std::is_trivially_copyable<ResourceHandle>::value, "ResourceHandle must be trivially_copyable");

/// <summary>
/// Immutable value snapshot of a linear gradient brush descriptor.
/// 線性漸層畫刷描述項之不可變值快照。
/// </summary>
struct LinearGradientDesc final {
    core::Point startPoint{};
    core::Point endPoint{};
    core::Color startColor{ 0, 0, 0, 255 };
    core::Color endColor{ 0, 0, 0, 255 };
};

/// <summary>
/// Centralized thread-safe generational resource pool managing linear gradients, textures, and paths.
/// 集中式執行緒安全世代資源池，管理線性漸層、點陣紋理與幾何路徑資料。
/// </summary>
class GraphicsResourcePool final {
public:
    /// <summary>
    /// Returns the global GraphicsResourcePool singleton instance.
    /// 取得全域 GraphicsResourcePool 單例實例。
    /// </summary>
    /// <returns>Reference to the global pool. / 全域資源池參考。</returns>
    static auto Get() noexcept -> GraphicsResourcePool&;

    // --- LinearGradient SlotMap API / 線性漸層資源池介面 ---

    /// <summary>
    /// Allocates a new linear gradient slot and returns its 64-bit handle.
    /// 配置線性漸層槽位並傳回 64 位元控制碼。
    /// </summary>
    /// <param name="desc">Initial gradient descriptor. / 初始漸層描述項。</param>
    /// <returns>64-bit generational handle. / 64 位元世代控制碼。</returns>
    COMPAT_NODISCARD auto CreateGradient(const LinearGradientDesc& desc) -> std::uint64_t;

    /// <summary>
    /// Resolves a gradient handle to its descriptor snapshot if valid.
    /// 依控制碼解析線性漸層描述項快照。
    /// </summary>
    /// <param name="handle">64-bit gradient handle. / 64 位元漸層控制碼。</param>
    /// <returns>Optional gradient descriptor; empty if invalid or stale. / 成功傳回描述項，失效傳回空值。</returns>
    COMPAT_NODISCARD auto TryGetGradient(std::uint64_t handle) const noexcept -> compat::optional<LinearGradientDesc>;

    /// <summary>
    /// Updates an active gradient slot in-place under write lock.
    /// 於寫入鎖保護下原地更新作用中漸層槽位。
    /// </summary>
    /// <param name="handle">64-bit gradient handle. / 64 位元漸層控制碼。</param>
    /// <param name="desc">New gradient descriptor. / 新漸層描述項。</param>
    /// <returns>True if updated; false if stale. / 更新成功傳回 true，失效傳回 false。</returns>
    auto UpdateGradient(std::uint64_t handle, const LinearGradientDesc& desc) -> bool;

    /// <summary>
    /// Releases a gradient slot and increments its generation counter.
    /// 釋放漸層槽位並遞增世代標籤使舊控制碼失效。
    /// </summary>
    /// <param name="handle">64-bit gradient handle. / 64 位元漸層控制碼。</param>
    auto ReleaseGradient(std::uint64_t handle) noexcept -> void;

    // --- Texture SlotMap API / 點陣紋理資源池介面 ---

    /// <summary>
    /// Allocates a new texture brush slot referencing the provided Bitmap.
    /// 配置點陣紋理槽位並傳回 64 位元控制碼。
    /// </summary>
    /// <param name="image">Shared pointer to texture Bitmap (must not be null). / 點陣影像共享指標，不可為空。</param>
    /// <returns>64-bit generational handle. / 64 位元世代控制碼。</returns>
    /// <exception cref="std::invalid_argument">Thrown when image is null. / 若 image 為空擲出例外。</exception>
    COMPAT_NODISCARD auto CreateTexture(std::shared_ptr<Bitmap> image) -> std::uint64_t;

    /// <summary>
    /// Resolves a texture handle to its Bitmap shared pointer.
    /// 依控制碼解析點陣影像共享指標。
    /// </summary>
    /// <param name="handle">64-bit texture handle. / 64 位元紋理控制碼。</param>
    /// <returns>Shared pointer to Bitmap, or nullptr if invalid or stale. / 點陣影像指標，若無效或過期傳回 nullptr。</returns>
    COMPAT_NODISCARD auto TryGetTexture(std::uint64_t handle) const noexcept -> std::shared_ptr<Bitmap>;

    /// <summary>
    /// Releases a texture slot and increments its generation counter.
    /// 釋放紋理槽位並遞增世代標籤。
    /// </summary>
    /// <param name="handle">64-bit texture handle. / 64 位元紋理控制碼。</param>
    auto ReleaseTexture(std::uint64_t handle) noexcept -> void;

    // --- GraphicsPath SlotMap API / 幾何路徑資源池介面 ---

    /// <summary>
    /// Allocates a new empty path slot with the specified fill mode.
    /// 配置空幾何路徑槽位並指定填色規則。
    /// </summary>
    /// <param name="fillMode">Fill mode. / 填色規則。</param>
    /// <returns>64-bit generational handle. / 64 位元世代控制碼。</returns>
    COMPAT_NODISCARD auto CreatePath(FillMode fillMode) -> std::uint64_t;

    /// <summary>
    /// Allocates a new path slot initialized from a polygon point span.
    /// 從多邊形頂點序列配置新幾何路徑槽位。
    /// </summary>
    /// <param name="points">Polygon vertices. / 多邊形頂點跨度。</param>
    /// <param name="fillMode">Fill mode. / 填色規則。</param>
    /// <returns>64-bit generational handle. / 64 位元世代控制碼。</returns>
    COMPAT_NODISCARD auto CreatePolygonPath(compat::span<const core::Point> points, FillMode fillMode) -> std::uint64_t;

    /// <summary>
    /// Deep-clones an existing path slot into a new independent slot.
    /// 深拷貝既有路徑槽位至獨立新槽位。
    /// </summary>
    /// <param name="handle">Source 64-bit path handle. / 來源 64 位元路徑控制碼。</param>
    /// <returns>New 64-bit path handle (or empty path handle if source is stale). / 新 64 位元路徑控制碼。</returns>
    COMPAT_NODISCARD auto ClonePath(std::uint64_t handle) -> std::uint64_t;

    /// <summary>
    /// Releases a path slot and increments its generation counter.
    /// 釋放幾何路徑槽位並遞增世代標籤。
    /// </summary>
    /// <param name="handle">64-bit path handle. / 64 位元路徑控制碼。</param>
    auto ReleasePath(std::uint64_t handle) noexcept -> void;

    /// <summary>
    /// Appends a line segment to a pooled path.
    /// 新增線段至池化路徑。
    /// </summary>
    auto PathAddLine(std::uint64_t handle, core::Point p1, core::Point p2) -> void;

    /// <summary>
    /// Appends a polyline to a pooled path.
    /// 新增連續折線至池化路徑。
    /// </summary>
    auto PathAddLines(std::uint64_t handle, compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends a rectangle to a pooled path.
    /// 新增矩形至池化路徑。
    /// </summary>
    auto PathAddRectangle(std::uint64_t handle, const core::Rect& rect) -> void;

    /// <summary>
    /// Appends a rounded rectangle to a pooled path.
    /// 新增圓角矩形至池化路徑。
    /// </summary>
    auto PathAddRoundedRectangle(std::uint64_t handle, const core::Rect& rect, float radius) -> void;

    /// <summary>
    /// Appends an ellipse to a pooled path.
    /// 新增橢圓至池化路徑。
    /// </summary>
    auto PathAddEllipse(std::uint64_t handle, const core::Rect& rect) -> void;

    /// <summary>
    /// Appends an elliptical arc to a pooled path.
    /// 新增圓弧至池化路徑。
    /// </summary>
    auto PathAddArc(std::uint64_t handle, const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>
    /// Appends a cubic Bezier curve to a pooled path.
    /// 新增三次貝茲曲線至池化路徑。
    /// </summary>
    auto PathAddBezier(std::uint64_t handle, core::Point p1, core::Point c1, core::Point c2, core::Point p2) -> void;

    /// <summary>
    /// Appends a smooth Catmull-Rom spline curve to a pooled path.
    /// 新增平滑曲線至池化路徑。
    /// </summary>
    auto PathAddCurve(std::uint64_t handle, compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends a closed polygon to a pooled path.
    /// 新增閉合多邊形至池化路徑。
    /// </summary>
    auto PathAddPolygon(std::uint64_t handle, compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends all primitives from another pooled path.
    /// 附加另一池化路徑之全部幾何圖元。
    /// </summary>
    auto PathAddPath(std::uint64_t dstHandle, std::uint64_t srcHandle, bool connect) -> void;

    /// <summary>
    /// Closes the active figure in a pooled path.
    /// 閉合當前圖形子路徑。
    /// </summary>
    auto PathCloseFigure(std::uint64_t handle) -> void;

    /// <summary>
    /// Closes all open figures in a pooled path.
    /// 閉合所有未閉合圖形子路徑。
    /// </summary>
    auto PathCloseAllFigures(std::uint64_t handle) -> void;

    /// <summary>
    /// Starts a new figure in a pooled path.
    /// 開啟新幾何子路徑。
    /// </summary>
    auto PathStartFigure(std::uint64_t handle) -> void;

    /// <summary>
    /// Clears all vertices and types from a pooled path while retaining buffer capacity.
    /// 清空幾何路徑頂點與型別標記並保留容量。
    /// </summary>
    auto PathReset(std::uint64_t handle) -> void;

    /// <summary>
    /// Gets the fill mode of a pooled path.
    /// 取得池化路徑填色規則。
    /// </summary>
    COMPAT_NODISCARD auto PathGetFillMode(std::uint64_t handle) const noexcept -> FillMode;

    /// <summary>
    /// Sets the fill mode of a pooled path.
    /// 設定池化路徑填色規則。
    /// </summary>
    auto PathSetFillMode(std::uint64_t handle, FillMode mode) -> void;

    /// <summary>
    /// Computes or returns cached bounds of a pooled path.
    /// 計算或回傳快取之路徑外接矩形。
    /// </summary>
    COMPAT_NODISCARD auto PathGetBounds(std::uint64_t handle) const noexcept -> core::Rect;

    /// <summary>
    /// Returns the control point count of a pooled path.
    /// 取得池化路徑控制點數量。
    /// </summary>
    COMPAT_NODISCARD auto PathGetPointCount(std::uint64_t handle) const noexcept -> std::size_t;

    /// <summary>
    /// Returns a copy of all control points of a pooled path.
    /// 取得池化路徑控制點副本。
    /// </summary>
    COMPAT_NODISCARD auto PathGetPoints(std::uint64_t handle) const -> std::vector<core::Point>;

    /// <summary>
    /// Returns a copy of all point type flags of a pooled path.
    /// 取得池化路徑控制點型別標記副本。
    /// </summary>
    COMPAT_NODISCARD auto PathGetTypes(std::uint64_t handle) const -> std::vector<std::uint8_t>;

    /// <summary>
    /// Flattens curves in a pooled path and returns a copy of the polyline points.
    /// 平整化池化路徑曲線並傳回折線點副本。
    /// </summary>
    COMPAT_NODISCARD auto PathFlatten(std::uint64_t handle, float flatness) const -> std::vector<core::Point>;

    /// <summary>
    /// Flattens a pooled path into a caller-supplied destination vector without releasing its capacity.
    /// 將池化路徑平整化寫入呼叫端預留容量之緩衝區，避免重複配置。
    /// </summary>
    /// <param name="handle">64-bit path handle. / 64 位元路徑控制碼。</param>
    /// <param name="flatness">Flattening tolerance. / 平整度誤差。</param>
    /// <param name="outPoints">Destination point buffer cleared and populated in-place. / 目標點位緩衝區。</param>
    auto PathFlattenInto(std::uint64_t handle, float flatness, std::vector<core::Point>& outPoints) const -> void;

    /// <summary>
    /// Performs an interior ray-casting hit test on a pooled path without heap allocation when cached.
    /// 對池化路徑執行內部射線命中測試。
    /// </summary>
    COMPAT_NODISCARD auto PathIsVisible(std::uint64_t handle, core::Point pt) const -> bool;

    /// <summary>
    /// Performs an outline stroke hit test on a pooled path.
    /// 對池化路徑執行描邊邊界命中測試。
    /// </summary>
    COMPAT_NODISCARD auto PathIsOutlineVisible(std::uint64_t handle, core::Point pt, float penWidth) const -> bool;

    /// <summary>
    /// Applies a 2D affine transformation to all vertices of a pooled path.
    /// 對池化路徑所有頂點套用 2D 仿射變換。
    /// </summary>
    auto PathTransform(std::uint64_t handle, float m11, float m12, float m21, float m22, float dx, float dy) -> void;

    /// <summary>
    /// Returns the count of currently active slots across gradients, textures, and paths.
    /// 取得目前所有資源池中作用中槽位總數。
    /// </summary>
    COMPAT_NODISCARD auto GetActiveResourceCount() const noexcept -> std::size_t;

    /// <summary>
    /// Releases all pooled resources (for deterministic shutdown or test reset).
    /// 清除所有資源池項目 (供測試重置或關閉清理使用)。
    /// </summary>
    auto ClearAll() -> void;

private:
    GraphicsResourcePool();
    ~GraphicsResourcePool();

    GraphicsResourcePool(const GraphicsResourcePool&) = delete;
    auto operator=(const GraphicsResourcePool&) -> GraphicsResourcePool& = delete;

    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
