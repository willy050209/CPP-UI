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

auto DefaultWin32CreateFileW(
    const wchar_t* const path,
    const std::uint32_t desiredAccess,
    const std::uint32_t shareMode,
    void* const secAttr,
    const std::uint32_t creationDisposition,
    const std::uint32_t flagsAndAttrs,
    void* const templateFile
) -> void* {
    return static_cast<void*>(::CreateFileW(
        path,
        static_cast<DWORD>(desiredAccess),
        static_cast<DWORD>(shareMode),
        static_cast<LPSECURITY_ATTRIBUTES>(secAttr),
        static_cast<DWORD>(creationDisposition),
        static_cast<DWORD>(flagsAndAttrs),
        static_cast<HANDLE>(templateFile)
    ));
}

auto DefaultWin32CloseHandle(void* const h) -> std::int32_t {
    return static_cast<std::int32_t>(::CloseHandle(static_cast<HANDLE>(h)));
}

auto DefaultWin32GetCommState(void* const h, void* const dcb) -> std::int32_t {
    return static_cast<std::int32_t>(::GetCommState(static_cast<HANDLE>(h), static_cast<LPDCB>(dcb)));
}

auto DefaultWin32SetCommState(void* const h, void* const dcb) -> std::int32_t {
    return static_cast<std::int32_t>(::SetCommState(static_cast<HANDLE>(h), static_cast<LPDCB>(dcb)));
}

auto DefaultWin32SetCommTimeouts(void* const h, void* const to) -> std::int32_t {
    return static_cast<std::int32_t>(::SetCommTimeouts(static_cast<HANDLE>(h), static_cast<LPCOMMTIMEOUTS>(to)));
}

auto DefaultWin32WriteFile(
    void* const h,
    const void* const buf,
    const std::uint32_t bytesToWrite,
    std::uint32_t* const bytesWritten,
    void* const overlapped
) -> std::int32_t {
    DWORD written = 0U;
    const BOOL ok = ::WriteFile(
        static_cast<HANDLE>(h),
        buf,
        static_cast<DWORD>(bytesToWrite),
        &written,
        static_cast<LPOVERLAPPED>(overlapped)
    );
    *bytesWritten = static_cast<std::uint32_t>(written);
    return static_cast<std::int32_t>(ok);
}

auto DefaultWin32ReadFile(
    void* const h,
    void* const buf,
    const std::uint32_t bytesToRead,
    std::uint32_t* const bytesRead,
    void* const overlapped
) -> std::int32_t {
    DWORD read = 0U;
    const BOOL ok = ::ReadFile(
        static_cast<HANDLE>(h),
        buf,
        static_cast<DWORD>(bytesToRead),
        &read,
        static_cast<LPOVERLAPPED>(overlapped)
    );
    *bytesRead = static_cast<std::uint32_t>(read);
    return static_cast<std::int32_t>(ok);
}

auto DefaultWin32FlushFileBuffers(void* const h) -> std::int32_t {
    return static_cast<std::int32_t>(::FlushFileBuffers(static_cast<HANDLE>(h)));
}

auto DefaultWin32PurgeComm(void* const h, const std::uint32_t flags) -> std::int32_t {
    return static_cast<std::int32_t>(::PurgeComm(static_cast<HANDLE>(h), static_cast<DWORD>(flags)));
}

auto DefaultWin32EscapeCommFunction(void* const h, const std::uint32_t func) -> std::int32_t {
    return static_cast<std::int32_t>(::EscapeCommFunction(static_cast<HANDLE>(h), static_cast<DWORD>(func)));
}

auto DefaultWin32RegOpenKeyExW(
    void* const hKey,
    const wchar_t* const subKey,
    const std::uint32_t options,
    const std::uint32_t samDesired,
    void** const outKey
) -> std::int32_t {
    HKEY opened = nullptr;
    const LONG rc = ::RegOpenKeyExW(
        static_cast<HKEY>(hKey),
        subKey,
        static_cast<DWORD>(options),
        static_cast<REGSAM>(samDesired),
        &opened
    );
    *outKey = static_cast<void*>(opened);
    return static_cast<std::int32_t>(rc);
}

