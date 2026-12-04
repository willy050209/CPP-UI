// filepath: src/designer/preview/LiveCodePreviewPanel.cpp
/**
 * @file LiveCodePreviewPanel.cpp
 * @brief Implementation of the LiveCodePreviewPanel reactive code generation and SourceMap span lookup panel.
 *        CPPUI Designer 即時代碼預覽面板實作。
 */

#include "ui/designer/preview/LiveCodePreviewPanel.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/designer/codegen/FormCodegenPipeline.hpp"
#include "ui/reactive/Signal.hpp"
#include <cstddef>
#include <sstream>
#include <utility>

namespace cppui {
namespace designer {
namespace preview {

struct LiveCodePreviewPanel::Impl final {
    FormDocumentNode* document = nullptr;
    surface::SelectionModel* selectionModel = nullptr;
    PreviewViewMode viewMode = PreviewViewMode::FluentDsl;

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenResult cachedResult;
    std::string activeText;

    DesignerEvent<std::pair<PreviewViewMode, std::string>> codeUpdatedSignal;

    core::LifetimeToken lifetimeToken{ core::LifetimeToken::Create() };

    reactive::ScopedConnection propConn;
    reactive::ScopedConnection nodeAddConn;
    reactive::ScopedConnection nodeRemConn;
    reactive::ScopedConnection nodeMovConn;
    reactive::ScopedConnection settingsConn;

    ~Impl() {
        DisconnectDocumentSignals();
        lifetimeToken.Invalidate();
    }

    auto DisconnectDocumentSignals() -> void {
        propConn.Disconnect();
        nodeAddConn.Disconnect();
        nodeRemConn.Disconnect();
        nodeMovConn.Disconnect();
        settingsConn.Disconnect();
    }

    auto ConnectDocumentSignals() -> void {
        DisconnectDocumentSignals();

        if (document) {
            propConn = document->PropertyChangedSignal().Connect(lifetimeToken, [this](const PropertyChangedPayload&) -> void {
                RefreshCode();
            });
            nodeAddConn = document->NodeAddedSignal().Connect(lifetimeToken, [this](const NodeAddedPayload&) -> void {
                RefreshCode();
            });
            nodeRemConn = document->NodeRemovedSignal().Connect(lifetimeToken, [this](const NodeRemovedPayload&) -> void {
                RefreshCode();
            });
            nodeMovConn = document->NodeMovedSignal().Connect(lifetimeToken, [this](const NodeMovedPayload&) -> void {
                RefreshCode();
            });
            settingsConn = document->SettingsChangedSignal().Connect(lifetimeToken, [this](const FormSettingsChangedPayload&) -> void {
                RefreshCode();
            });
        }
    }

