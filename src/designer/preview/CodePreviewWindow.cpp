// filepath: src/designer/preview/CodePreviewWindow.cpp
/**
 * @file CodePreviewWindow.cpp
 * @brief Implementation of the standalone syntax-highlighted CodePreviewWindow form.
 *        視覺化表單設計器獨立即時代碼預覽視窗實作。
 */

#include "ui/designer/preview/CodePreviewWindow.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/designer/codegen/FormCodegenPipeline.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/reactive/Signal.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace cppui {
namespace designer {
namespace preview {

namespace {

enum class TokenType : std::uint8_t {
    Keyword,
    Type,
    String,
    Number,
    Comment,
    Preprocessor,
    Other
};

struct Token final {
    std::string text;
    TokenType type;
};

auto GetKeywords() -> const std::unordered_set<std::string>& {
    static const std::unordered_set<std::string> s_keywords = {
        "auto", "break", "case", "class", "const", "constexpr", "continue",
        "default", "delete", "do", "else", "enum", "explicit", "export",
        "extern", "false", "for", "friend", "goto", "if", "inline", "mutable",
        "namespace", "new", "noexcept", "nullptr", "operator", "override",
        "private", "protected", "public", "return", "sizeof", "static",
        "struct", "switch", "template", "this", "throw", "true", "try",
        "typedef", "typename", "union", "using", "virtual", "void", "volatile",
        "while", "final"
    };
    return s_keywords;
}

auto GetKnownTypes() -> const std::unordered_set<std::string>& {
    static const std::unordered_set<std::string> s_types = {
        "int", "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t",
        "uint32_t", "uint64_t", "size_t", "float", "double", "bool", "char",
        "string", "string_view", "vector", "unique_ptr", "shared_ptr", "optional",
        "expected", "span", "propagate_const", "function", "pair",
        "Button", "CheckBox", "ComboBox", "DataGrid", "Label", "ListBox",
        "PictureBox", "ProgressBar", "RadioButton", "Separator", "Slider",
        "TextBlock", "TextBox", "Timer", "TreeView", "OpenFileDialog",
        "SaveFileDialog", "MessageBox", "Grid", "StackPanel", "Canvas", "Border",
        "ScrollViewer", "Form", "Color", "Rect", "Point", "Thickness", "Size",
        "SizeToContent", "WindowState", "DialogResult", "NodeType", "WidgetNode",
        "FormDocumentNode", "CommandHistoryManager", "DesignSurface", "SelectionModel",
        "LayoutManager", "ThemeManager", "Theme", "DrawingContext", "DisplayList",
        "PointerEventArgs", "KeyEventArgs", "PropertyDescriptor", "PropertyValue"
    };
    return s_types;
}

auto TokenizeLine(const compat::string_view line, bool& inBlockComment) -> std::vector<Token> {
    std::vector<Token> tokens;
    std::size_t i = 0;
    const std::size_t n = line.size();

    const auto& keywords = GetKeywords();
    const auto& types = GetKnownTypes();

    bool expectingClassName = false;

    // Continue block comment if still open from the previous line
    // 若上一行結尾仍在區塊註解內，接續處理至結束標記
    if (inBlockComment) {
        const std::size_t endComment = line.find("*/");
        if (endComment == compat::string_view::npos) {
            tokens.push_back({ std::string(line), TokenType::Comment });
            return tokens;
        }
        tokens.push_back({ std::string(line.substr(0, endComment + 2)), TokenType::Comment });
        i = endComment + 2;
        inBlockComment = false;
    }

    while (i < n) {
        // Single-line comment //
        // 單行註解 //
        if (i + 1 < n && line[i] == '/' && line[i + 1] == '/') {
            tokens.push_back({ std::string(line.substr(i)), TokenType::Comment });
            break;
        }

        // Multi-line block comment /* ... */
        // 多行註解起始 /* ... */
        if (i + 1 < n && line[i] == '/' && line[i + 1] == '*') {
            const std::size_t endComment = line.find("*/", i + 2);
            if (endComment == compat::string_view::npos) {
                tokens.push_back({ std::string(line.substr(i)), TokenType::Comment });
                inBlockComment = true;
                break;
            }
            tokens.push_back({ std::string(line.substr(i, endComment + 2 - i)), TokenType::Comment });
            i = endComment + 2;
            continue;
        }

        // Preprocessor directives #include, #pragma, #define, etc.
        // 預處理器指令 #include, #pragma, #define 等
        if (line[i] == '#') {
            const std::size_t start = i++;
            while (i < n && (std::isalnum(static_cast<std::uint8_t>(line[i])) || line[i] == '_')) {
                ++i;
            }
            const std::string directive(line.substr(start, i - start));
            tokens.push_back({ directive, TokenType::Preprocessor });

            if (directive == "#include") {
                while (i < n && std::isspace(static_cast<std::uint8_t>(line[i]))) {
                    tokens.push_back({ std::string(1, line[i]), TokenType::Other });
                    ++i;
                }
                if (i < n && (line[i] == '<' || line[i] == '"')) {
                    const char closing = (line[i] == '<') ? '>' : '"';
                    const std::size_t headerStart = i++;
                    while (i < n && line[i] != closing) {
                        ++i;
                    }
                    if (i < n) ++i;
                    tokens.push_back({
                        std::string(line.substr(headerStart, i - headerStart)),
                        closing == '>' ? TokenType::Preprocessor : TokenType::String
                    });
                }
            }
            continue;
        }

        // String literal "..."
        // 字串常面字 "..."
        if (line[i] == '"') {
            const std::size_t start = i++;
            while (i < n && line[i] != '"') {
                if (line[i] == '\\' && i + 1 < n) {
                    i += 2;
                } else {
                    ++i;
                }
            }
            if (i < n) ++i;
            tokens.push_back({ std::string(line.substr(start, i - start)), TokenType::String });
            continue;
        }

        // Identifier, keyword, or known type
        // 識別碼、關鍵字或型別
        if (std::isalpha(static_cast<std::uint8_t>(line[i])) || line[i] == '_') {
            const std::size_t start = i++;
            while (i < n && (std::isalnum(static_cast<std::uint8_t>(line[i])) || line[i] == '_')) {
                ++i;
            }
            std::string word(line.substr(start, i - start));

            if (expectingClassName) {
                tokens.push_back({ std::move(word), TokenType::Type });
                expectingClassName = false;
            } else if (word == "class" || word == "struct") {
                tokens.push_back({ word, TokenType::Keyword });
                expectingClassName = true;
            } else if (keywords.find(word) != keywords.end()) {
                tokens.push_back({ std::move(word), TokenType::Keyword });
            } else if (types.find(word) != types.end()) {
                tokens.push_back({ std::move(word), TokenType::Type });
            } else {
                tokens.push_back({ std::move(word), TokenType::Other });
            }
            continue;
        }

        // Numeric literal
        // 數值常數
        if (std::isdigit(static_cast<std::uint8_t>(line[i]))) {
            const std::size_t start = i++;
            while (i < n && (std::isalnum(static_cast<std::uint8_t>(line[i])) || line[i] == '.' || line[i] == 'f')) {
                ++i;
            }
            tokens.push_back({ std::string(line.substr(start, i - start)), TokenType::Number });
            continue;
        }

        // Whitespace
        // 空白字元
        if (std::isspace(static_cast<std::uint8_t>(line[i]))) {
            const std::size_t start = i++;
            while (i < n && std::isspace(static_cast<std::uint8_t>(line[i]))) {
                ++i;
            }
            tokens.push_back({ std::string(line.substr(start, i - start)), TokenType::Other });
            continue;
        }

        // Single punctuation/symbol character
        // 其他單字符號
        tokens.push_back({ std::string(1, line[i]), TokenType::Other });
        ++i;
    }

    return tokens;
}

auto GetColorForToken(const TokenType type) noexcept -> core::Color {
    switch (type) {
        case TokenType::Keyword:      return core::Color(86, 156, 214);  // Bright blue / 亮藍
        case TokenType::Type:         return core::Color(78, 201, 176);  // Teal / 青綠
        case TokenType::String:       return core::Color(206, 145, 120); // Warm orange / 暖橘
        case TokenType::Number:       return core::Color(181, 206, 168); // Light green / 淺綠
        case TokenType::Comment:      return core::Color(106, 153, 85);  // Moss green / 草綠
        case TokenType::Preprocessor: return core::Color(197, 134, 192); // Magenta / 洋紫
        case TokenType::Other:        return core::Color(215, 215, 215); // Light gray / 灰白
    }
    return core::Color(215, 215, 215);
}

#ifdef _WIN32
auto GetConsolasCharWidth(const float fontSize) -> float {
    static float s_cachedSize = 0.0f;
    static float s_cachedWidth = 7.4f;
    if (std::abs(s_cachedSize - fontSize) < 0.01f) {
        return s_cachedWidth;
    }
    const HDC hdc = GetDC(nullptr);
    if (hdc) {
        const std::int32_t fontH = static_cast<std::int32_t>(fontSize);
        const HFONT hFont = CreateFontW(
            fontH, 0, 0, 0,
            FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            L"Consolas"
        );
        const HGDIOBJ old = SelectObject(hdc, hFont);
        SIZE sz = {};
        const std::wstring testStr(100, L'M');
        if (GetTextExtentPoint32W(hdc, testStr.data(), static_cast<std::int32_t>(testStr.size()), &sz) && sz.cx > 0) {
            s_cachedWidth = static_cast<float>(sz.cx) / 100.0f;
            s_cachedSize = fontSize;
        }
        SelectObject(hdc, old);
        DeleteObject(hFont);
        ReleaseDC(nullptr, hdc);
        return s_cachedWidth;
    }
    return fontSize * 0.55f;
}
#else
auto GetConsolasCharWidth(const float fontSize) noexcept -> float {
    return fontSize * 0.55f;
}
#endif

} // anonymous namespace

/// <summary>
/// Internal syntax-highlighted code editor viewport control hosted inside CodePreviewWindow.
/// CodePreviewWindow 內部承載的語法高亮代碼檢視控制項。
/// </summary>
class CodeEditorControl final : public controls::Control {
public:
    /// <summary>
    /// Constructs a CodeEditorControl bound to the host window Impl.
    /// 建構連結至主視窗 Impl 的代碼檢視控制項。
    /// </summary>
    /// <param name="hostImpl">Host CodePreviewWindow Impl pointer. / 主視窗 Impl 指標。</param>
    explicit CodeEditorControl(CodePreviewWindow::Impl* const hostImpl)
        : m_host(hostImpl) {}

