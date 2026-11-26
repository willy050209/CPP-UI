// filepath: src/mvvm/ViewModelBase.cpp
/**
 * @file ViewModelBase.cpp
 * @brief Implements ViewModelBase listener registration and UI-thread-marshalled property change dispatch.
 *        實作 ViewModelBase 的監聽器註冊與自動封送至 UI 執行緒的屬性變更分發機制。
 */

#include "ui/mvvm/ViewModelBase.hpp"
#include "ui/app/Application.hpp"
#include <string>
#include <utility>

namespace cppui {
namespace mvvm {

auto ViewModelBase::AddPropertyChangedHandler(PropertyChangedCallback handler) -> void {
    if (handler) {
        m_handlers.push_back(std::move(handler));
    }
}

auto ViewModelBase::NotifyPropertyChanged(const compat::string_view propertyName) -> void {
    // Marshal notification onto the UI thread when invoked from a background thread
    // 若於背景執行緒呼叫，將屬性名稱複製後自動封送至 UI 主執行緒執行
    if (!app::Application::CheckAccess()) {
        std::string prop(propertyName.data(), propertyName.size());
        app::Application::Post([this, prop = std::move(prop)]() -> void {
            NotifyPropertyChanged(prop);
        });
        return;
    }

    // Dispatch notification to all valid registered listeners
    // 向所有有效之已註冊監聽器分發屬性變更通知
    for (const auto& handler : m_handlers) {
        if (handler) {
            handler(propertyName);
        }
    }
}

} // namespace mvvm
} // namespace cppui
