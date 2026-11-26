// filepath: include/ui/graphics/Graphics.hpp
/**
 * @file Graphics.hpp
 * @brief GDI+-style unified 2D vector drawing and canvas state scheduler class.
 *        GDI+ 風格統一繪圖排程與畫布控制中樞類別。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <type_traits>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/text/Font.hpp"

namespace cppui {

namespace rendering {
class DrawingContext;
class DisplayList;
} // namespace rendering

namespace graphics {

/// <summary>
/// Unified 2D vector drawing and state management scheduler (Graphics).
/// Encapsulates lines, primitives, paths, text, and image drawing, supporting UI DisplayList recording
/// and offline software bitmap rendering.
/// 統一 2D 向量繪圖與狀態管理排程器 (Graphics)。
/// 封裝直線、幾何圖元、曲線路徑、文字與影像繪製，支援 UI DisplayList 錄製與離線記憶體影像渲染。
/// </summary>
class Graphics {
public:
    /// <summary>
    /// Creates a Graphics instance backed by a UI DrawingContext (immediate UI mode).
    /// 從 UI DrawingContext 建構 Graphics 實例 (即時 UI 繪製模式)。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / DrawingContext 引用。</param>
    /// <returns>Graphics instance. / Graphics 物件。</returns>
    COMPAT_NODISCARD static auto FromDrawingContext(rendering::DrawingContext& dc) -> Graphics;

    /// <summary>
    /// Creates a Graphics instance targeting an in-memory Bitmap (offline rendering mode).
    /// 從記憶體點陣圖建構 Graphics 實例 (離線影像渲染模式)。
    /// </summary>
    /// <param name="image">Shared pointer to target Bitmap. / 目標 Bitmap 共享指標。</param>
    /// <returns>Graphics instance. / Graphics 物件。</returns>
    /// <exception cref="std::invalid_argument">Thrown when image is nullptr. / 若 image 為 nullptr 擲出例外。</exception>
    COMPAT_NODISCARD static auto FromImage(std::shared_ptr<Bitmap> image) -> Graphics;

    /// <summary>
    /// Constructs directly from a UI DrawingContext.
    /// 直接從 UI DrawingContext 建構。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / DrawingContext 引用。</param>
    explicit Graphics(rendering::DrawingContext& dc);

    /// <summary>
    /// Constructs directly from an in-memory Bitmap.
    /// 直接從記憶體點陣圖建構。
    /// </summary>
    /// <param name="image">Shared pointer to target Bitmap. / 目標 Bitmap 共享指標。</param>
    /// <exception cref="std::invalid_argument">Thrown when image is nullptr. / 若 image 為 nullptr 擲出例外。</exception>
    explicit Graphics(std::shared_ptr<Bitmap> image);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue Graphics instance. / 來源右值 Graphics 實例。</param>
    Graphics(Graphics&& other) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue Graphics instance. / 來源右值 Graphics 實例。</param>
    /// <returns>Reference to this Graphics instance. / 自我引用。</returns>
    auto operator=(Graphics&& other) noexcept -> Graphics&;

    // Copy prohibited due to exclusive canvas state ownership / 禁止拷貝 (持有專屬畫布狀態)
    Graphics(const Graphics&) = delete;
    auto operator=(const Graphics&) -> Graphics& = delete;

    /// <summary>
    /// Destructor; flushes pending draw commands automatically in offline bitmap mode.
    /// 解構子，在離線影像模式下自動提交繪製命令。
    /// </summary>
    ~Graphics();

    /// <summary>
    /// Saves the current canvas state (transform, clip region, quality settings).
    /// 儲存當前繪圖畫布狀態 (變換矩陣、剪裁區域、品質設定)。
    /// </summary>
    /// <returns>Saved state identifier token. / 狀態識別代碼。</returns>
    auto Save() -> std::uint32_t;

    /// <summary>
    /// Restores a previously saved canvas state.
    /// 回復先前儲存之繪圖畫布狀態。
    /// </summary>
    /// <param name="stateId">State identifier token returned by Save(). / 狀態識別代碼。</param>
    auto Restore(std::uint32_t stateId) -> void;

    /// <summary>
    /// Applies a translation transform.
    /// 套用平移幾何變換。
    /// </summary>
    /// <param name="dx">X-axis offset. / X 軸偏移量。</param>
    /// <param name="dy">Y-axis offset. / Y 軸偏移量。</param>
    auto TranslateTransform(float dx, float dy) -> void;

    /// <summary>
    /// Applies a scaling transform.
    /// 套用縮放幾何變換。
    /// </summary>
    /// <param name="sx">X-axis scale factor. / X 軸縮放比例。</param>
    /// <param name="sy">Y-axis scale factor. / Y 軸縮放比例。</param>
    auto ScaleTransform(float sx, float sy) -> void;

    /// <summary>
    /// Applies a rotation transform.
    /// 套用旋轉幾何變換。
    /// </summary>
    /// <param name="angleDegrees">Rotation angle in degrees. / 旋轉角度 (度)。</param>
    auto RotateTransform(float angleDegrees) -> void;

    /// <summary>
    /// Resets the transform matrix to identity.
    /// 重設變換矩陣為單位矩陣。
    /// </summary>
    auto ResetTransform() -> void;

    /// <summary>
    /// Sets a rectangular clip region.
    /// 設定矩形剪裁區域。
    /// </summary>
    /// <param name="rect">Clip rectangle. / 剪裁矩形。</param>
    auto SetClip(const core::Rect& rect) -> void;

    /// <summary>
    /// Sets a geometric path clip region.
    /// 設定幾何路徑剪裁區域。
    /// </summary>
    /// <param name="path">Clip path. / 剪裁路徑。</param>
    auto SetClip(const GraphicsPath& path) -> void;

    /// <summary>
    /// Resets and clears the active clip region.
    /// 重設並清空剪裁區域。
    /// </summary>
    auto ResetClip() -> void;

    /// <summary>
    /// Gets the current active clip bounding rectangle.
    /// 取得當前有效剪裁邊界。
    /// </summary>
    /// <returns>Clip bounding rectangle. / 剪裁邊界矩形。</returns>
    COMPAT_NODISCARD auto GetClipBounds() const -> core::Rect;

    /// <summary>
    /// Sets the anti-aliasing smoothing mode.
    /// 設定平滑化反鋸齒模式。
    /// </summary>
    /// <param name="mode">SmoothingMode enumeration value. / SmoothingMode 列舉值。</param>
    auto SetSmoothingMode(SmoothingMode mode) -> void;

    /// <summary>
    /// Gets the current anti-aliasing smoothing mode.
    /// 取得平滑化反鋸齒模式。
    /// </summary>
    /// <returns>Current SmoothingMode. / 目前 SmoothingMode。</returns>
    COMPAT_NODISCARD auto GetSmoothingMode() const -> SmoothingMode;

    /// <summary>
    /// Sets the image scaling interpolation mode.
    /// 設定影像縮放插值模式。
    /// </summary>
    /// <param name="mode">InterpolationMode enumeration value. / InterpolationMode 列舉值。</param>
    auto SetInterpolationMode(InterpolationMode mode) -> void;

    /// <summary>
    /// Gets the current image scaling interpolation mode.
    /// 取得影像縮放插值模式。
    /// </summary>
    /// <returns>Current InterpolationMode. / 目前 InterpolationMode。</returns>
    COMPAT_NODISCARD auto GetInterpolationMode() const -> InterpolationMode;

    /// <summary>
    /// Clears the entire canvas with the specified color.
    /// 以指定色彩填滿清除整幅畫布。
    /// </summary>
    /// <param name="color">Background clear color. / 背景色彩。</param>
    auto Clear(core::Color color) -> void;

    /// <summary>Draws a line segment between two points. / 繪製線段。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="pt1">Start point. / 起點。</param>
    /// <param name="pt2">End point. / 終點。</param>
    auto DrawLine(const Pen& pen, core::Point pt1, core::Point pt2) -> void;

    /// <summary>Draws a line segment between explicit coordinates. / 繪製線段。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="x1">Start X. / 起點 X 座標。</param>
    /// <param name="y1">Start Y. / 起點 Y 座標。</param>
    /// <param name="x2">End X. / 終點 X 座標。</param>
    /// <param name="y2">End Y. / 終點 Y 座標。</param>
    auto DrawLine(const Pen& pen, float x1, float y1, float x2, float y2) -> void;

    /// <summary>Draws a sequence of connected line segments. / 繪製相連線段序列。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="points">Polyline vertices. / 頂點集合。</param>
    auto DrawLines(const Pen& pen, compat::span<const core::Point> points) -> void;

    /// <summary>Draws a rectangle outline. / 繪製矩形邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    auto DrawRectangle(const Pen& pen, const core::Rect& rect) -> void;

    /// <summary>Draws a rectangle outline with explicit bounds. / 繪製矩形邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    auto DrawRectangle(const Pen& pen, float x, float y, float width, float height) -> void;

    /// <summary>Draws multiple rectangle outlines. / 繪製多個矩形邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rects">Span of rectangles. / 矩形集合。</param>
    auto DrawRectangles(const Pen& pen, compat::span<const core::Rect> rects) -> void;

    /// <summary>Fills a rectangle interior. / 填滿矩形區域。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    auto FillRectangle(const Brush& brush, const core::Rect& rect) -> void;

    /// <summary>Fills a rectangle interior using a typed brush primitive. / 以指定畫刷型別填滿矩形區域。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillRectangle(const TBrush& brush, const core::Rect& rect) -> void {
        FillRectangle(Brush(brush), rect);
    }

    /// <summary>Fills a rectangle interior with explicit bounds. / 填滿矩形區域。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    auto FillRectangle(const Brush& brush, float x, float y, float width, float height) -> void;

    /// <summary>Fills a rectangle interior with explicit bounds using a typed brush primitive. / 以指定畫刷型別填滿矩形區域。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillRectangle(const TBrush& brush, const float x, const float y, const float width, const float height) -> void {
        FillRectangle(Brush(brush), x, y, width, height);
    }

    /// <summary>Fills multiple rectangle interiors. / 填滿多個矩形區域。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rects">Span of rectangles. / 矩形集合。</param>
    auto FillRectangles(const Brush& brush, compat::span<const core::Rect> rects) -> void;

    /// <summary>Fills multiple rectangle interiors using a typed brush primitive. / 以指定畫刷型別填滿多個矩形區域。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rects">Span of rectangles. / 矩形集合。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillRectangles(const TBrush& brush, const compat::span<const core::Rect> rects) -> void {
        FillRectangles(Brush(brush), rects);
    }

    /// <summary>Draws a rounded rectangle outline. / 繪製圓角矩形邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="radius">Corner radius. / 圓角半徑。</param>
    auto DrawRoundedRectangle(const Pen& pen, const core::Rect& rect, float radius) -> void;

    /// <summary>Fills a rounded rectangle interior. / 填滿圓角矩形內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="radius">Corner radius. / 圓角半徑。</param>
    auto FillRoundedRectangle(const Brush& brush, const core::Rect& rect, float radius) -> void;

    /// <summary>Fills a rounded rectangle interior using a typed brush primitive. / 以指定畫刷型別填滿圓角矩形內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="radius">Corner radius. / 圓角半徑。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillRoundedRectangle(const TBrush& brush, const core::Rect& rect, const float radius) -> void {
        FillRoundedRectangle(Brush(brush), rect, radius);
    }

    /// <summary>Draws an ellipse outline. / 繪製橢圓邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    auto DrawEllipse(const Pen& pen, const core::Rect& rect) -> void;

    /// <summary>Draws an ellipse outline with explicit bounds. / 繪製橢圓邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    auto DrawEllipse(const Pen& pen, float x, float y, float width, float height) -> void;

    /// <summary>Fills an ellipse interior. / 填滿橢圓內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    auto FillEllipse(const Brush& brush, const core::Rect& rect) -> void;

    /// <summary>Fills an ellipse interior using a typed brush primitive. / 以指定畫刷型別填滿橢圓內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillEllipse(const TBrush& brush, const core::Rect& rect) -> void {
        FillEllipse(Brush(brush), rect);
    }

    /// <summary>Fills an ellipse interior with explicit bounds. / 填滿橢圓內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    auto FillEllipse(const Brush& brush, float x, float y, float width, float height) -> void;

    /// <summary>Fills an ellipse interior with explicit bounds using a typed brush primitive. / 以指定畫刷型別填滿橢圓內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="x">Top-left X. / 左上角 X。</param>
    /// <param name="y">Top-left Y. / 左上角 Y。</param>
    /// <param name="width">Width. / 寬度。</param>
    /// <param name="height">Height. / 高度。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillEllipse(const TBrush& brush, const float x, const float y, const float width, const float height) -> void {
        FillEllipse(Brush(brush), x, y, width, height);
    }

    /// <summary>Draws an elliptical arc. / 繪製圓弧。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    /// <param name="startAngle">Start angle in degrees. / 起始角度。</param>
    /// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度。</param>
    auto DrawArc(const Pen& pen, const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>Draws a pie slice outline. / 繪製扇形邊框。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    /// <param name="startAngle">Start angle in degrees. / 起始角度。</param>
    /// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度。</param>
    auto DrawPie(const Pen& pen, const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>Fills a pie slice interior. / 填滿扇形內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    /// <param name="startAngle">Start angle in degrees. / 起始角度。</param>
    /// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度。</param>
    auto FillPie(const Brush& brush, const core::Rect& rect, float startAngle, float sweepAngle) -> void;

    /// <summary>Fills a pie slice interior using a typed brush primitive. / 以指定畫刷型別填滿扇形內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="rect">Bounding rectangle. / 外接矩形。</param>
    /// <param name="startAngle">Start angle in degrees. / 起始角度。</param>
    /// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillPie(const TBrush& brush, const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
        FillPie(Brush(brush), rect, startAngle, sweepAngle);
    }

    /// <summary>Draws a polygon outline. / 繪製多邊形輪廓。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="points">Polygon vertices. / 多邊形頂點。</param>
    auto DrawPolygon(const Pen& pen, compat::span<const core::Point> points) -> void;

    /// <summary>Fills a polygon interior. / 填滿多邊形內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="points">Polygon vertices. / 多邊形頂點。</param>
    /// <param name="fillMode">Polygon fill rule. / 填色模式。</param>
    auto FillPolygon(const Brush& brush, compat::span<const core::Point> points, FillMode fillMode = FillMode::Alternate) -> void;

    /// <summary>Fills a polygon interior using a typed brush primitive. / 以指定畫刷型別填滿多邊形內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="points">Polygon vertices. / 多邊形頂點。</param>
    /// <param name="fillMode">Polygon fill rule. / 填色模式。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillPolygon(const TBrush& brush, const compat::span<const core::Point> points, const FillMode fillMode = FillMode::Alternate) -> void {
        FillPolygon(Brush(brush), points, fillMode);
    }

    /// <summary>Draws a cubic Bezier curve. / 繪製三次貝茲曲線。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="pt1">Start point. / 起點。</param>
    /// <param name="pt2">First control point. / 第一控制點。</param>
    /// <param name="pt3">Second control point. / 第二控制點。</param>
    /// <param name="pt4">End point. / 終點。</param>
    auto DrawBezier(const Pen& pen, core::Point pt1, core::Point pt2, core::Point pt3, core::Point pt4) -> void;

    /// <summary>Draws a sequence of connected cubic Bezier curves. / 繪製連續貝茲曲線序列。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="points">Bezier control points. / 控制點集合。</param>
    auto DrawBeziers(const Pen& pen, compat::span<const core::Point> points) -> void;

    /// <summary>Draws a smooth spline curve. / 繪製平滑曲線。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="points">Curve points. / 曲線控制點。</param>
    auto DrawCurve(const Pen& pen, compat::span<const core::Point> points) -> void;

    /// <summary>Draws the outline of a geometric path. / 描繪幾何路徑輪廓。</summary>
    /// <param name="pen">Stroke pen. / 描邊畫筆。</param>
    /// <param name="path">Source GraphicsPath. / 來源路徑。</param>
    auto DrawPath(const Pen& pen, const GraphicsPath& path) -> void;

    /// <summary>Fills the interior of a geometric path. / 填滿幾何路徑內部。</summary>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="path">Source GraphicsPath. / 來源路徑。</param>
    auto FillPath(const Brush& brush, const GraphicsPath& path) -> void;

    /// <summary>Fills the interior of a geometric path using a typed brush primitive. / 以指定畫刷型別填滿幾何路徑內部。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="brush">Fill brush. / 填色畫刷。</param>
    /// <param name="path">Source GraphicsPath. / 來源路徑。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto FillPath(const TBrush& brush, const GraphicsPath& path) -> void {
        FillPath(Brush(brush), path);
    }

    /// <summary>Draws a bitmap scaled to the destination rectangle. / 繪製點陣影像。</summary>
    /// <param name="image">Bitmap shared pointer. / 點陣影像共享指標。</param>
    /// <param name="destRect">Destination rectangle. / 目標矩形。</param>
    auto DrawImage(std::shared_ptr<Bitmap> image, const core::Rect& destRect) -> void;

    /// <summary>Draws a cropped source region of a bitmap into the destination rectangle. / 裁切並縮放繪製點陣影像。</summary>
    /// <param name="image">Bitmap shared pointer. / 點陣影像共享指標。</param>
    /// <param name="destRect">Destination rectangle. / 目標矩形。</param>
    /// <param name="srcRect">Source crop rectangle. / 來源裁切矩形。</param>
    auto DrawImage(std::shared_ptr<Bitmap> image, const core::Rect& destRect, const core::Rect& srcRect) -> void;

    /// <summary>Draws a bitmap at its native size at the specified origin. / 繪製原寸點陣影像。</summary>
    /// <param name="image">Bitmap shared pointer. / 點陣影像共享指標。</param>
    /// <param name="x">Destination X coordinate. / 目標 X 座標。</param>
    /// <param name="y">Destination Y coordinate. / 目標 Y 座標。</param>
    auto DrawImage(std::shared_ptr<Bitmap> image, float x, float y) -> void;

    /// <summary>Draws a bitmap into the specified position and dimensions. / 繪製指定大小點陣影像。</summary>
    /// <param name="image">Bitmap shared pointer. / 點陣影像共享指標。</param>
    /// <param name="x">Destination X. / 目標 X。</param>
    /// <param name="y">Destination Y. / 目標 Y。</param>
    /// <param name="width">Destination width. / 目標寬度。</param>
    /// <param name="height">Destination height. / 目標高度。</param>
    auto DrawImage(std::shared_ptr<Bitmap> image, float x, float y, float width, float height) -> void;

    /// <summary>Draws a bitmap unscaled at the specified origin. / 以原尺寸無縮放繪製影像。</summary>
    /// <param name="image">Bitmap shared pointer. / 點陣影像共享指標。</param>
    /// <param name="origin">Destination origin point. / 目標起點座標。</param>
    auto DrawImageUnscaled(std::shared_ptr<Bitmap> image, core::Point origin) -> void;

    /// <summary>Draws a text string at the specified origin. / 繪製字串文字。</summary>
    /// <param name="text">Text content view. / 文字內容。</param>
    /// <param name="font">Font descriptor. / 字型描述子。</param>
    /// <param name="brush">Text fill brush. / 文字畫刷。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    auto DrawString(compat::string_view text, const text::FontDescriptor& font, const Brush& brush, core::Point origin) -> void;

    /// <summary>Draws a text string at the specified origin using a typed brush primitive. / 以指定畫刷型別繪製字串文字。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="text">Text content view. / 文字內容。</param>
    /// <param name="font">Font descriptor. / 字型描述子。</param>
    /// <param name="brush">Text fill brush. / 文字畫刷。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto DrawString(const compat::string_view text, const text::FontDescriptor& font, const TBrush& brush, const core::Point origin) -> void {
        DrawString(text, font, Brush(brush), origin);
    }

    /// <summary>Draws a text string within the specified layout rectangle. / 在指定佈局矩形內繪製文字。</summary>
    /// <param name="text">Text content view. / 文字內容。</param>
    /// <param name="font">Font descriptor. / 字型描述子。</param>
    /// <param name="brush">Text fill brush. / 文字畫刷。</param>
    /// <param name="layoutRect">Layout bounding rectangle. / 佈局矩形。</param>
    auto DrawString(compat::string_view text, const text::FontDescriptor& font, const Brush& brush, const core::Rect& layoutRect) -> void;

    /// <summary>Draws a text string within the specified layout rectangle using a typed brush primitive. / 以指定畫刷型別於指定佈局矩形內繪製文字。</summary>
    /// <typeparam name="TBrush">SolidBrush, LinearGradientBrush, or TextureBrush. / 具體畫刷型別。</typeparam>
    /// <param name="text">Text content view. / 文字內容。</param>
    /// <param name="font">Font descriptor. / 字型描述子。</param>
    /// <param name="brush">Text fill brush. / 文字畫刷。</param>
    /// <param name="layoutRect">Layout bounding rectangle. / 佈局矩形。</param>
    template <typename TBrush, typename std::enable_if<
        std::is_same<TBrush, SolidBrush>::value ||
        std::is_same<TBrush, LinearGradientBrush>::value ||
        std::is_same<TBrush, TextureBrush>::value, std::int32_t>::type = 0>
    auto DrawString(const compat::string_view text, const text::FontDescriptor& font, const TBrush& brush, const core::Rect& layoutRect) -> void {
        DrawString(text, font, Brush(brush), layoutRect);
    }

    /// <summary>Measures the rendered bounding size of a text string. / 度量字串顯示尺寸。</summary>
    /// <param name="text">Text content view. / 文字內容。</param>
    /// <param name="font">Font descriptor. / 字型描述子。</param>
    /// <returns>Measured size. / 度量尺寸。</returns>
    COMPAT_NODISCARD auto MeasureString(compat::string_view text, const text::FontDescriptor& font) -> core::Size;

    /// <summary>Flushes and executes all pending render commands. / 提交並執行所有待渲染命令。</summary>
    auto Flush() -> void;

    /// <summary>
    /// RAII guard for canvas drawing state save/restore (StateScope).
    /// RAII 畫布繪圖狀態保護守衛 (StateScope)。
    /// </summary>
    class StateScope {
    public:
        /// <summary>
        /// Saves the graphics state upon construction.
        /// 建構時自動保存狀態。
        /// </summary>
        /// <param name="g">Target Graphics instance to guard. / 受保護的 Graphics 實例。</param>
        explicit StateScope(Graphics& g) : m_graphics(g), m_stateId(g.Save()) {}

        /// <summary>
        /// Restores the saved graphics state upon destruction.
        /// 解構時自動還原狀態。
        /// </summary>
        ~StateScope() { m_graphics.Restore(m_stateId); }

    private:
        // Referenced Graphics instance / 受保護的 Graphics 引用
        Graphics& m_graphics;
        // Saved state token / 保存之狀態代碼
        std::uint32_t m_stateId;
    };

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
