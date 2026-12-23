// filepath: src/io/win32/SerialTransportWin32.hpp
/**
 * @file SerialTransportWin32.hpp
 * @brief Declares the Win32 native serial port transport implementation.
 *        宣告 Win32 原生序列埠底層傳輸實作類別。
 */

#pragma once

#ifdef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>
#include "ui/io/ISerialTransport.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Win32 Comm API implementation of ISerialTransport using CreateFileW, DCB, and COMMTIMEOUTS.
/// 採用 Win32 Comm API（CreateFileW、DCB、COMMTIMEOUTS）之 ISerialTransport 實作。
/// </summary>
class SerialTransportWin32 final : public ISerialTransport {
public:
    SerialTransportWin32() = default;
    ~SerialTransportWin32() override;

    SerialTransportWin32(const SerialTransportWin32&) = delete;
    auto operator=(const SerialTransportWin32&) -> SerialTransportWin32& = delete;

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
    mutable std::mutex m_mutex;
    // Stored as void* to keep <windows.h> out of this header / 以 void* 封裝避免標頭引入 <windows.h>
    void*              m_handle = nullptr;
    std::atomic<bool>  m_isOpen{ false };
    std::uint32_t      m_lastReadTimeoutMs = 0U;
    std::uint32_t      m_lastWriteTimeoutMs = 0U;
};

} // namespace io
} // namespace cppui

#endif // _WIN32