    /// <summary>
    /// Renders tabs, toolbar actions, line-number gutter, highlighted tokens, and scrollbar.
    /// 繪製頁籤列、複製按鈕、行號槽、語法高亮區段與垂直捲軸。
    /// </summary>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Handles clicks on copy button, format tabs, and scrollbar track.
    /// 處理複製按鈕、分頁切換與捲軸軌道點擊。
    /// </summary>
    auto OnPointerPressedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Handles scrollbar thumb dragging.
    /// 處理捲軸滑塊拖曳移動。
    /// </summary>
    auto OnPointerMovedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Ends scrollbar thumb dragging.
    /// 結束捲軸滑塊拖曳。
    /// </summary>
    auto OnPointerReleasedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Handles wheel scrolling and Ctrl+Wheel font zoom.
    /// 處理滑鼠滾輪捲動與 Ctrl+滾輪字型縮放。
    /// </summary>
    auto OnPointerWheelCore(input::PointerEventArgs& e) -> void override;

private:
    CodePreviewWindow::Impl* m_host;
    bool m_isDraggingScrollbar = false;
    float m_dragStartY = 0.0f;
    float m_dragStartScrollY = 0.0f;
};

struct CodePreviewWindow::Impl final {
    FormDocumentNode* document = nullptr;
    surface::SelectionModel* selectionModel = nullptr;
    PreviewViewMode viewMode = PreviewViewMode::FluentDsl;

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenResult cachedResult;
    std::string activeText;
    std::vector<std::string> lines;

