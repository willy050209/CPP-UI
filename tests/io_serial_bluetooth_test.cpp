// filepath: tests/io_serial_bluetooth_test.cpp
/**
 * @file io_serial_bluetooth_test.cpp
 * @brief Comprehensive unit, mock-DI, and POSIX PTY virtual serial port tests for
 *        cppui::io (IoTypes, SerialPort, BluetoothPort, and Linux transports).
 *        針對 cppui::io（IoTypes、SerialPort、BluetoothPort 與 Linux 傳輸層）之完整單元、Mock 注入與真實 PTY 虛擬序列埠測試。
 */

#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/CppUI.hpp"
#include "ui/Io.hpp"
#include "ui/app/Application.hpp"

#ifndef _WIN32
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include "../src/io/linux/BluetoothTransportLinux.hpp"
#include "../src/io/linux/SerialTransportLinux.hpp"
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <ws2bth.h>
#include <bluetoothapis.h>
#include <cwchar>
#include "../src/io/win32/BluetoothTransportWin32.hpp"
#include "../src/io/win32/SerialTransportWin32.hpp"
#endif

namespace {

using cppui::io::BluetoothDeviceInfo;
using cppui::io::BluetoothPort;
using cppui::io::BluetoothRole;
using cppui::io::IBluetoothTransport;
using cppui::io::IoError;
using cppui::io::IoErrorCode;
using cppui::io::IoUtilities;
using cppui::io::ISerialTransport;
using cppui::io::SerialConfig;
using cppui::io::SerialFlowControl;
using cppui::io::SerialParity;
using cppui::io::SerialPort;
using cppui::io::SerialPortInfo;
using cppui::io::SerialStopBits;

/// <summary>
/// Helper asserting a callable throws the specified exception type.
/// 輔助函式：驗證可呼叫物件是否正確擲出指定例外型別。
/// </summary>
/// <typeparam name="Ex">Expected exception type. / 預期例外型別。</typeparam>
/// <param name="fn">Callable to execute. / 待執行之可呼叫物件。</param>
template <typename Ex>
auto ExpectThrows(const std::function<void()>& fn) -> void {
    bool caught = false;
    try {
        fn();
    } catch (const Ex&) {
        caught = true;
    }
    assert(caught);
}

/// <summary>
/// Shared scripted result for MockSerialTransport read queues.
/// 供 MockSerialTransport 讀取佇列使用之腳本化回傳結構。
/// </summary>
struct MockReadStep final {
    bool                         isError = false;
    IoError                      error{};
    std::vector<std::uint8_t>    bytes;
};

/// <summary>
/// Configurable mock ISerialTransport enabling deterministic >95% branch coverage.
/// 可配置之 Mock ISerialTransport，用於達成高覆蓋率與確定性錯誤路徑測試。
/// </summary>
class MockSerialTransport final : public ISerialTransport {
public:
    auto Open(const SerialConfig& config) -> compat::expected<void, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        lastConfig = config;
        if (openError.code != IoErrorCode::None) {
            return compat::unexpected(openError);
        }
        isOpen = true;
        return {};
    }

    auto Close() noexcept -> void override {
        std::lock_guard<std::mutex> lock(mutex);
        isOpen = false;
        ++closeCount;
    }

    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool override {
        return isOpen.load(std::memory_order_acquire);
    }

    auto Write(
        const compat::span<const std::uint8_t> data,
        const std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        if (!isOpen) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Mock not open"));
        }
        if (writeError.code != IoErrorCode::None) {
            return compat::unexpected(writeError);
        }
        written.insert(written.end(), data.begin(), data.end());
        return data.size();
    }

    auto Read(
        const compat::span<std::uint8_t> buffer,
        const std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        if (!isOpen) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Mock not open"));
        }
        if (readSteps.empty()) {
            (void)timeoutMs;
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Mock timeout"));
        }
        MockReadStep step = std::move(readSteps.front());
        readSteps.pop();
        if (step.isError) {
            if (step.error.code == IoErrorCode::Disconnected) {
                isOpen = false;
            }
            return compat::unexpected(step.error);
        }
        const std::size_t count = (std::min)(buffer.size(), step.bytes.size());
        for (std::size_t i = 0U; i < count; ++i) {
            buffer[i] = step.bytes[i];
        }
        return count;
    }

    auto Flush() -> compat::expected<void, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        ++flushCount;
        if (flushError.code != IoErrorCode::None) {
            return compat::unexpected(flushError);
        }
        return {};
    }

    auto DiscardBuffers() -> compat::expected<void, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        ++discardCount;
        if (discardError.code != IoErrorCode::None) {
            return compat::unexpected(discardError);
        }
        return {};
    }

    auto SetDtr(const bool enabled) -> compat::expected<void, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        lastDtr = enabled;
        ++dtrCalls;
        return {};
    }

    auto SetRts(const bool enabled) -> compat::expected<void, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        lastRts = enabled;
        ++rtsCalls;
        return {};
    }

    COMPAT_NODISCARD auto ListPorts() -> std::vector<SerialPortInfo> override {
        std::lock_guard<std::mutex> lock(mutex);
        return mockPorts;
    }

    void QueueBytes(const compat::string_view text) {
        std::lock_guard<std::mutex> lock(mutex);
        MockReadStep step;
        step.bytes.assign(reinterpret_cast<const std::uint8_t*>(text.data()),
                          reinterpret_cast<const std::uint8_t*>(text.data()) + text.size());
        readSteps.push(std::move(step));
    }

    void QueueError(const IoErrorCode code, const compat::string_view msg) {
        std::lock_guard<std::mutex> lock(mutex);
        MockReadStep step;
        step.isError = true;
        step.error = IoError::Make(code, msg);
        readSteps.push(std::move(step));
    }

    mutable std::mutex          mutex;
    std::atomic<bool>           isOpen{ false };
    SerialConfig                lastConfig{};
    IoError                     openError{};
    IoError                     writeError{};
    IoError                     flushError{};
    IoError                     discardError{};
    std::queue<MockReadStep>    readSteps;
    std::vector<std::uint8_t>   written;
    std::vector<SerialPortInfo> mockPorts;
    std::uint32_t               closeCount = 0U;
    std::uint32_t               flushCount = 0U;
    std::uint32_t               discardCount = 0U;
    std::uint32_t               dtrCalls = 0U;
    std::uint32_t               rtsCalls = 0U;
    bool                        lastDtr = false;
    bool                        lastRts = false;
};

/// <summary>
/// Configurable mock IBluetoothTransport enabling deterministic RFCOMM state-machine testing.
/// 可配置之 Mock IBluetoothTransport，用於確定性 RFCOMM 狀態機與錯誤路徑測試。
/// </summary>
class MockBluetoothTransport final : public IBluetoothTransport {
public:
    COMPAT_NODISCARD auto IsAvailable() const noexcept -> bool override {
        return available.load(std::memory_order_acquire);
    }

    auto ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        if (listError.code != IoErrorCode::None) {
            return compat::unexpected(listError);
        }
        return pairedDevices;
    }

    auto DiscoverDevices(const std::uint32_t timeoutMs) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        if (discoverError.code != IoErrorCode::None) {
            return compat::unexpected(discoverError);
        }
        return discoveredDevices;
    }

    auto Connect(
        const compat::string_view address,
        const std::uint8_t channel,
        const std::uint32_t timeoutMs
    ) -> compat::expected<void, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        lastAddress.assign(address.data(), address.size());
        lastChannel = channel;
        if (connectError.code != IoErrorCode::None) {
            return compat::unexpected(connectError);
        }
        BluetoothDeviceInfo info;
        info.address = lastAddress;
        info.isConnected = true;
        remoteDevice = info;
        connected = true;
        return {};
    }

    auto Listen(const std::uint8_t channel) -> compat::expected<std::uint8_t, IoError> override {
        std::lock_guard<std::mutex> lock(mutex);
        if (listenError.code != IoErrorCode::None) {
            return compat::unexpected(listenError);
        }
        listening = true;
        lastChannel = (channel == 0U) ? std::uint8_t{7U} : channel;
        return lastChannel;
    }

    auto Accept(const std::uint32_t timeoutMs) -> compat::expected<BluetoothDeviceInfo, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        if (acceptError.code != IoErrorCode::None) {
            return compat::unexpected(acceptError);
        }
        BluetoothDeviceInfo info;
        info.name = "MockPeer";
        info.address = "AA:BB:CC:DD:EE:01";
        info.isConnected = true;
        remoteDevice = info;
        connected = true;
        return info;
    }

    auto Disconnect() noexcept -> void override {
        std::lock_guard<std::mutex> lock(mutex);
        connected = false;
        listening = false;
        remoteDevice.reset();
    }

    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool override {
        return connected.load(std::memory_order_acquire);
    }

    COMPAT_NODISCARD auto IsListening() const noexcept -> bool override {
        return listening.load(std::memory_order_acquire);
    }

    COMPAT_NODISCARD auto GetLocalAddress() const -> std::string override {
        std::lock_guard<std::mutex> lock(mutex);
        return localAddress;
    }

    COMPAT_NODISCARD auto GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo> override {
        std::lock_guard<std::mutex> lock(mutex);
        return remoteDevice;
    }

    auto Write(
        const compat::span<const std::uint8_t> data,
        const std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        if (!connected) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Mock BT not connected"));
        }
        if (writeError.code != IoErrorCode::None) {
            return compat::unexpected(writeError);
        }
        written.insert(written.end(), data.begin(), data.end());
        return data.size();
    }

    auto Read(
        const compat::span<std::uint8_t> buffer,
        const std::uint32_t timeoutMs
    ) -> compat::expected<std::size_t, IoError> override {
        (void)timeoutMs;
        std::lock_guard<std::mutex> lock(mutex);
        if (!connected) {
            return compat::unexpected(IoError::Make(IoErrorCode::NotOpen, "Mock BT not connected"));
        }
        if (readSteps.empty()) {
            return compat::unexpected(IoError::Make(IoErrorCode::Timeout, "Mock BT timeout"));
        }
        MockReadStep step = std::move(readSteps.front());
        readSteps.pop();
        if (step.isError) {
            if (step.error.code == IoErrorCode::Disconnected) {
                connected = false;
            }
            return compat::unexpected(step.error);
        }
        const std::size_t count = (std::min)(buffer.size(), step.bytes.size());
        for (std::size_t i = 0U; i < count; ++i) {
            buffer[i] = step.bytes[i];
        }
        return count;
    }

    void QueueBytes(const compat::string_view text) {
        std::lock_guard<std::mutex> lock(mutex);
        MockReadStep step;
        step.bytes.assign(reinterpret_cast<const std::uint8_t*>(text.data()),
                          reinterpret_cast<const std::uint8_t*>(text.data()) + text.size());
        readSteps.push(std::move(step));
    }

    void QueueError(const IoErrorCode code, const compat::string_view msg) {
        std::lock_guard<std::mutex> lock(mutex);
        MockReadStep step;
        step.isError = true;
        step.error = IoError::Make(code, msg);
        readSteps.push(std::move(step));
    }

    mutable std::mutex                     mutex;
    std::atomic<bool>                      available{ true };
    std::atomic<bool>                      connected{ false };
    std::atomic<bool>                      listening{ false };
    std::string                            localAddress = "11:22:33:44:55:66";
    std::string                            lastAddress;
    std::uint8_t                           lastChannel = 0U;
    compat::optional<BluetoothDeviceInfo>  remoteDevice;
    std::vector<BluetoothDeviceInfo>       pairedDevices;
    std::vector<BluetoothDeviceInfo>       discoveredDevices;
    IoError                                listError{};
    IoError                                discoverError{};
    IoError                                connectError{};
    IoError                                listenError{};
    IoError                                acceptError{};
    IoError                                writeError{};
    std::queue<MockReadStep>               readSteps;
    std::vector<std::uint8_t>              written;
};

