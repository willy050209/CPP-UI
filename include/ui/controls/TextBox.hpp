// filepath: include/ui/controls/TextBox.hpp
/**
 * @file TextBox.hpp
 * @brief Declares single-line TextBox input control supporting keyboard editing, selection, clipboard operations, IME composition, and layout caching.
 *        宣告單行文字編輯輸入框 (TextBox)，支援鍵盤互動、文字選取、剪貼簿操作、IME 組字及排版快取。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextLayout.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Single-line text editor control (TextBox) supporting pointer click caret placement,
/// drag selection, multi-click selection, keyboard input, IME composition, placeholder text, and focus border glow.
/// 單行文字編輯輸入框 (TextBox)，支援滑鼠點擊獲焦定位、拖曳框選、多擊選取、鍵盤即時輸入、
/// 退格刪除、方向鍵游標移動、佔位提示字 (Placeholder) 與焦點外框光暈。
/// </summary>
class TextBox : public Control {
public:
    static const input::RoutedEvent TextChangedEvent;

    /// <summary>
    /// Constructs an empty TextBox control.
    /// 建構空白文字編輯輸入框。
    /// </summary>
    TextBox();

    /// <summary>
    /// Constructs a TextBox with the specified placeholder text.
    /// 建構具備提示文字之文字編輯輸入框。
    /// </summary>
    /// <param name="placeholder">Placeholder text view. / 佔位提示字串視圖。</param>
    explicit TextBox(compat::string_view placeholder);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~TextBox() override;

    /// <summary>
    /// Gets a view of the current input text.
    /// 取得當前輸入之文字視圖。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view override { return m_text; }

    /// <summary>
    /// Sets the text content of the TextBox.
    /// 設定文字編輯輸入框之文字內容。
    /// </summary>
    /// <param name="text">Text string view to assign. / 欲設定之字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Inserts text at the current caret position (replacing any active selection).
    /// 於當前游標位置插入文字。
    /// </summary>
    /// <param name="text">Text string view to insert. / 欲插入之字串視圖。</param>
    auto InsertText(compat::string_view text) -> void;

    /// <summary>
    /// Gets the placeholder text view.
    /// 取得佔位提示字串視圖。
    /// </summary>
    /// <returns>Placeholder string view. / 提示字串視圖。</returns>
    COMPAT_NODISCARD auto GetPlaceholder() const noexcept -> compat::string_view { return m_placeholder; }

    /// <summary>
    /// Sets the placeholder text displayed when empty.
    /// 設定佔位提示字串。
    /// </summary>
    /// <param name="placeholder">Placeholder string view. / 佔位提示字串視圖。</param>
    auto SetPlaceholder(compat::string_view placeholder) -> void;

    /// <summary>
    /// Gets the current caret byte index within the text.
    /// 取得文字游標所在之字元索引。
    /// </summary>
    /// <returns>Caret byte index. / 游標字元索引。</returns>
    COMPAT_NODISCARD auto GetCaretIndex() const noexcept -> std::size_t { return m_caretIndex; }

    /// <summary>
    /// Sets the caret byte index within the text.
    /// 設定文字游標所在之字元索引。
    /// </summary>
    /// <param name="index">Target caret index. / 游標字元索引。</param>
    auto SetCaretIndex(std::size_t index) -> void;

    /// <summary>
    /// Gets the bounding rectangle of the caret or IME composition cursor in local coordinates.
    /// 取得文字編輯輸入框內部游標或組字游標之邊界矩形 (相對於本元件局部座標)。
    /// </summary>
    /// <returns>Local caret rectangle. / 游標局部矩形。</returns>
    COMPAT_NODISCARD auto GetCaretRect() const -> core::Rect;

    /// <summary>
    /// Gets the current IME composition string view.
    /// 取得目前 IME 組字字串。
    /// </summary>
    /// <returns>Composition string view. / 組字字串視圖。</returns>
    COMPAT_NODISCARD auto GetCompositionText() const noexcept -> compat::string_view { return m_compositionText; }

    /// <summary>
    /// Gets the current IME composition cursor offset in bytes.
    /// 取得目前 IME 組字游標在組字串中的字元偏移量。
    /// </summary>
    /// <returns>Composition cursor offset. / 組字游標字元偏移。</returns>
    COMPAT_NODISCARD auto GetCompositionCursor() const noexcept -> std::int32_t { return m_compositionCursor; }

    /// <summary>
    /// Gets the font size in pixels.
    /// 取得字型大小。
    /// </summary>
    /// <returns>Font size in pixels. / 字型大小像素值。</returns>
    COMPAT_NODISCARD auto GetFontSize() const noexcept -> float { return m_font.GetSize(); }

    /// <summary>
    /// Sets the font size in pixels and invalidates cached text layouts.
    /// 設定字型大小並使文字排版快取失效。
    /// </summary>
    /// <param name="size">Font size in pixels. / 字型大小像素值。</param>
    auto SetFontSize(float size) -> void override;

    /// <summary>
    /// Gets the font family name.
    /// 取得字型家族名稱。
    /// </summary>
    /// <returns>Font family string view. / 字型家族字串視圖。</returns>
    COMPAT_NODISCARD auto GetFontFamily() const noexcept -> compat::string_view { return m_font.GetFamily(); }

    /// <summary>
    /// Sets the font family name and invalidates cached text layouts.
    /// 設定字型家族名稱並使文字排版快取失效。
    /// </summary>
    /// <param name="family">Font family string view. / 字型家族字串視圖。</param>
    auto SetFontFamily(compat::string_view family) -> void override;

    /// <summary>
    /// Gets the placeholder text color.
    /// 取得佔位提示字色彩。
    /// </summary>
    /// <returns>Placeholder color. / 提示字色彩。</returns>
    COMPAT_NODISCARD auto GetPlaceholderColor() const noexcept -> core::Color { return m_placeholderColor; }

    /// <summary>
    /// Sets the placeholder text color.
    /// 設定佔位提示字色彩。
    /// </summary>
    /// <param name="color">Placeholder color. / 提示字色彩。</param>
    auto SetPlaceholderColor(core::Color color) -> void;

    /// <summary>
    /// Checks whether the TextBox is read-only.
    /// 檢查文字輸入框是否處於唯讀狀態 (ReadOnly)。
    /// </summary>
    /// <returns>True if read-only; otherwise false. / 若為唯讀傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsReadOnly() const noexcept -> bool { return m_isReadOnly; }

    /// <summary>
    /// Sets whether the TextBox is read-only.
    /// 設定文字輸入框是否為唯讀模式。
    /// </summary>
    /// <param name="readOnly">True to enable read-only; false to allow editing. / true 啟用唯讀，false 允許編輯。</param>
    auto SetReadOnly(bool readOnly) noexcept -> void;

    /// <summary>
    /// Gets the maximum input length limit (0 means unlimited).
    /// 取得最大輸入字元長度限制 (0 表示無限制)。
    /// </summary>
    /// <returns>Maximum length limit. / 字元數上限。</returns>
    COMPAT_NODISCARD auto GetMaxLength() const noexcept -> std::size_t { return m_maxLength; }

    /// <summary>
    /// Sets the maximum input length limit (0 means unlimited).
    /// 設定最大輸入字元長度限制 (0 表示無限制)。
    /// </summary>
    /// <param name="maxLen">Maximum length limit. / 字元數上限。</param>
    auto SetMaxLength(std::size_t maxLen) -> void;

    /// <summary>
    /// Clears all text content and resets the caret to index 0.
    /// 清空文字框之所有內容，並將游標重置至開頭。
    /// </summary>
    auto Clear() -> void;

    /// <summary>
    /// Selects all text in the TextBox.
    /// 全選文字內容 (SelectAll)。
    /// </summary>
    auto SelectAll() -> void;

    /// <summary>
    /// Sets the text selection start index and length.
    /// 設定選取文字之起點與長度。
    /// </summary>
    /// <param name="start">Selection start index. / 選取起始索引。</param>
    /// <param name="length">Selection length in bytes. / 選取字元長度。</param>
    auto Select(std::size_t start, std::size_t length) -> void;

    /// <summary>
    /// Gets the start index of the current selection.
    /// 取得目前選取區段之起始索引。
    /// </summary>
    /// <returns>Selection start index. / 選取起始索引。</returns>
    COMPAT_NODISCARD auto GetSelectionStart() const noexcept -> std::size_t { return m_selectionStart; }

    /// <summary>
    /// Gets the length of the current selection.
    /// 取得目前選取區段之長度。
    /// </summary>
    /// <returns>Selection length. / 選取長度。</returns>
    COMPAT_NODISCARD auto GetSelectionLength() const noexcept -> std::size_t { return m_selectionLength; }

    /// <summary>
    /// Returns a copy of the currently selected text.
    /// 取得目前反白選取之字串內容。
    /// </summary>
    /// <returns>Selected text copy. / 選取文字副本。</returns>
    COMPAT_NODISCARD auto GetSelectedText() const -> std::string;

    /// <summary>
    /// Gets the selection highlight background color.
    /// 取得選取文字反白背景色彩。
    /// </summary>
    /// <returns>Selection background color. / 選取背景色彩。</returns>
    COMPAT_NODISCARD auto GetSelectionColor() const noexcept -> core::Color { return m_selectionColor; }

    /// <summary>
    /// Sets the selection highlight background color.
    /// 設定選取文字反白背景色彩。
    /// </summary>
    /// <param name="color">Selection background color. / 選取背景色彩。</param>
    auto SetSelectionColor(core::Color color) -> void;

    /// <summary>
    /// Copies the currently selected text to the system clipboard.
    /// 將選取文字複製至剪貼簿 (Copy)。
    /// </summary>
    auto Copy() -> void;

    /// <summary>
    /// Cuts the currently selected text to the system clipboard.
    /// 剪下選取文字至剪貼簿 (Cut)。
    /// </summary>
    auto Cut() -> void;

    /// <summary>
    /// Pastes text from the system clipboard at the current caret position.
    /// 自剪貼簿貼上文字至當前游標處 (Paste)。
    /// </summary>
    auto Paste() -> void;

    /// <summary>
    /// Checks whether password masking mode is enabled.
    /// 檢查是否啟用密碼隱藏遮罩模式。
    /// </summary>
    /// <returns>True if password masking is enabled. / 若啟用密碼遮罩傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsPassword() const noexcept -> bool { return m_isPassword; }

    /// <summary>
    /// Enables or disables password masking mode.
    /// 設定是否啟用密碼隱藏遮罩模式。
    /// </summary>
    /// <param name="isPassword">True to mask characters; false to show plain text. / true 啟用密碼遮罩，false 顯示明文。</param>
    auto SetIsPassword(bool isPassword) -> void;

    /// <summary>
    /// Gets the password masking character.
    /// 取得密碼掩碼字元。
    /// </summary>
    /// <returns>Masking character (e.g., '*'). / 遮罩字元 (例如 '*')。</returns>
    COMPAT_NODISCARD auto GetPasswordChar() const noexcept -> char { return m_passwordChar; }

    /// <summary>
    /// Sets the password masking character.
    /// 設定密碼掩碼字元。
    /// </summary>
    /// <param name="ch">Masking character (e.g., '*'). / 遮罩字元 (例如 '*')。</param>
    auto SetPasswordChar(char ch) -> void;

    /// <summary>
    /// Registers a callback invoked when the TextBox text changes.
    /// 註冊文字變更回呼函式。
    /// </summary>
    /// <param name="handler">Text changed callback. / 文字變更處理常式。</param>
    auto OnTextChanged(std::function<void(compat::string_view)> handler) -> void;

    /// <summary>
    /// Measures desired size including padding and border thickness.
    /// 覆寫排版測量階段，計算包含內距與邊框之外觀尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 元件期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders background, border, selection highlight, placeholder/text/IME composition, and caret.
    /// 繪製文字輸入框背景、邊框、反白選取、提示字/編輯文字與閃爍游標。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme specification tokens to the TextBox.
    /// 套用主題規格代幣至文字輸入框。
    /// </summary>
    /// <param name="theme">Theme reference. / 欲套用之 Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Marks both primary text and IME composition layouts as dirty.
    /// 將文字與組字之排版快取標記為失效，於下次佈局時重新排版。
    /// </summary>
    auto InvalidateLayout() -> void;

    /// <summary>
    /// Rebuilds dirty text, placeholder, and IME composition layout caches if needed.
    /// 確保文字、提示字與 IME 組字字串之排版快取已生成且最新。
    /// </summary>
    auto EnsureLayout() -> void;

    /// <summary>
    /// Raises the TextChanged routed event.
    /// 觸發文字變更路由事件。
    /// </summary>
    auto RaiseTextChanged() -> void;

    /// <summary>
    /// Computes the horizontal X offset of the caret relative to the text origin.
    /// 計算游標在文字佈局中的水平 X 軸偏移量。
    /// </summary>
    /// <returns>Horizontal offset from text origin. / 游標相對文字原點之水平偏移。</returns>
    COMPAT_NODISCARD auto GetCaretXOffset() const -> float;

    /// <summary>
    /// Synchronizes the IME composition window position with the platform window.
    /// 更新 IME 組字候選視窗與游標位置至平台視窗。
    /// </summary>
    auto UpdateImeCompositionWindow() -> void;

    /// <summary>
    /// Returns the starting byte index of the previous UTF-8 code point before index.
    /// 取得指定索引前一個 UTF-8 字元的起始位元組索引。
    /// </summary>
    /// <param name="index">Current byte index. / 當前字元位元組索引。</param>
    /// <returns>Previous UTF-8 character byte index. / 前一個 UTF-8 字元索引。</returns>
    COMPAT_NODISCARD auto PrevCharIndex(std::size_t index) const -> std::size_t;

    /// <summary>
    /// Returns the starting byte index of the next UTF-8 code point after index.
    /// 取得指定索引後一個 UTF-8 字元的起始位元組索引。
    /// </summary>
    /// <param name="index">Current byte index. / 當前字元位元組索引。</param>
    /// <returns>Next UTF-8 character byte index. / 後一個 UTF-8 字元索引。</returns>
    COMPAT_NODISCARD auto NextCharIndex(std::size_t index) const -> std::size_t;

    /// <summary>
    /// Deletes the currently selected text span.
    /// 刪除目前反白選取的文字區塊內容。
    /// </summary>
    auto DeleteSelectedText() -> void;

    /// <summary>
    /// Scrolls horizontally if needed so the caret remains inside the visible inner width.
    /// 確保游標維持在目前文字方塊內部可視範圍內，若超出則自動調整水平滾動偏移。
    /// </summary>
    /// <param name="innerW">Visible inner text width. / 內容可視寬度。</param>
    auto EnsureCaretVisible(float innerW) -> void;

    /// <summary>
    /// Determines whether the given byte belongs to a word character (alphanumeric, underscore, or UTF-8 multibyte).
    /// 判斷指定位元組是否屬於文字單詞字元 (英數字、底線或多位元組 UTF-8 字元)。
    /// </summary>
    /// <param name="c">Byte value to inspect. / 字元位元組。</param>
    /// <returns>True if word character; otherwise false. / 若為單詞字元傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto IsWordChar(std::uint8_t c) -> bool;

    // Primary text buffer / 主要文字內容緩衝區
    std::string          m_text;
    // Placeholder hint string / 佔位提示字串
    std::string          m_placeholder;
    // Current caret byte index / 當前游標位元組索引
    std::size_t          m_caretIndex = 0;
    // Read-only mode flag / 唯讀模式旗標
    bool                 m_isReadOnly = false;
    // Maximum allowed text length (0 = unlimited) / 最大文字長度限制 (0 為不限)
    std::size_t          m_maxLength = 0;
    // Selection start byte index / 選取區段起始索引
    std::size_t          m_selectionStart = 0;
    // Selection byte length / 選取區段長度
    std::size_t          m_selectionLength = 0;
    // Selection anchor index for drag/Shift selection / 拖曳與 Shift 選取錨點索引
    std::size_t          m_selectionAnchorIndex = 0;
    // Pointer drag selection active flag / 滑鼠拖曳選取狀態旗標
    bool                 m_isSelecting = false;
    // Horizontal scroll offset in pixels / 水平滾動偏移量
    float                m_scrollOffsetX = 0.0f;
    // Password masking mode flag / 密碼遮罩模式旗標
    bool                 m_isPassword = false;
    // Password masking character / 密碼遮罩字元
    char                 m_passwordChar = '*';

    // Active IME composition string / 當前 IME 組字字串
    std::string          m_compositionText;
    // IME composition cursor offset / IME 組字游標偏移量
    std::int32_t         m_compositionCursor = 0;
    // Cached IME composition text layout / 快取之 IME 組字排版
    text::TextLayout     m_compositionLayout;
    // Cached text layout preceding IME composition / 組字前段文字排版快取
    text::TextLayout     m_compBeforeLayout;
    // Cached text layout following IME composition / 組字後段文字排版快取
    text::TextLayout     m_compAfterLayout;
    // Dirty flag for IME composition layout caches / IME 組字排版快取髒標記
    bool                 m_isCompositionLayoutDirty = true;

    // Font descriptor / 字型描述項
    text::FontDescriptor m_font;
    // Placeholder text color / 佔位提示字色彩
    core::Color          m_placeholderColor{ 130, 145, 165, 255 };
    // Caret line color / 游標色彩
    core::Color          m_caretColor{ 240, 245, 255, 255 };
    // Focus border highlight color / 焦點外框色彩
    core::Color          m_focusBorderColor{ 0, 160, 255, 255 };
    // Selection background color / 選取反白背景色彩
    core::Color          m_selectionColor{ 0, 122, 255, 120 };
    // Whether selection color was explicitly overridden / 是否已顯式自訂選取色彩
    bool                 m_hasExplicitSelectionColor = false;

    // Cached primary text layout / 快取之主要文字排版
    text::TextLayout     m_textLayout;
    // Cached placeholder text layout / 快取之提示字排版
    text::TextLayout     m_placeholderLayout;
    // Dirty flag for primary text and placeholder layouts / 主文字與提示字排版快取髒標記
    bool                 m_isLayoutDirty = true;
};

} // namespace controls
} // namespace cppui
