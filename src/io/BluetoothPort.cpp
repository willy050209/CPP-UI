// filepath: src/io/BluetoothPort.cpp
/**
 * @file BluetoothPort.cpp
 * @brief Implements the cross-platform Classic Bluetooth RFCOMM component with deep-const Pimpl,
 *        fail-fast validation, Client/Server modes, and auto-coordinated UI-thread event dispatch.
 *        實作跨平台 Classic Bluetooth RFCOMM 元件，包含深常數 Pimpl、快速失敗驗證、Client/Server 模式與自動背景監聽。
 */

#include "ui/io/BluetoothPort.hpp"
#include "ui/app/Application.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace cppui {
namespace io {

namespace {

/// <summary>
/// Reads bytes sequentially from a Bluetooth transport until delimiter or maxBytes limit is reached.
/// 逐位元組自藍牙傳輸讀取資料，直至遇到換行分隔字串或達到上限。
/// </summary>
/// <param name="transport">Connected Bluetooth transport. / 已連線之藍牙傳輸。</param>
/// <param name="delimiter">Line delimiter string. / 換行分隔字串。</param>
/// <param name="timeoutMs">Read timeout per call in ms. / 單次讀取逾時毫秒數。</param>
/// <param name="maxBytes">Maximum bytes allowed. / 最大累積位元組數。</param>
/// <returns>Line string without trailing delimiter, or IoError. / 不含分隔符之文字行或錯誤。</returns>
auto ReadLineFromBluetooth(
    IBluetoothTransport& transport,
    const std::string& delimiter,
    const std::uint32_t timeoutMs,
    const std::size_t maxBytes
) -> compat::expected<std::string, IoError> {
    if (maxBytes == 0U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "maxBytes must be greater than zero."));
    }
    std::string line;
    std::uint8_t byteBuf = 0U;
    while (line.size() < maxBytes) {
        const auto res = transport.Read(compat::span<std::uint8_t>(&byteBuf, 1U), timeoutMs);
        if (!res.has_value()) {
            return compat::unexpected(res.error());
        }
        if (*res == 0U) {
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Bluetooth ReadLine timed out."));
        }
        line.push_back(static_cast<char>(byteBuf));
        if (line.size() >= delimiter.size() &&
            line.compare(line.size() - delimiter.size(), delimiter.size(), delimiter) == 0) {
            line.erase(line.size() - delimiter.size());
            return line;
        }
    }
    return line;
}

} // namespace

/// <summary>
/// Shared callback container keeping Bluetooth event handlers decoupled from object moves.
/// 共享回呼容器結構，確保物件移動或解構時背景執行緒與 UI 任務不存取懸空指標。
/// </summary>
struct BluetoothCallbackState final {
    mutable std::mutex mutex;
    core::LifetimeToken token{ core::LifetimeToken::Create() };
    std::vector<BluetoothPort::DataReceivedHandler>      dataHandlers;
    std::vector<BluetoothPort::ErrorReceivedHandler>     errorHandlers;
    std::vector<BluetoothPort::ConnectionChangedHandler> connectionHandlers;

    /// <summary>
    /// Posts received data to the UI thread using a handler snapshot.
    /// 透過快照將接收資料派送至 UI 執行緒。
    /// </summary>
    /// <param name="payload">Received bytes. / 收到之位元組。</param>
    auto PostData(std::vector<std::uint8_t> payload) -> void {
        std::vector<BluetoothPort::DataReceivedHandler> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex);
            snapshot = dataHandlers;
        }
        if (snapshot.empty()) {
            return;
        }
        cppui::app::Application::Post(token, [snapshot = std::move(snapshot), payload = std::move(payload)]() -> void {
            for (const auto& handler : snapshot) {
                handler(payload);
            }
        });
    }

    /// <summary>
    /// Posts an asynchronous I/O error to the UI thread.
    /// 將非同步 I/O 錯誤派送至 UI 執行緒。
    /// </summary>
    /// <param name="err">Error descriptor. / 錯誤描述結構。</param>
    auto PostError(IoError err) -> void {
        std::vector<BluetoothPort::ErrorReceivedHandler> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex);
            snapshot = errorHandlers;
        }
        if (snapshot.empty()) {
            return;
        }
        cppui::app::Application::Post(token, [snapshot = std::move(snapshot), err = std::move(err)]() -> void {
            for (const auto& handler : snapshot) {
                handler(err);
            }
        });
    }

    /// <summary>
    /// Posts a connection state change notification to the UI thread.
    /// 將連線狀態變更通知派送至 UI 執行緒。
    /// </summary>
    /// <param name="connected">True when connected; false when disconnected. / true 表已連線，false 表斷線。</param>
    auto PostConnection(const bool connected) -> void {
        std::vector<BluetoothPort::ConnectionChangedHandler> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex);
            snapshot = connectionHandlers;
        }
        if (snapshot.empty()) {
            return;
        }
        cppui::app::Application::Post(token, [snapshot = std::move(snapshot), connected]() -> void {
            for (const auto& handler : snapshot) {
                handler(connected);
            }
        });
    }

    /// <summary>
    /// Checks whether at least one data received callback is registered.
    /// 檢查是否已註冊資料接收回呼。
    /// </summary>
    /// <returns>True if handlers exist. / 若存在回呼則回傳 true。</returns>
    COMPAT_NODISCARD auto HasDataHandlers() const -> bool {
        std::lock_guard<std::mutex> lock(mutex);
        return !dataHandlers.empty();
    }
};

