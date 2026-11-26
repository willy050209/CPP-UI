// filepath: include/ui/pal/RawInputEvent.hpp
/**
 * @file RawInputEvent.hpp
 * @brief Defines platform raw input event structures, modifier bitmasks, and factory helpers.
 *        定義平台原始輸入事件結構、修飾鍵位元遮罩與工廠輔助函式。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/input/Key.hpp"

namespace cppui {
namespace pal {

// Defensively undefine macros polluted by third-party X11 / Win32 C headers
// 防禦性清除 X11 / Win32 等第三方 C API 標頭可能帶來的巨集污染
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif
#ifdef Bool
#undef Bool
#endif
#ifdef Success
#undef Success
#endif

// Raw input event type enumeration / 原始事件類型列舉
enum class RawEventType : std::uint16_t {
    None = 0,
    // Mouse events / 滑鼠事件
    MouseMove,
    MouseDown,
    MouseUp,
    MouseWheel,
    MouseEnter,
    MouseLeave,
    // Keyboard and IME events / 鍵盤與輸入法事件
    KeyDown,
    KeyUp,
    TextInput,
    ImeComposition,
    ImeEndComposition,
    // Window lifecycle events / 視窗生命週期事件
    WindowResize,
    WindowMove,
    WindowClose,
    WindowFocusGained,
    WindowFocusLost,
    DpiChanged
};

// Mouse button enumeration / 滑鼠按鍵列舉
enum class RawMouseButton : std::uint8_t {
    None = 0,
    Left = 1,
    Right = 2,
    Middle = 3,
    XButton1 = 4,
    XButton2 = 5
};

// Keyboard modifier flags / 鍵盤修飾鍵旗標
enum class KeyModifiers : std::uint8_t {
    None     = 0,
    Control  = 1 << 0,
    Shift    = 1 << 1,
    Alt      = 1 << 2,
    Meta     = 1 << 3, // Windows key / Command key / Windows 鍵 / Command 鍵
    CapsLock = 1 << 4
};

/// <summary>
/// Bitwise OR operator combining two keyboard modifier flag sets.
/// 按位或運算子：組合兩個鍵盤修飾鍵旗標。
/// </summary>
/// <param name="a">First modifier flag set. / 修飾鍵 A。</param>
/// <param name="b">Second modifier flag set. / 修飾鍵 B。</param>
/// <returns>Combined modifier flags. / 組合後之修飾鍵旗標。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator|(KeyModifiers a, KeyModifiers b) noexcept -> KeyModifiers {
    return static_cast<KeyModifiers>(static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b));
}

/// <summary>
/// Bitwise AND operator intersecting two keyboard modifier flag sets.
/// 按位與運算子：檢驗鍵盤修飾鍵旗標交集。
/// </summary>
/// <param name="a">First modifier flag set. / 修飾鍵 A。</param>
/// <param name="b">Second modifier flag set. / 修飾鍵 B。</param>
/// <returns>Intersected modifier flags. / 交集修飾鍵旗標。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator&(KeyModifiers a, KeyModifiers b) noexcept -> KeyModifiers {
    return static_cast<KeyModifiers>(static_cast<std::uint8_t>(a) & static_cast<std::uint8_t>(b));
}

/// <summary>
/// Checks whether a modifier flag set contains all bits of the target modifier.
/// 檢驗修飾鍵集合是否包含特定目標修飾鍵。
/// </summary>
/// <param name="mods">Modifier flag set to inspect. / 修飾鍵集合。</param>
/// <param name="target">Target modifier flags to test. / 目標待檢測修飾鍵。</param>
/// <returns>True if target is present, otherwise false. / 若包含傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto HasModifier(KeyModifiers mods, KeyModifiers target) noexcept -> bool {
    return (mods & target) == target;
}

/// <summary>
/// Raw mouse event payload data.
/// 原始滑鼠事件資料。
/// </summary>
struct RawMouseEventData {
    // Client-area layout coordinates (aligned with Visual layout space) / 相對於視窗客戶區的排版座標
    core::Point    position;
    // Client-area physical pixel coordinates / 相對於視窗客戶區的物理像素座標
    core::Point    physicalPosition;
    // Client-area logical coordinates (DIP: Device Independent Pixels) / 相對於視窗客戶區的邏輯座標
    core::Point    logicalPosition;
    // Triggered mouse button / 觸發之滑鼠按鍵
    RawMouseButton button = RawMouseButton::None;
    // Horizontal wheel scroll delta / 滾輪水平滾動量
    std::int32_t   wheelDeltaX = 0;
    // Vertical wheel scroll delta / 滾輪垂直滾動量
    std::int32_t   wheelDeltaY = 0;
    // Click count (1 = single click, 2 = double click) / 點擊次數 (單擊 1、雙擊 2)
    std::int32_t   clickCount = 1;

    /// <summary>
    /// Default constructs raw mouse event data.
    /// 預設建構原始滑鼠事件資料。
    /// </summary>
    RawMouseEventData() noexcept = default;

    /// <summary>
    /// Constructs raw mouse event data with explicit coordinates and button state.
    /// 以指定座標與按鍵狀態建構原始滑鼠事件資料。
    /// </summary>
    /// <param name="pos">Client layout position. / 客戶區排版座標。</param>
    /// <param name="phys">Physical pixel position. / 物理像素座標。</param>
    /// <param name="logi">Logical DIP position. / 邏輯 DIP 座標。</param>
    /// <param name="btn">Mouse button. / 滑鼠按鍵。</param>
    /// <param name="wdx">Horizontal wheel delta. / 水平滾輪增量。</param>
    /// <param name="wdy">Vertical wheel delta. / 垂直滾輪增量。</param>
    /// <param name="clicks">Click count. / 點擊次數。</param>
    RawMouseEventData(
        core::Point pos,
        core::Point phys,
        core::Point logi,
        RawMouseButton btn = RawMouseButton::None,
        std::int32_t wdx = 0,
        std::int32_t wdy = 0,
        std::int32_t clicks = 1
    ) noexcept
        : position(pos)
        , physicalPosition(phys)
        , logicalPosition(logi)
        , button(btn)
        , wheelDeltaX(wdx)
        , wheelDeltaY(wdy)
        , clickCount(clicks) {}
};

/// <summary>
/// Raw keyboard event payload data.
/// 原始鍵盤事件資料。
/// </summary>
struct RawKeyEventData {
    // Virtual key code (VK_*) / 虛擬鍵碼
    std::uint32_t virtualKey = 0;
    // Platform hardware scan code / 平台掃描碼
    std::uint32_t scanCode   = 0;
    // Whether this key event is an auto-repeat / 是否為按住不放之重複按鍵
    bool          isRepeat   = false;

    /// <summary>
    /// Default constructs raw keyboard event data.
    /// 預設建構原始鍵盤事件資料。
    /// </summary>
    RawKeyEventData() noexcept = default;

    /// <summary>
    /// Constructs raw keyboard event data with virtual key, scan code, and repeat flag.
    /// 以虛擬鍵碼、掃描碼與重複旗標建構原始鍵盤事件資料。
    /// </summary>
    /// <param name="vk">Virtual key code. / 虛擬鍵碼。</param>
    /// <param name="sc">Platform scan code. / 平台掃描碼。</param>
    /// <param name="repeat">Auto-repeat state. / 是否為重複按鍵。</param>
    RawKeyEventData(std::uint32_t vk, std::uint32_t sc, bool repeat = false) noexcept
        : virtualKey(vk), scanCode(sc), isRepeat(repeat) {}
};

/// <summary>
/// Raw text input payload data containing a Unicode codepoint.
/// 原始文字輸入事件資料 (UTF-32 codepoint 或 UTF-8 字元)。
/// </summary>
struct RawTextInputData {
    // Unicode codepoint / Unicode 碼位
    std::uint32_t codepoint = 0;

    /// <summary>
    /// Default constructs raw text input data.
    /// 預設建構原始文字輸入資料。
    /// </summary>
    RawTextInputData() noexcept = default;

    /// <summary>
    /// Constructs raw text input data with a codepoint.
    /// 以指定碼位建構原始文字輸入資料。
    /// </summary>
    /// <param name="cp">Unicode codepoint. / Unicode 碼位。</param>
    explicit RawTextInputData(std::uint32_t cp) noexcept : codepoint(cp) {}
};

/// <summary>
/// Raw IME composition or commit payload data.
/// 原始 IME 輸入法組字/定稿事件資料。
/// </summary>
struct RawImeData {
    // UTF-8 composition or committed text buffer / UTF-8 組字或定稿字串緩衝區
    char         text[128] = {};
    // Character offset of the caret within the composition string / 組字串內之游標字元偏移
    std::int32_t cursorPosition = 0;
    // True for final committed text, false for ongoing composition / true 代表定稿確認，false 代表組字中
    bool         isResult = false;

    /// <summary>
    /// Default constructs raw IME data.
    /// 預設建構原始 IME 資料。
    /// </summary>
    RawImeData() noexcept = default;

    /// <summary>
    /// Constructs raw IME data from a null-terminated UTF-8 string, cursor position, and result flag.
    /// 以 UTF-8 字串、游標位置與定稿旗標建構原始 IME 資料。
    /// </summary>
    /// <param name="txt">Null-terminated UTF-8 string (may be null). / 以空字元結尾之 UTF-8 字串（可為空指標）。</param>
    /// <param name="cursorPos">Cursor character offset. / 游標字元偏移。</param>
    /// <param name="result">True if committed result, false if composing. / 是否為定稿確認。</param>
    /// <summary>Constructs IME event data safely from a string view. / 從字串視圖安全建構組字事件資料。</summary>
    /// <param name="txt">IME text view. / 組字文字視圖。</param>
    /// <param name="cursorPos">Caret position within text. / 游標位置。</param>
    /// <param name="result">Whether string is committed result. / 是否為最終送出字串。</param>
    explicit RawImeData(const compat::string_view txt, const std::int32_t cursorPos, const bool result) noexcept
        : text{}, cursorPosition(cursorPos), isResult(result) {
        const std::size_t copyLen = txt.size() < (sizeof(text) - 1) ? txt.size() : (sizeof(text) - 1);
        for (std::size_t i = 0; i < copyLen; ++i) {
            text[i] = txt[i];
        }
        text[copyLen] = '\0';
    }
};

/// <summary>
/// Raw window geometry and DPI change payload data.
/// 原始視窗幾何與 DPI 變更事件資料。
/// </summary>
struct RawWindowEventData {
    // Client-area width in physical pixels / 客戶區物理像素寬度
    std::uint32_t width    = 0;
    // Client-area height in physical pixels / 客戶區物理像素高度
    std::uint32_t height   = 0;
    // DPI scale factor (e.g., 1.0, 1.25, 1.5, 2.0) / DPI 縮放係數
    float         dpiScale = 1.0f;

    /// <summary>
    /// Default constructs raw window event data.
    /// 預設建構原始視窗事件資料。
    /// </summary>
    RawWindowEventData() noexcept = default;

    /// <summary>
    /// Constructs raw window event data with width, height, and DPI scale.
    /// 以寬度、高度與 DPI 縮放係數建構原始視窗事件資料。
    /// </summary>
    /// <param name="w">Client width in pixels. / 客戶區寬度。</param>
    /// <param name="h">Client height in pixels. / 客戶區高度。</param>
    /// <param name="dpi">DPI scale factor. / DPI 縮放比例。</param>
    RawWindowEventData(std::uint32_t w, std::uint32_t h, float dpi = 1.0f) noexcept
        : width(w), height(h), dpiScale(dpi) {}
};

/// <summary>
/// Unified platform-native raw input event structure.
/// 平台原生輸入事件統一結構。
/// </summary>
struct RawInputEvent {
    // Event discriminator / 事件類型識別
    RawEventType  type = RawEventType::None;
    // Event timestamp in milliseconds / 事件時間戳 (毫秒)
    std::uint64_t timestampMs = 0;
    // Active keyboard modifier flags / 鍵盤修飾鍵狀態
    KeyModifiers  modifiers = KeyModifiers::None;

    // Discriminated union holding event-specific payload / 儲存各類事件專屬內容之聯合體
    union {
        RawMouseEventData  mouse;
        RawKeyEventData    key;
        RawTextInputData   text;
        RawImeData         ime;
        RawWindowEventData window;
    };

    /// <summary>
    /// Default constructs an empty raw input event.
    /// 預設建構空的原始輸入事件。
    /// </summary>
    RawInputEvent() noexcept : type(RawEventType::None), timestampMs(0), modifiers(KeyModifiers::None) {
        window = {};
    }

    /// <summary>
    /// Creates a mouse move event with client, physical, and logical coordinates.
    /// 建立滑鼠移動事件 (包含客戶區排版、物理像素與邏輯像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="logicalPos">Logical DIP position. / 邏輯 DIP 座標點。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseMove(
        core::Point clientPos,
        core::Point physicalPos,
        core::Point logicalPos,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::MouseMove;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.mouse = { clientPos, physicalPos, logicalPos, RawMouseButton::None, 0, 0, 0 };
        return e;
    }

    /// <summary>
    /// Creates a mouse move event with client and physical coordinates.
    /// 建立滑鼠移動事件 (包含客戶區排版與物理像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseMove(
        core::Point clientPos,
        core::Point physicalPos,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseMove(clientPos, physicalPos, clientPos, mods, ts);
    }

    /// <summary>
    /// Creates a mouse move event from a single coordinate point.
    /// 建立單一座標之滑鼠移動事件。
    /// </summary>
    /// <param name="pos">Coordinate point. / 座標點。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseMove(
        core::Point pos,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseMove(pos, pos, pos, mods, ts);
    }

    /// <summary>
    /// Creates a mouse button press event with client, physical, and logical coordinates.
    /// 建立滑鼠按下事件 (包含客戶區排版、物理像素與邏輯像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="logicalPos">Logical DIP position. / 邏輯 DIP 座標點。</param>
    /// <param name="btn">Triggered mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="clicks">Click count (1 = single, 2 = double). / 點擊次數 (1 代表單擊，2 代表雙擊)。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseDown(
        core::Point clientPos,
        core::Point physicalPos,
        core::Point logicalPos,
        RawMouseButton btn,
        std::int32_t clicks,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::MouseDown;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.mouse = { clientPos, physicalPos, logicalPos, btn, 0, 0, clicks };
        return e;
    }

    /// <summary>
    /// Creates a mouse button press event with client and physical coordinates.
    /// 建立滑鼠按下事件 (包含客戶區排版與物理像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="btn">Triggered mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="clicks">Click count (1 = single, 2 = double). / 點擊次數 (1 代表單擊，2 代表雙擊)。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseDown(
        core::Point clientPos,
        core::Point physicalPos,
        RawMouseButton btn,
        std::int32_t clicks,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseDown(clientPos, physicalPos, clientPos, btn, clicks, mods, ts);
    }

    /// <summary>
    /// Creates a mouse button press event from a single coordinate point.
    /// 建立單一座標之滑鼠按下事件。
    /// </summary>
    /// <param name="pos">Coordinate point. / 座標點。</param>
    /// <param name="btn">Triggered mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="clicks">Click count (1 = single, 2 = double). / 點擊次數 (1 代表單擊，2 代表雙擊)。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseDown(
        core::Point pos,
        RawMouseButton btn,
        std::int32_t clicks,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseDown(pos, pos, pos, btn, clicks, mods, ts);
    }

    /// <summary>
    /// Creates a mouse button release event with client, physical, and logical coordinates.
    /// 建立滑鼠釋放事件 (包含客戶區排版、物理像素與邏輯像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="logicalPos">Logical DIP position. / 邏輯 DIP 座標點。</param>
    /// <param name="btn">Released mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseUp(
        core::Point clientPos,
        core::Point physicalPos,
        core::Point logicalPos,
        RawMouseButton btn,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::MouseUp;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.mouse = { clientPos, physicalPos, logicalPos, btn, 0, 0, 0 };
        return e;
    }

    /// <summary>
    /// Creates a mouse button release event with client and physical coordinates.
    /// 建立滑鼠釋放事件 (包含客戶區排版與物理像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="btn">Released mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseUp(
        core::Point clientPos,
        core::Point physicalPos,
        RawMouseButton btn,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseUp(clientPos, physicalPos, clientPos, btn, mods, ts);
    }

    /// <summary>
    /// Creates a mouse button release event from a single coordinate point.
    /// 建立單一座標之滑鼠釋放事件。
    /// </summary>
    /// <param name="pos">Coordinate point. / 座標點。</param>
    /// <param name="btn">Released mouse button. / 觸發之滑鼠按鍵。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseUp(
        core::Point pos,
        RawMouseButton btn,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseUp(pos, pos, pos, btn, mods, ts);
    }

    /// <summary>
    /// Creates a mouse wheel scroll event with client, physical, and logical coordinates.
    /// 建立滑鼠滾輪事件 (包含客戶區排版、物理像素與邏輯像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="logicalPos">Logical DIP position. / 邏輯 DIP 座標點。</param>
    /// <param name="deltaY">Vertical scroll delta. / 縱向滾動量。</param>
    /// <param name="deltaX">Horizontal scroll delta. / 橫向滾動量。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseWheel(
        core::Point clientPos,
        core::Point physicalPos,
        core::Point logicalPos,
        std::int32_t deltaY,
        std::int32_t deltaX,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::MouseWheel;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.mouse = { clientPos, physicalPos, logicalPos, RawMouseButton::None, deltaX, deltaY, 0 };
        return e;
    }

    /// <summary>
    /// Creates a mouse wheel scroll event with client and physical coordinates.
    /// 建立滑鼠滾輪事件 (包含客戶區排版與物理像素座標)。
    /// </summary>
    /// <param name="clientPos">Client layout position. / 客戶區排版座標點。</param>
    /// <param name="physicalPos">Physical pixel position. / 物理像素座標點。</param>
    /// <param name="deltaY">Vertical scroll delta. / 縱向滾動量。</param>
    /// <param name="deltaX">Horizontal scroll delta. / 橫向滾動量。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseWheel(
        core::Point clientPos,
        core::Point physicalPos,
        std::int32_t deltaY,
        std::int32_t deltaX,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseWheel(clientPos, physicalPos, clientPos, deltaY, deltaX, mods, ts);
    }

    /// <summary>
    /// Creates a mouse wheel scroll event from a single coordinate point.
    /// 建立單一座標之滑鼠滾輪事件。
    /// </summary>
    /// <param name="pos">Coordinate point. / 座標點。</param>
    /// <param name="deltaY">Vertical scroll delta. / 縱向滾動量。</param>
    /// <param name="deltaX">Horizontal scroll delta. / 橫向滾動量。</param>
    /// <param name="mods">Keyboard modifier state. / 鍵盤修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeMouseWheel(
        core::Point pos,
        std::int32_t deltaY,
        std::int32_t deltaX,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeMouseWheel(pos, pos, pos, deltaY, deltaX, mods, ts);
    }

    /// <summary>
    /// Creates a window resize event.
    /// 建立視窗大小調整事件。
    /// </summary>
    /// <param name="w">Window width. / 視窗寬度。</param>
    /// <param name="h">Window height. / 視窗高度。</param>
    /// <param name="dpi">DPI scale factor. / DPI 縮放比率。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeResize(
        std::uint32_t w,
        std::uint32_t h,
        float dpi,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::WindowResize;
        e.timestampMs = ts;
        e.window = { w, h, dpi };
        return e;
    }

    /// <summary>
    /// Creates a window DPI change event.
    /// 建立視窗 DPI 變更事件。
    /// </summary>
    /// <param name="dpi">New DPI scale factor. / 新的 DPI 縮放比率。</param>
    /// <param name="w">New window width. / 新寬度。</param>
    /// <param name="h">New window height. / 新高度。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeDpiChange(
        float dpi,
        std::uint32_t w,
        std::uint32_t h,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::DpiChanged;
        e.timestampMs = ts;
        e.window = { w, h, dpi };
        return e;
    }

    /// <summary>
    /// Creates a key press event from a raw virtual key code.
    /// 建立鍵盤按鍵按下事件。
    /// </summary>
    /// <param name="virtualKey">Virtual key code (VK_*). / 虛擬鍵碼 (VK_*)。</param>
    /// <param name="scanCode">Platform scan code. / 平台掃描碼。</param>
    /// <param name="mods">Keyboard modifier state. / 修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeKeyDown(
        std::uint32_t virtualKey,
        std::uint32_t scanCode,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::KeyDown;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.key = { virtualKey, scanCode, false };
        return e;
    }

    /// <summary>
    /// Creates a key press event from a strongly-typed input::Key value.
    /// 建立強型別鍵盤按鍵按下事件。
    /// </summary>
    /// <param name="key">Strongly-typed key code. / 強型別按鍵碼。</param>
    /// <param name="scanCode">Platform scan code. / 平台掃描碼。</param>
    /// <param name="mods">Keyboard modifier state. / 修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeKeyDown(
        input::Key key,
        std::uint32_t scanCode,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeKeyDown(static_cast<std::uint32_t>(key), scanCode, mods, ts);
    }

    /// <summary>
    /// Creates a key release event from a raw virtual key code.
    /// 建立鍵盤按鍵放開事件。
    /// </summary>
    /// <param name="virtualKey">Virtual key code (VK_*). / 虛擬鍵碼 (VK_*)。</param>
    /// <param name="scanCode">Platform scan code. / 平台掃描碼。</param>
    /// <param name="mods">Keyboard modifier state. / 修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeKeyUp(
        std::uint32_t virtualKey,
        std::uint32_t scanCode,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::KeyUp;
        e.modifiers = mods;
        e.timestampMs = ts;
        e.key = { virtualKey, scanCode, false };
        return e;
    }

    /// <summary>
    /// Creates a key release event from a strongly-typed input::Key value.
    /// 建立強型別鍵盤按鍵放開事件。
    /// </summary>
    /// <param name="key">Strongly-typed key code. / 強型別按鍵碼。</param>
    /// <param name="scanCode">Platform scan code. / 平台掃描碼。</param>
    /// <param name="mods">Keyboard modifier state. / 修飾鍵狀態。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeKeyUp(
        input::Key key,
        std::uint32_t scanCode,
        KeyModifiers mods,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        return MakeKeyUp(static_cast<std::uint32_t>(key), scanCode, mods, ts);
    }

    /// <summary>
    /// Creates a window close request event.
    /// 建立視窗關閉請求事件。
    /// </summary>
    /// <param name="ts">Event timestamp in milliseconds. / 事件時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeClose(std::uint64_t ts = 0) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::WindowClose;
        e.timestampMs = ts;
        return e;
    }

    /// <summary>
    /// Creates an IME composition or committed text event.
    /// 建立 IME 組字或定字事件。
    /// </summary>
    /// <param name="text">UTF-8 composition or committed text view. / 組字或定稿字串視圖。</param>
    /// <param name="cursor">Caret position within the composition string. / 組字游標位置。</param>
    /// <param name="isResult">True if committed text, false if composing. / 是否為定稿確認字串。</param>
    /// <param name="ts">Event timestamp in milliseconds. / 時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeImeComposition(
        compat::string_view text,
        std::int32_t cursor,
        bool isResult,
        std::uint64_t ts = 0
    ) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::ImeComposition;
        e.timestampMs = ts;
        e.ime = {};
        const std::size_t copyLen = (text.size() < sizeof(e.ime.text) - 1) ? text.size() : sizeof(e.ime.text) - 1;
        for (std::size_t i = 0; i < copyLen; ++i) {
            e.ime.text[i] = text[i];
        }
        e.ime.text[copyLen] = '\0';
        e.ime.cursorPosition = cursor;
        e.ime.isResult = isResult;
        return e;
    }

    /// <summary>
    /// Creates an IME end-composition event.
    /// 建立 IME 結束組字事件。
    /// </summary>
    /// <param name="ts">Event timestamp in milliseconds. / 時間戳 (毫秒)。</param>
    /// <returns>Constructed RawInputEvent instance. / RawInputEvent 實例。</returns>
    COMPAT_NODISCARD static auto MakeImeEndComposition(std::uint64_t ts = 0) noexcept -> RawInputEvent {
        RawInputEvent e;
        e.type = RawEventType::ImeEndComposition;
        e.timestampMs = ts;
        e.ime = {};
        return e;
    }
};

} // namespace pal
} // namespace cppui