auto DefaultWin32RegEnumValueW(
    void* const hKey,
    const std::uint32_t index,
    wchar_t* const valueName,
    std::uint32_t* const valueLen,
    std::uint32_t* const reserved,
    std::uint32_t* const type,
    std::uint8_t* const data,
    std::uint32_t* const dataLen
) -> std::int32_t {
    return static_cast<std::int32_t>(::RegEnumValueW(
        static_cast<HKEY>(hKey),
        static_cast<DWORD>(index),
        valueName,
        reinterpret_cast<LPDWORD>(valueLen),
        reinterpret_cast<LPDWORD>(reserved),
        reinterpret_cast<LPDWORD>(type),
        static_cast<LPBYTE>(data),
        reinterpret_cast<LPDWORD>(dataLen)
    ));
}

auto DefaultWin32RegCloseKey(void* const hKey) -> std::int32_t {
    return static_cast<std::int32_t>(::RegCloseKey(static_cast<HKEY>(hKey)));
}

auto DefaultWin32GetLastError() -> std::uint32_t {
    return static_cast<std::uint32_t>(::GetLastError());
}

/// <summary>
/// Applies Win32 COMMTIMEOUTS for read and write operations.
/// 套用 Win32 序列埠讀寫逾時設定。
/// </summary>
/// <param name="ops">Win32 dispatch table. / Win32 分派表。</param>
/// <param name="handle">Valid Win32 COM handle. / 有效 COM 控制代碼。</param>
/// <param name="readTimeoutMs">Read timeout in ms. / 讀取逾時毫秒數。</param>
/// <param name="writeTimeoutMs">Write timeout in ms. / 寫入逾時毫秒數。</param>
/// <returns>True on success. / 成功回傳 true。</returns>
auto ApplyTimeouts(
    const Win32SerialOps& ops,
    void* const handle,
    const std::uint32_t readTimeoutMs,
    const std::uint32_t writeTimeoutMs
) -> bool {
    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = (readTimeoutMs == 0U) ? MAXDWORD : 20U;
    timeouts.ReadTotalTimeoutMultiplier = 0U;
    timeouts.ReadTotalTimeoutConstant = readTimeoutMs;
    timeouts.WriteTotalTimeoutMultiplier = 0U;
    timeouts.WriteTotalTimeoutConstant = writeTimeoutMs;
    return ops.setCommTimeoutsFn(handle, &timeouts) != 0;
}

} // namespace

auto Win32SerialOps::Default() noexcept -> Win32SerialOps {
    Win32SerialOps ops;
    ops.createFileFn = &DefaultWin32CreateFileW;
    ops.closeHandleFn = &DefaultWin32CloseHandle;
    ops.getCommStateFn = &DefaultWin32GetCommState;
    ops.setCommStateFn = &DefaultWin32SetCommState;
    ops.setCommTimeoutsFn = &DefaultWin32SetCommTimeouts;
    ops.writeFileFn = &DefaultWin32WriteFile;
    ops.readFileFn = &DefaultWin32ReadFile;
    ops.flushFileBuffersFn = &DefaultWin32FlushFileBuffers;
    ops.purgeCommFn = &DefaultWin32PurgeComm;
    ops.escapeCommFunctionFn = &DefaultWin32EscapeCommFunction;
    ops.regOpenKeyExFn = &DefaultWin32RegOpenKeyExW;
    ops.regEnumValueFn = &DefaultWin32RegEnumValueW;
    ops.regCloseKeyFn = &DefaultWin32RegCloseKey;
    ops.getLastErrorFn = &DefaultWin32GetLastError;
    return ops;
}

SerialTransportWin32::SerialTransportWin32()
    : m_ops(Win32SerialOps::Default()) {}

SerialTransportWin32::SerialTransportWin32(const Win32SerialOps ops)
    : m_ops(ops) {}

