// filepath: src/graphics/GraphicsPath.cpp
/**
 * @file GraphicsPath.cpp
 * @brief Implementation of the GDI+-style GraphicsPath class using Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格幾何路徑實作，支援線段、貝茲曲線、多邊形，並採用 Pimpl 編譯防火牆與執行緒安全自動同步。
 */

#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Pen.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <shared_mutex>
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
/// <param name="p">Query point. / 查詢點。</param>
/// <param name="a">Segment start point. / 線段起點。</param>
/// <param name="b">Segment end point. / 線段終點。</param>
/// <returns>Squared Euclidean distance. / 平方歐氏距離。</returns>
auto DistanceSqToSegment(const core::Point p, const core::Point a, const core::Point b) -> float {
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
/// <param name="p1">Curve start point. / 曲線起點。</param>
/// <param name="c1">First control point. / 第一控制點。</param>
/// <param name="c2">Second control point. / 第二控制點。</param>
/// <param name="p2">Curve end point. / 曲線終點。</param>
/// <param name="flatnessSq">Squared flatness tolerance. / 平方平整度容許誤差。</param>
/// <param name="outPoints">Destination polyline output vector. / 輸出折線點集合。</param>
/// <param name="depth">Current recursion depth. / 當前遞迴深度。</param>
auto SubdivideCubicBezier(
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

    // Measure perpendicular control point deviation from chord / 計算控制點到弦線的垂直偏差
    const float d1 = DistanceSqToSegment(c1, p1, p2);
    const float d2 = DistanceSqToSegment(c2, p1, p2);

    if (d1 <= flatnessSq && d2 <= flatnessSq) {
        outPoints.push_back(p2);
        return;
    }

    // de Casteljau midpoint subdivision / de Casteljau 中點切分
    const core::Point p12((p1.x + c1.x) * 0.5f, (p1.y + c1.y) * 0.5f);
    const core::Point p23((c1.x + c2.x) * 0.5f, (c1.y + c2.y) * 0.5f);
    const core::Point p34((c2.x + p2.x) * 0.5f, (c2.y + p2.y) * 0.5f);

    const core::Point p123((p12.x + p23.x) * 0.5f, (p12.y + p23.y) * 0.5f);
    const core::Point p234((p23.x + p34.x) * 0.5f, (p23.y + p34.y) * 0.5f);

    const core::Point p1234((p123.x + p234.x) * 0.5f, (p123.y + p234.y) * 0.5f);

    SubdivideCubicBezier(p1, p12, p123, p1234, flatnessSq, outPoints, depth + 1);
    SubdivideCubicBezier(p1234, p234, p34, p2, flatnessSq, outPoints, depth + 1);
}

} // anonymous namespace

/// <summary>
/// Private implementation state for GraphicsPath.
/// GraphicsPath 之私有實作狀態。
/// </summary>
struct GraphicsPath::Impl final {
    // Control point coordinates / 控制點座標序列
    std::vector<core::Point> points;
    // Control point type flags / 控制點型別標記序列
    std::vector<std::uint8_t> types;
    // Polygon fill mode / 填色規則
    FillMode fillMode{ FillMode::Alternate };
    // Tracks whether a subpath figure is currently open / 追蹤當前子路徑是否開啟中
    bool isFigureOpen{ false };
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex mutex;

    Impl() = default;

    explicit Impl(const FillMode initialFillMode)
        : fillMode(initialFillMode) {}

    Impl(const Impl& other)
        : points(other.points)
        , types(other.types)
        , fillMode(other.fillMode)
        , isFigureOpen(other.isFigureOpen) {}

    /// <summary>
    /// Appends a cubic Bezier segment directly while caller holds the unique lock.
    /// 在呼叫端持有寫入鎖時直接附加三次貝茲曲線段。
    /// </summary>
    auto appendBezier(const core::Point p1, const core::Point c1, const core::Point c2, const core::Point p2) -> void {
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
    }

