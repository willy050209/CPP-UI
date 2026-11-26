// filepath: include/ui/app/FormEventArgs.hpp
/**
 * @file FormEventArgs.hpp
 * @brief Defines form lifecycle event arguments and state enumerations (DialogResult, WindowState, FormClosingEventArgs).
 *        表單生命週期事件參數及狀態列舉定義 (DialogResult, WindowState, FormClosingEventArgs)。
 */

#pragma once

#include "compat/Compat.hpp"
#include <cstdint>

namespace cppui {
namespace app {

/// <summary>
/// Dialog return result codes (aligned with .NET DialogResult).
/// 對話框回傳結果代碼 (對標 .NET DialogResult)。
/// </summary>
enum class DialogResult {
    None,
    OK,
    Cancel,
    Abort,
    Retry,
    Ignore,
    Yes,
    No
};

/// <summary>
/// Window initial start position policy (aligned with .NET FormStartPosition).
/// 視窗啟動位置策略 (對標 .NET FormStartPosition)。
/// </summary>
enum class FormStartPosition {
    Manual,
    CenterScreen,
    WindowsDefaultLocation
};

/// <summary>
/// Window display state (Normal, Minimized, Maximized).
/// 視窗顯示狀態 (WindowState)。
/// </summary>
enum class WindowState {
    Normal,
    Minimized,
    Maximized
};

/// <summary>
/// Window content auto-sizing mode (aligned with WPF SizeToContent).
/// 視窗內容自適應模式 (對標 WPF SizeToContent)。
/// </summary>
enum class SizeToContent : std::uint32_t {
    Manual = 0,         // Fixed window size specified by SetWidth/SetHeight or SetFormSize / 固定視窗尺寸，由 SetWidth/SetHeight 或 SetFormSize 指定
    Width = 1,          // Width adapts to content while height remains manual / 寬度依內容自適應，高度保持手動
    Height = 2,         // Height adapts to content while width remains manual / 高度依內容自適應，寬度保持手動
    WidthAndHeight = 3  // Both width and height adapt to content (AutoSize) / 寬度與高度皆依內容自適應 (AutoSize)
};

/// <summary>
/// Window auto-size scaling constraint mode (aligned with WinForms AutoSizeMode).
/// 視窗自適應縮放約束模式 (對標 WinForms AutoSizeMode)。
/// </summary>
enum class AutoSizeMode : std::uint32_t {
    GrowAndShrink = 0, // Can grow or shrink to match content / 可隨內容增大或縮小
    GrowOnly = 1       // Can only grow and never shrink below initial size / 僅可隨內容增大，不小於初始指定之尺寸
};

/// <summary>
/// Event arguments passed before a form closes, allowing cancellation via Cancel = true.
/// 視窗即將關閉事件參數 (FormClosingEventArgs)，允許透過設定 Cancel = true 取消關閉操作。
/// </summary>
class FormClosingEventArgs {
public:
    // Indicates whether the form close should be canceled / 指出是否應取消表單關閉操作
    bool Cancel = false;
    // Indicates whether the close was initiated by the user / 指出關閉是否由使用者觸發
    bool CloseReasonIsUser = true;
};

/// <summary>
/// Event arguments passed after a form has closed.
/// 視窗關閉完成事件參數 (FormClosedEventArgs)。
/// </summary>
class FormClosedEventArgs {
public:
    // Indicates whether the close was initiated by the user / 指出關閉是否由使用者觸發
    bool CloseReasonIsUser = true;
};

} // namespace app
} // namespace cppui
