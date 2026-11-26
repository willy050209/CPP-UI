// filepath: src/rendering/backend/SkiaRenderContext.hpp
/**
 * @file SkiaRenderContext.hpp
 * @brief Google Skia 2D vector rendering context declaration with automatic fallback
 *        to SoftwareRenderContext when Skia is unavailable.
 *        Google Skia 向量繪圖核心渲染上下文宣告，於 Skia 不可用時自動回退至 SoftwareRenderContext。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "ui/rendering/backend/IRenderContext.hpp"
#include "SoftwareRenderContext.hpp"

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
#include "SkiaRenderTarget.hpp"
#endif

namespace cppui {
namespace rendering {

/// <summary>
/// Google Skia 2D vector rendering backend context (SkiaRenderContext).
/// Provides high-performance CPU/GPU vector canvas rendering and frame lifecycle management,
/// gracefully falling back to SoftwareRenderContext when Skia is disabled or unavailable.
/// Google Skia 向量繪圖核心渲染後端 (SkiaRenderContext)。
/// 提供高效能的 CPU/GPU 向量畫布渲染與幀生命週期管理，
/// 當建置系統未啟用 Skia 或處於相容環境時，自動優雅回退至 SoftwareRenderContext。
/// </summary>
class SkiaRenderContext : public IRenderContext {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    SkiaRenderContext();

    /// <summary>
    /// Destructor releasing Skia and fallback resources.
    /// 解構子，釋放 Skia 與備援渲染資源。
    /// </summary>
    ~SkiaRenderContext() override;

    /// <summary>
    /// Initializes the Skia surface (if enabled) and fallback presentation context.
    /// 初始化 Skia 表面 (若啟用) 與備援呈現上下文。
    /// </summary>
    /// <param name="nativeWindowHandle">Native window handle (e.g., HWND). / 原生視窗控制代碼。</param>
    /// <param name="width">Initial width in pixels. / 初始寬度。</param>
    /// <param name="height">Initial height in pixels. / 初始高度。</param>
    /// <returns>True if initialization succeeded. / 若初始化成功傳回 true。</returns>
    auto Init(void* nativeWindowHandle, std::uint32_t width, std::uint32_t height) -> bool override;

    /// <summary>
    /// Resizes the Skia surface and fallback framebuffer.
    /// 調整 Skia 表面與備援畫布緩衝區尺寸。
    /// </summary>
    /// <param name="width">New width in pixels. / 新寬度。</param>
    /// <param name="height">New height in pixels. / 新高度。</param>
    auto Resize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Begins the current frame and returns the active render target.
    /// 開始當前幀並回傳作用中的渲染目標。
    /// </summary>
    /// <returns>Active IRenderTarget pointer. / 作用中之 IRenderTarget 指標。</returns>
    auto BeginFrame() -> IRenderTarget* override;

    /// <summary>
    /// Ends the current frame, synchronizes Skia pixels if active, and presents to window.
    /// 結束當前幀，若啟用 Skia 則同步像素並呈現至視窗。
    /// </summary>
    auto EndFrame() -> void override;

    /// <summary>
    /// Destroys all Skia and fallback rendering resources.
    /// 釋放所有 Skia 與備援繪圖資源。
    /// </summary>
    auto Destroy() -> void override;

    /// <summary>
    /// Checks whether the native Skia canvas backend is currently active.
    /// 檢查當前是否正在運行原生 Skia 畫布核心。
    /// </summary>
    /// <returns>True if Skia is active. / 若 Skia 處於啟用狀態傳回 true。</returns>
    COMPAT_NODISCARD auto IsSkiaActive() const noexcept -> bool { return m_useSkia; }

private:
    // Native window handle / 原生視窗控制代碼
    void*                             m_nativeWindowHandle = nullptr;
    // Framebuffer width in pixels / 緩衝區寬度 (像素)
    std::uint32_t                     m_width = 0;
    // Framebuffer height in pixels / 緩衝區高度 (像素)
    std::uint32_t                     m_height = 0;
    // Whether native Skia surface is active / 原生 Skia 畫布是否作用中
    bool                              m_useSkia = false;
    // Software fallback context used for presentation or fallback rendering / 用於畫面呈現或備援渲染的軟體上下文
    SoftwareRenderContext             m_fallbackContext;

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    // Skia raster surface / Skia 光柵表面
    sk_sp<SkSurface>                  m_surface;
    // Wrapped Skia render target / 封裝的 Skia 渲染目標
    std::unique_ptr<SkiaRenderTarget> m_skiaTarget;
#endif
};

} // namespace rendering
} // namespace cppui
