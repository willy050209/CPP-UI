// filepath: include/ui/graphics/GraphicsTypes.hpp
/**
 * @file GraphicsTypes.hpp
 * @brief Enumerations for the GDI+-style modern 2D graphics subsystem.
 *        GDI+ 風格現代圖形子系統列舉型別定義。
 */

#pragma once

#include <cstdint>

namespace cppui {
namespace graphics {

// Line dash pattern styles (DashStyle)
// 線條虛線樣式列舉 (DashStyle)
enum class DashStyle : std::uint8_t {
    Solid = 0,
    Dash = 1,
    Dot = 2,
    DashDot = 3,
    DashDotDot = 4,
    Custom = 5
};

// Line endpoint cap styles (LineCap)
// 線段端點樣式列舉 (LineCap)
enum class LineCap : std::uint8_t {
    Flat = 0,
    Square = 1,
    Round = 2,
    Triangle = 3,
    NoAnchor = 0x10,
    SquareAnchor = 0x11,
    RoundAnchor = 0x12,
    DiamondAnchor = 0x13,
    ArrowAnchor = 0x14
};

// Line segment corner join styles (LineJoin)
// 線段轉角連接樣式列舉 (LineJoin)
enum class LineJoin : std::uint8_t {
    Miter = 0,
    Bevel = 1,
    Round = 2,
    MiterClipped = 3
};

// Closed path interior fill rules (FillMode)
// 封閉幾何路徑填色模式列舉 (FillMode)
enum class FillMode : std::uint8_t {
    Alternate = 0,
    Winding = 1
};

// Anti-aliasing and smoothing modes (SmoothingMode)
// 平滑化反鋸齒模式列舉 (SmoothingMode)
enum class SmoothingMode : std::uint8_t {
    Default = 0,
    HighSpeed = 1,
    HighQuality = 2,
    None = 3,
    AntiAlias = 4
};

// Image scaling interpolation modes (InterpolationMode)
// 影像縮放插值模式列舉 (InterpolationMode)
enum class InterpolationMode : std::uint8_t {
    Default = 0,
    Low = 1,
    High = 2,
    Bilinear = 3,
    Bicubic = 4,
    NearestNeighbor = 5,
    HighQualityBilinear = 6,
    HighQualityBicubic = 7
};

// Pixel buffer formats (PixelFormat)
// 像素資料格式列舉 (PixelFormat)
enum class PixelFormat : std::uint8_t {
    Format32bppArgb = 0,
    Format32bppRgb = 1,
    Format24bppRgb = 2,
    Format8bppIndexed = 3
};

// PictureBox image sizing modes (PictureBoxSizeMode)
// PictureBox 圖片呈現模式列舉 (PictureBoxSizeMode)
enum class PictureBoxSizeMode : std::uint8_t {
    Normal = 0,
    StretchImage = 1,
    AutoSize = 2,
    CenterImage = 3,
    Zoom = 4
};

// Concrete brush types (BrushType)
// 畫刷具體類型列舉 (BrushType)
enum class BrushType : std::uint8_t {
    SolidColor = 0,
    LinearGradient = 1,
    Texture = 2
};

// Image rotation and flipping transformations (RotateFlipType)
// 影像旋轉與翻轉類型列舉 (RotateFlipType)
enum class RotateFlipType : std::uint8_t {
    RotateNoneFlipNone = 0,
    Rotate90FlipNone = 1,
    Rotate180FlipNone = 2,
    Rotate270FlipNone = 3,
    RotateNoneFlipX = 4,
    RotateNoneFlipY = 5,
    RotateNoneFlipXY = 6
};

// Image encoding and file storage formats (ImageFormat)
// 影像編碼與檔案儲存格式列舉 (ImageFormat)
enum class ImageFormat : std::uint8_t {
    Auto = 0,   // Deduce format from file extension / 依副檔名自動推斷格式
    Bmp  = 1,   // Windows Bitmap (*.bmp) / Windows 點陣圖 (*.bmp)
    Png  = 2,   // Portable Network Graphics (*.png)
    Jpeg = 3,   // JPEG / JPG (*.jpg, *.jpeg)
    Gif  = 4,   // Graphics Interchange Format (*.gif)
    Webp = 5,   // WebP image format (*.webp) / WebP 影像格式 (*.webp)
    Heif = 6,   // High Efficiency Image File Format (*.heic, *.heif)
    Tiff = 7    // Tagged Image File Format (*.tif, *.tiff)
};

} // namespace graphics
} // namespace cppui
