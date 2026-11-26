// filepath: src/graphics/Brush.cpp
/**
 * @file Brush.cpp
 * @brief Implementation of SolidBrush, LinearGradientBrush, and TextureBrush using Pimpl compilation firewall.
 *        GDI+ 風格畫刷實作 (SolidBrush, LinearGradientBrush, TextureBrush)，採用 Pimpl 編譯防火牆與執行緒安全同步。
 */

#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <cmath>
#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace graphics {

// ==========================================
// SolidBrush Implementation / SolidBrush 實作
// ==========================================

/// <summary>
/// Private implementation state for SolidBrush.
/// SolidBrush 之私有實作狀態。
/// </summary>
struct SolidBrush::Impl final {
    // Solid fill color / 純色填色色彩
    core::Color color{ 0, 0, 0, 255 };
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex mutex;

    Impl() = default;

    explicit Impl(const core::Color initialColor)
        : color(initialColor) {}

    Impl(const Impl& other)
        : color(other.color) {}
};

SolidBrush::SolidBrush(const core::Color color)
    : m_impl(std::make_unique<Impl>(color)) {}

SolidBrush::SolidBrush(const SolidBrush& other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
    } else {
        m_impl = std::make_unique<Impl>();
    }
}

SolidBrush::SolidBrush(SolidBrush&& other) noexcept = default;

auto SolidBrush::operator=(const SolidBrush& other) -> SolidBrush& {
    if (this == &other) {
        return *this;
    }
    if (!other.m_impl) {
        m_impl = nullptr;
        return *this;
    }
    if (!m_impl) {
        const compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
        return *this;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);
    m_impl->color = other.m_impl->color;
    return *this;
}

auto SolidBrush::operator=(SolidBrush&& other) noexcept -> SolidBrush& = default;

SolidBrush::~SolidBrush() = default;

auto SolidBrush::GetColor() const -> core::Color {
    if (!m_impl) {
        return core::Color(0, 0, 0, 255);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->color;
}

auto SolidBrush::SetColor(const core::Color color) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->color = color;
}

auto SolidBrush::Clone() const -> std::unique_ptr<Brush> {
    if (!m_impl) {
        return std::make_unique<SolidBrush>(core::Color(0, 0, 0, 255));
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return std::make_unique<SolidBrush>(m_impl->color);
}

// ==========================================
// LinearGradientBrush Implementation / LinearGradientBrush 實作
// ==========================================

/// <summary>
/// Private implementation state for LinearGradientBrush.
/// LinearGradientBrush 之私有實作狀態。
/// </summary>
struct LinearGradientBrush::Impl final {
    // Gradient start coordinate / 漸層起始座標
    core::Point startPoint{};
    // Gradient end coordinate / 漸層終止座標
    core::Point endPoint{};
    // Gradient start color / 起始色彩
    core::Color startColor{ 0, 0, 0, 255 };
    // Gradient end color / 終止色彩
    core::Color endColor{ 0, 0, 0, 255 };
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex mutex;

    Impl() = default;

    Impl(const core::Point p1, const core::Point p2, const core::Color c1, const core::Color c2)
        : startPoint(p1), endPoint(p2), startColor(c1), endColor(c2) {}

    Impl(const Impl& other)
        : startPoint(other.startPoint)
        , endPoint(other.endPoint)
        , startColor(other.startColor)
        , endColor(other.endColor) {}
};

LinearGradientBrush::LinearGradientBrush(
    const core::Point p1,
    const core::Point p2,
    const core::Color c1,
    const core::Color c2
) : m_impl(std::make_unique<Impl>(p1, p2, c1, c2)) {}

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

    const core::Point startPt(cx - hx * cosA, cy - hy * sinA);
    const core::Point endPt(cx + hx * cosA, cy + hy * sinA);
    m_impl = std::make_unique<Impl>(startPt, endPt, c1, c2);
}

LinearGradientBrush::LinearGradientBrush(const LinearGradientBrush& other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
    } else {
        m_impl = std::make_unique<Impl>();
    }
}

LinearGradientBrush::LinearGradientBrush(LinearGradientBrush&& other) noexcept = default;

auto LinearGradientBrush::operator=(const LinearGradientBrush& other) -> LinearGradientBrush& {
    if (this == &other) {
        return *this;
    }
    if (!other.m_impl) {
        m_impl = nullptr;
        return *this;
    }
    if (!m_impl) {
        const compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
        return *this;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);

    m_impl->startPoint = other.m_impl->startPoint;
    m_impl->endPoint   = other.m_impl->endPoint;
    m_impl->startColor = other.m_impl->startColor;
    m_impl->endColor   = other.m_impl->endColor;
    return *this;
}

auto LinearGradientBrush::operator=(LinearGradientBrush&& other) noexcept -> LinearGradientBrush& = default;

LinearGradientBrush::~LinearGradientBrush() = default;

