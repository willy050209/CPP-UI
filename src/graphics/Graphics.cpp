// filepath: src/graphics/Graphics.cpp
/**
 * @file Graphics.cpp
 * @brief Implementation of the GDI+-style Graphics scheduler using Pimpl compilation firewall.
 *        GDI+ 風格統一繪圖排程與畫布控制中樞類別實作，具備現代 Pimpl 編譯防火牆。
 */

#include "ui/graphics/Graphics.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cppui {
namespace graphics {

namespace {

// Mathematical constant pi / 圓周率常數
constexpr float PI = 3.14159265358979323846f;

/// <summary>
/// Extracts a representative color from a Brush for display-list drawing commands.
/// 從畫刷擷取代表性色彩供 DisplayList 繪圖指令使用。
/// </summary>
/// <param name="brush">Source brush reference. / 來源畫刷引用。</param>
/// <returns>Representative Color value. / 代表性色彩值。</returns>
auto GetBrushColor(const Brush& brush) noexcept -> core::Color {
    return brush.GetRepresentativeColor();
}

/// <summary>
/// Software render target adapter writing directly into a Bitmap buffer.
/// 直接寫入 Bitmap 像素緩衝區之軟體渲染目標配接器。
/// </summary>
class SoftwareBitmapTarget : public rendering::IRenderTarget {
public:
    /// <summary>
    /// Constructs a software target referencing the specified Bitmap.
    /// 以指定 Bitmap 建構軟體渲染目標。
    /// </summary>
    /// <param name="bmp">Target mutable Bitmap reference. / 目標可變 Bitmap 引用。</param>
    explicit SoftwareBitmapTarget(Bitmap& bmp) : m_bmp(bmp) {}

    /// <summary>Gets target width in pixels. / 取得目標寬度。</summary>
    /// <returns>Width in pixels. / 寬度像素。</returns>
    auto GetWidth() const noexcept -> std::uint32_t override { return m_bmp.GetWidth(); }

    /// <summary>Gets target height in pixels. / 取得目標高度。</summary>
    /// <returns>Height in pixels. / 高度像素。</returns>
    auto GetHeight() const noexcept -> std::uint32_t override { return m_bmp.GetHeight(); }

    /// <summary>Clears target with the specified color. / 以指定色彩清除目標。</summary>
    /// <param name="color">Clear color. / 清除色彩。</param>
    auto Clear(const core::Color color) -> void override {
        m_bmp.Clear(color);
    }

    /// <summary>Fills a clamped axis-aligned rectangle with a solid color. / 以純色填滿裁切後之軸對齊矩形。</summary>
    /// <param name="rect">Target rectangle. / 目標矩形。</param>
    /// <param name="color">Fill color. / 填滿色彩。</param>
    auto FillRect(const core::Rect& rect, const core::Color color) -> void override {
        const std::uint32_t stride = m_bmp.GetWidth();
        std::uint32_t* const pixels = m_bmp.GetPixelSpanMut().data();
        const std::uint32_t val = color.ToArgb();

        const std::int32_t x0 = (std::max)(std::int32_t{0}, static_cast<std::int32_t>(rect.Left()));
        const std::int32_t y0 = (std::max)(std::int32_t{0}, static_cast<std::int32_t>(rect.Top()));
        const std::int32_t x1 = (std::min)(static_cast<std::int32_t>(m_bmp.GetWidth()), static_cast<std::int32_t>(rect.Right()));
        const std::int32_t y1 = (std::min)(static_cast<std::int32_t>(m_bmp.GetHeight()), static_cast<std::int32_t>(rect.Bottom()));

        for (std::int32_t y = y0; y < y1; ++y) {
            for (std::int32_t x = x0; x < x1; ++x) {
                pixels[static_cast<std::size_t>(y) * stride + x] = val;
            }
        }
    }

    /// <summary>Gets raw mutable pixel buffer pointer. / 取得可變像素緩衝區指標。</summary>
    /// <returns>Pointer to 32-bit ARGB pixels. / 32 位元 ARGB 像素指標。</returns>
    auto GetPixelBuffer() noexcept -> std::uint32_t* override {
        return m_bmp.GetPixelSpanMut().data();
    }

