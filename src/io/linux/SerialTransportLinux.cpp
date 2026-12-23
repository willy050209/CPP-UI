// filepath: src/io/linux/SerialTransportLinux.cpp
/**
 * @file SerialTransportLinux.cpp
 * @brief Implements the POSIX/Linux serial port transport using termios, poll(), ioctl(), and /dev scanning.
 *        透過 POSIX termios、poll()、ioctl() 與 /dev 掃描實作 Linux 原生序列埠傳輸層。
 */

#ifndef _WIN32

#include "SerialTransportLinux.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

namespace cppui {
namespace io {

namespace {

/// <summary>
/// Wraps POSIX open() with non-variadic signature for PosixSerialOps.
/// 以非變參簽章包裝 POSIX open() 供 PosixSerialOps 使用。
/// </summary>
auto DefaultPosixOpen(const char* const path, const int flags) -> int {
    return ::open(path, flags);
}

/// <summary>
/// Wraps variadic POSIX ioctl() for modem status pointer arguments.
/// 包裝變參 POSIX ioctl() 供數據機控制狀態指標參數使用。
/// </summary>
auto DefaultPosixIoctlIntPtr(const int fd, const unsigned long req, int* const arg) -> int {
    return ::ioctl(fd, req, arg);
}

/// <summary>
/// Wraps POSIX write() returning long to align with PosixSerialOps.
/// 包裝 POSIX write() 以對齊 PosixSerialOps。
/// </summary>
auto DefaultPosixWrite(const int fd, const void* const buf, const std::size_t count) -> long {
    return static_cast<long>(::write(fd, buf, count));
}

/// <summary>
/// Wraps POSIX read() returning long to align with PosixSerialOps.
/// 包裝 POSIX read() 以對齊 PosixSerialOps。
/// </summary>
auto DefaultPosixRead(const int fd, void* const buf, const std::size_t count) -> long {
    return static_cast<long>(::read(fd, buf, count));
}

/// <summary>
/// Wraps POSIX poll() with unsigned long nfds_t alignment.
/// 包裝 POSIX poll() 以對齊 nfds_t 型別。
/// </summary>
auto DefaultPosixPoll(struct pollfd* const fds, const unsigned long nfds, const int timeoutMs) -> int {
    return ::poll(fds, static_cast<nfds_t>(nfds), timeoutMs);
}

/// <summary>
/// Maps a numeric baud rate into a POSIX termios speed_t constant.
/// 將數值鮑率轉換為 POSIX termios speed_t 常數。
/// </summary>
/// <param name="baudRate">Numeric baud rate. / 鮑率數值。</param>
/// <returns>Optional speed_t constant. / 對應之 speed_t 常數，不支援則為 nullopt。</returns>
auto BaudRateToSpeed(const std::uint32_t baudRate) noexcept -> compat::optional<speed_t> {
    switch (baudRate) {
        case 1200U:   return B1200;
        case 2400U:   return B2400;
        case 4800U:   return B4800;
        case 9600U:   return B9600;
        case 19200U:  return B19200;
        case 38400U:  return B38400;
        case 57600U:  return B57600;
        case 115200U: return B115200;
        case 230400U: return B230400;
#ifdef B460800
        case 460800U: return B460800;
#endif
#ifdef B921600
        case 921600U: return B921600;
#endif
        default:      return compat::nullopt;
    }
}

/// <summary>
/// Checks whether a /dev entry name matches common Linux serial device prefixes.
/// 檢查 /dev 項目名稱是否符合常見 Linux 序列埠裝置前綴。
/// </summary>
/// <param name="name">Entry base name. / 裝置檔名。</param>
/// <returns>True if it is a candidate serial device. / 若為候選序列埠裝置回傳 true。</returns>
auto IsSerialDeviceName(const compat::string_view name) noexcept -> bool {
    static constexpr std::array<compat::string_view, 5> kPrefixes = {{
        "ttyUSB", "ttyACM", "ttyAMA", "rfcomm", "ttyS"
    }};
    for (const compat::string_view prefix : kPrefixes) {
        if (name.size() > prefix.size() && name.substr(0, prefix.size()) == prefix) {
            return true;
        }
    }
    return false;
}

/// <summary>
/// Updates a single modem control bit (TIOCM_DTR or TIOCM_RTS) on an open serial descriptor.
/// 更新序列埠控制代碼上的單一數據機控制位元（DTR 或 RTS）。
/// </summary>
/// <param name="ops">POSIX syscall table. / POSIX 系統呼叫表。</param>
/// <param name="fd">Open file descriptor. / 已開啟之檔案描述符。</param>
/// <param name="flag">Modem bit mask. / 位元遮罩。</param>
/// <param name="enabled">True to assert; false to clear. / true 啟用，false 清除。</param>
/// <returns>Empty expected or IoError on failure. / 成功或錯誤資訊。</returns>
auto SetModemBit(
    const PosixSerialOps& ops,
    const std::int32_t fd,
    const std::uint32_t flag,
    const bool enabled
) -> compat::expected<void, IoError> {
    int status = 0;
    if (ops.ioctlGetFn(fd, static_cast<unsigned long>(TIOCMGET), &status) != 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(
            (errNo == ENOTTY || errNo == EINVAL) ? IoErrorCode::NotSupported : SerialTransportLinux::MapPosixSerialError(errNo),
            std::strerror(errNo),
            errNo
        ));
    }
    if (enabled) {
        status |= static_cast<int>(flag);
    } else {
        status &= ~static_cast<int>(flag);
    }
    if (ops.ioctlSetFn(fd, static_cast<unsigned long>(TIOCMSET), &status) != 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(SerialTransportLinux::MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    return {};
}

} // namespace

auto PosixSerialOps::Default() noexcept -> PosixSerialOps {
    PosixSerialOps ops;
    ops.openFn = &DefaultPosixOpen;
    ops.closeFn = &::close;
    ops.tcgetattrFn = &::tcgetattr;
    ops.tcsetattrFn = &::tcsetattr;
    ops.ioctlGetFn = &DefaultPosixIoctlIntPtr;
    ops.ioctlSetFn = &DefaultPosixIoctlIntPtr;
    ops.pollFn = &DefaultPosixPoll;
    ops.writeFn = &DefaultPosixWrite;
    ops.readFn = &DefaultPosixRead;
    ops.tcdrainFn = &::tcdrain;
    ops.tcflushFn = &::tcflush;
    ops.opendirFn = &::opendir;
    ops.readdirFn = &::readdir;
    ops.closedirFn = &::closedir;
    return ops;
}

SerialTransportLinux::SerialTransportLinux()
    : m_ops(PosixSerialOps::Default()) {}

SerialTransportLinux::SerialTransportLinux(PosixSerialOps ops)
    : m_ops(ops) {}

SerialTransportLinux::~SerialTransportLinux() {
    Close();
}

auto SerialTransportLinux::MapPosixSerialError(const std::int32_t errNo) noexcept -> IoErrorCode {
    switch (errNo) {
        case ENOENT:
        case ENXIO:
        case ENODEV:
            return IoErrorCode::NotFound;
        case EACCES:
        case EPERM:
            return IoErrorCode::AccessDenied;
        case EBUSY:
            return IoErrorCode::Busy;
        case ETIMEDOUT:
        case EAGAIN:
#if defined(EWOULDBLOCK) && (EWOULDBLOCK != EAGAIN)
        case EWOULDBLOCK:
#endif
            return IoErrorCode::Timeout;
        case EIO:
        case EPIPE:
        case ECONNRESET:
            return IoErrorCode::Disconnected;
        default:
            return IoErrorCode::IoFailure;
    }
}

auto SerialTransportLinux::Open(const SerialConfig& config) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_fd.load(std::memory_order_acquire) >= 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::AlreadyOpen, "Serial port is already open."));
    }

    const auto speed = BaudRateToSpeed(config.baudRate);
    if (!speed.has_value()) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Unsupported POSIX baud rate."));
    }

    const int fd = m_ops.openFn(config.portName.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(
            MapPosixSerialError(errNo),
            "Failed to open serial port: " + config.portName + " (" + std::strerror(errNo) + ")",
            errNo
        ));
    }

    struct termios tty{};
    if (m_ops.tcgetattrFn(fd, &tty) != 0) {
        const std::int32_t errNo = errno;
        (void)m_ops.closeFn(fd);
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }

    ::cfsetispeed(&tty, *speed);
    ::cfsetospeed(&tty, *speed);

    // Configure raw non-canonical mode / 設定原始非正規模式
    tty.c_iflag &= ~static_cast<tcflag_t>(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON | IXOFF | IXANY);
    tty.c_lflag &= ~static_cast<tcflag_t>(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    tty.c_oflag &= ~static_cast<tcflag_t>(OPOST);

    tty.c_cflag &= ~static_cast<tcflag_t>(CSIZE | PARENB | PARODD | CSTOPB | CRTSCTS);
    tty.c_cflag |= static_cast<tcflag_t>(CLOCAL | CREAD);

    switch (config.dataBits) {
        case 5U: tty.c_cflag |= CS5; break;
        case 6U: tty.c_cflag |= CS6; break;
        case 7U: tty.c_cflag |= CS7; break;
        case 8U: tty.c_cflag |= CS8; break;
        default:
            (void)m_ops.closeFn(fd);
            return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Serial data bits must be 5..8."));
    }

    switch (config.parity) {
        case SerialParity::None:
            break;
        case SerialParity::Even:
            tty.c_cflag |= PARENB;
            break;
        case SerialParity::Odd:
            tty.c_cflag |= (PARENB | PARODD);
            break;
        case SerialParity::Mark:
#ifdef CMSPAR
            tty.c_cflag |= (PARENB | PARODD | CMSPAR);
#else
            tty.c_cflag |= (PARENB | PARODD);
#endif
            break;
        case SerialParity::Space:
#ifdef CMSPAR
            tty.c_cflag |= (PARENB | CMSPAR);
#else
            tty.c_cflag |= PARENB;
#endif
            break;
    }

    if (config.stopBits == SerialStopBits::Two) {
        tty.c_cflag |= CSTOPB;
    }

    if (config.flowControl == SerialFlowControl::HardwareRtsCts) {
        tty.c_cflag |= CRTSCTS;
    } else if (config.flowControl == SerialFlowControl::SoftwareXonXoff) {
        tty.c_iflag |= static_cast<tcflag_t>(IXON | IXOFF);
    }

    tty.c_cc[VMIN] = 0U;
    tty.c_cc[VTIME] = 0U;

    if (m_ops.tcsetattrFn(fd, TCSANOW, &tty) != 0) {
        const std::int32_t errNo = errno;
        (void)m_ops.closeFn(fd);
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }

    // Apply DTR/RTS only when explicitly enabled so virtual PTYs without modem lines open cleanly
    // 僅於顯式啟用時調整 DTR/RTS，避免虛擬 PTY 因不支援 ioctl 而開啟失敗
    if (config.dtrEnable) {
        (void)SetModemBit(m_ops, fd, static_cast<std::uint32_t>(TIOCM_DTR), true);
    }
    if (config.rtsEnable) {
        (void)SetModemBit(m_ops, fd, static_cast<std::uint32_t>(TIOCM_RTS), true);
    }

    m_fd.store(fd, std::memory_order_release);
    m_isOpen.store(true, std::memory_order_release);
    return {};
}

