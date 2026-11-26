// filepath: include/ui/diagnostics/VisualTreeInspector.hpp
/**
 * @file VisualTreeInspector.hpp
 * @brief Declares VisualTreeInspector (F12 DevTools) for visual tree traversal, element picking,
 *        and geometry HUD overlay rendering using Pimpl encapsulation.
 *        宣告視覺樹診斷器與 F12 DevTools 控制項檢查工具（採用 Pimpl 封裝）。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace cppui {
namespace diagnostics {

/// <summary>
/// Debug snapshot metadata for a node in the visual tree.
/// 視覺樹節點除錯結構資訊。
/// </summary>
struct VisualNodeInfo {
    // Pointer to the inspected UI element / 目標 UI 元件指標
    core::UIElement* element = nullptr;
    // Runtime RTTI type name of the element / 元件執行期型別名稱
    std::string      typeName;
    // Visual bounding rectangle in local coordinates / 視覺邊界矩形
    core::Rect       bounds;
    // Zero-based depth in the visual tree / 視覺樹階層深度
    std::uint32_t    depth = 0;
};

/// <summary>
/// Visual tree inspector and DevTools overlay supporting F12 toggle, element picker, and geometry HUD.
/// 視覺樹診斷器與檢查工具 (VisualTreeInspector / DevTools)，支援 F12 喚出、元素吸管拾取模式、幾何資訊顯示與選定高亮。
/// </summary>
class VisualTreeInspector : public input::IInputInspectorHook {
public:
    /// <summary>
    /// Gets the global VisualTreeInspector singleton instance.
    /// 取得 VisualTreeInspector 全域單例。
    /// </summary>
    /// <returns>Reference to the singleton instance. / 單例引用。</returns>
    static auto Get() noexcept -> VisualTreeInspector&;

    /// <summary>
    /// Checks whether the inspector panel is currently visible.
    /// 查詢檢查工具是否顯示中。
    /// </summary>
    /// <returns>True if visible, false otherwise. / 若顯示傳回 true。</returns>
    COMPAT_NODISCARD auto IsVisible() const noexcept -> bool;

    /// <summary>
    /// Sets the visibility state of the inspector panel.
    /// 設定檢查工具可見度。
    /// </summary>
    /// <param name="visible">True to show, false to hide. / true 顯示，false 隱藏。</param>
    auto SetVisible(bool visible) -> void;

    /// <summary>
    /// Toggles the inspector panel visibility state.
    /// 切換檢查工具之顯示與隱藏狀態。
    /// </summary>
    auto Toggle() -> void;

    /// <summary>
    /// Checks whether element picker mode is currently enabled.
    /// 查詢是否處於元素吸管拾取模式 (Element Picker Mode)。
    /// </summary>
    /// <returns>True if picker mode is active, false otherwise. / 若啟用傳回 true。</returns>
    COMPAT_NODISCARD auto IsPickerModeEnabled() const noexcept -> bool;

    /// <summary>
    /// Enables or disables element picker mode.
    /// 啟用或關閉元素吸管拾取模式。
    /// </summary>
    /// <param name="enabled">True to enable, false to disable. / true 啟用，false 關閉。</param>
    auto EnablePickerMode(bool enabled) -> void;

    /// <summary>
    /// Sets the currently hovered element tracked during picker mode.
    /// 設定當前滑鼠懸停元素 (吸管模式動態追蹤)。
    /// </summary>
    /// <param name="element">Pointer to hovered element, or nullptr. / 懸停之元素指標。</param>
    auto SetHoveredElement(core::UIElement* element) -> void;

    /// <summary>
    /// Selects and inspects the specified element node.
    /// 檢查並鎖定選定之元素節點。
    /// </summary>
    /// <param name="element">Pointer to target element, or nullptr. / 目標元素指標。</param>
    auto InspectElement(core::UIElement* element) -> void;

    /// <summary>
    /// Gets the currently inspected element pointer.
    /// 取得目前選定檢查之元素指標。
    /// </summary>
    /// <returns>Inspected element pointer, or nullptr. / 元素指標 (若無則為 nullptr)。</returns>
    COMPAT_NODISCARD auto GetInspectedElement() const noexcept -> core::UIElement*;

    /// <summary>
    /// Traverses the visual tree starting at root and builds a flat pre-order node list.
    /// 遍歷走訪目標元素之視覺樹並生成階層資訊清單。
    /// </summary>
    /// <param name="root">Root UI element of the visual tree. / 視覺樹根節點。</param>
    /// <returns>Vector of visual node metadata entries. / 視覺樹節點清單。</returns>
    COMPAT_NODISCARD auto BuildVisualTree(core::UIElement* root) const -> std::vector<VisualNodeInfo>;

    /// <summary>
    /// Renders the inspector selection highlights and DevTools HUD overlay.
    /// 於繪圖上下文渲染檢查工具浮動覆蓋層 (含選中外框、懸停框、元素度量資訊 HUD)。
    /// </summary>
    /// <param name="dc">Target drawing context. / 繪圖上下文。</param>
    /// <param name="windowWidth">Window width in pixels. / 視窗寬度。</param>
    /// <param name="windowHeight">Window height in pixels. / 視窗高度。</param>
    auto RenderOverlay(rendering::DrawingContext& dc, float windowWidth, float windowHeight) -> void;

    // IInputInspectorHook implementation / IInputInspectorHook 實作

    /// <summary>
    /// Returns whether the inspector picker hook is active.
    /// 回傳元素吸管拾取掛鉤是否處於啟用狀態。
    /// </summary>
    /// <returns>True if picker mode is active. / 若吸管模式啟用傳回 true。</returns>
    COMPAT_NODISCARD auto IsPickerActive() const noexcept -> bool override;

    /// <summary>
    /// Handles mouse movement notifications during picker mode.
    /// 處理吸管模式期間的滑鼠移動命中通知。
    /// </summary>
    /// <param name="hitUI">Hit-tested UI element under the cursor. / 游標下命中的 UI 元件。</param>
    auto OnMouseMove(core::UIElement* hitUI) -> void override;

    /// <summary>
    /// Handles mouse button press notifications to select an element.
    /// 處理吸管模式期間的滑鼠按下選取通知。
    /// </summary>
    /// <param name="hitUI">Hit-tested UI element under the cursor. / 游標下命中的 UI 元件。</param>
    auto OnMouseDown(core::UIElement* hitUI) -> void override;

    /// <summary>
    /// Handles F12 key press notifications to toggle the inspector overlay.
    /// 處理 F12 按鍵通知以切換檢查工具顯示。
    /// </summary>
    /// <param name="root">Root UI element to invalidate visually. / 需觸發視覺重繪的根節點。</param>
    auto OnF12Pressed(core::UIElement& root) -> void override;

private:
    VisualTreeInspector();
    ~VisualTreeInspector() override;

    VisualTreeInspector(const VisualTreeInspector&) = delete;
    auto operator=(const VisualTreeInspector&) -> VisualTreeInspector& = delete;

    struct Impl;
    // Deep-const Pimpl pointer / 具深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace diagnostics
} // namespace cppui