/// <summary>
/// Private Pimpl implementation owning Bluetooth config, transport, and background receive worker.
/// BluetoothPort 私有 Pimpl 實作結構，封裝藍牙組態、底層傳輸與背景讀取執行緒。
/// </summary>
struct BluetoothPort::Impl final {
    BluetoothConfig                          config;
    std::shared_ptr<IBluetoothTransport>     transport;
    std::shared_ptr<BluetoothCallbackState>  callbacks;
    mutable std::mutex                       stateMutex;
    std::atomic<bool>                        stopRequested{ false };
    std::atomic<bool>                        isBgListening{ false };
    std::thread                              listenerThread;

    /// <summary>
    /// Constructs Impl with the provided transport instance.
    /// 以指定底層藍牙傳輸實例建構 Impl。
    /// </summary>
    /// <param name="t">Non-null transport instance. / 非空傳輸指標。</param>
    explicit Impl(std::unique_ptr<IBluetoothTransport> t)
        : transport(std::move(t))
        , callbacks(std::make_shared<BluetoothCallbackState>()) {}

    /// <summary>
    /// Starts the background receive thread if connected and not already running.
    /// 若已連線且尚未啟動監聽，建立背景接收執行緒。
    /// </summary>
    auto StartListenerIfNeeded() -> compat::expected<void, IoError> {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (!transport->IsConnected()) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not connected."));
        }
        if (isBgListening.load(std::memory_order_acquire)) {
            return {};
        }
        if (listenerThread.joinable()) {
            listenerThread.join();
        }
        stopRequested.store(false, std::memory_order_release);
        isBgListening.store(true, std::memory_order_release);

        const std::uint32_t pollTimeoutMs = (std::max)(
            std::uint32_t{10U},
            (std::min)(config.readTimeoutMs, std::uint32_t{50U})
        );
        const auto tr = transport;
        const auto cb = callbacks;
        auto* const stopFlag = &stopRequested;
        auto* const listenFlag = &isBgListening;

        listenerThread = std::thread([tr, cb, stopFlag, listenFlag, pollTimeoutMs]() -> void {
            std::array<std::uint8_t, 1024U> readBuf{};
            while (!stopFlag->load(std::memory_order_acquire) && tr->IsConnected()) {
                const auto res = tr->Read(compat::span<std::uint8_t>(readBuf.data(), readBuf.size()), pollTimeoutMs);
                if (stopFlag->load(std::memory_order_acquire)) {
                    break;
                }
                if (res.has_value()) {
                    if (*res > 0U) {
                        std::vector<std::uint8_t> chunk(readBuf.begin(), readBuf.begin() + static_cast<std::ptrdiff_t>(*res));
                        cb->PostData(std::move(chunk));
                    }
                    continue;
                }
                const IoError& err = res.error();
                if (err.code == IoErrorCode::Timeout) {
                    continue;
                }
                if (err.code == IoErrorCode::Disconnected || err.code == IoErrorCode::Cancelled) {
                    tr->Disconnect();
                    cb->PostConnection(false);
                    break;
                }
                cb->PostError(err);
                if (!tr->IsConnected()) {
                    cb->PostConnection(false);
                    break;
                }
            }
            listenFlag->store(false, std::memory_order_release);
        });
        return {};
    }

    /// <summary>
    /// Stops and joins the background receive thread outside stateMutex.
    /// 通知並於無鎖狀態下等待背景接收執行緒結束。
    /// </summary>
    auto StopListener() -> void {
        std::thread toJoin;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            stopRequested.store(true, std::memory_order_release);
            if (listenerThread.joinable()) {
                toJoin = std::move(listenerThread);
            }
        }
        if (toJoin.joinable()) {
            toJoin.join();
        }
        isBgListening.store(false, std::memory_order_release);
    }

    /// <summary>
    /// Disconnects the transport and joins the background receive thread.
    /// 中斷底層傳輸並等待背景接收執行緒結束。
    /// </summary>
    /// <returns>True if a connected session was closed. / 若先前為已連線狀態則回傳 true。</returns>
    auto DisconnectAll() -> bool {
        stopRequested.store(true, std::memory_order_release);
        const bool wasConnected = transport->IsConnected();
        if (transport->IsConnected() || transport->IsListening()) {
            transport->Disconnect();
        }
        StopListener();
        return wasConnected;
    }
};

