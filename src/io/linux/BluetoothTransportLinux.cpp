// filepath: src/io/linux/BluetoothTransportLinux.cpp
/**
 * @file BluetoothTransportLinux.cpp
 * @brief Implements the zero-dependency Linux Kernel AF_BLUETOOTH RFCOMM transport
 *        and BlueZ bluetoothctl output parsers.
 *        實作零外部相依之 Linux 核心 AF_BLUETOOTH RFCOMM 傳輸層與 BlueZ bluetoothctl 解析器。
 */

#ifndef _WIN32

#include "BluetoothTransportLinux.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <unistd.h>
#include <vector>

namespace cppui {
namespace io {

namespace {

constexpr std::uint16_t kAfBluetooth = 31U;
constexpr std::int32_t kBtProtoRfcomm = 3;
#if defined(MSG_NOSIGNAL)
constexpr std::int32_t kSendFlags = MSG_NOSIGNAL;
#else
constexpr std::int32_t kSendFlags = 0;
#endif

/// <summary>
/// Maps a POSIX errno value into a structured IoErrorCode.
/// 將 POSIX errno 值對應至 IoErrorCode。
/// </summary>
/// <param name="errNo">Raw errno value. / 原始 errno 值。</param>
/// <returns>Structured IoErrorCode. / 結構化錯誤碼。</returns>
auto MapLinuxBtError(const std::int32_t errNo) noexcept -> IoErrorCode {
    switch (errNo) {
        case ETIMEDOUT:
        case EAGAIN:
#if defined(EWOULDBLOCK) && (EWOULDBLOCK != EAGAIN)
        case EWOULDBLOCK:
#endif
            return IoErrorCode::Timeout;
        case ECONNREFUSED:
            return IoErrorCode::ConnectionRefused;
        case ECONNRESET:
        case ENOTCONN:
        case ECONNABORTED:
        case EPIPE:
        case ESHUTDOWN:
            return IoErrorCode::Disconnected;
        case EACCES:
        case EPERM:
            return IoErrorCode::AccessDenied;
        case EADDRINUSE:
        case EBUSY:
            return IoErrorCode::Busy;
        case EAFNOSUPPORT:
        case EPROTONOSUPPORT:
        case ENODEV:
            return IoErrorCode::NotSupported;
        case EHOSTUNREACH:
        case EHOSTDOWN:
        case ENETUNREACH:
            return IoErrorCode::NotFound;
        default:
            return IoErrorCode::IoFailure;
    }
}

/// <summary>
/// Executes a read-only shell command and captures its stdout output.
/// 執行唯讀命令並擷取標準輸出文字。
/// </summary>
/// <param name="command">Command line string. / 命令字串。</param>
/// <returns>Captured stdout text, or empty on failure. / 擷取的輸出文字，失敗回傳空字串。</returns>
auto CaptureCommandOutput(const char* const command) -> std::string {
    std::string output;
    FILE* const pipe = ::popen(command, "r");
    if (pipe == nullptr) {
        return output;
    }
    std::array<char, 256U> buf{};
    while (std::fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) {
        output.append(buf.data());
    }
    (void)::pclose(pipe);
    return output;
}

/// <summary>
/// Waits for socket readiness using poll() in short slices so Disconnect() cancels promptly.
/// 以短時間切片呼叫 poll() 等待 Socket 就緒，確保 Disconnect() 可即時中斷。
/// </summary>
/// <param name="fd">Socket descriptor. / Socket 描述符。</param>
/// <param name="events">Poll event mask (POLLIN/POLLOUT). / poll 事件遮罩。</param>
/// <param name="timeoutMs">Overall timeout in milliseconds. / 總逾時毫秒數。</param>
/// <param name="cancelFlag">Cancellation atomic flag. / 取消旗標。</param>
/// <returns>1 ready, 0 timeout, -1 error, -2 cancelled. / 1 就緒、0 逾時、-1 錯誤、-2 已取消。</returns>
auto PollSocketSlice(
    const std::int32_t fd,
    const short events,
    const std::uint32_t timeoutMs,
    const std::atomic<bool>& cancelFlag
) -> std::int32_t {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (true) {
        if (cancelFlag.load(std::memory_order_acquire)) {
            return -2;
        }
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline && timeoutMs > 0U) {
            return 0;
        }
        const auto remainingMs = (timeoutMs == 0U)
            ? std::int64_t{0}
            : std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
        const std::int64_t sliceMs = (std::min)(remainingMs, std::int64_t{25});

        struct pollfd pfd{};
        pfd.fd = fd;
        pfd.events = events;
        const int ready = ::poll(&pfd, 1U, static_cast<int>(sliceMs));
        if (ready > 0) {
            return 1;
        }
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (timeoutMs == 0U) {
            return 0;
        }
    }
}

/// <summary>
/// Sets a socket descriptor to non-blocking mode.
/// 將 Socket 設為非阻塞模式。
/// </summary>
/// <param name="fd">Socket descriptor. / Socket 描述符。</param>
auto SetNonBlocking(const std::int32_t fd) noexcept -> void {
    const int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        (void)::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }
}

} // namespace