    float scrollY = 0.0f;
    // Default zoomed to 13.5pt for readability / 預設放大至 13.5pt，增強閱讀體驗
    float codeFontSize = 13.5f;
    std::shared_ptr<CodeEditorControl> editorView;

    core::LifetimeToken lifetimeToken{ core::LifetimeToken::Create() };

    reactive::ScopedConnection propConn;
    reactive::ScopedConnection nodeAddConn;
    reactive::ScopedConnection nodeRemConn;
    reactive::ScopedConnection nodeMovConn;
    reactive::ScopedConnection settingsConn;

    ~Impl() {
        DisconnectSignals();
        lifetimeToken.Invalidate();
    }

    auto DisconnectSignals() -> void {
        propConn.Disconnect();
        nodeAddConn.Disconnect();
        nodeRemConn.Disconnect();
        nodeMovConn.Disconnect();
        settingsConn.Disconnect();
    }

    auto ConnectSignals() -> void {
        DisconnectSignals();

        if (document) {
            propConn = document->PropertyChangedSignal().Connect(lifetimeToken, [this](const PropertyChangedPayload&) -> void { Refresh(); });
            nodeAddConn = document->NodeAddedSignal().Connect(lifetimeToken, [this](const NodeAddedPayload&) -> void { Refresh(); });
            nodeRemConn = document->NodeRemovedSignal().Connect(lifetimeToken, [this](const NodeRemovedPayload&) -> void { Refresh(); });
            nodeMovConn = document->NodeMovedSignal().Connect(lifetimeToken, [this](const NodeMovedPayload&) -> void { Refresh(); });
            settingsConn = document->SettingsChangedSignal().Connect(lifetimeToken, [this](const FormSettingsChangedPayload&) -> void { Refresh(); });
        }
    }

