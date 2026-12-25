// filepath: src/io/win32/BluetoothTransportWin32.hpp
/**
 * @file BluetoothTransportWin32.hpp
 * @brief Declares the Win32 native Classic Bluetooth RFCOMM transport implementation.
 *        宣告 Win32 原生 Classic Bluetooth RFCOMM 底層傳輸實作類別。
 */

#pragma once

#ifdef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "ui/io/IBluetoothTransport.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Internal Win32 Winsock2/BluetoothAPIs dispatch table enabling deterministic error-branch testing
/// without changing the public BluetoothPort API.
/// 內部 Win32 Winsock2/BluetoothAPIs 分派表，用於在不變動公開 API 下進行確定性錯誤分支測試。
/// </summary>
struct Win32BluetoothOps final {
    bool (*ensureWinsockFn)() = nullptr;
    std::uintptr_t (*socketFn)(std::int32_t, std::int32_t, std::int32_t) = nullptr;
    std::int32_t (*ioctlsocketFn)(std::uintptr_t, std::int32_t, std::uint32_t*) = nullptr;
    std::int32_t (*connectFn)(std::uintptr_t, const void*, std::int32_t) = nullptr;
    std::int32_t (*bindFn)(std::uintptr_t, const void*, std::int32_t) = nullptr;
    std::int32_t (*getsocknameFn)(std::uintptr_t, void*, std::int32_t*) = nullptr;
    std::int32_t (*listenFn)(std::uintptr_t, std::int32_t) = nullptr;
    std::uintptr_t (*acceptFn)(std::uintptr_t, void*, std::int32_t*) = nullptr;
    std::int32_t (*closesocketFn)(std::uintptr_t) = nullptr;
    std::int32_t (*selectFn)(std::int32_t, void*, void*, void*, void*) = nullptr;
    std::int32_t (*getsockoptFn)(std::uintptr_t, std::int32_t, std::int32_t, char*, std::int32_t*) = nullptr;
    std::int32_t (*sendFn)(std::uintptr_t, const char*, std::int32_t, std::int32_t) = nullptr;
    std::int32_t (*recvFn)(std::uintptr_t, char*, std::int32_t, std::int32_t) = nullptr;
    std::int32_t (*wsaGetLastErrorFn)() = nullptr;
    void* (*btFindFirstRadioFn)(const void*, void**) = nullptr;
    std::uint32_t (*btGetRadioInfoFn)(void*, void*) = nullptr;
    std::int32_t (*btFindRadioCloseFn)(void*) = nullptr;
    std::int32_t (*closeHandleFn)(void*) = nullptr;
    void* (*btFindFirstDeviceFn)(const void*, void*) = nullptr;
    std::int32_t (*btFindNextDeviceFn)(void*, void*) = nullptr;
    std::int32_t (*btFindDeviceCloseFn)(void*) = nullptr;
    std::uint32_t (*getLastErrorFn)() = nullptr;

    /// <summary>
    /// Returns the default dispatch table bound to real Win32 Winsock2 and BluetoothAPIs calls.
    /// 回傳綁定至真實 Win32 Winsock2 與 BluetoothAPIs 之預設分派表。
    /// </summary>
    /// <returns>Default Win32BluetoothOps instance. / 預設 Win32BluetoothOps 實例。</returns>
    COMPAT_NODISCARD static auto Default() noexcept -> Win32BluetoothOps;
};

/// <summary>
/// Win32 Winsock2 (AF_BTH / BTHPROTO_RFCOMM) and BluetoothAPIs implementation of IBluetoothTransport.
/// 採用 Win32 Winsock2 RFCOMM 與 BluetoothAPIs 之 IBluetoothTransport 實作。
/// </summary>
class BluetoothTransportWin32 final : public IBluetoothTransport {
public:
    BluetoothTransportWin32();
    explicit BluetoothTransportWin32(Win32BluetoothOps ops);
    ~BluetoothTransportWin32() override;

    BluetoothTransportWin32(const BluetoothTransportWin32&) = delete;
    auto operator=(const BluetoothTransportWin32&) -> BluetoothTransportWin32& = delete;

    /// <summary>
    /// Maps a Winsock2 error code to an IoErrorCode value.
    /// 將 Winsock2 錯誤碼對應至 IoErrorCode 列舉。
    /// </summary>
    /// <param name="wsaErr">Raw WSAGetLastError() code. / 原始 Winsock 錯誤碼。</param>
    /// <returns>Structured IoErrorCode. / 結構化錯誤碼。</returns>
    COMPAT_NODISCARD static auto MapWsaError(std::int32_t wsaErr) noexcept -> IoErrorCode;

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

private:
    Win32BluetoothOps                   m_ops;
    mutable std::mutex                  m_mutex;
    // Stored as uintptr_t to keep <winsock2.h> out of this header / 以 uintptr_t 避免標頭洩漏 <winsock2.h>
    std::atomic<std::uintptr_t>         m_socket{ ~std::uintptr_t{0U} };
    std::atomic<std::uintptr_t>         m_listenSocket{ ~std::uintptr_t{0U} };
    std::atomic<bool>                   m_isConnected{ false };
    std::atomic<bool>                   m_isListening{ false };
    std::atomic<bool>                   m_cancelRequested{ false };
    compat::optional<BluetoothDeviceInfo> m_remoteDevice;
};

} // namespace io
} // namespace cppui

#endif // _WIN32