    /// <summary>
    /// Appends a closed polygon directly while caller holds the unique lock.
    /// 在呼叫端持有寫入鎖時直接附加閉合多邊形。
    /// </summary>
    auto appendPolygon(const compat::span<const core::Point> polyPoints) -> void {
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
        types.push_back(static_cast<std::uint8_t>(PathPointType::Line) | static_cast<std::uint8_t>(PathPointType::CloseSubpath));
        isFigureOpen = false;
    }
};

GraphicsPath::GraphicsPath()
    : m_impl(std::make_unique<Impl>(FillMode::Alternate)) {}

GraphicsPath::GraphicsPath(const FillMode fillMode)
    : m_impl(std::make_unique<Impl>(fillMode)) {}

GraphicsPath::GraphicsPath(const compat::span<const core::Point> points, const FillMode fillMode)
    : m_impl(std::make_unique<Impl>(fillMode)) {
    m_impl->appendPolygon(points);
}

GraphicsPath::GraphicsPath(const GraphicsPath& other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
    } else {
        m_impl = std::make_unique<Impl>();
    }
}

GraphicsPath::GraphicsPath(GraphicsPath&& other) noexcept = default;

auto GraphicsPath::operator=(const GraphicsPath& other) -> GraphicsPath& {
    if (this == &other) {
        return *this;
    }
    if (!other.m_impl) {
        m_impl = nullptr;
        return *this;
    }
    if (!m_impl) {
        const compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
        return *this;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);

    m_impl->points       = other.m_impl->points;
    m_impl->types        = other.m_impl->types;
    m_impl->fillMode     = other.m_impl->fillMode;
    m_impl->isFigureOpen = other.m_impl->isFigureOpen;
    return *this;
}

auto GraphicsPath::operator=(GraphicsPath&& other) noexcept -> GraphicsPath& = default;

GraphicsPath::~GraphicsPath() = default;

auto GraphicsPath::AddLine(const core::Point p1, const core::Point p2) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    if (!m_impl->isFigureOpen || m_impl->points.empty() || m_impl->points.back() != p1) {
        m_impl->points.push_back(p1);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
    }
    m_impl->points.push_back(p2);
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    m_impl->isFigureOpen = true;
}

auto GraphicsPath::AddLine(const float x1, const float y1, const float x2, const float y2) -> void {
    AddLine(core::Point(x1, y1), core::Point(x2, y2));
}

auto GraphicsPath::AddLines(const compat::span<const core::Point> points) -> void {
    if (!m_impl || points.size() < 2) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    if (!m_impl->isFigureOpen || m_impl->points.empty() || m_impl->points.back() != points[0]) {
        m_impl->points.push_back(points[0]);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
    }
    for (std::size_t i = 1; i < points.size(); ++i) {
        m_impl->points.push_back(points[i]);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));
    }
    m_impl->isFigureOpen = true;
}

