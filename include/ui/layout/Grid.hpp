// filepath: include/ui/layout/Grid.hpp
/**
 * @file Grid.hpp
 * @brief Declares Grid, a flexible table layout container supporting Pixel, Auto, and Star sizing
 *        along with Row, Column, RowSpan, and ColumnSpan attached properties.
 *        宣告 Grid 彈性網格容器，支援行列定義、像素/自動/星號比例求解與附加屬性。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/layout/Panel.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Unit type for grid row and column length definitions.
/// 網格單元格度量單位。
/// </summary>
enum class GridUnitType : std::uint8_t {
    // Fixed pixel value (e.g., 100px) / 絕對像素值 (如 100px)
    Pixel,
    // Automatic sizing based on content / 依內容度量自適應
    Auto,
    // Proportional share of remaining space (e.g., 1*, 2*) / 按權重分配剩餘空間 (如 1*, 2*)
    Star
};

/// <summary>
/// Grid track length specification (GridLength).
/// 網格尺寸長度定義 (GridLength)。
/// </summary>
struct GridLength {
    // Length value in pixels or star weight / 長度數值或星號權重
    float        value = 1.0f;
    // Unit type governing interpretation of value / 長度單位型別
    GridUnitType type = GridUnitType::Star;

    /// <summary>
    /// Default constructor creating a 1* proportional length.
    /// 預設建構子，建立 1* 之長度。
    /// </summary>
    GridLength() = default;

    /// <summary>
    /// Constructs a GridLength with the specified value and unit type.
    /// 建構指定數值與單位型別之長度。
    /// </summary>
    /// <param name="val">Length value or star weight. / 長度數值或星號權重。</param>
    /// <param name="t">Grid unit type. / 長度單位型別。</param>
    GridLength(float val, GridUnitType t) noexcept : value(val), type(t) {}

    /// <summary>
    /// Creates an absolute pixel length.
    /// 建立絕對像素長度。
    /// </summary>
    /// <param name="px">Pixel value. / 像素值。</param>
    /// <returns>GridLength instance. / GridLength 實例。</returns>
    COMPAT_NODISCARD static auto Pixel(float px) noexcept -> GridLength {
        return GridLength(px, GridUnitType::Pixel);
    }

    /// <summary>
    /// Creates an auto-sizing length.
    /// 建立內容自動自適應長度。
    /// </summary>
    /// <returns>GridLength instance. / GridLength 實例。</returns>
    COMPAT_NODISCARD static auto Auto() noexcept -> GridLength {
        return GridLength(1.0f, GridUnitType::Auto);
    }

    /// <summary>
    /// Creates a proportional star length.
    /// 建立星號比例長度。
    /// </summary>
    /// <param name="weight">Star weight multiplier, defaulting to 1.0f. / 權重比例值，預設為 1.0f。</param>
    /// <returns>GridLength instance. / GridLength 實例。</returns>
    COMPAT_NODISCARD static auto Star(float weight = 1.0f) noexcept -> GridLength {
        return GridLength(weight, GridUnitType::Star);
    }
};

/// <summary>
/// Grid row track definition (RowDefinition).
/// 網格列定義 (RowDefinition)。
/// </summary>
struct RowDefinition {
    // Desired row height specification / 列高度定義
    GridLength height = GridLength::Star(1.0f);
    // Minimum row height constraint in pixels / 最小高度約束像素
    float      minHeight = 0.0f;
    // Maximum row height constraint in pixels / 最大高度約束像素
    float      maxHeight = 1000000.0f;
    // Resolved actual row height after layout / 排版計算後的實際列高
    float      actualHeight = 0.0f;

    /// <summary>
    /// Default constructor creating a 1* row.
    /// 預設建構子，建立 1* 高度之列。
    /// </summary>
    RowDefinition() = default;

    /// <summary>
    /// Constructs a row definition with the specified height.
    /// 建構指定高度之列。
    /// </summary>
    /// <param name="h">Row height definition. / 列高度定義。</param>
    explicit RowDefinition(GridLength h) noexcept : height(h) {}

    /// <summary>
    /// Constructs a row definition with minimum and maximum height constraints.
    /// 建構具備最小/最大高度約束之列。
    /// </summary>
    /// <param name="h">Row height definition. / 列高度定義。</param>
    /// <param name="minH">Minimum height in pixels. / 最小高度像素。</param>
    /// <param name="maxH">Maximum height in pixels. / 最大高度像素。</param>
    RowDefinition(GridLength h, float minH, float maxH) noexcept
        : height(h), minHeight(minH), maxHeight(maxH) {}
};

/// <summary>
/// Grid column track definition (ColumnDefinition).
/// 網格欄定義 (ColumnDefinition)。
/// </summary>
struct ColumnDefinition {
    // Desired column width specification / 欄寬度定義
    GridLength width = GridLength::Star(1.0f);
    // Minimum column width constraint in pixels / 最小寬度約束像素
    float      minWidth = 0.0f;
    // Maximum column width constraint in pixels / 最大寬度約束像素
    float      maxWidth = 1000000.0f;
    // Resolved actual column width after layout / 排版計算後的實際欄寬
    float      actualWidth = 0.0f;

    /// <summary>
    /// Default constructor creating a 1* column.
    /// 預設建構子，建立 1* 寬度之欄。
    /// </summary>
    ColumnDefinition() = default;

    /// <summary>
    /// Constructs a column definition with the specified width.
    /// 建構指定寬度之欄。
    /// </summary>
    /// <param name="w">Column width definition. / 欄寬度定義。</param>
    explicit ColumnDefinition(GridLength w) noexcept : width(w) {}

    /// <summary>
    /// Constructs a column definition with minimum and maximum width constraints.
    /// 建構具備最小/最大寬度約束之欄。
    /// </summary>
    /// <param name="w">Column width definition. / 欄寬度定義。</param>
    /// <param name="minW">Minimum width in pixels. / 最小寬度像素。</param>
    /// <param name="maxW">Maximum width in pixels. / 最大寬度像素。</param>
    ColumnDefinition(GridLength w, float minW, float maxW) noexcept
        : width(w), minWidth(minW), maxWidth(maxW) {}
};

/// <summary>
/// Flexible grid layout panel supporting Pixel/Auto/Star tracks and Row/Column attached properties.
/// 彈性網格容器 (Grid)，支援多行列排版、Pixel / Auto / Star 比例求解與 SetRow / SetColumn 附加屬性。
/// </summary>
class Grid : public Panel {
public:
    /// <summary>
    /// Constructs a Grid layout container.
    /// 建構網格排版容器。
    /// </summary>
    Grid() = default;

    /// <summary>
    /// Virtual destructor for Grid.
    /// Grid 虛擬解構子。
    /// </summary>
    ~Grid() override = default;

    // Row and column definition registration / 行列定義註冊

    /// <summary>
    /// Adds a row definition.
    /// 加入列定義 (RowDefinition)。
    /// </summary>
    /// <param name="row">Row definition object. / 列定義物件。</param>
    auto AddRow(RowDefinition row) -> void;

    /// <summary>
    /// Convenience overload adding a row with the specified height length.
    /// 便捷多載：以指定高度加入列。
    /// </summary>
    /// <param name="height">Height length definition. / 高度長度定義。</param>
    auto AddRow(GridLength height) -> void { AddRow(RowDefinition(height)); }

    /// <summary>
    /// Alias for AddRow.
    /// 加入列定義別名。
    /// </summary>
    /// <param name="row">Row definition object. / 列定義物件。</param>
    auto AddRowDefinition(RowDefinition row) -> void { AddRow(row); }

    /// <summary>
    /// Adds a column definition.
    /// 加入欄定義 (ColumnDefinition)。
    /// </summary>
    /// <param name="col">Column definition object. / 欄定義物件。</param>
    auto AddColumn(ColumnDefinition col) -> void;

    /// <summary>
    /// Convenience overload adding a column with the specified width length.
    /// 便捷多載：以指定寬度加入欄。
    /// </summary>
    /// <param name="width">Width length definition. / 寬度長度定義。</param>
    auto AddColumn(GridLength width) -> void { AddColumn(ColumnDefinition(width)); }

    /// <summary>
    /// Alias for AddColumn.
    /// 加入欄定義別名。
    /// </summary>
    /// <param name="col">Column definition object. / 欄定義物件。</param>
    auto AddColumnDefinition(ColumnDefinition col) -> void { AddColumn(col); }

    /// <summary>
    /// Gets a read-only reference to all row definitions.
    /// 取得所有列定義清單。
    /// </summary>
    /// <returns>Const reference to row definitions. / 列定義清單常數引用。</returns>
    COMPAT_NODISCARD auto GetRowDefinitions() const noexcept -> const std::vector<RowDefinition>& {
        return m_rowDefinitions;
    }

    /// <summary>
    /// Gets a read-only reference to all column definitions.
    /// 取得所有欄定義清單。
    /// </summary>
    /// <returns>Const reference to column definitions. / 欄定義清單常數引用。</returns>
    COMPAT_NODISCARD auto GetColumnDefinitions() const noexcept -> const std::vector<ColumnDefinition>& {
        return m_columnDefinitions;
    }

    // Attached properties / 附加屬性

    /// <summary>
    /// Sets the grid row index attached property for an element.
    /// 設定元件所在的網格列索引 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <param name="row">Zero-based row index. / 列索引 (0-based)。</param>
    static auto SetRow(core::UIElement& element, std::size_t row) -> void;

    /// <summary>
    /// Gets the grid row index attached property for an element.
    /// 取得元件所在的網格列索引 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <returns>Zero-based row index. / 列索引 (0-based)。</returns>
    COMPAT_NODISCARD static auto GetRow(const core::UIElement& element) noexcept -> std::size_t;

    /// <summary>
    /// Sets the grid column index attached property for an element.
    /// 設定元件所在的網格欄索引 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <param name="col">Zero-based column index. / 欄索引 (0-based)。</param>
    static auto SetColumn(core::UIElement& element, std::size_t col) -> void;

    /// <summary>
    /// Gets the grid column index attached property for an element.
    /// 取得元件所在的網格欄索引 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <returns>Zero-based column index. / 欄索引 (0-based)。</returns>
    COMPAT_NODISCARD static auto GetColumn(const core::UIElement& element) noexcept -> std::size_t;

    /// <summary>
    /// Sets the row span attached property for an element.
    /// 設定元件跨越的列數 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <param name="span">Number of rows spanned (clamped to at least 1). / 跨越列數。</param>
    static auto SetRowSpan(core::UIElement& element, std::size_t span) -> void;

    /// <summary>
    /// Gets the row span attached property for an element.
    /// 取得元件跨越的列數 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <returns>Number of rows spanned. / 跨越列數。</returns>
    COMPAT_NODISCARD static auto GetRowSpan(const core::UIElement& element) noexcept -> std::size_t;

    /// <summary>
    /// Sets the column span attached property for an element.
    /// 設定元件跨越的欄數 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <param name="span">Number of columns spanned (clamped to at least 1). / 跨越欄數。</param>
    static auto SetColumnSpan(core::UIElement& element, std::size_t span) -> void;

    /// <summary>
    /// Gets the column span attached property for an element.
    /// 取得元件跨越的欄數 (附加屬性)。
    /// </summary>
    /// <param name="element">Target UI element. / 目標 UI 元件。</param>
    /// <returns>Number of columns spanned. / 跨越欄數。</returns>
    COMPAT_NODISCARD static auto GetColumnSpan(const core::UIElement& element) noexcept -> std::size_t;

    /// <summary>
    /// Measures grid tracks (Pixel, Auto, Star) and all visible children.
    /// 覆寫排版測量階段，求解 Pixel、Auto 與 Star 比例尺寸。
    /// </summary>
    /// <param name="availableSize">Available layout size. / 可用尺寸。</param>
    /// <returns>Desired grid size. / 網格期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges all visible children into their resolved cell rectangles.
    /// 覆寫排版排列階段，依據行列佈局配置各子元件之矩形空間。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

private:
    /// <summary>
    /// Internal cell placement metadata for attached grid properties.
    /// 網格附加屬性之內部儲存結構。
    /// </summary>
    struct CellInfo {
        // Zero-based row index / 列索引
        std::size_t row = 0;
        // Zero-based column index / 欄索引
        std::size_t col = 0;
        // Row span count / 跨列數
        std::size_t rowSpan = 1;
        // Column span count / 跨欄數
        std::size_t colSpan = 1;
    };

    /// <summary>
    /// Returns the shared storage map for attached grid cell properties.
    /// 取得網格附加屬性之共享儲存映射表。
    /// </summary>
    /// <returns>Reference to the attached property map. / 附加屬性映射表引用。</returns>
    static auto GetAttachedStorage() -> std::unordered_map<const core::UIElement*, CellInfo>&;

    // Registered row track definitions / 已註冊之列定義清單
    std::vector<RowDefinition>    m_rowDefinitions;
    // Registered column track definitions / 已註冊之欄定義清單
    std::vector<ColumnDefinition> m_columnDefinitions;
};

} // namespace layout
} // namespace cppui