/// <summary>
/// Tests all pure helper utilities in IoTypes.hpp / IoTypes.cpp.
/// 測試 IoTypes 內所有純靜態驗證與解析輔助工具函式。
/// </summary>
static auto TestIoTypesUtilities() -> void {
    // ErrorCodeToString exhaustive checks
    const IoErrorCode codes[] = {
        IoErrorCode::None, IoErrorCode::InvalidArgument, IoErrorCode::NotOpen,
        IoErrorCode::AlreadyOpen, IoErrorCode::NotFound, IoErrorCode::AccessDenied,
        IoErrorCode::Busy, IoErrorCode::Timeout, IoErrorCode::Disconnected,
        IoErrorCode::ConnectionRefused, IoErrorCode::NotSupported, IoErrorCode::IoFailure,
        IoErrorCode::Cancelled, static_cast<IoErrorCode>(9999U)
    };
    for (const IoErrorCode c : codes) {
        assert(!IoUtilities::ErrorCodeToString(c).empty());
    }
    const IoError err = IoError::Make(IoErrorCode::Timeout, "timed out", 121);
    assert(err.code == IoErrorCode::Timeout && err.osErrorCode == 121);

    // NormalizeWindowsComPort
    assert(IoUtilities::NormalizeWindowsComPort("").empty());
    assert(IoUtilities::NormalizeWindowsComPort("COM1") == "COM1");
    assert(IoUtilities::NormalizeWindowsComPort("com9") == "com9");
    assert(IoUtilities::NormalizeWindowsComPort("COM10") == "\\\\.\\COM10");
    assert(IoUtilities::NormalizeWindowsComPort("com128") == "\\\\.\\com128");
    assert(IoUtilities::NormalizeWindowsComPort("\\\\.\\COM15") == "\\\\.\\COM15");
    assert(IoUtilities::NormalizeWindowsComPort("COMX") == "COMX");
    assert(IoUtilities::NormalizeWindowsComPort("/dev/ttyUSB0") == "/dev/ttyUSB0");

    // ValidateSerialConfig
    SerialConfig cfg;
    assert(!IoUtilities::ValidateSerialConfig(cfg).has_value());
    cfg.portName = "COM3";
    assert(IoUtilities::ValidateSerialConfig(cfg).has_value());
    cfg.baudRate = 0U;
    assert(!IoUtilities::ValidateSerialConfig(cfg).has_value());
    cfg.baudRate = 115200U;
    cfg.dataBits = 4U;
    assert(!IoUtilities::ValidateSerialConfig(cfg).has_value());
    cfg.dataBits = 9U;
    assert(!IoUtilities::ValidateSerialConfig(cfg).has_value());
    cfg.dataBits = 8U;
    cfg.newLine.clear();
    assert(!IoUtilities::ValidateSerialConfig(cfg).has_value());

    // Bluetooth address parse & format
    const auto mac1 = IoUtilities::ParseBluetoothAddress("aa:bb:cc:dd:ee:ff");
    assert(mac1.has_value());
    assert(IoUtilities::FormatBluetoothAddress(*mac1) == "AA:BB:CC:DD:EE:FF");
    const auto mac2 = IoUtilities::ParseBluetoothAddress("01-23-45-67-89-AB");
    assert(mac2.has_value());
    assert(IoUtilities::FormatBluetoothAddress(*mac2) == "01:23:45:67:89:AB");
    assert(!IoUtilities::ParseBluetoothAddress("AA:BB").has_value());
    assert(!IoUtilities::ParseBluetoothAddress("AA/BB/CC/DD/EE/FF").has_value());
    assert(!IoUtilities::ParseBluetoothAddress("AA:BB-CC:DD:EE:FF").has_value());
    assert(!IoUtilities::ParseBluetoothAddress("ZZ:BB:CC:DD:EE:FF").has_value());
    assert(!IoUtilities::ParseBluetoothAddress("AA:BG:CC:DD:EE:FF").has_value());

    // Enum round-trip helpers
    for (const SerialParity p : { SerialParity::None, SerialParity::Odd, SerialParity::Even, SerialParity::Mark, SerialParity::Space }) {
        assert(IoUtilities::ParseParity(IoUtilities::ParityToString(p)) == p);
    }
    assert(IoUtilities::ParityToString(static_cast<SerialParity>(99U)) == "None");
    assert(!IoUtilities::ParseParity("Bad").has_value());

    for (const SerialStopBits s : { SerialStopBits::One, SerialStopBits::OnePointFive, SerialStopBits::Two }) {
        assert(IoUtilities::ParseStopBits(IoUtilities::StopBitsToString(s)) == s);
    }
    assert(IoUtilities::StopBitsToString(static_cast<SerialStopBits>(99U)) == "One");
    assert(!IoUtilities::ParseStopBits("Bad").has_value());

    for (const SerialFlowControl f : { SerialFlowControl::None, SerialFlowControl::HardwareRtsCts, SerialFlowControl::SoftwareXonXoff }) {
        assert(IoUtilities::ParseFlowControl(IoUtilities::FlowControlToString(f)) == f);
    }
    assert(IoUtilities::FlowControlToString(static_cast<SerialFlowControl>(99U)) == "None");
    assert(!IoUtilities::ParseFlowControl("Bad").has_value());

    for (const BluetoothRole r : { BluetoothRole::Client, BluetoothRole::Server }) {
        assert(IoUtilities::ParseBluetoothRole(IoUtilities::BluetoothRoleToString(r)) == r);
    }
    assert(IoUtilities::BluetoothRoleToString(static_cast<BluetoothRole>(99U)) == "Client");
    assert(!IoUtilities::ParseBluetoothRole("Bad").has_value());

    compat::println("[PASS] TestIoTypesUtilities");
}

