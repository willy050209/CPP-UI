// filepath: src/controls/DataGrid.cpp
/**
 * @file DataGrid.cpp
 * @brief Implements DataGrid column width calculation, header sorting, row selection, and virtualized row rendering.
 *        實作 DataGrid 多欄表格控制項，包含欄寬計算、標頭點擊排序、列選取與虛擬化行切片繪製。
 */

#include "ui/controls/DataGrid.hpp"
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
#include <numeric>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

DataGrid::DataGrid() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(theme.Colors().surfaceBackground);
    SetBorderBrush(theme.Colors().controlBorder);
    SetBorderThickness(core::Thickness(1.0f));
    SetPadding(core::Thickness(0.0f));
    SetForeground(theme.Colors().textPrimary);

    m_headerBackground = theme.Colors().cardBackground;
    m_headerForeground = theme.Colors().textPrimary;
    m_gridLineColor = theme.Colors().controlBorder;
    m_alternatingColor = core::Color(
        theme.Colors().cardBackground.r,
        theme.Colors().cardBackground.g,
        theme.Colors().cardBackground.b,
        static_cast<std::uint8_t>(60)
    );
    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;

    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;
    m_hasExplicitForeground = false;

    InitializeHandlers();
}

auto DataGrid::InitializeHandlers() -> void {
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

        // Clicking on header row triggers column sorting
        // 點擊標頭列：觸發排序
        if (pt.y >= topOffset && pt.y < topOffset + m_headerHeight) {
            float colX = leftOffset;
            for (const std::size_t i : compat::views::iota(std::size_t{0}, m_columns.size())) {
                const float w = m_columns[i].actualWidth;
                if (pt.x >= colX && pt.x < colX + w) {
                    SortByColumn(i);
                    break;
                }
                colX += w;
            }
            e.SetHandled(true);
            return;
        }

        // Clicking on data area selects the hit row
        // 點擊資料列：觸發選取行
        if (pt.y >= topOffset + m_headerHeight) {
            const float dataRelY = pt.y - (topOffset + m_headerHeight) + m_scrollOffset;
            if (dataRelY >= 0.0f && m_rowHeight > 0.0f) {
                const std::size_t r = static_cast<std::size_t>(dataRelY / m_rowHeight);
                if (r < m_rows.size()) {
                    SetSelectedIndex(static_cast<std::int32_t>(r));
                }
            }
            e.SetHandled(true);
        }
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
        if (!m_enabled || m_rows.empty()) {
            return;
        }
        const input::Key key = e.GetKey();

        if (key == input::Key::Up) {
            if (m_selectedIndex > 0) {
                SetSelectedIndex(m_selectedIndex - 1);
                e.SetHandled(true);
            } else if (m_selectedIndex == -1) {
                SetSelectedIndex(0);
                e.SetHandled(true);
            }
        } else if (key == input::Key::Down) {
            if (m_selectedIndex + 1 < static_cast<std::int32_t>(m_rows.size())) {
                SetSelectedIndex(m_selectedIndex + 1);
                e.SetHandled(true);
            } else if (m_selectedIndex == -1) {
                SetSelectedIndex(0);
                e.SetHandled(true);
            }
        }
    });
}

auto DataGrid::AddColumn(const compat::string_view header, const DataGridLength width) -> void {
    DataGridColumn col;
    col.header.assign(header.data(), header.size());
    col.width = width;
    col.sortDirection = DataGridSortDirection::None;
    col.actualWidth = 0.0f;
    AddColumn(col);
}

auto DataGrid::AddColumn(const DataGridColumn& column) -> void {
    m_columns.push_back(column);
    InvalidateVisual();
}

auto DataGrid::GetColumn(const std::size_t index) const -> const DataGridColumn& {
    if (index >= m_columns.size()) {
        throw std::out_of_range("DataGrid column index out of range");
    }
    return m_columns[index];
}

auto DataGrid::GetColumn(const std::size_t index) -> DataGridColumn& {
    if (index >= m_columns.size()) {
        throw std::out_of_range("DataGrid column index out of range");
    }
    return m_columns[index];
}

