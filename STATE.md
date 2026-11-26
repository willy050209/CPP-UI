# 專案狀態看板 (STATE.md)

**專案名稱**：CPPUI 視覺化表單設計器 (Visual Form Designer)  
**當前階段**：Phase 5: 結案收尾、待命接收新需求 (Standby for New Tasks)  
**主控角色**：AI Workflow Orchestrator (主控不直接撰寫大量業務代碼，負責調度、狀態管理與驗收)

---

## 看板狀態 (Kanban Board)

### ⏳ In Progress
*(無)*

---

### 📋 Todo
*(待使用者指派新需求或啟動新階段)*

---

### ✅ Done
- [x] Phase 1~7: 核心設計器架構、AST 模型、命令模式與撤銷重做、屬性面板與即時渲染
- [x] Phase 8: 核心事件路由、檢查器交互防護與視窗生命週期修復 (`logs/20261021_phase8_defect_fixes.log`)
- [x] Phase 9: 畫布 2D 視口滾動（橫向/垂直卷軸）、控制項文字外觀細節設定（FontWeight/FontSize/FontFamily/Color）、試運行視窗樣式與 Visibility 反映 (`logs/20261022_phase9_canvas_scroll_and_styling.log`)
- [x] Phase 10: TextBox 文字框選、多擊選取、鍵盤擴展選取與反白視覺渲染 (`logs/20261027_textbox_text_selection_improvement.log`)
- [x] Phase 11: 極致效能架構重構 — 冷熱路徑分離、單幀零堆積配置、分頁 LinearArena + ASan 毒化檢查與 LayoutManager SoA (`logs/20261126_extreme_perf_cold_hot_refactor.log`)
  - 全套件 CTest 43/43 測試 100% 通過（含 `PerfBenchmarkTest` 單幀 0 Alloc 硬性閘門）
  - MSVC Release `/GL /LTCG /W4 /WX` 零警告零錯誤（0 Errors / 0 Warnings）

---

## 快捷指令引導 (Orchestrator Commands)

- `/init [功能/專案描述]`：啟動 Phase 1 需求收集、規格設計與 Google Search 調研。
- `/dispatch [任務清單]`：由主控拆解任務並調用 `invoke_subagent` 派發 Worker 子代理進行並行 TDD 開發。
- `/review [任務名稱]`：執行單元測試驗收、敏感資訊安全檢查並生成 Conventional Commit。
- `/status`：檢視當前狀態看板與待辦清單。