    auto Refresh() -> void {
        if (!document) {
            cachedResult = codegen::CodegenResult{};
            activeText.clear();
            lines.clear();
            if (editorView) editorView->InvalidateVisual();
            return;
        }

        codegen::CodegenOptions opts;
        opts.rootNamespace = document->GetSettings().targetNamespace;
        opts.formClassName = document->GetSettings().className;
        opts.projectName = opts.formClassName.empty() ? std::string("MainFormApp") : (opts.formClassName + "App");

        auto res = pipeline.Generate(*document, opts);
        if (res.has_value()) {
            cachedResult = std::move(*res);
            UpdateActiveText();
        }
    }

    auto UpdateActiveText() -> void {
        switch (viewMode) {
            case PreviewViewMode::FluentDsl:
                activeText = cachedResult.fluentDslSnippet;
                break;
            case PreviewViewMode::ClassicDesignerHpp:
                activeText = cachedResult.designerHeader;
                break;
            case PreviewViewMode::ClassicHeader:
                activeText = cachedResult.userHeader;
                break;
            case PreviewViewMode::ClassicSource:
                activeText = cachedResult.userSource;
                break;
            case PreviewViewMode::CMakeLists:
                activeText = cachedResult.cmakeSnippet;
                break;
        }

        lines.clear();
        std::istringstream stream(activeText);
        std::string line;
        while (std::getline(stream, line)) {
            lines.push_back(line);
        }
        // Reset scroll to top on tab switch / 切換分頁時重設捲動位置至頂部
        scrollY = 0.0f;
        if (editorView) editorView->InvalidateVisual();
    }
};

auto CodeEditorControl::OnRender(rendering::DrawingContext& dc) -> void {
    // Stretch dynamically to current client area size
    // 依據目前客戶區大小動態展開 (Stretch)，隨視窗大小縮放適應
    const float w = GetActualSize().width > 0.0f ? GetActualSize().width : (GetWidth() > 0.0f ? GetWidth() : 940.0f);
    const float h = GetActualSize().height > 0.0f ? GetActualSize().height : (GetHeight() > 0.0f ? GetHeight() : 680.0f);

    // 1. Top tab bar background
    // 1. 頂部頁籤欄背景 (TabBar)
    constexpr float tabHeight = 38.0f;
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, w, tabHeight), core::Color(37, 37, 38));
    dc.DrawLine(core::Point(0.0f, tabHeight), core::Point(w, tabHeight), core::Color(51, 51, 51), 1.0f);

    struct TabDef final {
        PreviewViewMode mode;
        const char* label;
    };
    constexpr std::array<TabDef, 5> tabs = {{
        { PreviewViewMode::FluentDsl,          "1. Fluent DSL (.hpp)" },
        { PreviewViewMode::ClassicDesignerHpp, "2. Designer (.designer.hpp)" },
        { PreviewViewMode::ClassicHeader,      "3. User Header (.hpp)" },
        { PreviewViewMode::ClassicSource,      "4. User Source (.cpp)" },
        { PreviewViewMode::CMakeLists,         "5. CMakeLists.txt" }
    }};

