// filepath: src/designer/toolbox/ToolboxPanel.cpp
/**
 * @file ToolboxPanel.cpp
 * @brief Implementation of the vertical categorized collapsible ToolboxPanel control.
 *        視覺化表單設計器垂直分類控制項工具箱實作。
 */

#include "ui/designer/toolbox/ToolboxPanel.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include "ui/rendering/DrawingContext.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"

namespace cppui {
namespace designer {
namespace toolbox {

namespace {

auto CaseInsensitiveContains(const compat::string_view source, const compat::string_view target) -> bool {
    if (target.empty()) return true;
    if (source.size() < target.size()) return false;

    const auto result = compat::ranges::search(
        source,
        target,
        [](const char ch1, const char ch2) noexcept -> bool {
            return std::tolower(static_cast<std::uint8_t>(ch1)) ==
                   std::tolower(static_cast<std::uint8_t>(ch2));
        }
    );
    return !result.empty();
}

auto BuildDefaultCategories() -> std::vector<ToolboxCategory> {
    return {
        {
            "常用控制項 (Common Controls)",
            true,
            {
                { NodeType::Button,      "🔘", "按鈕 (Button)",           "Button" },
                { NodeType::Label,       "🏷", "標籤 (Label)",            "Label" },
                { NodeType::TextBox,     "🔤", "文字輸入框 (TextBox)",     "TextBox" },
                { NodeType::TextBlock,   "📝", "文字區塊 (TextBlock)",     "TextBlock" },
                { NodeType::CheckBox,    "☑", "核取方塊 (CheckBox)",     "CheckBox" },
                { NodeType::RadioButton, "🔘", "單選按鈕 (RadioButton)",  "RadioButton" },
                { NodeType::ComboBox,    "▾", "下拉選單 (ComboBox)",     "ComboBox" },
                { NodeType::Slider,      "🎚", "滑桿 (Slider)",           "Slider" },
                { NodeType::ProgressBar, "📊", "進度條 (ProgressBar)",    "ProgressBar" }
            }
        },
        {
            "版面容器 (Containers & Layout)",
            true,
            {
                { NodeType::Grid,         "🔲", "網格佈局 (Grid)",          "Grid" },
                { NodeType::StackPanel,   "📑", "堆疊面板 (StackPanel)",    "StackPanel" },
                { NodeType::Canvas,       "🎨", "絕對畫布 (Canvas)",        "Canvas" },
                { NodeType::Border,       "🖼", "外框邊界 (Border)",        "Border" },
                { NodeType::ScrollViewer, "📜", "捲動檢視器 (ScrollViewer)", "ScrollViewer" }
            }
        },
        {
            "資料與集合 (Data & Lists)",
            true,
            {
                { NodeType::ListBox,    "📋", "清單方塊 (ListBox)",       "ListBox" },
                { NodeType::DataGrid,   "📊", "資料表格 (DataGrid)",      "DataGrid" },
                { NodeType::TreeView,   "🌲", "樹狀檢視 (TreeView)",      "TreeView" },
                { NodeType::PictureBox, "🖼", "圖片方塊 (PictureBox)",    "PictureBox" },
                { NodeType::Separator,  "➖", "分隔線 (Separator)",       "Separator" }
            }
        },
        {
            "元件與對話框 (Components & Dialogs)",
            true,
            {
                { NodeType::Timer,          "⏱", "計時器 (Timer)",            "Timer" },
                { NodeType::SerialPort,     "🔌", "序列埠 (SerialPort)",       "SerialPort" },
                { NodeType::BluetoothPort,  "📡", "藍牙 (BluetoothPort)",     "BluetoothPort" },
                { NodeType::MessageBox,     "💬", "訊息對話框 (MessageBox)",    "MessageBox" },
                { NodeType::OpenFileDialog, "📂", "開啟檔案 (OpenFileDialog)", "OpenFileDialog" },
                { NodeType::SaveFileDialog, "💾", "儲存檔案 (SaveFileDialog)", "SaveFileDialog" }
            }
        }
    };
}

struct LayoutRow final {
    bool isHeader = false;
    std::size_t categoryIndex = 0;
    NodeType itemType = NodeType::Button;
    std::string icon;
    std::string text;
    core::Rect rect;
};

} // anonymous namespace

struct ToolboxPanel::Impl final {
    std::vector<ToolboxCategory> categories = BuildDefaultCategories();
    compat::optional<NodeType> selectedType;
    std::string filterText;
    float scrollY = 0.0f;
    float fontScale = 1.0f;

