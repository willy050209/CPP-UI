// filepath: src/designer/serialization/JsonParserInternal.hpp
/**
 * @file JsonParserInternal.hpp
 * @brief Lightweight self-contained JSON AST representation, recursive-descent parser,
 *        and deterministic formatter inside the ABI firewall.
 *        輕量級內部自包含 JSON 樹狀表示、遞迴下降解析與確定性格式化 (ABI 防火牆內)。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {
namespace detail {

/// <summary>
/// Internal JSON node kind enumeration.
/// 內部 JSON 節點型別列舉。
/// </summary>
enum class JsonType : std::uint8_t {
    Null = 0,
    Boolean = 1,
    Number = 2,
    String = 3,
    Array = 4,
    Object = 5
};

/// <summary>
/// Internal JSON value node supporting deterministic alphabetical key ordering.
/// 內部 JSON 數值節點，支援依字母順序排列鍵值之確定性輸出。
/// </summary>
class JsonValue {
public:
    using ArrayType = std::vector<JsonValue>;
    using ObjectType = std::map<std::string, JsonValue>; // std::map guarantees deterministic alphabetical key ordering / 保證鍵值依字母嚴格排序

    JsonValue() : m_type(JsonType::Null) {}
    JsonValue(std::nullptr_t) : m_type(JsonType::Null) {}
    JsonValue(bool b) : m_type(JsonType::Boolean), m_bool(b) {}
    JsonValue(std::int32_t num) : m_type(JsonType::Number), m_number(static_cast<double>(num)) {}
    JsonValue(std::int64_t num) : m_type(JsonType::Number), m_number(static_cast<double>(num)) {}
    JsonValue(double num) : m_type(JsonType::Number), m_number(num) {}
    JsonValue(const char* s) : m_type(JsonType::String), m_string(s) {}
    JsonValue(std::string s) : m_type(JsonType::String), m_string(std::move(s)) {}
    JsonValue(ArrayType arr) : m_type(JsonType::Array), m_array(std::move(arr)) {}
    JsonValue(ObjectType obj) : m_type(JsonType::Object), m_object(std::move(obj)) {}

    COMPAT_NODISCARD auto GetType() const noexcept -> JsonType { return m_type; }
    COMPAT_NODISCARD auto IsNull() const noexcept -> bool { return m_type == JsonType::Null; }
    COMPAT_NODISCARD auto IsBoolean() const noexcept -> bool { return m_type == JsonType::Boolean; }
    COMPAT_NODISCARD auto IsNumber() const noexcept -> bool { return m_type == JsonType::Number; }
    COMPAT_NODISCARD auto IsString() const noexcept -> bool { return m_type == JsonType::String; }
    COMPAT_NODISCARD auto IsArray() const noexcept -> bool { return m_type == JsonType::Array; }
    COMPAT_NODISCARD auto IsObject() const noexcept -> bool { return m_type == JsonType::Object; }

    COMPAT_NODISCARD auto AsBool() const noexcept -> bool { return m_bool; }
    COMPAT_NODISCARD auto AsDouble() const noexcept -> double { return m_number; }
    COMPAT_NODISCARD auto AsInt64() const noexcept -> std::int64_t { return static_cast<std::int64_t>(m_number); }
    COMPAT_NODISCARD auto AsInt32() const noexcept -> std::int32_t { return static_cast<std::int32_t>(m_number); }
    COMPAT_NODISCARD auto AsString() const noexcept -> const std::string& { return m_string; }
    COMPAT_NODISCARD auto AsArray() const noexcept -> const ArrayType& { return m_array; }
    COMPAT_NODISCARD auto AsArray() noexcept -> ArrayType& { return m_array; }
    COMPAT_NODISCARD auto AsObject() const noexcept -> const ObjectType& { return m_object; }
    COMPAT_NODISCARD auto AsObject() noexcept -> ObjectType& { return m_object; }

    /// <summary>
    /// Looks up a child value by key in a JSON object.
    /// 於 JSON 物件中依鍵值搜尋子項目。
    /// </summary>
    /// <param name="key">Object key to find. / 欲搜尋之物件鍵值。</param>
    /// <returns>Pointer to JsonValue or nullptr if absent or not an object. / 對應 JsonValue 指標，若不存在或非物件則回傳 nullptr。</returns>
    COMPAT_NODISCARD auto Find(const std::string& key) const noexcept -> const JsonValue* {
        if (m_type != JsonType::Object) return nullptr;
        const auto it = m_object.find(key);
        return (it != m_object.end()) ? &it->second : nullptr;
    }

    /// <summary>
    /// Formats this value as a deterministic JSON string (alphabetical keys, 2-space indent).
    /// 格式化為確定性 JSON 字串 (依鍵值字母排序，縮排 2 格)。
    /// </summary>
    /// <param name="indentLevel">Initial indentation depth. / 起始縮排層級。</param>
    /// <returns>Formatted JSON string. / 格式化 JSON 字串。</returns>
    COMPAT_NODISCARD auto ToString(std::int32_t indentLevel = 0) const -> std::string;

    /// <summary>
    /// Parses JSON text safely, returning structured error diagnostics with line/column on failure.
    /// 解析 JSON 文字字串，遇錯安全傳回結構化錯誤與行號路徑。
    /// </summary>
    /// <param name="jsonText">JSON source text. / JSON 原始文字。</param>
    /// <returns>Parsed JsonValue or DesignerError. / 解析成功之 JsonValue 或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto Parse(compat::string_view jsonText) -> compat::expected<JsonValue, DesignerError>;

private:
    JsonType m_type = JsonType::Null;
    bool m_bool = false;
    double m_number = 0.0;
    std::string m_string;
    ArrayType m_array;
    ObjectType m_object;
};

} // namespace detail
} // namespace designer
} // namespace cppui
