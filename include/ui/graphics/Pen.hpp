// filepath: include/ui/graphics/Pen.hpp
/**
 * @file Pen.hpp
 * @brief Compact trivially-copyable POD geometric stroke pen value type for zero-allocation hot-path rendering.
 *        緊湊可平凡複製 (POD) 幾何描邊畫筆值型別，專為零堆積配置渲染熱路徑設計。
 */

#pragma once

#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include "compat/Compat.hpp"
#include "ui/core/Attributes.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Brush;
class SolidBrush;
class LinearGradientBrush;
class TextureBrush;

/// <summary>
/// Compact POD geometric stroke pen (Pen).
/// Stores color, width, dash style, cap, and join directly on the stack/registers with zero heap allocation.
/// 緊湊 POD 幾何輪廓描邊畫筆值型別 (Pen)。
/// 將色彩、線寬、虛線樣式、端點與轉角樣式直接封裝於 12 位元組結構中，徹底消除動態配置與間接解參考。
/// </summary>
class alignas(4) Pen final {
public:
    /// <summary>
    /// Default constructs a 1.0f black solid pen.
    /// 預設建構 1.0f 黑色實線畫筆。
    /// </summary>
    COMPAT_CONSTEXPR Pen() noexcept = default;

    /// <summary>
    /// Constructs a pen with the specified color and line width.
    /// 以指定色彩與線寬建構畫筆。
    /// </summary>
    /// <param name="color">Stroke color. / 線條色彩。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    COMPAT_CONSTEXPR explicit Pen(const core::Color color, const float width = 1.0f)
        : m_color(color)
        , m_width(width) {
        if (width < 0.0f) {
            throw std::invalid_argument("Pen width cannot be negative.");
        }
    }

    /// <summary>
    /// Constructs a pen from the specified brush and line width.
    /// 以指定畫刷與線寬建構畫筆。
    /// </summary>
    /// <param name="brush">Brush reference from which color is extracted. / 用以取得色彩的畫刷引用。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(const Brush& brush, float width = 1.0f);

    /// <summary>Constructs a pen from a SolidBrush and line width. / 以純色畫刷與線寬建構畫筆。</summary>
    /// <param name="solid">Solid brush value. / 純色畫刷。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(SolidBrush solid, float width = 1.0f);

    /// <summary>Constructs a pen from a LinearGradientBrush and line width. / 以線性漸層畫刷與線寬建構畫筆。</summary>
    /// <param name="gradient">Linear gradient brush handle. / 線性漸層畫刷。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(LinearGradientBrush gradient, float width = 1.0f);

    /// <summary>Constructs a pen from a TextureBrush and line width. / 以材質紋理畫刷與線寬建構畫筆。</summary>
    /// <param name="texture">Texture brush handle. / 材質畫刷。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(TextureBrush texture, float width = 1.0f);

    Pen(const Pen&) noexcept = default;
    Pen(Pen&&) noexcept = default;
    auto operator=(const Pen&) noexcept -> Pen& = default;
    auto operator=(Pen&&) noexcept -> Pen& = default;
    ~Pen() noexcept = default;

