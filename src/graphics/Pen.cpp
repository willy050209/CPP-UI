// filepath: src/graphics/Pen.cpp
/**
 * @file Pen.cpp
 * @brief Out-of-line Brush constructor bridge for the compact POD Pen value type.
 *        緊湊 POD Pen 值型別之 Brush 建構橋接實作。
 */

#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Brush.hpp"
#include <stdexcept>

namespace cppui {
namespace graphics {

Pen::Pen(const Brush& brush, const float width)
    : m_color(brush.GetRepresentativeColor())
    , m_width(width) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (width < 0.0f) {
        throw std::invalid_argument("Pen width cannot be negative.");
    }
}

Pen::Pen(const SolidBrush solid, const float width)
    : Pen(Brush(solid), width) {
}

Pen::Pen(const LinearGradientBrush gradient, const float width)
    : Pen(Brush(gradient), width) {
}

Pen::Pen(const TextureBrush texture, const float width)
    : Pen(Brush(texture), width) {
}

} // namespace graphics
} // namespace cppui
