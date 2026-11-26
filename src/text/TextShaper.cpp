// filepath: src/text/TextShaper.cpp
/**
 * @file TextShaper.cpp
 * @brief Implements complex text shaping, glyph mapping, and advance calculations
 *        using DirectWrite on Windows and a fallback monospaced shaper cross-platform.
 *        實作複雜文字塑形、字形映射與推進寬度計算，於 Windows 使用 DirectWrite 並提供跨平台備援塑形。
 */

#include "ui/text/TextShaper.hpp"
#include "FallbackFontMetrics.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#ifdef _WIN32
#include "DirectWriteTextEngine.hpp"
#endif

#ifdef _WIN32

// Suppress -Wlanguage-extension-token for DirectWrite interfaces lacking exported IID_* symbols in dwrite.lib.
// 針對 dwrite.lib 未匯出 IID_* 符號之 DirectWrite 介面，於 Clang 下以 __extension__ 抑制擴充語法警告。
#if defined(__clang__)
#  define CPPUI_UUIDOF(T) __extension__ __uuidof(T)
#else
#  define CPPUI_UUIDOF(T) __uuidof(T)
#endif

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmicrosoft-exception-spec"
#endif

namespace {

/// <summary>
/// Custom DirectWrite text renderer callback capturing shaped glyph runs without rasterization.
/// 自訂 DirectWrite 文字渲染回呼器，用於攔截並擷取塑形後的字形切片而不進行光柵化。
/// </summary>
class ShapingCaptureRenderer final : public IDWriteTextRenderer {
public:
    /// <summary>
    /// Constructs a shaping capture renderer bound to an output run vector.
    /// 建構綁定至輸出切片向量之塑形擷取渲染器。
    /// </summary>
    /// <param name="font">Font descriptor for emitted runs. / 用於輸出切片之字型描述項。</param>
    /// <param name="outRuns">Destination vector receiving shaped runs. / 接收塑形切片之目標向量。</param>
    ShapingCaptureRenderer(
        const cppui::text::FontDescriptor& font,
        std::vector<cppui::text::ShapedRun>& outRuns
    )
        : m_font(font)
        , m_runs(outRuns) {}