    /// <summary>Gets underlying Skia canvas if available (none for software target). / 取得 SkCanvas 指標 (軟體目標傳回 nullptr)。</summary>
    /// <returns>Always nullptr. / 永遠傳回 nullptr。</returns>
    auto GetSkCanvas() noexcept -> void* override {
        return nullptr;
    }

private:
    // Referenced target Bitmap / 目標點陣圖引用
    Bitmap& m_bmp;
};

/// <summary>
/// Internal canvas transform, clip, and quality state snapshot.
/// 內部畫布變換、剪裁與品質狀態快照。
/// </summary>
struct InternalState {
    // Translation X / X 軸平移
    float tx{ 0.0f };
    // Translation Y / Y 軸平移
    float ty{ 0.0f };
    // Scale X / X 軸縮放
    float sx{ 1.0f };
    // Scale Y / Y 軸縮放
    float sy{ 1.0f };
    // Rotation in degrees / 旋轉角度 (度)
    float rot{ 0.0f };
    // Active clip rectangle / 有效剪裁矩形
    core::Rect clipRect;
    // Anti-aliasing mode / 平滑模式
    SmoothingMode smoothing{ SmoothingMode::Default };
    // Interpolation mode / 插值模式
    InterpolationMode interpolation{ InterpolationMode::Default };
};

/// <summary>
/// Populates a reusable pie-slice GraphicsPath from a bounding rectangle and arc angles.
/// 依據外接矩形與起訖角度填充可複用之閉合扇形路徑。
/// </summary>
/// <param name="path">Target reusable GraphicsPath. / 目標可複用路徑。</param>
/// <param name="rect">Bounding rectangle. / 外接矩形。</param>
/// <param name="startAngle">Start angle in degrees. / 起始角度。</param>
/// <param name="sweepAngle">Sweep angle in degrees. / 掃掠角度。</param>
auto FillPiePath(GraphicsPath& path, const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    path.Reset();
    path.SetFillMode(FillMode::Alternate);
    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float startRad = startAngle * PI / 180.0f;
    path.AddLine(
        core::Point(cx, cy),
        core::Point(cx + rect.width * 0.5f * std::cos(startRad), cy + rect.height * 0.5f * std::sin(startRad))
    );
    path.AddArc(rect, startAngle, sweepAngle);
    path.CloseFigure();
}

/// <summary>
/// Checks whether the active canvas transform requires cloning/transforming path coordinates.
/// 檢查目前畫布變換是否為非單位變換。
/// </summary>
/// <param name="state">Current canvas internal state. / 當前畫布內部狀態。</param>
/// <returns>True when translation or non-unit scaling is active. / 若存在平移或非單位縮放則傳回 true。</returns>
COMPAT_NODISCARD auto HasPathTransform(const InternalState& state) noexcept -> bool {
    return state.tx != 0.0f || state.ty != 0.0f || state.sx != 1.0f || state.sy != 1.0f;
}

/// <summary>
/// Copies source path primitives into a reusable scratch path and applies the active scale/translation transform.
/// 將來源路徑圖元複製至可複用暫存路徑並套用縮放與平移變換。
/// </summary>
/// <param name="source">Source path. / 來源路徑。</param>
/// <param name="scratch">Reusable destination path. / 可複用目標暫存路徑。</param>
/// <param name="state">Current canvas internal state. / 當前畫布內部狀態。</param>
/// <returns>Reference to the transformed path. / 變換後路徑參考。</returns>
auto ResolveTransformedPath(
    const GraphicsPath& source,
    GraphicsPath& scratch,
    const InternalState& state
) -> const GraphicsPath& {
    if (!HasPathTransform(state)) {
        return source;
    }
    scratch.Reset();
    scratch.SetFillMode(source.GetFillMode());
    scratch.AddPath(source, false);
    scratch.Transform(state.sx, 0.0f, 0.0f, state.sy, state.tx, state.ty);
    return scratch;
}

} // anonymous namespace

/// <summary>
/// Private implementation state for Graphics.
/// Graphics 類別之私有實作狀態。
/// </summary>
struct Graphics::Impl final {
    // Non-owning active DrawingContext pointer / 作用中 DrawingContext 非擁有指標
    rendering::DrawingContext* dc{ nullptr };
    // Optional offline Bitmap target / 離線渲染目標點陣圖
    std::shared_ptr<Bitmap> image;
    // Owned DisplayList for offline bitmap mode / 離線模式自有 DisplayList
    std::unique_ptr<rendering::DisplayList> ownedList;
    // Owned DrawingContext for offline bitmap mode / 離線模式自有 DrawingContext
    std::unique_ptr<rendering::DrawingContext> ownedDC;
    // Current active state / 當前作用中畫布狀態
    InternalState currentState;
    // Saved state stack / 已保存之狀態堆疊
    std::vector<std::pair<std::uint32_t, InternalState>> stateStack;
    // Monotonic state identifier counter / 單調遞增狀態識別計數器
    std::uint32_t nextStateId{ 1 };
    // Reusable scratch paths avoiding per-call pool slot leaks / 可複用暫存路徑避免每次呼叫洩漏資源池槽位
    GraphicsPath scratchPath;
    GraphicsPath transformedPath;

