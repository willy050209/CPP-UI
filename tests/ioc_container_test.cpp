// filepath: tests/ioc_container_test.cpp
/**
 * @file ioc_container_test.cpp
 * @brief Unit tests for the IoC container covering Transient/Singleton lifetimes, dependency resolution, and thread safety.
 *        IoC 控制反轉容器之生命週期 (Transient/Singleton)、依賴解析與執行緒安全單元測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/ioc/IServiceProvider.hpp"
#include "ui/ioc/ServiceCollection.hpp"

namespace {

/// <summary>
/// Sample logger interface for IoC lifetime testing.
/// 用於 IoC 生命週期測試之日誌介面。
/// </summary>
class ILogger {
public:
    virtual ~ILogger() = default;
    virtual auto Log(compat::string_view msg) -> void = 0;
    virtual auto GetCount() const -> std::int32_t = 0;
};

/// <summary>
/// Concrete logger counting invocations.
/// 記錄呼叫次數的具體日誌實作類別。
/// </summary>
class ConsoleLogger : public ILogger {
public:
    auto Log(compat::string_view) -> void override {
        m_count++;
    }

    auto GetCount() const -> std::int32_t override {
        return m_count;
    }

private:
    std::int32_t m_count = 0;
};

/// <summary>
/// Sample user service interface depending on ILogger.
/// 相依於 ILogger 之使用者服務測試介面。
/// </summary>
class IUserService {
public:
    virtual ~IUserService() = default;
    virtual auto GetUserName() -> std::string = 0;
    virtual auto GetLogger() -> std::shared_ptr<ILogger> = 0;
};

/// <summary>
/// Concrete user service implementation receiving injected ILogger.
/// 接收注入 ILogger 的具體使用者服務實作類別。
/// </summary>
class UserServiceImpl : public IUserService {
public:
    explicit UserServiceImpl(std::shared_ptr<ILogger> logger)
        : m_logger(std::move(logger)) {}

    auto GetUserName() -> std::string override {
        if (m_logger) {
            m_logger->Log("Fetching user name");
        }
        return "Alice";
    }

    auto GetLogger() -> std::shared_ptr<ILogger> override {
        return m_logger;
    }

private:
    std::shared_ptr<ILogger> m_logger;
};

/// <summary>
/// Tests Transient service lifetime producing distinct instances per resolution.
/// 測試 Transient 瞬態生命週期每次解析皆產生獨立實例。
/// </summary>
static auto TestTransientLifetime() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試 Transient 瞬態生命週期...");
    ioc::ServiceCollection services;
    services.AddTransient<ILogger, ConsoleLogger>();

    const auto provider = services.BuildServiceProvider();
    assert(provider != nullptr);

    const auto logger1 = provider->GetService<ILogger>();
    const auto logger2 = provider->GetService<ILogger>();

    assert(logger1 != nullptr);
    assert(logger2 != nullptr);
    assert(logger1 != logger2); // Transient services must resolve to distinct instances / 瞬態服務每次解析應獲得獨立新實例

    logger1->Log("Test 1");
    assert(logger1->GetCount() == 1);
    assert(logger2->GetCount() == 0); // Independent state / 各自獨立狀態

    compat::println("  ✔ Transient 生命週期驗證通過！");
}

/// <summary>
/// Tests Singleton service lifetime sharing one instance across resolutions.
/// 測試 Singleton 單例生命週期在多次解析間共享同一實例。
/// </summary>
static auto TestSingletonLifetime() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試 Singleton 單例生命週期...");
    ioc::ServiceCollection services;
    services.AddSingleton<ILogger, ConsoleLogger>();

    const auto provider = services.BuildServiceProvider();
    assert(provider != nullptr);

    const auto logger1 = provider->GetService<ILogger>();
    const auto logger2 = provider->GetService<ILogger>();

    assert(logger1 != nullptr);
    assert(logger2 != nullptr);
    assert(logger1 == logger2); // Singleton services must resolve to the same instance / 單例服務解析應指向同一記憶體實例

    logger1->Log("Test 1");
    assert(logger2->GetCount() == 1); // Shared state / 狀態共享

    compat::println("  ✔ Singleton 生命週期驗證通過！");
}

/// <summary>
/// Tests registering an existing instance as a Singleton service.
/// 測試將現有實例註冊為 Singleton 單例服務。
/// </summary>
static auto TestInstanceSingleton() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試實例單例註冊...");
    const auto existingInstance = std::make_shared<ConsoleLogger>();
    existingInstance->Log("Init");

    ioc::ServiceCollection services;
    services.AddSingleton<ILogger>(existingInstance);

    const auto provider = services.BuildServiceProvider();
    [[maybe_unused]] const auto resolved = provider->GetService<ILogger>();

    assert(resolved == existingInstance);
    assert(resolved->GetCount() == 1);

    compat::println("  ✔ 實例單例註冊驗證通過！");
}

/// <summary>
/// Tests factory registration resolving transitive dependencies from IServiceProvider.
/// 測試使用工廠函式註冊並從 IServiceProvider 解析依賴。
/// </summary>
static auto TestFactoryRegistrationWithDependency() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試帶有依賴注入之工廠註冊...");
    ioc::ServiceCollection services;
    services.AddSingleton<ILogger, ConsoleLogger>();
    services.AddTransient<IUserService>([](ioc::IServiceProvider& sp) -> std::shared_ptr<IUserService> {
        const auto logger = sp.GetRequiredService<ILogger>();
        return std::make_shared<UserServiceImpl>(logger);
    });

    const auto provider = services.BuildServiceProvider();
    [[maybe_unused]] const auto userSvc = provider->GetService<IUserService>();

    assert(userSvc != nullptr);
    assert(userSvc->GetUserName() == "Alice");
    assert(userSvc->GetLogger()->GetCount() == 1); // Logger was injected and invoked / Logger 成功被工廠注入並呼叫

    compat::println("  ✔ 工廠依賴注入解析驗證通過！");
}

/// <summary>
/// Tests querying an unregistered service returns nullptr.
/// 測試查詢未註冊之服務會回傳 nullptr。
/// </summary>
static auto TestUnregisteredService() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試未註冊服務查詢...");
    ioc::ServiceCollection services;
    const auto provider = services.BuildServiceProvider();

    [[maybe_unused]] const auto unknown = provider->GetService<ILogger>();
    assert(unknown == nullptr);

    compat::println("  ✔ 未註冊服務查詢回傳 nullptr 驗證通過！");
}

/// <summary>
/// Tests GetRequiredService behavior for both registered and unregistered services.
/// 測試 GetRequiredService 於已註冊與未註冊服務的行為表現。
/// </summary>
static auto TestGetRequiredServiceBehavior() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試 GetRequiredService 成功與失敗行為...");
    ioc::ServiceCollection services;
    services.AddSingleton<ILogger, ConsoleLogger>();
    const auto provider = services.BuildServiceProvider();

    // Success case
    // 成功案例
    [[maybe_unused]] const auto logger = provider->GetRequiredService<ILogger>();
    assert(logger != nullptr);

    // Failure case: unregistered service safely returns nullptr (logs warning without crashing)
    // 失敗案例：未註冊服務應安全回傳 nullptr（並於控制台輸出警告紀錄，不崩潰）
    [[maybe_unused]] const auto unknown = provider->GetRequiredService<IUserService>();
    assert(unknown == nullptr);

    compat::println("  ✔ GetRequiredService 邊界驗證通過！");
}

/// <summary>
/// Sample database interface for multi-level DI testing.
/// 用於多層相依注入測試之資料庫介面。
/// </summary>
class IDatabase {
public:
    virtual ~IDatabase() = default;
    virtual auto Query() -> std::string = 0;
};

/// <summary>
/// Concrete SQL database mock.
/// 具體 SQL 資料庫模擬實作。
/// </summary>
class SqlDatabase : public IDatabase {
public:
    auto Query() -> std::string override { return "SELECT *"; }
};

/// <summary>
/// Sample repository interface depending on IDatabase.
/// 相依於 IDatabase 之資料倉儲介面。
/// </summary>
class IRepository {
public:
    virtual ~IRepository() = default;
    virtual auto GetData() -> std::string = 0;
};

/// <summary>
/// Concrete repository implementation.
/// 具體資料倉儲實作。
/// </summary>
class DataRepository : public IRepository {
public:
    explicit DataRepository(std::shared_ptr<IDatabase> db) : m_db(std::move(db)) {}
    auto GetData() -> std::string override { return m_db ? m_db->Query() : ""; }

private:
    std::shared_ptr<IDatabase> m_db;
};

/// <summary>
/// Sample application service interface depending on IRepository.
/// 相依於 IRepository 之應用服務介面。
/// </summary>
class IAppService {
public:
    virtual ~IAppService() = default;
    virtual auto Execute() -> std::string = 0;
};

/// <summary>
/// Concrete application service implementation.
/// 具體應用服務實作。
/// </summary>
class AppService : public IAppService {
public:
    explicit AppService(std::shared_ptr<IRepository> repo) : m_repo(std::move(repo)) {}
    auto Execute() -> std::string override { return m_repo ? m_repo->GetData() : ""; }

private:
    std::shared_ptr<IRepository> m_repo;
};

/// <summary>
/// Tests cascading multi-level dependency injection resolution (AppService -> Repository -> Database).
/// 測試多層相依性注入級聯解析 (A -> B -> C)。
/// </summary>
static auto TestMultiLevelDependencyInjection() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試多層相依性注入級聯解析 (A -> B -> C)...");
    ioc::ServiceCollection services;
    services.AddSingleton<IDatabase, SqlDatabase>();
    services.AddTransient<IRepository>([](ioc::IServiceProvider& sp) -> std::shared_ptr<IRepository> {
        return std::make_shared<DataRepository>(sp.GetRequiredService<IDatabase>());
    });
    services.AddTransient<IAppService>([](ioc::IServiceProvider& sp) -> std::shared_ptr<IAppService> {
        return std::make_shared<AppService>(sp.GetRequiredService<IRepository>());
    });

    const auto provider = services.BuildServiceProvider();
    [[maybe_unused]] const auto appSvc = provider->GetRequiredService<IAppService>();

    assert(appSvc != nullptr);
    assert(appSvc->Execute() == "SELECT *");

    compat::println("  ✔ 多層相依性注入解析驗證通過！");
}

/// <summary>
/// Tests concurrent Singleton resolution thread safety across multiple worker threads.
/// 測試 Singleton 於多執行緒環境下並發解析之安全保護。
/// </summary>
static auto TestThreadSafeSingleton() -> void {
    namespace ioc = cppui::ioc;
    compat::println("[Test] 測試 Singleton 於多執行緒環境下並發解析之安全保護...");
    ioc::ServiceCollection services;
    services.AddSingleton<ILogger, ConsoleLogger>();
    const auto provider = services.BuildServiceProvider();

    constexpr std::size_t threadCount = 8;
    std::vector<std::thread> threads;
    std::vector<std::shared_ptr<ILogger>> resolvedLoggers(threadCount);

    for (std::size_t i = 0; i < threadCount; ++i) {
        threads.emplace_back([&, i]() -> void {
            resolvedLoggers[i] = provider->GetRequiredService<ILogger>();
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    // Verify all threads resolved the exact same Singleton instance pointer
    // 驗證所有執行緒解析出同一實例指標
    for (std::size_t i = 1; i < threadCount; ++i) {
        assert(resolvedLoggers[i] != nullptr);
        assert(resolvedLoggers[i] == resolvedLoggers[0]);
    }

    compat::println("  ✔ Singleton 多執行緒並發解析執行緒安全驗證通過！");
}

/// <summary>
/// Covers ServiceCollection template overload null-guard branches and valid registrations.
/// 覆蓋 ServiceCollection 樣板重載之空指標防護與合法註冊分支。
/// </summary>
static auto TestServiceCollectionGuardBranches() -> void {
    namespace ioc = cppui::ioc;
    struct CovSvc final {};
    ioc::ServiceCollection services;

    bool threwNullInstance = false;
    try {
        services.AddSingleton<CovSvc>(std::shared_ptr<CovSvc>{});
    } catch (const std::invalid_argument&) {
        threwNullInstance = true;
    }
    assert(threwNullInstance);

    bool threwNullSingletonFactory = false;
    try {
        services.AddSingleton<CovSvc>(std::function<std::shared_ptr<CovSvc>(ioc::IServiceProvider&)>{});
    } catch (const std::invalid_argument&) {
        threwNullSingletonFactory = true;
    }
    assert(threwNullSingletonFactory);

    bool threwNullTransientFactory = false;
    try {
        services.AddTransient<CovSvc>(std::function<std::shared_ptr<CovSvc>(ioc::IServiceProvider&)>{});
    } catch (const std::invalid_argument&) {
        threwNullTransientFactory = true;
    }
    assert(threwNullTransientFactory);

    services.AddSingleton<CovSvc>(std::make_shared<CovSvc>());
    services.AddSingleton<CovSvc>([](ioc::IServiceProvider&) -> std::shared_ptr<CovSvc> {
        return std::make_shared<CovSvc>();
    });
    services.AddTransient<CovSvc>([](ioc::IServiceProvider&) -> std::shared_ptr<CovSvc> {
        return std::make_shared<CovSvc>();
    });
    const auto provider = services.BuildServiceProvider();
    assert(provider->GetService<CovSvc>() != nullptr);
    compat::println("  ✔ ServiceCollection 樣板空指標防護分支驗證通過！");
}

} // namespace

/// <summary>
/// Entry point executing the IoC container unit test suite.
/// 測試進入點，執行全部 IoC 容器單元測試套件。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==================================================");
    compat::println(" CPPUI IoC Container TDD Unit Test Suite");
    compat::println("==================================================");

    TestTransientLifetime();
    TestSingletonLifetime();
    TestInstanceSingleton();
    TestFactoryRegistrationWithDependency();
    TestUnregisteredService();
    TestGetRequiredServiceBehavior();
    TestMultiLevelDependencyInjection();
    TestThreadSafeSingleton();
    TestServiceCollectionGuardBranches();

    compat::println("==================================================");
    compat::println(" 全部 8 項 IoC 容器單元測試通過！");
    compat::println("==================================================");
    return 0;
}
