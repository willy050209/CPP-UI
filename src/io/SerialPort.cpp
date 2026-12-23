// filepath: src/io/SerialPort.cpp
/**
 * @file SerialPort.cpp
 * @brief Implements the cross-platform SerialPort component with deep-const Pimpl,
 *        fail-fast validation, synchronous I/O, and auto-coordinated background listening.
 *        實作跨平台 SerialPort 元件，包含深常數 Pimpl、快速失敗驗證、同步讀寫與自動協調之背景監聽執行緒。
 */

#include "ui/io/SerialPort.hpp"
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
/// Reads bytes sequentially until the delimiter or maxBytes limit is reached.
/// 逐位元組同步讀取，直至遇到指定分隔字串或達到上限位元組數。
/// </summary>
/// <param name="transport">Open transport reference. / 已開啟之底層傳輸參考。</param>
/// <param name="delimiter">Line delimiter string. / 換行分隔字串。</param>
/// <param name="timeoutMs">Read timeout per call in ms. / 單次讀取逾時毫秒數。</param>
/// <param name="maxBytes">Maximum bytes allowed. / 允許累積之最大位元組數。</param>
/// <returns>Line string without trailing delimiter, or IoError. / 不含結尾分隔符之文字行或錯誤。</returns>
auto ReadLineFromTransport(
    ISerialTransport& transport,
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
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Serial ReadLine timed out."));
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
/// Shared callback container keeping event handlers alive independently of SerialPort move operations.
/// 共享回呼容器結構，確保移動或解構時背景執行緒與已派送任務不會存取懸空指標。
/// </summary>
struct SerialCallbackState final {
    mutable std::mutex mutex;
    core::LifetimeToken token{ core::LifetimeToken::Create() };
    std::vector<SerialPort::DataReceivedHandler>      dataHandlers;
    std::vector<SerialPort::ErrorReceivedHandler>     errorHandlers;
    std::vector<SerialPort::ConnectionChangedHandler> connectionHandlers;

    /// <summary>
    /// Posts data received notification to the UI thread using a handler snapshot.
    /// 透過回呼快照將資料接收事件派送至 UI 執行緒。
    /// </summary>
    /// <param name="payload">Received byte vector. / 收到的位元組資料。</param>
    auto PostData(std::vector<std::uint8_t> payload) -> void {
        std::vector<SerialPort::DataReceivedHandler> snapshot;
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
    /// Posts an asynchronous I/O error notification to the UI thread.
    /// 將非同步 I/O 錯誤通知派送至 UI 執行緒。
    /// </summary>
    /// <param name="err">Error descriptor. / 錯誤描述結構。</param>
    auto PostError(IoError err) -> void {
        std::vector<SerialPort::ErrorReceivedHandler> snapshot;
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
    /// <param name="connected">True if opened; false if closed/disconnected. / true 表開啟，false 表關閉或斷線。</param>
    auto PostConnection(const bool connected) -> void {
        std::vector<SerialPort::ConnectionChangedHandler> snapshot;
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
    /// Checks whether at least one data received handler is currently registered.
    /// 檢查目前是否已註冊至少一個資料接收回呼。
    /// </summary>
    /// <returns>True if handlers exist; otherwise false. / 若有註冊回呼回傳 true。</returns>
    COMPAT_NODISCARD auto HasDataHandlers() const -> bool {
        std::lock_guard<std::mutex> lock(mutex);
        return !dataHandlers.empty();
    }
};

/// <summary>
/// Private Pimpl implementation owning serial config, transport, and background receive worker.
/// SerialPort 私有 Pimpl 實作結構，持有組態、底層傳輸介面與背景讀取執行緒。
/// </summary>
struct SerialPort::Impl final {
    SerialConfig                        config;
    std::shared_ptr<ISerialTransport>   transport;
    std::shared_ptr<SerialCallbackState> callbacks;
    mutable std::mutex                  stateMutex;
    std::atomic<bool>                   stopRequested{ false };
    std::atomic<bool>                   isListening{ false };
    std::thread                         listenerThread;

    /// <summary>
    /// Constructs Impl with the provided transport instance.
    /// 以指定底層傳輸實例建構 Impl。
    /// </summary>
    /// <param name="t">Non-null transport pointer. / 非空傳輸指標。</param>
    explicit Impl(std::unique_ptr<ISerialTransport> t)
        : transport(std::move(t))
        , callbacks(std::make_shared<SerialCallbackState>()) {}

    /// <summary>
    /// Starts the background listener thread if open and not already running.
    /// 若已開啟且尚未監聽，啟動背景接收執行緒。
    /// </summary>
    auto StartListenerIfNeeded() -> compat::expected<void, IoError> {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (!transport->IsOpen()) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
        }
        if (isListening.load(std::memory_order_acquire)) {
            return {};
        }
        if (listenerThread.joinable()) {
            listenerThread.join();
        }
        stopRequested.store(false, std::memory_order_release);
        isListening.store(true, std::memory_order_release);

        const std::uint32_t pollTimeoutMs = (std::max)(
            std::uint32_t{10U},
            (std::min)(config.readTimeoutMs, std::uint32_t{50U})
        );
        const auto tr = transport;
        const auto cb = callbacks;
        auto* const stopFlag = &stopRequested;
        auto* const listenFlag = &isListening;

        listenerThread = std::thread([tr, cb, stopFlag, listenFlag, pollTimeoutMs]() -> void {
            std::array<std::uint8_t, 1024U> readBuf{};
            while (!stopFlag->load(std::memory_order_acquire) && tr->IsOpen()) {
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
                    tr->Close();
                    cb->PostConnection(false);
                    break;
                }
                cb->PostError(err);
                if (!tr->IsOpen()) {
                    cb->PostConnection(false);
                    break;
                }
            }
            listenFlag->store(false, std::memory_order_release);
        });
        return {};
    }

    /// <summary>
    /// Stops and joins the background listener thread outside any lock.
    /// 通知並於無鎖狀態下等待背景監聽執行緒結束。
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
        isListening.store(false, std::memory_order_release);
    }

    /// <summary>
    /// Closes the underlying transport after stopping the listener thread.
    /// 停止背景監聽並關閉底層傳輸。
    /// </summary>
    /// <returns>True if the port was open and is now closed. / 若先前開啟並於本次關閉則回傳 true。</returns>
    auto CloseAll() -> bool {
        stopRequested.store(true, std::memory_order_release);
        const bool wasOpen = transport->IsOpen();
        if (wasOpen) {
            transport->Close();
        }
        StopListener();
        return wasOpen;
    }
};

SerialPort::SerialPort()
    : m_impl(std::make_unique<Impl>(CreateDefaultSerialTransport())) {}

SerialPort::SerialPort(const compat::string_view portName, const std::uint32_t baudRate)
    : m_impl(std::make_unique<Impl>(CreateDefaultSerialTransport())) {
    SetPortName(portName);
    SetBaudRate(baudRate);
}

SerialPort::SerialPort(std::unique_ptr<ISerialTransport> transport) {
    if (!transport) {
        throw std::invalid_argument("SerialPort: transport cannot be null.");
    }
    m_impl = std::make_unique<Impl>(std::move(transport));
}

SerialPort::~SerialPort() {
    if (m_impl) {
        m_impl->callbacks->token.Invalidate();
        (void)m_impl->CloseAll();
    }
}

SerialPort::SerialPort(SerialPort&& other) noexcept = default;

auto SerialPort::operator=(SerialPort&& other) noexcept -> SerialPort& {
    if (this != &other) {
        if (m_impl) {
            m_impl->callbacks->token.Invalidate();
            (void)m_impl->CloseAll();
        }
        m_impl = std::move(other.m_impl);
    }
    return *this;
}

auto SerialPort::GetPortName() const noexcept -> compat::string_view {
    return m_impl ? compat::string_view(m_impl->config.portName) : compat::string_view();
}

auto SerialPort::SetPortName(const compat::string_view portName) -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.portName.assign(portName.data(), portName.size());
    }
}

