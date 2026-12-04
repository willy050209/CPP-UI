// filepath: include/ui/designer/codegen/CodegenTypes.hpp
/**
 * @file CodegenTypes.hpp
 * @brief Codegen configuration options, symbol metadata, SourceMap bidirectional index,
 *        and identifier/type mapping helpers for the CPPUI Designer codegen engine.
 *        CPPUI Designer 程式碼生成引擎配置選項、符號資訊與 SourceMap 映射結構。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {
namespace codegen {

/// <summary>
/// Variable and member naming style enumeration.
/// 變數與成員命名風格列舉。
/// </summary>
enum class NamingStyle : std::uint8_t {
    CamelCase,    // e.g. btnSubmit / 例如: btnSubmit
    PascalCase,   // e.g. BtnSubmit / 例如: BtnSubmit
    SnakeCase,    // e.g. btn_submit / 例如: btn_submit
    MemberMStyle  // e.g. m_btnSubmit / 例如: m_btnSubmit
};

/// <summary>
/// Configuration options for the code generation engine.
/// 程式碼生成引擎組態選項 (CodegenOptions)。
/// </summary>
struct CodegenOptions {
    std::size_t indentSpaces = 4;
    bool useTabs = false;
    bool emitComments = true;
    bool elideDefaults = true;
    NamingStyle memberNaming = NamingStyle::MemberMStyle;
    std::string rootNamespace = "my_app";
    std::string formClassName = "MainForm";
    std::string projectName{};
    std::string customBaseClass = ""; // Custom Form base class if non-empty; defaults to "cppui::app::Form" / 若非空自訂基底類別，否則預設 "cppui::app::Form"
    bool emitCMake = true;

    /// <summary>
    /// Gets the indentation string (spaces or tabs) for a given nesting level.
    /// 取得指定縮排層級的空白或 Tab 字串。
    /// </summary>
    /// <param name="level">Zero-based indentation level. / 縮排層級 (從 0 起算)。</param>
    /// <returns>Indentation string. / 縮排字串。</returns>
    COMPAT_NODISCARD auto GetIndent(const std::size_t level) const -> std::string {
        if (useTabs) {
            return std::string(level, '\t');
        }
        return std::string(level * indentSpaces, ' ');
    }
};

/// <summary>
/// Line and column span within generated source code.
/// 程式碼中的原始碼行號與列號範圍 (SourceSpan)。
/// </summary>
struct SourceSpan {
    std::size_t startLine = 0;
    std::size_t endLine = 0;
    std::size_t startCol = 0;
    std::size_t endCol = 0;

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other source span. / 另一個原始碼範圍。</param>
    /// <returns>True if all span bounds match. / 若範圍起迄皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const SourceSpan& other) const noexcept -> bool {
        return startLine == other.startLine && endLine == other.endLine &&
               startCol == other.startCol && endCol == other.endCol;
    }
};

/// <summary>
/// Control node symbol descriptor linking an AST node UUID to generated C++ member/variable names and type.
/// 控制項節點符號描述項 (SymbolInfo)，關聯 AST Node UUID 與生成的 C++ 成員變數名及型別。
/// </summary>
struct SymbolInfo {
    std::string nodeUuid;
    NodeType nodeType = NodeType::Button;
    std::string variableName; // Local variable name (e.g., btnSubmit) / 區域變數名稱
    std::string memberName;   // Member variable name (e.g., m_btnSubmit) / 成員變數名稱
    std::string typeName;     // Qualified C++ class name (e.g., cppui::controls::Button) / 完整 C++ 類別名稱
    SourceSpan spanInDesignerHpp;

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other symbol info. / 另一個符號資訊。</param>
    /// <returns>True if all fields match. / 若所有欄位皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const SymbolInfo& other) const noexcept -> bool {
        return nodeUuid == other.nodeUuid &&
               nodeType == other.nodeType &&
               variableName == other.variableName &&
               memberName == other.memberName &&
               typeName == other.typeName &&
               spanInDesignerHpp == other.spanInDesignerHpp;
    }
};

/// <summary>
/// Bidirectional symbol mapping table linking AST UUIDs, generated variable names, and source line spans.
/// 雙向符號映射表 (SourceMap)，提供 AST UUID ↔ 生成變數名稱 ↔ 原始碼行號範圍之雙向索引。
/// </summary>
class CPPUI_API SourceMap {
public:
    SourceMap() = default;

    /// <summary>
    /// Registers symbol metadata into the bidirectional index.
    /// 註冊符號元資料。
    /// </summary>
    /// <param name="info">Symbol info descriptor. / 符號資訊。</param>
    auto RegisterSymbol(const SymbolInfo& info) -> void;

    /// <summary>
    /// Finds symbol information by AST node UUID.
    /// 依據 AST 節點 UUID 查詢符號資訊。
    /// </summary>
    /// <param name="uuid">Node UUID string. / 節點 UUID 字串。</param>
    /// <returns>Symbol info if found, or nullopt. / 符號資訊，若不存在為 nullopt。</returns>
    COMPAT_NODISCARD auto FindByNodeUuid(compat::string_view uuid) const -> compat::optional<SymbolInfo>;

    /// <summary>
    /// Finds symbol information by local or member variable name.
    /// 依據變數名稱 (區域或成員) 查詢符號資訊。
    /// </summary>
    /// <param name="name">Variable name string. / 變數名稱字串。</param>
    /// <returns>Symbol info if found, or nullopt. / 符號資訊，若不存在為 nullopt。</returns>
    COMPAT_NODISCARD auto FindByVariableName(compat::string_view name) const -> compat::optional<SymbolInfo>;

    /// <summary>
    /// Finds symbol information covering a 1-based line number in the designer header.
    /// 依據行號查詢所在之符號資訊。
    /// </summary>
    /// <param name="line">1-based line number. / 1-based 行號。</param>
    /// <returns>Matching symbol info if found, or nullopt. / 符合行號之符號資訊，若無為 nullopt。</returns>
    COMPAT_NODISCARD auto FindByLine(std::size_t line) const -> compat::optional<SymbolInfo>;

    /// <summary>
    /// Gets all registered symbols.
    /// 取得所有已註冊符號清單。
    /// </summary>
    /// <returns>Const reference to symbol vector. / 符號清單常數引用。</returns>
    COMPAT_NODISCARD auto GetAllSymbols() const noexcept -> const std::vector<SymbolInfo>&;

    /// <summary>
    /// Clears all registered symbols and lookup indices.
    /// 清空所有符號。
    /// </summary>
    auto Clear() noexcept -> void;

private:
    std::vector<SymbolInfo> m_symbols;
    std::map<std::string, std::size_t> m_uuidIndex;
    std::map<std::string, std::size_t> m_varIndex;
    std::map<std::string, std::size_t> m_memberIndex;
};

/// <summary>
/// Aggregated output bundle produced by the code generation pipeline.
/// 程式碼生成綜合結果物件 (CodegenResult)。
/// </summary>
struct CodegenResult {
    std::string designerHeader;   // MainForm.designer.hpp
    std::string userHeader;       // MainForm.hpp
    std::string userSource;       // MainForm.cpp
    std::string fluentDslSnippet; // Standalone Fluent DSL snippet / 獨立 Fluent DSL 片段
    std::string cmakeSnippet;     // CMakeLists.txt build script / CMakeLists.txt 構建腳本
    SourceMap sourceMap;
    std::vector<std::string> warnings;
};

// --- Naming and Type Mapping Helpers / 命名與型別輔助函式 ---

/// <summary>
/// Converts a raw identifier into the specified naming style.
/// 將識別碼轉換為指定命名風格。
/// </summary>
/// <param name="rawName">Raw input identifier. / 原始名稱。</param>
/// <param name="style">Target naming style. / 目標風格。</param>
/// <returns>Formatted identifier string. / 格式化後的識別碼。</returns>
CPPUI_API auto FormatIdentifier(compat::string_view rawName, NamingStyle style) -> std::string;

/// <summary>
/// Gets the fully qualified C++ control type name for a NodeType.
/// 取得控制項節點對應的完整 C++ 型別名稱。
/// </summary>
/// <param name="type">Node type. / 節點型別。</param>
/// <returns>Qualified C++ type name (e.g., "cppui::controls::Button"). / C++ 型別名稱。</returns>
CPPUI_API auto GetWidgetCppType(NodeType type) -> std::string;

/// <summary>
/// Gets the Fluent DSL factory function name for a NodeType.
/// 取得控制項節點對應的 Fluent 工廠函式名稱。
/// </summary>
/// <param name="type">Node type. / 節點型別。</param>
/// <returns>Fluent DSL factory name (e.g., "Button"). / Fluent DSL 工廠名稱。</returns>
CPPUI_API auto GetWidgetDslFactory(NodeType type) -> std::string;

} // namespace codegen
} // namespace designer
} // namespace cppui
