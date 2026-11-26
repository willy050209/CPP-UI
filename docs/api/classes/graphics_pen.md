# Pen 類別 (cppui::graphics::Pen)

`Pen` 類別代表幾何圖形輪廓描邊的畫筆。依「冷熱路徑分離」架構原則，`Pen` 實作為緊湊的 **12-byte `trivially_copyable` POD 值型別**（4-byte 對齊，直接透過堆疊與暫存器傳遞，單幀零堆積配置），封裝色彩、寬度、虛線樣式（[`DashStyle`](graphics_enums.md#1-線條虛線樣式-dashstyle)）、端點封口形狀（[`LineCap`](graphics_enums.md#2-線段端點樣式-linecap)）與轉角連接樣式（[`LineJoin`](graphics_enums.md#3-線段轉角連接樣式-linejoin)）。

---

## 1. 元資料與規格 (Metadata)

* **命名空間**：[`cppui::graphics`](../namespaces/cppui_graphics.md)
* **標頭檔**：`#include "ui/graphics/Pen.hpp"`
* **實作檔**：`src/graphics/Pen.cpp`（僅 out-of-line `Pen(const Brush&, float)` 橋接）
* **記憶體佈局保證**：`sizeof(Pen) == 12`、`alignof(Pen) == 4`、`std::is_trivially_copyable` & `std::is_trivially_destructible`。

---

## 2. 類別語法與宣告 (Class Syntax)

```cpp
namespace cppui {
namespace graphics {

class Brush;

class alignas(4) Pen final {
public:
    explicit constexpr Pen(core::Color color, float width = 1.0f);
    explicit Pen(const Brush& brush, float width = 1.0f);

    Pen(const Pen&) noexcept = default;
    Pen(Pen&&) noexcept = default;
    auto operator=(const Pen&) noexcept -> Pen& = default;
    auto operator=(Pen&&) noexcept -> Pen& = default;
    ~Pen() noexcept = default;

    COMPAT_NODISCARD constexpr auto GetColor() const noexcept -> core::Color;
    constexpr auto SetColor(core::Color color) noexcept -> void;

    COMPAT_NODISCARD constexpr auto GetWidth() const noexcept -> float;
    auto SetWidth(float width) -> void;

    COMPAT_NODISCARD constexpr auto GetDashStyle() const noexcept -> DashStyle;
    constexpr auto SetDashStyle(DashStyle style) noexcept -> void;

    COMPAT_NODISCARD constexpr auto GetLineCap() const noexcept -> LineCap;
    constexpr auto SetLineCap(LineCap cap) noexcept -> void;

    COMPAT_NODISCARD constexpr auto GetLineJoin() const noexcept -> LineJoin;
    constexpr auto SetLineJoin(LineJoin join) noexcept -> void;

    COMPAT_NODISCARD constexpr auto Clone() const noexcept -> Pen;
};

} // namespace graphics
} // namespace cppui
```

---

## 3. 成員函數與例外規格 (API Reference)

### 3.1 建構子 (Constructors)

| 建構子 | 參數 | 說明 | 異常處理 |
| :--- | :--- | :--- | :--- |
| `Pen(color, width = 1.0f)` | `Color color, float width` | 以指定色彩與線寬像素值建構畫筆。 | 若 `width < 0.0f`，擲出 `std::invalid_argument`。 |
| `Pen(brush, width = 1.0f)` | `const Brush& brush, float width` | 從給定之畫刷提取代表色彩建構畫筆。 | 若 `width < 0.0f`，擲出 `std::invalid_argument`。 |

### 3.2 屬性存取方法 (Properties)

| 方法 | 參數 | 回傳值 | 說明 | 值型別特性 / 異常防護 |
| :--- | :--- | :--- | :--- | :--- |
| `GetColor()` | 無 | `core::Color` | 取得目前線條色彩。 | `constexpr noexcept` 暫存器內聯讀取。 |
| `SetColor(color)` | `core::Color color` | `void` | 修改線條色彩。 | `constexpr noexcept`。 |
| `GetWidth()` | 無 | `float` | 取得目前線條粗細（像素值）。 | `constexpr noexcept` 暫存器內聯讀取。 |
| `SetWidth(width)` | `float width` | `void` | 修改線條粗細。必須 $\ge 0.0f$。 | 若 `width < 0.0f` 擲出 `std::invalid_argument`。 |
| `GetDashStyle()` | 無 | `DashStyle` | 取得目前虛線樣式。 | `constexpr noexcept`。 |
| `SetDashStyle(style)` | `DashStyle style` | `void` | 設定虛線樣式（如 `Solid`, `Dash`, `Dot` 等）。 | `constexpr noexcept`。 |
| `GetLineCap()` | 無 | `LineCap` | 取得目前端點樣式。 | `constexpr noexcept`。 |
| `SetLineCap(cap)` | `LineCap cap` | `void` | 設定端點形狀（如 `Flat`, `Round`, `ArrowAnchor`）。 | `constexpr noexcept`。 |
| `GetLineJoin()` | 無 | `LineJoin` | 取得轉角連接樣式。 | `constexpr noexcept`。 |
| `SetLineJoin(join)` | `LineJoin join` | `void` | 設定轉角連接型態（如 `Miter`, `Bevel`, `Round`）。 | `constexpr noexcept`。 |
| `Clone()` | 無 | `Pen` | 回傳純值副本 (`*this`)。 | `constexpr noexcept`，零配置拷貝。 |

---

## 4. 範例程式碼 (Examples)

### 4.1 建立幾何描邊畫筆

```cpp
#include "ui/graphics/Pen.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/GraphicsTypes.hpp"
#include "ui/graphics/Graphics.hpp"

void DrawTechnicalGrid(cppui::graphics::Graphics& g) {
    // 1. 建立工程用藍色破折虛線筆
    cppui::graphics::Pen gridPen(cppui::graphics::Colors::SteelBlue, 1.5f);
    gridPen.SetDashStyle(cppui::graphics::DashStyle::Dash);

    for (float x = 0.0f; x < 500.0f; x += 50.0f) {
        g.DrawLine(gridPen, x, 0.0f, x, 500.0f);
    }

    // 2. 建立紅色粗圓角外框筆
    cppui::graphics::Pen borderPen(cppui::graphics::Colors::Red, 4.0f);
    borderPen.SetLineJoin(cppui::graphics::LineJoin::Round);
    borderPen.SetLineCap(cppui::graphics::LineCap::Round);

    g.DrawRectangle(borderPen, core::Rect(50, 50, 400, 400));
}
```

---

## 5. 請參閱 (See Also)

* [`Pens` 常用標準畫筆集合](graphics_pens.md)
* [`Color` 色彩結構詳解](graphics_color.md)
* [`Brush` 畫刷家族詳解](graphics_brush.md)
* [`GraphicsTypes` 列舉型別字典](graphics_enums.md)
* [`Graphics` 繪圖中樞排程器](graphics_graphics.md)
