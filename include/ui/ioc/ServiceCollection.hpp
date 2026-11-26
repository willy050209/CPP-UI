// filepath: include/ui/ioc/ServiceCollection.hpp
/**
 * @file ServiceCollection.hpp
 * @brief IoC service collection class for registering application dependencies, factories, and lifetimes.
 *        Employs the Pimpl idiom with compat::propagate_const to isolate container internals.
 *        IoC 服務集合類別，用於註冊應用程式相依性、工廠與生命週期管理。
 *        採用結合 compat::propagate_const 之 Pimpl 慣用語法隔離容器內部實作細節。
 */

#pragma once

#include "compat/Compat.hpp"
#include "IServiceProvider.hpp"
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <typeinfo>
#include <utility>

namespace cppui {
namespace ioc {

/// <summary>
/// Service lifetime policy enumeration.
/// 服務生命週期模式列舉。
/// </summary>
enum class ServiceLifetime : std::uint8_t {
    // Creates a new instance on every resolution request / 每次請求皆建立新實例
    Transient,
    // Creates and shares a single instance across the provider / 應用程式內僅建立單一共享實例
    Singleton
};

/// <summary>
/// Service collection container (ServiceCollection) for registering dependencies and building an immutable IServiceProvider.
/// 服務集合 (ServiceCollection)，用於註冊應用程式依賴項目與服務工廠，並構建不可變之 IServiceProvider。
/// </summary>
class ServiceCollection {
public:
    // Type-erased service factory callback alias / 泛型擦除之服務工廠函式型別別名
    using ServiceFactory = std::function<std::shared_ptr<void>(IServiceProvider&)>;

    /// <summary>
    /// Service registration descriptor storing lifetime, factory, and cached singleton instance.
    /// 服務註冊描述項，儲存生命週期策略、工廠函式與快取之單例實例。
    /// </summary>
    struct ServiceDescriptor {
        // Configured lifetime policy / 配置的生命週期策略
        ServiceLifetime lifetime{ ServiceLifetime::Transient };
        // Factory callback used to construct instances / 用於建構實例的工廠回呼
        ServiceFactory factory{};
        // Cached instance for singleton lifetime / 單例生命週期之快取實例
        std::shared_ptr<void> singletonInstance{};
    };

    /// <summary>
    /// Constructs an empty service collection.
    /// 建構空白服務集合。
    /// </summary>
    ServiceCollection();

    /// <summary>
    /// Destroys the service collection (defined out-of-line for complete Impl type).
    /// 解構服務集合（於實作檔中定義以滿足完整 Impl 型別需求）。
    /// </summary>
    ~ServiceCollection();

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    ServiceCollection(ServiceCollection&&) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <returns>Reference to this ServiceCollection. / 自身 ServiceCollection 引用。</returns>
    auto operator=(ServiceCollection&&) noexcept -> ServiceCollection&;

    ServiceCollection(const ServiceCollection&) = delete;
    auto operator=(const ServiceCollection&) -> ServiceCollection& = delete;

    /// <summary>
    /// Registers a singleton service mapping TInterface to concrete TImplementation.
    /// 註冊單例服務 (Singleton)，將介面 TInterface 映射至具體實作 TImplementation。
    /// </summary>
    /// <typeparam name="TInterface">Target service interface type. / 目標介面型別。</typeparam>
    /// <typeparam name="TImplementation">Concrete implementation type with a default constructor. / 目標實作型別，必須具備無參數預設建構子。</typeparam>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    template <typename TInterface, typename TImplementation>
    auto AddSingleton() -> ServiceCollection& {
        auto factory = [](IServiceProvider&) -> std::shared_ptr<void> {
            return std::make_shared<TImplementation>();
        };
        RegisterDescriptor(typeid(TInterface), ServiceLifetime::Singleton, std::move(factory), nullptr);
        return *this;
    }

    /// <summary>
    /// Registers a concrete singleton service.
    /// 註冊具體類別單例服務 (Singleton)。
    /// </summary>
    /// <typeparam name="TService">Target concrete service type. / 目標服務型別。</typeparam>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    template <typename TService>
    auto AddSingleton() -> ServiceCollection& {
        return AddSingleton<TService, TService>();
    }

    /// <summary>
    /// Registers an existing instance as a singleton service.
    /// 註冊現有實例單例服務 (Singleton)。
    /// </summary>
    /// <typeparam name="TService">Target service type. / 目標服務型別。</typeparam>
    /// <param name="instance">Pre-constructed service instance smart pointer (must not be null). / 預先建構之服務實例智慧指標，不可為空。</param>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    /// <exception cref="std::invalid_argument">Thrown when instance is null. / 當 instance 為空指標時擲出。</exception>
    template <typename TService>
    auto AddSingleton(std::shared_ptr<TService> instance) -> ServiceCollection& {
        // Fail-fast null instance validation / 提早驗證實例指標不可為空
        if (!instance) {
            throw std::invalid_argument("ServiceCollection::AddSingleton: instance cannot be null.");
        }
        auto factory = [instance](IServiceProvider&) -> std::shared_ptr<void> {
            return instance;
        };
        RegisterDescriptor(typeid(TService), ServiceLifetime::Singleton, std::move(factory), std::move(instance));
        return *this;
    }

