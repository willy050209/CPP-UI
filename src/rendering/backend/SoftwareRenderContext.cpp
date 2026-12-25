// filepath: src/rendering/backend/SoftwareRenderContext.cpp
/**
 * @file SoftwareRenderContext.cpp
 * @brief Implements the CPU software rasterizer, cross-platform text rendering (DirectWrite / FreeType / 8x8 fallback),
 *        and native window presentation context.
 *        實作 CPU 軟體光柵化渲染目標、跨平台文字渲染 (DirectWrite / FreeType / 8x8 點陣備援) 與原生視窗呈現上下文。
 */

#include "SoftwareRenderContext.hpp"
#include "compat/Compat.hpp"
#include "../../text/TextLayoutImpl.hpp"
#include "../../text/FallbackFontMetrics.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#ifndef _WIN32
#include <dlfcn.h>
#include <string>
#include <unordered_map>
#include "ui/text/FontManager.hpp"
#endif

#ifdef _WIN32
#include <dwrite.h>
#ifdef DrawText
#undef DrawText
#endif

// Suppress Clang -Wlanguage-extension-token only for DirectWrite interfaces lacking linked IID symbols
// 僅針對缺少連結 IID 符號的 DirectWrite 介面抑制 Clang -Wlanguage-extension-token 警告
#if defined(__clang__)
#define CPPUI_DWRITE_UUIDOF(iface) (__extension__ __uuidof(iface))
#else
#define CPPUI_DWRITE_UUIDOF(iface) __uuidof(iface)
#endif

namespace cppui {
namespace rendering {

namespace {

// DirectWrite dynamic factory entry point type / DirectWrite 動態工廠函式指標型別
using DWriteCreateFactoryFn = HRESULT (WINAPI*)(
    DWRITE_FACTORY_TYPE factoryType,
    REFIID iid,
    IUnknown** factory
);

/// <summary>
/// Manages lazily loaded DirectWrite COM resources for software text rasterization.
/// 管理用於軟體文字光柵化之延遲載入 DirectWrite COM 資源。
/// </summary>
struct DWriteRasterResources {
    // Loaded dwrite.dll module handle / 已載入之 dwrite.dll 模組控制代碼
    HMODULE                 hDWrite = nullptr;
    // Dynamically resolved DWriteCreateFactory pointer / 動態解析之 DWriteCreateFactory 函式指標
    DWriteCreateFactoryFn   fnCreateFactory = nullptr;
    // DirectWrite factory interface / DirectWrite 工廠介面
    IDWriteFactory*         pFactory = nullptr;
    // DirectWrite GDI interop interface / DirectWrite GDI 互通介面
    IDWriteGdiInterop*      pGdiInterop = nullptr;
    // DirectWrite rendering parameters / DirectWrite 渲染參數物件
    IDWriteRenderingParams* pRenderingParams = nullptr;

    /// <summary>
    /// Lazily loads dwrite.dll and initializes DirectWrite factory, GDI interop, and rendering params.
    /// 延遲載入 dwrite.dll 並初始化 DirectWrite 工廠、GDI 互通介面與渲染參數。
    /// </summary>
    /// <returns>True if all DirectWrite resources are ready. / 若所有 DirectWrite 資源皆備妥傳回 true。</returns>
    auto EnsureInitialized() -> bool {
        if (pGdiInterop && pRenderingParams) {
            return true;
        }

        if (!hDWrite) {
            hDWrite = LoadLibraryW(L"dwrite.dll");
            if (hDWrite) {
                const FARPROC rawProc = GetProcAddress(hDWrite, "DWriteCreateFactory");
                std::memcpy(&fnCreateFactory, &rawProc, sizeof(fnCreateFactory));
            }
        }
        if (!fnCreateFactory) {
            return false;
        }

        if (!pFactory) {
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlanguage-extension-token"
#endif
            const HRESULT hr = fnCreateFactory(
                DWRITE_FACTORY_TYPE_ISOLATED,
                CPPUI_DWRITE_UUIDOF(IDWriteFactory),
                reinterpret_cast<IUnknown**>(&pFactory)
            );
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
            if (FAILED(hr) || !pFactory) {
                return false;
            }
        }

        if (!pGdiInterop) {
            const HRESULT hr = pFactory->GetGdiInterop(&pGdiInterop);
            if (FAILED(hr) || !pGdiInterop) {
                return false;
            }
        }

        if (!pRenderingParams) {
            const HRESULT hr = pFactory->CreateRenderingParams(&pRenderingParams);
            if (FAILED(hr) || !pRenderingParams) {
                return false;
            }
        }

        return true;
    }

    /// <summary>
    /// Releases DirectWrite COM interfaces and unloads dwrite.dll.
    /// 釋放 DirectWrite COM 介面並卸載 dwrite.dll。
    /// </summary>
    ~DWriteRasterResources() {
        if (pRenderingParams) { pRenderingParams->Release(); pRenderingParams = nullptr; }
        if (pGdiInterop) { pGdiInterop->Release(); pGdiInterop = nullptr; }
        if (pFactory) { pFactory->Release(); pFactory = nullptr; }
        if (hDWrite) { FreeLibrary(hDWrite); hDWrite = nullptr; }
    }
};

/// <summary>
/// Returns the singleton DirectWrite rasterization resource container.
/// 取得單例 DirectWrite 光柵化資源容器。
/// </summary>
/// <returns>Reference to DWriteRasterResources. / DWriteRasterResources 參考。</returns>
static auto GetDWriteResources() -> DWriteRasterResources& {
    static DWriteRasterResources res;
    return res;
}

/// <summary>
/// DirectWrite IDWriteTextRenderer callback implementation rendering glyphs into a bitmap target.
/// DirectWrite IDWriteTextRenderer 回呼實作，將字形繪製至點陣圖渲染目標。
/// </summary>
class DWriteLayoutRenderer : public IDWriteTextRenderer {
public:
    /// <summary>
    /// Constructs a layout renderer bound to a DirectWrite bitmap render target.
    /// 建構綁定至 DirectWrite 點陣圖渲染目標的排版繪製器。
    /// </summary>
    /// <param name="target">DirectWrite bitmap render target. / DirectWrite 點陣圖渲染目標。</param>
    /// <param name="params">DirectWrite rendering parameters. / DirectWrite 渲染參數。</param>
    /// <param name="textColor">Win32 COLORREF mask foreground color. / Win32 COLORREF 前景遮罩色彩。</param>
    /// <param name="pixelsPerDip">DPI scale factor. / DPI 縮放係數。</param>
    DWriteLayoutRenderer(IDWriteBitmapRenderTarget* target, IDWriteRenderingParams* params, COLORREF textColor, float pixelsPerDip = 1.0f) noexcept
        : m_target(target),
          m_params(params),
          m_textColor(textColor),
          m_pixelsPerDip(pixelsPerDip > 0.0f ? pixelsPerDip : 1.0f) {}