    std::function<void(NodeType)> onDoubleClicked;
    ItemDropCallback onDropped;

    // Interaction state / 互動狀態
    std::int32_t hoveredRowIndex = -1;
    bool isDragging = false;
    core::Point dragStartPos;
    compat::optional<NodeType> draggingType;

    // Click timer for double-click detection / 點擊計時器（雙擊偵測）
    NodeType lastClickedType = NodeType::Button;
    std::chrono::steady_clock::time_point lastClickTime;

    COMPAT_NODISCARD auto MatchesFilter(const ToolboxItem& item) const -> bool {
        return filterText.empty() ||
               CaseInsensitiveContains(item.displayName, filterText) ||
               CaseInsensitiveContains(item.englishName, filterText);
    }

    COMPAT_NODISCARD auto ComputeLayout(const float width) const -> std::vector<LayoutRow> {
        std::vector<LayoutRow> rows;
        float y = 4.0f; // Top padding / 頂部微調留白
        const float headerHeight = 27.0f * fontScale;
        const float itemHeight = 29.0f * fontScale;

        for (std::size_t c = 0; c < categories.size(); ++c) {
            const auto& cat = categories[c];

            const auto visibleCount = static_cast<std::size_t>(compat::ranges::count_if(
                cat.items,
                [this](const ToolboxItem& itm) -> bool { return MatchesFilter(itm); }
            ));

            if (!filterText.empty() && visibleCount == 0) {
                continue;
            }

            LayoutRow hRow;
            hRow.isHeader = true;
            hRow.categoryIndex = c;
            hRow.text = (cat.isExpanded ? "▼ " : "▶ ") + cat.name + " (" + std::to_string(visibleCount) + ")";
            hRow.rect = core::Rect(4.0f, y, width - 12.0f, headerHeight);
            rows.push_back(std::move(hRow));
            y += headerHeight + 2.0f;

            if (cat.isExpanded) {
                for (const auto& itm : cat.items | compat::views::filter([this](const ToolboxItem& item) -> bool {
                         return MatchesFilter(item);
                     })) {
                    LayoutRow iRow;
                    iRow.isHeader = false;
                    iRow.categoryIndex = c;
                    iRow.itemType = itm.type;
                    iRow.icon = itm.icon;
                    iRow.text = itm.displayName;
                    iRow.rect = core::Rect(8.0f, y, width - 16.0f, itemHeight);
                    rows.push_back(std::move(iRow));
                    y += itemHeight + 2.0f;
                }
            }
            y += 4.0f;
        }

        return rows;
    }
};

ToolboxPanel::ToolboxPanel()
    : m_impl(std::make_unique<Impl>()) {
    SetWidth(230.0f);
}

ToolboxPanel::~ToolboxPanel() = default;

auto ToolboxPanel::GetCategories() const noexcept -> const std::vector<ToolboxCategory>& {
    return m_impl->categories;
}

auto ToolboxPanel::SetCategoryExpanded(const std::size_t categoryIndex, const bool expanded) -> void {
    if (categoryIndex < m_impl->categories.size()) {
        m_impl->categories[categoryIndex].isExpanded = expanded;
        InvalidateVisual();
    }
}

auto ToolboxPanel::ToggleCategory(const std::size_t categoryIndex) -> void {
    if (categoryIndex < m_impl->categories.size()) {
        m_impl->categories[categoryIndex].isExpanded = !m_impl->categories[categoryIndex].isExpanded;
        InvalidateVisual();
    }
}

auto ToolboxPanel::GetSelectedType() const noexcept -> compat::optional<NodeType> {
    return m_impl->selectedType;
}

auto ToolboxPanel::SetSelectedType(const compat::optional<NodeType> type) -> void {
    m_impl->selectedType = type;
    InvalidateVisual();
}

auto ToolboxPanel::SetFilterText(const compat::string_view filter) -> void {
    m_impl->filterText = std::string(filter);
    m_impl->scrollY = 0.0f;
    InvalidateVisual();
}

auto ToolboxPanel::GetFilterText() const noexcept -> compat::string_view {
    return m_impl->filterText;
}

auto ToolboxPanel::SetFontScale(const float scale) -> void {
    m_impl->fontScale = compat::clamp(scale, 0.5f, 5.0f);
    InvalidateVisual();
}

auto ToolboxPanel::GetFontScale() const noexcept -> float {
    return m_impl->fontScale;
}

auto ToolboxPanel::OnItemDoubleClicked(std::function<void(NodeType)> callback) -> void {
    m_impl->onDoubleClicked = std::move(callback);
}

auto ToolboxPanel::OnItemDropped(ItemDropCallback callback) -> void {
    m_impl->onDropped = std::move(callback);
}

auto ToolboxPanel::HandlePointerPressed(input::PointerEventArgs& e) -> void {
    OnPointerPressedCore(e);
}

auto ToolboxPanel::HandlePointerMoved(input::PointerEventArgs& e) -> void {
    OnPointerMovedCore(e);
}

auto ToolboxPanel::HandlePointerReleased(input::PointerEventArgs& e) -> void {
    OnPointerReleasedCore(e);
}

auto ToolboxPanel::OnRender(rendering::DrawingContext& dc) -> void {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    const auto& colors = theme.Colors();

    float w = GetWidth();
    float h = GetHeight();
    if (w <= 0.0f) w = 230.0f;
    if (h <= 0.0f) h = 340.0f;

    // Background fill and right border line
    // 背景底色與邊框
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, w, h), colors.surfaceBackground);
    dc.DrawLine(core::Point(w - 1.0f, 0.0f), core::Point(w - 1.0f, h), colors.surfaceBorder, 1.0f);

