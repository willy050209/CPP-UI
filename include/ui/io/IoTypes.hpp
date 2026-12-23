// filepath: include/ui/io/IoTypes.hpp
/**
 * @file IoTypes.hpp
 * @brief Shared error codes, configuration structs, enumerations, and pure validation/parsing
 *        utilities for CPPUI serial port and Classic Bluetooth RFCOMM components.
 *        CPPUI 序列埠與 Classic Bluetooth RFCOMM 元件共用錯誤碼、組態結構、列舉與純函數驗證／解析工具。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include "compat/Compat.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Structured error codes returned by serial port and Bluetooth I/O operations.
/// 序列埠與藍牙 I/O 操作回傳之結構化錯誤碼。
/// </summary>
enum class IoErrorCode : std::uint32_t {
    None = 0,
    InvalidArgument,
    NotOpen,
    AlreadyOpen,
    NotFound,
    AccessDenied,
    Busy,
    Timeout,
    Disconnected,
    ConnectionRefused,
    NotSupported,
    IoFailure,
    Cancelled
};

/// <summary>
/// Error descriptor combining a structured error code, human-readable message, and raw OS error code.
/// 結合結構化錯誤碼、可讀訊息與作業系統原始錯誤碼之錯誤描述結構。
/// </summary>
struct IoError {
    IoErrorCode  code = IoErrorCode::None;
    std::string  message;
    std::int32_t osErrorCode = 0;

    /// <summary>
    /// Creates an IoError instance with the specified code, message, and optional OS error code.
    /// 建立具備指定錯誤碼、訊息與可選 OS 錯誤碼之 IoError 實例。
    /// </summary>
    /// <param name="errCode">Structured error code. / 結構化錯誤碼。</param>
    /// <param name="errMsg">Human-readable message. / 可讀錯誤訊息。</param>
    /// <param name="osCode">Optional raw OS error code. / 可選原始作業系統錯誤碼。</param>
    /// <returns>Constructed IoError instance. / 建構完成的 IoError 實例。</returns>
    COMPAT_NODISCARD static auto Make(
        IoErrorCode errCode,
        compat::string_view errMsg,
        std::int32_t osCode = 0
    ) -> IoError;
};

/// <summary>
/// Serial port parity checking modes.
/// 序列埠同位元檢查模式。
/// </summary>
enum class SerialParity : std::uint8_t {
    None = 0,
    Odd,
    Even,
    Mark,
    Space
};

/// <summary>
/// Serial port stop bit counts.
/// 序列埠停止位元長度。
/// </summary>
enum class SerialStopBits : std::uint8_t {
    One = 0,
    OnePointFive,
    Two
};

/// <summary>
/// Serial port flow control schemes.
/// 序列埠流量控制模式。
/// </summary>
enum class SerialFlowControl : std::uint8_t {
    None = 0,
    HardwareRtsCts,
    SoftwareXonXoff
};

/// <summary>
/// Immutable-friendly configuration record for opening a serial port.
/// 開啟序列埠所需之組態描述結構。
/// </summary>
struct SerialConfig {
    std::string       portName;
    std::uint32_t     baudRate = 115200U;
    std::uint8_t      dataBits = 8U;
    SerialParity      parity = SerialParity::None;
    SerialStopBits    stopBits = SerialStopBits::One;
    SerialFlowControl flowControl = SerialFlowControl::None;
    std::uint32_t     readTimeoutMs = 500U;
    std::uint32_t     writeTimeoutMs = 500U;
    bool              dtrEnable = false;
    bool              rtsEnable = false;
    std::string       newLine = "\n";
};

/// <summary>
/// Metadata describing a discovered serial port endpoint.
/// 描述已探測序列埠端點之中繼資訊。
/// </summary>
struct SerialPortInfo {
    std::string portName;
    std::string description;
    std::string hardwareId;
};

/// <summary>
/// Operating role for a Classic Bluetooth RFCOMM endpoint.
/// Classic Bluetooth RFCOMM 端點操作角色。
/// </summary>
enum class BluetoothRole : std::uint8_t {
    Client = 0,
    Server
};

/// <summary>
/// Metadata describing a paired or discovered Classic Bluetooth device.
/// 描述已配對或已探索 Classic Bluetooth 裝置之中繼資訊。
/// </summary>
struct BluetoothDeviceInfo {
    std::string   name;
    std::string   address;
    bool          isPaired = false;
    bool          isConnected = false;
    std::uint32_t deviceClass = 0U;
};

/// <summary>
/// Configuration record for a Classic Bluetooth RFCOMM connection or listener.
/// Classic Bluetooth RFCOMM 連線或監聽端之組態描述結構。
/// </summary>
struct BluetoothConfig {
    std::string   deviceAddress;
    std::string   deviceName;
    std::uint8_t  channel = 1U;
    BluetoothRole role = BluetoothRole::Client;
    std::uint32_t readTimeoutMs = 500U;
    std::uint32_t writeTimeoutMs = 500U;
    std::string   newLine = "\n";
};

/// <summary>
/// Pure static utility helpers for validating configs, converting enums, and normalizing addresses/port names.
/// 提供組態驗證、列舉轉換以及位址／埠名稱正規化之純靜態工具類別。
/// </summary>
class IoUtilities final {
public:
    /// <summary>
    /// Converts an IoErrorCode value to its canonical string representation.
    /// 將 IoErrorCode 列舉值轉為標準字串名稱。
    /// </summary>
    /// <param name="code">Error code to convert. / 欲轉換之錯誤碼。</param>
    /// <returns>Canonical string view. / 標準字串視圖。</returns>
    COMPAT_NODISCARD static auto ErrorCodeToString(IoErrorCode code) noexcept -> compat::string_view;

    /// <summary>
    /// Normalizes a Windows COM port name (prefixing COM10+ with "\\.\").
    /// 正規化 Windows COM 埠名稱（將 COM10 以上加上 "\\.\" 前綴）。
    /// </summary>
    /// <param name="portName">Input port name. / 輸入埠名稱。</param>
    /// <returns>Normalized Windows device path. / 正規化後的 Windows 裝置路徑。</returns>
    COMPAT_NODISCARD static auto NormalizeWindowsComPort(compat::string_view portName) -> std::string;

    /// <summary>
    /// Validates a SerialConfig structure before opening the port.
    /// 於開啟序列埠前驗證 SerialConfig 組態合法性。
    /// </summary>
    /// <param name="config">Configuration to validate. / 待驗證之組態。</param>
    /// <returns>Empty expected on success, or IoError describing the violation. / 合法回傳空 expected，否則回傳 IoError。</returns>
    COMPAT_NODISCARD static auto ValidateSerialConfig(const SerialConfig& config) -> compat::expected<void, IoError>;

    /// <summary>
    /// Parses a Bluetooth MAC address ("AA:BB:CC:DD:EE:FF" or "AA-BB-CC-DD-EE-FF") into a 48-bit integer.
    /// 將藍牙 MAC 位址字串解析為 48-bit 整數。
    /// </summary>
    /// <param name="text">Input MAC address string view. / 輸入 MAC 位址字串。</param>
    /// <returns>Parsed 48-bit address or IoError on invalid syntax. / 解析後的 48-bit 位址或格式錯誤。</returns>
    COMPAT_NODISCARD static auto ParseBluetoothAddress(compat::string_view text) -> compat::expected<std::uint64_t, IoError>;

    /// <summary>
    /// Formats a 48-bit Bluetooth address into uppercase colon-separated form ("XX:XX:XX:XX:XX:XX").
    /// 將 48-bit 藍牙位址格式化為大寫冒號分隔字串 ("XX:XX:XX:XX:XX:XX")。
    /// </summary>
    /// <param name="address">48-bit Bluetooth address value. / 48-bit 藍牙位址數值。</param>
    /// <returns>Formatted MAC address string. / 格式化後的 MAC 位址字串。</returns>
    COMPAT_NODISCARD static auto FormatBluetoothAddress(std::uint64_t address) -> std::string;

    /// <summary>
    /// Converts a SerialParity value to its canonical string name.
    /// 將 SerialParity 列舉值轉為標準字串名稱。
    /// </summary>
    /// <param name="parity">Parity mode. / 同位檢查模式。</param>
    /// <returns>Canonical string view. / 標準字串視圖。</returns>
    COMPAT_NODISCARD static auto ParityToString(SerialParity parity) noexcept -> compat::string_view;

    /// <summary>
    /// Parses a SerialParity value from a string name (case-sensitive canonical names).
    /// 從標準名稱解析 SerialParity 列舉值。
    /// </summary>
    /// <param name="text">Input string view. / 輸入字串視圖。</param>
    /// <returns>Parsed SerialParity or nullopt if unknown. / 解析成功之列舉值，未知則為 nullopt。</returns>
    COMPAT_NODISCARD static auto ParseParity(compat::string_view text) noexcept -> compat::optional<SerialParity>;

    /// <summary>
    /// Converts a SerialStopBits value to its canonical string name.
    /// 將 SerialStopBits 列舉值轉為標準字串名稱。
    /// </summary>
    /// <param name="stopBits">Stop bit mode. / 停止位元模式。</param>
    /// <returns>Canonical string view. / 標準字串視圖。</returns>
    COMPAT_NODISCARD static auto StopBitsToString(SerialStopBits stopBits) noexcept -> compat::string_view;

    /// <summary>
    /// Parses a SerialStopBits value from a string name.
    /// 從標準名稱解析 SerialStopBits 列舉值。
    /// </summary>
    /// <param name="text">Input string view. / 輸入字串視圖。</param>
    /// <returns>Parsed SerialStopBits or nullopt if unknown. / 解析成功之列舉值，未知則為 nullopt。</returns>
    COMPAT_NODISCARD static auto ParseStopBits(compat::string_view text) noexcept -> compat::optional<SerialStopBits>;

    /// <summary>
    /// Converts a SerialFlowControl value to its canonical string name.
    /// 將 SerialFlowControl 列舉值轉為標準字串名稱。
    /// </summary>
    /// <param name="flowControl">Flow control mode. / 流量控制模式。</param>
    /// <returns>Canonical string view. / 標準字串視圖。</returns>
    COMPAT_NODISCARD static auto FlowControlToString(SerialFlowControl flowControl) noexcept -> compat::string_view;

    /// <summary>
    /// Parses a SerialFlowControl value from a string name.
    /// 從標準名稱解析 SerialFlowControl 列舉值。
    /// </summary>
    /// <param name="text">Input string view. / 輸入字串視圖。</param>
    /// <returns>Parsed SerialFlowControl or nullopt if unknown. / 解析成功之列舉值，未知則為 nullopt。</returns>
    COMPAT_NODISCARD static auto ParseFlowControl(compat::string_view text) noexcept -> compat::optional<SerialFlowControl>;

    /// <summary>
    /// Converts a BluetoothRole value to its canonical string name.
    /// 將 BluetoothRole 列舉值轉為標準字串名稱。
    /// </summary>
    /// <param name="role">Bluetooth role. / 藍牙角色。</param>
    /// <returns>Canonical string view. / 標準字串視圖。</returns>
    COMPAT_NODISCARD static auto BluetoothRoleToString(BluetoothRole role) noexcept -> compat::string_view;

    /// <summary>
    /// Parses a BluetoothRole value from a string name.
    /// 從標準名稱解析 BluetoothRole 列舉值。
    /// </summary>
    /// <param name="text">Input string view. / 輸入字串視圖。</param>
    /// <returns>Parsed BluetoothRole or nullopt if unknown. / 解析成功之列舉值，未知則為 nullopt。</returns>
    COMPAT_NODISCARD static auto ParseBluetoothRole(compat::string_view text) noexcept -> compat::optional<BluetoothRole>;
};

} // namespace io
} // namespace cppui
