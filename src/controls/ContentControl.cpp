// filepath: src/controls/ContentControl.cpp
/**
 * @file ContentControl.cpp
 * @brief Implementation of ContentControl child hosting, typography forwarding, measurement, and layout.
 *        實作 ContentControl 之子內容託管、字型同步轉發、測量與排版配置。
 */

#include "ui/controls/ContentControl.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

// Forwards style or font mutations uniformly to TextBlock or nested Control content
// 將樣式或字型變更統一轉發至 TextBlock 或巢狀 Control 內容節點
template <typename Fn>
auto DispatchToContent(const std::shared_ptr<core::UIElement>& content, Fn&& fn) -> void {
    if (auto* const tb = dynamic_cast<TextBlock*>(content.get())) {
        fn(*tb);
    } else if (auto* const ctrl = dynamic_cast<Control*>(content.get())) {
        fn(*ctrl);
    }
}

} // namespace

ContentControl::ContentControl() = default;

ContentControl::ContentControl(compat::string_view text) {
    SetContent(text);
}

ContentControl::ContentControl(std::shared_ptr<core::UIElement> content) {
    SetContent(std::move(content));
}

auto ContentControl::SetContent(std::shared_ptr<core::UIElement> content) -> void {
    if (!content) {
        throw std::invalid_argument("ContentControl::SetContent: content cannot be null.");
    }
    if (m_content == content) {
        return;
    }

    if (m_content) {
        RemoveVisualChild(m_content);
    }

    m_content = std::move(content);

    if (m_content) {
        AddVisualChild(m_content);
    }

    InvalidateMeasure();
}

auto ContentControl::SetContent(compat::string_view text) -> void {
    auto textBlock = std::make_shared<TextBlock>(text);
    textBlock->SetForeground(m_foreground);
    textBlock->SetFontFamily(GetFontFamily());
    textBlock->SetFontSize(GetFontSize());
    textBlock->SetFontWeight(GetFontWeight());
    textBlock->SetFontStyle(GetFontStyle());
    // Pass hit testing through to this hosting control / 穿透至本控制項
    textBlock->SetHitTestVisible(false);
    SetContent(std::move(textBlock));
}

auto ContentControl::GetContentText() const noexcept -> compat::string_view {
    if (const auto* const tb = dynamic_cast<const TextBlock*>(m_content.get())) {
        return tb->GetText();
    }
    return {};
}

auto ContentControl::SetContentText(compat::string_view text) -> void {
    if (auto* const tb = dynamic_cast<TextBlock*>(m_content.get())) {
        tb->SetText(text);
    } else {
        SetContent(text);
    }
}

auto ContentControl::GetText() const noexcept -> compat::string_view {
    return GetContentText();
}

auto ContentControl::SetText(compat::string_view text) -> void {
    SetContentText(text);
    Control::SetText(text);
}

auto ContentControl::SetFontFamily(compat::string_view family) -> void {
    Control::SetFontFamily(family);
    DispatchToContent(m_content, [family](auto& target) -> void {
        target.SetFontFamily(family);
    });
}

auto ContentControl::SetFontSize(const float size) -> void {
    Control::SetFontSize(size);
    DispatchToContent(m_content, [size](auto& target) -> void {
        target.SetFontSize(size);
    });
}

auto ContentControl::SetFontWeight(const text::FontWeight weight) -> void {
    Control::SetFontWeight(weight);
    DispatchToContent(m_content, [weight](auto& target) -> void {
        target.SetFontWeight(weight);
    });
}

auto ContentControl::SetFontStyle(const text::FontStyle style) -> void {
    Control::SetFontStyle(style);
    DispatchToContent(m_content, [style](auto& target) -> void {
        target.SetFontStyle(style);
    });
}

auto ContentControl::SetFont(const text::FontDescriptor& font) -> void {
    Control::SetFont(font);
    DispatchToContent(m_content, [&font](auto& target) -> void {
        target.SetFont(font);
    });
}

auto ContentControl::SetForeground(const core::Color fg) -> void {
    Control::SetForeground(fg);
    DispatchToContent(m_content, [fg](auto& target) -> void {
        target.SetForeground(fg);
    });
}

auto ContentControl::MeasureOverride(const core::Size availableSize) -> core::Size {
    const core::Size deflated = DeflateSize(availableSize);
    core::Size contentDesired(0.0f, 0.0f);

    if (m_content) {
        m_content->Measure(deflated);
        contentDesired = m_content->GetDesiredSize();
    }

    return InflateSize(contentDesired);
}

auto ContentControl::ArrangeOverride(const core::Size finalSize) -> void {
    if (!m_content) {
        return;
    }

    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float w = (std::max)(0.0f, finalSize.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
    const float h = (std::max)(0.0f, finalSize.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    m_content->Arrange(core::Rect(left, top, w, h));
}

auto ContentControl::OnRender(rendering::DrawingContext& dc) -> void {
    RenderBackgroundAndBorder(dc, core::Rect(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize()));
}

} // namespace controls
} // namespace cppui
