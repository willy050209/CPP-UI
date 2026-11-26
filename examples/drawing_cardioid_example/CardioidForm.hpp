// filepath: examples/drawing_cardioid_example/CardioidForm.hpp
/**
 * @file CardioidForm.hpp
 * @brief Declares CardioidForm demonstrating GDI+ style Graphics, GraphicsPath,
 *        LinearGradientBrush, Pen, Bitmap, and PictureBox integration.
 *        宣告 CardioidForm，示範 GDI+ 風格 Graphics、GraphicsPath、LinearGradientBrush、Pen、Bitmap 與 PictureBox 整合渲染。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/reactive/Signal.hpp"

namespace drawing_cardioid_example {

/// <summary>
/// Pure static math helper class for generating cardioid and heart geometric curves (SoC isolation).
/// 心臟線幾何曲線演算法純函數輔助類別 (SoC 純函數靜態隔離)。
/// </summary>
class CardioidMath {
public:
    /// <summary>
    /// Generates a classical cardioid geometric path.
    /// Parametric equations: x = cx + a * (2*cos(t) - cos(2*t)), y = cy - a * (2*sin(t) - sin(2*t)).
    /// 生成古典心臟線幾何路徑 (Classical Cardioid)。
    /// 參數方程：x = cx + a * (2*cos(t) - cos(2*t)), y = cy - a * (2*sin(t) - sin(2*t))。
    /// </summary>
    /// <param name="center">Center anchor point of the cardioid. / 心臟線中心錨點。</param>
    /// <param name="scale">Uniform scale factor. / 縮放尺度係數。</param>
    /// <param name="samples">Number of sampled vertices (default 360). / 採樣頂點數量 (預設 360)。</param>
    /// <returns>Closed GraphicsPath instance. / 已閉合之 GraphicsPath 路徑實例。</returns>
    COMPAT_NODISCARD static auto GenerateClassicalCardioid(
        cppui::core::Point center,
        float scale,
        std::uint32_t samples = 360) -> cppui::graphics::GraphicsPath;

    /// <summary>
    /// Generates a parametric romantic heart curve path.
    /// Parametric equations: x = cx + a * 16*sin^3(t), y = cy - a * (13*cos(t) - 5*cos(2*t) - 2*cos(3*t) - cos(4*t)).
    /// 生成浪漫心形曲線幾何路徑 (Parametric Heart Curve)。
    /// 參數方程：x = cx + a * 16*sin^3(t), y = cy - a * (13*cos(t) - 5*cos(2*t) - 2*cos(3*t) - cos(4*t))。
    /// </summary>
    /// <param name="center">Geometric center point of the heart. / 心形幾何中心。</param>
    /// <param name="scale">Uniform scale factor. / 縮放尺度係數。</param>
    /// <param name="samples">Number of sampled vertices (default 360). / 採樣頂點數量 (預設 360)。</param>
    /// <returns>Closed GraphicsPath instance. / 已閉合之 GraphicsPath 路徑實例。</returns>
    COMPAT_NODISCARD static auto GenerateHeartCurve(
        cppui::core::Point center,
        float scale,
        std::uint32_t samples = 360) -> cppui::graphics::GraphicsPath;
};

// Geometric curve shape selection / 曲線幾何型態列舉
enum class CurveType : std::uint8_t {
    ClassicalCardioid,
    RomanticHeart
};

// Gradient color palette scheme / 漸層色盤配置列舉
enum class GradientScheme : std::uint8_t {
    // Sunset palette (Crimson -> RoyalBlue) / 日落暮色
    SunsetCrimson,
    // Ocean palette (DeepSkyBlue -> Indigo) / 蔚藍海岸
    OceanBreeze,
    // Forest palette (SpringGreen -> DarkSlateGray) / 翡翠森林
    EmeraldForest
};

/// <summary>
/// Interactive window form showcasing cardioid geometry and linear gradient rendering.
/// 心臟線與漸層藝術繪圖示範視窗表單。
/// </summary>
class CardioidForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs CardioidForm and initializes the offscreen bitmap buffer and UI layout.
    /// 建構 CardioidForm 並初始化繪圖緩衝區與介面佈局。
    /// </summary>
    CardioidForm();

    /// <summary>
    /// Default virtual destructor.
    /// 解構 CardioidForm 實例。
    /// </summary>
    ~CardioidForm() override = default;

    /// <summary>
    /// Re-rasterizes the artwork according to the active curve mode and gradient palette.
    /// 依據當前選取之曲線模式與漸層配置重新光柵化繪圖。
    /// </summary>
    auto RefreshArtwork() -> void;

protected:
    /// <summary>
    /// Form load lifecycle callback.
    /// 視窗加載生命週期事件回呼。
    /// </summary>
    auto OnLoad() -> void override;

private:
    // Active curve geometry type / 當前選取曲線幾何型態
    CurveType m_curveType{CurveType::ClassicalCardioid};
    // Active gradient color scheme / 當前選取漸層配色方案
    GradientScheme m_gradientScheme{GradientScheme::SunsetCrimson};
    // Active outline stroke width in pixels / 當前線條外框寬度 (像素)
    float m_strokeWidth{2.5f};
    // Offscreen bitmap rendering buffer / 離屏點陣圖繪圖緩衝區
    std::shared_ptr<cppui::graphics::Bitmap> m_bitmap;
    // PictureBox control presenting the rendered bitmap / 顯示渲染結果的 PictureBox 控制項
    std::shared_ptr<cppui::controls::PictureBox> m_pictureBox;

    // Reactive status text describing active curve and gradient / 描述當前曲線與漸層的響應式狀態文字
    cppui::reactive::Signal<std::string> m_infoText{"目前曲線: 古典心臟線 (Classical Cardioid) | 漸層: 日落暮色"};
};

} // namespace drawing_cardioid_example