    const auto rows = m_impl->ComputeLayout(w);
    const float totalContentH = rows.empty() ? 0.0f : (rows.back().rect.y + rows.back().rect.height + 8.0f);

    // Render rows clipped to visible viewport
    // 逐筆渲染（以 scrollY 偏移，並嚴格視區剪裁）
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        const float rowY = r.rect.y - m_impl->scrollY;

        if (rowY + r.rect.height < 0.0f || rowY > h) {
            continue;
        }

        const core::Rect screenRect(r.rect.x, rowY, r.rect.width, r.rect.height);

        if (r.isHeader) {
            // Category header / 分類群組標頭
            core::Color headerBg = colors.controlBackground;
            if (static_cast<std::int32_t>(i) == m_impl->hoveredRowIndex) {
                headerBg = colors.controlHoverBackground;
            }
            dc.DrawRoundedRectangle(screenRect, 3.0f, headerBg);
            dc.DrawText(r.text, core::Point(screenRect.x + 6.0f, screenRect.y + 5.0f * m_impl->fontScale),
                        text::FontDescriptor("Segoe UI", 12.0f * m_impl->fontScale, text::FontWeight::Bold),
                        colors.textPrimary);
        } else {
            // Widget item row / 控制項項目列
            const bool isSelected = (m_impl->selectedType && *m_impl->selectedType == r.itemType);
            const bool isHovered = (static_cast<std::int32_t>(i) == m_impl->hoveredRowIndex);

            if (isSelected) {
                // Subtle fill with accent outline so icon and text remain crisp
                // 輕微背景底色搭配強調色外框，清楚保留圖示與文字辨識度
                dc.DrawRoundedRectangle(screenRect, 4.0f, colors.controlHoverBackground);
                const float x1 = screenRect.x;
                const float y1 = screenRect.y;
                const float x2 = screenRect.x + screenRect.width;
                const float y2 = screenRect.y + screenRect.height;
                dc.DrawLine(core::Point(x1, y1), core::Point(x2, y1), colors.accentPrimary, 1.5f);
                dc.DrawLine(core::Point(x2, y1), core::Point(x2, y2), colors.accentPrimary, 1.5f);
                dc.DrawLine(core::Point(x2, y2), core::Point(x1, y2), colors.accentPrimary, 1.5f);
                dc.DrawLine(core::Point(x1, y2), core::Point(x1, y1), colors.accentPrimary, 1.5f);
            } else if (isHovered) {
                dc.DrawRoundedRectangle(screenRect, 4.0f, colors.controlHoverBackground);
            }

            const core::Color itemTextColor = isSelected ? colors.accentPrimary : colors.textPrimary;

            // Icon and display text scaled by fontScale
            // 圖示與名稱（依 fontScale 動態縮放）
            const std::string label = r.icon + " " + r.text;
            dc.DrawText(label, core::Point(screenRect.x + 8.0f, screenRect.y + 6.0f * m_impl->fontScale),
                        text::FontDescriptor("Segoe UI", 12.5f * m_impl->fontScale),
                        itemTextColor);

            // Armed indicator dot on right edge when selected
            // 若選取中，右側繪製武裝提示點
            if (isSelected) {
                const core::Rect dot(screenRect.x + screenRect.width - 16.0f, screenRect.y + 10.0f * m_impl->fontScale, 8.0f, 8.0f);
                dc.DrawRoundedRectangle(dot, 4.0f, colors.accentPrimary);
            }
        }
    }

