// filepath: include/ui/designer/codegen/CMakeSnippetEmitter.hpp
/**
 * @file CMakeSnippetEmitter.hpp
 * @brief CMake project and target build configuration emitter.
 *        CMake 專案與 Target 建置設定程式碼發射器。
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/codegen/CodegenTypes.hpp"

namespace cppui {
namespace designer {
namespace codegen {

/// <summary>
/// CMake build script emitter generating target snippets and standalone CMakeLists.txt files
/// for generated form code.
/// CMake 構建指令碼發射器 (CMakeSnippetEmitter)。
/// 負責為生成的表單代碼產生可直接納入既有專案或獨立編譯的 CMakeLists.txt 代碼片段。
/// </summary>
class CPPUI_API CMakeSnippetEmitter {
public:
    CMakeSnippetEmitter();
    ~CMakeSnippetEmitter();
    CMakeSnippetEmitter(CMakeSnippetEmitter&& other) noexcept;
    auto operator=(CMakeSnippetEmitter&& other) noexcept -> CMakeSnippetEmitter&;

    CMakeSnippetEmitter(const CMakeSnippetEmitter&) = delete;
    auto operator=(const CMakeSnippetEmitter&) -> CMakeSnippetEmitter& = delete;

    /// <summary>
    /// Emits a target CMake snippet suitable for embedding into an existing CMakeLists.txt.
    /// 發射可嵌入既有 CMakeLists.txt 的 Target 指令碼片段。
    /// </summary>
    /// <param name="document">Form document. / 表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>CMake target snippet string. / CMake 片段字串。</returns>
    COMPAT_NODISCARD auto EmitTargetSnippet(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> std::string;

    /// <summary>
    /// Emits a complete standalone CMakeLists.txt file.
    /// 發射獨立且完整的 CMakeLists.txt 檔案內容。
    /// </summary>
    /// <param name="document">Form document. / 表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>Complete CMakeLists.txt content string. / 完整 CMakeLists.txt 內容字串。</returns>
    COMPAT_NODISCARD auto EmitStandaloneCMakeLists(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> std::string;

    /// <summary>
    /// Emits a complete standalone CMakeLists.txt referencing multiple Form/Page classes.
    /// 發射包含多份 Form/Page 類別原始碼之獨立 CMakeLists.txt。
    /// </summary>
    /// <param name="classNames">Ordered list of class names to include in the executable. / 類別名稱清單。</param>
    /// <param name="options">Project-level codegen options. / 專案級代碼生成選項。</param>
    /// <returns>Complete CMakeLists.txt content string. / 完整 CMakeLists.txt 內容字串。</returns>
    COMPAT_NODISCARD auto EmitMultiDocumentCMakeLists(
        const std::vector<std::string>& classNames,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> std::string;

private:
    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace codegen
} // namespace designer
} // namespace cppui
