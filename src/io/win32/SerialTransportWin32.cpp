// filepath: src/io/win32/SerialTransportWin32.cpp
/**
 * @file SerialTransportWin32.cpp
 * @brief Implements the Win32 native serial port transport using Win32 Comm API and Registry enumeration.
 *        透過 Win32 Comm API 與登錄檔列舉實作 Windows 原生序列埠傳輸層。
 */

#ifdef _WIN32

#include "SerialTransportWin32.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cppui {
namespace io {

namespace {

/// <summary>
/// Converts a UTF-8 string view to UTF-16 std::wstring.
/// 將 UTF-8 字串視圖轉換為 UTF-16 寬字串。
/// </summary>
/// <param name="utf8">Input UTF-8 text. / 輸入 UTF-8 字串。</param>
/// <returns>Converted UTF-16 string. / 轉換後寬字串。</returns>
auto Utf8ToWide(const compat::string_view utf8) -> std::wstring {
    if (utf8.empty()) {
        return L"";
    }
    const int needed = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) {
        return L"";
    }
    std::wstring result(static_cast<std::size_t>(needed), L'\0');
    (void)::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &result[0], needed);
    return result;
}

/// <summary>
/// Converts a UTF-16 wide string to UTF-8 std::string.
/// 將 UTF-16 寬字串轉換為 UTF-8 字串。
/// </summary>
/// <param name="wide">Input null-terminated wide string. / 輸入寬字串指標。</param>
/// <returns>Converted UTF-8 string. / 轉換後 UTF-8 字串。</returns>
auto WideToUtf8(const wchar_t* const wide) -> std::string {
    if (wide == nullptr || wide[0] == L'\0') {
        return "";
    }
    const int needed = ::WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) {
        return "";
    }
    std::string result(static_cast<std::size_t>(needed - 1), '\0');
    (void)::WideCharToMultiByte(CP_UTF8, 0, wide, -1, &result[0], needed, nullptr, nullptr);
    return result;
}

/// <summary>
/// Maps a Win32 error code into an IoErrorCode category.
/// 將 Win32 錯誤碼對應至 IoErrorCode 分類。
/// </summary>
/// <param name="winErr">Raw GetLastError() value. / 原始 Win32 錯誤碼。</param>
/// <returns>Structured IoErrorCode. / 結構化錯誤碼。</returns>
auto MapWin32SerialError(const DWORD winErr) noexcept -> IoErrorCode {
    switch (winErr) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            return IoErrorCode::NotFound;
        case ERROR_ACCESS_DENIED:
            return IoErrorCode::AccessDenied;
        case ERROR_BUSY:
        case ERROR_SHARING_VIOLATION:
            return IoErrorCode::Busy;
        case ERROR_TIMEOUT:
        case WAIT_TIMEOUT:
            return IoErrorCode::Timeout;
        case ERROR_OPERATION_ABORTED:
            return IoErrorCode::Cancelled;
        case ERROR_GEN_FAILURE:
        case ERROR_DEVICE_NOT_CONNECTED:
            return IoErrorCode::Disconnected;
        default:
            return IoErrorCode::IoFailure;
    }
}

/// <summary>
/// Applies Win32 COMMTIMEOUTS for read and write operations.
/// 套用 Win32 序列埠讀寫逾時設定。
/// </summary>
/// <param name="handle">Valid Win32 COM handle. / 有效 COM 控制代碼。</param>
/// <param name="readTimeoutMs">Read timeout in ms. / 讀取逾時毫秒數。</param>
/// <param name="writeTimeoutMs">Write timeout in ms. / 寫入逾時毫秒數。</param>
/// <returns>True on success. / 成功回傳 true。</returns>
auto ApplyTimeouts(const HANDLE handle, const std::uint32_t readTimeoutMs, const std::uint32_t writeTimeoutMs) -> bool {
    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = (readTimeoutMs == 0U) ? MAXDWORD : 20U;
    timeouts.ReadTotalTimeoutMultiplier = 0U;
    timeouts.ReadTotalTimeoutConstant = readTimeoutMs;
    timeouts.WriteTotalTimeoutMultiplier = 0U;
    timeouts.WriteTotalTimeoutConstant = writeTimeoutMs;
    return ::SetCommTimeouts(handle, &timeouts) != FALSE;
}

} // namespace