auto BluetoothTransportLinux::MacToLinuxBdAddr(const compat::string_view address) -> compat::expected<LinuxBdAddr, IoError> {
    const auto parsed = IoUtilities::ParseBluetoothAddress(address);
    if (!parsed.has_value()) {
        return compat::unexpected(parsed.error());
    }
    LinuxBdAddr bd{};
    const std::uint64_t val = *parsed;
    for (std::size_t i = 0U; i < 6U; ++i) {
        // Linux bdaddr_t stores bytes in reverse (little-endian) order / Linux bdaddr_t 以反序（小端）儲存
        bd.b[i] = static_cast<std::uint8_t>((val >> (i * 8U)) & 0xFFU);
    }
    return bd;
}

auto BluetoothTransportLinux::LinuxBdAddrToMac(const LinuxBdAddr& bdaddr) -> std::string {
    std::uint64_t val = 0U;
    for (std::size_t i = 0U; i < 6U; ++i) {
        val |= (static_cast<std::uint64_t>(bdaddr.b[i]) << (i * 8U));
    }
    return IoUtilities::FormatBluetoothAddress(val);
}

auto BluetoothTransportLinux::ParseBluetoothctlControllerAddress(const compat::string_view output) -> std::string {
    const compat::string_view prefix = "Controller ";
    std::size_t pos = 0U;
    while (pos < output.size()) {
        const std::size_t lineEnd = output.find('\n', pos);
        const compat::string_view line = (lineEnd == compat::string_view::npos)
            ? output.substr(pos)
            : output.substr(pos, lineEnd - pos);
        if (line.size() >= prefix.size() + 17U && line.substr(0, prefix.size()) == prefix) {
            const compat::string_view candidate = line.substr(prefix.size(), 17U);
            const auto parsed = IoUtilities::ParseBluetoothAddress(candidate);
            if (parsed.has_value()) {
                return IoUtilities::FormatBluetoothAddress(*parsed);
            }
        }
        if (lineEnd == compat::string_view::npos) {
            break;
        }
        pos = lineEnd + 1U;
    }
    return "";
}

auto BluetoothTransportLinux::ParseBluetoothctlDevices(
    const compat::string_view output,
    const bool pairedFlag
) -> std::vector<BluetoothDeviceInfo> {
    std::vector<BluetoothDeviceInfo> devices;
    const compat::string_view prefix = "Device ";
    std::size_t pos = 0U;
    while (pos < output.size()) {
        const std::size_t lineEnd = output.find('\n', pos);
        compat::string_view line = (lineEnd == compat::string_view::npos)
            ? output.substr(pos)
            : output.substr(pos, lineEnd - pos);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1U);
        }
        if (line.size() >= prefix.size() + 17U && line.substr(0, prefix.size()) == prefix) {
            const compat::string_view macView = line.substr(prefix.size(), 17U);
            const auto parsed = IoUtilities::ParseBluetoothAddress(macView);
            if (parsed.has_value()) {
                BluetoothDeviceInfo info;
                info.address = IoUtilities::FormatBluetoothAddress(*parsed);
                info.isPaired = pairedFlag;
                if (line.size() > prefix.size() + 18U) {
                    const compat::string_view nameView = line.substr(prefix.size() + 18U);
                    info.name.assign(nameView.data(), nameView.size());
                }
                devices.push_back(std::move(info));
            }
        }
        if (lineEnd == compat::string_view::npos) {
            break;
        }
        pos = lineEnd + 1U;
    }
    return devices;
}

