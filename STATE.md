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
- [x] Phase 12: 設計器易用性與 `FolderBrowserDialog` 升級 (`9dc8ae0`, `b027323`, `205ddf2`)
  - 新增跨平台雙後端 `FolderBrowserDialog`；匯出 CMake 專案支援對話框選取目錄並產出可獨立編譯專案
  - 支援自訂元件名稱與 `.designer.hpp` 初始化區塊註解標頭、`PictureBox` 圖片來源檔案選擇、具型別事件參數與 `FontWeight` 列舉發射
- [x] Phase 13: 安全性稽核修復、實例化附加屬性與覆蓋率閘門 (`86adce9`..`64dd0fc`)
  - 新增 `include/ui/core/Attributes.hpp` (`CPPUI_LIFETIMEBOUND` / `CPPUI_MAYBE_UNUSED`)，完成 `cpp-safety-audit` 修復與 `Panel`/`Popup`/PAL 解構喚醒競態防護
  - 將 `Canvas` 與 `Grid` 附加屬性移入 `UIElement` 成員（根除靜態表 ABA 懸空指標），新增 `scripts/run_coverage.ps1` (>95% 覆蓋率閘門) 與 `tests/run_matrix_suite.ps1` 加固
- [x] Phase 14: 跨平台硬體通訊 `cppui::io` (`bc17088`, `c677c9d`, `5cc36b4`)
  - 封裝 `SerialPort`（Win32 COM / POSIX `termios`）與 Classic Bluetooth RFCOMM `BluetoothPort`（Winsock `AF_BTH` / BlueZ `AF_BLUETOOTH`），整合至表單設計器並通過 Windows、WSL PTY 與 Raspberry Pi 4 RFCOMM 驗證（覆蓋率 >95%）
- [x] Phase 15: 解耦 `Page` / `Navigator` / `PageHostForm` 與多視窗／多頁面視覺化表單設計器 (`949b7e2`..`891616a`)
  - 實作 `PresentationMode`（`Push` / `Replace` / `ModalOverlay` / `NewWindow` / `ModalWindow`）與保證單次觸發之 `TypedPage<TResult>` / `TypedPage<void>` 結果結算
  - 升級 `ProjectDocument` 多文件分頁設計器與 `ProjectSerializer` v2.0.0（100% 向下相容 v1.0.0 單表單檔案），全套件 53 項 CTest 通過 Windows / WSL / Raspberry Pi 4 驗證（目標檔案覆蓋率 >95%）
- [x] Phase 16: `CPP-Compat` 標準函式庫遷移與 C++20 / C++23 跨平台驗證
  - 開放 `CMakeLists.txt` 以 `-DCMAKE_CXX_STANDARD=20` 覆蓋（預設維持 C++23），全面將 `std::ranges::*`、`std::views::*`、`std::filesystem::*`、`std::from_chars` 遷移至 `CPP-Compat`，並統計 5 項 `CPP-Compat` 未支援函式改以等價寫法取代
  - 實測通過（皆 0 Errors / 0 Warnings）：Windows MSVC C++20 (`52/52`) / C++23 (`52/52`)、`COMPAT_FORCE_SELF_IMPLEMENTATION=1` C++20 探測（9 檔全過）、WSL Clang 18 C++20 (`53/53`)、WSL GCC 16 C++20 (`53/53`) / C++23 (`53/53`)；Raspberry Pi 4 C++20 待補測

---

## 快捷指令引導 (Orchestrator Commands)

- `/init [功能/專案描述]`：啟動 Phase 1 需求收集、規格設計與 Google Search 調研。
- `/dispatch [任務清單]`：由主控拆解任務並調用 `invoke_subagent` 派發 Worker 子代理進行並行 TDD 開發。
- `/review [任務名稱]`：執行單元測試驗收、敏感資訊安全檢查並生成 Conventional Commit。
- `/status`：檢視當前狀態看板與待辦清單。
