// filepath: src/graphics/GraphicsResourcePool.cpp
/**
 * @file GraphicsResourcePool.cpp
 * @brief Implements the centralized generational SlotMap resource pool for
 *        LinearGradientBrush, TextureBrush, and GraphicsPath with thread-safe locking.
 *        實作集中式世代索引資源池 (SlotMap)，提供線性漸層畫刷、紋理畫刷與幾何路徑之執行緒安全管理。
 */

#include "ui/graphics/GraphicsResourcePool.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace graphics {

namespace {

// Mathematical constant pi / 圓周率常數
constexpr float PI = 3.14159265358979323846f;
// Magic constant kappa = 4/3 * (sqrt(2) - 1) for cubic Bezier quarter-circle approximation
// 標準三次貝茲曲線擬合圓弧常數 kappa = 4/3 * (sqrt(2) - 1)
constexpr float KAPPA = 0.5522847498307933984f;

/// <summary>
/// Computes squared shortest distance from point p to line segment [a, b].
/// 計算點 p 至線段 [a, b] 之最短平方距離。
/// </summary>
COMPAT_NODISCARD static auto DistanceSqToSegment(
    const core::Point p,
    const core::Point a,
    const core::Point b
) noexcept -> float {
    const float l2 = (b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y);
    if (l2 <= 0.00001f) {
        return (p.x - a.x) * (p.x - a.x) + (p.y - a.y) * (p.y - a.y);
    }
    const float rawT = ((p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y)) / l2;
    const float t = compat::clamp(rawT, 0.0f, 1.0f);
    const core::Point proj(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
    return (p.x - proj.x) * (p.x - proj.x) + (p.y - proj.y) * (p.y - proj.y);
}

/// <summary>
/// Recursively flattens a cubic Bezier curve via de Casteljau subdivision.
/// 以 de Casteljau 遞迴切分法平整化三次貝茲曲線。
/// </summary>
static auto SubdivideCubicBezier(
    const core::Point p1,
    const core::Point c1,
    const core::Point c2,
    const core::Point p2,
    const float flatnessSq,
    std::vector<core::Point>& outPoints,
    const std::int32_t depth = 0
) -> void {
    if (depth > 10) {
        outPoints.push_back(p2);
        return;
    }

    const float d1 = DistanceSqToSegment(c1, p1, p2);
    const float d2 = DistanceSqToSegment(c2, p1, p2);

    if (d1 <= flatnessSq && d2 <= flatnessSq) {
        outPoints.push_back(p2);
        return;
    }

    const core::Point p12((p1.x + c1.x) * 0.5f, (p1.y + c1.y) * 0.5f);
    const core::Point p23((c1.x + c2.x) * 0.5f, (c1.y + c2.y) * 0.5f);
    const core::Point p34((c2.x + p2.x) * 0.5f, (c2.y + p2.y) * 0.5f);

    const core::Point p123((p12.x + p23.x) * 0.5f, (p12.y + p23.y) * 0.5f);
    const core::Point p234((p23.x + p34.x) * 0.5f, (p23.y + p34.y) * 0.5f);
    const core::Point p1234((p123.x + p234.x) * 0.5f, (p123.y + p234.y) * 0.5f);

    SubdivideCubicBezier(p1, p12, p123, p1234, flatnessSq, outPoints, depth + 1);
    SubdivideCubicBezier(p1234, p234, p34, p2, flatnessSq, outPoints, depth + 1);
}

/// <summary>
/// Flattens raw path vertices and point-type tags into an output polyline buffer.
/// 將原始路徑頂點與型別標記平整化至輸出折線緩衝區。
/// </summary>
static auto FlattenRawPath(
    const std::vector<core::Point>& points,
    const std::vector<std::uint8_t>& types,
    const float flatness,
    std::vector<core::Point>& outPoints
) -> void {
    outPoints.clear();
    if (points.empty()) {
        return;
    }

    const float flatnessSq = flatness * flatness;
    const std::uint8_t closeMask = static_cast<std::uint8_t>(PathPointType::CloseSubpath);
    std::size_t i = 0;
    while (i < points.size()) {
        const std::uint8_t type = types[i] & static_cast<std::uint8_t>(~closeMask);
        if (type == static_cast<std::uint8_t>(PathPointType::Start) ||
            type == static_cast<std::uint8_t>(PathPointType::Line)) {
            outPoints.push_back(points[i]);
            ++i;
        } else if (type == static_cast<std::uint8_t>(PathPointType::Bezier)) {
            if (i >= 1 && i + 2 < points.size()) {
                SubdivideCubicBezier(
                    points[i - 1], points[i], points[i + 1], points[i + 2],
                    flatnessSq, outPoints
                );
                i += 3;
            } else {
                outPoints.push_back(points[i]);
                ++i;
            }
        } else {
            outPoints.push_back(points[i]);
            ++i;
        }
    }
}

/// <summary>
/// Computes axis-aligned bounds across a point vector.
/// 計算頂點集合之軸對齊外接矩形。
/// </summary>
COMPAT_NODISCARD static auto ComputeBoundsFromPoints(const std::vector<core::Point>& points) noexcept -> core::Rect {
    if (points.empty()) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }
    float minX = points[0].x;
    float maxX = points[0].x;
    float minY = points[0].y;
    float maxY = points[0].y;
    for (const auto& pt : points) {
        if (pt.x < minX) {
            minX = pt.x;
        }
        if (pt.x > maxX) {
            maxX = pt.x;
        }
        if (pt.y < minY) {
            minY = pt.y;
        }
        if (pt.y > maxY) {
            maxY = pt.y;
        }
    }
    return core::Rect(minX, minY, maxX - minX, maxY - minY);
}

/// <summary>
/// Performs ray-casting interior hit test on a flattened polyline.
/// 對平整化後之折線頂點執行射線法內部命中測試。
/// </summary>
COMPAT_NODISCARD static auto RayCastInside(
    const std::vector<core::Point>& flat,
    const core::Point pt
) noexcept -> bool {
    if (flat.size() < 3) {
        return false;
    }
    std::int32_t crossings = 0;
    for (std::size_t i = 0, j = flat.size() - 1; i < flat.size(); j = i++) {
        const auto& p1 = flat[i];
        const auto& p2 = flat[j];
        if (((p1.y > pt.y) != (p2.y > pt.y)) &&
            (pt.x < (p2.x - p1.x) * (pt.y - p1.y) / (p2.y - p1.y + 0.000001f) + p1.x)) {
            ++crossings;
        }
    }
    return (crossings % 2) != 0;
}

/// <summary>
/// Performs outline distance hit test on a flattened polyline.
/// 對平整化後之折線頂點執行描邊距離命中測試。
/// </summary>
COMPAT_NODISCARD static auto HitTestOutline(
    const std::vector<core::Point>& flat,
    const core::Point pt,
    const float penWidth
) noexcept -> bool {
    if (flat.size() < 2) {
        return false;
    }
    const float halfW = penWidth * 0.5f;
    const float clampedHalf = (halfW < 1.0f) ? 1.0f : halfW;
    const float maxDistSq = clampedHalf * clampedHalf;
    for (std::size_t i = 0; i + 1 < flat.size(); ++i) {
        if (DistanceSqToSegment(pt, flat[i], flat[i + 1]) <= maxDistSq) {
            return true;
        }
    }
    return false;
}

struct GradientSlot final {
    std::uint32_t      generation = 1;
    bool               active = false;
    LinearGradientDesc desc{};
};

struct TextureSlot final {
    std::uint32_t           generation = 1;
    bool                    active = false;
    std::shared_ptr<Bitmap> image;
};

struct PathSlot final {
    mutable compat::shared_mutex mutex;
    std::uint32_t                generation = 1;
    bool                         active = false;
    std::vector<core::Point>     points;
    std::vector<std::uint8_t>    types;
    FillMode                     fillMode{ FillMode::Alternate };
    bool                         isFigureOpen{ false };