    float tabX = 6.0f;
    for (const auto& tab : tabs) {
        const bool isActive = (m_host->viewMode == tab.mode);
        constexpr float tabW = 155.0f;
        const core::Rect tabRect(tabX, 4.0f, tabW, tabHeight - 4.0f);

        const core::Color tabBg = isActive ? core::Color(30, 30, 30) : core::Color(45, 45, 48);
        dc.DrawRoundedRectangle(tabRect, 3.0f, tabBg);

        if (isActive) {
            // Active blue indicator bar / 標示作用中藍色指示條
            dc.DrawLine(core::Point(tabRect.x, 4.0f), core::Point(tabRect.x + tabRect.width, 4.0f), core::Color(0, 122, 204), 2.5f);
        }

        const core::Color textClr = isActive ? core::Color(255, 255, 255) : core::Color(180, 180, 180);
        dc.DrawText(tab.label, core::Point(tabRect.x + 8.0f, tabRect.y + 8.0f),
                    text::FontDescriptor("Segoe UI", 12.0f, isActive ? text::FontWeight::Bold : text::FontWeight::Normal),
                    textClr);
        tabX += tabW + 4.0f;
    }

    // Top right: zoom indicator and copy button
    // 頂部右側：字型縮放提示與複製按鈕
    const std::string zoomLabel = std::to_string(static_cast<std::int32_t>(std::round(m_host->codeFontSize / 13.5f * 100.0f))) + "%";
    dc.DrawText(zoomLabel, core::Point(w - 210.0f, 10.0f),
                text::FontDescriptor("Segoe UI", 11.5f), core::Color(160, 160, 160));

    const core::Rect copyRect(w - 145.0f, 5.0f, 135.0f, 28.0f);
    dc.DrawRoundedRectangle(copyRect, 4.0f, core::Color(14, 110, 210));
    dc.DrawText("📋 複製代碼 (Copy)", core::Point(copyRect.x + 10.0f, copyRect.y + 5.0f),
                text::FontDescriptor("Segoe UI", 12.0f, text::FontWeight::Bold),
                core::Color(255, 255, 255));

    // 2. Editor main background and left line-number gutter
    // 2. 編輯器主視窗底色與左側行號槽 (Gutter)
    const text::FontDescriptor codeFont("Consolas", m_host->codeFontSize);
    const float charWidth = GetConsolasCharWidth(m_host->codeFontSize);
    const float lineHeight = std::ceil(m_host->codeFontSize * 1.55f);

    const std::size_t lineCount = m_host->lines.size();
    const std::size_t digits = std::to_string(lineCount > 0 ? lineCount : 1).size();
    const float gutterWidth = (std::max)(50.0f, static_cast<float>(digits) * charWidth + 24.0f);

    const core::Rect editorRect(0.0f, tabHeight + 1.0f, w, h - tabHeight - 1.0f);
    dc.DrawRectangle(editorRect, core::Color(30, 30, 30));

    const core::Rect gutterRect(0.0f, tabHeight + 1.0f, gutterWidth, h - tabHeight - 1.0f);
    dc.DrawRectangle(gutterRect, core::Color(37, 37, 38));
    dc.DrawLine(core::Point(gutterWidth, tabHeight + 1.0f), core::Point(gutterWidth, h), core::Color(51, 51, 51), 1.0f);

    // 3. Render line numbers and syntax-highlighted tokens with cross-line block comment state
    // 3. 代碼行號與高亮逐行渲染（具備多行註解跨行狀態機）
    const float startY = tabHeight + 6.0f - m_host->scrollY;
    bool inBlockComment = false;