auto LinearGradientBrush::GetStartPoint() const -> core::Point {
    if (!m_impl) {
        return core::Point{};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->startPoint;
}

auto LinearGradientBrush::SetStartPoint(const core::Point p) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->startPoint = p;
}

auto LinearGradientBrush::GetEndPoint() const -> core::Point {
    if (!m_impl) {
        return core::Point{};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->endPoint;
}

auto LinearGradientBrush::SetEndPoint(const core::Point p) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->endPoint = p;
}

auto LinearGradientBrush::GetStartColor() const -> core::Color {
    if (!m_impl) {
        return core::Color(0, 0, 0, 255);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->startColor;
}

auto LinearGradientBrush::SetStartColor(const core::Color c) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->startColor = c;
}

auto LinearGradientBrush::GetEndColor() const -> core::Color {
    if (!m_impl) {
        return core::Color(0, 0, 0, 255);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->endColor;
}

auto LinearGradientBrush::SetEndColor(const core::Color c) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->endColor = c;
}

auto LinearGradientBrush::Clone() const -> std::unique_ptr<Brush> {
    if (!m_impl) {
        return std::make_unique<LinearGradientBrush>(core::Point{}, core::Point{}, core::Color{}, core::Color{});
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return std::make_unique<LinearGradientBrush>(
        m_impl->startPoint,
        m_impl->endPoint,
        m_impl->startColor,
        m_impl->endColor
    );
}

auto LinearGradientBrush::GetColorAt(const core::Point pt) const -> core::Color {
    if (!m_impl) {
        return core::Color(0, 0, 0, 255);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    const float dx = m_impl->endPoint.x - m_impl->startPoint.x;
    const float dy = m_impl->endPoint.y - m_impl->startPoint.y;
    const float lenSq = dx * dx + dy * dy;
    if (lenSq <= 0.00001f) {
        return m_impl->startColor;
    }
    const float rawT = ((pt.x - m_impl->startPoint.x) * dx + (pt.y - m_impl->startPoint.y) * dy) / lenSq;
    const float t = compat::clamp(rawT, 0.0f, 1.0f);

    const std::uint8_t a = static_cast<std::uint8_t>(
        static_cast<float>(m_impl->startColor.a) + t * (static_cast<float>(m_impl->endColor.a) - static_cast<float>(m_impl->startColor.a))
    );
    const std::uint8_t r = static_cast<std::uint8_t>(
        static_cast<float>(m_impl->startColor.r) + t * (static_cast<float>(m_impl->endColor.r) - static_cast<float>(m_impl->startColor.r))
    );
    const std::uint8_t g = static_cast<std::uint8_t>(
        static_cast<float>(m_impl->startColor.g) + t * (static_cast<float>(m_impl->endColor.g) - static_cast<float>(m_impl->startColor.g))
    );
    const std::uint8_t b = static_cast<std::uint8_t>(
        static_cast<float>(m_impl->startColor.b) + t * (static_cast<float>(m_impl->endColor.b) - static_cast<float>(m_impl->startColor.b))
    );
    return core::Color(r, g, b, a);
}

// ==========================================
// TextureBrush Implementation / TextureBrush 實作
// ==========================================

/// <summary>
/// Private implementation state for TextureBrush.
/// TextureBrush 之私有實作狀態。
/// </summary>
struct TextureBrush::Impl final {
    // Shared pointer to texture bitmap / 材質點陣圖共享指標
    std::shared_ptr<Bitmap> image;
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex mutex;

    explicit Impl(std::shared_ptr<Bitmap> initialImage)
        : image(std::move(initialImage)) {}

    Impl(const Impl& other)
        : image(other.image) {}
};

TextureBrush::TextureBrush(std::shared_ptr<Bitmap> image) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (!image) {
        throw std::invalid_argument("TextureBrush image cannot be null.");
    }
    m_impl = std::make_unique<Impl>(std::move(image));
}

TextureBrush::TextureBrush(const TextureBrush& other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
    }
}

TextureBrush::TextureBrush(TextureBrush&& other) noexcept = default;

auto TextureBrush::operator=(const TextureBrush& other) -> TextureBrush& {
    if (this == &other) {
        return *this;
    }
    if (!other.m_impl) {
        m_impl = nullptr;
        return *this;
    }
    if (!m_impl) {
        const compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
        return *this;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);
    m_impl->image = other.m_impl->image;
    return *this;
}

auto TextureBrush::operator=(TextureBrush&& other) noexcept -> TextureBrush& = default;

TextureBrush::~TextureBrush() = default;

auto TextureBrush::GetImage() const -> std::shared_ptr<Bitmap> {
    if (!m_impl) {
        return nullptr;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->image;
}

auto TextureBrush::Clone() const -> std::unique_ptr<Brush> {
    if (!m_impl) {
        throw std::invalid_argument("Cannot clone uninitialized TextureBrush.");
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    if (!m_impl->image) {
        throw std::invalid_argument("Cannot clone TextureBrush with null image.");
    }
    return std::make_unique<TextureBrush>(m_impl->image);
}

} // namespace graphics
} // namespace cppui
