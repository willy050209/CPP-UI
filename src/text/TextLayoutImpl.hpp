// filepath: src/text/TextLayoutImpl.hpp
/**
 * @file TextLayoutImpl.hpp
 * @brief Internal Pimpl definition for TextLayout storing laid-out line geometry,
 *        native DirectWrite handles, and cross-platform hit-testing implementations.
 *        TextLayout 的內部 Pimpl 實作定義，儲存排版行幾何資料、原生 DirectWrite 句柄與跨平台命中測試邏輯。
 */

#pragma once

#include "ui/text/TextLayout.hpp"
#include "compat/Compat.hpp"
#include "FallbackFontMetrics.hpp"
#include "compat/Compat.hpp"
#ifdef _WIN32
#include "DirectWriteTextEngine.hpp"
#include "compat/Compat.hpp"
#endif
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cppui {
namespace text {

namespace detail {

/// <summary>
/// Returns whether the current thread forces the pure-C++ fallback text layout path.
/// 傳回目前執行緒是否強制走純 C++ 備援文字排版路徑。
/// </summary>
/// <returns>True when forced fallback layout is active. / 若啟用強制備援排版則傳回 true。</returns>
COMPAT_NODISCARD auto ShouldForceFallbackTextLayout() noexcept -> bool;

/// <summary>
/// RAII guard enabling the pure-C++ fallback text layout path on the current thread.
/// 於目前執行緒作用域內啟用純 C++ 備援文字排版路徑之 RAII 守衛。
/// </summary>
class ScopedForceFallbackTextLayout final {
public:
    /// <summary>
    /// Saves the previous thread-local flag state and sets forced fallback layout.
    /// 儲存先前執行緒區域旗標狀態並設定強制備援排版。
    /// </summary>
    /// <param name="enable">Whether to force fallback layout in this scope. / 是否於此作用域強制備援排版。</param>
    explicit ScopedForceFallbackTextLayout(bool enable = true) noexcept;

    /// <summary>
    /// Restores the previous thread-local fallback flag state.
    /// 還原先前的執行緒區域備援旗標狀態。
    /// </summary>
    ~ScopedForceFallbackTextLayout() noexcept;

    ScopedForceFallbackTextLayout(const ScopedForceFallbackTextLayout&) = delete;
    auto operator=(const ScopedForceFallbackTextLayout&) -> ScopedForceFallbackTextLayout& = delete;
    ScopedForceFallbackTextLayout(ScopedForceFallbackTextLayout&&) = delete;
    auto operator=(ScopedForceFallbackTextLayout&&) -> ScopedForceFallbackTextLayout& = delete;

private:
    bool m_previous = false;
};

} // namespace detail

/// <summary>
/// Internal shared implementation state for TextLayout.
/// TextLayout 之內部共享實作狀態結構。
/// </summary>
struct TextLayout::Impl {
    std::string           text;                   // Original UTF-8 text / 原始 UTF-8 文字
    FontDescriptor        font;                   // Font descriptor / 字型描述項
    core::Size            size;                   // Total laid-out size / 總排版尺寸
    std::vector<TextLine> lines;                  // Laid-out line geometry list / 已排版行幾何清單
#ifdef _WIN32
    IDWriteTextLayout*    nativeLayout = nullptr; // Native DirectWrite layout handle / 原生 DirectWrite 排版句柄
    std::wstring          wideText;               // UTF-16 mirror for DirectWrite / 供 DirectWrite 使用之 UTF-16 字串
#endif

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    Impl() = default;

    /// <summary>
    /// Releases any held native DirectWrite layout handle on destruction.
    /// 解構時釋放持有的原生 DirectWrite 排版句柄。
    /// </summary>
    ~Impl() {
#ifdef _WIN32
        if (nativeLayout != nullptr) {
            nativeLayout->Release();
            nativeLayout = nullptr;
        }
#endif
    }

    /// <summary>
    /// Pure helper accumulating fallback horizontal width across a byte subrange [start, end).
    /// 純函數輔助方法，計算位元組區間 [start, end) 在備援模型中的橫向累積寬度。
    /// </summary>
    /// <param name="sourceText">Full UTF-8 source text view. / 完整 UTF-8 原始文字視圖。</param>
    /// <param name="start">Start byte index. / 起始位元組索引。</param>
    /// <param name="end">Exclusive end byte index. / 結束位元組索引 (不含)。</param>
    /// <param name="metrics">Precomputed fallback metrics. / 預先計算之備援度量。</param>
    /// <returns>Accumulated horizontal width. / 累積橫向寬度。</returns>
    COMPAT_NODISCARD static auto MeasureWidthRange(
        compat::string_view sourceText,
        std::size_t start,
        std::size_t end,
        const FallbackFontMetrics& metrics
    ) noexcept -> float {
        const std::size_t clampedEnd = (std::min)(end, sourceText.size());
        float width = 0.0f;
        std::size_t pos = start;
        while (pos < clampedEnd) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                sourceText.data() + pos, clampedEnd - pos, bytes);
            if (bytes == 0) {
                break;
            }
            width += FallbackFontHelper::ComputeCharAdvance(cp, metrics);
            pos += bytes;
        }
        return width;
    }

    /// <summary>
    /// Resolves a point hit-test against native DirectWrite or the fallback monospace grid.
    /// 透過原生 DirectWrite 或純 C++ 備援等寬網格執行座標命中測試。
    /// </summary>
    /// <param name="pt">Local hit-test coordinate. / 局部點擊座標。</param>
    /// <returns>Computed TextHitTestResult. / 計算得出之 TextHitTestResult。</returns>
    COMPAT_NODISCARD auto HitTestPoint(core::Point pt) const -> TextHitTestResult {
        TextHitTestResult res;
#ifdef _WIN32
        if (nativeLayout != nullptr) {
            BOOL isTrailing = FALSE;
            BOOL isInside = FALSE;
            DWRITE_HIT_TEST_METRICS htm{};

            const HRESULT hr = nativeLayout->HitTestPoint(pt.x, pt.y, &isTrailing, &isInside, &htm);
            if (SUCCEEDED(hr)) {
                res.isTrailingHit = (isTrailing == TRUE);
                res.isInside = (isInside == TRUE);
                res.textPosition = static_cast<std::size_t>(htm.textPosition);
                const float cursorX = htm.left + (res.isTrailingHit ? htm.width : 0.0f);
                res.cursorRect = core::Rect(cursorX, htm.top, 2.0f, htm.height);
                return res;
            }
        }
#endif
        // Pure C++ cross-platform fallback hit-testing (aligned with FallbackFontHelper)
        // 純 C++ 跨平台等寬模型備援命中測試 (與 FallbackFontHelper 絕對對齊)
        const auto metrics = FallbackFontHelper::ComputeMetrics(font.GetSize());
        const float lineH = metrics.lineHeight;

        if (lines.empty() || text.empty()) {
            res.textPosition = 0;
            res.isInside = false;
            res.isTrailingHit = false;
            res.cursorRect = core::Rect(0.0f, 0.0f, 2.0f, lineH);
            return res;
        }

        // Locate the target line containing pt.y, or the last line passed by pt.y
        // 查找包含 pt.y 的目標行，或 pt.y 已越過的最後一行
        const TextLine* targetLine = &lines.front();
        const auto exactIt = compat::ranges::find_if(lines, [pt](const TextLine& l) noexcept -> bool {
            return pt.y >= l.bounds.Top() && pt.y < l.bounds.Bottom();
        });
        if (exactIt != lines.end()) {
            targetLine = &(*exactIt);
        } else {
            auto reversed = lines | compat::views::reverse;
            const auto passedIt = compat::ranges::find_if(reversed, [pt](const TextLine& l) noexcept -> bool {
                return pt.y >= l.bounds.Bottom();
            });
            if (passedIt != reversed.end()) {
                targetLine = &(*passedIt);
            }
        }

        const float relX = pt.x - targetLine->bounds.Left();
        if (relX <= 0.0f) {
            res.textPosition = targetLine->startIndex;
            res.isInside = (pt.y >= targetLine->bounds.Top() && pt.y <= targetLine->bounds.Bottom());
            res.isTrailingHit = false;
            res.cursorRect = core::Rect(
                targetLine->bounds.Left(), targetLine->bounds.Top(), 2.0f, targetLine->bounds.height);
            return res;
        }

        std::size_t curByte = targetLine->startIndex;
        const std::size_t lineEndByte = targetLine->startIndex + targetLine->length;
        float currentX = 0.0f;
        std::size_t hitPos = curByte;
        const bool isInside = (relX <= targetLine->bounds.width &&
                               pt.y >= targetLine->bounds.Top() &&
                               pt.y <= targetLine->bounds.Bottom());

        while (curByte < lineEndByte) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                text.data() + curByte, lineEndByte - curByte, bytes);
            if (bytes == 0) {
                break;
            }
            const float charAdvance = FallbackFontHelper::ComputeCharAdvance(cp, metrics);
            if (relX < currentX + charAdvance * 0.5f) {
                hitPos = curByte;
                break;
            }
            currentX += charAdvance;
            curByte += bytes;
            hitPos = curByte;
        }

        res.textPosition = hitPos;
        res.isInside = isInside;
        res.isTrailingHit = false;
        const float cursorX = targetLine->bounds.Left() + currentX;
        res.cursorRect = core::Rect(cursorX, targetLine->bounds.Top(), 2.0f, targetLine->bounds.height);
        return res;
    }

    /// <summary>
    /// Computes the caret geometry rectangle for a character/byte position.
    /// 計算指定字元/位元組位置對應之游標幾何矩形。
    /// </summary>
    /// <param name="pos">Target text position. / 目標文字位置索引。</param>
    /// <returns>Caret geometry rectangle. / 游標幾何矩形。</returns>
    COMPAT_NODISCARD auto HitTestTextPosition(std::size_t pos) const -> core::Rect {
#ifdef _WIN32
        if (nativeLayout != nullptr) {
            FLOAT px = 0.0f;
            FLOAT py = 0.0f;
            DWRITE_HIT_TEST_METRICS htm{};

            const HRESULT hr = nativeLayout->HitTestTextPosition(
                static_cast<UINT32>(pos), FALSE, &px, &py, &htm);
            if (SUCCEEDED(hr)) {
                return core::Rect(px, py, 2.0f, htm.height);
            }
        }
#endif
        const auto metrics = FallbackFontHelper::ComputeMetrics(font.GetSize());
        const float lineH = metrics.lineHeight;

        if (lines.empty() || text.empty()) {
            return core::Rect(0.0f, 0.0f, 2.0f, lineH);
        }

        const compat::string_view textView(text.data(), text.size());
        const auto lineIt = compat::ranges::find_if(lines, [pos](const TextLine& l) noexcept -> bool {
            return pos >= l.startIndex && pos <= l.startIndex + l.length;
        });

        if (lineIt != lines.end()) {
            const float currentX = MeasureWidthRange(
                textView, lineIt->startIndex, (std::min)(pos, lineIt->startIndex + lineIt->length), metrics);
            return core::Rect(lineIt->bounds.Left() + currentX, lineIt->bounds.Top(), 2.0f, lineIt->bounds.height);
        }

        const auto& lastLine = lines.back();
        const float currentX = MeasureWidthRange(
            textView, lastLine.startIndex, lastLine.startIndex + lastLine.length, metrics);
        return core::Rect(lastLine.bounds.Left() + currentX, lastLine.bounds.Top(), 2.0f, lastLine.bounds.height);
    }
};

} // namespace text
} // namespace cppui
