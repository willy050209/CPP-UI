// filepath: include/ui/graphics/Brush.hpp
/**
 * @file Brush.hpp
 * @brief Abstract Brush base class and concrete implementations (SolidBrush, LinearGradientBrush, TextureBrush)
 *        with Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格畫刷抽象基底與衍生具體實作 (SolidBrush, LinearGradientBrush, TextureBrush)，
 *        採用 Pimpl 編譯防火牆與執行緒安全同步。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Bitmap;

/// <summary>
/// Abstract base class for geometric fill brushes (Brush).
/// 幾何圖形填色畫刷抽象基底類別 (Brush)。
/// </summary>
class Brush {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~Brush() = default;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷具體型別。
    /// </summary>
    /// <returns>BrushType enumeration value. / BrushType 列舉值。</returns>
    COMPAT_NODISCARD virtual auto GetType() const noexcept -> BrushType = 0;

    /// <summary>
    /// Creates an independent polymorphic clone of this brush.
    /// 複製當前畫刷為獨立多型副本。
    /// </summary>
    /// <returns>Unique pointer to the newly created brush clone. / 新建立之畫刷唯一擁有權指標。</returns>
    COMPAT_NODISCARD virtual auto Clone() const -> std::unique_ptr<Brush> = 0;
};

/// <summary>
/// Solid color fill brush (SolidBrush) with built-in reader-writer lock synchronization.
/// 純色填色畫刷 (SolidBrush)，內建讀寫鎖支援多執行緒並發存取。
/// </summary>
class SolidBrush : public Brush {
public:
    /// <summary>
    /// Constructs a solid brush with the specified color.
    /// 以指定色彩建構純色畫刷。
    /// </summary>
    /// <param name="color">Fill color. / 填色色彩。</param>
    explicit SolidBrush(core::Color color);

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source solid brush. / 來源畫刷。</param>
    SolidBrush(const SolidBrush& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue solid brush. / 來源右值畫刷。</param>
    SolidBrush(SolidBrush&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator.
    /// 執行緒安全拷貝賦值運算子。
    /// </summary>
    /// <param name="other">Source solid brush. / 來源畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(const SolidBrush& other) -> SolidBrush&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue solid brush. / 來源右值畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(SolidBrush&& other) noexcept -> SolidBrush&;

    /// <summary>
    /// Destructor (defined in source file for complete Impl type).
    /// 解構子 (於實作檔中定義以確保完整 Impl 型別)。
    /// </summary>
    ~SolidBrush() override;

    /// <summary>
    /// Gets the current fill color.
    /// 取得填色色彩。
    /// </summary>
    /// <returns>Current fill color. / 目前填色色彩。</returns>
    COMPAT_NODISCARD auto GetColor() const -> core::Color;

    /// <summary>
    /// Sets the fill color.
    /// 設定填色色彩。
    /// </summary>
    /// <param name="color">New fill color. / 新填色色彩。</param>
    auto SetColor(core::Color color) -> void;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::SolidColor.</returns>
    COMPAT_NODISCARD auto GetType() const noexcept -> BrushType override {
        return BrushType::SolidColor;
    }

    /// <summary>
    /// Creates a deep polymorphic clone of this solid brush.
    /// 深拷貝純色畫刷。
    /// </summary>
    /// <returns>Newly created SolidBrush instance. / 新建立之 SolidBrush 物件。</returns>
    COMPAT_NODISCARD auto Clone() const -> std::unique_ptr<Brush> override;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

/// <summary>
/// Linear gradient fill brush (LinearGradientBrush) with built-in reader-writer lock synchronization.
/// 線性漸層填色畫刷 (LinearGradientBrush)，內建讀寫鎖支援多執行緒並發存取。
/// </summary>
class LinearGradientBrush : public Brush {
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

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source linear gradient brush. / 來源畫刷。</param>
    LinearGradientBrush(const LinearGradientBrush& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue linear gradient brush. / 來源右值畫刷。</param>
    LinearGradientBrush(LinearGradientBrush&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator.
    /// 執行緒安全拷貝賦值運算子。
    /// </summary>
    /// <param name="other">Source linear gradient brush. / 來源畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(const LinearGradientBrush& other) -> LinearGradientBrush&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue linear gradient brush. / 來源右值畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(LinearGradientBrush&& other) noexcept -> LinearGradientBrush&;

    /// <summary>
    /// Destructor (defined in source file for complete Impl type).
    /// 解構子 (於實作檔中定義以確保完整 Impl 型別)。
    /// </summary>
    ~LinearGradientBrush() override;

    /// <summary>
    /// Gets the gradient start point.
    /// 取得漸層起始座標。
    /// </summary>
    /// <returns>Start point. / 起始座標點。</returns>
    COMPAT_NODISCARD auto GetStartPoint() const -> core::Point;

    /// <summary>
    /// Sets the gradient start point.
    /// 設定漸層起始座標。
    /// </summary>
    /// <param name="p">New start point. / 新起始座標點。</param>
    auto SetStartPoint(core::Point p) -> void;

    /// <summary>
    /// Gets the gradient end point.
    /// 取得漸層終止座標。
    /// </summary>
    /// <returns>End point. / 終止座標點。</returns>
    COMPAT_NODISCARD auto GetEndPoint() const -> core::Point;

    /// <summary>
    /// Sets the gradient end point.
    /// 設定漸層終止座標。
    /// </summary>
    /// <param name="p">New end point. / 新終止座標點。</param>
    auto SetEndPoint(core::Point p) -> void;

    /// <summary>
    /// Gets the gradient start color.
    /// 取得起始色彩。
    /// </summary>
    /// <returns>Start color. / 起始色彩。</returns>
    COMPAT_NODISCARD auto GetStartColor() const -> core::Color;

    /// <summary>
    /// Sets the gradient start color.
    /// 設定起始色彩。
    /// </summary>
    /// <param name="c">New start color. / 新起始色彩。</param>
    auto SetStartColor(core::Color c) -> void;

    /// <summary>
    /// Gets the gradient end color.
    /// 取得終止色彩。
    /// </summary>
    /// <returns>End color. / 終止色彩。</returns>
    COMPAT_NODISCARD auto GetEndColor() const -> core::Color;

    /// <summary>
    /// Sets the gradient end color.
    /// 設定終止色彩。
    /// </summary>
    /// <param name="c">New end color. / 新終止色彩。</param>
    auto SetEndColor(core::Color c) -> void;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::LinearGradient.</returns>
    COMPAT_NODISCARD auto GetType() const noexcept -> BrushType override {
        return BrushType::LinearGradient;
    }

    /// <summary>
    /// Creates a deep polymorphic clone of this linear gradient brush.
    /// 深拷貝漸層畫刷。
    /// </summary>
    /// <returns>Newly created LinearGradientBrush instance. / 新建立之 LinearGradientBrush 物件。</returns>
    COMPAT_NODISCARD auto Clone() const -> std::unique_ptr<Brush> override;

    /// <summary>
    /// Computes the interpolated color at a 2D coordinate along this linear gradient.
    /// 計算二維座標點於此線性漸層定義下的色彩插值結果。
    /// </summary>
    /// <param name="pt">2D coordinate point. / 二維空間座標點。</param>
    /// <returns>Interpolated color. / 插值計算後之 Color。</returns>
    COMPAT_NODISCARD auto GetColorAt(core::Point pt) const -> core::Color;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

/// <summary>
/// Bitmap texture fill brush (TextureBrush) with built-in reader-writer lock synchronization.
/// 點陣材質填色畫刷 (TextureBrush)，內建讀寫鎖支援多執行緒並發存取。
/// </summary>
class TextureBrush : public Brush {
public:
    /// <summary>
    /// Constructs a texture brush from the specified bitmap image.
    /// 以指定點陣影像建構材質畫刷。
    /// </summary>
    /// <param name="image">Shared pointer to the source texture bitmap. / 材質來源影像共享指標。</param>
    /// <exception cref="std::invalid_argument">Thrown when image is nullptr. / 若 image 為 nullptr 擲出例外。</exception>
    explicit TextureBrush(std::shared_ptr<Bitmap> image);

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source texture brush. / 來源畫刷。</param>
    TextureBrush(const TextureBrush& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue texture brush. / 來源右值畫刷。</param>
    TextureBrush(TextureBrush&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator.
    /// 執行緒安全拷貝賦值運算子。
    /// </summary>
    /// <param name="other">Source texture brush. / 來源畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(const TextureBrush& other) -> TextureBrush&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue texture brush. / 來源右值畫刷。</param>
    /// <returns>Reference to this brush. / 自我引用。</returns>
    auto operator=(TextureBrush&& other) noexcept -> TextureBrush&;

    /// <summary>
    /// Destructor (defined in source file for complete Impl type).
    /// 解構子 (於實作檔中定義以確保完整 Impl 型別)。
    /// </summary>
    ~TextureBrush() override;

    /// <summary>
    /// Gets the texture bitmap shared pointer.
    /// 取得材質影像指標。
    /// </summary>
    /// <returns>Shared pointer to texture Bitmap. / 材質 Bitmap 共享指標。</returns>
    COMPAT_NODISCARD auto GetImage() const -> std::shared_ptr<Bitmap>;

    /// <summary>
    /// Gets the concrete brush type.
    /// 取得畫刷型別。
    /// </summary>
    /// <returns>BrushType::Texture.</returns>
    COMPAT_NODISCARD auto GetType() const noexcept -> BrushType override {
        return BrushType::Texture;
    }

    /// <summary>
    /// Creates a deep polymorphic clone of this texture brush.
    /// 深拷貝材質畫刷。
    /// </summary>
    /// <returns>Newly created TextureBrush instance. / 新建立之 TextureBrush 物件。</returns>
    COMPAT_NODISCARD auto Clone() const -> std::unique_ptr<Brush> override;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