BluetoothPort::BluetoothPort()
    : m_impl(std::make_unique<Impl>(CreateDefaultBluetoothTransport())) {}

BluetoothPort::BluetoothPort(const compat::string_view deviceAddress, const std::uint8_t channel)
    : m_impl(std::make_unique<Impl>(CreateDefaultBluetoothTransport())) {
    SetDeviceAddress(deviceAddress);
    SetChannel(channel);
}

BluetoothPort::BluetoothPort(std::unique_ptr<IBluetoothTransport> transport) {
    if (!transport) {
        throw std::invalid_argument("BluetoothPort: transport cannot be null.");
    }
    m_impl = std::make_unique<Impl>(std::move(transport));
}

BluetoothPort::~BluetoothPort() {
    if (m_impl) {
        m_impl->callbacks->token.Invalidate();
        (void)m_impl->DisconnectAll();
    }
}

BluetoothPort::BluetoothPort(BluetoothPort&& other) noexcept = default;

auto BluetoothPort::operator=(BluetoothPort&& other) noexcept -> BluetoothPort& {
    if (this != &other) {
        if (m_impl) {
            m_impl->callbacks->token.Invalidate();
            (void)m_impl->DisconnectAll();
        }
        m_impl = std::move(other.m_impl);
    }
    return *this;
}

auto BluetoothPort::GetDeviceAddress() const noexcept -> compat::string_view {
    return m_impl ? compat::string_view(m_impl->config.deviceAddress) : compat::string_view();
}

auto BluetoothPort::SetDeviceAddress(const compat::string_view address) -> void {
    if (!address.empty()) {
        const auto parsed = IoUtilities::ParseBluetoothAddress(address);
        if (!parsed.has_value()) {
            throw std::invalid_argument(parsed.error().message);
        }
        if (m_impl) {
            std::lock_guard<std::mutex> lock(m_impl->stateMutex);
            m_impl->config.deviceAddress = IoUtilities::FormatBluetoothAddress(*parsed);
        }
        return;
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.deviceAddress.clear();
    }
}

auto BluetoothPort::GetDeviceName() const noexcept -> compat::string_view {
    return m_impl ? compat::string_view(m_impl->config.deviceName) : compat::string_view();
}

auto BluetoothPort::SetDeviceName(const compat::string_view name) -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.deviceName.assign(name.data(), name.size());
    }
}

auto BluetoothPort::GetChannel() const noexcept -> std::uint8_t {
    return m_impl ? m_impl->config.channel : 0U;
}

auto BluetoothPort::SetChannel(const std::uint8_t channel) -> void {
    if (channel > 30U) {
        throw std::invalid_argument("BluetoothPort::SetChannel: RFCOMM channel must be in range 0..30.");
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.channel = channel;
    }
}

auto BluetoothPort::GetRole() const noexcept -> BluetoothRole {
    return m_impl ? m_impl->config.role : BluetoothRole::Client;
}

auto BluetoothPort::SetRole(const BluetoothRole role) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.role = role;
    }
}

auto BluetoothPort::GetReadTimeoutMs() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->config.readTimeoutMs : 0U;
}

auto BluetoothPort::SetReadTimeoutMs(const std::uint32_t timeoutMs) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.readTimeoutMs = timeoutMs;
    }
}

auto BluetoothPort::GetWriteTimeoutMs() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->config.writeTimeoutMs : 0U;
}

