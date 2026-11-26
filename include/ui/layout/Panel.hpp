// filepath: include/ui/layout/Panel.hpp
/**
 * @file Panel.hpp
 * @brief Declares Panel, the base class for layout containers managing multiple child elements
 *        while keeping the underlying Visual Tree synchronized.
 *        宣告 Panel 類別，作為管理多子元件並與底層視覺樹同步的版面容器基底類別。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Base class for multi-child layout panels that synchronize children with the Visual Tree.
/// 多子節點版面容器基底類別 (Panel)，提供子元件集合管理，並與底層 Visual Tree 維護同步。
/// </summary>
class Panel : public core::UIElement {
public:
    /// <summary>
    /// Constructs a default Panel instance.
    /// 預設建構 Panel 實例。
    /// </summary>
    Panel() = default;

    /// <summary>
    /// Virtual destructor safely detaching children before Panel vector teardown.
    /// 虛擬解構子，於成員向量銷毀前安全卸載子元件以避免重入懸空存取。
    /// </summary>
    ~Panel() override;

    /// <summary>
    /// Adds a child element to the panel container.
    /// 新增子元件至版面容器中。
    /// </summary>
    /// <param name="child">Smart pointer to the child element; must not be nullptr. / 待加入之子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when child is nullptr or equals this panel. / 當 child 為 nullptr 或指向容器自身時擲出。</exception>
    auto AddChild(std::shared_ptr<core::UIElement> child) -> void;

    /// <summary>
    /// Removes the specified child element from the panel container.
    /// 從版面容器中移除指定子元件。
    /// </summary>
    /// <param name="child">Smart pointer to the child element; must not be nullptr. / 待移除之子元件智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when child is nullptr. / 當 child 為 nullptr 時擲出。</exception>
    auto RemoveChild(const std::shared_ptr<core::UIElement>& child) -> void;

    /// <summary>
    /// Removes the specified child element by raw pointer (destructor-safe).
    /// 依原始指標從版面容器中移除指定子元件 (解構安全)。
    /// </summary>
    /// <param name="child">Raw pointer to the child element; must not be nullptr. / 待移除之子元件裸指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when child is nullptr. / 當 child 為 nullptr 時擲出。</exception>
    auto RemoveChild(core::UIElement* child) -> void;

    /// <summary>
    /// Removes all child elements from the panel container.
    /// 清除所有子元件。
    /// </summary>
    auto ClearChildren() -> void;

    /// <summary>
    /// Gets the total number of child elements.
    /// 取得子元件總數。
    /// </summary>
    /// <returns>The number of child elements. / 子元件數量。</returns>
    COMPAT_NODISCARD auto GetChildrenCount() const noexcept -> std::size_t { return m_children.size(); }

    /// <summary>
    /// Gets the child element pointer at the specified index.
    /// 依索引取得子元件指標。
    /// </summary>
    /// <param name="index">Zero-based child index. / 子元件索引。</param>
    /// <returns>Child pointer, or nullptr if out of range. / 子元件指標，若超出範圍傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetChild(std::size_t index) const noexcept -> core::UIElement*;

    /// <summary>
    /// Gets a read-only reference to all child elements.
    /// 取得所有子元件清單。
    /// </summary>
    /// <returns>Const reference to the child vector. / 子元件 vector 常數引用。</returns>
    COMPAT_NODISCARD auto GetChildren() const noexcept -> const std::vector<std::shared_ptr<core::UIElement>>& {
        return m_children;
    }

protected:
    // Ordered list of child UI elements / 有序子元件清單
    std::vector<std::shared_ptr<core::UIElement>> m_children;
    // Re-entrancy teardown guard / 解構期間防重入旗標
    bool m_isDestroying{ false };
};

} // namespace layout
} // namespace cppui