    // Right vertical scrollbar / 右側垂直滾動條 (Scrollbar)
    if (totalContentH > h && h > 20.0f) {
        constexpr float barW = 6.0f;
        const float thumbH = (std::max)(24.0f, (h / totalContentH) * (h - 4.0f));
        const float maxScroll = totalContentH - h;
        const float ratio = compat::clamp(m_impl->scrollY / maxScroll, 0.0f, 1.0f);
        const float thumbY = 2.0f + ratio * (h - 4.0f - thumbH);
        const core::Rect thumbRect(w - barW - 2.0f, thumbY, barW, thumbH);
        dc.DrawRoundedRectangle(thumbRect, 3.0f, core::Color(100, 100, 105));
    }
}

auto ToolboxPanel::OnPointerWheelCore(input::PointerEventArgs& e) -> void {
    const std::int32_t delta = e.GetWheelDeltaY();
    if (delta == 0) return;

    float h = GetHeight();
    if (h <= 0.0f) h = 340.0f;
    const auto rows = m_impl->ComputeLayout(GetWidth());
    const float totalH = rows.empty() ? 0.0f : (rows.back().rect.y + rows.back().rect.height + 8.0f);
    const float maxScroll = (std::max)(0.0f, totalH - h);

    constexpr float step = 32.0f * 1.5f;
    if (delta > 0) {
        m_impl->scrollY = (std::max)(0.0f, m_impl->scrollY - step);
    } else {
        m_impl->scrollY = (std::min)(maxScroll, m_impl->scrollY + step);
    }
    InvalidateVisual();
    e.SetHandled(true);
}

auto ToolboxPanel::OnPointerPressedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);
    const core::Point localPt(pt.x, pt.y + m_impl->scrollY);
    const auto rows = m_impl->ComputeLayout(GetWidth());

    const auto it = compat::ranges::find_if(rows, [&](const LayoutRow& r) -> bool {
        return r.rect.Contains(localPt);
    });

    if (it != rows.end()) {
        const auto& r = *it;
        if (r.isHeader) {
            ToggleCategory(r.categoryIndex);
            e.SetHandled(true);
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        const auto durationMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_impl->lastClickTime).count();

        if (m_impl->lastClickedType == r.itemType && durationMs < 400) {
            // Double-click trigger / 雙擊觸發
            if (m_impl->onDoubleClicked) {
                m_impl->onDoubleClicked(r.itemType);
            }
            m_impl->lastClickTime = std::chrono::steady_clock::time_point{};
        } else {
            // Single-click selection/arming / 單擊選取/武裝
            m_impl->selectedType = r.itemType;
            m_impl->lastClickedType = r.itemType;
            m_impl->lastClickTime = now;
        }

        m_impl->dragStartPos = pt;
        m_impl->draggingType = r.itemType;
        m_impl->isDragging = false;
        InvalidateVisual();
        e.SetHandled(true);
    }
}

auto ToolboxPanel::OnPointerMovedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);
    const core::Point localPt(pt.x, pt.y + m_impl->scrollY);
    const auto rows = m_impl->ComputeLayout(GetWidth());

    const auto it = compat::ranges::find_if(rows, [&](const LayoutRow& r) -> bool {
        return r.rect.Contains(localPt);
    });
    const std::int32_t hitIndex = (it != rows.end())
        ? static_cast<std::int32_t>(std::distance(rows.begin(), it))
        : -1;

    if (m_impl->hoveredRowIndex != hitIndex) {
        m_impl->hoveredRowIndex = hitIndex;
        InvalidateVisual();
    }

    if (m_impl->draggingType) {
        const float dx = pt.x - m_impl->dragStartPos.x;
        const float dy = pt.y - m_impl->dragStartPos.y;
        if ((dx * dx + dy * dy) > 16.0f) {
            m_impl->isDragging = true;
        }
    }
}

auto ToolboxPanel::OnPointerReleasedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);

    if (m_impl->isDragging && m_impl->draggingType && m_impl->onDropped) {
        m_impl->onDropped(*m_impl->draggingType, pt);
    }

    m_impl->isDragging = false;
    m_impl->draggingType.reset();
}

} // namespace toolbox
} // namespace designer
} // namespace cppui