auto GraphicsPath::AddRectangle(const core::Rect& rect) -> void {
    if (!m_impl || rect.IsEmpty()) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->points.push_back(core::Point(rect.Left(), rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));

    m_impl->points.push_back(core::Point(rect.Right(), rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    m_impl->points.push_back(core::Point(rect.Right(), rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    m_impl->points.push_back(core::Point(rect.Left(), rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line) | static_cast<std::uint8_t>(PathPointType::CloseSubpath));
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::AddRoundedRectangle(const core::Rect& rect, const float radius) -> void {
    if (!m_impl || rect.IsEmpty()) {
        return;
    }
    const float r = compat::clamp(radius, 0.0f, (std::min)(rect.width, rect.height) * 0.5f);
    if (r <= 0.0f) {
        AddRectangle(rect);
        return;
    }

    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    const float k = r * KAPPA;

    // Start at top edge shifted right by r / 起點在頂部邊緣右移 r 處
    m_impl->points.push_back(core::Point(rect.Left() + r, rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));

    // Top straight edge / 頂部直線
    m_impl->points.push_back(core::Point(rect.Right() - r, rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    // Top-right corner arc / 右上圓角
    m_impl->points.push_back(core::Point(rect.Right() - r + k, rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Right(), rect.Top() + r - k));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Right(), rect.Top() + r));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Right straight edge / 右側直線
    m_impl->points.push_back(core::Point(rect.Right(), rect.Bottom() - r));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    // Bottom-right corner arc / 右下圓角
    m_impl->points.push_back(core::Point(rect.Right(), rect.Bottom() - r + k));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Right() - r + k, rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Right() - r, rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Bottom straight edge / 底部直線
    m_impl->points.push_back(core::Point(rect.Left() + r, rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    // Bottom-left corner arc / 左下圓角
    m_impl->points.push_back(core::Point(rect.Left() + r - k, rect.Bottom()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Left(), rect.Bottom() - r + k));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Left(), rect.Bottom() - r));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Left straight edge / 左側直線
    m_impl->points.push_back(core::Point(rect.Left(), rect.Top() + r));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Line));

    // Top-left corner arc and close subpath / 左上圓角並閉合
    m_impl->points.push_back(core::Point(rect.Left(), rect.Top() + r - k));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Left() + r - k, rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(rect.Left() + r, rect.Top()));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier) | static_cast<std::uint8_t>(PathPointType::CloseSubpath));
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::AddEllipse(const core::Rect& rect) -> void {
    if (!m_impl || rect.IsEmpty()) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);

    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float rx = rect.width * 0.5f;
    const float ry = rect.height * 0.5f;
    const float kx = rx * KAPPA;
    const float ky = ry * KAPPA;

    m_impl->points.push_back(core::Point(cx, cy - ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));

    // Quadrant 1 arc / 第 1 象限圓弧
    m_impl->points.push_back(core::Point(cx + kx, cy - ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx + rx, cy - ky));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx + rx, cy));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Quadrant 4 arc / 第 4 象限圓弧
    m_impl->points.push_back(core::Point(cx + rx, cy + ky));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx + kx, cy + ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx, cy + ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Quadrant 3 arc / 第 3 象限圓弧
    m_impl->points.push_back(core::Point(cx - kx, cy + ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx - rx, cy + ky));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx - rx, cy));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

    // Quadrant 2 arc and close subpath / 第 2 象限圓弧並閉合
    m_impl->points.push_back(core::Point(cx - rx, cy - ky));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx - kx, cy - ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
    m_impl->points.push_back(core::Point(cx, cy - ry));
    m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier) | static_cast<std::uint8_t>(PathPointType::CloseSubpath));
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::AddEllipse(const float x, const float y, const float width, const float height) -> void {
    AddEllipse(core::Rect(x, y, width, height));
}

auto GraphicsPath::AddArc(const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    if (!m_impl || rect.IsEmpty() || sweepAngle == 0.0f) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);

    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float rx = rect.width * 0.5f;
    const float ry = rect.height * 0.5f;

    // Subdivide arc into <= 90 degree sectors for cubic Bezier approximation
    // 將圓弧細分為不超過 90 度的扇形進行三次貝茲逼近
    const std::int32_t segments = (std::max)(std::int32_t{1}, static_cast<std::int32_t>(std::ceil(std::abs(sweepAngle) / 90.0f)));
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
            if (!m_impl->isFigureOpen || m_impl->points.empty() || m_impl->points.back() != p1) {
                m_impl->points.push_back(p1);
                m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Start));
            }
        }

        m_impl->points.push_back(c1);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        m_impl->points.push_back(c2);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));
        m_impl->points.push_back(p2);
        m_impl->types.push_back(static_cast<std::uint8_t>(PathPointType::Bezier));

        currentAngle += segSweep;
    }
    m_impl->isFigureOpen = true;
}

auto GraphicsPath::AddBezier(const core::Point p1, const core::Point c1, const core::Point c2, const core::Point p2) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->appendBezier(p1, c1, c2, p2);
}