    for (std::size_t lineIdx = 0; lineIdx < m_host->lines.size(); ++lineIdx) {
        const float lineY = startY + static_cast<float>(lineIdx) * lineHeight;

        const auto tokens = TokenizeLine(m_host->lines[lineIdx], inBlockComment);

        if (lineY + lineHeight < tabHeight || lineY > h) {
            continue;
        }

        // Right-aligned line number / 行號繪製（靠右對齊）
        const std::string lineNoStr = std::to_string(lineIdx + 1);
        const float lineNoX = gutterWidth - static_cast<float>(lineNoStr.size()) * (charWidth * 0.9f) - 10.0f;
        dc.DrawText(lineNoStr, core::Point(lineNoX, lineY + 1.0f),
                    text::FontDescriptor("Consolas", m_host->codeFontSize * 0.9f),
                    core::Color(133, 133, 133));

        // Syntax-colored token drawing / 語法著色 Tokens 繪製
        float tokenX = gutterWidth + 12.0f;
        for (const auto& tok : tokens) {
            const core::Color clr = GetColorForToken(tok.type);
            dc.DrawText(tok.text, core::Point(tokenX, lineY), codeFont, clr);
            tokenX += static_cast<float>(tok.text.size()) * charWidth;
        }
    }

    // 4. Right vertical scrollbar / 右側垂直捲軸渲染 (Scrollbar)
    constexpr float scrollbarWidth = 12.0f;
    const float scrollTrackH = h - tabHeight - 1.0f;
    const float totalContentH = static_cast<float>(m_host->lines.size()) * lineHeight + 40.0f;

    if (totalContentH > scrollTrackH && scrollTrackH > 30.0f) {
        const core::Rect trackRect(w - scrollbarWidth, tabHeight + 1.0f, scrollbarWidth, scrollTrackH);
        dc.DrawRectangle(trackRect, core::Color(35, 35, 36));

        const float thumbH = (std::max)(28.0f, scrollTrackH * (scrollTrackH / totalContentH));
        const float maxScroll = totalContentH - scrollTrackH;
        const float scrollRatio = compat::clamp(m_host->scrollY / maxScroll, 0.0f, 1.0f);
        const float thumbY = tabHeight + 1.0f + scrollRatio * (scrollTrackH - thumbH);

        const core::Rect thumbRect(w - scrollbarWidth + 2.0f, thumbY, scrollbarWidth - 4.0f, thumbH);
        dc.DrawRoundedRectangle(thumbRect, 3.0f, core::Color(90, 90, 95));
    }
}

auto CodeEditorControl::OnPointerPressedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);
    const float w = GetActualSize().width > 0.0f ? GetActualSize().width : (GetWidth() > 0.0f ? GetWidth() : 940.0f);
    const float h = GetActualSize().height > 0.0f ? GetActualSize().height : (GetHeight() > 0.0f ? GetHeight() : 680.0f);
    constexpr float tabHeight = 38.0f;

    // 1. Copy button click / 複製按鈕點擊
    const core::Rect copyRect(w - 145.0f, 5.0f, 135.0f, 28.0f);
    if (copyRect.Contains(pt)) {
        pal::Clipboard::SetText(m_host->activeText);
        e.SetHandled(true);
        return;
    }

    // 2. Format tab click / 頁籤點擊
    constexpr std::array<PreviewViewMode, 5> modes = {
        PreviewViewMode::FluentDsl,
        PreviewViewMode::ClassicDesignerHpp,
        PreviewViewMode::ClassicHeader,
        PreviewViewMode::ClassicSource,
        PreviewViewMode::CMakeLists
    };

    float tabX = 6.0f;
    constexpr float tabW = 155.0f;
    for (const PreviewViewMode m : modes) {
        const core::Rect tabRect(tabX, 4.0f, tabW, tabHeight - 4.0f);
        if (tabRect.Contains(pt)) {
            m_host->viewMode = m;
            m_host->UpdateActiveText();
            InvalidateVisual();
            e.SetHandled(true);
            return;
        }
        tabX += tabW + 4.0f;
    }

    // 3. Scrollbar track/thumb click / 點擊捲軸軌道或滑塊
    constexpr float scrollbarWidth = 14.0f;
    if (pt.x >= w - scrollbarWidth && pt.y >= tabHeight && pt.y <= h) {
        m_isDraggingScrollbar = true;
        m_dragStartY = pt.y;
        m_dragStartScrollY = m_host->scrollY;
        e.SetHandled(true);
        return;
    }
}

