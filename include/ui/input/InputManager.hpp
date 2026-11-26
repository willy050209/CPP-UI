// filepath: include/ui/input/InputManager.hpp
/**
 * @file InputManager.hpp
 * @brief Input management hub translating raw PAL events, dispatching routed events, tracking hover, and managing pointer capture and light-dismiss popups.
 *        輸入管理中樞，負責底層原始輸入轉譯、路由事件分發、懸停追蹤與指標捕獲。
 */

#pragma once

#include <vector>
#include "compat/Compat.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/input/InputTypes.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/ILightDismissable.hpp"
#include "ui/core/LifetimeToken.hpp"

namespace cppui {
namespace core {
    class UIElement;
} // namespace core

namespace input {

/// <summary>
/// Hook interface decoupling the input layer from DevTools diagnostics.
/// 輸入層與 DevTools 診斷工具解耦掛鉤介面。
/// </summary>
class IInputInspectorHook {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IInputInspectorHook() = default;

    /// <summary>
    /// Queries whether visual tree element picker mode is active.
    /// 查詢視覺樹元件選取模式是否啟用。
    /// </summary>
    /// <returns>True if picker is active. / 若選取模式啟用傳回 true。</returns>
    COMPAT_NODISCARD virtual auto IsPickerActive() const noexcept -> bool = 0;

    /// <summary>
    /// Invoked on mouse movement while inspector picker is active.
    /// 當選取模式啟用且滑鼠移動時觸發。
    /// </summary>
    /// <param name="hitUI">Hit UIElement under pointer. / 游標命中的 UI 元件指標。</param>
    virtual auto OnMouseMove(core::UIElement* hitUI) -> void = 0;

    /// <summary>
    /// Invoked on mouse button press while inspector picker is active.
    /// 當選取模式啟用且滑鼠按下時觸發。
    /// </summary>
    /// <param name="hitUI">Hit UIElement under pointer. / 游標命中的 UI 元件指標。</param>
    virtual auto OnMouseDown(core::UIElement* hitUI) -> void = 0;

    /// <summary>
    /// Invoked when the F12 diagnostics shortcut key is pressed.
    /// 當按下 F12 診斷快捷鍵時觸發。
    /// </summary>
    /// <param name="root">Visual tree root element reference. / 視覺樹根節點引用。</param>
    virtual auto OnF12Pressed(core::UIElement& root) -> void = 0;
};

/// <summary>
/// Input management hub translating raw PAL input events into visual tree routed events,
/// while managing pointer hover tracking, pointer capture, and popup light-dismissal.
/// 輸入管理中樞，負責將來自 PAL 的 RawInputEvent 轉譯並派發為樹狀路由事件，同時管理指標懸停與指標捕獲。
/// </summary>
class InputManager {
public:
    /// <summary>
    /// Gets the singleton InputManager instance reference.
    /// 取得輸入管理器單例引用。
    /// </summary>
    /// <returns>InputManager instance reference. / InputManager 實例引用。</returns>
    static auto Get() noexcept -> InputManager&;

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    InputManager() = default;

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~InputManager() = default;

    // Non-copyable
    // 禁止拷貝
    InputManager(const InputManager&) = delete;
    auto operator=(const InputManager&) -> InputManager& = delete;

    /// <summary>
    /// Core dispatch entry point receiving raw platform window events and routing them through the visual tree.
    /// 核心分發入口：接收底層視窗原始事件並轉發至視覺樹。
    /// </summary>
    /// <param name="root">Visual tree root element reference. / 視覺樹根節點引用。</param>
    /// <param name="rawEvent">Platform raw input event structure. / 底層平台原始事件結構。</param>
    auto ProcessRawEvent(core::UIElement& root, const pal::RawInputEvent& rawEvent) -> void;

    // Cursor hover tracking
    // 游標懸停追蹤

