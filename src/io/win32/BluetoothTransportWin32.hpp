// filepath: src/io/win32/BluetoothTransportWin32.hpp
/**
 * @file BluetoothTransportWin32.hpp
 * @brief Declares the Win32 native Classic Bluetooth RFCOMM transport implementation.
 *        宣告 Win32 原生 Classic Bluetooth RFCOMM 底層傳輸實作類別。
 */

#pragma once

#ifdef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "ui/io/IBluetoothTransport.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Win32 Winsock2 (AF_BTH / BTHPROTO_RFCOMM) and BluetoothAPIs implementation of IBluetoothTransport.
/// 採用 Win32 Winsock2 RFCOMM 與 BluetoothAPIs 之 IBluetoothTransport 實作。
/// </summary>
class BluetoothTransportWin32 final : public IBluetoothTransport {
public:
    BluetoothTransportWin32() = default;
    ~BluetoothTransportWin32() override;

    BluetoothTransportWin32(const BluetoothTransportWin32&) = delete;
    auto operator=(const BluetoothTransportWin32&) -> BluetoothTransportWin32& = delete;

    COMPAT_NODISCARD auto IsAvailable() const noexcept -> bool override;
    auto ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> override;
    auto DiscoverDevices(std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> override;
    auto Connect(compat::string_view address, std::uint8_t channel, std::uint32_t timeoutMs) -> compat::expected<void, IoError> override;
    auto Listen(std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> override;
    auto Accept(std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> override;
    auto Disconnect() noexcept -> void override;
    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool override;
    COMPAT_NODISCARD auto IsListening() const noexcept -> bool override;
    COMPAT_NODISCARD auto GetLocalAddress() const -> std::string override;
    COMPAT_NODISCARD auto GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> override;
    auto Write(compat::span<const std::uint8_t> data, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;
    auto Read(compat::span<std::uint8_t> buffer, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;

private:
    mutable std::mutex                  m_mutex;
    // Stored as uintptr_t to keep <winsock2.h> out of this header / 以 uintptr_t 避免標頭洩漏 <winsock2.h>
    std::atomic<std::uintptr_t>         m_socket{ ~std::uintptr_t{0U} };
    std::atomic<std::uintptr_t>         m_listenSocket{ ~std::uintptr_t{0U} };
    std::atomic<bool>                   m_isConnected{ false };
    std::atomic<bool>                   m_isListening{ false };
    std::atomic<bool>                   m_cancelRequested{ false };
    compat::optional<BluetoothDeviceInfo> m_remoteDevice;
};

} // namespace io
} // namespace cppui

#endif // _WIN32
