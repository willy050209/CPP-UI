// filepath: src/layout/Canvas.cpp
/**
 * @file Canvas.cpp
 * @brief Implements Canvas attached coordinate properties (Left/Top) and
 *        absolute-positioning layout passes using declarative ranges views.
 *        實作 Canvas 絕對定位附加屬性 (Left/Top) 與雙階段排版管線。
 */

#include "ui/layout/Canvas.hpp"
#include <algorithm>

namespace cppui {
namespace layout {

std::unordered_map<const core::UIElement*, float> Canvas::s_leftProperties;
std::unordered_map<const core::UIElement*, float> Canvas::s_topProperties;

auto Canvas::SetLeft(core::UIElement& element, const float left) -> void {
    s_leftProperties[&element] = left;
    element.InvalidateArrange();
}

auto Canvas::GetLeft(const core::UIElement& element) -> float {
    const auto it = s_leftProperties.find(&element);
    return (it != s_leftProperties.end()) ? it->second : 0.0f;
}

auto Canvas::SetTop(core::UIElement& element, const float top) -> void {
    s_topProperties[&element] = top;
    element.InvalidateArrange();
}

auto Canvas::GetTop(const core::UIElement& element) -> float {
    const auto it = s_topProperties.find(&element);
    return (it != s_topProperties.end()) ? it->second : 0.0f;
}

auto Canvas::SetLeft(const std::shared_ptr<core::UIElement>& element, const float left) -> void {
    if (element) {
        SetLeft(*element, left);
    }
}

auto Canvas::GetLeft(const std::shared_ptr<core::UIElement>& element) -> float {
    return element ? GetLeft(*element) : 0.0f;
}

auto Canvas::SetTop(const std::shared_ptr<core::UIElement>& element, const float top) -> void {
    if (element) {
        SetTop(*element, top);
    }
}

auto Canvas::GetTop(const std::shared_ptr<core::UIElement>& element) -> float {
    return element ? GetTop(*element) : 0.0f;
}

auto Canvas::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    const core::Size childConstraint(1000000.0f, 1000000.0f);
    auto visibleChildren = m_children | compat::views::filter(
        [](const std::shared_ptr<core::UIElement>& child) noexcept -> bool {
            return child != nullptr && child->GetVisibility() != Visibility::Collapsed;
        }
    );

    compat::ranges::for_each(visibleChildren, [&childConstraint](const std::shared_ptr<core::UIElement>& child) -> void {
        child->Measure(childConstraint);
    });
    return core::Size(0.0f, 0.0f);
}

auto Canvas::ArrangeOverride([[maybe_unused]] const core::Size finalSize) -> void {
    auto visibleChildren = m_children | compat::views::filter(
        [](const std::shared_ptr<core::UIElement>& child) noexcept -> bool {
            return child != nullptr && child->GetVisibility() != Visibility::Collapsed;
        }
    );

    compat::ranges::for_each(visibleChildren, [](const std::shared_ptr<core::UIElement>& child) -> void {
        const float left = GetLeft(*child);
        const float top = GetTop(*child);
        const core::Size desired = child->GetDesiredSize();
        child->Arrange(core::Rect(left, top, desired.width, desired.height));
    });
}

} // namespace layout
} // namespace cppui
