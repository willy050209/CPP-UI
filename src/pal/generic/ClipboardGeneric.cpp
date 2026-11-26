// filepath: src/pal/generic/ClipboardGeneric.cpp
/**
 * @file ClipboardGeneric.cpp
 * @brief Implements the generic thread-safe in-memory clipboard.
 *        實作執行緒安全之純記憶體通用剪貼簿。
 */

#include "ClipboardGeneric.hpp"

namespace cppui {
namespace pal {

auto ClipboardGeneric::ContainsText() const -> bool {
    const std::lock_guard<std::mutex> lock(m_mutex);
    return !m_text.empty();
}

auto ClipboardGeneric::GetText() const -> std::string {
    const std::lock_guard<std::mutex> lock(m_mutex);
    return m_text;
}

auto ClipboardGeneric::SetText(const compat::string_view text) -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_text.assign(text.data(), text.size());
}

auto ClipboardGeneric::Clear() -> void {
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_text.clear();
}

} // namespace pal
} // namespace cppui
