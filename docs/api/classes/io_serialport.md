# SerialPort 類別 (cppui::io::SerialPort)

跨平台非視覺序列埠通訊元件（對標 WinForms `SerialPort`），支援同步 `Read`/`Write`/`ReadLine`/`WriteLine`、可用序列埠列舉，以及自動協調之背景監聽執行緒（透過 `Application::Post` 安全派送至 UI 主執行緒）。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::io`](../namespaces/cppui_io.md)（於 `cppui::controls` 匯出別名 `cppui::controls::SerialPort`）
* **標頭檔**：`#include <ui/io/SerialPort.hpp>`（或 `#include <ui/Io.hpp>`）
* **封裝模式**：現代 Pimpl（`compat::propagate_const<std::unique_ptr<Impl>>` 深常數性防火牆，不可拷貝、可移動）
* **原生後端**：Windows Win32 COM API / Linux POSIX `termios`
* **相容性**：`C++20`, `C++23`

---

## 語法 (Syntax)

```cpp
namespace cppui {
namespace io {

class SerialPort {
public:
    using DataReceivedHandler      = std::function<void(const std::vector<std::uint8_t>&)>;
    using ErrorReceivedHandler     = std::function<void(const IoError&)>;
    using ConnectionChangedHandler = std::function<void(bool)>;

    SerialPort();
    explicit SerialPort(compat::string_view portName, std::uint32_t baudRate = 115200U);
    explicit SerialPort(std::unique_ptr<ISerialTransport> transport);
    ~SerialPort();

    SerialPort(const SerialPort&) = delete;
    auto operator=(const SerialPort&) -> SerialPort& = delete;
    SerialPort(SerialPort&& other) noexcept;
    auto operator=(SerialPort&& other) noexcept -> SerialPort&;

    // 組態屬性
    COMPAT_NODISCARD auto GetPortName() const noexcept -> compat::string_view;
    auto SetPortName(compat::string_view portName) -> void;

    COMPAT_NODISCARD auto GetBaudRate() const noexcept -> std::uint32_t;
    auto SetBaudRate(std::uint32_t baudRate) -> void;

    COMPAT_NODISCARD auto GetDataBits() const noexcept -> std::uint8_t;
    auto SetDataBits(std::uint8_t dataBits) -> void;

    COMPAT_NODISCARD auto GetParity() const noexcept -> SerialParity;
    auto SetParity(SerialParity parity) noexcept -> void;

    COMPAT_NODISCARD auto GetStopBits() const noexcept -> SerialStopBits;
    auto SetStopBits(SerialStopBits stopBits) noexcept -> void;

    COMPAT_NODISCARD auto GetFlowControl() const noexcept -> SerialFlowControl;
    auto SetFlowControl(SerialFlowControl flowControl) noexcept -> void;

    COMPAT_NODISCARD auto GetReadTimeoutMs() const noexcept -> std::uint32_t;
    auto SetReadTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    COMPAT_NODISCARD auto GetWriteTimeoutMs() const noexcept -> std::uint32_t;
    auto SetWriteTimeoutMs(std::uint32_t timeoutMs) noexcept -> void;

    COMPAT_NODISCARD auto GetDtrEnable() const noexcept -> bool;
    auto SetDtrEnable(bool enabled) -> void;

    COMPAT_NODISCARD auto GetRtsEnable() const noexcept -> bool;
    auto SetRtsEnable(bool enabled) -> void;

    COMPAT_NODISCARD auto GetNewLine() const noexcept -> compat::string_view;
    auto SetNewLine(compat::string_view newLine) -> void;

    // 操作介面
    auto Open() -> compat::expected<void, IoError>;
    auto Close() -> void;
    COMPAT_NODISCARD auto IsOpen() const noexcept -> bool;

    auto Write(compat::span<const std::uint8_t> data) -> compat::expected<std::size_t, IoError>;
    auto Write(compat::string_view text) -> compat::expected<std::size_t, IoError>;
    auto WriteLine(compat::string_view line) -> compat::expected<std::size_t, IoError>;

    auto Read(compat::span<std::uint8_t> buffer) -> compat::expected<std::size_t, IoError>;
    auto ReadLine(std::size_t maxBytes = 4096U) -> compat::expected<std::string, IoError>;

    auto Flush() -> compat::expected<void, IoError>;
    auto DiscardBuffers() -> compat::expected<void, IoError>;

    auto StartListening() -> compat::expected<void, IoError>;
    auto StopListening() -> void;
    COMPAT_NODISCARD auto IsListening() const noexcept -> bool;

    COMPAT_NODISCARD static auto ListAvailablePorts() -> std::vector<SerialPortInfo>;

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
| `PortName` | `""` | 系統序列埠名稱（如 Windows `"COM3"`、Linux `"/dev/ttyUSB0"`）。Windows 下 `COM10` 以上由 `IoUtilities::NormalizeWindowsComPort` 自動補齊 `\\.\`。 |
| `BaudRate` | `115200U` | 必須大於 `0`，否則擲出 `std::invalid_argument`。 |
| `DataBits` | `8U` | 必須為 `5`、`6`、`7` 或 `8`，否則擲出 `std::invalid_argument`。 |
| `Parity` | `SerialParity::None` | `None`、`Odd`、`Even`、`Mark`、`Space`。 |
| `StopBits` | `SerialStopBits::One` | `One`、`OnePointFive`、`Two`。 |
| `FlowControl` | `SerialFlowControl::None` | `None`、`HardwareRtsCts`、`SoftwareXonXoff`。 |
| `ReadTimeoutMs` / `WriteTimeoutMs` | `500U` | 讀寫逾時毫秒數。 |
| `DtrEnable` / `RtsEnable` | `false` | 控制線訊號狀態；序列埠開啟時修改會立即套用至底層驅動。 |
| `NewLine` | `"\n"` | 供 `WriteLine`/`ReadLine` 使用之換行分隔字串；空字串將擲出 `std::invalid_argument`。 |

---

## 操作與事件派送說明

* **`Open()` / `Close()`**：開啟時若先前已註冊資料接收回呼，將自動呼叫 `StartListening()` 啟動背景接收執行緒；解構子或 `Close()` 會安全停止並 join 背景執行緒後關閉控制代碼。
* **`Write(...)` / `Read(...)`**：連續記憶體緩衝區採用 `compat::span`，唯讀字串採用 `compat::string_view`；失敗或逾時回傳 `compat::expected<std::size_t, IoError>`。
* **`WriteLine(...)` / `ReadLine(maxBytes)`**：自動附加或去除設定之 `NewLine` 分隔字串，`ReadLine` 預設累積上限為 `4096U` 位元組。
* **`ListAvailablePorts()`**：靜態列舉目前作業系統可見的序列埠資訊清單 (`SerialPortInfo`)。
* **UI 執行緒事件派送**：`OnDataReceived`、`OnErrorReceived` 與 `OnConnectionChanged` 皆透過 `Application::Post` 派送至 UI 主執行緒，傳入空委派會擲出 `std::invalid_argument`；搭配 `core::LifetimeToken` 多載可在訂閱者銷毀後自動略過回呼，避免懸空存取。

---

## 範例程式碼 (Example)

```cpp
#include <ui/io/SerialPort.hpp>
#include <compat/Compat.hpp>
#include <vector>

void RunSerialEcho() {
    const auto ports = cppui::io::SerialPort::ListAvailablePorts();
    for (const auto& info : ports) {
        compat::println("偵測序列埠: {} ({})", info.portName, info.description);
    }

    cppui::io::SerialPort serial("/dev/ttyUSB0", 9600U);
    serial.SetParity(cppui::io::SerialParity::None);
    serial.SetNewLine("\r\n");

    if (const auto ok = serial.Open(); !ok) {
        compat::println("開啟失敗: {}", ok.error().message);
        return;
    }

    (void)serial.WriteLine("AT");
    if (const auto line = serial.ReadLine(); line) {
        compat::println("回應: {}", *line);
    }
    serial.Close();
}
```

---

## 請參閱 (See Also)
* [`cppui::io` 命名空間](../namespaces/cppui_io.md)
* [`BluetoothPort` 類別參考](io_bluetoothport.md)
* [`cppui::designer` 視覺化表單設計器](../namespaces/cppui_designer.md)