    /// <summary>
    /// Gets the current stroke color.
    /// 取得畫筆色彩。
    /// </summary>
    /// <returns>Current stroke color. / 目前線條色彩。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetColor() const noexcept -> core::Color {
        return m_color;
    }

    /// <summary>
    /// Sets the stroke color.
    /// 設定畫筆色彩。
    /// </summary>
    /// <param name="color">New stroke color. / 新線條色彩。</param>
    COMPAT_CONSTEXPR_14 auto SetColor(const core::Color color) noexcept -> void {
        m_color = color;
    }

    /// <summary>
    /// Gets the stroke width in pixels.
    /// 取得畫筆寬度。
    /// </summary>
    /// <returns>Line width in pixels. / 線條寬度像素值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetWidth() const noexcept -> float {
        return m_width;
    }

    /// <summary>
    /// Sets the stroke width.
    /// 設定畫筆寬度。
    /// </summary>
    /// <param name="width">New line width (must be >= 0.0f). / 新線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    COMPAT_CONSTEXPR_14 auto SetWidth(const float width) -> void {
        if (width < 0.0f) {
            throw std::invalid_argument("Pen width cannot be negative.");
        }
        m_width = width;
    }

    /// <summary>
    /// Gets the dash style.
    /// 取得虛線樣式。
    /// </summary>
    /// <returns>Current dash style. / 目前虛線樣式。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetDashStyle() const noexcept -> DashStyle {
        return m_dashStyle;
    }

    /// <summary>
    /// Sets the dash style.
    /// 設定虛線樣式。
    /// </summary>
    /// <param name="style">New dash style. / 新虛線樣式。</param>
    COMPAT_CONSTEXPR_14 auto SetDashStyle(const DashStyle style) noexcept -> void {
        m_dashStyle = style;
    }

    /// <summary>
    /// Gets the line cap style.
    /// 取得線段端點樣式。
    /// </summary>
    /// <returns>Current line cap style. / 目前端點樣式。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetLineCap() const noexcept -> LineCap {
        return m_lineCap;
    }

    /// <summary>
    /// Sets the line cap style.
    /// 設定線段端點樣式。
    /// </summary>
    /// <param name="cap">New line cap style. / 新端點樣式。</param>
    COMPAT_CONSTEXPR_14 auto SetLineCap(const LineCap cap) noexcept -> void {
        m_lineCap = cap;
    }

    /// <summary>
    /// Gets the line join style.
    /// 取得線段轉角連接樣式。
    /// </summary>
    /// <returns>Current line join style. / 目前連接樣式。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetLineJoin() const noexcept -> LineJoin {
        return m_lineJoin;
    }

    /// <summary>
    /// Sets the line join style.
    /// 設定線段轉角連接樣式。
    /// </summary>
    /// <param name="join">New line join style. / 新連接樣式。</param>
    COMPAT_CONSTEXPR_14 auto SetLineJoin(const LineJoin join) noexcept -> void {
        m_lineJoin = join;
    }

    /// <summary>
    /// Creates an independent value copy of this pen.
    /// 複製當前畫筆為獨立副本。
    /// </summary>
    /// <returns>Copied Pen value. / 複製的 Pen 值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto Clone() const noexcept -> Pen {
        return *this;
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator==(const Pen& other) const noexcept -> bool {
        return m_color == other.m_color &&
               m_width == other.m_width &&
               m_dashStyle == other.m_dashStyle &&
               m_lineCap == other.m_lineCap &&
               m_lineJoin == other.m_lineJoin;
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator!=(const Pen& other) const noexcept -> bool {
        return !(*this == other);
    }

private:
    // Stroke color (4 bytes) / 線條色彩
    core::Color  m_color{ 0, 0, 0, 255 };
    // Stroke width in pixels (4 bytes) / 線條寬度像素值
    float        m_width{ 1.0f };
    // Line dash pattern (1 byte) / 線條虛線樣式
    DashStyle    m_dashStyle{ DashStyle::Solid };
    // Endpoint cap style (1 byte) / 線段端點樣式
    LineCap      m_lineCap{ LineCap::Flat };
    // Corner join style (1 byte) / 線段轉角連接樣式
    LineJoin     m_lineJoin{ LineJoin::Miter };
    // Explicit alignment padding byte / 顯式對齊填充位元組
    CPPUI_MAYBE_UNUSED std::uint8_t m_reserved{ 0 };
};

static_assert(std::is_trivially_copyable<Pen>::value, "Pen must be trivially_copyable");
static_assert(std::is_trivially_destructible<Pen>::value, "Pen must be trivially_destructible");
static_assert(sizeof(Pen) == 12, "Pen must remain a compact 12-byte POD");
static_assert(alignof(Pen) == 4, "Pen must be 4-byte aligned");

} // namespace graphics
} // namespace cppui
