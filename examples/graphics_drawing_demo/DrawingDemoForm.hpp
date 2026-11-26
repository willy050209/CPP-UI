// filepath: examples/graphics_drawing_demo/DrawingDemoForm.hpp
/**
 * @file DrawingDemoForm.hpp
 * @brief Declares DrawingDemoForm demonstrating 2D vector drawing, bitmap drawing,
 *        and Grayscale image filter effects.
 *        宣告 DrawingDemoForm，示範 2D 向量繪圖、點陣影像繪製與灰階影像濾鏡效果。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/Label.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/ImageFilters.hpp"

namespace graphics_drawing_demo {

/// <summary>
/// Pure static helper class for vector drawing and geometry calculations (SoC isolation).
/// 向量繪圖與幾何計算輔助類別 (SoC 純函數靜態隔離)。
/// </summary>
class DrawingDemoMath {
public:
    /// <summary>
    /// Creates a regular star geometric path (GraphicsPath).
    /// 建立正多角星幾何路徑 (GraphicsPath)。
    /// </summary>
    /// <param name="center">Star center point. / 星形中心點。</param>
    /// <param name="outerRadius">Outer vertex radius in pixels. / 外徑半徑像素值。</param>
    /// <param name="innerRadius">Inner vertex radius in pixels. / 內徑半徑像素值。</param>
    /// <param name="points">Number of star points (default 5). / 角數 (預設 5)。</param>
    /// <returns>Closed star GraphicsPath. / 五角星封閉幾何路徑。</returns>
    COMPAT_NODISCARD static auto CreateStarPath(
        cppui::core::Point center,
        float outerRadius,
        float innerRadius,
        std::uint32_t points = 5) -> cppui::graphics::GraphicsPath;

    /// <summary>
    /// Generates a sample badge bitmap illustrating dynamic offscreen rendering and image scaling.
    /// 生成展示用之印記徽章點陣圖，示範動態繪製與圖片載入。
    /// </summary>
    /// <param name="size">Square side length of the badge in pixels. / 徽章正方形邊長尺寸。</param>
    /// <returns>Shared pointer to the rendered Bitmap. / 點陣圖共享指標。</returns>
    COMPAT_NODISCARD static auto CreateSampleBadge(std::uint32_t size)
        -> std::shared_ptr<cppui::graphics::Bitmap>;
};

/// <summary>
/// Interactive window form showcasing 2D vector graphics, image drawing, and grayscale filters.
/// 2D 向量繪圖、圖片繪製與灰階濾鏡展示視窗表單。
/// </summary>
class DrawingDemoForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs DrawingDemoForm and renders the initial canvas and UI controls.
    /// 建構 DrawingDemoForm 並繪製初始畫布與介面元件。
    /// </summary>
    /// <param name="startGrayscale">Whether to apply the grayscale filter on startup. / 是否初始即套用灰階濾鏡。</param>
    explicit DrawingDemoForm(bool startGrayscale = false);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~DrawingDemoForm() override = default;

private:
    /// <summary>
    /// Renders the full-color master scene into the original bitmap buffer.
    /// 繪製彩色主畫布內容。
    /// </summary>
    auto RenderMasterScene() -> void;

    /// <summary>
    /// Applies the specified grayscale conversion algorithm to the original scene.
    /// 套用指定灰階轉換演算法。
    /// </summary>
    /// <param name="method">Grayscale conversion algorithm enum. / 灰階轉換標準方法。</param>
    /// <param name="description">Human-readable algorithm description. / 演算法說明字串。</param>
    auto ApplyGrayscale(cppui::graphics::GrayscaleMethod method, compat::string_view description) -> void;

    /// <summary>
    /// Restores the original full-color master bitmap.
    /// 還原為原始彩色影像。
    /// </summary>
    auto ResetOriginal() -> void;

    // Original full-color master bitmap / 原始彩色主畫布點陣圖
    std::shared_ptr<cppui::graphics::Bitmap> m_originalBitmap;
    // Currently displayed bitmap (original or filtered) / 當前顯示之點陣圖 (原圖或濾鏡後)
    std::shared_ptr<cppui::graphics::Bitmap> m_currentBitmap;
    // PictureBox control displaying the active bitmap / 顯示畫布之 PictureBox 控制項
    std::shared_ptr<cppui::controls::PictureBox> m_pictureBox;
    // Status label describing the current filter mode / 顯示當前濾鏡狀態之標籤
    std::shared_ptr<cppui::controls::Label> m_statusLabel;
};

} // namespace graphics_drawing_demo