    ~Impl() noexcept {
        scratchPath.Release();
        transformedPath.Release();
    }

    /// <summary>
    /// Transforms a 2D point by the current scale, rotation, and translation.
    /// 依目前縮放、旋轉與平移矩陣變換二維座標點。
    /// </summary>
    /// <param name="p">Input point. / 輸入點。</param>
    /// <returns>Transformed point. / 變換後座標點。</returns>
    auto TransformPoint(const core::Point p) const -> core::Point {
        const float sx = p.x * currentState.sx;
        const float sy = p.y * currentState.sy;
        if (currentState.rot != 0.0f) {
            const float rad = currentState.rot * PI / 180.0f;
            const float cosA = std::cos(rad);
            const float sinA = std::sin(rad);
            const float rx = sx * cosA - sy * sinA;
            const float ry = sx * sinA + sy * cosA;
            return core::Point(rx + currentState.tx, ry + currentState.ty);
        }
        return core::Point(sx + currentState.tx, sy + currentState.ty);
    }

    /// <summary>
    /// Transforms a rectangle by the current origin transform and scale factors.
    /// 依目前原點變換與縮放比例變換矩形區域。
    /// </summary>
    /// <param name="r">Input rectangle. / 輸入矩形。</param>
    /// <returns>Transformed rectangle. / 變換後矩形。</returns>
    auto TransformRect(const core::Rect& r) const -> core::Rect {
        const core::Point p = TransformPoint(core::Point(r.x, r.y));
        return core::Rect(p.x, p.y, r.width * currentState.sx, r.height * currentState.sy);
    }

    /// <summary>
    /// Renders recorded offline DisplayList commands onto the target Bitmap and clears the list.
    /// 將離線 DisplayList 繪圖指令渲染至目標 Bitmap 並清空指令清單。
    /// </summary>
    auto Flush() -> void {
        if (image && ownedList && ownedList->GetOpCount() > 0) {
            rendering::DisplayListRenderer renderer;
            SoftwareBitmapTarget target(*image);
            renderer.Render(*ownedList, &target);
            ownedList->Clear();
        }
    }
};

auto Graphics::FromDrawingContext(rendering::DrawingContext& dc) -> Graphics {
    return Graphics(dc);
}

auto Graphics::FromImage(std::shared_ptr<Bitmap> image) -> Graphics {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (!image) {
        throw std::invalid_argument("Target image cannot be null.");
    }
    return Graphics(std::move(image));
}

Graphics::Graphics(rendering::DrawingContext& dc)
    : m_impl(std::make_unique<Impl>()) {
    m_impl->dc = &dc;
    m_impl->currentState.clipRect = core::Rect(0.0f, 0.0f, 100000.0f, 100000.0f);
}

Graphics::Graphics(std::shared_ptr<Bitmap> image)
    : m_impl(std::make_unique<Impl>()) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (!image) {
        throw std::invalid_argument("Target image cannot be null.");
    }
    m_impl->image = std::move(image);
    m_impl->ownedList = std::make_unique<rendering::DisplayList>();
    m_impl->ownedDC   = std::make_unique<rendering::DrawingContext>(*m_impl->ownedList);
    m_impl->dc        = m_impl->ownedDC.get();
    m_impl->currentState.clipRect = core::Rect(
        0.0f,
        0.0f,
        static_cast<float>(m_impl->image->GetWidth()),
        static_cast<float>(m_impl->image->GetHeight())
    );
}