    // Cached bounds and flattened polyline to eliminate per-frame allocations
    // 快取外接矩形與平整化折線以消除每幀配置
    core::Rect                   cachedBounds{};
    bool                         boundsDirty{ true };
    std::vector<core::Point>     cachedFlatPoints;
    float                        cachedFlatness{ -1.0f };
    bool                         flatDirty{ true };

    auto MarkDirty() noexcept -> void {
        boundsDirty = true;
        flatDirty = true;
    }

    auto AppendBezier(
        const core::Point p1,
        const core::Point c1,
        const core::Point c2,
        const core::Point p2
    ) -> void {
        if (!isFigureOpen || points.empty() || points.back() != p1) {
            points.push_back(p1);
            types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
        }
        points.push_back(c1);
        types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        points.push_back(c2);
        types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        points.push_back(p2);
        types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        isFigureOpen = true;
        MarkDirty();
    }

    auto AppendPolygon(const compat::span<const core::Point> polyPoints) -> void {
        if (polyPoints.size() < 3) {
            return;
        }
        points.push_back(polyPoints[0]);
        types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
        for (std::size_t i = 1; i + 1 < polyPoints.size(); ++i) {
            points.push_back(polyPoints[i]);
            types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
        }
        points.push_back(polyPoints.back());
        types.push_back(
            static_cast<std::uint8_t>(PathPointType::Line) |
            static_cast<std::uint8_t>(PathPointType::CloseSubpath)
        );
        isFigureOpen = false;
        MarkDirty();
    }
};

} // anonymous namespace

