// filepath: include/ui/text/TextLayoutEngine.hpp
/**
 * @file TextLayoutEngine.hpp
 * @brief Declares the high-level multiline text layout solver handling line breaking,
 *        trimming, alignment, and text measurement.
 *        宣告高階多行文字排版求解器 (TextLayoutEngine)，處理斷行、修剪、對齊與尺寸測量。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextLayout.hpp"

namespace cppui {
namespace text {

/// <summary>
/// High-level multiline text layout solver.
/// 高階多行排版求解器 (TextLayoutEngine)。
/// </summary>
class TextLayoutEngine {
public:
    /// <summary>
    /// Gets the global TextLayoutEngine singleton instance.
    /// 取得排版引擎全域單例引用。
    /// </summary>
    /// <returns>Reference to the TextLayoutEngine singleton. / TextLayoutEngine 實例引用。</returns>
    static auto Get() -> TextLayoutEngine&;

    /// <summary>
    /// Constructs a TextLayoutEngine instance.
    /// 建構排版引擎實例。
    /// </summary>
    TextLayoutEngine();

    /// <summary>
    /// Destroys the TextLayoutEngine instance.
    /// 解構排版引擎實例。
    /// </summary>
    ~TextLayoutEngine();

    // Non-copyable / 禁止複製
    TextLayoutEngine(const TextLayoutEngine&) = delete;
    auto operator=(const TextLayoutEngine&) -> TextLayoutEngine& = delete;

    /// <summary>
    /// Creates a complete multiline TextLayout from text, font, and layout constraints.
    /// 依據字串、字型與排版約束建立完整多行 TextLayout 物件。
    /// </summary>
    /// <param name="text">Text string view to lay out. / 待排版文字視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="maxWidth">Maximum available width constraint. / 最大可用寬度約束。</param>
    /// <param name="maxHeight">Maximum available height constraint. / 最大可用高度約束。</param>
    /// <param name="alignment">Horizontal alignment mode. / 水平對齊方式。</param>
    /// <param name="wrapping">Line wrapping strategy. / 文字折行策略。</param>
    /// <param name="trimming">Overflow trimming strategy. / 文字修剪省略策略。</param>
    /// <returns>Constructed TextLayout object. / 排版成果 TextLayout 物件。</returns>
    COMPAT_NODISCARD auto CreateLayout(
        compat::string_view text,
        const FontDescriptor& font,
        float maxWidth = 1e9f,
        float maxHeight = 1e9f,
        TextAlignment alignment = TextAlignment::Left,
        TextWrapping wrapping = TextWrapping::WordWrap,
        TextTrimming trimming = TextTrimming::None
    ) const -> TextLayout;

    /// <summary>
    /// Performs fast text dimension measurement for Measure/Arrange passes.
    /// 快速文字尺寸度量 (提供 M4 Measure/Arrange 階段高速查詢)。
    /// </summary>
    /// <param name="text">Text string view to measure. / 待度量文字視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="maxWidth">Maximum available width constraint. / 最大可用寬度約束。</param>
    /// <returns>Required Size dimensions. / 文字所需 Size 寬高尺寸。</returns>
    COMPAT_NODISCARD auto MeasureText(
        compat::string_view text,
        const FontDescriptor& font,
        float maxWidth = 1e9f
    ) const -> core::Size;

private:
    struct Impl; // Forward declaration for Pimpl / Pimpl 前置宣告
    compat::propagate_const<std::unique_ptr<Impl>> m_impl; // Deep const-propagating Pimpl / 深層常數傳播 Pimpl 指標
};

} // namespace text
} // namespace cppui
