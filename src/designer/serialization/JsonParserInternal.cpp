// filepath: src/designer/serialization/JsonParserInternal.cpp
/**
 * @file JsonParserInternal.cpp
 * @brief Implementation of recursive-descent JSON parser and deterministic formatter.
 *        遞迴下降 JSON 解析器與確定性格式化器實作。
 */

#include "designer/serialization/JsonParserInternal.hpp"
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

namespace cppui {
namespace designer {
namespace detail {

namespace {

static auto escapeJsonString(const compat::string_view str) -> std::string {
    std::string out = "\"";
    for (const char ch : str) {
        switch (ch) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<std::uint8_t>(ch) < 0x20U) {
                    std::ostringstream ss;
                    ss << "\\u" << std::hex << std::setfill('0') << std::setw(4)
                       << static_cast<std::int32_t>(static_cast<std::uint8_t>(ch));
                    out += ss.str();
                } else {
                    out += ch;
                }
                break;
        }
    }
    out += "\"";
    return out;
}

class Parser {
public:
    explicit Parser(const compat::string_view text)
        : m_text(text), m_pos(0), m_line(1), m_col(1) {}

    COMPAT_NODISCARD auto Parse() -> compat::expected<JsonValue, DesignerError> {
        skipWhitespace();
        if (m_pos >= m_text.size()) {
            return makeError("Empty JSON input");
        }
        return parseValue().and_then([this](JsonValue val) -> compat::expected<JsonValue, DesignerError> {
            skipWhitespace();
            if (m_pos < m_text.size()) {
                return makeError("Unexpected extra trailing characters after valid JSON root");
            }
            return val;
        });
    }

private:
    COMPAT_NODISCARD auto parseValue() -> compat::expected<JsonValue, DesignerError> {
        skipWhitespace();
        if (m_pos >= m_text.size()) {
            return makeError("Unexpected end of JSON input");
        }

        const char ch = m_text[m_pos];
        if (ch == '{') return parseObject();
        if (ch == '[') return parseArray();
        if (ch == '\"') return parseString();
        if (ch == 't' || ch == 'f') return parseBool();
        if (ch == 'n') return parseNull();
        if (ch == '-' || std::isdigit(static_cast<std::uint8_t>(ch))) return parseNumber();

        return makeError(std::string("Unexpected character: '") + ch + "'");
    }

    COMPAT_NODISCARD auto parseObject() -> compat::expected<JsonValue, DesignerError> {
        m_pos++; // skip '{' / 略過 '{'
        m_col++;
        JsonValue::ObjectType obj;

        while (true) {
            skipWhitespace();
            if (m_pos >= m_text.size()) {
                return makeError("Unterminated object: missing '}'");
            }
            if (m_text[m_pos] == '}') {
                m_pos++;
                m_col++;
                return JsonValue(std::move(obj));
            }

            if (m_text[m_pos] != '\"') {
                return makeError("Expected string key in object");
            }
            auto keyRes = parseRawString();
            if (!keyRes.has_value()) {
                return compat::unexpected(keyRes.error());
            }

            skipWhitespace();
            if (m_pos >= m_text.size() || m_text[m_pos] != ':') {
                return makeError("Expected ':' after object key");
            }
            m_pos++;
            m_col++;

            auto valRes = parseValue();
            if (!valRes.has_value()) {
                return valRes;
            }

            obj[keyRes.value()] = std::move(valRes.value());

            skipWhitespace();
            if (m_pos >= m_text.size()) {
                return makeError("Unterminated object: missing ',' or '}'");
            }
            if (m_text[m_pos] == ',') {
                m_pos++;
                m_col++;
                continue;
            }
            if (m_text[m_pos] == '}') {
                m_pos++;
                m_col++;
                return JsonValue(std::move(obj));
            }
            return makeError("Expected ',' or '}' in object");
        }
    }

    COMPAT_NODISCARD auto parseArray() -> compat::expected<JsonValue, DesignerError> {
        m_pos++; // skip '[' / 略過 '['
        m_col++;
        JsonValue::ArrayType arr;

        while (true) {
            skipWhitespace();
            if (m_pos >= m_text.size()) {
                return makeError("Unterminated array: missing ']'");
            }
            if (m_text[m_pos] == ']') {
                m_pos++;
                m_col++;
                return JsonValue(std::move(arr));
            }

            auto itemRes = parseValue();
            if (!itemRes.has_value()) {
                return itemRes;
            }
            arr.push_back(std::move(itemRes.value()));

            skipWhitespace();
            if (m_pos >= m_text.size()) {
                return makeError("Unterminated array: missing ',' or ']'");
            }
            if (m_text[m_pos] == ',') {
                m_pos++;
                m_col++;
                continue;
            }
            if (m_text[m_pos] == ']') {
                m_pos++;
                m_col++;
                return JsonValue(std::move(arr));
            }
            return makeError("Expected ',' or ']' in array");
        }
    }

    COMPAT_NODISCARD auto parseRawString() -> compat::expected<std::string, DesignerError> {
        m_pos++; // skip opening '"' / 略過起始引號
        m_col++;
        std::string str;

        while (m_pos < m_text.size()) {
            const char ch = m_text[m_pos++];
            m_col++;
            if (ch == '\"') {
                return str;
            }
            if (ch == '\\') {
                if (m_pos >= m_text.size()) {
                    return makeError("Unexpected end of string escape");
                }
                const char esc = m_text[m_pos++];
                m_col++;
                switch (esc) {
                    case '\"': str += '\"'; break;
                    case '\\': str += '\\'; break;
                    case '/':  str += '/';  break;
                    case 'b':  str += '\b'; break;
                    case 'f':  str += '\f'; break;
                    case 'n':  str += '\n'; break;
                    case 'r':  str += '\r'; break;
                    case 't':  str += '\t'; break;
                    default:   str += esc;  break;
                }
            } else {
                str += ch;
            }
        }
        return makeError("Unterminated string");
    }

