# BluetoothPort 類別 (cppui::io::BluetoothPort)

跨平台非視覺 Classic Bluetooth RFCOMM 通訊元件，支援裝置探索與配對清單查詢、Client 連線 (`Connect`)、Server 監聽接受 (`Listen`/`Accept`)、同步讀寫以及自動協調之背景接收執行緒（派送至 UI 主執行緒）。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::io`](../namespaces/cppui_io.md)（於 `cppui::controls` 匯出別名 `cppui::controls::BluetoothPort`）
* **標頭檔**：`#include <ui/io/BluetoothPort.hpp>`（或 `#include <ui/Io.hpp>`）
* **封裝模式**：現代 Pimpl（`compat::propagate_const<std::unique_ptr<Impl>>` 深常數性防火牆，不可拷貝、可移動）
* **原生後端**：Windows Winsock `AF_BTH` / Linux BlueZ `AF_BLUETOOTH` RFCOMM Socket
* **相容性**：`C++20`, `C++23`

---

## 語法 (Syntax)

```cpp
namespace cppui {
namespace io {

class BluetoothPort {
public:
    using DataReceivedHandler      = std::function<void(const std::vector<std::uint8_t>&)>;
    using ErrorReceivedHandler     = std::function<void(const IoError&)>;
    using ConnectionChangedHandler = std::function<void(bool)>;

    BluetoothPort();
    explicit BluetoothPort(compat::string_view deviceAddress, std::uint8_t channel = 1U);
    explicit BluetoothPort(std::unique_ptr<IBluetoothTransport> transport);
    ~BluetoothPort();

    BluetoothPort(const BluetoothPort&) = delete;
    auto operator=(const BluetoothPort&) -> BluetoothPort& = delete;
    BluetoothPort(BluetoothPort&& other) noexcept;
    auto operator=(BluetoothPort&& other) noexcept -> BluetoothPort&;

    // 組態屬性
    COMPAT_NODISCARD auto GetDeviceAddress() const noexcept -> compat::string_view;
    auto SetDeviceAddress(compat::string_view address) -> void;

    COMPAT_NODISCARD auto GetDeviceName() const noexcept -> compat::string_view;
    auto SetDeviceName(compat::string_view name) -> void;

    COMPAT_NODISCARD auto GetChannel() const noexcept -> std::uint8_t;
    auto SetChannel(std::uint8_t channel) -> void;

    COMPAT_NODISCARD auto GetRole() const noexcept -> BluetoothRole;
    auto SetRole(BluetoothRole role) noexcept -> void;

    COMPAT_NODISCARD auto GetReadTimeoutMs() const noexcept -> std::uint32_t;
    auto SetReadTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    COMPAT_NODISCARD auto GetWriteTimeoutMs() const noexcept -> std::uint32_t;
    auto SetWriteTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    COMPAT_NODISCARD auto GetNewLine() const noexcept -> compat::string_view;
    auto SetNewLine(compat::string_view newLine) -> void;

    // 連線與資料傳輸操作
    auto Open() -> compat::expected<void, IoError>;
    auto Connect() -> compat::expected<void, IoError>;
    auto Connect(compat::string_view address, std::uint8_t channel) -> compat::expected<void, IoError>;

    auto Listen() -> compat::expected<std::uint8_t, IoError>;
    auto Listen(std::uint8_t channel) -> compat::expected<std::uint8_t, IoError>;
    auto Accept(std::uint32_t timeoutMs = 10000U) -> compat::expected<BluetoothDeviceInfo, IoError>;

    auto Disconnect() -> void;
    auto Close() -> void;

    COMPAT_NODISCARD auto IsConnected() const noexcept -> bool;
    COMPAT_NODISCARD auto IsListening() const noexcept -> bool;
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool;
    COMPAT_NODISCARD auto GetLocalAddress() const -> std::string;
    COMPAT_NODISCARD auto GetRemoteDevice() const -> compat::optional<BluetoothDeviceInfo>;

    auto Write(compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError>;
    auto Write(compat::string_view text) -> compat::expected<std::size_t, IoError>;
    auto WriteLine(compat::string_view line) -> compat::expected<std::size_t, IoError>;

    auto Read(compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError>;
    auto ReadLine(std::size_t maxBytes = 4096U) -> compat::expected<std::string, IoError>;

    auto StartListening() -> compat::expected<void, IoError>;
    auto StopListening() -> void;
    COMPAT_NODISCARD auto IsBackgroundListening() const noexcept -> bool;

    // 裝置探索與配對清單
    COMPAT_NODISCARD auto IsBluetoothAvailable() const noexcept -> bool;
    auto ListPairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;
    auto DiscoverDevices(std::uint32_t timeoutMs = 4000U) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    COMPAT_NODISCARD static auto IsSystemBluetoothAvailable() -> bool;
    COMPAT_NODISCARD static auto ListAvailablePairedDevices() -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;
    COMPAT_NODISCARD static auto DiscoverNearbyDevices(std::uint32_t timeoutMs = 4000U) -> compat::expected<std::vector<BluetoothDeviceInfo>, IoError>;

    // 事件回呼（支援 LifetimeToken 防護）
    auto OnDataReceived(DataReceivedHandler handler) -> void;
    auto OnDataReceived(core::LifetimeToken token, DataReceivedHandler handler) -> void;
    auto OnErrorReceived(ErrorReceivedHandler handler) -> void;
    auto OnErrorReceived(core::LifetimeToken token, ErrorReceivedHandler handler) -> void;
    auto OnConnectionChanged(ConnectionChangedHandler handler) -> void;
    auto OnConnectionChanged(core::LifetimeToken token, ConnectionChangedHandler handler) -> void;
    auto ClearHandlers() -> void;

    COMPAT_NODISCARD auto GetLifetimeToken() const noexcept -> core::LifetimeToken;
};

} // namespace io
} // namespace cppui
```