struct GraphicsResourcePool::Impl final {
    mutable compat::shared_mutex  gradientMutex;
    std::deque<GradientSlot>      gradientSlots;
    std::vector<std::uint32_t>    gradientFreeList;

    mutable compat::shared_mutex  textureMutex;
    std::deque<TextureSlot>       textureSlots;
    std::vector<std::uint32_t>    textureFreeList;

    mutable compat::shared_mutex  pathMutex;
    std::deque<PathSlot>          pathSlots;
    std::vector<std::uint32_t>    pathFreeList;

    /// <summary>
    /// Resolves a path slot pointer under caller-supplied shared lock on pathMutex.
    /// 在呼叫端持有 pathMutex 共用鎖時解析路徑槽位指標。
    /// </summary>
    COMPAT_NODISCARD auto FindPathSlot(const std::uint64_t rawHandle) noexcept -> PathSlot* {
        const ResourceHandle h{ rawHandle };
        if (!h.IsValid()) {
            return nullptr;
        }
        const std::uint32_t idx = h.GetIndex();
        if (idx >= pathSlots.size()) {
            return nullptr;
        }
        PathSlot& slot = pathSlots[idx];
        if (!slot.active || slot.generation != h.GetGeneration()) {
            return nullptr;
        }
        return &slot;
    }

    COMPAT_NODISCARD auto FindPathSlot(const std::uint64_t rawHandle) const noexcept -> const PathSlot* {
        const ResourceHandle h{ rawHandle };
        if (!h.IsValid()) {
            return nullptr;
        }
        const std::uint32_t idx = h.GetIndex();
        if (idx >= pathSlots.size()) {
            return nullptr;
        }
        const PathSlot& slot = pathSlots[idx];
        if (!slot.active || slot.generation != h.GetGeneration()) {
            return nullptr;
        }
        return &slot;
    }
};

auto GraphicsResourcePool::Get() noexcept -> GraphicsResourcePool& {
    static GraphicsResourcePool s_instance;
    return s_instance;
}

GraphicsResourcePool::GraphicsResourcePool()
    : m_impl(std::make_unique<Impl>()) {}

GraphicsResourcePool::~GraphicsResourcePool() = default;

// ==========================================
// LinearGradient SlotMap
// ==========================================

auto GraphicsResourcePool::CreateGradient(const LinearGradientDesc& desc) -> std::uint64_t {
    const std::unique_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
    std::uint32_t idx = 0;
    if (!m_impl->gradientFreeList.empty()) {
        idx = m_impl->gradientFreeList.back();
        m_impl->gradientFreeList.pop_back();
    } else {
        idx = static_cast<std::uint32_t>(m_impl->gradientSlots.size());
        m_impl->gradientSlots.emplace_back();
    }

    GradientSlot& slot = m_impl->gradientSlots[idx];
    if (slot.generation == 0) {
        slot.generation = 1;
    }
    slot.active = true;
    slot.desc = desc;
    return ResourceHandle::Pack(idx, slot.generation).raw;
}

auto GraphicsResourcePool::TryGetGradient(const std::uint64_t handle) const noexcept -> compat::optional<LinearGradientDesc> {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return compat::nullopt;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->gradientSlots.size()) {
        return compat::nullopt;
    }
    const GradientSlot& slot = m_impl->gradientSlots[idx];
    if (!slot.active || slot.generation != h.GetGeneration()) {
        return compat::nullopt;
    }
    return slot.desc;
}

