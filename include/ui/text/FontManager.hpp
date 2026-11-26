// filepath: include/ui/text/FontManager.hpp
/**
 * @file FontManager.hpp
 * @brief Declares the cross-platform FontManager for system font discovery,
 *        custom font registration, fallback resolution, and font metrics caching.
 *        宣告跨平台字型管理器 (FontManager)，提供系統字型查詢、自訂字型註冊、備援解析與度量快取。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/text/Font.hpp"

namespace cppui {
namespace text {

/// <summary>
/// Cross-platform system font management and caching hub.
/// Provides OS font enumeration, default UI font resolution, custom font loading, and metrics queries.
/// 跨平台系統字型管理與快取中樞 (FontManager)。
/// 提供作業系統字型枚舉、預設 UI 字型解析、自訂字型載入與度量資訊查詢。
/// </summary>
class FontManager {
public:
    /// <summary>
    /// Gets the global FontManager singleton instance.
    /// 取得全域 FontManager 單例實例。
    /// </summary>
    /// <returns>Reference to the FontManager singleton. / FontManager 實例引用。</returns>
    static auto Get() -> FontManager&;

    /// <summary>
    /// Constructs a FontManager instance.
    /// 建構字型管理器實例。
    /// </summary>
    FontManager();

    /// <summary>
    /// Destroys the FontManager instance.
    /// 解構字型管理器實例。
    /// </summary>
    ~FontManager();

    // Non-copyable / 禁止複製
    FontManager(const FontManager&) = delete;
    auto operator=(const FontManager&) -> FontManager& = delete;

    /// <summary>
    /// Gets the system default UI font descriptor (Windows: Segoe UI, macOS: .SF NS Text, Linux: Ubuntu/DejaVu).
    /// 取得系統預設 UI 字型規格 (Windows: Segoe UI, macOS: .SF NS Text, Linux: Ubuntu/DejaVu)。
    /// </summary>
    /// <param name="size">Font size in DIPs/px (defaults to 14.0f). / 字型大小 (pt/px)，預設為 14.0f。</param>
    /// <returns>Default UI font descriptor. / 系統預設 UI 字型描述符。</returns>
    COMPAT_NODISCARD auto GetDefaultFont(float size = 14.0f) const -> FontDescriptor;

    /// <summary>
    /// Gets the system default Traditional Chinese UI font descriptor.
    /// 取得系統預設繁體中文 UI 字型 (Windows: Microsoft JhengHei UI, macOS: PingFang TC)。
    /// </summary>
    /// <param name="size">Font size in DIPs/px (defaults to 14.0f). / 字型大小 (pt/px)，預設為 14.0f。</param>
    /// <returns>Default Chinese UI font descriptor. / 系統預設繁體中文字型描述符。</returns>
    COMPAT_NODISCARD auto GetDefaultChineseFont(float size = 14.0f) const -> FontDescriptor;

    /// <summary>
    /// Gets the system default monospace font descriptor.
    /// 取得系統預設等寬字型 (Windows: Consolas / Cascadia Code, macOS: Menlo)。
    /// </summary>
    /// <param name="size">Font size in DIPs/px (defaults to 14.0f). / 字型大小 (pt/px)，預設為 14.0f。</param>
    /// <returns>Default monospace font descriptor. / 系統預設等寬字型描述符。</returns>
    COMPAT_NODISCARD auto GetDefaultMonospaceFont(float size = 14.0f) const -> FontDescriptor;

    /// <summary>
    /// Checks whether a font family exists in the system or registered fonts.
    /// 檢驗系統字型庫或已註冊字型中是否存在特定字型家族。
    /// </summary>
    /// <param name="familyName">Font family name view. / 字型家族名稱。</param>
    /// <returns>True if the font family exists, false otherwise. / 若字型存在傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto HasFontFamily(compat::string_view familyName) const -> bool;

    /// <summary>
    /// Retrieves font metrics for the specified font descriptor.
    /// 取得特定字型之度量數值。
    /// </summary>
    /// <param name="font">Target font descriptor. / 目標字型描述符。</param>
    /// <returns>Corresponding FontMetrics structure. / 對應之字型度量資訊結構。</returns>
    COMPAT_NODISCARD auto GetFontMetrics(const FontDescriptor& font) const -> FontMetrics;

    /// <summary>
    /// Sets the global default UI font family override (e.g., "Inter", "Noto Sans").
    /// 全域設定預設 UI 字型家族 (例如 "Inter"、"Noto Sans")。
    /// </summary>
    /// <param name="familyName">Font family name view; must not be empty. / 字型家族名稱視圖，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when familyName is empty. / 當 familyName 為空時擲出。</exception>
    auto SetDefaultFontFamily(compat::string_view familyName) -> void;

    /// <summary>
    /// Sets the global default Chinese font family override.
    /// 全域設定預設中文字型家族。
    /// </summary>
    /// <param name="familyName">Font family name view; must not be empty. / 字型家族名稱視圖，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when familyName is empty. / 當 familyName 為空時擲出。</exception>
    auto SetDefaultChineseFontFamily(compat::string_view familyName) -> void;

    /// <summary>
    /// Sets the global default monospace font family override.
    /// 全域設定預設等寬字型家族。
    /// </summary>
    /// <param name="familyName">Font family name view; must not be empty. / 字型家族名稱視圖，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when familyName is empty. / 當 familyName 為空時擲出。</exception>
    auto SetDefaultMonospaceFontFamily(compat::string_view familyName) -> void;

    /// <summary>
    /// Resets custom default font family overrides back to OS factory defaults.
    /// 重設字型家族為作業系統原廠預設狀態。
    /// </summary>
    auto ResetDefaultFonts() -> void;

    /// <summary>
    /// Registers and loads a font file (TTF / OTF) from disk for DirectWrite, GDI, and cross-platform backends.
    /// 自實體檔案註冊並載入字型檔案 (TTF / OTF)，使其可供 DirectWrite、GDI 與跨平台管線使用。
    /// </summary>
    /// <param name="filePath">Font file path; must not be empty and must exist. / 字型檔案路徑，不可為空。</param>
    /// <param name="customFamilyName">Optional custom family name alias. / 可選之自訂字型家族別名。</param>
    /// <returns>True if registration succeeded, false otherwise. / 若註冊成功傳回 true，失敗傳回 false。</returns>
    /// <exception cref="std::invalid_argument">Thrown when filePath is empty or the file does not exist. / 當 filePath 為空或檔案不存在時擲出。</exception>
    auto RegisterFontFile(
        compat::string_view filePath,
        compat::string_view customFamilyName = ""
    ) -> bool;

    /// <summary>
    /// Registers and loads font data from an in-memory binary buffer.
    /// 自記憶體二進位緩衝區註冊並載入字型資料。
    /// </summary>
    /// <param name="fontData">In-memory font byte span; must not be empty. / 記憶體字型資料 byte span，不可為空。</param>
    /// <param name="customFamilyName">Font family identifier; must not be empty. / 字型家族識別名稱，不可為空。</param>
    /// <returns>True if registration succeeded, false otherwise. / 若註冊成功傳回 true，失敗傳回 false。</returns>
    /// <exception cref="std::invalid_argument">Thrown when fontData or customFamilyName is empty. / 當 fontData 為空或 customFamilyName 為空時擲出。</exception>
    auto RegisterFontFromMemory(
        compat::span<const std::uint8_t> fontData,
        compat::string_view customFamilyName
    ) -> bool;

    /// <summary>
    /// Gets all manually registered custom font family names.
    /// 取得所有已透過手動註冊之自訂字型家族名稱清單。
    /// </summary>
    /// <returns>Vector of registered font family names. / 字型家族名稱字串向量。</returns>
    COMPAT_NODISCARD auto GetRegisteredFontFamilies() const -> std::vector<std::string>;

    /// <summary>
    /// Resolves the physical font file path for a given family name (for cross-platform rasterization backends).
    /// 解析指定字型家族名稱所對應之實體字型檔案路徑 (供跨平台光柵化後端使用)。
    /// </summary>
    /// <param name="familyName">Font family name view; if empty, resolves the default Chinese font path. / 字型家族名稱視圖，若為空傳回預設中文字型檔案路徑。</param>
    /// <returns>Resolved file path, or empty string if not found. / 實體字型檔案路徑字串，若找不到則傳回空字串。</returns>
    COMPAT_NODISCARD auto ResolveFontFilePath(compat::string_view familyName = "") const -> std::string;

private:
    struct Impl; // Forward declaration for Pimpl / Pimpl 前置宣告
    compat::propagate_const<std::unique_ptr<Impl>> m_impl; // Deep const-propagating Pimpl / 深層常數傳播 Pimpl 指標
};

} // namespace text
} // namespace cppui
