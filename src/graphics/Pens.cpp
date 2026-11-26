// filepath: src/graphics/Pens.cpp
/**
 * @file Pens.cpp
 * @brief Implementation of the GDI+-aligned stock pen collection (Pens).
 *        GDI+ 對標之常用標準畫筆集合 (Stock Pens) 實作。
 */

#include "ui/graphics/Pens.hpp"
#include "ui/graphics/Colors.hpp"

namespace cppui {
namespace graphics {

auto Pens::Transparent() -> const Pen& {
    static const Pen pen(Colors::Transparent, 1.0f);
    return pen;
}

auto Pens::Black() -> const Pen& {
    static const Pen pen(Colors::Black, 1.0f);
    return pen;
}

auto Pens::White() -> const Pen& {
    static const Pen pen(Colors::White, 1.0f);
    return pen;
}

auto Pens::Red() -> const Pen& {
    static const Pen pen(Colors::Red, 1.0f);
    return pen;
}

auto Pens::Green() -> const Pen& {
    static const Pen pen(Colors::Green, 1.0f);
    return pen;
}

auto Pens::Blue() -> const Pen& {
    static const Pen pen(Colors::Blue, 1.0f);
    return pen;
}

auto Pens::Yellow() -> const Pen& {
    static const Pen pen(Colors::Yellow, 1.0f);
    return pen;
}

auto Pens::Cyan() -> const Pen& {
    static const Pen pen(Colors::Cyan, 1.0f);
    return pen;
}

auto Pens::Magenta() -> const Pen& {
    static const Pen pen(Colors::Magenta, 1.0f);
    return pen;
}

auto Pens::Gray() -> const Pen& {
    static const Pen pen(Colors::Gray, 1.0f);
    return pen;
}

auto Pens::LightGray() -> const Pen& {
    static const Pen pen(Colors::LightGray, 1.0f);
    return pen;
}

auto Pens::DarkGray() -> const Pen& {
    static const Pen pen(Colors::DarkGray, 1.0f);
    return pen;
}

auto Pens::Orange() -> const Pen& {
    static const Pen pen(Colors::Orange, 1.0f);
    return pen;
}

auto Pens::Purple() -> const Pen& {
    static const Pen pen(Colors::Purple, 1.0f);
    return pen;
}

auto Pens::Brown() -> const Pen& {
    static const Pen pen(Colors::Brown, 1.0f);
    return pen;
}

auto Pens::SteelBlue() -> const Pen& {
    static const Pen pen(Colors::SteelBlue, 1.0f);
    return pen;
}

auto Pens::Navy() -> const Pen& {
    static const Pen pen(Colors::Navy, 1.0f);
    return pen;
}

auto Pens::Gold() -> const Pen& {
    static const Pen pen(Colors::Gold, 1.0f);
    return pen;
}

auto Pens::Lime() -> const Pen& {
    static const Pen pen(Colors::Lime, 1.0f);
    return pen;
}

auto Pens::Pink() -> const Pen& {
    static const Pen pen(Colors::Pink, 1.0f);
    return pen;
}

auto Pens::DarkRed() -> const Pen& {
    static const Pen pen(Colors::DarkRed, 1.0f);
    return pen;
}

auto Pens::DarkBlue() -> const Pen& {
    static const Pen pen(Colors::DarkBlue, 1.0f);
    return pen;
}

auto Pens::DarkGreen() -> const Pen& {
    static const Pen pen(Colors::DarkGreen, 1.0f);
    return pen;
}

auto Pens::Olive() -> const Pen& {
    static const Pen pen(Colors::Olive, 1.0f);
    return pen;
}

auto Pens::Teal() -> const Pen& {
    static const Pen pen(Colors::Teal, 1.0f);
    return pen;
}

auto Pens::Maroon() -> const Pen& {
    static const Pen pen(Colors::Maroon, 1.0f);
    return pen;
}

auto Pens::Coral() -> const Pen& {
    static const Pen pen(Colors::Coral, 1.0f);
    return pen;
}

auto Pens::Silver() -> const Pen& {
    static const Pen pen(Colors::Silver, 1.0f);
    return pen;
}

} // namespace graphics
} // namespace cppui
