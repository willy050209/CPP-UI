// filepath: src/layout/Grid.cpp
/**
 * @file Grid.cpp
 * @brief Implements Grid track sizing (Pixel, Auto, Star), attached cell properties,
 *        and declarative layout passes using ranges and fold_left.
 *        實作 Grid 網格軌道計算 (Pixel/Auto/Star)、附加屬性儲存與宣告式排版管線。
 */

#include "ui/layout/Grid.hpp"
#include <algorithm>
#include <functional>
#include <numeric>

namespace cppui {
namespace layout {

namespace {

// Immutable accumulator for summing fixed-allocated extent and star weights / 固定已配置空間與星號權重累加器
struct TrackBudget final {
    float allocated = 0.0f;
    float totalStarWeight = 0.0f;
};

// Clamps a value to [minVal, maxVal] safely even if minVal > maxVal / 安全將數值限制於上下界區間
static auto ClampTrackExtent(const float value, const float minVal, const float maxVal) noexcept -> float {
    if (minVal > maxVal) {
        return minVal;
    }
    return compat::clamp(value, minVal, maxVal);
}

// Tail-recursive helper building cumulative track start offsets / 尾遞迴建構軌道累計起點偏移陣列
static auto BuildOffsetsTail(
    const compat::span<const float> extents,
    const std::size_t index,
    const float currentOffset,
    std::vector<float>& outOffsets
) -> void {
    if (index >= extents.size()) {
        return;
    }
    const float nextOffset = currentOffset + extents[index];
    outOffsets.push_back(nextOffset);
    BuildOffsetsTail(extents, index + 1, nextOffset, outOffsets);
}

// Predicate identifying visible non-null grid children / 過濾非空且非摺疊之網格子元件謂詞
static auto IsVisibleGridChild(const std::shared_ptr<core::UIElement>& child) noexcept -> bool {
    return child != nullptr && child->GetVisibility() != Visibility::Collapsed;
}

// Builds track list with fallback 1* track if empty / 建立軌道清單，若為空則補入單一 1* 預設軌道
template <typename TrackT>
static auto EnsureNonEmptyTracks(const std::vector<TrackT>& source) -> std::vector<TrackT> {
    std::vector<TrackT> tracks = source;
    if (tracks.empty()) {
        tracks.emplace_back(GridLength::Star(1.0f));
    }
    return tracks;
}

} // namespace

auto Grid::GetAttachedStorage() -> std::unordered_map<const core::UIElement*, Grid::CellInfo>& {
    static std::unordered_map<const core::UIElement*, Grid::CellInfo> s_storage;
    return s_storage;
}

auto Grid::SetRow(core::UIElement& element, const std::size_t row) -> void {
    GetAttachedStorage()[&element].row = row;
    element.InvalidateMeasure();
}

auto Grid::GetRow(const core::UIElement& element) noexcept -> std::size_t {
    const auto& storage = GetAttachedStorage();
    const auto it = storage.find(&element);
    return (it != storage.end()) ? it->second.row : 0;
}

auto Grid::SetColumn(core::UIElement& element, const std::size_t col) -> void {
    GetAttachedStorage()[&element].col = col;
    element.InvalidateMeasure();
}

auto Grid::GetColumn(const core::UIElement& element) noexcept -> std::size_t {
    const auto& storage = GetAttachedStorage();
    const auto it = storage.find(&element);
    return (it != storage.end()) ? it->second.col : 0;
}

auto Grid::SetRowSpan(core::UIElement& element, const std::size_t span) -> void {
    GetAttachedStorage()[&element].rowSpan = (std::max)(std::size_t{1}, span);
    element.InvalidateMeasure();
}

auto Grid::GetRowSpan(const core::UIElement& element) noexcept -> std::size_t {
    const auto& storage = GetAttachedStorage();
    const auto it = storage.find(&element);
    return (it != storage.end()) ? it->second.rowSpan : 1;
}

auto Grid::SetColumnSpan(core::UIElement& element, const std::size_t span) -> void {
    GetAttachedStorage()[&element].colSpan = (std::max)(std::size_t{1}, span);
    element.InvalidateMeasure();
}

auto Grid::GetColumnSpan(const core::UIElement& element) noexcept -> std::size_t {
    const auto& storage = GetAttachedStorage();
    const auto it = storage.find(&element);
    return (it != storage.end()) ? it->second.colSpan : 1;
}

auto Grid::AddRow(const RowDefinition row) -> void {
    m_rowDefinitions.push_back(row);
    InvalidateMeasure();
}

auto Grid::AddColumn(const ColumnDefinition col) -> void {
    m_columnDefinitions.push_back(col);
    InvalidateMeasure();
}

auto Grid::MeasureOverride(const core::Size availableSize) -> core::Size {
    std::vector<RowDefinition> rows = EnsureNonEmptyTracks(m_rowDefinitions);
    std::vector<ColumnDefinition> cols = EnsureNonEmptyTracks(m_columnDefinitions);

    // 1. Initialize Pixel track extents / 初始化 Pixel 固定軌道尺寸
    compat::ranges::for_each(rows, [](RowDefinition& row) noexcept -> void {
        row.actualHeight = (row.height.type == GridUnitType::Pixel)
            ? ClampTrackExtent(row.height.value, row.minHeight, row.maxHeight)
            : 0.0f;
    });
    compat::ranges::for_each(cols, [](ColumnDefinition& col) noexcept -> void {
        col.actualWidth = (col.width.type == GridUnitType::Pixel)
            ? ClampTrackExtent(col.width.value, col.minWidth, col.maxWidth)
            : 0.0f;
    });

    auto visibleChildren = m_children | compat::views::filter(IsVisibleGridChild);

    // 2. Measure Auto-sized cells / 測量 Auto 自動適配單元格
    compat::ranges::for_each(visibleChildren, [&rows, &cols, &availableSize](const std::shared_ptr<core::UIElement>& child) -> void {
        const std::size_t r = (std::min)(GetRow(*child), rows.size() - 1);
        const std::size_t c = (std::min)(GetColumn(*child), cols.size() - 1);

        if (rows[r].height.type == GridUnitType::Auto || cols[c].width.type == GridUnitType::Auto) {
            child->Measure(availableSize);
            const core::Size desired = child->GetDesiredSize();

            if (rows[r].height.type == GridUnitType::Auto) {
                rows[r].actualHeight = (std::max)(rows[r].actualHeight, desired.height);
            }
            if (cols[c].width.type == GridUnitType::Auto) {
                cols[c].actualWidth = (std::max)(cols[c].actualWidth, desired.width);
            }
        }
    });

    // 3. Allocate remaining space to Star tracks / 計算剩餘空間並分配給 Star 軌道
    const TrackBudget colBudget = compat::ranges::fold_left(
        cols,
        TrackBudget{},
        [](const TrackBudget acc, const ColumnDefinition& col) noexcept -> TrackBudget {
            return (col.width.type != GridUnitType::Star)
                ? TrackBudget{ acc.allocated + col.actualWidth, acc.totalStarWeight }
                : TrackBudget{ acc.allocated, acc.totalStarWeight + col.width.value };
        }
    );
    const TrackBudget rowBudget = compat::ranges::fold_left(
        rows,
        TrackBudget{},
        [](const TrackBudget acc, const RowDefinition& row) noexcept -> TrackBudget {
            return (row.height.type != GridUnitType::Star)
                ? TrackBudget{ acc.allocated + row.actualHeight, acc.totalStarWeight }
                : TrackBudget{ acc.allocated, acc.totalStarWeight + row.height.value };
        }
    );

    const float remainingW = (std::max)(0.0f, availableSize.width - colBudget.allocated);
    const float remainingH = (std::max)(0.0f, availableSize.height - rowBudget.allocated);

    compat::ranges::for_each(cols, [&colBudget, remainingW](ColumnDefinition& col) noexcept -> void {
        if (col.width.type == GridUnitType::Star && colBudget.totalStarWeight > 0.0f) {
            const float rawWidth = (col.width.value / colBudget.totalStarWeight) * remainingW;
            col.actualWidth = ClampTrackExtent(rawWidth, col.minWidth, col.maxWidth);
        }
    });
    compat::ranges::for_each(rows, [&rowBudget, remainingH](RowDefinition& row) noexcept -> void {
        if (row.height.type == GridUnitType::Star && rowBudget.totalStarWeight > 0.0f) {
            const float rawHeight = (row.height.value / rowBudget.totalStarWeight) * remainingH;
            row.actualHeight = ClampTrackExtent(rawHeight, row.minHeight, row.maxHeight);
        }
    });

    // 4. Measure all visible children against resolved cell bounds / 依據求解後之單元格邊界度量所有可見子元件
    compat::ranges::for_each(visibleChildren, [&rows, &cols](const std::shared_ptr<core::UIElement>& child) -> void {
        const std::size_t r = (std::min)(GetRow(*child), rows.size() - 1);
        const std::size_t c = (std::min)(GetColumn(*child), cols.size() - 1);
        const std::size_t rSpan = (std::min)(GetRowSpan(*child), rows.size() - r);
        const std::size_t cSpan = (std::min)(GetColumnSpan(*child), cols.size() - c);

        const auto colWidths = compat::views::iota(c, c + cSpan) | compat::views::transform(
            [&cols](const std::size_t idx) noexcept -> float { return cols[idx].actualWidth; }
        );
        const auto rowHeights = compat::views::iota(r, r + rSpan) | compat::views::transform(
            [&rows](const std::size_t idx) noexcept -> float { return rows[idx].actualHeight; }
        );

        const float cellW = compat::ranges::fold_left(colWidths, 0.0f, std::plus<>{});
        const float cellH = compat::ranges::fold_left(rowHeights, 0.0f, std::plus<>{});

        child->Measure(core::Size(cellW, cellH));
    });

    const float totalW = compat::ranges::fold_left(
        cols | compat::views::transform([](const ColumnDefinition& col) noexcept -> float { return col.actualWidth; }),
        0.0f,
        std::plus<>{}
    );
    const float totalH = compat::ranges::fold_left(
        rows | compat::views::transform([](const RowDefinition& row) noexcept -> float { return row.actualHeight; }),
        0.0f,
        std::plus<>{}
    );

    return core::Size(totalW, totalH);
}

auto Grid::ArrangeOverride(const core::Size finalSize) -> void {
    std::vector<RowDefinition> rows = EnsureNonEmptyTracks(m_rowDefinitions);
    std::vector<ColumnDefinition> cols = EnsureNonEmptyTracks(m_columnDefinitions);

    auto visibleChildren = m_children | compat::views::filter(IsVisibleGridChild);

    // 1. Resolve Auto track sizes from child desired sizes / 依子元件期望尺寸計算 Auto 軌道尺寸
    compat::ranges::for_each(visibleChildren, [&rows, &cols](const std::shared_ptr<core::UIElement>& child) noexcept -> void {
        const std::size_t r = (std::min)(GetRow(*child), rows.size() - 1);
        const std::size_t c = (std::min)(GetColumn(*child), cols.size() - 1);
        if (rows[r].height.type == GridUnitType::Auto) {
            rows[r].actualHeight = (std::max)(rows[r].actualHeight, child->GetDesiredSize().height);
        }
        if (cols[c].width.type == GridUnitType::Auto) {
            cols[c].actualWidth = (std::max)(cols[c].actualWidth, child->GetDesiredSize().width);
        }
    });

    // 2. Apply Pixel track values and compute Star budgets / 套用 Pixel 尺寸並統計 Star 總權重
    compat::ranges::for_each(cols, [](ColumnDefinition& col) noexcept -> void {
        if (col.width.type == GridUnitType::Pixel) {
            col.actualWidth = col.width.value;
        }
    });
    compat::ranges::for_each(rows, [](RowDefinition& row) noexcept -> void {
        if (row.height.type == GridUnitType::Pixel) {
            row.actualHeight = row.height.value;
        }
    });

    const TrackBudget colBudget = compat::ranges::fold_left(
        cols,
        TrackBudget{},
        [](const TrackBudget acc, const ColumnDefinition& col) noexcept -> TrackBudget {
            return (col.width.type != GridUnitType::Star)
                ? TrackBudget{ acc.allocated + col.actualWidth, acc.totalStarWeight }
                : TrackBudget{ acc.allocated, acc.totalStarWeight + col.width.value };
        }
    );
    const TrackBudget rowBudget = compat::ranges::fold_left(
        rows,
        TrackBudget{},
        [](const TrackBudget acc, const RowDefinition& row) noexcept -> TrackBudget {
            return (row.height.type != GridUnitType::Star)
                ? TrackBudget{ acc.allocated + row.actualHeight, acc.totalStarWeight }
                : TrackBudget{ acc.allocated, acc.totalStarWeight + row.height.value };
        }
    );

    const float remainingW = (std::max)(0.0f, finalSize.width - colBudget.allocated);
    const float remainingH = (std::max)(0.0f, finalSize.height - rowBudget.allocated);

    compat::ranges::for_each(cols, [&colBudget, remainingW](ColumnDefinition& col) noexcept -> void {
        if (col.width.type == GridUnitType::Star && colBudget.totalStarWeight > 0.0f) {
            col.actualWidth = (col.width.value / colBudget.totalStarWeight) * remainingW;
        }
    });
    compat::ranges::for_each(rows, [&rowBudget, remainingH](RowDefinition& row) noexcept -> void {
        if (row.height.type == GridUnitType::Star && rowBudget.totalStarWeight > 0.0f) {
            row.actualHeight = (row.height.value / rowBudget.totalStarWeight) * remainingH;
        }
    });

    // 3. Build cumulative column and row offsets via tail recursion / 透過尾遞迴計算行列起點累計偏移
    std::vector<float> colExtents;
    colExtents.reserve(cols.size());
    compat::ranges::for_each(cols, [&colExtents](const ColumnDefinition& col) -> void {
        colExtents.push_back(col.actualWidth);
    });

    std::vector<float> rowExtents;
    rowExtents.reserve(rows.size());
    compat::ranges::for_each(rows, [&rowExtents](const RowDefinition& row) -> void {
        rowExtents.push_back(row.actualHeight);
    });

    std::vector<float> colOffsets;
    colOffsets.reserve(cols.size() + 1);
    colOffsets.push_back(0.0f);
    BuildOffsetsTail(colExtents, 0, 0.0f, colOffsets);

    std::vector<float> rowOffsets;
    rowOffsets.reserve(rows.size() + 1);
    rowOffsets.push_back(0.0f);
    BuildOffsetsTail(rowExtents, 0, 0.0f, rowOffsets);

    // 4. Arrange visible children into resolved cell bounds / 依據計算座標排列所有可見子元件
    compat::ranges::for_each(visibleChildren, [&rows, &cols, &colOffsets, &rowOffsets](const std::shared_ptr<core::UIElement>& child) -> void {
        const std::size_t r = (std::min)(GetRow(*child), rows.size() - 1);
        const std::size_t c = (std::min)(GetColumn(*child), cols.size() - 1);
        const std::size_t rSpan = (std::min)(GetRowSpan(*child), rows.size() - r);
        const std::size_t cSpan = (std::min)(GetColumnSpan(*child), cols.size() - c);

        const float x = colOffsets[c];
        const float y = rowOffsets[r];
        const float w = colOffsets[c + cSpan] - x;
        const float h = rowOffsets[r + rSpan] - y;

        child->Arrange(core::Rect(x, y, w, h));
    });
}

} // namespace layout
} // namespace cppui