    COMPAT_NODISCARD auto parseString() -> compat::expected<JsonValue, DesignerError> {
        return parseRawString().transform([](std::string s) -> JsonValue {
            return JsonValue(std::move(s));
        });
    }

    COMPAT_NODISCARD auto parseBool() -> compat::expected<JsonValue, DesignerError> {
        if (m_text.substr(m_pos, 4) == "true") {
            m_pos += 4;
            m_col += 4;
            return JsonValue(true);
        }
        if (m_text.substr(m_pos, 5) == "false") {
            m_pos += 5;
            m_col += 5;
            return JsonValue(false);
        }
        return makeError("Invalid boolean token");
    }

    COMPAT_NODISCARD auto parseNull() -> compat::expected<JsonValue, DesignerError> {
        if (m_text.substr(m_pos, 4) == "null") {
            m_pos += 4;
            m_col += 4;
            return JsonValue(nullptr);
        }
        return makeError("Invalid null token");
    }

    COMPAT_NODISCARD auto parseNumber() -> compat::expected<JsonValue, DesignerError> {
        const std::size_t start = m_pos;
        if (m_text[m_pos] == '-') {
            m_pos++;
            m_col++;
        }
        while (m_pos < m_text.size() && std::isdigit(static_cast<std::uint8_t>(m_text[m_pos]))) {
            m_pos++;
            m_col++;
        }
        if (m_pos < m_text.size() && m_text[m_pos] == '.') {
            m_pos++;
            m_col++;
            while (m_pos < m_text.size() && std::isdigit(static_cast<std::uint8_t>(m_text[m_pos]))) {
                m_pos++;
                m_col++;
            }
        }
        if (m_pos < m_text.size() && (m_text[m_pos] == 'e' || m_text[m_pos] == 'E')) {
            m_pos++;
            m_col++;
            if (m_pos < m_text.size() && (m_text[m_pos] == '+' || m_text[m_pos] == '-')) {
                m_pos++;
                m_col++;
            }
            while (m_pos < m_text.size() && std::isdigit(static_cast<std::uint8_t>(m_text[m_pos]))) {
                m_pos++;
                m_col++;
            }
        }

        const std::string numStr(m_text.substr(start, m_pos - start));
        try {
            const double val = std::stod(numStr);
            return JsonValue(val);
        } catch (...) {
            return makeError("Invalid number format: " + numStr);
        }
    }

    auto skipWhitespace() -> void {
        while (m_pos < m_text.size()) {
            const char ch = m_text[m_pos];
            if (ch == ' ' || ch == '\t' || ch == '\r') {
                m_pos++;
                m_col++;
            } else if (ch == '\n') {
                m_pos++;
                m_line++;
                m_col = 1;
            } else {
                break;
            }
        }
    }

    auto makeError(const std::string& msg) const -> compat::unexpected<DesignerError> {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidJson;
        err.message = msg + " (at line " + std::to_string(m_line) + ", column " + std::to_string(m_col) + ")";
        return compat::unexpected(std::move(err));
    }

    compat::string_view m_text;
    std::size_t m_pos;
    std::size_t m_line;
    std::size_t m_col;
};

} // anonymous namespace

auto JsonValue::ToString(const std::int32_t indentLevel) const -> std::string {
    const std::string indent(static_cast<std::size_t>(indentLevel * 2), ' ');
    const std::string childIndent(static_cast<std::size_t>((indentLevel + 1) * 2), ' ');

    switch (m_type) {
        case JsonType::Null:
            return "null";
        case JsonType::Boolean:
            return m_bool ? "true" : "false";
        case JsonType::Number: {
            if (std::floor(m_number) == m_number && !std::isinf(m_number) && !std::isnan(m_number)) {
                // Omit .0 for integral numbers within int64 range / 若為整數且範圍在 int64 內，避免輸出 .0
                const std::int64_t i = static_cast<std::int64_t>(m_number);
                return std::to_string(i);
            }
            std::ostringstream ss;
            ss << m_number;
            return ss.str();
        }
        case JsonType::String:
            return escapeJsonString(m_string);
        case JsonType::Array: {
            if (m_array.empty()) {
                return "[]";
            }
            std::string out = "[\n";
            for (std::size_t i = 0; i < m_array.size(); ++i) {
                out += childIndent + m_array[i].ToString(indentLevel + 1);
                if (i + 1 < m_array.size()) {
                    out += ",";
                }
                out += "\n";
            }
            out += indent + "]";
            return out;
        }
        case JsonType::Object: {
            if (m_object.empty()) {
                return "{}";
            }
            std::string out = "{\n";
            std::size_t idx = 0;
            for (const auto& kv : m_object) {
                out += childIndent + escapeJsonString(kv.first) + ": " + kv.second.ToString(indentLevel + 1);
                if (idx + 1 < m_object.size()) {
                    out += ",";
                }
                out += "\n";
                idx++;
            }
            out += indent + "}";
            return out;
        }
    }
    return "null";
}

auto JsonValue::Parse(const compat::string_view jsonText) -> compat::expected<JsonValue, DesignerError> {
    Parser p(jsonText);
    return p.Parse();
}

} // namespace detail
} // namespace designer
} // namespace cppui
