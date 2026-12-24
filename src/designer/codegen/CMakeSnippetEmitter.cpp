// filepath: src/designer/codegen/CMakeSnippetEmitter.cpp
/**
 * @file CMakeSnippetEmitter.cpp
 * @brief Implementation of CMakeSnippetEmitter generating CMake target and standalone project scripts.
 *        CMake 專案與 Target 建置設定程式碼發射器實作。
 */

#include "ui/designer/codegen/CMakeSnippetEmitter.hpp"
#include <cctype>
#include <cstdint>
#include <sstream>

namespace cppui {
namespace designer {
namespace codegen {

namespace {

COMPAT_NODISCARD static auto resolveClassName(const CodegenOptions& options) -> std::string {
    return options.formClassName.empty() ? std::string("MainForm") : options.formClassName;
}

COMPAT_NODISCARD static auto sanitizeCMakeIdentifier(
    const compat::string_view raw,
    const compat::string_view fallback
) -> std::string {
    std::string sanitized{};
    sanitized.reserve(raw.size());
    for (const char ch : raw) {
        const std::uint8_t uch = static_cast<std::uint8_t>(ch);
        if (std::isalnum(uch) != 0 || ch == '_' || ch == '-' || ch == '.') {
            sanitized.push_back(ch);
        } else {
            sanitized.push_back('_');
        }
    }
    if (sanitized.empty()) {
        return std::string(fallback);
    }
    if (std::isdigit(static_cast<std::uint8_t>(sanitized.front())) != 0) {
        sanitized.insert(sanitized.begin(), '_');
    }
    return sanitized;
}

COMPAT_NODISCARD static auto resolveProjectName(
    const CodegenOptions& options,
    const compat::string_view className
) -> std::string {
    const std::string fallback = std::string(className) + "App";
    if (options.projectName.empty()) {
        return sanitizeCMakeIdentifier(fallback, "MainFormApp");
    }
    return sanitizeCMakeIdentifier(options.projectName, fallback);
}

COMPAT_NODISCARD static auto resolveIncludePrefix(const CodegenOptions& options) -> std::string {
    if (options.rootNamespace.empty()) {
        return "include/";
    }
    return "include/" + options.rootNamespace + "/";
}

} // namespace

struct CMakeSnippetEmitter::Impl {
    static auto emitTargetSnippetInternal(
        [[maybe_unused]] const FormDocumentNode& document,
        const CodegenOptions& options
    ) -> std::string {
        const std::string className = resolveClassName(options);
        const std::string includePrefix = resolveIncludePrefix(options);

        std::ostringstream ss{};
        ss << "# =============================================================================\n"
           << "# Target Definition for " << className << "\n"
           << "# =============================================================================\n"
           << "add_executable(" << className << "\n"
           << "    " << includePrefix << className << ".hpp\n"
           << "    " << includePrefix << className << ".designer.hpp\n"
           << "    src/" << className << ".cpp\n"
           << "    src/main.cpp\n"
           << ")\n\n"
           << "target_include_directories(" << className << " PRIVATE\n"
           << "    \"${CMAKE_CURRENT_SOURCE_DIR}/include\"\n";
        if (!options.rootNamespace.empty()) {
            ss << "    \"${CMAKE_CURRENT_SOURCE_DIR}/include/" << options.rootNamespace << "\"\n";
        }
        ss << ")\n\n"
           << "target_link_libraries(" << className << " PRIVATE CppUI::CppUI)\n"
           << "target_compile_features(" << className << " PRIVATE cxx_std_23)\n";

        return ss.str();
    }