auto GraphicsResourcePool::UpdateGradient(const std::uint64_t handle, const LinearGradientDesc& desc) -> bool {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return false;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->gradientSlots.size()) {
        return false;
    }
    GradientSlot& slot = m_impl->gradientSlots[idx];
    if (!slot.active || slot.generation != h.GetGeneration()) {
        return false;
    }
    slot.desc = desc;
    return true;
}

auto GraphicsResourcePool::ReleaseGradient(const std::uint64_t handle) noexcept -> void {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->gradientSlots.size()) {
        return;
    }
    GradientSlot& slot = m_impl->gradientSlots[idx];
    if (slot.active && slot.generation == h.GetGeneration()) {
        slot.active = false;
        ++slot.generation;
        if (slot.generation == 0) {
            slot.generation = 1;
        }
        m_impl->gradientFreeList.push_back(idx);
    }
}

// ==========================================
// Texture SlotMap
// ==========================================

auto GraphicsResourcePool::CreateTexture(std::shared_ptr<Bitmap> image) -> std::uint64_t {
    if (!image) {
        throw std::invalid_argument("TextureBrush image cannot be null.");
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->textureMutex);
    std::uint32_t idx = 0;
    if (!m_impl->textureFreeList.empty()) {
        idx = m_impl->textureFreeList.back();
        m_impl->textureFreeList.pop_back();
    } else {
        idx = static_cast<std::uint32_t>(m_impl->textureSlots.size());
        m_impl->textureSlots.emplace_back();
    }

    TextureSlot& slot = m_impl->textureSlots[idx];
    if (slot.generation == 0) {
        slot.generation = 1;
    }
    slot.active = true;
    slot.image = std::move(image);
    return ResourceHandle::Pack(idx, slot.generation).raw;
}

auto GraphicsResourcePool::TryGetTexture(const std::uint64_t handle) const noexcept -> std::shared_ptr<Bitmap> {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return nullptr;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->textureMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->textureSlots.size()) {
        return nullptr;
    }
    const TextureSlot& slot = m_impl->textureSlots[idx];
    if (!slot.active || slot.generation != h.GetGeneration()) {
        return nullptr;
    }
    return slot.image;
}

auto GraphicsResourcePool::ReleaseTexture(const std::uint64_t handle) noexcept -> void {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->textureMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->textureSlots.size()) {
        return;
    }
    TextureSlot& slot = m_impl->textureSlots[idx];
    if (slot.active && slot.generation == h.GetGeneration()) {
        slot.active = false;
        slot.image.reset();
        ++slot.generation;
        if (slot.generation == 0) {
            slot.generation = 1;
        }
        m_impl->textureFreeList.push_back(idx);
    }
}

// ==========================================
// GraphicsPath SlotMap
// ==========================================

auto GraphicsResourcePool::CreatePath(const FillMode fillMode) -> std::uint64_t {
    const std::unique_lock<compat::shared_mutex> lock(m_impl->pathMutex);
    std::uint32_t idx = 0;
    if (!m_impl->pathFreeList.empty()) {
        idx = m_impl->pathFreeList.back();
        m_impl->pathFreeList.pop_back();
    } else {
        idx = static_cast<std::uint32_t>(m_impl->pathSlots.size());
        m_impl->pathSlots.emplace_back();
    }

    PathSlot& slot = m_impl->pathSlots[idx];
    const std::unique_lock<compat::shared_mutex> slotLock(slot.mutex);
    if (slot.generation == 0) {
        slot.generation = 1;
    }
    slot.active = true;
    slot.points.clear();
    slot.types.clear();
    slot.fillMode = fillMode;
    slot.isFigureOpen = false;
    slot.cachedFlatPoints.clear();
    slot.cachedFlatness = -1.0f;
    slot.MarkDirty();
    return ResourceHandle::Pack(idx, slot.generation).raw;
}

auto GraphicsResourcePool::CreatePolygonPath(
    const compat::span<const core::Point> points,
    const FillMode fillMode
) -> std::uint64_t {
    const std::uint64_t handle = CreatePath(fillMode);
    if (!points.empty()) {
        PathAddPolygon(handle, points);
    }
    return handle;
}