auto DataGrid::AddRow(std::vector<std::string> rowValues) -> void {
    m_rows.push_back(std::move(rowValues));
    InvalidateVisual();
}

auto DataGrid::SetCellValue(const std::size_t row, const std::size_t col, const compat::string_view value) -> void {
    if (row >= m_rows.size()) {
        throw std::out_of_range("DataGrid row index out of range");
    }
    if (col >= m_rows[row].size()) {
        m_rows[row].resize(col + 1);
    }
    m_rows[row][col].assign(value.data(), value.size());
    InvalidateVisual();
}

auto DataGrid::GetCellValue(const std::size_t row, const std::size_t col) const -> compat::string_view {
    if (row >= m_rows.size()) {
        throw std::out_of_range("DataGrid row index out of range");
    }
    if (col >= m_rows[row].size()) {
        throw std::out_of_range("DataGrid col index out of range");
    }
    return m_rows[row][col];
}

auto DataGrid::ClearRows() -> void {
    m_rows.clear();
    m_selectedIndex = -1;
    m_scrollOffset = 0.0f;
    InvalidateVisual();
}

auto DataGrid::SetSelectedIndex(const std::int32_t index) -> void {
    if (index < -1 || index >= static_cast<std::int32_t>(m_rows.size())) {
        throw std::out_of_range("DataGrid selected index out of range");
    }
    if (m_selectedIndex != index) {
        m_selectedIndex = index;
        if (m_selectionHandler) {
            m_selectionHandler(m_selectedIndex);
        }
        InvalidateVisual();
    }
}

auto DataGrid::OnSelectedIndexChanged(SelectionChangedHandler handler) -> void {
    m_selectionHandler = std::move(handler);
}

auto DataGrid::OnSort(SortHandler handler) -> void {
    m_sortHandler = std::move(handler);
}

auto DataGrid::SortByColumn(const std::size_t columnIndex) -> void {
    if (columnIndex >= m_columns.size()) {
        throw std::out_of_range("DataGrid sort column index out of range");
    }

    const DataGridSortDirection nextDir =
        (m_columns[columnIndex].sortDirection == DataGridSortDirection::Ascending)
        ? DataGridSortDirection::Descending
        : DataGridSortDirection::Ascending;

    for (const std::size_t i : compat::views::iota(std::size_t{0}, m_columns.size())) {
        m_columns[i].sortDirection = (i == columnIndex) ? nextDir : DataGridSortDirection::None;
    }

    // Sort internal row data lexicographically by target column
    // 依據字串字典序排序內部列資料
    compat::ranges::sort(m_rows, [columnIndex, nextDir](
        const std::vector<std::string>& a,
        const std::vector<std::string>& b
    ) noexcept -> bool {
        const compat::string_view valA = (columnIndex < a.size()) ? compat::string_view(a[columnIndex]) : compat::string_view{};
        const compat::string_view valB = (columnIndex < b.size()) ? compat::string_view(b[columnIndex]) : compat::string_view{};
        if (nextDir == DataGridSortDirection::Ascending) {
            return valA < valB;
        }
        return valA > valB;
    });

    if (m_sortHandler) {
        m_sortHandler(columnIndex, nextDir);
    }

    InvalidateVisual();
}

auto DataGrid::SetHeaderHeight(const float height) -> void {
    if (height <= 0.0f) {
        throw std::invalid_argument("HeaderHeight must be positive");
    }
    if (std::abs(m_headerHeight - height) > 0.001f) {
        m_headerHeight = height;
        InvalidateVisual();
    }
}

auto DataGrid::SetRowHeight(const float height) -> void {
    if (height <= 0.0f) {
        throw std::invalid_argument("RowHeight must be positive");
    }
    if (std::abs(m_rowHeight - height) > 0.001f) {
        m_rowHeight = height;
        InvalidateVisual();
    }
}

