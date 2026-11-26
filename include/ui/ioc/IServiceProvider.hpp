// filepath: include/ui/ioc/IServiceProvider.hpp
/**
 * @file IServiceProvider.hpp
 * @brief Abstract service provider interface delivering runtime type-safe dependency resolution.
 *        服務提供者抽象介面，提供執行期型別安全的依賴解析機制。
 */

#pragma once

#include "compat/Compat.hpp"
#include <memory>
#include <typeinfo>

namespace cppui {
namespace ioc {

/// <summary>
/// Abstract service provider interface (IServiceProvider) for runtime type-safe dependency resolution.
/// 服務提供者抽象介面 (IServiceProvider)，提供執行期型別安全的依賴解析機制。
/// </summary>
class IServiceProvider {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IServiceProvider() = default;

    /// <summary>
    /// Resolves a service pointer by its std::type_info descriptor.
    /// 依據 std::type_info 解析服務指標。
    /// </summary>
    /// <param name="type">Type info descriptor of the requested service interface or implementation. / 服務介面或實作之 type_info 物件。</param>
    /// <returns>Type-erased shared pointer to the resolved service, or nullptr if unregistered. / 指向已解析服務之泛型共享指標，若未註冊則回傳 nullptr。</returns>
    COMPAT_NODISCARD virtual auto GetService(const std::type_info& type) -> std::shared_ptr<void> = 0;

    /// <summary>
    /// Resolves a strongly typed service instance pointer for type T.
    /// 依據型別 T 解析服務實例指標。
    /// </summary>
    /// <typeparam name="T">Target service interface or concrete type. / 目標服務介面或實作型別。</typeparam>
    /// <returns>Shared pointer to the target service type, or nullptr if unregistered. / 指向目標服務型別之 shared_ptr，若未註冊則回傳 nullptr。</returns>
    template <typename T>
    COMPAT_NODISCARD auto GetService() -> std::shared_ptr<T> {
        // Resolve type-erased pointer and cast back to requested service type
        // 解析泛型指標並靜態轉型回目標服務型別
        auto svc = GetService(typeid(T));
        return std::static_pointer_cast<T>(svc);
    }

    /// <summary>
    /// Resolves a required service instance pointer for type T, returning nullptr if unregistered.
    /// 依據型別 T 解析必要服務，若未註冊則回傳 nullptr。
    /// </summary>
    /// <typeparam name="T">Target service type. / 目標服務型別。</typeparam>
    /// <returns>Shared pointer to the target service type, or nullptr if unregistered. / 指向目標服務型別之 shared_ptr，若未註冊則回傳 nullptr。</returns>
    template <typename T>
    COMPAT_NODISCARD auto GetRequiredService() -> std::shared_ptr<T> {
        auto svc = GetService<T>();
        return svc;
    }
};

} // namespace ioc
} // namespace cppui