auto GraphicsPath::AddCurve(const compat::span<const core::Point> points) -> void {
    if (!m_impl || points.size() < 2) {
        return;
    }
    if (points.size() == 2) {
        AddLine(points[0], points[1]);
        return;
    }

    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    // Catmull-Rom spline to cubic Bezier approximation / Catmull-Rom 樣條曲線轉貝茲曲線逼近
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const core::Point p0 = (i == 0) ? points[0] : points[i - 1];
        const core::Point p1 = points[i];
        const core::Point p2 = points[i + 1];
        const core::Point p3 = (i + 2 < points.size()) ? points[i + 2] : p2;

        const core::Point c1(p1.x + (p2.x - p0.x) / 6.0f, p1.y + (p2.y - p0.y) / 6.0f);
        const core::Point c2(p2.x - (p3.x - p1.x) / 6.0f, p2.y - (p3.y - p1.y) / 6.0f);
        m_impl->appendBezier(p1, c1, c2, p2);
    }
}

auto GraphicsPath::AddPolygon(const compat::span<const core::Point> points) -> void {
    if (!m_impl || points.size() < 3) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->appendPolygon(points);
}

auto GraphicsPath::AddPath(const GraphicsPath& path, const bool connect) -> void {
    if (!m_impl || !path.m_impl) {
        return;
    }

    if (this == &path) {
        // Guard against self-deadlock when appending a path to itself / 防止自身附加時發生雙鎖死鎖
        const std::unique_lock<compat::shared_mutex> lockSelf(m_impl->mutex);
        const std::size_t originalCount = m_impl->points.size();
        if (originalCount == 0) {
            return;
        }
        m_impl->points.reserve(originalCount * 2);
        m_impl->types.reserve(originalCount * 2);
        const bool wasOpen = m_impl->isFigureOpen;
        for (std::size_t i = 0; i < originalCount; ++i) {
            std::uint8_t type = m_impl->types[i];
            if (i == 0 && connect && wasOpen) {
                type = static_cast<std::uint8_t>(PathPointType::Line);
            }
            m_impl->points.push_back(m_impl->points[i]);
            m_impl->types.push_back(type);
        }
        m_impl->isFigureOpen = wasOpen;
        return;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(path.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);

    if (path.m_impl->points.empty()) {
        return;
    }

    for (std::size_t i = 0; i < path.m_impl->points.size(); ++i) {
        std::uint8_t type = path.m_impl->types[i];
        if (i == 0 && connect && m_impl->isFigureOpen && !m_impl->points.empty()) {
            type = static_cast<std::uint8_t>(PathPointType::Line);
        }
        m_impl->points.push_back(path.m_impl->points[i]);
        m_impl->types.push_back(type);
    }
    m_impl->isFigureOpen = path.m_impl->isFigureOpen;
}

auto GraphicsPath::CloseFigure() -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    if (!m_impl->types.empty()) {
        m_impl->types.back() |= static_cast<std::uint8_t>(PathPointType::CloseSubpath);
        m_impl->isFigureOpen = false;
    }
}

auto GraphicsPath::CloseAllFigures() -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    for (std::size_t i = 0; i < m_impl->types.size(); ++i) {
        const std::uint8_t closeMask = static_cast<std::uint8_t>(PathPointType::CloseSubpath);
        if (i + 1 == m_impl->types.size() ||
            (m_impl->types[i + 1] & static_cast<std::uint8_t>(~closeMask)) == static_cast<std::uint8_t>(PathPointType::Start)) {
            m_impl->types[i] |= closeMask;
        }
    }
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::StartFigure() -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::Reset() -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->points.clear();
    m_impl->types.clear();
    m_impl->isFigureOpen = false;
}

auto GraphicsPath::GetFillMode() const -> FillMode {
    if (!m_impl) {
        return FillMode::Alternate;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->fillMode;
}

auto GraphicsPath::SetFillMode(const FillMode mode) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->fillMode = mode;
}