BluetoothTransportLinux::~BluetoothTransportLinux() {
    Disconnect();
}

auto BluetoothTransportLinux::IsAvailable() const noexcept -> bool {
    return !GetLocalAddress().empty();
}

auto BluetoothTransportLinux::GetLocalAddress() const -> std::string {
    const std::string output = CaptureCommandOutput("bluetoothctl show 2>/dev/null");
    return ParseBluetoothctlControllerAddress(output);
}

auto BluetoothTransportLinux::ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    if (!IsAvailable()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotSupported, "No Bluetooth controller available."));
    }
    const std::string output = CaptureCommandOutput("bluetoothctl devices Paired 2>/dev/null");
    return ParseBluetoothctlDevices(output, true);
}

auto BluetoothTransportLinux::DiscoverDevices(const std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    if (!IsAvailable()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotSupported, "No Bluetooth controller available."));
    }
    const std::uint32_t seconds = (std::max)(std::uint32_t{1U}, (timeoutMs + 999U) / 1000U);
    const std::string cmd = "bluetoothctl --timeout " + std::to_string(seconds) + " scan on >/dev/null 2>&1; bluetoothctl devices 2>/dev/null";
    const std::string output = CaptureCommandOutput(cmd.c_str());
    return ParseBluetoothctlDevices(output, false);
}

auto BluetoothTransportLinux::Connect(
    const compat::string_view address,
    const std::uint8_t channel,
    const std::uint32_t timeoutMs
) -> compat::expected<void, IoError> {
    const auto bd = MacToLinuxBdAddr(address);
    if (!bd.has_value()) {
        return compat::unexpected(bd.error());
    }
    if (channel == 0U || channel > 30U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "RFCOMM channel must be in range 1..30."));
    }

    Disconnect();
    m_cancelRequested.store(false, std::memory_order_release);

    const std::int32_t fd = ::socket(static_cast<int>(kAfBluetooth), SOCK_STREAM, static_cast<int>(kBtProtoRfcomm));
    if (fd < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }
    SetNonBlocking(fd);

    LinuxSockAddrRc sa{};
    sa.rc_family = kAfBluetooth;
    sa.rc_bdaddr = *bd;
    sa.rc_channel = channel;

    const int rc = ::connect(fd, reinterpret_cast<const struct sockaddr*>(&sa), sizeof(sa));
    if (rc < 0) {
        const std::int32_t errNo = errno;
        if (errNo != EINPROGRESS) {
            ::close(fd);
            return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
        }
        const std::int32_t ready = PollSocketSlice(fd, POLLOUT, timeoutMs, m_cancelRequested);
        if (ready == 0) {
            ::close(fd);
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM connect timed out."));
        }
        if (ready == -2) {
            ::close(fd);
            return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM connect cancelled."));
        }
        if (ready < 0) {
            const std::int32_t pollErr = errno;
            ::close(fd);
            return compat::unexpected(IoError::Make(MapLinuxBtError(pollErr), std::strerror(pollErr), pollErr));
        }
        int soErr = 0;
        socklen_t soLen = sizeof(soErr);
        (void)::getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &soLen);
        if (soErr != 0) {
            ::close(fd);
            return compat::unexpected(IoError::Make(MapLinuxBtError(soErr), std::strerror(soErr), soErr));
        }
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        BluetoothDeviceInfo info;
        info.address = LinuxBdAddrToMac(*bd);
        info.isConnected = true;
        m_remoteDevice = std::move(info);
    }
    m_socket.store(fd, std::memory_order_release);
    m_isConnected.store(true, std::memory_order_release);
    return {};
}

