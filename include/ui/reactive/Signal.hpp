// filepath: include/ui/reactive/Signal.hpp
/**
 * @file Signal.hpp
 * @brief Lightweight type-safe reactive property signal supporting change notifications and one-way/two-way UI bindings.
 *        輕量型別安全響應式屬性信號，支援自動變更推播與 UI 屬性單向/雙向綁定。
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"

namespace cppui {
namespace reactive {

/// <summary>
/// Reactive signal subscription connection handle encapsulating a disconnect callback
/// with idempotent manual Disconnect() and status querying.
/// 響應式信號訂閱連線句柄 (Connection)，封裝中斷回呼函式，支援手動 Disconnect() 與連線狀態查詢。
/// </summary>
class Connection {
public:
    /// <summary>
    /// Default constructor creating an inactive connection.
    /// 預設建構子，建立未連線之句柄。
    /// </summary>
    Connection() = default;

    /// <summary>
    /// Constructs an active connection with the given disconnect callback.
    /// 以指定之中斷回呼函式建構活躍連線。
    /// </summary>
    /// <param name="disconnect">Callback invoked upon disconnection. / 中斷連線時呼叫之回呼函式。</param>
    explicit Connection(std::function<void()> disconnect)
        : m_disconnect(std::move(disconnect)), m_connected(true) {}

    Connection(const Connection&) = default;
    auto operator=(const Connection&) -> Connection& = default;

    /// <summary>
    /// Move constructor transferring connection ownership and disengaging the source handle.
    /// 移動建構子，轉移連線所有權並解除來源句柄之活躍狀態。
    /// </summary>
    /// <param name="other">Source connection. / 來源連線。</param>
    Connection(Connection&& other) noexcept
        : m_disconnect(std::exchange(other.m_disconnect, nullptr))
        , m_connected(std::exchange(other.m_connected, false)) {}

    /// <summary>
    /// Move assignment operator transferring connection ownership and disengaging the source handle.
    /// 移動賦值運算子，轉移連線所有權並解除來源句柄之活躍狀態。
    /// </summary>
    /// <param name="other">Source connection. / 來源連線。</param>
    /// <returns>Reference to this Connection. / 當前 Connection 引用。</returns>
    auto operator=(Connection&& other) noexcept -> Connection& {
        if (this != &other) {
            m_disconnect = std::exchange(other.m_disconnect, nullptr);
            m_connected = std::exchange(other.m_connected, false);
        }
        return *this;
    }

    /// <summary>
    /// Actively disconnects the subscription. Idempotent across multiple calls.
    /// 主動中斷信號訂閱。多次呼叫具備等冪性 (Idempotent)。
    /// </summary>
    auto Disconnect() -> void {
        if (m_connected && m_disconnect) {
            auto callback = std::move(m_disconnect);
            m_disconnect = nullptr;
            m_connected = false;
            callback();
        }
    }

    /// <summary>
    /// Queries whether the connection is currently active.
    /// 查詢當前連線是否處於活躍狀態。
    /// </summary>
    /// <returns>True if connected; otherwise false. / 若連線活躍傳回 true。</returns>
    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool {
        return m_connected;
    }

private:
    std::function<void()> m_disconnect;
    bool m_connected = false;
};

/// <summary>
/// RAII scoped signal subscription connection manager that automatically disconnects on destruction.
/// Non-copyable and movable.
/// RAII 作用域信號訂閱連線管理員 (ScopedConnection)，在其生命週期結束 (解構) 時自動中斷訂閱，禁止拷貝，支援移動語意。
/// </summary>
class ScopedConnection {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ScopedConnection() = default;

    /// <summary>
    /// Converting constructor taking ownership of a Connection lifetime.
    /// 從 Connection 轉換建構，接管連線生命週期管理。
    /// </summary>
    /// <param name="connection">Connection to manage. / 欲接管之連線。</param>
    ScopedConnection(Connection connection)
        : m_connection(std::move(connection)) {}

    /// <summary>
    /// Assigns a new Connection, disconnecting any previously managed connection.
    /// 從 Connection 賦值接管連線。
    /// </summary>
    /// <param name="connection">New connection to manage. / 欲接管之新連線。</param>
    /// <returns>Reference to this ScopedConnection. / 當前 ScopedConnection 引用。</returns>
    auto operator=(Connection connection) -> ScopedConnection& {
        m_connection.Disconnect();
        m_connection = std::move(connection);
        return *this;
    }

    /// <summary>
    /// Destructor automatically disconnecting the managed subscription.
    /// 解構子，自動中斷所託管之連線訂閱。
    /// </summary>
    ~ScopedConnection() {
        m_connection.Disconnect();
    }

    ScopedConnection(const ScopedConnection&) = delete;
    auto operator=(const ScopedConnection&) -> ScopedConnection& = delete;

    /// <summary>
    /// Move constructor transferring connection ownership.
    /// 移動建構子，轉移連線所有權。
    /// </summary>
    /// <param name="other">Source ScopedConnection. / 來源 ScopedConnection。</param>
    ScopedConnection(ScopedConnection&& other) noexcept
        : m_connection(std::move(other.m_connection)) {}

    /// <summary>
    /// Move assignment operator disconnecting current connection and taking ownership from other.
    /// 移動賦值運算子，中斷原連線並接管來源連線。
    /// </summary>
    /// <param name="other">Source ScopedConnection. / 來源 ScopedConnection。</param>
    /// <returns>Reference to this ScopedConnection. / 當前 ScopedConnection 引用。</returns>
    auto operator=(ScopedConnection&& other) noexcept -> ScopedConnection& {
        if (this != &other) {
            m_connection.Disconnect();
            m_connection = std::move(other.m_connection);
        }
        return *this;
    }

    /// <summary>
    /// Manually disconnects the managed subscription early.
    /// 手動提前中斷連線。
    /// </summary>
    auto Disconnect() -> void {
        m_connection.Disconnect();
    }

    /// <summary>
    /// Queries whether the managed connection is currently active.
    /// 查詢當前連線是否處於活躍狀態。
    /// </summary>
    /// <returns>True if connected; otherwise false. / 若連線活躍傳回 true。</returns>
    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool {
        return m_connection.IsConnected();
    }

    /// <summary>
    /// Releases ownership of the underlying Connection and cancels automatic disconnection.
    /// 釋出底層 Connection 物件並解除 RAII 自動中斷責任。
    /// </summary>
    /// <returns>Underlying Connection object. / 底層 Connection 物件。</returns>
    auto Release() noexcept -> Connection {
        Connection conn = std::move(m_connection);
        return conn;
    }

private:
    Connection m_connection;
};

/// <summary>
/// Lightweight type-safe reactive property signal supporting automatic change notifications
/// and one-way/two-way UI control property bindings.
/// 輕量型別安全響應式屬性信號 (Signal)，支援值變更時自動推播更新通知與 UI 元件單向/雙向綁定。
/// </summary>
/// <typeparam name="T">Stored value type. / 持有的數值型別。</typeparam>
template <typename T>
class Signal {
public:
    // Full change listener type carrying both new and old values.
    // 完整值變更監聽器型別 (攜帶新舊值)。
    using ChangeListener = std::function<void(const T& newValue, const T& oldValue)>;

    // Single-value listener type carrying only the new value.
    // 單值更新監聽器型別 (僅攜帶新值)。
    using ValueListener = std::function<void(const T& newValue)>;

    /// <summary>
    /// Default constructor initializing value with T{}.
    /// 預設建構子，以 T 的預設值初始化。
    /// </summary>
    Signal() : m_value(T{}) {}

    /// <summary>
    /// Destructor invalidating the internal LifetimeToken so external Connection handles never dangle.
    /// 解構子，自動失效內部 LifetimeToken，使外部持有的 Connection 斷開時不會存取野指標。
    /// </summary>
    ~Signal() {
        m_lifetimeToken.Invalidate();
    }

    /// <summary>
    /// Value constructor initializing the signal with an initial value.
    /// 具值建構子，指定初始值。
    /// </summary>
    /// <param name="initialValue">Initial value. / 初始數值。</param>
    explicit Signal(T initialValue) : m_value(std::move(initialValue)) {}

    /// <summary>
    /// Copy constructor copying only the stored value.
    /// 拷貝建構子，僅複製當前持有的數值。
    /// </summary>
    /// <param name="other">Source Signal. / 來源 Signal。</param>
    Signal(const Signal& other) : m_value(other.m_value) {}

    /// <summary>
    /// Copy assignment operator updating value via Set() and notifying subscribers if changed.
    /// 拷貝賦值運算子，透過 Set() 更新數值並在變更時通知訂閱者。
    /// </summary>
    /// <param name="other">Source Signal. / 來源 Signal。</param>
    /// <returns>Reference to this Signal. / 當前信號物件引用。</returns>
    auto operator=(const Signal& other) -> Signal& {
        if (this != &other) {
            Set(other.m_value);
        }
        return *this;
    }

    /// <summary>
    /// Move constructor transferring value and listeners while invalidating source LifetimeToken.
    /// 移動建構子，轉移數值與監聽器並使來源權杖失效。
    /// </summary>
    /// <param name="other">Source Signal. / 來源 Signal。</param>
    Signal(Signal&& other) noexcept
        : m_value(std::move(other.m_value)),
          m_listeners(std::move(other.m_listeners)),
          m_nextId(other.m_nextId) {
        other.m_lifetimeToken.Invalidate();
        other.m_nextId = 0;
    }

    /// <summary>
    /// Move assignment operator replacing value and listeners while refreshing LifetimeToken.
    /// 移動賦值運算子，更新數值與監聽器並重設生命週期權杖。
    /// </summary>
    /// <param name="other">Source Signal. / 來源 Signal。</param>
    /// <returns>Reference to this Signal. / 當前信號物件引用。</returns>
    auto operator=(Signal&& other) noexcept -> Signal& {
        if (this != &other) {
            m_lifetimeToken.Invalidate();
            m_lifetimeToken = core::LifetimeToken::Create();
            m_value = std::move(other.m_value);
            m_listeners = std::move(other.m_listeners);
            m_nextId = other.m_nextId;
            other.m_lifetimeToken.Invalidate();
            other.m_nextId = 0;
        }
        return *this;
    }

    /// <summary>
    /// Gets a constant reference to the currently stored value.
    /// 取得當前持有的數值常量引用。
    /// </summary>
    /// <returns>Constant reference to value. / 數值常量引用。</returns>
    COMPAT_NODISCARD auto Get() const noexcept -> const T& { return m_value; }

    /// <summary>
    /// Dereference operator, equivalent to Get().
    /// 解引用運算子，等同於 Get()。
    /// </summary>
    /// <returns>Constant reference to value. / 數值常量引用。</returns>
    COMPAT_NODISCARD auto operator*() const noexcept -> const T& { return m_value; }

    /// <summary>
    /// Member access operator returning a pointer to the stored value.
    /// 成員存取運算子。
    /// </summary>
    /// <returns>Constant pointer to value. / 數值指標。</returns>
    COMPAT_NODISCARD auto operator->() const noexcept -> const T* { return &m_value; }

    /// <summary>
    /// Updates the stored value and broadcasts change notifications if the new value differs from the current value.
    /// 設定新數值；若新舊值不相等則廣播變更通知至所有訂閱者。
    /// </summary>
    /// <param name="newValue">New value to assign. / 欲賦予的新數值。</param>
    auto Set(T newValue) -> void {
        if (!(m_value == newValue)) {
            const T old = m_value;
            m_value = std::move(newValue);
            for (const auto& entry : m_listeners | compat::views::filter(
                [](const std::pair<std::size_t, ChangeListener>& item) noexcept -> bool {
                    return static_cast<bool>(item.second);
                }
            )) {
                entry.second(m_value, old);
            }
        }
    }

    /// <summary>
    /// Value assignment operator, equivalent to Set(newValue).
    /// 賦值運算子，等同於 Set(newValue)。
    /// </summary>
    /// <param name="newValue">New value to assign. / 欲賦予的新數值。</param>
    /// <returns>Reference to this Signal. / 當前信號物件引用。</returns>
    auto operator=(T newValue) -> Signal& {
        Set(std::move(newValue));
        return *this;
    }

    /// <summary>
    /// Subscribes to full change notifications (new value and old value).
    /// 訂閱完整變更通知 (帶有新值與舊值)。
    /// </summary>
    /// <param name="listener">Change callback function. / 變更回呼函式。</param>
    /// <returns>Subscription identifier for Unsubscribe(). / 訂閱識別碼 (用於後續 Unsubscribe)。</returns>
    auto Subscribe(ChangeListener listener) -> std::size_t {
        const std::size_t id = ++m_nextId;
        m_listeners.emplace_back(id, std::move(listener));
        return id;
    }

    /// <summary>
    /// Subscribes to single new-value change notifications.
    /// 訂閱單一新值變更通知。
    /// </summary>
    /// <param name="listener">New value callback function. / 新值回呼函式。</param>
    /// <returns>Subscription identifier. / 訂閱識別碼。</returns>
    auto Subscribe(ValueListener listener) -> std::size_t {
        return Subscribe([listener](const T& newVal, const T&) -> void {
            listener(newVal);
        });
    }

    /// <summary>
    /// Subscribes to full change notifications guarded by a LifetimeToken; callback is skipped once invalidated.
    /// 訂閱完整變更通知 (受 LifetimeToken 保護，目標物件銷毀時回呼自動失效)。
    /// </summary>
    /// <param name="token">Target object lifetime token. / 目標物件生命週期權杖。</param>
    /// <param name="listener">Change callback function. / 變更回呼函式。</param>
    /// <returns>Subscription identifier. / 訂閱識別碼。</returns>
    auto Subscribe(core::LifetimeToken token, ChangeListener listener) -> std::size_t {
        return Subscribe([token, listener](const T& newVal, const T& oldVal) -> void {
            if (token.IsAlive()) {
                listener(newVal, oldVal);
            }
        });
    }

    /// <summary>
    /// Subscribes to single new-value change notifications guarded by a LifetimeToken.
    /// 訂閱單一新值變更通知 (受 LifetimeToken 保護)。
    /// </summary>
    /// <param name="token">Target object lifetime token. / 目標物件生命週期權杖。</param>
    /// <param name="listener">New value callback function. / 新值回呼函式。</param>
    /// <returns>Subscription identifier. / 訂閱識別碼。</returns>
    auto Subscribe(core::LifetimeToken token, ValueListener listener) -> std::size_t {
        return Subscribe(token, [listener](const T& newVal, const T&) -> void {
            listener(newVal);
        });
    }

    /// <summary>
    /// Creates an RAII subscription connection for full change notifications.
    /// 建立 RAII 訂閱連線 (完整變更通知)。
    /// </summary>
    /// <param name="listener">Change callback function. / 變更回呼函式。</param>
    /// <returns>Connection instance. / Connection 實例。</returns>
    COMPAT_NODISCARD auto Connect(ChangeListener listener) -> Connection {
        const std::size_t id = Subscribe(std::move(listener));
        const core::LifetimeToken token = m_lifetimeToken;
        Signal* const self = this;
        return Connection([self, token, id]() -> void {
            if (token.IsAlive()) {
                self->Unsubscribe(id);
            }
        });
    }

    /// <summary>
    /// Creates an RAII subscription connection for single new-value notifications.
    /// 建立 RAII 訂閱連線 (單一新值變更通知)。
    /// </summary>
    /// <param name="listener">New value callback function. / 新值回呼函式。</param>
    /// <returns>Connection instance. / Connection 實例。</returns>
    COMPAT_NODISCARD auto Connect(ValueListener listener) -> Connection {
        return Connect([listener](const T& newVal, const T&) -> void {
            listener(newVal);
        });
    }

    /// <summary>
    /// Creates a LifetimeToken-guarded RAII subscription connection for full change notifications.
    /// 建立受 LifetimeToken 保護之 RAII 訂閱連線 (完整變更通知)。
    /// </summary>
    /// <param name="token">Target object lifetime token. / 生命週期權杖。</param>
    /// <param name="listener">Change callback function. / 變更回呼函式。</param>
    /// <returns>Connection instance. / Connection 實例。</returns>
    COMPAT_NODISCARD auto Connect(core::LifetimeToken token, ChangeListener listener) -> Connection {
        const std::size_t id = Subscribe(token, std::move(listener));
        const core::LifetimeToken signalToken = m_lifetimeToken;
        Signal* const self = this;
        return Connection([self, signalToken, id]() -> void {
            if (signalToken.IsAlive()) {
                self->Unsubscribe(id);
            }
        });
    }

    /// <summary>
    /// Creates a LifetimeToken-guarded RAII subscription connection for single new-value notifications.
    /// 建立受 LifetimeToken 保護之 RAII 訂閱連線 (單一新值變更通知)。
    /// </summary>
    /// <param name="token">Target object lifetime token. / 生命週期權杖。</param>
    /// <param name="listener">New value callback function. / 新值回呼函式。</param>
    /// <returns>Connection instance. / Connection 實例。</returns>
    COMPAT_NODISCARD auto Connect(core::LifetimeToken token, ValueListener listener) -> Connection {
        return Connect(token, [listener](const T& newVal, const T&) -> void {
            listener(newVal);
        });
    }

    /// <summary>
    /// Unsubscribes the listener matching the given subscription identifier.
    /// 取消指定識別碼之通知訂閱。
    /// </summary>
    /// <param name="id">Subscription identifier returned by Subscribe(). / Subscribe 所回傳之訂閱識別碼。</param>
    auto Unsubscribe(std::size_t id) -> void {
        const auto it = compat::ranges::find_if(
            m_listeners,
            [id](const std::pair<std::size_t, ChangeListener>& entry) noexcept -> bool {
                return entry.first == id;
            }
        );
        if (it != m_listeners.end()) {
            m_listeners.erase(it);
        }
    }

    /// <summary>
    /// Binds this signal to a target control property callback and immediately applies the current value.
    /// 繫結至目標控制項的屬性更新回呼，並立即套用當前數值。
    /// </summary>
    /// <typeparam name="ControlType">Target control type. / 目標控制項型別。</typeparam>
    /// <typeparam name="Formatter">Formatter callable accepting (ControlType&amp;, const T&amp;). / 格式化轉換與指派函式型別。</typeparam>
    /// <param name="target">Shared pointer to target control. / 目標控制項之 shared_ptr。</param>
    /// <param name="formatter">Formatter callback applying value to control. / 接受 (ControlType&amp;, const T&amp;) 的格式化器。</param>
    /// <returns>Subscription identifier. / 訂閱識別碼。</returns>
    template <typename ControlType, typename Formatter>
    auto Bind(std::shared_ptr<ControlType> target, Formatter formatter) -> std::size_t {
        const std::weak_ptr<ControlType> weakTarget = target;
        // Apply initial value immediately
        // 初始套用一次
        if (target) {
            formatter(*target, m_value);
        }
        return Subscribe([weakTarget, formatter](const T& newVal, const T&) -> void {
            if (const auto locked = weakTarget.lock()) {
                formatter(*locked, newVal);
            }
        });
    }

private:
    T m_value;
    std::vector<std::pair<std::size_t, ChangeListener>> m_listeners;
    std::size_t m_nextId = 0;
    core::LifetimeToken m_lifetimeToken{ core::LifetimeToken::Create() };
};

} // namespace reactive
} // namespace cppui
