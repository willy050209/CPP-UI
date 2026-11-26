// filepath: include/ui/diagnostics/DiagnosticsOptions.hpp
/**
 * @file DiagnosticsOptions.hpp
 * @brief Global runtime diagnostics configuration structure declaration.
 *        全域執行期診斷選項結構宣告。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"

namespace cppui {
namespace diagnostics {

/// <summary>
/// Global runtime diagnostics configuration options.
/// 全域執行期診斷選項。
/// </summary>
struct DiagnosticsOptions {
    // Enable dirty rectangle highlight flash overlay / 啟用局部重繪高亮閃爍
    bool          enableDirtyRectOverlay = false;
    // Enable FPS counter and draw-op statistics HUD / 啟用幀率與繪圖指令統計
    bool          showFpsCounter = false;
    // Enable F12 Visual Tree Inspector DevTools / 啟用 F12 Visual Tree Inspector
    bool          enableVisualTreeInspector = true;
    // Fade-out duration for dirty rectangle highlights in milliseconds / 重繪高亮淡出時間 (毫秒)
    std::uint32_t overlayDurationMs = 250;
};

} // namespace diagnostics
} // namespace cppui
