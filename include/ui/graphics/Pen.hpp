// filepath: include/ui/graphics/Pen.hpp
/**
 * @file Pen.hpp
 * @brief GDI+-style geometric stroke pen class with Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格幾何畫筆類別，具備 Pimpl 編譯防火牆與執行緒安全自動同步。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

class Brush;

/// <summary>
/// Geometric stroke pen class (Pen).
/// Encapsulates line color, width, dash style, cap, and join styles with internal reader-writer lock synchronization.
/// 幾何圖形輪廓描邊畫筆類別 (Pen)。
/// 封裝線條色彩、粗細、端點與連接處樣式，內建讀寫鎖支援多執行緒並發存取。
/// </summary>
class Pen {
public:
    /// <summary>
    /// Constructs a pen with the specified color and line width.
    /// 以指定色彩與線寬建構畫筆。
    /// </summary>
    /// <param name="color">Stroke color. / 線條色彩。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(core::Color color, float width = 1.0f);

    /// <summary>
    /// Constructs a pen from the specified brush and line width.
    /// 以指定畫刷與線寬建構畫筆。
    /// </summary>
    /// <param name="brush">Brush reference from which color is extracted. / 用以取得色彩的畫刷引用。</param>
    /// <param name="width">Line width (must be >= 0.0f). / 線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    explicit Pen(const Brush& brush, float width = 1.0f);

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source pen instance. / 來源畫筆。</param>
    Pen(const Pen& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue pen instance. / 來源右值畫筆。</param>
    Pen(Pen&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator using deadlock-free dual-lock ordering.
    /// 執行緒安全拷貝賦值運算子，採用雙物件鎖定避免死鎖。
    /// </summary>
    /// <param name="other">Source pen instance. / 來源畫筆。</param>
    /// <returns>Reference to this pen. / 自我引用。</returns>
    auto operator=(const Pen& other) -> Pen&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue pen instance. / 來源右值畫筆。</param>
    /// <returns>Reference to this pen. / 自我引用。</returns>
    auto operator=(Pen&& other) noexcept -> Pen&;

    /// <summary>
    /// Destructor (defined in source file for complete Impl type).
    /// 解構子 (於實作檔中定義以確保完整 Impl 型別)。
    /// </summary>
    ~Pen();

    /// <summary>
    /// Gets the current stroke color.
    /// 取得畫筆色彩。
    /// </summary>
    /// <returns>Current stroke color. / 目前線條色彩。</returns>
    COMPAT_NODISCARD auto GetColor() const -> core::Color;

    /// <summary>
    /// Sets the stroke color.
    /// 設定畫筆色彩。
    /// </summary>
    /// <param name="color">New stroke color. / 新線條色彩。</param>
    auto SetColor(core::Color color) -> void;

    /// <summary>
    /// Gets the stroke width in pixels.
    /// 取得畫筆寬度。
    /// </summary>
    /// <returns>Line width in pixels. / 線條寬度像素值。</returns>
    COMPAT_NODISCARD auto GetWidth() const -> float;

    /// <summary>
    /// Sets the stroke width.
    /// 設定畫筆寬度。
    /// </summary>
    /// <param name="width">New line width (must be >= 0.0f). / 新線條寬度，必須大於或等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when width is less than 0.0f. / 若 width 小於 0.0f 擲出例外。</exception>
    auto SetWidth(float width) -> void;

    /// <summary>
    /// Gets the dash style.
    /// 取得虛線樣式。
    /// </summary>
    /// <returns>Current dash style. / 目前虛線樣式。</returns>
    COMPAT_NODISCARD auto GetDashStyle() const -> DashStyle;

    /// <summary>
    /// Sets the dash style.
    /// 設定虛線樣式。
    /// </summary>
    /// <param name="style">New dash style. / 新虛線樣式。</param>
    auto SetDashStyle(DashStyle style) -> void;

    /// <summary>
    /// Gets the line cap style.
    /// 取得線段端點樣式。
    /// </summary>
    /// <returns>Current line cap style. / 目前端點樣式。</returns>
    COMPAT_NODISCARD auto GetLineCap() const -> LineCap;

    /// <summary>
    /// Sets the line cap style.
    /// 設定線段端點樣式。
    /// </summary>
    /// <param name="cap">New line cap style. / 新端點樣式。</param>
    auto SetLineCap(LineCap cap) -> void;

    /// <summary>
    /// Gets the line join style.
    /// 取得線段轉角連接樣式。
    /// </summary>
    /// <returns>Current line join style. / 目前連接樣式。</returns>
    COMPAT_NODISCARD auto GetLineJoin() const -> LineJoin;

    /// <summary>
    /// Sets the line join style.
    /// 設定線段轉角連接樣式。
    /// </summary>
    /// <param name="join">New line join style. / 新連接樣式。</param>
    auto SetLineJoin(LineJoin join) -> void;

    /// <summary>
    /// Creates an independent clone of this pen.
    /// 複製當前畫筆為獨立副本。
    /// </summary>
    /// <returns>New Pen instance. / 新的 Pen 物件。</returns>
    COMPAT_NODISCARD auto Clone() const -> Pen;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
