// filepath: src/dialogs/FileDialog.cpp
/**
 * @file FileDialog.cpp
 * @brief Implements the abstract FileDialog base class common properties and reset behavior.
 *        實作檔案對話框抽象基底類別 (FileDialog) 通用屬性與重設行為。
 */

#include "ui/dialogs/FileDialog.hpp"

namespace cppui {
namespace dialogs {

FileDialog::FileDialog() {
    Reset();
}

auto FileDialog::SetTitle(const compat::string_view title) -> void {
    m_title = std::string(title);
}

auto FileDialog::SetInitialDirectory(const compat::string_view dir) -> void {
    m_initialDirectory = std::string(dir);
}

auto FileDialog::SetFileName(const compat::string_view name) -> void {
    m_fileName = std::string(name);
}

auto FileDialog::SetFilter(const compat::string_view filter) -> void {
    m_filter = std::string(filter);
}

auto FileDialog::SetDefaultExt(const compat::string_view ext) -> void {
    m_defaultExt = std::string(ext);
}

auto FileDialog::Reset() -> void {
    m_title.clear();
    m_initialDirectory.clear();
    m_fileName.clear();
    m_filter.clear();
    m_filterIndex = 1;
    m_defaultExt.clear();
    m_checkFileExists = false;
    m_checkPathExists = true;
    m_restoreDirectory = false;
    m_backendMode = DialogBackendMode::Auto;
}

} // namespace dialogs
} // namespace cppui
