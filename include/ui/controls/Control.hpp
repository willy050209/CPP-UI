// filepath: include/ui/controls/Control.hpp
/**
 * @file Control.hpp
 * @brief Base control class aligned with Windows Forms / WPF specifications.
 *        Provides identity, styling, geometry bounds, layout constraints (Anchor/Dock),
 *        font inheritance, focus and Z-order management, layout suspend/resume lifecycle,
 *        pointer capture, and unified GDI+ graphics interop.
 *        基礎控制項基底類別，完整對標 Windows Forms / WPF 規格。
 *        提供識別、樣式、幾何座標、排版約束 (Anchor/Dock)、字型繼承、焦點與 Z-Order 管理、
 *        佈局生命週期掛起/恢復、滑鼠捕獲、以及 GDI+ 統一繪圖互操作介面。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/text/Font.hpp"

namespace cppui {

namespace graphics {
class Graphics;
} // namespace graphics

namespace app {
class Form;
} // namespace app

namespace theme {
class Theme;
} // namespace theme

namespace controls {

/// <summary>
/// Control edge anchoring bitmask flags (AnchorStyles).
/// 控制項邊界錨定樣式 (AnchorStyles，位元遮罩列舉)。
/// </summary>
enum class AnchorStyles : std::uint32_t {
    None   = 0,
    Top    = 1 << 0,
    Bottom = 1 << 1,
    Left   = 1 << 2,
    Right  = 1 << 3
};

/// <summary>
/// Bitwise OR operator for AnchorStyles flags.
/// AnchorStyles 位元遮罩之 OR 運算子。
/// </summary>
/// <param name="a">Left operand. / 左側運算元。</param>
/// <param name="b">Right operand. / 右側運算元。</param>
/// <returns>Combined AnchorStyles flags. / 合併後之 AnchorStyles 列舉值。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator|(AnchorStyles a, AnchorStyles b) noexcept -> AnchorStyles {
    return static_cast<AnchorStyles>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}

/// <summary>
/// Bitwise AND operator for AnchorStyles flags.
/// AnchorStyles 位元遮罩之 AND 運算子。
/// </summary>
/// <param name="a">Left operand. / 左側運算元。</param>
/// <param name="b">Right operand. / 右側運算元。</param>
/// <returns>Intersected AnchorStyles flags. / 交集後之 AnchorStyles 列舉值。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator&(AnchorStyles a, AnchorStyles b) noexcept -> AnchorStyles {
    return static_cast<AnchorStyles>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
}

/// <summary>
/// Bitwise XOR operator for AnchorStyles flags.
/// AnchorStyles 位元遮罩之 XOR 運算子。
/// </summary>
/// <param name="a">Left operand. / 左側運算元。</param>
/// <param name="b">Right operand. / 右側運算元。</param>
/// <returns>Exclusive-OR AnchorStyles flags. / 互斥或運算後之 AnchorStyles 列舉值。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator^(AnchorStyles a, AnchorStyles b) noexcept -> AnchorStyles {
    return static_cast<AnchorStyles>(static_cast<std::uint32_t>(a) ^ static_cast<std::uint32_t>(b));
}

/// <summary>
/// Bitwise NOT operator for AnchorStyles flags.
/// AnchorStyles 位元遮罩之 NOT 運算子。
/// </summary>
/// <param name="a">Operand to invert. / 欲反相之運算元。</param>
/// <returns>Inverted AnchorStyles flags. / 反相後之 AnchorStyles 列舉值。</returns>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto operator~(AnchorStyles a) noexcept -> AnchorStyles {
    return static_cast<AnchorStyles>(~static_cast<std::uint32_t>(a));
}

/// <summary>
/// Control edge docking mode (DockStyle).
/// 控制項邊界停靠模式 (DockStyle)。
/// </summary>
enum class DockStyle : std::uint32_t {
    None   = 0,
    Top    = 1,
    Bottom = 2,
    Left   = 3,
    Right  = 4,
    Fill   = 5
};

/// <summary>
/// Mouse cursor visual style (CursorType).
/// 滑鼠游標類型樣式 (CursorType)。
/// </summary>
enum class CursorType : std::uint32_t {
    Default  = 0,
    Arrow    = 1,
    IBeam    = 2,
    Wait     = 3,
    Cross    = 4,
    Hand     = 5,
    No       = 6,
    SizeAll  = 7,
    SizeNS   = 8,
    SizeWE   = 9,
    SizeNESW = 10,
    SizeNWSE = 11,
    UpArrow  = 12
};

/// <summary>
/// Base control class (Control) aligned with Windows Forms Control and WPF Control core specifications.
/// Serves as the foundation for all interactive UI controls with visual appearance, layout geometry,
/// event routing, and rendering capabilities.
/// 基礎控制項類別 (Control)
/// 完整對標 Windows Forms Control 與 WPF Control 之核心規格，
/// 為所有具備視覺外觀、排版幾何、事件互動與繪圖能力之 UI 控制項的基礎基底。
/// </summary>
class Control : public core::UIElement {
public:
    /// <summary>
    /// Constructs a base Control instance.
    /// 建構基礎控制項實例。
    /// </summary>
    Control();

    /// <summary>
    /// Virtual destructor releasing any active mouse capture.
    /// 虛擬解構子，自動釋放任何作用中之滑鼠捕獲。
    /// </summary>
    ~Control() override;

    // --- 1. Identity, Hash & Tag / 識別、雜湊與自訂資料 ---

    /// <summary>
    /// Computes a stable hash code for this control instance based on its memory address.
    /// 取得控制項實例之雜湊值 (基於實例記憶體位址的穩定常數雜湊值)。
    /// </summary>
    /// <returns>Instance hash code (std::size_t). / 代表此控制項實例的雜湊碼 (std::size_t)。</returns>
    COMPAT_NODISCARD virtual auto GetHashCode() const noexcept -> std::size_t {
        return std::hash<const void*>{}(static_cast<const void*>(this));
    }

    /// <summary>
    /// Compares two controls for identity equality by memory address.
    /// 依實例記憶體位址比較兩個控制項是否為同一實例。
    /// </summary>
    /// <param name="lhs">Left-hand control reference. / 左側控制項實例參照。</param>
    /// <param name="rhs">Right-hand control reference. / 右側控制項實例參照。</param>
    /// <returns>True if both refer to the same object instance. / 若為同一物件實例回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD friend auto operator==(const Control& lhs, const Control& rhs) noexcept -> bool {
        return &lhs == &rhs;
    }

    /// <summary>
    /// Compares two controls for identity inequality by memory address.
    /// 依實例記憶體位址比較兩個控制項是否不為同一實例。
    /// </summary>
    /// <param name="lhs">Left-hand control reference. / 左側控制項實例參照。</param>
    /// <param name="rhs">Right-hand control reference. / 右側控制項實例參照。</param>
    /// <returns>True if they refer to different object instances. / 若不為同一物件實例回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD friend auto operator!=(const Control& lhs, const Control& rhs) noexcept -> bool {
        return &lhs != &rhs;
    }

    /// <summary>
    /// Gets the control's identifier name string view.
    /// 取得控制項名稱識別字串視圖。
    /// </summary>
    /// <returns>Name string view. / 名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetName() const noexcept -> compat::string_view { return m_name; }

    /// <summary>
    /// Sets the control's identifier name string.
    /// 設定控制項名稱識別字串。
    /// </summary>
    /// <param name="name">Name string view. / 名稱字串視圖。</param>
    auto SetName(compat::string_view name) -> void;

    /// <summary>
    /// Gets the user-defined tag pointer attached to this control.
    /// 取得附加於控制項的使用者自訂資料指標 (Tag)。
    /// </summary>
    /// <returns>Custom data shared_ptr. / 自訂資料 shared_ptr。</returns>
    COMPAT_NODISCARD auto GetTag() const noexcept -> std::shared_ptr<void> { return m_tag; }

    /// <summary>
    /// Sets the user-defined tag pointer attached to this control.
    /// 設定附加於控制項的使用者自訂資料指標。
    /// </summary>
    /// <param name="tag">Custom data shared_ptr. / 自訂資料 shared_ptr。</param>
    auto SetTag(std::shared_ptr<void> tag) noexcept -> void { m_tag = std::move(tag); }

    /// <summary>
    /// Retrieves and casts the attached custom tag data to type T.
    /// 依型別 T 取得並轉型自訂資料 (Tag)。
    /// </summary>
    /// <typeparam name="T">Target data type. / 目標資料型別。</typeparam>
    /// <returns>Casted std::shared_ptr&lt;T&gt;. / 轉型後之 std::shared_ptr&lt;T&gt;。</returns>
    template<typename T>
    COMPAT_NODISCARD auto GetTag() const -> std::shared_ptr<T> {
        return std::static_pointer_cast<T>(m_tag);
    }

    // --- 2. Text Protocol / 文字協定與同步 ---

    /// <summary>
    /// Gets the display title or text content of the control.
    /// 取得控制項顯示之標題或文字內容。
    /// </summary>
    /// <returns>Text string view. / 文字字串視圖。</returns>
    COMPAT_NODISCARD virtual auto GetText() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the display title or text content of the control.
    /// 設定控制項顯示之標題或文字內容。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    virtual auto SetText(compat::string_view text) -> void;

    // --- 3. State & Availability / 可用狀態與可見性 ---

    /// <summary>
    /// Checks whether the control is enabled for interaction (WinForms Enabled equivalent).
    /// 檢查控制項是否處於可用啟用狀態 (對標 WinForms Enabled)。
    /// </summary>
    /// <returns>True if enabled, false if disabled. / 若可用傳回 true，停用傳回 false。</returns>
    COMPAT_NODISCARD virtual auto IsEnabled() const noexcept -> bool { return m_enabled; }

    /// <summary>
    /// Sets whether the control is enabled for interaction.
    /// 設定控制項是否可用。
    /// </summary>
    /// <param name="enabled">True to enable, false to disable. / true 為啟用；false 為禁用。</param>
    virtual auto SetEnabled(bool enabled) -> void;

    /// <summary>
    /// Checks whether the control is visible (combining Visual visibility and Visibility state).
    /// 檢查控制項是否可見 (包含層級與 Visibility 狀態)。
    /// </summary>
    /// <returns>True if visible, otherwise false. / 若可見傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsVisible() const noexcept -> bool;

    /// <summary>
    /// Sets whether the control is visible.
    /// 設定控制項是否可見。
    /// </summary>
    /// <param name="visible">True for visible, false for collapsed/hidden. / true 為可見；false 為隱藏。</param>
    auto SetVisible(bool visible) -> void;

    /// <summary>
    /// Shows the control (convenience helper).
    /// 顯示控制項 (快捷函式)。
    /// </summary>
    auto Show() -> void { SetVisible(true); }

    /// <summary>
    /// Hides the control (convenience helper).
    /// 隱藏控制項 (快捷函式)。
    /// </summary>
    auto Hide() -> void { SetVisible(false); }

    // --- 4. Bounds & Client Area / 幾何座標、邊界與客戶區 ---

    /// <summary>
    /// Gets the X coordinate relative to the parent container (Left).
    /// 取得控制項相對於父容器之 X 軸座標 (Left)。
    /// </summary>
    /// <returns>X coordinate in pixels. / X 軸像素值。</returns>
    COMPAT_NODISCARD auto GetLeft() const noexcept -> float { return GetLocation().x; }

    /// <summary>
    /// Sets the X coordinate relative to the parent container.
    /// 設定控制項相對於父容器之 X 軸座標。
    /// </summary>
    /// <param name="left">X coordinate in pixels. / X 軸像素值。</param>
    auto SetLeft(float left) -> void { SetLocation(left, GetTop()); }

    /// <summary>
    /// Gets the Y coordinate relative to the parent container (Top).
    /// 取得控制項相對於父容器之 Y 軸座標 (Top)。
    /// </summary>
    /// <returns>Y coordinate in pixels. / Y 軸像素值。</returns>
    COMPAT_NODISCARD auto GetTop() const noexcept -> float { return GetLocation().y; }

    /// <summary>
    /// Sets the Y coordinate relative to the parent container.
    /// 設定控制項相對於父容器之 Y 軸座標。
    /// </summary>
    /// <param name="top">Y coordinate in pixels. / Y 軸像素值。</param>
    auto SetTop(float top) -> void { SetLocation(GetLeft(), top); }

    /// <summary>
    /// Gets the right edge coordinate relative to the parent container (Right = Left + Width).
    /// 取得控制項右側邊界相對於父容器之座標 (Right = Left + Width)。
    /// </summary>
    /// <returns>Right edge pixel value. / 右邊界像素值。</returns>
    COMPAT_NODISCARD auto GetRight() const noexcept -> float;

    /// <summary>
    /// Gets the bottom edge coordinate relative to the parent container (Bottom = Top + Height).
    /// 取得控制項底部邊界相對於父容器之座標 (Bottom = Top + Height)。
    /// </summary>
    /// <returns>Bottom edge pixel value. / 下邊界像素值。</returns>
    COMPAT_NODISCARD auto GetBottom() const noexcept -> float;

    /// <summary>
    /// Gets the top-left location point relative to the parent container.
    /// 取得控制項左上角相對於父容器之座標點 (Location)。
    /// </summary>
    /// <returns>Location Point. / 座標點。</returns>
    COMPAT_NODISCARD auto GetLocation() const noexcept -> core::Point;

    /// <summary>
    /// Sets the top-left location point relative to the parent container.
    /// 設定控制項左上角相對於父容器之座標點。
    /// </summary>
    /// <param name="location">Location Point. / 座標點。</param>
    auto SetLocation(core::Point location) -> void;

    /// <summary>
    /// Sets the top-left coordinates relative to the parent container.
    /// 設定控制項左上角相對於父容器之座標點。
    /// </summary>
    /// <param name="x">X coordinate in pixels. / X 軸像素座標。</param>
    /// <param name="y">Y coordinate in pixels. / Y 軸像素座標。</param>
    auto SetLocation(float x, float y) -> void { SetLocation(core::Point(x, y)); }

    /// <summary>
    /// Gets the current control size.
    /// 取得控制項之當前尺寸 (Size)。
    /// </summary>
    /// <returns>Size structure. / 尺寸結構。</returns>
    COMPAT_NODISCARD auto GetSize() const noexcept -> core::Size;

    /// <summary>
    /// Sets the control size.
    /// 設定控制項尺寸。
    /// </summary>
    /// <param name="size">Size structure. / 尺寸結構。</param>
    auto SetSize(core::Size size) -> void;

    /// <summary>
    /// Sets the control width and height dimensions.
    /// 設定控制項寬度與高度尺寸。
    /// </summary>
    /// <param name="width">Width in pixels. / 寬度像素。</param>
    /// <param name="height">Height in pixels. / 高度像素。</param>
    auto SetSize(float width, float height) -> void { SetSize(core::Size(width, height)); }

    /// <summary>
    /// Gets the outer bounding rectangle relative to the parent container (Bounds).
    /// 取得控制項相對於父容器之外圍邊界矩形 (Bounds)。
    /// </summary>
    /// <returns>Bounding Rect. / 矩形結構。</returns>
    COMPAT_NODISCARD auto GetBounds() const noexcept -> core::Rect;

    /// <summary>
    /// Sets the control bounding rectangle from position and size components.
    /// 設定控制項之邊界矩形。
    /// </summary>
    /// <param name="x">X coordinate in pixels. / X 軸像素。</param>
    /// <param name="y">Y coordinate in pixels. / Y 軸像素。</param>
    /// <param name="width">Width in pixels. / 寬度像素。</param>
    /// <param name="height">Height in pixels. / 高度像素。</param>
    auto SetBounds(float x, float y, float width, float height) -> void;

    /// <summary>
    /// Sets the control bounding rectangle.
    /// 設定控制項之邊界矩形。
    /// </summary>
    /// <param name="bounds">Bounding Rect reference. / 邊界矩形引用。</param>
    auto SetBounds(const core::Rect& bounds) -> void;

    /// <summary>
    /// Gets the client drawing rectangle after deflating borders and padding (origin at 0, 0).
    /// 取得控制項扣除邊框與內距後之繪圖客戶區矩形 (ClientRectangle)。
    /// </summary>
    /// <returns>Client rectangle with origin (0, 0). / 以 (0, 0) 為原點之客戶區矩形。</returns>
    COMPAT_NODISCARD auto GetClientRectangle() const noexcept -> core::Rect;

    /// <summary>
    /// Gets the client area dimensions (ClientSize).
    /// 取得控制項之客戶區尺寸 (ClientSize)。
    /// </summary>
    /// <returns>Client width and height. / 客戶區寬度與高度。</returns>
    COMPAT_NODISCARD auto GetClientSize() const noexcept -> core::Size;

    // --- 5. Layout Constraints (Anchor & Dock) / 排版約束 ---

    /// <summary>
    /// Gets the edge anchoring styles (Anchor).
    /// 取得邊界錨定樣式 (Anchor)。
    /// </summary>
    /// <returns>AnchorStyles enum value. / AnchorStyles 列舉值。</returns>
    COMPAT_NODISCARD auto GetAnchor() const noexcept -> AnchorStyles { return m_anchor; }

    /// <summary>
    /// Sets the edge anchoring styles.
    /// 設定邊界錨定樣式。
    /// </summary>
    /// <param name="anchor">AnchorStyles enum value. / AnchorStyles 列舉值。</param>
    auto SetAnchor(AnchorStyles anchor) -> void;

    /// <summary>
    /// Gets the edge docking mode (Dock).
    /// 取得邊界停靠模式 (Dock)。
    /// </summary>
    /// <returns>DockStyle enum value. / DockStyle 列舉值。</returns>
    COMPAT_NODISCARD auto GetDock() const noexcept -> DockStyle { return m_dock; }

    /// <summary>
    /// Sets the edge docking mode.
    /// 設定邊界停靠模式。
    /// </summary>
    /// <param name="dock">DockStyle enum value. / DockStyle 列舉值。</param>
    auto SetDock(DockStyle dock) -> void;

    // --- 6. Font & Style Hierarchy / 字型與環境屬性 ---

    /// <summary>
    /// Gets the font family name (inherited from parent or theme if not explicitly set).
    /// 取得字型家族名稱 (若未顯式設定則向上繼承)。
    /// </summary>
    /// <returns>Font family string view. / 字型家族字串視圖。</returns>
    COMPAT_NODISCARD auto GetFontFamily() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets an explicit font family name.
    /// 設定字型家族名稱。
    /// </summary>
    /// <param name="family">Font family string view. / 字型家族字串視圖。</param>
    virtual auto SetFontFamily(compat::string_view family) -> void;

    /// <summary>
    /// Gets the font size in pixels (inherited from parent or theme if not explicitly set).
    /// 取得字型大小 (若未顯式設定則向上繼承)。
    /// </summary>
    /// <returns>Font size in pixels. / 字型大小像素值。</returns>
    COMPAT_NODISCARD auto GetFontSize() const noexcept -> float;

    /// <summary>
    /// Sets an explicit font size.
    /// 設定字型大小。
    /// </summary>
    /// <param name="size">Font size in pixels. / 字型大小像素值。</param>
    virtual auto SetFontSize(float size) -> void;

    /// <summary>
    /// Gets the font weight (inherited from parent if not explicitly set).
    /// 取得字型粗細 (若未顯式設定則向上繼承)。
    /// </summary>
    /// <returns>FontWeight enum value. / FontWeight 列舉值。</returns>
    COMPAT_NODISCARD auto GetFontWeight() const noexcept -> text::FontWeight;

    /// <summary>
    /// Sets an explicit font weight.
    /// 設定字型粗細。
    /// </summary>
    /// <param name="weight">FontWeight enum value. / FontWeight 列舉值。</param>
    virtual auto SetFontWeight(text::FontWeight weight) -> void;

    /// <summary>
    /// Gets the font style (inherited from parent if not explicitly set).
    /// 取得字型傾斜度 (若未顯式設定則向上繼承)。
    /// </summary>
    /// <returns>FontStyle enum value. / FontStyle 列舉值。</returns>
    COMPAT_NODISCARD auto GetFontStyle() const noexcept -> text::FontStyle;

    /// <summary>
    /// Sets an explicit font style.
    /// 設定字型傾斜度。
    /// </summary>
    /// <param name="style">FontStyle enum value. / FontStyle 列舉值。</param>
    virtual auto SetFontStyle(text::FontStyle style) -> void;

    /// <summary>
    /// Gets the complete effective FontDescriptor (resolving inherited attributes).
    /// 取得完整之有效字型描述項 (包含繼承解析)。
    /// </summary>
    /// <returns>FontDescriptor object. / FontDescriptor 物件。</returns>
    COMPAT_NODISCARD auto GetFont() const -> text::FontDescriptor;

    /// <summary>
    /// Sets the complete FontDescriptor.
    /// 設定完整字型描述項。
    /// </summary>
    /// <param name="font">FontDescriptor object. / FontDescriptor 物件。</param>
    virtual auto SetFont(const text::FontDescriptor& font) -> void;

    /// <summary>
    /// Checks whether this control has an explicit custom font configuration.
    /// 檢查本控制項是否具備顯式自訂之字型設定。
    /// </summary>
    /// <returns>True if explicitly set. / 若有顯式設定傳回 true。</returns>
    COMPAT_NODISCARD auto HasExplicitFont() const noexcept -> bool { return m_hasExplicitFont; }

    // --- 7. Mouse Cursor / 滑鼠游標 ---

    /// <summary>
    /// Gets the cursor style displayed when hovering over this control.
    /// 取得滑鼠懸停於此控制項時之游標樣式。
    /// </summary>
    /// <returns>CursorType enum value. / CursorType 列舉值。</returns>
    COMPAT_NODISCARD auto GetCursor() const noexcept -> CursorType { return m_cursor; }

    /// <summary>
    /// Sets the cursor style displayed when hovering over this control.
    /// 設定滑鼠懸停於此控制項時之游標樣式。
    /// </summary>
    /// <param name="cursor">CursorType enum value. / CursorType 列舉值。</param>
    auto SetCursor(CursorType cursor) noexcept -> void { m_cursor = cursor; }

    // --- 8. Appearance & Padding / 外觀色彩與邊框 ---

    /// <summary>
    /// Gets the inner padding thickness.
    /// 取得內部留白厚度 (Padding)。
    /// </summary>
    /// <returns>Thickness object. / Thickness 物件。</returns>
    COMPAT_NODISCARD auto GetPadding() const noexcept -> core::Thickness { return m_padding; }

    /// <summary>
    /// Sets the inner padding thickness.
    /// 設定內部留白厚度。
    /// </summary>
    /// <param name="padding">Padding thickness for all four edges. / 四方向內距厚度。</param>
    auto SetPadding(const core::Thickness& padding) -> void;

    /// <summary>
    /// Sets uniform inner padding on all four edges.
    /// 設定四邊等寬的內部留白厚度。
    /// </summary>
    /// <param name="uniform">Uniform padding in pixels. / 均勻內距像素值。</param>
    auto SetPadding(float uniform) -> void { SetPadding(core::Thickness(uniform)); }

    /// <summary>
    /// Sets symmetric horizontal and vertical inner paddings.
    /// 設定水平與垂直對稱的內部留白厚度。
    /// </summary>
    /// <param name="h">Horizontal padding in pixels. / 水平內距像素值。</param>
    /// <param name="v">Vertical padding in pixels. / 垂直內距像素值。</param>
    auto SetPadding(float h, float v) -> void { SetPadding(core::Thickness(h, v, h, v)); }

    /// <summary>
    /// Gets the background fill color.
    /// 取得背景填色色彩。
    /// </summary>
    /// <returns>Background color. / 背景色彩。</returns>
    COMPAT_NODISCARD auto GetBackground() const noexcept -> core::Color { return m_background; }

    /// <summary>
    /// Sets the background fill color.
    /// 設定背景填色色彩。
    /// </summary>
    /// <param name="bg">Background color. / 背景色彩。</param>
    virtual auto SetBackground(core::Color bg) -> void;

    /// <summary>
    /// Gets the foreground brush color.
    /// 取得前景筆刷色彩。
    /// </summary>
    /// <returns>Foreground color. / 前景色彩。</returns>
    COMPAT_NODISCARD auto GetForeground() const noexcept -> core::Color { return m_foreground; }

    /// <summary>
    /// Sets the foreground brush color.
    /// 設定前景筆刷色彩。
    /// </summary>
    /// <param name="fg">Foreground color. / 前景色彩。</param>
    virtual auto SetForeground(core::Color fg) -> void;

    /// <summary>
    /// Gets the border brush color.
    /// 取得邊框筆刷色彩。
    /// </summary>
    /// <returns>Border brush color. / 邊框筆刷色彩。</returns>
    COMPAT_NODISCARD auto GetBorderBrush() const noexcept -> core::Color { return m_borderBrush; }

    /// <summary>
    /// Sets the border brush color.
    /// 設定邊框筆刷色彩。
    /// </summary>
    /// <param name="brush">Border brush color. / 邊框筆刷色彩。</param>
    auto SetBorderBrush(core::Color brush) -> void;

    /// <summary>
    /// Gets the border thickness.
    /// 取得邊框厚度。
    /// </summary>
    /// <returns>Thickness object. / Thickness 物件。</returns>
    COMPAT_NODISCARD auto GetBorderThickness() const noexcept -> core::Thickness { return m_borderThickness; }

    /// <summary>
    /// Sets the border thickness.
    /// 設定邊框厚度。
    /// </summary>
    /// <param name="thickness">Border thickness for all four edges. / 邊框四邊厚度。</param>
    auto SetBorderThickness(const core::Thickness& thickness) -> void;

    /// <summary>
    /// Sets uniform border thickness on all four edges.
    /// 設定四邊等寬之邊框厚度。
    /// </summary>
    /// <param name="uniform">Uniform border width. / 均勻邊框寬度。</param>
    auto SetBorderThickness(float uniform) -> void { SetBorderThickness(core::Thickness(uniform)); }

    /// <summary>
    /// Gets the corner radius in pixels.
    /// 取得邊框圓角半徑。
    /// </summary>
    /// <returns>Corner radius in pixels. / 圓角半徑像素值。</returns>
    COMPAT_NODISCARD auto GetCornerRadius() const noexcept -> float { return m_cornerRadius; }

    /// <summary>
    /// Sets the corner radius in pixels.
    /// 設定邊框圓角半徑。
    /// </summary>
    /// <param name="radius">Corner radius in pixels. / 圓角半徑像素值。</param>
    auto SetCornerRadius(float radius) -> void;

    /// <summary>
    /// WinForms color alias: gets the background color (BackColor).
    /// WinForms 色彩別名：取得背景色 (BackColor)。
    /// </summary>
    /// <returns>Background color. / 背景色。</returns>
    COMPAT_NODISCARD auto GetBackColor() const noexcept -> core::Color { return GetBackground(); }

    /// <summary>
    /// WinForms color alias: sets the background color (BackColor).
    /// WinForms 色彩別名：設定背景色 (BackColor)。
    /// </summary>
    /// <param name="bg">Background color. / 背景色。</param>
    auto SetBackColor(core::Color bg) -> void { SetBackground(bg); }

    /// <summary>
    /// WinForms color alias: gets the foreground color (ForeColor).
    /// WinForms 色彩別名：取得前景色 (ForeColor)。
    /// </summary>
    /// <returns>Foreground color. / 前景色。</returns>
    COMPAT_NODISCARD auto GetForeColor() const noexcept -> core::Color { return GetForeground(); }

    /// <summary>
    /// WinForms color alias: sets the foreground color (ForeColor).
    /// WinForms 色彩別名：設定前景色 (ForeColor)。
    /// </summary>
    /// <param name="fg">Foreground color. / 前景色。</param>
    auto SetForeColor(core::Color fg) -> void { SetForeground(fg); }

    /// <summary>
    /// Applies theme design tokens to this control (updating properties not explicitly overridden).
    /// 套用主題規格代幣至控制項 (若屬性未被顯式覆寫則更新)。
    /// </summary>
    /// <param name="theme">Const reference to the Theme to apply. / 欲套用之 Theme 常數引用。</param>
    virtual auto ApplyTheme(const theme::Theme& theme) -> void;

    /// <summary>
    /// Checks whether the background color was explicitly customized by the user.
    /// 檢查控制項是否被使用者顯式自訂背景色。
    /// </summary>
    /// <returns>True if explicitly set. / 若有顯式設定傳回 true。</returns>
    COMPAT_NODISCARD auto HasExplicitBackground() const noexcept -> bool { return m_hasExplicitBackground; }

    /// <summary>
    /// Checks whether the foreground color was explicitly customized by the user.
    /// 檢查控制項是否被使用者顯式自訂前景文字色。
    /// </summary>
    /// <returns>True if explicitly set. / 若有顯式設定傳回 true。</returns>
    COMPAT_NODISCARD auto HasExplicitForeground() const noexcept -> bool { return m_hasExplicitForeground; }

    /// <summary>
    /// Checks whether the border color was explicitly customized by the user.
    /// 檢查控制項是否被使用者顯式自訂邊框色。
    /// </summary>
    /// <returns>True if explicitly set. / 若有顯式設定傳回 true。</returns>
    COMPAT_NODISCARD auto HasExplicitBorder() const noexcept -> bool { return m_hasExplicitBorder; }

    // --- 9. Hierarchy Navigation / 視覺樹與階層導航 ---

    /// <summary>
    /// Gets the nearest ancestor Control in the visual tree.
    /// 取得視覺樹之父控制項 (若父節點為 Control)。
    /// </summary>
    /// <returns>Parent Control pointer, or nullptr if none. / 父 Control 指標，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetParent() const noexcept -> Control*;

    /// <summary>
    /// Searches upward in the visual tree for the hosting top-level Form.
    /// 沿視覺樹向上搜尋承載本控制項之最頂層視窗表單 (Form)。
    /// </summary>
    /// <returns>Found Form pointer, or nullptr if unattached. / 找到之 Form 指標，若未掛載於 Form 則傳回 nullptr。</returns>
    COMPAT_NODISCARD auto FindForm() const noexcept -> app::Form*;

    /// <summary>
    /// Searches upward in the visual tree for the top-most ancestor Control.
    /// 沿視覺樹向上搜尋最頂層之根控制項。
    /// </summary>
    /// <returns>Top-level root Control pointer. / 頂層根 Control 指標。</returns>
    COMPAT_NODISCARD auto GetTopLevelControl() const noexcept -> Control*;

    /// <summary>
    /// Checks whether the specified control is a direct or indirect descendant of this control.
    /// 檢查指定之控制項是否為本控制項之直接或間接子節點。
    /// </summary>
    /// <param name="control">Control pointer to test. / 欲檢查之控制項指標。</param>
    /// <returns>True if contained as a descendant, otherwise false. / 若為子元件傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto Contains(const Control* control) const noexcept -> bool;

    /// <summary>
    /// Gets a list of all direct child Control pointers.
    /// 取得本控制項之所有直接子控制項清單。
    /// </summary>
    /// <returns>Vector of child Control pointers. / 子控制項指標陣列。</returns>
    COMPAT_NODISCARD auto GetChildControls() const -> std::vector<Control*>;

    // --- 10. Z-Order Management / Z-Order 圖層堆疊管理 ---

    /// <summary>
    /// Moves this control to the front (end of parent's visual children list).
    /// 將本控制項移至父容器子節點的最上層 (最前景/繪製順序末端)。
    /// </summary>
    auto BringToFront() -> void;

    /// <summary>
    /// Moves this control to the back (start of parent's visual children list).
    /// 將本控制項移至父容器子節點的最底層 (最背景/繪製順序開頭)。
    /// </summary>
    auto SendToBack() -> void;

    // --- 11. Focus & Selection / 焦點與互動選擇 ---

    /// <summary>
    /// Attempts to set input focus to this control (WinForms Focus equivalent).
    /// 使本控制項獲得輸入焦點 (對標 WinForms Focus)。
    /// </summary>
    /// <returns>True if focus was acquired, otherwise false. / 若成功獲得焦點傳回 true，否則傳回 false。</returns>
    auto Focus() -> bool;

    /// <summary>
    /// Activates the control by focusing it (WinForms Select equivalent).
    /// 選取控制項並使其獲焦 (對標 WinForms Select)。
    /// </summary>
    auto Select() -> void { Focus(); }

    /// <summary>
    /// Checks whether this control or any of its descendants currently holds keyboard focus.
    /// 檢查本控制項或其任何子節點目前是否正擁有鍵盤焦點。
    /// </summary>
    /// <returns>True if this control or a descendant is focused. / 若自身或子節點獲焦傳回 true。</returns>
    COMPAT_NODISCARD auto ContainsFocus() const noexcept -> bool;

    // --- 12. Mouse Capture / 滑鼠指標捕獲 ---

    /// <summary>
    /// Requests global mouse pointer capture for this control.
    /// 要求捕獲全域滑鼠指標訊息。
    /// </summary>
    /// <returns>True if capture succeeded. / 若捕獲成功傳回 true。</returns>
    auto CaptureMouse() -> bool;

    /// <summary>
    /// Releases mouse pointer capture held by this control.
    /// 釋放滑鼠指標捕獲。
    /// </summary>
    auto ReleaseMouseCapture() -> void;

    /// <summary>
    /// Checks whether this control currently holds mouse pointer capture.
    /// 檢查本控制項當前是否正捕獲滑鼠指標。
    /// </summary>
    /// <returns>True if captured. / 若擁有捕獲傳回 true。</returns>
    COMPAT_NODISCARD auto HasMouseCapture() const noexcept -> bool;

    // --- 13. Layout Lifecycle / 佈局生命週期管理 ---

    /// <summary>
    /// Suspends layout calculations during batch modifications (WinForms SuspendLayout equivalent).
    /// 暫停控制項的排版計算 (對標 WinForms SuspendLayout)。
    /// 適用於批量新增/配置子控制項時避免重複觸發度量與排列。
    /// </summary>
    auto SuspendLayout() noexcept -> void;

    /// <summary>
    /// Resumes layout calculations and optionally performs layout immediately (WinForms ResumeLayout equivalent).
    /// 恢復控制項排版計算並選擇性立即執行排版 (對標 WinForms ResumeLayout)。
    /// </summary>
    /// <param name="performLayout">If true and suspend count reaches zero, triggers PerformLayout immediately. / 若為 true 且掛起計數歸零，立即觸發重新排版。</param>
    auto ResumeLayout(bool performLayout = true) -> void;

    /// <summary>
    /// Forces immediate layout invalidation for measure and arrange (WinForms PerformLayout equivalent).
    /// 強制立即執行排版佈局計算 (對標 WinForms PerformLayout)。
    /// </summary>
    auto PerformLayout() -> void;

    /// <summary>
    /// Checks whether layout calculation is currently suspended.
    /// 檢查控制項目前是否處於佈局掛起狀態。
    /// </summary>
    /// <returns>True if suspended. / 若處於掛起狀態傳回 true。</returns>
    COMPAT_NODISCARD auto IsLayoutSuspended() const noexcept -> bool { return m_layoutSuspendCount > 0; }

    // --- 14. Repaint & Refresh / 重繪與即時更新 ---

    /// <summary>
    /// Marks the entire control region as dirty and requests repaint (WinForms Invalidate equivalent).
    /// 標記整片控制項區域為髒區並請求重繪 (對標 WinForms Invalidate)。
    /// </summary>
    auto Invalidate() -> void;

    /// <summary>
    /// Marks a specific local rectangle as dirty and requests repaint.
    /// 標記指定之局部矩形區域為髒區並請求重繪。
    /// </summary>
    /// <param name="rect">Local dirty rectangle. / 局部髒區矩形。</param>
    auto Invalidate(const core::Rect& rect) -> void;

    /// <summary>
    /// Updates the control rendering layout immediately (WinForms Update equivalent).
    /// 即時更新控制項渲染管線 (對標 WinForms Update)。
    /// </summary>
    auto Update() -> void;

    /// <summary>
    /// Forces immediate invalidation and update (WinForms Refresh equivalent).
    /// 強制控制項立即失效並重繪 (對標 WinForms Refresh)。
    /// </summary>
    auto Refresh() -> void;

    // --- 15. Graphics Interop / 圖形互操作與自訂繪製 ---

    /// <summary>
    /// Creates an independent GDI+-style Graphics scheduler instance for this control.
    /// 為本控制項建立獨立的 GDI+ 風格 Graphics 繪圖排程實例。
    /// </summary>
    /// <returns>Unique pointer to Graphics instance. / Graphics 獨占指標。</returns>
    COMPAT_NODISCARD auto CreateGraphics() -> std::unique_ptr<graphics::Graphics>;

    /// <summary>
    /// GDI+-style custom paint virtual hook that derived controls can override to render custom graphics.
    /// GDI+ 風格自訂繪圖虛擬進入點，衍生控制項可直接覆寫此函式進行繪製。
    /// </summary>
    /// <param name="g">Graphics scheduler reference. / Graphics 繪圖排程器引用。</param>
    virtual auto OnPaint(graphics::Graphics& g) -> void;

    /// <summary>
    /// UI rendering implementation that draws background/border and dispatches OnPaint.
    /// UI 渲染實作函式，負責繪製背景邊框並將繪圖上下文轉發至 OnPaint。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    // --- 16. Coordinate Conversion / 座標與矩形轉換 ---

    /// <summary>
    /// Converts a client-area rectangle to screen/global coordinates.
    /// 將本控制項客戶區矩形轉換為螢幕/全域座標矩形。
    /// </summary>
    /// <param name="clientRect">Client-area local rectangle. / 客戶區局部矩形。</param>
    /// <returns>Screen/global rectangle. / 全域座標矩形。</returns>
    COMPAT_NODISCARD auto RectangleToScreen(const core::Rect& clientRect) const -> core::Rect;

    /// <summary>
    /// Converts a screen/global rectangle to client-area local coordinates.
    /// 將螢幕/全域座標矩形轉換為本控制項之客戶區局部矩形。
    /// </summary>
    /// <param name="screenRect">Screen/global rectangle. / 全域座標矩形。</param>
    /// <returns>Client-area local rectangle. / 客戶區局部矩形。</returns>
    COMPAT_NODISCARD auto RectangleToClient(const core::Rect& screenRect) const -> core::Rect;

    // --- 17. Event Listeners / 常用事件監聽器掛載 ---

    /// <summary>
    /// Registers a Click event handler.
    /// 掛載按鈕/控制項點擊 (Click) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnClick(std::function<void()> handler) -> void;

    /// <summary>
    /// Registers a DoubleClick event handler.
    /// 掛載雙擊 (DoubleClick) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnDoubleClick(std::function<void()> handler) -> void;

    /// <summary>
    /// Registers a TextChanged event handler.
    /// 掛載文字內容變更 (TextChanged) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnTextChanged(std::function<void(compat::string_view)> handler) -> void;

    /// <summary>
    /// Registers an EnabledChanged event handler.
    /// 掛載可用性變更 (EnabledChanged) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnEnabledChanged(std::function<void(bool)> handler) -> void;

    /// <summary>
    /// Registers a VisibleChanged event handler.
    /// 掛載可見性變更 (VisibleChanged) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnVisibleChanged(std::function<void(bool)> handler) -> void;

    /// <summary>
    /// Registers a SizeChanged / Resize event handler.
    /// 掛載尺寸大小變更 (SizeChanged / Resize) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnSizeChanged(std::function<void(core::Size)> handler) -> void;

    /// <summary>
    /// Registers a LocationChanged / Move event handler.
    /// 掛載位置座標變更 (LocationChanged / Move) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnLocationChanged(std::function<void(core::Point)> handler) -> void;

    /// <summary>
    /// Registers a MouseEnter event handler.
    /// 掛載滑鼠進入 (MouseEnter) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnMouseEnter(std::function<void()> handler) -> void;

    /// <summary>
    /// Registers a MouseLeave event handler.
    /// 掛載滑鼠離開 (MouseLeave) 事件處理常式。
    /// </summary>
    /// <param name="handler">Event callback function. / 事件回呼函式。</param>
    auto OnMouseLeave(std::function<void()> handler) -> void;

    /// <summary>
    /// Registers a custom Paint drawing handler.
    /// 掛載自訂 Paint 繪圖回呼函式。
    /// </summary>
    /// <param name="handler">Drawing callback function. / 繪圖回呼函式。</param>
    auto OnPaintHandler(std::function<void(graphics::Graphics&)> handler) -> void;

protected:
    // --- Protected Virtual Hooks / 衍生類別虛擬回呼點 ---

    /// <summary>
    /// Internal virtual dispatch hook for Click events.
    /// 點擊事件內部虛擬分發點。
    /// </summary>
    virtual auto OnClickCore() -> void;

    /// <summary>
    /// Internal virtual dispatch hook for DoubleClick events.
    /// 雙擊事件內部虛擬分發點。
    /// </summary>
    virtual auto OnDoubleClickCore() -> void;

    /// <summary>
    /// Internal virtual dispatch hook for TextChanged events.
    /// 文字變更內部虛擬分發點。
    /// </summary>
    /// <param name="newText">New text content view. / 新文字內容視圖。</param>
    virtual auto OnTextChangedCore(compat::string_view newText) -> void;

    /// <summary>
    /// Internal virtual dispatch hook for EnabledChanged events.
    /// 可用性變更內部虛擬分發點。
    /// </summary>
    /// <param name="enabled">New enabled state. / 新可用狀態。</param>
    virtual auto OnEnabledChangedCore(bool enabled) -> void;

    /// <summary>
    /// Internal virtual dispatch hook for VisibleChanged events.
    /// 可見性變更內部虛擬分發點。
    /// </summary>
    /// <param name="visible">New visible state. / 新可見狀態。</param>
    virtual auto OnVisibleChangedCore(bool visible) -> void;

    /// <summary>
    /// Internal virtual dispatch hook for SizeChanged events.
    /// 尺寸變更內部虛擬分發點。
    /// </summary>
    /// <param name="newSize">New control size. / 新尺寸。</param>
    virtual auto OnResizeCore(core::Size newSize) -> void;

    /// <summary>
    /// Internal virtual dispatch hook for LocationChanged events.
    /// 位置變更內部虛擬分發點。
    /// </summary>
    /// <param name="newLocation">New location point. / 新座標點。</param>
    virtual auto OnMoveCore(core::Point newLocation) -> void;

    /// <summary>
    /// Standard helper to render background fill and outer border lines.
    /// 繪製背景與外圍邊框之標準輔助函式。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    /// <param name="bounds">Target bounding rectangle. / 繪製矩形邊界。</param>
    auto RenderBackgroundAndBorder(rendering::DrawingContext& dc, const core::Rect& bounds) -> void;

    /// <summary>
    /// Deflates an outer size by subtracting Padding and BorderThickness.
    /// 計算扣除 Padding 與 BorderThickness 後可供子元件佈局的尺寸。
    /// </summary>
    /// <param name="size">Original outer size. / 外圍原始尺寸。</param>
    /// <returns>Deflated content size. / 扣除邊框與內距後之內容尺寸。</returns>
    COMPAT_NODISCARD auto DeflateSize(core::Size size) const noexcept -> core::Size;

    /// <summary>
    /// Inflates a content size by adding Padding and BorderThickness.
    /// 計算加上 Padding 與 BorderThickness 後的外圍尺寸。
    /// </summary>
    /// <param name="size">Inner content size. / 內部內容尺寸。</param>
    /// <returns>Inflated outer size. / 加上邊框與內距後之外圍尺寸。</returns>
    COMPAT_NODISCARD auto InflateSize(core::Size size) const noexcept -> core::Size;

    // --- Internal Member Fields / 內部成員欄位 ---
    // Identity, tag, text, and enabled state / 識別名稱、自訂資料、文字與可用狀態
    std::string             m_name;
    std::shared_ptr<void>   m_tag;
    std::string             m_text;
    bool                    m_enabled = true;

    // Anchor, dock, and cursor settings / 錨定、停靠與游標設定
    AnchorStyles            m_anchor = AnchorStyles::Top | AnchorStyles::Left;
    DockStyle               m_dock = DockStyle::None;
    CursorType              m_cursor = CursorType::Default;

    // Font settings (empty string / negative size denotes parent inheritance)
    // 字型設定 (空字串 / 負數大小表示繼承自父層)
    std::string             m_fontFamily;
    float                   m_fontSize = -1.0f;
    text::FontWeight        m_fontWeight = text::FontWeight::Normal;
    text::FontStyle         m_fontStyle = text::FontStyle::Normal;
    bool                    m_hasExplicitFont = false;

    // Appearance, colors, and borders / 樣式與外觀
    core::Thickness         m_padding{ 0.0f };
    core::Color             m_background{ 0, 0, 0, 0 };
    core::Color             m_foreground{ 255, 255, 255, 255 };
    core::Color             m_borderBrush{ 0, 0, 0, 0 };
    core::Thickness         m_borderThickness{ 0.0f };
    float                   m_cornerRadius = 0.0f;
    core::Point             m_location{ 0.0f, 0.0f };
    bool                    m_hasExplicitBackground = false;
    bool                    m_hasExplicitForeground = false;
    bool                    m_hasExplicitBorder = false;

    // Layout suspend counter and pending flag / 佈局掛起計數與待排版旗標
    std::uint32_t           m_layoutSuspendCount = 0;
    bool                    m_isLayoutPending = false;

    // Common event listener callbacks / 常用事件函式物件
    std::function<void()>                         m_clickHandler;
    std::function<void()>                         m_doubleClickHandler;
    std::function<void(compat::string_view)>      m_textChangedHandler;
    std::function<void(bool)>                     m_enabledChangedHandler;
    std::function<void(bool)>                     m_visibleChangedHandler;
    std::function<void(core::Size)>               m_sizeChangedHandler;
    std::function<void(core::Point)>              m_locationChangedHandler;
    std::function<void()>                         m_mouseEnterHandler;
    std::function<void()>                         m_mouseLeaveHandler;
    std::function<void(graphics::Graphics&)>      m_paintHandler;
};

} // namespace controls
} // namespace cppui

namespace std {

/// <summary>
/// std::hash specialization for cppui::controls::Control.
/// Delegates hash computation to Control::GetHashCode().
/// cppui::controls::Control 之 std::hash 特化版本，委派給 Control::GetHashCode() 計算實例雜湊值。
/// </summary>
template <>
struct hash<cppui::controls::Control> {
    /// <summary>
    /// Computes the hash code for the given Control instance.
    /// 計算給定控制項實例的雜湊值。
    /// </summary>
    /// <param name="ctrl">Control instance reference to hash. / 欲計算雜湊值的控制項實例參照。</param>
    /// <returns>Instance hash code (std::size_t). / 控制項實例之雜湊碼 (std::size_t)。</returns>
    auto operator()(const cppui::controls::Control& ctrl) const noexcept -> std::size_t {
        return ctrl.GetHashCode();
    }
};

/// <summary>
/// std::hash specialization for std::reference_wrapper&lt;cppui::controls::Control&gt;.
/// std::reference_wrapper&lt;cppui::controls::Control&gt; 之 std::hash 特化版本。
/// </summary>
template <>
struct hash<std::reference_wrapper<cppui::controls::Control>> {
    /// <summary>
    /// Computes the hash code for the wrapped Control reference.
    /// 計算給定控制項包裝參照的雜湊值。
    /// </summary>
    /// <param name="ref">Wrapped control reference to hash. / 欲計算雜湊值的控制項包裝參照。</param>
    /// <returns>Instance hash code (std::size_t). / 控制項實例之雜湊碼 (std::size_t)。</returns>
    auto operator()(std::reference_wrapper<cppui::controls::Control> ref) const noexcept -> std::size_t {
        return ref.get().GetHashCode();
    }
};

/// <summary>
/// std::hash specialization for std::reference_wrapper&lt;const cppui::controls::Control&gt;.
/// std::reference_wrapper&lt;const cppui::controls::Control&gt; 之 std::hash 特化版本。
/// </summary>
template <>
struct hash<std::reference_wrapper<const cppui::controls::Control>> {
    /// <summary>
    /// Computes the hash code for the wrapped const Control reference.
    /// 計算給定常數控制項包裝參照的雜湊值。
    /// </summary>
    /// <param name="ref">Wrapped const control reference to hash. / 欲計算雜湊值的常數控制項包裝參照。</param>
    /// <returns>Instance hash code (std::size_t). / 控制項實例之雜湊碼 (std::size_t)。</returns>
    auto operator()(std::reference_wrapper<const cppui::controls::Control> ref) const noexcept -> std::size_t {
        return ref.get().GetHashCode();
    }
};

} // namespace std