auto SerialTransportWin32::MapWin32SerialError(const std::uint32_t winErr) noexcept -> IoErrorCode {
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
    void* const handle = m_ops.createFileFn(
        widePath.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0U,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (handle == static_cast<void*>(INVALID_HANDLE_VALUE)) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Failed to open serial port: " + config.portName,
            static_cast<std::int32_t>(err)
        ));
    }

    DCB dcb{};
    dcb.DCBlength = sizeof(DCB);
    if (m_ops.getCommStateFn(handle, &dcb) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        (void)m_ops.closeHandleFn(handle);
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

    if (m_ops.setCommStateFn(handle, &dcb) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        (void)m_ops.closeHandleFn(handle);
        return compat::unexpected(IoError::Make(
            MapWin32SerialError(err),
            "Failed to apply serial port DCB configuration.",
            static_cast<std::int32_t>(err)
        ));
    }

    (void)ApplyTimeouts(m_ops, handle, config.readTimeoutMs, config.writeTimeoutMs);
    m_lastReadTimeoutMs = config.readTimeoutMs;
    m_lastWriteTimeoutMs = config.writeTimeoutMs;
    m_handle = handle;
    m_isOpen.store(true, std::memory_order_release);
    return {};
}

auto SerialTransportWin32::Close() noexcept -> void {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle != nullptr) {
        (void)m_ops.closeHandleFn(m_handle);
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
    if (timeoutMs != m_lastWriteTimeoutMs) {
        (void)ApplyTimeouts(m_ops, m_handle, m_lastReadTimeoutMs, timeoutMs);
        m_lastWriteTimeoutMs = timeoutMs;
    }
    std::uint32_t bytesWritten = 0U;
    if (m_ops.writeFileFn(m_handle, data.data(), static_cast<std::uint32_t>(data.size()), &bytesWritten, nullptr) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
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
    if (timeoutMs != m_lastReadTimeoutMs) {
        (void)ApplyTimeouts(m_ops, m_handle, timeoutMs, m_lastWriteTimeoutMs);
        m_lastReadTimeoutMs = timeoutMs;
    }
    std::uint32_t bytesRead = 0U;
    if (m_ops.readFileFn(m_handle, buffer.data(), static_cast<std::uint32_t>(buffer.size()), &bytesRead, nullptr) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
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
    if (m_ops.flushFileBuffersFn(m_handle) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "FlushFileBuffers failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::DiscardBuffers() -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (m_ops.purgeCommFn(m_handle, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "PurgeComm failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::SetDtr(const bool enabled) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (m_ops.escapeCommFunctionFn(m_handle, enabled ? SETDTR : CLRDTR) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "EscapeCommFunction(DTR) failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::SetRts(const bool enabled) -> compat::expected<void, IoError> {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_handle == nullptr) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Serial port is not open."));
    }
    if (m_ops.escapeCommFunctionFn(m_handle, enabled ? SETRTS : CLRRTS) == 0) {
        const std::uint32_t err = m_ops.getLastErrorFn();
        return compat::unexpected(IoError::Make(MapWin32SerialError(err), "EscapeCommFunction(RTS) failed.", static_cast<std::int32_t>(err)));
    }
    return {};
}

auto SerialTransportWin32::ListPorts() -> std::vector<SerialPortInfo> {
    std::vector<SerialPortInfo> ports;
    void* hKey = nullptr;
    if (m_ops.regOpenKeyExFn(static_cast<void*>(HKEY_LOCAL_MACHINE), L"HARDWARE\\DEVICEMAP\\SERIALCOMM", 0U, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return ports;
    }

    std::uint32_t index = 0U;
    wchar_t valueName[256]{};
    wchar_t dataBuf[256]{};
    while (true) {
        std::uint32_t valueLen = static_cast<std::uint32_t>(sizeof(valueName) / sizeof(wchar_t));
        std::uint32_t dataLen = static_cast<std::uint32_t>(sizeof(dataBuf));
        std::uint32_t valueType = 0U;
        const std::int32_t status = m_ops.regEnumValueFn(
            hKey,
            index,
            valueName,
            &valueLen,
            nullptr,
            &valueType,
            reinterpret_cast<std::uint8_t*>(dataBuf),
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
    (void)m_ops.regCloseKeyFn(hKey);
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
