// filepath: src/controls/Label.cpp
/**
 * @file Label.cpp
 * @brief Implementation of the Label control and target focus forwarding.
 *        標籤控制項實作與目標焦點轉發邏輯。
 */

#include "ui/controls/Label.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include <utility>

namespace cppui {
namespace controls {

Label::Label() : ContentControl() {
    InitializeLabel();
}

Label::Label(compat::string_view text) : ContentControl(text) {
    InitializeLabel();
}

Label::Label(std::shared_ptr<core::UIElement> content) : ContentControl(std::move(content)) {
    InitializeLabel();
}

auto Label::InitializeLabel() -> void {
    SetBackground(core::Color(0, 0, 0, 0));
    SetBorderThickness(core::Thickness(0.0f));
    SetPadding(core::Thickness(2.0f, 2.0f, 2.0f, 2.0f));
    SetFocusable(false);
    SetTabStop(false);
    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;

    // Forward input focus to the associated target control on click
    // 點擊時將輸入焦點轉移至關聯之目標控制項
    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (m_target != nullptr && m_target->IsEnabled()) {
            m_target->Focus();
            e.SetHandled(true);
        }
    });
}

} // namespace controls
} // namespace cppui
