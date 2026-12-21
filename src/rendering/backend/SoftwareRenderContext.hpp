// filepath: src/rendering/backend/SoftwareRenderContext.hpp
/**
 * @file SoftwareRenderContext.hpp
 * @brief CPU software rasterization render target and window presentation context declarations.
 *        CPU 軟體光柵化渲染目標與視窗呈現上下文宣告。
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "ui/rendering/backend/IRenderContext.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef DrawText
#undef DrawText
#endif
#endif

namespace cppui {
namespace rendering {

namespace detail {

/// <summary>
/// Returns whether the current thread forces the pure-C++ fallback text rendering path.
/// 傳回目前執行緒是否強制走純 C++ 備援文字渲染路徑。
/// </summary>
/// <returns>True when forced fallback rendering is active. / 若啟用強制備援渲染則傳回 true。</returns>
COMPAT_NODISCARD auto ShouldForceFallbackTextRender() noexcept -> bool;

/// <summary>
/// RAII guard enabling the pure-C++ fallback text rendering path on the current thread.
/// 於目前執行緒作用域內啟用純 C++ 備援文字渲染路徑之 RAII 守衛。
/// </summary>
class ScopedForceFallbackTextRender final {
public:
    /// <summary>
    /// Saves the previous thread-local flag state and sets forced fallback rendering.
    /// 儲存先前執行緒區域旗標狀態並設定強制備援渲染。
    /// </summary>
    /// <param name="enable">Whether to force fallback rendering in this scope. / 是否於此作用域強制備援渲染。</param>
    explicit ScopedForceFallbackTextRender(bool enable = true) noexcept;

    /// <summary>
    /// Restores the previous thread-local fallback flag state.
    /// 還原先前的執行緒區域備援旗標狀態。
    /// </summary>
    ~ScopedForceFallbackTextRender() noexcept;

    ScopedForceFallbackTextRender(const ScopedForceFallbackTextRender&) = delete;
    auto operator=(const ScopedForceFallbackTextRender&) -> ScopedForceFallbackTextRender& = delete;
    ScopedForceFallbackTextRender(ScopedForceFallbackTextRender&&) = delete;
    auto operator=(ScopedForceFallbackTextRender&&) -> ScopedForceFallbackTextRender& = delete;

private:
    bool m_previous = false;
};

} // namespace detail

/// <summary>
/// CPU software framebuffer implementation of IRenderTarget (SoftwareRenderTarget).
/// Maintains a 32-bit BGRA pixel array for direct rasterization and text rendering.
/// CPU 軟體影格緩衝區渲染目標實作 (SoftwareRenderTarget)。
/// 維護 32-bit BGRA 像素陣列，支援直接光柵化與跨平台文字繪製。
/// </summary>
class SoftwareRenderTarget : public IRenderTarget {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    SoftwareRenderTarget() = default;

    /// <summary>
    /// Resizes the software framebuffer and initializes pixels to opaque black.
    /// 調整軟體影格緩衝區尺寸，並將像素初始化為不透明黑色。
    /// </summary>
    /// <param name="width">Target width in pixels. / 目標寬度 (像素)。</param>
    /// <param name="height">Target height in pixels. / 目標高度 (像素)。</param>
    auto Resize(std::uint32_t width, std::uint32_t height) -> void {
        m_width = width;
        m_height = height;
        m_pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), std::uint32_t{0xFF000000U});
    }

    /// <summary>
    /// Returns the framebuffer width in pixels.
    /// 取得影格緩衝區寬度 (像素)。
    /// </summary>
    /// <returns>Width in pixels. / 寬度像素值。</returns>
    COMPAT_NODISCARD auto GetWidth() const noexcept -> std::uint32_t override { return m_width; }

    /// <summary>
    /// Returns the framebuffer height in pixels.
    /// 取得影格緩衝區高度 (像素)。
    /// </summary>
    /// <returns>Height in pixels. / 高度像素值。</returns>
    COMPAT_NODISCARD auto GetHeight() const noexcept -> std::uint32_t override { return m_height; }

    /// <summary>
    /// Returns a mutable pointer to the 32-bit pixel buffer.
    /// 取得可寫的 32-bit 像素緩衝區指標。
    /// </summary>
    /// <returns>Pointer to pixel array. / 像素陣列指標。</returns>
    auto GetPixelBuffer() noexcept -> std::uint32_t* override {
        return m_pixels.data();
    }

    /// <summary>
    /// Returns a read-only pointer to the 32-bit pixel buffer.
    /// 取得唯讀的 32-bit 像素緩衝區指標。
    /// </summary>
    /// <returns>Const pointer to pixel array. / 唯讀像素陣列指標。</returns>
    COMPAT_NODISCARD auto GetPixelBuffer() const noexcept -> const std::uint32_t* {
        return m_pixels.data();
    }

    /// <summary>
    /// Returns a mutable span over the underlying pixel buffer.
    /// 取得底層像素緩衝區的可寫切片視圖。
    /// </summary>
    /// <returns>Mutable pixel span. / 可寫像素 span。</returns>
    COMPAT_NODISCARD auto GetPixelSpan() noexcept -> compat::span<std::uint32_t> {
        return compat::span<std::uint32_t>(m_pixels.data(), m_pixels.size());
    }

    /// <summary>
    /// Returns a read-only span over the underlying pixel buffer.
    /// 取得底層像素緩衝區的唯讀切片視圖。
    /// </summary>
    /// <returns>Read-only pixel span. / 唯讀像素 span。</returns>
    COMPAT_NODISCARD auto GetPixelSpan() const noexcept -> compat::span<const std::uint32_t> {
        return compat::span<const std::uint32_t>(m_pixels.data(), m_pixels.size());
    }

    /// <summary>
    /// Fills the entire framebuffer with the specified color.
    /// 使用指定色彩清除整個影格緩衝區。
    /// </summary>
    /// <param name="color">Clear color. / 清除色彩。</param>
    auto Clear(core::Color color) -> void override {
        // Windows DIB uses 32-bit BGRA layout
        // Windows DIB 預設為 BGRA 32-bit 格式
        const std::uint32_t pixelValue = (static_cast<std::uint32_t>(color.a) << 24) |
                                         (static_cast<std::uint32_t>(color.r) << 16) |
                                         (static_cast<std::uint32_t>(color.g) << 8)  |
                                         (static_cast<std::uint32_t>(color.b));
        std::fill(m_pixels.begin(), m_pixels.end(), pixelValue);
    }

    /// <summary>
    /// Fills an axis-aligned rectangle in the framebuffer with alpha blending support.
    /// 於影格緩衝區填滿軸對齊矩形 (支援 Alpha 混色)。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="color">Fill color. / 填色色彩。</param>
    auto FillRect(const core::Rect& rect, core::Color color) -> void override {
        if (m_width == 0 || m_height == 0 || color.a == 0) {
            return;
        }

        const std::int32_t x0 = (std::max)(std::int32_t{0}, static_cast<std::int32_t>(rect.Left()));
        const std::int32_t y0 = (std::max)(std::int32_t{0}, static_cast<std::int32_t>(rect.Top()));
        const std::int32_t x1 = (std::min)(static_cast<std::int32_t>(m_width), static_cast<std::int32_t>(rect.Right()));
        const std::int32_t y1 = (std::min)(static_cast<std::int32_t>(m_height), static_cast<std::int32_t>(rect.Bottom()));

        if (x0 >= x1 || y0 >= y1) {
            return;
        }

        const std::int32_t spanWidth = x1 - x0;

        if (color.a == 255) {
            const std::uint32_t pixelValue = (static_cast<std::uint32_t>(color.a) << 24) |
                                             (static_cast<std::uint32_t>(color.r) << 16) |
                                             (static_cast<std::uint32_t>(color.g) << 8)  |
                                             (static_cast<std::uint32_t>(color.b));

            for (std::int32_t y = y0; y < y1; ++y) {
                std::uint32_t* const row = &m_pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(x0)];
                std::fill(row, row + spanWidth, pixelValue);
            }
        } else {
            const std::uint32_t sa = color.a;
            const std::uint32_t sr = color.r;
            const std::uint32_t sg = color.g;
            const std::uint32_t sb = color.b;
            const std::uint32_t invA = 255U - sa;

            for (std::int32_t y = y0; y < y1; ++y) {
                std::uint32_t* const row = &m_pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(x0)];
                for (std::int32_t x = 0; x < spanWidth; ++x) {
                    const std::uint32_t dst = row[x];
                    const std::uint32_t dr = (dst >> 16) & 0xFFU;
                    const std::uint32_t dg = (dst >> 8) & 0xFFU;
                    const std::uint32_t db = dst & 0xFFU;
                    const std::uint32_t outR = (sr * sa + dr * invA) / 255U;
                    const std::uint32_t outG = (sg * sa + dg * invA) / 255U;
                    const std::uint32_t outB = (sb * sa + db * invA) / 255U;
                    row[x] = std::uint32_t{0xFF000000U} | (outR << 16) | (outG << 8) | outB;
                }
            }
        }
    }

    /// <summary>
    /// Draws a single line of plain text into the software pixel buffer.
    /// 於軟體像素緩衝區繪製單行純文字。
    /// </summary>
    /// <param name="text">UTF-8 text string view. / 文字字串視圖。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    /// <param name="family">Font family name. / 字型家族名稱。</param>
    /// <param name="size">Font size in DIPs. / 字型大小。</param>
    /// <param name="weight">Font weight. / 字型粗細。</param>
    /// <param name="style">Font style. / 字型樣式。</param>
    /// <param name="color">Text color. / 文字色彩。</param>
    /// <param name="clipRect">Optional local clipping rectangle. / 可選之局部剪裁矩形。</param>
    auto DrawText(compat::string_view text, core::Point origin, compat::string_view family, float size, std::uint16_t weight, std::uint8_t style, core::Color color, const core::Rect& clipRect = core::Rect()) -> void override;

    /// <summary>
    /// Draws a multi-line TextLayout handle into the software pixel buffer.
    /// 於軟體像素緩衝區繪製多行 TextLayout 排版物件。
    /// </summary>
    /// <param name="nativeLayoutHandle">Native layout handle. / 原生排版控制代碼。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    /// <param name="color">Text color. / 文字色彩。</param>
    /// <param name="clipRect">Optional local clipping rectangle. / 可選之局部剪裁矩形。</param>
    auto DrawTextLayout(void* nativeLayoutHandle, core::Point origin, core::Color color, const core::Rect& clipRect = core::Rect()) -> void override;

private:
    // Framebuffer width in pixels / 影格緩衝區寬度 (像素)
    std::uint32_t              m_width = 0;
    // Framebuffer height in pixels / 影格緩衝區高度 (像素)
    std::uint32_t              m_height = 0;
    // Backing 32-bit BGRA pixel storage / 底層 32-bit BGRA 像素儲存區
    std::vector<std::uint32_t> m_pixels;
};

/// <summary>
/// CPU software rendering context (SoftwareRenderContext).
/// Manages the SoftwareRenderTarget and presents frames to the native window device context.
/// CPU 軟體渲染上下文 (SoftwareRenderContext)。
/// 管理 SoftwareRenderTarget 並將渲染結果提交至原生視窗裝置上下文。
/// </summary>
class SoftwareRenderContext : public IRenderContext {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    SoftwareRenderContext() = default;

    /// <summary>
    /// Destructor releasing window DC and framebuffer resources.
    /// 解構子，釋放視窗裝置上下文與緩衝區資源。
    /// </summary>
    ~SoftwareRenderContext() override { Destroy(); }

    /// <summary>
    /// Initializes the software render context and binds a native window handle.
    /// 初始化軟體渲染上下文並綁定原生視窗控制代碼。
    /// </summary>
    /// <param name="nativeWindowHandle">Native window handle (e.g., HWND). / 原生視窗控制代碼。</param>
    /// <param name="width">Initial width in pixels. / 初始寬度。</param>
    /// <param name="height">Initial height in pixels. / 初始高度。</param>
    /// <returns>True if initialization succeeded. / 若初始化成功傳回 true。</returns>
    auto Init(void* nativeWindowHandle, std::uint32_t width, std::uint32_t height) -> bool override;

    /// <summary>
    /// Resizes the software framebuffer when window dimensions change.
    /// 視窗尺寸變更時重設軟體影格緩衝區大小。
    /// </summary>
    /// <param name="width">New width in pixels. / 新寬度。</param>
    /// <param name="height">New height in pixels. / 新高度。</param>
    auto Resize(std::uint32_t width, std::uint32_t height) -> void override;

    /// <summary>
    /// Begins rendering the current frame and returns the software render target.
    /// 開始當前幀繪製並回傳軟體渲染目標。
    /// </summary>
    /// <returns>Pointer to SoftwareRenderTarget. / 指向 SoftwareRenderTarget 的指標。</returns>
    auto BeginFrame() -> IRenderTarget* override;

    /// <summary>
    /// Ends the current frame and blits the software framebuffer to the native window.
    /// 結束當前幀並將軟體像素緩衝區位元傳送至原生視窗。
    /// </summary>
    auto EndFrame() -> void override;

    /// <summary>
    /// Releases all native DC and framebuffer resources.
    /// 釋放所有原生裝置上下文與緩衝區資源。
    /// </summary>
    auto Destroy() -> void override;

private:
    // Native window handle / 原生視窗控制代碼
    void*                m_nativeWindowHandle = nullptr;
    // Framebuffer width in pixels / 緩衝區寬度 (像素)
    std::uint32_t        m_width = 0;
    // Framebuffer height in pixels / 緩衝區高度 (像素)
    std::uint32_t        m_height = 0;
    // Owned software render target / 擁有的軟體渲染目標
    SoftwareRenderTarget m_target;

#ifdef _WIN32
    // Win32 window handle / Win32 視窗控制代碼
    HWND                 m_hwnd = nullptr;
    // Win32 device context handle / Win32 裝置上下文控制代碼
    HDC                  m_hdc = nullptr;
    // Win32 DIB bitmap header information / Win32 DIB 點陣圖標頭資訊
    BITMAPINFO           m_bmi = {};
#endif
};

} // namespace rendering
} // namespace cppui
