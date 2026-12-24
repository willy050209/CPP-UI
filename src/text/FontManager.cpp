// filepath: src/text/FontManager.cpp
/**
 * @file FontManager.cpp
 * @brief Implements system font query, fallback detection, unified custom font loading,
 *        and default font selection across platforms.
 *        實作跨平台系統字型查詢、備援偵測、統一自訂字型載入與預設字型選取邏輯。
 */

#include "ui/text/FontManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "DirectWriteTextEngine.hpp"
#include "compat/Compat.hpp"
#endif

namespace cppui {
namespace text {

namespace {

/// <summary>
/// Checks whether a file at the given path is readable on disk.
/// 檢查指定路徑之檔案是否存在且可讀取。
/// </summary>
/// <param name="path">Null-terminated file path string. / 以空字元結尾之檔案路徑。</param>
/// <returns>True if readable, false otherwise. / 若可讀取傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto FileExists(const char* const path) noexcept -> bool {
    if (path == nullptr) {
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    return file.good();
}

/// <summary>
/// Finds the first existing file path from a candidate path span.
/// 自候選路徑切片中尋找出第一個實際存在的檔案路徑。
/// </summary>
/// <param name="candidates">Span of candidate file path pointers. / 候選檔案路徑指標切片。</param>
/// <returns>Optional resolved file path string. / 若找到則傳回路徑字串，否則為空。</returns>
COMPAT_NODISCARD auto FindFirstExistingPath(
    const compat::span<const char* const> candidates
) -> compat::optional<std::string> {
    const auto it = compat::ranges::find_if(candidates, FileExists);
    if (it != candidates.end()) {
        return std::string(*it);
    }
    return compat::nullopt;
}

/// <summary>
/// Record pairing a registered custom font family name with its physical file path.
/// 記錄已註冊之自訂字型家族名稱與對應實體檔案路徑。
/// </summary>
struct RegisteredFontFile {
    std::string family;   // Font family name / 字型家族名稱
    std::string filePath; // Physical font file path / 實體字型檔案路徑
};

} // anonymous namespace

/// <summary>
/// Private Pimpl state for FontManager storing custom font overrides and registrations.
/// FontManager 之私有 Pimpl 狀態，儲存自訂字型覆寫設定與已註冊清單。
/// </summary>
struct FontManager::Impl {
    std::string                     customDefaultFont;    // Custom UI font override / 自訂預設 UI 字型
    std::string                     customChineseFont;    // Custom Chinese font override / 自訂預設中文字型
    std::string                     customMonospaceFont;  // Custom monospace font override / 自訂預設等寬字型
    std::vector<std::string>        registeredFamilies;   // Registered custom family names / 已註冊字型家族名稱
    std::vector<RegisteredFontFile> registeredFiles;      // Registered font file records / 已註冊字型檔案紀錄

#ifdef _WIN32
    /// <summary>
    /// Queries Windows DirectWrite system font collection for a family name.
    /// 查詢 Windows DirectWrite 系統字型集合是否包含指定字型家族。
    /// </summary>
    /// <param name="familyName">Font family name view. / 字型家族名稱視圖。</param>
    /// <returns>True if present in system collection, false otherwise. / 若系統中存在傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto HasFamily(const compat::string_view familyName) const -> bool {
        IDWriteFactory* const pFactory = DirectWriteTextEngine::Get().GetFactory();
        if (pFactory == nullptr) {
            return false;
        }

        IDWriteFontCollection* pCollection = nullptr;
        const HRESULT hr = pFactory->GetSystemFontCollection(&pCollection, FALSE);
        if (FAILED(hr) || pCollection == nullptr) {
            return false;
        }

        const std::wstring wideFamily = DirectWriteTextEngine::Utf8ToUtf16(familyName);
        UINT32 index = 0;
        BOOL exists = FALSE;
        pCollection->FindFamilyName(wideFamily.c_str(), &index, &exists);

