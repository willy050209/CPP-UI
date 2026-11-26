// filepath: include/ui/designer/codegen/FormClassEmitter.hpp
/**
 * @file FormClassEmitter.hpp
 * @brief Form partial-class / code-behind code emitter generating
 *        ClassName.designer.hpp, ClassName.hpp, and ClassName.cpp.
 *        表單 Partial Class / Code-Behind 代碼發射器 (產出 designer.hpp, .hpp 與 .cpp)。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/codegen/CodegenTypes.hpp"

namespace cppui {
namespace designer {
namespace codegen {

/// <summary>
/// Form class emitter responsible for generating designer-managed headers (ClassName.designer.hpp)
/// and user code-behind templates (ClassName.hpp / ClassName.cpp).
/// 表單類別發射器 (FormClassEmitter)。
/// 負責產出分離式設計器代碼 (ClassName.designer.hpp) 與使用者邏輯樣板 (ClassName.hpp / ClassName.cpp)。
/// </summary>
class CPPUI_API FormClassEmitter {
public:
    FormClassEmitter();
    ~FormClassEmitter();
    FormClassEmitter(FormClassEmitter&& other) noexcept;
    auto operator=(FormClassEmitter&& other) noexcept -> FormClassEmitter&;

    FormClassEmitter(const FormClassEmitter&) = delete;
    auto operator=(const FormClassEmitter&) -> FormClassEmitter& = delete;

    /// <summary>
    /// Emits ClassName.designer.hpp containing member widget pointers, InitializeComponent(),
    /// and virtual event handler stubs.
    /// 發射 ClassName.designer.hpp (設計器管理標頭檔)。
    /// 包含成員控制項指標宣告、InitializeComponent() 拓撲組裝與虛擬事件處理常式宣告。
    /// </summary>
    /// <param name="document">Form document. / 表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <param name="outSourceMap">Optional SourceMap populated with member declarations. / 可選的 SourceMap 輸出，用於追蹤行號與符號位置。</param>
    /// <returns>Generated designer header source string. / 標頭檔內容字串。</returns>
    COMPAT_NODISCARD auto EmitDesignerHeader(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{},
        SourceMap* outSourceMap = nullptr
    ) const -> std::string;

    /// <summary>
    /// Emits ClassName.hpp (user custom form class header template).
    /// 發射 ClassName.hpp (使用者自訂類別標頭檔樣板)。
    /// </summary>
    /// <param name="document">Form document. / 表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>Generated user header source string. / 標頭檔內容字串。</returns>
    COMPAT_NODISCARD auto EmitUserHeader(
        const FormDocumentNode& document,
        const CodegenOptions& options = CodegenOptions{}
    ) const -> std::string;

    /// <summary>
    /// Emits ClassName.cpp (user custom form class source template) containing constructor
    /// calling InitializeComponent() and event handler skeletons.
    /// 發射 ClassName.cpp (使用者實作檔樣板)。
    /// 包含呼叫 InitializeComponent() 的建構子與事件處理常式骨架。
    /// </summary>
    /// <param name="document">Form document. / 表單文件。</param>
    /// <param name="options">Codegen options. / 代碼生成選項。</param>
    /// <returns>Generated user source string. / 實作檔內容字串。</returns>
    COMPAT_NODISCARD auto EmitUserSource(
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
