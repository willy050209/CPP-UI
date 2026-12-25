// filepath: src/io/linux/BluetoothTransportLinux.hpp
/**
 * @file BluetoothTransportLinux.hpp
 * @brief Declares the zero-dependency Linux Kernel AF_BLUETOOTH RFCOMM transport
 *        and pure static BlueZ parser helpers for unit testing.
 *        宣告零外部相依之 Linux Kernel AF_BLUETOOTH RFCOMM 傳輸類別與純靜態 BlueZ 解析工具。
 */

#pragma once

#ifndef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <sys/socket.h>
#include <vector>
#include "ui/io/IBluetoothTransport.hpp"

namespace cppui {
namespace io {

// Standard Linux kernel BlueZ RFCOMM ABI structures (avoids libbluetooth-dev dependency)
// 標準 Linux 核心 BlueZ RFCOMM ABI 結構（免除 libbluetooth-dev 相依）
struct LinuxBdAddr {
    std::uint8_t b[6]{};
};

struct LinuxSockAddrRc {
    std::uint16_t rc_family = 0U;
    LinuxBdAddr   rc_bdaddr{};
    std::uint8_t  rc_channel = 0U;
};

static_assert(sizeof(LinuxBdAddr) == 6U, "LinuxBdAddr must be 6 bytes.");
static_assert(sizeof(LinuxSockAddrRc) == 10U, "LinuxSockAddrRc must be 10 bytes on Linux ABI.");

/// <summary>
/// Linux kernel AF_BLUETOOTH / BTPROTO_RFCOMM implementation of IBluetoothTransport.
/// 採用 Linux 核心 AF_BLUETOOTH / BTPROTO_RFCOMM 之 IBluetoothTransport 實作。
/// </summary>
class BluetoothTransportLinux final : public IBluetoothTransport {
public:
    BluetoothTransportLinux() = default;
    ~BluetoothTransportLinux() override;

    BluetoothTransportLinux(const BluetoothTransportLinux&) = delete;
    auto operator=(const BluetoothTransportLinux&) -> BluetoothTransportLinux& = delete;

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

    // --- Pure static ABI & BlueZ parsing helpers (unit-testable without hardware) ---

    /// <summary>
    /// Converts a MAC string ("AA:BB:CC:DD:EE:FF") into a little-endian LinuxBdAddr.
    /// 將 MAC 字串轉換為小端序 LinuxBdAddr。
    /// </summary>
    /// <param name="address">Input MAC string. / 輸入 MAC 字串。</param>
    /// <returns>Converted LinuxBdAddr or IoError. / 轉換後位址或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto MacToLinuxBdAddr(compat::string_view address) -> compat::expected<LinuxBdAddr, IoError>;

    /// <summary>
    /// Formats a little-endian LinuxBdAddr into uppercase "AA:BB:CC:DD:EE:FF".
    /// 將小端序 LinuxBdAddr 格式化為大寫 MAC 字串。
    /// </summary>
    /// <param name="bdaddr">Little-endian Bluetooth address. / 小端序藍牙位址。</param>
    /// <returns>Formatted MAC address string. / 格式化 MAC 字串。</returns>
    COMPAT_NODISCARD static auto LinuxBdAddrToMac(const LinuxBdAddr& bdaddr) -> std::string;

    /// <summary>
    /// Parses the controller MAC address from `bluetoothctl show` output.
    /// 從 `bluetoothctl show` 輸出解析本機藍牙控制器 MAC 位址。
    /// </summary>
    /// <param name="output">Command stdout text. / 指令標準輸出文字。</param>
    /// <returns>Controller MAC address, or empty string if absent. / 控制器 MAC 位址或空字串。</returns>
    COMPAT_NODISCARD static auto ParseBluetoothctlControllerAddress(compat::string_view output) -> std::string;

    /// <summary>
    /// Parses device lines from `bluetoothctl devices [Paired]` output.
    /// 從 `bluetoothctl devices [Paired]` 輸出解析藍牙裝置清單。
    /// </summary>
    /// <param name="output">Command stdout text. / 指令標準輸出文字。</param>
    /// <param name="pairedFlag">Default isPaired value assigned to parsed entries. / 指派給解析項目之 isPaired 旗標。</param>
    /// <returns>Parsed BluetoothDeviceInfo list. / 解析完成之裝置清單。</returns>
    COMPAT_NODISCARD static auto ParseBluetoothctlDevices(
        compat::string_view output,
        bool pairedFlag
    ) -> std::vector<BluetoothDeviceInfo>;

private:
    mutable std::mutex                    m_mutex;
    std::atomic<std::int32_t>             m_socket{ -1 };
    std::atomic<std::int32_t>             m_listenSocket{ -1 };
    std::atomic<bool>                     m_isConnected{ false };
    std::atomic<bool>                     m_isListening{ false };
    std::atomic<bool>                     m_cancelRequested{ false };
    compat::optional<BluetoothDeviceInfo> m_remoteDevice;
};

} // namespace io
} // namespace cppui

#endif // !_WIN32
