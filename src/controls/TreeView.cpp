// filepath: src/controls/TreeView.cpp
/**
 * @file TreeView.cpp
 * @brief Implements TreeViewItem and TreeView controls with lazy-loading expansion, keyboard/pointer navigation, and virtualized rendering.
 *        實作 TreeViewItem 與 TreeView 階層樹狀檢視控制項，支援延遲展開載入、鍵盤與滑鼠導航及視區虛擬化繪製。
 */

#include "ui/controls/TreeView.hpp"
#include "compat/Compat.hpp"
#include "ui/input/FocusManager.hpp"
#include "compat/Compat.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "compat/Compat.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/Theme.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

// ---------------------------------------------------------------------------
// TreeViewItem Implementation / TreeViewItem 實作
// ---------------------------------------------------------------------------

TreeViewItem::TreeViewItem()
    : m_text()
    , m_isExpanded(false)
    , m_expandingTriggered(false)
    , m_parent(nullptr) {
}

TreeViewItem::TreeViewItem(const compat::string_view text)
    : m_text(text.data(), text.size())
    , m_isExpanded(false)
    , m_expandingTriggered(false)
    , m_parent(nullptr) {
}

auto TreeViewItem::SetText(const compat::string_view text) -> void {
    m_text.assign(text.data(), text.size());
}

auto TreeViewItem::SetExpanded(const bool expanded) -> void {
    if (m_isExpanded != expanded) {
        m_isExpanded = expanded;
        if (m_isExpanded) {
            TriggerExpanding();
        }
    }
}

auto TreeViewItem::AddItem(const compat::string_view text) -> std::shared_ptr<TreeViewItem> {
    auto item = std::make_shared<TreeViewItem>(text);
    AddItem(item);
    return item;
}

auto TreeViewItem::AddItem(std::shared_ptr<TreeViewItem> item) -> void {
    if (!item) {
        throw std::invalid_argument("TreeViewItem child cannot be null");
    }
    item->SetParent(this);
    m_items.push_back(std::move(item));
}

auto TreeViewItem::RemoveItem(const std::shared_ptr<TreeViewItem>& item) -> void {
    if (!item) {
        return;
    }
    const auto it = compat::ranges::find(m_items, item);
    if (it != m_items.end()) {
        (*it)->SetParent(nullptr);
        m_items.erase(it);
    }
}

auto TreeViewItem::ClearItems() -> void {
    for (auto& item : m_items) {
        if (item) {
            item->SetParent(nullptr);
        }
    }
    m_items.clear();
}

auto TreeViewItem::TriggerExpanding() -> void {
    if (!m_expandingTriggered && m_expandingHandler) {
        m_expandingTriggered = true;
        m_expandingHandler(*this);
    }
}

// ---------------------------------------------------------------------------
// TreeView Implementation / TreeView 實作
// ---------------------------------------------------------------------------

TreeView::TreeView() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(theme.Colors().surfaceBackground);
    SetBorderBrush(theme.Colors().controlBorder);
    SetBorderThickness(core::Thickness(1.0f));
    SetPadding(core::Thickness(2.0f));
    SetCornerRadius(theme.Metrics().cornerRadiusSmall);
    SetForeground(theme.Colors().textPrimary);

    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;
    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;
    m_hasExplicitForeground = false;

    InitializeHandlers();
}

