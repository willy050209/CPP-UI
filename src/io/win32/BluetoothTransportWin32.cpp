// filepath: src/io/win32/BluetoothTransportWin32.cpp
/**
 * @file BluetoothTransportWin32.cpp
 * @brief Implements the Win32 Classic Bluetooth RFCOMM transport via Winsock2 ws2bth and BluetoothAPIs.
 *        透過 Winsock2 ws2bth 與 BluetoothAPIs 實作 Win32 Classic Bluetooth RFCOMM 傳輸層。
 */

#ifdef _WIN32

#include "BluetoothTransportWin32.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
// Must include <winsock2.h> before <windows.h> and <ws2bth.h>
// 必須於 <windows.h> 與 <ws2bth.h> 之前先引入 <winsock2.h>
#include <winsock2.h>
#include <windows.h>
#include <ws2bth.h>
#include <bluetoothapis.h>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace cppui {
namespace io {

namespace {

constexpr std::uintptr_t kInvalidSocketVal = static_cast<std::uintptr_t>(INVALID_SOCKET);

/// <summary>
/// Ensures Winsock2 is initialized exactly once per process.
/// 確保每個行程僅執行一次 Winsock2 初始化。
/// </summary>
/// <returns>True if Winsock2 initialized successfully. / 初始化成功回傳 true。</returns>
auto EnsureWinsockInitialized() -> bool {
    static std::once_flag s_wsaOnce;
    static bool s_wsaOk = false;
    std::call_once(s_wsaOnce, []() -> void {
        WSADATA wsaData{};
        s_wsaOk = (::WSAStartup(MAKEWORD(2, 2), &wsaData) == 0);
    });
    return s_wsaOk;
}

/// <summary>
/// Converts a UTF-16 null-terminated string to UTF-8 std::string.
/// 將 UTF-16 空結尾字串轉為 UTF-8 字串。
/// </summary>
/// <param name="wide">Input wide string pointer. / 寬字串指標。</param>
/// <returns>Converted UTF-8 string. / 轉換後 UTF-8 字串。</returns>
auto WideToUtf8(const wchar_t* const wide) -> std::string {
    if (wide == nullptr || wide[0] == L'\0') {
        return "";
    }
    const int needed = ::WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) {
        return "";
    }
    std::string out(static_cast<std::size_t>(needed - 1), '\0');
    (void)::WideCharToMultiByte(CP_UTF8, 0, wide, -1, &out[0], needed, nullptr, nullptr);
    return out;
}

auto DefaultBtSocket(const std::int32_t af, const std::int32_t type, const std::int32_t proto) -> std::uintptr_t {
    return static_cast<std::uintptr_t>(::socket(af, type, proto));
}

auto DefaultBtIoctlSocket(const std::uintptr_t s, const std::int32_t cmd, std::uint32_t* const argp) -> std::int32_t {
    return static_cast<std::int32_t>(::ioctlsocket(static_cast<SOCKET>(s), static_cast<long>(cmd), reinterpret_cast<u_long*>(argp)));
}

auto DefaultBtConnect(const std::uintptr_t s, const void* const name, const std::int32_t nameLen) -> std::int32_t {
    return static_cast<std::int32_t>(::connect(static_cast<SOCKET>(s), static_cast<const sockaddr*>(name), nameLen));
}

auto DefaultBtBind(const std::uintptr_t s, const void* const name, const std::int32_t nameLen) -> std::int32_t {
    return static_cast<std::int32_t>(::bind(static_cast<SOCKET>(s), static_cast<const sockaddr*>(name), nameLen));
}

auto DefaultBtGetSockName(const std::uintptr_t s, void* const name, std::int32_t* const nameLen) -> std::int32_t {
    return static_cast<std::int32_t>(::getsockname(static_cast<SOCKET>(s), static_cast<sockaddr*>(name), reinterpret_cast<int*>(nameLen)));
}

auto DefaultBtListen(const std::uintptr_t s, const std::int32_t backlog) -> std::int32_t {
    return static_cast<std::int32_t>(::listen(static_cast<SOCKET>(s), backlog));
}

auto DefaultBtAccept(const std::uintptr_t s, void* const addr, std::int32_t* const addrLen) -> std::uintptr_t {
    return static_cast<std::uintptr_t>(::accept(static_cast<SOCKET>(s), static_cast<sockaddr*>(addr), reinterpret_cast<int*>(addrLen)));
}

auto DefaultBtCloseSocket(const std::uintptr_t s) -> std::int32_t {
    return static_cast<std::int32_t>(::closesocket(static_cast<SOCKET>(s)));
}

auto DefaultBtSelect(const std::int32_t nfds, void* const readFds, void* const writeFds, void* const exceptFds, void* const timeout) -> std::int32_t {
    return static_cast<std::int32_t>(::select(
        nfds,
        static_cast<fd_set*>(readFds),
        static_cast<fd_set*>(writeFds),
        static_cast<fd_set*>(exceptFds),
        static_cast<timeval*>(timeout)
    ));
}

auto DefaultBtGetSockOpt(
    const std::uintptr_t s,
    const std::int32_t level,
    const std::int32_t optName,
    char* const optVal,
    std::int32_t* const optLen
) -> std::int32_t {
    return static_cast<std::int32_t>(::getsockopt(static_cast<SOCKET>(s), level, optName, optVal, reinterpret_cast<int*>(optLen)));
}

auto DefaultBtSend(const std::uintptr_t s, const char* const buf, const std::int32_t len, const std::int32_t flags) -> std::int32_t {
    return static_cast<std::int32_t>(::send(static_cast<SOCKET>(s), buf, len, flags));
}

auto DefaultBtRecv(const std::uintptr_t s, char* const buf, const std::int32_t len, const std::int32_t flags) -> std::int32_t {
    return static_cast<std::int32_t>(::recv(static_cast<SOCKET>(s), buf, len, flags));
}

auto DefaultBtWsaGetLastError() -> std::int32_t {
    return static_cast<std::int32_t>(::WSAGetLastError());
}

auto DefaultBtFindFirstRadio(const void* const params, void** const phRadio) -> void* {
    return static_cast<void*>(::BluetoothFindFirstRadio(static_cast<const BLUETOOTH_FIND_RADIO_PARAMS*>(params), reinterpret_cast<HANDLE*>(phRadio)));
}

auto DefaultBtGetRadioInfo(void* const hRadio, void* const info) -> std::uint32_t {
    return static_cast<std::uint32_t>(::BluetoothGetRadioInfo(static_cast<HANDLE>(hRadio), static_cast<PBLUETOOTH_RADIO_INFO>(info)));
}

auto DefaultBtFindRadioClose(void* const hFind) -> std::int32_t {
    return static_cast<std::int32_t>(::BluetoothFindRadioClose(static_cast<HBLUETOOTH_RADIO_FIND>(hFind)));
}

auto DefaultBtCloseHandle(void* const h) -> std::int32_t {
    return static_cast<std::int32_t>(::CloseHandle(static_cast<HANDLE>(h)));
}

auto DefaultBtFindFirstDevice(const void* const params, void* const info) -> void* {
    return static_cast<void*>(::BluetoothFindFirstDevice(static_cast<const BLUETOOTH_DEVICE_SEARCH_PARAMS*>(params), static_cast<BLUETOOTH_DEVICE_INFO*>(info)));
}

auto DefaultBtFindNextDevice(void* const hFind, void* const info) -> std::int32_t {
    return static_cast<std::int32_t>(::BluetoothFindNextDevice(static_cast<HBLUETOOTH_DEVICE_FIND>(hFind), static_cast<BLUETOOTH_DEVICE_INFO*>(info)));
}

auto DefaultBtFindDeviceClose(void* const hFind) -> std::int32_t {
    return static_cast<std::int32_t>(::BluetoothFindDeviceClose(static_cast<HBLUETOOTH_DEVICE_FIND>(hFind)));
}

auto DefaultBtGetLastError() -> std::uint32_t {
    return static_cast<std::uint32_t>(::GetLastError());
}

/// <summary>
/// Waits for socket readiness using select() in short slices so Disconnect() cancels promptly.
/// 以短時間切片呼叫 select() 等待 Socket 就緒，確保 Disconnect() 能即時中斷。
/// </summary>
/// <param name="ops">Bluetooth dispatch table. / 藍牙分派表。</param>
/// <param name="sock">Target socket. / 目標 Socket。</param>
/// <param name="waitWrite">True to wait for write readiness; false for read. / true 等待可寫，false 等待可讀。</param>
/// <param name="timeoutMs">Overall timeout in milliseconds. / 總逾時毫秒數。</param>
/// <param name="cancelFlag">Cancellation flag reference. / 取消旗標參考。</param>
/// <returns>1 if ready, 0 on timeout, -1 on error, -2 on cancelled. / 1 就緒、0 逾時、-1 錯誤、-2 已取消。</returns>
auto WaitSocketReady(
    const Win32BluetoothOps& ops,
    const std::uintptr_t sock,
    const bool waitWrite,
    const std::uint32_t timeoutMs,
    const std::atomic<bool>& cancelFlag
) -> std::int32_t {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (true) {
        if (cancelFlag.load(std::memory_order_acquire)) {
            return -2;
        }
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline && timeoutMs > 0U) {
            return 0;
        }
        const auto remainingMs = (timeoutMs == 0U)
            ? std::int64_t{0}
            : std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
        const std::int64_t sliceMs = (std::min)(remainingMs, std::int64_t{25});

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(static_cast<SOCKET>(sock), &fds);

        timeval tv{};
        tv.tv_sec = static_cast<decltype(tv.tv_sec)>(sliceMs / 1000);
        tv.tv_usec = static_cast<decltype(tv.tv_usec)>((sliceMs % 1000) * 1000);

        const std::int32_t ready = ops.selectFn(
            0,
            waitWrite ? nullptr : &fds,
            waitWrite ? &fds : nullptr,
            nullptr,
            &tv
        );
        if (ready > 0) {
            return 1;
        }
        if (ready == SOCKET_ERROR) {
            return -1;
        }
        if (timeoutMs == 0U) {
            return 0;
        }
    }
}

