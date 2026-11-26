# LinearArena 類別 (cppui::rendering::LinearArena)

高效**分頁鏈結線性記憶體池 (Page-Chained LinearArena)**，保證嚴格對齊、$O(1)$ Bump-Pointer 分配、擴容指標穩定性、零開銷幀末重設與 AddressSanitizer 記憶體毒化防呆。

---

## 元資料 (Metadata)

* **命名空間**：[`cppui::rendering`](../namespaces/cppui_rendering.md)
* **標頭檔**：`#include <ui/rendering/LinearArena.hpp>`
* **模組**：`CPPUI Rendering`
* **相容性**：`C++14`, `C++17`, `C++20`, `C++23`

---

## 語法 (Syntax)

```cpp
namespace cppui {
namespace rendering {

class LinearArena {
public:
    static constexpr std::size_t DEFAULT_CAPACITY = 256 * 1024; // 預設單頁 256 KB

    explicit LinearArena(std::size_t initialCapacity = DEFAULT_CAPACITY);
    ~LinearArena() noexcept;

    LinearArena(const LinearArena&) = delete;
    auto operator=(const LinearArena&) -> LinearArena& = delete;

    LinearArena(LinearArena&& other) noexcept;
    auto operator=(LinearArena&& other) noexcept -> LinearArena&;

    static constexpr auto IsAsanPoisoningEnabled() noexcept -> bool;

    auto Allocate(std::size_t bytes, std::size_t alignment = 8) -> void*;

    template <typename T>
    auto Allocate(std::size_t count = 1) -> T*;

    auto Reset() noexcept -> void;

    COMPAT_NODISCARD auto GetUsedBytes() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto GetCapacity() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto GetPageCount() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto GetActivePageCount() const noexcept -> std::size_t;
    COMPAT_NODISCARD auto GetPageSpan(std::size_t pageIndex) const noexcept -> compat::span<const std::uint8_t>;
};

} // namespace rendering
} // namespace cppui
```

---

## 簡介 (Description)

在每秒 60~120 幀的現代 UI 渲染中，`LinearArena` 透過預先配置連續記憶體分頁 (`ArenaPage`) 將單幀指令與暫存分配簡化為 $O(1)$ 指標對齊遞增：
* **擴容指標穩定性**：超出當前分頁時自動鏈結新分頁而非搬移既有記憶體，保證 `ArenaSpan` 與 `AllocateString` 指標在整個影格期間保持有效。
* **ASan 毒化防護**：在啟用 AddressSanitizer 建置時，每次 `Reset()` 會對重置的分頁呼叫 `ASAN_POISON_MEMORY_REGION`，並於 `Allocate()` 時精確解除所請求區塊毒化（解構前全數解除毒化），在測試期立即抓出跨幀懸空讀取/寫入。

---

## 常數與屬性 (Constants & Properties)

| 識別名稱 | 型別 | 數值 | 說明 |
| :--- | :--- | :--- | :--- |
| `DEFAULT_CAPACITY` | `size_t` | `262,144` (256 KB) | 預設初始容量，足以容納數千個繪圖圖元。 |

---

## 方法說明 (Methods)

### `Allocate(bytes, alignment)`
在連續記憶體池中分配指定的位元組數，保證硬體位址符合 `alignment` 對齊要求。
```cpp
void* Allocate(size_t bytes, size_t alignment = 8);
```
* **參數**：
  * `bytes`：欲分配的位元組數量。
  * `alignment`：對齊字節數（預設為 8 字節）。
* **傳回值**：指向分配記憶體區塊起始處的指標。
* **備註**：若分配超出當前容量，將自動擴充平坦緩衝區以容納資料（使用 `COMPAT_UNLIKELY` 進行微架構分支預測）。

### `Allocate<T>(count)`
型別化分配樣板輔助函式。自動依據 `sizeof(T)` 與 `alignof(T)` 計算長度與對齊。

### `Reset()`
```cpp
void Reset() noexcept;
```
將內部偏移量 `m_offset` 歸零。$O(1)$ 極速完成，不釋放實體記憶體。

### `GetUsedBytes()` / `GetCapacity()` / `GetData()`
* `GetUsedBytes()`：取得當前已使用的位元組數。
* `GetCapacity()`：取得當前平坦記憶體池的總物理容量。
* `GetData()`：取得平坦緩衝區的起始記憶體指標。

---

## 範例程式碼 (Example)

```cpp
#include "compat/Compat.hpp"
#include "ui/rendering/LinearArena.hpp"

struct Particle {
    float x, y;
    float vx, vy;
};

void ExampleArena() {
    using namespace cppui::rendering;

    LinearArena arena(1024 * 1024); // 預先配置 1 MB

    // 高速連續分配 1000 個粒子
    Particle* particles = arena.Allocate<Particle>(1000);
    for (int i = 0; i < 1000; ++i) {
        particles[i] = { 0.0f, 0.0f, 1.0f, 1.0f };
    }

    compat::println("已使用記憶體: {} 字節", arena.GetUsedBytes());

    // 幀末 O(1) 歸零
    arena.Reset();
    compat::println("重設後已使用: {} 字節", arena.GetUsedBytes());
}
```

---

## 請參閱 (See Also)
* [`DisplayList` 命令串流](rendering_displaylist.md)
* [DisplayList 二進位錄製深度解析](../guides/display_list_recording.md)