/// <summary>
/// Tests SerialPort properties, fail-fast checks, sync I/O, moves, and async background listener.
/// 測試 SerialPort 屬性、快速失敗檢查、同步讀寫、移動語意與非同步背景監聽。
/// </summary>
static auto TestSerialPortWithMock() -> void {
    ExpectThrows<std::invalid_argument>([]() -> void {
        const SerialPort bad(std::unique_ptr<ISerialTransport>{});
        (void)bad;
    });

    auto mockUnique = std::make_unique<MockSerialTransport>();
    auto* const mock = mockUnique.get();
    SerialPort port(std::move(mockUnique));

    // Invalid property arguments
    ExpectThrows<std::invalid_argument>([&]() -> void { port.SetBaudRate(0U); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.SetDataBits(4U); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.SetDataBits(9U); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.SetNewLine(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnDataReceived(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnDataReceived(cppui::core::LifetimeToken::Create(), nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnErrorReceived(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnErrorReceived(cppui::core::LifetimeToken::Create(), nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnConnectionChanged(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { port.OnConnectionChanged(cppui::core::LifetimeToken::Create(), nullptr); });

    // Closed-state errors
    assert(!port.IsOpen());
    assert(!port.Open().has_value()); // empty port name
    assert(!port.Write("x").has_value());
    assert(!port.WriteLine("x").has_value());
    std::uint8_t tmp[4]{};
    assert(!port.Read(compat::span<std::uint8_t>(tmp, 4U)).has_value());
    assert(!port.ReadLine().has_value());
    assert(!port.Flush().has_value());
    assert(!port.DiscardBuffers().has_value());
    assert(!port.StartListening().has_value());

    // Configure valid properties
    port.SetPortName("MOCK0");
    port.SetBaudRate(57600U);
    port.SetDataBits(7U);
    port.SetParity(SerialParity::Even);
    port.SetStopBits(SerialStopBits::Two);
    port.SetFlowControl(SerialFlowControl::SoftwareXonXoff);
    port.SetReadTimeoutMs(25U);
    port.SetWriteTimeoutMs(40U);
    port.SetDtrEnable(true);
    port.SetRtsEnable(true);
    port.SetNewLine("\r\n");
    assert(port.GetPortName() == "MOCK0");
    assert(port.GetBaudRate() == 57600U);
    assert(port.GetDataBits() == 7U);
    assert(port.GetParity() == SerialParity::Even);
    assert(port.GetStopBits() == SerialStopBits::Two);
    assert(port.GetFlowControl() == SerialFlowControl::SoftwareXonXoff);
    assert(port.GetReadTimeoutMs() == 25U);
    assert(port.GetWriteTimeoutMs() == 40U);
    assert(port.GetDtrEnable());
    assert(port.GetRtsEnable());
    assert(port.GetNewLine() == "\r\n");

    // Open failure path
    mock->openError = IoError::Make(IoErrorCode::AccessDenied, "busy");
    assert(port.Open().error().code == IoErrorCode::AccessDenied);
    mock->openError = IoError{};

    // Open success + connection callback
    std::vector<bool> connEvents;
    const auto token = port.GetLifetimeToken();
    port.OnConnectionChanged(token, [&connEvents](const bool c) -> void { connEvents.push_back(c); });
    assert(port.Open().has_value());
    assert(port.IsOpen());
    assert(port.Open().error().code == IoErrorCode::AlreadyOpen);

    // Live DTR/RTS updates
    port.SetDtrEnable(false);
    port.SetRtsEnable(false);
    assert(mock->dtrCalls == 1U && !mock->lastDtr);
    assert(mock->rtsCalls == 1U && !mock->lastRts);

    // Write empty, string, WriteLine, Read empty, ReadLine edge cases
    assert(*port.Write(compat::span<const std::uint8_t>()) == 0U);
    assert(*port.Write("AB") == 2U);
    assert(*port.WriteLine("CD") == 4U);
    assert(*port.Read(compat::span<std::uint8_t>()) == 0U);
    assert(!port.ReadLine(0U).has_value());
    mock->QueueBytes("H");
    mock->QueueBytes("i");
    mock->QueueBytes("\r");
    mock->QueueBytes("\n");
    const auto line = port.ReadLine();
    assert(line.has_value() && *line == "Hi");
    mock->QueueBytes("1");
    mock->QueueBytes("2");
    mock->QueueBytes("3");
    const auto capped = port.ReadLine(2U);
    assert(capped.has_value() && *capped == "12");
    assert(!port.ReadLine().has_value()); // timeout

    // Flush & DiscardBuffers
    assert(port.Flush().has_value());
    assert(port.DiscardBuffers().has_value());

    // Auto-start background listening on OnDataReceived while open
    std::vector<std::uint8_t> received;
    std::vector<IoErrorCode> errors;
    port.OnDataReceived(token, [&received](const std::vector<std::uint8_t>& d) -> void {
        received.insert(received.end(), d.begin(), d.end());
    });
    port.OnErrorReceived(token, [&errors](const IoError& e) -> void {
        errors.push_back(e.code);
    });
    assert(port.IsListening());
    assert(port.StartListening().has_value()); // idempotent

    mock->QueueBytes("ASYNC");
    mock->QueueError(IoErrorCode::IoFailure, "glitch");
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    cppui::app::Application::DoEvents();
    assert(!received.empty());
    assert(!errors.empty() && errors.front() == IoErrorCode::IoFailure);

    // Queue disconnect -> stops listener and notifies false
    mock->QueueError(IoErrorCode::Disconnected, "unplugged");
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    cppui::app::Application::DoEvents();
    assert(!port.IsOpen());
    assert(!port.IsListening());
    assert(connEvents.size() >= 2U && connEvents.front() && !connEvents.back());

    // Open again with registered data handler -> auto-starts listener, then move
    assert(port.Open().has_value());
    assert(port.IsListening());
    SerialPort moved(std::move(port));
    assert(moved.IsOpen());
    // Moved-from instance safe guards
    assert(port.GetPortName().empty());
    assert(port.GetBaudRate() == 0U);
    assert(port.GetDataBits() == 0U);
    assert(port.GetParity() == SerialParity::None);
    assert(port.GetStopBits() == SerialStopBits::One);
    assert(port.GetFlowControl() == SerialFlowControl::None);
    assert(port.GetReadTimeoutMs() == 0U);
    assert(port.GetWriteTimeoutMs() == 0U);
    assert(!port.GetDtrEnable() && !port.GetRtsEnable());
    assert(port.GetNewLine().empty());
    assert(!port.Open().has_value());
    assert(!port.StartListening().has_value());
    port.StopListening();
    port.Close();
    port.ClearHandlers();
    assert(!port.GetLifetimeToken().HasHandle());
    port.SetDtrEnable(true);
    port.SetRtsEnable(true);

    SerialPort assigned;
    assigned = std::move(moved);
    assigned.ClearHandlers();
    assigned.StopListening();
    assigned.Close();

    // Default constructors & ListAvailablePorts smoke check
    const SerialPort named("COM1", 9600U);
    assert(named.GetPortName() == "COM1" && named.GetBaudRate() == 9600U);
    (void)SerialPort::ListAvailablePorts();

    compat::println("[PASS] TestSerialPortWithMock");
}

/// <summary>
/// Tests BluetoothPort properties, Client/Server lifecycle, discovery, moves, and async dispatch.
/// 測試 BluetoothPort 屬性、Client/Server 生命週期、裝置探索、移動語意與非同步背景派送。
/// </summary>
static auto TestBluetoothPortWithMock() -> void {
    ExpectThrows<std::invalid_argument>([]() -> void {
        const BluetoothPort bad(std::unique_ptr<IBluetoothTransport>{});
        (void)bad;
    });

    auto mockUnique = std::make_unique<MockBluetoothTransport>();
    auto* const mock = mockUnique.get();
    BluetoothPort bt(std::move(mockUnique));

    // Invalid property arguments
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.SetDeviceAddress("BAD_MAC"); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.SetChannel(31U); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.SetNewLine(""); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnDataReceived(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnDataReceived(cppui::core::LifetimeToken::Create(), nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnErrorReceived(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnErrorReceived(cppui::core::LifetimeToken::Create(), nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnConnectionChanged(nullptr); });
    ExpectThrows<std::invalid_argument>([&]() -> void { bt.OnConnectionChanged(cppui::core::LifetimeToken::Create(), nullptr); });

    // Discovery & availability
    assert(bt.IsBluetoothAvailable());
    assert(bt.GetLocalAddress() == "11:22:33:44:55:66");
    BluetoothDeviceInfo dev;
    dev.name = "TestPeer";
    dev.address = "AA:BB:CC:DD:EE:01";
    dev.isPaired = true;
    mock->pairedDevices.push_back(dev);
    mock->discoveredDevices.push_back(dev);
    assert(bt.ListPairedDevices().value().size() == 1U);
    assert(bt.DiscoverDevices(1000U).value().size() == 1U);

    // Closed-state guards
    assert(!bt.IsOpen() && !bt.IsConnected() && !bt.IsListening());
    assert(!bt.Open().has_value()); // empty address in Client mode
    bt.SetDeviceAddress("aa:bb:cc:dd:ee:01");
    assert(bt.GetDeviceAddress() == "AA:BB:CC:DD:EE:01");
    bt.SetDeviceAddress("");
    assert(bt.GetDeviceAddress().empty());
    bt.SetDeviceName("TestPeer");
    assert(bt.GetDeviceName() == "TestPeer");
    bt.SetChannel(0U);
    bt.SetDeviceAddress("AA:BB:CC:DD:EE:01");
    assert(!bt.Connect().has_value()); // client channel cannot be 0
    assert(!bt.Accept(50U).has_value()); // not listening
    assert(!bt.Write("x").has_value());
    assert(!bt.WriteLine("x").has_value());
    std::uint8_t tmp[4]{};
    assert(!bt.Read(compat::span<std::uint8_t>(tmp, 4U)).has_value());
    assert(!bt.ReadLine().has_value());
    assert(!bt.StartListening().has_value());

    // Server mode Open() -> Listen() -> Accept()
    bt.SetRole(BluetoothRole::Server);
    bt.SetChannel(0U);
    bt.SetReadTimeoutMs(25U);
    bt.SetWriteTimeoutMs(25U);
    bt.SetNewLine("\n");
    assert(bt.GetRole() == BluetoothRole::Server);
    assert(bt.GetReadTimeoutMs() == 25U);
    assert(bt.GetWriteTimeoutMs() == 25U);
    assert(bt.GetNewLine() == "\n");
    assert(bt.Open().has_value());
    assert(bt.IsListening() && bt.GetChannel() == 7U);

    mock->acceptError = IoError::Make(IoErrorCode::Timeout, "no peer");
    assert(bt.Accept(10U).error().code == IoErrorCode::Timeout);
    mock->acceptError = IoError{};

    std::vector<bool> connEvents;
    const auto token = bt.GetLifetimeToken();
    bt.OnConnectionChanged(token, [&connEvents](const bool c) -> void { connEvents.push_back(c); });
    const auto peer = bt.Accept(100U);
    assert(peer.has_value() && bt.IsConnected());
    assert(bt.GetRemoteDevice().has_value());

    // Sync Write / WriteLine / ReadLine
    assert(*bt.Write(compat::span<const std::uint8_t>()) == 0U);
    assert(*bt.Write("PING") == 4U);
    assert(*bt.WriteLine("PONG") == 5U);
    assert(*bt.Read(compat::span<std::uint8_t>()) == 0U);
    assert(!bt.ReadLine(0U).has_value());
    mock->QueueBytes("O");
    mock->QueueBytes("K");
    mock->QueueBytes("\n");
    const auto line = bt.ReadLine();
    assert(line.has_value() && *line == "OK");
    mock->QueueBytes("A");
    mock->QueueBytes("B");
    assert(bt.ReadLine(1U).value() == "A");
    assert(!bt.ReadLine().has_value()); // timeout

    // Already connected guard
    assert(bt.Connect().error().code == IoErrorCode::AlreadyOpen);

    // Background listener auto-start, data, error, disconnect
    std::vector<std::uint8_t> received;
    std::vector<IoErrorCode> errors;
    bt.OnDataReceived(token, [&received](const std::vector<std::uint8_t>& d) -> void {
        received.insert(received.end(), d.begin(), d.end());
    });
    bt.OnErrorReceived(token, [&errors](const IoError& e) -> void {
        errors.push_back(e.code);
    });
    assert(bt.IsBackgroundListening());
    assert(bt.StartListening().has_value());
    mock->QueueBytes("BT_DATA");
    mock->QueueError(IoErrorCode::IoFailure, "rfcomm glitch");
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    cppui::app::Application::DoEvents();
    assert(!received.empty());
    assert(!errors.empty());

    mock->QueueError(IoErrorCode::Disconnected, "peer dropped");
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    cppui::app::Application::DoEvents();
    assert(!bt.IsConnected());
    assert(connEvents.size() >= 2U && connEvents.front() && !connEvents.back());

    // Client Connect() + Listen() failure + Move semantics
    bt.Close();
    assert(bt.Connect("AA:BB:CC:DD:EE:02", 4U).has_value());
    assert(bt.IsConnected() && bt.IsBackgroundListening());
    BluetoothPort moved(std::move(bt));
    assert(moved.IsConnected());

    // Moved-from guards
    assert(bt.GetDeviceAddress().empty());
    assert(bt.GetDeviceName().empty());
    assert(bt.GetChannel() == 0U);
    assert(bt.GetRole() == BluetoothRole::Client);
    assert(bt.GetReadTimeoutMs() == 0U);
    assert(bt.GetWriteTimeoutMs() == 0U);
    assert(bt.GetNewLine().empty());
    assert(bt.GetLocalAddress().empty());
    assert(!bt.GetRemoteDevice().has_value());
    assert(!bt.Open().has_value());
    assert(!bt.Connect().has_value());
    assert(!bt.Listen().has_value());
    assert(!bt.Accept(10U).has_value());
    assert(!bt.StartListening().has_value());
    assert(!bt.ListPairedDevices().has_value());
    assert(!bt.DiscoverDevices(10U).has_value());
    bt.StopListening();
    bt.Disconnect();
    bt.ClearHandlers();
    bt.OnDataReceived(cppui::core::LifetimeToken::Create(), [](const std::vector<std::uint8_t>&) -> void {});
    bt.OnErrorReceived(cppui::core::LifetimeToken::Create(), [](const IoError&) -> void {});
    bt.OnConnectionChanged(cppui::core::LifetimeToken::Create(), [](const bool) -> void {});
    assert(!bt.GetLifetimeToken().HasHandle());

    BluetoothPort assigned;
    assigned = std::move(moved);
    assigned.ClearHandlers();
    assigned.Close();

    // Server listen error path + Client connect error path + Listen auto-start with handler + Read non-empty
    auto failMock = std::make_unique<MockBluetoothTransport>();
    auto* const failPtr = failMock.get();
    failMock->listenError = IoError::Make(IoErrorCode::Busy, "channel in use");
    BluetoothPort failBt(std::move(failMock));
    failBt.SetRole(BluetoothRole::Server);
    assert(!failBt.Open().has_value());
    failPtr->listenError = IoError{};
    failPtr->connectError = IoError::Make(IoErrorCode::ConnectionRefused, "refused");
    assert(failBt.Connect("AA:BB:CC:DD:EE:09", 4U).error().code == IoErrorCode::ConnectionRefused);
    failPtr->connectError = IoError{};
    failBt.OnDataReceived(failBt.GetLifetimeToken(), [](const std::vector<std::uint8_t>&) -> void {});
    assert(failBt.Listen(6U).has_value());
    assert(failBt.Accept(10U).has_value());
    assert(failBt.IsBackgroundListening());
    failPtr->QueueBytes("XYZ");
    std::uint8_t readOut[4]{};
    const auto directRead = failBt.Read(compat::span<std::uint8_t>(readOut, sizeof(readOut)));
    assert(directRead.has_value() && *directRead == 3U);
    failBt.Close();

    // Default constructor + static convenience checks
    const BluetoothPort addrBt("AA:BB:CC:DD:EE:FF", 3U);
    assert(addrBt.GetDeviceAddress() == "AA:BB:CC:DD:EE:FF" && addrBt.GetChannel() == 3U);
    (void)BluetoothPort::IsSystemBluetoothAvailable();
    (void)BluetoothPort::ListAvailablePairedDevices();
    (void)BluetoothPort::DiscoverNearbyDevices(10U);

    compat::println("[PASS] TestBluetoothPortWithMock");
}

#ifndef _WIN32
/// <summary>
/// Real Linux/WSL virtual serial port end-to-end test using POSIX PTY (/dev/pts/N) pairs.
/// 於 Linux / WSL 使用真實 POSIX PTY（/dev/pts/N）虛擬序列埠對執行端對端測試。
/// </summary>
static auto TestLinuxPtySerialPortEndToEnd() -> void {
    const int masterFd = ::posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    assert(masterFd >= 0);
    assert(::grantpt(masterFd) == 0);
    assert(::unlockpt(masterFd) == 0);
    const char* const slavePath = ::ptsname(masterFd);
    assert(slavePath != nullptr);

    // 1. Open slave end with native SerialPort (zero mocks!)
    SerialPort port(slavePath, 115200U);
    port.SetDataBits(8U);
    port.SetParity(SerialParity::Even);
    port.SetStopBits(SerialStopBits::Two);
    port.SetFlowControl(SerialFlowControl::SoftwareXonXoff);
    port.SetReadTimeoutMs(100U);
    port.SetWriteTimeoutMs(100U);
    port.SetNewLine("\n");

    const auto openRes = port.Open();
    assert(openRes.has_value());
    assert(port.IsOpen());
    assert(port.Flush().has_value());
    assert(port.DiscardBuffers().has_value());

    // 2. Timeout when master sends nothing
    std::uint8_t readBuf[64]{};
    const auto timeoutRes = port.Read(compat::span<std::uint8_t>(readBuf, sizeof(readBuf)));
    assert(!timeoutRes.has_value() && timeoutRes.error().code == IoErrorCode::Timeout);

    // 3. Bidirectional WriteLine -> master read, master write -> ReadLine
    const auto writeRes = port.WriteLine("HELLO_PTY");
    assert(writeRes.has_value() && *writeRes == 10U);
    std::string fromSlave;
    char chBuf[64]{};
    struct pollfd pfd{};
    pfd.fd = masterFd;
    pfd.events = POLLIN;
    assert(::poll(&pfd, 1U, 500) > 0);
    const ssize_t nMaster = ::read(masterFd, chBuf, sizeof(chBuf));
    assert(nMaster > 0);
    fromSlave.assign(chBuf, static_cast<std::size_t>(nMaster));
    assert(fromSlave.find("HELLO_PTY") != std::string::npos);

    const char reply[] = "REPLY_FROM_MASTER\n";
    assert(::write(masterFd, reply, sizeof(reply) - 1U) == static_cast<ssize_t>(sizeof(reply) - 1U));
    const auto rxLine = port.ReadLine();
    assert(rxLine.has_value() && *rxLine == "REPLY_FROM_MASTER");

    // 4. Async background listener receives data and posts to UI thread
    std::string asyncRx;
    bool disconnectedEvent = false;
    const auto token = port.GetLifetimeToken();
    port.OnDataReceived(token, [&asyncRx](const std::vector<std::uint8_t>& d) -> void {
        asyncRx.append(reinterpret_cast<const char*>(d.data()), d.size());
    });
    port.OnConnectionChanged(token, [&disconnectedEvent](const bool c) -> void {
        if (!c) {
            disconnectedEvent = true;
        }
    });
    const char asyncMsg[] = "ASYNC_PTY_DATA";
    assert(::write(masterFd, asyncMsg, sizeof(asyncMsg) - 1U) == static_cast<ssize_t>(sizeof(asyncMsg) - 1U));
    for (std::size_t i = 0U; i < 30U && asyncRx.empty(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        cppui::app::Application::DoEvents();
    }
    assert(asyncRx.find("ASYNC_PTY_DATA") != std::string::npos);

    // 5. Closing master triggers disconnect detection
    ::close(masterFd);
    for (std::size_t i = 0U; i < 40U && !disconnectedEvent; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        cppui::app::Application::DoEvents();
    }
    assert(disconnectedEvent);
    assert(!port.IsOpen());

    // 6. Exercise remaining POSIX config branches (5/6/7 bits, Odd/Mark/Space, HardwareRtsCts, bad baud, missing path)
    cppui::io::SerialTransportLinux raw;
    assert(!raw.IsOpen());
    assert(!raw.Write(compat::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>("a"), 1U), 10U).has_value());
    assert(!raw.Read(compat::span<std::uint8_t>(readBuf, 1U), 10U).has_value());
    assert(!raw.Flush().has_value());
    assert(!raw.DiscardBuffers().has_value());
    assert(!raw.SetDtr(true).has_value());
    assert(!raw.SetRts(true).has_value());

    SerialConfig badBaud;
    badBaud.portName = "/dev/null";
    badBaud.baudRate = 12345U;
    assert(raw.Open(badBaud).error().code == IoErrorCode::InvalidArgument);

    SerialConfig missing;
    missing.portName = "/dev/cppui_nonexistent_tty_xyz";
    assert(raw.Open(missing).error().code == IoErrorCode::NotFound);

    const int master2 = ::posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    assert(master2 >= 0 && ::grantpt(master2) == 0 && ::unlockpt(master2) == 0);
    const char* const slave2 = ::ptsname(master2);
    assert(slave2 != nullptr);
    const std::vector<std::uint32_t> bauds = {
        1200U, 2400U, 4800U, 9600U, 19200U, 38400U, 57600U, 230400U
#ifdef B460800
        , 460800U
#endif
#ifdef B921600
        , 921600U
#endif
    };
    for (const std::uint32_t b : bauds) {
        SerialConfig c;
        c.portName = slave2;
        c.baudRate = b;
        c.dataBits = (b == 1200U) ? 5U : (b == 2400U) ? 6U : (b == 4800U) ? 7U : 8U;
        c.parity = (b == 9600U) ? SerialParity::Odd : (b == 19200U) ? SerialParity::Mark : (b == 38400U) ? SerialParity::Space : SerialParity::None;
        c.flowControl = (b == 57600U) ? SerialFlowControl::HardwareRtsCts : SerialFlowControl::None;
        c.dtrEnable = (b == 230400U);
        c.rtsEnable = (b == 230400U);
        assert(raw.Open(c).has_value());
        assert(raw.Open(c).error().code == IoErrorCode::AlreadyOpen);
        (void)raw.SetDtr(false);
        (void)raw.SetRts(false);
        raw.Close();
    }
    ::close(master2);

    // 7. Deterministic POSIX error-branch tests via internal PosixSerialOps table
    using cppui::io::PosixSerialOps;
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(ENOENT) == IoErrorCode::NotFound);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EACCES) == IoErrorCode::AccessDenied);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EPERM) == IoErrorCode::AccessDenied);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EBUSY) == IoErrorCode::Busy);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(ETIMEDOUT) == IoErrorCode::Timeout);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EAGAIN) == IoErrorCode::Timeout);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EIO) == IoErrorCode::Disconnected);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EPIPE) == IoErrorCode::Disconnected);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(ECONNRESET) == IoErrorCode::Disconnected);
    assert(cppui::io::SerialTransportLinux::MapPosixSerialError(EINVAL) == IoErrorCode::IoFailure);

    static int s_fakeFd = 42;
    static int s_tcgetattrRet = 0;
    static int s_tcsetattrRet = 0;
    static int s_ioctlGetRet = 0;
    static int s_ioctlSetRet = 0;
    static int s_pollRet = 1;
    static short s_pollRevents = 0;
    static long s_writeRet = 1;
    static long s_readRet = 1;
    static int s_tcdrainRet = 0;
    static int s_tcflushRet = 0;
    static int s_errnoVal = EIO;
    static bool s_opendirFail = false;

    PosixSerialOps fakeOps = PosixSerialOps::Default();
    fakeOps.openFn = [](const char*, int) -> int { return s_fakeFd; };
    fakeOps.closeFn = [](int) -> int { return 0; };
    fakeOps.tcgetattrFn = [](int, struct termios* t) -> int {
        if (s_tcgetattrRet != 0) { errno = s_errnoVal; return -1; }
        std::memset(t, 0, sizeof(*t));
        return 0;
    };
    fakeOps.tcsetattrFn = [](int, int, const struct termios*) -> int {
        if (s_tcsetattrRet != 0) { errno = s_errnoVal; return -1; }
        return 0;
    };
    fakeOps.ioctlGetFn = [](int, unsigned long, int* st) -> int {
        if (s_ioctlGetRet != 0) { errno = s_errnoVal; return -1; }
        *st = 0;
        return 0;
    };
    fakeOps.ioctlSetFn = [](int, unsigned long, int*) -> int {
        if (s_ioctlSetRet != 0) { errno = s_errnoVal; return -1; }
        return 0;
    };
    fakeOps.pollFn = [](struct pollfd* p, unsigned long, int) -> int {
        if (s_pollRet < 0) { errno = s_errnoVal; return -1; }
        if (s_pollRet > 0 && p != nullptr) { p->revents = s_pollRevents; }
        return s_pollRet;
    };
    fakeOps.writeFn = [](int, const void*, std::size_t) -> long {
        if (s_writeRet < 0) { errno = s_errnoVal; return -1; }
        return s_writeRet;
    };
    fakeOps.readFn = [](int, void*, std::size_t) -> long {
        if (s_readRet < 0) { errno = s_errnoVal; return -1; }
        return s_readRet;
    };
    fakeOps.tcdrainFn = [](int) -> int {
        if (s_tcdrainRet != 0) { errno = s_errnoVal; return -1; }
        return 0;
    };
    fakeOps.tcflushFn = [](int, int) -> int {
        if (s_tcflushRet != 0) { errno = s_errnoVal; return -1; }
        return 0;
    };
    fakeOps.opendirFn = [](const char*) -> DIR* {
        return s_opendirFail ? nullptr : ::opendir("/dev");
    };

    cppui::io::SerialTransportLinux fakeSerial(fakeOps);
    SerialConfig fc;
    fc.portName = "/dev/fake";
    fc.baudRate = 115200U;
    fc.dataBits = 9U;
    assert(fakeSerial.Open(fc).error().code == IoErrorCode::InvalidArgument);
    fc.dataBits = 8U;
    s_tcgetattrRet = -1;
    assert(!fakeSerial.Open(fc).has_value());
    s_tcgetattrRet = 0;
    s_tcsetattrRet = -1;
    assert(!fakeSerial.Open(fc).has_value());
    s_tcsetattrRet = 0;
    assert(fakeSerial.Open(fc).has_value());

    // Modem bit set success + failure paths
    assert(fakeSerial.SetDtr(true).has_value());
    assert(fakeSerial.SetRts(false).has_value());
    s_ioctlSetRet = -1;
    assert(!fakeSerial.SetDtr(true).has_value());
    s_ioctlSetRet = 0;
    s_ioctlGetRet = -1;
    assert(!fakeSerial.SetRts(false).has_value());
    s_ioctlGetRet = 0;

    // Write/Read/Flush/Discard error branches
    const std::uint8_t oneByte = 0x41U;
    s_pollRet = 0;
    assert(fakeSerial.Write(compat::span<const std::uint8_t>(&oneByte, 1U), 1U).error().code == IoErrorCode::Timeout);
    s_pollRet = -1;
    assert(!fakeSerial.Write(compat::span<const std::uint8_t>(&oneByte, 1U), 1U).has_value());
    assert(!fakeSerial.Read(compat::span<std::uint8_t>(readBuf, 1U), 1U).has_value());
    s_pollRet = 1;
    s_pollRevents = POLLHUP;
    assert(fakeSerial.Write(compat::span<const std::uint8_t>(&oneByte, 1U), 1U).error().code == IoErrorCode::Disconnected);
    assert(fakeSerial.Read(compat::span<std::uint8_t>(readBuf, 1U), 1U).error().code == IoErrorCode::Disconnected);
    s_pollRevents = POLLOUT;
    s_writeRet = -1;
    assert(!fakeSerial.Write(compat::span<const std::uint8_t>(&oneByte, 1U), 1U).has_value());
    s_pollRevents = POLLIN;
    s_readRet = -1;
    assert(!fakeSerial.Read(compat::span<std::uint8_t>(readBuf, 1U), 1U).has_value());
    s_tcdrainRet = -1;
    assert(!fakeSerial.Flush().has_value());
    s_tcflushRet = -1;
    assert(!fakeSerial.DiscardBuffers().has_value());
    s_opendirFail = true;
    assert(fakeSerial.ListPorts().empty());
    s_opendirFail = false;
    fakeSerial.Close();

    compat::println("[PASS] TestLinuxPtySerialPortEndToEnd");
}

