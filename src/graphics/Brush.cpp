// filepath: src/graphics/Brush.cpp
/**
 * @file Brush.cpp
 * @brief Implementation of pooled LinearGradientBrush, TextureBrush, and Brush value facade.
 *        池化 LinearGradientBrush、TextureBrush 與 Brush 外觀值型別實作。
 */

#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/GraphicsResourcePool.hpp"
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace graphics {

// ==========================================
// LinearGradientBrush Implementation / LinearGradientBrush 實作
// ==========================================

LinearGradientBrush::LinearGradientBrush(
    const core::Point p1,
    const core::Point p2,
    const core::Color c1,
    const core::Color c2
) {
    const LinearGradientDesc desc{ p1, p2, c1, c2 };
    m_handle = GraphicsResourcePool::Get().CreateGradient(desc);
}

LinearGradientBrush::LinearGradientBrush(
    const core::Rect& rect,
    const core::Color c1,
    const core::Color c2,
    const float angleDegrees
) {
    const float rad = angleDegrees * 3.14159265358979323846f / 180.0f;
    const float cosA = std::cos(rad);
    const float sinA = std::sin(rad);

    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float hx = rect.width * 0.5f;
    const float hy = rect.height * 0.5f;

    const LinearGradientDesc desc{
        core::Point(cx - hx * cosA, cy - hy * sinA),
        core::Point(cx + hx * cosA, cy + hy * sinA),
        c1,
        c2
    };
    m_handle = GraphicsResourcePool::Get().CreateGradient(desc);
}

auto LinearGradientBrush::GetStartPoint() const noexcept -> core::Point {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    return desc ? desc->startPoint : core::Point{};
}

auto LinearGradientBrush::SetStartPoint(const core::Point p) -> void {
    auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return;
    }
    desc->startPoint = p;
    GraphicsResourcePool::Get().UpdateGradient(m_handle, *desc);
}

auto LinearGradientBrush::GetEndPoint() const noexcept -> core::Point {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    return desc ? desc->endPoint : core::Point{};
}

auto LinearGradientBrush::SetEndPoint(const core::Point p) -> void {
    auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return;
    }
    desc->endPoint = p;
    GraphicsResourcePool::Get().UpdateGradient(m_handle, *desc);
}

auto LinearGradientBrush::GetStartColor() const noexcept -> core::Color {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    return desc ? desc->startColor : core::Color(0, 0, 0, 255);
}

auto LinearGradientBrush::SetStartColor(const core::Color c) -> void {
    auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return;
    }
    desc->startColor = c;
    GraphicsResourcePool::Get().UpdateGradient(m_handle, *desc);
}

auto LinearGradientBrush::GetEndColor() const noexcept -> core::Color {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    return desc ? desc->endColor : core::Color(0, 0, 0, 255);
}

auto LinearGradientBrush::SetEndColor(const core::Color c) -> void {
    auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return;
    }
    desc->endColor = c;
    GraphicsResourcePool::Get().UpdateGradient(m_handle, *desc);
}

auto LinearGradientBrush::Clone() const -> LinearGradientBrush {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return LinearGradientBrush(core::Point{}, core::Point{}, core::Color{}, core::Color{});
    }
    return LinearGradientBrush(GraphicsResourcePool::Get().CreateGradient(*desc));
}

auto LinearGradientBrush::Release() noexcept -> void {
    if (m_handle != 0) {
        GraphicsResourcePool::Get().ReleaseGradient(m_handle);
        m_handle = 0;
    }
}

auto LinearGradientBrush::GetColorAt(const core::Point pt) const noexcept -> core::Color {
    const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
    if (!desc) {
        return core::Color(0, 0, 0, 255);
    }

    const float dx = desc->endPoint.x - desc->startPoint.x;
    const float dy = desc->endPoint.y - desc->startPoint.y;
    const float lenSq = dx * dx + dy * dy;
    if (lenSq <= 0.00001f) {
        return desc->startColor;
    }
    const float rawT = ((pt.x - desc->startPoint.x) * dx + (pt.y - desc->startPoint.y) * dy) / lenSq;
    const float t = compat::clamp(rawT, 0.0f, 1.0f);

    const std::uint8_t a = static_cast<std::uint8_t>(
        static_cast<float>(desc->startColor.a) + t * (static_cast<float>(desc->endColor.a) - static_cast<float>(desc->startColor.a))
    );
    const std::uint8_t r = static_cast<std::uint8_t>(
        static_cast<float>(desc->startColor.r) + t * (static_cast<float>(desc->endColor.r) - static_cast<float>(desc->startColor.r))
    );
    const std::uint8_t g = static_cast<std::uint8_t>(
        static_cast<float>(desc->startColor.g) + t * (static_cast<float>(desc->endColor.g) - static_cast<float>(desc->startColor.g))
    );
    const std::uint8_t b = static_cast<std::uint8_t>(
        static_cast<float>(desc->startColor.b) + t * (static_cast<float>(desc->endColor.b) - static_cast<float>(desc->startColor.b))
    );
    return core::Color(r, g, b, a);
}

// ==========================================
// TextureBrush Implementation / TextureBrush 實作
// ==========================================

TextureBrush::TextureBrush(std::shared_ptr<Bitmap> image) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (!image) {
        throw std::invalid_argument("TextureBrush image cannot be null.");
    }
    m_handle = GraphicsResourcePool::Get().CreateTexture(std::move(image));
}

auto TextureBrush::GetImage() const noexcept -> std::shared_ptr<Bitmap> {
    return GraphicsResourcePool::Get().TryGetTexture(m_handle);
}

auto TextureBrush::Clone() const -> TextureBrush {
    auto img = GraphicsResourcePool::Get().TryGetTexture(m_handle);
    if (!img) {
        throw std::invalid_argument("Cannot clone TextureBrush with null or released image.");
    }
    return TextureBrush(std::move(img));
}

auto TextureBrush::Release() noexcept -> void {
    if (m_handle != 0) {
        GraphicsResourcePool::Get().ReleaseTexture(m_handle);
        m_handle = 0;
    }
}

// ==========================================
// Brush Facade Implementation / Brush 統一外觀實作
// ==========================================

auto Brush::GetRepresentativeColor() const noexcept -> core::Color {
    if (m_type == BrushType::SolidColor) {
        return m_solidColor;
    }
    if (m_type == BrushType::LinearGradient) {
        const auto desc = GraphicsResourcePool::Get().TryGetGradient(m_handle);
        return desc ? desc->startColor : core::Color(0, 0, 0, 255);
    }
    return core::Color(0, 0, 0, 255);
}

} // namespace graphics
} // namespace cppui