auto SerialTransportLinux::Close() noexcept -> void {
    m_isOpen.store(false, std::memory_order_release);
    const std::int32_t fd = m_fd.exchange(-1, std::memory_order_acq_rel);
    if (fd >= 0) {
        (void)m_ops.closeFn(fd);
    }
}

auto SerialTransportLinux::IsOpen() const noexcept -> bool {
    return m_isOpen.load(std::memory_order_acquire);
}

auto SerialTransportLinux::Write(
    const compat::span<const std::uint8_t> data,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    struct pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLOUT;
    const int ready = m_ops.pollFn(&pfd, 1UL, static_cast<int>(timeoutMs));
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Serial write timed out."));
    }
    if (ready < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    if ((pfd.revents & POLLERR) != 0 || (pfd.revents & POLLHUP) != 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Disconnected, "Serial peer disconnected."));
    }

    const long written = m_ops.writeFn(fd, data.data(), data.size());
    if (written < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    return static_cast<std::size_t>(written);
}

auto SerialTransportLinux::Read(
    const compat::span<std::uint8_t> buffer,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    struct pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLIN;
    const int ready = m_ops.pollFn(&pfd, 1UL, static_cast<int>(timeoutMs));
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Serial read timed out."));
    }
    if (ready < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    if ((pfd.revents & POLLIN) == 0 && ((pfd.revents & POLLHUP) != 0 || (pfd.revents & POLLERR) != 0)) {
        return compat::unexpected(IoError::Make(IoErrorCode::Disconnected, "Serial peer disconnected."));
    }

    const long bytesRead = m_ops.readFn(fd, buffer.data(), buffer.size());
    if (bytesRead == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Disconnected, "Serial EOF / disconnected."));
    }
    if (bytesRead < 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    return static_cast<std::size_t>(bytesRead);
}

