// filepath: src/io/win32/SerialTransportWin32.hpp
/**
 * @file SerialTransportWin32.hpp
 * @brief Declares the Win32 native serial port transport implementation.
 *        宣告 Win32 原生序列埠底層傳輸實作類別。
 */

#pragma once

#ifdef _WIN32

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>
#include "ui/io/ISerialTransport.hpp"

namespace cppui {
namespace io {

/// <summary>
/// Internal Win32 Comm/Registry syscall dispatch table enabling deterministic error-branch testing
/// without changing the public SerialPort API.
/// 內部 Win32 Comm/Registry 系統呼叫分派表，用於在不變動公開 API 下進行確定性錯誤分支測試。
/// </summary>
struct Win32SerialOps final {
    void* (*createFileFn)(const wchar_t*, std::uint32_t, std::uint32_t, void*, std::uint32_t, std::uint32_t, void*) = nullptr;
    std::int32_t (*closeHandleFn)(void*) = nullptr;
    std::int32_t (*getCommStateFn)(void*, void*) = nullptr;
    std::int32_t (*setCommStateFn)(void*, void*) = nullptr;
    std::int32_t (*setCommTimeoutsFn)(void*, void*) = nullptr;
    std::int32_t (*writeFileFn)(void*, const void*, std::uint32_t, std::uint32_t*, void*) = nullptr;
    std::int32_t (*readFileFn)(void*, void*, std::uint32_t, std::uint32_t*, void*) = nullptr;
    std::int32_t (*flushFileBuffersFn)(void*) = nullptr;
    std::int32_t (*purgeCommFn)(void*, std::uint32_t) = nullptr;
    std::int32_t (*escapeCommFunctionFn)(void*, std::uint32_t) = nullptr;
    std::int32_t (*regOpenKeyExFn)(void*, const wchar_t*, std::uint32_t, std::uint32_t, void**) = nullptr;
    std::int32_t (*regEnumValueFn)(void*, std::uint32_t, wchar_t*, std::uint32_t*, std::uint32_t*, std::uint32_t*, std::uint8_t*, std::uint32_t*) = nullptr;
    std::int32_t (*regCloseKeyFn)(void*) = nullptr;
    std::uint32_t (*getLastErrorFn)() = nullptr;

    /// <summary>
    /// Returns the default dispatch table bound to real Win32 API calls.
    /// 回傳綁定至真實 Win32 API 之預設分派表。
    /// </summary>
    /// <returns>Default Win32SerialOps instance. / 預設 Win32SerialOps 實例。</returns>
    COMPAT_NODISCARD static auto Default() noexcept -> Win32SerialOps;
};

/// <summary>
/// Win32 Comm API implementation of ISerialTransport using CreateFileW, DCB, and COMMTIMEOUTS.
/// 採用 Win32 Comm API（CreateFileW、DCB、COMMTIMEOUTS）之 ISerialTransport 實作。
/// </summary>
class SerialTransportWin32 final : public ISerialTransport {
public:
    SerialTransportWin32();
    explicit SerialTransportWin32(Win32SerialOps ops);
    ~SerialTransportWin32() override;

    SerialTransportWin32(const SerialTransportWin32&) = delete;
    auto operator=(const SerialTransportWin32&) -> SerialTransportWin32& = delete;

    /// <summary>
    /// Maps a Win32 error code into an IoErrorCode category.
    /// 將 Win32 錯誤碼對應至 IoErrorCode 分類。
    /// </summary>
    /// <param name="winErr">Raw GetLastError() value. / 原始 Win32 錯誤碼。</param>
    /// <returns>Structured IoErrorCode. / 結構化錯誤碼。</returns>
    COMPAT_NODISCARD static auto MapWin32SerialError(std::uint32_t winErr) noexcept -> IoErrorCode;

    auto Open(const SerialConfig& config) -> compat::expected<void, IoError> override;
    auto Close() noexcept -> void override;
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool override;
    auto Write(compat::span<const std::uint8_t> data, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;
    auto Read(compat::span<std::uint8_t> buffer, std::uint32_t timeoutMs) -> compat::expected<std::size_t, IoError> override;
    auto Flush() -> compat::expected<void, IoError> override;
    auto DiscardBuffers() -> compat::expected<void, IoError> override;
    auto SetDtr(bool enabled) -> compat::expected<void, IoError> override;
    auto SetRts(bool enabled) -> compat::expected<void, IoError> override;
    COMPAT_NODISCARD auto ListPorts() -> std::vector<SerialPortInfo> override;

private:
    Win32SerialOps     m_ops;
    mutable std::mutex m_mutex;
    // Stored as void* to keep <windows.h> out of this header / 以 void* 封裝避免標頭引入 <windows.h>
    void*              m_handle = nullptr;
    std::atomic<bool>  m_isOpen{ false };
    std::uint32_t      m_lastReadTimeoutMs = 0U;
    std::uint32_t      m_lastWriteTimeoutMs = 0U;
};

} // namespace io
} // namespace cppui

#endif // _WIN32