/// <summary>
/// Enumerates Bluetooth devices using BluetoothFindFirstDevice / NextDevice.
/// 透過 BluetoothFindFirstDevice / NextDevice 列舉配對或探索到的裝置。
/// </summary>
/// <param name="ops">Bluetooth dispatch table. / 藍牙分派表。</param>
/// <param name="issueInquiry">True to perform active radio inquiry. / true 執行主動探索掃描。</param>
/// <param name="timeoutMs">Approximate inquiry timeout in milliseconds. / 掃描逾時毫秒數。</param>
/// <returns>Device info vector or IoError. / 裝置資訊清單或錯誤資訊。</returns>
auto QueryBluetoothDevices(
    const Win32BluetoothOps& ops,
    const bool issueInquiry,
    const std::uint32_t timeoutMs
) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    BLUETOOTH_DEVICE_SEARCH_PARAMS params{};
    params.dwSize = sizeof(BLUETOOTH_DEVICE_SEARCH_PARAMS);
    params.fReturnAuthenticated = TRUE;
    params.fReturnRemembered = TRUE;
    params.fReturnConnected = TRUE;
    params.fReturnUnknown = issueInquiry ? TRUE : FALSE;
    params.fIssueInquiry = issueInquiry ? TRUE : FALSE;
    // cTimeoutMultiplier is expressed in 1.28-second units (1..48) / 單位為 1.28 秒（範圍 1..48）
    const std::uint32_t rawUnits = (timeoutMs + 1279U) / 1280U;
    params.cTimeoutMultiplier = static_cast<UCHAR>(compat::clamp(rawUnits, std::uint32_t{1U}, std::uint32_t{48U}));

    BLUETOOTH_DEVICE_INFO devInfo{};
    devInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);

    std::vector<BluetoothDeviceInfo> results;
    void* const hFind = ops.btFindFirstDeviceFn(&params, &devInfo);
    if (hFind == nullptr) {
        const std::uint32_t err = ops.getLastErrorFn();
        if (err == ERROR_NO_MORE_ITEMS) {
            return results;
        }
        return compat::unexpected(IoError::Make(
            IoErrorCode::NotSupported,
            "Bluetooth device enumeration failed.",
            static_cast<std::int32_t>(err)
        ));
    }

    do {
        BluetoothDeviceInfo entry;
        entry.name = WideToUtf8(devInfo.szName);
        entry.address = IoUtilities::FormatBluetoothAddress(static_cast<std::uint64_t>(devInfo.Address.ullLong));
        entry.isPaired = (devInfo.fAuthenticated != FALSE) || (devInfo.fRemembered != FALSE);
        entry.isConnected = (devInfo.fConnected != FALSE);
        entry.deviceClass = static_cast<std::uint32_t>(devInfo.ulClassofDevice);
        results.push_back(std::move(entry));
        devInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);
    } while (ops.btFindNextDeviceFn(hFind, &devInfo) != 0);

    (void)ops.btFindDeviceCloseFn(hFind);
    return results;
}

} // namespace