auto GraphicsPath::GetBounds() const -> core::Rect {
    if (!m_impl) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    if (m_impl->points.empty()) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }

    float minX = m_impl->points[0].x;
    float maxX = m_impl->points[0].x;
    float minY = m_impl->points[0].y;
    float maxY = m_impl->points[0].y;

    for (const auto& pt : m_impl->points) {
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

auto GraphicsPath::GetPointCount() const -> std::size_t {
    if (!m_impl) {
        return 0;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->points.size();
}

auto GraphicsPath::GetPathPoints() const -> std::vector<core::Point> {
    if (!m_impl) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->points;
}

auto GraphicsPath::GetPathTypes() const -> std::vector<std::uint8_t> {
    if (!m_impl) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->types;
}

auto GraphicsPath::Flatten(const float flatness) const -> std::vector<core::Point> {
    if (!m_impl) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    std::vector<core::Point> flatPoints;
    if (m_impl->points.empty()) {
        return flatPoints;
    }

    const float flatnessSq = flatness * flatness;
    const std::uint8_t closeMask = static_cast<std::uint8_t>(PathPointType::CloseSubpath);
    std::size_t i = 0;
    while (i < m_impl->points.size()) {
        const std::uint8_t type = m_impl->types[i] & static_cast<std::uint8_t>(~closeMask);
        if (type == static_cast<std::uint8_t>(PathPointType::Start) ||
            type == static_cast<std::uint8_t>(PathPointType::Line)) {
            flatPoints.push_back(m_impl->points[i]);
            ++i;
        } else if (type == static_cast<std::uint8_t>(PathPointType::Bezier)) {
            if (i >= 1 && i + 2 < m_impl->points.size()) {
                const core::Point p1 = m_impl->points[i - 1];
                const core::Point c1 = m_impl->points[i];
                const core::Point c2 = m_impl->points[i + 1];
                const core::Point p2 = m_impl->points[i + 2];
                SubdivideCubicBezier(p1, c1, c2, p2, flatnessSq, flatPoints);
                i += 3;
            } else {
                flatPoints.push_back(m_impl->points[i]);
                ++i;
            }
        } else {
            flatPoints.push_back(m_impl->points[i]);
            ++i;
        }
    }
    return flatPoints;
}

auto GraphicsPath::IsVisible(const core::Point pt) const -> bool {
    const std::vector<core::Point> flat = Flatten(0.5f);
    if (flat.size() < 3) {
        return false;
    }

    // Ray-casting crossing count / 射線交叉點計算 (Ray casting)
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

auto GraphicsPath::IsVisible(const float x, const float y) const -> bool {
    return IsVisible(core::Point(x, y));
}

auto GraphicsPath::IsOutlineVisible(const core::Point pt, const Pen& pen) const -> bool {
    const std::vector<core::Point> flat = Flatten(0.5f);
    if (flat.size() < 2) {
        return false;
    }

    const float halfW = pen.GetWidth() * 0.5f;
    const float clampedHalf = (halfW < 1.0f) ? 1.0f : halfW;
    const float maxDistSq = clampedHalf * clampedHalf;

    for (std::size_t i = 0; i + 1 < flat.size(); ++i) {
        if (DistanceSqToSegment(pt, flat[i], flat[i + 1]) <= maxDistSq) {
            return true;
        }
    }
    return false;
}

auto GraphicsPath::Transform(
    const float m11,
    const float m12,
    const float m21,
    const float m22,
    const float dx,
    const float dy
) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    compat::ranges::for_each(m_impl->points, [&](core::Point& pt) -> void {
        const float nx = pt.x * m11 + pt.y * m21 + dx;
        const float ny = pt.x * m12 + pt.y * m22 + dy;
        pt.x = nx;
        pt.y = ny;
    });
}

auto GraphicsPath::Clone() const -> GraphicsPath {
    if (!m_impl) {
        return GraphicsPath();
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    GraphicsPath copy;
    copy.m_impl = std::make_unique<Impl>(*m_impl);
    return copy;
}

} // namespace graphics
} // namespace cppui