    /// <summary>
    /// Queries supported COM interfaces (IUnknown, IDWritePixelSnapping, IDWriteTextRenderer).
    /// 查詢支援的 COM 介面 (IUnknown、IDWritePixelSnapping、IDWriteTextRenderer)。
    /// </summary>
    /// <param name="riid">Requested interface GUID. / 請求的介面 GUID。</param>
    /// <param name="ppvObject">Output interface pointer. / 輸出介面指標。</param>
    /// <returns>S_OK if supported, E_NOINTERFACE otherwise. / 若支援傳回 S_OK，否則傳回 E_NOINTERFACE。</returns>
    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) noexcept -> HRESULT override {
        if (!ppvObject) {
            return E_POINTER;
        }
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlanguage-extension-token"
#endif
        const bool isSupported = (
            riid == IID_IUnknown ||
            riid == CPPUI_DWRITE_UUIDOF(IDWritePixelSnapping) ||
            riid == CPPUI_DWRITE_UUIDOF(IDWriteTextRenderer)
        );
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
        if (isSupported) {
            *ppvObject = this;
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    /// <summary>
    /// Increments reference count (stack-allocated non-owning COM object returns 1).
    /// 遞增參考計數 (堆疊配置之非擁有權 COM 物件固定傳回 1)。
    /// </summary>
    /// <returns>Reference count 1. / 參考計數 1。</returns>
    auto STDMETHODCALLTYPE AddRef() noexcept -> ULONG override { return 1; }

    /// <summary>
    /// Decrements reference count (stack-allocated non-owning COM object returns 1).
    /// 遞減參考計數 (堆疊配置之非擁有權 COM 物件固定傳回 1)。
    /// </summary>
    /// <returns>Reference count 1. / 參考計數 1。</returns>
    auto STDMETHODCALLTYPE Release() noexcept -> ULONG override { return 1; }

    /// <summary>
    /// Reports whether pixel snapping is disabled.
    /// 回報是否停用像素對齊。
    /// </summary>
    /// <param name="clientDrawingContext">Optional client context. / 可選之客戶端繪圖上下文。</param>
    /// <param name="isDisabled">Output flag set to FALSE. / 輸出旗標，設為 FALSE。</param>
    /// <returns>S_OK on success. / 成功傳回 S_OK。</returns>
    auto STDMETHODCALLTYPE IsPixelSnappingDisabled(
        [[maybe_unused]] void* clientDrawingContext,
        BOOL* isDisabled
    ) noexcept -> HRESULT override {
        *isDisabled = FALSE;
        return S_OK;
    }

    /// <summary>
    /// Returns the identity 2D transform matrix.
    /// 取得單位 2D 變換矩陣。
    /// </summary>
    /// <param name="clientDrawingContext">Optional client context. / 可選之客戶端繪圖上下文。</param>
    /// <param name="transform">Output transform matrix. / 輸出變換矩陣。</param>
    /// <returns>S_OK on success. / 成功傳回 S_OK。</returns>
    auto STDMETHODCALLTYPE GetCurrentTransform(
        [[maybe_unused]] void* clientDrawingContext,
        DWRITE_MATRIX* transform
    ) noexcept -> HRESULT override {
        transform->m11 = 1.0f; transform->m12 = 0.0f;
        transform->m21 = 0.0f; transform->m22 = 1.0f;
        transform->dx  = 0.0f; transform->dy  = 0.0f;
        return S_OK;
    }

    /// <summary>
    /// Returns the number of physical pixels per DIP.
    /// 取得每個 DIP 對應的實體像素數。
    /// </summary>
    /// <param name="clientDrawingContext">Optional client context. / 可選之客戶端繪圖上下文。</param>
    /// <param name="pixelsPerDip">Output DPI scale value. / 輸出 DPI 縮放值。</param>
    /// <returns>S_OK on success. / 成功傳回 S_OK。</returns>
    auto STDMETHODCALLTYPE GetPixelsPerDip(
        [[maybe_unused]] void* clientDrawingContext,
        FLOAT* pixelsPerDip
    ) noexcept -> HRESULT override {
        *pixelsPerDip = m_pixelsPerDip;
        return S_OK;
    }

    /// <summary>
    /// Draws a glyph run onto the DirectWrite bitmap render target.
    /// 將字形序列繪製至 DirectWrite 點陣圖渲染目標。
    /// </summary>
    /// <param name="clientDrawingContext">Optional client context. / 可選之客戶端繪圖上下文。</param>
    /// <param name="baselineOriginX">Baseline origin X. / 基線原點 X 座標。</param>
    /// <param name="baselineOriginY">Baseline origin Y. / 基線原點 Y 座標。</param>
    /// <param name="measuringMode">Text measuring mode. / 文字量測模式。</param>
    /// <param name="glyphRun">Glyph run descriptor. / 字形序列描述結構。</param>
    /// <param name="glyphRunDescription">Optional glyph run description. / 可選之字形序列說明。</param>
    /// <param name="clientDrawingEffect">Optional drawing effect. / 可選之繪圖效果。</param>
    /// <returns>HRESULT from IDWriteBitmapRenderTarget::DrawGlyphRun. / 來自底層 DrawGlyphRun 的 HRESULT。</returns>
    auto STDMETHODCALLTYPE DrawGlyphRun(
        [[maybe_unused]] void* clientDrawingContext,
        FLOAT baselineOriginX,
        FLOAT baselineOriginY,
        DWRITE_MEASURING_MODE measuringMode,
        const DWRITE_GLYPH_RUN* glyphRun,
        [[maybe_unused]] const DWRITE_GLYPH_RUN_DESCRIPTION* glyphRunDescription,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) noexcept -> HRESULT override {
        return m_target->DrawGlyphRun(
            baselineOriginX,
            baselineOriginY,
            measuringMode,
            glyphRun,
            m_params,
            m_textColor,
            nullptr
        );
    }

    /// <summary>
    /// Handles underline drawing callback (no-op for mask rasterization).
    /// 處理底線繪製回呼 (遮罩光柵化中略過)。
    /// </summary>
    /// <returns>S_OK. / 傳回 S_OK。</returns>
    auto STDMETHODCALLTYPE DrawUnderline(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT baselineOriginX,
        [[maybe_unused]] FLOAT baselineOriginY,
        [[maybe_unused]] const DWRITE_UNDERLINE* underline,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) noexcept -> HRESULT override {
        return S_OK;
    }

    /// <summary>
    /// Handles strikethrough drawing callback (no-op for mask rasterization).
    /// 處理刪除線繪製回呼 (遮罩光柵化中略過)。
    /// </summary>
    /// <returns>S_OK. / 傳回 S_OK。</returns>
    auto STDMETHODCALLTYPE DrawStrikethrough(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT baselineOriginX,
        [[maybe_unused]] FLOAT baselineOriginY,
        [[maybe_unused]] const DWRITE_STRIKETHROUGH* strikethrough,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) noexcept -> HRESULT override {
        return S_OK;
    }

    /// <summary>
    /// Delegates inline object rendering to the inline object implementation.
    /// 將內嵌物件繪製委派給該內嵌物件實作。
    /// </summary>
    /// <param name="clientDrawingContext">Optional client context. / 可選之客戶端繪圖上下文。</param>
    /// <param name="originX">Origin X. / 起點 X 座標。</param>
    /// <param name="originY">Origin Y. / 起點 Y 座標。</param>
    /// <param name="inlineObject">Inline object interface. / 內嵌物件介面指標。</param>
    /// <param name="isSideways">Sideways orientation flag. / 側向旋轉旗標。</param>
    /// <param name="isRightToLeft">Right-to-left flag. / 由右至左方向旗標。</param>
    /// <param name="clientDrawingEffect">Optional drawing effect. / 可選之繪圖效果。</param>
    /// <returns>HRESULT from inlineObject->Draw or E_POINTER if null. / 內嵌物件繪製結果，若為空傳回 E_POINTER。</returns>
    auto STDMETHODCALLTYPE DrawInlineObject(
        void* clientDrawingContext,
        FLOAT originX,
        FLOAT originY,
        IDWriteInlineObject* inlineObject,
        BOOL isSideways,
        BOOL isRightToLeft,
        IUnknown* clientDrawingEffect
    ) noexcept -> HRESULT override {
        if (!inlineObject) {
            return E_POINTER;
        }
        return inlineObject->Draw(clientDrawingContext, this, originX, originY, isSideways, isRightToLeft, clientDrawingEffect);
    }

private:
    // Target DirectWrite bitmap render target / 目標 DirectWrite 點陣圖渲染目標
    IDWriteBitmapRenderTarget* m_target;
    // Rendering parameters / 渲染參數物件
    IDWriteRenderingParams*    m_params;
    // Foreground text mask color / 前景文字遮罩色彩
    COLORREF                   m_textColor;
    // DPI scale ratio / DPI 縮放比率
    float                      m_pixelsPerDip = 1.0f;
};

} // anonymous namespace

} // namespace rendering
} // namespace cppui

#undef CPPUI_DWRITE_UUIDOF
#endif

namespace cppui {
namespace rendering {

namespace {

/// <summary>
/// Alpha-blends a source color onto a 32-bit BGRA destination pixel in-place.
/// 將來源色彩依指定透明度與目標 32-bit BGRA 像素進行就地混色。
/// </summary>
/// <param name="dstPixel">Destination pixel reference. / 目標像素參考。</param>
/// <param name="color">Source RGB color. / 來源 RGB 色彩。</param>
/// <param name="alpha">Effective normalized alpha [0.0f, 1.0f]. / 有效標準化不透明度 [0.0f, 1.0f]。</param>
static auto BlendPixel(std::uint32_t& dstPixel, const core::Color color, const float alpha) noexcept -> void {
    const std::uint8_t dstB = static_cast<std::uint8_t>(dstPixel & 0xFFU);
    const std::uint8_t dstG = static_cast<std::uint8_t>((dstPixel >> 8) & 0xFFU);
    const std::uint8_t dstR = static_cast<std::uint8_t>((dstPixel >> 16) & 0xFFU);

    const float invAlpha = 1.0f - alpha;
    const std::uint8_t outR = static_cast<std::uint8_t>(static_cast<float>(color.r) * alpha + static_cast<float>(dstR) * invAlpha);
    const std::uint8_t outG = static_cast<std::uint8_t>(static_cast<float>(color.g) * alpha + static_cast<float>(dstG) * invAlpha);
    const std::uint8_t outB = static_cast<std::uint8_t>(static_cast<float>(color.b) * alpha + static_cast<float>(dstB) * invAlpha);

    dstPixel = (std::uint32_t{0xFFU} << 24) |
               (static_cast<std::uint32_t>(outR) << 16) |
               (static_cast<std::uint32_t>(outG) << 8)  |
               static_cast<std::uint32_t>(outB);
}

// 8x8 ASCII bitmap font table for zero-dependency fallback text rasterization
// 8x8 ASCII 點陣字型表，用於零外部依賴之備援文字光柵化
static const std::uint8_t s_font8x8[96][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 32 ' '
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // 33 '!'
    {0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00}, // 34 '"'
    {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00}, // 35 '#'
    {0x18,0x3E,0x60,0x3C,0x06,0x7C,0x18,0x00}, // 36 '$'
    {0x00,0x63,0x66,0x0C,0x18,0x33,0x63,0x00}, // 37 '%'
    {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00}, // 38 '&'
    {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00}, // 39 '''
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, // 40 '('
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00}, // 41 ')'
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, // 42 '*'
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // 43 '+'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, // 44 ','
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, // 45 '-'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, // 46 '.'
    {0x02,0x06,0x0C,0x18,0x30,0x60,0x40,0x00}, // 47 '/'
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 48 '0'
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 49 '1'
    {0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00}, // 50 '2'
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 51 '3'
    {0x0C,0x1C,0x34,0x64,0x7E,0x04,0x04,0x00}, // 52 '4'
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 53 '5'
    {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 54 '6'
    {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00}, // 55 '7'
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 56 '8'
    {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}, // 57 '9'
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, // 58 ':'
    {0x00,0x18,0x18,0x00,0x18,0x18,0x30,0x00}, // 59 ';'
    {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00}, // 60 '<'
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, // 61 '='
    {0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x00}, // 62 '>'
    {0x3C,0x66,0x0C,0x18,0x18,0x00,0x18,0x00}, // 63 '?'
    {0x3C,0x66,0x6E,0x6A,0x6E,0x60,0x3C,0x00}, // 64 '@'
    {0x3C,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // 65 'A'
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, // 66 'B'
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, // 67 'C'
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, // 68 'D'
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00}, // 69 'E'
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00}, // 70 'F'
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00}, // 71 'G'
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // 72 'H'
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 73 'I'
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00}, // 74 'J'
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, // 75 'K'
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, // 76 'L'
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, // 77 'M'
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, // 78 'N'
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 79 'O'
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, // 80 'P'
    {0x3C,0x66,0x66,0x66,0x6A,0x6C,0x36,0x00}, // 81 'Q'
    {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00}, // 82 'R'
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00}, // 83 'S'
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, // 84 'T'
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 85 'U'
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, // 86 'V'
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // 87 'W'
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, // 88 'X'
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00}, // 89 'Y'
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, // 90 'Z'
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00}, // 91 '['
    {0x40,0x60,0x30,0x18,0x0C,0x06,0x02,0x00}, // 92 '\'
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00}, // 93 ']'
    {0x18,0x3C,0x66,0x00,0x00,0x00,0x00,0x00}, // 94 '^'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // 95 '_'
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00}, // 96 '`'
    {0x00,0x00,0x3C,0x06,0x3E,0x66,0x3E,0x00}, // 97 'a'
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x7C,0x00}, // 98 'b'
    {0x00,0x00,0x3C,0x66,0x60,0x66,0x3C,0x00}, // 99 'c'
    {0x06,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00}, // 100 'd'
    {0x00,0x00,0x3C,0x66,0x7E,0x60,0x3C,0x00}, // 101 'e'
    {0x1C,0x30,0x7C,0x30,0x30,0x30,0x30,0x00}, // 102 'f'
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C}, // 103 'g'
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00}, // 104 'h'
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00}, // 105 'i'
    {0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x6C,0x38}, // 106 'j'
    {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00}, // 107 'k'
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 108 'l'
    {0x00,0x00,0x66,0x7F,0x7F,0x6B,0x63,0x00}, // 109 'm'
    {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00}, // 110 'n'
    {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00}, // 111 'o'
    {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60}, // 112 'p'
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x07}, // 113 'q'
    {0x00,0x00,0x7C,0x66,0x60,0x60,0x60,0x00}, // 114 'r'
    {0x00,0x00,0x3E,0x60,0x3C,0x06,0x7C,0x00}, // 115 's'
    {0x18,0x18,0x7E,0x18,0x18,0x18,0x0C,0x00}, // 116 't'
    {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00}, // 117 'u'
    {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00}, // 118 'v'
    {0x00,0x00,0x63,0x6B,0x7F,0x3E,0x36,0x00}, // 119 'w'
    {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00}, // 120 'x'
    {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C}, // 121 'y'
    {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00}, // 122 'z'
    {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00}, // 123 '{'
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, // 124 '|'
    {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00}, // 125 '}'
    {0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00}  // 126 '~'
};