Graphics::Graphics(Graphics&& other) noexcept = default;

auto Graphics::operator=(Graphics&& other) noexcept -> Graphics& {
    if (this != &other) {
        Flush();
        m_impl = std::move(other.m_impl);
    }
    return *this;
}

Graphics::~Graphics() {
    Flush();
}

auto Graphics::Save() -> std::uint32_t {
    if (!m_impl) {
        return 0;
    }
    const std::uint32_t id = m_impl->nextStateId++;
    m_impl->stateStack.emplace_back(id, m_impl->currentState);
    return id;
}

auto Graphics::Restore(const std::uint32_t stateId) -> void {
    if (!m_impl) {
        return;
    }
    while (!m_impl->stateStack.empty()) {
        const auto top = m_impl->stateStack.back();
        m_impl->stateStack.pop_back();
        if (top.first == stateId) {
            m_impl->currentState = top.second;
            break;
        }
    }
}

auto Graphics::TranslateTransform(const float dx, const float dy) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.tx += dx;
    m_impl->currentState.ty += dy;
}

auto Graphics::ScaleTransform(const float sx, const float sy) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.sx *= sx;
    m_impl->currentState.sy *= sy;
}

auto Graphics::RotateTransform(const float angleDegrees) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.rot += angleDegrees;
}

auto Graphics::ResetTransform() -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.tx = 0.0f;
    m_impl->currentState.ty = 0.0f;
    m_impl->currentState.sx = 1.0f;
    m_impl->currentState.sy = 1.0f;
    m_impl->currentState.rot = 0.0f;
}

auto Graphics::SetClip(const core::Rect& rect) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.clipRect = m_impl->TransformRect(rect);
    if (m_impl->dc) {
        m_impl->dc->PushClip(m_impl->currentState.clipRect);
    }
}

auto Graphics::SetClip(const GraphicsPath& path) -> void {
    SetClip(path.GetBounds());
}

auto Graphics::ResetClip() -> void {
    if (!m_impl) {
        return;
    }
    if (m_impl->image) {
        m_impl->currentState.clipRect = core::Rect(
            0.0f,
            0.0f,
            static_cast<float>(m_impl->image->GetWidth()),
            static_cast<float>(m_impl->image->GetHeight())
        );
    } else {
        m_impl->currentState.clipRect = core::Rect(0.0f, 0.0f, 100000.0f, 100000.0f);
    }
    if (m_impl->dc) {
        m_impl->dc->PopClip();
    }
}

auto Graphics::GetClipBounds() const -> core::Rect {
    return m_impl ? m_impl->currentState.clipRect : core::Rect{};
}

auto Graphics::SetSmoothingMode(const SmoothingMode mode) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.smoothing = mode;
}

auto Graphics::GetSmoothingMode() const -> SmoothingMode {
    return m_impl ? m_impl->currentState.smoothing : SmoothingMode::Default;
}

auto Graphics::SetInterpolationMode(const InterpolationMode mode) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->currentState.interpolation = mode;
}

auto Graphics::GetInterpolationMode() const -> InterpolationMode {
    return m_impl ? m_impl->currentState.interpolation : InterpolationMode::Default;
}

auto Graphics::Clear(const core::Color color) -> void {
    if (!m_impl || !m_impl->dc) {
        return;
    }
    m_impl->dc->DrawRectangle(m_impl->currentState.clipRect, color);
}

auto Graphics::DrawLine(const Pen& pen, const core::Point pt1, const core::Point pt2) -> void {
    if (!m_impl || !m_impl->dc) {
        return;
    }
    m_impl->dc->DrawLine(m_impl->TransformPoint(pt1), m_impl->TransformPoint(pt2), pen.GetColor(), pen.GetWidth());
}

auto Graphics::DrawLine(const Pen& pen, const float x1, const float y1, const float x2, const float y2) -> void {
    DrawLine(pen, core::Point(x1, y1), core::Point(x2, y2));
}

auto Graphics::DrawLines(const Pen& pen, const compat::span<const core::Point> points) -> void {
    if (points.size() < 2) {
        return;
    }
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        DrawLine(pen, points[i], points[i + 1]);
    }
}

