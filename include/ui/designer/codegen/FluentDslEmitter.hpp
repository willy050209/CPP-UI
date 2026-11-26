// filepath: include/ui/designer/codegen/FluentDslEmitter.hpp
/**
 * @file FluentDslEmitter.hpp
 * @brief Declarative Fluent RAD DSL hierarchical C++ code emitter.
 *        現代 C++ 宣告式 Fluent RAD DSL 階層程式碼發射器。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/ast/WidgetNode.hpp"
#include "ui/designer/codegen/CodegenTypes.hpp"

namespace cppui {
namespace designer {
namespace codegen {

/// <summary>
/// Declarative Fluent RAD DSL code emitter transforming an AST widget tree
/// into chained declarative C++ DSL snippets.
/// 宣告式 Fluent RAD DSL 程式碼發射器 (FluentDslEmitter)。
/// 將 AST 控制項節點樹轉換為鏈式宣告式 C++ DSL 程式碼片段。
/// </summary>
class CPPUI_API FluentDslEmitter {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    FluentDslEmitter();

    /// <summary>
    /// Destructor defined in .cpp where Impl is complete.
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~FluentDslEmitter();

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    FluentDslEmitter(FluentDslEmitter&& other) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source emitter. / 來源發射器。</param>
    /// <returns>Reference to this emitter. / 本發射器之參考。</returns>
    auto operator=(FluentDslEmitter&& other) noexcept -> FluentDslEmitter&;

    FluentDslEmitter(const FluentDslEmitter&) = delete;
    auto operator=(const FluentDslEmitter&) -> FluentDslEmitter& = delete;

    /// <summary>
    /// Emits Fluent DSL code for a single widget node and its subtree.
    /// 將單一控制項節點 (及其子樹) 發射為 Fluent DSL 程式碼。
    /// </summary>
    /// <param name="node">Target widget node. / 目標節點。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <param name="indentLevel">Starting indentation level. / 起始縮排層級。</param>
    /// <returns>Formatted Fluent DSL C++ string. / 格式化後的 Fluent DSL C++ 字串。</returns>
    COMPAT_NODISCARD auto EmitNode(
        const WidgetNode& node,
        const CodegenOptions& options = CodegenOptions{},
        std::size_t indentLevel = 0
    ) const -> std::string;

    /// <summary>
    /// Emits a complete Fluent DSL source snippet wrapped with namespace and BuildFormUI().
    /// 將整份表單文件發射為包含命名空間與函式包裝的 Fluent DSL 完整片段。
    /// </summary>
    /// <param name="document">Target form document. / 目標表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>Complete C++ source snippet string. / 完整 C++ 原始碼字串。</returns>
    COMPAT_NODISCARD auto EmitDocument(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> std::string;

private:
    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace codegen
} // namespace designer
} // namespace cppui
