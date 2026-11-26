// filepath: include/ui/graphics/Brushes.hpp
/**
 * @file Brushes.hpp
 * @brief GDI+-aligned collection of standard stock solid brushes.
 *        GDI+ 對標之常用標準純色畫刷集合 (Stock Brushes)。
 */

#pragma once

#include "ui/graphics/Brush.hpp"

namespace cppui {
namespace graphics {

/// <summary>
/// Static collection of predefined solid brushes for standard colors (Brushes).
/// 提供常用標準色彩之靜態純色畫刷集合 (Brushes)。
/// </summary>
class Brushes {
public:
    Brushes() = delete;

    /// <summary>Gets a stock Transparent brush. / 透明畫刷。</summary>
    /// <returns>Reference to the Transparent brush. / 透明畫刷參考。</returns>
    COMPAT_NODISCARD static auto Transparent() -> const SolidBrush&;

    /// <summary>Gets a stock Black brush. / 黑色畫刷。</summary>
    /// <returns>Reference to the Black brush. / 黑色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Black() -> const SolidBrush&;

    /// <summary>Gets a stock White brush. / 白色畫刷。</summary>
    /// <returns>Reference to the White brush. / 白色畫刷參考。</returns>
    COMPAT_NODISCARD static auto White() -> const SolidBrush&;

    /// <summary>Gets a stock Red brush. / 紅色畫刷。</summary>
    /// <returns>Reference to the Red brush. / 紅色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Red() -> const SolidBrush&;

    /// <summary>Gets a stock Green brush. / 綠色畫刷。</summary>
    /// <returns>Reference to the Green brush. / 綠色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Green() -> const SolidBrush&;

    /// <summary>Gets a stock Blue brush. / 藍色畫刷。</summary>
    /// <returns>Reference to the Blue brush. / 藍色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Blue() -> const SolidBrush&;

    /// <summary>Gets a stock Yellow brush. / 黃色畫刷。</summary>
    /// <returns>Reference to the Yellow brush. / 黃色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Yellow() -> const SolidBrush&;

    /// <summary>Gets a stock Cyan brush. / 青色畫刷。</summary>
    /// <returns>Reference to the Cyan brush. / 青色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Cyan() -> const SolidBrush&;

    /// <summary>Gets a stock Magenta brush. / 洋紅色畫刷。</summary>
    /// <returns>Reference to the Magenta brush. / 洋紅色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Magenta() -> const SolidBrush&;

    /// <summary>Gets a stock Gray brush. / 灰色畫刷。</summary>
    /// <returns>Reference to the Gray brush. / 灰色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Gray() -> const SolidBrush&;

    /// <summary>Gets a stock LightGray brush. / 淺灰色畫刷。</summary>
    /// <returns>Reference to the LightGray brush. / 淺灰色畫刷參考。</returns>
    COMPAT_NODISCARD static auto LightGray() -> const SolidBrush&;

    /// <summary>Gets a stock DarkGray brush. / 深灰色畫刷。</summary>
    /// <returns>Reference to the DarkGray brush. / 深灰色畫刷參考。</returns>
    COMPAT_NODISCARD static auto DarkGray() -> const SolidBrush&;

    /// <summary>Gets a stock Orange brush. / 橙色畫刷。</summary>
    /// <returns>Reference to the Orange brush. / 橙色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Orange() -> const SolidBrush&;

    /// <summary>Gets a stock Purple brush. / 紫色畫刷。</summary>
    /// <returns>Reference to the Purple brush. / 紫色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Purple() -> const SolidBrush&;

    /// <summary>Gets a stock Brown brush. / 棕色畫刷。</summary>
    /// <returns>Reference to the Brown brush. / 棕色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Brown() -> const SolidBrush&;

    /// <summary>Gets a stock SteelBlue brush. / 鐵藍色畫刷。</summary>
    /// <returns>Reference to the SteelBlue brush. / 鐵藍色畫刷參考。</returns>
    COMPAT_NODISCARD static auto SteelBlue() -> const SolidBrush&;

    /// <summary>Gets a stock Navy brush. / 海軍藍畫刷。</summary>
    /// <returns>Reference to the Navy brush. / 海軍藍畫刷參考。</returns>
    COMPAT_NODISCARD static auto Navy() -> const SolidBrush&;

    /// <summary>Gets a stock Gold brush. / 金色畫刷。</summary>
    /// <returns>Reference to the Gold brush. / 金色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Gold() -> const SolidBrush&;

    /// <summary>Gets a stock Lime brush. / 萊姆綠畫刷。</summary>
    /// <returns>Reference to the Lime brush. / 萊姆綠畫刷參考。</returns>
    COMPAT_NODISCARD static auto Lime() -> const SolidBrush&;

    /// <summary>Gets a stock Pink brush. / 粉紅色畫刷。</summary>
    /// <returns>Reference to the Pink brush. / 粉紅色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Pink() -> const SolidBrush&;

    /// <summary>Gets a stock DarkRed brush. / 深紅色畫刷。</summary>
    /// <returns>Reference to the DarkRed brush. / 深紅色畫刷參考。</returns>
    COMPAT_NODISCARD static auto DarkRed() -> const SolidBrush&;

    /// <summary>Gets a stock DarkBlue brush. / 深藍色畫刷。</summary>
    /// <returns>Reference to the DarkBlue brush. / 深藍色畫刷參考。</returns>
    COMPAT_NODISCARD static auto DarkBlue() -> const SolidBrush&;

    /// <summary>Gets a stock DarkGreen brush. / 深綠色畫刷。</summary>
    /// <returns>Reference to the DarkGreen brush. / 深綠色畫刷參考。</returns>
    COMPAT_NODISCARD static auto DarkGreen() -> const SolidBrush&;

    /// <summary>Gets a stock Olive brush. / 橄欖綠畫刷。</summary>
    /// <returns>Reference to the Olive brush. / 橄欖綠畫刷參考。</returns>
    COMPAT_NODISCARD static auto Olive() -> const SolidBrush&;

    /// <summary>Gets a stock Teal brush. / 鴨翅綠 (藍綠色) 畫刷。</summary>
    /// <returns>Reference to the Teal brush. / 鴨翅綠畫刷參考。</returns>
    COMPAT_NODISCARD static auto Teal() -> const SolidBrush&;

    /// <summary>Gets a stock Maroon brush. / 栗色畫刷。</summary>
    /// <returns>Reference to the Maroon brush. / 栗色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Maroon() -> const SolidBrush&;

    /// <summary>Gets a stock Coral brush. / 珊瑚色畫刷。</summary>
    /// <returns>Reference to the Coral brush. / 珊瑚色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Coral() -> const SolidBrush&;

    /// <summary>Gets a stock Silver brush. / 銀色畫刷。</summary>
    /// <returns>Reference to the Silver brush. / 銀色畫刷參考。</returns>
    COMPAT_NODISCARD static auto Silver() -> const SolidBrush&;
};

} // namespace graphics
} // namespace cppui