auto SerialPort::GetBaudRate() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->config.baudRate : 0U;
}

auto SerialPort::SetBaudRate(const std::uint32_t baudRate) -> void {
    if (baudRate == 0U) {
        throw std::invalid_argument("SerialPort::SetBaudRate: baudRate must be greater than zero.");
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.baudRate = baudRate;
    }
}

auto SerialPort::GetDataBits() const noexcept -> std::uint8_t {
    return m_impl ? m_impl->config.dataBits : 0U;
}

auto SerialPort::SetDataBits(const std::uint8_t dataBits) -> void {
    if (dataBits < 5U || dataBits > 8U) {
        throw std::invalid_argument("SerialPort::SetDataBits: dataBits must be in range 5..8.");
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.dataBits = dataBits;
    }
}

auto SerialPort::GetParity() const noexcept -> SerialParity {
    return m_impl ? m_impl->config.parity : SerialParity::None;
}

auto SerialPort::SetParity(const SerialParity parity) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.parity = parity;
    }
}

auto SerialPort::GetStopBits() const noexcept -> SerialStopBits {
    return m_impl ? m_impl->config.stopBits : SerialStopBits::One;
}

auto SerialPort::SetStopBits(const SerialStopBits stopBits) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.stopBits = stopBits;
    }
}

