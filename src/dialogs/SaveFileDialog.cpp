// filepath: src/dialogs/SaveFileDialog.cpp
/**
 * @file SaveFileDialog.cpp
 * @brief Implements the SaveFileDialog interface and dual-backend dispatch logic.
 *        實作儲存檔案對話方塊 (SaveFileDialog) 介面與雙後端派送邏輯。
 */

#include "ui/dialogs/SaveFileDialog.hpp"
#include "ui/dialogs/FileDialogForm.hpp"
#include "Win32DialogService.hpp"
#include <utility>

namespace cppui {
namespace dialogs {

SaveFileDialog::SaveFileDialog() {
    Reset();
}

auto SaveFileDialog::Reset() -> void {
    FileDialog::Reset();
    m_overwritePrompt = true;
    m_createPrompt = false;
}

auto SaveFileDialog::ShowDialog(std::shared_ptr<app::Form> owner) -> app::DialogResult {
    DialogBackendMode effectiveMode = (m_backendMode != DialogBackendMode::Auto)
                                          ? m_backendMode
                                          : DialogManager::GetDefaultBackendMode();

    if (effectiveMode == DialogBackendMode::Auto) {
        effectiveMode = Win32DialogService::IsAvailable()
                            ? DialogBackendMode::Native
                            : DialogBackendMode::BuiltIn;
    }

    if (effectiveMode == DialogBackendMode::Native && Win32DialogService::IsAvailable()) {
        return Win32DialogService::ShowSaveFileDialog(
            std::move(owner),
            m_title,
            m_initialDirectory,
            m_fileName,
            m_filter,
            m_filterIndex,
            m_defaultExt,
            m_overwritePrompt,
            m_checkPathExists,
            m_fileName
        );
    }

    // Pure CPPUI form fallback when BuiltIn is selected or Native is unavailable
    // BuiltIn 或原生環境不可用時之純 CPPUI 表單
    const auto form = std::make_shared<FileDialogForm>(
        FileDialogFormMode::Save,
        m_title,
        m_initialDirectory,
        m_fileName,
        m_filter,
        m_filterIndex,
        m_defaultExt,
        false, // multiselect does not apply to save / multiselect 不適用於存檔
        m_overwritePrompt,
        false, // checkFileExists is disabled for new or overwritten save targets / checkFileExists 存檔通常為新檔或覆寫
        m_checkPathExists
    );

    const auto res = form->ShowDialog(std::move(owner));
    if (res == app::DialogResult::OK) {
        m_fileName = std::string(form->GetSelectedFileName());
    }
    return res;
}

} // namespace dialogs
} // namespace cppui
