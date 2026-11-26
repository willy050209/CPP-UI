# DirtyRectTracker 類別

- **命名空間**: `cppui::diagnostics`
- **標頭檔**: [`include/ui/diagnostics/DirtyRectTracker.hpp`](../../../include/ui/diagnostics/DirtyRectTracker.hpp)

---

## 概述

`DirtyRectTracker` 是局部重繪區域追蹤與 FPS 統計疊加層管理類別。在畫面渲染週期中自動記錄每一幀發生視覺無效化（`InvalidateVisual`）的邊界矩形，並在畫面上方即時繪製半透明動態淡出的重繪閃爍外框，同時支援即時 FPS 與繪圖指令計數浮水印，協助開發者定位過度重繪（Overdraw）瓶頸。

---

## 核心成員方法

### 單例與選項
- `static DirtyRectTracker& Get() noexcept`: 取得追蹤器全域單例。
- `void SetOptions(const DiagnosticsOptions& options)`: 套用全域診斷選項設定。
- `COMPAT_NODISCARD const DiagnosticsOptions& GetOptions() const noexcept`: 讀取全域診斷選項。

### 重繪區域記錄與零配置合併
- `auto RecordDirtyRect(const core::Rect& rect) -> void`: 記錄當前幀的局部重繪區域邊界。
- `auto ClearDirtyRects() -> void`: 清除累積之歷史重繪區域（保留底層容器容量）。
- `auto Preallocate(std::size_t capacity) -> void`: 預先保留內部追蹤與合併緩衝區容量，避免單幀配置抖動。
- `auto MergeDirtyRects(const core::Rect& viewportBounds = core::Rect()) -> compat::span<const core::Rect>`: 使用保留容量緩衝區執行就地視口裁剪、排序與相交聯集合併，零配置回傳唯讀 `span`。
- `COMPAT_NODISCARD auto GetMergedDirtyRects() const noexcept -> compat::span<const core::Rect>`: 零拷貝取得最近一次合併後之矩形切片視圖。
- `COMPAT_NODISCARD auto GetDirtyRectCount() const noexcept -> std::size_t`: 取得目前已記錄的重繪矩形總數。

### 渲染疊加層
- `auto RenderOverlay(rendering::DrawingContext& dc, float windowWidth, float windowHeight) -> void`: 使用就地緊縮與堆疊格式化緩衝區繪製髒區高亮與右上角 FPS 統計儀表（單幀零堆積配置）。