#ifndef _WIN32
// FreeType C ABI function pointer types / FreeType C ABI 函式指標型別
using FT_Init_FreeType_Fn   = int (*)(void**);
using FT_Done_FreeType_Fn   = int (*)(void*);
using FT_New_Face_Fn        = int (*)(void*, const char*, long, void**);
using FT_Done_Face_Fn       = int (*)(void*);
using FT_Set_Pixel_Sizes_Fn = int (*)(void*, unsigned int, unsigned int);
using FT_Get_Char_Index_Fn  = unsigned int (*)(void*, unsigned long);
using FT_Load_Glyph_Fn      = int (*)(void*, unsigned int, int);

/// <summary>
/// FreeType FT_Bitmap C ABI layout mirror.
/// FreeType FT_Bitmap C ABI 記憶體佈局對應結構。
/// </summary>
struct FT_Bitmap_Raw {
    unsigned int   rows;
    unsigned int   width;
    int            pitch;
    unsigned char* buffer;
    unsigned short num_grays;
    unsigned char  pixel_mode;
    unsigned char  palette_mode;
    void*          palette;
};

/// <summary>
/// FreeType FT_GlyphSlotRec C ABI layout mirror.
/// FreeType FT_GlyphSlotRec C ABI 記憶體佈局對應結構。
/// </summary>
struct FT_GlyphSlot_Raw {
    void*         library;
    void*         face;
    void*         next;
    unsigned int  glyph_index;
    void*         generic[2];
    long          metrics[8];
    long          linearHoriAdvance;
    long          linearVertAdvance;
    long          advance_x;
    long          advance_y;
    unsigned int  format;
    FT_Bitmap_Raw bitmap;
    int           bitmap_left;
    int           bitmap_top;
};