SerialTransportWin32::~SerialTransportWin32() {
    Close();
}

auto SerialTransportWin32::Open(const SerialConfig& config) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle != nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::AlreadyOpen, "Serial port is already open."));
    }

    const std::string normalized = IoUtilities::NormalizeWindowsComPort(config.portName);
    const std::wstring widePath = Utf8ToWide(normalized);
    const HANDLE handle = ::CreateFileW(
        widePath.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0U,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (handle == INVALID_HANDLE_VALUE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Failed to open serial port: " + config.portName,
            static_cast<std::int32_t>(err)
        ));
    }

    DCB dcb{};
    dcb.DCBlength = sizeof(DCB);
    if (::GetCommState(handle, &dcb) == FALSE) {
        const DWORD err = ::GetLastError();
        ::CloseHandle(handle);
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Failed to query serial port state.",
            static_cast<std::int32_t>(err)
        ));
    }

    dcb.BaudRate = config.baudRate;
    dcb.ByteSize = config.dataBits;
    dcb.fBinary = TRUE;
    dcb.fAbortOnError = FALSE;

    switch (config.parity) {
        case SerialParity::None:  dcb.Parity = NOPARITY; dcb.fParity = FALSE; break;
        case SerialParity::Odd:   dcb.Parity = ODDPARITY; dcb.fParity = TRUE; break;
        case SerialParity::Even:  dcb.Parity = EVENPARITY; dcb.fParity = TRUE; break;
        case SerialParity::Mark:  dcb.Parity = MARKPARITY; dcb.fParity = TRUE; break;
        case SerialParity::Space: dcb.Parity = SPACEPARITY; dcb.fParity = TRUE; break;
    }

    switch (config.stopBits) {
        case SerialStopBits::One:          dcb.StopBits = ONESTOPBIT; break;
        case SerialStopBits::OnePointFive: dcb.StopBits = ONE5STOPBITS; break;
        case SerialStopBits::Two:          dcb.StopBits = TWOSTOPBITS; break;
    }

    dcb.fOutxCtsFlow = (config.flowControl == SerialFlowControl::HardwareRtsCts) ? TRUE : FALSE;
    dcb.fRtsControl = (config.flowControl == SerialFlowControl::HardwareRtsCts)
        ? RTS_CONTROL_HANDSHAKE
        : (config.rtsEnable ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE);
    dcb.fOutX = (config.flowControl == SerialFlowControl::SoftwareXonXoff) ? TRUE : FALSE;
    dcb.fInX = (config.flowControl == SerialFlowControl::SoftwareXonXoff) ? TRUE : FALSE;
    dcb.fDtrControl = config.dtrEnable ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;

    if (::SetCommState(handle, &dcb) == FALSE) {
        const DWORD err = ::GetLastError();
        ::CloseHandle(handle);
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Failed to apply serial port DCB configuration.",
            static_cast<std::int32_t>(err)
        ));
    }

    (void)ApplyTimeouts(handle, config.readTimeoutMs, config.writeTimeoutMs);
    m_lastReadTimeoutMs = config.readTimeoutMs;
    m_lastWriteTimeoutMs = config.writeTimeoutMs;
    m_handle = static_cast<void*>(handle);
    m_isOpen.store(true, std::memory_order_release);
    return {};
}

auto SerialTransportWin32::Close() noexcept -> void {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle != nullptr) {
        ::CloseHandle(static_cast<HANDLE>(m_handle));
        m_handle = nullptr;
    }
    m_isOpen.store(false, std::memory_order_release);
}

