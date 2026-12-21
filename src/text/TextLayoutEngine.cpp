// filepath: src/text/TextLayoutEngine.cpp
/**
 * @file TextLayoutEngine.cpp
 * @brief Implements the high-level text layout formatting, line wrapping, alignment,
 *        and measurement engine with DirectWrite primary path and pure-C++ fallback.
 *        實作高階多行文字排版格式化、自動折行、對齊與測量引擎，支援 DirectWrite 主路徑與純 C++ 備援。
 */

#include "ui/text/TextLayoutEngine.hpp"
#include "FallbackFontMetrics.hpp"
#include "TextLayoutImpl.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// Local ASan suppression macro checking __clang__ first to avoid -Wignored-attributes on clang-cl/clang++.
// 局部 ASan 抑制巨集，優先檢查 __clang__ 以避免 clang-cl/clang++ 觸發 -Wignored-attributes 警告。
#if defined(__clang__)
#  if defined(__has_feature)
#    if __has_feature(address_sanitizer)
#      define CPPUI_NO_ASAN __attribute__((no_sanitize("address")))
#    else
#      define CPPUI_NO_ASAN
#    endif
#  elif defined(__SANITIZE_ADDRESS__)
#    define CPPUI_NO_ASAN __attribute__((no_sanitize("address")))
#  else
#    define CPPUI_NO_ASAN
#  endif
#elif defined(_MSC_VER) && defined(__SANITIZE_ADDRESS__)
#  define CPPUI_NO_ASAN __declspec(no_sanitize_address)
#else
#  define CPPUI_NO_ASAN
#endif

