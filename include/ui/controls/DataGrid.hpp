// filepath: include/ui/controls/DataGrid.hpp
/**
 * @file DataGrid.hpp
 * @brief Declares high-level multi-column DataGrid control supporting Auto/Pixel/Star column sizing, header sorting, alternating rows, and virtualized rendering.
 *        宣告高階多欄表格控制項 (DataGrid)，支援 Auto/Pixel/Star 欄寬計算、標頭排序、斑馬線背景與虛擬化行切片繪製。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/input/RoutedEvent.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Enumeration of column width sizing units.
/// 表格欄位長度單位列舉。
/// </summary>
enum class DataGridLengthUnit : std::uint32_t {
    Auto,
    Pixel,
    Star
};

/// <summary>
/// Specification for a DataGrid column width (Auto, fixed Pixel, or proportional Star).
/// 表格欄位寬度規格描述。
/// </summary>
struct DataGridLength {
    // Sizing mode unit / 寬度計算單位模式
    DataGridLengthUnit unit = DataGridLengthUnit::Auto;
    // Numeric magnitude (pixels or star weight) / 數值大小 (像素值或比例權重)
    float value = 1.0f;

    /// <summary>
    /// Creates an automatic header-driven column width specification.
    /// 自動計算寬度。
    /// </summary>
    /// <returns>Auto DataGridLength instance. / Auto 規格之 DataGridLength。</returns>
    COMPAT_NODISCARD static auto Auto() noexcept -> DataGridLength {
        DataGridLength l;
        l.unit = DataGridLengthUnit::Auto;
        l.value = 1.0f;
        return l;
    }

    /// <summary>
    /// Creates a fixed pixel column width specification.
    /// 固定像素寬度。
    /// </summary>
    /// <param name="pixels">Width in pixels. / 像素值。</param>
    /// <returns>Pixel DataGridLength instance. / Pixel 規格之 DataGridLength。</returns>
    COMPAT_NODISCARD static auto Pixel(float pixels) noexcept -> DataGridLength {
        DataGridLength l;
        l.unit = DataGridLengthUnit::Pixel;
        l.value = pixels;
        return l;
    }

    /// <summary>
    /// Creates a proportional weighted (Star) column width specification.
    /// 比例加權寬度 (Star)。
    /// </summary>
    /// <param name="stars">Proportional weight (default 1.0f). / 加權比例，預設為 1.0f。</param>
    /// <returns>Star DataGridLength instance. / Star 規格之 DataGridLength。</returns>
    COMPAT_NODISCARD static auto Star(float stars = 1.0f) noexcept -> DataGridLength {
        DataGridLength l;
        l.unit = DataGridLengthUnit::Star;
        l.value = stars;
        return l;
    }
};

/// <summary>
/// Enumeration of column sort directions.
/// 欄位排序方向列舉。
/// </summary>
enum class DataGridSortDirection : std::uint32_t {
    None,
    Ascending,
    Descending
};

/// <summary>
/// Metadata describing a single column in a DataGrid.
/// 表格欄位定義資訊。
/// </summary>
struct DataGridColumn {
    // Column header title / 欄位標題文字
    std::string header;
    // Column sizing specification / 欄寬規格
    DataGridLength width = DataGridLength::Auto();
    // Active sort direction / 當前排序方向
    DataGridSortDirection sortDirection = DataGridSortDirection::None;
    // Computed actual pixel width / 實際計算後之像素寬度
    float actualWidth = 0.0f;
};

/// <summary>
/// High-level multi-column table control (DataGrid) supporting Auto/Pixel/Star column sizing,
/// header click sorting, alternating row backgrounds, and virtualized row slice rendering.
/// 高階多欄表格控制項 (DataGrid)，支援 Auto/Pixel/Star 欄寬運算、欄位點擊排序、斑馬線列背景與虛擬化行切片渲染。
/// </summary>
class DataGrid : public Control {
public:
    using SelectionChangedHandler = std::function<void(std::int32_t)>;
    using SortHandler = std::function<void(std::size_t columnIndex, DataGridSortDirection direction)>;

    /// <summary>
    /// Constructs a default DataGrid control.
    /// 建構預設表格控制項。
    /// </summary>
    DataGrid();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~DataGrid() override = default;

    /// <summary>
    /// Appends a new column with the given header and width specification.
    /// 新增欄位。
    /// </summary>
    /// <param name="header">Column header text view. / 欄位標題文字。</param>
    /// <param name="width">Column width specification (default Auto). / 欄寬規格 (預設為 Auto)。</param>
    auto AddColumn(compat::string_view header, DataGridLength width = DataGridLength::Auto()) -> void;

    /// <summary>
    /// Appends a preconfigured DataGridColumn definition.
    /// 新增欄位實例。
    /// </summary>
    /// <param name="column">Column definition struct. / 欄位結構。</param>
    auto AddColumn(const DataGridColumn& column) -> void;

    /// <summary>
    /// Gets the total number of columns.
    /// 取得欄位總數。
    /// </summary>
    /// <returns>Column count. / 欄位數量。</returns>
    COMPAT_NODISCARD auto GetColumnCount() const noexcept -> std::size_t { return m_columns.size(); }

    /// <summary>
    /// Gets a read-only reference to the column at the specified index.
    /// 取得指定索引之欄位資訊 (唯讀)。
    /// </summary>
    /// <param name="index">Zero-based column index. / 欄位索引。</param>
    /// <returns>Const reference to DataGridColumn. / 欄位常數引用。</returns>
    /// <exception cref="std::out_of_range">Thrown when index is out of range. / 當 index 超出範圍時擲出。</exception>
    COMPAT_NODISCARD auto GetColumn(std::size_t index) const -> const DataGridColumn&;

    /// <summary>
    /// Gets a mutable reference to the column at the specified index.
    /// 取得指定索引之欄位資訊 (可修改)。
    /// </summary>
    /// <param name="index">Zero-based column index. / 欄位索引。</param>
    /// <returns>Mutable reference to DataGridColumn. / 欄位引用。</returns>
    /// <exception cref="std::out_of_range">Thrown when index is out of range. / 當 index 超出範圍時擲出。</exception>
    COMPAT_NODISCARD auto GetColumn(std::size_t index) -> DataGridColumn&;

    /// <summary>
    /// Appends a new data row.
    /// 新增一列資料。
    /// </summary>
    /// <param name="rowValues">Vector of cell strings for the row. / 該列所有儲存格字串值。</param>
    auto AddRow(std::vector<std::string> rowValues) -> void;

    /// <summary>
    /// Sets the text value of a specific cell.
    /// 設定指定儲存格之文字內容。
    /// </summary>
    /// <param name="row">Zero-based row index. / 列索引。</param>
    /// <param name="col">Zero-based column index. / 欄索引。</param>
    /// <param name="value">Cell string view. / 儲存格內容。</param>
    /// <exception cref="std::out_of_range">Thrown when row is out of range. / 當 row 超出範圍時擲出。</exception>
    auto SetCellValue(std::size_t row, std::size_t col, compat::string_view value) -> void;

    /// <summary>
    /// Gets the text value of a specific cell.
    /// 取得指定儲存格之文字內容。
    /// </summary>
    /// <param name="row">Zero-based row index. / 列索引。</param>
    /// <param name="col">Zero-based column index. / 欄索引。</param>
    /// <returns>Cell string view. / 儲存格文字視圖。</returns>
    /// <exception cref="std::out_of_range">Thrown when row or col is out of range. / 當 row 或 col 超出範圍時擲出。</exception>
    COMPAT_NODISCARD auto GetCellValue(std::size_t row, std::size_t col) const -> compat::string_view;

    /// <summary>
    /// Gets the total number of data rows.
    /// 取得目前資料列總數。
    /// </summary>
    /// <returns>Data row count. / 資料列數量。</returns>
    COMPAT_NODISCARD auto GetRowCount() const noexcept -> std::size_t { return m_rows.size(); }

    /// <summary>
    /// Removes all data rows and resets scroll/selection state.
    /// 清除所有資料列。
    /// </summary>
    auto ClearRows() -> void;

    /// <summary>
    /// Gets the currently selected row index (-1 indicates no selection).
    /// 取得目前選取列索引 (-1 表示無選取)。
    /// </summary>
    /// <returns>Selected row index. / 選取列索引。</returns>
    COMPAT_NODISCARD auto GetSelectedIndex() const noexcept -> std::int32_t { return m_selectedIndex; }

    /// <summary>
    /// Sets the currently selected row index (-1 clears selection).
    /// 設定目前選取列索引 (-1 表示清除選取)。
    /// </summary>
    /// <param name="index">Target row index. / 列索引。</param>
    /// <exception cref="std::out_of_range">Thrown when index is less than -1 or >= row count. / 當 index 小於 -1 或大於等於資料列總數時擲出。</exception>
    auto SetSelectedIndex(std::int32_t index) -> void;

    /// <summary>
    /// Registers a callback invoked when the selected row index changes.
    /// 註冊選取列變更事件處理常式。
    /// </summary>
    /// <param name="handler">Selection changed callback. / 回呼常式。</param>
    auto OnSelectedIndexChanged(SelectionChangedHandler handler) -> void;

    /// <summary>
    /// Registers a callback invoked when sorting occurs on a column.
    /// 註冊標頭排序事件處理常式。
    /// </summary>
    /// <param name="handler">Sort callback. / 回呼常式。</param>
    auto OnSort(SortHandler handler) -> void;

    /// <summary>
    /// Toggles sorting on the specified column (None -> Ascending -> Descending -> Ascending).
    /// 對指定欄位執行排序切換 (None -> Ascending -> Descending -> Ascending)。
    /// </summary>
    /// <param name="columnIndex">Zero-based column index. / 欄位索引。</param>
    /// <exception cref="std::out_of_range">Thrown when columnIndex is out of range. / 當 columnIndex 超出範圍時擲出。</exception>
    auto SortByColumn(std::size_t columnIndex) -> void;

    /// <summary>
    /// Gets the header row height in pixels.
    /// 取得標頭列高度 (像素)。
    /// </summary>
    /// <returns>Header height in pixels. / 標頭高度。</returns>
    COMPAT_NODISCARD auto GetHeaderHeight() const noexcept -> float { return m_headerHeight; }

    /// <summary>
    /// Sets the header row height in pixels.
    /// 設定標頭列高度 (像素)。
    /// </summary>
    /// <param name="height">Header height in pixels; must be greater than 0.0f. / 高度數值，必須大於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when height is less than or equal to 0.0f. / 當 height 小於或等於 0.0f 時擲出。</exception>
    auto SetHeaderHeight(float height) -> void;

    /// <summary>
    /// Gets the data row height in pixels.
    /// 取得資料列高度 (像素)。
    /// </summary>
    /// <returns>Data row height in pixels. / 資料列高度。</returns>
    COMPAT_NODISCARD auto GetRowHeight() const noexcept -> float { return m_rowHeight; }

    /// <summary>
    /// Sets the data row height in pixels.
    /// 設定資料列高度 (像素)。
    /// </summary>
    /// <param name="height">Row height in pixels; must be greater than 0.0f. / 高度數值，必須大於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when height is less than or equal to 0.0f. / 當 height 小於或等於 0.0f 時擲出。</exception>
    auto SetRowHeight(float height) -> void;

    /// <summary>
    /// Queries whether alternating (zebra) row background shading is enabled.
    /// 查詢是否啟用斑馬線交替列背景。
    /// </summary>
    /// <returns>True if enabled; otherwise false. / 若啟用傳回 true。</returns>
    COMPAT_NODISCARD auto IsAlternatingRowBackground() const noexcept -> bool { return m_alternatingRowBackground; }

    /// <summary>
    /// Enables or disables alternating (zebra) row background shading.
    /// 設定是否啟用斑馬線交替列背景。
    /// </summary>
    /// <param name="enabled">True to enable; false to disable. / true 啟用，false 關閉。</param>
    auto SetAlternatingRowBackground(bool enabled) -> void;

    /// <summary>
    /// Gets the vertical scroll offset in pixels.
    /// 取得垂直滾動偏移量 (像素)。
    /// </summary>
    /// <returns>Scroll offset in pixels. / 滾動偏移值。</returns>
    COMPAT_NODISCARD auto GetScrollOffset() const noexcept -> float { return m_scrollOffset; }

    /// <summary>
    /// Sets the vertical scroll offset in pixels.
    /// 設定垂直滾動偏移量。
    /// </summary>
    /// <param name="offset">Scroll offset in pixels. / 滾動偏移值。</param>
    auto SetScrollOffset(float offset) -> void;

    /// <summary>
    /// Measures the desired size of the DataGrid.
    /// 排版測量階段，計算表格期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders column headers, grid lines, zebra backgrounds, selection highlight, and cell text.
    /// 繪製表格標頭、格線、斑馬線背景與儲存格文字。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme color tokens to the DataGrid.
    /// 套用主題規格代幣。
    /// </summary>
    /// <param name="theme">Theme reference. / 主題引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Registers pointer click, wheel scroll, and keyboard navigation handlers.
    /// 註冊標頭點擊排序、資料列選取、滾輪與鍵盤導航事件處理常式。
    /// </summary>
    auto InitializeHandlers() -> void;

    /// <summary>
    /// Recalculates actual pixel widths for all columns given total available content width.
    /// 依據總可用寬度重新計算所有欄位之實際像素寬度。
    /// </summary>
    /// <param name="totalWidth">Total available content width in pixels. / 總可用內容寬度 (像素)。</param>
    auto RecalculateColumnWidths(float totalWidth) -> void;

    // Column metadata definitions / 欄位定義集合
    std::vector<DataGridColumn>          m_columns;
    // Tabular row string storage / 二維資料列儲存格文字
    std::vector<std::vector<std::string>> m_rows;
    // Currently selected row index (-1 for none) / 當前選取列索引 (-1 表示未選取)
    std::int32_t                         m_selectedIndex = -1;
    // Header row height in pixels / 標頭列高度 (像素)
    float                                m_headerHeight = 28.0f;
    // Data row height in pixels / 資料列高度 (像素)
    float                                m_rowHeight = 24.0f;
    // Vertical scroll offset in pixels / 垂直滾動偏移量
    float                                m_scrollOffset = 0.0f;
    // Zebra alternating row background flag / 斑馬線交替列背景開關
    bool                                 m_alternatingRowBackground = true;

    // Header background color / 標頭背景色彩
    core::Color m_headerBackground;
    // Header foreground text color / 標頭文字色彩
    core::Color m_headerForeground;
    // Grid divider line color / 格線分隔色彩
    core::Color m_gridLineColor;
    // Alternating row tint color / 斑馬線交替列背景色彩
    core::Color m_alternatingColor;
    // Selected row background color / 選取列高亮背景色彩
    core::Color m_selectionColor;
    // Selected row foreground text color / 選取列文字色彩
    core::Color m_selectionTextColor;

    // Selection changed callback / 選取列變更回呼
    SelectionChangedHandler m_selectionHandler;
    // Column sort callback / 欄位排序回呼
    SortHandler             m_sortHandler;
};

} // namespace controls
} // namespace cppui
