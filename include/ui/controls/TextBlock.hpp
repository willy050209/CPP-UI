// filepath: include/ui/controls/TextBlock.hpp
/**
 * @file TextBlock.hpp
 * @brief High-performance text layout and display element bridging the text layout pipeline
 *        with support for typography, alignment, wrapping, and trimming.
 *        高效能文字排版與顯示元件，橋接文字排版管線並支援字型、對齊、折行與裁切。
 */

#pragma once

#include <string>
#include "compat/Compat.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextLayout.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace cppui {

namespace theme {
class Theme;
} // namespace theme

namespace controls {

/// <summary>
/// High-performance text layout and display element (TextBlock).
/// Bridges the M3 text layout pipeline with multi-line wrapping, font customization,
/// and exact layout measurement.
/// 高效能文字排版與顯示元件 (TextBlock)
/// 橋接 M3 文字排版管線，支援多行折行、字型變更與精確邊界度量。
/// </summary>
class TextBlock : public core::UIElement {
public:
    /// <summary>
    /// Constructs an empty TextBlock element.
    /// 建構空白文字區塊元件。
    /// </summary>
    TextBlock();

    /// <summary>
    /// Constructs a TextBlock element with initial text content.
    /// 建構具備初始文字之文字區塊元件。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    explicit TextBlock(compat::string_view text);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~TextBlock() override = default;

    /// <summary>
    /// Gets the current display text string view.
    /// 取得當前顯示文字視圖。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view { return m_text; }

    /// <summary>
    /// Sets the display text content.
    /// 設定顯示文字內容。
    /// </summary>
    /// <param name="text">Text string view to display. / 欲顯示之文字字串視圖。</param>
    auto SetText(compat::string_view text) -> void;

    /// <summary>
    /// Gets a const reference to the font descriptor.
    /// 取得字型描述項常數引用。
    /// </summary>
    /// <returns>FontDescriptor const reference. / FontDescriptor 引用。</returns>
    COMPAT_NODISCARD auto GetFont() const noexcept -> const text::FontDescriptor& { return m_font; }

    /// <summary>
    /// Sets the font descriptor.
    /// 設定字型描述項。
    /// </summary>
    /// <param name="font">FontDescriptor object. / FontDescriptor 物件。</param>
    auto SetFont(const text::FontDescriptor& font) -> void;

    /// <summary>
    /// Gets the font size in points/pixels.
    /// 取得字型大小 (pt/px)。
    /// </summary>
    /// <returns>Font size value. / 字型大小數值。</returns>
    COMPAT_NODISCARD auto GetFontSize() const noexcept -> float { return m_font.GetSize(); }

    /// <summary>
    /// Sets the font size.
    /// 設定字型大小。
    /// </summary>
    /// <param name="size">Font size value. / 字型大小數值。</param>
    auto SetFontSize(float size) -> void;

    /// <summary>
    /// Gets the font family name string view.
    /// 取得字型家族名稱。
    /// </summary>
    /// <returns>Font family string view. / 字型家族字串視圖。</returns>
    COMPAT_NODISCARD auto GetFontFamily() const noexcept -> compat::string_view { return m_font.GetFamily(); }

    /// <summary>
    /// Sets the font family name.
    /// 設定字型家族名稱。
    /// </summary>
    /// <param name="family">Font family string view. / 字型家族字串視圖。</param>
    auto SetFontFamily(compat::string_view family) -> void;

    /// <summary>
    /// Gets the font weight.
    /// 取得字型粗細。
    /// </summary>
    /// <returns>FontWeight enum value. / FontWeight 列舉值。</returns>
    COMPAT_NODISCARD auto GetFontWeight() const noexcept -> text::FontWeight { return m_font.GetWeight(); }

    /// <summary>
    /// Sets the font weight.
    /// 設定字型粗細。
    /// </summary>
    /// <param name="weight">FontWeight enum value. / FontWeight 列舉值。</param>
    auto SetFontWeight(text::FontWeight weight) -> void;