namespace cppui {
namespace text {

namespace {

thread_local bool s_forceFallbackTextLayout = false;

/// <summary>
/// Pure helper computing aligned horizontal X offset for a fallback text line.
/// 純函數輔助方法，計算備援排版文字行依對齊方式調整後之起始 X 座標。
/// </summary>
/// <param name="maxWidth">Maximum layout width constraint. / 最大排版寬度約束。</param>
/// <param name="lineWidth">Measured width of this line. / 此行文字實際寬度。</param>
/// <param name="alignment">Horizontal alignment mode. / 水平對齊方式。</param>
/// <returns>Aligned X coordinate. / 對齊後之起始 X 座標。</returns>
COMPAT_NODISCARD auto ComputeAlignedLineX(
    const float maxWidth,
    const float lineWidth,
    const TextAlignment alignment
) noexcept -> float {
    const float availW = (maxWidth > 0.0f && maxWidth < 1e8f) ? maxWidth : lineWidth;
    if (alignment == TextAlignment::Center && availW > lineWidth) {
        return (availW - lineWidth) * 0.5f;
    }
    if (alignment == TextAlignment::Right && availW > lineWidth) {
        return availW - lineWidth;
    }
    return 0.0f;
}

} // anonymous namespace

namespace detail {

auto ShouldForceFallbackTextLayout() noexcept -> bool {
    return s_forceFallbackTextLayout;
}

ScopedForceFallbackTextLayout::ScopedForceFallbackTextLayout(const bool enable) noexcept
    : m_previous(s_forceFallbackTextLayout) {
    s_forceFallbackTextLayout = enable;
}

ScopedForceFallbackTextLayout::~ScopedForceFallbackTextLayout() noexcept {
    s_forceFallbackTextLayout = m_previous;
}

} // namespace detail

/// <summary>
/// Private Pimpl implementation of TextLayoutEngine.
/// TextLayoutEngine 之私有 Pimpl 實作結構。
/// </summary>
struct TextLayoutEngine::Impl {
    /// <summary>
    /// Builds a multiline TextLayout via DirectWrite on Windows or the cross-platform fallback solver.
    /// 於 Windows 透過 DirectWrite 建立多行 TextLayout，或執行跨平台純 C++ 備援排版求解。
    /// </summary>
    /// <param name="text">UTF-8 input string view. / UTF-8 輸入字串視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="maxWidth">Maximum width constraint. / 最大寬度約束。</param>
    /// <param name="maxHeight">Maximum height constraint. / 最大高度約束。</param>
    /// <param name="alignment">Horizontal alignment mode. / 水平對齊方式。</param>
    /// <param name="wrapping">Wrapping policy. / 折行策略。</param>
    /// <param name="trimming">Trimming policy. / 修剪省略策略。</param>
    /// <returns>Constructed TextLayout instance. / 建立完成之 TextLayout 實例。</returns>
    COMPAT_NODISCARD CPPUI_NO_ASAN auto CreateLayout(
        const compat::string_view text,
        const FontDescriptor& font,
        const float maxWidth,
        [[maybe_unused]] const float maxHeight,
        const TextAlignment alignment,
        const TextWrapping wrapping,
        [[maybe_unused]] const TextTrimming trimming
    ) const -> TextLayout {
        auto layoutImpl = std::make_shared<TextLayout::Impl>();
        layoutImpl->text.assign(text.data(), text.size());
        layoutImpl->font = font;

#ifdef _WIN32
        if (!detail::ShouldForceFallbackTextLayout()) {
        IDWriteTextLayout* const nativeLayout = DirectWriteTextEngine::Get().CreateNativeTextLayout(
            text, font, maxWidth, maxHeight, alignment, wrapping, trimming
        );

        if (nativeLayout != nullptr) {
            layoutImpl->nativeLayout = nativeLayout;
            layoutImpl->wideText = DirectWriteTextEngine::Utf8ToUtf16(text);

            DWRITE_TEXT_METRICS tm{};
            if (SUCCEEDED(nativeLayout->GetMetrics(&tm))) {
                layoutImpl->size = core::Size(
                    std::ceil(tm.widthIncludingTrailingWhitespace),
                    std::ceil(tm.height)
                );
            }

            // Stack-allocated buffer for common layouts (<= 16 lines), expanding dynamically on ERROR_INSUFFICIENT_BUFFER
            // 針對常見排版 (<= 16 行) 使用堆疊緩衝區，若遭遇 ERROR_INSUFFICIENT_BUFFER 則動態擴展
            std::array<DWRITE_LINE_METRICS, 16> initialLines{};
            UINT32 actualLines = 0;
            const HRESULT hrLines = nativeLayout->GetLineMetrics(
                initialLines.data(),
                static_cast<UINT32>(initialLines.size()),
                &actualLines
            );
            std::vector<DWRITE_LINE_METRICS> dwriteLines;
            if (hrLines == static_cast<HRESULT>(0x8007007AL) && actualLines > initialLines.size()) {
                dwriteLines.resize(actualLines);
                nativeLayout->GetLineMetrics(dwriteLines.data(), actualLines, &actualLines);
            } else if (SUCCEEDED(hrLines) && actualLines > 0) {
                const std::size_t copyCount = (std::min)(
                    static_cast<std::size_t>(actualLines),
                    initialLines.size()
                );
                dwriteLines.assign(
                    initialLines.begin(),
                    initialLines.begin() + static_cast<std::ptrdiff_t>(copyCount)
                );
            }

            if (!dwriteLines.empty()) {
                float currentY = 0.0f;
                std::size_t charOffset = 0;
                for (const auto& dwLine : dwriteLines) {
                    const float normLineH = std::ceil(dwLine.height);
                    TextLine line;
                    line.startIndex = charOffset;
                    line.length     = dwLine.length;
                    line.bounds     = core::Rect(0.0f, currentY, 0.0f, normLineH);
                    line.baseline   = dwLine.baseline;
                    line.isWrapped  = (dwLine.isTrimmed != 0);
                    layoutImpl->lines.push_back(line);
                    currentY += normLineH;
                    charOffset += dwLine.length;
                }
            }
            return TextLayout(std::move(layoutImpl));
        }
        }
#endif

        // Cross-platform pure-C++ text layout and multiline wrapping fallback (aligned with FallbackFontHelper)
        // 跨平台純 C++ 文字排版與多行換行備援實作 (與 FallbackFontHelper 絕對對齊)
        const auto metrics = FallbackFontHelper::ComputeMetrics(font.GetSize());
        const float lineH = std::ceil(metrics.lineHeight);

        if (text.empty()) {
            layoutImpl->size = core::Size(0.0f, lineH);
            TextLine emptyLine;
            emptyLine.startIndex = 0;
            emptyLine.length     = 0;
            emptyLine.bounds     = core::Rect(0.0f, 0.0f, 0.0f, lineH);
            emptyLine.baseline   = metrics.baseline;
            emptyLine.isWrapped  = false;
            layoutImpl->lines.push_back(emptyLine);
            return TextLayout(std::move(layoutImpl));
        }

        // Helper lambda computing UTF-8 substring width / 計算 UTF-8 子字串寬度之輔助 lambda
        const auto calcSubstrWidth = [&](const std::size_t start, const std::size_t end) noexcept -> float {
            return TextLayout::Impl::MeasureWidthRange(text, start, end, metrics);
        };

        float maxObservedWidth = 0.0f;
        float currentY = 0.0f;
        std::size_t currentOffset = 0;

        // Split lines by newline delimiters and wrap against maxWidth
        // 依據換行符號及 maxWidth 分割行
        while (currentOffset < text.size()) {
            const std::size_t nextNewline = text.find('\n', currentOffset);
            const std::size_t segEnd = (nextNewline != compat::string_view::npos) ? nextNewline : text.size();

            const float segWidth = calcSubstrWidth(currentOffset, segEnd);

            // Check whether soft/character wrapping is needed / 判斷是否需要自動折行
            if (wrapping != TextWrapping::NoWrap && maxWidth > 0.0f && maxWidth < 1e8f && segWidth > maxWidth) {
                std::size_t subOffset = currentOffset;
                while (subOffset < segEnd) {
                    std::size_t chunkEnd = subOffset;
                    float currentChunkW = 0.0f;
                    while (chunkEnd < segEnd) {
                        std::size_t bytes = 0;
                        const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                            text.data() + chunkEnd, segEnd - chunkEnd, bytes);
                        const float charAdvance = FallbackFontHelper::ComputeCharAdvance(cp, metrics);
                        if (chunkEnd > subOffset && currentChunkW + charAdvance > maxWidth) {
                            break;
                        }
                        currentChunkW += charAdvance;
                        chunkEnd += bytes;
                    }

                    const std::size_t chunkLen = chunkEnd - subOffset;
                    const float chunkW = currentChunkW;
                    const float lineX = ComputeAlignedLineX(maxWidth, chunkW, alignment);

                    maxObservedWidth = (std::max)(maxObservedWidth, lineX + chunkW);

                    TextLine line;
                    line.startIndex = subOffset;
                    line.length     = chunkLen;
                    line.bounds     = core::Rect(lineX, currentY, chunkW, lineH);
                    line.baseline   = metrics.baseline;
                    line.isWrapped  = (chunkEnd < segEnd);

                    layoutImpl->lines.push_back(line);
                    currentY += lineH;
                    subOffset = chunkEnd;
                }
            } else {
                const float lineX = ComputeAlignedLineX(maxWidth, segWidth, alignment);
                maxObservedWidth = (std::max)(maxObservedWidth, lineX + segWidth);

                TextLine line;
                line.startIndex = currentOffset;
                line.length     = segEnd - currentOffset;
                line.bounds     = core::Rect(lineX, currentY, segWidth, lineH);
                line.baseline   = metrics.baseline;
                line.isWrapped  = false;

                layoutImpl->lines.push_back(line);
                currentY += lineH;
            }

            if (nextNewline != compat::string_view::npos) {
                currentOffset = nextNewline + 1;
            } else {
                break;
            }
        }