auto SerialTransportWin32::IsOpen() const noexcept -> bool {
    return m_isOpen.load(std::memory_order_acquire);
}

auto SerialTransportWin32::Write(
    const compat::span<const std::uint8_t> data,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    const HANDLE handle = static_cast<HANDLE>(m_handle);
    if (timeoutMs != m_lastWriteTimeoutMs) {
        (void)ApplyTimeouts(handle, m_lastReadTimeoutMs, timeoutMs);
        m_lastWriteTimeoutMs = timeoutMs;
    }
    DWORD bytesWritten = 0U;
    if (::WriteFile(handle, data.data(), static_cast<DWORD>(data.size()), &bytesWritten, nullptr) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Serial WriteFile failed.",
            static_cast<std::int32_t>(err)
        ));
    }
    return static_cast<std::size_t>(bytesWritten);
}

auto SerialTransportWin32::Read(
    const compat::span<std::uint8_t> buffer,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    const HANDLE handle = static_cast<HANDLE>(m_handle);
    if (timeoutMs != m_lastReadTimeoutMs) {
        (void)ApplyTimeouts(handle, timeoutMs, m_lastWriteTimeoutMs);
        m_lastReadTimeoutMs = timeoutMs;
    }
    DWORD bytesRead = 0U;
    if (::ReadFile(handle, buffer.data(), static_cast<DWORD>(buffer.size()), &bytesRead, nullptr) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Serial ReadFile failed.",
            static_cast<std::int32_t>(err)
        ));
    }
    if (bytesRead == 0U) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Serial read timed out."));
    }
    return static_cast<std::size_t>(bytesRead);
}

auto SerialTransportWin32::Flush() -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (::FlushFileBuffers(static_cast<HANDLE>(m_handle)) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "FlushFileBuffers failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::DiscardBuffers() -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (::PurgeComm(static_cast<HANDLE>(m_handle), PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "PurgeComm failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::SetDtr(const bool enabled) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (::EscapeCommFunction(static_cast<HANDLE>(m_handle), enabled ? SETDTR : CLRDTR) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "EscapeCommFunction(DTR) failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::SetRts(const bool enabled) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (::EscapeCommFunction(static_cast<HANDLE>(m_handle), enabled ? SETRTS : CLRRTS) == FALSE) {
        const DWORD err = ::GetLastError();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "EscapeCommFunction(RTS) failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::ListPorts() -> std::vector<SerialPortInfo> {
    std::vector<SerialPortInfo> ports;
    HKEY hKey = nullptr;
    if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DEVICEMAP\\SERIALCOMM", 0U, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return ports;
    }

    DWORD index = 0U;
    wchar_t valueName[256]{};
    wchar_t dataBuf[256]{};
    while (true) {
        DWORD valueLen = static_cast<DWORD>(sizeof(valueName) / sizeof(wchar_t));
        DWORD dataLen = static_cast<DWORD>(sizeof(dataBuf));
        DWORD valueType = 0U;
        const LONG status = ::RegEnumValueW(
            hKey,
            index,
            valueName,
            &valueLen,
            nullptr,
            &valueType,
            reinterpret_cast<LPBYTE>(dataBuf),
            &dataLen
        );
        if (status != ERROR_SUCCESS) {
            break;
        }
        if (valueType == REG_SZ) {
            SerialPortInfo info;
            info.portName = WideToUtf8(dataBuf);
            info.description = WideToUtf8(valueName);
            info.hardwareId = info.description;
            ports.push_back(std::move(info));
        }
        ++index;
    }
    ::RegCloseKey(hKey);
    std::sort(ports.begin(), ports.end(), [](const SerialPortInfo& a, const SerialPortInfo& b) -> bool {
        return a.portName < b.portName;
    });
    return ports;
}

auto CreateDefaultSerialTransport() -> std::unique_ptr<ISerialTransport> {
    return std::make_unique<SerialTransportWin32>();
}

} // namespace io
} // namespace cppui

#endif // _WIN32