auto SerialTransportLinux::Flush() -> compat::expected<void, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (m_ops.tcdrainFn(fd) != 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    return {};
}

auto SerialTransportLinux::DiscardBuffers() -> compat::expected<void, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (m_ops.tcflushFn(fd, TCIOFLUSH) != 0) {
        const std::int32_t errNo = errno;
        return compat::unexpected(IoError::Make(MapPosixSerialError(errNo), std::strerror(errNo), errNo));
    }
    return {};
}

auto SerialTransportLinux::SetDtr(const bool enabled) -> compat::expected<void, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    return SetModemBit(m_ops, fd, static_cast<std::uint32_t>(TIOCM_DTR), enabled);
}

auto SerialTransportLinux::SetRts(const bool enabled) -> compat::expected<void, IoError> {
    const std::int32_t fd = m_fd.load(std::memory_order_acquire);
    if (fd < 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    return SetModemBit(m_ops, fd, static_cast<std::uint32_t>(TIOCM_RTS), enabled);
}

auto SerialTransportLinux::ListPorts() -> std::vector<SerialPortInfo> {
    std::vector<SerialPortInfo> ports;
    DIR* const dir = m_ops.opendirFn("/dev");
    if (dir == nullptr) {
        return ports;
    }
    while (struct dirent* const entry = m_ops.readdirFn(dir)) {
        const compat::string_view name(entry->d_name);
        if (IsSerialDeviceName(name)) {
            SerialPortInfo info;
            info.portName = "/dev/" + std::string(name.data(), name.size());
            info.description = std::string(name.data(), name.size());
            ports.push_back(std::move(info));
        }
    }
    (void)m_ops.closedirFn(dir);
    std::sort(ports.begin(), ports.end(), [](const SerialPortInfo& a, const SerialPortInfo& b) -> bool {
        return a.portName < b.portName;
    });
    return ports;
}

auto CreateDefaultSerialTransport() -> std::unique_ptr<ISerialTransport> {
    return std::make_unique<SerialTransportLinux>();
}

} // namespace io
} // namespace cppui

#endif // !_WIN32