        layoutImpl->size = core::Size(std::ceil(maxObservedWidth), std::ceil(currentY));
        return TextLayout(std::move(layoutImpl));
    }

    /// <summary>
    /// Quickly measures required dimensions for a string under a max-width constraint.
    /// 在最大寬度約束下快速度量字串所需之排版尺寸。
    /// </summary>
    /// <param name="text">UTF-8 input string view. / UTF-8 輸入字串視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="maxWidth">Maximum width constraint. / 最大寬度約束。</param>
    /// <returns>Required layout Size. / 所需排版 Size 尺寸。</returns>
    COMPAT_NODISCARD auto MeasureText(
        const compat::string_view text,
        const FontDescriptor& font,
        const float maxWidth
    ) const -> core::Size {
        if (text.empty()) {
            return core::Size(0.0f, std::ceil(font.GetSize() * 1.25f));
        }
        const TextLayout layout = CreateLayout(
            text, font, maxWidth, 1e9f,
            TextAlignment::Left, TextWrapping::WordWrap, TextTrimming::None
        );
        return layout.GetSize();
    }
};

auto TextLayoutEngine::Get() -> TextLayoutEngine& {
    static TextLayoutEngine instance;
    return instance;
}

TextLayoutEngine::TextLayoutEngine() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
TextLayoutEngine::~TextLayoutEngine() = default;

auto TextLayoutEngine::CreateLayout(
    const compat::string_view text,
    const FontDescriptor& font,
    const float maxWidth,
    const float maxHeight,
    const TextAlignment alignment,
    const TextWrapping wrapping,
    const TextTrimming trimming
) const -> TextLayout {
    return m_impl->CreateLayout(text, font, maxWidth, maxHeight, alignment, wrapping, trimming);
}

auto TextLayoutEngine::MeasureText(
    const compat::string_view text,
    const FontDescriptor& font,
    const float maxWidth
) const -> core::Size {
    return m_impl->MeasureText(text, font, maxWidth);
}

} // namespace text
} // namespace cppui
