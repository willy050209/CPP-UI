// filepath: include/ui/graphics/Pens.hpp
/**
 * @file Pens.hpp
 * @brief GDI+-aligned collection of standard stock pens.
 *        GDI+ 對標之常用標準畫筆集合 (Stock Pens)。
 */

#pragma once

#include "ui/graphics/Pen.hpp"

namespace cppui {
namespace graphics {

/// <summary>
/// Static collection of predefined 1.0f-width pens for standard colors (Pens).
/// 提供常用標準色彩與 1.0f 寬度之靜態畫筆集合 (Pens)。
/// </summary>
class Pens {
public:
    Pens() = delete;

    /// <summary>Gets a stock Transparent pen. / 透明畫筆。</summary>
    /// <returns>Reference to the Transparent pen. / 透明畫筆參考。</returns>
    COMPAT_NODISCARD static auto Transparent() -> const Pen&;

    /// <summary>Gets a stock Black pen. / 黑色畫筆。</summary>
    /// <returns>Reference to the Black pen. / 黑色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Black() -> const Pen&;

    /// <summary>Gets a stock White pen. / 白色畫筆。</summary>
    /// <returns>Reference to the White pen. / 白色畫筆參考。</returns>
    COMPAT_NODISCARD static auto White() -> const Pen&;

    /// <summary>Gets a stock Red pen. / 紅色畫筆。</summary>
    /// <returns>Reference to the Red pen. / 紅色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Red() -> const Pen&;

    /// <summary>Gets a stock Green pen. / 綠色畫筆。</summary>
    /// <returns>Reference to the Green pen. / 綠色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Green() -> const Pen&;

    /// <summary>Gets a stock Blue pen. / 藍色畫筆。</summary>
    /// <returns>Reference to the Blue pen. / 藍色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Blue() -> const Pen&;

    /// <summary>Gets a stock Yellow pen. / 黃色畫筆。</summary>
    /// <returns>Reference to the Yellow pen. / 黃色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Yellow() -> const Pen&;

    /// <summary>Gets a stock Cyan pen. / 青色畫筆。</summary>
    /// <returns>Reference to the Cyan pen. / 青色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Cyan() -> const Pen&;

    /// <summary>Gets a stock Magenta pen. / 洋紅色畫筆。</summary>
    /// <returns>Reference to the Magenta pen. / 洋紅色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Magenta() -> const Pen&;

    /// <summary>Gets a stock Gray pen. / 灰色畫筆。</summary>
    /// <returns>Reference to the Gray pen. / 灰色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Gray() -> const Pen&;

    /// <summary>Gets a stock LightGray pen. / 淺灰色畫筆。</summary>
    /// <returns>Reference to the LightGray pen. / 淺灰色畫筆參考。</returns>
    COMPAT_NODISCARD static auto LightGray() -> const Pen&;

    /// <summary>Gets a stock DarkGray pen. / 深灰色畫筆。</summary>
    /// <returns>Reference to the DarkGray pen. / 深灰色畫筆參考。</returns>
    COMPAT_NODISCARD static auto DarkGray() -> const Pen&;

    /// <summary>Gets a stock Orange pen. / 橙色畫筆。</summary>
    /// <returns>Reference to the Orange pen. / 橙色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Orange() -> const Pen&;

    /// <summary>Gets a stock Purple pen. / 紫色畫筆。</summary>
    /// <returns>Reference to the Purple pen. / 紫色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Purple() -> const Pen&;

    /// <summary>Gets a stock Brown pen. / 棕色畫筆。</summary>
    /// <returns>Reference to the Brown pen. / 棕色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Brown() -> const Pen&;

    /// <summary>Gets a stock SteelBlue pen. / 鐵藍色畫筆。</summary>
    /// <returns>Reference to the SteelBlue pen. / 鐵藍色畫筆參考。</returns>
    COMPAT_NODISCARD static auto SteelBlue() -> const Pen&;

    /// <summary>Gets a stock Navy pen. / 海軍藍畫筆。</summary>
    /// <returns>Reference to the Navy pen. / 海軍藍畫筆參考。</returns>
    COMPAT_NODISCARD static auto Navy() -> const Pen&;

    /// <summary>Gets a stock Gold pen. / 金色畫筆。</summary>
    /// <returns>Reference to the Gold pen. / 金色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Gold() -> const Pen&;

    /// <summary>Gets a stock Lime pen. / 萊姆綠畫筆。</summary>
    /// <returns>Reference to the Lime pen. / 萊姆綠畫筆參考。</returns>
    COMPAT_NODISCARD static auto Lime() -> const Pen&;

    /// <summary>Gets a stock Pink pen. / 粉紅色畫筆。</summary>
    /// <returns>Reference to the Pink pen. / 粉紅色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Pink() -> const Pen&;

    /// <summary>Gets a stock DarkRed pen. / 深紅色畫筆。</summary>
    /// <returns>Reference to the DarkRed pen. / 深紅色畫筆參考。</returns>
    COMPAT_NODISCARD static auto DarkRed() -> const Pen&;

    /// <summary>Gets a stock DarkBlue pen. / 深藍色畫筆。</summary>
    /// <returns>Reference to the DarkBlue pen. / 深藍色畫筆參考。</returns>
    COMPAT_NODISCARD static auto DarkBlue() -> const Pen&;

    /// <summary>Gets a stock DarkGreen pen. / 深綠色畫筆。</summary>
    /// <returns>Reference to the DarkGreen pen. / 深綠色畫筆參考。</returns>
    COMPAT_NODISCARD static auto DarkGreen() -> const Pen&;

    /// <summary>Gets a stock Olive pen. / 橄欖綠畫筆。</summary>
    /// <returns>Reference to the Olive pen. / 橄欖綠畫筆參考。</returns>
    COMPAT_NODISCARD static auto Olive() -> const Pen&;

    /// <summary>Gets a stock Teal pen. / 鴨翅綠 (藍綠色) 畫筆。</summary>
    /// <returns>Reference to the Teal pen. / 鴨翅綠畫筆參考。</returns>
    COMPAT_NODISCARD static auto Teal() -> const Pen&;

    /// <summary>Gets a stock Maroon pen. / 栗色畫筆。</summary>
    /// <returns>Reference to the Maroon pen. / 栗色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Maroon() -> const Pen&;

    /// <summary>Gets a stock Coral pen. / 珊瑚色畫筆。</summary>
    /// <returns>Reference to the Coral pen. / 珊瑚色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Coral() -> const Pen&;

    /// <summary>Gets a stock Silver pen. / 銀色畫筆。</summary>
    /// <returns>Reference to the Silver pen. / 銀色畫筆參考。</returns>
    COMPAT_NODISCARD static auto Silver() -> const Pen&;
};

} // namespace graphics
} // namespace cppui