auto TreeView::InitializeHandlers() -> void {
    SetFocusable(true);
    SetTabStop(true);

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled || !e.IsLeftButton()) {
            return;
        }
        input::FocusManager::Get().SetFocus(this);

        const core::Point pt = e.GetPosition(this);
        const float topOffset = m_padding.top + m_borderThickness.top;
        const float leftOffset = m_padding.left + m_borderThickness.left;
        const float relY = pt.y - topOffset + m_scrollOffset;

        if (relY >= 0.0f) {
            const std::size_t idx = static_cast<std::size_t>(relY / m_itemHeight);
            const auto flat = GetFlattenedVisibleItems();
            if (idx < flat.size()) {
                const auto& node = flat[idx];
                const float nodeX = leftOffset + static_cast<float>(node.level) * m_indentWidth;

                // Check whether click landed on the 16px expander arrow hit zone
                // 檢查是否點擊箭頭區域 (16px 寬度)
                if (pt.x >= nodeX && pt.x <= nodeX + 16.0f && (node.item->HasChildren() || node.item->HasExpandingHandler())) {
                    node.item->SetExpanded(!node.item->IsExpanded());
                    InvalidateVisual();
                } else {
                    SetSelectedItem(node.item);
                }
            }
        }
        e.SetHandled(true);
    });

    OnPointerWheel([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const float delta = static_cast<float>(e.GetWheelDeltaY());
        if (delta != 0.0f) {
            SetScrollOffset(m_scrollOffset - delta * 0.5f);
            e.SetHandled(true);
        }
    });

    OnKeyDown([this](input::KeyEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const input::Key key = e.GetKey();
        const auto flat = GetFlattenedVisibleItems();
        if (flat.empty()) {
            return;
        }

        const auto foundIt = compat::ranges::find_if(flat, [this](const TreeViewFlatNode& node) noexcept -> bool {
            return node.item == m_selectedItem;
        });
        const std::int32_t currentIndex = (foundIt != flat.end())
            ? static_cast<std::int32_t>(std::distance(flat.begin(), foundIt))
            : -1;

        if (key == input::Key::Up) {
            if (currentIndex > 0) {
                SetSelectedItem(flat[static_cast<std::size_t>(currentIndex - 1)].item);
                e.SetHandled(true);
            } else if (currentIndex == -1) {
                SetSelectedItem(flat[0].item);
                e.SetHandled(true);
            }
        } else if (key == input::Key::Down) {
            if (currentIndex + 1 < static_cast<std::int32_t>(flat.size())) {
                SetSelectedItem(flat[static_cast<std::size_t>(currentIndex + 1)].item);
                e.SetHandled(true);
            } else if (currentIndex == -1) {
                SetSelectedItem(flat[0].item);
                e.SetHandled(true);
            }
        } else if (key == input::Key::Right) {
            if (m_selectedItem != nullptr) {
                if (!m_selectedItem->IsExpanded() && (m_selectedItem->HasChildren() || m_selectedItem->HasExpandingHandler())) {
                    m_selectedItem->SetExpanded(true);
                    InvalidateVisual();
                    e.SetHandled(true);
                } else if (m_selectedItem->IsExpanded() && m_selectedItem->HasChildren()) {
                    SetSelectedItem(m_selectedItem->GetItems()[0].get());
                    e.SetHandled(true);
                }
            }
        } else if (key == input::Key::Left) {
            if (m_selectedItem != nullptr) {
                if (m_selectedItem->IsExpanded()) {
                    m_selectedItem->SetExpanded(false);
                    InvalidateVisual();
                    e.SetHandled(true);
                } else if (m_selectedItem->GetParent() != nullptr) {
                    SetSelectedItem(m_selectedItem->GetParent());
                    e.SetHandled(true);
                }
            }
        }
    });
}

auto TreeView::AddRootItem(const compat::string_view text) -> std::shared_ptr<TreeViewItem> {
    auto item = std::make_shared<TreeViewItem>(text);
    AddRootItem(item);
    return item;
}

auto TreeView::AddRootItem(std::shared_ptr<TreeViewItem> item) -> void {
    if (!item) {
        throw std::invalid_argument("TreeView root item cannot be null");
    }
    item->SetParent(nullptr);
    m_rootItems.push_back(std::move(item));
    InvalidateVisual();
}

auto TreeView::RemoveRootItem(const std::shared_ptr<TreeViewItem>& item) -> void {
    if (!item) {
        return;
    }
    const auto it = compat::ranges::find(m_rootItems, item);
    if (it != m_rootItems.end()) {
        if (m_selectedItem == it->get()) {
            SetSelectedItem(nullptr);
        }
        m_rootItems.erase(it);
        InvalidateVisual();
    }
}

auto TreeView::ClearItems() -> void {
    SetSelectedItem(nullptr);
    m_rootItems.clear();
    m_scrollOffset = 0.0f;
    InvalidateVisual();
}

auto TreeView::SetSelectedItem(TreeViewItem* const item) -> void {
    if (m_selectedItem != item) {
        m_selectedItem = item;
        if (m_selectionHandler) {
            m_selectionHandler(m_selectedItem);
        }
        InvalidateVisual();
    }
}

auto TreeView::SetItemHeight(const float height) -> void {
    if (height <= 0.0f) {
        throw std::invalid_argument("ItemHeight must be positive");
    }
    if (std::abs(m_itemHeight - height) > 0.001f) {
        m_itemHeight = height;
        InvalidateVisual();
    }
}

auto TreeView::SetIndentWidth(const float indent) -> void {
    if (indent < 0.0f) {
        throw std::invalid_argument("IndentWidth cannot be negative");
    }
    if (std::abs(m_indentWidth - indent) > 0.001f) {
        m_indentWidth = indent;
        InvalidateVisual();
    }
}

auto TreeView::SetScrollOffset(const float offset) -> void {
    const float clamped = (std::max)(0.0f, offset);
    if (std::abs(m_scrollOffset - clamped) > 0.001f) {
        m_scrollOffset = clamped;
        InvalidateVisual();
    }
}

auto TreeView::OnSelectedItemChanged(SelectionChangedHandler handler) -> void {
    m_selectionHandler = std::move(handler);
}

