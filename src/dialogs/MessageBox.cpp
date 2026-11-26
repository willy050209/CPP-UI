// filepath: src/dialogs/MessageBox.cpp
/**
 * @file MessageBox.cpp
 * @brief Implements the modal MessageBox static facade and dual-backend dispatch logic.
 *        實作模態訊息方塊 (MessageBox) 靜態介面與雙後端派送邏輯。
 */

#include "ui/dialogs/MessageBox.hpp"
#include "ui/dialogs/MessageBoxForm.hpp"
#include "Win32DialogService.hpp"
#include <utility>

namespace cppui {
namespace dialogs {

namespace {
// Per-dialog default backend mode override / MessageBox 專屬預設後端模式
DialogBackendMode s_msgBoxBackendMode = DialogBackendMode::Auto;
} // namespace

auto MessageBox::Show(const compat::string_view text) -> app::DialogResult {
    return Show(nullptr, text, "", MessageBoxButtons::OK, MessageBoxIcon::None, MessageBoxDefaultButton::Button1);
}

auto MessageBox::Show(const compat::string_view text, const compat::string_view caption) -> app::DialogResult {
    return Show(nullptr, text, caption, MessageBoxButtons::OK, MessageBoxIcon::None, MessageBoxDefaultButton::Button1);
}

auto MessageBox::Show(const compat::string_view text,
                      const compat::string_view caption,
                      const MessageBoxButtons buttons) -> app::DialogResult {
    return Show(nullptr, text, caption, buttons, MessageBoxIcon::None, MessageBoxDefaultButton::Button1);
}

auto MessageBox::Show(const compat::string_view text,
                      const compat::string_view caption,
                      const MessageBoxButtons buttons,
                      const MessageBoxIcon icon) -> app::DialogResult {
    return Show(nullptr, text, caption, buttons, icon, MessageBoxDefaultButton::Button1);
}

auto MessageBox::Show(const compat::string_view text,
                      const compat::string_view caption,
                      const MessageBoxButtons buttons,
                      const MessageBoxIcon icon,
                      const MessageBoxDefaultButton defaultButton) -> app::DialogResult {
    return Show(nullptr, text, caption, buttons, icon, defaultButton);
}

auto MessageBox::Show(std::shared_ptr<app::Form> owner,
                      const compat::string_view text,
                      const compat::string_view caption,
                      const MessageBoxButtons buttons,
                      const MessageBoxIcon icon,
                      const MessageBoxDefaultButton defaultButton) -> app::DialogResult {
    const DialogBackendMode mode = (s_msgBoxBackendMode != DialogBackendMode::Auto)
                                       ? s_msgBoxBackendMode
                                       : DialogManager::GetDefaultBackendMode();
    return ShowWithMode(mode, std::move(owner), text, caption, buttons, icon, defaultButton);
}

auto MessageBox::ShowWithMode(const DialogBackendMode mode,
                              std::shared_ptr<app::Form> owner,
                              const compat::string_view text,
                              const compat::string_view caption,
                              const MessageBoxButtons buttons,
                              const MessageBoxIcon icon,
                              const MessageBoxDefaultButton defaultButton) -> app::DialogResult {
    DialogBackendMode effectiveMode = mode;
    if (effectiveMode == DialogBackendMode::Auto) {
        effectiveMode = Win32DialogService::IsAvailable()
                            ? DialogBackendMode::Native
                            : DialogBackendMode::BuiltIn;
    }

    if (effectiveMode == DialogBackendMode::Native && Win32DialogService::IsAvailable()) {
        return Win32DialogService::ShowMessageBox(std::move(owner), text, caption, buttons, icon, defaultButton);
    }

    // Fallback to pure CPPUI themed form when BuiltIn is selected or Native is unavailable
    // BuiltIn 或原生不支援時的退回處理
    const auto form = std::make_shared<MessageBoxForm>(text, caption, buttons, icon, defaultButton);
    return form->ShowDialog(std::move(owner));
}

auto MessageBox::SetBackendMode(const DialogBackendMode mode) noexcept -> void {
    s_msgBoxBackendMode = mode;
}

auto MessageBox::GetBackendMode() noexcept -> DialogBackendMode {
    return s_msgBoxBackendMode;
}

} // namespace dialogs
} // namespace cppui
