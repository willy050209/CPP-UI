// filepath: examples/graphics_drawing_demo/DrawingDemoForm.cpp
/**
 * @file DrawingDemoForm.cpp
 * @brief Implements 2D graphics vector drawing, bitmap composition, and Grayscale filters.
 *        實作 2D 圖形向量繪製、點陣影像合成與灰階濾鏡轉換邏輯。
 */

#include "DrawingDemoForm.hpp"
#include "compat/Compat.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/graphics/Pen.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace graphics_drawing_demo {

auto DrawingDemoMath::CreateStarPath(
    const cppui::core::Point center,
    const float outerRadius,
    const float innerRadius,
    const std::uint32_t points) -> cppui::graphics::GraphicsPath {
    const std::uint32_t effectivePoints = (points < 3) ? 3U : points;

    cppui::graphics::GraphicsPath path;
    constexpr float pi = 3.14159265358979323846f;
    const float step = pi / static_cast<float>(effectivePoints);
    float angle = -pi / 2.0f;

    std::vector<cppui::core::Point> pts;
    pts.reserve(static_cast<std::size_t>(effectivePoints) * 2U);

    for (std::uint32_t i = 0; i < effectivePoints * 2U; ++i) {
        const float r = (i % 2U == 0U) ? outerRadius : innerRadius;
        const float x = center.x + r * std::cos(angle);
        const float y = center.y + r * std::sin(angle);
        pts.push_back(cppui::core::Point(x, y));
        angle += step;
    }

    path.AddLines(compat::span<const cppui::core::Point>(pts.data(), pts.size()));
    path.CloseFigure();
    return path;
}

auto DrawingDemoMath::CreateSampleBadge(const std::uint32_t size)
    -> std::shared_ptr<cppui::graphics::Bitmap> {
    const std::uint32_t effectiveSize = (size == 0U) ? 64U : size;

    auto bmp = std::make_shared<cppui::graphics::Bitmap>(effectiveSize, effectiveSize);
    cppui::graphics::Graphics g(bmp);
    g.Clear(cppui::core::Color(0, 0, 0, 0));

    const float s = static_cast<float>(effectiveSize);

    const cppui::graphics::LinearGradientBrush ringBrush(
        cppui::core::Point(0.0f, 0.0f),
        cppui::core::Point(s, s),
        cppui::core::Color(255, 60, 100, 255),
        cppui::core::Color(255, 180, 0, 255));
    g.FillEllipse(ringBrush, cppui::core::Rect(2.0f, 2.0f, s - 4.0f, s - 4.0f));

    const cppui::graphics::SolidBrush innerBrush(cppui::core::Color(35, 42, 58, 255));
    g.FillEllipse(innerBrush, cppui::core::Rect(s * 0.18f, s * 0.18f, s * 0.64f, s * 0.64f));

    const cppui::graphics::Pen whitePen(cppui::core::Color(255, 255, 255, 220), 2.0f);
    g.DrawEllipse(whitePen, cppui::core::Rect(s * 0.18f, s * 0.18f, s * 0.64f, s * 0.64f));

    const cppui::graphics::SolidBrush diamondBrush(cppui::core::Color(255, 215, 0, 255));
    const float mid = s * 0.5f;
    const float d = s * 0.18f;
    const std::vector<cppui::core::Point> diamond = {
        cppui::core::Point(mid, mid - d),
        cppui::core::Point(mid + d, mid),
        cppui::core::Point(mid, mid + d),
        cppui::core::Point(mid - d, mid)
    };
    g.FillPolygon(diamondBrush, compat::span<const cppui::core::Point>(diamond.data(), diamond.size()));

    g.Flush();
    return bmp;
}