    /// <summary>
    /// Gets the currently hovered UIElement pointer.
    /// 取得當前懸停之 UI 元件指標。
    /// </summary>
    /// <returns>Hovered UIElement pointer, or nullptr if none. / UIElement 指標，若無懸停則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetHoveredElement() const noexcept -> core::UIElement* { return m_hoveredElement; }

    // Pointer capture management
    // 指標捕獲管理

    /// <summary>
    /// Captures all subsequent pointer events for the specified element.
    /// 設定指定元件捕獲所有指標事件。
    /// </summary>
    /// <param name="element">Target UIElement pointer to capture pointer. / 欲捕獲指標之 UI 元件指標。</param>
    /// <returns>True if capture succeeded. / 若捕獲成功傳回 true。</returns>
    auto CapturePointer(core::UIElement* element) -> bool;

    /// <summary>
    /// Releases pointer capture.
    /// 釋放指標捕獲。
    /// </summary>
    /// <param name="element">Expected captured element, or nullptr for unconditional release. / 預期釋放之元件指標，傳入 nullptr 表示無條件釋放。</param>
    auto ReleasePointerCapture(core::UIElement* element = nullptr) -> void;

    /// <summary>
    /// Gets the element currently holding pointer capture.
    /// 取得目前捕獲指標之元件指標。
    /// </summary>
    /// <returns>Captured UIElement pointer, or nullptr if none. / UIElement 指標，若無捕獲則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetCapturedElement() const noexcept -> core::UIElement* { return m_capturedElement; }

    // State reset (e.g., on window focus loss or close)
    // 狀態重設 (如視窗失焦或關閉時)

    /// <summary>
    /// Resets input manager state by clearing hover, capture, and open popup tracking.
    /// 重設輸入管理器狀態 (清除懸停與捕獲)。
    /// </summary>
    auto ResetState() -> void;

    /// <summary>
    /// Notifies the input manager that an element is being destroyed to clear dangling pointers.
    /// 元件解構通知，防止懸空游標或捕獲指標。
    /// </summary>
    /// <param name="element">UIElement pointer being destroyed. / 即將解構之 UI 元件指標。</param>
    auto NotifyElementDestroyed(core::UIElement* element) noexcept -> void;

    // Popup light-dismiss management
    // 浮層彈出控制項 (Popup Light-Dismiss)

    /// <summary>
    /// Registration record pairing a light-dismissable popup with a LifetimeToken to guard against UAF.
    /// 浮層註冊記錄結構，繫結生命週期權杖以防範 UAF。
    /// </summary>
    struct OpenPopupEntry {
        ILightDismissable*  popup = nullptr;
        core::LifetimeToken token;
    };

    /// <summary>
    /// Registers an open popup for light-dismiss monitoring with optional LifetimeToken protection.
    /// 註冊當前已開啟之浮層 (用於 Light-Dismiss 監聽，支援生命週期權杖防護)。
    /// </summary>
    /// <param name="popup">Open ILightDismissable popup pointer. / 開啟之 ILightDismissable 指標。</param>
    /// <param name="token">Optional lifetime token (auto-bound if empty). / 生命週期權杖 (可選，預設自動關聯)。</param>
    auto RegisterOpenPopup(ILightDismissable* popup, core::LifetimeToken token = core::LifetimeToken{}) -> void;

    /// <summary>
    /// Unregisters a closed popup from light-dismiss monitoring.
    /// 註銷已關閉之浮層。
    /// </summary>
    /// <param name="popup">Closed ILightDismissable popup pointer. / 關閉之 ILightDismissable 指標。</param>
    auto UnregisterOpenPopup(ILightDismissable* popup) -> void;

    /// <summary>
    /// Gets the list of all currently alive and open popups.
    /// 取得當前所有存活且已開啟之浮層清單。
    /// </summary>
    /// <returns>Constant reference to active ILightDismissable pointer vector. / ILightDismissable 指標陣列常數引用。</returns>
    COMPAT_NODISCARD auto GetOpenPopups() const -> const std::vector<ILightDismissable*>&;