/// <summary>
/// FreeType FT_FaceRec C ABI layout mirror.
/// FreeType FT_FaceRec C ABI 記憶體佈局對應結構。
/// </summary>
struct FT_Face_Raw {
    long              num_faces;
    long              face_index;
    long              face_flags;
    long              style_flags;
    long              num_glyphs;
    char*             family_name;
    char*             style_name;
    int               num_fixed_sizes;
    void*             available_sizes;
    int               num_charmaps;
    void*             charmaps;
    void*             generic[2];
    long              bbox[4];
    unsigned short    units_per_EM;
    short             ascender;
    short             descender;
    short             height;
    short             max_advance_width;
    short             max_advance_height;
    short             underline_position;
    short             underline_thickness;
    FT_GlyphSlot_Raw* glyph;
};

/// <summary>
/// Manages dynamically loaded FreeType shared library and cached font faces on POSIX platforms.
/// 於 POSIX 平台管理動態載入之 FreeType 函式庫與快取字型物件。
/// </summary>
struct FreeTypeRasterResources {
    // Loaded libfreetype handle / 已載入之 libfreetype 控制代碼
    void*                 hFtLib = nullptr;
    // FreeType function pointers / FreeType 函式指標
    FT_Init_FreeType_Fn   fnInit = nullptr;
    FT_Done_FreeType_Fn   fnDone = nullptr;
    FT_New_Face_Fn        fnNewFace = nullptr;
    FT_Done_Face_Fn       fnDoneFace = nullptr;
    FT_Set_Pixel_Sizes_Fn fnSetPixelSizes = nullptr;
    FT_Get_Char_Index_Fn  fnGetCharIndex = nullptr;
    FT_Load_Glyph_Fn      fnLoadGlyph = nullptr;

    // Initialized FT_Library handle / 已初始化之 FT_Library 控制代碼
    void*                 ftLibrary = nullptr;
    // Cached FT_Face handles keyed by font path / 依字型路徑快取之 FT_Face 控制代碼
    std::unordered_map<std::string, void*> loadedFaces;
    // Default fallback face for CJK glyphs / 預設 CJK 備援字型控制代碼
    void*                 defaultChineseFace = nullptr;
    // Resolved path of default fallback font / 預設備援字型路徑
    std::string           defaultChinesePath;

    /// <summary>
    /// Lazily opens libfreetype and initializes the FreeType library instance.
    /// 延遲載入 libfreetype 並初始化 FreeType 函式庫實例。
    /// </summary>
    /// <returns>True if FreeType is ready. / 若 FreeType 準備就緒傳回 true。</returns>
    auto EnsureInitialized() -> bool {
        if (ftLibrary) {
            return true;
        }
        if (!hFtLib) {
            hFtLib = dlopen("libfreetype.so.6", RTLD_LAZY | RTLD_LOCAL);
            if (!hFtLib) {
                hFtLib = dlopen("libfreetype.so", RTLD_LAZY | RTLD_LOCAL);
            }
            if (!hFtLib) {
                return false;
            }

            fnInit = reinterpret_cast<FT_Init_FreeType_Fn>(dlsym(hFtLib, "FT_Init_FreeType"));
            fnDone = reinterpret_cast<FT_Done_FreeType_Fn>(dlsym(hFtLib, "FT_Done_FreeType"));
            fnNewFace = reinterpret_cast<FT_New_Face_Fn>(dlsym(hFtLib, "FT_New_Face"));
            fnDoneFace = reinterpret_cast<FT_Done_Face_Fn>(dlsym(hFtLib, "FT_Done_Face"));
            fnSetPixelSizes = reinterpret_cast<FT_Set_Pixel_Sizes_Fn>(dlsym(hFtLib, "FT_Set_Pixel_Sizes"));
            fnGetCharIndex = reinterpret_cast<FT_Get_Char_Index_Fn>(dlsym(hFtLib, "FT_Get_Char_Index"));
            fnLoadGlyph = reinterpret_cast<FT_Load_Glyph_Fn>(dlsym(hFtLib, "FT_Load_Glyph"));

            if (!fnInit || !fnNewFace || !fnSetPixelSizes || !fnGetCharIndex || !fnLoadGlyph) {
                dlclose(hFtLib);
                hFtLib = nullptr;
                return false;
            }
        }

        if (fnInit(&ftLibrary) != 0 || !ftLibrary) {
            return false;
        }

        defaultChinesePath = text::FontManager::Get().ResolveFontFilePath();
        if (!defaultChinesePath.empty()) {
            void* face = nullptr;
            if (fnNewFace(ftLibrary, defaultChinesePath.c_str(), 0, &face) == 0 && face) {
                defaultChineseFace = face;
                loadedFaces[defaultChinesePath] = face;
            }
        }

        return true;
    }