/// <summary>
/// Tests Linux BluetoothTransportLinux pure ABI/parser helpers and safe closed-state guards.
/// 測試 Linux BluetoothTransportLinux 純靜態 ABI/解析工具與關閉狀態安全防護。
/// </summary>
static auto TestLinuxBluetoothParsersAndGuards() -> void {
    using cppui::io::BluetoothTransportLinux;

    const auto bd = BluetoothTransportLinux::MacToLinuxBdAddr("AA:BB:CC:DD:EE:01");
    assert(bd.has_value());
    assert(bd->b[0] == 0x01U && bd->b[5] == 0xAAU);
    assert(BluetoothTransportLinux::LinuxBdAddrToMac(*bd) == "AA:BB:CC:DD:EE:01");
    assert(!BluetoothTransportLinux::MacToLinuxBdAddr("INVALID").has_value());

    const compat::string_view showSample =
        "Controller AA:BB:CC:DD:EE:01 (public)\n"
        "\tName: test-host\n"
        "\tPowered: yes\n";
    assert(BluetoothTransportLinux::ParseBluetoothctlControllerAddress(showSample) == "AA:BB:CC:DD:EE:01");
    assert(BluetoothTransportLinux::ParseBluetoothctlControllerAddress("No default controller available\n").empty());

    const compat::string_view devSample =
        "Device AA:BB:CC:DD:EE:02 TestPeerA\r\n"
        "Device AA:BB:CC:DD:EE:03 TestPeerB\n"
        "NotADevice line\n";
    const auto devs = BluetoothTransportLinux::ParseBluetoothctlDevices(devSample, true);
    assert(devs.size() == 2U);
    assert(devs[0].address == "AA:BB:CC:DD:EE:02" && devs[0].name == "TestPeerA" && devs[0].isPaired);
    assert(devs[1].address == "AA:BB:CC:DD:EE:03" && devs[1].name == "TestPeerB" && devs[1].isPaired);

    BluetoothTransportLinux btLinux;
    assert(!btLinux.IsConnected() && !btLinux.IsListening());
    assert(!btLinux.Connect("BAD", 1U, 100U).has_value());
    assert(!btLinux.Connect("AA:BB:CC:DD:EE:FF", 0U, 100U).has_value());
    assert(!btLinux.Listen(31U).has_value());
    assert(!btLinux.Accept(10U).has_value());
    std::uint8_t buf[8]{};
    assert(!btLinux.Write(compat::span<const std::uint8_t>(buf, 1U), 10U).has_value());
    assert(!btLinux.Read(compat::span<std::uint8_t>(buf, 1U), 10U).has_value());
    btLinux.Disconnect();

    compat::println("[PASS] TestLinuxBluetoothParsersAndGuards");
}
#endif

