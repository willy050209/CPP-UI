// filepath: include/ui/theme/ThemeTypes.hpp
/**
 * @file ThemeTypes.hpp
 * @brief Declares core theme mode enumerations for the CPPUI styling system.
 *        宣告 CPPUI 樣式系統之核心主題運作模式列舉型別。
 */

#pragma once

#include <cstdint>

namespace cppui {
namespace theme {

/// <summary>
/// Theme operation mode enumeration (ThemeMode).
/// 主題運作模式列舉 (ThemeMode)。
/// </summary>
enum class ThemeMode : std::uint32_t {
    // Dark mode (modern high-contrast dark palette) / 暗色模式 (現代專業、高對比暗色調)
    Dark = 0,
    // Light mode (clean, low-glare light palette) / 亮色模式 (清新簡潔、低眩光亮色調)
    Light = 1,
    // High contrast mode (accessibility focused) / 高對比模式 (無障礙輔助專用)
    HighContrast = 2,
    // Fully user-customized theme mode / 使用者完全自訂模式
    Custom = 3
};

} // namespace theme
} // namespace cppui