auto Win32BluetoothOps::Default() noexcept -> Win32BluetoothOps {
    Win32BluetoothOps ops;
    ops.ensureWinsockFn = &EnsureWinsockInitialized;
    ops.socketFn = &DefaultBtSocket;
    ops.ioctlsocketFn = &DefaultBtIoctlSocket;
    ops.connectFn = &DefaultBtConnect;
    ops.bindFn = &DefaultBtBind;
    ops.getsocknameFn = &DefaultBtGetSockName;
    ops.listenFn = &DefaultBtListen;
    ops.acceptFn = &DefaultBtAccept;
    ops.closesocketFn = &DefaultBtCloseSocket;
    ops.selectFn = &DefaultBtSelect;
    ops.getsockoptFn = &DefaultBtGetSockOpt;
    ops.sendFn = &DefaultBtSend;
    ops.recvFn = &DefaultBtRecv;
    ops.wsaGetLastErrorFn = &DefaultBtWsaGetLastError;
    ops.btFindFirstRadioFn = &DefaultBtFindFirstRadio;
    ops.btGetRadioInfoFn = &DefaultBtGetRadioInfo;
    ops.btFindRadioCloseFn = &DefaultBtFindRadioClose;
    ops.closeHandleFn = &DefaultBtCloseHandle;
    ops.btFindFirstDeviceFn = &DefaultBtFindFirstDevice;
    ops.btFindNextDeviceFn = &DefaultBtFindNextDevice;
    ops.btFindDeviceCloseFn = &DefaultBtFindDeviceClose;
    ops.getLastErrorFn = &DefaultBtGetLastError;
    return ops;
}

