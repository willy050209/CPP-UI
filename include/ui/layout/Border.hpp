// filepath: include/ui/layout/Border.hpp
/**
 * @file Border.hpp
 * @brief Declares Border, a single-child decorator container supporting background fill,
 *        border brush, border thickness, corner radius, and inner padding.
 *        宣告 Border 單一子元件裝飾容器，支援背景填色、邊框筆刷、邊框粗細、圓角半徑與內距留白。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include "compat/Compat.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Single-child decorator container supporting background, border brush, thickness, corner radius, and padding.
/// 單一內容裝飾框容器 (Border)，提供背景填色、邊框筆刷、邊框粗細、圓角半徑與內部留白 (Padding)。
/// </summary>
class Border : public core::UIElement {
public:
    /// <summary>
    /// Constructs a default Border container.
    /// 預設建構 Border 容器。
    /// </summary>
    Border() = default;

    /// <summary>
    /// Virtual destructor for Border.
    /// Border 虛擬解構子。
    /// </summary>
    ~Border() override = default;

    /// <summary>
    /// Gets the raw pointer to the hosted child element.
    /// 取得當前承載之子元件裸指標。
    /// </summary>
    /// <returns>Child pointer, or nullptr if none is set. / 子元件指標，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetChild() const noexcept -> core::UIElement* { return m_child.get(); }

    /// <summary>
    /// Sets the decorated child element.
    /// 設定內部裝飾之子元件。
    /// </summary>
    /// <param name="child">Smart pointer to the child element; must not be nullptr. / 子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when child is nullptr. / 當 child 為 nullptr 時擲出。</exception>
    auto SetChild(std::shared_ptr<core::UIElement> child) -> void;

    /// <summary>
    /// Gets the background fill color.
    /// 取得背景填色色彩。
    /// </summary>
    /// <returns>Background color. / 背景色彩。</returns>
    COMPAT_NODISCARD auto GetBackground() const noexcept -> core::Color { return m_background; }

    /// <summary>
    /// Sets the background fill color.
    /// 設定背景填色色彩。
    /// </summary>
    /// <param name="background">Background color. / 背景色彩。</param>
    auto SetBackground(core::Color background) -> void;

    /// <summary>
    /// Gets the border brush color.
    /// 取得邊框筆刷色彩。
    /// </summary>
    /// <returns>Border brush color. / 邊框筆刷色彩。</returns>
    COMPAT_NODISCARD auto GetBorderBrush() const noexcept -> core::Color { return m_borderBrush; }

    /// <summary>
    /// Sets the border brush color.
    /// 設定邊框筆刷色彩。
    /// </summary>
    /// <param name="borderBrush">Border brush color. / 邊框筆刷色彩。</param>
    auto SetBorderBrush(core::Color borderBrush) -> void;

    /// <summary>
    /// Gets the border thickness.
    /// 取得邊框厚度。
    /// </summary>
    /// <returns>Border Thickness object. / 邊框 Thickness 物件。</returns>
    COMPAT_NODISCARD auto GetBorderThickness() const noexcept -> core::Thickness { return m_borderThickness; }

    /// <summary>
    /// Sets the border thickness.
    /// 設定邊框厚度。
    /// </summary>
    /// <param name="thickness">Border thickness. / 邊框厚度。</param>
    auto SetBorderThickness(const core::Thickness& thickness) -> void;

    /// <summary>
    /// Gets the inner padding thickness.
    /// 取得內部留白厚度 (Padding)。
    /// </summary>
    /// <returns>Padding Thickness object. / 內距 Thickness 物件。</returns>
    COMPAT_NODISCARD auto GetPadding() const noexcept -> core::Thickness { return m_padding; }

    /// <summary>
    /// Sets the inner padding thickness.
    /// 設定內部留白厚度。
    /// </summary>
    /// <param name="padding">Inner padding thickness. / 內部留白厚度。</param>
    auto SetPadding(const core::Thickness& padding) -> void;

    /// <summary>
    /// Gets the corner radius in pixels.
    /// 取得圓角半徑。
    /// </summary>
    /// <returns>Corner radius in pixels. / 圓角半徑像素值。</returns>
    COMPAT_NODISCARD auto GetCornerRadius() const noexcept -> float { return m_cornerRadius; }

    /// <summary>
    /// Sets the corner radius in pixels.
    /// 設定圓角半徑。
    /// </summary>
    /// <param name="cornerRadius">Corner radius in pixels. / 圓角半徑像素值。</param>
    auto SetCornerRadius(float cornerRadius) -> void;

    /// <summary>
    /// Measures the child element and adds border and padding insets.
    /// 覆寫尺寸度量，將子元件度量尺寸疊加邊框與內距厚度。
    /// </summary>
    /// <param name="availableSize">Available layout size. / 可用尺寸。</param>
    /// <returns>Desired size of the border container. / 容器期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the child element inside the deflated border and padding bounds.
    /// 覆寫尺寸排列，扣除邊框與內距後佈局內部子節點。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the border background and edge strokes.
    /// 繪製邊框容器背景與圓角框線。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

private:
    // Hosted child element / 承載之單一子元件
    std::shared_ptr<core::UIElement> m_child = nullptr;
    // Background fill color / 背景填色
    core::Color                      m_background = core::Colors::Transparent;
    // Border stroke color / 邊框筆刷顏色
    core::Color                      m_borderBrush = core::Colors::Transparent;
    // Border edge thickness / 邊框四邊厚度
    core::Thickness                  m_borderThickness{ 0.0f, 0.0f, 0.0f, 0.0f };
    // Inner padding thickness / 內部留白厚度
    core::Thickness                  m_padding{ 0.0f, 0.0f, 0.0f, 0.0f };
    // Corner radius in pixels / 圓角半徑像素
    float                            m_cornerRadius = 0.0f;
};

} // namespace layout
} // namespace cppui
