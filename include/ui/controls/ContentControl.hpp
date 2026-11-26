// filepath: include/ui/controls/ContentControl.hpp
/**
 * @file ContentControl.hpp
 * @brief Base class for controls hosting a single child UIElement or plain text content.
 *        Handles content lifecycle, typography forwarding, measurement, and arrangement.
 *        單內容容器控制項基底類別，支援承載單一子元件 (UIElement) 或純文字內容，
 *        並處理字型屬性同步、尺寸測量與排列配置。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/TextBlock.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Single-content container control (ContentControl).
/// Supports hosting a single child element (Content), either plain text or any UIElement visual node.
/// 單內容容器控制項 (ContentControl)
/// 支援承載單一子元件（Content），內容可為字串文字或任意 UIElement 視覺節點。
/// </summary>
class ContentControl : public Control {
public:
    /// <summary>
    /// Constructs an empty ContentControl.
    /// 建構空白內容控制項。
    /// </summary>
    ContentControl();

    /// <summary>
    /// Constructs a ContentControl with plain text content.
    /// 建構帶有純文字內容之 ContentControl。
    /// </summary>
    /// <param name="text">Display string view. / 顯示字串視圖。</param>
    explicit ContentControl(compat::string_view text);

    /// <summary>
    /// Constructs a ContentControl with a visual child element.
    /// 建構帶有視覺子節點之 ContentControl。
    /// </summary>
    /// <param name="content">Child element smart pointer; must not be nullptr. / 子節點智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when content is nullptr. / 當 content 為 nullptr 時擲出。</exception>
    explicit ContentControl(std::shared_ptr<core::UIElement> content);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ContentControl() override = default;

    /// <summary>
    /// Gets the current content child element.
    /// 取得當前內容節點。
    /// </summary>
    /// <returns>Content element smart pointer, or nullptr if unset. / 內容節點智慧指標，若無內容傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetContent() const noexcept -> std::shared_ptr<core::UIElement> { return m_content; }

    /// <summary>
    /// Sets the visual child element content.
    /// 設定視覺節點內容。
    /// </summary>
    /// <param name="content">Child element smart pointer; must not be nullptr. / 子節點智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when content is nullptr. / 當 content 為 nullptr 時擲出。</exception>
    auto SetContent(std::shared_ptr<core::UIElement> content) -> void;

    /// <summary>
    /// Sets plain text content (automatically wrapped in a TextBlock).
    /// 設定純文字內容 (自動包裝為 TextBlock)。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    auto SetContent(compat::string_view text) -> void;

    /// <summary>
    /// Gets the text string if the hosted content is a TextBlock.
    /// 若內部承載 TextBlock，取得其字串內容。
    /// </summary>
    /// <returns>Content text string view, or empty if not a TextBlock. / 字串視圖。</returns>
    COMPAT_NODISCARD auto GetContentText() const noexcept -> compat::string_view;

    /// <summary>
    /// Updates the hosted TextBlock text or creates a new TextBlock if needed.
    /// 設定內部 TextBlock 字串內容或新建 TextBlock。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    auto SetContentText(compat::string_view text) -> void;

    /// <summary>
    /// Gets content text (polymorphic override of Control::GetText).
    /// 取得內容文字 (多型覆寫 Control::GetText)。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view override;

    /// <summary>
    /// Sets content text (polymorphic override of Control::SetText).
    /// 設定內容文字 (多型覆寫 Control::SetText)。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Sets the font family name and synchronizes hosted content.
    /// 設定字型家族名稱並同步更新內部內容。
    /// </summary>
    /// <param name="family">Font family string view. / 字型家族字串視圖。</param>
    auto SetFontFamily(compat::string_view family) -> void override;

    /// <summary>
    /// Sets the font size and synchronizes hosted content.
    /// 設定字型大小並同步更新內部內容。
    /// </summary>
    /// <param name="size">Font size in pixels. / 字型大小像素值。</param>
    auto SetFontSize(float size) -> void override;

    /// <summary>
    /// Sets the font weight and synchronizes hosted content.
    /// 設定字型粗細並同步更新內部內容。
    /// </summary>
    /// <param name="weight">FontWeight enum value. / FontWeight 列舉值。</param>
    auto SetFontWeight(text::FontWeight weight) -> void override;

    /// <summary>
    /// Sets the font style and synchronizes hosted content.
    /// 設定字型傾斜度並同步更新內部內容。
    /// </summary>
    /// <param name="style">FontStyle enum value. / FontStyle 列舉值。</param>
    auto SetFontStyle(text::FontStyle style) -> void override;

    /// <summary>
    /// Sets the complete FontDescriptor and synchronizes hosted content.
    /// 設定完整字型描述項並同步更新內部內容。
    /// </summary>
    /// <param name="font">FontDescriptor object. / FontDescriptor 物件。</param>
    auto SetFont(const text::FontDescriptor& font) -> void override;

    /// <summary>
    /// Sets the foreground color and synchronizes hosted content.
    /// 設定前景色彩並同步更新內部內容。
    /// </summary>
    /// <param name="fg">Foreground color. / 前景色彩。</param>
    auto SetForeground(core::Color fg) -> void override;

    /// <summary>
    /// Measures the hosted content including Padding and BorderThickness.
    /// 覆寫排版測量階段，計算包含 Padding 與 BorderThickness 之內容所需尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器提供之可用尺寸。</param>
    /// <returns>Desired size. / 元件期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the single child content within the deflated inner bounds.
    /// 覆寫排版排列階段，定位單一子內容至除去內距與邊框後之區域。
    /// </summary>
    /// <param name="finalSize">Final size allocated to this control. / 配置給控制項之最終尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

    /// <summary>
    /// Renders the background and border appearance.
    /// 繪製背景與邊框外觀。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

protected:
    // Single hosted content child element / 承載之單一子內容視覺節點
    std::shared_ptr<core::UIElement> m_content;
};

} // namespace controls
} // namespace cppui