    /// <summary>
    /// Retrieves a cached FT_Face for the specified font file path or loads it on demand.
    /// 依字型路徑取得快取的 FT_Face，若無快取則按需載入。
    /// </summary>
    /// <param name="fontPath">Font file path. / 字型檔案路徑。</param>
    /// <returns>FT_Face handle or defaultChineseFace fallback. / FT_Face 控制代碼或預設備援字型。</returns>
    auto GetOrLoadFace(const std::string& fontPath) -> void* {
        if (!EnsureInitialized() || fontPath.empty()) {
            return defaultChineseFace;
        }
        const auto it = loadedFaces.find(fontPath);
        if (it != loadedFaces.end()) {
            return it->second;
        }

        void* face = nullptr;
        if (fnNewFace(ftLibrary, fontPath.c_str(), 0, &face) == 0 && face) {
            loadedFaces[fontPath] = face;
            return face;
        }
        return defaultChineseFace;
    }

    /// <summary>
    /// Releases all cached FreeType faces, library instance, and shared library handle.
    /// 釋放所有快取的 FreeType 字型、函式庫實例與動態函式庫控制代碼。
    /// </summary>
    ~FreeTypeRasterResources() {
        if (fnDoneFace) {
            for (auto& pair : loadedFaces) {
                if (pair.second) {
                    fnDoneFace(pair.second);
                }
            }
            loadedFaces.clear();
        }
        if (fnDone && ftLibrary) {
            fnDone(ftLibrary);
            ftLibrary = nullptr;
        }
        if (hFtLib) {
            dlclose(hFtLib);
            hFtLib = nullptr;
        }
    }
};

/// <summary>
/// Returns the singleton FreeType rasterization resource container.
/// 取得單例 FreeType 光柵化資源容器。
/// </summary>
/// <returns>Reference to FreeTypeRasterResources. / FreeTypeRasterResources 參考。</returns>
static auto GetFreeTypeResources() -> FreeTypeRasterResources& {
    static FreeTypeRasterResources instance;
    return instance;
}
#endif

} // anonymous namespace

namespace {

thread_local bool s_forceFallbackTextRender = false;

} // anonymous namespace

namespace detail {

auto ShouldForceFallbackTextRender() noexcept -> bool {
    return s_forceFallbackTextRender;
}

ScopedForceFallbackTextRender::ScopedForceFallbackTextRender(const bool enable) noexcept
    : m_previous(s_forceFallbackTextRender) {
    s_forceFallbackTextRender = enable;
}

ScopedForceFallbackTextRender::~ScopedForceFallbackTextRender() noexcept {
    s_forceFallbackTextRender = m_previous;
}

} // namespace detail