    // Raw event dispatch helpers
    // 分流事件處理輔助方法

    /// <summary>
    /// Processes a raw mouse move event.
    /// 處理滑鼠移動原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="mouseData">Raw mouse event payload. / 滑鼠事件原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessMouseMove(core::UIElement& root, const pal::RawMouseEventData& mouseData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw mouse button press event.
    /// 處理滑鼠按鍵下壓原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="mouseData">Raw mouse event payload. / 滑鼠事件原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessMouseDown(core::UIElement& root, const pal::RawMouseEventData& mouseData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw mouse button release event.
    /// 處理滑鼠按鍵釋放原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="mouseData">Raw mouse event payload. / 滑鼠事件原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessMouseUp(core::UIElement& root, const pal::RawMouseEventData& mouseData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw mouse wheel scroll event.
    /// 處理滑鼠滾輪滾動原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="mouseData">Raw mouse event payload. / 滑鼠事件原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessMouseWheel(core::UIElement& root, const pal::RawMouseEventData& mouseData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw keyboard key press event.
    /// 處理鍵盤按鍵下壓原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="keyData">Raw key event payload. / 按鍵原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessKeyDown(core::UIElement& root, const pal::RawKeyEventData& keyData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw keyboard key release event.
    /// 處理鍵盤按鍵釋放原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="keyData">Raw key event payload. / 按鍵原始資料。</param>
    /// <param name="mods">Keyboard modifier key flags. / 修飾鍵狀態。</param>
    auto ProcessKeyUp(core::UIElement& root, const pal::RawKeyEventData& keyData, pal::KeyModifiers mods) -> void;

    /// <summary>
    /// Processes a raw keyboard text input event.
    /// 處理鍵盤文字輸入原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="textData">Raw text input payload. / 文字輸入原始資料。</param>
    auto ProcessTextInput(core::UIElement& root, const pal::RawTextInputData& textData) -> void;

    /// <summary>
    /// Processes a raw IME composition or committed text event.
    /// 處理 IME 輸入法組字/定稿原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    /// <param name="imeData">Raw IME event payload. / IME 事件原始資料。</param>
    auto ProcessImeComposition(core::UIElement& root, const pal::RawImeData& imeData) -> void;

    /// <summary>
    /// Processes a raw IME end-of-composition event.
    /// 處理 IME 結束組字原始事件。
    /// </summary>
    /// <param name="root">Visual tree root element. / 視覺樹根節點。</param>
    auto ProcessImeEndComposition(core::UIElement& root) -> void;

    /// <summary>
    /// Registers the DevTools diagnostics inspector hook.
    /// 註冊 DevTools 診斷掛鉤介面。
    /// </summary>
    /// <param name="hook">Diagnostics hook pointer. / 診斷掛鉤指標。</param>
    auto SetInspectorHook(IInputInspectorHook* hook) noexcept -> void { m_inspectorHook = hook; }

    /// <summary>
    /// Gets the currently registered DevTools diagnostics inspector hook.
    /// 取得當前 DevTools 診斷掛鉤介面。
    /// </summary>
    /// <returns>Diagnostics hook pointer. / 診斷掛鉤指標。</returns>
    COMPAT_NODISCARD auto GetInspectorHook() const noexcept -> IInputInspectorHook* { return m_inspectorHook; }

private:
    auto UpdateHover(core::UIElement* newHover, core::Point windowPos, pal::KeyModifiers mods) -> void;
    auto PruneDeadPopups() const -> void;

    core::UIElement*                        m_hoveredElement = nullptr;
    core::UIElement*                        m_capturedElement = nullptr;
    mutable std::vector<OpenPopupEntry>     m_openPopups;
    mutable std::vector<ILightDismissable*> m_activePopupsCache;
    IInputInspectorHook*                    m_inspectorHook = nullptr;
};

} // namespace input
} // namespace cppui
