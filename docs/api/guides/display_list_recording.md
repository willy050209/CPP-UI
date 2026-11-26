# DisplayList 二進位錄製深度解析 (DisplayList Recording & Replay Architecture)

深入探討 CPPUI 的 **命令緩衝區架構 (Command Buffer)**、連續平坦記憶體池、二進位協議與微架構最佳化。

---

## 1. 為什麼需要 DisplayList？

在傳統 UI 框架中，常見兩種繪圖模型：
1. **即時模式 (Immediate Mode)**：如 Dear ImGui。控制項直接呼叫 GPU 繪圖，但缺乏佈局快取、難以支援異步合成與視圖剪裁。
2. **重度物件保留模式 (Heavy Object Retained Mode)**：如舊版 WPF。每個繪圖圖元均為獨立的 C++ 類別實例（包含虛擬函式表、多個智慧指標），每幀產生數萬個小物件，導致沉重的 GC 停頓與記憶體碎片。

### CPPUI 的折衷架構：命令緩衝區模式
CPPUI 採用與 Chromium CC (Chrome Compositor) 及 Skia `SkPicture` 相同的設計：
* **錄製階段 (Record)**：控制項只將緊湊的二進位命令連續追加至平坦緩衝區中。分配時間為常數 $O(1)$，無任何虛擬函式呼叫。
* **重播階段 (Replay)**：光柵化器對平坦記憶體進行一次連續線性快取讀取（Cache-Friendly Linear Traversal），執行剪裁剔除並繪製。

```mermaid
sequenceDiagram
    autonumber
    participant UI as UI 控制項 / 元件
    participant DC as DrawingContext
    participant DL as DisplayList (LinearArena)
    participant DLR as DisplayListRenderer
    participant Canvas as IRenderTarget (後端畫布)

    Note over UI,DL: [錄製階段 (Record Phase)]
    UI->>DC: DrawRectangle(rect, color)
    DC->>DL: PushOp(DrawOpType::DrawRectangle, DrawRectOp)
    UI->>DC: PushClip(clipRect)
    DC->>DL: PushOp(DrawOpType::PushClipRect, PushClipRectOp)

    Note over DL,Canvas: [重播階段 (Replay Phase)]
    DLR->>DL: ForEach([&](header, payload))
    loop 逐一指令執行
        DLR->>DLR: 更新 Clip Stack / 剔除不可見圖元
        DLR->>Canvas: FillRect(visibleRect, color)
    end

    Note over UI,DL: [幀末清理 (Frame Cleanup)]
    UI->>DL: Clear() (指標歸零 O(1)，記憶體完全複用)
```

---

## 2. LinearArena 分頁平坦記憶體池設計

[`LinearArena`](../classes/rendering_lineararena.md) 內部維護連續分頁區塊 (`ArenaPage`) 與 O(1) 位址遞增指標，確保擴容期間既有指標持續有效，並在 AddressSanitizer 建置下於 `Reset()` 主動執行區域毒化檢查 (`ASAN_POISON_MEMORY_REGION`)。

---

## 3. 內聯狀態堆疊與可視區域剔除 (Zero-Alloc Culling)

`DisplayListRenderer` 在遍歷命令串流時，以 64 層堆疊內聯緩衝區（`InlineStateStack<core::Rect, 64>` 與 `InlineStateStack<float, 64>`，超過 64 層始退回向量）維護剪裁與不透明度堆疊：
* **單幀 0 Heap 配置**：一般 UI 樹重播全程不產生任何堆積記憶體配置。
* **PushClip / PopClip / Opacity Culling**：自動裁切或直接跳過完全不可見圖元。

---

## 4. 效能基準 (Benchmark Results — MSVC 2026 Release `/GL /LTCG`)

在 MSVC C++23 Release (`/O2 /GL /LTCG`) 下經 `PerfBenchmarkTest` 實測並以全域配置攔截驗證：

| 高壓基準場景 | P50 耗時 | P99 耗時 | 穩態單幀堆積配置數 (SteadyAllocs) |
| :--- | :---: | :---: | :---: |
| **萬級節點增量排版 (Layout 10k Incremental)** | **0.006 ms** | **0.006 ms** | **0 Allocs** |
| **萬級節點全視窗重排 (Layout 10k FullResize)** | **0.343 ms** | **0.355 ms** | **0 Allocs** |
| **五萬筆繪製指令錄製 (Record 50k Ops)** | **0.181 ms** | **0.204 ms** | **0 Allocs** (`Prim1kAllocs = 0`) |
| **五萬筆指令重播光柵化 (Replay 50k Ops)** | **3.972 ms** | **4.479 ms** | **0 Allocs** |
| **五百筆髒矩形合併 + HUD 錄製 (DirtyRect 500)** | **0.034 ms** | **0.042 ms** | **0 Allocs** |

---

## 請參閱 (See Also)
* [`DrawingContext` 參考](../classes/rendering_drawingcontext.md)
* [`DisplayList` 參考](../classes/rendering_displaylist.md)
* [`DisplayListRenderer` 參考](../classes/rendering_displaylistrenderer.md)