auto SoftwareRenderTarget::DrawText(
    const compat::string_view text,
    const core::Point origin,
    const compat::string_view family,
    const float size,
    [[maybe_unused]] const std::uint16_t weight,
    [[maybe_unused]] const std::uint8_t style,
    const core::Color color,
    const core::Rect& clipRect
) -> void {
    if (text.empty() || m_width == 0 || m_height == 0 || color.a == 0) {
        return;
    }

    std::int32_t clipLeft   = 0;
    std::int32_t clipTop    = 0;
    std::int32_t clipRight  = static_cast<std::int32_t>(m_width);
    std::int32_t clipBottom = static_cast<std::int32_t>(m_height);

    if (!clipRect.IsEmpty()) {
        clipLeft   = (std::max)(clipLeft, static_cast<std::int32_t>(std::floor(clipRect.Left())));
        clipTop    = (std::max)(clipTop, static_cast<std::int32_t>(std::floor(clipRect.Top())));
        clipRight  = (std::min)(clipRight, static_cast<std::int32_t>(std::ceil(clipRect.Right())));
        clipBottom = (std::min)(clipBottom, static_cast<std::int32_t>(std::ceil(clipRect.Bottom())));
    }

    if (clipLeft >= clipRight || clipTop >= clipBottom) {
        return;
    }

#ifdef _WIN32
    if (!detail::ShouldForceFallbackTextRender()) {
    const std::int32_t wideLen = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<std::int32_t>(text.size()), nullptr, 0);
    if (wideLen > 0) {
        std::vector<wchar_t> wideText(static_cast<std::size_t>(wideLen));
        MultiByteToWideChar(
            CP_UTF8, 0, text.data(), static_cast<std::int32_t>(text.size()), wideText.data(), wideLen);

        std::vector<wchar_t> wideFamily(family.size() + 1, 0);
        MultiByteToWideChar(
            CP_UTF8, 0, family.data(), static_cast<std::int32_t>(family.size()),
            wideFamily.data(), static_cast<std::int32_t>(family.size()));

        const HDC memDC = CreateCompatibleDC(nullptr);
        if (memDC) {
            const float dpi = (m_dpiScale > 0.0f) ? m_dpiScale : 1.0f;
            const std::int32_t fontH = static_cast<std::int32_t>(std::round(size * dpi));
            const HFONT hFont = CreateFontW(
                fontH, 0, 0, 0,
                weight,
                (style == 2) ? TRUE : FALSE,
                FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                wideFamily.data()
            );
            const HGDIOBJ oldFont = SelectObject(memDC, hFont);

            SIZE textSize = {};
            GetTextExtentPoint32W(memDC, wideText.data(), wideLen, &textSize);

            const std::int32_t textW = textSize.cx;
            const std::int32_t textH = textSize.cy;
            if (textW > 0 && textH > 0) {
                const std::int32_t dstX0 = static_cast<std::int32_t>(origin.x * dpi);
                const std::int32_t dstY0 = static_cast<std::int32_t>(origin.y * dpi);

                // Fast bounding-box culling before DIB allocation
                // 快速外包圍邊界剔除 (配置 DIB 前預先過濾)
                if (dstX0 >= clipRight || dstX0 + textW <= clipLeft ||
                    dstY0 >= clipBottom || dstY0 + textH <= clipTop) {
                    SelectObject(memDC, oldFont);
                    DeleteObject(hFont);
                    DeleteDC(memDC);
                    return;
                }

                BITMAPINFO bmi = {};
                bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = textW;
                bmi.bmiHeader.biHeight = -textH;
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 32;
                bmi.bmiHeader.biCompression = BI_RGB;

                void* bits = nullptr;
                const HBITMAP hbm = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
                if (hbm) {
                    if (bits) {
                        const HGDIOBJ oldBm = SelectObject(memDC, hbm);

                        RECT rc = { 0, 0, textW, textH };
                        ::FillRect(memDC, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
                        SetBkMode(memDC, TRANSPARENT);
                        SetTextColor(memDC, RGB(255, 255, 255));
                        TextOutW(memDC, 0, 0, wideText.data(), wideLen);

                        const auto* const mask = static_cast<const std::uint32_t*>(bits);
                        const float srcAlphaNorm = static_cast<float>(color.a) / 255.0f;

                        const std::int32_t yStart = (std::max)(std::int32_t{0}, clipTop - dstY0);
                        const std::int32_t yEnd   = (std::min)(textH, clipBottom - dstY0);
                        const std::int32_t xStart = (std::max)(std::int32_t{0}, clipLeft - dstX0);
                        const std::int32_t xEnd   = (std::min)(textW, clipRight - dstX0);

                        for (std::int32_t y = yStart; y < yEnd; ++y) {
                            const std::int32_t dstY = dstY0 + y;
                            for (std::int32_t x = xStart; x < xEnd; ++x) {
                                const std::int32_t dstX = dstX0 + x;

                                const std::uint32_t maskVal = mask[static_cast<std::size_t>(y) * static_cast<std::size_t>(textW) + static_cast<std::size_t>(x)] & 0xFFU;
                                if (maskVal == 0) {
                                    continue;
                                }

                                const float alpha = (static_cast<float>(maskVal) / 255.0f) * srcAlphaNorm;
                                if (alpha <= 0.0f) {
                                    continue;
                                }

                                const std::size_t dstIdx = static_cast<std::size_t>(dstY) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(dstX);
                                BlendPixel(m_pixels[dstIdx], color, alpha);
                            }
                        }

                        SelectObject(memDC, oldBm);
                    }

                    DeleteObject(hbm);
                    SelectObject(memDC, oldFont);
                    DeleteObject(hFont);
                    DeleteDC(memDC);
                    return;
                }
            }
            SelectObject(memDC, oldFont);
            DeleteObject(hFont);
            DeleteDC(memDC);
        }
    }
    }
#endif

    // Cross-platform pure C++ bitmap font rasterization fallback (zero OS dependencies)
    // 純 C++ 跨平台點陣字型光柵化備援 (零作業系統依賴)
    const auto metrics = text::FallbackFontHelper::ComputeMetrics(size);
    const std::int32_t scale = metrics.scale;
    const std::int32_t cellW = static_cast<std::int32_t>(metrics.charWidth);
    const std::int32_t cellH = static_cast<std::int32_t>(metrics.charHeight);
    std::int32_t curX = static_cast<std::int32_t>(origin.x);
    std::int32_t curY = static_cast<std::int32_t>(origin.y);
    const float srcAlphaNorm = static_cast<float>(color.a) / 255.0f;

#ifndef _WIN32
    auto& ftRes = GetFreeTypeResources();
    const bool hasFt = ftRes.EnsureInitialized();
    void* activeFace = nullptr;
    if (hasFt) {
        const std::string fontPath = text::FontManager::Get().ResolveFontFilePath(family);
        activeFace = ftRes.GetOrLoadFace(fontPath);
        if (!activeFace) {
            activeFace = ftRes.defaultChineseFace;
        }
    }
#endif

    const char* ptr = text.data();
    std::size_t remaining = text.size();

    while (remaining > 0) {
        if (*ptr == '\n') {
            curX = static_cast<std::int32_t>(origin.x);
            curY += static_cast<std::int32_t>(metrics.lineHeight);
            ++ptr;
            --remaining;
            continue;
        }

        std::size_t consumed = 0;
        const std::uint32_t cp = text::FallbackFontHelper::DecodeUtf8(ptr, remaining, consumed);
        const bool fullwidth = text::FallbackFontHelper::IsFullwidth(cp);
        const std::int32_t glyphAdvance = fullwidth ? (cellW * 2) : cellW;

#ifndef _WIN32
        bool glyphRendered = false;
        if (hasFt && (activeFace || ftRes.defaultChineseFace)) {
            void* targetFace = activeFace;
            std::uint32_t glyphIdx = 0;
            if (targetFace && ftRes.fnGetCharIndex) {
                glyphIdx = ftRes.fnGetCharIndex(targetFace, cp);
            }
            if (glyphIdx == 0 && ftRes.defaultChineseFace && ftRes.defaultChineseFace != targetFace) {
                targetFace = ftRes.defaultChineseFace;
                glyphIdx = ftRes.fnGetCharIndex(targetFace, cp);
            }

            if (glyphIdx > 0) {
                std::uint32_t pxSize = static_cast<std::uint32_t>(std::round(size));
                if (pxSize == 0) {
                    pxSize = 14;
                }
                ftRes.fnSetPixelSizes(targetFace, 0, pxSize);

                // FT_LOAD_RENDER = 4
                if (ftRes.fnLoadGlyph(targetFace, glyphIdx, 4) == 0) {
                    const auto* const f = static_cast<const FT_Face_Raw*>(targetFace);
                    const FT_GlyphSlot_Raw* const slot = f->glyph;
                    if (slot) {
                        const std::int32_t baselineY = curY + static_cast<std::int32_t>(metrics.baseline);
                        const std::int32_t startX = curX + slot->bitmap_left;
                        const std::int32_t startY = baselineY - slot->bitmap_top;
                        const std::uint8_t* const buf = slot->bitmap.buffer;
                        const std::uint32_t rows = slot->bitmap.rows;
                        const std::uint32_t cols = slot->bitmap.width;
                        const std::int32_t pitch = slot->bitmap.pitch;
                        const std::uint8_t mode = slot->bitmap.pixel_mode;

                        if (buf && rows > 0 && cols > 0) {
                            for (std::uint32_t r = 0; r < rows; ++r) {
                                const std::int32_t py = startY + static_cast<std::int32_t>(r);
                                if (py < clipTop || py >= clipBottom) {
                                    continue;
                                }

                                for (std::uint32_t c = 0; c < cols; ++c) {
                                    const std::int32_t px = startX + static_cast<std::int32_t>(c);
                                    if (px < clipLeft || px >= clipRight) {
                                        continue;
                                    }

                                    std::uint8_t maskVal = 0;
                                    if (mode == 2) {
                                        maskVal = buf[static_cast<std::ptrdiff_t>(r) * static_cast<std::ptrdiff_t>(pitch) + static_cast<std::ptrdiff_t>(c)];
                                    } else if (mode == 1) {
                                        const std::uint8_t byteVal = buf[static_cast<std::ptrdiff_t>(r) * static_cast<std::ptrdiff_t>(pitch) + static_cast<std::ptrdiff_t>(c / 8U)];
                                        maskVal = (byteVal & (0x80U >> (c % 8U))) ? 255 : 0;
                                    }

                                    if (maskVal == 0) {
                                        continue;
                                    }
                                    const float alpha = (static_cast<float>(maskVal) / 255.0f) * srcAlphaNorm;
                                    if (alpha <= 0.0f) {
                                        continue;
                                    }

                                    const std::size_t dstIdx = static_cast<std::size_t>(py) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(px);
                                    BlendPixel(m_pixels[dstIdx], color, alpha);
                                }
                            }
                        }

                        glyphRendered = true;
                        const std::int32_t adv = static_cast<std::int32_t>(slot->advance_x >> 6);
                        curX += (adv > 0 ? adv : glyphAdvance);
                    }
                }
            }
        }

        if (!glyphRendered)
#endif
        {
            if (cp >= 32 && cp <= 126) {
                const std::uint8_t uc = static_cast<std::uint8_t>(cp);
                const std::uint8_t* const glyphBits = s_font8x8[uc - 32];

                for (std::int32_t r = 0; r < 8; ++r) {
                    const std::uint8_t rowBits = glyphBits[r];
                    for (std::int32_t col = 0; col < 8; ++col) {
                        if (rowBits & (0x80U >> col)) {
                            for (std::int32_t dy = 0; dy < scale; ++dy) {
                                const std::int32_t py = curY + r * scale + dy;
                                if (py < clipTop || py >= clipBottom) {
                                    continue;
                                }
                                for (std::int32_t dx = 0; dx < scale; ++dx) {
                                    const std::int32_t px = curX + col * scale + dx;
                                    if (px < clipLeft || px >= clipRight) {
                                        continue;
                                    }

                                    const std::size_t dstIdx = static_cast<std::size_t>(py) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(px);
                                    BlendPixel(m_pixels[dstIdx], color, srcAlphaNorm);
                                }
                            }
                        }
                    }
                }
            } else if (fullwidth) {
                // Fallback bounding box for CJK or fullwidth characters (glyphAdvance x cellH)
                // CJK 或全形字元備援方框 (glyphAdvance x cellH)
                const std::int32_t boxW = glyphAdvance - 2;
                const std::int32_t boxH = cellH - 2;
                for (std::int32_t by = 0; by < boxH; ++by) {
                    const std::int32_t py = curY + 1 + by;
                    if (py < clipTop || py >= clipBottom) {
                        continue;
                    }
                    for (std::int32_t bx = 0; bx < boxW; ++bx) {
                        if (by == 0 || by == boxH - 1 || bx == 0 || bx == boxW - 1) {
                            const std::int32_t px = curX + 1 + bx;
                            if (px < clipLeft || px >= clipRight) {
                                continue;
                            }

                            const std::size_t dstIdx = static_cast<std::size_t>(py) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(px);
                            BlendPixel(m_pixels[dstIdx], color, srcAlphaNorm);
                        }
                    }
                }
            }
            curX += glyphAdvance;
        }

        ptr += consumed;
        remaining -= consumed;
    }
}