BluetoothTransportWin32::BluetoothTransportWin32()
    : m_ops(Win32BluetoothOps::Default()) {}

BluetoothTransportWin32::BluetoothTransportWin32(const Win32BluetoothOps ops)
    : m_ops(ops) {}

auto BluetoothTransportWin32::MapWsaError(const std::int32_t wsaErr) noexcept -> IoErrorCode {
    switch (wsaErr) {
        case WSAETIMEDOUT:
            return IoErrorCode::Timeout;
        case WSAECONNREFUSED:
            return IoErrorCode::ConnectionRefused;
        case WSAECONNRESET:
        case WSAENOTCONN:
        case WSAECONNABORTED:
        case WSAESHUTDOWN:
            return IoErrorCode::Disconnected;
        case WSAEACCES:
            return IoErrorCode::AccessDenied;
        case WSAEADDRINUSE:
            return IoErrorCode::Busy;
        case WSAEAFNOSUPPORT:
        case WSAEPROTONOSUPPORT:
            return IoErrorCode::NotSupported;
        case WSAENETUNREACH:
        case WSAEHOSTUNREACH:
        case WSAEHOSTDOWN:
            return IoErrorCode::NotFound;
        default:
            return IoErrorCode::IoFailure;
    }
}

BluetoothTransportWin32::~BluetoothTransportWin32() {
    Disconnect();
}

