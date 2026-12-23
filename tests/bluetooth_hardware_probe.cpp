// filepath: tests/bluetooth_hardware_probe.cpp
/**
 * @file bluetooth_hardware_probe.cpp
 * @brief Standalone real-hardware Classic Bluetooth RFCOMM verification CLI using cppui::io::BluetoothPort.
 *        Supports --list, --server <channel> [timeout_ms], and --client <mac> <channel> <payload> [timeout_ms].
 *        使用 cppui::io::BluetoothPort 進行實體 Classic Bluetooth RFCOMM 雙向連線驗證之獨立工具。
 */

#include <cstdint>
#include <cstdlib>
#include <string>
#include "compat/Compat.hpp"
#include "ui/io/BluetoothPort.hpp"

namespace {

/// <summary>
/// Parses a positive decimal unsigned integer argument safely.
/// 安全解析十進位正整數命令列參數。
/// </summary>
/// <param name="text">Input string. / 輸入字串。</param>
/// <param name="fallback">Default value if parsing fails. / 解析失敗時之預設值。</param>
/// <returns>Parsed uint32_t value. / 解析後之無號整數。</returns>
auto ParseUInt(const char* const text, const std::uint32_t fallback) -> std::uint32_t {
    if (text == nullptr || text[0] == '\0') {
        return fallback;
    }
    char* endPtr = nullptr;
    const unsigned long val = std::strtoul(text, &endPtr, 10);
    if (endPtr == text || *endPtr != '\0') {
        return fallback;
    }
    return static_cast<std::uint32_t>(val);
}

/// <summary>
/// Lists local Bluetooth availability, address, and paired devices.
/// 列舉本機藍牙狀態、位址與已配對裝置清單。
/// </summary>
/// <returns>0 on success; 1 if unavailable or enumeration fails. / 成功回傳 0，否則回傳 1。</returns>
auto RunList() -> int {
    cppui::io::BluetoothPort bt;
    const bool available = bt.IsBluetoothAvailable();
    compat::println("BluetoothAvailable: {}", available ? "true" : "false");
    compat::println("LocalAddress: {}", bt.GetLocalAddress());
    if (!available) {
        return 1;
    }
    const auto paired = bt.ListPairedDevices();
    if (!paired.has_value()) {
        compat::println("ListPairedDevices error: {} ({})",
                        cppui::io::IoUtilities::ErrorCodeToString(paired.error().code),
                        paired.error().message);
        return 1;
    }
    compat::println("PairedCount: {}", paired->size());
    for (const auto& dev : *paired) {
        compat::println("DEVICE {} | {} | connected={}",
                        dev.address, dev.name, dev.isConnected ? "true" : "false");
    }
    return 0;
}

/// <summary>
/// Starts a native BluetoothPort RFCOMM echo server, waits for one client line, echoes it back, and exits.
/// 啟動原生 BluetoothPort RFCOMM Echo 伺服端，等待單一連線與訊息並回傳 ECHO: 後結束。
/// </summary>
/// <param name="channel">RFCOMM channel number (0..30). / RFCOMM 通道編號。</param>
/// <param name="timeoutMs">Accept/read timeout in milliseconds. / 等待逾時毫秒數。</param>
/// <returns>0 on echo success; non-zero on failure. / 成功回傳 0，否則非零。</returns>
auto RunServer(const std::uint8_t channel, const std::uint32_t timeoutMs) -> int {
    cppui::io::BluetoothPort server;
    server.SetRole(cppui::io::BluetoothRole::Server);
    server.SetReadTimeoutMs(timeoutMs);
    server.SetWriteTimeoutMs(timeoutMs);

    const auto bound = server.Listen(channel);
    if (!bound.has_value()) {
        compat::println("[SERVER ERROR] Listen failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(bound.error().code),
                        bound.error().message,
                        bound.error().osErrorCode);
        return 2;
    }
    compat::println("[SERVER READY] channel={}", *bound);

    const auto peer = server.Accept(timeoutMs);
    if (!peer.has_value()) {
        compat::println("[SERVER ERROR] Accept failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(peer.error().code),
                        peer.error().message,
                        peer.error().osErrorCode);
        return 3;
    }
    compat::println("[SERVER ACCEPTED] peer={}", peer->address);

    const auto line = server.ReadLine();
    if (!line.has_value()) {
        compat::println("[SERVER ERROR] ReadLine failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(line.error().code),
                        line.error().message,
                        line.error().osErrorCode);
        return 4;
    }
    const std::string reply = "ECHO:" + *line;
    const auto written = server.WriteLine(reply);
    if (!written.has_value()) {
        compat::println("[SERVER ERROR] WriteLine failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(written.error().code),
                        written.error().message,
                        written.error().osErrorCode);
        return 5;
    }
    compat::println("[SERVER ECHOED] {}", reply);
    server.Disconnect();
    return 0;
}

/// <summary>
/// Connects as a native BluetoothPort RFCOMM client, sends payload, verifies ECHO reply, and exits.
/// 以原生 BluetoothPort RFCOMM 用戶端連線、傳送訊息並驗證 ECHO 回應。
/// </summary>
/// <param name="mac">Remote Bluetooth MAC address. / 遠端藍牙 MAC 位址。</param>
/// <param name="channel">RFCOMM channel number (1..30). / RFCOMM 通道編號。</param>
/// <param name="payload">Message line to send. / 待傳送文字訊息。</param>
/// <param name="timeoutMs">Connect/read timeout in milliseconds. / 逾時毫秒數。</param>
/// <returns>0 on echo match; non-zero on failure. / 驗證成功回傳 0，否則非零。</returns>
auto RunClient(
    const compat::string_view mac,
    const std::uint8_t channel,
    const compat::string_view payload,
    const std::uint32_t timeoutMs
) -> int {
    cppui::io::BluetoothPort client;
    client.SetReadTimeoutMs(timeoutMs);
    client.SetWriteTimeoutMs(timeoutMs);

    const auto conn = client.Connect(mac, channel);
    if (!conn.has_value()) {
        compat::println("[CLIENT ERROR] Connect failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(conn.error().code),
                        conn.error().message,
                        conn.error().osErrorCode);
        return 2;
    }
    compat::println("[CLIENT CONNECTED] target={} channel={}", mac, static_cast<std::uint32_t>(channel));

    const auto written = client.WriteLine(payload);
    if (!written.has_value()) {
        compat::println("[CLIENT ERROR] WriteLine failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(written.error().code),
                        written.error().message,
                        written.error().osErrorCode);
        return 3;
    }

    const auto reply = client.ReadLine();
    if (!reply.has_value()) {
        compat::println("[CLIENT ERROR] ReadLine failed: {} ({}) os={}",
                        cppui::io::IoUtilities::ErrorCodeToString(reply.error().code),
                        reply.error().message,
                        reply.error().osErrorCode);
        return 4;
    }

    const std::string expected = "ECHO:" + std::string(payload.data(), payload.size());
    compat::println("[CLIENT RECEIVED] {}", *reply);
    client.Disconnect();
    if (*reply != expected) {
        compat::println("[CLIENT ERROR] Echo mismatch. expected={}", expected);
        return 5;
    }
    compat::println("[CLIENT PASS] Bidirectional RFCOMM echo verified.");
    return 0;
}

} // namespace