auto Graphics::DrawRectangle(const Pen& pen, const core::Rect& rect) -> void {
    if (rect.IsEmpty() || !m_impl || !m_impl->dc) {
        return;
    }
    const core::Point p1(rect.Left(), rect.Top());
    const core::Point p2(rect.Right(), rect.Top());
    const core::Point p3(rect.Right(), rect.Bottom());
    const core::Point p4(rect.Left(), rect.Bottom());

    DrawLine(pen, p1, p2);
    DrawLine(pen, p2, p3);
    DrawLine(pen, p3, p4);
    DrawLine(pen, p4, p1);
}

auto Graphics::DrawRectangle(const Pen& pen, const float x, const float y, const float width, const float height) -> void {
    DrawRectangle(pen, core::Rect(x, y, width, height));
}

auto Graphics::DrawRectangles(const Pen& pen, const compat::span<const core::Rect> rects) -> void {
    compat::ranges::for_each(rects, [&](const core::Rect& r) -> void {
        DrawRectangle(pen, r);
    });
}

auto Graphics::FillRectangle(const Brush& brush, const core::Rect& rect) -> void {
    if (rect.IsEmpty() || !m_impl || !m_impl->dc) {
        return;
    }
    m_impl->dc->DrawRectangle(m_impl->TransformRect(rect), GetBrushColor(brush));
}

auto Graphics::FillRectangle(const Brush& brush, const float x, const float y, const float width, const float height) -> void {
    FillRectangle(brush, core::Rect(x, y, width, height));
}

auto Graphics::FillRectangles(const Brush& brush, const compat::span<const core::Rect> rects) -> void {
    compat::ranges::for_each(rects, [&](const core::Rect& r) -> void {
        FillRectangle(brush, r);
    });
}

auto Graphics::DrawRoundedRectangle(const Pen& pen, const core::Rect& rect, const float radius) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    m_impl->scratchPath.AddRoundedRectangle(rect, radius);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::FillRoundedRectangle(const Brush& brush, const core::Rect& rect, const float radius) -> void {
    if (!m_impl || !m_impl->dc || rect.IsEmpty()) {
        return;
    }
    m_impl->dc->DrawRoundedRectangle(m_impl->TransformRect(rect), radius, GetBrushColor(brush));
}

auto Graphics::DrawEllipse(const Pen& pen, const core::Rect& rect) -> void {
    if (!m_impl || !m_impl->dc || rect.IsEmpty()) {
        return;
    }
    m_impl->dc->DrawEllipse(m_impl->TransformRect(rect), pen.GetColor(), pen.GetWidth());
}

auto Graphics::DrawEllipse(const Pen& pen, const float x, const float y, const float width, const float height) -> void {
    DrawEllipse(pen, core::Rect(x, y, width, height));
}

auto Graphics::FillEllipse(const Brush& brush, const core::Rect& rect) -> void {
    if (!m_impl || !m_impl->dc || rect.IsEmpty()) {
        return;
    }
    m_impl->dc->FillEllipse(m_impl->TransformRect(rect), GetBrushColor(brush));
}

auto Graphics::FillEllipse(const Brush& brush, const float x, const float y, const float width, const float height) -> void {
    FillEllipse(brush, core::Rect(x, y, width, height));
}