#ifdef _WIN32
// --- Deterministic Win32 Serial & Bluetooth Fake Ops State ---

struct FakeWin32SerialState {
    std::uint32_t lastError = ERROR_SUCCESS;
    bool createFail = false;
    bool getCommFail = false;
    bool setCommFail = false;
    bool setTimeoutsFail = false;
    bool writeFail = false;
    std::uint32_t writeBytes = 0U;
    bool readFail = false;
    std::uint32_t readBytes = 0U;
    bool flushFail = false;
    bool purgeFail = false;
    bool escapeFail = false;
    bool regOpenFail = false;
    std::uint32_t enumStep = 0U;
    std::uint32_t closeCalls = 0U;
    std::uint32_t regCloseCalls = 0U;
};

static FakeWin32SerialState g_w32Serial{};

static auto FakeW32CreateFileW(const wchar_t*, std::uint32_t, std::uint32_t, void*, std::uint32_t, std::uint32_t, void*) -> void* {
    if (g_w32Serial.createFail) {
        return static_cast<void*>(INVALID_HANDLE_VALUE);
    }
    return reinterpret_cast<void*>(std::uintptr_t{0x1234U});
}

static auto FakeW32CloseHandle(void*) -> std::int32_t {
    ++g_w32Serial.closeCalls;
    return 1;
}

static auto FakeW32GetCommState(void*, void*) -> std::int32_t {
    return g_w32Serial.getCommFail ? 0 : 1;
}

static auto FakeW32SetCommState(void*, void*) -> std::int32_t {
    return g_w32Serial.setCommFail ? 0 : 1;
}

static auto FakeW32SetCommTimeouts(void*, void*) -> std::int32_t {
    return g_w32Serial.setTimeoutsFail ? 0 : 1;
}

static auto FakeW32WriteFile(void*, const void*, const std::uint32_t len, std::uint32_t* const written, void*) -> std::int32_t {
    if (g_w32Serial.writeFail) {
        return 0;
    }
    if (written != nullptr) {
        *written = (g_w32Serial.writeBytes > 0U) ? g_w32Serial.writeBytes : len;
    }
    return 1;
}

static auto FakeW32ReadFile(void*, void* const buf, const std::uint32_t len, std::uint32_t* const readOut, void*) -> std::int32_t {
    if (g_w32Serial.readFail) {
        return 0;
    }
    const std::uint32_t n = (std::min)(len, g_w32Serial.readBytes);
    if (buf != nullptr && n > 0U) {
        std::memset(buf, 'X', n);
    }
    if (readOut != nullptr) {
        *readOut = n;
    }
    return 1;
}

static auto FakeW32FlushFileBuffers(void*) -> std::int32_t {
    return g_w32Serial.flushFail ? 0 : 1;
}

static auto FakeW32PurgeComm(void*, std::uint32_t) -> std::int32_t {
    return g_w32Serial.purgeFail ? 0 : 1;
}

static auto FakeW32EscapeCommFunction(void*, std::uint32_t) -> std::int32_t {
    return g_w32Serial.escapeFail ? 0 : 1;
}

static auto FakeW32RegOpenKeyExW(void*, const wchar_t*, std::uint32_t, std::uint32_t, void** const outKey) -> std::int32_t {
    if (g_w32Serial.regOpenFail) {
        return ERROR_ACCESS_DENIED;
    }
    if (outKey != nullptr) {
        *outKey = reinterpret_cast<void*>(std::uintptr_t{0x5678U});
    }
    return ERROR_SUCCESS;
}

static auto FakeW32RegEnumValueW(
    void*,
    std::uint32_t,
    wchar_t* const valueName,
    std::uint32_t* const valueLen,
    std::uint32_t*,
    std::uint32_t* const type,
    std::uint8_t* const data,
    std::uint32_t* const dataLen
) -> std::int32_t {
    const std::uint32_t step = g_w32Serial.enumStep++;
    if (step == 0U) {
        const wchar_t* const name = L"\\Device\\SerialB";
        const std::size_t nameChars = std::wcslen(name);
        std::memcpy(valueName, name, (nameChars + 1U) * sizeof(wchar_t));
        *valueLen = static_cast<std::uint32_t>(nameChars);
        *type = REG_SZ;
        const wchar_t* const val = L"COM9";
        const std::size_t valBytes = (std::wcslen(val) + 1U) * sizeof(wchar_t);
        std::memcpy(data, val, valBytes);
        *dataLen = static_cast<std::uint32_t>(valBytes);
        return ERROR_SUCCESS;
    }
    if (step == 1U) {
        valueName[0] = L'\0';
        *valueLen = 0U;
        *type = REG_SZ;
        const wchar_t* const val = L"COM2";
        std::memcpy(data, val, (std::wcslen(val) + 1U) * sizeof(wchar_t));
        *dataLen = static_cast<std::uint32_t>((std::wcslen(val) + 1U) * sizeof(wchar_t));
        return ERROR_SUCCESS;
    }
    if (step == 2U) {
        *type = REG_DWORD;
        return ERROR_SUCCESS;
    }
    return ERROR_NO_MORE_ITEMS;
}

static auto FakeW32RegCloseKey(void*) -> std::int32_t {
    ++g_w32Serial.regCloseCalls;
    return ERROR_SUCCESS;
}

static auto FakeW32GetLastError() -> std::uint32_t {
    return g_w32Serial.lastError;
}

static auto MakeFakeWin32SerialOps() -> cppui::io::Win32SerialOps {
    cppui::io::Win32SerialOps ops;
    ops.createFileFn = &FakeW32CreateFileW;
    ops.closeHandleFn = &FakeW32CloseHandle;
    ops.getCommStateFn = &FakeW32GetCommState;
    ops.setCommStateFn = &FakeW32SetCommState;
    ops.setCommTimeoutsFn = &FakeW32SetCommTimeouts;
    ops.writeFileFn = &FakeW32WriteFile;
    ops.readFileFn = &FakeW32ReadFile;
    ops.flushFileBuffersFn = &FakeW32FlushFileBuffers;
    ops.purgeCommFn = &FakeW32PurgeComm;
    ops.escapeCommFunctionFn = &FakeW32EscapeCommFunction;
    ops.regOpenKeyExFn = &FakeW32RegOpenKeyExW;
    ops.regEnumValueFn = &FakeW32RegEnumValueW;
    ops.regCloseKeyFn = &FakeW32RegCloseKey;
    ops.getLastErrorFn = &FakeW32GetLastError;
    return ops;
}

/// <summary>
/// Deterministically tests all branches of SerialTransportWin32 via Win32SerialOps injection.
/// 透過 Win32SerialOps 注入確定性測試 SerialTransportWin32 全部分支。
/// </summary>
static auto TestWin32SerialTransportAllBranches() -> void {
    using cppui::io::SerialTransportWin32;

    // 1. All MapWin32SerialError branches
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_FILE_NOT_FOUND) == IoErrorCode::NotFound);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_PATH_NOT_FOUND) == IoErrorCode::NotFound);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_ACCESS_DENIED) == IoErrorCode::AccessDenied);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_BUSY) == IoErrorCode::Busy);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_SHARING_VIOLATION) == IoErrorCode::Busy);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_TIMEOUT) == IoErrorCode::Timeout);
    assert(SerialTransportWin32::MapWin32SerialError(WAIT_TIMEOUT) == IoErrorCode::Timeout);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_OPERATION_ABORTED) == IoErrorCode::Cancelled);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_GEN_FAILURE) == IoErrorCode::Disconnected);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_DEVICE_NOT_CONNECTED) == IoErrorCode::Disconnected);
    assert(SerialTransportWin32::MapWin32SerialError(ERROR_INVALID_FUNCTION) == IoErrorCode::IoFailure);

    // 2. Closed-state guards
    g_w32Serial = FakeWin32SerialState{};
    SerialTransportWin32 tr(MakeFakeWin32SerialOps());
    assert(!tr.IsOpen());
    std::uint8_t buf[8]{};
    assert(tr.Write(compat::span<const std::uint8_t>(buf, 1U), 10U).error().code == IoErrorCode::NotOpen);
    assert(tr.Read(compat::span<std::uint8_t>(buf, 1U), 10U).error().code == IoErrorCode::NotOpen);
    assert(tr.Flush().error().code == IoErrorCode::NotOpen);
    assert(tr.DiscardBuffers().error().code == IoErrorCode::NotOpen);
    assert(tr.SetDtr(true).error().code == IoErrorCode::NotOpen);
    assert(tr.SetRts(true).error().code == IoErrorCode::NotOpen);

    // 3. Open failures: CreateFileW, GetCommState, SetCommState
    SerialConfig cfg;
    cfg.portName = "";
    g_w32Serial.createFail = true;
    g_w32Serial.lastError = ERROR_FILE_NOT_FOUND;
    assert(tr.Open(cfg).error().code == IoErrorCode::NotFound);

    cfg.portName = "COM12";
    g_w32Serial.createFail = false;
    g_w32Serial.getCommFail = true;
    g_w32Serial.lastError = ERROR_ACCESS_DENIED;
    assert(tr.Open(cfg).error().code == IoErrorCode::AccessDenied);

    g_w32Serial.getCommFail = false;
    g_w32Serial.setCommFail = true;
    g_w32Serial.lastError = ERROR_GEN_FAILURE;
    assert(tr.Open(cfg).error().code == IoErrorCode::Disconnected);

    // 4. Open combinations covering all Parity / StopBits / FlowControl / DTR / RTS / timeout==0
    g_w32Serial.setCommFail = false;
    const SerialParity parities[] = {
        SerialParity::None, SerialParity::Odd, SerialParity::Even, SerialParity::Mark, SerialParity::Space
    };
    const SerialStopBits stops[] = {
        SerialStopBits::One, SerialStopBits::OnePointFive, SerialStopBits::Two
    };
    const SerialFlowControl flows[] = {
        SerialFlowControl::None, SerialFlowControl::HardwareRtsCts, SerialFlowControl::SoftwareXonXoff
    };
    for (std::size_t i = 0U; i < 5U; ++i) {
        cfg.parity = parities[i];
        cfg.stopBits = stops[i % 3U];
        cfg.flowControl = flows[i % 3U];
        cfg.dtrEnable = (i % 2U == 0U);
        cfg.rtsEnable = (i % 2U == 1U);
        cfg.readTimeoutMs = (i == 0U) ? 0U : 100U;
        cfg.writeTimeoutMs = 50U;
        assert(tr.Open(cfg).has_value());
        assert(tr.IsOpen());
        if (i == 0U) {
            assert(tr.Open(cfg).error().code == IoErrorCode::AlreadyOpen);
        }
        tr.Close();
        assert(!tr.IsOpen());
    }

    // 5. Write / Read / Flush / DiscardBuffers / SetDtr / SetRts branches
    cfg.readTimeoutMs = 100U;
    cfg.writeTimeoutMs = 100U;
    assert(tr.Open(cfg).has_value());

    // Write same timeout, changed timeout, failure
    assert(tr.Write(compat::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>("HI"), 2U), 100U).value() == 2U);
    assert(tr.Write(compat::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>("HI"), 2U), 200U).value() == 2U);
    g_w32Serial.writeFail = true;
    g_w32Serial.lastError = ERROR_TIMEOUT;
    assert(tr.Write(compat::span<const std::uint8_t>(buf, 1U), 200U).error().code == IoErrorCode::Timeout);
    g_w32Serial.writeFail = false;

    // Read timeout (0 bytes), success with changed timeout, failure
    g_w32Serial.readBytes = 0U;
    assert(tr.Read(compat::span<std::uint8_t>(buf, 4U), 100U).error().code == IoErrorCode::Timeout);
    g_w32Serial.readBytes = 3U;
    assert(tr.Read(compat::span<std::uint8_t>(buf, 4U), 250U).value() == 3U);
    g_w32Serial.readFail = true;
    g_w32Serial.lastError = ERROR_OPERATION_ABORTED;
    assert(tr.Read(compat::span<std::uint8_t>(buf, 4U), 250U).error().code == IoErrorCode::Cancelled);
    g_w32Serial.readFail = false;

    // Flush / Discard / DTR / RTS
    assert(tr.Flush().has_value());
    g_w32Serial.flushFail = true;
    assert(!tr.Flush().has_value());
    g_w32Serial.flushFail = false;

    assert(tr.DiscardBuffers().has_value());
    g_w32Serial.purgeFail = true;
    assert(!tr.DiscardBuffers().has_value());
    g_w32Serial.purgeFail = false;

    assert(tr.SetDtr(true).has_value());
    assert(tr.SetDtr(false).has_value());
    g_w32Serial.escapeFail = true;
    assert(!tr.SetDtr(true).has_value());
    assert(!tr.SetRts(true).has_value());
    g_w32Serial.escapeFail = false;
    assert(tr.SetRts(true).has_value());
    assert(tr.SetRts(false).has_value());
    tr.Close();

    // 6. ListPorts failure and sorted success (including empty name & non-REG_SZ skip)
    g_w32Serial.regOpenFail = true;
    assert(tr.ListPorts().empty());
    g_w32Serial.regOpenFail = false;
    g_w32Serial.enumStep = 0U;
    const auto ports = tr.ListPorts();
    assert(ports.size() == 2U);
    assert(ports[0].portName == "COM2" && ports[0].description.empty());
    assert(ports[1].portName == "COM9" && ports[1].description == "\\Device\\SerialB");
    assert(g_w32Serial.regCloseCalls == 1U);

    // 7. Exercise default constructor / real registry enumeration safely
    SerialTransportWin32 defaultTr;
    (void)defaultTr.ListPorts();

    compat::println("[PASS] TestWin32SerialTransportAllBranches");
}

