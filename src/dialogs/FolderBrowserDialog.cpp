// filepath: src/dialogs/FolderBrowserDialog.cpp
/**
 * @file FolderBrowserDialog.cpp
 * @brief Implements the FolderBrowserDialog interface and dual-backend dispatch logic.
 *        實作資料夾瀏覽對話方塊 (FolderBrowserDialog) 介面與雙後端派送邏輯。
 */

#include "ui/dialogs/FolderBrowserDialog.hpp"
#include "ui/dialogs/FileDialogForm.hpp"
#include "Win32DialogService.hpp"
#include <utility>

namespace cppui {
namespace dialogs {

FolderBrowserDialog::FolderBrowserDialog() {
    Reset();
}

auto FolderBrowserDialog::SetTitle(const compat::string_view title) -> void {
    m_title = std::string(title.data(), title.size());
}

auto FolderBrowserDialog::SetInitialDirectory(const compat::string_view dir) -> void {
    m_initialDirectory = std::string(dir.data(), dir.size());
}

auto FolderBrowserDialog::SetSelectedPath(const compat::string_view path) -> void {
    m_selectedPath = std::string(path.data(), path.size());
}

auto FolderBrowserDialog::Reset() -> void {
    m_title.clear();
    m_initialDirectory.clear();
    m_selectedPath.clear();
    m_checkPathExists = true;
    m_backendMode = DialogBackendMode::Auto;
}

auto FolderBrowserDialog::ShowDialog(std::shared_ptr<app::Form> owner) -> app::DialogResult {
    DialogBackendMode effectiveMode = (m_backendMode != DialogBackendMode::Auto)
                                          ? m_backendMode
                                          : DialogManager::GetDefaultBackendMode();

    if (effectiveMode == DialogBackendMode::Auto) {
        effectiveMode = Win32DialogService::IsAvailable()
                            ? DialogBackendMode::Native
                            : DialogBackendMode::BuiltIn;
    }

    const compat::string_view startDir = !m_initialDirectory.empty()
                                             ? compat::string_view(m_initialDirectory)
                                             : compat::string_view(m_selectedPath);

    if (effectiveMode == DialogBackendMode::Native && Win32DialogService::IsAvailable()) {
        return Win32DialogService::ShowFolderBrowserDialog(
            std::move(owner),
            m_title,
            startDir,
            m_checkPathExists,
            m_selectedPath
        );
    }

    // Pure CPPUI form fallback when BuiltIn is selected or Native is unavailable
    // BuiltIn 或原生環境不可用時之純 CPPUI 表單
    const auto form = std::make_shared<FileDialogForm>(
        FileDialogFormMode::SelectFolder,
        m_title,
        startDir,
        m_selectedPath,
        "",
        1U,
        "",
        false,
        false,
        false,
        m_checkPathExists
    );

    const auto res = form->ShowDialog(std::move(owner));
    if (res == app::DialogResult::OK) {
        m_selectedPath = std::string(form->GetSelectedFileName());
    }
    return res;
}

} // namespace dialogs
} // namespace cppui