    /// <summary>
    /// Gets the font style (normal/italic).
    /// 取得字型樣式 (常規/斜體)。
    /// </summary>
    /// <returns>FontStyle enum value. / FontStyle 列舉值。</returns>
    COMPAT_NODISCARD auto GetFontStyle() const noexcept -> text::FontStyle { return m_font.GetStyle(); }

    /// <summary>
    /// Sets the font style.
    /// 設定字型樣式。
    /// </summary>
    /// <param name="style">FontStyle enum value. / FontStyle 列舉值。</param>
    auto SetFontStyle(text::FontStyle style) -> void;

    /// <summary>
    /// Gets the text foreground color.
    /// 取得文字前景色彩。
    /// </summary>
    /// <returns>Foreground color. / 前景色彩。</returns>
    COMPAT_NODISCARD auto GetForeground() const noexcept -> core::Color { return m_foreground; }

    /// <summary>
    /// Sets the text foreground color.
    /// 設定文字前景色彩。
    /// </summary>
    /// <param name="foreground">Foreground color. / 前景色彩。</param>
    auto SetForeground(core::Color foreground) -> void;

    /// <summary>
    /// Gets the text wrapping mode.
    /// 取得文字折行模式。
    /// </summary>
    /// <returns>TextWrapping enum value. / TextWrapping 列舉值。</returns>
    COMPAT_NODISCARD auto GetTextWrapping() const noexcept -> text::TextWrapping { return m_wrapping; }

    /// <summary>
    /// Sets the text wrapping mode.
    /// 設定文字折行模式。
    /// </summary>
    /// <param name="wrapping">TextWrapping enum value. / TextWrapping 列舉值。</param>
    auto SetTextWrapping(text::TextWrapping wrapping) -> void;

    /// <summary>
    /// Gets the horizontal text alignment mode.
    /// 取得文字對齊方式。
    /// </summary>
    /// <returns>TextAlignment enum value. / TextAlignment 列舉值。</returns>
    COMPAT_NODISCARD auto GetTextAlignment() const noexcept -> text::TextAlignment { return m_alignment; }

    /// <summary>
    /// Sets the horizontal text alignment mode.
    /// 設定文字對齊方式。
    /// </summary>
    /// <param name="alignment">TextAlignment enum value. / TextAlignment 列舉值。</param>
    auto SetTextAlignment(text::TextAlignment alignment) -> void;

    /// <summary>
    /// Gets the text trimming ellipsis mode.
    /// 取得文字裁切省略模式。
    /// </summary>
    /// <returns>TextTrimming enum value. / TextTrimming 列舉值。</returns>
    COMPAT_NODISCARD auto GetTextTrimming() const noexcept -> text::TextTrimming { return m_trimming; }

    /// <summary>
    /// Sets the text trimming ellipsis mode.
    /// 設定文字裁切省略模式。
    /// </summary>
    /// <param name="trimming">TextTrimming enum value. / TextTrimming 列舉值。</param>
    auto SetTextTrimming(text::TextTrimming trimming) -> void;

    /// <summary>
    /// Measures the text layout bounds required for the current text and constraints.
    /// 覆寫尺寸度量，呼叫排版引擎計算文字所需邊界大小。
    /// </summary>
    /// <param name="availableSize">Available size from parent container. / 父容器可用尺寸。</param>
    /// <returns>Desired size for the text layout. / 文字所需期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the text layout onto the drawing context.
    /// 繪製文字佈局至繪圖上下文。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme design tokens to the TextBlock.
    /// 套用主題規格代幣至文字區塊。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 欲套用之 Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void;

private:
    // Text content, font, and layout properties / 文字內容、字型與排版屬性
    std::string           m_text;
    text::FontDescriptor  m_font;
    core::Color           m_foreground{ 255, 255, 255, 255 };
    text::TextWrapping    m_wrapping = text::TextWrapping::NoWrap;
    text::TextAlignment   m_alignment = text::TextAlignment::Left;
    text::TextTrimming    m_trimming = text::TextTrimming::None;

    // Cached text layout and override flags / 快取文字佈局與覆寫旗標
    text::TextLayout      m_textLayout;
    bool                  m_isLayoutDirty = true;
    bool                  m_hasExplicitForeground = false;
    bool                  m_hasExplicitFont = false;
};

} // namespace controls
} // namespace cppui
