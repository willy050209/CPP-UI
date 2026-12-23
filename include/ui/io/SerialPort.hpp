// filepath: include/ui/io/SerialPort.hpp
/**
 * @file SerialPort.hpp
 * @brief Declares the non-visual cross-platform SerialPort component with Pimpl encapsulation,
 *        synchronous Read/Write APIs, and auto-coordinated UI-thread event dispatch.
 *        宣告跨平台非視覺 SerialPort 元件，具備 Pimpl 封裝、同步讀寫 API 與自動協調之 UI 執行緒事件派送。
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
#include "ui/io/ISerialTransport.hpp"
#include "ui/io/IoTypes.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Non-visual cross-platform serial port communication component (aligned with WinForms SerialPort).
/// Supports synchronous Read/Write and automatic background listening dispatched to the UI thread via Application::Post.
/// 跨平台非視覺序列埠通訊元件，支援同步讀寫與自動協調之背景監聽（透過 Application::Post 派送至 UI 執行緒）。
/// </summary>
class SerialPort {
public:
    // Callback invoked on the UI thread when bytes are received / 收到位元組資料時於 UI 執行緒觸發之回呼
    using DataReceivedHandler = std::function<void(const std::vector<std::uint8_t>&)>;
    // Callback invoked on the UI thread when an I/O error occurs / 發生 I/O 錯誤時於 UI 執行緒觸發之回呼
    using ErrorReceivedHandler = std::function<void(const IoError&)>;
    // Callback invoked on the UI thread when open/close state changes / 連線狀態變更時於 UI 執行緒觸發之回呼
    using ConnectionChangedHandler = std::function<void(bool)>;

    /// <summary>
    /// Constructs a SerialPort using the default OS-native transport.
    /// 使用預設作業系統原生傳輸層建構 SerialPort。
    /// </summary>
    SerialPort();

    /// <summary>
    /// Constructs a SerialPort configured with a port name and baud rate.
    /// 以指定序列埠名稱與鮑率建構 SerialPort。
    /// </summary>
    /// <param name="portName">OS port name (e.g. "COM3" or "/dev/ttyUSB0"). / 系統埠名稱。</param>
    /// <param name="baudRate">Baud rate; must be greater than 0. / 鮑率，必須大於 0。</param>
    /// <exception cref="std::invalid_argument">Thrown when baudRate is 0. / 當 baudRate 為 0 時擲出。</exception>
    explicit SerialPort(compat::string_view portName, std::uint32_t baudRate = 115200U);

    /// <summary>
    /// Constructs a SerialPort with an injected transport (for dependency injection and unit tests).
    /// 使用注入之傳輸層建構 SerialPort（用於依賴注入與單元測試）。
    /// </summary>
    /// <param name="transport">Non-null transport instance. / 非空傳輸層實例。</param>
    /// <exception cref="std::invalid_argument">Thrown when transport is null. / 當 transport 為空時擲出。</exception>
    explicit SerialPort(std::unique_ptr<ISerialTransport> transport);

    /// <summary>
    /// Destructor that stops background listening and closes the port safely.
    /// 解構子，安全停止背景監聽並關閉序列埠。
    /// </summary>
    ~SerialPort();

    // Non-copyable, movable / 禁止拷貝，支援移動語意
    SerialPort(const SerialPort&) = delete;
    auto operator=(const SerialPort&) -> SerialPort& = delete;
    SerialPort(SerialPort&& other) noexcept;
    auto operator=(SerialPort&& other) noexcept -> SerialPort&;

    // --- Configuration Properties / 組態屬性 ---

    /// <summary>
    /// Gets the configured port name.
    /// 取得設定之序列埠名稱。
    /// </summary>
    /// <returns>Port name string view. / 埠名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetPortName() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the target serial port name.
    /// 設定目標序列埠名稱。
    /// </summary>
    /// <param name="portName">OS port name. / 系統埠名稱。</param>
    auto SetPortName(compat::string_view portName) -> void;

    /// <summary>
    /// Gets the configured baud rate.
    /// 取得設定之鮑率。
    /// </summary>
    /// <returns>Baud rate in bits per second. / 鮑率 (bps)。</returns>
    COMPAT_NODISCARD auto GetBaudRate() const noexcept -> std::uint32_t;

    /// <summary>
    /// Sets the baud rate.
    /// 設定鮑率。
    /// </summary>
    /// <param name="baudRate">Baud rate; must be greater than 0. / 鮑率，必須大於 0。</param>
    /// <exception cref="std::invalid_argument">Thrown when baudRate is 0. / 當 baudRate 為 0 時擲出。</exception>
    auto SetBaudRate(std::uint32_t baudRate) -> void;

    /// <summary>
    /// Gets the configured data bit width (5..8).
    /// 取得資料位元數（5..8）。
    /// </summary>
    /// <returns>Data bit width. / 資料位元數。</returns>
    COMPAT_NODISCARD auto GetDataBits() const noexcept -> std::uint8_t;

    /// <summary>
    /// Sets the data bit width (must be 5, 6, 7, or 8).
    /// 設定資料位元數（必須為 5、6、7 或 8）。
    /// </summary>
    /// <param name="dataBits">Data bit width (5..8). / 資料位元數。</param>
    /// <exception cref="std::invalid_argument">Thrown when dataBits is outside 5..8. / 當超出 5..8 時擲出。</exception>
    auto SetDataBits(std::uint8_t dataBits) -> void;

    /// <summary>
    /// Gets the configured parity checking mode.
    /// 取得同位檢查模式。
    /// </summary>
    /// <returns>SerialParity enum value. / SerialParity 列舉值。</returns>
    COMPAT_NODISCARD auto GetParity() const noexcept -> SerialParity;

    /// <summary>
    /// Sets the parity checking mode.
    /// 設定同位檢查模式。
    /// </summary>
    /// <param name="parity">Parity mode. / 同位檢查模式。</param>
    auto SetParity(SerialParity parity) noexcept -> void;

    /// <summary>
    /// Gets the configured stop bits mode.
    /// 取得停止位元模式。
    /// </summary>
    /// <returns>SerialStopBits enum value. / SerialStopBits 列舉值。</returns>
    COMPAT_NODISCARD auto GetStopBits() const noexcept -> SerialStopBits;

    /// <summary>
    /// Sets the stop bits mode.
    /// 設定停止位元模式。
    /// </summary>
    /// <param name="stopBits">Stop bits mode. / 停止位元模式。</param>
    auto SetStopBits(SerialStopBits stopBits) noexcept -> void;

    /// <summary>
    /// Gets the configured flow control mode.
    /// 取得流量控制模式。
    /// </summary>
    /// <returns>SerialFlowControl enum value. / SerialFlowControl 列舉值。</returns>
    COMPAT_NODISCARD auto GetFlowControl() const noexcept -> SerialFlowControl;

    /// <summary>
    /// Sets the flow control mode.
    /// 設定流量控制模式。
    /// </summary>
    /// <param name="flowControl">Flow control mode. / 流量控制模式。</param>
    auto SetFlowControl(SerialFlowControl flowControl) noexcept -> void;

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
    /// <param name="timeoutMs">Timeout in milliseconds. / 逾時毫秒數。</param>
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
    /// <param name="timeoutMs">Timeout in milliseconds. / 逾時毫秒數。</param>
    auto SetWriteTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    /// <summary>
    /// Gets the DTR line state.
    /// 取得 DTR 訊號狀態。
    /// </summary>
    /// <returns>True if DTR is enabled. / 若啟用 DTR 則回傳 true。</returns>
    COMPAT_NODISCARD auto GetDtrEnable() const noexcept -> bool;

    /// <summary>
    /// Sets the DTR line state (applies immediately when open).
    /// 設定 DTR 訊號狀態（開啟狀態下將立即套用至硬體）。
    /// </summary>
    /// <param name="enabled">True to assert DTR. / true 啟用 DTR。</param>
    auto SetDtrEnable(bool enabled) -> void;

    /// <summary>
    /// Gets the RTS line state.
    /// 取得 RTS 訊號狀態。
    /// </summary>
    /// <returns>True if RTS is enabled. / 若啟用 RTS 則回傳 true。</returns>
    COMPAT_NODISCARD auto GetRtsEnable() const noexcept -> bool;

    /// <summary>
    /// Sets the RTS line state (applies immediately when open).
    /// 設定 RTS 訊號狀態（開啟狀態下將立即套用至硬體）。
    /// </summary>
    /// <param name="enabled">True to assert RTS. / true 啟用 RTS。</param>
    auto SetRtsEnable(bool enabled) -> void;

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

    // --- Operations / 操作介面 ---

    /// <summary>
    /// Opens the configured serial port and auto-starts listening if data handlers are registered.
    /// 開啟已設定之序列埠；若已註冊資料接收回呼則自動啟動背景監聽。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto Open() -> compat::expected<void, IoError>;

    /// <summary>
    /// Stops background listening and closes the serial port.
    /// 停止背景監聽並關閉序列埠。
    /// </summary>
    auto Close() -> void;

    /// <summary>
    /// Queries whether the serial port is currently open.
    /// 查詢序列埠目前是否為開啟狀態。
    /// </summary>
    /// <returns>True if open; otherwise false. / 已開啟回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool;

    /// <summary>
    /// Writes raw bytes to the open serial port.
    /// 將原始位元組資料寫入已開啟之序列埠。
    /// </summary>
    /// <param name="data">Read-only byte span to send. / 待傳送之唯讀位元組區間。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto Write(compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Writes a UTF-8 string view to the open serial port.
    /// 將 UTF-8 字串視圖寫入已開啟之序列埠。
    /// </summary>
    /// <param name="text">Text view to write. / 待寫入之文字視圖。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto Write(compat::string_view text) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Writes a text string followed by the configured NewLine delimiter.
    /// 寫入文字內容並附加設定之換行分隔字串。
    /// </summary>
    /// <param name="line">Line text without trailing delimiter. / 不含結尾換行之文字內容。</param>
    /// <returns>Bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    auto WriteLine(compat::string_view line) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Synchronously reads available bytes from the open serial port.
    /// 同步從已開啟之序列埠讀取位元組資料。
    /// </summary>
    /// <param name="buffer">Writable destination buffer. / 目的寫入緩衝區。</param>
    /// <returns>Bytes read, or IoError on timeout/disconnect/failure. / 實際讀取位元組數或錯誤資訊。</returns>
    auto Read(compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError>;

    /// <summary>
    /// Synchronously reads bytes until the configured NewLine delimiter or maxBytes limit is reached.
    /// 同步讀取資料直至遇到設定之換行分隔字串或達到 maxBytes 上限。
    /// </summary>
    /// <param name="maxBytes">Maximum bytes to accumulate before stopping. / 最多累積位元組上限。</param>
    /// <returns>Line content (without trailing NewLine), or IoError on failure. / 行內容字串或錯誤資訊。</returns>
    auto ReadLine(std::size_t maxBytes = 4096U) -> compat::expected<std::string, IoError>;

    /// <summary>
    /// Flushes outbound data to the OS serial driver.
    /// 將輸出緩衝區資料刷新至作業系統驅動程式。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto Flush() -> compat::expected<void, IoError>;

    /// <summary>
    /// Discards unread input and unsent output buffers.
    /// 捨棄尚未讀取之輸入與尚未送出之輸出緩衝區。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    auto DiscardBuffers() -> compat::expected<void, IoError>;

    /// <summary>
    /// Explicitly starts the background receive thread if the port is open.
    /// 若序列埠已開啟則顯式啟動背景接收執行緒。
    /// </summary>
    /// <returns>Empty expected on success, or IoError if closed. / 成功回傳空 expected，未開啟回傳 IoError。</returns>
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
    /// <returns>True if listening; otherwise false. / 監聽中回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto IsListening() const noexcept -> bool;

    /// <summary>
    /// Enumerates serial ports available on the current operating system.
    /// 列舉當前作業系統可用的序列埠清單。
    /// </summary>
    /// <returns>List of discovered SerialPortInfo entries. / 可用序列埠資訊清單。</returns>
    COMPAT_NODISCARD static auto ListAvailablePorts() -> std::vector<SerialPortInfo>;

    // --- Event Callbacks / 事件回呼 ---

    /// <summary>
    /// Registers a callback invoked on the UI thread when data arrives (auto-starts listening if open).
    /// 註冊收到資料時於 UI 執行緒觸發之回呼（若埠已開啟將自動啟動背景監聽）。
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
    /// Gets the LifetimeToken bound to this SerialPort instance.
    /// 取得綁定於本 SerialPort 實例之 LifetimeToken。
    /// </summary>
    /// <returns>Associated LifetimeToken. / 對應的 LifetimeToken。</returns>
    COMPAT_NODISCARD auto GetLifetimeToken() const noexcept -> core::LifetimeToken;

private:
    struct Impl;
    // Deep-const Pimpl owning serial port configuration, transport, and listener thread
    // 深常數 Pimpl，封裝序列埠組態、底層傳輸與背景監聽執行緒
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace io

namespace controls {
    // Re-export SerialPort in controls namespace / 於 controls 命名空間重新匯出 SerialPort 別名
    using SerialPort = cppui::io::SerialPort;
} // namespace controls
} // namespace cppui