---

## 組態屬性與契約驗證

| 屬性 | 預設值 | 契約限制 / 說明 |
| :--- | :--- | :--- |
| `DeviceAddress` | `""` | 接受 `"AA:BB:CC:DD:EE:FF"` 或 `"AA-BB-CC-DD-EE-FF"` 格式；空字串表清除。非空且語法無效時擲出 `std::invalid_argument`。 |
| `DeviceName` | `""` | 遠端裝置友善名稱提示。 |
| `Channel` | `1U` | RFCOMM 通道編號（`0..30`）。Server 模式允許 `0` 由作業系統動態分配；大於 `30` 時擲出 `std::invalid_argument`。 |
| `Role` | `BluetoothRole::Client` | 決定 `Open()` 的預設行為：`Client` 呼叫 `Connect()`，`Server` 呼叫 `Listen()`。 |
| `ReadTimeoutMs` / `WriteTimeoutMs` | `500U` | 同步讀寫逾時毫秒數。 |
| `NewLine` | `"\n"` | `WriteLine`/`ReadLine` 之換行分隔字串；空字串將擲出 `std::invalid_argument`。 |

---

## 平台後端說明

* **Windows**：採用 Winsock Classic Bluetooth (`AF_BTH` / `BTHPROTO_RFCOMM`) 與 Windows Bluetooth API 列舉配對及探索鄰近裝置。
* **Linux / Raspberry Pi**：採用 BlueZ `AF_BLUETOOTH` RFCOMM Socket 進行 Client/Server 通訊，並支援解析 `bluetoothctl` 輸出以查詢已配對與鄰近可探索裝置。
* **測試注入**：可透過 `BluetoothPort(std::unique_ptr<IBluetoothTransport>)` 注入 Mock 傳輸層驗證所有狀態轉移與錯誤碼路徑。

---

## 範例程式碼 (Example)

### Server 監聽與 Client 連線
```cpp
#include <ui/io/BluetoothPort.hpp>
#include <compat/Compat.hpp>

void RunBluetoothServer() {
    cppui::io::BluetoothPort server;
    server.SetRole(cppui::io::BluetoothRole::Server);

    const auto boundChannel = server.Listen(0U); // 由系統動態分配通道
    if (!boundChannel) {
        compat::println("監聽失敗: {}", boundChannel.error().message);
        return;
    }
    compat::println("已於 RFCOMM 通道 {} 開始監聽", *boundChannel);

    const auto client = server.Accept(10000U);
    if (!client) {
        compat::println("等待連線逾時或失敗: {}", client.error().message);
        return;
    }
    compat::println("已連線裝置: {} ({})", client->name, client->address);

    if (const auto line = server.ReadLine(); line) {
        compat::println("收到訊息: {}", *line);
        (void)server.WriteLine("ACK");
    }
    server.Disconnect();
}
```

---

## 請參閱 (See Also)
* [`cppui::io` 命名空間](../namespaces/cppui_io.md)
* [`SerialPort` 類別參考](io_serialport.md)
* [`cppui::designer` 視覺化表單設計器](../namespaces/cppui_designer.md)
