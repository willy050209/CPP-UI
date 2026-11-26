// filepath: src/dialogs/DialogCommon.cpp
/**
 * @file DialogCommon.cpp
 * @brief Implements file dialog filter parsing, wildcard pattern matching, extension normalization, size formatting, and global backend management.
 *        實作檔案對話框篩選器解析、樣式匹配、副檔名補齊、大小格式化與全域後端管理者。
 */

#include "ui/dialogs/DialogCommon.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace cppui {
namespace dialogs {

namespace {

// Global default dialog backend mode / 全域預設對話框後端模式
DialogBackendMode s_defaultBackendMode = DialogBackendMode::Auto;

// Helper function: trims leading and trailing ASCII whitespace / 輔助函式：去除字串前後空白
static auto TrimString(const compat::string_view str) -> std::string {
    std::size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<std::uint8_t>(str[start]))) {
        ++start;
    }
    std::size_t end = str.size();
    while (end > start && std::isspace(static_cast<std::uint8_t>(str[end - 1]))) {
        --end;
    }
    return std::string(str.substr(start, end - start));
}

// Helper function: case-insensitive ASCII character comparison / 輔助函式：字元不分大小寫比對
static auto CharEqualsIgnoreCase(const char a, const char b) noexcept -> bool {
    return std::tolower(static_cast<std::uint8_t>(a)) == std::tolower(static_cast<std::uint8_t>(b));
}

} // namespace

auto DialogUtilities::ParseFilterString(const compat::string_view filter) -> std::vector<FileFilterItem> {
    std::vector<FileFilterItem> result;
    if (filter.empty()) {
        return result;
    }

    // Split by '|' delimiter / 以 '|' 分割
    std::vector<std::string> tokens;
    std::size_t start = 0;
    for (std::size_t i = 0; i < filter.size(); ++i) {
        if (filter[i] == '|') {
            tokens.push_back(std::string(filter.substr(start, i - start)));
            start = i + 1;
        }
    }
    tokens.push_back(std::string(filter.substr(start)));

    // Process pairs: tokens[i] is description, tokens[i + 1] is semicolon-separated patterns
    // 成對處理：tokens[i] 為描述，tokens[i + 1] 為樣式
    for (std::size_t i = 0; i + 1 < tokens.size(); i += 2) {
        FileFilterItem item;
        item.description = TrimString(tokens[i]);

        const std::string& patternToken = tokens[i + 1];
        std::size_t pStart = 0;
        for (std::size_t p = 0; p < patternToken.size(); ++p) {
            if (patternToken[p] == ';') {
                const std::string singlePattern = TrimString(compat::string_view(patternToken.data() + pStart, p - pStart));
                if (!singlePattern.empty()) {
                    item.patterns.push_back(singlePattern);
                }
                pStart = p + 1;
            }
        }
        const std::string lastPattern = TrimString(compat::string_view(patternToken.data() + pStart, patternToken.size() - pStart));
        if (!lastPattern.empty()) {
            item.patterns.push_back(lastPattern);
        }

        if (!item.description.empty() || !item.patterns.empty()) {
            result.push_back(std::move(item));
        }
    }

    return result;
}

auto DialogUtilities::MatchesPattern(const compat::string_view fileName, const compat::string_view pattern) -> bool {
    if (pattern.empty()) {
        return fileName.empty();
    }
    if (pattern == "*.*" || pattern == "*") {
        return true;
    }

    // Wildcard matching algorithm supporting '*' and '?' / 通用萬用字元比對演算法 (* 與 ?)
    std::size_t fIdx = 0;
    std::size_t pIdx = 0;
    std::size_t starIdx = std::string::npos;
    std::size_t matchIdx = 0;

    while (fIdx < fileName.size()) {
        if (pIdx < pattern.size() && (pattern[pIdx] == '?' || CharEqualsIgnoreCase(pattern[pIdx], fileName[fIdx]))) {
            ++fIdx;
            ++pIdx;
        } else if (pIdx < pattern.size() && pattern[pIdx] == '*') {
            starIdx = pIdx;
            matchIdx = fIdx;
            ++pIdx;
        } else if (starIdx != std::string::npos) {
            pIdx = starIdx + 1;
            ++matchIdx;
            fIdx = matchIdx;
        } else {
            return false;
        }
    }

    while (pIdx < pattern.size() && pattern[pIdx] == '*') {
        ++pIdx;
    }

    return pIdx == pattern.size();
}

auto DialogUtilities::MatchesFilter(const compat::string_view fileName, const FileFilterItem& item) -> bool {
    if (item.patterns.empty()) {
        return true;
    }
    for (const auto& pat : item.patterns) {
        if (MatchesPattern(fileName, pat)) {
            return true;
        }
    }
    return false;
}

auto DialogUtilities::EnsureExtension(const compat::string_view filePath, const compat::string_view defaultExt) -> std::string {
    std::string path(filePath);
    if (path.empty() || defaultExt.empty()) {
        return path;
    }

    // Locate the last path separator and extension dot / 尋找最後一個路徑分隔符號與副檔名點號
    const std::size_t lastSlash = path.find_last_of("/\\");
    const std::size_t lastDot = path.find_last_of('.');

    // Append default extension if the filename portion has no dot / 若最後一個點在分隔符號之前，表示檔名本身沒有副檔名
    if (lastDot == std::string::npos || (lastSlash != std::string::npos && lastDot < lastSlash)) {
        if (defaultExt.front() != '.') {
            path.push_back('.');
        }
        path.append(defaultExt.data(), defaultExt.size());
    }

    return path;
}

auto DialogUtilities::FormatFileSize(const std::uint64_t bytes) -> std::string {
    constexpr std::uint64_t kb = 1024ULL;
    constexpr std::uint64_t mb = kb * 1024ULL;
    constexpr std::uint64_t gb = mb * 1024ULL;

    if (bytes >= gb) {
        const double val = static_cast<double>(bytes) / static_cast<double>(gb);
        return compat::format("{:.2f} GB", val);
    }
    if (bytes >= mb) {
        const double val = static_cast<double>(bytes) / static_cast<double>(mb);
        return compat::format("{:.2f} MB", val);
    }
    if (bytes >= kb) {
        const double val = static_cast<double>(bytes) / static_cast<double>(kb);
        return compat::format("{:.1f} KB", val);
    }
    return compat::format("{} B", bytes);
}

auto DialogManager::SetDefaultBackendMode(const DialogBackendMode mode) noexcept -> void {
    s_defaultBackendMode = mode;
}

auto DialogManager::GetDefaultBackendMode() noexcept -> DialogBackendMode {
    return s_defaultBackendMode;
}

} // namespace dialogs
} // namespace cppui