auto CodeEditorControl::OnPointerMovedCore(input::PointerEventArgs& e) -> void {
    if (m_isDraggingScrollbar) {
        const core::Point pt = e.GetPosition(this);
        const float h = GetActualSize().height > 0.0f ? GetActualSize().height : (GetHeight() > 0.0f ? GetHeight() : 680.0f);
        constexpr float tabHeight = 38.0f;
        const float lineHeight = std::ceil(m_host->codeFontSize * 1.55f);
        const float scrollTrackH = h - tabHeight - 1.0f;
        const float totalContentH = static_cast<float>(m_host->lines.size()) * lineHeight + 40.0f;

        if (totalContentH > scrollTrackH && scrollTrackH > 30.0f) {
            const float maxScroll = totalContentH - scrollTrackH;
            const float dy = pt.y - m_dragStartY;
            const float scrollDelta = (dy / scrollTrackH) * totalContentH;
            m_host->scrollY = compat::clamp(m_dragStartScrollY + scrollDelta, 0.0f, maxScroll);
            InvalidateVisual();
        }
        e.SetHandled(true);
    }
}

auto CodeEditorControl::OnPointerReleasedCore(input::PointerEventArgs& e) -> void {
    if (m_isDraggingScrollbar) {
        m_isDraggingScrollbar = false;
        e.SetHandled(true);
    }
}

auto CodeEditorControl::OnPointerWheelCore(input::PointerEventArgs& e) -> void {
    const std::int32_t delta = e.GetWheelDeltaY();
    if (delta == 0) return;

    // Ctrl + Wheel: zoom code font size (9.0f ~ 32.0f)
    // Ctrl + 滾輪：字型大小縮放 (9.0f ~ 32.0f)
    if (e.HasControl()) {
        if (delta > 0) {
            m_host->codeFontSize = compat::clamp(m_host->codeFontSize + 1.0f, 9.0f, 32.0f);
        } else {
            m_host->codeFontSize = compat::clamp(m_host->codeFontSize - 1.0f, 9.0f, 32.0f);
        }
        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    // Standard wheel: smooth vertical scroll / 一般滾輪：垂直流暢捲動
    const float h = GetActualSize().height > 0.0f ? GetActualSize().height : (GetHeight() > 0.0f ? GetHeight() : 680.0f);
    constexpr float tabHeight = 38.0f;
    const float lineHeight = std::ceil(m_host->codeFontSize * 1.55f);
    const float scrollTrackH = h - tabHeight - 1.0f;
    const float totalContentH = static_cast<float>(m_host->lines.size()) * lineHeight + 40.0f;
    const float maxScroll = (std::max)(0.0f, totalContentH - scrollTrackH);

    const float scrollStep = lineHeight * 3.0f;
    if (delta > 0) {
        m_host->scrollY = (std::max)(0.0f, m_host->scrollY - scrollStep);
    } else {
        m_host->scrollY = (std::min)(maxScroll, m_host->scrollY + scrollStep);
    }

    InvalidateVisual();
    e.SetHandled(true);
}

CodePreviewWindow::CodePreviewWindow(
    FormDocumentNode* const document,
    surface::SelectionModel* const selectionModel
) : m_impl(std::make_unique<Impl>()) {
    m_impl->document = document;
    m_impl->selectionModel = selectionModel;

    SetTitle("⚡ CPPUI Live Code Preview - 即時代碼預覽視窗");
    SetFormSize(960, 700);

    m_impl->editorView = std::make_shared<CodeEditorControl>(m_impl.get());
    m_impl->editorView->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    m_impl->editorView->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    SetContent(m_impl->editorView);

    m_impl->ConnectSignals();
    m_impl->Refresh();
}

CodePreviewWindow::~CodePreviewWindow() = default;

auto CodePreviewWindow::SetDocument(FormDocumentNode* const document) -> void {
    m_impl->document = document;
    m_impl->ConnectSignals();
    m_impl->Refresh();
}

auto CodePreviewWindow::SetViewMode(const PreviewViewMode mode) -> void {
    m_impl->viewMode = mode;
    m_impl->UpdateActiveText();
}

auto CodePreviewWindow::GetViewMode() const noexcept -> PreviewViewMode {
    return m_impl->viewMode;
}

auto CodePreviewWindow::RefreshCode() -> void {
    m_impl->Refresh();
}

auto CodePreviewWindow::GetCurrentCode() const noexcept -> compat::string_view {
    return m_impl->activeText;
}

auto CodePreviewWindow::CopyCodeToClipboard() -> void {
    pal::Clipboard::SetText(m_impl->activeText);
}

} // namespace preview
} // namespace designer
} // namespace cppui
