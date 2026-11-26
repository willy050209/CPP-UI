// filepath: include/ui/designer/codegen/FormCodegenPipeline.hpp
/**
 * @file FormCodegenPipeline.hpp
 * @brief Top-level orchestration pipeline coordinating FluentDslEmitter, FormClassEmitter,
 *        and CMakeSnippetEmitter for AST-to-C++ code generation and SourceMap tracking.
 *        CPPUI Designer 程式碼生成總體編排管道 (FormCodegenPipeline)。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/codegen/CodegenTypes.hpp"

namespace cppui {
namespace designer {
namespace codegen {

/// <summary>
/// Master form code generation pipeline coordinating FluentDslEmitter, FormClassEmitter,
/// and CMakeSnippetEmitter to provide end-to-end AST transformation and SourceMap tracking.
/// 表單代碼生成主管道 (FormCodegenPipeline)。
/// 統一協調整合 FluentDslEmitter、FormClassEmitter 與 CMakeSnippetEmitter，
/// 提供一站式 AST 代碼轉換與 SourceMap 追蹤服務。
/// </summary>
class CPPUI_API FormCodegenPipeline {
public:
    FormCodegenPipeline();
    ~FormCodegenPipeline();
    FormCodegenPipeline(FormCodegenPipeline&& other) noexcept;
    auto operator=(FormCodegenPipeline&& other) noexcept -> FormCodegenPipeline&;

    FormCodegenPipeline(const FormCodegenPipeline&) = delete;
    auto operator=(const FormCodegenPipeline&) -> FormCodegenPipeline& = delete;

    /// <summary>
    /// Executes the full code generation pipeline for a form document AST,
    /// producing designer.hpp, .hpp, .cpp, Fluent DSL snippet, CMake script, and SourceMap.
    /// 依據表單文件 AST 執行完整代碼生成流程。
    /// 產出 designer.hpp, .hpp, .cpp, Fluent 片段, CMake 腳本與雙向 SourceMap。
    /// </summary>
    /// <param name="document">Form document AST root. / 表單文件 AST 根。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>CodegenResult bundle or structured DesignerError. / 生成結果物件，若失敗則回傳結構化錯誤。</returns>
    COMPAT_NODISCARD auto Generate(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> compat::expected<CodegenResult, DesignerError>;

    /// <summary>
    /// Generates a standalone Fluent DSL code snippet for a widget node and its subtree.
    /// 針對單一控制項節點 (及其子樹) 生成純粹的 Fluent DSL 代碼片段。
    /// </summary>
    /// <param name="rootNode">Target root widget node. / 目標節點。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>Fluent DSL string or structured DesignerError. / Fluent DSL 代碼字串，若失敗則回傳結構化錯誤。</returns>
    COMPAT_NODISCARD auto GenerateFluentSnippet(
        const WidgetNode& rootNode,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> compat::expected<std::string, DesignerError>;

private:
    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace codegen
} // namespace designer
} // namespace cppui
