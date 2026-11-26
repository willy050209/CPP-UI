// filepath: include/ui/controls/PictureBox.hpp
/**
 * @file PictureBox.hpp
 * @brief WinForms-style PictureBox image display control supporting five sizing layout modes.
 *        WinForms 風格圖片顯示控制項，支援 5 種尺寸佈局模式。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Image display control (PictureBox) supporting Normal, StretchImage, AutoSize,
/// CenterImage, and Zoom layout modes with Fluent DSL integration.
/// 圖片顯示控制項 (PictureBox)
/// 支援 Normal, StretchImage, AutoSize, CenterImage, Zoom 五種尺寸模式與 Fluent DSL。
/// </summary>
class PictureBox : public Control {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    PictureBox();

    /// <summary>
    /// Constructs a PictureBox with an initial bitmap image.
    /// 以指定影像建構 PictureBox。
    /// </summary>
    /// <param name="image">Bitmap shared pointer. / 影像 Bitmap 共享指標。</param>
    explicit PictureBox(std::shared_ptr<graphics::Bitmap> image);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~PictureBox() override = default;

    /// <summary>
    /// Gets the currently displayed image pointer.
    /// 取得目前顯示之影像指標。
    /// </summary>
    /// <returns>Bitmap shared pointer. / Bitmap 共享指標。</returns>
    COMPAT_NODISCARD auto GetImage() const -> std::shared_ptr<graphics::Bitmap>;

    /// <summary>
    /// Sets the displayed bitmap image.
    /// 設定顯示之影像。
    /// </summary>
    /// <param name="image">New Bitmap shared pointer. / 新影像 Bitmap 共享指標。</param>
    auto SetImage(std::shared_ptr<graphics::Bitmap> image) -> void;

    /// <summary>
    /// Gets the image sizing layout mode.
    /// 取得圖片尺寸佈局模式。
    /// </summary>
    /// <returns>PictureBoxSizeMode enum value. / PictureBoxSizeMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetSizeMode() const -> graphics::PictureBoxSizeMode;

    /// <summary>
    /// Sets the image sizing layout mode.
    /// 設定圖片尺寸佈局模式。
    /// </summary>
    /// <param name="mode">New sizing mode. / 新尺寸模式。</param>
    auto SetSizeMode(graphics::PictureBoxSizeMode mode) -> void;

    /// <summary>
    /// Gets the image file path (ImageLocation).
    /// 取得影像檔案路徑 (ImageLocation)。
    /// </summary>
    /// <returns>File path string view. / 檔案路徑字串視圖。</returns>
    COMPAT_NODISCARD auto GetImageLocation() const noexcept -> compat::string_view { return m_imageLocation; }

    /// <summary>
    /// Sets the image file path and attempts to load it.
    /// 設定影像檔案路徑並嘗試載入。
    /// </summary>
    /// <param name="path">File path string view. / 檔案路徑字串視圖。</param>
    auto SetImageLocation(compat::string_view path) -> void;

    /// <summary>
    /// Loads an image from the specified file path.
    /// 從指定的影像檔案路徑載入影像。
    /// </summary>
    /// <param name="path">File path string view; must not be empty. / 檔案路徑字串視圖，不可為空。</param>
    /// <returns>True if loading succeeded, false on failure. / 若載入成功傳回 true，失敗傳回 false。</returns>
    /// <exception cref="std::invalid_argument">Thrown when path is empty. / 當 path 為空時擲出。</exception>
    auto Load(compat::string_view path) -> bool;

protected:
    /// <summary>
    /// Measures the desired size of the PictureBox based on its image and size mode.
    /// 度量計算控制項期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the internal layout of the PictureBox.
    /// 配置控制項內部排列。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 配置給控制項之最終尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the PictureBox image according to the configured SizeMode.
    /// 繪製控制項畫面。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

private:
    // Displayed bitmap, sizing mode, and source file location
    // 顯示影像指標、尺寸呈現模式與來源檔案路徑
    std::shared_ptr<graphics::Bitmap> m_image;
    graphics::PictureBoxSizeMode      m_sizeMode{ graphics::PictureBoxSizeMode::Normal };
    std::string                       m_imageLocation;
};

} // namespace controls
} // namespace cppui
