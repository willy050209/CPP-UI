# LayoutManager 類別

- **命名空間**: `cppui::layout`
- **標頭檔**: `include/ui/layout/LayoutManager.hpp`

---

## 概述

`LayoutManager` 是頂層視窗排版調度器，對外維持 `compat::propagate_const<std::unique_ptr<Impl>>` Pimpl ABI 隔離，內部採用 **數據導向設計 (DOD) 平坦 SoA 緩衝區 (`SoaLayoutBuffers`)** 與純迭代收斂迴圈（無遞迴堆疊開銷）協調根視覺樹的兩階段排版管線（`Measure` 與 `Arrange`），並維護即時排版統計度量數據（`totalMeasures`, `totalArranges`, `totalOscillations`）。

### 內部資料導向架構
- **平坦索引樹與 SoA 陣列**：將節點指標、父節點索引、子節點計數、`Min/Max` 約束、`DesiredSize`、`RenderBounds` 與髒旗標拆分為平行連續 `std::vector`，跨幀保留容量，達成萬級節點更新單幀零堆積配置 (`SteadyAllocs = 0`)。
- **純淨分支剪枝**：增量髒節點更新僅展開未驗證分支（`O(depth)`）。

---

## 核心成員方法

- `static auto Get() -> LayoutManager&`: 取得全域單例物件。
- `auto UpdateLayout(core::UIElement& root, core::Size rootSize) -> void`: 當根節點存在髒標記或視窗尺寸變更時觸發迭代式排版收斂。
- `auto GetStats() const noexcept -> LayoutStats`: 取得排版調度統計數據。
- `auto ResetStats() noexcept -> void`: 重設統計計數器。
- `auto GetMaxIterations() const noexcept -> std::uint32_t` / `SetMaxIterations(std::uint32_t) noexcept`: 存取最大收斂迭代上限（預設 `128`）。
