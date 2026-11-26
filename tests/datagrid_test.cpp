// filepath: tests/datagrid_test.cpp
/**
 * @file datagrid_test.cpp
 * @brief Unit tests for DataGrid control (Auto/Pixel/Star column widths, sorting, and row selection).
 *        表格控制項 (DataGrid, Auto/Pixel/Star 欄寬、排序與選取列) 單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/DataGrid.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace {

/// <summary>
/// Verifies DataGrid column definitions, row data operations, cell edits, and selection.
/// 驗證 DataGrid 欄位定義、資料列操作、儲存格修改與選取通知。
/// </summary>
static auto TestDataGridColumnsAndRows() -> void {
    namespace controls = cppui::controls;

    controls::DataGrid grid;
    assert(grid.GetColumnCount() == 0);
    assert(grid.GetRowCount() == 0);

    grid.AddColumn("ID", controls::DataGridLength::Pixel(60.0f));
    grid.AddColumn("Name", controls::DataGridLength::Star(2.0f));
    grid.AddColumn("Score", controls::DataGridLength::Auto());

    assert(grid.GetColumnCount() == 3);
    assert(grid.GetColumn(0).header == "ID");
    assert(grid.GetColumn(0).width.unit == controls::DataGridLengthUnit::Pixel);
    assert(grid.GetColumn(1).header == "Name");
    assert(grid.GetColumn(1).width.unit == controls::DataGridLengthUnit::Star);
    assert(grid.GetColumn(2).header == "Score");
    assert(grid.GetColumn(2).width.unit == controls::DataGridLengthUnit::Auto);

    // Populate data rows
    // 注入資料列
    grid.AddRow({ "101", "Charlie", "88" });
    grid.AddRow({ "102", "Alice", "95" });
    grid.AddRow({ "103", "Bob", "82" });
    assert(grid.GetRowCount() == 3);

    assert(grid.GetCellValue(0, 1) == "Charlie");
    assert(grid.GetCellValue(1, 1) == "Alice");
    assert(grid.GetCellValue(2, 1) == "Bob");

    // Mutate cell content
    // 修改儲存格內容
    grid.SetCellValue(1, 1, "Alicia");
    assert(grid.GetCellValue(1, 1) == "Alicia");

    // Row selection callback verification
    // 選取列測試
    std::int32_t selectedNotified = -1;
    grid.OnSelectedIndexChanged([&selectedNotified](const std::int32_t idx) -> void {
        selectedNotified = idx;
    });

    grid.SetSelectedIndex(2);
    assert(grid.GetSelectedIndex() == 2);
    assert(selectedNotified == 2);

    grid.SetSelectedIndex(-1);
    assert(grid.GetSelectedIndex() == -1);

    compat::println("[PASS] TestDataGridColumnsAndRows");
}

/// <summary>
/// Verifies ascending and descending column sorting and sort event notification.
/// 驗證 DataGrid 欄位遞增/遞減排序與排序事件通知。
/// </summary>
static auto TestDataGridSorting() -> void {
    namespace controls = cppui::controls;

    controls::DataGrid grid;
    grid.AddColumn("Name", controls::DataGridLength::Star());
    grid.AddColumn("Age", controls::DataGridLength::Pixel(80.0f));

    grid.AddRow({ "Charlie", "30" });
    grid.AddRow({ "Alice", "25" });
    grid.AddRow({ "Bob", "28" });

    std::size_t sortedCol = 999;
    controls::DataGridSortDirection sortedDir = controls::DataGridSortDirection::None;
    grid.OnSort([&sortedCol, &sortedDir](const std::size_t col, const controls::DataGridSortDirection dir) -> void {
        sortedCol = col;
        sortedDir = dir;
    });

    // First click on Name column: Ascending sort
    // 第一次點擊 Name 欄位：遞增排序 (Ascending)
    grid.SortByColumn(0);
    assert(sortedCol == 0);
    assert(sortedDir == controls::DataGridSortDirection::Ascending);
    assert(grid.GetColumn(0).sortDirection == controls::DataGridSortDirection::Ascending);
    assert(grid.GetCellValue(0, 0) == "Alice");
    assert(grid.GetCellValue(1, 0) == "Bob");
    assert(grid.GetCellValue(2, 0) == "Charlie");

    // Second click on Name column: Descending sort
    // 第二次點擊 Name 欄位：遞減排序 (Descending)
    grid.SortByColumn(0);
    assert(sortedDir == controls::DataGridSortDirection::Descending);
    assert(grid.GetColumn(0).sortDirection == controls::DataGridSortDirection::Descending);
    assert(grid.GetCellValue(0, 0) == "Charlie");
    assert(grid.GetCellValue(1, 0) == "Bob");
    assert(grid.GetCellValue(2, 0) == "Alice");

    compat::println("[PASS] TestDataGridSorting");
}

/// <summary>
/// Verifies Fail-Fast out-of-range and invalid-argument exceptions on DataGrid APIs.
/// 驗證 DataGrid 邊界越界與非法參數之 Fail-Fast 例外防護。
/// </summary>
static auto TestDataGridFailFast() -> void {
    namespace controls = cppui::controls;

    controls::DataGrid grid;
    bool caught1 = false;
    try {
        static_cast<void>(grid.GetColumn(5));
    } catch (const std::out_of_range&) {
        caught1 = true;
    }
    assert(caught1);

    bool caught2 = false;
    try {
        static_cast<void>(grid.GetCellValue(0, 0));
    } catch (const std::out_of_range&) {
        caught2 = true;
    }
    assert(caught2);

    bool caught3 = false;
    try {
        grid.SetHeaderHeight(0.0f);
    } catch (const std::invalid_argument&) {
        caught3 = true;
    }
    assert(caught3);

    bool caught4 = false;
    try {
        grid.SetRowHeight(-5.0f);
    } catch (const std::invalid_argument&) {
        caught4 = true;
    }
    assert(caught4);

    compat::println("[PASS] TestDataGridFailFast");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    TestDataGridColumnsAndRows();
    TestDataGridSorting();
    TestDataGridFailFast();
    compat::println("All DataGrid Tests Passed Successfully!");
    return 0;
}