auto BluetoothTransportLinux::Listen(const std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> {
    if (channel > 30U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "RFCOMM channel must be in range 0..30."));
    }

    Disconnect();
    m_cancelRequested.store(false, std::memory_order_release);

    const std::int32_t listenFd = ::socket(static_cast<int>(kAfBluetooth), SOCK_STREAM, static_cast<int>(kBtProtoRfcomm));
    if (listenFd < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    LinuxSockAddrRc sa{};
    sa.rc_family = kAfBluetooth;
    sa.rc_channel = channel;

    if (::bind(listenFd, reinterpret_cast<const struct sockaddr*>(&sa), sizeof(sa)) < 0) {
        const std::int32_t errNo = errno;
        ::close(listenFd);
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    socklen_t saLen = sizeof(sa);
    if (::getsockname(listenFd, reinterpret_cast<struct sockaddr*>(&sa), &saLen) < 0) {
        const std::int32_t errNo = errno;
        ::close(listenFd);
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    if (::listen(listenFd, 1) < 0) {
        const std::int32_t errNo = errno;
        ::close(listenFd);
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    SetNonBlocking(listenFd);
    m_listenSocket.store(listenFd, std::memory_order_release);
    m_isListening.store(true, std::memory_order_release);
    return sa.rc_channel;
}

auto BluetoothTransportLinux::Accept(const std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> {
    const std::int32_t listenFd = m_listenSocket.load(std::memory_order_acquire);
    if (listenFd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth server socket is not listening."));
    }
    const std::int32_t ready = PollSocketSlice(listenFd, POLLIN, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM accept timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM accept cancelled."));
    }
    if (ready < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    LinuxSockAddrRc remoteSa{};
    socklen_t remoteLen = sizeof(remoteSa);
    const std::int32_t clientFd = ::accept(listenFd, reinterpret_cast<struct sockaddr*>(&remoteSa), &remoteLen);
    if (clientFd < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }
    SetNonBlocking(clientFd);

    BluetoothDeviceInfo info;
    info.address = LinuxBdAddrToMac(remoteSa.rc_bdaddr);
    info.isConnected = true;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_remoteDevice = info;
    }
    m_socket.store(clientFd, std::memory_order_release);
    m_isConnected.store(true, std::memory_order_release);
    return info;
}

auto BluetoothTransportLinux::Disconnect() noexcept -> void {
    m_cancelRequested.store(true, std::memory_order_release);
    m_isConnected.store(false, std::memory_order_release);
    m_isListening.store(false, std::memory_order_release);

    const std::int32_t fd = m_socket.exchange(-1, std::memory_order_acq_rel);
    if (fd >= 0) {
        ::close(fd);
    }
    const std::int32_t listenFd = m_listenSocket.exchange(-1, std::memory_order_acq_rel);
    if (listenFd >= 0) {
        ::close(listenFd);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_remoteDevice.reset();
}

auto BluetoothTransportLinux::IsConnected() const noexcept -> bool {
    return m_isConnected.load(std::memory_order_acquire);
}

auto BluetoothTransportLinux::IsListening() const noexcept -> bool {
    return m_isListening.load(std::memory_order_acquire);
}

auto BluetoothTransportLinux::GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_remoteDevice;
}

auto BluetoothTransportLinux::Write(
    const compat::span<const std::uint8_t> data,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::int32_t fd = m_socket.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth socket is not connected."));
    }
    const std::int32_t ready = PollSocketSlice(fd, POLLOUT, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM write timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM write cancelled."));
    }
    if (ready < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    const ssize_t sent = ::send(fd, data.data(), data.size(), kSendFlags);
    if (sent < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }
    return static_cast<std::size_t>(sent);
}

auto BluetoothTransportLinux::Read(
    const compat::span<std::uint8_t> buffer,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::int32_t fd = m_socket.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth socket is not connected."));
    }
    const std::int32_t ready = PollSocketSlice(fd, POLLIN, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM read timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM read cancelled."));
    }
    if (ready < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }

    const ssize_t received = ::recv(fd, buffer.data(), buffer.size(), 0);
    if (received == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Disconnected, "Remote Bluetooth peer disconnected."));
    }
    if (received < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapLinuxBtError(errNo), std::strerror(errNo), errNo));
    }
    return static_cast<std::size_t>(received);
}

auto CreateDefaultBluetoothTransport() -> std::unique_ptr<IBluetoothTransport> {
    return std::make_unique<BluetoothTransportLinux>();
}

} // namespace io
} // namespace cppui

#endif // !_WIN32
