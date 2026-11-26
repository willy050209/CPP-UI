// filepath: src/controls/TextBox.cpp
/**
 * @file TextBox.cpp
 * @brief Implements single-line TextBox input control with pointer/keyboard selection, clipboard operations, IME composition, and layout caching.
 *        實作單行文字編輯輸入框 (TextBox)，支援滑鼠與鍵盤選取、剪貼簿操作、IME 組字及文字排版快取。
 */

#include "ui/controls/TextBox.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/ContextMenu.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/theme/Theme.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Tail-recursive helper traversing visual ancestors to locate the owning Form.
/// 尾遞迴輔助函式：沿視覺祖先鏈向上尋找所屬之 Form 視窗。
/// </summary>
/// <param name="current">Current visual node in traversal. / 當前走訪之視覺節點。</param>
/// <returns>Owning Form pointer, or nullptr. / 所屬 Form 指標，或 nullptr。</returns>
COMPAT_NODISCARD auto FindOwningForm(core::Visual* const current) -> app::Form* {
    if (current == nullptr) {
        return nullptr;
    }
    if (auto* const form = dynamic_cast<app::Form*>(current)) {
        return form;
    }
    return FindOwningForm(current->GetVisualParent());
}

/// <summary>
/// Tail-recursive helper scanning backward across UTF-8 continuation bytes to find a code point start.
/// 尾遞迴輔助函式：向前回溯跳過 UTF-8 續接位元組以定位前一個字元起始索引。
/// </summary>
/// <param name="text">UTF-8 text buffer. / UTF-8 文字緩衝區。</param>
/// <param name="pos">Current candidate byte index. / 當前候選位元組索引。</param>
/// <returns>Starting byte index of the code point. / 字元起始位元組索引。</returns>
COMPAT_NODISCARD auto SkipUtf8ContinuationBackward(const std::string& text, const std::size_t pos) noexcept -> std::size_t {
    if (pos > 0 && (static_cast<std::uint8_t>(text[pos]) & 0xC0) == 0x80) {
        return SkipUtf8ContinuationBackward(text, pos - 1);
    }
    return pos;
}

/// <summary>
/// Tail-recursive helper scanning forward across UTF-8 continuation bytes to find the next code point start.
/// 尾遞迴輔助函式：向後掃描跳過 UTF-8 續接位元組以定位下一個字元起始索引。
/// </summary>
/// <param name="text">UTF-8 text buffer. / UTF-8 文字緩衝區。</param>
/// <param name="pos">Current candidate byte index. / 當前候選位元組索引。</param>
/// <returns>Starting byte index of the next code point. / 下一個字元起始位元組索引。</returns>
COMPAT_NODISCARD auto SkipUtf8ContinuationForward(const std::string& text, const std::size_t pos) noexcept -> std::size_t {
    if (pos < text.size() && (static_cast<std::uint8_t>(text[pos]) & 0xC0) == 0x80) {
        return SkipUtf8ContinuationForward(text, pos + 1);
    }
    return pos;
}

/// <summary>
/// Tail-recursive helper scanning backward while bytes satisfy the given predicate.
/// 尾遞迴輔助函式：在位元組滿足指定謂詞期間向前回溯起始邊界。
/// </summary>
/// <typeparam name="Pred">Byte predicate type. / 位元組謂詞型別。</typeparam>
/// <param name="text">Text buffer. / 文字緩衝區。</param>
/// <param name="pos">Current start boundary. / 當前起始邊界。</param>
/// <param name="pred">Byte predicate. / 位元組判斷謂詞。</param>
/// <returns>Earliest matching boundary index. / 最早滿足條件之邊界索引。</returns>
template <typename Pred>
COMPAT_NODISCARD auto ScanBackwardWhile(const std::string& text, const std::size_t pos, Pred pred) noexcept -> std::size_t {
    if (pos > 0 && pred(static_cast<std::uint8_t>(text[pos - 1]))) {
        return ScanBackwardWhile(text, pos - 1, pred);
    }
    return pos;
}

/// <summary>
/// Tail-recursive helper scanning forward while bytes satisfy the given predicate.
/// 尾遞迴輔助函式：在位元組滿足指定謂詞期間向後掃描結束邊界。
/// </summary>
/// <typeparam name="Pred">Byte predicate type. / 位元組謂詞型別。</typeparam>
/// <param name="text">Text buffer. / 文字緩衝區。</param>
/// <param name="pos">Current end boundary. / 當前結束邊界。</param>
/// <param name="pred">Byte predicate. / 位元組判斷謂詞。</param>
/// <returns>Past-the-end matching boundary index. / 結束邊界後一位之索引。</returns>
template <typename Pred>
COMPAT_NODISCARD auto ScanForwardWhile(const std::string& text, const std::size_t pos, Pred pred) noexcept -> std::size_t {
    if (pos < text.size() && pred(static_cast<std::uint8_t>(text[pos]))) {
        return ScanForwardWhile(text, pos + 1, pred);
    }
    return pos;
}

} // namespace

