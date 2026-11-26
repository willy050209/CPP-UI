// filepath: src/graphics/Pen.cpp
/**
 * @file Pen.cpp
 * @brief Implementation of the GDI+-style Pen class using Pimpl compilation firewall and thread-safe locking.
 *        GDI+ 風格幾何畫筆實作，採用 Pimpl 編譯防火牆並具備執行緒安全自動同步。
 */

#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Brush.hpp"
#include <mutex>
#include <shared_mutex>
#include <stdexcept>

namespace cppui {
namespace graphics {

namespace {

/// <summary>
/// Extracts a representative solid color from any Brush subtype.
/// 從任意畫刷子型別擷取代表性純色。
/// </summary>
/// <param name="brush">Source brush reference. / 來源畫刷引用。</param>
/// <returns>Representative color value. / 代表性色彩值。</returns>
auto ExtractBrushColor(const Brush& brush) -> core::Color {
    if (brush.GetType() == BrushType::SolidColor) {
        const auto& sb = static_cast<const SolidBrush&>(brush);
        return sb.GetColor();
    }
    if (brush.GetType() == BrushType::LinearGradient) {
        const auto& lb = static_cast<const LinearGradientBrush&>(brush);
        return lb.GetStartColor();
    }
    return core::Color(0, 0, 0, 255);
}

} // anonymous namespace

/// <summary>
/// Private implementation state for Pen.
/// Pen 類別之私有實作狀態。
/// </summary>
struct Pen::Impl final {
    // Stroke color / 線條色彩
    core::Color color{ 0, 0, 0, 255 };
    // Stroke width in pixels / 線條寬度像素值
    float width{ 1.0f };
    // Line dash pattern / 線條虛線樣式
    DashStyle dashStyle{ DashStyle::Solid };
    // Endpoint cap style / 線段端點樣式
    LineCap lineCap{ LineCap::Flat };
    // Corner join style / 線段轉角連接樣式
    LineJoin lineJoin{ LineJoin::Miter };
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex mutex;

    Impl() = default;

    Impl(const core::Color initialColor, const float initialWidth)
        : color(initialColor), width(initialWidth) {}

    Impl(const Impl& other)
        : color(other.color)
        , width(other.width)
        , dashStyle(other.dashStyle)
        , lineCap(other.lineCap)
        , lineJoin(other.lineJoin) {}
};

Pen::Pen(const core::Color color, const float width) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (width < 0.0f) {
        throw std::invalid_argument("Pen width cannot be negative.");
    }
    m_impl = std::make_unique<Impl>(color, width);
}

Pen::Pen(const Brush& brush, const float width) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (width < 0.0f) {
        throw std::invalid_argument("Pen width cannot be negative.");
    }
    m_impl = std::make_unique<Impl>(ExtractBrushColor(brush), width);
}

Pen::Pen(const Pen& other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->mutex);
        m_impl = std::make_unique<Impl>(*other.m_impl);
    } else {
        m_impl = std::make_unique<Impl>();
    }
}

Pen::Pen(Pen&& other) noexcept = default;

auto Pen::operator=(const Pen& other) -> Pen& {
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

    // Lock both mutexes without deadlock / 雙鎖同步避免死鎖
    std::unique_lock<compat::shared_mutex> lockThis(m_impl->mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->mutex, std::defer_lock);
    std::lock(lockThis, lockOther);

    m_impl->color     = other.m_impl->color;
    m_impl->width     = other.m_impl->width;
    m_impl->dashStyle = other.m_impl->dashStyle;
    m_impl->lineCap   = other.m_impl->lineCap;
    m_impl->lineJoin  = other.m_impl->lineJoin;
    return *this;
}

auto Pen::operator=(Pen&& other) noexcept -> Pen& = default;

Pen::~Pen() = default;

auto Pen::GetColor() const -> core::Color {
    if (!m_impl) {
        return core::Color(0, 0, 0, 255);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->color;
}

auto Pen::SetColor(const core::Color color) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->color = color;
}

auto Pen::GetWidth() const -> float {
    if (!m_impl) {
        return 1.0f;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->width;
}

auto Pen::SetWidth(const float width) -> void {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (width < 0.0f) {
        throw std::invalid_argument("Pen width cannot be negative.");
    }
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->width = width;
}

auto Pen::GetDashStyle() const -> DashStyle {
    if (!m_impl) {
        return DashStyle::Solid;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->dashStyle;
}

auto Pen::SetDashStyle(const DashStyle style) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->dashStyle = style;
}

auto Pen::GetLineCap() const -> LineCap {
    if (!m_impl) {
        return LineCap::Flat;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->lineCap;
}

auto Pen::SetLineCap(const LineCap cap) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->lineCap = cap;
}

auto Pen::GetLineJoin() const -> LineJoin {
    if (!m_impl) {
        return LineJoin::Miter;
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    return m_impl->lineJoin;
}

auto Pen::SetLineJoin(const LineJoin join) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->mutex);
    m_impl->lineJoin = join;
}

auto Pen::Clone() const -> Pen {
    if (!m_impl) {
        return Pen(core::Color(0, 0, 0, 255), 1.0f);
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->mutex);
    Pen result(m_impl->color, m_impl->width);
    result.SetDashStyle(m_impl->dashStyle);
    result.SetLineCap(m_impl->lineCap);
    result.SetLineJoin(m_impl->lineJoin);
    return result;
}

} // namespace graphics
} // namespace cppui
