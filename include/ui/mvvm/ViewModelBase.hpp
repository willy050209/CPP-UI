// filepath: include/ui/mvvm/ViewModelBase.hpp
/**
 * @file ViewModelBase.hpp
 * @brief MVVM base view model class providing property change notification support (INotifyPropertyChanged).
 *        MVVM 視圖模型基底類別，提供屬性變更通知機制 (INotifyPropertyChanged)。
 */

#pragma once

#include "compat/Compat.hpp"
#include <functional>
#include <vector>

namespace cppui {
namespace mvvm {

/// <summary>
/// Base view model class (ViewModelBase) providing property change notifications (aligned with .NET INotifyPropertyChanged / ObservableObject).
/// MVVM 視圖模型基底類別 (ViewModelBase)，提供屬性變更通知機制 (對標 .NET INotifyPropertyChanged / ObservableObject)。
/// </summary>
class ViewModelBase {
public:
    // Callback delegate invoked when a property value changes / 屬性變更通知回呼委派
    using PropertyChangedCallback = std::function<void(compat::string_view)>;

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~ViewModelBase() = default;

    /// <summary>
    /// Registers a property change notification listener.
    /// 註冊屬性變更回呼監聽器。
    /// </summary>
    /// <param name="handler">Callback handler invoked with the changed property name. / 屬性變更處理常式。</param>
    auto AddPropertyChangedHandler(PropertyChangedCallback handler) -> void;

protected:
    /// <summary>
    /// Broadcasts a property change notification (marshalled onto the UI thread when invoked from a background thread).
    /// 廣播屬性變更通知（若於背景執行緒呼叫將自動封送至 UI 主執行緒）。
    /// </summary>
    /// <param name="propertyName">View of the changed property name. / 變更之屬性名稱視圖。</param>
    auto NotifyPropertyChanged(compat::string_view propertyName) -> void;

    /// <summary>
    /// Updates a property storage field and emits a change notification if the value changed.
    /// 設定屬性值並在值改變時自動觸發變更通知。
    /// </summary>
    /// <typeparam name="T">Property value type. / 屬性型別。</typeparam>
    /// <param name="storage">Reference to the backing storage variable. / 存放屬性值的變數引用。</param>
    /// <param name="value">New value to assign. / 新數值。</param>
    /// <param name="propertyName">View of the property name. / 屬性名稱視圖。</param>
    /// <returns>True if the value changed; otherwise false. / 若值有變更傳回 true，否則傳回 false。</returns>
    template <typename T>
    auto SetProperty(T& storage, const T& value, compat::string_view propertyName) -> bool {
        // Suppress notification when the new value equals the current value
        // 若新數值與現值相等則不觸發通知
        if (storage == value) {
            return false;
        }
        storage = value;
        NotifyPropertyChanged(propertyName);
        return true;
    }

private:
    // Registered property changed listeners / 已註冊之屬性變更監聽器列表
    std::vector<PropertyChangedCallback> m_handlers;
};

} // namespace mvvm
} // namespace cppui