/// <summary>
/// Entry point for the standalone Bluetooth RFCOMM hardware verification utility.
/// 獨立實體藍牙 RFCOMM 驗證工具進入點。
/// </summary>
/// <param name="argc">Argument count. / 參數數量。</param>
/// <param name="argv">Argument vector. / 參數陣列。</param>
/// <returns>Exit status code. / 結束狀態碼。</returns>
int main(int argc, char* argv[]) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        compat::println("Usage:");
        compat::println("  bluetooth_hardware_probe --list");
        compat::println("  bluetooth_hardware_probe --server <channel> [timeout_ms]");
        compat::println("  bluetooth_hardware_probe --client <mac> <channel> <payload> [timeout_ms]");
        return 1;
    }
    const compat::string_view mode(argv[1]);
    if (mode == "--list") {
        return RunList();
    }
    if (mode == "--server" && argc >= 3) {
        const std::uint8_t ch = static_cast<std::uint8_t>(ParseUInt(argv[2], 5U));
        const std::uint32_t timeoutMs = (argc >= 4) ? ParseUInt(argv[3], 20000U) : 20000U;
        return RunServer(ch, timeoutMs);
    }
    if (mode == "--client" && argc >= 5) {
        const std::uint8_t ch = static_cast<std::uint8_t>(ParseUInt(argv[3], 5U));
        const std::uint32_t timeoutMs = (argc >= 6) ? ParseUInt(argv[5], 10000U) : 10000U;
        return RunClient(argv[2], ch, argv[4], timeoutMs);
    }
    compat::println("Invalid arguments.");
    return 1;
}