auto DataGrid::SetAlternatingRowBackground(const bool enabled) -> void {
    if (m_alternatingRowBackground != enabled) {
        m_alternatingRowBackground = enabled;
        InvalidateVisual();
    }
}

auto DataGrid::SetScrollOffset(const float offset) -> void {
    const float clamped = (std::max)(0.0f, offset);
    if (std::abs(m_scrollOffset - clamped) > 0.001f) {
        m_scrollOffset = clamped;
        InvalidateVisual();
    }
}

auto DataGrid::RecalculateColumnWidths(const float totalWidth) -> void {
    if (m_columns.empty()) {
        return;
    }

    float allocatedWidth = 0.0f;
    float totalStars = 0.0f;

    for (auto& col : m_columns) {
        if (col.width.unit == DataGridLengthUnit::Pixel) {
            col.actualWidth = (std::max)(20.0f, col.width.value);
            allocatedWidth += col.actualWidth;
        } else if (col.width.unit == DataGridLengthUnit::Auto) {
            col.actualWidth = (std::max)(60.0f, static_cast<float>(col.header.size()) * 9.0f + 24.0f);
            allocatedWidth += col.actualWidth;
        } else if (col.width.unit == DataGridLengthUnit::Star) {
            totalStars += (col.width.value > 0.0f ? col.width.value : 1.0f);
        }
    }

    const float remainingWidth = (std::max)(0.0f, totalWidth - allocatedWidth);
    auto starCols = m_columns | compat::views::filter([](const DataGridColumn& col) noexcept -> bool {
        return col.width.unit == DataGridLengthUnit::Star;
    });

    if (totalStars > 0.0f && remainingWidth > 0.0f) {
        for (auto& col : starCols) {
            const float weight = (col.width.value > 0.0f ? col.width.value : 1.0f);
            col.actualWidth = (remainingWidth * weight) / totalStars;
        }
    } else {
        for (auto& col : starCols) {
            col.actualWidth = 80.0f;
        }
    }
}

auto DataGrid::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    const auto colWidths = m_columns | compat::views::transform([](const DataGridColumn& col) noexcept -> float {
        return (col.width.unit == DataGridLengthUnit::Pixel) ? col.width.value : 100.0f;
    });
    const float totalWidth = std::accumulate(colWidths.begin(), colWidths.end(), 0.0f);
    const float height = m_headerHeight + m_rowHeight * static_cast<float>(m_rows.size()) + m_padding.Vertical() + m_borderThickness.Vertical();
    return core::Size((std::max)(200.0f, totalWidth), (std::max)(100.0f, height));
}

