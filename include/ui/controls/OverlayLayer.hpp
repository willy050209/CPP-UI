// filepath: include/ui/controls/OverlayLayer.hpp
/**
 * @file OverlayLayer.hpp
 * @brief Declares the OverlayLayer panel that hosts floating and popup elements above normal window content without clipping.
 *        宣告頂層懸浮容器 (OverlayLayer)，於一般視窗內容上方承載不受裁切之 Popup 與浮動控制項。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/layout/Panel.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Top-most floating overlay container (OverlayLayer) attached at the form root
/// to host Popups, ContextMenus, and ToolTips free from parent clipping.
/// 視窗最頂層懸浮容器 (OverlayLayer)，掛載於表單根節點最頂端，
/// 用於承載 Popup、ContextMenu、ToolTip 等不受父容器裁切之浮動控制項。
/// </summary>
class OverlayLayer : public layout::Panel {
public:
    /// <summary>
    /// Constructs an empty OverlayLayer container instance.
    /// 建構空白浮層容器實例。
    /// </summary>
    OverlayLayer();

    /// <summary>
    /// Virtual destructor safely detaching floating children before teardown.
    /// 虛擬解構子，於子物件銷毀前安全卸載浮動子元件。
    /// </summary>
    ~OverlayLayer() override;

    /// <summary>
    /// Adds a floating child element to the overlay layer.
    /// 新增浮動子元件至浮層中。
    /// </summary>
    /// <param name="element">Shared pointer to the floating element; must not be nullptr. / 浮動子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    auto AddFloatingElement(std::shared_ptr<core::UIElement> element) -> void;

    /// <summary>
    /// Removes a specific floating child element from the overlay layer.
    /// 從浮層中移除指定浮動子元件。
    /// </summary>
    /// <param name="element">Shared pointer to the floating element to remove; must not be nullptr. / 待移除之浮動子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    auto RemoveFloatingElement(const std::shared_ptr<core::UIElement>& element) -> void;

    /// <summary>
    /// Removes a specific floating child element by raw pointer (destructor-safe).
    /// 依原始指標從浮層中移除指定浮動子元件 (解構安全)。
    /// </summary>
    /// <param name="element">Raw pointer to the floating element to remove; must not be nullptr. / 待移除之浮動子元件裸指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    auto RemoveFloatingElement(core::UIElement* element) -> void;

    /// <summary>
    /// Gets the current count of hosted floating child elements.
    /// 取得當前承載之浮動子元件數量。
    /// </summary>
    /// <returns>Number of floating elements. / 浮動子元件數量。</returns>
    COMPAT_NODISCARD auto GetFloatingElementCount() const noexcept -> std::size_t;

    /// <summary>
    /// Hit-testing override: returns a hit visible floating child, or nullptr for click-through.
    /// 命中測試覆寫：僅在命中內部實際可見之浮動子元件時回傳該元件，否則回傳 nullptr 實現點擊穿透。
    /// </summary>
    /// <param name="localPoint">Point in this element's local coordinate space. / 本元件局部座標。</param>
    /// <returns>Hit Visual pointer, or nullptr if no floating child was hit. / 命中之視覺元件指標，若未命中任何浮動子元件傳回 nullptr。</returns>
    auto HitTest(core::Point localPoint) -> core::Visual* override;

    /// <summary>
    /// Traverses the visual tree ancestors to find the owning Form's OverlayLayer.
    /// 沿著視覺樹祖先鏈搜尋所屬表單之 OverlayLayer。
    /// </summary>
    /// <param name="element">Starting UIElement pointer. / 起點 UI 元件指標。</param>
    /// <returns>Pointer to the owning OverlayLayer, or nullptr if not found. / 所屬之 OverlayLayer 指標，若未找到回傳 nullptr。</returns>
    COMPAT_NODISCARD static auto GetOverlayLayer(core::UIElement* element) -> OverlayLayer*;

protected:
    /// <summary>
    /// Measures the overlay layer and its floating children.
    /// 測量浮層及其內部浮動子元件。
    /// </summary>
    /// <param name="availableSize">Available size constraint. / 可用尺寸約束。</param>
    /// <returns>Desired size. / 期望尺寸大小。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges the floating children within the overlay layer.
    /// 排版浮層內部浮動子元件。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 最終配置尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;
};

} // namespace controls
} // namespace cppui