    auto RefreshCode() -> void {
        if (!document) {
            cachedResult = codegen::CodegenResult{};
            activeText.clear();
            codeUpdatedSignal.Notify({ viewMode, activeText });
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
            codeUpdatedSignal.Notify({ viewMode, activeText });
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
    }
};

LiveCodePreviewPanel::LiveCodePreviewPanel(
    FormDocumentNode* const document,
    surface::SelectionModel* const selectionModel
) : m_impl(std::make_unique<Impl>()) {
    m_impl->document = document;
    m_impl->selectionModel = selectionModel;
    m_impl->ConnectDocumentSignals();
    m_impl->RefreshCode();
}

LiveCodePreviewPanel::~LiveCodePreviewPanel() = default;

auto LiveCodePreviewPanel::SetDocument(FormDocumentNode* const document) -> void {
    if (m_impl->document != document) {
        m_impl->document = document;
        m_impl->ConnectDocumentSignals();
        m_impl->RefreshCode();
    }
}

auto LiveCodePreviewPanel::GetDocument() const noexcept -> FormDocumentNode* {
    return m_impl->document;
}

auto LiveCodePreviewPanel::SetSelectionModel(surface::SelectionModel* const selectionModel) -> void {
    m_impl->selectionModel = selectionModel;
}

auto LiveCodePreviewPanel::GetSelectionModel() const noexcept -> surface::SelectionModel* {
    return m_impl->selectionModel;
}

auto LiveCodePreviewPanel::SetViewMode(const PreviewViewMode mode) -> void {
    if (m_impl->viewMode != mode) {
        m_impl->viewMode = mode;
        m_impl->UpdateActiveText();
        m_impl->codeUpdatedSignal.Notify({ mode, m_impl->activeText });
    }
}

auto LiveCodePreviewPanel::GetViewMode() const noexcept -> PreviewViewMode {
    return m_impl->viewMode;
}

auto LiveCodePreviewPanel::GetActiveCodeText() const noexcept -> const std::string& {
    return m_impl->activeText;
}

auto LiveCodePreviewPanel::Refresh() -> void {
    m_impl->RefreshCode();
}

auto LiveCodePreviewPanel::GetHighlightedSpan() const -> compat::optional<codegen::SourceSpan> {
    if (!m_impl->selectionModel) {
        return compat::nullopt;
    }
    const auto primary = m_impl->selectionModel->GetPrimarySelection();
    if (!primary.has_value()) {
        return compat::nullopt;
    }
    return GetSpanForNode(*primary);
}

auto LiveCodePreviewPanel::GetSpanForNode(const compat::string_view nodeUuid) const -> compat::optional<codegen::SourceSpan> {
    const auto sym = m_impl->cachedResult.sourceMap.FindByNodeUuid(nodeUuid);
    if (!sym.has_value()) {
        return compat::nullopt;
    }
    return sym->spanInDesignerHpp;
}

auto LiveCodePreviewPanel::CodeUpdatedSignal() noexcept -> DesignerEvent<std::pair<PreviewViewMode, std::string>>& {
    return m_impl->codeUpdatedSignal;
}

auto LiveCodePreviewPanel::OnRender(rendering::DrawingContext& dc) -> void {
    float w = GetWidth();
    float h = GetHeight();
    if (w <= 0.0f) w = 660.0f;
    if (h <= 0.0f) h = 230.0f;

    // Editor background and horizontal borders
    // 編輯器底色與外框
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, w, h), core::Color(30, 30, 30));
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(w, 0.0f), core::Color(51, 51, 51), 1.0f);
    dc.DrawLine(core::Point(0.0f, h - 1.0f), core::Point(w, h - 1.0f), core::Color(51, 51, 51), 1.0f);

    // Left line-number gutter / 左側行號槽
    constexpr float gutterWidth = 44.0f;
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, gutterWidth, h), core::Color(37, 37, 38));
    dc.DrawLine(core::Point(gutterWidth, 0.0f), core::Point(gutterWidth, h), core::Color(51, 51, 51), 1.0f);

    // Split text into lines and render / 切割行字串並繪製
    std::istringstream stream(m_impl->activeText);
    std::string line;
    std::size_t lineIdx = 0;
    constexpr float lineHeight = 18.0f;
    float y = 6.0f;

    while (std::getline(stream, line)) {
        if (y + lineHeight > h) break;

        // Right-aligned line number / 行號（靠右對齊）
        const std::string lineNoStr = std::to_string(lineIdx + 1);
        const float lineNoX = gutterWidth - static_cast<float>(lineNoStr.size() * 8) - 6.0f;
        dc.DrawText(lineNoStr, core::Point(lineNoX, y),
                    text::FontDescriptor("Consolas", 11.0f),
                    core::Color(130, 130, 130));

        // Lightweight syntax coloring / 簡要著色：關鍵字/符號
        core::Color codeColor = core::Color(215, 215, 215);
        if (line.find("#include") != std::string::npos || line.find("#pragma") != std::string::npos) {
            codeColor = core::Color(197, 134, 192);
        } else if (line.find("//") != std::string::npos) {
            codeColor = core::Color(106, 153, 85);
        } else if (line.find("class ") != std::string::npos || line.find("namespace ") != std::string::npos ||
                   line.find("auto ") != std::string::npos || line.find("return ") != std::string::npos) {
            codeColor = core::Color(86, 156, 214);
        }

        dc.DrawText(line, core::Point(gutterWidth + 8.0f, y),
                    text::FontDescriptor("Consolas", 11.5f),
                    codeColor);

        y += lineHeight;
        ++lineIdx;
    }
}

} // namespace preview
} // namespace designer
} // namespace cppui