auto Graphics::DrawArc(const Pen& pen, const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    m_impl->scratchPath.AddArc(rect, startAngle, sweepAngle);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::DrawPie(const Pen& pen, const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    if (!m_impl) {
        return;
    }
    FillPiePath(m_impl->scratchPath, rect, startAngle, sweepAngle);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::FillPie(const Brush& brush, const core::Rect& rect, const float startAngle, const float sweepAngle) -> void {
    if (!m_impl) {
        return;
    }
    FillPiePath(m_impl->scratchPath, rect, startAngle, sweepAngle);
    FillPath(brush, m_impl->scratchPath);
}

auto Graphics::DrawPolygon(const Pen& pen, const compat::span<const core::Point> points) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    m_impl->scratchPath.AddPolygon(points);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::FillPolygon(const Brush& brush, const compat::span<const core::Point> points, const FillMode fillMode) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(fillMode);
    m_impl->scratchPath.AddPolygon(points);
    FillPath(brush, m_impl->scratchPath);
}

auto Graphics::DrawBezier(
    const Pen& pen,
    const core::Point pt1,
    const core::Point pt2,
    const core::Point pt3,
    const core::Point pt4
) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    m_impl->scratchPath.AddBezier(pt1, pt2, pt3, pt4);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::DrawBeziers(const Pen& pen, const compat::span<const core::Point> points) -> void {
    if (!m_impl || points.size() < 4) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    for (std::size_t i = 0; i + 3 < points.size(); i += 3) {
        m_impl->scratchPath.AddBezier(points[i], points[i + 1], points[i + 2], points[i + 3]);
    }
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::DrawCurve(const Pen& pen, const compat::span<const core::Point> points) -> void {
    if (!m_impl) {
        return;
    }
    m_impl->scratchPath.Reset();
    m_impl->scratchPath.SetFillMode(FillMode::Alternate);
    m_impl->scratchPath.AddCurve(points);
    DrawPath(pen, m_impl->scratchPath);
}

auto Graphics::DrawPath(const Pen& pen, const GraphicsPath& path) -> void {
    if (!m_impl || !m_impl->dc) {
        return;
    }
    const GraphicsPath& activePath = ResolveTransformedPath(path, m_impl->transformedPath, m_impl->currentState);
    m_impl->dc->DrawPath(&activePath, pen.GetColor(), pen.GetWidth());
}

auto Graphics::FillPath(const Brush& brush, const GraphicsPath& path) -> void {
    if (!m_impl || !m_impl->dc) {
        return;
    }
    const GraphicsPath& activePath = ResolveTransformedPath(path, m_impl->transformedPath, m_impl->currentState);
    m_impl->dc->FillPath(&activePath, &brush, GetBrushColor(brush), static_cast<std::uint8_t>(path.GetFillMode()));
}

auto Graphics::DrawImage(std::shared_ptr<Bitmap> image, const core::Rect& destRect) -> void {
    if (!image) {
        return;
    }
    const core::Rect srcRect(0.0f, 0.0f, static_cast<float>(image->GetWidth()), static_cast<float>(image->GetHeight()));
    DrawImage(std::move(image), destRect, srcRect);
}

auto Graphics::DrawImage(std::shared_ptr<Bitmap> image, const core::Rect& destRect, const core::Rect& srcRect) -> void {
    if (!image || !m_impl || !m_impl->dc) {
        return;
    }
    m_impl->dc->DrawImage(image.get(), m_impl->TransformRect(destRect), srcRect);
}

auto Graphics::DrawImage(std::shared_ptr<Bitmap> image, const float x, const float y) -> void {
    if (!image) {
        return;
    }
    const float w = static_cast<float>(image->GetWidth());
    const float h = static_cast<float>(image->GetHeight());
    DrawImage(std::move(image), core::Rect(x, y, w, h));
}

auto Graphics::DrawImage(
    std::shared_ptr<Bitmap> image,
    const float x,
    const float y,
    const float width,
    const float height
) -> void {
    DrawImage(std::move(image), core::Rect(x, y, width, height));
}

auto Graphics::DrawImageUnscaled(std::shared_ptr<Bitmap> image, const core::Point origin) -> void {
    DrawImage(std::move(image), origin.x, origin.y);
}

auto Graphics::DrawString(
    const compat::string_view text,
    const text::FontDescriptor& font,
    const Brush& brush,
    const core::Point origin
) -> void {
    if (!m_impl || !m_impl->dc || text.empty()) {
        return;
    }
    m_impl->dc->DrawText(text, m_impl->TransformPoint(origin), font, GetBrushColor(brush));
}

auto Graphics::DrawString(
    const compat::string_view text,
    const text::FontDescriptor& font,
    const Brush& brush,
    const core::Rect& layoutRect
) -> void {
    DrawString(text, font, brush, core::Point(layoutRect.x, layoutRect.y));
}

auto Graphics::MeasureString(const compat::string_view text, const text::FontDescriptor& font) -> core::Size {
    return text::TextLayoutEngine::Get().MeasureText(text, font, 10000.0f);
}

auto Graphics::Flush() -> void {
    if (m_impl) {
        m_impl->Flush();
    }
}

} // namespace graphics
} // namespace cppui