const input::RoutedEvent TextBox::TextChangedEvent(103, "TextChanged", input::RoutingStrategy::Bubble);

TextBox::TextBox() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetFocusable(true);
    SetTabStop(true);
    SetPadding(theme.Metrics().paddingInput);
    SetBorderThickness(theme.Metrics().borderThicknessDefault);
    SetCornerRadius(theme.Metrics().cornerRadiusSmall);
    SetBackground(theme.Colors().surfaceBackground);
    SetBorderBrush(theme.Colors().controlBorder);
    SetForeground(theme.Colors().textPrimary);
    SetCursor(CursorType::IBeam);

    m_focusBorderColor = theme.Colors().controlFocusedBorder;
    m_placeholderColor = theme.Colors().textPlaceholder;
    const core::Color accent = theme.Colors().accentPrimary;
    m_selectionColor = core::Color(accent.r, accent.g, accent.b, 120);

    m_font.SetFamily(theme.Typography().fontFamily);
    m_font.SetSize(theme.Typography().fontSizeBody);
    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;
    m_hasExplicitForeground = false;
    m_hasExplicitSelectionColor = false;

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (!e.IsLeftButton()) {
            return;
        }

        input::FocusManager::Get().SetFocus(this);
        EnsureLayout();

        const float left = m_padding.left + m_borderThickness.left;
        const core::Point localPos = e.GetPosition(this);
        const float clickRelX = localPos.x - left + m_scrollOffsetX;

        // Use TextLayout hit-testing to map pointer X to byte index
        // 利用 TextLayout 命中測試反查游標字元索引
        const text::TextHitTestResult hit = m_textLayout.HitTestPoint(core::Point((std::max)(0.0f, clickRelX), 0.0f));
        std::size_t hitIndex = hit.textPosition;
        if (hit.isTrailingHit && hitIndex < m_text.size()) {
            hitIndex = NextCharIndex(hitIndex);
        }
        hitIndex = (std::min)(hitIndex, m_text.size());

        // Discard active uncommitted IME composition when relocating caret via click
        // 若原先有未定稿組字，點擊重定游標時清空
        if (!m_compositionText.empty()) {
            m_compositionText.clear();
            m_compositionCursor = 0;
            m_isCompositionLayoutDirty = true;
        }

        const std::int32_t clicks = (std::max)(std::int32_t{1}, e.GetClickCount());
        if (clicks >= 3) {
            // Triple-click: select all text
            // 三擊：全選
            SelectAll();
        } else if (clicks == 2 && !m_text.empty()) {
            // Double-click: select word, whitespace run, or single code point
            // 雙擊：選取單詞、空白區段或單一字元
            const std::size_t scanPos = (hitIndex < m_text.size()) ? hitIndex : (m_text.size() - 1);
            const std::uint8_t targetByte = static_cast<std::uint8_t>(m_text[scanPos]);
            if (IsWordChar(targetByte)) {
                const auto isWord = [](const std::uint8_t c) noexcept -> bool { return IsWordChar(c); };
                const std::size_t start = ScanBackwardWhile(m_text, scanPos, isWord);
                const std::size_t end = ScanForwardWhile(m_text, scanPos, isWord);
                m_selectionStart = start;
                m_selectionLength = end - start;
                m_selectionAnchorIndex = start;
                m_caretIndex = end;
            } else if (std::isspace(targetByte) != 0) {
                const auto isSpace = [](const std::uint8_t c) noexcept -> bool { return std::isspace(c) != 0; };
                const std::size_t start = ScanBackwardWhile(m_text, scanPos, isSpace);
                const std::size_t end = ScanForwardWhile(m_text, scanPos, isSpace);
                m_selectionStart = start;
                m_selectionLength = end - start;
                m_selectionAnchorIndex = start;
                m_caretIndex = end;
            } else {
                const std::size_t nextPos = NextCharIndex(scanPos);
                m_selectionStart = scanPos;
                m_selectionLength = nextPos - scanPos;
                m_selectionAnchorIndex = scanPos;
                m_caretIndex = nextPos;
            }
        } else {
            // Single click (ClickCount == 1)
            // 單擊 (ClickCount == 1)
            if (e.HasShift()) {
                m_caretIndex = hitIndex;
                m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
                m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;
            } else {
                m_caretIndex = hitIndex;
                m_selectionAnchorIndex = hitIndex;
                m_selectionStart = hitIndex;
                m_selectionLength = 0;
                m_isSelecting = true;
                CaptureMouse();
            }
        }

        const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
        EnsureCaretVisible(innerW);
        InvalidateVisual();
        UpdateImeCompositionWindow();
        e.SetHandled(true);
    });

    OnPointerMoved([this](input::PointerEventArgs& e) -> void {
        if (!m_isSelecting) {
            return;
        }

        EnsureLayout();
        const float left = m_padding.left + m_borderThickness.left;
        const core::Point localPos = e.GetPosition(this);
        const float clickRelX = localPos.x - left + m_scrollOffsetX;

        const text::TextHitTestResult hit = m_textLayout.HitTestPoint(core::Point((std::max)(0.0f, clickRelX), 0.0f));
        std::size_t hitIndex = hit.textPosition;
        if (hit.isTrailingHit && hitIndex < m_text.size()) {
            hitIndex = NextCharIndex(hitIndex);
        }
        hitIndex = (std::min)(hitIndex, m_text.size());

        m_caretIndex = hitIndex;
        m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
        m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;

        const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
        EnsureCaretVisible(innerW);
        InvalidateVisual();
        UpdateImeCompositionWindow();
        e.SetHandled(true);
    });

    OnPointerReleased([this](input::PointerEventArgs& e) -> void {
        if (m_isSelecting) {
            m_isSelecting = false;
            ReleaseMouseCapture();
            e.SetHandled(true);
        }
    });

    OnTextInput([this](input::TextInputEventArgs& e) -> void {
        const compat::string_view inserted = e.GetText();
        if (inserted.empty()) {
            return;
        }

        InsertText(inserted);
        e.SetHandled(true);
    });

    OnImeComposition([this](input::ImeCompositionEventArgs& e) -> void {
        if (m_isReadOnly) {
            e.SetHandled(true);
            return;
        }

        if (e.IsCommitted()) {
            m_compositionText.clear();
            m_compositionCursor = 0;
            m_isCompositionLayoutDirty = true;
            const compat::string_view committedText = e.GetCompositionText();
            if (!committedText.empty()) {
                InsertText(committedText);
            }
            InvalidateLayout();
            InvalidateMeasure();
            InvalidateVisual();
        } else {
            const compat::string_view comp = e.GetCompositionText();
            m_compositionText.assign(comp.data(), comp.size());
            m_compositionCursor = e.GetCursorPosition();
            m_isCompositionLayoutDirty = true;
            InvalidateMeasure();
            InvalidateVisual();
        }
        UpdateImeCompositionWindow();
        e.SetHandled(true);
    });

    OnKeyDown([this](input::KeyEventArgs& e) -> void {
        const input::Key key = e.GetKey();

        if (e.HasControl()) {
            if (key == input::Key::C) {
                Copy();
                e.SetHandled(true);
                return;
            }
            if (key == input::Key::X) {
                Cut();
                e.SetHandled(true);
                return;
            }
            if (key == input::Key::V) {
                Paste();
                e.SetHandled(true);
                return;
            }
            if (key == input::Key::A) {
                SelectAll();
                e.SetHandled(true);
                return;
            }
        }

        if (key == input::Key::Backspace) {
            if (m_isReadOnly) {
                e.SetHandled(true);
                return;
            }
            if (m_selectionLength > 0) {
                DeleteSelectedText();
            } else if (m_caretIndex > 0) {
                const std::size_t eraseStart = PrevCharIndex(m_caretIndex);
                m_text.erase(eraseStart, m_caretIndex - eraseStart);
                m_caretIndex = eraseStart;
                m_selectionAnchorIndex = m_caretIndex;
                m_selectionStart = m_caretIndex;
                m_selectionLength = 0;

                InvalidateLayout();
                InvalidateMeasure();
                InvalidateVisual();
                RaiseTextChanged();
                UpdateImeCompositionWindow();
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            e.SetHandled(true);
        } else if (key == input::Key::Delete) {
            if (m_isReadOnly) {
                e.SetHandled(true);
                return;
            }
            if (m_selectionLength > 0) {
                DeleteSelectedText();
            } else if (m_caretIndex < m_text.size()) {
                const std::size_t eraseEnd = NextCharIndex(m_caretIndex);
                m_text.erase(m_caretIndex, eraseEnd - m_caretIndex);
                m_selectionAnchorIndex = m_caretIndex;
                m_selectionStart = m_caretIndex;
                m_selectionLength = 0;

                InvalidateLayout();
                InvalidateMeasure();
                InvalidateVisual();
                RaiseTextChanged();
                UpdateImeCompositionWindow();
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            e.SetHandled(true);
        } else if (key == input::Key::Left) {
            if (e.HasShift()) {
                m_caretIndex = PrevCharIndex(m_caretIndex);
                m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
                m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;
            } else if (m_selectionLength > 0) {
                m_caretIndex = m_selectionStart;
                m_selectionAnchorIndex = m_caretIndex;
                m_selectionLength = 0;
            } else {
                m_caretIndex = PrevCharIndex(m_caretIndex);
                m_selectionAnchorIndex = m_caretIndex;
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            InvalidateVisual();
            UpdateImeCompositionWindow();
            e.SetHandled(true);
        } else if (key == input::Key::Right) {
            if (e.HasShift()) {
                m_caretIndex = NextCharIndex(m_caretIndex);
                m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
                m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;
            } else if (m_selectionLength > 0) {
                m_caretIndex = m_selectionStart + m_selectionLength;
                m_selectionAnchorIndex = m_caretIndex;
                m_selectionLength = 0;
            } else {
                m_caretIndex = NextCharIndex(m_caretIndex);
                m_selectionAnchorIndex = m_caretIndex;
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            InvalidateVisual();
            UpdateImeCompositionWindow();
            e.SetHandled(true);
        } else if (key == input::Key::Home) {
            if (e.HasShift()) {
                m_caretIndex = 0;
                m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
                m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;
            } else {
                m_caretIndex = 0;
                m_selectionAnchorIndex = 0;
                m_selectionStart = 0;
                m_selectionLength = 0;
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            InvalidateVisual();
            UpdateImeCompositionWindow();
            e.SetHandled(true);
        } else if (key == input::Key::End) {
            if (e.HasShift()) {
                m_caretIndex = m_text.size();
                m_selectionStart = (std::min)(m_selectionAnchorIndex, m_caretIndex);
                m_selectionLength = (std::max)(m_selectionAnchorIndex, m_caretIndex) - m_selectionStart;
            } else {
                m_caretIndex = m_text.size();
                m_selectionAnchorIndex = m_caretIndex;
                m_selectionStart = m_caretIndex;
                m_selectionLength = 0;
            }
            const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
            EnsureCaretVisible(innerW);
            InvalidateVisual();
            UpdateImeCompositionWindow();
            e.SetHandled(true);
        }
    });

    OnGotFocus([this](input::FocusEventArgs&) -> void {
        InvalidateVisual();
        UpdateImeCompositionWindow();
    });

    OnLostFocus([this](input::FocusEventArgs&) -> void {
        if (m_isSelecting) {
            m_isSelecting = false;
            ReleaseMouseCapture();
        }
        if (!m_compositionText.empty()) {
            m_compositionText.clear();
            m_compositionCursor = 0;
            m_isCompositionLayoutDirty = true;
            InvalidateMeasure();
        }
        InvalidateVisual();
    });

    // Attach default right-click context menu (Cut, Copy, Paste, Select All)
    // 右鍵預設選單 (剪下、複製、貼上、全選)
    auto ctxMenu = std::make_shared<ContextMenu>();
    auto itemCut = std::make_shared<MenuItem>("剪下 (Cut)");
    itemCut->SetInputGestureText("Ctrl+X");
    itemCut->AddClickHandler([this](MenuItem&) -> void { Cut(); });

    auto itemCopy = std::make_shared<MenuItem>("複製 (Copy)");
    itemCopy->SetInputGestureText("Ctrl+C");
    itemCopy->AddClickHandler([this](MenuItem&) -> void { Copy(); });

    auto itemPaste = std::make_shared<MenuItem>("貼上 (Paste)");
    itemPaste->SetInputGestureText("Ctrl+V");
    itemPaste->AddClickHandler([this](MenuItem&) -> void { Paste(); });

    auto itemSelectAll = std::make_shared<MenuItem>("全選 (Select All)");
    itemSelectAll->SetInputGestureText("Ctrl+A");
    itemSelectAll->AddClickHandler([this](MenuItem&) -> void { SelectAll(); });

    ctxMenu->AddMenuItem(std::move(itemCut));
    ctxMenu->AddMenuItem(std::move(itemCopy));
    ctxMenu->AddMenuItem(std::move(itemPaste));
    ctxMenu->AddMenuItem(std::move(itemSelectAll));

    ContextMenuService::SetContextMenu(this, std::move(ctxMenu));
}

TextBox::~TextBox() {
    ContextMenuService::SetContextMenu(this, nullptr);
}

TextBox::TextBox(const compat::string_view placeholder) : TextBox() {
    SetPlaceholder(placeholder);
}

auto TextBox::SetText(const compat::string_view text) -> void {
    std::string newText(text.data(), text.size());
    if (m_maxLength > 0 && newText.size() > m_maxLength) {
        newText.erase(m_maxLength);
    }
    if (m_text != newText) {
        m_text = std::move(newText);
        m_caretIndex = m_text.size();
        m_selectionAnchorIndex = m_caretIndex;
        m_selectionStart = 0;
        m_selectionLength = 0;
        m_scrollOffsetX = 0.0f;
        m_compositionText.clear();
        m_compositionCursor = 0;
        m_isCompositionLayoutDirty = true;
        InvalidateLayout();
        InvalidateMeasure();
        InvalidateVisual();
        RaiseTextChanged();
        OnTextChangedCore(m_text);
        if (m_textChangedHandler) {
            m_textChangedHandler(m_text);
        }
        UpdateImeCompositionWindow();
    }
}

auto TextBox::InsertText(const compat::string_view text) -> void {
    if (m_isReadOnly) {
        return;
    }
    if (m_selectionLength > 0) {
        DeleteSelectedText();
    }
    if (text.empty()) {
        return;
    }

    m_caretIndex = (std::min)(m_caretIndex, m_text.size());
    compat::string_view toInsert = text;
    if (m_maxLength > 0) {
        if (m_text.size() >= m_maxLength) {
            return;
        }
        const std::size_t avail = m_maxLength - m_text.size();
        if (toInsert.size() > avail) {
            toInsert = toInsert.substr(0, avail);
        }
    }
    m_text.insert(m_caretIndex, toInsert.data(), toInsert.size());
    m_caretIndex += toInsert.size();
    m_selectionAnchorIndex = m_caretIndex;
    m_selectionStart = m_caretIndex;
    m_selectionLength = 0;

    InvalidateLayout();
    InvalidateMeasure();
    InvalidateVisual();
    RaiseTextChanged();
    UpdateImeCompositionWindow();

    const float innerW = (std::max)(0.0f, m_renderBounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
    EnsureCaretVisible(innerW);
}

auto TextBox::SetReadOnly(const bool readOnly) noexcept -> void {
    if (m_isReadOnly != readOnly) {
        m_isReadOnly = readOnly;
        InvalidateVisual();
    }
}

auto TextBox::SetMaxLength(const std::size_t maxLen) -> void {
    m_maxLength = maxLen;
    if (m_maxLength > 0 && m_text.size() > m_maxLength) {
        m_text.erase(m_maxLength);
        m_caretIndex = (std::min)(m_caretIndex, m_text.size());
        m_selectionAnchorIndex = m_caretIndex;
        m_selectionStart = (std::min)(m_selectionStart, m_text.size());
        m_selectionLength = (std::min)(m_selectionLength, m_text.size() - m_selectionStart);
        InvalidateLayout();
        InvalidateMeasure();
        InvalidateVisual();
        RaiseTextChanged();
        UpdateImeCompositionWindow();
    }
}

auto TextBox::Clear() -> void {
    SetText("");
    m_caretIndex = 0;
    m_selectionAnchorIndex = 0;
    m_selectionStart = 0;
    m_selectionLength = 0;
    m_scrollOffsetX = 0.0f;
    m_compositionText.clear();
    m_compositionCursor = 0;
    m_isCompositionLayoutDirty = true;
    UpdateImeCompositionWindow();
}

auto TextBox::SelectAll() -> void {
    m_selectionStart = 0;
    m_selectionLength = m_text.size();
    m_selectionAnchorIndex = 0;
    m_caretIndex = m_text.size();
    InvalidateVisual();
}

auto TextBox::Select(const std::size_t start, const std::size_t length) -> void {
    m_selectionStart = (std::min)(start, m_text.size());
    m_selectionLength = (std::min)(length, m_text.size() - m_selectionStart);
    m_selectionAnchorIndex = m_selectionStart;
    m_caretIndex = m_selectionStart + m_selectionLength;
    InvalidateVisual();
}

auto TextBox::GetSelectedText() const -> std::string {
    if (m_selectionLength == 0 || m_selectionStart >= m_text.size()) {
        return "";
    }
    return m_text.substr(m_selectionStart, m_selectionLength);
}

auto TextBox::SetSelectionColor(const core::Color color) -> void {
    m_selectionColor = color;
    m_hasExplicitSelectionColor = true;
    InvalidateVisual();
}

auto TextBox::Copy() -> void {
    const std::string sel = GetSelectedText();
    if (!sel.empty()) {
        pal::Clipboard::SetText(sel);
    }
}

auto TextBox::Cut() -> void {
    if (m_isReadOnly) {
        return;
    }
    const std::string sel = GetSelectedText();
    if (!sel.empty()) {
        pal::Clipboard::SetText(sel);
        DeleteSelectedText();
    }
}

auto TextBox::Paste() -> void {
    if (m_isReadOnly) {
        return;
    }
    const std::string clipText = pal::Clipboard::GetText();
    if (!clipText.empty()) {
        if (m_selectionLength > 0) {
            DeleteSelectedText();
        }
        InsertText(clipText);
    }
}

auto TextBox::SetIsPassword(const bool isPassword) -> void {
    if (m_isPassword != isPassword) {
        m_isPassword = isPassword;
        InvalidateLayout();
        InvalidateVisual();
    }
}

auto TextBox::SetPasswordChar(const char ch) -> void {
    if (m_passwordChar != ch) {
        m_passwordChar = ch;
        if (m_isPassword) {
            InvalidateLayout();
            InvalidateVisual();
        }
    }
}

auto TextBox::SetPlaceholder(const compat::string_view placeholder) -> void {
    if (m_placeholder != placeholder) {
        m_placeholder.assign(placeholder.data(), placeholder.size());
        InvalidateLayout();
        InvalidateVisual();
    }
}

auto TextBox::SetCaretIndex(const std::size_t index) -> void {
    m_caretIndex = (std::min)(index, m_text.size());
    m_selectionAnchorIndex = m_caretIndex;
    m_selectionStart = m_caretIndex;
    m_selectionLength = 0;
    if (!m_compositionText.empty()) {
        m_isCompositionLayoutDirty = true;
    }
    InvalidateVisual();
    UpdateImeCompositionWindow();
}

auto TextBox::SetFontSize(const float size) -> void {
    if (m_font.GetSize() != size) {
        m_font.SetSize(size);
        InvalidateLayout();
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto TextBox::SetFontFamily(const compat::string_view family) -> void {
    if (m_font.GetFamily() != family) {
        m_font.SetFamily(family);
        InvalidateLayout();
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto TextBox::SetPlaceholderColor(const core::Color color) -> void {
    if (m_placeholderColor != color) {
        m_placeholderColor = color;
        InvalidateVisual();
    }
}

auto TextBox::OnTextChanged(std::function<void(compat::string_view)> handler) -> void {
    AddHandler(TextChangedEvent, [this, handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        if (handler) {
            handler(m_text);
        }
    });
}

auto TextBox::InvalidateLayout() -> void {
    m_isLayoutDirty = true;
    m_isCompositionLayoutDirty = true;
}

auto TextBox::EnsureLayout() -> void {
    if (!m_isLayoutDirty && !m_isCompositionLayoutDirty) {
        return;
    }

    const std::string displayText = (m_isPassword && !m_text.empty())
        ? std::string(m_text.size(), m_passwordChar)
        : m_text;

    if (m_isLayoutDirty) {
        // Lay out single-line text with huge available width to prevent unintended wrapping
        // 單行文字以超寬約束排版，防止自動折行
        m_textLayout = text::TextLayoutEngine::Get().CreateLayout(displayText, m_font, 100000.0f);
        if (!m_placeholder.empty()) {
            m_placeholderLayout = text::TextLayoutEngine::Get().CreateLayout(m_placeholder, m_font, 100000.0f);
        }
        m_isLayoutDirty = false;
    }

    if (m_isCompositionLayoutDirty) {
        if (!m_compositionText.empty()) {
            m_compositionLayout = text::TextLayoutEngine::Get().CreateLayout(m_compositionText, m_font, 100000.0f);
            const std::size_t clampedIndex = (std::min)(m_caretIndex, m_text.size());
            const std::string beforeText = m_text.substr(0, clampedIndex);
            const std::string afterText = m_text.substr(clampedIndex);

            m_compBeforeLayout = !beforeText.empty()
                ? text::TextLayoutEngine::Get().CreateLayout(beforeText, m_font, 100000.0f)
                : text::TextLayout();

            m_compAfterLayout = !afterText.empty()
                ? text::TextLayoutEngine::Get().CreateLayout(afterText, m_font, 100000.0f)
                : text::TextLayout();
        } else {
            m_compositionLayout = text::TextLayout();
            m_compBeforeLayout = text::TextLayout();
            m_compAfterLayout = text::TextLayout();
        }
        m_isCompositionLayoutDirty = false;
    }
}

auto TextBox::RaiseTextChanged() -> void {
    input::RoutedEventArgs args(TextChangedEvent, this);
    RaiseEvent(args);
}

auto TextBox::GetCaretXOffset() const -> float {
    if (m_text.empty() || m_caretIndex == 0) {
        return 0.0f;
    }
    const std::size_t clampedIndex = (std::min)(m_caretIndex, m_text.size());
    return m_textLayout.HitTestTextPosition(clampedIndex).x;
}

auto TextBox::GetCaretRect() const -> core::Rect {
    const_cast<TextBox*>(this)->EnsureLayout();

    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float innerH = (std::max)(0.0f, m_renderBounds.height - (m_padding.Vertical() + m_borderThickness.Vertical()));
    const float textY = top + (innerH - m_font.GetSize() * 1.25f) * 0.5f;
    const float caretH = m_font.GetSize() * 1.2f;

    float caretX = left - m_scrollOffsetX;
    if (m_compositionText.empty()) {
        caretX += GetCaretXOffset();
    } else {
        const float textBeforeW = (!m_text.empty() && m_caretIndex > 0)
            ? m_textLayout.HitTestTextPosition((std::min)(m_caretIndex, m_text.size())).x
            : 0.0f;
        const float compCursorOffset = (m_compositionCursor > 0 && !m_compositionText.empty())
            ? m_compositionLayout.HitTestTextPosition(static_cast<std::size_t>(m_compositionCursor)).x
            : 0.0f;
        caretX += textBeforeW + compCursorOffset;
    }
    return core::Rect(caretX, textY, 2.0f, caretH);
}

auto TextBox::UpdateImeCompositionWindow() -> void {
    app::Form* const form = FindOwningForm(GetVisualParent());
    if (form == nullptr || form->GetPlatformWindow() == nullptr) {
        return;
    }

    const core::Rect localCaret = GetCaretRect();
    const core::Point winTopLeft = TransformToAncestor(core::Point(localCaret.x, localCaret.y), form);
    const core::Rect winCaretRect(winTopLeft.x, winTopLeft.y, localCaret.width, localCaret.height);
    form->GetPlatformWindow()->SetImeCompositionWindow(winCaretRect);
}

auto TextBox::PrevCharIndex(const std::size_t index) const -> std::size_t {
    if (index > m_text.size()) {
        return m_text.size();
    }
    if (index == 0) {
        return 0;
    }
    return SkipUtf8ContinuationBackward(m_text, index - 1);
}

auto TextBox::NextCharIndex(const std::size_t index) const -> std::size_t {
    if (index >= m_text.size()) {
        return m_text.size();
    }
    return SkipUtf8ContinuationForward(m_text, index + 1);
}

auto TextBox::DeleteSelectedText() -> void {
    if (m_isReadOnly) {
        return;
    }
    if (m_selectionLength > 0 && m_selectionStart < m_text.size()) {
        const std::size_t len = (std::min)(m_selectionLength, m_text.size() - m_selectionStart);
        m_text.erase(m_selectionStart, len);
        m_caretIndex = m_selectionStart;
        m_selectionAnchorIndex = m_caretIndex;
        m_selectionLength = 0;
        InvalidateLayout();
        InvalidateMeasure();
        InvalidateVisual();
        RaiseTextChanged();
        UpdateImeCompositionWindow();
    }
}

auto TextBox::EnsureCaretVisible(const float innerW) -> void {
    if (innerW <= 0.0f) {
        return;
    }
    EnsureLayout();
    const float totalTextW = m_textLayout.GetSize().width;
    if (totalTextW <= innerW) {
        m_scrollOffsetX = 0.0f;
        return;
    }
    const float caretX = GetCaretXOffset();
    if (caretX - m_scrollOffsetX > innerW) {
        m_scrollOffsetX = caretX - innerW + 4.0f;
    } else if (caretX - m_scrollOffsetX < 0.0f) {
        m_scrollOffsetX = (std::max)(0.0f, caretX - 4.0f);
    }
    const float maxScroll = (std::max)(0.0f, totalTextW - innerW + 10.0f);
    m_scrollOffsetX = compat::clamp(m_scrollOffsetX, 0.0f, maxScroll);
}

auto TextBox::IsWordChar(const std::uint8_t c) -> bool {
    if (c >= 0x80) {
        return true;
    }
    return (std::isalnum(c) != 0) || (c == '_');
}

auto TextBox::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    EnsureLayout();

    float contentW = 0.0f;
    float contentH = m_font.GetSize() * 1.3f;

    if (!m_text.empty()) {
        contentW = m_textLayout.GetSize().width;
        contentH = (std::max)(contentH, m_textLayout.GetSize().height);
    } else if (!m_placeholder.empty()) {
        contentW = m_placeholderLayout.GetSize().width;
        contentH = (std::max)(contentH, m_placeholderLayout.GetSize().height);
    }

    if (!m_compositionText.empty()) {
        contentW += m_compositionLayout.GetSize().width;
        contentH = (std::max)(contentH, m_compositionLayout.GetSize().height);
    }

    // Enforce standard minimum single-line input box dimensions (100x20)
    // 提供標準單行輸入框預設最小寬高 (100x20)
    contentW = (std::max)(contentW, 100.0f);
    contentH = (std::max)(contentH, 20.0f);

    return InflateSize(core::Size(contentW, contentH));
}

auto TextBox::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    EnsureLayout();

    const core::Color border = IsFocused() ? m_focusBorderColor : m_borderBrush;

    // Draw background
    // 繪製背景
    if (m_cornerRadius > 0.0f) {
        dc.DrawRoundedRectangle(bounds, m_cornerRadius, m_background);
    } else {
        dc.DrawRectangle(bounds, m_background);
    }

    // Draw border edges
    // 繪製外框
    if (border.a > 0 && m_borderThickness.top > 0.0f) {
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.Right(), bounds.y), border, m_borderThickness.top);
        dc.DrawLine(core::Point(bounds.x, bounds.Bottom()), core::Point(bounds.Right(), bounds.Bottom()), border, m_borderThickness.bottom);
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.x, bounds.Bottom()), border, m_borderThickness.left);
        dc.DrawLine(core::Point(bounds.Right(), bounds.y), core::Point(bounds.Right(), bounds.Bottom()), border, m_borderThickness.right);
    }

    // Compute inner text viewport and push clip rectangle
    // 計算內容文字繪製區域與剪裁
    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float innerW = (std::max)(0.0f, bounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
    const float innerH = (std::max)(0.0f, bounds.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    const core::Rect innerBounds(left, top, innerW, innerH);
    dc.PushClip(innerBounds);

    EnsureCaretVisible(innerW);

    const float textY = top + (innerH - m_font.GetSize() * 1.25f) * 0.5f;
    const core::Point textOrigin(left - m_scrollOffsetX, textY);

    // Draw selection highlight rectangle underneath text
    // 繪製選取文字高亮背景 (在文字底層)
    if (m_selectionLength > 0 && m_selectionStart < m_text.size() && m_compositionText.empty()) {
        const std::size_t selStart = m_selectionStart;
        const std::size_t selEnd = (std::min)(m_selectionStart + m_selectionLength, m_text.size());
        const float x1 = m_textLayout.HitTestTextPosition(selStart).x;
        const float x2 = m_textLayout.HitTestTextPosition(selEnd).x;
        const float selLeft = (std::min)(x1, x2);
        const float selRight = (std::max)(x1, x2);
        const core::Rect selRect(
            left - m_scrollOffsetX + selLeft,
            textY,
            (std::max)(2.0f, selRight - selLeft),
            m_font.GetSize() * 1.25f
        );
        dc.DrawRectangle(selRect, m_selectionColor);
    }

    if (m_text.empty() && m_compositionText.empty()) {
        if (!m_placeholder.empty()) {
            dc.DrawTextLayout(m_placeholderLayout, textOrigin, m_placeholderColor);
        }
    } else if (m_compositionText.empty()) {
        dc.DrawTextLayout(m_textLayout, textOrigin, m_foreground);
    } else {
        // IME composition rendering: draw text before, underlined composition string, and text after
        // 組字渲染：分別繪製前置文字、組字串 (帶底線標記)、後置文字
        float xCursor = left - m_scrollOffsetX;
        if (m_compBeforeLayout.GetLineCount() > 0) {
            dc.DrawTextLayout(m_compBeforeLayout, core::Point(xCursor, textY), m_foreground);
            xCursor += m_compBeforeLayout.GetSize().width;
        }

        if (m_compositionLayout.GetLineCount() > 0) {
            const float compStart = xCursor;
            dc.DrawTextLayout(m_compositionLayout, core::Point(xCursor, textY), m_foreground);
            const float compW = m_compositionLayout.GetSize().width;
            const float compEnd = compStart + compW;

            // Draw underline beneath active IME composition string
            // 繪製組字字串底線標記
            const float underlineY = textY + m_font.GetSize() * 1.2f;
            dc.DrawLine(core::Point(compStart, underlineY), core::Point(compEnd, underlineY), m_focusBorderColor, 1.5f);

            xCursor += compW;
        }

        if (m_compAfterLayout.GetLineCount() > 0) {
            dc.DrawTextLayout(m_compAfterLayout, core::Point(xCursor, textY), m_foreground);
        }
    }

    // Draw caret when focused
    // 繪製游標 (獲焦時)
    if (IsFocused()) {
        const core::Rect caret = GetCaretRect();
        dc.DrawLine(core::Point(caret.x, caret.y), core::Point(caret.x, caret.y + caret.height), m_caretColor, 1.5f);
    }

    dc.PopClip();
}

auto TextBox::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    if (!m_hasExplicitBackground) {
        m_background = theme.Colors().surfaceBackground;
    }
    if (!m_hasExplicitBorder) {
        m_borderBrush = theme.Colors().controlBorder;
        m_focusBorderColor = theme.Colors().controlFocusedBorder;
    }
    m_placeholderColor = theme.Colors().textPlaceholder;
    if (!m_hasExplicitSelectionColor) {
        const core::Color accent = theme.Colors().accentPrimary;
        m_selectionColor = core::Color(accent.r, accent.g, accent.b, 120);
    }
    if (!m_hasExplicitFont) {
        m_font.SetFamily(theme.Typography().fontFamily);
        m_font.SetSize(theme.Typography().fontSizeBody);
        InvalidateLayout();
    }
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
