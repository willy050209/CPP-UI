// filepath: include/ui/graphics/GraphicsPath.hpp
/**
 * @file GraphicsPath.hpp
 * @brief Lightweight 64-bit handle facade for composite geometric paths managed by GraphicsResourcePool.
 *        輕量 64 位元幾何路徑控制碼外觀，底層頂點與快取由 GraphicsResourcePool 集中管理。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Pen;

// Path control point type flags (PathPointType)
// 路徑控制點標記型別
enum class PathPointType : std::uint8_t {
    Start = 0,
    Line = 1,
    Bezier = 3,
    CloseSubpath = 0x80
};

/// <summary>
/// Composite geometric contour path handle (GraphicsPath).
/// Encapsulates an immutable 64-bit generational handle into GraphicsResourcePool, eliminating deep copies on pass-by-value.
/// 複合幾何輪廓路徑控制碼 (GraphicsPath)。
/// 封裝指向 GraphicsResourcePool 之 64 位元世代控制碼，值傳遞僅需複製 8 位元組整數控制碼。
/// </summary>
class alignas(8) GraphicsPath final {
public:
    /// <summary>
    /// Default constructor allocating an Alternate-fill path slot.
    /// 預設建構子 (Alternate 填色模式)。
    /// </summary>
    GraphicsPath();

    /// <summary>
    /// Constructs a geometric path with the specified fill mode.
    /// 以指定填色模式建構幾何路徑。
    /// </summary>
    /// <param name="fillMode">Fill rule (Alternate or Winding). / 填色規則 (Alternate 或 Winding)。</param>
    explicit GraphicsPath(FillMode fillMode);

    /// <summary>
    /// Constructs a polygon path from a span of points.
    /// 從點序列陣列建構多邊形路徑。
    /// </summary>
    /// <param name="points">Span of polygon vertices. / 多邊形頂點跨度。</param>
    /// <param name="fillMode">Fill rule. / 填色規則。</param>
    explicit GraphicsPath(compat::span<const core::Point> points, FillMode fillMode = FillMode::Alternate);

    GraphicsPath(const GraphicsPath&) noexcept = default;
    GraphicsPath(GraphicsPath&&) noexcept = default;
    auto operator=(const GraphicsPath&) noexcept -> GraphicsPath& = default;
    auto operator=(GraphicsPath&&) noexcept -> GraphicsPath& = default;
    ~GraphicsPath() noexcept = default;

    /// <summary>
    /// Returns the underlying 64-bit generational handle into GraphicsResourcePool.
    /// 取得底層 64 位元世代資源控制碼。
    /// </summary>
    /// <returns>64-bit handle. / 64 位元控制碼。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetHandle() const noexcept -> std::uint64_t {
        return m_handle;
    }

    /// <summary>Appends a line segment to the path. / 新增線段至路徑。</summary>
    auto AddLine(core::Point p1, core::Point p2) -> void;

    /// <summary>Appends a line segment using explicit coordinates. / 新增線段至路徑。</summary>
    auto AddLine(float x1, float y1, float x2, float y2) -> void;

    /// <summary>Appends a sequence of connected line segments. / 新增相連線段序列。</summary>
    auto AddLines(compat::span<const core::Point> points) -> void;

    /// <summary>Appends a closed rectangle to the path. / 新增矩形至路徑。</summary>
    auto AddRectangle(const core::Rect& rect) -> void;

    /// <summary>Appends a closed rounded rectangle to the path. / 新增圓角矩形至路徑。</summary>
    auto AddRoundedRectangle(const core::Rect& rect, float radius) -> void;

    /// <summary>Appends a closed ellipse to the path. / 新增橢圓至路徑。</summary>
    auto AddEllipse(const core::Rect& rect) -> void;

    /// <summary>Appends a closed ellipse using explicit bounds. / 新增橢圓至路徑。</summary>
    auto AddEllipse(float x, float y, float width, float height) -> void;

    /// <summary>Appends an elliptical arc to the path. / 新增圓弧至路徑。</summary>
    auto AddArc(const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>Appends a cubic Bezier curve to the path. / 新增三次貝茲曲線。</summary>
    auto AddBezier(core::Point p1, core::Point c1, core::Point c2, core::Point p2) -> void;

    /// <summary>Appends a smooth spline curve approximated by cubic Bezier segments. / 新增平滑樣條曲線。</summary>
    auto AddCurve(compat::span<const core::Point> points) -> void;

    /// <summary>Appends a closed polygon to the path. / 新增閉合多邊形至路徑。</summary>
    auto AddPolygon(compat::span<const core::Point> points) -> void;

    /// <summary>Appends all geometry primitives from another path. / 串接附加另一路徑之全部幾何圖元。</summary>
    auto AddPath(const GraphicsPath& path, bool connect = false) -> void;

    /// <summary>Closes the current figure. / 閉合當前幾何圖形。</summary>
    auto CloseFigure() -> void;

    /// <summary>Closes all open figures in the path. / 閉合路徑中所有未閉合之圖形。</summary>
    auto CloseAllFigures() -> void;

    /// <summary>Starts a new figure so the next point begins a new subpath. / 開啟新幾何子路徑。</summary>
    auto StartFigure() -> void;

    /// <summary>Resets and clears all primitives and control points while retaining slot capacity. / 重設並清空所有頂點與控制點。</summary>
    auto Reset() -> void;

    /// <summary>Gets the current fill mode. / 取得填色模式。</summary>
    COMPAT_NODISCARD auto GetFillMode() const noexcept -> FillMode;

    /// <summary>Sets the fill mode. / 設定填色模式。</summary>
    auto SetFillMode(FillMode mode) -> void;

    /// <summary>Computes the axis-aligned bounding rectangle of all path points. / 取得路徑所有點之外接包圍矩形。</summary>
    COMPAT_NODISCARD auto GetBounds() const noexcept -> core::Rect;

    /// <summary>Gets the total number of control points in the path. / 取得路徑中控制點總數。</summary>
    COMPAT_NODISCARD auto GetPointCount() const noexcept -> std::size_t;

    /// <summary>Returns a copy of all control points. / 取得所有控制點副本。</summary>
    COMPAT_NODISCARD auto GetPathPoints() const -> std::vector<core::Point>;

    /// <summary>Returns a copy of all point type flags. / 取得所有控制點型別標記。</summary>
    COMPAT_NODISCARD auto GetPathTypes() const -> std::vector<std::uint8_t>;

    /// <summary>Performs a ray-casting hit test to check whether a point lies inside the closed path. / 射線法命中測試。</summary>
    COMPAT_NODISCARD auto IsVisible(core::Point pt) const -> bool;

    /// <summary>Performs a ray-casting hit test at explicit coordinates. / 射線法命中測試。</summary>
    COMPAT_NODISCARD auto IsVisible(float x, float y) const -> bool;

    /// <summary>Tests whether a point lies within the stroked outline of the path. / 描邊邊界命中測試。</summary>
    COMPAT_NODISCARD auto IsOutlineVisible(core::Point pt, const Pen& pen) const -> bool;

    /// <summary>Flattens all cubic Bezier curves and arcs into a polyline approximation. / 平整化曲線為折線點列。</summary>
    COMPAT_NODISCARD auto Flatten(float flatness = 0.25f) const -> std::vector<core::Point>;

    /// <summary>
    /// Flattens curves into a caller-owned scratch vector to avoid per-frame allocations.
    /// 將曲線平整化輸出至呼叫端預留緩衝區，消除每幀配置。
    /// </summary>
    auto FlattenInto(float flatness, std::vector<core::Point>& outPoints) const -> void;

    /// <summary>Applies a 2D affine transformation matrix to all control points. / 套用 2D 仿射矩陣變換。</summary>
    auto Transform(float m11, float m12, float m21, float m22, float dx, float dy) -> void;

    /// <summary>Creates an independent deep copy in GraphicsResourcePool. / 於資源池建立獨立深拷貝副本。</summary>
    COMPAT_NODISCARD auto Clone() const -> GraphicsPath;

    /// <summary>Releases the underlying pool slot and invalidates this handle. / 釋放底層資源池槽位並使控制碼失效。</summary>
    auto Release() noexcept -> void;

private:
    explicit GraphicsPath(const std::uint64_t rawHandle) noexcept
        : m_handle(rawHandle) {}

    // 64-bit generational handle into GraphicsResourcePool / 指向資源池之 64 位元世代控制碼
    std::uint64_t m_handle{ 0 };
};

static_assert(std::is_trivially_copyable<GraphicsPath>::value, "GraphicsPath must be trivially_copyable");
static_assert(std::is_trivially_destructible<GraphicsPath>::value, "GraphicsPath must be trivially_destructible");
static_assert(sizeof(GraphicsPath) == 8, "GraphicsPath must remain an 8-byte handle");
static_assert(alignof(GraphicsPath) == 8, "GraphicsPath must be 8-byte aligned");

} // namespace graphics
} // namespace cppui