auto SerialPort::GetFlowControl() const noexcept -> SerialFlowControl {
    return m_impl ? m_impl->config.flowControl : SerialFlowControl::None;
}

auto SerialPort::SetFlowControl(const SerialFlowControl flowControl) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.flowControl = flowControl;
    }
}

auto SerialPort::GetReadTimeoutMs() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->config.readTimeoutMs : 0U;
}

auto SerialPort::SetReadTimeoutMs(const std::uint32_t timeoutMs) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.readTimeoutMs = timeoutMs;
    }
}

auto SerialPort::GetWriteTimeoutMs() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->config.writeTimeoutMs : 0U;
}

auto SerialPort::SetWriteTimeoutMs(const std::uint32_t timeoutMs) noexcept -> void {
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.writeTimeoutMs = timeoutMs;
    }
}

auto SerialPort::GetDtrEnable() const noexcept -> bool {
    return m_impl ? m_impl->config.dtrEnable : false;
}

auto SerialPort::SetDtrEnable(const bool enabled) -> void {
    if (!m_impl) {
        return;
    }
    std::shared_ptr<ISerialTransport> tr;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.dtrEnable = enabled;
        if (m_impl->transport->IsOpen()) {
            tr = m_impl->transport;
        }
    }
    if (tr) {
        (void)tr->SetDtr(enabled);
    }
}

auto SerialPort::GetRtsEnable() const noexcept -> bool {
    return m_impl ? m_impl->config.rtsEnable : false;
}

auto SerialPort::SetRtsEnable(const bool enabled) -> void {
    if (!m_impl) {
        return;
    }
    std::shared_ptr<ISerialTransport> tr;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.rtsEnable = enabled;
        if (m_impl->transport->IsOpen()) {
            tr = m_impl->transport;
        }
    }
    if (tr) {
        (void)tr->SetRts(enabled);
    }
}

auto SerialPort::GetNewLine() const noexcept -> compat::string_view {
    return m_impl ? compat::string_view(m_impl->config.newLine) : compat::string_view();
}

auto SerialPort::SetNewLine(const compat::string_view newLine) -> void {
    if (newLine.empty()) {
        throw std::invalid_argument("SerialPort::SetNewLine: newLine cannot be empty.");
    }
    if (m_impl) {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        m_impl->config.newLine.assign(newLine.data(), newLine.size());
    }
}

auto SerialPort::Open() -> compat::expected<void, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort instance has been moved."));
    }
    SerialConfig cfgCopy;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        if (m_impl->transport->IsOpen()) {
            return compat::unexpected(IoError::Make(IoErrorCode::AlreadyOpen, "SerialPort is already open."));
        }
        cfgCopy = m_impl->config;
    }
    const auto valid = IoUtilities::ValidateSerialConfig(cfgCopy);
    if (!valid.has_value()) {
        return valid;
    }
    const auto openRes = m_impl->transport->Open(cfgCopy);
    if (!openRes.has_value()) {
        return openRes;
    }
    m_impl->callbacks->PostConnection(true);
    if (m_impl->callbacks->HasDataHandlers()) {
        (void)m_impl->StartListenerIfNeeded();
    }
    return {};
}

auto SerialPort::Close() -> void {
    if (!m_impl) {
        return;
    }
    const bool wasOpen = m_impl->CloseAll();
    if (wasOpen) {
        m_impl->callbacks->PostConnection(false);
    }
}

auto SerialPort::IsOpen() const noexcept -> bool {
    return m_impl && m_impl->transport->IsOpen();
}

