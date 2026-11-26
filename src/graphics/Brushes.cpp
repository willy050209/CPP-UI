// filepath: src/graphics/Brushes.cpp
/**
 * @file Brushes.cpp
 * @brief Implementation of the GDI+-aligned stock solid brush collection (Brushes).
 *        GDI+ 對標之常用標準純色畫刷集合 (Stock Brushes) 實作。
 */

#include "ui/graphics/Brushes.hpp"
#include "ui/graphics/Colors.hpp"

namespace cppui {
namespace graphics {

auto Brushes::Transparent() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Transparent);
    return brush;
}

auto Brushes::Black() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Black);
    return brush;
}

auto Brushes::White() -> const SolidBrush& {
    static const SolidBrush brush(Colors::White);
    return brush;
}

auto Brushes::Red() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Red);
    return brush;
}

auto Brushes::Green() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Green);
    return brush;
}

auto Brushes::Blue() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Blue);
    return brush;
}

auto Brushes::Yellow() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Yellow);
    return brush;
}

auto Brushes::Cyan() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Cyan);
    return brush;
}

auto Brushes::Magenta() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Magenta);
    return brush;
}

auto Brushes::Gray() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Gray);
    return brush;
}

auto Brushes::LightGray() -> const SolidBrush& {
    static const SolidBrush brush(Colors::LightGray);
    return brush;
}

auto Brushes::DarkGray() -> const SolidBrush& {
    static const SolidBrush brush(Colors::DarkGray);
    return brush;
}

auto Brushes::Orange() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Orange);
    return brush;
}

auto Brushes::Purple() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Purple);
    return brush;
}

auto Brushes::Brown() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Brown);
    return brush;
}

auto Brushes::SteelBlue() -> const SolidBrush& {
    static const SolidBrush brush(Colors::SteelBlue);
    return brush;
}

auto Brushes::Navy() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Navy);
    return brush;
}

auto Brushes::Gold() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Gold);
    return brush;
}

auto Brushes::Lime() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Lime);
    return brush;
}

auto Brushes::Pink() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Pink);
    return brush;
}

auto Brushes::DarkRed() -> const SolidBrush& {
    static const SolidBrush brush(Colors::DarkRed);
    return brush;
}

auto Brushes::DarkBlue() -> const SolidBrush& {
    static const SolidBrush brush(Colors::DarkBlue);
    return brush;
}

auto Brushes::DarkGreen() -> const SolidBrush& {
    static const SolidBrush brush(Colors::DarkGreen);
    return brush;
}

auto Brushes::Olive() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Olive);
    return brush;
}

auto Brushes::Teal() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Teal);
    return brush;
}

auto Brushes::Maroon() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Maroon);
    return brush;
}

auto Brushes::Coral() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Coral);
    return brush;
}

auto Brushes::Silver() -> const SolidBrush& {
    static const SolidBrush brush(Colors::Silver);
    return brush;
}

} // namespace graphics
} // namespace cppui
