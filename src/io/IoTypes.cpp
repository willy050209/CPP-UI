// filepath: src/io/IoTypes.cpp
/**
 * @file IoTypes.cpp
 * @brief Implements shared I/O error formatting, serial config validation,
 *        Windows COM port normalization, and Bluetooth MAC address parsing/formatting.
 *        實作共用 I/O 錯誤格式化、序列埠組態驗證、Windows COM 埠正規化與藍牙 MAC 解析／格式化工具。
 */

#include "ui/io/IoTypes.hpp"
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>

namespace cppui {
namespace io {

namespace {

/// <summary>
/// Converts a single hexadecimal ASCII character to its numeric nibble (0..15).
/// 將單一十六進位 ASCII 字元轉為數值（0..15）。
/// </summary>
/// <param name="ch">Input character. / 輸入字元。</param>
/// <returns>Numeric value 0..15, or nullopt if invalid. / 數值 0..15，非法字元回傳 nullopt。</returns>
COMPAT_NODISCARD auto HexDigitToValue(const char ch) noexcept -> compat::optional<std::uint8_t> {
    if (ch >= '0' && ch <= '9') {
        return static_cast<std::uint8_t>(ch - '0');
    }
    if (ch >= 'a' && ch <= 'f') {
        return static_cast<std::uint8_t>(10 + (ch - 'a'));
    }
    if (ch >= 'A' && ch <= 'F') {
        return static_cast<std::uint8_t>(10 + (ch - 'A'));
    }
    return compat::nullopt;
}

} // namespace

auto IoError::Make(
    const IoErrorCode errCode,
    const compat::string_view errMsg,
    const std::int32_t osCode
) -> IoError {
    IoError err;
    err.code = errCode;
    err.message.assign(errMsg.data(), errMsg.size());
    err.osErrorCode = osCode;
    return err;
}

auto IoUtilities::ErrorCodeToString(const IoErrorCode code) noexcept -> compat::string_view {
    switch (code) {
        case IoErrorCode::None:              return "None";
        case IoErrorCode::InvalidArgument:   return "InvalidArgument";
        case IoErrorCode::NotOpen:           return "NotOpen";
        case IoErrorCode::AlreadyOpen:       return "AlreadyOpen";
        case IoErrorCode::NotFound:          return "NotFound";
        case IoErrorCode::AccessDenied:      return "AccessDenied";
        case IoErrorCode::Busy:              return "Busy";
        case IoErrorCode::Timeout:           return "Timeout";
        case IoErrorCode::Disconnected:      return "Disconnected";
        case IoErrorCode::ConnectionRefused: return "ConnectionRefused";
        case IoErrorCode::NotSupported:      return "NotSupported";
        case IoErrorCode::IoFailure:         return "IoFailure";
        case IoErrorCode::Cancelled:         return "Cancelled";
        default:                             return "Unknown";
    }
}

auto IoUtilities::NormalizeWindowsComPort(const compat::string_view portName) -> std::string {
    if (portName.empty()) {
        return "";
    }
    const compat::string_view devicePrefix = "\\\\.\\";
    if (portName.size() >= devicePrefix.size() &&
        portName.substr(0, devicePrefix.size()) == devicePrefix) {
        return std::string(portName.data(), portName.size());
    }
    // Check case-insensitive "COM" prefix followed by digits
    // 檢查不分大小寫的 "COM" 前綴與數字編號
    if (portName.size() > 3U &&
        (portName[0] == 'C' || portName[0] == 'c') &&
        (portName[1] == 'O' || portName[1] == 'o') &&
        (portName[2] == 'M' || portName[2] == 'm')) {
        std::uint32_t portNum = 0U;
        bool allDigits = true;
        for (std::size_t i = 3U; i < portName.size(); ++i) {
            const unsigned char ch = static_cast<unsigned char>(portName[i]);
            if (std::isdigit(ch) == 0) {
                allDigits = false;
                break;
            }
            portNum = (portNum * 10U) + static_cast<std::uint32_t>(ch - '0');
        }
        if (allDigits && portNum >= 10U) {
            return "\\\\.\\" + std::string(portName.data(), portName.size());
        }
    }
    return std::string(portName.data(), portName.size());
}

auto IoUtilities::ValidateSerialConfig(const SerialConfig& config) -> compat::expected<void, IoError> {
    if (config.portName.empty()) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Serial port name cannot be empty."));
    }
    if (config.baudRate == 0U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Serial baud rate must be greater than zero."));
    }
    if (config.dataBits < 5U || config.dataBits > 8U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Serial data bits must be in range 5..8."));
    }
    if (config.newLine.empty()) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Serial newLine delimiter cannot be empty."));
    }
    return {};
}

