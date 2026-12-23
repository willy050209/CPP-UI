// filepath: include/ui/io/IBluetoothTransport.hpp
/**
 * @file IBluetoothTransport.hpp
 * @brief Abstract transport interface isolating OS-specific Classic Bluetooth RFCOMM APIs
 *        from the high-level BluetoothPort component for cross-platform support and testing.
 *        抽象 Classic Bluetooth RFCOMM 底層傳輸介面，將作業系統原生 API 與高層 BluetoothPort 元件解耦。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/io/IoTypes.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Platform abstraction interface for Classic Bluetooth RFCOMM communication and device queries.
/// Classic Bluetooth RFCOMM 通訊與裝置查詢之平台抽象介面。
/// </summary>
class IBluetoothTransport {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IBluetoothTransport() = default;

    /// <summary>
    /// Checks whether a Bluetooth radio/stack is currently available on this host.
    /// 檢查本機目前是否有可用的藍牙控制器與通訊協定堆疊。
    /// </summary>
    /// <returns>True if Bluetooth is available; otherwise false. / 若藍牙可用回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD virtual auto IsAvailable() const noexcept -> bool = 0;

    /// <summary>
    /// Lists Classic Bluetooth devices paired with this host.
    /// 列舉已與本機完成配對之 Classic Bluetooth 裝置清單。
    /// </summary>
    /// <returns>List of paired devices or IoError on failure. / 已配對裝置清單或錯誤資訊。</returns>
    virtual auto ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> = 0;

    /// <summary>
    /// Performs a Classic Bluetooth inquiry scan for nearby discoverable devices.
    /// 執行 Classic Bluetooth 鄰近可探索裝置掃描。
    /// </summary>
    /// <param name="timeoutMs">Scan timeout in milliseconds. / 掃描逾時毫秒數。</param>
    /// <returns>List of discovered devices or IoError on failure. / 探索到的裝置清單或錯誤資訊。</returns>
    virtual auto DiscoverDevices(std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> = 0;

    /// <summary>
    /// Connects as an RFCOMM client to the given remote device address and channel.
    /// 以 RFCOMM 用戶端角色連線至指定遠端裝置位址與通道。
    /// </summary>
    /// <param name="address">Normalized Bluetooth MAC address. / 正規化之藍牙 MAC 位址。</param>
    /// <param name="channel">RFCOMM channel number (1..30). / RFCOMM 通道編號（1..30）。</param>
    /// <param name="timeoutMs">Connection timeout in milliseconds. / 連線逾時毫秒數。</param>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto Connect(
        compat::string_view address,
        std::uint8_t channel,
        std::uint32_t timeoutMs
    ) -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Starts listening as an RFCOMM server on the specified channel (0 selects a dynamic channel).
    /// 以 RFCOMM 伺服端角色於指定通道開始監聽（0 代表由系統動態分配）。
    /// </summary>
    /// <param name="channel">Requested RFCOMM channel (0..30). / 請求之 RFCOMM 通道（0..30）。</param>
    /// <returns>Bound RFCOMM channel number, or IoError on failure. / 實際綁定之通道編號或錯誤資訊。</returns>
    virtual auto Listen(std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> = 0;

    /// <summary>
    /// Waits for an incoming RFCOMM client connection within the specified timeout.
    /// 於指定逾時時間內等待 RFCOMM 用戶端連入。
    /// </summary>
    /// <param name="timeoutMs">Accept timeout in milliseconds. / 等待連入逾時毫秒數。</param>
    /// <returns>Connected remote device info, or IoError on timeout/failure. / 連入的遠端裝置資訊或錯誤資訊。</returns>
    virtual auto Accept(std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> = 0;

    /// <summary>
    /// Closes any active connection and listening socket, interrupting blocked operations.
    /// 關閉目前連線與監聽 Socket 並中斷阻塞操作。
    /// </summary>
    virtual auto Disconnect() noexcept -> void = 0;

    /// <summary>
    /// Queries whether a connected RFCOMM session is active.
    /// 查詢目前是否有作用中的 RFCOMM 連線。
    /// </summary>
    /// <returns>True if connected; otherwise false. / 已連線回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD virtual auto IsConnected() const noexcept -> bool = 0;

    /// <summary>
    /// Queries whether the server listener socket is currently active.
    /// 查詢伺服端監聽 Socket 目前是否啟用中。
    /// </summary>
    /// <returns>True if listening; otherwise false. / 監聽中回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD virtual auto IsListening() const noexcept -> bool = 0;

    /// <summary>
    /// Gets the local Bluetooth adapter MAC address if available.
    /// 取得本機藍牙控制器 MAC 位址（若可用）。
    /// </summary>
    /// <returns>Formatted MAC address string, or empty if unavailable. / 格式化之 MAC 位址或空字串。</returns>
    COMPAT_NODISCARD virtual auto GetLocalAddress() const -> std::string = 0;

    /// <summary>
    /// Gets metadata of the currently connected remote Bluetooth device.
    /// 取得目前連線中之遠端藍牙裝置資訊。
    /// </summary>
    /// <returns>Device info optional if connected; otherwise nullopt. / 若已連線則回傳裝置資訊。</returns>
    COMPAT_NODISCARD virtual auto GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> = 0;

    /// <summary>
    /// Sends bytes over the connected RFCOMM channel within the specified timeout.
    /// 於指定逾時時間內透過 RFCOMM 通道傳送位元組。
    /// </summary>
    /// <param name="data">Read-only byte span to send. / 待傳送之唯讀位元組區間。</param>
    /// <param name="timeoutMs">Write timeout in milliseconds. / 寫入逾時毫秒數。</param>
    /// <returns>Number of bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    virtual auto Write(
        compat::span<const std::uint8_t> data,
        std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> = 0;

    /// <summary>
    /// Receives bytes from the connected RFCOMM channel within the specified timeout.
    /// 於指定逾時時間內自 RFCOMM 通道接收位元組。
    /// </summary>
    /// <param name="buffer">Writable destination byte span. / 目的寫入位元組區間。</param>
    /// <param name="timeoutMs">Read timeout in milliseconds. / 讀取逾時毫秒數。</param>
    /// <returns>Number of bytes read, or IoError on timeout/disconnect/failure. / 實際讀取位元組數或錯誤資訊。</returns>
    virtual auto Read(
        compat::span<std::uint8_t> buffer,
        std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> = 0;
};

/// <summary>
/// Creates the default OS-native Classic Bluetooth RFCOMM transport for the current platform.
/// 建立當前平台預設之作業系統原生 Classic Bluetooth RFCOMM 傳輸實例。
/// </summary>
/// <returns>Owning pointer to an IBluetoothTransport implementation. / IBluetoothTransport 實作物件擁有權指標。</returns>
COMPAT_NODISCARD auto CreateDefaultBluetoothTransport() -> std::unique_ptr<IBluetoothTransport>;

} // namespace io
} // namespace cppui