    static auto emitMultiDocumentCMakeListsInternal(
        const std::vector<std::string>& classNames,
        const CodegenOptions& options
    ) -> std::string {
        const std::string fallbackName = classNames.empty() ? resolveClassName(options) : classNames.front();
        const std::string targetName = resolveProjectName(options, fallbackName);
        const std::string includePrefix = resolveIncludePrefix(options);

        std::ostringstream ss{};
        ss << "cmake_minimum_required(VERSION 3.23)\n\n"
           << "if(POLICY CMP0091)\n"
           << "    cmake_policy(SET CMP0091 NEW)\n"
           << "endif()\n"
           << "set(CMAKE_MSVC_RUNTIME_LIBRARY \"MultiThreaded$<$<CONFIG:Debug>:Debug>DLL\")\n\n"
           << "project(" << targetName << " LANGUAGES CXX)\n\n"
           << "set(CMAKE_CXX_STANDARD 23)\n"
           << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n"
           << "set(CMAKE_CXX_EXTENSIONS OFF)\n\n"
           << "# Embed CPPUI Framework via FetchContent / 透過 FetchContent 嵌入 CPPUI 框架\n"
           << "include(FetchContent)\n\n"
           << "set(CPPUI_GIT_REPOSITORY \"https://github.com/willy050209/CPP-UI.git\" CACHE STRING \"CPPUI Git repository URL\")\n"
           << "set(CPPUI_GIT_TAG \"master\" CACHE STRING \"CPPUI Git tag or branch\")\n\n"
           << "set(CPPUI_BUILD_DESIGNER OFF CACHE BOOL \"\" FORCE)\n"
           << "set(CPPUI_BUILD_TESTS OFF CACHE BOOL \"\" FORCE)\n"
           << "set(CPPUI_BUILD_EXAMPLES OFF CACHE BOOL \"\" FORCE)\n"
           << "set(CPPUI_BUILD_DESIGNER_TOOL OFF CACHE BOOL \"\" FORCE)\n\n"
           << "FetchContent_Declare(\n"
           << "    cppui\n"
           << "    GIT_REPOSITORY \"${CPPUI_GIT_REPOSITORY}\"\n"
           << "    GIT_TAG \"${CPPUI_GIT_TAG}\"\n"
           << "    GIT_SHALLOW TRUE\n"
           << ")\n"
           << "FetchContent_MakeAvailable(cppui)\n\n"
           << "add_executable(" << targetName << "\n";
        for (const auto& cls : classNames) {
            ss << "    " << includePrefix << cls << ".hpp\n"
               << "    " << includePrefix << cls << ".designer.hpp\n"
               << "    src/" << cls << ".cpp\n";
        }
        ss << "    src/main.cpp\n"
           << ")\n\n"
           << "target_include_directories(" << targetName << " PRIVATE\n"
           << "    \"${CMAKE_CURRENT_SOURCE_DIR}/include\"\n";
        if (!options.rootNamespace.empty()) {
            ss << "    \"${CMAKE_CURRENT_SOURCE_DIR}/include/" << options.rootNamespace << "\"\n";
        }
        ss << ")\n\n"
           << "target_link_libraries(" << targetName << " PRIVATE CppUI::CppUI)\n"
           << "target_compile_features(" << targetName << " PRIVATE cxx_std_23)\n\n"
           << "if(EXISTS \"${CMAKE_CURRENT_SOURCE_DIR}/assets\")\n"
           << "    add_custom_command(TARGET " << targetName << " POST_BUILD\n"
           << "        COMMAND ${CMAKE_COMMAND} -E copy_directory\n"
           << "            \"${CMAKE_CURRENT_SOURCE_DIR}/assets\"\n"
           << "            \"$<TARGET_FILE_DIR:" << targetName << ">/assets\"\n"
           << "    )\n"
           << "endif()\n";

        return ss.str();
    }

    static auto emitStandaloneCMakeListsInternal(
        [[maybe_unused]] const FormDocumentNode& document,
        const CodegenOptions& options
    ) -> std::string {
        return emitMultiDocumentCMakeListsInternal({ resolveClassName(options) }, options);
    }
};

CMakeSnippetEmitter::CMakeSnippetEmitter() : m_impl(std::make_unique<Impl>()) {}
CMakeSnippetEmitter::~CMakeSnippetEmitter() = default;
CMakeSnippetEmitter::CMakeSnippetEmitter(CMakeSnippetEmitter&& other) noexcept = default;
auto CMakeSnippetEmitter::operator=(CMakeSnippetEmitter&& other) noexcept -> CMakeSnippetEmitter& = default;

auto CMakeSnippetEmitter::EmitTargetSnippet(
    const FormDocumentNode& document,
    const CodegenOptions& options
) const -> std::string {
    return m_impl->emitTargetSnippetInternal(document, options);
}

auto CMakeSnippetEmitter::EmitStandaloneCMakeLists(
    const FormDocumentNode& document,
    const CodegenOptions& options
) const -> std::string {
    return m_impl->emitStandaloneCMakeListsInternal(document, options);
}

auto CMakeSnippetEmitter::EmitMultiDocumentCMakeLists(
    const std::vector<std::string>& classNames,
    const CodegenOptions& options
) const -> std::string {
    return m_impl->emitMultiDocumentCMakeListsInternal(classNames, options);
}

} // namespace codegen
} // namespace designer
} // namespace cppui
