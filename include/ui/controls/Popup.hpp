// filepath: include/ui/controls/Popup.hpp
/**
 * @file Popup.hpp
 * @brief Declares the Popup control that presents content in a floating overlay layer with smart placement, boundary auto-flip, and light-dismiss support.
 *        宣告懸浮彈出控制項 (Popup)，於頂層浮層呈現內容，支援智慧定位、邊界自動翻轉與外部點擊關閉。
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/input/ILightDismissable.hpp"

namespace cppui {
namespace controls {

class OverlayLayer;

/// <summary>
/// Enumeration of popup dock placement modes.
/// 彈出層停靠定位模式列舉。
/// </summary>
enum class PlacementMode : std::uint8_t {
    Bottom = 0,
    Top,
    Left,
    Right,
    Mouse,
    Custom
};

/// <summary>
/// Floating popup control (Popup) rendered in the top-most OverlayLayer,
/// featuring boundary-flip placement, custom offsets, and light-dismiss support.
/// 懸浮彈出控制項 (Popup)，透過 OverlayLayer 於視窗最頂層呈現內容，
/// 具備邊界防溢出自動翻轉、自訂偏移與 Light-Dismiss 外部關閉機制。
/// </summary>
class Popup : public ContentControl, public input::ILightDismissable {
public:
    using PopupEventHandler = std::function<void(Popup&)>;

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    Popup();

    /// <summary>
    /// Constructs a Popup hosting the specified content element.
    /// 建構帶有特定內容之 Popup。
    /// </summary>
    /// <param name="content">Content element shared pointer. / 內容元件指標。</param>
    explicit Popup(std::shared_ptr<core::UIElement> content);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~Popup() override;

    /// <summary>
    /// Queries whether the popup is currently open.
    /// 查詢彈出層當前是否處於開啟狀態。
    /// </summary>
    /// <returns>True if open; otherwise false. / 若已開啟傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool { return m_isOpen; }

    /// <summary>
    /// Opens or closes the popup.
    /// 設定彈出層開啟或關閉狀態。
    /// </summary>
    /// <param name="value">True to open; false to close. / true 開啟，false 關閉。</param>
    auto SetIsOpen(bool value) -> void override;

    /// <summary>
    /// Opens the popup.
    /// 開啟彈出層。
    /// </summary>
    auto Open() -> void { SetIsOpen(true); }

    /// <summary>
    /// Closes the popup.
    /// 關閉彈出層。
    /// </summary>
    auto Close() -> void { SetIsOpen(false); }

    /// <summary>
    /// Queries whether the popup stays open on outside interaction (false enables light-dismiss).
    /// 查詢是否保持開啟 (若為 false 則啟用外部點擊或 ESC 鍵 Light-Dismiss 自動關閉)。
    /// </summary>
    /// <returns>True if the popup stays open. / 若保持開啟傳回 true。</returns>
    COMPAT_NODISCARD auto StaysOpen() const noexcept -> bool override { return m_staysOpen; }

    /// <summary>
    /// Sets whether the popup stays open on outside clicks.
    /// 設定是否保持開啟。
    /// </summary>
    /// <param name="value">True to stay open; false to enable light-dismiss. / true 保持開啟，false 啟用自動收合。</param>
    auto SetStaysOpen(bool value) noexcept -> void { m_staysOpen = value; }

    /// <summary>
    /// Gets the anchor placement target element.
    /// 取得定位目標參考元件。
    /// </summary>
    /// <returns>Target element pointer, or nullptr if unset. / 目標元件指標，若未設定傳回 nullptr。</returns>
    COMPAT_NODISCARD auto PlacementTarget() const noexcept -> core::UIElement* override { return m_placementTarget; }

    /// <summary>
    /// Sets the anchor placement target element.
    /// 設定定位目標參考元件。
    /// </summary>
    /// <param name="target">Target element pointer. / 目標元件指標。</param>
    auto SetPlacementTarget(core::UIElement* target) -> void;

    /// <summary>
    /// Gets the dock placement mode.
    /// 取得停靠定位模式。
    /// </summary>
    /// <returns>PlacementMode enum value. / PlacementMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetPlacementMode() const noexcept -> PlacementMode { return m_placementMode; }

    /// <summary>
    /// Sets the dock placement mode.
    /// 設定停靠定位模式。
    /// </summary>
    /// <param name="mode">PlacementMode enum value. / PlacementMode 列舉值。</param>
    auto SetPlacementMode(PlacementMode mode) noexcept -> void;

    /// <summary>
    /// Gets the additional placement offset in pixels.
    /// 取得額外定位位移 (像素)。
    /// </summary>
    /// <returns>Point offset. / Point 座標位移。</returns>
    COMPAT_NODISCARD auto GetOffset() const noexcept -> core::Point { return m_offset; }

    /// <summary>
    /// Sets the additional placement offset.
    /// 設定額外定位位移。
    /// </summary>
    /// <param name="offset">Point offset. / Point 座標位移。</param>
    auto SetOffset(core::Point offset) noexcept -> void;

    /// <summary>
    /// Gets the horizontal placement offset.
    /// 取得水平額外位移。
    /// </summary>
    /// <returns>Horizontal offset in pixels. / 水平位移。</returns>
    COMPAT_NODISCARD auto GetHorizontalOffset() const noexcept -> float { return m_offset.x; }

    /// <summary>
    /// Sets the horizontal placement offset.
    /// 設定水平額外位移。
    /// </summary>
    /// <param name="x">Horizontal offset in pixels. / 水平位移。</param>
    auto SetHorizontalOffset(float x) noexcept -> void;

    /// <summary>
    /// Gets the vertical placement offset.
    /// 取得垂直額外位移。
    /// </summary>
    /// <returns>Vertical offset in pixels. / 垂直位移。</returns>
    COMPAT_NODISCARD auto GetVerticalOffset() const noexcept -> float { return m_offset.y; }

    /// <summary>
    /// Sets the vertical placement offset.
    /// 設定垂直額外位移。
    /// </summary>
    /// <param name="y">Vertical offset in pixels. / 垂直位移。</param>
    auto SetVerticalOffset(float y) noexcept -> void;

    /// <summary>
    /// Recalculates and updates popup geometry within the window, performing auto-flip and clamping.
    /// 重新計算並更新彈出層於視窗中的幾何位置（執行自動翻轉與邊界限制）。
    /// </summary>
    auto UpdatePlacement() -> void;

    /// <summary>
    /// Registers a handler invoked after the popup opens.
    /// 註冊彈出層已開啟事件回呼。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件委派常式。</param>
    auto AddOpenedHandler(PopupEventHandler handler) -> void;

    /// <summary>
    /// Registers a handler invoked after the popup closes.
    /// 註冊彈出層已關閉事件回呼。
    /// </summary>
    /// <param name="handler">Event handler callback. / 事件委派常式。</param>
    auto AddClosedHandler(PopupEventHandler handler) -> void;

protected:
    /// <summary>
    /// Virtual hook invoked when the popup opens.
    /// 彈出層開啟時之虛擬回呼掛鉤。
    /// </summary>
    virtual auto OnOpened() -> void;

    /// <summary>
    /// Virtual hook invoked when the popup closes.
    /// 彈出層關閉時之虛擬回呼掛鉤。
    /// </summary>
    virtual auto OnClosed() -> void;

private:
    // Open state flag / 開啟狀態旗標
    bool m_isOpen = false;
    // Stay-open flag disabling light-dismiss / 常開狀態旗標 (停用 Light-Dismiss)
    bool m_staysOpen = false;
    // Anchor placement target / 定位錨點目標元件
    core::UIElement* m_placementTarget = nullptr;
    // Placement mode / 停靠定位模式
    PlacementMode m_placementMode = PlacementMode::Bottom;
    // Additional pixel offset / 額外像素位移
    core::Point m_offset{ 0.0f, 0.0f };

    // Currently attached OverlayLayer / 當前掛載之 OverlayLayer
    OverlayLayer* m_currentOverlayLayer = nullptr;
    // Observer token guarding against dangling OverlayLayer access during teardown / 防護 OverlayLayer 銷毀順序之生命週期觀察權杖
    core::LifetimeToken m_overlayToken;
    // Registered opened event callbacks / 已註冊之開啟事件回呼清單
    std::vector<PopupEventHandler> m_openedHandlers;
    // Registered closed event callbacks / 已註冊之關閉事件回呼清單
    std::vector<PopupEventHandler> m_closedHandlers;
};

} // namespace controls
} // namespace cppui