DrawingDemoForm::DrawingDemoForm(const bool startGrayscale) {
    namespace dsl = cppui::dsl;
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace graphics = cppui::graphics;
    namespace text = cppui::text;

    SetTitle("CPPUI - 2D 圖形繪製與灰階濾鏡示範 (Graphics & ImageFilters)");
    SetFormSize(580, 520);

    RenderMasterScene();

    if (startGrayscale && m_originalBitmap) {
        m_currentBitmap = graphics::ImageFilters::ToGrayscale(
            *m_originalBitmap, graphics::GrayscaleMethod::BT601);
    }

    m_pictureBox = std::make_shared<controls::PictureBox>(m_currentBitmap);
    m_pictureBox->SetWidth(530.0f);
    m_pictureBox->SetHeight(330.0f);
    m_pictureBox->SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
    m_pictureBox->SetBackground(core::Color(20, 24, 32, 255));

    m_statusLabel = std::make_shared<controls::Label>(
        startGrayscale ? "當前狀態：已套用 ITU-R BT.601 標準灰階" : "當前狀態：原始 32-bit ARGB 彩色畫布");
    m_statusLabel->SetFontSize(13.0f);
    m_statusLabel->SetForeground(
        startGrayscale ? core::Color(255, 200, 80, 255) : core::Color(80, 200, 255, 255));

    SetContent(
        dsl::VStack({
            dsl::Label("2D 圖形函數、圖片繪製與灰階濾鏡")
                .FontSize(18.0f)
                .FontWeight(text::FontWeight::Bold)
                .Foreground(core::Colors::White),

            dsl::Label("示範 Graphics 幾何圖元、自訂路徑、漸層畫刷、DrawImage 與 ImageFilters 灰階轉換")
                .FontSize(12.0f)
                .Foreground(core::Color(160, 165, 175, 255)),

            dsl::Border(
                dsl::UIBuilder<controls::PictureBox>(m_pictureBox)
            )
            .BorderBrush(core::Color(50, 58, 72, 255))
            .BorderThickness(1.0f)
            .CornerRadius(6.0f)
            .Margin(0.0f, 6.0f, 0.0f, 4.0f),

            dsl::UIBuilder<controls::Label>(m_statusLabel)
                .Margin(0.0f, 2.0f, 0.0f, 6.0f),

            dsl::HStack({
                dsl::Button("彩色原圖 (Reset)")
                    .Width(125.0f)
                    .Height(34.0f)
                    .Background(core::Color(45, 120, 220, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(4.0f)
                    .OnClick([this]() -> void {
                        ResetOriginal();
                    }),

                dsl::Button("BT.601 灰階")
                    .Width(115.0f)
                    .Height(34.0f)
                    .Background(core::Color(60, 70, 85, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(4.0f)
                    .OnClick([this]() -> void {
                        ApplyGrayscale(graphics::GrayscaleMethod::BT601, "ITU-R BT.601 標準灰階");
                    }),

                dsl::Button("BT.709 灰階")
                    .Width(115.0f)
                    .Height(34.0f)
                    .Background(core::Color(60, 70, 85, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(4.0f)
                    .OnClick([this]() -> void {
                        ApplyGrayscale(graphics::GrayscaleMethod::BT709, "ITU-R BT.709 高清灰階");
                    }),

                dsl::Button("平均值灰階")
                    .Width(115.0f)
                    .Height(34.0f)
                    .Background(core::Color(60, 70, 85, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(4.0f)
                    .OnClick([this]() -> void {
                        ApplyGrayscale(graphics::GrayscaleMethod::Average, "RGB 算術平均灰階");
                    })
            }).Spacing(8.0f)
        })
        .Padding(core::Thickness(20.0f))
        .Spacing(4.0f)
    );
}

auto DrawingDemoForm::RenderMasterScene() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;

    constexpr std::uint32_t canvasW = 530U;
    constexpr std::uint32_t canvasH = 330U;

    m_originalBitmap = std::make_shared<graphics::Bitmap>(canvasW, canvasH);
    graphics::Graphics g(m_originalBitmap);

    // 1. Dark canvas background / 1. 深色畫布背景
    g.Clear(core::Color(26, 30, 40, 255));

    // 2. Gradient header banner (LinearGradientBrush + FillRectangle + DrawRectangle) / 2. 漸層標題橫幅
    const graphics::LinearGradientBrush headerBrush(
        core::Point(15.0f, 12.0f),
        core::Point(515.0f, 58.0f),
        core::Color(30, 80, 180, 255),
        core::Color(140, 40, 160, 255));
    g.FillRectangle(headerBrush, 15.0f, 12.0f, 500.0f, 46.0f);
    g.DrawRectangle(graphics::Pen(core::Color(100, 180, 255, 200), 1.5f), 15.0f, 12.0f, 500.0f, 46.0f);

    // 3. First row primitives: rectangle, rounded rectangle, gradient ellipse, pie, and arc / 3. 第一排幾何圖元
    g.DrawRectangle(graphics::Pen(core::Color(0, 200, 255, 255), 2.0f), 20.0f, 74.0f, 85.0f, 60.0f);

    const graphics::SolidBrush orangeBrush(core::Color(255, 120, 50, 255));
    g.FillRoundedRectangle(orangeBrush, core::Rect(125.0f, 74.0f, 90.0f, 60.0f), 8.0f);
    g.DrawRoundedRectangle(graphics::Pen(core::Colors::White, 1.5f), core::Rect(125.0f, 74.0f, 90.0f, 60.0f), 8.0f);

    const graphics::LinearGradientBrush ellipseBrush(
        core::Point(235.0f, 74.0f),
        core::Point(335.0f, 134.0f),
        core::Color(255, 220, 50, 255),
        core::Color(220, 60, 80, 255));
    g.FillEllipse(ellipseBrush, 235.0f, 74.0f, 95.0f, 60.0f);

    const graphics::SolidBrush pieBrush(core::Color(160, 90, 240, 255));
    g.FillPie(pieBrush, core::Rect(350.0f, 74.0f, 75.0f, 60.0f), 30.0f, 260.0f);
    g.DrawArc(graphics::Pen(core::Color(80, 230, 160, 255), 2.5f), core::Rect(445.0f, 74.0f, 65.0f, 60.0f), 45.0f, 270.0f);

    // Divider line / 分隔線 (DrawLine)
    g.DrawLine(graphics::Pen(core::Color(60, 70, 90, 255), 1.0f), 15.0f, 150.0f, 515.0f, 150.0f);

    // 4. Second row advanced geometry: Bezier curve, star GraphicsPath, and scaled bitmap badges / 4. 第二排進階幾何
    const graphics::Pen bezierPen(core::Color(255, 90, 160, 255), 3.0f);
    g.DrawBezier(
        bezierPen,
        core::Point(20.0f, 240.0f),
        core::Point(65.0f, 165.0f),
        core::Point(115.0f, 305.0f),
        core::Point(165.0f, 225.0f));

    const auto starPath = DrawingDemoMath::CreateStarPath(core::Point(245.0f, 235.0f), 46.0f, 20.0f, 5U);
    const graphics::SolidBrush starBrush(core::Color(255, 215, 0, 255));
    g.FillPath(starBrush, starPath);
    g.DrawPath(graphics::Pen(core::Color(255, 140, 0, 255), 2.0f), starPath);

    // Draw dynamically generated badge at native and scaled sizes / 繪製動態生成的徽章影像 (DrawImage)
    const auto badge = DrawingDemoMath::CreateSampleBadge(80U);
    g.DrawImage(badge, core::Rect(330.0f, 195.0f, 80.0f, 80.0f));
    g.DrawImage(badge, core::Rect(435.0f, 210.0f, 54.0f, 54.0f));

    // Bottom accent line / 底部裝飾線
    g.DrawLine(graphics::Pen(core::Color(100, 200, 255, 160), 2.0f), 15.0f, 310.0f, 515.0f, 310.0f);

    g.Flush();
    m_currentBitmap = m_originalBitmap->Clone();
}

auto DrawingDemoForm::ApplyGrayscale(
    const cppui::graphics::GrayscaleMethod method,
    const compat::string_view description) -> void {
    if (!m_originalBitmap) {
        return;
    }

    m_currentBitmap = cppui::graphics::ImageFilters::ToGrayscale(*m_originalBitmap, method);
    m_pictureBox->SetImage(m_currentBitmap);
    m_statusLabel->SetText(compat::format("當前狀態：已套用 {}", description));
    m_statusLabel->SetForeground(cppui::core::Color(255, 200, 80, 255));
}

auto DrawingDemoForm::ResetOriginal() -> void {
    if (!m_originalBitmap) {
        return;
    }

    m_currentBitmap = m_originalBitmap->Clone();
    m_pictureBox->SetImage(m_currentBitmap);
    m_statusLabel->SetText("當前狀態：原始 32-bit ARGB 彩色畫布");
    m_statusLabel->SetForeground(cppui::core::Color(80, 200, 255, 255));
}

} // namespace graphics_drawing_demo
