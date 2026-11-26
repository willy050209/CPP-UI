// filepath: include/ui/app/PlatformBackend.hpp
/**
 * @file PlatformBackend.hpp
 * @brief Defines the graphics and rendering platform backend enumeration (Win32 / Skia).
 *        應用程式圖形與渲染實作平台列舉定義 (Win32 / Skia)。
 */

#pragma once

#include "compat/Compat.hpp"
#include <cstdint>

namespace cppui {
namespace app {

/// <summary>
/// Enumeration of supported application graphics and rendering backends.
/// 應用程式圖形與渲染實作平台列舉 (PlatformBackend)。
/// </summary>
enum class PlatformBackend : std::uint8_t {
    Win32,  // Default Windows GDI / software raster buffer backend / 預設 Windows GDI / 軟體光柵緩衝區後端
    Skia    // Google Skia vector canvas rendering backend / Google Skia 向量畫布渲染後端
};

} // namespace app
} // namespace cppui