auto GraphicsResourcePool::ClonePath(const std::uint64_t handle) -> std::uint64_t {
    std::vector<core::Point> pointsCopy;
    std::vector<std::uint8_t> typesCopy;
    FillMode modeCopy = FillMode::Alternate;
    bool openCopy = false;

    {
        const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
        const PathSlot* const src = m_impl->FindPathSlot(handle);
        if (!src) {
            return CreatePath(FillMode::Alternate);
        }
        const compat::shared_lock<compat::shared_mutex> srcLock(src->mutex);
        pointsCopy = src->points;
        typesCopy = src->types;
        modeCopy = src->fillMode;
        openCopy = src->isFigureOpen;
    }

    const std::uint64_t newHandle = CreatePath(modeCopy);
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const dst = m_impl->FindPathSlot(newHandle);
    if (dst) {
        const std::unique_lock<compat::shared_mutex> dstLock(dst->mutex);
        dst->points = std::move(pointsCopy);
        dst->types = std::move(typesCopy);
        dst->isFigureOpen = openCopy;
        dst->MarkDirty();
    }
    return newHandle;
}

auto GraphicsResourcePool::ReleasePath(const std::uint64_t handle) noexcept -> void {
    const ResourceHandle h{ handle };
    if (!h.IsValid()) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->pathMutex);
    const std::uint32_t idx = h.GetIndex();
    if (idx >= m_impl->pathSlots.size()) {
        return;
    }
    PathSlot& slot = m_impl->pathSlots[idx];
    if (slot.active && slot.generation == h.GetGeneration()) {
        const std::unique_lock<compat::shared_mutex> slotLock(slot.mutex);
        slot.active = false;
        slot.points.clear();
        slot.types.clear();
        slot.cachedFlatPoints.clear();
        slot.isFigureOpen = false;
        slot.MarkDirty();
        ++slot.generation;
        if (slot.generation == 0) {
            slot.generation = 1;
        }
        m_impl->pathFreeList.push_back(idx);
    }
}