        pCollection->Release();
        return exists == TRUE;
    }
#else
    /// <summary>
    /// Probes common Linux/WSL font paths for known CJK font families.
    /// 在非 Windows 平台探測常見 CJK 字型家族之實體字型檔案。
    /// </summary>
    /// <param name="familyName">Font family name view. / 字型家族名稱視圖。</param>
    /// <returns>True if known font file exists or non-CJK fallback is assumed. / 若字型檔案存在或採用通用預設則傳回 true。</returns>
    COMPAT_NODISCARD auto HasFamily(const compat::string_view familyName) const -> bool {
        if (familyName == "PMingLiU" || familyName == "MingLiU" ||
            familyName == "新細明體" || familyName == "細明體") {
            static constexpr std::array<const char*, 3> kPaths = {
                "/mnt/c/Windows/Fonts/mingliu.ttc",
                "/c/Windows/Fonts/mingliu.ttc",
                "C:\\Windows\\Fonts\\mingliu.ttc"
            };
            return compat::ranges::any_of(kPaths, FileExists);
        }
        if (familyName == "Microsoft JhengHei UI" || familyName == "Microsoft JhengHei" ||
            familyName == "微軟正黑體") {
            static constexpr std::array<const char*, 3> kPaths = {
                "/mnt/c/Windows/Fonts/msjh.ttc",
                "/c/Windows/Fonts/msjh.ttc",
                "C:\\Windows\\Fonts\\msjh.ttc"
            };
            return compat::ranges::any_of(kPaths, FileExists);
        }
        if (familyName == "Noto Sans CJK TC" || familyName == "Noto Sans CJK" ||
            familyName == "Noto Serif CJK TC") {
            static constexpr std::array<const char*, 2> kPaths = {
                "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
                "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc"
            };
            return compat::ranges::any_of(kPaths, FileExists);
        }
        if (familyName == "WenQuanYi Micro Hei" || familyName == "文泉驛微米黑" ||
            familyName == "文泉驿微米黑") {
            static constexpr std::array<const char*, 1> kPaths = {
                "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc"
            };
            return compat::ranges::any_of(kPaths, FileExists);
        }
        return false;
    }
#endif
};

auto FontManager::Get() -> FontManager& {
    static FontManager instance;
    return instance;
}

FontManager::FontManager() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
FontManager::~FontManager() = default;

auto FontManager::GetDefaultFont(const float size) const -> FontDescriptor {
    if (m_impl && !m_impl->customDefaultFont.empty()) {
        return FontDescriptor(m_impl->customDefaultFont, size);
    }
    return FontDescriptor("Segoe UI", size);
}

auto FontManager::GetDefaultChineseFont(const float size) const -> FontDescriptor {
    if (m_impl && !m_impl->customChineseFont.empty()) {
        return FontDescriptor(m_impl->customChineseFont, size);
    }
#ifdef _WIN32
    if (HasFontFamily("Microsoft JhengHei UI")) {
        return FontDescriptor("Microsoft JhengHei UI", size);
    }
    if (HasFontFamily("Microsoft JhengHei")) {
        return FontDescriptor("Microsoft JhengHei", size);
    }
#else
    // Non-Windows platforms (WSL / Linux): probe installed Microsoft or CJK fonts
    // 非 Windows 平台（WSL / Linux）：檢查是否有安裝微軟或 CJK 字型以確保顯示
    if (HasFontFamily("PMingLiU")) {
        return FontDescriptor("PMingLiU", size);
    }
    if (HasFontFamily("Microsoft JhengHei")) {
        return FontDescriptor("Microsoft JhengHei", size);
    }
    if (HasFontFamily("Noto Sans CJK TC")) {
        return FontDescriptor("Noto Sans CJK TC", size);
    }
    if (HasFontFamily("WenQuanYi Micro Hei")) {
        return FontDescriptor("WenQuanYi Micro Hei", size);
    }
#endif
    return FontDescriptor("Segoe UI", size);
}

auto FontManager::GetDefaultMonospaceFont(const float size) const -> FontDescriptor {
    if (m_impl && !m_impl->customMonospaceFont.empty()) {
        return FontDescriptor(m_impl->customMonospaceFont, size);
    }
#ifdef _WIN32
    if (HasFontFamily("Cascadia Code")) {
        return FontDescriptor("Cascadia Code", size);
    }
    if (HasFontFamily("Consolas")) {
        return FontDescriptor("Consolas", size);
    }
#endif
    return FontDescriptor("Courier New", size);
}

auto FontManager::HasFontFamily(const compat::string_view familyName) const -> bool {
    if (!m_impl || familyName.empty()) {
        return false;
    }

    // Check manually registered custom font families first
    // 先行比對手動註冊之自訂字型家族
    if (compat::ranges::find(m_impl->registeredFamilies, familyName) != m_impl->registeredFamilies.end()) {
        return true;
    }

    return m_impl->HasFamily(familyName);
}

auto FontManager::GetFontMetrics(const FontDescriptor& font) const -> FontMetrics {
#ifdef _WIN32
    return DirectWriteTextEngine::Get().GetFontMetrics(font);
#else
    FontMetrics fm;
    fm.ascent    = font.GetSize() * 0.8f;
    fm.descent   = font.GetSize() * 0.2f;
    fm.lineGap   = font.GetSize() * 0.2f;
    fm.capHeight = font.GetSize() * 0.7f;
    fm.xHeight   = font.GetSize() * 0.5f;
    return fm;
#endif
}

auto FontManager::SetDefaultFontFamily(const compat::string_view familyName) -> void {
    if (familyName.empty()) {
        throw std::invalid_argument("FontManager::SetDefaultFontFamily: familyName cannot be empty.");
    }
    if (m_impl) {
        m_impl->customDefaultFont.assign(familyName.data(), familyName.size());
    }
}

auto FontManager::SetDefaultChineseFontFamily(const compat::string_view familyName) -> void {
    if (familyName.empty()) {
        throw std::invalid_argument("FontManager::SetDefaultChineseFontFamily: familyName cannot be empty.");
    }
    if (m_impl) {
        m_impl->customChineseFont.assign(familyName.data(), familyName.size());
    }
}

auto FontManager::SetDefaultMonospaceFontFamily(const compat::string_view familyName) -> void {
    if (familyName.empty()) {
        throw std::invalid_argument("FontManager::SetDefaultMonospaceFontFamily: familyName cannot be empty.");
    }
    if (m_impl) {
        m_impl->customMonospaceFont.assign(familyName.data(), familyName.size());
    }
}

auto FontManager::ResetDefaultFonts() -> void {
    if (m_impl) {
        m_impl->customDefaultFont.clear();
        m_impl->customChineseFont.clear();
        m_impl->customMonospaceFont.clear();
    }
}

auto FontManager::RegisterFontFile(
    const compat::string_view filePath,
    const compat::string_view customFamilyName
) -> bool {
    if (filePath.empty()) {
        throw std::invalid_argument("FontManager::RegisterFontFile: filePath cannot be empty.");
    }

    const std::string pathStr(filePath.data(), filePath.size());
    {
        std::ifstream fileStream(pathStr.c_str(), std::ios::binary);
        if (!fileStream.good()) {
            throw std::invalid_argument("FontManager::RegisterFontFile: font file does not exist: " + pathStr);
        }
    }

    bool success = true;

#ifdef _WIN32
    const std::wstring widePath = DirectWriteTextEngine::Utf8ToUtf16(filePath);
    const std::int32_t fontsAdded = static_cast<std::int32_t>(
        AddFontResourceExW(widePath.c_str(), FR_PRIVATE, nullptr));
    success = (fontsAdded > 0);
#endif

    if (m_impl) {
        std::string family;
        if (!customFamilyName.empty()) {
            family.assign(customFamilyName.data(), customFamilyName.size());
        } else {
            // Extract file stem from path as default fallback family name
            // 從路徑提取檔名主體做為家族預設備援名稱
            const std::size_t sep = pathStr.find_last_of("/\\");
            const std::string fileName = (sep == std::string::npos) ? pathStr : pathStr.substr(sep + 1);
            const std::size_t dot = fileName.find_last_of('.');
            family = (dot == std::string::npos) ? fileName : fileName.substr(0, dot);
        }

        if (!family.empty()) {
            if (compat::ranges::find(m_impl->registeredFamilies, family) == m_impl->registeredFamilies.end()) {
                m_impl->registeredFamilies.push_back(family);
            }
            m_impl->registeredFiles.push_back(RegisteredFontFile{ std::move(family), pathStr });
        }
    }

    return success;
}

auto FontManager::RegisterFontFromMemory(
    const compat::span<const std::uint8_t> fontData,
    const compat::string_view customFamilyName
) -> bool {
    if (fontData.empty()) {
        throw std::invalid_argument("FontManager::RegisterFontFromMemory: fontData cannot be empty.");
    }
    if (customFamilyName.empty()) {
        throw std::invalid_argument("FontManager::RegisterFontFromMemory: customFamilyName cannot be empty.");
    }

    bool success = true;

#ifdef _WIN32
    DWORD numFonts = 0;
    const HANDLE hFont = AddFontMemResourceEx(
        const_cast<void*>(static_cast<const void*>(fontData.data())),
        static_cast<DWORD>(fontData.size()),
        nullptr,
        &numFonts
    );
    success = (hFont != nullptr && numFonts > 0);
#endif

    if (m_impl) {
        std::string family(customFamilyName.data(), customFamilyName.size());
        if (compat::ranges::find(m_impl->registeredFamilies, family) == m_impl->registeredFamilies.end()) {
            m_impl->registeredFamilies.push_back(std::move(family));
        }
    }

    return success;
}

auto FontManager::GetRegisteredFontFamilies() const -> std::vector<std::string> {
    if (m_impl) {
        return m_impl->registeredFamilies;
    }
    return {};
}

auto FontManager::ResolveFontFilePath(const compat::string_view familyName) const -> std::string {
    if (m_impl) {
        const auto regIt = compat::ranges::find_if(
            m_impl->registeredFiles,
            [familyName](const RegisteredFontFile& reg) noexcept -> bool {
                return reg.family == familyName || familyName.empty();
            }
        );
        if (regIt != m_impl->registeredFiles.end()) {
            return regIt->filePath;
        }
    }

    static constexpr std::array<const char*, 3> kMingLiuPaths = {
        "/mnt/c/Windows/Fonts/mingliu.ttc",
        "/c/Windows/Fonts/mingliu.ttc",
        "C:\\Windows\\Fonts\\mingliu.ttc"
    };
    static constexpr std::array<const char*, 3> kJhengHeiPaths = {
        "/mnt/c/Windows/Fonts/msjh.ttc",
        "/c/Windows/Fonts/msjh.ttc",
        "C:\\Windows\\Fonts\\msjh.ttc"
    };
    static constexpr std::array<const char*, 2> kNotoPaths = {
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc"
    };
    static constexpr std::array<const char*, 1> kWqyPaths = {
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc"
    };

    const bool matchMingLiU = (familyName == "PMingLiU" || familyName == "MingLiU" ||
                               familyName == "新細明體" || familyName == "細明體");
    const bool matchJhengHei = (familyName == "Microsoft JhengHei UI" || familyName == "Microsoft JhengHei" ||
                                familyName == "微軟正黑體");
    const bool matchNoto = (familyName == "Noto Sans CJK TC" || familyName == "Noto Sans CJK" ||
                            familyName == "Noto Sans" || familyName == "Noto Serif CJK TC");
    const bool matchWqy = (familyName == "WenQuanYi Micro Hei" || familyName == "文泉驛微米黑" ||
                           familyName == "文泉驿微米黑");

    if (matchMingLiU) {
        if (const auto found = FindFirstExistingPath(kMingLiuPaths)) {
            return *found;
        }
    }
    if (matchJhengHei) {
        if (const auto found = FindFirstExistingPath(kJhengHeiPaths)) {
            return *found;
        }
    }
    if (matchNoto) {
        if (const auto found = FindFirstExistingPath(kNotoPaths)) {
            return *found;
        }
    }
    if (matchWqy) {
        if (const auto found = FindFirstExistingPath(kWqyPaths)) {
            return *found;
        }
    }

    // If unspecified or unmatched, probe fallback fonts in priority order:
    // PMingLiU -> Microsoft JhengHei -> Noto Sans CJK -> WenQuanYi Micro Hei
    // 若未指定或找不到，優先按 WSL 微軟字型 (新細明體 PMingLiU) -> 微軟正黑體 -> Noto Sans -> 文泉驛 的順序自動選取
    const std::array<compat::span<const char* const>, 4> fallbackGroups = {
        compat::span<const char* const>(kMingLiuPaths.data(), kMingLiuPaths.size()),
        compat::span<const char* const>(kJhengHeiPaths.data(), kJhengHeiPaths.size()),
        compat::span<const char* const>(kNotoPaths.data(), kNotoPaths.size()),
        compat::span<const char* const>(kWqyPaths.data(), kWqyPaths.size())
    };
    for (const auto& group : fallbackGroups) {
        if (const auto found = FindFirstExistingPath(group)) {
            return *found;
        }
    }

    return {};
}

} // namespace text
} // namespace cppui
