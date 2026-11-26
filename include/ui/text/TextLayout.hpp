// filepath: include/ui/text/TextLayout.hpp
/**
 * @file TextLayout.hpp
 * @brief Declares multiline text layout results providing geometric metrics,
 *        line slicing, and hit-testing capabilities.
 *        宣告多行文字排版成果物件，提供文字幾何度量、行資訊與命中測試 (HitTest)。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextShaper.hpp"

namespace cppui {
namespace text {

// Horizontal paragraph text alignment.
// 段落水平對齊方式。
enum class TextAlignment : std::uint8_t {
    Left    = 0, // Left / leading alignment / 靠左對齊
    Center  = 1, // Center alignment / 置中對齊
    Right   = 2, // Right / trailing alignment / 靠右對齊
    Justify = 3  // Justified alignment / 左右對齊
};

// Automatic line wrapping policy.
// 自動折行策略。
enum class TextWrapping : std::uint8_t {
    NoWrap        = 0, // Disable automatic wrapping / 不自動折行
    WordWrap      = 1, // Wrap at word and UAX #14 break boundaries / 優先依單詞與斷行機會折行
    CharacterWrap = 2  // Hard wrap at character boundaries / 字元級硬折行
};

// Text overflow trimming policy (ellipsis).
// 超出邊界之文字裁剪修剪策略 (Ellipsis)。
enum class TextTrimming : std::uint8_t {
    None              = 0, // Clip or overflow directly / 直接裁切或溢出
    CharacterEllipsis = 1, // Insert ellipsis at character granularity / 字元級加入省略號 (...)
    WordEllipsis      = 2  // Insert ellipsis at word granularity / 單詞級加入省略號 (...)
};

/// <summary>
/// Geometric metrics for a single laid-out text line.
/// 排版產出的單行文字幾何度量資訊 (TextLine)。
/// </summary>
struct TextLine {
    std::size_t startIndex = 0;     // Starting index in the source string / 在原始字串中的起始索引
    std::size_t length     = 0;     // Character/byte length of this line / 此行的字串長度
    core::Rect  bounds;             // Bounding box in layout coordinates / 此行文字在佈局座標系中的包圍盒矩形
    float       baseline   = 0.0f;  // Baseline Y offset / 基線 Y 座標 (相對於此行頂部或佈局頂部)
    bool        isWrapped  = false; // True if soft-wrapped / 是否為軟折行行
};

/// <summary>
/// Result of a point-based hit test on a text layout.
/// 文字點擊與命中測試結果 (TextHitTestResult)。
/// </summary>
struct TextHitTestResult {
    std::size_t textPosition  = 0;     // Hit character/code-unit position / 命中的字元索引
    bool        isTrailingHit = false; // True if trailing half of glyph was hit / 是否命中該字元的後半部 (決定游標繪製於前或後)
    bool        isInside      = false; // True if point fell inside text bounds / 是否精確點擊在文字包圍盒內
    core::Rect  cursorRect;            // Recommended caret rectangle / 推薦的游標繪製矩形 (通常寬 1~2px，高為行高)
};

/// <summary>
/// Complete multiline text layout result object with shared O(1) copy semantics.
/// 完整多行文字排版成果物件 (TextLayout)，支援 O(1) 共享底層狀態複製。
/// </summary>
class TextLayout {
public:
    /// <summary>
    /// Default constructor creating an empty TextLayout.
    /// 預設建構子。
    /// </summary>
    TextLayout();

    /// <summary>
    /// Destroys the TextLayout instance.
    /// 解構子。
    /// </summary>
    ~TextLayout();

    // Shared-ownership copy semantics (O(1) sharing of layout state)
    // 支援拷貝與共享所有權 (O(1) 共享底層排版狀態)
    TextLayout(const TextLayout& other);
    auto operator=(const TextLayout& other) -> TextLayout&;

    // Move semantics / 支援移動語意
    TextLayout(TextLayout&& other) noexcept;
    auto operator=(TextLayout&& other) noexcept -> TextLayout&;

    /// <summary>
    /// Gets the overall laid-out size in DIP floating-point units.
    /// 取得排版總體寬高尺寸 (以 DIP 浮點數表示)。
    /// </summary>
    /// <returns>Laid-out Size dimensions. / Size 寬高尺寸。</returns>
    COMPAT_NODISCARD auto GetSize() const noexcept -> core::Size;

    /// <summary>
    /// Gets the total number of laid-out lines.
    /// 取得總行數。
    /// </summary>
    /// <returns>Number of lines. / 行數數值。</returns>
    COMPAT_NODISCARD auto GetLineCount() const noexcept -> std::size_t;

    /// <summary>
    /// Gets a read-only span view of all laid-out lines.
    /// 取得所有已排版行的切片視圖。
    /// </summary>
    /// <returns>Read-only span of TextLine. / TextLine 唯讀切片視圖。</returns>
    COMPAT_NODISCARD auto GetLines() const noexcept -> compat::span<const TextLine>;

    /// <summary>
    /// Performs hit-testing at a local coordinate to determine text position and caret geometry.
    /// 依座標執行命中測試，查詢對應之字元索引與游標幾何。
    /// </summary>
    /// <param name="point">Local hit-test coordinate. / 點擊命中之局部座標。</param>
    /// <returns>Hit-test result structure. / TextHitTestResult 結果結構。</returns>
    COMPAT_NODISCARD auto HitTestPoint(core::Point point) const -> TextHitTestResult;

    /// <summary>
    /// Queries the caret geometry rectangle for a given character/code-unit position.
    /// 依字元索引查詢其游標幾何矩形 (用於繪製閃爍插入游標)。
    /// </summary>
    /// <param name="textPosition">Character/code-unit position. / 字元索引。</param>
    /// <returns>Caret geometry rectangle. / 游標幾何矩形。</returns>
    COMPAT_NODISCARD auto HitTestTextPosition(std::size_t textPosition) const -> core::Rect;

    /// <summary>
    /// Gets the original laid-out text string view.
    /// 取得原始排版文字。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view;

    /// <summary>
    /// Gets the font descriptor used for this layout.
    /// 取得字型設定。
    /// </summary>
    /// <returns>Const reference to FontDescriptor. / FontDescriptor 常數引用。</returns>
    COMPAT_NODISCARD auto GetFont() const noexcept -> const FontDescriptor&;

    /// <summary>
    /// Gets the backend native layout handle (e.g., IDWriteTextLayout* or TextLayout::Impl*).
    /// 內部或後端專用句柄存取。
    /// </summary>
    /// <returns>Opaque native handle pointer. / 原生排版控制代碼。</returns>
    COMPAT_NODISCARD auto GetNativeHandle() const noexcept -> void*;

    // Internal Pimpl construction helper / 內部建構輔助 (PImpl)
    struct Impl;
    /// <summary>
    /// Constructs a TextLayout from an existing shared Impl pointer.
    /// 由既有的共享 Impl 指標建構 TextLayout。
    /// </summary>
    /// <param name="impl">Shared implementation pointer. / 共享實作指標。</param>
    explicit TextLayout(std::shared_ptr<Impl> impl);

private:
    std::shared_ptr<Impl> m_impl; // Shared layout implementation state / 共享排版實作狀態
};

} // namespace text
} // namespace cppui