struct FakeWin32BtState {
    bool ensureWinsockOk = true;
    std::int32_t wsaErr = 0;
    std::uint32_t lastError = ERROR_SUCCESS;
    bool socketFail = false;
    std::int32_t connectRc = 0;
    bool bindFail = false;
    bool getsocknameFail = false;
    std::uint32_t assignedPort = 7U;
    bool listenFail = false;
    bool acceptFail = false;
    std::int32_t selectRc = 1;
    bool selectCancels = false;
    cppui::io::BluetoothTransportWin32* activeBt = nullptr;
    std::int32_t soError = 0;
    std::int32_t sendRc = 2;
    std::int32_t recvRc = 2;
    bool radioNull = false;
    bool radioHandleNull = false;
    bool radioInfoFail = false;
    bool deviceFirstNull = false;
    std::uint32_t deviceStep = 0U;
};

static FakeWin32BtState g_w32Bt{};

static auto FakeBtEnsureWinsock() -> bool { return g_w32Bt.ensureWinsockOk; }

static auto FakeBtSocket(std::int32_t, std::int32_t, std::int32_t) -> std::uintptr_t {
    return g_w32Bt.socketFail ? static_cast<std::uintptr_t>(INVALID_SOCKET) : std::uintptr_t{42U};
}

static auto FakeBtIoctlSocket(std::uintptr_t, std::int32_t, std::uint32_t*) -> std::int32_t { return 0; }

static auto FakeBtConnect(std::uintptr_t, const void*, std::int32_t) -> std::int32_t { return g_w32Bt.connectRc; }

static auto FakeBtBind(std::uintptr_t, const void*, std::int32_t) -> std::int32_t { return g_w32Bt.bindFail ? SOCKET_ERROR : 0; }

static auto FakeBtGetSockName(std::uintptr_t, void* const name, std::int32_t*) -> std::int32_t {
    if (g_w32Bt.getsocknameFail) {
        return SOCKET_ERROR;
    }
    auto* const sa = static_cast<SOCKADDR_BTH*>(name);
    sa->port = static_cast<ULONG>(g_w32Bt.assignedPort);
    return 0;
}

static auto FakeBtListen(std::uintptr_t, std::int32_t) -> std::int32_t { return g_w32Bt.listenFail ? SOCKET_ERROR : 0; }

static auto FakeBtAccept(std::uintptr_t, void* const addr, std::int32_t*) -> std::uintptr_t {
    if (g_w32Bt.acceptFail) {
        return static_cast<std::uintptr_t>(INVALID_SOCKET);
    }
    auto* const sa = static_cast<SOCKADDR_BTH*>(addr);
    sa->btAddr = static_cast<BTH_ADDR>(0xAABBCCDDEE09ULL);
    return std::uintptr_t{99U};
}

static auto FakeBtCloseSocket(std::uintptr_t) -> std::int32_t { return 0; }

static auto FakeBtSelect(std::int32_t, void*, void*, void*, void*) -> std::int32_t {
    if (g_w32Bt.selectCancels && g_w32Bt.activeBt != nullptr) {
        g_w32Bt.selectCancels = false;
        g_w32Bt.activeBt->Disconnect();
        return 0;
    }
    return g_w32Bt.selectRc;
}

static auto FakeBtGetSockOpt(std::uintptr_t, std::int32_t, std::int32_t, char* const optVal, std::int32_t*) -> std::int32_t {
    *reinterpret_cast<std::int32_t*>(optVal) = g_w32Bt.soError;
    return 0;
}

static auto FakeBtSend(std::uintptr_t, const char*, std::int32_t, std::int32_t) -> std::int32_t { return g_w32Bt.sendRc; }

static auto FakeBtRecv(std::uintptr_t, char* const buf, const std::int32_t len, std::int32_t) -> std::int32_t {
    if (g_w32Bt.recvRc > 0 && buf != nullptr) {
        const std::int32_t n = (std::min)(len, g_w32Bt.recvRc);
        std::memset(buf, 'B', static_cast<std::size_t>(n));
        return n;
    }
    return g_w32Bt.recvRc;
}

static auto FakeBtWsaGetLastError() -> std::int32_t { return g_w32Bt.wsaErr; }

static auto FakeBtFindFirstRadio(const void*, void** const phRadio) -> void* {
    if (g_w32Bt.radioNull) {
        return nullptr;
    }
    if (phRadio != nullptr) {
        *phRadio = g_w32Bt.radioHandleNull ? nullptr : reinterpret_cast<void*>(std::uintptr_t{0x1111U});
    }
    return reinterpret_cast<void*>(std::uintptr_t{0x2222U});
}

static auto FakeBtGetRadioInfo(void*, void* const infoPtr) -> std::uint32_t {
    if (g_w32Bt.radioInfoFail) {
        return ERROR_ACCESS_DENIED;
    }
    auto* const info = static_cast<BLUETOOTH_RADIO_INFO*>(infoPtr);
    info->address.ullLong = 0x112233445566ULL;
    return ERROR_SUCCESS;
}

static auto FakeBtFindRadioClose(void*) -> std::int32_t { return 1; }
static auto FakeBtCloseHandle(void*) -> std::int32_t { return 1; }

static auto FakeBtFindFirstDevice(const void*, void* const infoPtr) -> void* {
    if (g_w32Bt.deviceFirstNull) {
        return nullptr;
    }
    auto* const info = static_cast<BLUETOOTH_DEVICE_INFO*>(infoPtr);
    const wchar_t* const peerName = L"PiPeer";
    std::memcpy(info->szName, peerName, (std::wcslen(peerName) + 1U) * sizeof(wchar_t));
    info->Address.ullLong = 0xAABBCCDDEE01ULL;
    info->fAuthenticated = TRUE;
    info->fRemembered = FALSE;
    info->fConnected = TRUE;
    info->ulClassofDevice = 0x104U;
    g_w32Bt.deviceStep = 1U;
    return reinterpret_cast<void*>(std::uintptr_t{0x3333U});
}

static auto FakeBtFindNextDevice(void*, void* const infoPtr) -> std::int32_t {
    if (g_w32Bt.deviceStep == 1U) {
        auto* const info = static_cast<BLUETOOTH_DEVICE_INFO*>(infoPtr);
        info->szName[0] = L'\0';
        info->Address.ullLong = 0xAABBCCDDEE02ULL;
        info->fAuthenticated = FALSE;
        info->fRemembered = TRUE;
        info->fConnected = FALSE;
        info->ulClassofDevice = 0x200U;
        g_w32Bt.deviceStep = 2U;
        return 1;
    }
    if (g_w32Bt.deviceStep == 2U) {
        auto* const info = static_cast<BLUETOOTH_DEVICE_INFO*>(infoPtr);
        const wchar_t* const unkName = L"Unpaired";
        std::memcpy(info->szName, unkName, (std::wcslen(unkName) + 1U) * sizeof(wchar_t));
        info->Address.ullLong = 0xAABBCCDDEE03ULL;
        info->fAuthenticated = FALSE;
        info->fRemembered = FALSE;
        info->fConnected = FALSE;
        info->ulClassofDevice = 0x300U;
        g_w32Bt.deviceStep = 3U;
        return 1;
    }
    return 0;
}

static auto FakeBtFindDeviceClose(void*) -> std::int32_t { return 1; }
static auto FakeBtGetLastError() -> std::uint32_t { return g_w32Bt.lastError; }

static auto MakeFakeWin32BtOps() -> cppui::io::Win32BluetoothOps {
    cppui::io::Win32BluetoothOps ops;
    ops.ensureWinsockFn = &FakeBtEnsureWinsock;
    ops.socketFn = &FakeBtSocket;
    ops.ioctlsocketFn = &FakeBtIoctlSocket;
    ops.connectFn = &FakeBtConnect;
    ops.bindFn = &FakeBtBind;
    ops.getsocknameFn = &FakeBtGetSockName;
    ops.listenFn = &FakeBtListen;
    ops.acceptFn = &FakeBtAccept;
    ops.closesocketFn = &FakeBtCloseSocket;
    ops.selectFn = &FakeBtSelect;
    ops.getsockoptFn = &FakeBtGetSockOpt;
    ops.sendFn = &FakeBtSend;
    ops.recvFn = &FakeBtRecv;
    ops.wsaGetLastErrorFn = &FakeBtWsaGetLastError;
    ops.btFindFirstRadioFn = &FakeBtFindFirstRadio;
    ops.btGetRadioInfoFn = &FakeBtGetRadioInfo;
    ops.btFindRadioCloseFn = &FakeBtFindRadioClose;
    ops.closeHandleFn = &FakeBtCloseHandle;
    ops.btFindFirstDeviceFn = &FakeBtFindFirstDevice;
    ops.btFindNextDeviceFn = &FakeBtFindNextDevice;
    ops.btFindDeviceCloseFn = &FakeBtFindDeviceClose;
    ops.getLastErrorFn = &FakeBtGetLastError;
    return ops;
}

