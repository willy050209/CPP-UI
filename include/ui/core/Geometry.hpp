// filepath: include/ui/core/Geometry.hpp
/**
 * @file Geometry.hpp
 * @brief Declares core 2D geometric primitives including Point, Size, Rect,
 *        Thickness, and Color structures with constexpr support.
 *        宣告核心 2D 幾何基礎型別，包含支援 constexpr 的 Point、Size、Rect、Thickness 與 Color 結構。
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include "compat/Compat.hpp"

namespace cppui {
namespace core {

/// <summary>
/// 2D floating-point coordinate point.
/// 2D 浮點數座標點 (Point)。
/// </summary>
struct Point {
    // X-axis coordinate / X 軸座標
    float x = 0.0f;
    // Y-axis coordinate / Y 軸座標
    float y = 0.0f;

    /// <summary>
    /// Default constructs a point at (0, 0).
    /// 預設建構座標點 (0, 0)。
    /// </summary>
    COMPAT_CONSTEXPR_14 Point() noexcept = default;

    /// <summary>
    /// Constructs a point with the specified X and Y coordinates.
    /// 以指定 X 與 Y 座標建構座標點。
    /// </summary>
    /// <param name="px">X-axis coordinate value. / X 軸座標值。</param>
    /// <param name="py">Y-axis coordinate value. / Y 軸座標值。</param>
    COMPAT_CONSTEXPR_14 Point(float px, float py) noexcept : x(px), y(py) {}

    /// <summary>
    /// Determines whether two points are equal.
    /// 判斷兩座標點是否相等。
    /// </summary>
    /// <param name="other">The other point to compare. / 待比較的另一座標點。</param>
    /// <returns>True if X and Y are equal; otherwise false. / 若兩者 X 與 Y 完全相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator==(const Point& other) const noexcept -> bool {
        return x == other.x && y == other.y;
    }

    /// <summary>
    /// Determines whether two points are not equal.
    /// 判斷兩座標點是否不相等。
    /// </summary>
    /// <param name="other">The other point to compare. / 待比較的另一座標點。</param>
    /// <returns>True if either axis differs; otherwise false. / 若任一軸向不相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator!=(const Point& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// 2D size structure representing width and height.
/// 2D 尺寸結構 (Size)。
/// </summary>
struct Size {
    // Width dimension / 寬度值
    float width = 0.0f;
    // Height dimension / 高度值
    float height = 0.0f;

    /// <summary>
    /// Default constructs an empty size (0, 0).
    /// 預設建構尺寸 (0, 0)。
    /// </summary>
    COMPAT_CONSTEXPR_14 Size() noexcept = default;

    /// <summary>
    /// Constructs a size with the specified width and height.
    /// 以指定寬度與高度建構尺寸。
    /// </summary>
    /// <param name="w">Width value. / 寬度值。</param>
    /// <param name="h">Height value. / 高度值。</param>
    COMPAT_CONSTEXPR_14 Size(float w, float h) noexcept : width(w), height(h) {}

    /// <summary>
    /// Checks whether the size is empty (width or height &lt;= 0).
    /// 檢查尺寸是否為空 (寬度或高度小於等於 0)。
    /// </summary>
    /// <returns>True if empty; otherwise false. / 若尺寸為空傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto IsEmpty() const noexcept -> bool {
        return width <= 0.0f || height <= 0.0f;
    }

    /// <summary>
    /// Determines whether two sizes are equal.
    /// 判斷兩尺寸是否相等。
    /// </summary>
    /// <param name="other">The other size to compare. / 待比較的另一尺寸。</param>
    /// <returns>True if width and height are equal; otherwise false. / 若寬高皆相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator==(const Size& other) const noexcept -> bool {
        return width == other.width && height == other.height;
    }

    /// <summary>
    /// Determines whether two sizes are not equal.
    /// 判斷兩尺寸是否不相等。
    /// </summary>
    /// <param name="other">The other size to compare. / 待比較的另一尺寸。</param>
    /// <returns>True if width or height differs; otherwise false. / 若寬或高不相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator!=(const Size& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// 2D axis-aligned bounding rectangle structure.
/// 2D 矩形邊界結構 (Rect)。
/// </summary>
struct Rect {
    // Top-left X coordinate / 左上角 X 座標
    float x = 0.0f;
    // Top-left Y coordinate / 左上角 Y 座標
    float y = 0.0f;
    // Rectangle width / 矩形寬度
    float width = 0.0f;
    // Rectangle height / 矩形高度
    float height = 0.0f;

    /// <summary>
    /// Default constructs a rectangle at (0, 0, 0, 0).
    /// 預設建構矩形 (0, 0, 0, 0)。
    /// </summary>
    COMPAT_CONSTEXPR_14 Rect() noexcept = default;

    /// <summary>
    /// Constructs a rectangle from top-left coordinates and dimensions.
    /// 以指定左上角座標與寬高建構矩形。
    /// </summary>
    /// <param name="px">Top-left X coordinate. / 左上角 X 座標。</param>
    /// <param name="py">Top-left Y coordinate. / 左上角 Y 座標。</param>
    /// <param name="w">Rectangle width. / 矩形寬度。</param>
    /// <param name="h">Rectangle height. / 矩形高度。</param>
    COMPAT_CONSTEXPR_14 Rect(float px, float py, float w, float h) noexcept
        : x(px), y(py), width(w), height(h) {}

    /// <summary>
    /// Constructs a rectangle from an origin point and a size.
    /// 以原點與尺寸結構建構矩形。
    /// </summary>
    /// <param name="origin">Top-left origin point. / 原點座標。</param>
    /// <param name="size">Rectangle size. / 尺寸大小。</param>
    COMPAT_CONSTEXPR_14 Rect(const Point& origin, const Size& size) noexcept
        : x(origin.x), y(origin.y), width(size.width), height(size.height) {}

    /// <summary>
    /// Gets the left edge X coordinate.
    /// 取得矩形左邊緣 X 座標。
    /// </summary>
    /// <returns>Left X coordinate. / 左側 X 座標。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Left() const noexcept -> float { return x; }

    /// <summary>
    /// Gets the top edge Y coordinate.
    /// 取得矩形頂邊緣 Y 座標。
    /// </summary>
    /// <returns>Top Y coordinate. / 頂部 Y 座標。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Top() const noexcept -> float { return y; }

    /// <summary>
    /// Gets the right edge X coordinate (x + width).
    /// 取得矩形右邊緣 X 座標 (x + width)。
    /// </summary>
    /// <returns>Right X coordinate. / 右側 X 座標。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Right() const noexcept -> float { return x + width; }

    /// <summary>
    /// Gets the bottom edge Y coordinate (y + height).
    /// 取得矩形底邊緣 Y 座標 (y + height)。
    /// </summary>
    /// <returns>Bottom Y coordinate. / 底部 Y 座標。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Bottom() const noexcept -> float { return y + height; }

    /// <summary>
    /// Gets the top-left origin point.
    /// 取得矩形左上角原點。
    /// </summary>
    /// <returns>Point origin coordinate. / Point 原點座標。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Origin() const noexcept -> Point { return Point(x, y); }

    /// <summary>
    /// Gets the width and height as a Size structure.
    /// 取得矩形寬高尺寸。
    /// </summary>
    /// <returns>Size structure. / Size 尺寸結構。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetSize() const noexcept -> Size { return Size(width, height); }

    /// <summary>
    /// Checks whether the rectangle is empty (width or height &lt;= 0).
    /// 檢查矩形是否為空 (寬度或高度小於等於 0)。
    /// </summary>
    /// <returns>True if empty; otherwise false. / 若為空傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto IsEmpty() const noexcept -> bool {
        return width <= 0.0f || height <= 0.0f;
    }

    /// <summary>
    /// Computes the intersection region between two rectangles.
    /// 計算兩矩形之相交區域。
    /// </summary>
    /// <param name="other">The other rectangle to intersect with. / 待求交集的另一矩形。</param>
    /// <returns>Intersecting rectangle, or empty (0, 0, 0, 0) if disjoint. / 相交矩形，若無重疊則傳回空矩形 (0, 0, 0, 0)。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Intersect(const Rect& other) const noexcept -> Rect {
        const float l = (x > other.x) ? x : other.x;
        const float t = (y > other.y) ? y : other.y;
        const float r = (Right() < other.Right()) ? Right() : other.Right();
        const float b = (Bottom() < other.Bottom()) ? Bottom() : other.Bottom();
        if (r <= l || b <= t) {
            return Rect(0.0f, 0.0f, 0.0f, 0.0f);
        }
        return Rect(l, t, r - l, b - t);
    }

    /// <summary>
    /// Checks whether the specified point lies within this rectangle (inclusive of edges).
    /// 判定指定座標點是否落於矩形範圍內 (含邊界)。
    /// </summary>
    /// <param name="p">Point to test. / 待檢測之座標點。</param>
    /// <returns>True if contained; otherwise false. / 若包含該點傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Contains(const Point& p) const noexcept -> bool {
        return p.x >= x && p.x <= Right() && p.y >= y && p.y <= Bottom();
    }

    /// <summary>
    /// Determines whether two rectangles are equal.
    /// 判斷兩矩形是否相等。
    /// </summary>
    /// <param name="other">The other rectangle to compare. / 待比較的另一矩形。</param>
    /// <returns>True if origin and size match; otherwise false. / 若原點與大小皆相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator==(const Rect& other) const noexcept -> bool {
        return x == other.x && y == other.y && width == other.width && height == other.height;
    }

    /// <summary>
    /// Determines whether two rectangles are not equal.
    /// 判斷兩矩形是否不相等。
    /// </summary>
    /// <param name="other">The other rectangle to compare. / 待比較的另一矩形。</param>
    /// <returns>True if any field differs; otherwise false. / 若任一屬性不相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator!=(const Rect& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// Edge thickness values used for Margin, Padding, and Border.
/// 邊界厚度（用於 Margin / Padding / Border）。
/// </summary>
struct Thickness {
    // Left edge thickness / 左邊界厚度
    float left = 0.0f;
    // Top edge thickness / 頂部邊界厚度
    float top = 0.0f;
    // Right edge thickness / 右邊界厚度
    float right = 0.0f;
    // Bottom edge thickness / 底部邊界厚度
    float bottom = 0.0f;

    /// <summary>
    /// Default constructs a zero thickness (0, 0, 0, 0).
    /// 預設建構厚度 (0, 0, 0, 0)。
    /// </summary>
    COMPAT_CONSTEXPR_14 Thickness() noexcept = default;

    /// <summary>
    /// Constructs a uniform thickness across all four edges.
    /// 以統一值建構四邊等寬厚度。
    /// </summary>
    /// <param name="uniform">Uniform edge thickness value. / 四邊邊界厚度值。</param>
    COMPAT_CONSTEXPR_14 Thickness(float uniform) noexcept
        : left(uniform), top(uniform), right(uniform), bottom(uniform) {}

    /// <summary>
    /// Constructs a symmetric thickness from horizontal and vertical values.
    /// 以水平與垂直值建構對稱厚度。
    /// </summary>
    /// <param name="horizontal">Left and right thickness. / 左右邊界厚度。</param>
    /// <param name="vertical">Top and bottom thickness. / 上下邊界厚度。</param>
    COMPAT_CONSTEXPR_14 Thickness(float horizontal, float vertical) noexcept
        : left(horizontal), top(vertical), right(horizontal), bottom(vertical) {}

    /// <summary>
    /// Constructs a thickness with explicit values for each edge.
    /// 分別指定四邊建構厚度。
    /// </summary>
    /// <param name="l">Left edge thickness. / 左邊界厚度。</param>
    /// <param name="t">Top edge thickness. / 頂部邊界厚度。</param>
    /// <param name="r">Right edge thickness. / 右邊界厚度。</param>
    /// <param name="b">Bottom edge thickness. / 底部邊界厚度。</param>
    COMPAT_CONSTEXPR_14 Thickness(float l, float t, float r, float b) noexcept
        : left(l), top(t), right(r), bottom(b) {}

    /// <summary>
    /// Gets the total horizontal thickness (left + right).
    /// 取得水平厚度總和 (left + right)。
    /// </summary>
    /// <returns>Total horizontal thickness. / 水平總寬度。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Horizontal() const noexcept -> float { return left + right; }

    /// <summary>
    /// Gets the total vertical thickness (top + bottom).
    /// 取得垂直厚度總和 (top + bottom)。
    /// </summary>
    /// <returns>Total vertical thickness. / 垂直總高度。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto Vertical() const noexcept -> float { return top + bottom; }

    /// <summary>
    /// Determines whether two thicknesses are equal.
    /// 判斷兩厚度是否相等。
    /// </summary>
    /// <param name="other">The other thickness to compare. / 待比較的另一厚度。</param>
    /// <returns>True if all four edges are equal; otherwise false. / 若四邊皆相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator==(const Thickness& other) const noexcept -> bool {
        return left == other.left && top == other.top && right == other.right && bottom == other.bottom;
    }

    /// <summary>
    /// Determines whether two thicknesses are not equal.
    /// 判斷兩厚度是否不相等。
    /// </summary>
    /// <param name="other">The other thickness to compare. / 待比較的另一厚度。</param>
    /// <returns>True if any edge differs; otherwise false. / 若任一邊不相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator!=(const Thickness& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// RGBA 32-bit color structure.
/// RGBA 32-bit 顏色結構。
/// </summary>
struct Color {
    // Red channel (0-255) / 紅色通道 (0-255)
    std::uint8_t r = 0;
    // Green channel (0-255) / 綠色通道 (0-255)
    std::uint8_t g = 0;
    // Blue channel (0-255) / 藍色通道 (0-255)
    std::uint8_t b = 0;
    // Alpha channel (0-255) / 不透明度通道 (0-255)
    std::uint8_t a = 255;

    /// <summary>
    /// Default constructs opaque black (0, 0, 0, 255).
    /// 預設建構黑色不透明顏色 (0, 0, 0, 255)。
    /// </summary>
    COMPAT_CONSTEXPR Color() noexcept = default;

    /// <summary>
    /// Constructs a color from RGBA channel values.
    /// 以指定 RGBA 分量建構顏色。
    /// </summary>
    /// <param name="red">Red channel (0-255). / 紅色通道 (0-255)。</param>
    /// <param name="green">Green channel (0-255). / 綠色通道 (0-255)。</param>
    /// <param name="blue">Blue channel (0-255). / 藍色通道 (0-255)。</param>
    /// <param name="alpha">Alpha channel (0-255), defaults to 255. / 不透明度通道 (0-255)，預設為 255。</param>
    COMPAT_CONSTEXPR Color(
        std::uint8_t red,
        std::uint8_t green,
        std::uint8_t blue,
        std::uint8_t alpha = 255
    ) noexcept
        : r(red), g(green), b(blue), a(alpha) {}

    /// <summary>
    /// Creates a Color from ARGB components.
    /// 從 ARGB 分量靜態建構 Color 實例。
    /// </summary>
    /// <param name="a">Alpha channel (0-255). / 不透明度通道 (0-255)。</param>
    /// <param name="r">Red channel (0-255). / 紅色通道 (0-255)。</param>
    /// <param name="g">Green channel (0-255). / 綠色通道 (0-255)。</param>
    /// <param name="b">Blue channel (0-255). / 藍色通道 (0-255)。</param>
    /// <returns>Corresponding Color instance. / 對應之 Color 物件。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR auto FromArgb(
        std::uint8_t a,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b
    ) noexcept -> Color {
        return Color(r, g, b, a);
    }

    /// <summary>
    /// Creates an opaque (Alpha=255) Color from RGB components.
    /// 從 RGB 分量靜態建構不透明 (Alpha=255) Color 實例。
    /// </summary>
    /// <param name="r">Red channel (0-255). / 紅色通道 (0-255)。</param>
    /// <param name="g">Green channel (0-255). / 綠色通道 (0-255)。</param>
    /// <param name="b">Blue channel (0-255). / 藍色通道 (0-255)。</param>
    /// <returns>Corresponding Color instance. / 對應之 Color 物件。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR auto FromArgb(
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b
    ) noexcept -> Color {
        return Color(r, g, b, 255);
    }

    /// <summary>
    /// Creates a Color from a packed 32-bit ARGB integer (0xAARRGGBB).
    /// 從 32 位元整數 (0xAARRGGBB) 靜態建構 Color 實例。
    /// </summary>
    /// <param name="argb">Packed 32-bit ARGB value. / 32 位元 ARGB 封裝值。</param>
    /// <returns>Corresponding Color instance. / 對應之 Color 物件。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR auto FromArgb(std::uint32_t argb) noexcept -> Color {
        return Color(
            static_cast<std::uint8_t>((argb >> 16) & 0xFF),
            static_cast<std::uint8_t>((argb >> 8) & 0xFF),
            static_cast<std::uint8_t>(argb & 0xFF),
            static_cast<std::uint8_t>((argb >> 24) & 0xFF)
        );
    }

    /// <summary>
    /// Creates a Color from a base color and a new Alpha component.
    /// 從指定的基底顏色與新 Alpha 分量建構 Color 實例。
    /// </summary>
    /// <param name="a">Alpha channel (0-255). / 不透明度通道 (0-255)。</param>
    /// <param name="baseColor">Base color. / 基底顏色。</param>
    /// <returns>Corresponding Color instance. / 對應之 Color 物件。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR auto FromArgb(
        std::uint8_t a,
        const Color& baseColor
    ) noexcept -> Color {
        return Color(baseColor.r, baseColor.g, baseColor.b, a);
    }

    /// <summary>
    /// Converts this color to a packed 32-bit ARGB integer (0xAARRGGBB).
    /// 將當前顏色轉換為 32 位元 ARGB 整數值 (0xAARRGGBB)。
    /// </summary>
    /// <returns>Packed 32-bit ARGB integer. / 32 位元 ARGB 整數。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto ToArgb() const noexcept -> std::uint32_t {
        return (static_cast<std::uint32_t>(a) << 24) |
               (static_cast<std::uint32_t>(r) << 16) |
               (static_cast<std::uint32_t>(g) << 8) |
               static_cast<std::uint32_t>(b);
    }

    /// <summary>
    /// Checks whether this color is uninitialized / empty (all channels zero).
    /// 檢查此顏色是否為未初始化的空顏色 (全 0)。
    /// </summary>
    /// <returns>True if RGBA are all 0; otherwise false. / 若 RGBA 全為 0 傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto IsEmpty() const noexcept -> bool {
        return r == 0 && g == 0 && b == 0 && a == 0;
    }

    /// <summary>
    /// Computes the HSL lightness/brightness of this color (0.0f ~ 1.0f).
    /// 計算並取得顏色之亮度 (Brightness / Lightness, 0.0f ~ 1.0f)。
    /// </summary>
    /// <returns>Scalar brightness value. / 亮度純量值。</returns>
    COMPAT_NODISCARD auto GetBrightness() const noexcept -> float {
        const float minVal = static_cast<float>(std::min({r, g, b})) / 255.0f;
        const float maxVal = static_cast<float>(std::max({r, g, b})) / 255.0f;
        return (minVal + maxVal) / 2.0f;
    }

    /// <summary>
    /// Computes the HSL hue angle of this color (0.0f ~ 360.0f).
    /// 計算並取得顏色之色相 (Hue, 0.0f ~ 360.0f)。
    /// </summary>
    /// <returns>Hue angle in degrees. / 色相角度值。</returns>
    COMPAT_NODISCARD auto GetHue() const noexcept -> float {
        if (r == g && g == b) {
            return 0.0f;
        }
        const float rf = static_cast<float>(r) / 255.0f;
        const float gf = static_cast<float>(g) / 255.0f;
        const float bf = static_cast<float>(b) / 255.0f;
        const float minVal = std::min({rf, gf, bf});
        const float maxVal = std::max({rf, gf, bf});
        const float delta = maxVal - minVal;
        if (delta <= 0.0f) {
            return 0.0f;
        }

        const float rawHue = (rf == maxVal)
            ? (gf - bf) / delta
            : ((gf == maxVal) ? (2.0f + (bf - rf) / delta) : (4.0f + (rf - gf) / delta));
        const float scaledHue = rawHue * 60.0f;
        return (scaledHue < 0.0f) ? (scaledHue + 360.0f) : scaledHue;
    }

    /// <summary>
    /// Computes the HSL saturation of this color (0.0f ~ 1.0f).
    /// 計算並取得顏色之飽和度 (Saturation, 0.0f ~ 1.0f)。
    /// </summary>
    /// <returns>Scalar saturation value. / 飽和度純量值。</returns>
    COMPAT_NODISCARD auto GetSaturation() const noexcept -> float {
        if (r == g && g == b) {
            return 0.0f;
        }
        const float rf = static_cast<float>(r) / 255.0f;
        const float gf = static_cast<float>(g) / 255.0f;
        const float bf = static_cast<float>(b) / 255.0f;
        const float minVal = std::min({rf, gf, bf});
        const float maxVal = std::max({rf, gf, bf});
        const float delta = maxVal - minVal;
        if (delta <= 0.0f) {
            return 0.0f;
        }

        const float lightness = (minVal + maxVal) / 2.0f;
        if (lightness <= 0.5f) {
            return delta / (maxVal + minVal);
        }
        return delta / (2.0f - maxVal - minVal);
    }

    /// <summary>
    /// Determines whether two colors are exactly equal.
    /// 判斷兩顏色是否完全相等。
    /// </summary>
    /// <param name="other">The other color to compare. / 待比較的另一顏色。</param>
    /// <returns>True if all RGBA channels match; otherwise false. / 若 RGBA 四通道皆相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator==(const Color& other) const noexcept -> bool {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }

    /// <summary>
    /// Determines whether two colors are not equal.
    /// 判斷兩顏色是否不相等。
    /// </summary>
    /// <param name="other">The other color to compare. / 待比較的另一顏色。</param>
    /// <returns>True if any channel differs; otherwise false. / 若任一通道不相等傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator!=(const Color& other) const noexcept -> bool {
        return !(*this == other);
    }
};

namespace Colors {
    // Predefined named color constants / 預定義具名顏色常數
    COMPAT_INLINE_VAR constexpr Color Transparent   = Color(0, 0, 0, 0);
    COMPAT_INLINE_VAR constexpr Color Black         = Color(0, 0, 0, 255);
    COMPAT_INLINE_VAR constexpr Color White         = Color(255, 255, 255, 255);
    COMPAT_INLINE_VAR constexpr Color Red           = Color(255, 0, 0, 255);
    COMPAT_INLINE_VAR constexpr Color Green         = Color(0, 255, 0, 255);
    COMPAT_INLINE_VAR constexpr Color Blue          = Color(0, 0, 255, 255);
    COMPAT_INLINE_VAR constexpr Color SteelBlue     = Color(70, 130, 180, 255);
    COMPAT_INLINE_VAR constexpr Color Yellow        = Color(255, 255, 0, 255);
    COMPAT_INLINE_VAR constexpr Color DarkSlateGray = Color(47, 79, 79, 255);
    COMPAT_INLINE_VAR constexpr Color Gray          = Color(128, 128, 128, 255);
    COMPAT_INLINE_VAR constexpr Color LightGray     = Color(211, 211, 211, 255);
} // namespace Colors

} // namespace core
} // namespace cppui