auto SerialPort::Write(const compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    if (data.empty()) {
        return std::size_t{0U};
    }
    return m_impl->transport->Write(data, m_impl->config.writeTimeoutMs);
}

auto SerialPort::Write(const compat::string_view text) -> compat::expected<std::size_t, IoError> {
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(text.data());
    return Write(compat::span<const std::uint8_t>(bytes, text.size()));
}

auto SerialPort::WriteLine(const compat::string_view line) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    std::string combined;
    combined.reserve(line.size() + m_impl->config.newLine.size());
    combined.append(line.data(), line.size());
    combined.append(m_impl->config.newLine);
    return Write(compat::string_view(combined));
}

auto SerialPort::Read(const compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    if (buffer.empty()) {
        return std::size_t{0U};
    }
    return m_impl->transport->Read(buffer, m_impl->config.readTimeoutMs);
}

auto SerialPort::ReadLine(const std::size_t maxBytes) -> compat::expected<std::string, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    std::string delim;
    std::uint32_t timeoutMs = 500U;
    {
        std::lock_guard<std::mutex> lock(m_impl->stateMutex);
        delim = m_impl->config.newLine;
        timeoutMs = m_impl->config.readTimeoutMs;
    }
    return ReadLineFromTransport(*m_impl->transport, delim, timeoutMs, maxBytes);
}

auto SerialPort::Flush() -> compat::expected<void, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    return m_impl->transport->Flush();
}

auto SerialPort::DiscardBuffers() -> compat::expected<void, IoError> {
    if (!m_impl || !m_impl->transport->IsOpen()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort is not open."));
    }
    return m_impl->transport->DiscardBuffers();
}

auto SerialPort::StartListening() -> compat::expected<void, IoError> {
    if (!m_impl) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "SerialPort instance has been moved."));
    }
    return m_impl->StartListenerIfNeeded();
}

auto SerialPort::StopListening() -> void {
    if (m_impl) {
        m_impl->StopListener();
    }
}

auto SerialPort::IsListening() const noexcept -> bool {
    return m_impl && m_impl->isListening.load(std::memory_order_acquire);
}

auto SerialPort::ListAvailablePorts() -> std::vector<SerialPortInfo> {
    const auto transport = CreateDefaultSerialTransport();
    return transport->ListPorts();
}

auto SerialPort::OnDataReceived(DataReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnDataReceived: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
        m_impl->callbacks->dataHandlers.push_back(std::move(handler));
    }
    if (m_impl->transport->IsOpen()) {
        (void)m_impl->StartListenerIfNeeded();
    }
}

auto SerialPort::OnDataReceived(const core::LifetimeToken token, DataReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnDataReceived: handler cannot be empty.");
    }
    OnDataReceived([token, h = std::move(handler)](const std::vector<std::uint8_t>& data) -> void {
        if (token.IsAlive()) {
            h(data);
        }
    });
}

auto SerialPort::OnErrorReceived(ErrorReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnErrorReceived: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->errorHandlers.push_back(std::move(handler));
}

auto SerialPort::OnErrorReceived(const core::LifetimeToken token, ErrorReceivedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnErrorReceived: handler cannot be empty.");
    }
    OnErrorReceived([token, h = std::move(handler)](const IoError& err) -> void {
        if (token.IsAlive()) {
            h(err);
        }
    });
}

auto SerialPort::OnConnectionChanged(ConnectionChangedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnConnectionChanged: handler cannot be empty.");
    }
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->connectionHandlers.push_back(std::move(handler));
}

auto SerialPort::OnConnectionChanged(const core::LifetimeToken token, ConnectionChangedHandler handler) -> void {
    if (!handler) {
        throw std::invalid_argument("SerialPort::OnConnectionChanged: handler cannot be empty.");
    }
    OnConnectionChanged([token, h = std::move(handler)](const bool connected) -> void {
        if (token.IsAlive()) {
            h(connected);
        }
    });
}

auto SerialPort::ClearHandlers() -> void {
    if (!m_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
    m_impl->callbacks->dataHandlers.clear();
    m_impl->callbacks->errorHandlers.clear();
    m_impl->callbacks->connectionHandlers.clear();
}

auto SerialPort::GetLifetimeToken() const noexcept -> core::LifetimeToken {
    return m_impl ? m_impl->callbacks->token : core::LifetimeToken{};
}

} // namespace io
} // namespace cppui
