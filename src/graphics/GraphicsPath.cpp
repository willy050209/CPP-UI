// filepath: src/graphics/GraphicsPath.cpp
/**
 * @file GraphicsPath.cpp
 * @brief Forwards GraphicsPath handle operations to the centralized GraphicsResourcePool.
 *        將 GraphicsPath 控制碼操作轉發至集中式 GraphicsResourcePool 資源池。
 */

#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/GraphicsResourcePool.hpp"
#include "ui/graphics/Pen.hpp"

namespace cppui {
namespace graphics {

GraphicsPath::GraphicsPath()
    : m_handle(GraphicsResourcePool::Get().CreatePath(FillMode::Alternate)) {}

GraphicsPath::GraphicsPath(const FillMode fillMode)
    : m_handle(GraphicsResourcePool::Get().CreatePath(fillMode)) {}

GraphicsPath::GraphicsPath(const compat::span<const core::Point> points, const FillMode fillMode)
    : m_handle(GraphicsResourcePool::Get().CreatePolygonPath(points, fillMode)) {}

auto GraphicsPath::AddLine(const core::Point p1, const core::Point p2) -> void {
    GraphicsResourcePool::Get().PathAddLine(m_handle, p1, p2);
}

auto GraphicsPath::AddLine(const float x1, const float y1, const float x2, const float y2) -> void {
    AddLine(core::Point(x1, y1), core::Point(x2, y2));
}

auto GraphicsPath::AddLines(const compat::span<const core::Point> points) -> void {
    GraphicsResourcePool::Get().PathAddLines(m_handle, points);
}

auto GraphicsPath::AddRectangle(const core::Rect& rect) -> void {
    GraphicsResourcePool::Get().PathAddRectangle(m_handle, rect);
}

auto GraphicsPath::AddRoundedRectangle(const core::Rect& rect, const float radius) -> void {
    GraphicsResourcePool::Get().PathAddRoundedRectangle(m_handle, rect, radius);
}

auto GraphicsPath::AddEllipse(const core::Rect& rect) -> void {
    GraphicsResourcePool::Get().PathAddEllipse(m_handle, rect);
}

auto GraphicsPath::AddEllipse(const float x, const float y, const float width, const float height) -> void {
    AddEllipse(core::Rect(x, y, width, height));
}

auto GraphicsPath::AddArc(const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    GraphicsResourcePool::Get().PathAddArc(m_handle, rect, startAngle, sweepAngle);
}

auto GraphicsPath::AddBezier(
    const core::Point p1,
    const core::Point c1,
    const core::Point c2,
    const core::Point p2
) -> void {
    GraphicsResourcePool::Get().PathAddBezier(m_handle, p1, c1, c2, p2);
}

auto GraphicsPath::AddCurve(const compat::span<const core::Point> points) -> void {
    GraphicsResourcePool::Get().PathAddCurve(m_handle, points);
}

auto GraphicsPath::AddPolygon(const compat::span<const core::Point> points) -> void {
    GraphicsResourcePool::Get().PathAddPolygon(m_handle, points);
}

auto GraphicsPath::AddPath(const GraphicsPath& path, const bool connect) -> void {
    GraphicsResourcePool::Get().PathAddPath(m_handle, path.m_handle, connect);
}

auto GraphicsPath::CloseFigure() -> void {
    GraphicsResourcePool::Get().PathCloseFigure(m_handle);
}

auto GraphicsPath::CloseAllFigures() -> void {
    GraphicsResourcePool::Get().PathCloseAllFigures(m_handle);
}

auto GraphicsPath::StartFigure() -> void {
    GraphicsResourcePool::Get().PathStartFigure(m_handle);
}

auto GraphicsPath::Reset() -> void {
    GraphicsResourcePool::Get().PathReset(m_handle);
}

auto GraphicsPath::GetFillMode() const noexcept -> FillMode {
    return GraphicsResourcePool::Get().PathGetFillMode(m_handle);
}

auto GraphicsPath::SetFillMode(const FillMode mode) -> void {
    GraphicsResourcePool::Get().PathSetFillMode(m_handle, mode);
}

auto GraphicsPath::GetBounds() const noexcept -> core::Rect {
    return GraphicsResourcePool::Get().PathGetBounds(m_handle);
}

auto GraphicsPath::GetPointCount() const noexcept -> std::size_t {
    return GraphicsResourcePool::Get().PathGetPointCount(m_handle);
}

auto GraphicsPath::GetPathPoints() const -> std::vector<core::Point> {
    return GraphicsResourcePool::Get().PathGetPoints(m_handle);
}

auto GraphicsPath::GetPathTypes() const -> std::vector<std::uint8_t> {
    return GraphicsResourcePool::Get().PathGetTypes(m_handle);
}

auto GraphicsPath::IsVisible(const core::Point pt) const -> bool {
    return GraphicsResourcePool::Get().PathIsVisible(m_handle, pt);
}

auto GraphicsPath::IsVisible(const float x, const float y) const -> bool {
    return IsVisible(core::Point(x, y));
}

auto GraphicsPath::IsOutlineVisible(const core::Point pt, const Pen& pen) const -> bool {
    return GraphicsResourcePool::Get().PathIsOutlineVisible(m_handle, pt, pen.GetWidth());
}

auto GraphicsPath::Flatten(const float flatness) const -> std::vector<core::Point> {
    return GraphicsResourcePool::Get().PathFlatten(m_handle, flatness);
}

auto GraphicsPath::FlattenInto(const float flatness, std::vector<core::Point>& outPoints) const -> void {
    GraphicsResourcePool::Get().PathFlattenInto(m_handle, flatness, outPoints);
}

auto GraphicsPath::Transform(
    const float m11,
    const float m12,
    const float m21,
    const float m22,
    const float dx,
    const float dy
) -> void {
    GraphicsResourcePool::Get().PathTransform(m_handle, m11, m12, m21, m22, dx, dy);
}

auto GraphicsPath::Clone() const -> GraphicsPath {
    return GraphicsPath(GraphicsResourcePool::Get().ClonePath(m_handle));
}

auto GraphicsPath::Release() noexcept -> void {
    if (m_handle != 0) {
        GraphicsResourcePool::Get().ReleasePath(m_handle);
        m_handle = 0;
    }
}

} // namespace graphics
} // namespace cppui