auto BluetoothTransportWin32::IsAvailable() const noexcept -> bool {
    return !GetLocalAddress().empty();
}

auto BluetoothTransportWin32::GetLocalAddress() const -> std::string {
    BLUETOOTH_FIND_RADIO_PARAMS params{};
    params.dwSize = sizeof(BLUETOOTH_FIND_RADIO_PARAMS);
    void* hRadio = nullptr;
    void* const hFind = m_ops.btFindFirstRadioFn(&params, &hRadio);
    if (hFind == nullptr || hRadio == nullptr) {
        return "";
    }
    BLUETOOTH_RADIO_INFO info{};
    info.dwSize = sizeof(BLUETOOTH_RADIO_INFO);
    std::string address;
    if (m_ops.btGetRadioInfoFn(hRadio, &info) == ERROR_SUCCESS) {
        address = IoUtilities::FormatBluetoothAddress(static_cast<std::uint64_t>(info.address.ullLong));
    }
    (void)m_ops.closeHandleFn(hRadio);
    (void)m_ops.btFindRadioCloseFn(hFind);
    return address;
}

auto BluetoothTransportWin32::ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    return QueryBluetoothDevices(m_ops, false, 1280U);
}

auto BluetoothTransportWin32::DiscoverDevices(const std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> {
    return QueryBluetoothDevices(m_ops, true, timeoutMs);
}

auto BluetoothTransportWin32::Connect(
    const compat::string_view address,
    const std::uint8_t channel,
    const std::uint32_t timeoutMs
) -> compat::expected<void, IoError> {
    if (!m_ops.ensureWinsockFn()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotSupported, "WSAStartup failed."));
    }
    const auto parsedAddr = IoUtilities::ParseBluetoothAddress(address);
    if (!parsedAddr.has_value()) {
        return compat::unexpected(parsedAddr.error());
    }
    if (channel == 0U || channel > 30U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "RFCOMM channel must be in range 1..30."));
    }

    Disconnect();
    m_cancelRequested.store(false, std::memory_order_release);

    const std::uintptr_t sock = m_ops.socketFn(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (sock == kInvalidSocketVal) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "Failed to create RFCOMM socket.", err));
    }

    std::uint32_t nonBlocking = 1U;
    (void)m_ops.ioctlsocketFn(sock, static_cast<std::int32_t>(FIONBIO), &nonBlocking);

    SOCKADDR_BTH sa{};
    sa.addressFamily = AF_BTH;
    sa.btAddr = static_cast<BTH_ADDR>(*parsedAddr);
    sa.serviceClassId = GUID{};
    sa.port = static_cast<ULONG>(channel);

    const std::int32_t rc = m_ops.connectFn(sock, &sa, static_cast<std::int32_t>(sizeof(sa)));
    if (rc == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        if (err != WSAEWOULDBLOCK) {
            (void)m_ops.closesocketFn(sock);
            return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM connect failed.", err));
        }
        const std::int32_t ready = WaitSocketReady(m_ops, sock, true, timeoutMs, m_cancelRequested);
        if (ready == 0) {
            (void)m_ops.closesocketFn(sock);
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM connect timed out."));
        }
        if (ready == -2) {
            (void)m_ops.closesocketFn(sock);
            return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM connect cancelled."));
        }
        if (ready < 0) {
            const std::int32_t selErr = m_ops.wsaGetLastErrorFn();
            (void)m_ops.closesocketFn(sock);
            return compat::unexpected(IoError::Make(MapWsaError(selErr), "RFCOMM select failed.", selErr));
        }
        std::int32_t soError = 0;
        std::int32_t soLen = static_cast<std::int32_t>(sizeof(soError));
        (void)m_ops.getsockoptFn(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&soError), &soLen);
        if (soError != 0) {
            (void)m_ops.closesocketFn(sock);
            return compat::unexpected(IoError::Make(MapWsaError(soError), "RFCOMM connection rejected.", soError));
        }
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        BluetoothDeviceInfo info;
        info.address = IoUtilities::FormatBluetoothAddress(*parsedAddr);
        info.isConnected = true;
        m_remoteDevice = std::move(info);
    }
    m_socket.store(sock, std::memory_order_release);
    m_isConnected.store(true, std::memory_order_release);
    return {};
}

