// filepath: src/text/DirectWriteTextEngine.cpp
/**
 * @file DirectWriteTextEngine.cpp
 * @brief Implements the DirectWrite text layout, formatting cache, UTF-8/UTF-16 transcoding,
 *        and font metrics measurement engine for Windows.
 *        實作 Windows 平台之 DirectWrite 文字排版、格式快取、UTF-8/UTF-16 編碼轉換與字型度量引擎。
 */

#include "DirectWriteTextEngine.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#ifdef _WIN32

#if defined(_MSC_VER)
#pragma comment(lib, "dwrite.lib")
#endif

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

// Suppress -Wlanguage-extension-token for DirectWrite interfaces lacking exported IID_* symbols in dwrite.lib.
// 針對 dwrite.lib 未匯出 IID_* 符號之 DirectWrite 介面，於 Clang 下以 __extension__ 抑制擴充語法警告。
#if defined(__clang__)
#  define CPPUI_UUIDOF(T) __extension__ __uuidof(T)
#else
#  define CPPUI_UUIDOF(T) __uuidof(T)
#endif

namespace cppui {
namespace text {

auto DirectWriteTextEngine::Get() -> DirectWriteTextEngine& {
    static DirectWriteTextEngine instance;
    return instance;
}

DirectWriteTextEngine::DirectWriteTextEngine() {
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlanguage-extension-token"
#endif
    [[maybe_unused]] const HRESULT hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        CPPUI_UUIDOF(IDWriteFactory),
        reinterpret_cast<IUnknown**>(&m_factory)
    );
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
}

DirectWriteTextEngine::~DirectWriteTextEngine() {
    compat::ranges::for_each(m_formatCache, [](const auto& entry) noexcept -> void {
        if (entry.second != nullptr) {
            entry.second->Release();
        }
    });
    m_formatCache.clear();

    if (m_factory != nullptr) {
        m_factory->Release();
        m_factory = nullptr;
    }
}

auto DirectWriteTextEngine::Utf8ToUtf16(const compat::string_view utf8Str) -> std::wstring {
    if (utf8Str.empty()) {
        return std::wstring();
    }

    const std::int32_t len = static_cast<std::int32_t>(MultiByteToWideChar(
        CP_UTF8,
        0,
        utf8Str.data(),
        static_cast<std::int32_t>(utf8Str.size()),
        nullptr,
        0
    ));
    if (len <= 0) {
        return std::wstring();
    }

    std::wstring result(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        0,
        utf8Str.data(),
        static_cast<std::int32_t>(utf8Str.size()),
        result.data(),
        len
    );
    return result;
}

auto DirectWriteTextEngine::Utf16ToUtf8(
    const compat::span<const wchar_t> utf16Str
) -> std::string {
    if (utf16Str.empty()) {
        return std::string();
    }

    const std::int32_t len = static_cast<std::int32_t>(WideCharToMultiByte(
        CP_UTF8,
        0,
        utf16Str.data(),
        static_cast<std::int32_t>(utf16Str.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    ));
    if (len <= 0) {
        return std::string();
    }

    std::string result(static_cast<std::size_t>(len), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        utf16Str.data(),
        static_cast<std::int32_t>(utf16Str.size()),
        result.data(),
        len,
        nullptr,
        nullptr
    );
    return result;
}

CPPUI_NO_ASAN auto DirectWriteTextEngine::GetOrCreateTextFormat(
    const FontDescriptor& font
) -> IDWriteTextFormat* {
    if (m_factory == nullptr) {
        return nullptr;
    }

    // Build cache key from font descriptor attributes
    // 依據字型屬性建構快取識別字串
    const std::string key = compat::format("{}_{}_{}_{}_{}",
        font.GetFamily(),
        font.GetSize(),
        static_cast<std::uint16_t>(font.GetWeight()),
        static_cast<std::uint32_t>(font.GetStyle()),
        static_cast<std::uint32_t>(font.GetStretch()));

    const auto it = m_formatCache.find(key);
    if (it != m_formatCache.end()) {
        return it->second;
    }

    const std::wstring wideFamily = Utf8ToUtf16(font.GetFamily());
    const DWRITE_FONT_WEIGHT weight = static_cast<DWRITE_FONT_WEIGHT>(font.GetWeight());
    DWRITE_FONT_STYLE style = DWRITE_FONT_STYLE_NORMAL;
    if (font.GetStyle() == FontStyle::Italic) {
        style = DWRITE_FONT_STYLE_ITALIC;
    } else if (font.GetStyle() == FontStyle::Oblique) {
        style = DWRITE_FONT_STYLE_OBLIQUE;
    }
    const DWRITE_FONT_STRETCH stretch = static_cast<DWRITE_FONT_STRETCH>(font.GetStretch());

    IDWriteTextFormat* pFormat = nullptr;
    const HRESULT hr = m_factory->CreateTextFormat(
        wideFamily.c_str(),
        nullptr,
        weight,
        style,
        stretch,
        font.GetSize(),
        L"", // Default system locale / 預設系統地區語系
        &pFormat
    );

    if (SUCCEEDED(hr) && pFormat != nullptr) {
        m_formatCache[key] = pFormat;
        return pFormat;
    }

    return nullptr;
}

CPPUI_NO_ASAN auto DirectWriteTextEngine::GetFontMetrics(const FontDescriptor& font) -> FontMetrics {
    FontMetrics fm;
    IDWriteTextFormat* const pFormat = GetOrCreateTextFormat(font);
    if (pFormat == nullptr || m_factory == nullptr) {
        // Fall back to estimated metrics aligned with FallbackFontHelper specification
        // 退回預設估算度量 (與 FallbackFontHelper 規範對齊)
        fm.ascent    = std::round(font.GetSize() * 0.8f);
        fm.descent   = std::round(font.GetSize() * 0.2f);
        fm.lineGap   = (std::max)(0.0f, std::ceil(font.GetSize() * 1.25f) - (fm.ascent + fm.descent));
        fm.capHeight = fm.ascent * 0.7f;
        fm.xHeight   = fm.ascent * 0.5f;
        return fm;
    }

    // Query live line metrics via a dummy CreateTextLayout call
    // 透過 CreateTextLayout 查詢即時度量資訊
    static constexpr wchar_t kDummy[] = L"Mg";
    IDWriteTextLayout* pLayout = nullptr;
    const HRESULT hr = m_factory->CreateTextLayout(kDummy, 2, pFormat, 100.0f, 100.0f, &pLayout);
    if (SUCCEEDED(hr) && pLayout != nullptr) {
        DWRITE_LINE_METRICS lineMetrics{};
        UINT32 actualCount = 0;
        pLayout->GetLineMetrics(&lineMetrics, 1, &actualCount);
        if (actualCount > 0) {
            fm.ascent    = lineMetrics.baseline;
            fm.descent   = lineMetrics.height - lineMetrics.baseline;
            fm.lineGap   = (std::max)(0.0f, std::ceil(lineMetrics.height) - lineMetrics.height);
            fm.capHeight = lineMetrics.baseline * 0.7f;
            fm.xHeight   = lineMetrics.baseline * 0.5f;
        }
        pLayout->Release();
    }
    return fm;
}

CPPUI_NO_ASAN auto DirectWriteTextEngine::CreateNativeTextLayout(
    const compat::string_view text,
    const FontDescriptor& font,
    const float maxWidth,
    const float maxHeight,
    const TextAlignment alignment,
    const TextWrapping wrapping,
    const TextTrimming trimming
) -> IDWriteTextLayout* {
    if (m_factory == nullptr) {
        return nullptr;
    }

    IDWriteTextFormat* const pFormat = GetOrCreateTextFormat(font);
    if (pFormat == nullptr) {
        return nullptr;
    }

    const std::wstring wideText = Utf8ToUtf16(text);
    IDWriteTextLayout* pLayout = nullptr;

    const float layoutW = (maxWidth > 0.0f) ? (std::min)(maxWidth, 10000.0f) : 10000.0f;
    const float layoutH = (maxHeight > 0.0f) ? (std::min)(maxHeight, 10000.0f) : 10000.0f;

    const HRESULT hr = m_factory->CreateTextLayout(
        wideText.c_str(),
        static_cast<UINT32>(wideText.size()),
        pFormat,
        layoutW,
        layoutH,
        &pLayout
    );

    if (FAILED(hr) || pLayout == nullptr) {
        return nullptr;
    }

    // Configure horizontal text alignment / 設定文字水平對齊
    switch (alignment) {
        case TextAlignment::Left:
            pLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            break;
        case TextAlignment::Center:
            pLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            break;
        case TextAlignment::Right:
            pLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            break;
        case TextAlignment::Justify:
            pLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_JUSTIFIED);
            break;
    }

    // Configure word wrapping policy / 設定自動折行模式
    switch (wrapping) {
        case TextWrapping::NoWrap:
            pLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            break;
        case TextWrapping::WordWrap:
            pLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
            break;
        case TextWrapping::CharacterWrap:
            pLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_CHARACTER);
            break;
    }

    // Configure ellipsis trimming / 設定省略號 (Trimming)
    if (trimming != TextTrimming::None) {
        DWRITE_TRIMMING trimmingOptions{};
        trimmingOptions.granularity = (trimming == TextTrimming::CharacterEllipsis)
                                    ? DWRITE_TRIMMING_GRANULARITY_CHARACTER
                                    : DWRITE_TRIMMING_GRANULARITY_WORD;
        IDWriteInlineObject* ellipsisSign = nullptr;
        m_factory->CreateEllipsisTrimmingSign(pFormat, &ellipsisSign);
        pLayout->SetTrimming(&trimmingOptions, ellipsisSign);
        if (ellipsisSign != nullptr) {
            ellipsisSign->Release();
        }
    }

    return pLayout;
}

} // namespace text
} // namespace cppui

#endif // _WIN32
