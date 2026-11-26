// filepath: src/layout/Panel.cpp
/**
 * @file Panel.cpp
 * @brief Implements Panel child management, visual hierarchy synchronization,
 *        and fail-fast null/self-reference validation.
 *        實作 Panel 子元件集合管理、視覺樹階層同步與 Fail-Fast 參數驗證。
 */

#include "ui/layout/Panel.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace layout {

Panel::~Panel() {
    m_isDestroying = true;
    ClearChildren();
}

auto Panel::AddChild(std::shared_ptr<core::UIElement> child) -> void {
    // Fail-fast validation against null or self-nesting / 參數非空與自我嵌套檢查
    if (!child) {
        throw std::invalid_argument("Panel::AddChild: child cannot be null.");
    }
    if (child.get() == this) {
        throw std::invalid_argument("Panel::AddChild: cannot add panel as child of itself.");
    }

    AddVisualChild(child);
    m_children.push_back(std::move(child));
    InvalidateMeasure();
}

auto Panel::RemoveChild(const std::shared_ptr<core::UIElement>& child) -> void {
    if (!child) {
        throw std::invalid_argument("Panel::RemoveChild: child cannot be null.");
    }
    RemoveChild(child.get());
}

auto Panel::RemoveChild(core::UIElement* const child) -> void {
    if (!child) {
        throw std::invalid_argument("Panel::RemoveChild: child cannot be null.");
    }
    if (m_isDestroying) {
        return;
    }

    RemoveVisualChild(child);
    const auto it = std::find_if(
        m_children.begin(),
        m_children.end(),
        [child](const std::shared_ptr<core::UIElement>& entry) noexcept -> bool {
            return entry.get() == child;
        }
    );
    if (it != m_children.end()) {
        m_children.erase(it);
        InvalidateMeasure();
    }
}

auto Panel::ClearChildren() -> void {
    auto detached = std::move(m_children);
    m_children.clear();
    ClearVisualChildren();
    detached.clear();
    if (!m_isDestroying) {
        InvalidateMeasure();
    }
}

auto Panel::GetChild(const std::size_t index) const noexcept -> core::UIElement* {
    if (index >= m_children.size()) {
        return nullptr;
    }
    return m_children[index].get();
}

} // namespace layout
} // namespace cppui
