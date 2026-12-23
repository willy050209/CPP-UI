// filepath: include/ui/io/BluetoothPort.hpp
/**
 * @file BluetoothPort.hpp
 * @brief Declares the non-visual cross-platform Classic Bluetooth RFCOMM component with
 *        Client/Server modes, device discovery, Pimpl encapsulation, and UI-thread event dispatch.
 *        宣告跨平台非視覺 Classic Bluetooth RFCOMM 元件，支援 Client/Server 模式、裝置探索、Pimpl 與 UI 事件派送。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/io/IBluetoothTransport.hpp"
#include "ui/io/IoTypes.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Non-visual cross-platform Classic Bluetooth RFCOMM communication component.
/// Supports device enumeration, client Connect, server Listen/Accept, synchronous Read/Write,
/// and auto-coordinated background listening dispatched onto the UI thread.
/// 跨平台非視覺 Classic Bluetooth RFCOMM 通訊元件，支援裝置列舉、Client 連線、Server 監聽接受、
/// 同步讀寫以及自動協調之背景接收事件派送。
/// </summary>
class BluetoothPort {
public:
    // Callback invoked on the UI thread when bytes arrive / 收到位元組資料時於 UI 執行緒觸發之回呼
    using DataReceivedHandler = std::function<void(const std::vector<std::uint8_t>&)>;
    // Callback invoked on the UI thread when an I/O error occurs / 發生 I/O 錯誤時於 UI 執行緒觸發之回呼
    using ErrorReceivedHandler = std::function<void(const IoError&)>;
    // Callback invoked on the UI thread when connection state changes / 連線狀態變更時於 UI 執行緒觸發之回呼
    using ConnectionChangedHandler = std::function<void(bool)>;

    /// <summary>
    /// Constructs a BluetoothPort using the default OS-native RFCOMM transport.
    /// 使用預設作業系統原生 RFCOMM 傳輸層建構 BluetoothPort。
    /// </summary>
    BluetoothPort();

    /// <summary>
    /// Constructs a BluetoothPort preconfigured with a remote address and RFCOMM channel.
    /// 以指定遠端裝置 MAC 位址與 RFCOMM 通道建構 BluetoothPort。
    /// </summary>
    /// <param name="deviceAddress">Remote Bluetooth MAC address (empty allowed). / 遠端藍牙 MAC 位址（可為空）。</param>
    /// <param name="channel">RFCOMM channel number (0..30). / RFCOMM 通道編號（0..30）。</param>
    /// <exception cref="std::invalid_argument">Thrown on invalid MAC syntax or channel &gt; 30. / 位址格式錯誤或通道超過 30 時擲出。</exception>
    explicit BluetoothPort(compat::string_view deviceAddress, std::uint8_t channel = 1U);

    /// <summary>
    /// Constructs a BluetoothPort with an injected transport (for dependency injection and unit tests).
    /// 使用注入之傳輸層建構 BluetoothPort（用於依賴注入與單元測試）。
    /// </summary>
    /// <param name="transport">Non-null transport instance. / 非空傳輸層實例。</param>
    /// <exception cref="std::invalid_argument">Thrown when transport is null. / 當 transport 為空時擲出。</exception>
    explicit BluetoothPort(std::unique_ptr<IBluetoothTransport> transport);

    /// <summary>
    /// Destructor that stops background listening and disconnects cleanly.
    /// 解構子，安全停止背景監聽並中斷連線。
    /// </summary>
    ~BluetoothPort();

    // Non-copyable, movable / 禁止拷貝，支援移動語意
    BluetoothPort(const BluetoothPort&) = delete;
    auto operator=(const BluetoothPort&) -> BluetoothPort& = delete;
    BluetoothPort(BluetoothPort&& other) noexcept;
    auto operator=(BluetoothPort&& other) noexcept -> BluetoothPort&;

    // --- Configuration Properties / 組態屬性 ---

    /// <summary>
    /// Gets the configured remote Bluetooth MAC address.
    /// 取得設定之遠端藍牙 MAC 位址。
    /// </summary>
    /// <returns>MAC address string view. / MAC 位址字串視圖。</returns>
    COMPAT_NODISCARD auto GetDeviceAddress() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the target remote Bluetooth MAC address (empty clears it).
    /// 設定目標遠端藍牙 MAC 位址（空字串代表清除）。
    /// </summary>
    /// <param name="address">Bluetooth MAC address or empty string. / 藍牙 MAC 位址或空字串。</param>
    /// <exception cref="std::invalid_argument">Thrown when non-empty address has invalid syntax. / 當非空位址格式無效時擲出。</exception>
    auto SetDeviceAddress(compat::string_view address) -> void;

    /// <summary>
    /// Gets the friendly device name hint.
    /// 取得裝置友善名稱提示。
    /// </summary>
    /// <returns>Device name string view. / 裝置名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetDeviceName() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the friendly device name hint.
    /// 設定裝置友善名稱提示。
    /// </summary>
    /// <param name="name">Friendly device name. / 裝置友善名稱。</param>
    auto SetDeviceName(compat::string_view name) -> void;

    /// <summary>
    /// Gets the RFCOMM channel number (0..30).
    /// 取得 RFCOMM 通道編號（0..30）。
    /// </summary>
    /// <returns>RFCOMM channel number. / RFCOMM 通道編號。</returns>
    COMPAT_NODISCARD auto GetChannel() const noexcept -> std::uint8_t;

    /// <summary>
    /// Sets the RFCOMM channel number (0 allows dynamic allocation in Server mode, 1..30 otherwise).
    /// 設定 RFCOMM 通道編號（Server 模式允許 0 由系統自動分配，其餘為 1..30）。
    /// </summary>
    /// <param name="channel">Channel number (0..30). / 通道編號（0..30）。</param>
    /// <exception cref="std::invalid_argument">Thrown when channel &gt; 30. / 當通道超過 30 時擲出。</exception>
    auto SetChannel(std::uint8_t channel) -> void;

    /// <summary>
    /// Gets the configured operating role (Client or Server).
    /// 取得設定之操作角色（Client 或 Server）。
    /// </summary>
    /// <returns>BluetoothRole enum value. / BluetoothRole 列舉值。</returns>
    COMPAT_NODISCARD auto GetRole() const noexcept -> BluetoothRole;

    /// <summary>
    /// Sets the operating role (Client or Server).
    /// 設定操作角色（Client 或 Server）。
    /// </summary>
    /// <param name="role">Operating role. / 操作角色。</param>
    auto SetRole(BluetoothRole role) noexcept -> void;

    /// <summary>
    /// Gets the read timeout in milliseconds.
    /// 取得讀取逾時毫秒數。
    /// </summary>
    /// <returns>Read timeout in milliseconds. / 讀取逾時毫秒數。</returns>
    COMPAT_NODISCARD auto GetReadTimeoutMs() const noexcept -> std::uint32_t;

    /// <summary>
    /// Sets the read timeout in milliseconds.
    /// 設定讀取逾時毫秒數。
    /// </summary>
    /// <param name="timeoutMs">Read timeout in milliseconds. / 讀取逾時毫秒數。</param>
    auto SetReadTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    /// <summary>
    /// Gets the write timeout in milliseconds.
    /// 取得寫入逾時毫秒數。
    /// </summary>
    /// <returns>Write timeout in milliseconds. / 寫入逾時毫秒數。</returns>
    COMPAT_NODISCARD auto GetWriteTimeoutMs() const noexcept -> std::uint32_t;

    /// <summary>
    /// Sets the write timeout in milliseconds.
    /// 設定寫入逾時毫秒數。
    /// </summary>
    /// <param name="timeoutMs">Write timeout in milliseconds. / 寫入逾時毫秒數。</param>
    auto SetWriteTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    /// <summary>
    /// Gets the line delimiter used by WriteLine and ReadLine.
    /// 取得 WriteLine 與 ReadLine 使用之換行分隔字串。
    /// </summary>
    /// <returns>Line delimiter string view. / 換行分隔字串視圖。</returns>
    COMPAT_NODISCARD auto GetNewLine() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the line delimiter used by WriteLine and ReadLine.
    /// 設定 WriteLine 與 ReadLine 使用之換行分隔字串。
    /// </summary>
    /// <param name="newLine">Non-empty delimiter string. / 非空換行分隔字串。</param>
    /// <exception cref="std::invalid_argument">Thrown when newLine is empty. / 當 newLine 為空時擲出。</exception>
    auto SetNewLine(compat::string_view newLine) -> void;

    // --- Connection & Transfer Operations / 連線與資料傳輸操作 ---

    /// <summary>
    /// Opens the endpoint according to the configured Role (Client calls Connect; Server calls Listen).
    /// 依設定之角色開啟端點（Client 呼叫 Connect；Server 呼叫 Listen）。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto Open() -> compat::expected<void, IoError>;

    /// <summary>
    /// Connects to the configured remote Bluetooth address and channel as an RFCOMM client.
    /// 以 RFCOMM 用戶端身分連線至設定之遠端位址與通道。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto Connect() -> compat::expected<void, IoError>;

    /// <summary>
    /// Updates device address and channel, then connects as an RFCOMM client.
    /// 更新遠端位址與通道後以 RFCOMM 用戶端身分連線。
    /// </summary>
    /// <param name="address">Remote Bluetooth MAC address. / 遠端藍牙 MAC 位址。</param>
    /// <param name="channel">RFCOMM channel number (1..30). / RFCOMM 通道編號（1..30）。</param>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto Connect(compat::string_view address, std::uint8_t channel) -> compat::expected<void, IoError>;

    /// <summary>
    /// Starts listening as an RFCOMM server on the configured channel.
    /// 以 RFCOMM 伺服端身分於設定之通道開始監聽。
    /// </summary>
    /// <returns>Bound channel number or IoError on failure. / 實際綁定通道編號或錯誤資訊。</returns>
    auto Listen() -> compat::expected<std::uint8_t, IoError>;

    /// <summary>
    /// Starts listening as an RFCOMM server on the specified channel (0 selects dynamically).
    /// 以 RFCOMM 伺服端身分於指定通道開始監聽（0 代表動態分配）。
    /// </summary>
    /// <param name="channel">Requested channel number (0..30). / 請求通道編號（0..30）。</param>
    /// <returns>Bound channel number or IoError on failure. / 實際綁定通道編號或錯誤資訊。</returns>
    auto Listen(std::uint8_t channel) -> compat::expected<std::uint8_t, IoError>;

    /// <summary>
    /// Waits for an incoming RFCOMM client connection within timeoutMs.
    /// 於指定逾時毫秒數內接受連入的 RFCOMM 用戶端連線。
    /// </summary>
    /// <param name="timeoutMs">Accept timeout in milliseconds. / 等待逾時毫秒數。</param>
    /// <returns>Connected remote device info or IoError on timeout/failure. / 連入之遠端裝置資訊或錯誤資訊。</returns>
    auto Accept(std::uint32_t timeoutMs = 10000U) -> compat::expected<BluetoothDeviceInfo, IoError>;

    /// <summary>
    /// Stops background listening and closes any active connection or listener.
    /// 停止背景監聽並關閉目前連線或監聽 Socket。
    /// </summary>
    auto Disconnect() -> void;

    /// <summary>
    /// Alias for Disconnect().
    /// Disconnect() 之別名。
    /// </summary>
    auto Close() -> void;

    /// <summary>
    /// Queries whether an active RFCOMM client/server connection is established.
    /// 查詢是否已建立作用中之 RFCOMM 連線。
    /// </summary>
    /// <returns>True if connected; otherwise false. / 已連線回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool;

    /// <summary>
    /// Queries whether the server listener socket is currently active.
    /// 查詢伺服端監聽 Socket 目前是否啟用中。
    /// </summary>
    /// <returns>True if listening; otherwise false. / 監聽中回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsListening() const noexcept -> bool;

    /// <summary>
    /// Queries whether the component is currently connected or listening.
    /// 查詢元件目前是否處於連線或監聽狀態。
    /// </summary>
    /// <returns>True if connected or listening; otherwise false. / 若已連線或監聽中則回傳 true。</returns>
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool;

    /// <summary>
    /// Gets the local Bluetooth controller MAC address if available.
    /// 取得本機藍牙控制器 MAC 位址（若可用）。
    /// </summary>
    /// <returns>Formatted MAC address string or empty string. / 格式化 MAC 位址或空字串。</returns>
    COMPAT_NODISCARD auto GetLocalAddress() const -> std::string;

    /// <summary>
    /// Gets information about the currently connected remote device.
    /// 取得目前連線之遠端裝置資訊。
    /// </summary>
    /// <returns>Remote device info optional, or nullopt if disconnected. / 遠端裝置資訊或 nullopt。</returns>
    COMPAT_NODISCARD auto GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo>;

    /// <summary>
    /// Writes raw bytes over the connected RFCOMM channel.
    /// 將原始位元組資料寫入已連線之 RFCOMM 通道。
    /// </summary>
    /// <param name="data">Read-only byte span to send. / 待傳送之唯讀位元組區間。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto Write(compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Writes a UTF-8 string view over the connected RFCOMM channel.
    /// 將 UTF-8 字串視圖寫入已連線之 RFCOMM 通道。
    /// </summary>
    /// <param name="text">Text view to write. / 待寫入之文字視圖。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto Write(compat::string_view text) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Writes a line followed by the configured NewLine delimiter.
    /// 寫入文字行並附加設定之換行分隔字串。
    /// </summary>
    /// <param name="line">Line text without delimiter. / 不含分隔符之文字行。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto WriteLine(compat::string_view line) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Synchronously reads bytes from the connected RFCOMM channel.
    /// 同步自已連線之 RFCOMM 通道讀取位元組。
    /// </summary>
    /// <param name="buffer">Writable destination byte span. / 目的寫入位元組區間。</param>
    /// <returns>Bytes read, or IoError on timeout/disconnect/failure. / 實際讀取位元組數或錯誤資訊。</returns>
    auto Read(compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Synchronously reads bytes until the configured NewLine delimiter or maxBytes limit is reached.
    /// 同步讀取資料直至遇到設定之換行分隔字串或達到 maxBytes 上限。
    /// </summary>
    /// <param name="maxBytes">Maximum bytes to accumulate. / 最多累積位元組上限。</param>
    /// <returns>Line string (without trailing NewLine), or IoError on failure. / 行內容字串或錯誤資訊。</returns>
    auto ReadLine(std::size_t maxBytes = 4096U) -> compat::expected<std::string, IoError>;

    /// <summary>
    /// Explicitly starts the background receive thread if connected.
    /// 若已連線則顯式啟動背景接收執行緒。
    /// </summary>
    /// <returns>Empty expected on success, or IoError if not connected. / 成功回傳空 expected，未連線回傳 IoError。</returns>
    auto StartListening() -> compat::expected<void, IoError>;

    /// <summary>
    /// Stops and joins the background receive thread.
    /// 停止並等待背景接收執行緒結束。
    /// </summary>
    auto StopListening() -> void;

    /// <summary>
    /// Queries whether the background receive thread is currently active.
    /// 查詢背景接收執行緒目前是否執行中。
    /// </summary>
    /// <returns>True if running; otherwise false. / 執行中回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsBackgroundListening() const noexcept -> bool;

    // --- Device Discovery / 裝置探索與配對清單 ---

    /// <summary>
    /// Checks whether Bluetooth is available on the underlying transport.
    /// 檢查底層傳輸是否具備可用藍牙硬體與堆疊。
    /// </summary>
    /// <returns>True if available; otherwise false. / 可用回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsBluetoothAvailable() const noexcept -> bool;

    /// <summary>
    /// Lists Classic Bluetooth devices paired with this host via this instance's transport.
    /// 透過此實例的傳輸層列舉已配對裝置清單。
    /// </summary>
    /// <returns>List of paired devices or IoError. / 已配對裝置清單或錯誤資訊。</returns>
    auto ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    /// <summary>
    /// Scans for nearby discoverable Classic Bluetooth devices via this instance's transport.
    /// 透過此實例的傳輸層掃描鄰近可探索藍牙裝置。
    /// </summary>
    /// <param name="timeoutMs">Scan timeout in milliseconds. / 掃描逾時毫秒數。</param>
    /// <returns>List of discovered devices or IoError. / 探索裝置清單或錯誤資訊。</returns>
    auto DiscoverDevices(std::uint32_t timeoutMs = 4000U) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    /// <summary>
    /// Checks system Bluetooth availability using the default OS transport.
    /// 透過預設系統傳輸層檢查本機藍牙是否可用。
    /// </summary>
    /// <returns>True if available; otherwise false. / 可用回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD static auto IsSystemBluetoothAvailable() -> bool;

    /// <summary>
    /// Lists paired Classic Bluetooth devices using the default OS transport.
    /// 透過預設系統傳輸層列舉已配對裝置。
    /// </summary>
    /// <returns>List of paired devices or IoError. / 已配對裝置清單或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto ListAvailablePairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    /// <summary>
    /// Scans for nearby discoverable Classic Bluetooth devices using the default OS transport.
    /// 透過預設系統傳輸層掃描鄰近可探索藍牙裝置。
    /// </summary>
    /// <param name="timeoutMs">Scan timeout in milliseconds. / 掃描逾時毫秒數。</param>
    /// <returns>List of discovered devices or IoError. / 探索裝置清單或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto DiscoverNearbyDevices(std::uint32_t timeoutMs = 4000U) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    // --- Event Callbacks / 事件回呼 ---

    /// <summary>
    /// Registers a callback invoked on the UI thread when data arrives (auto-starts listening if connected).
    /// 註冊收到資料時於 UI 執行緒觸發之回呼（若已連線將自動啟動背景監聽）。
    /// </summary>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnDataReceived(DataReceivedHandler handler) -> void;

    /// <summary>
    /// Registers a LifetimeToken-guarded data received callback.
    /// 註冊受 LifetimeToken 保護之資料接收回呼。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnDataReceived(core::LifetimeToken token, DataReceivedHandler handler) -> void;

    /// <summary>
    /// Registers a callback invoked on the UI thread when an asynchronous error occurs.
    /// 註冊發生非同步錯誤時於 UI 執行緒觸發之回呼。
    /// </summary>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnErrorReceived(ErrorReceivedHandler handler) -> void;

    /// <summary>
    /// Registers a LifetimeToken-guarded error received callback.
    /// 註冊受 LifetimeToken 保護之錯誤接收回呼。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnErrorReceived(core::LifetimeToken token, ErrorReceivedHandler handler) -> void;

    /// <summary>
    /// Registers a callback invoked on the UI thread when connection state changes.
    /// 註冊連線狀態變更時於 UI 執行緒觸發之回呼。
    /// </summary>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnConnectionChanged(ConnectionChangedHandler handler) -> void;

    /// <summary>
    /// Registers a LifetimeToken-guarded connection changed callback.
    /// 註冊受 LifetimeToken 保護之連線狀態變更回呼。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="handler">Non-empty callback delegate. / 非空回呼委派。</param>
    /// <exception cref="std::invalid_argument">Thrown when handler is empty. / 當 handler 為空時擲出。</exception>
    auto OnConnectionChanged(core::LifetimeToken token, ConnectionChangedHandler handler) -> void;

    /// <summary>
    /// Clears all registered event callbacks.
    /// 清除所有已註冊之事件回呼。
    /// </summary>
    auto ClearHandlers() -> void;

    /// <summary>
    /// Gets the LifetimeToken bound to this BluetoothPort instance.
    /// 取得綁定於本 BluetoothPort 實例之 LifetimeToken。
    /// </summary>
    /// <returns>Associated LifetimeToken. / 對應的 LifetimeToken。</returns>
    COMPAT_NODISCARD auto GetLifetimeToken() const noexcept -> core::LifetimeToken;

private:
    struct Impl;
    // Deep-const Pimpl owning Bluetooth configuration, transport, and listener thread
    // 深常數 Pimpl，封裝藍牙組態、底層傳輸與背景監聽執行緒
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace io

namespace controls {
    // Re-export BluetoothPort in controls namespace / 於 controls 命名空間重新匯出 BluetoothPort 別名
    using BluetoothPort = cppui::io::BluetoothPort;
} // namespace controls
} // namespace cppui
