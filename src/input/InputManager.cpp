// filepath: src/input/InputManager.cpp
/**
 * @file InputManager.cpp
 * @brief Implements raw input event translation, routed event dispatch, hover tracking, pointer capture, and light-dismiss popup handling.
 *        實作底層原始輸入轉譯、路由事件分發、懸停追蹤、指標捕獲與浮層 Light-Dismiss 控制。
 */

#include "ui/input/InputManager.hpp"
#include <cstdint>
#include <string>
#include "ui/input/EventRoute.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace input {

namespace {

// Tail-recursive ancestor check verifying whether the hit visual lies inside a popup or its placement target.
// 尾遞迴祖先檢查：判斷命中視覺節點是否位於浮層或其錨定目標之內部。
auto isHitInsidePopupOrTarget(
    const core::Visual* const current,
    const core::UIElement* const popupElement,
    const core::UIElement* const placementTarget
) noexcept -> bool {
    if (!current) {
        return false;
    }
    if ((popupElement && current == popupElement) ||
        (placementTarget && current == placementTarget)) {
        return true;
    }
    return isHitInsidePopupOrTarget(current->GetVisualParent(), popupElement, placementTarget);
}

// Tail-recursive helper closing the topmost alive popup on Escape key press.
// 尾遞迴輔助函式：於按下 Escape 鍵時關閉最頂層且仍存活之浮層。
auto dismissTopAlivePopup(std::vector<InputManager::OpenPopupEntry>& openPopups) -> bool {
    if (openPopups.empty()) {
        return false;
    }
    const auto entry = openPopups.back();
    openPopups.pop_back();
    if (entry.token.HasHandle() && !entry.token.IsAlive()) {
        return dismissTopAlivePopup(openPopups);
    }
    if (entry.popup) {
        entry.popup->SetIsOpen(false);
        return true;
    }
    return dismissTopAlivePopup(openPopups);
}

// Pure helper encoding a UTF-32 Unicode codepoint into a UTF-8 string.
// 純函式輔助：將 UTF-32 Unicode 碼點編碼為 UTF-8 字串。
auto encodeUtf8Codepoint(const std::uint32_t cp) -> std::string {
    std::string utf8Str;
    if (cp <= 0x7F) {
        utf8Str.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        utf8Str.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        utf8Str.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        utf8Str.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        utf8Str.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        utf8Str.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0x10FFFF) {
        utf8Str.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        utf8Str.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        utf8Str.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        utf8Str.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return utf8Str;
}

} // anonymous namespace

auto InputManager::Get() noexcept -> InputManager& {
    static InputManager s_instance;
    return s_instance;
}

auto InputManager::UpdateHover(
    core::UIElement* const newHover,
    const core::Point windowPos,
    const pal::KeyModifiers mods
) -> void {
    if (m_hoveredElement == newHover) {
        return;
    }

    core::UIElement* const oldHover = m_hoveredElement;
    m_hoveredElement = newHover;

    if (oldHover) {
        PointerEventArgs exitArgs(StandardEvents::PointerExited, oldHover, windowPos, pal::RawMouseButton::None, mods);
        EventRoute route(oldHover);
        route.DispatchDirect(StandardEvents::PointerExited, exitArgs);
    }

    if (newHover) {
        PointerEventArgs enterArgs(StandardEvents::PointerEntered, newHover, windowPos, pal::RawMouseButton::None, mods);
        EventRoute route(newHover);
        route.DispatchDirect(StandardEvents::PointerEntered, enterArgs);
    }
}

auto InputManager::CapturePointer(core::UIElement* const element) -> bool {
    if (!element) {
        return false;
    }
    m_capturedElement = element;
    return true;
}

auto InputManager::ReleasePointerCapture(core::UIElement* const element) -> void {
    if (!element || m_capturedElement == element) {
        m_capturedElement = nullptr;
    }
}

auto InputManager::PruneDeadPopups() const -> void {
    const auto removed = compat::ranges::remove_if(
        m_openPopups,
        [](const OpenPopupEntry& entry) noexcept -> bool {
            return !entry.popup || (entry.token.HasHandle() && !entry.token.IsAlive());
        }
    );
    m_openPopups.erase(removed.begin(), removed.end());
}

auto InputManager::ResetState() -> void {
    m_capturedElement = nullptr;
    m_hoveredElement = nullptr;
    m_openPopups.clear();
    m_activePopupsCache.clear();
}

auto InputManager::NotifyElementDestroyed(core::UIElement* const element) noexcept -> void {
    if (m_hoveredElement == element) {
        m_hoveredElement = nullptr;
    }
    if (m_capturedElement == element) {
        m_capturedElement = nullptr;
    }
    if (auto* const dismissable = dynamic_cast<ILightDismissable*>(element)) {
        UnregisterOpenPopup(dismissable);
    }
    PruneDeadPopups();
}

auto InputManager::RegisterOpenPopup(ILightDismissable* const popup, core::LifetimeToken token) -> void {
    if (!popup) {
        return;
    }
    PruneDeadPopups();

    if (!token.HasHandle()) {
        if (auto* const elem = dynamic_cast<core::UIElement*>(popup)) {
            token = elem->GetLifetimeToken();
        }
    }

    const auto it = compat::ranges::find_if(
        m_openPopups,
        [popup](const OpenPopupEntry& entry) noexcept -> bool {
            return entry.popup == popup;
        }
    );
    if (it == m_openPopups.end()) {
        m_openPopups.push_back({ popup, token });
    } else {
        it->token = token;
    }
}

auto InputManager::UnregisterOpenPopup(ILightDismissable* const popup) -> void {
    if (!popup) {
        return;
    }
    const auto it = compat::ranges::find_if(
        m_openPopups,
        [popup](const OpenPopupEntry& entry) noexcept -> bool {
            return entry.popup == popup;
        }
    );
    if (it != m_openPopups.end()) {
        m_openPopups.erase(it);
    }
    PruneDeadPopups();
}

auto InputManager::GetOpenPopups() const -> const std::vector<ILightDismissable*>& {
    PruneDeadPopups();
    m_activePopupsCache.clear();
    m_activePopupsCache.reserve(m_openPopups.size());
    for (const auto& entry : m_openPopups | compat::views::filter([](const OpenPopupEntry& e) noexcept -> bool {
        return e.popup && (!e.token.HasHandle() || e.token.IsAlive());
    })) {
        m_activePopupsCache.push_back(entry.popup);
    }
    return m_activePopupsCache;
}

auto InputManager::ProcessMouseMove(
    core::UIElement& root,
    const pal::RawMouseEventData& mouseData,
    const pal::KeyModifiers mods
) -> void {
    core::Visual* const hitVisual = root.HitTest(mouseData.position);
    auto* const hitUI = dynamic_cast<core::UIElement*>(hitVisual);

    if (m_inspectorHook && m_inspectorHook->IsPickerActive()) {
        m_inspectorHook->OnMouseMove(hitUI);
        root.InvalidateVisual();
    }

    UpdateHover(hitUI, mouseData.position, mods);

    core::UIElement* target = m_capturedElement ? m_capturedElement : hitUI;
    if (!target) {
        target = &root;
    }

    PointerEventArgs args(
        StandardEvents::PointerMoved,
        target,
        mouseData.position,
        mouseData.button,
        mods,
        mouseData.clickCount,
        mouseData.wheelDeltaX,
        mouseData.wheelDeltaY
    );
    EventRoute route(target);
    route.Dispatch(StandardEvents::PreviewPointerMoved, StandardEvents::PointerMoved, args);
}

auto InputManager::ProcessMouseDown(
    core::UIElement& root,
    const pal::RawMouseEventData& mouseData,
    const pal::KeyModifiers mods
) -> void {
    core::Visual* const hitVisual = root.HitTest(mouseData.position);
    auto* const hitUI = dynamic_cast<core::UIElement*>(hitVisual);

    if (m_inspectorHook && m_inspectorHook->IsPickerActive()) {
        m_inspectorHook->OnMouseDown(hitUI ? hitUI : &root);
        root.InvalidateVisual();
    }

    PruneDeadPopups();

    // Light-Dismiss: close open non-stays-open popups when clicking outside the popup and its placement target
    // Light-Dismiss：若存在開啟且未鎖定常開的浮層，且點擊落於該浮層及其目標之外，則自動收合
    if (!m_openPopups.empty()) {
        const auto snapshot = m_openPopups;
        std::vector<ILightDismissable*> toClose;
        for (const auto& entry : snapshot) {
            if (entry.token.HasHandle() && !entry.token.IsAlive()) {
                continue;
            }
            ILightDismissable* const popup = entry.popup;
            if (!popup || popup->StaysOpen()) {
                continue;
            }

            const auto it = compat::ranges::find_if(
                m_openPopups,
                [popup](const OpenPopupEntry& e) noexcept -> bool {
                    return e.popup == popup;
                }
            );
            if (it == m_openPopups.end()) {
                continue;
            }

            const auto* const popupElement = dynamic_cast<const core::UIElement*>(popup);
            const bool isInside = isHitInsidePopupOrTarget(hitUI, popupElement, popup->PlacementTarget());
            if (!isInside) {
                toClose.push_back(popup);
            }
        }
        for (ILightDismissable* const popup : toClose) {
            const auto it = compat::ranges::find_if(
                m_openPopups,
                [popup](const OpenPopupEntry& e) noexcept -> bool {
                    return e.popup == popup;
                }
            );
            if (it != m_openPopups.end() && (!it->token.HasHandle() || it->token.IsAlive())) {
                popup->SetIsOpen(false);
            }
        }
    }

    core::UIElement* target = m_capturedElement ? m_capturedElement : hitUI;
    if (!target) {
        target = &root;
    }

    // Automatically focus the hit element if focusable
    // 點擊命中自動獲焦 (若目標元件支援 Focus)
    if (hitUI && hitUI->IsFocusable()) {
        FocusManager::Get().SetFocus(hitUI);
    }

    PointerEventArgs args(
        StandardEvents::PointerPressed,
        target,
        mouseData.position,
        mouseData.button,
        mods,
        mouseData.clickCount,
        mouseData.wheelDeltaX,
        mouseData.wheelDeltaY
    );
    EventRoute route(target);
    route.Dispatch(StandardEvents::PreviewPointerPressed, StandardEvents::PointerPressed, args);
}

auto InputManager::ProcessMouseUp(
    core::UIElement& root,
    const pal::RawMouseEventData& mouseData,
    const pal::KeyModifiers mods
) -> void {
    core::Visual* const hitVisual = root.HitTest(mouseData.position);
    auto* const hitUI = dynamic_cast<core::UIElement*>(hitVisual);

    core::UIElement* target = m_capturedElement ? m_capturedElement : hitUI;
    if (!target) {
        target = &root;
    }

    PointerEventArgs args(
        StandardEvents::PointerReleased,
        target,
        mouseData.position,
        mouseData.button,
        mods,
        mouseData.clickCount,
        mouseData.wheelDeltaX,
        mouseData.wheelDeltaY
    );
    EventRoute route(target);
    route.Dispatch(StandardEvents::PreviewPointerReleased, StandardEvents::PointerReleased, args);
}

auto InputManager::ProcessMouseWheel(
    core::UIElement& root,
    const pal::RawMouseEventData& mouseData,
    const pal::KeyModifiers mods
) -> void {
    core::Visual* const hitVisual = root.HitTest(mouseData.position);
    auto* const hitUI = dynamic_cast<core::UIElement*>(hitVisual);

    core::UIElement* target = m_capturedElement ? m_capturedElement : hitUI;
    if (!target) {
        target = &root;
    }

    PointerEventArgs args(
        StandardEvents::PointerWheel,
        target,
        mouseData.position,
        mouseData.button,
        mods,
        mouseData.clickCount,
        mouseData.wheelDeltaX,
        mouseData.wheelDeltaY
    );
    EventRoute route(target);
    route.DispatchBubble(StandardEvents::PointerWheel, args);
}

auto InputManager::ProcessKeyDown(
    core::UIElement& root,
    const pal::RawKeyEventData& keyData,
    const pal::KeyModifiers mods
) -> void {
    const Key key = static_cast<Key>(keyData.virtualKey);

    // Check Escape key to close the topmost open popup
    // 檢查 Escape 鍵關閉頂層 Popup
    if (key == Key::Escape) {
        PruneDeadPopups();
        if (dismissTopAlivePopup(m_openPopups)) {
            // Consume Escape key when a popup is closed
            // 優先消費 ESC 鍵關閉浮層
            return;
        }
    }

    // Check F12 key to toggle DevTools Visual Tree Inspector (supports standard 0x7B and compatible 0x77)
    // 檢查 F12 鍵切換 DevTools Visual Tree Inspector (支援標準 0x7B 與相容 0x77)
    if ((key == Key::F12 || keyData.virtualKey == 0x77) && m_inspectorHook) {
        m_inspectorHook->OnF12Pressed(root);
        return;
    }

    // Check Tab / Shift+Tab keyboard focus navigation
    // 檢查 Tab / Shift+Tab 鍵盤焦點導航
    if (key == Key::Tab) {
        const bool shiftPressed = pal::HasModifier(mods, pal::KeyModifiers::Shift);
        if (FocusManager::Get().MoveFocus(&root, !shiftPressed)) {
            // Consume Tab key after successful focus navigation to prevent forwarding to the new focus target
            // 成功導航焦點，終止該按鍵派發以防止轉移至新焦點
            return;
        }
    }

    core::UIElement* target = FocusManager::Get().GetFocusedElement();
    if (!target) {
        target = &root;
    }

    KeyEventArgs args(
        StandardEvents::KeyDown,
        target,
        keyData.virtualKey,
        keyData.scanCode,
        keyData.isRepeat,
        mods
    );
    EventRoute route(target);
    route.Dispatch(StandardEvents::PreviewKeyDown, StandardEvents::KeyDown, args);
}

auto InputManager::ProcessKeyUp(
    core::UIElement& root,
    const pal::RawKeyEventData& keyData,
    const pal::KeyModifiers mods
) -> void {
    core::UIElement* target = FocusManager::Get().GetFocusedElement();
    if (!target) {
        target = &root;
    }

    KeyEventArgs args(
        StandardEvents::KeyUp,
        target,
        keyData.virtualKey,
        keyData.scanCode,
        keyData.isRepeat,
        mods
    );
    EventRoute route(target);
    route.Dispatch(StandardEvents::PreviewKeyUp, StandardEvents::KeyUp, args);
}

auto InputManager::ProcessTextInput(core::UIElement& root, const pal::RawTextInputData& textData) -> void {
    const std::uint32_t cp = textData.codepoint;
    // Filter out non-printable ASCII control characters (e.g., \t, \r, \b, \x1b) to prevent insertion into text fields
    // 過濾非列印 ASCII 控制字元 (如 \t, \r, \b, \x1b)，防止控制鍵作為字串插入單行文字方塊
    if (cp < 0x20) {
        return;
    }

    core::UIElement* target = FocusManager::Get().GetFocusedElement();
    if (!target) {
        target = &root;
    }

    const std::string utf8Str = encodeUtf8Codepoint(cp);
    TextInputEventArgs args(
        StandardEvents::TextInput,
        target,
        cp,
        compat::string_view(utf8Str.data(), utf8Str.size())
    );
    EventRoute route(target);
    route.DispatchBubble(StandardEvents::TextInput, args);
}

auto InputManager::ProcessImeComposition(core::UIElement& root, const pal::RawImeData& imeData) -> void {
    core::UIElement* target = FocusManager::Get().GetFocusedElement();
    if (!target) {
        target = &root;
    }

    ImeCompositionEventArgs args(
        StandardEvents::ImeComposition,
        target,
        compat::string_view(imeData.text),
        imeData.cursorPosition,
        imeData.isResult
    );
    EventRoute route(target);
    route.DispatchBubble(StandardEvents::ImeComposition, args);
}

auto InputManager::ProcessImeEndComposition(core::UIElement& root) -> void {
    core::UIElement* target = FocusManager::Get().GetFocusedElement();
    if (!target) {
        target = &root;
    }

    ImeCompositionEventArgs args(
        StandardEvents::ImeComposition,
        target,
        compat::string_view(),
        0,
        false
    );
    EventRoute route(target);
    route.DispatchBubble(StandardEvents::ImeComposition, args);
}

auto InputManager::ProcessRawEvent(core::UIElement& root, const pal::RawInputEvent& rawEvent) -> void {
    switch (rawEvent.type) {
    case pal::RawEventType::MouseMove:
        ProcessMouseMove(root, rawEvent.mouse, rawEvent.modifiers);
        break;
    case pal::RawEventType::MouseDown:
        ProcessMouseDown(root, rawEvent.mouse, rawEvent.modifiers);
        break;
    case pal::RawEventType::MouseUp:
        ProcessMouseUp(root, rawEvent.mouse, rawEvent.modifiers);
        break;
    case pal::RawEventType::MouseWheel:
        ProcessMouseWheel(root, rawEvent.mouse, rawEvent.modifiers);
        break;
    case pal::RawEventType::KeyDown:
        ProcessKeyDown(root, rawEvent.key, rawEvent.modifiers);
        break;
    case pal::RawEventType::KeyUp:
        ProcessKeyUp(root, rawEvent.key, rawEvent.modifiers);
        break;
    case pal::RawEventType::TextInput:
        ProcessTextInput(root, rawEvent.text);
        break;
    case pal::RawEventType::ImeComposition:
        ProcessImeComposition(root, rawEvent.ime);
        break;
    case pal::RawEventType::ImeEndComposition:
        ProcessImeEndComposition(root);
        break;
    case pal::RawEventType::WindowFocusLost:
        ResetState();
        break;
    default:
        break;
    }
}

} // namespace input
} // namespace cppui