auto SoftwareRenderTarget::DrawTextLayout(
    void* const nativeLayoutHandle,
    const core::Point origin,
    const core::Color color,
    const core::Rect& clipRect
) -> void {
    if (!nativeLayoutHandle || m_width == 0 || m_height == 0 || color.a == 0) {
        return;
    }

    std::int32_t clipLeft   = 0;
    std::int32_t clipTop    = 0;
    std::int32_t clipRight  = static_cast<std::int32_t>(m_width);
    std::int32_t clipBottom = static_cast<std::int32_t>(m_height);

    if (!clipRect.IsEmpty()) {
        clipLeft   = (std::max)(clipLeft, static_cast<std::int32_t>(std::floor(clipRect.Left())));
        clipTop    = (std::max)(clipTop, static_cast<std::int32_t>(std::floor(clipRect.Top())));
        clipRight  = (std::min)(clipRight, static_cast<std::int32_t>(std::ceil(clipRect.Right())));
        clipBottom = (std::min)(clipBottom, static_cast<std::int32_t>(std::ceil(clipRect.Bottom())));
    }

    if (clipLeft >= clipRight || clipTop >= clipBottom) {
        return;
    }

#ifdef _WIN32
    if (!detail::ShouldForceFallbackTextRender()) {
    auto& dwriteRes = GetDWriteResources();
    if (dwriteRes.EnsureInitialized()) {
        auto* const pLayout = static_cast<IDWriteTextLayout*>(nativeLayoutHandle);

        DWRITE_TEXT_METRICS tm = {};
        HRESULT hr = pLayout->GetMetrics(&tm);
        if (SUCCEEDED(hr)) {
            DWRITE_OVERHANG_METRICS om = {};
            pLayout->GetOverhangMetrics(&om);

            // Compensate negative overhang to prevent clipping of CJK top strokes, brackets, and descenders
            // 補償負向 Overhang，確保頂端（如漢字頂部筆畫）、左端（如括號【）與底端（下伸部 g, p, y, q）零像素截斷
            const float leftPad   = (std::max)(0.0f, -om.left) + 2.0f;
            const float topPad    = (std::max)(0.0f, -om.top) + 2.0f;
            const float rightPad  = (std::max)(0.0f, om.right) + 2.0f;
            const float bottomPad = (std::max)(0.0f, om.bottom) + 2.0f;

            const float layoutW = (std::max)(tm.layoutWidth > 8000.0f ? 0.0f : tm.layoutWidth, tm.width + (std::max)(0.0f, tm.left));
            const float layoutH = (std::max)(tm.layoutHeight > 8000.0f ? 0.0f : tm.layoutHeight, tm.height + (std::max)(0.0f, tm.top));

            const float dpi = (m_dpiScale > 0.0f) ? m_dpiScale : 1.0f;
            const float boundW = layoutW + leftPad + rightPad;
            const float boundH = layoutH + topPad + bottomPad;
            std::int32_t textW = static_cast<std::int32_t>(std::ceil(boundW * dpi));
            std::int32_t textH = static_cast<std::int32_t>(std::ceil(boundH * dpi));
            if (textW > 0 && textH > 0) {
                const std::int32_t dstX0 = static_cast<std::int32_t>(origin.x * dpi - leftPad * dpi);
                const std::int32_t dstY0 = static_cast<std::int32_t>(origin.y * dpi - topPad * dpi);

                // Fast bounding-box culling
                // 快速外包圍邊界剔除
                if (dstX0 >= clipRight || dstX0 + textW <= clipLeft ||
                    dstY0 >= clipBottom || dstY0 + textH <= clipTop) {
                    return;
                }

                // Clamp maximum bitmap size to guard against excessive memory allocation
                // 限制最大點陣尺寸防止記憶體溢出
                textW = (std::min)(textW, std::int32_t{4096});
                textH = (std::min)(textH, std::int32_t{4096});

                IDWriteBitmapRenderTarget* pBitmapTarget = nullptr;
                hr = dwriteRes.pGdiInterop->CreateBitmapRenderTarget(nullptr, textW, textH, &pBitmapTarget);
                if (SUCCEEDED(hr) && pBitmapTarget) {
                    pBitmapTarget->SetPixelsPerDip(dpi);

                    const HDC memDC = pBitmapTarget->GetMemoryDC();
                    RECT rc = { 0, 0, textW, textH };
                    ::FillRect(memDC, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));

                    DWriteLayoutRenderer renderer(pBitmapTarget, dwriteRes.pRenderingParams, RGB(255, 255, 255), dpi);
                    hr = pLayout->Draw(nullptr, &renderer, leftPad, topPad);

                    if (SUCCEEDED(hr)) {
                        const HGDIOBJ hbm = GetCurrentObject(memDC, OBJ_BITMAP);
                        DIBSECTION ds = {};
                        if (GetObject(hbm, sizeof(ds), &ds) == sizeof(ds) && ds.dsBm.bmBits) {
                            const auto* const mask = static_cast<const std::uint32_t*>(ds.dsBm.bmBits);
                            const float srcAlphaNorm = static_cast<float>(color.a) / 255.0f;

                            const std::int32_t yStart = (std::max)(std::int32_t{0}, clipTop - dstY0);
                            const std::int32_t yEnd   = (std::min)(textH, clipBottom - dstY0);
                            const std::int32_t xStart = (std::max)(std::int32_t{0}, clipLeft - dstX0);
                            const std::int32_t xEnd   = (std::min)(textW, clipRight - dstX0);

                            for (std::int32_t y = yStart; y < yEnd; ++y) {
                                const std::int32_t dstY = dstY0 + y;
                                for (std::int32_t x = xStart; x < xEnd; ++x) {
                                    const std::int32_t dstX = dstX0 + x;

                                    const std::uint32_t pixel = mask[static_cast<std::size_t>(y) * static_cast<std::size_t>(textW) + static_cast<std::size_t>(x)];
                                    const std::uint8_t r = static_cast<std::uint8_t>((pixel >> 16) & 0xFFU);
                                    const std::uint8_t g = static_cast<std::uint8_t>((pixel >> 8) & 0xFFU);
                                    const std::uint8_t b = static_cast<std::uint8_t>(pixel & 0xFFU);
                                    const std::uint8_t maskVal = static_cast<std::uint8_t>(
                                        (static_cast<std::uint32_t>(r) + static_cast<std::uint32_t>(g) * 2U + static_cast<std::uint32_t>(b)) / 4U);
                                    if (maskVal == 0) {
                                        continue;
                                    }

                                    const float alpha = (static_cast<float>(maskVal) / 255.0f) * srcAlphaNorm;
                                    if (alpha <= 0.0f) {
                                        continue;
                                    }

                                    const std::size_t dstIdx = static_cast<std::size_t>(dstY) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(dstX);
                                    BlendPixel(m_pixels[dstIdx], color, alpha);
                                }
                            }
                        }
                    }

                    pBitmapTarget->Release();
                    return;
                }
            }
        }
    }
    }
