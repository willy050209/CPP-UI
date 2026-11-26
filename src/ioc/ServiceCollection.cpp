// filepath: src/ioc/ServiceCollection.cpp
/**
 * @file ServiceCollection.cpp
 * @brief Implements ServiceCollection Pimpl storage and thread-safe ServiceProvider resolution.
 *        實作 ServiceCollection 之 Pimpl 私有儲存與執行緒安全的 ServiceProvider 依賴解析。
 */

#include "ui/ioc/ServiceCollection.hpp"
#include <mutex>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>
#include <utility>

namespace cppui {
namespace ioc {

namespace {

/// <summary>
/// Thread-safe concrete implementation of IServiceProvider backed by an immutable descriptor snapshot.
/// 以不可變描述項快照為基礎的執行緒安全 IServiceProvider 具體實作。
/// </summary>
class ServiceProviderImpl final : public IServiceProvider {
public:
    /// <summary>
    /// Constructs a service provider from a descriptor snapshot.
    /// 依據服務描述項快照建構服務提供者。
    /// </summary>
    /// <param name="descriptors">Map of type index to service descriptors. / 型別索引至服務描述項之映射表。</param>
    explicit ServiceProviderImpl(std::unordered_map<std::type_index, ServiceCollection::ServiceDescriptor> descriptors)
        : m_descriptors(std::move(descriptors)) {}

    /// <summary>
    /// Resolves a service instance according to its registered lifetime policy.
    /// 依據已註冊的生命週期策略解析服務實例。
    /// </summary>
    /// <param name="type">Requested service type info. / 請求解析的服務型別資訊。</param>
    /// <returns>Resolved type-erased shared pointer, or nullptr if not registered. / 已解析之泛型共享指標，若未註冊則回傳 nullptr。</returns>
    COMPAT_NODISCARD auto GetService(const std::type_info& type) -> std::shared_ptr<void> override {
        const std::type_index idx(type);
        const auto it = m_descriptors.find(idx);
        if (it == m_descriptors.end()) {
            return nullptr;
        }

        auto& desc = it->second;
        if (desc.lifetime == ServiceLifetime::Singleton) {
            // Double-checked creation protected by mutex for singleton thread safety
            // 以互斥鎖保護單例實例延遲建構，確保多執行緒安全
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!desc.singletonInstance && desc.factory) {
                desc.singletonInstance = desc.factory(*this);
            }
            return desc.singletonInstance;
        }

        // Transient lifetime creates a fresh instance per resolution
        // 瞬態生命週期每次請求皆重新建構實例
        if (desc.factory) {
            return desc.factory(*this);
        }
        return nullptr;
    }

private:
    // Registered service descriptors snapshot / 已註冊服務描述項快照
    std::unordered_map<std::type_index, ServiceCollection::ServiceDescriptor> m_descriptors;
    // Mutex synchronizing singleton initialization / 同步單例初始化之互斥鎖
    std::mutex m_mutex;
};

} // anonymous namespace

/// <summary>
/// Private implementation state for ServiceCollection.
/// ServiceCollection 之私有實作狀態結構。
/// </summary>
struct ServiceCollection::Impl final {
    // Map of registered service type indices to descriptors / 已註冊服務型別索引至描述項之映射表
    std::unordered_map<std::type_index, ServiceDescriptor> descriptors;
};

ServiceCollection::ServiceCollection()
    : m_impl(std::make_unique<Impl>()) {
}

ServiceCollection::~ServiceCollection() = default;

ServiceCollection::ServiceCollection(ServiceCollection&&) noexcept = default;

auto ServiceCollection::operator=(ServiceCollection&&) noexcept -> ServiceCollection& = default;

auto ServiceCollection::RegisterDescriptor(
    const std::type_info& type,
    const ServiceLifetime lifetime,
    ServiceFactory factory,
    std::shared_ptr<void> instance
) -> void {
    // Guard against moved-from state / 防護已移動後之無效狀態
    if (!m_impl) {
        throw std::runtime_error("ServiceCollection::RegisterDescriptor: ServiceCollection is in a moved-from state.");
    }

    ServiceDescriptor desc;
    desc.lifetime = lifetime;
    desc.factory = std::move(factory);
    desc.singletonInstance = std::move(instance);
    m_impl->descriptors[std::type_index(type)] = std::move(desc);
}

auto ServiceCollection::BuildServiceProvider() -> std::shared_ptr<IServiceProvider> {
    // Guard against moved-from state / 防護已移動後之無效狀態
    if (!m_impl) {
        throw std::runtime_error("ServiceCollection::BuildServiceProvider: ServiceCollection is in a moved-from state.");
    }

    // Pass a copy of descriptors so the provider remains isolated from future collection mutations
    // 傳遞描述項副本，確保建構出的提供者不受後續集合修改影響
    return std::make_shared<ServiceProviderImpl>(m_impl->descriptors);
}

} // namespace ioc
} // namespace cppui