    /// <summary>
    /// Registers a singleton service using a custom factory callback.
    /// 透過工廠函數註冊單例服務 (Singleton)。
    /// </summary>
    /// <typeparam name="TService">Target service type. / 目標服務型別。</typeparam>
    /// <param name="factory">Custom factory callback creating the service (must not be empty). / 建立服務之自訂工廠函數，不可為空。</param>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    /// <exception cref="std::invalid_argument">Thrown when factory is empty. / 當 factory 未持有有效回呼時擲出。</exception>
    template <typename TService>
    auto AddSingleton(std::function<std::shared_ptr<TService>(IServiceProvider&)> factory) -> ServiceCollection& {
        // Fail-fast null factory validation / 提早驗證工廠函式不可為空
        if (!factory) {
            throw std::invalid_argument("ServiceCollection::AddSingleton: factory cannot be null.");
        }
        auto erasedFactory = [factory](IServiceProvider& sp) -> std::shared_ptr<void> {
            return factory(sp);
        };
        RegisterDescriptor(typeid(TService), ServiceLifetime::Singleton, std::move(erasedFactory), nullptr);
        return *this;
    }

    /// <summary>
    /// Registers a transient service mapping TInterface to concrete TImplementation.
    /// 註冊瞬態服務 (Transient)，每次解析皆透過預設建構子產生全新實例。
    /// </summary>
    /// <typeparam name="TInterface">Target service interface type. / 目標介面型別。</typeparam>
    /// <typeparam name="TImplementation">Concrete implementation type. / 目標實作型別。</typeparam>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    template <typename TInterface, typename TImplementation>
    auto AddTransient() -> ServiceCollection& {
        auto factory = [](IServiceProvider&) -> std::shared_ptr<void> {
            return std::make_shared<TImplementation>();
        };
        RegisterDescriptor(typeid(TInterface), ServiceLifetime::Transient, std::move(factory), nullptr);
        return *this;
    }

    /// <summary>
    /// Registers a concrete transient service.
    /// 註冊具體類別瞬態服務 (Transient)。
    /// </summary>
    /// <typeparam name="TService">Target concrete service type. / 目標服務型別。</typeparam>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    template <typename TService>
    auto AddTransient() -> ServiceCollection& {
        return AddTransient<TService, TService>();
    }

    /// <summary>
    /// Registers a transient service using a custom factory callback.
    /// 透過工廠函數註冊瞬態服務 (Transient)。
    /// </summary>
    /// <typeparam name="TService">Target service type. / 目標服務型別。</typeparam>
    /// <param name="factory">Custom factory callback creating the service (must not be empty). / 建立服務之自訂工廠函數，不可為空。</param>
    /// <returns>Reference to this ServiceCollection for fluent chaining. / ServiceCollection 引用，支援鏈式呼叫。</returns>
    /// <exception cref="std::invalid_argument">Thrown when factory is empty. / 當 factory 未持有有效回呼時擲出。</exception>
    template <typename TService>
    auto AddTransient(std::function<std::shared_ptr<TService>(IServiceProvider&)> factory) -> ServiceCollection& {
        // Fail-fast null factory validation / 提早驗證工廠函式不可為空
        if (!factory) {
            throw std::invalid_argument("ServiceCollection::AddTransient: factory cannot be null.");
        }
        auto erasedFactory = [factory](IServiceProvider& sp) -> std::shared_ptr<void> {
            return factory(sp);
        };
        RegisterDescriptor(typeid(TService), ServiceLifetime::Transient, std::move(erasedFactory), nullptr);
        return *this;
    }

    /// <summary>
    /// Builds and returns an immutable service provider snapshot from current registrations.
    /// 構建並回傳不可變之服務提供者 (ServiceProvider)。
    /// </summary>
    /// <returns>Shared pointer to the constructed IServiceProvider. / 不可變的 IServiceProvider 智慧指標。</returns>
    COMPAT_NODISCARD auto BuildServiceProvider() -> std::shared_ptr<IServiceProvider>;

private:
    /// <summary>
    /// Stores a type-erased service descriptor inside the Pimpl state.
    /// 將泛型擦除之服務描述項儲存至 Pimpl 內部狀態。
    /// </summary>
    /// <param name="type">Service type info key. / 服務型別資訊鍵值。</param>
    /// <param name="lifetime">Configured lifetime policy. / 配置的生命週期策略。</param>
    /// <param name="factory">Type-erased factory callback. / 泛型擦除工廠回呼。</param>
    /// <param name="instance">Optional pre-built singleton instance. / 可選之預建構單例實例。</param>
    auto RegisterDescriptor(
        const std::type_info& type,
        ServiceLifetime lifetime,
        ServiceFactory factory,
        std::shared_ptr<void> instance
    ) -> void;

    // Forward declaration of private implementation / 私有實作前置宣告
    struct Impl;
    // Deep-const Pimpl handle isolating descriptor map / 隔離描述項映射表之深常數 Pimpl 控制代碼
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace ioc
} // namespace cppui