    // IUnknown methods / IUnknown 介面實作
    auto STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) -> HRESULT override {
        if (ppvObject == nullptr) {
            return E_POINTER;
        }
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlanguage-extension-token"
#endif
        if (riid == IID_IUnknown ||
            riid == CPPUI_UUIDOF(IDWritePixelSnapping) ||
            riid == CPPUI_UUIDOF(IDWriteTextRenderer)) {
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
            *ppvObject = this;
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    auto STDMETHODCALLTYPE AddRef() -> ULONG override {
        return 1;
    }

    auto STDMETHODCALLTYPE Release() -> ULONG override {
        return 1;
    }

    // IDWritePixelSnapping methods / IDWritePixelSnapping 介面實作
    auto STDMETHODCALLTYPE IsPixelSnappingDisabled(
        [[maybe_unused]] void* clientDrawingContext,
        BOOL* isDisabled
    ) -> HRESULT override {
        if (isDisabled == nullptr) {
            return E_POINTER;
        }
        *isDisabled = FALSE;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetCurrentTransform(
        [[maybe_unused]] void* clientDrawingContext,
        DWRITE_MATRIX* transform
    ) -> HRESULT override {
        if (transform == nullptr) {
            return E_POINTER;
        }
        transform->m11 = 1.0f;
        transform->m12 = 0.0f;
        transform->m21 = 0.0f;
        transform->m22 = 1.0f;
        transform->dx  = 0.0f;
        transform->dy  = 0.0f;
        return S_OK;
    }

    auto STDMETHODCALLTYPE GetPixelsPerDip(
        [[maybe_unused]] void* clientDrawingContext,
        FLOAT* pixelsPerDip
    ) -> HRESULT override {
        if (pixelsPerDip == nullptr) {
            return E_POINTER;
        }
        *pixelsPerDip = 1.0f;
        return S_OK;
    }

    // IDWriteTextRenderer methods / IDWriteTextRenderer 介面實作
    auto STDMETHODCALLTYPE DrawGlyphRun(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT baselineOriginX,
        [[maybe_unused]] FLOAT baselineOriginY,
        [[maybe_unused]] DWRITE_MEASURING_MODE measuringMode,
        const DWRITE_GLYPH_RUN* glyphRun,
        const DWRITE_GLYPH_RUN_DESCRIPTION* glyphRunDesc,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) -> HRESULT override {
        if (glyphRun == nullptr || glyphRun->glyphCount == 0) {
            return S_OK;
        }

        std::vector<cppui::text::ShapedGlyph> glyphs;
        glyphs.reserve(glyphRun->glyphCount);

        float totalWidth = 0.0f;
        const bool isRtl = (glyphRun->bidiLevel % 2U) != 0U;

        for (UINT32 i = 0; i < glyphRun->glyphCount; ++i) {
            cppui::text::ShapedGlyph glyph;
            glyph.glyphId  = glyphRun->glyphIndices[i];
            glyph.xAdvance = (glyphRun->glyphAdvances != nullptr) ? glyphRun->glyphAdvances[i] : 0.0f;
            glyph.yAdvance = 0.0f;
            if (glyphRun->glyphOffsets != nullptr) {
                glyph.xOffset = glyphRun->glyphOffsets[i].advanceOffset;
                glyph.yOffset = glyphRun->glyphOffsets[i].ascenderOffset;
            } else {
                glyph.xOffset = 0.0f;
                glyph.yOffset = 0.0f;
            }
            glyph.clusterIndex = (glyphRunDesc != nullptr && glyphRunDesc->clusterMap != nullptr)
                ? static_cast<std::uint32_t>(glyphRunDesc->clusterMap[i])
                : static_cast<std::uint32_t>(i);
            totalWidth += glyph.xAdvance;
            glyphs.push_back(glyph);
        }

        m_runs.emplace_back(m_font, isRtl, totalWidth, std::move(glyphs));
        return S_OK;
    }

    auto STDMETHODCALLTYPE DrawUnderline(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT baselineOriginX,
        [[maybe_unused]] FLOAT baselineOriginY,
        [[maybe_unused]] const DWRITE_UNDERLINE* underline,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) -> HRESULT override {
        return S_OK;
    }

    auto STDMETHODCALLTYPE DrawStrikethrough(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT baselineOriginX,
        [[maybe_unused]] FLOAT baselineOriginY,
        [[maybe_unused]] const DWRITE_STRIKETHROUGH* strikethrough,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) -> HRESULT override {
        return S_OK;
    }

    auto STDMETHODCALLTYPE DrawInlineObject(
        [[maybe_unused]] void* clientDrawingContext,
        [[maybe_unused]] FLOAT originX,
        [[maybe_unused]] FLOAT originY,
        [[maybe_unused]] IDWriteInlineObject* inlineObject,
        [[maybe_unused]] BOOL isSideways,
        [[maybe_unused]] BOOL isRightToLeft,
        [[maybe_unused]] IUnknown* clientDrawingEffect
    ) -> HRESULT override {
        return S_OK;
    }

private:
    cppui::text::FontDescriptor          m_font; // Font descriptor / 字型描述符
    std::vector<cppui::text::ShapedRun>& m_runs; // Output shaped runs / 輸出塑形切片清單
};

} // anonymous namespace

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#endif // _WIN32

namespace cppui {
namespace text {

/// <summary>
/// Private Pimpl implementation of TextShaper.
/// TextShaper 之私有 Pimpl 實作結構。
/// </summary>
struct TextShaper::Impl {
    /// <summary>
    /// Shapes UTF-8 text into geometric glyph runs.
    /// 將 UTF-8 文字塑形為帶有幾何度量資訊之字形切片。
    /// </summary>
    /// <param name="text">UTF-8 input string view. / UTF-8 輸入字串視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <returns>Vector of ShapedRun objects. / ShapedRun 切片向量。</returns>
    COMPAT_NODISCARD auto Shape(
        const compat::string_view text,
        const FontDescriptor& font
    ) const -> std::vector<ShapedRun> {
        std::vector<ShapedRun> runs;
        if (text.empty()) {
            return runs;
        }

#ifdef _WIN32
        IDWriteTextLayout* const pLayout = DirectWriteTextEngine::Get().CreateNativeTextLayout(
            text, font, 100000.0f, 100000.0f,
            TextAlignment::Left, TextWrapping::NoWrap, TextTrimming::None
        );

        if (pLayout != nullptr) {
            ShapingCaptureRenderer renderer(font, runs);
            pLayout->Draw(nullptr, &renderer, 0.0f, 0.0f);
            pLayout->Release();
        }
#else
        // Fallback simple shaping assigning monospace advances aligned with FallbackFontHelper
        // 備援簡單 Shaping (每個字元分配基本等寬 advance，與 FallbackFontHelper 絕對對齊)
        const auto metrics = FallbackFontHelper::ComputeMetrics(font.GetSize());
        std::vector<ShapedGlyph> glyphs;
        float totalAdvance = 0.0f;
        std::size_t pos = 0;

        while (pos < text.size()) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                text.data() + pos, text.size() - pos, bytes);
            if (bytes == 0) {
                break;
            }
            const float adv = FallbackFontHelper::ComputeCharAdvance(cp, metrics);
            ShapedGlyph glyph;
            glyph.glyphId      = static_cast<std::uint16_t>(cp < 0xFFFFU ? cp : '?');
            glyph.xAdvance     = adv;
            glyph.clusterIndex = static_cast<std::uint32_t>(pos);
            glyphs.push_back(glyph);
            totalAdvance += adv;
            pos += bytes;
        }
        runs.emplace_back(font, false, totalAdvance, std::move(glyphs));
#endif
        return runs;
    }
};

TextShaper::TextShaper() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
TextShaper::~TextShaper() = default;

auto TextShaper::Shape(
    const compat::string_view text,
    const FontDescriptor& font
) const -> std::vector<ShapedRun> {
    if (m_impl) {
        return m_impl->Shape(text, font);
    }
    return {};
}

} // namespace text
} // namespace cppui