auto BluetoothPort::SetWriteTimeoutMs(const std::uint32_t timeoutMs) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.writeTimeoutMs = timeoutMs;
    }
}

auto BluetoothPort::GetNewLine() const noexcept -> compat::string_view {
    return m_impl ? compat::string_view(m_impl->config.newLine) : compat::string_view();
}

auto BluetoothPort::SetNewLine(const compat::string_view newLine) -> void {
    if (newLine.empty()) {
        throw std::invalid_argument("BluetoothPort::SetNewLine: newLine cannot be empty.");
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.newLine.assign(newLine.data(), newLine.size());
    }
}

auto BluetoothPort::Open() -> compat::expected<void, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    if (GetRole() == BluetoothRole::Server) {
        const auto res = Listen();
        if (!res.has_value()) {
            return compat::unexpected(res.error());
        }
        return {};
    }
    return Connect();
}

auto BluetoothPort::Connect() -> compat::expected<void, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    std::string addr;
    std::uint8_t ch = 1U;
    std::uint32_t timeoutMs = 500U;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        if (m_impl->transport->IsConnected()) {
            return compat::unexpected(IoError::Make(IoErrorCode::AlreadyOpen, "BluetoothPort is already connected."));
        }
        addr = m_impl->config.deviceAddress;
        ch = m_impl->config.channel;
        timeoutMs = m_impl->config.readTimeoutMs;
    }
    if (addr.empty()) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Bluetooth device address cannot be empty."));
    }
    if (ch == 0U || ch > 30U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Client RFCOMM channel must be in range 1..30."));
    }
    const auto res = m_impl->transport->Connect(addr, ch, timeoutMs);
    if (!res.has_value()) {
        return res;
    }
    m_impl->callbacks->PostConnection(true);
    if (m_impl->callbacks->HasDataHandlers()) {
        (void)m_impl->StartListenerIfNeeded();
    }
    return {};
}

auto BluetoothPort::Connect(const compat::string_view address, const std::uint8_t channel) -> compat::expected<void, IoError> {
    SetDeviceAddress(address);
    SetChannel(channel);
    SetRole(BluetoothRole::Client);
    return Connect();
}

auto BluetoothPort::Listen() -> compat::expected<std::uint8_t, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    std::uint8_t ch = 1U;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        ch = m_impl->config.channel;
    }
    return Listen(ch);
}

auto BluetoothPort::Listen(const std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    SetChannel(channel);
    SetRole(BluetoothRole::Server);
    const auto res = m_impl->transport->Listen(channel);
    if (!res.has_value()) {
        return res;
    }
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.channel = *res;
    }
    return *res;
}

auto BluetoothPort::Accept(const std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    if (!m_impl->transport->IsListening()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not listening."));
    }
    const auto res = m_impl->transport->Accept(timeoutMs);
    if (!res.has_value()) {
        return res;
    }
    m_impl->callbacks->PostConnection(true);
    if (m_impl->callbacks->HasDataHandlers()) {
        (void)m_impl->StartListenerIfNeeded();
    }
    return res;
}

auto BluetoothPort::Disconnect() -> void {
    if (!m_impl) {
        return;
    }
    const bool wasConnected = m_impl->DisconnectAll();
    if (wasConnected) {
        m_impl->callbacks->PostConnection(false);
    }
}

auto BluetoothPort::Close() -> void {
    Disconnect();
}

auto BluetoothPort::IsConnected() const noexcept -> bool {
    return m_impl && m_impl->transport->IsConnected();
}

auto BluetoothPort::IsListening() const noexcept -> bool {
    return m_impl && m_impl->transport->IsListening();
}

auto BluetoothPort::IsOpen() const noexcept -> bool {
    return IsConnected() || IsListening();
}

auto BluetoothPort::GetLocalAddress() const -> std::string {
    return m_impl ? m_impl->transport->GetLocalAddress() : std::string();
}

auto BluetoothPort::GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> {
    return m_impl ? m_impl->transport->GetRemoteDevice() : compat::nullopt;
}

auto BluetoothPort::Write(const compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsConnected()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not connected."));
    }
    if (data.empty()) {
        return std::size_t{0U};
    }
    return m_impl->transport->Write(data, m_impl->config.writeTimeoutMs);
}

auto BluetoothPort::Write(const compat::string_view text) -> compat::expected<std::size_t, IoError> {
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(text.data());
    return Write(compat::span<const std::uint8_t>(bytes, text.size()));
}

