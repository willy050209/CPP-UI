// filepath: include/ui/rendering/backend/IRenderContext.hpp
/**
 * @file IRenderContext.hpp
 * @brief Abstract rendering backend target and context interfaces (IRenderTarget, IRenderContext).
 *        抽象渲染後端目標與上下文介面 (IRenderTarget, IRenderContext)。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Supported framebuffer pixel formats.
/// 像素格式列舉。
/// </summary>
enum class PixelFormat : std::uint8_t {
    RGBA8888,
    BGRA8888
};

#ifdef DrawText
#undef DrawText
#endif

/// <summary>
/// Rendering backend draw target interface (IRenderTarget).
/// Provides primitive rasterization and canvas access for DisplayList playback.
/// 渲染後端繪圖畫布介面 (IRenderTarget)。
/// 提供基本光柵圖元繪製與畫布存取，供 DisplayList 重播器對接。
/// </summary>
class IRenderTarget {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IRenderTarget() = default;

    /// <summary>
    /// Returns the render target width in physical pixels.
    /// 取得畫布寬度 (像素)。
    /// </summary>
    /// <returns>Width in pixels. / 寬度像素值。</returns>
    COMPAT_NODISCARD virtual auto GetWidth() const noexcept -> std::uint32_t = 0;

    /// <summary>
    /// Returns the render target height in physical pixels.
    /// 取得畫布高度 (像素)。
    /// </summary>
    /// <returns>Height in pixels. / 高度像素值。</returns>
    COMPAT_NODISCARD virtual auto GetHeight() const noexcept -> std::uint32_t = 0;

    /// <summary>
    /// Clears the entire canvas with the specified color.
    /// 清屏為指定色彩。
    /// </summary>
    /// <param name="color">Background clear color. / 背景色彩。</param>
    virtual auto Clear(core::Color color) -> void = 0;

    /// <summary>
    /// Fills the specified rectangle region with a solid color.
    /// 填滿指定矩形區域。
    /// </summary>
    /// <param name="rect">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="color">Fill color. / 填色色彩。</param>
    virtual auto FillRect(const core::Rect& rect, core::Color color) -> void = 0;

    /// <summary>
    /// Returns a pointer to the underlying 32-bit pixel buffer if supported.
    /// 取得底層像素記憶體指標 (若為軟體緩衝區)。
    /// </summary>
    /// <returns>Pointer to 32-bit pixel array. / 32-bit 像素陣列指標。</returns>
    virtual auto GetPixelBuffer() noexcept -> std::uint32_t* = 0;

    /// <summary>
    /// Draws a single line of plain text onto the target.
    /// 繪製單行純文字。
    /// </summary>
    /// <param name="text">UTF-8 text string view. / 文字字串視圖。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    /// <param name="family">Font family name. / 字型家族名稱。</param>
    /// <param name="size">Font size in DIPs. / 字型大小。</param>
    /// <param name="weight">Font weight. / 字型粗細。</param>
    /// <param name="style">Font style. / 字型樣式。</param>
    /// <param name="color">Text color. / 文字色彩。</param>
    /// <param name="clipRect">Optional local clipping rectangle. / 可選之局部剪裁矩形。</param>
    virtual auto DrawText(
        [[maybe_unused]] compat::string_view text,
        [[maybe_unused]] core::Point origin,
        [[maybe_unused]] compat::string_view family,
        [[maybe_unused]] float size,
        [[maybe_unused]] std::uint16_t weight,
        [[maybe_unused]] std::uint8_t style,
        [[maybe_unused]] core::Color color,
        [[maybe_unused]] const core::Rect& clipRect = core::Rect()
    ) -> void {}

    /// <summary>
    /// Draws a pre-laid-out text layout handle onto the target.
    /// 繪製排版後的文字佈局。
    /// </summary>
    /// <param name="nativeLayoutHandle">Opaque native layout handle. / 原生排版控制代碼。</param>
    /// <param name="origin">Drawing origin point. / 繪製起點。</param>
    /// <param name="color">Text color. / 文字色彩。</param>
    /// <param name="clipRect">Optional local clipping rectangle. / 可選之局部剪裁矩形。</param>
    virtual auto DrawTextLayout(
        [[maybe_unused]] void* nativeLayoutHandle,
        [[maybe_unused]] core::Point origin,
        [[maybe_unused]] core::Color color,
        [[maybe_unused]] const core::Rect& clipRect = core::Rect()
    ) -> void {}

    /// <summary>
    /// Returns the underlying SkCanvas pointer if this target is backed by Skia.
    /// 取得底層 SkCanvas 畫布指標 (若當前 RenderTarget 為 Skia 畫布)。
    /// </summary>
    /// <returns>Native SkCanvas pointer, or nullptr if not Skia-backed. / SkCanvas 原生指標，若非 Skia 後端則回傳 nullptr。</returns>
    virtual auto GetSkCanvas() noexcept -> void* { return nullptr; }

    /// <summary>
    /// Returns the current DPI scale factor of this render target (default 1.0f).
    /// 取得當前畫布 DPI 縮放係數 (預設 1.0f)。
    /// </summary>
    /// <returns>DPI scale ratio. / DPI 縮放比率。</returns>
    COMPAT_NODISCARD virtual auto GetDpiScale() const noexcept -> float { return m_dpiScale; }

    /// <summary>
    /// Sets the DPI scale factor (non-positive values fall back to 1.0f).
    /// 設定當前畫布 DPI 縮放係數 (小於等於 0 自動回退為 1.0f)。
    /// </summary>
    /// <param name="dpiScale">DPI scale ratio. / DPI 縮放比率。</param>
    virtual auto SetDpiScale(float dpiScale) noexcept -> void {
        m_dpiScale = (dpiScale > 0.0f) ? dpiScale : 1.0f;
    }

protected:
    // Active DPI scale factor / 當前作用中的 DPI 縮放係數
    float m_dpiScale = 1.0f;
};

/// <summary>
/// Cross-platform rendering backend context interface (IRenderContext).
/// 跨平台渲染後端 Context 介面 (IRenderContext)。
/// </summary>
class IRenderContext {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IRenderContext() = default;

    /// <summary>
    /// Initializes the rendering environment and binds it to a native window handle.
    /// 初始化渲染環境並綁定視窗控制代碼。
    /// </summary>
    /// <param name="nativeWindowHandle">Native window handle (e.g., HWND). / 原生視窗控制代碼 (如 HWND)。</param>
    /// <param name="width">Initial width in pixels. / 初始寬度。</param>
    /// <param name="height">Initial height in pixels. / 初始高度。</param>
    /// <returns>True if initialization succeeded. / 若初始化成功傳回 true。</returns>
    virtual auto Init(void* nativeWindowHandle, std::uint32_t width, std::uint32_t height) -> bool = 0;

    /// <summary>
    /// Resizes the framebuffer when the window dimensions change.
    /// 視窗尺寸改變時重設 Framebuffer。
    /// </summary>
    /// <param name="width">New width in pixels. / 新寬度。</param>
    /// <param name="height">New height in pixels. / 新高度。</param>
    virtual auto Resize(std::uint32_t width, std::uint32_t height) -> void = 0;

    /// <summary>
    /// Begins rendering the current frame and returns its RenderTarget.
    /// 開始當前幀繪製，取得 RenderTarget。
    /// </summary>
    /// <returns>IRenderTarget pointer for the current frame. / 當前影格之 IRenderTarget 指標。</returns>
    virtual auto BeginFrame() -> IRenderTarget* = 0;

    /// <summary>
    /// Ends the current frame and presents the image to the screen (SwapBuffers / Present).
    /// 結束當前幀並將畫面提交至螢幕 (SwapBuffers / Present)。
    /// </summary>
    virtual auto EndFrame() -> void = 0;

    /// <summary>
    /// Releases all rendering resources held by the context.
    /// 釋放所有繪圖資源。
    /// </summary>
    virtual auto Destroy() -> void = 0;
};

} // namespace rendering
} // namespace cppui
