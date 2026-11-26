// filepath: examples/drawing_cardioid_example/CardioidForm.cpp
/**
 * @file CardioidForm.cpp
 * @brief Implements CardioidMath geometric curves and CardioidForm interactive rendering.
 *        實作 CardioidMath 幾何曲線演算法與 CardioidForm 互動式繪圖邏輯。
 */

#include "CardioidForm.hpp"
#include "compat/Compat.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Graphics.hpp"
#include <cmath>

namespace drawing_cardioid_example {

namespace {

// Pi mathematical constant / 圓周率數學常數
COMPAT_INLINE_VAR constexpr float PI = 3.14159265358979323846f;

} // namespace

// =============================================================================
// CardioidMath Pure Functional Geometry Algorithms / CardioidMath 純函數幾何演算法實作
// =============================================================================

auto CardioidMath::GenerateClassicalCardioid(
    const cppui::core::Point center,
    const float scale,
    const std::uint32_t samples) -> cppui::graphics::GraphicsPath {
    const std::uint32_t effectiveSamples = (samples < 3) ? 360U : samples;
    std::vector<cppui::core::Point> points;
    points.reserve(static_cast<std::size_t>(effectiveSamples) + 1U);

    for (std::uint32_t i = 0; i <= effectiveSamples; ++i) {
        const float theta = (2.0f * PI * static_cast<float>(i)) / static_cast<float>(effectiveSamples);
        // Classical cardioid parametric equations (epicycloid of two equal circles) / 古典心臟線參數方程 (蚶線，由兩等圓滾動軌跡衍生)
        const float x = center.x + scale * (2.0f * std::cos(theta) - std::cos(2.0f * theta));
        const float y = center.y - scale * (2.0f * std::sin(theta) - std::sin(2.0f * theta));
        points.push_back(cppui::core::Point(x, y));
    }

    cppui::graphics::GraphicsPath path;
    path.AddLines(points);
    path.CloseFigure();
    return path;
}

auto CardioidMath::GenerateHeartCurve(
    const cppui::core::Point center,
    const float scale,
    const std::uint32_t samples) -> cppui::graphics::GraphicsPath {
    const std::uint32_t effectiveSamples = (samples < 3) ? 360U : samples;
    std::vector<cppui::core::Point> points;
    points.reserve(static_cast<std::size_t>(effectiveSamples) + 1U);

    for (std::uint32_t i = 0; i <= effectiveSamples; ++i) {
        const float t = (2.0f * PI * static_cast<float>(i)) / static_cast<float>(effectiveSamples);
        // Classical parametric heart curve equation (Taubin / Heart formula) / 經典心形線參數方程式 (Taubin / Heart Formula)
        const float sinT = std::sin(t);
        const float x = center.x + scale * 16.0f * sinT * sinT * sinT;
        const float y = center.y - scale * (13.0f * std::cos(t) - 5.0f * std::cos(2.0f * t) -
                                            2.0f * std::cos(3.0f * t) - std::cos(4.0f * t));
        points.push_back(cppui::core::Point(x, y));
    }

    cppui::graphics::GraphicsPath path;
    path.AddLines(points);
    path.CloseFigure();
    return path;
}

// =============================================================================
// CardioidForm Window and Interactive Rendering / CardioidForm 視窗與繪圖互動實作
// =============================================================================

CardioidForm::CardioidForm() {
    namespace dsl = cppui::dsl;
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace graphics = cppui::graphics;
    namespace text = cppui::text;

    SetTitle("CPPUI - GDI+ Graphics Demo (Cardioid & Linear Gradient)");
    SetFormSize(1024, 680);

    // Create 600x520 offscreen drawing buffer / 建立 600x520 繪圖緩衝區
    m_bitmap = std::make_shared<graphics::Bitmap>(600, 520);

    // Create PictureBox configured with proportional Zoom scaling / 建立 PictureBox 並設置為等比例居中縮放 (Zoom)
    m_pictureBox = std::make_shared<controls::PictureBox>(m_bitmap);
    m_pictureBox->SetSizeMode(graphics::PictureBoxSizeMode::Zoom);

    // Perform initial artwork rasterization / 初始繪製藝術圖元
    RefreshArtwork();

    SetContent(
        dsl::Border(
            dsl::VStack({
                // Header banner / Header 橫幅
                dsl::Border(
                    dsl::VStack({
                        dsl::Label("CPPUI GDI+ 風格圖形繪圖範例 (Cardioid & Linear Gradient)")
                            .FontSize(20.0f)
                            .FontWeight(text::FontWeight::Bold)
                            .Foreground(core::Color(255, 255, 255, 255)),
                        dsl::Label("展示 GraphicsPath 幾何路徑生成、LinearGradientBrush 雙色漸層、Pen 描邊與 PictureBox 高清渲染")
                            .FontSize(13.0f)
                            .Foreground(core::Color(160, 185, 230, 255))
                            .Margin(0.0f, 6.0f, 0.0f, 0.0f)
                    })
                )
                .Background(core::Color(20, 24, 34, 255))
                .BorderBrush(core::Color(42, 50, 72, 255))
                .BorderThickness(0.0f, 0.0f, 0.0f, 1.0f)
                .Padding(24.0f, 16.0f),

                // Main workspace split horizontally: PictureBox preview on left, controls on right / 主工作區 (水平分割: 左側 PictureBox 展示，右側控制面板)
                dsl::HStack({
                    // Left: PictureBox canvas container / 左側: PictureBox 畫布容器
                    dsl::Border(m_pictureBox)
                        .Width(620.0f)
                        .Height(540.0f)
                        .Background(core::Color(12, 14, 20, 255))
                        .BorderBrush(core::Color(45, 55, 80, 255))
                        .BorderThickness(1.0f)
                        .CornerRadius(8.0f)
                        .Padding(10.0f),

                    // Right: Parameter control panel / 右側: 參數調校面板
                    dsl::Border(
                        dsl::VStack({
                            dsl::Label("幾何圖形與調色盤控制")
                                .FontSize(16.0f)
                                .FontWeight(text::FontWeight::SemiBold)
                                .Foreground(core::Color(230, 240, 255, 255)),

                            dsl::Label("選擇曲線模型 (Curve Type):")
                                .FontSize(13.0f)
                                .Foreground(core::Color(160, 175, 200, 255))
                                .Margin(0.0f, 6.0f, 0.0f, 2.0f),

                            dsl::HStack({
                                dsl::Button("古典心臟線")
                                    .Width(130.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(45, 115, 215, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_curveType = CurveType::ClassicalCardioid;
                                        RefreshArtwork();
                                    }),

                                dsl::Button("浪漫心形線")
                                    .Width(130.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(215, 60, 100, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_curveType = CurveType::RomanticHeart;
                                        RefreshArtwork();
                                    })
                            }).Spacing(10.0f),

                            dsl::Label("選擇漸層配色 (Color Palette):")
                                .FontSize(13.0f)
                                .Foreground(core::Color(160, 175, 200, 255))
                                .Margin(0.0f, 10.0f, 0.0f, 2.0f),

                            dsl::VStack({
                                dsl::Button("日落暮色 (Crimson -> RoyalBlue)")
                                    .Width(270.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(180, 50, 80, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_gradientScheme = GradientScheme::SunsetCrimson;
                                        RefreshArtwork();
                                    }),

                                dsl::Button("蔚藍海岸 (Cyan -> Deep Indigo)")
                                    .Width(270.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(30, 130, 190, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_gradientScheme = GradientScheme::OceanBreeze;
                                        RefreshArtwork();
                                    }),

                                dsl::Button("翡翠森林 (Mint -> Dark Green)")
                                    .Width(270.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(35, 140, 85, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_gradientScheme = GradientScheme::EmeraldForest;
                                        RefreshArtwork();
                                    })
                            }).Spacing(8.0f),

                            dsl::Label("線條外框樣式 (Stroke Width):")
                                .FontSize(13.0f)
                                .Foreground(core::Color(160, 175, 200, 255))
                                .Margin(0.0f, 10.0f, 0.0f, 2.0f),

                            dsl::HStack({
                                dsl::Button("纖細外框 (1.5px)")
                                    .Width(130.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(50, 60, 80, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_strokeWidth = 1.5f;
                                        RefreshArtwork();
                                    }),

                                dsl::Button("醒目厚框 (3.5px)")
                                    .Width(130.0f)
                                    .Height(34.0f)
                                    .Background(core::Color(50, 60, 80, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .OnClick([this]() -> void {
                                        m_strokeWidth = 3.5f;
                                        RefreshArtwork();
                                    })
                            }).Spacing(10.0f),

                            // Live status label / 狀態即時標籤
                            dsl::Label("")
                                .FontSize(12.0f)
                                .FontFamily("Consolas")
                                .Foreground(core::Color(140, 210, 160, 255))
                                .Margin(0.0f, 12.0f, 0.0f, 0.0f)
                                .BindText(m_infoText, [](const std::string& t) -> std::string {
                                    return t;
                                })
                        }).Spacing(6.0f)
                    )
                    .Background(core::Color(18, 22, 32, 255))
                    .BorderBrush(core::Color(40, 48, 68, 255))
                    .BorderThickness(1.0f)
                    .CornerRadius(8.0f)
                    .Padding(20.0f)
                })
                .Padding(20.0f)
                .Spacing(16.0f)
            })
        )
        .Background(core::Color(13, 15, 22, 255))
        .Get()
    );
}

auto CardioidForm::RefreshArtwork() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;

    if (!m_bitmap) {
        return;
    }

    // Create Graphics surface bound to bitmap / 建立排程畫布
    graphics::Graphics g = graphics::Graphics::FromImage(m_bitmap);

    // Clear canvas with dark slate backdrop / 清空背景為深色雅致底色
    g.Clear(core::Color(15, 18, 26, 255));

    // Generate geometric path for selected curve type / 依據選取型態生成幾何路徑
    graphics::GraphicsPath path;
    const core::Point center(300.0f, 260.0f);
    std::string curveName;

    if (m_curveType == CurveType::ClassicalCardioid) {
        path = CardioidMath::GenerateClassicalCardioid(center, 70.0f, 360);
        curveName = "古典心臟線 (Classical Cardioid)";
    } else {
        path = CardioidMath::GenerateHeartCurve(center, 12.0f, 360);
        curveName = "浪漫心形線 (Heart Curve)";
    }

    // Build top-to-bottom linear gradient brush from selected palette / 依據配色方案建立線性漸層畫刷 (從頂部漸變至底部)
    const core::Point gradStart(300.0f, 60.0f);
    const core::Point gradEnd(300.0f, 460.0f);
    core::Color c1{};
    core::Color c2{};
    std::string schemeName;

    switch (m_gradientScheme) {
    case GradientScheme::SunsetCrimson:
        c1 = core::Color(255, 75, 110, 255); // Crimson
        c2 = core::Color(40, 115, 235, 255); // RoyalBlue
        schemeName = "日落暮色 (Crimson -> RoyalBlue)";
        break;
    case GradientScheme::OceanBreeze:
        c1 = core::Color(0, 215, 255, 255);  // DeepSkyBlue / Cyan
        c2 = core::Color(75, 45, 195, 255);  // Indigo
        schemeName = "蔚藍海岸 (Cyan -> Indigo)";
        break;
    case GradientScheme::EmeraldForest:
        c1 = core::Color(60, 235, 145, 255); // SpringGreen / Mint
        c2 = core::Color(25, 95, 70, 255);   // DarkSlateGreen
        schemeName = "翡翠森林 (Mint -> DarkSlateGreen)";
        break;
    }

    const graphics::LinearGradientBrush brush(gradStart, gradEnd, c1, c2);

    // 1. Fill path with linear gradient / 1. 執行線性漸層路徑填色
    g.FillPath(brush, path);

    // 2. Stroke high-contrast glowing outline / 2. 執行高反差發光輪廓描邊
    const graphics::Pen pen(core::Color(255, 255, 255, 220), m_strokeWidth);
    g.DrawPath(pen, path);

    // 3. Flush rasterization into Bitmap buffer / 3. 提交光柵化至 Bitmap 記憶體緩衝區
    g.Flush();

    // Update live status info text / 更新資訊狀態文字
    m_infoText = "已生成：" + curveName + " | 漸層：" + schemeName;

    // Reassign to PictureBox to trigger layout and repaint / 重新指派至 PictureBox 觸發排版與重繪
    if (m_pictureBox) {
        m_pictureBox->SetImage(m_bitmap);
        m_pictureBox->InvalidateVisual();
    }
}

auto CardioidForm::OnLoad() -> void {
    Form::OnLoad();
    compat::println("[Lifecycle] CardioidForm::OnLoad() 觸發，心臟線繪圖已完成初始化！");
}

} // namespace drawing_cardioid_example
