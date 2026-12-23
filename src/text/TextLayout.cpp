// filepath: src/text/TextLayout.cpp
/**
 * @file TextLayout.cpp
 * @brief Implements the TextLayout public wrapper delegating metrics, line spans,
 *        and hit-testing queries to its shared Pimpl state.
 *        實作 TextLayout 公開介面包裝類別，將度量、行切片與命中測試委派至共享 Pimpl 狀態。
 */

#include "ui/text/TextLayout.hpp"
#include "TextLayoutImpl.hpp"
#include <cstddef>
#include <utility>

namespace cppui {
namespace text {

TextLayout::TextLayout() : m_impl(std::make_shared<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
TextLayout::~TextLayout() = default;

TextLayout::TextLayout(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

TextLayout::TextLayout(const TextLayout& other) = default;
auto TextLayout::operator=(const TextLayout& other) -> TextLayout& = default;

TextLayout::TextLayout(TextLayout&& other) noexcept = default;
auto TextLayout::operator=(TextLayout&& other) noexcept -> TextLayout& = default;

auto TextLayout::GetSize() const noexcept -> core::Size {
    return m_impl ? m_impl->size : core::Size();
}

auto TextLayout::GetLineCount() const noexcept -> std::size_t {
    return m_impl ? m_impl->lines.size() : std::size_t{0};
}

auto TextLayout::GetLines() const noexcept -> compat::span<const TextLine> {
    if (!m_impl || m_impl->lines.empty()) {
        return compat::span<const TextLine>();
    }
    return compat::span<const TextLine>(m_impl->lines.data(), m_impl->lines.size());
}

auto TextLayout::HitTestPoint(const core::Point point) const -> TextHitTestResult {
    if (m_impl) {
        return m_impl->HitTestPoint(point);
    }
    return TextHitTestResult();
}

auto TextLayout::HitTestTextPosition(const std::size_t textPosition) const -> core::Rect {
    if (m_impl) {
        return m_impl->HitTestTextPosition(textPosition);
    }
    return core::Rect();
}

auto TextLayout::GetText() const noexcept -> compat::string_view {
    if (m_impl) {
        return compat::string_view(m_impl->text.data(), m_impl->text.size());
    }
    return compat::string_view();
}

auto TextLayout::GetFont() const noexcept -> const FontDescriptor& {
    static const FontDescriptor s_empty;
    return m_impl ? m_impl->font : s_empty;
}

auto TextLayout::GetNativeHandle() const noexcept -> void* {
#ifdef _WIN32
    if (m_impl && m_impl->nativeLayout != nullptr) {
        return static_cast<void*>(m_impl->nativeLayout);
    }
#else
    if (m_impl && (!m_impl->lines.empty() || !m_impl->text.empty())) {
        return static_cast<void*>(m_impl.get());
    }
#endif
    return nullptr;
}

} // namespace text
} // namespace cppui
