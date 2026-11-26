# DisplayList 類別 (cppui::rendering::DisplayList)

二進位繪圖命令串流容器，封裝平坦記憶體池，提供高速二進位指令序列化與遍歷重播。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::rendering`](../namespaces/cppui_rendering.md)
* **標頭檔**：`#include <ui/rendering/DisplayList.hpp>`
* **模組**：`CPPUI Rendering`
* **相容性**：`C++14`, `C++17`, `C++20`, `C++23`

---

## 語法 (Syntax)

```cpp
namespace cppui {
namespace rendering {

enum class DisplayListState : std::uint8_t { Idle = 0, Recording = 1, Sealed = 2 };

class DisplayList {
public:
    explicit DisplayList(std::size_t initialCapacity = LinearArena::DEFAULT_CAPACITY);
    ~DisplayList() = default;

    DisplayList(const DisplayList&) = delete;
    auto operator=(const DisplayList&) -> DisplayList& = delete;

    DisplayList(DisplayList&& other) noexcept;
    auto operator=(DisplayList&& other) noexcept -> DisplayList&;

    auto BeginRecord() -> void;
    auto EndRecord() noexcept -> void;
    auto Seal() noexcept -> void;
    COMPAT_NODISCARD auto GetState() const noexcept -> DisplayListState;
    COMPAT_NODISCARD auto IsSealed() const noexcept -> bool;

    template <typename PayloadType>
    auto AllocateOpWithData(DrawOpType type, std::size_t extraBytes, std::uint16_t flags = 0)
        -> std::pair<PayloadType*, std::uint8_t*>;

    template <typename PayloadType>
    auto PushOp(DrawOpType type, const PayloadType& payload, std::uint16_t flags = 0) -> void;

    auto PushHeaderOnly(DrawOpType type, std::uint16_t flags = 0) -> void;

    template <typename Visitor>
    auto ForEach(Visitor&& visitor) const -> void;

    auto Clear() noexcept -> void;
    auto Reset() noexcept -> void;

    COMPAT_NODISCARD auto GetOpCount() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto GetTotalBytes() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto IsEmpty() const noexcept -> bool;
    COMPAT_NODISCARD auto GetScratchPoints() noexcept -> std::vector<core::Point>&;
};

class DisplayListDoubleBuffer final {
public:
    explicit DisplayListDoubleBuffer(std::size_t initialCapacity = LinearArena::DEFAULT_CAPACITY);
    auto BeginWrite() -> DisplayList&;
    auto EndWriteAndSwap() noexcept -> const DisplayList&;
    COMPAT_NODISCARD auto GetWriteBuffer() noexcept -> DisplayList&;
    COMPAT_NODISCARD auto GetReadBuffer() const noexcept -> const DisplayList&;
};

} // namespace rendering
} // namespace cppui
```

---

## 簡介 (Description)

`DisplayList` 類似 Vulkan Command Buffer 與 Skia `SkPicture`，將一幀的所有繪圖操作打包於分頁線性池 ([`LinearArena`](rendering_lineararena.md)) 中，並透過 `DisplayListDoubleBuffer` 支援 UI 錄製端與渲染重播端之無鎖雙緩衝交換。

### 核心特性
* **明確狀態機保護**：`Idle -> Recording -> Sealed -> Idle`，在 `Sealed` 狀態寫入會立即擲出 `std::logic_error` 防止跨幀髒寫。
* **就地變長序列化 (`AllocateOpWithData`)**：文字與路徑頂點直接寫入 Arena 尾端，徹底消除中繼 `std::vector` Heap 配置。
* **雙緩衝無鎖切換 (`DisplayListDoubleBuffer`)**：預配兩組 `DisplayList`，每幀透過 `EndWriteAndSwap()` 以原子索引切換所有權。

---

## 方法說明 (Methods)

### `PushOp<PayloadType>(type, payload, flags)`
將帶有資料結構的繪圖操作寫入命令串流。
```cpp
template <typename PayloadType>
void PushOp(DrawOpType type, const PayloadType& payload, uint16_t flags = 0);
```
* **參數**：
  * `type`：[`DrawOpType`](rendering_drawop.md#drawoptype-列舉) 操作列舉。
  * `payload`：指令專屬負載結構體（如 `DrawRectOp`）。
  * `flags`：保留旗標（預設 `0`）。

### `PushHeaderOnly(type, flags)`
寫入僅有標頭的操作（例如 `PopClip`、`PopOpacity`），總字節長度僅為 8 字節。

### `ForEach(visitor)`
高效率遍歷串流中的所有繪圖操作。
```cpp
template <typename Visitor>
void ForEach(Visitor&& visitor) const;
```
* **Visitor 簽章**：`void(const DrawOpHeader& header, const void* payload)`
* **備註**：直接透過記憶體指標連續位移進行無虛擬函式、無鎖定的高速解包。

### `Clear()`
```cpp
void Clear() noexcept;
```
$O(1)$ 清空命令清單，保留已分配記憶體供下一幀重用。

---

## 範例程式碼 (Example)

```cpp
#include "compat/Compat.hpp"
#include "ui/rendering/DisplayList.hpp"

void InspectDisplayList(const cppui::rendering::DisplayList& dl) {
    using namespace cppui::rendering;

    compat::println("DisplayList 包含 {} 個操作，總佔用 {} 字節", 
        dl.GetOpCount(), dl.GetTotalBytes());

    // 遍歷指令
    dl.ForEach([](const DrawOpHeader& header, const void* payload) {
        if (header.type == DrawOpType::DrawRectangle) {
            const auto* op = static_cast<const DrawRectOp*>(payload);
            compat::println("發現矩形繪製指令: 色彩 A={}", op->color.a);
        }
    });
}
```

---

## 請參閱 (See Also)
* [`DrawingContext` 錄製類別](rendering_drawingcontext.md)
* [`LinearArena` 記憶體池](rendering_lineararena.md)
* [`DisplayListRenderer` 重播器](rendering_displaylistrenderer.md)
