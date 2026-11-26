// filepath: include/ui/graphics/GraphicsPath.hpp
/**
 * @file GraphicsPath.hpp
 * @brief GDI+-style geometric path class supporting lines, Bezier curves, polygons,
 *        with Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格幾何路徑類別，支援線段、貝茲曲線、多邊形，並採用 Pimpl 編譯防火牆與執行緒安全自動同步。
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
/// Composite geometric contour path class (GraphicsPath).
/// Encapsulates lines, rectangles, ellipses, arcs, and cubic Bezier curves with internal reader-writer lock synchronization.
/// 任意複合幾何輪廓路徑類別 (GraphicsPath)。
/// 封裝直線、矩形、橢圓、圓弧與三次貝茲曲線，內建讀寫鎖支援多執行緒並發操作。
/// </summary>
class GraphicsPath {
public:
    /// <summary>
    /// Default constructor using Alternate fill mode.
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

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source path. / 來源路徑。</param>
    GraphicsPath(const GraphicsPath& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue path. / 來源右值路徑。</param>
    GraphicsPath(GraphicsPath&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator.
    /// 執行緒安全拷貝賦值運算子。
    /// </summary>
    /// <param name="other">Source path. / 來源路徑。</param>
    /// <returns>Reference to this path. / 自我引用。</returns>
    auto operator=(const GraphicsPath& other) -> GraphicsPath&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue path. / 來源右值路徑。</param>
    /// <returns>Reference to this path. / 自我引用。</returns>
    auto operator=(GraphicsPath&& other) noexcept -> GraphicsPath&;

    /// <summary>
    /// Destructor (defined in source file for complete Impl type).
    /// 解構子 (於實作檔中定義以確保完整 Impl 型別)。
    /// </summary>
    ~GraphicsPath();

    /// <summary>
    /// Appends a line segment to the path.
    /// 新增線段至路徑。
    /// </summary>
    /// <param name="p1">Segment start point. / 線段起點。</param>
    /// <param name="p2">Segment end point. / 線段終點。</param>
    auto AddLine(core::Point p1, core::Point p2) -> void;

    /// <summary>
    /// Appends a line segment to the path using explicit coordinates.
    /// 新增線段至路徑。
    /// </summary>
    /// <param name="x1">Start X coordinate. / 起點 X 座標。</param>
    /// <param name="y1">Start Y coordinate. / 起點 Y 座標。</param>
    /// <param name="x2">End X coordinate. / 終點 X 座標。</param>
    /// <param name="y2">End Y coordinate. / 終點 Y 座標。</param>
    auto AddLine(float x1, float y1, float x2, float y2) -> void;

    /// <summary>
    /// Appends a sequence of connected line segments.
    /// 新增相連線段序列。
    /// </summary>
    /// <param name="points">Span of polyline vertices. / 折線頂點跨度。</param>
    auto AddLines(compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends a closed rectangle to the path.
    /// 新增矩形至路徑。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    auto AddRectangle(const core::Rect& rect) -> void;

    /// <summary>
    /// Appends a closed rounded rectangle to the path.
    /// 新增圓角矩形至路徑。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="radius">Corner radius. / 圓角半徑。</param>
    auto AddRoundedRectangle(const core::Rect& rect, float radius) -> void;

    /// <summary>
    /// Appends a closed ellipse to the path.
    /// 新增橢圓至路徑。
    /// </summary>
    /// <param name="rect">Bounding rectangle. / 外接矩形邊界。</param>
    auto AddEllipse(const core::Rect& rect) -> void;

    /// <summary>
    /// Appends a closed ellipse to the path using explicit bounds.
    /// 新增橢圓至路徑。
    /// </summary>
    /// <param name="x">Top-left X coordinate. / 左上角 X 座標。</param>
    /// <param name="y">Top-left Y coordinate. / 左上角 Y 座標。</param>
    /// <param name="width">Bounding width. / 寬度。</param>
    /// <param name="height">Bounding height. / 高度。</param>
    auto AddEllipse(float x, float y, float width, float height) -> void;

    /// <summary>
    /// Appends an elliptical arc to the path.
    /// 新增圓弧至路徑。
    /// </summary>
    /// <param name="rect">Bounding rectangle. / 外接矩形邊界。</param>
    /// <param name="startAngle">Start angle in degrees. / 起始角度 (度)。</param>
    /// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度 (度)。</param>
    auto AddArc(const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>
    /// Appends a cubic Bezier curve to the path.
    /// 新增三次貝茲曲線。
    /// </summary>
    /// <param name="p1">Start point. / 起點。</param>
    /// <param name="c1">First control point. / 第一控制點。</param>
    /// <param name="c2">Second control point. / 第二控制點。</param>
    /// <param name="p2">End point. / 終點。</param>
    auto AddBezier(core::Point p1, core::Point c1, core::Point c2, core::Point p2) -> void;

    /// <summary>
    /// Appends a smooth spline curve approximated by cubic Bezier segments.
    /// 新增曲線 (連續 Catmull-Rom 或三次曲線平滑逼近)。
    /// </summary>
    /// <param name="points">Curve control points. / 曲線控制點集合。</param>
    auto AddCurve(compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends a closed polygon to the path.
    /// 新增閉合多邊形至路徑。
    /// </summary>
    /// <param name="points">Polygon vertices. / 多邊形頂點集合。</param>
    auto AddPolygon(compat::span<const core::Point> points) -> void;

    /// <summary>
    /// Appends all geometry primitives from another path.
    /// 串接附加另一路徑之全部幾何圖元。
    /// </summary>
    /// <param name="path">Source path to append. / 待附加之來源路徑。</param>
    /// <param name="connect">Whether to connect the previous figure endpoint to the new figure start. / 是否以直線連接前一路徑終點與新路徑起點。</param>
    auto AddPath(const GraphicsPath& path, bool connect = false) -> void;

    /// <summary>
    /// Closes the current figure.
    /// 閉合當前幾何圖形。
    /// </summary>
    auto CloseFigure() -> void;

    /// <summary>
    /// Closes all open figures in the path.
    /// 閉合路徑中所有未閉合之圖形。
    /// </summary>
    auto CloseAllFigures() -> void;

    /// <summary>
    /// Starts a new figure so the next point begins a new subpath.
    /// 開啟新幾何圖形，下一點將作為新子路徑起點。
    /// </summary>
    auto StartFigure() -> void;

    /// <summary>
    /// Resets and clears all primitives and control points.
    /// 重設並清空所有幾何圖元與控制點。
    /// </summary>
    auto Reset() -> void;

    /// <summary>
    /// Gets the current fill mode.
    /// 取得填色模式。
    /// </summary>
    /// <returns>FillMode enumeration value. / FillMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetFillMode() const -> FillMode;

    /// <summary>
    /// Sets the fill mode.
    /// 設定填色模式。
    /// </summary>
    /// <param name="mode">New fill mode. / 新填色模式。</param>
    auto SetFillMode(FillMode mode) -> void;

    /// <summary>
    /// Computes the axis-aligned bounding rectangle of all path points.
    /// 取得路徑所有點之外接包圍矩形。
    /// </summary>
    /// <returns>Bounding rectangle. / 外接矩形 Rect。</returns>
    COMPAT_NODISCARD auto GetBounds() const -> core::Rect;

    /// <summary>
    /// Gets the total number of control points in the path.
    /// 取得路徑中控制點總數。
    /// </summary>
    /// <returns>Control point count. / 控制點數量。</returns>
    COMPAT_NODISCARD auto GetPointCount() const -> std::size_t;

    /// <summary>
    /// Returns a copy of all control points.
    /// 取得所有控制點副本。
    /// </summary>
    /// <returns>Vector of control points. / Point 向量。</returns>
    COMPAT_NODISCARD auto GetPathPoints() const -> std::vector<core::Point>;

    /// <summary>
    /// Returns a copy of all point type flags.
    /// 取得所有控制點型別標記。
    /// </summary>
    /// <returns>Vector of point type bytes. / 型別位元組向量。</returns>
    COMPAT_NODISCARD auto GetPathTypes() const -> std::vector<std::uint8_t>;

    /// <summary>
    /// Performs a ray-casting hit test to check whether a point lies inside the closed path.
    /// 射線法命中測試：測試點是否落在封閉路徑內部。
    /// </summary>
    /// <param name="pt">Point to test. / 待測試座標點。</param>
    /// <returns>True if inside; otherwise false. / 若位於內部傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsVisible(core::Point pt) const -> bool;

    /// <summary>
    /// Performs a ray-casting hit test to check whether coordinates lie inside the closed path.
    /// 射線法命中測試：測試點是否落在封閉路徑內部。
    /// </summary>
    /// <param name="x">X coordinate. / X 座標。</param>
    /// <param name="y">Y coordinate. / Y 座標。</param>
    /// <returns>True if inside; otherwise false. / 若位於內部傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsVisible(float x, float y) const -> bool;

    /// <summary>
    /// Tests whether a point lies within the stroked outline of the path.
    /// 描邊邊界命中測試：測試點是否落在畫筆描邊寬度範圍內。
    /// </summary>
    /// <param name="pt">Point to test. / 待測試座標點。</param>
    /// <param name="pen">Stroke pen reference. / 描邊畫筆引用。</param>
    /// <returns>True if on the stroked outline; otherwise false. / 若落在描邊線上傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsOutlineVisible(core::Point pt, const Pen& pen) const -> bool;

    /// <summary>
    /// Flattens all cubic Bezier curves and arcs into a polyline approximation.
    /// 平整化曲線：將所有三次貝茲曲線與圓弧以折線逼近展開。
    /// </summary>
    /// <param name="flatness">Maximum allowed flatness error. / 容許最大平整度誤差。</param>
    /// <returns>Flattened sequence of polyline points. / 展開後的連續折線點集合。</returns>
    COMPAT_NODISCARD auto Flatten(float flatness = 0.25f) const -> std::vector<core::Point>;

    /// <summary>
    /// Applies a 2D affine transformation matrix to all control points.
    /// 應用 2D 仿射矩陣變換至所有控制點。
    /// </summary>
    /// <param name="m11">X scale. / X 縮放。</param>
    /// <param name="m12">Y shear. / Y 剪切。</param>
    /// <param name="m21">X shear. / X 剪切。</param>
    /// <param name="m22">Y scale. / Y 縮放。</param>
    /// <param name="dx">X translation. / X 平移。</param>
    /// <param name="dy">Y translation. / Y 平移。</param>
    auto Transform(float m11, float m12, float m21, float m22, float dx, float dy) -> void;

    /// <summary>
    /// Creates a deep copy of this geometric path.
    /// 深拷貝幾何路徑。
    /// </summary>
    /// <returns>New GraphicsPath instance. / 新的 GraphicsPath 物件。</returns>
    COMPAT_NODISCARD auto Clone() const -> GraphicsPath;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
