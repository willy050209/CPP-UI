// filepath: src/io/linux/SerialTransportLinux.hpp
/**
 * @file SerialTransportLinux.hpp
 * @brief Declares the POSIX/Linux native serial port transport implementation.
 *        宣告 POSIX/Linux 原生序列埠底層傳輸實作類別。
 */

#pragma once

#ifndef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <dirent.h>
#include <mutex>
#include <termios.h>
#include <vector>
#include "ui/io/ISerialTransport.hpp"

struct pollfd;

namespace cppui {
namespace io {

/// <summary>
/// Internal POSIX syscall dispatch table enabling deterministic error-branch testing
/// without changing the public SerialPort API.
/// 內部 POSIX 系統呼叫分派表，用於在不變動公開 API 下進行確定性錯誤分支測試。
/// </summary>
struct PosixSerialOps final {
    int (*openFn)(const char*, int) = nullptr;
    int (*closeFn)(int) = nullptr;
    int (*tcgetattrFn)(int, struct termios*) = nullptr;
    int (*tcsetattrFn)(int, int, const struct termios*) = nullptr;
    int (*ioctlGetFn)(int, unsigned long, int*) = nullptr;
    int (*ioctlSetFn)(int, unsigned long, int*) = nullptr;
    int (*pollFn)(struct pollfd*, unsigned long, int) = nullptr;
    long (*writeFn)(int, const void*, std::size_t) = nullptr;
    long (*readFn)(int, void*, std::size_t) = nullptr;
    int (*tcdrainFn)(int) = nullptr;
    int (*tcflushFn)(int, int) = nullptr;
    DIR* (*opendirFn)(const char*) = nullptr;
    struct dirent* (*readdirFn)(DIR*) = nullptr;
    int (*closedirFn)(DIR*) = nullptr;

    /// <summary>
    /// Returns the default table bound to real POSIX system calls.
    /// 回傳綁定至真實 POSIX 系統呼叫之預設分派表。
    /// </summary>
    /// <returns>Default PosixSerialOps instance. / 預設 PosixSerialOps 實例。</returns>
    COMPAT_NODISCARD static auto Default() noexcept -> PosixSerialOps;
};

/// <summary>
/// POSIX termios and poll()-based implementation of ISerialTransport for Linux/WSL/Raspberry Pi.
/// 適用於 Linux/WSL/Raspberry Pi 之 POSIX termios 與 poll() 序列埠傳輸實作。
/// </summary>
class SerialTransportLinux final : public ISerialTransport {
public:
    SerialTransportLinux();
    explicit SerialTransportLinux(PosixSerialOps ops);
    ~SerialTransportLinux() override;

    SerialTransportLinux(const SerialTransportLinux&) = delete;
    auto operator=(const SerialTransportLinux&) -> SerialTransportLinux& = delete;

    /// <summary>
    /// Maps a POSIX errno value into a structured IoErrorCode.
    /// 將 POSIX errno 數值對應至結構化 IoErrorCode。
    /// </summary>
    /// <param name="errNo">Raw errno code. / 原始 errno 值。</param>
    /// <returns>Structured IoErrorCode. / 結構化錯誤碼。</returns>
    COMPAT_NODISCARD static auto MapPosixSerialError(std::int32_t errNo) noexcept -> IoErrorCode;

    auto Open(const SerialConfig& config) -> compat::expected<void, IoError> override;
    auto Close() noexcept -> void override;
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool override;
    auto Write(compat::span<const std::uint8_t> data, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;
    auto Read(compat::span<std::uint8_t> buffer, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;
    auto Flush() -> compat::expected<void, IoError> override;
    auto DiscardBuffers() -> compat::expected<void, IoError> override;
    auto SetDtr(bool enabled) -> compat::expected<void, IoError> override;
    auto SetRts(bool enabled) -> compat::expected<void, IoError> override;
    COMPAT_NODISCARD auto ListPorts() -> std::vector<SerialPortInfo> override;

private:
    PosixSerialOps            m_ops;
    mutable std::mutex        m_mutex;
    std::atomic<std::int32_t> m_fd{ -1 };
    std::atomic<bool>         m_isOpen{ false };
};

} // namespace io
} // namespace cppui

#endif // !_WIN32