auto BluetoothTransportWin32::Listen(const std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> {
    if (!m_ops.ensureWinsockFn()) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotSupported, "WSAStartup failed."));
    }
    if (channel > 30U) {
        return compat::unexpected(IoError::Make(IoErrorCode::InvalidArgument, "RFCOMM channel must be in range 0..30."));
    }

    Disconnect();
    m_cancelRequested.store(false, std::memory_order_release);

    const std::uintptr_t listenSock = m_ops.socketFn(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (listenSock == kInvalidSocketVal) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "Failed to create RFCOMM server socket.", err));
    }

    SOCKADDR_BTH sa{};
    sa.addressFamily = AF_BTH;
    sa.port = (channel == 0U) ? BT_PORT_ANY : static_cast<ULONG>(channel);

    if (m_ops.bindFn(listenSock, &sa, static_cast<std::int32_t>(sizeof(sa))) == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        (void)m_ops.closesocketFn(listenSock);
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM bind failed.", err));
    }

    std::int32_t saLen = static_cast<std::int32_t>(sizeof(sa));
    if (m_ops.getsocknameFn(listenSock, &sa, &saLen) == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        (void)m_ops.closesocketFn(listenSock);
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM getsockname failed.", err));
    }

    if (m_ops.listenFn(listenSock, 1) == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        (void)m_ops.closesocketFn(listenSock);
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM listen failed.", err));
    }

    std::uint32_t nonBlocking = 1U;
    (void)m_ops.ioctlsocketFn(listenSock, static_cast<std::int32_t>(FIONBIO), &nonBlocking);

    m_listenSocket.store(listenSock, std::memory_order_release);
    m_isListening.store(true, std::memory_order_release);
    return static_cast<std::uint8_t>(sa.port);
}

auto BluetoothTransportWin32::Accept(const std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> {
    const std::uintptr_t listenVal = m_listenSocket.load(std::memory_order_acquire);
    if (listenVal == kInvalidSocketVal) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth server socket is not listening."));
    }
    const std::int32_t ready = WaitSocketReady(m_ops, listenVal, false, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM accept timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM accept cancelled."));
    }
    if (ready < 0) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM accept wait failed.", err));
    }

    SOCKADDR_BTH remoteSa{};
    std::int32_t remoteLen = static_cast<std::int32_t>(sizeof(remoteSa));
    const std::uintptr_t clientSock = m_ops.acceptFn(listenVal, &remoteSa, &remoteLen);
    if (clientSock == kInvalidSocketVal) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM accept failed.", err));
    }

    std::uint32_t nonBlocking = 1U;
    (void)m_ops.ioctlsocketFn(clientSock, static_cast<std::int32_t>(FIONBIO), &nonBlocking);

    BluetoothDeviceInfo info;
    info.address = IoUtilities::FormatBluetoothAddress(static_cast<std::uint64_t>(remoteSa.btAddr));
    info.isConnected = true;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_remoteDevice = info;
    }
    m_socket.store(clientSock, std::memory_order_release);
    m_isConnected.store(true, std::memory_order_release);
    return info;
}