#endif

    // Cross-platform TextLayout fallback rendering via pure C++ TextLayout::Impl line list
    // 跨平台文字排版備援渲染：走純 C++ TextLayout::Impl 行列表
    const auto* const layoutImpl = static_cast<const text::TextLayout::Impl*>(nativeLayoutHandle);
    if (layoutImpl) {
        const auto metrics = text::FallbackFontHelper::ComputeMetrics(layoutImpl->font.GetSize());
        for (const auto& line : layoutImpl->lines) {
            if (line.startIndex < layoutImpl->text.size()) {
                const std::size_t len = (std::min)(line.length, layoutImpl->text.size() - line.startIndex);
                const compat::string_view lineStr(layoutImpl->text.data() + line.startIndex, len);
                float yOffset = 0.0f;
                if (line.bounds.height > metrics.charHeight) {
                    yOffset = (line.bounds.height - metrics.charHeight) * 0.5f;
                }
                const core::Point linePt(origin.x + line.bounds.x, origin.y + line.bounds.y + yOffset);
                DrawText(
                    lineStr,
                    linePt,
                    layoutImpl->font.GetFamily(),
                    layoutImpl->font.GetSize(),
                    static_cast<std::uint16_t>(layoutImpl->font.GetWeight()),
                    static_cast<std::uint8_t>(layoutImpl->font.GetStyle()),
                    color,
                    clipRect
                );
            }
        }
    }
}

auto SoftwareRenderContext::Init(void* const nativeWindowHandle, const std::uint32_t width, const std::uint32_t height) -> bool {
    m_nativeWindowHandle = nativeWindowHandle;
    m_width = width;
    m_height = height;

#ifdef _WIN32
    m_hwnd = static_cast<HWND>(nativeWindowHandle);
    m_hdc = GetDC(m_hwnd);

    ZeroMemory(&m_bmi, sizeof(BITMAPINFO));
    m_bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    m_bmi.bmiHeader.biWidth = static_cast<LONG>(width);
    // Negative biHeight denotes a top-down DIB starting at the top scanline
    // biHeight 為負值表示由上往下 (Top-Down DIB)，第一行為螢幕頂部
    m_bmi.bmiHeader.biHeight = -static_cast<LONG>(height);
    m_bmi.bmiHeader.biPlanes = 1;
    m_bmi.bmiHeader.biBitCount = 32;
    m_bmi.bmiHeader.biCompression = BI_RGB;
#endif

    m_target.Resize(width, height);
    return true;
}

auto SoftwareRenderContext::Resize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (m_width == width && m_height == height) {
        return;
    }
    m_width = width;
    m_height = height;

#ifdef _WIN32
    m_bmi.bmiHeader.biWidth = static_cast<LONG>(width);
    m_bmi.bmiHeader.biHeight = -static_cast<LONG>(height);
#endif

    m_target.Resize(width, height);
}

auto SoftwareRenderContext::BeginFrame() -> IRenderTarget* {
    return &m_target;
}

auto SoftwareRenderContext::EndFrame() -> void {
#ifdef _WIN32
    if (!m_hwnd || !m_hdc || m_width == 0 || m_height == 0) {
        return;
    }

    // Blit software framebuffer pixels directly to Windows DC
    // 將軟體記憶體像素直接傳送至 Windows DC
    SetDIBitsToDevice(
        m_hdc,
        0, 0,
        m_width, m_height,
        0, 0,
        0, m_height,
        m_target.GetPixelBuffer(),
        &m_bmi,
        DIB_RGB_COLORS
    );
#endif
}

auto SoftwareRenderContext::Destroy() -> void {
#ifdef _WIN32
    if (m_hwnd && m_hdc) {
        ReleaseDC(m_hwnd, m_hdc);
        m_hdc = nullptr;
    }
    m_hwnd = nullptr;
#endif
    m_width = 0;
    m_height = 0;
}

} // namespace rendering
} // namespace cppui
