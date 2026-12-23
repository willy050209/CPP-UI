// filepath: include/ui/io/ISerialTransport.hpp
/**
 * @file ISerialTransport.hpp
 * @brief Abstract transport interface isolating OS-specific serial port APIs
 *        from the high-level SerialPort component for cross-platform support and testing.
 *        抽象序列埠底層傳輸介面，將作業系統原生 API 與高層 SerialPort 元件解耦以利跨平台支援與單元測試。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/io/IoTypes.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Platform abstraction interface for raw serial port I/O operations.
/// 序列埠底層原始 I/O 操作之平台抽象介面。
/// </summary>
class ISerialTransport {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~ISerialTransport() = default;

    /// <summary>
    /// Opens and configures the serial port with the specified parameters.
    /// 依指定參數開啟並設定序列埠。
    /// </summary>
    /// <param name="config">Serial port configuration. / 序列埠組態。</param>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto Open(const SerialConfig& config) -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Closes the serial port and interrupts any blocked operations.
    /// 關閉序列埠並中斷任何阻塞中的操作。
    /// </summary>
    virtual auto Close() noexcept -> void = 0;

    /// <summary>
    /// Queries whether the transport currently holds an open port handle.
    /// 查詢底層傳輸目前是否已開啟序列埠控制代碼。
    /// </summary>
    /// <returns>True if open; otherwise false. / 已開啟回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD virtual auto IsOpen() const noexcept -> bool = 0;

    /// <summary>
    /// Writes bytes to the serial port within the specified timeout.
    /// 於指定逾時時間內將位元組寫入序列埠。
    /// </summary>
    /// <param name="data">Read-only byte buffer to transmit. / 待傳送之唯讀位元組緩衝區。</param>
    /// <param name="timeoutMs">Write timeout in milliseconds. / 寫入逾時毫秒數。</param>
    /// <returns>Number of bytes written, or IoError on failure. / 實際寫入位元組數或錯誤資訊。</returns>
    virtual auto Write(
        compat::span<const std::uint8_t> data,
        std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> = 0;

    /// <summary>
    /// Reads available bytes from the serial port within the specified timeout.
    /// 於指定逾時時間內從序列埠讀取位元組。
    /// </summary>
    /// <param name="buffer">Writable destination buffer. / 目的寫入緩衝區。</param>
    /// <param name="timeoutMs">Read timeout in milliseconds. / 讀取逾時毫秒數。</param>
    /// <returns>Number of bytes read, or IoError on timeout/disconnect/failure. / 實際讀取位元組數或錯誤資訊。</returns>
    virtual auto Read(
        compat::span<std::uint8_t> buffer,
        std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> = 0;

    /// <summary>
    /// Flushes queued outbound data to the OS driver / wire.
    /// 將尚未送出之輸出資料刷新至作業系統驅動程式。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto Flush() -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Discards pending input and output driver buffers.
    /// 清除驅動程式中尚未處理之輸入與輸出緩衝區。
    /// </summary>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto DiscardBuffers() -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Sets the Data Terminal Ready (DTR) modem control signal.
    /// 設定 DTR（資料終端機就緒）控制訊號狀態。
    /// </summary>
    /// <param name="enabled">True to assert DTR; false to clear. / true 啟用、false 清除。</param>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto SetDtr(bool enabled) -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Sets the Request To Send (RTS) modem control signal.
    /// 設定 RTS（請求傳送）控制訊號狀態。
    /// </summary>
    /// <param name="enabled">True to assert RTS; false to clear. / true 啟用、false 清除。</param>
    /// <returns>Empty expected on success, or IoError on failure. / 成功回傳空 expected，失敗回傳 IoError。</returns>
    virtual auto SetRts(bool enabled) -> compat::expected<void, IoError> = 0;

    /// <summary>
    /// Enumerates serial ports currently visible to the operating system.
    /// 列舉作業系統目前可見之所有序列埠。
    /// </summary>
    /// <returns>List of discovered SerialPortInfo records. / 探測到的序列埠資訊清單。</returns>
    COMPAT_NODISCARD virtual auto ListPorts() -> std::vector<SerialPortInfo> = 0;
};

/// <summary>
/// Creates the default OS-native serial transport instance for the current platform.
/// 建立當前平台預設之作業系統原生序列埠傳輸實例。
/// </summary>
/// <returns>Owning pointer to an ISerialTransport implementation. / ISerialTransport 實作物件擁有權指標。</returns>
COMPAT_NODISCARD auto CreateDefaultSerialTransport() -> std::unique_ptr<ISerialTransport>;

} // namespace io
} // namespace cppui