/// <summary>
/// Deterministically tests all branches of BluetoothTransportWin32 via Win32BluetoothOps injection.
/// 透過 Win32BluetoothOps 注入確定性測試 BluetoothTransportWin32 全部分支。
/// </summary>
static auto TestWin32BluetoothTransportAllBranches() -> void {
    using cppui::io::BluetoothTransportWin32;

    // 1. All MapWsaError cases
    assert(BluetoothTransportWin32::MapWsaError(WSAETIMEDOUT) == IoErrorCode::Timeout);
    assert(BluetoothTransportWin32::MapWsaError(WSAECONNREFUSED) == IoErrorCode::ConnectionRefused);
    assert(BluetoothTransportWin32::MapWsaError(WSAECONNRESET) == IoErrorCode::Disconnected);
    assert(BluetoothTransportWin32::MapWsaError(WSAENOTCONN) == IoErrorCode::Disconnected);
    assert(BluetoothTransportWin32::MapWsaError(WSAECONNABORTED) == IoErrorCode::Disconnected);
    assert(BluetoothTransportWin32::MapWsaError(WSAESHUTDOWN) == IoErrorCode::Disconnected);
    assert(BluetoothTransportWin32::MapWsaError(WSAEACCES) == IoErrorCode::AccessDenied);
    assert(BluetoothTransportWin32::MapWsaError(WSAEADDRINUSE) == IoErrorCode::Busy);
    assert(BluetoothTransportWin32::MapWsaError(WSAEAFNOSUPPORT) == IoErrorCode::NotSupported);
    assert(BluetoothTransportWin32::MapWsaError(WSAEPROTONOSUPPORT) == IoErrorCode::NotSupported);
    assert(BluetoothTransportWin32::MapWsaError(WSAENETUNREACH) == IoErrorCode::NotFound);
    assert(BluetoothTransportWin32::MapWsaError(WSAEHOSTUNREACH) == IoErrorCode::NotFound);
    assert(BluetoothTransportWin32::MapWsaError(WSAEHOSTDOWN) == IoErrorCode::NotFound);
    assert(BluetoothTransportWin32::MapWsaError(WSAEINVAL) == IoErrorCode::IoFailure);

    g_w32Bt = FakeWin32BtState{};
    BluetoothTransportWin32 bt(MakeFakeWin32BtOps());
    g_w32Bt.activeBt = &bt;

    // 2. Radio availability / local address
    g_w32Bt.radioNull = true;
    assert(!bt.IsAvailable());
    g_w32Bt.radioNull = false;
    g_w32Bt.radioHandleNull = true;
    assert(bt.GetLocalAddress().empty());
    g_w32Bt.radioHandleNull = false;
    g_w32Bt.radioInfoFail = true;
    assert(bt.GetLocalAddress().empty());
    g_w32Bt.radioInfoFail = false;
    assert(bt.IsAvailable());
    assert(bt.GetLocalAddress() == "11:22:33:44:55:66");

    // 3. ListPairedDevices / DiscoverDevices
    g_w32Bt.deviceFirstNull = true;
    g_w32Bt.lastError = ERROR_NO_MORE_ITEMS;
    assert(bt.ListPairedDevices().value().empty());
    g_w32Bt.lastError = ERROR_ACCESS_DENIED;
    assert(bt.DiscoverDevices(2500U).error().code == IoErrorCode::NotSupported);
    g_w32Bt.deviceFirstNull = false;
    const auto devs = bt.ListPairedDevices();
    assert(devs.has_value() && devs->size() == 3U);
    assert((*devs)[0].name == "PiPeer" && (*devs)[0].isPaired && (*devs)[0].isConnected);
    assert((*devs)[1].name.empty() && (*devs)[1].isPaired && !(*devs)[1].isConnected);
    assert((*devs)[2].name == "Unpaired" && !(*devs)[2].isPaired && !(*devs)[2].isConnected);
    assert(bt.DiscoverDevices(0U).value().size() == 3U);
    assert(bt.DiscoverDevices(100000U).value().size() == 3U);

    // 4. Closed-state Write/Read/Accept
    std::uint8_t buf[8]{};
    assert(bt.Accept(10U).error().code == IoErrorCode::NotOpen);
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 10U).error().code == IoErrorCode::NotOpen);
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 10U).error().code == IoErrorCode::NotOpen);

    // 5. Connect all branches
    g_w32Bt.ensureWinsockOk = false;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 10U).error().code == IoErrorCode::NotSupported);
    g_w32Bt.ensureWinsockOk = true;
    assert(!bt.Connect("BAD", 1U, 10U).has_value());
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 0U, 10U).error().code == IoErrorCode::InvalidArgument);
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 31U, 10U).error().code == IoErrorCode::InvalidArgument);

    g_w32Bt.socketFail = true;
    g_w32Bt.wsaErr = WSAEAFNOSUPPORT;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 10U).error().code == IoErrorCode::NotSupported);
    g_w32Bt.socketFail = false;

    g_w32Bt.connectRc = SOCKET_ERROR;
    g_w32Bt.wsaErr = WSAECONNREFUSED;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 10U).error().code == IoErrorCode::ConnectionRefused);

    g_w32Bt.wsaErr = WSAEWOULDBLOCK;
    g_w32Bt.selectRc = 0;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 0U).error().code == IoErrorCode::Timeout);
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 5U).error().code == IoErrorCode::Timeout);

    g_w32Bt.selectCancels = true;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).error().code == IoErrorCode::Cancelled);

    g_w32Bt.selectRc = SOCKET_ERROR;
    g_w32Bt.wsaErr = WSAETIMEDOUT;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).error().code == IoErrorCode::Timeout);

    g_w32Bt.selectRc = 1;
    g_w32Bt.wsaErr = WSAEWOULDBLOCK;
    g_w32Bt.soError = WSAECONNREFUSED;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).error().code == IoErrorCode::ConnectionRefused);

    g_w32Bt.soError = 0;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).has_value());
    assert(bt.IsConnected());
    assert(bt.GetRemoteDevice().has_value());

    // 6. Write / Read branches while connected
    g_w32Bt.selectRc = 0;
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 0U).error().code == IoErrorCode::Timeout);
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 0U).error().code == IoErrorCode::Timeout);
    g_w32Bt.selectCancels = true;
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Cancelled);
    g_w32Bt.connectRc = 0;
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).has_value());
    g_w32Bt.selectCancels = true;
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Cancelled);
    // Restore connection after Disconnect() inside selectCancels
    assert(bt.Connect("AA:BB:CC:DD:EE:01", 1U, 20U).has_value());

    g_w32Bt.selectRc = SOCKET_ERROR;
    g_w32Bt.wsaErr = WSAENETUNREACH;
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::NotFound);
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::NotFound);

    g_w32Bt.selectRc = 1;
    g_w32Bt.sendRc = SOCKET_ERROR;
    g_w32Bt.wsaErr = WSAECONNRESET;
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Disconnected);
    g_w32Bt.sendRc = 2;
    assert(bt.Write(compat::span<const std::uint8_t>(buf, 2U), 20U).value() == 2U);

    g_w32Bt.recvRc = 0;
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Disconnected);
    g_w32Bt.recvRc = SOCKET_ERROR;
    g_w32Bt.wsaErr = WSAEWOULDBLOCK;
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Timeout);
    g_w32Bt.wsaErr = WSAECONNRESET;
    assert(bt.Read(compat::span<std::uint8_t>(buf, 2U), 20U).error().code == IoErrorCode::Disconnected);
    g_w32Bt.recvRc = 3;
    assert(bt.Read(compat::span<std::uint8_t>(buf, 4U), 20U).value() == 3U);

    // 7. Listen / Accept branches
    g_w32Bt.ensureWinsockOk = false;
    assert(bt.Listen(1U).error().code == IoErrorCode::NotSupported);
    g_w32Bt.ensureWinsockOk = true;
    assert(bt.Listen(31U).error().code == IoErrorCode::InvalidArgument);

    g_w32Bt.socketFail = true;
    assert(!bt.Listen(1U).has_value());
    g_w32Bt.socketFail = false;

    g_w32Bt.bindFail = true;
    assert(!bt.Listen(1U).has_value());
    g_w32Bt.bindFail = false;

    g_w32Bt.getsocknameFail = true;
    assert(!bt.Listen(1U).has_value());
    g_w32Bt.getsocknameFail = false;

    g_w32Bt.listenFail = true;
    assert(!bt.Listen(1U).has_value());
    g_w32Bt.listenFail = false;

    assert(bt.Listen(0U).value() == 7U);
    assert(bt.IsListening());

    g_w32Bt.selectRc = 0;
    assert(bt.Accept(0U).error().code == IoErrorCode::Timeout);
    g_w32Bt.selectCancels = true;
    assert(bt.Accept(20U).error().code == IoErrorCode::Cancelled);
    assert(bt.Listen(5U).value() == 7U);
    g_w32Bt.selectRc = SOCKET_ERROR;
    assert(!bt.Accept(20U).has_value());
    g_w32Bt.selectRc = 1;
    g_w32Bt.acceptFail = true;
    assert(!bt.Accept(20U).has_value());
    g_w32Bt.acceptFail = false;
    const auto remote = bt.Accept(20U);
    assert(remote.has_value() && remote->address == "AA:BB:CC:DD:EE:09");
    bt.Disconnect();
    assert(!bt.IsConnected() && !bt.IsListening() && !bt.GetRemoteDevice().has_value());

    // 8. Exercise Default() constructor / WinSock initialization path safely
    BluetoothTransportWin32 defaultBt;
    (void)defaultBt.GetLocalAddress();

    compat::println("[PASS] TestWin32BluetoothTransportAllBranches");
}
#endif