auto TreeView::FlattenItemRecursive(
    TreeViewItem* const item,
    const std::uint32_t level,
    std::vector<TreeViewFlatNode>& out
) const -> void {
    if (item == nullptr) {
        return;
    }
    out.push_back(TreeViewFlatNode{ item, level });
    if (item->IsExpanded()) {
        for (const auto& child : item->GetItems()) {
            FlattenItemRecursive(child.get(), level + 1, out);
        }
    }
}

auto TreeView::GetFlattenedVisibleItems() const -> std::vector<TreeViewFlatNode> {
    std::vector<TreeViewFlatNode> flat;
    for (const auto& root : m_rootItems) {
        FlattenItemRecursive(root.get(), 0, flat);
    }
    return flat;
}

auto TreeView::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    const auto flat = GetFlattenedVisibleItems();
    const float height = m_padding.Vertical() + m_borderThickness.Vertical() + m_itemHeight * static_cast<float>(flat.size());
    return core::Size(150.0f, (std::max)(24.0f, height));
}

auto TreeView::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    if (m_cornerRadius > 0.0f) {
        dc.DrawRoundedRectangle(bounds, m_cornerRadius, m_background);
    } else {
        dc.DrawRectangle(bounds, m_background);
    }

    if (m_borderBrush.a > 0 && m_borderThickness.top > 0.0f) {
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.Right(), bounds.y), m_borderBrush, m_borderThickness.top);
        dc.DrawLine(core::Point(bounds.x, bounds.Bottom()), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.bottom);
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.x, bounds.Bottom()), m_borderBrush, m_borderThickness.left);
        dc.DrawLine(core::Point(bounds.Right(), bounds.y), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.right);
    }

    const float contentX = bounds.x + m_padding.left + m_borderThickness.left;
    const float contentY = bounds.y + m_padding.top + m_borderThickness.top;
    const float contentW = (std::max)(0.0f, bounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
    const float contentH = (std::max)(0.0f, bounds.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    if (contentW <= 0.0f || contentH <= 0.0f) {
        return;
    }

    dc.PushClip(core::Rect(contentX, contentY, contentW, contentH));

    const auto flat = GetFlattenedVisibleItems();
    const float maxScroll = (std::max)(0.0f, static_cast<float>(flat.size()) * m_itemHeight - contentH);
    m_scrollOffset = compat::clamp(m_scrollOffset, 0.0f, maxScroll);

    const std::size_t first = (m_itemHeight > 0.0f)
        ? static_cast<std::size_t>(m_scrollOffset / m_itemHeight)
        : std::size_t{0};
    const std::size_t last = (m_itemHeight > 0.0f)
        ? (std::min)(flat.size(), first + static_cast<std::size_t>(std::ceil(contentH / m_itemHeight)) + 2)
        : flat.size();

    const text::FontDescriptor font = GetFont();
    const float fontLineHeight = font.GetSize() * 1.25f;

    // Render only the visible virtualized slice of flattened nodes
    // 僅繪製可視視區內的扁平化節點切片
    for (const std::size_t i : compat::views::iota(first, last)) {
        const auto& node = flat[i];
        const float itemY = contentY + static_cast<float>(i) * m_itemHeight - m_scrollOffset;
        if (itemY + m_itemHeight < contentY || itemY > contentY + contentH) {
            continue;
        }

        const core::Rect itemRect(contentX, itemY, contentW, m_itemHeight);
        const bool isSelected = (node.item == m_selectedItem);
        if (isSelected) {
            dc.DrawRectangle(itemRect, m_selectionColor);
        }

        const float nodeX = contentX + static_cast<float>(node.level) * m_indentWidth;
        const core::Color textColor = isSelected ? m_selectionTextColor : m_foreground;
        const float textY = itemY + (m_itemHeight - fontLineHeight) * 0.5f;

        // Draw expand/collapse arrow when node has children or lazy-loading handler
        // 繪製展開/收合箭頭 (若有子項目或延遲載入)
        if (node.item->HasChildren() || node.item->HasExpandingHandler()) {
            const compat::string_view arrow = node.item->IsExpanded() ? "v" : ">";
            dc.DrawText(arrow, core::Point(nodeX + 2.0f, textY), font, textColor);
        }

        // Draw node text label
        // 繪製文字標籤
        dc.DrawText(node.item->GetText(), core::Point(nodeX + 16.0f, textY), font, textColor);
    }

    dc.PopClip();
}

auto TreeView::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    if (!m_hasExplicitBackground) {
        m_background = theme.Colors().surfaceBackground;
    }
    if (!m_hasExplicitBorder) {
        m_borderBrush = theme.Colors().controlBorder;
    }
    if (!m_hasExplicitForeground) {
        m_foreground = theme.Colors().textPrimary;
    }
    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;
}

} // namespace controls
} // namespace cppui