auto GraphicsResourcePool::PathAddLine(const std::uint64_t handle, const core::Point p1, const core::Point p2) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->isFigureOpen || slot->points.empty() || slot->points.back() != p1) {
        slot->points.push_back(p1);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
    }
    slot->points.push_back(p2);
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    slot->isFigureOpen = true;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddLines(const std::uint64_t handle, const compat::span<const core::Point> points) -> void {
    if (points.size() < 2) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->isFigureOpen || slot->points.empty() || slot->points.back() != points[0]) {
        slot->points.push_back(points[0]);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
    }
    for (std::size_t i = 1; i < points.size(); ++i) {
        slot->points.push_back(points[i]);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    }
    slot->isFigureOpen = true;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddRectangle(const std::uint64_t handle, const core::Rect& rect) -> void {
    if (rect.IsEmpty()) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->points.push_back(core::Point(rect.Left(), rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
    slot->points.push_back(core::Point(rect.Right(), rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    slot->points.push_back(core::Point(rect.Right(), rect.Bottom()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    slot->points.push_back(core::Point(rect.Left(), rect.Bottom()));
    slot->types.push_back(
        static_cast<std::uint8_t>(PathPointType::Line) |
        static_cast<std::uint8_t>(PathPointType::CloseSubpath)
    );
    slot->isFigureOpen = false;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddRoundedRectangle(
    const std::uint64_t handle,
    const core::Rect& rect,
    const float radius
) -> void {
    if (rect.IsEmpty()) {
        return;
    }
    const float r = compat::clamp(radius, 0.0f, (std::min)(rect.width, rect.height) * 0.5f);
    if (r <= 0.0f) {
        PathAddRectangle(handle, rect);
        return;
    }

    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    const float k = r * KAPPA;

    slot->points.push_back(core::Point(rect.Left() + r, rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));

    slot->points.push_back(core::Point(rect.Right() - r, rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    slot->points.push_back(core::Point(rect.Right() - r + k, rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Right(), rect.Top() + r - k));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Right(), rect.Top() + r));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(rect.Right(), rect.Bottom() - r));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    slot->points.push_back(core::Point(rect.Right(), rect.Bottom() - r + k));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Right() - r + k, rect.Bottom()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Right() - r, rect.Bottom()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(rect.Left() + r, rect.Bottom()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    slot->points.push_back(core::Point(rect.Left() + r - k, rect.Bottom()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Left(), rect.Bottom() - r + k));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Left(), rect.Bottom() - r));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(rect.Left(), rect.Top() + r));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    slot->points.push_back(core::Point(rect.Left(), rect.Top() + r - k));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Left() + r - k, rect.Top()));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(rect.Left() + r, rect.Top()));
    slot->types.push_back(
        static_cast<std::uint8_t>(PathPointType::Bezier) |
        static_cast<std::uint8_t>(PathPointType::CloseSubpath)
    );
    slot->isFigureOpen = false;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddEllipse(const std::uint64_t handle, const core::Rect& rect) -> void {
    if (rect.IsEmpty()) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);

    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float rx = rect.width * 0.5f;
    const float ry = rect.height * 0.5f;
    const float kx = rx * KAPPA;
    const float ky = ry * KAPPA;

    slot->points.push_back(core::Point(cx, cy - ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));

    slot->points.push_back(core::Point(cx + kx, cy - ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx + rx, cy - ky));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx + rx, cy));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(cx + rx, cy + ky));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx + kx, cy + ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx, cy + ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(cx - kx, cy + ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx - rx, cy + ky));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx - rx, cy));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    slot->points.push_back(core::Point(cx - rx, cy - ky));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx - kx, cy - ry));
    slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    slot->points.push_back(core::Point(cx, cy - ry));
    slot->types.push_back(
        static_cast<std::uint8_t>(PathPointType::Bezier) |
        static_cast<std::uint8_t>(PathPointType::CloseSubpath)
    );
    slot->isFigureOpen = false;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddArc(
    const std::uint64_t handle,
    const core::Rect& rect,
    const float startAngle,
    const float sweepAngle
) -> void {
    if (rect.IsEmpty() || sweepAngle == 0.0f) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);

    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float rx = rect.width * 0.5f;
    const float ry = rect.height * 0.5f;

    const std::int32_t segments = (std::max)(
        std::int32_t{1},
        static_cast<std::int32_t>(std::ceil(std::abs(sweepAngle) / 90.0f))
    );
    const float segSweep = sweepAngle / static_cast<float>(segments);

    float currentAngle = startAngle;
    for (std::int32_t i = 0; i < segments; ++i) {
        const float a1 = currentAngle * PI / 180.0f;
        const float a2 = (currentAngle + segSweep) * PI / 180.0f;
        const float halfDelta = (a2 - a1) * 0.5f;
        const float k = (4.0f / 3.0f) * (1.0f - std::cos(halfDelta)) / std::sin(halfDelta);

        const core::Point p1(cx + rx * std::cos(a1), cy + ry * std::sin(a1));
        const core::Point p2(cx + rx * std::cos(a2), cy + ry * std::sin(a2));
        const core::Point c1(p1.x - k * rx * std::sin(a1), p1.y + k * ry * std::cos(a1));
        const core::Point c2(p2.x + k * rx * std::sin(a2), p2.y - k * ry * std::cos(a2));

        if (i == 0) {
            if (!slot->isFigureOpen || slot->points.empty() || slot->points.back() != p1) {
                slot->points.push_back(p1);
                slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
            }
        }

        slot->points.push_back(c1);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        slot->points.push_back(c2);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        slot->points.push_back(p2);
        slot->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

        currentAngle += segSweep;
    }
    slot->isFigureOpen = true;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathAddBezier(
    const std::uint64_t handle,
    const core::Point p1,
    const core::Point c1,
    const core::Point c2,
    const core::Point p2
) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->AppendBezier(p1, c1, c2, p2);
}

auto GraphicsResourcePool::PathAddCurve(
    const std::uint64_t handle,
    const compat::span<const core::Point> points
) -> void {
    if (points.size() < 2) {
        return;
    }
    if (points.size() == 2) {
        PathAddLine(handle, points[0], points[1]);
        return;
    }

    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const core::Point p0 = (i == 0) ? points[0] : points[i - 1];
        const core::Point p1 = points[i];
        const core::Point p2 = points[i + 1];
        const core::Point p3 = (i + 2 < points.size()) ? points[i + 2] : p2;
        const core::Point c1(p1.x + (p2.x - p0.x) / 6.0f, p1.y + (p2.y - p0.y) / 6.0f);
        const core::Point c2(p2.x - (p3.x - p1.x) / 6.0f, p2.y - (p3.y - p1.y) / 6.0f);
        slot->AppendBezier(p1, c1, c2, p2);
    }
}

