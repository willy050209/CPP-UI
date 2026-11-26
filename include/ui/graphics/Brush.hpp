// filepath: include/ui/graphics/Brush.hpp
/**
 * @file Brush.hpp
 * @brief Hot/cold split Brush primitives: compact POD SolidBrush, 64-bit pooled handles
 *        (LinearGradientBrush, TextureBrush), and trivially-copyable tagged Brush facade.
 *        冷熱分離畫刷型別：緊湊 POD 純色畫刷 (SolidBrush)、64 位元池化控制碼畫刷
 *        (LinearGradientBrush, TextureBrush) 以及可平凡複製之 Brush 標記聯合外觀。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <type_traits>
#include "compat/Compat.hpp"
#include "ui/core/Attributes.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Bitmap;

/// <summary>
/// Compact 4-byte trivially-copyable solid fill brush (SolidBrush).
/// 緊湊 4 位元組可平凡複製純色填色畫刷 (SolidBrush)。
/// </summary>
class alignas(4) SolidBrush final {
public:
    /// <summary>
    /// Default constructs an opaque black solid brush.
    /// 預設建構不透明黑色純色畫刷。
    /// </summary>
    COMPAT_CONSTEXPR SolidBrush() noexcept = default;

    /// <summary>
    /// Constructs a solid brush with the specified color.
    /// 以指定色彩建構純色畫刷。
    /// </summary>
    /// <param name="color">Fill color. / 填色色彩。</param>
    COMPAT_CONSTEXPR explicit SolidBrush(const core::Color color) noexcept
        : m_color(color) {}

    SolidBrush(const SolidBrush&) noexcept = default;
    SolidBrush(SolidBrush&&) noexcept = default;
    auto operator=(const SolidBrush&) noexcept -> SolidBrush& = default;
    auto operator=(SolidBrush&&) noexcept -> SolidBrush& = default;
    ~SolidBrush() noexcept = default;

    /// <summary>
    /// Gets the current fill color.
    /// 取得填色色彩。
    /// </summary>
    /// <returns>Current fill color. / 目前填色色彩。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetColor() const noexcept -> core::Color {
        return m_color;
    }

    /// <summary>
    /// Sets the fill color.
    /// 設定填色色彩。
    /// </summary>
    /// <param name="color">New fill color. / 新填色色彩。</param>
    COMPAT_CONSTEXPR_14 auto SetColor(const core::Color color) noexcept -> void {
        m_color = color;
    }

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::SolidColor.</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetType() const noexcept -> BrushType {
        return BrushType::SolidColor;
    }

    /// <summary>
    /// Creates an independent value copy of this solid brush.
    /// 複製純色畫刷為獨立值副本。
    /// </summary>
    /// <returns>Copied SolidBrush value. / 複製之 SolidBrush 值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto Clone() const noexcept -> SolidBrush {
        return *this;
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator==(const SolidBrush& other) const noexcept -> bool {
        return m_color == other.m_color;
    }

    COMPAT_NODISCARD COMPAT_CONSTEXPR auto operator!=(const SolidBrush& other) const noexcept -> bool {
        return m_color != other.m_color;
    }

private:
    // Solid fill color (4 bytes) / 純色填色色彩
    core::Color m_color{ 0, 0, 0, 255 };
};

static_assert(std::is_trivially_copyable<SolidBrush>::value, "SolidBrush must be trivially_copyable");
static_assert(std::is_trivially_destructible<SolidBrush>::value, "SolidBrush must be trivially_destructible");
static_assert(sizeof(SolidBrush) == 4, "SolidBrush must be a compact 4-byte POD");
static_assert(alignof(SolidBrush) == 4, "SolidBrush must be 4-byte aligned");

/// <summary>
/// Linear gradient fill brush (LinearGradientBrush) encapsulating a 64-bit handle into GraphicsResourcePool.
/// 線性漸層填色畫刷 (LinearGradientBrush)，封裝指向 GraphicsResourcePool 之 64 位元世代控制碼。
/// </summary>
class alignas(8) LinearGradientBrush final {
public:
    /// <summary>
    /// Constructs a linear gradient brush from start/end points and two colors.
    /// 依據起訖座標與雙色建立線性漸層畫刷。
    /// </summary>
    /// <param name="p1">Gradient start point. / 漸層起始座標。</param>
    /// <param name="p2">Gradient end point. / 漸層終止座標。</param>
    /// <param name="c1">Start color. / 起始色彩。</param>
    /// <param name="c2">End color. / 終止色彩。</param>
    LinearGradientBrush(core::Point p1, core::Point p2, core::Color c1, core::Color c2);

    /// <summary>
    /// Constructs a linear gradient brush from a bounding rectangle, two colors, and a rotation angle.
    /// 依據矩形區域、雙色與旋轉角度建立線性漸層畫刷。
    /// </summary>
    /// <param name="rect">Bounding rectangle covered by the gradient. / 漸層覆蓋矩形。</param>
    /// <param name="c1">Start color. / 起始色彩。</param>
    /// <param name="c2">End color. / 終止色彩。</param>
    /// <param name="angleDegrees">Gradient angle in degrees (0-360). / 漸層角度 (0~360度)。</param>
    LinearGradientBrush(const core::Rect& rect, core::Color c1, core::Color c2, float angleDegrees);

    LinearGradientBrush(const LinearGradientBrush&) noexcept = default;
    LinearGradientBrush(LinearGradientBrush&&) noexcept = default;
    auto operator=(const LinearGradientBrush&) noexcept -> LinearGradientBrush& = default;
    auto operator=(LinearGradientBrush&&) noexcept -> LinearGradientBrush& = default;
    ~LinearGradientBrush() noexcept = default;

    /// <summary>
    /// Returns the underlying 64-bit generational resource handle.
    /// 取得底層 64 位元世代資源控制碼。
    /// </summary>
    /// <returns>64-bit resource handle. / 64 位元資源控制碼。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetHandle() const noexcept -> std::uint64_t {
        return m_handle;
    }

    /// <summary>Gets the gradient start point. / 取得漸層起始座標。</summary>
    COMPAT_NODISCARD auto GetStartPoint() const noexcept -> core::Point;

    /// <summary>Sets the gradient start point in the resource pool. / 設定漸層起始座標。</summary>
    auto SetStartPoint(core::Point p) -> void;

    /// <summary>Gets the gradient end point. / 取得漸層終止座標。</summary>
    COMPAT_NODISCARD auto GetEndPoint() const noexcept -> core::Point;

    /// <summary>Sets the gradient end point in the resource pool. / 設定漸層終止座標。</summary>
    auto SetEndPoint(core::Point p) -> void;

    /// <summary>Gets the gradient start color. / 取得起始色彩。</summary>
    COMPAT_NODISCARD auto GetStartColor() const noexcept -> core::Color;

    /// <summary>Sets the gradient start color in the resource pool. / 設定起始色彩。</summary>
    auto SetStartColor(core::Color c) -> void;

    /// <summary>Gets the gradient end color. / 取得終止色彩。</summary>
    COMPAT_NODISCARD auto GetEndColor() const noexcept -> core::Color;

    /// <summary>Sets the gradient end color in the resource pool. / 設定終止色彩。</summary>
    auto SetEndColor(core::Color c) -> void;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::LinearGradient.</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetType() const noexcept -> BrushType {
        return BrushType::LinearGradient;
    }

    /// <summary>
    /// Allocates an independent clone in GraphicsResourcePool.
    /// 於資源池配置獨立深拷貝副本。
    /// </summary>
    /// <returns>New LinearGradientBrush handle. / 新 LinearGradientBrush 控制碼。</returns>
    COMPAT_NODISCARD auto Clone() const -> LinearGradientBrush;

    /// <summary>
    /// Releases the underlying pool slot and invalidates this handle.
    /// 釋放底層資源池槽位並使此控制碼失效。
    /// </summary>
    auto Release() noexcept -> void;

    /// <summary>
    /// Computes the interpolated color at a 2D coordinate along this linear gradient.
    /// 計算二維座標點於此線性漸層定義下的色彩插值結果。
    /// </summary>
    /// <param name="pt">2D coordinate point. / 二維空間座標點。</param>
    /// <returns>Interpolated color. / 插值計算後之 Color。</returns>
    COMPAT_NODISCARD auto GetColorAt(core::Point pt) const noexcept -> core::Color;

private:
    explicit LinearGradientBrush(const std::uint64_t rawHandle) noexcept
        : m_handle(rawHandle) {}

    // 64-bit generational handle into GraphicsResourcePool / 指向資源池之 64 位元世代控制碼
    std::uint64_t m_handle{ 0 };
};

static_assert(std::is_trivially_copyable<LinearGradientBrush>::value, "LinearGradientBrush must be trivially_copyable");
static_assert(std::is_trivially_destructible<LinearGradientBrush>::value, "LinearGradientBrush must be trivially_destructible");
static_assert(sizeof(LinearGradientBrush) == 8, "LinearGradientBrush must be 8 bytes");
static_assert(alignof(LinearGradientBrush) == 8, "LinearGradientBrush must be 8-byte aligned");

/// <summary>
/// Bitmap texture fill brush (TextureBrush) encapsulating a 64-bit handle into GraphicsResourcePool.
/// 點陣材質填色畫刷 (TextureBrush)，封裝指向 GraphicsResourcePool 之 64 位元世代控制碼。
/// </summary>
class alignas(8) TextureBrush final {
public:
    /// <summary>
    /// Constructs a texture brush from the specified bitmap image.
    /// 以指定點陣影像建構材質畫刷。
    /// </summary>
    /// <param name="image">Shared pointer to the source texture bitmap. / 材質來源影像共享指標。</param>
    /// <exception cref="std::invalid_argument">Thrown when image is nullptr. / 若 image 為 nullptr 擲出例外。</exception>
    explicit TextureBrush(std::shared_ptr<Bitmap> image);

    TextureBrush(const TextureBrush&) noexcept = default;
    TextureBrush(TextureBrush&&) noexcept = default;
    auto operator=(const TextureBrush&) noexcept -> TextureBrush& = default;
    auto operator=(TextureBrush&&) noexcept -> TextureBrush& = default;
    ~TextureBrush() noexcept = default;

    /// <summary>
    /// Returns the underlying 64-bit generational resource handle.
    /// 取得底層 64 位元世代資源控制碼。
    /// </summary>
    /// <returns>64-bit resource handle. / 64 位元資源控制碼。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetHandle() const noexcept -> std::uint64_t {
        return m_handle;
    }

    /// <summary>
    /// Gets the texture bitmap shared pointer from the resource pool.
    /// 自資源池取得材質影像指標。
    /// </summary>
    /// <returns>Shared pointer to texture Bitmap, or nullptr if stale. / 材質 Bitmap 共享指標。</returns>
    COMPAT_NODISCARD auto GetImage() const noexcept -> std::shared_ptr<Bitmap>;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::Texture.</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetType() const noexcept -> BrushType {
        return BrushType::Texture;
    }

    /// <summary>
    /// Allocates an independent clone in GraphicsResourcePool.
    /// 於資源池配置獨立深拷貝副本。
    /// </summary>
    /// <returns>New TextureBrush handle. / 新 TextureBrush 控制碼。</returns>
    COMPAT_NODISCARD auto Clone() const -> TextureBrush;

    /// <summary>
    /// Releases the underlying pool slot and invalidates this handle.
    /// 釋放底層資源池槽位並使此控制碼失效。
    /// </summary>
    auto Release() noexcept -> void;

private:
    explicit TextureBrush(const std::uint64_t rawHandle) noexcept
        : m_handle(rawHandle) {}

    // 64-bit generational handle into GraphicsResourcePool / 指向資源池之 64 位元世代控制碼
    std::uint64_t m_handle{ 0 };
};

static_assert(std::is_trivially_copyable<TextureBrush>::value, "TextureBrush must be trivially_copyable");
static_assert(std::is_trivially_destructible<TextureBrush>::value, "TextureBrush must be trivially_destructible");
static_assert(sizeof(TextureBrush) == 8, "TextureBrush must be 8 bytes");
static_assert(alignof(TextureBrush) == 8, "TextureBrush must be 8-byte aligned");

/// <summary>
/// Non-polymorphic trivially-copyable Brush value facade unifying SolidBrush, LinearGradientBrush, and TextureBrush
/// without virtual dispatch or heap allocation.
/// 非多型可平凡複製畫刷統一外觀值型別 (Brush)，無虛函式表與堆積配置地統一封裝純色、漸層與紋理畫刷。
/// </summary>
class alignas(8) Brush final {
public:
    /// <summary>Default constructs an opaque black solid brush facade. / 預設建構黑色純色畫刷。</summary>
    COMPAT_CONSTEXPR Brush() noexcept = default;

    /// <summary>Explicitly constructs from a SolidBrush value. / 由 SolidBrush 值顯式建構。</summary>
    COMPAT_CONSTEXPR explicit Brush(const SolidBrush solid) noexcept
        : m_handle(0)
        , m_solidColor(solid.GetColor())
        , m_type(BrushType::SolidColor) {}

    /// <summary>Explicitly constructs from a LinearGradientBrush handle. / 由 LinearGradientBrush 控制碼顯式建構。</summary>
    explicit Brush(const LinearGradientBrush gradient) noexcept
        : m_handle(gradient.GetHandle())
        , m_solidColor(core::Color(0, 0, 0, 255))
        , m_type(BrushType::LinearGradient) {}

    /// <summary>Explicitly constructs from a TextureBrush handle. / 由 TextureBrush 控制碼顯式建構。</summary>
    explicit Brush(const TextureBrush texture) noexcept
        : m_handle(texture.GetHandle())
        , m_solidColor(core::Color(0, 0, 0, 255))
        , m_type(BrushType::Texture) {}

    /// <summary>Explicitly constructs a solid color brush facade. / 以指定純色建構。</summary>
    COMPAT_CONSTEXPR explicit Brush(const core::Color color) noexcept
        : m_handle(0)
        , m_solidColor(color)
        , m_type(BrushType::SolidColor) {}

    Brush(const Brush&) noexcept = default;
    Brush(Brush&&) noexcept = default;
    auto operator=(const Brush&) noexcept -> Brush& = default;
    auto operator=(Brush&&) noexcept -> Brush& = default;
    ~Brush() noexcept = default;

    /// <summary>Gets the concrete brush type. / 取得畫刷具體型別。</summary>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetType() const noexcept -> BrushType {
        return m_type;
    }

    /// <summary>Gets the stored solid color when GetType() == BrushType::SolidColor. / 取得純色色彩。</summary>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetSolidColor() const noexcept -> core::Color {
        return m_solidColor;
    }

    /// <summary>Gets the 64-bit pool handle for gradient or texture brushes. / 取得漸層或紋理之 64 位元控制碼。</summary>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto GetHandle() const noexcept -> std::uint64_t {
        return m_handle;
    }

    /// <summary>
    /// Resolves a representative solid color (exact for SolidBrush, start color for LinearGradientBrush).
    /// 擷取畫刷之代表性純色。
    /// </summary>
    COMPAT_NODISCARD auto GetRepresentativeColor() const noexcept -> core::Color;

    /// <summary>Creates a value copy of this brush facade. / 複製畫刷外觀值。</summary>
    COMPAT_NODISCARD COMPAT_CONSTEXPR auto Clone() const noexcept -> Brush {
        return *this;
    }

private:
    std::uint64_t m_handle{ 0 };
    core::Color   m_solidColor{ 0, 0, 0, 255 };
    BrushType     m_type{ BrushType::SolidColor };
    CPPUI_MAYBE_UNUSED std::uint8_t  m_reserved[3]{ 0, 0, 0 };
};

static_assert(std::is_trivially_copyable<Brush>::value, "Brush must be trivially_copyable");
static_assert(std::is_trivially_destructible<Brush>::value, "Brush must be trivially_destructible");
static_assert(sizeof(Brush) == 16, "Brush must remain a compact 16-byte value");
static_assert(alignof(Brush) == 8, "Brush must be 8-byte aligned");

} // namespace graphics
} // namespace cppui