auto DataGrid::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    // Draw outer background and border
    // 繪製背景與邊框
    dc.DrawRectangle(bounds, m_background);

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

    RecalculateColumnWidths(contentW);

    // 1. Render header row
    // 1. 繪製標頭列
    const core::Rect headerRect(contentX, contentY, contentW, m_headerHeight);
    dc.DrawRectangle(headerRect, m_headerBackground);
    dc.DrawLine(core::Point(contentX, contentY + m_headerHeight), core::Point(contentX + contentW, contentY + m_headerHeight), m_gridLineColor, 1.0f);

    float curColX = contentX;
    const text::FontDescriptor font = GetFont();
    const float fontSize = font.GetSize();
    const float headerTextY = contentY + (m_headerHeight - fontSize * 1.25f) * 0.5f;

    for (const std::size_t c : compat::views::iota(std::size_t{0}, m_columns.size())) {
        const auto& col = m_columns[c];
        dc.DrawText(col.header, core::Point(curColX + 8.0f, headerTextY), font, m_headerForeground);

        // Render sort direction glyph
        // 繪製排序指示箭頭
        if (col.sortDirection == DataGridSortDirection::Ascending) {
            dc.DrawText("^", core::Point(curColX + col.actualWidth - 16.0f, headerTextY), font, m_headerForeground);
        } else if (col.sortDirection == DataGridSortDirection::Descending) {
            dc.DrawText("v", core::Point(curColX + col.actualWidth - 16.0f, headerTextY), font, m_headerForeground);
        }

        // Column vertical divider line
        // 欄位垂直分隔線
        if (c + 1 < m_columns.size()) {
            dc.DrawLine(
                core::Point(curColX + col.actualWidth, contentY),
                core::Point(curColX + col.actualWidth, contentY + m_headerHeight),
                m_gridLineColor,
                1.0f
            );
        }
        curColX += col.actualWidth;
    }

    // 2. Render virtualized data rows area
    // 2. 繪製資料列區域
    const float dataY = contentY + m_headerHeight;
    const float dataH = (std::max)(0.0f, contentH - m_headerHeight);
    if (dataH <= 0.0f) {
        return;
    }

    dc.PushClip(core::Rect(contentX, dataY, contentW, dataH));

    const float maxScroll = (std::max)(0.0f, static_cast<float>(m_rows.size()) * m_rowHeight - dataH);
    m_scrollOffset = compat::clamp(m_scrollOffset, 0.0f, maxScroll);

    const std::size_t firstRow = (m_rowHeight > 0.0f)
        ? static_cast<std::size_t>(m_scrollOffset / m_rowHeight)
        : std::size_t{0};
    const std::size_t lastRow = (m_rowHeight > 0.0f)
        ? (std::min)(m_rows.size(), firstRow + static_cast<std::size_t>(std::ceil(dataH / m_rowHeight)) + 2)
        : m_rows.size();

    for (const std::size_t r : compat::views::iota(firstRow, lastRow)) {
        const float rowY = dataY + static_cast<float>(r) * m_rowHeight - m_scrollOffset;
        if (rowY + m_rowHeight < dataY || rowY > dataY + dataH) {
            continue;
        }

        const core::Rect rowRect(contentX, rowY, contentW, m_rowHeight);
        const bool isSelected = (static_cast<std::int32_t>(r) == m_selectedIndex);

        // Row background: selection highlight or alternating zebra shading
        // 列背景 (選取高亮或斑馬線交替)
        if (isSelected) {
            dc.DrawRectangle(rowRect, m_selectionColor);
        } else if (m_alternatingRowBackground && (r % 2 == 1)) {
            dc.DrawRectangle(rowRect, m_alternatingColor);
        }

        // Draw horizontal row grid line
        // 繪製水平格線
        dc.DrawLine(core::Point(contentX, rowY + m_rowHeight), core::Point(contentX + contentW, rowY + m_rowHeight), m_gridLineColor, 0.5f);

        // Render cell contents
        // 繪製儲存格內容
        float cellX = contentX;
        const float cellTextY = rowY + (m_rowHeight - fontSize * 1.25f) * 0.5f;
        const core::Color textColor = isSelected ? m_selectionTextColor : m_foreground;

        const auto& rowValues = m_rows[r];
        for (const std::size_t c : compat::views::iota(std::size_t{0}, m_columns.size())) {
            const auto& col = m_columns[c];
            if (c < rowValues.size()) {
                dc.DrawText(rowValues[c], core::Point(cellX + 8.0f, cellTextY), font, textColor);
            }
            // Draw vertical column grid line
            // 垂直格線
            if (c + 1 < m_columns.size()) {
                dc.DrawLine(
                    core::Point(cellX + col.actualWidth, rowY),
                    core::Point(cellX + col.actualWidth, rowY + m_rowHeight),
                    m_gridLineColor,
                    0.5f
                );
            }
            cellX += col.actualWidth;
        }
    }

    dc.PopClip();
}

auto DataGrid::ApplyTheme(const theme::Theme& theme) -> void {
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
    m_headerBackground = theme.Colors().cardBackground;
    m_headerForeground = theme.Colors().textPrimary;
    m_gridLineColor = theme.Colors().controlBorder;
    m_alternatingColor = core::Color(
        theme.Colors().cardBackground.r,
        theme.Colors().cardBackground.g,
        theme.Colors().cardBackground.b,
        static_cast<std::uint8_t>(60)
    );
    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;
}

} // namespace controls
} // namespace cppui