auto GraphicsResourcePool::PathAddPolygon(
    const std::uint64_t handle,
    const compat::span<const core::Point> points
) -> void {
    if (points.size() < 3) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->AppendPolygon(points);
}

auto GraphicsResourcePool::PathAddPath(
    const std::uint64_t dstHandle,
    const std::uint64_t srcHandle,
    const bool connect
) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const dst = m_impl->FindPathSlot(dstHandle);
    const PathSlot* const src = m_impl->FindPathSlot(srcHandle);
    if (!dst || !src) {
        return;
    }

    if (dst == src) {
        const std::unique_lock<compat::shared_mutex> lockSelf(dst->mutex);
        const std::size_t originalCount = dst->points.size();
        if (originalCount == 0) {
            return;
        }
        dst->points.reserve(originalCount * 2);
        dst->types.reserve(originalCount * 2);
        const bool wasOpen = dst->isFigureOpen;
        for (std::size_t i = 0; i < originalCount; ++i) {
            std::uint8_t type = dst->types[i];
            if (i == 0 && connect && wasOpen) {
                type = static_cast<std::uint8_t>(PathPointType::Line);
            }
            dst->points.push_back(dst->points[i]);
            dst->types.push_back(type);
        }
        dst->isFigureOpen = wasOpen;
        dst->MarkDirty();
        return;
    }

    std::unique_lock<compat::shared_mutex> lockDst(dst->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockSrc(src->mutex, std::defer_lock);
    std::lock(lockDst, lockSrc);

    if (src->points.empty()) {
        return;
    }

    for (std::size_t i = 0; i < src->points.size(); ++i) {
        std::uint8_t type = src->types[i];
        if (i == 0 && connect && dst->isFigureOpen && !dst->points.empty()) {
            type = static_cast<std::uint8_t>(PathPointType::Line);
        }
        dst->points.push_back(src->points[i]);
        dst->types.push_back(type);
    }
    dst->isFigureOpen = src->isFigureOpen;
    dst->MarkDirty();
}

auto GraphicsResourcePool::PathCloseFigure(const std::uint64_t handle) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->types.empty()) {
        slot->types.back() |= static_cast<std::uint8_t>(PathPointType::CloseSubpath);
        slot->isFigureOpen = false;
        slot->flatDirty = true;
    }
}

auto GraphicsResourcePool::PathCloseAllFigures(const std::uint64_t handle) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    const std::uint8_t closeMask = static_cast<std::uint8_t>(PathPointType::CloseSubpath);
    for (std::size_t i = 0; i < slot->types.size(); ++i) {
        if (i + 1 == slot->types.size() ||
            (slot->types[i + 1] & static_cast<std::uint8_t>(~closeMask)) == static_cast<std::uint8_t>(PathPointType::Start)) {
            slot->types[i] |= closeMask;
        }
    }
    slot->isFigureOpen = false;
    slot->flatDirty = true;
}

auto GraphicsResourcePool::PathStartFigure(const std::uint64_t handle) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->isFigureOpen = false;
}

auto GraphicsResourcePool::PathReset(const std::uint64_t handle) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->points.clear();
    slot->types.clear();
    slot->cachedFlatPoints.clear();
    slot->isFigureOpen = false;
    slot->MarkDirty();
}

auto GraphicsResourcePool::PathGetFillMode(const std::uint64_t handle) const noexcept -> FillMode {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return FillMode::Alternate;
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    return slot->fillMode;
}

auto GraphicsResourcePool::PathSetFillMode(const std::uint64_t handle, const FillMode mode) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    slot->fillMode = mode;
}

auto GraphicsResourcePool::PathGetBounds(const std::uint64_t handle) const noexcept -> core::Rect {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->boundsDirty) {
        return slot->cachedBounds;
    }
    return ComputeBoundsFromPoints(slot->points);
}