/// <summary>
/// Tests moved-from guards, self-move safety, ReadLine edge cases, and listener empty-handler paths
/// across both SerialPort and BluetoothPort.
/// 測試 SerialPort 與 BluetoothPort 移動後防護、自我移動、ReadLine 邊界與背景監聽空回呼路徑。
/// </summary>
static auto TestSerialAndBluetoothMovedFromAndEdgeBranches() -> void {
    // 1. SerialPort moved-from & self-move
    {
        auto mock = std::make_unique<MockSerialTransport>();
        SerialPort sp(std::move(mock));
        sp.SetPortName("COM3");
        assert(sp.Open().has_value());

        auto& selfRef = sp;
        sp = std::move(selfRef);
        assert(sp.IsOpen());

        SerialPort movedInto = std::move(sp);
        assert(movedInto.IsOpen());

        // Exercise every moved-from guard on `sp`
        assert(sp.GetPortName().empty());
        sp.SetPortName("X");
        assert(sp.GetBaudRate() == 0U);
        sp.SetBaudRate(9600U);
        assert(sp.GetDataBits() == 0U);
        sp.SetDataBits(8U);
        assert(sp.GetParity() == SerialParity::None);
        sp.SetParity(SerialParity::Even);
        assert(sp.GetStopBits() == SerialStopBits::One);
        sp.SetStopBits(SerialStopBits::Two);
        assert(sp.GetFlowControl() == SerialFlowControl::None);
        sp.SetFlowControl(SerialFlowControl::None);
        assert(sp.GetReadTimeoutMs() == 0U);
        sp.SetReadTimeoutMs(10U);
        assert(sp.GetWriteTimeoutMs() == 0U);
        sp.SetWriteTimeoutMs(10U);
        assert(!sp.GetDtrEnable());
        sp.SetDtrEnable(true);
        assert(!sp.GetRtsEnable());
        sp.SetRtsEnable(true);
        assert(sp.GetNewLine().empty());
        sp.SetNewLine("\n");
        assert(sp.Open().error().code == IoErrorCode::NotOpen);
        sp.Close();
        assert(!sp.IsOpen());
        std::uint8_t buf[4]{};
        assert(sp.Write(compat::span<const std::uint8_t>(buf, 1U)).error().code == IoErrorCode::NotOpen);
        assert(sp.WriteLine("hi").error().code == IoErrorCode::NotOpen);
        assert(sp.Read(compat::span<std::uint8_t>(buf, 1U)).error().code == IoErrorCode::NotOpen);
        assert(sp.ReadLine(10U).error().code == IoErrorCode::NotOpen);
        assert(sp.Flush().error().code == IoErrorCode::NotOpen);
        assert(sp.DiscardBuffers().error().code == IoErrorCode::NotOpen);
        assert(sp.StartListening().error().code == IoErrorCode::NotOpen);
        sp.StopListening();
        assert(!sp.IsListening());
        sp.OnDataReceived([](const std::vector<std::uint8_t>&) -> void {});
        sp.OnErrorReceived([](const cppui::io::IoError&) -> void {});
        sp.OnConnectionChanged([](bool) -> void {});
        sp.ClearHandlers();
        assert(!sp.GetLifetimeToken().IsAlive());

        // Move-assign over open port closes previous port cleanly
        SerialPort replacement(std::make_unique<MockSerialTransport>());
        movedInto = std::move(replacement);
        assert(!movedInto.IsOpen());
    }

    // 2. SerialPort ReadLine edge cases + listener empty snapshots + idempotent StartListening
    {
        auto mock = std::make_unique<MockSerialTransport>();
        auto* const raw = mock.get();
        SerialPort sp(std::move(mock));
        sp.SetPortName("COM4");
        sp.SetNewLine("\n");
        assert(sp.StartListening().error().code == IoErrorCode::NotOpen);
        assert(sp.Open().has_value());
        assert(sp.ReadLine(0U).error().code == IoErrorCode::InvalidArgument);
        raw->QueueBytes("A");
        raw->QueueBytes("B");
        raw->QueueBytes("C");
        assert(sp.ReadLine(3U).value() == "ABC");
        raw->QueueBytes("");
        assert(sp.ReadLine(10U).error().code == IoErrorCode::Timeout);
        assert(sp.StartListening().has_value());
        assert(sp.StartListening().has_value()); // idempotent while already listening
        raw->QueueBytes("Z");
        raw->QueueError(IoErrorCode::IoFailure, "mock io fail");
        raw->QueueError(IoErrorCode::Cancelled, "mock cancelled");
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        sp.Close();
    }

    // 3. BluetoothPort moved-from & self-move
    {
        auto mock = std::make_unique<MockBluetoothTransport>();
        BluetoothPort bp(std::move(mock));
        bp.SetDeviceAddress("AA:BB:CC:DD:EE:01");
        bp.SetChannel(1U);
        assert(bp.Connect().has_value());

        auto& selfRef = bp;
        bp = std::move(selfRef);
        assert(bp.IsConnected());

        BluetoothPort movedInto = std::move(bp);
        assert(movedInto.IsConnected());

        assert(bp.GetDeviceAddress().empty());
        bp.SetDeviceAddress("AA:BB:CC:DD:EE:02");
        assert(bp.GetDeviceName().empty());
        bp.SetDeviceName("X");
        assert(bp.GetChannel() == 0U);
        bp.SetChannel(2U);
        assert(bp.GetRole() == BluetoothRole::Client);
        bp.SetRole(BluetoothRole::Server);
        assert(bp.GetReadTimeoutMs() == 0U);
        bp.SetReadTimeoutMs(10U);
        assert(bp.GetWriteTimeoutMs() == 0U);
        bp.SetWriteTimeoutMs(10U);
        assert(bp.GetNewLine().empty());
        bp.SetNewLine("\n");
        assert(bp.Open().error().code == IoErrorCode::NotOpen);
        assert(bp.Connect().error().code == IoErrorCode::NotOpen);
        assert(bp.Listen().error().code == IoErrorCode::NotOpen);
        assert(bp.Listen(1U).error().code == IoErrorCode::NotOpen);
        assert(bp.Accept(10U).error().code == IoErrorCode::NotOpen);
        bp.Disconnect();
        assert(!bp.IsConnected() && !bp.IsListening() && !bp.IsOpen());
        assert(bp.GetLocalAddress().empty());
        assert(!bp.GetRemoteDevice().has_value());
        std::uint8_t buf[4]{};
        assert(bp.Write(compat::span<const std::uint8_t>(buf, 1U)).error().code == IoErrorCode::NotOpen);
        assert(bp.WriteLine("hi").error().code == IoErrorCode::NotOpen);
        assert(bp.Read(compat::span<std::uint8_t>(buf, 1U)).error().code == IoErrorCode::NotOpen);
        assert(bp.ReadLine(10U).error().code == IoErrorCode::NotOpen);
        assert(bp.StartListening().error().code == IoErrorCode::NotOpen);
        bp.StopListening();
        assert(!bp.IsBackgroundListening());
        assert(!bp.IsBluetoothAvailable());
        assert(bp.ListPairedDevices().error().code == IoErrorCode::NotOpen);
        assert(bp.DiscoverDevices(10U).error().code == IoErrorCode::NotOpen);
        bp.OnDataReceived([](const std::vector<std::uint8_t>&) -> void {});
        bp.OnErrorReceived([](const cppui::io::IoError&) -> void {});
        bp.OnConnectionChanged([](bool) -> void {});
        bp.ClearHandlers();
        assert(!bp.GetLifetimeToken().IsAlive());

        BluetoothPort replacement(std::make_unique<MockBluetoothTransport>());
        movedInto = std::move(replacement);
        assert(!movedInto.IsConnected());
    }

    // 4. BluetoothPort ReadLine edge cases + listener empty snapshots + idempotent StartListening
    {
        auto mock = std::make_unique<MockBluetoothTransport>();
        auto* const raw = mock.get();
        BluetoothPort bp(std::move(mock));
        bp.SetDeviceAddress("AA:BB:CC:DD:EE:01");
        bp.SetChannel(1U);
        bp.SetNewLine("\n");
        assert(bp.StartListening().error().code == IoErrorCode::NotOpen);
        assert(bp.Connect().has_value());
        assert(bp.ReadLine(0U).error().code == IoErrorCode::InvalidArgument);
        raw->QueueBytes("A");
        raw->QueueBytes("B");
        raw->QueueBytes("C");
        assert(bp.ReadLine(3U).value() == "ABC");
        raw->QueueBytes("");
        assert(bp.ReadLine(10U).error().code == IoErrorCode::Timeout);
        assert(bp.StartListening().has_value());
        assert(bp.StartListening().has_value());
        raw->QueueBytes("Z");
        raw->QueueError(IoErrorCode::IoFailure, "mock bt fail");
        raw->QueueError(IoErrorCode::Cancelled, "mock bt cancelled");
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        bp.Disconnect();
    }

    // 5. Additional BluetoothPort & SerialPort validation / guard / empty-span / dead-token branches
    {
        auto mockBt = std::make_unique<MockBluetoothTransport>();
        auto* const rawBt = mockBt.get();
        BluetoothPort bp(std::move(mockBt));
        bp.SetDeviceAddress("");
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.SetDeviceAddress("BAD_MAC"); });
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.SetChannel(31U); });
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.SetNewLine(""); });
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.OnDataReceived(nullptr); });
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.OnErrorReceived(nullptr); });
        ExpectThrows<std::invalid_argument>([&]() -> void { bp.OnConnectionChanged(nullptr); });

        bp.SetRole(BluetoothRole::Server);
        bp.SetChannel(1U);
        rawBt->available.store(false, std::memory_order_release);
        assert(!bp.IsBluetoothAvailable());
        rawBt->available.store(true, std::memory_order_release);
        assert(bp.IsBluetoothAvailable());
        assert(!bp.IsOpen());
        rawBt->listenError = IoError::Make(IoErrorCode::Busy, "busy");
        assert(bp.Open().error().code == IoErrorCode::Busy);
        rawBt->listenError = IoError{};
        assert(bp.Open().has_value());
        assert(bp.IsListening() && !bp.IsConnected() && bp.IsOpen());
        bp.Disconnect(); // listening-only disconnect

        assert(bp.Accept(10U).error().code == IoErrorCode::NotOpen);
        assert(bp.Listen(2U).has_value());
        rawBt->acceptError = IoError::Make(IoErrorCode::Timeout, "timeout");
        assert(bp.Accept(10U).error().code == IoErrorCode::Timeout);
        rawBt->acceptError = IoError{};

        auto deadTok = cppui::core::LifetimeToken::Create();
        deadTok.Invalidate();
        bp.OnDataReceived(deadTok, [](const std::vector<std::uint8_t>&) -> void {});
        bp.OnErrorReceived(deadTok, [](const cppui::io::IoError&) -> void {});
        bp.OnConnectionChanged(deadTok, [](bool) -> void {});
        assert(bp.Accept(10U).has_value()); // auto-starts listener because data handler exists
        assert(bp.IsOpen() && bp.IsConnected());
        rawBt->QueueBytes("DEAD");
        rawBt->QueueError(IoErrorCode::IoFailure, "dead err");
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
        cppui::app::Application::DoEvents();
        assert(bp.Write(compat::span<const std::uint8_t>{}).value() == 0U);
        assert(bp.Read(compat::span<std::uint8_t>{}).value() == 0U);
        assert(bp.Connect().error().code == IoErrorCode::AlreadyOpen);
        bp.Disconnect();
        cppui::app::Application::DoEvents();

        // Listen invalid channel > 30 throws std::invalid_argument via SetChannel() & ReadLine partial delimiter check on a clean port (no listener thread race)
        ExpectThrows<std::invalid_argument>([&]() -> void { (void)bp.Listen(31U); });
        {
            auto cleanMock = std::make_unique<MockBluetoothTransport>();
            auto* const cleanRaw = cleanMock.get();
            BluetoothPort cleanBp(std::move(cleanMock));
            cleanBp.SetRole(BluetoothRole::Client);
            cleanBp.SetDeviceAddress("AA:BB:CC:DD:EE:01");
            cleanBp.SetChannel(1U);
            cleanBp.SetNewLine("\r\n");
            assert(cleanBp.Connect().has_value());
            cleanRaw->QueueBytes("A");
            cleanRaw->QueueBytes("\r");
            cleanRaw->QueueBytes("\n");
            assert(cleanBp.ReadLine(10U).value() == "A");
            cleanBp.Disconnect();
        }

        bp.SetRole(BluetoothRole::Client);
        bp.SetDeviceAddress("");
        assert(bp.Connect().error().code == IoErrorCode::InvalidArgument);
        bp.SetDeviceAddress("AA:BB:CC:DD:EE:01");
        bp.SetChannel(0U);
        assert(bp.Connect().error().code == IoErrorCode::InvalidArgument);
    }
    {
        auto mockSp = std::make_unique<MockSerialTransport>();
        auto* const rawSp = mockSp.get();
        SerialPort sp(std::move(mockSp));
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.SetBaudRate(0U); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.SetDataBits(4U); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.SetDataBits(9U); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.SetNewLine(""); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.OnDataReceived(nullptr); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.OnErrorReceived(nullptr); });
        ExpectThrows<std::invalid_argument>([&]() -> void { sp.OnConnectionChanged(nullptr); });

        sp.SetDtrEnable(true);  // closed branch
        sp.SetRtsEnable(true);  // closed branch
        sp.SetPortName("");
        assert(sp.Open().error().code == IoErrorCode::InvalidArgument);
        sp.SetPortName("COM5");
        rawSp->openError = IoError::Make(IoErrorCode::AccessDenied, "denied");
        assert(sp.Open().error().code == IoErrorCode::AccessDenied);
        rawSp->openError = IoError{};

        auto deadTok = cppui::core::LifetimeToken::Create();
        deadTok.Invalidate();
        sp.OnDataReceived(deadTok, [](const std::vector<std::uint8_t>&) -> void {});
        sp.OnErrorReceived(deadTok, [](const cppui::io::IoError&) -> void {});
        sp.OnConnectionChanged(deadTok, [](bool) -> void {});
        assert(sp.Open().has_value());
        assert(sp.Open().error().code == IoErrorCode::AlreadyOpen);
        assert(sp.StartListening().has_value());
        rawSp->QueueBytes("DEAD");
        rawSp->QueueError(IoErrorCode::IoFailure, "dead sp err");
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
        cppui::app::Application::DoEvents();
        sp.SetDtrEnable(false); // open branch
        sp.SetRtsEnable(false); // open branch
        assert(sp.Write(compat::span<const std::uint8_t>{}).value() == 0U);
        assert(sp.Read(compat::span<std::uint8_t>{}).value() == 0U);
        sp.Close();
        cppui::app::Application::DoEvents();
    }

    compat::println("[PASS] TestSerialAndBluetoothMovedFromAndEdgeBranches");
}

} // namespace

/// <summary>
/// Test executable entry point verifying SerialPort, BluetoothPort, and PTY virtual serial ports.
/// 測試程式進入點，驗證 SerialPort、BluetoothPort 與真實 PTY 虛擬序列埠。
/// </summary>
/// <returns>0 when all assertions succeed. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] SerialPort & BluetoothPort Suite            ");
    compat::println("==========================================================");

    TestIoTypesUtilities();
    TestSerialPortWithMock();
    TestBluetoothPortWithMock();
    TestSerialAndBluetoothMovedFromAndEdgeBranches();
#ifdef _WIN32
    TestWin32SerialTransportAllBranches();
    TestWin32BluetoothTransportAllBranches();
#else
    TestLinuxPtySerialPortEndToEnd();
    TestLinuxBluetoothParsersAndGuards();
#endif

    compat::println("==========================================================");
    compat::println(" ALL SERIAL & BLUETOOTH TESTS PASSED!                     ");
    compat::println("==========================================================");
    return 0;
}
