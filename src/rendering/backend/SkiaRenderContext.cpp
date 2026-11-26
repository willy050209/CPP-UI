// filepath: src/rendering/backend/SkiaRenderContext.cpp
/**
 * @file SkiaRenderContext.cpp
 * @brief Implements the Skia 2D graphics rendering context with automatic software fallback.
 *        實作 Skia 2D 向量繪圖渲染上下文，並支援自動軟體渲染回退機制。
 */

#include "SkiaRenderContext.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace cppui {
namespace rendering {

SkiaRenderContext::SkiaRenderContext() = default;

SkiaRenderContext::~SkiaRenderContext() {
    Destroy();
}

auto SkiaRenderContext::Init(void* nativeWindowHandle, const std::uint32_t width, const std::uint32_t height) -> bool {
    m_nativeWindowHandle = nativeWindowHandle;
    m_width = width;
    m_height = height;

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    const SkImageInfo info = SkImageInfo::Make(
        static_cast<std::int32_t>(width > 0 ? width : 1),
        static_cast<std::int32_t>(height > 0 ? height : 1),
        kBGRA_8888_SkColorType,
        kPremul_SkAlphaType
    );
    m_surface = SkSurfaces::Raster(info);
    if (m_surface) {
        m_skiaTarget = std::make_unique<SkiaRenderTarget>(m_surface);
        m_useSkia = true;
        m_fallbackContext.Init(nativeWindowHandle, width, height);
        return true;
    }
#endif

    m_useSkia = false;
    return m_fallbackContext.Init(nativeWindowHandle, width, height);
}

auto SkiaRenderContext::Resize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (m_width == width && m_height == height) {
        return;
    }
    m_width = width;
    m_height = height;

#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    if (m_useSkia) {
        const SkImageInfo info = SkImageInfo::Make(
            static_cast<std::int32_t>(width > 0 ? width : 1),
            static_cast<std::int32_t>(height > 0 ? height : 1),
            kBGRA_8888_SkColorType,
            kPremul_SkAlphaType
        );
        m_surface = SkSurfaces::Raster(info);
        if (m_surface) {
            m_skiaTarget = std::make_unique<SkiaRenderTarget>(m_surface);
        }
    }
#endif

    m_fallbackContext.Resize(width, height);
}

auto SkiaRenderContext::BeginFrame() -> IRenderTarget* {
#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    if (m_useSkia && m_skiaTarget) {
        return m_skiaTarget.get();
    }
#endif
    return m_fallbackContext.BeginFrame();
}

auto SkiaRenderContext::EndFrame() -> void {
#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    if (m_useSkia && m_skiaTarget) {
        m_skiaTarget->SyncPixels();
        IRenderTarget* const fbTarget = m_fallbackContext.BeginFrame();
        if (fbTarget && fbTarget->GetPixelBuffer() && m_skiaTarget->GetPixelBuffer()) {
            std::memcpy(
                fbTarget->GetPixelBuffer(),
                m_skiaTarget->GetPixelBuffer(),
                static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height) * sizeof(std::uint32_t)
            );
        }
        m_fallbackContext.EndFrame();
        return;
    }
#endif
    m_fallbackContext.EndFrame();
}

auto SkiaRenderContext::Destroy() -> void {
#if defined(CPPUI_HAS_SKIA) && CPPUI_HAS_SKIA
    m_skiaTarget.reset();
    m_surface.reset();
    m_useSkia = false;
#endif
    m_fallbackContext.Destroy();
    m_width = 0;
    m_height = 0;
    m_nativeWindowHandle = nullptr;
}

} // namespace rendering
} // namespace cppui
