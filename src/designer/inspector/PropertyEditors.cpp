// filepath: src/designer/inspector/PropertyEditors.cpp
/**
 * @file PropertyEditors.cpp
 * @brief Implementation of specialized property editor formatting, parsing, and std::from_chars validators.
 *        專屬型別屬性編輯器模型與格式驗證器實作。
 */

#include "ui/designer/inspector/PropertyEditors.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/ast/IdentifierValidator.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace cppui {
namespace designer {
namespace inspector {

namespace {

auto Trim(const compat::string_view sv) -> std::string {
    std::size_t first = 0;
    while (first < sv.size() && std::isspace(static_cast<std::uint8_t>(sv[first]))) {
        ++first;
    }
    if (first >= sv.size()) {
        return "";
    }
    std::size_t last = sv.size() - 1;
    while (last > first && std::isspace(static_cast<std::uint8_t>(sv[last]))) {
        --last;
    }
    return std::string(sv.substr(first, last - first + 1));
}

auto ToLower(std::string s) -> std::string {
    compat::ranges::transform(s, s.begin(), [](const char c) noexcept -> char {
        return static_cast<char>(std::tolower(static_cast<std::uint8_t>(c)));
    });
    return s;
}

auto SplitByCommaOrSpace(const compat::string_view sv) -> std::vector<std::string> {
    std::vector<std::string> tokens;
    std::string current;
    for (const char c : sv) {
        if (c == ',' || std::isspace(static_cast<std::uint8_t>(c))) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(c);
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

// Parses a two-character hexadecimal byte without heap allocation or exceptions
// 解析兩個十六進位字元為位元組，無堆積配置亦無例外
auto ParseHexByte(const char hi, const char lo) noexcept -> std::uint8_t {
    const std::array<char, 2> buf = { hi, lo };
    std::uint8_t value = 0;
    [[maybe_unused]] const auto res = compat::from_chars(buf.data(), buf.data() + buf.size(), value, 16);
    return value;
}

} // anonymous namespace

auto PropertyValidators::ValidateDouble(
    const compat::string_view text,
    const double minVal,
    const double maxVal
) -> ValidationResult {
    const std::string s = Trim(text);
    if (s.empty()) {
        return ValidationResult::Error("Value cannot be empty");
    }

    const std::string lower = ToLower(s);
    if (lower == "nan" || lower == "inf" || lower == "+inf" || lower == "-inf" ||
        lower == "infinity" || lower == "+infinity" || lower == "-infinity") {
        return ValidationResult::Error("NaN or Infinity values are not permitted");
    }

    char* end = nullptr;
    const double val = std::strtod(s.c_str(), &end);
    if (end == s.c_str() || *end != '\0') {
        return ValidationResult::Error("Invalid numeric format: '" + s + "'");
    }

    if (std::isnan(val) || std::isinf(val)) {
        return ValidationResult::Error("Value evaluated to non-finite number");
    }

    if (val < minVal || val > maxVal) {
        std::ostringstream oss;
        oss << "Value " << val << " out of valid range [" << minVal << ", " << maxVal << "]";
        return ValidationResult::Error(oss.str());
    }

    return ValidationResult::Ok();
}

auto PropertyValidators::ValidateInteger(
    const compat::string_view text,
    const std::int64_t minVal,
    const std::int64_t maxVal
) -> ValidationResult {
    const std::string s = Trim(text);
    if (s.empty()) {
        return ValidationResult::Error("Value cannot be empty");
    }

    // std::from_chars does not accept a leading '+'; skip it when followed by a digit
    // std::from_chars 不接受前導 '+' 號；若後接數字則跳過以維持語意一致
    const char* first = s.data();
    const char* const last = s.data() + s.size();
    if (*first == '+' && (first + 1) < last && std::isdigit(static_cast<std::uint8_t>(first[1]))) {
        ++first;
    }

    std::int64_t val = 0;
    const auto [ptr, ec] = compat::from_chars(first, last, val, 10);
    if (ec == std::errc::result_out_of_range) {
        std::ostringstream oss;
        oss << "Integer " << s << " out of valid range [" << minVal << ", " << maxVal << "]";
        return ValidationResult::Error(oss.str());
    }
    if (ec != std::errc{} || ptr != last) {
        return ValidationResult::Error("Invalid integer format: '" + s + "'");
    }

    if (val < minVal || val > maxVal) {
        std::ostringstream oss;
        oss << "Integer " << val << " out of valid range [" << minVal << ", " << maxVal << "]";
        return ValidationResult::Error(oss.str());
    }

    return ValidationResult::Ok();
}

auto PropertyValidators::ValidateDimension(const compat::string_view text) -> ValidationResult {
    return ValidateDouble(text, 0.0, 100000.0);
}

auto PropertyValidators::ValidateThickness(const compat::string_view text) -> ValidationResult {
    const auto tokens = SplitByCommaOrSpace(text);
    if (tokens.empty()) {
        return ValidationResult::Error("Thickness string cannot be empty");
    }
    if (tokens.size() != 1 && tokens.size() != 2 && tokens.size() != 4) {
        return ValidationResult::Error("Thickness requires 1, 2, or 4 numeric values");
    }

    for (const auto& token : tokens) {
        const auto res = ValidateDouble(token, 0.0, 10000.0);
        if (!res.isValid) {
            return res;
        }
    }
    return ValidationResult::Ok();
}

auto PropertyValidators::ValidateColorHex(const compat::string_view text) -> ValidationResult {
    std::string s = Trim(text);
    if (s.empty()) {
        return ValidationResult::Error("Color string cannot be empty");
    }

    if (s[0] == '#') {
        s = s.substr(1);
    }

    if (s.length() != 3 && s.length() != 4 && s.length() != 6 && s.length() != 8) {
        return ValidationResult::Error("Hex color must have 3, 4, 6, or 8 characters (#RGB, #RGBA, #RRGGBB, #AARRGGBB)");
    }

    for (const char c : s) {
        if (!std::isxdigit(static_cast<std::uint8_t>(c))) {
            return ValidationResult::Error("Invalid hex digit in color: " + std::string(1, c));
        }
    }

    return ValidationResult::Ok();
}

auto PropertyValidators::ValidateIdentifier(const compat::string_view name) -> ValidationResult {
    const auto res = IdentifierValidator::ValidateIdentifier(name);
    if (!res.has_value()) {
        return ValidationResult::Error(res.error().message);
    }
    return ValidationResult::Ok();
}

auto PropertyEditorModel::FormatDisplayString(
    const PropertyValue& value,
    const bool isMixed
) -> std::string {
    if (isMixed) {
        return "<Multiple Values>";
    }

    if (value.IsEmpty()) {
        return "";
    }

    if (value.Is<ThemeTokenRef>()) {
        const auto token = value.Get<ThemeTokenRef>().value();
        return "@" + token.tokenName;
    }

    if (value.Is<bool>()) {
        return value.Get<bool>().value() ? "True" : "False";
    }

    if (value.Is<std::int32_t>()) {
        return std::to_string(value.Get<std::int32_t>().value());
    }

    if (value.Is<std::int64_t>()) {
        return std::to_string(value.Get<std::int64_t>().value());
    }

    if (value.Is<double>()) {
        const double d = value.Get<double>().value();
        std::ostringstream oss;
        if (d == std::floor(d) && !std::isinf(d)) {
            oss << static_cast<std::int64_t>(d);
        } else {
            oss << d;
        }
        return oss.str();
    }

    if (value.Is<std::string>()) {
        return value.Get<std::string>().value();
    }

    if (value.Is<core::Thickness>()) {
        const auto th = value.Get<core::Thickness>().value();
        if (th.left == th.top && th.top == th.right && th.right == th.bottom) {
            return std::to_string(static_cast<std::int32_t>(th.left));
        }
        std::ostringstream oss;
        oss << th.left << ", " << th.top << ", " << th.right << ", " << th.bottom;
        return oss.str();
    }

    if (value.Is<core::Color>()) {
        const auto c = value.Get<core::Color>().value();
        std::ostringstream oss;
        oss << "#"
            << std::hex << std::uppercase << std::setfill('0')
            << std::setw(2) << static_cast<std::int32_t>(c.r)
            << std::setw(2) << static_cast<std::int32_t>(c.g)
            << std::setw(2) << static_cast<std::int32_t>(c.b);
        if (c.a != 255) {
            oss << std::setw(2) << static_cast<std::int32_t>(c.a);
        }
        return oss.str();
    }

    if (value.Is<layout::HorizontalAlignment>()) {
        switch (value.Get<layout::HorizontalAlignment>().value()) {
            case layout::HorizontalAlignment::Left:    return "Left";
            case layout::HorizontalAlignment::Center:  return "Center";
            case layout::HorizontalAlignment::Right:   return "Right";
            case layout::HorizontalAlignment::Stretch: return "Stretch";
        }
    }

    if (value.Is<layout::VerticalAlignment>()) {
        switch (value.Get<layout::VerticalAlignment>().value()) {
            case layout::VerticalAlignment::Top:     return "Top";
            case layout::VerticalAlignment::Center:  return "Center";
            case layout::VerticalAlignment::Bottom:  return "Bottom";
            case layout::VerticalAlignment::Stretch: return "Stretch";
        }
    }

    if (value.Is<layout::Orientation>()) {
        return value.Get<layout::Orientation>().value() == layout::Orientation::Horizontal
            ? "Horizontal" : "Vertical";
    }

    if (value.Is<layout::Visibility>()) {
        switch (value.Get<layout::Visibility>().value()) {
            case layout::Visibility::Visible:   return "Visible";
            case layout::Visibility::Hidden:    return "Hidden";
            case layout::Visibility::Collapsed: return "Collapsed";
        }
    }

    return value.ToString();
}

auto PropertyEditorModel::ParseBool(
    const compat::string_view text
) -> compat::expected<PropertyValue, std::string> {
    const std::string s = ToLower(Trim(text));
    if (s == "true" || s == "1" || s == "yes") {
        return PropertyValue(true);
    }
    if (s == "false" || s == "0" || s == "no") {
        return PropertyValue(false);
    }
    return compat::unexpected(std::string("Cannot parse boolean from '") + std::string(text) + "'");
}

auto PropertyEditorModel::ParseNumber(
    const compat::string_view text,
    const bool isInteger
) -> compat::expected<PropertyValue, std::string> {
    if (isInteger) {
        const auto valRes = PropertyValidators::ValidateInteger(text);
        if (!valRes.isValid) {
            return compat::unexpected(valRes.errorMessage);
        }
        const std::string s = Trim(text);
        const char* first = s.data();
        const char* const last = s.data() + s.size();
        if (*first == '+') {
            ++first;
        }
        std::int64_t val = 0;
        const auto [ptr, ec] = compat::from_chars(first, last, val, 10);
        if (ec != std::errc{} || ptr != last) {
            return compat::unexpected("Invalid integer format: '" + s + "'");
        }
        return PropertyValue(static_cast<std::int32_t>(val));
    }

    const auto valRes = PropertyValidators::ValidateDouble(text);
    if (!valRes.isValid) {
        return compat::unexpected(valRes.errorMessage);
    }
    const double val = std::strtod(Trim(text).c_str(), nullptr);
    return PropertyValue(val);
}

auto PropertyEditorModel::ParseThickness(
    const compat::string_view text
) -> compat::expected<PropertyValue, std::string> {
    const auto valRes = PropertyValidators::ValidateThickness(text);
    if (!valRes.isValid) {
        return compat::unexpected(valRes.errorMessage);
    }

    const auto tokens = SplitByCommaOrSpace(text);
    if (tokens.size() == 1) {
        const float v = static_cast<float>(std::strtod(tokens[0].c_str(), nullptr));
        return PropertyValue(core::Thickness(v, v, v, v));
    }
    if (tokens.size() == 2) {
        const float h = static_cast<float>(std::strtod(tokens[0].c_str(), nullptr));
        const float v = static_cast<float>(std::strtod(tokens[1].c_str(), nullptr));
        return PropertyValue(core::Thickness(h, v, h, v));
    }
    if (tokens.size() == 4) {
        const float l = static_cast<float>(std::strtod(tokens[0].c_str(), nullptr));
        const float t = static_cast<float>(std::strtod(tokens[1].c_str(), nullptr));
        const float r = static_cast<float>(std::strtod(tokens[2].c_str(), nullptr));
        const float b = static_cast<float>(std::strtod(tokens[3].c_str(), nullptr));
        return PropertyValue(core::Thickness(l, t, r, b));
    }

    return compat::unexpected(std::string("Invalid thickness component count"));
}

auto PropertyEditorModel::ParseColor(
    const compat::string_view hex
) -> compat::expected<PropertyValue, std::string> {
    const auto valRes = PropertyValidators::ValidateColorHex(hex);
    if (!valRes.isValid) {
        return compat::unexpected(valRes.errorMessage);
    }

    std::string s = Trim(hex);
    if (s[0] == '#') {
        s = s.substr(1);
    }

    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    if (s.length() == 3) {
        r = ParseHexByte(s[0], s[0]);
        g = ParseHexByte(s[1], s[1]);
        b = ParseHexByte(s[2], s[2]);
    } else if (s.length() == 4) {
        r = ParseHexByte(s[0], s[0]);
        g = ParseHexByte(s[1], s[1]);
        b = ParseHexByte(s[2], s[2]);
        a = ParseHexByte(s[3], s[3]);
    } else if (s.length() == 6) {
        r = ParseHexByte(s[0], s[1]);
        g = ParseHexByte(s[2], s[3]);
        b = ParseHexByte(s[4], s[5]);
    } else if (s.length() == 8) {
        r = ParseHexByte(s[0], s[1]);
        g = ParseHexByte(s[2], s[3]);
        b = ParseHexByte(s[4], s[5]);
        a = ParseHexByte(s[6], s[7]);
    }

    return PropertyValue(core::Color{ r, g, b, a });
}

auto PropertyEditorModel::ParseEnum(
    const compat::string_view propName,
    const compat::string_view text
) -> compat::expected<PropertyValue, std::string> {
    const std::string s = Trim(text);
    if (propName == "HorizontalAlignment") {
        if (s == "Left") return PropertyValue(layout::HorizontalAlignment::Left);
        if (s == "Center") return PropertyValue(layout::HorizontalAlignment::Center);
        if (s == "Right") return PropertyValue(layout::HorizontalAlignment::Right);
        if (s == "Stretch") return PropertyValue(layout::HorizontalAlignment::Stretch);
    } else if (propName == "VerticalAlignment") {
        if (s == "Top") return PropertyValue(layout::VerticalAlignment::Top);
        if (s == "Center") return PropertyValue(layout::VerticalAlignment::Center);
        if (s == "Bottom") return PropertyValue(layout::VerticalAlignment::Bottom);
        if (s == "Stretch") return PropertyValue(layout::VerticalAlignment::Stretch);
    } else if (propName == "Orientation") {
        if (s == "Horizontal") return PropertyValue(layout::Orientation::Horizontal);
        if (s == "Vertical") return PropertyValue(layout::Orientation::Vertical);
    } else if (propName == "Visibility") {
        if (s == "Visible") return PropertyValue(layout::Visibility::Visible);
        if (s == "Hidden") return PropertyValue(layout::Visibility::Hidden);
        if (s == "Collapsed") return PropertyValue(layout::Visibility::Collapsed);
    } else if (propName == "FontWeight") {
        if (s == "Thin") return PropertyValue(std::int32_t(100));
        if (s == "ExtraLight") return PropertyValue(std::int32_t(200));
        if (s == "Light") return PropertyValue(std::int32_t(300));
        if (s == "SemiLight") return PropertyValue(std::int32_t(350));
        if (s == "Normal" || s == "Regular") return PropertyValue(std::int32_t(400));
        if (s == "Medium") return PropertyValue(std::int32_t(500));
        if (s == "SemiBold") return PropertyValue(std::int32_t(600));
        if (s == "Bold") return PropertyValue(std::int32_t(700));
        if (s == "ExtraBold") return PropertyValue(std::int32_t(800));
        if (s == "Black") return PropertyValue(std::int32_t(900));
        if (s == "ExtraBlack") return PropertyValue(std::int32_t(950));
    }
    return compat::unexpected("Unknown enum value '" + s + "' for property '" + std::string(propName) + "'");
}

auto PropertyEditorModel::CreateThemeTokenValue(
    const ThemeTokenType tokenType,
    const compat::string_view tokenName
) -> PropertyValue {
    ThemeTokenRef ref;
    ref.tokenType = tokenType;
    ref.tokenName = std::string(tokenName);
    return PropertyValue(std::move(ref));
}

} // namespace inspector
} // namespace designer
} // namespace cppui