auto BluetoothPort::WriteLine(const compat::string_view line) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsConnected()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not connected."));
    }
    std::string combined;
    combined.reserve(line.size() + m_impl->config.newLine.size());
    combined.append(line.data(), line.size());
    combined.append(m_impl->config.newLine);
    return Write(compat::string_view(combined));
}

auto BluetoothPort::Read(const compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsConnected()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not connected."));
    }
    if (buffer.empty()) {
        return std::size_t{0U};
    }
    return m_impl->transport->Read(buffer, m_impl->config.readTimeoutMs);
}

auto BluetoothPort::ReadLine(const std::size_t maxBytes) -> compat::expected<std::string, IoError> {
    if (!m_impl || !m_impl->transport->IsConnected()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort is not connected."));
    }
    std::string delim;
    std::uint32_t timeoutMs = 500U;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        delim = m_impl->config.newLine;
        timeoutMs = m_impl->config.readTimeoutMs;
    }
    return ReadLineFromBluetooth(*m_impl->transport, delim, timeoutMs, maxBytes);
}

auto BluetoothPort::StartListening() -> compat::expected<void, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    return m_impl->StartListenerIfNeeded();
}

auto BluetoothPort::StopListening() -> void {
    if (m_impl) {
        m_impl->StopListener();
    }
}

auto BluetoothPort::IsBackgroundListening() const noexcept -> bool {
    return m_impl && m_impl->isBgListening.load(std::memory_order_acquire);
}

auto BluetoothPort::IsBluetoothAvailable() const noexcept -> bool {
    return m_impl && m_impl->transport->IsAvailable();
}

auto BluetoothPort::ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    return m_impl->transport->ListPairedDevices();
}

auto BluetoothPort::DiscoverDevices(const std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "BluetoothPort instance has been moved."));
    }
    return m_impl->transport->DiscoverDevices(timeoutMs);
}

auto BluetoothPort::IsSystemBluetoothAvailable() -> bool {
    const auto transport = CreateDefaultBluetoothTransport();
    return transport->IsAvailable();
}

auto BluetoothPort::ListAvailablePairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    const auto transport = CreateDefaultBluetoothTransport();
    return transport->ListPairedDevices();
}

auto BluetoothPort::DiscoverNearbyDevices(const std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    const auto transport = CreateDefaultBluetoothTransport();
    return transport->DiscoverDevices(timeoutMs);
}

auto BluetoothPort::OnDataReceived(DataReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnDataReceived: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
        m_impl->callbacks->dataHandlers.push_back(std::move(handler));
    }
    if (m_impl->transport->IsConnected()) {
        (void)m_impl->StartListenerIfNeeded();
    }
}

auto BluetoothPort::OnDataReceived(const core::LifetimeToken token, DataReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnDataReceived: handler cannot be empty.");
    }
    OnDataReceived([token, h = std::move(handler)](const std::vector<std::uint8_t>& data) -> void {
        if (token.IsAlive()) {
            h(data);
        }
    });
}

auto BluetoothPort::OnErrorReceived(ErrorReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnErrorReceived: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->errorHandlers.push_back(std::move(handler));
}

auto BluetoothPort::OnErrorReceived(const core::LifetimeToken token, ErrorReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnErrorReceived: handler cannot be empty.");
    }
    OnErrorReceived([token, h = std::move(handler)](const IoError& err) -> void {
        if (token.IsAlive()) {
            h(err);
        }
    });
}

auto BluetoothPort::OnConnectionChanged(ConnectionChangedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnConnectionChanged: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->connectionHandlers.push_back(std::move(handler));
}

auto BluetoothPort::OnConnectionChanged(const core::LifetimeToken token, ConnectionChangedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("BluetoothPort::OnConnectionChanged: handler cannot be empty.");
    }
    OnConnectionChanged([token, h = std::move(handler)](const bool connected) -> void {
        if (token.IsAlive()) {
            h(connected);
        }
    });
}

auto BluetoothPort::ClearHandlers() -> void {
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->dataHandlers.clear();
    m_impl->callbacks->errorHandlers.clear();
    m_impl->callbacks->connectionHandlers.clear();
}

auto BluetoothPort::GetLifetimeToken() const noexcept -> core::LifetimeToken {
    return m_impl ? m_impl->callbacks->token : core::LifetimeToken{};
}

} // namespace io
} // namespace cppui
