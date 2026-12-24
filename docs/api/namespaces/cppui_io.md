# cppui::io 命名空間

- **標頭檔目錄**: `include/ui/io/`
- **聚合標頭檔**: `#include <ui/Io.hpp>`（已同步納入 `#include <ui/CppUI.hpp>`）

---

## 概述

`cppui::io` 命名空間提供 CPPUI 跨平台非視覺硬體通訊元件，封裝作業系統原生的**序列埠 (Serial Port)** 與 **Classic Bluetooth RFCOMM** API，支援同步讀寫、裝置探索，以及自動協調之背景接收執行緒（透過 `Application::Post` 安全派送至 UI 主執行緒，並支援 `core::LifetimeToken` 生命週期防護）。

為維持與表單設計器及 WinForms 使用習慣一致，`SerialPort` 與 `BluetoothPort` 同時於 `cppui::controls` 命名空間提供型別別名 (`cppui::controls::SerialPort`、`cppui::controls::BluetoothPort`)。

---

## 包含類別、介面、結構與列舉

| 型別名稱 | 標頭檔 | 說明 |
| :--- | :--- | :--- |
| [`SerialPort`](../classes/io_serialport.md) | `SerialPort.hpp` | 跨平台非視覺序列埠通訊元件，支援 Pimpl 深常數封裝、同步讀寫與自動 UI 執行緒背景監聽。 |
| [`BluetoothPort`](../classes/io_bluetoothport.md) | `BluetoothPort.hpp` | 跨平台非視覺 Classic Bluetooth RFCOMM 元件，支援 Client 連線、Server 監聽接受與裝置探索。 |
| `ISerialTransport` | `ISerialTransport.hpp` | 序列埠底層原始 I/O 平台抽象介面（提供 `CreateDefaultSerialTransport()` 工廠），支援依賴注入與單元測試 Mock。 |
| `IBluetoothTransport` | `IBluetoothTransport.hpp` | Classic Bluetooth RFCOMM 平台抽象介面（提供 `CreateDefaultBluetoothTransport()` 工廠），支援依賴注入與測試 Mock。 |
| `IoErrorCode` | `IoTypes.hpp` | 結構化錯誤碼列舉（`None`, `InvalidArgument`, `NotOpen`, `AlreadyOpen`, `NotFound`, `AccessDenied`, `Busy`, `Timeout`, `Disconnected`, `ConnectionRefused`, `NotSupported`, `IoFailure`, `Cancelled`）。 |
| `IoError` | `IoTypes.hpp` | 錯誤描述結構，封裝 `code`、`message` 與 `osErrorCode`，並提供靜態 `Make(...)` 工廠方法。 |
| `SerialParity` | `IoTypes.hpp` | 同位檢查模式（`None`, `Odd`, `Even`, `Mark`, `Space`）。 |
| `SerialStopBits` | `IoTypes.hpp` | 停止位元長度（`One`, `OnePointFive`, `Two`）。 |
| `SerialFlowControl` | `IoTypes.hpp` | 流量控制模式（`None`, `HardwareRtsCts`, `SoftwareXonXoff`）。 |
| `SerialConfig` | `IoTypes.hpp` | 序列埠組態結構（`portName`, `baudRate`, `dataBits`, `parity`, `stopBits`, `flowControl`, `readTimeoutMs`, `writeTimeoutMs`, `dtrEnable`, `rtsEnable`, `newLine`）。 |
| `SerialPortInfo` | `IoTypes.hpp` | 已探測序列埠端點中繼資訊（`portName`, `description`, `hardwareId`）。 |
| `BluetoothRole` | `IoTypes.hpp` | Classic Bluetooth RFCOMM 操作角色（`Client`, `Server`）。 |
| `BluetoothDeviceInfo` | `IoTypes.hpp` | 已配對或已探索裝置中繼資訊（`name`, `address`, `isPaired`, `isConnected`, `deviceClass`）。 |
| `BluetoothConfig` | `IoTypes.hpp` | Classic Bluetooth RFCOMM 組態結構（`deviceAddress`, `deviceName`, `channel`, `role`, `readTimeoutMs`, `writeTimeoutMs`, `newLine`）。 |
| `IoUtilities` | `IoTypes.hpp` | 純靜態工具類別：提供 `ErrorCodeToString`、`NormalizeWindowsComPort`、`ValidateSerialConfig`、`ParseBluetoothAddress`、`FormatBluetoothAddress` 以及各列舉之雙向字串轉換。 |

---

## 架構與錯誤處理雙軌制

1. **雙軌錯誤處理**：
   - **契約破壞**（如注入空傳輸指標 `nullptr`、`baudRate == 0`、`dataBits` 超出 `5..8`、無效 MAC 格式、`channel > 30`、空 `newLine` 或空回呼委派）：立即擲出 `std::invalid_argument`（Fail-Fast）。
   - **執行期 I/O 失敗**（如裝置不存在、權限不足、逾時、斷線、連線遭拒）：回傳 `compat::expected<T, IoError>`，避免以例外處理可預期之硬體通訊錯誤。
2. **跨平台原生後端**：
   - **Windows**：Win32 COM API（序列埠，`COM10+` 自動補齊 `\\.\` 前綴）與 Winsock `AF_BTH`（Classic Bluetooth RFCOMM）。
   - **Linux / WSL / Raspberry Pi**：POSIX `termios`（序列埠，支援虛擬 PTY 測試）與 BlueZ `AF_BLUETOOTH` RFCOMM Socket（支援實際裝置配對探索與連線）。
3. **依賴注入與無硬體測試**：
   - 透過建構子傳入 `std::unique_ptr<ISerialTransport>` 或 `std::unique_ptr<IBluetoothTransport>`，即可在無實體裝置環境下完整測試同步讀寫、非同步派送與所有錯誤分支。

---

## 典型使用範例

### 1. 序列埠非同步監聽
```cpp
#include <ui/Io.hpp>
#include <compat/Compat.hpp>
#include <string>

void StartSerialMonitor() {
    auto port = std::make_shared<cppui::io::SerialPort>("COM3", 115200U);
    port->OnDataReceived([](const std::vector<std::uint8_t>& bytes) {
        std::string text(bytes.begin(), bytes.end());
        compat::println("收到序列埠資料: {}", text);
    });
    port->OnErrorReceived([](const cppui::io::IoError& err) {
        compat::println("序列埠錯誤 [{}]: {}",
            cppui::io::IoUtilities::ErrorCodeToString(err.code), err.message);
    });

    if (const auto res = port->Open(); !res) {
        compat::println("開啟失敗: {}", res.error().message);
        return;
    }
    (void)port->WriteLine("PING");
}
```

### 2. Classic Bluetooth RFCOMM Client / Server
```cpp
#include <ui/Io.hpp>
#include <compat/Compat.hpp>

void ConnectBluetoothDevice(compat::string_view macAddress) {
    cppui::io::BluetoothPort bt(macAddress, 1U);
    if (const auto res = bt.Connect(); !res) {
        compat::println("藍牙連線失敗: {}", res.error().message);
        return;
    }
    (void)bt.WriteLine("HELLO");
    if (const auto reply = bt.ReadLine(); reply) {
        compat::println("遠端回覆: {}", *reply);
    }
    bt.Disconnect();
}
```

---

## 請參閱 (See Also)
* [`SerialPort` 類別參考](../classes/io_serialport.md)
* [`BluetoothPort` 類別參考](../classes/io_bluetoothport.md)
* [`cppui::designer` 視覺化表單設計器](cppui_designer.md)