auto IoUtilities::ParseBluetoothAddress(const compat::string_view text) -> compat::expected<std::uint64_t, IoError> {
    // Expected format: "AA:BB:CC:DD:EE:FF" or "AA-BB-CC-DD-EE-FF" (17 chars)
    // 預期格式為 17 字元之冒號或連字號分隔 MAC 位址
    if (text.size() != 17U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Bluetooth MAC address must be 17 characters long."));
    }
    const char sep = text[2];
    if (sep != ':' && sep != '-') {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Bluetooth MAC address must use ':' or '-' separators."));
    }

    std::uint64_t result = 0U;
    for (std::size_t octet = 0U; octet < 6U; ++octet) {
        const std::size_t base = octet * 3U;
        if (octet > 0U && text[base - 1U] != sep) {
            return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Bluetooth MAC address uses inconsistent separators."));
        }
        const auto hi = HexDigitToValue(text[base]);
        const auto lo = HexDigitToValue(text[base + 1U]);
        if (!hi.has_value() || !lo.has_value()) {
            return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "Bluetooth MAC address contains non-hex characters."));
        }
        const std::uint64_t byteVal = static_cast<std::uint64_t>((*hi << 4U) | *lo);
        result = (result << 8U) | byteVal;
    }
    return result;
}

auto IoUtilities::FormatBluetoothAddress(const std::uint64_t address) -> std::string {
    static constexpr const char kHex[] = "0123456789ABCDEF";
    std::string out(17U, ':');
    for (std::size_t i = 0U; i < 6U; ++i) {
        const std::uint32_t shift = static_cast<std::uint32_t>((5U - i) * 8U);
        const std::uint8_t byteVal = static_cast<std::uint8_t>((address >> shift) & 0xFFU);
        out[i * 3U] = kHex[(byteVal >> 4U) & 0x0FU];
        out[(i * 3U) + 1U] = kHex[byteVal & 0x0FU];
    }
    return out;
}

auto IoUtilities::ParityToString(const SerialParity parity) noexcept -> compat::string_view {
    switch (parity) {
        case SerialParity::None:  return "None";
        case SerialParity::Odd:   return "Odd";
        case SerialParity::Even:  return "Even";
        case SerialParity::Mark:  return "Mark";
        case SerialParity::Space: return "Space";
        default:                  return "None";
    }
}

auto IoUtilities::ParseParity(const compat::string_view text) noexcept -> compat::optional<SerialParity> {
    if (text == "None")  return SerialParity::None;
    if (text == "Odd")   return SerialParity::Odd;
    if (text == "Even")  return SerialParity::Even;
    if (text == "Mark")  return SerialParity::Mark;
    if (text == "Space") return SerialParity::Space;
    return compat::nullopt;
}

auto IoUtilities::StopBitsToString(const SerialStopBits stopBits) noexcept -> compat::string_view {
    switch (stopBits) {
        case SerialStopBits::One:          return "One";
        case SerialStopBits::OnePointFive: return "OnePointFive";
        case SerialStopBits::Two:          return "Two";
        default:                           return "One";
    }
}

auto IoUtilities::ParseStopBits(const compat::string_view text) noexcept -> compat::optional<SerialStopBits> {
    if (text == "One")          return SerialStopBits::One;
    if (text == "OnePointFive") return SerialStopBits::OnePointFive;
    if (text == "Two")          return SerialStopBits::Two;
    return compat::nullopt;
}

auto IoUtilities::FlowControlToString(const SerialFlowControl flowControl) noexcept -> compat::string_view {
    switch (flowControl) {
        case SerialFlowControl::None:            return "None";
        case SerialFlowControl::HardwareRtsCts:  return "HardwareRtsCts";
        case SerialFlowControl::SoftwareXonXoff: return "SoftwareXonXoff";
        default:                                 return "None";
    }
}

auto IoUtilities::ParseFlowControl(const compat::string_view text) noexcept -> compat::optional<SerialFlowControl> {
    if (text == "None")            return SerialFlowControl::None;
    if (text == "HardwareRtsCts")  return SerialFlowControl::HardwareRtsCts;
    if (text == "SoftwareXonXoff") return SerialFlowControl::SoftwareXonXoff;
    return compat::nullopt;
}

auto IoUtilities::BluetoothRoleToString(const BluetoothRole role) noexcept -> compat::string_view {
    switch (role) {
        case BluetoothRole::Client: return "Client";
        case BluetoothRole::Server: return "Server";
        default:                    return "Client";
    }
}

auto IoUtilities::ParseBluetoothRole(const compat::string_view text) noexcept -> compat::optional<BluetoothRole> {
    if (text == "Client") return BluetoothRole::Client;
    if (text == "Server") return BluetoothRole::Server;
    return compat::nullopt;
}

} // namespace io
} // namespace cppui