auto BluetoothTransportWin32::Disconnect() noexcept -> void {
    m_cancelRequested.store(true, std::memory_order_release);
    m_isConnected.store(false, std::memory_order_release);
    m_isListening.store(false, std::memory_order_release);

    const std::uintptr_t sockVal = m_socket.exchange(kInvalidSocketVal, std::memory_order_acq_rel);
    if (sockVal != kInvalidSocketVal) {
        (void)m_ops.closesocketFn(sockVal);
    }
    const std::uintptr_t listenVal = m_listenSocket.exchange(kInvalidSocketVal, std::memory_order_acq_rel);
    if (listenVal != kInvalidSocketVal) {
        (void)m_ops.closesocketFn(listenVal);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_remoteDevice.reset();
}

auto BluetoothTransportWin32::IsConnected() const noexcept -> bool {
    return m_isConnected.load(std::memory_order_acquire);
}

auto BluetoothTransportWin32::IsListening() const noexcept -> bool {
    return m_isListening.load(std::memory_order_acquire);
}

auto BluetoothTransportWin32::GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_remoteDevice;
}

auto BluetoothTransportWin32::Write(
    const compat::span<const std::uint8_t> data,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::uintptr_t sockVal = m_socket.load(std::memory_order_acquire);
    if (sockVal == kInvalidSocketVal) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth socket is not connected."));
    }
    const std::int32_t ready = WaitSocketReady(m_ops, sockVal, true, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM write timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM write cancelled."));
    }
    if (ready < 0) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM write select failed.", err));
    }

    const std::int32_t sent = m_ops.sendFn(
        sockVal,
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::int32_t>(data.size()),
        0
    );
    if (sent == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM send failed.", err));
    }
    return static_cast<std::size_t>(sent);
}

auto BluetoothTransportWin32::Read(
    const compat::span<std::uint8_t> buffer,
    const std::uint32_t timeoutMs
) -> compat::expected<std::size_t, IoError> {
    const std::uintptr_t sockVal = m_socket.load(std::memory_order_acquire);
    if (sockVal == kInvalidSocketVal) {
        return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Bluetooth socket is not connected."));
    }
    const std::int32_t ready = WaitSocketReady(m_ops, sockVal, false, timeoutMs, m_cancelRequested);
    if (ready == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM read timed out."));
    }
    if (ready == -2) {
        return compat::unexpected(IoError::Make(IoErrorCode::Cancelled, "RFCOMM read cancelled."));
    }
    if (ready < 0) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM read select failed.", err));
    }

    const std::int32_t received = m_ops.recvFn(
        sockVal,
        reinterpret_cast<char*>(buffer.data()),
        static_cast<std::int32_t>(buffer.size()),
        0
    );
    if (received == 0) {
        return compat::unexpected(IoError::Make(IoErrorCode::Disconnected, "Remote Bluetooth peer disconnected."));
    }
    if (received == SOCKET_ERROR) {
        const std::int32_t err = m_ops.wsaGetLastErrorFn();
        if (err == WSAEWOULDBLOCK) {
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "RFCOMM read timed out."));
        }
        return compat::unexpected(IoError::Make(MapWsaError(err), "RFCOMM recv failed.", err));
    }
    return static_cast<std::size_t>(received);
}

auto CreateDefaultBluetoothTransport() -> std::unique_ptr<IBluetoothTransport> {
    return std::make_unique<BluetoothTransportWin32>();
}

} // namespace io
} // namespace cppui

#endif // _WIN32
