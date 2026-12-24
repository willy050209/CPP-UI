// filepath: include/ui/designer/serialization/SchemaVersion.hpp
/**
 * @file SchemaVersion.hpp
 * @brief Semantic schema version constant for CPPUI Designer .cppui.json project files.
 *        CPPUI Designer 專案檔格式語意化版本號常數。
 */

#pragma once

#include "compat/Compat.hpp"

namespace cppui {
namespace designer {

// Current AST and .cppui.json serialization schema specification version
// 目前 AST 與 .cppui.json 序列化 Schema 規格版本
COMPAT_INLINE_VAR constexpr const char* CurrentSchemaVersion = "1.0.0";
// Multi-window / multi-page ProjectDocument .cppui.json schema version
// 多視窗／多頁面 ProjectDocument .cppui.json Schema 規格版本
COMPAT_INLINE_VAR constexpr const char* ProjectSchemaVersion = "2.0.0";

} // namespace designer
} // namespace cppui