auto GraphicsResourcePool::PathGetPointCount(const std::uint64_t handle) const noexcept -> std::size_t {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return 0;
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    return slot->points.size();
}

auto GraphicsResourcePool::PathGetPoints(const std::uint64_t handle) const -> std::vector<core::Point> {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    return slot->points;
}

auto GraphicsResourcePool::PathGetTypes(const std::uint64_t handle) const -> std::vector<std::uint8_t> {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    return slot->types;
}

auto GraphicsResourcePool::PathFlatten(const std::uint64_t handle, const float flatness) const -> std::vector<core::Point> {
    std::vector<core::Point> result;
    PathFlattenInto(handle, flatness, result);
    return result;
}

auto GraphicsResourcePool::PathFlattenInto(
    const std::uint64_t handle,
    const float flatness,
    std::vector<core::Point>& outPoints
) const -> void {
    outPoints.clear();
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->flatDirty && slot->cachedFlatness == flatness) {
        outPoints.assign(slot->cachedFlatPoints.begin(), slot->cachedFlatPoints.end());
        return;
    }
    FlattenRawPath(slot->points, slot->types, flatness, outPoints);
}

auto GraphicsResourcePool::PathIsVisible(const std::uint64_t handle, const core::Point pt) const -> bool {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return false;
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->flatDirty && slot->cachedFlatness == 0.5f) {
        return RayCastInside(slot->cachedFlatPoints, pt);
    }
    std::vector<core::Point> flat;
    FlattenRawPath(slot->points, slot->types, 0.5f, flat);
    return RayCastInside(flat, pt);
}

auto GraphicsResourcePool::PathIsOutlineVisible(
    const std::uint64_t handle,
    const core::Point pt,
    const float penWidth
) const -> bool {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    const PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return false;
    }
    const compat::shared_lock<compat::shared_mutex> slotLock(slot->mutex);
    if (!slot->flatDirty && slot->cachedFlatness == 0.5f) {
        return HitTestOutline(slot->cachedFlatPoints, pt, penWidth);
    }
    std::vector<core::Point> flat;
    FlattenRawPath(slot->points, slot->types, 0.5f, flat);
    return HitTestOutline(flat, pt, penWidth);
}

auto GraphicsResourcePool::PathTransform(
    const std::uint64_t handle,
    const float m11,
    const float m12,
    const float m21,
    const float m22,
    const float dx,
    const float dy
) -> void {
    const compat::shared_lock<compat::shared_mutex> tableLock(m_impl->pathMutex);
    PathSlot* const slot = m_impl->FindPathSlot(handle);
    if (!slot) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> slotLock(slot->mutex);
    for (core::Point& pt : slot->points) {
        const float nx = pt.x * m11 + pt.y * m21 + dx;
        const float ny = pt.x * m12 + pt.y * m22 + dy;
        pt.x = nx;
        pt.y = ny;
    }
    slot->MarkDirty();
}

auto GraphicsResourcePool::GetActiveResourceCount() const noexcept -> std::size_t {
    std::size_t total = 0;
    {
        const compat::shared_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
        for (const auto& s : m_impl->gradientSlots) {
            if (s.active) {
                ++total;
            }
        }
    }
    {
        const compat::shared_lock<compat::shared_mutex> lock(m_impl->textureMutex);
        for (const auto& s : m_impl->textureSlots) {
            if (s.active) {
                ++total;
            }
        }
    }
    {
        const compat::shared_lock<compat::shared_mutex> lock(m_impl->pathMutex);
        for (const auto& s : m_impl->pathSlots) {
            if (s.active) {
                ++total;
            }
        }
    }
    return total;
}

auto GraphicsResourcePool::ClearAll() -> void {
    {
        const std::unique_lock<compat::shared_mutex> lock(m_impl->gradientMutex);
        m_impl->gradientSlots.clear();
        m_impl->gradientFreeList.clear();
    }
    {
        const std::unique_lock<compat::shared_mutex> lock(m_impl->textureMutex);
        m_impl->textureSlots.clear();
        m_impl->textureFreeList.clear();
    }
    {
        const std::unique_lock<compat::shared_mutex> lock(m_impl->pathMutex);
        m_impl->pathSlots.clear();
        m_impl->pathFreeList.clear();
    }
}

} // namespace graphics
} // namespace cppui
