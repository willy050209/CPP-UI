// filepath: include/ui/dsl/Fluent.hpp
/**
 * @file Fluent.hpp
 * @brief Modern C++ declarative Fluent RAD DSL builders and factory helpers.
 *        Provides type-safe UIBuilder chaining for layout, styling, event binding, and reactive signals.
 *        現代 C++ 宣告式 Fluent RAD DSL 建構器與工廠輔助函式。
 *        提供型別安全之 UIBuilder 鏈式呼叫，支援排版、樣式設定、事件掛載與響應式訊號綁定。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <ranges>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/CheckBox.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/controls/RadioButton.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "ui/controls/Slider.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/Separator.hpp"
#include "ui/controls/Label.hpp"
#include "ui/reactive/Signal.hpp"
#include "ui/mvvm/ICommand.hpp"

namespace cppui {
namespace dsl {

/// <summary>
/// Declarative Fluent Builder wrapper template (UIBuilder).
/// Holds a std::shared_ptr&lt;T&gt; internally, enabling type-safe, zero-overhead fluent chaining
/// for property configuration and visual tree construction.
/// 宣告式 Fluent Builder 包裝樣板類別 (UIBuilder)。
/// 內部持有 std::shared_ptr&lt;T&gt;，提供型別安全、零成本的現代 C++ 鏈式屬性設定與階層樹建構能力。
/// </summary>
/// <typeparam name="T">The UI element type being constructed. / 所包裝建構之 UI 元件型別。</typeparam>
template <typename T>
class UIBuilder {
public:
    /// <summary>
    /// Default constructor creating a new element instance via std::make_shared.
    /// 預設建構子，自動使用 std::make_shared 建立新元件實例。
    /// </summary>
    UIBuilder() : m_element(std::make_shared<T>()) {}

    /// <summary>
    /// Constructs a builder wrapping an existing element shared pointer.
    /// 包裝既有元件實例指標之建構子。
    /// </summary>
    /// <param name="elem">Element shared_ptr to wrap. / 欲包裝之元件 shared_ptr。</param>
    explicit UIBuilder(std::shared_ptr<T> elem) : m_element(std::move(elem)) {}

    /// <summary>
    /// Implicitly converts to std::shared_ptr&lt;T&gt;.
    /// 隱式轉換為 std::shared_ptr&lt;T&gt;。
    /// </summary>
    /// <returns>Held element shared_ptr. / 所持有的元件實例指標。</returns>
    operator std::shared_ptr<T>() const noexcept { return m_element; }

    /// <summary>
    /// Implicitly converts to base UIElement shared_ptr.
    /// 隱式轉換為基底 UIElement 指標。
    /// </summary>
    /// <returns>Upcast UIElement shared_ptr. / 向上轉型為 UIElement 之實例指標。</returns>
    operator std::shared_ptr<core::UIElement>() const noexcept { return m_element; }

    /// <summary>
    /// Implicitly converts to base Visual shared_ptr.
    /// 隱式轉換為基底 Visual 指標。
    /// </summary>
    /// <returns>Upcast Visual shared_ptr. / 向上轉型為 Visual 之實例指標。</returns>
    operator std::shared_ptr<core::Visual>() const noexcept { return m_element; }

    /// <summary>
    /// Explicitly retrieves the held element smart pointer.
    /// 明確取得所持有之元件智慧指標。
    /// </summary>
    /// <returns>Internal std::shared_ptr&lt;T&gt;. / 內部持有的 std::shared_ptr&lt;T&gt;。</returns>
    COMPAT_NODISCARD auto Get() const noexcept -> std::shared_ptr<T> { return m_element; }

    /// <summary>
    /// Arrow operator for direct access to element members.
    /// 箭頭存取運算子，直接存取元件成員。
    /// </summary>
    /// <returns>Underlying raw pointer. / 底層原始指標。</returns>
    COMPAT_NODISCARD auto operator->() const noexcept -> T* { return m_element.get(); }

    /// <summary>
    /// Dereference operator returning the underlying element reference.
    /// 解引用運算子。
    /// </summary>
    /// <returns>Underlying element reference. / 底層元件引用。</returns>
    COMPAT_NODISCARD auto operator*() const noexcept -> T& { return *m_element; }

    // --- UIElement base geometry and layout properties / UIElement 基礎幾何與排版屬性 ---

    /// <summary>
    /// Sets the element width in DIPs.
    /// 設定元件寬度。
    /// </summary>
    /// <param name="w">Width value in pixels/DIPs. / 指定寬度數值 (像素)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Width(float w) -> UIBuilder& { m_element->SetWidth(w); return *this; }

    /// <summary>
    /// Sets the element height in DIPs.
    /// 設定元件高度。
    /// </summary>
    /// <param name="h">Height value in pixels/DIPs. / 指定高度數值 (像素)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Height(float h) -> UIBuilder& { m_element->SetHeight(h); return *this; }

    /// <summary>
    /// Sets the minimum width constraint.
    /// 設定元件最小寬度。
    /// </summary>
    /// <param name="mw">Minimum width constraint. / 最小寬度限制。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto MinWidth(float mw) -> UIBuilder& { m_element->SetMinWidth(mw); return *this; }

    /// <summary>
    /// Sets the maximum width constraint.
    /// 設定元件最大寬度。
    /// </summary>
    /// <param name="mw">Maximum width constraint. / 最大寬度限制。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto MaxWidth(float mw) -> UIBuilder& { m_element->SetMaxWidth(mw); return *this; }

    /// <summary>
    /// Sets the minimum height constraint.
    /// 設定元件最小高度。
    /// </summary>
    /// <param name="mh">Minimum height constraint. / 最小高度限制。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto MinHeight(float mh) -> UIBuilder& { m_element->SetMinHeight(mh); return *this; }

    /// <summary>
    /// Sets the maximum height constraint.
    /// 設定元件最大高度。
    /// </summary>
    /// <param name="mh">Maximum height constraint. / 最大高度限制。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto MaxHeight(float mh) -> UIBuilder& { m_element->SetMaxHeight(mh); return *this; }

    /// <summary>
    /// Sets whether content auto-sizing (AutoSize) is enabled.
    /// 設定元件是否啟用內容自適應 (AutoSize)。
    /// </summary>
    /// <param name="autoSize">True to enable auto-sizing, false for fixed size. / true 啟用自適應尺寸，false 維持固定尺寸。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto AutoSize(bool autoSize = true) -> UIBuilder& {
        m_element->SetAutoSize(autoSize);
        return *this;
    }

    /// <summary>
    /// Sets the outer margin thickness.
    /// 設定外距 (Margin)。
    /// </summary>
    /// <param name="m">Thickness structure. / Thickness 厚度結構。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Margin(const core::Thickness& m) -> UIBuilder& { m_element->SetMargin(m); return *this; }

    /// <summary>
    /// Sets uniform outer margin on all four edges.
    /// 設定均勻外距 (Margin)。
    /// </summary>
    /// <param name="uniform">Uniform margin across all edges. / 四邊相同之外距。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Margin(float uniform) -> UIBuilder& { m_element->SetMargin(core::Thickness(uniform)); return *this; }

    /// <summary>
    /// Sets horizontal and vertical outer margins.
    /// 設定水平與垂直外距 (Margin)。
    /// </summary>
    /// <param name="h">Horizontal (left/right) margin. / 水平方向 (左右) 外距。</param>
    /// <param name="v">Vertical (top/bottom) margin. / 垂直方向 (上下) 外距。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Margin(float h, float v) -> UIBuilder& { m_element->SetMargin(core::Thickness(h, v, h, v)); return *this; }

    /// <summary>
    /// Sets individual outer margins for all four edges.
    /// 設定四邊獨立外距 (Margin)。
    /// </summary>
    /// <param name="l">Left margin. / 左側外距。</param>
    /// <param name="t">Top margin. / 上方外距。</param>
    /// <param name="r">Right margin. / 右側外距。</param>
    /// <param name="b">Bottom margin. / 下方外距。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Margin(float l, float t, float r, float b) -> UIBuilder& { m_element->SetMargin(core::Thickness(l, t, r, b)); return *this; }

    /// <summary>
    /// Sets the horizontal alignment mode.
    /// 設定水平對齊方式。
    /// </summary>
    /// <param name="ha">HorizontalAlignment enum value. / HorizontalAlignment 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto HorizontalAlignment(layout::HorizontalAlignment ha) -> UIBuilder& { m_element->SetHorizontalAlignment(ha); return *this; }

    /// <summary>
    /// Sets the vertical alignment mode.
    /// 設定垂直對齊方式。
    /// </summary>
    /// <param name="va">VerticalAlignment enum value. / VerticalAlignment 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto VerticalAlignment(layout::VerticalAlignment va) -> UIBuilder& { m_element->SetVerticalAlignment(va); return *this; }

    /// <summary>
    /// Sets the element visibility mode.
    /// 設定元件可見性。
    /// </summary>
    /// <param name="v">Visibility enum value. / Visibility 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Visibility(layout::Visibility v) -> UIBuilder& { m_element->SetVisibility(v); return *this; }

    /// <summary>
    /// Sets boolean visibility (Visible or Collapsed).
    /// 設定布林值可見狀態 (Visible 或 Collapsed)。
    /// </summary>
    /// <param name="v">True for Visible, false for Collapsed. / true 表示 Visible，false 表示 Collapsed。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Visible(bool v) -> UIBuilder& {
        m_element->SetVisibility(v ? layout::Visibility::Visible : layout::Visibility::Collapsed);
        return *this;
    }

    /// <summary>
    /// Sets the element opacity (0.0f to 1.0f).
    /// 設定不透明度 (Opacity)。
    /// </summary>
    /// <param name="o">Opacity value (0.0f to 1.0f). / 不透明度數值 (0.0f 至 1.0f)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Opacity(float o) -> UIBuilder& { m_element->SetOpacity(o); return *this; }

    /// <summary>
    /// Sets whether the element can receive keyboard focus.
    /// 設定元件是否可取得焦點。
    /// </summary>
    /// <param name="f">True if focusable. / true 表示可獲得焦點。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Focusable(bool f) -> UIBuilder& { m_element->SetFocusable(f); return *this; }

    /// <summary>
    /// Sets the Tab navigation order index.
    /// 設定 Tab 鍵巡訪順序索引。
    /// </summary>
    /// <param name="idx">Tab index value. / Tab 索引值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto TabIndex(std::int32_t idx) -> UIBuilder& { m_element->SetTabIndex(idx); return *this; }

    /// <summary>
    /// Sets whether the element participates as a Tab navigation stop.
    /// 設定是否納入 Tab 鍵巡訪停靠點。
    /// </summary>
    /// <param name="ts">True for Tab stop. / true 表示停靠。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto TabStop(bool ts) -> UIBuilder& { m_element->SetTabStop(ts); return *this; }

    // --- Grid attached property shortcuts / Grid 附加屬性捷徑 ---

    /// <summary>
    /// Sets the row index in Grid layout.
    /// 設定在 Grid 排版中的列索引 (Row)。
    /// </summary>
    /// <param name="r">Zero-based row index. / 從 0 開始之列索引。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Row(std::size_t r) -> UIBuilder& { layout::Grid::SetRow(*m_element, r); return *this; }

    /// <summary>
    /// Sets the column index in Grid layout.
    /// 設定在 Grid 排版中的欄索引 (Column)。
    /// </summary>
    /// <param name="c">Zero-based column index. / 從 0 開始之欄索引。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Column(std::size_t c) -> UIBuilder& { layout::Grid::SetColumn(*m_element, c); return *this; }

    /// <summary>
    /// Sets the row span count in Grid layout.
    /// 設定在 Grid 排版中跨越的列數 (RowSpan)。
    /// </summary>
    /// <param name="rs">Number of spanned rows. / 跨越之列數。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto RowSpan(std::size_t rs) -> UIBuilder& { layout::Grid::SetRowSpan(*m_element, rs); return *this; }

    /// <summary>
    /// Sets the column span count in Grid layout.
    /// 設定在 Grid 排版中跨越的欄數 (ColumnSpan)。
    /// </summary>
    /// <param name="cs">Number of spanned columns. / 跨越之欄數。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto ColumnSpan(std::size_t cs) -> UIBuilder& { layout::Grid::SetColumnSpan(*m_element, cs); return *this; }

    // --- Canvas attached property shortcuts / Canvas 附加屬性捷徑 ---

    /// <summary>
    /// Sets the pixel offset from the left edge of a Canvas container.
    /// 設定在 Canvas 容器中相對於左緣之像素距離。
    /// </summary>
    /// <param name="l">Left coordinate in pixels. / 左側像素座標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Left(float l) -> UIBuilder& { layout::Canvas::SetLeft(*m_element, l); return *this; }

    /// <summary>
    /// Sets the pixel offset from the top edge of a Canvas container.
    /// 設定在 Canvas 容器中相對於上緣之像素距離。
    /// </summary>
    /// <param name="t">Top coordinate in pixels. / 上方像素座標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Top(float t) -> UIBuilder& { layout::Canvas::SetTop(*m_element, t); return *this; }

    // --- Control appearance style properties (Control, Border, TextBlock) / 控制項外觀樣式屬性 (動態相容 Control, Border, TextBlock) ---

    /// <summary>
    /// Sets the background color (compatible with Control and Border).
    /// 設定背景顏色 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="bg">Background Color structure. / 背景色彩 Color 結構。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Background(core::Color bg) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetBackground(bg);
        } else if (auto* const b = dynamic_cast<layout::Border*>(m_element.get())) {
            b->SetBackground(bg);
        }
        return *this;
    }

    /// <summary>
    /// Sets the foreground text/brush color (compatible with Control and TextBlock).
    /// 設定前景文字/畫筆色彩 (相容 Control 與 TextBlock)。
    /// </summary>
    /// <param name="fg">Foreground Color structure. / 前景色彩 Color 結構。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Foreground(core::Color fg) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetForeground(fg);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetForeground(fg);
        }
        return *this;
    }

    /// <summary>
    /// Sets the border brush color (compatible with Control and Border).
    /// 設定邊框顏色 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="brush">Border brush color. / 邊框筆刷色彩。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BorderBrush(core::Color brush) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetBorderBrush(brush);
        } else if (auto* const b = dynamic_cast<layout::Border*>(m_element.get())) {
            b->SetBorderBrush(brush);
        }
        return *this;
    }

    /// <summary>
    /// Sets the border thickness structure (compatible with Control and Border).
    /// 設定邊框粗細結構 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="th">Thickness border width. / Thickness 邊框粗細。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BorderThickness(const core::Thickness& th) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetBorderThickness(th);
        } else if (auto* const b = dynamic_cast<layout::Border*>(m_element.get())) {
            b->SetBorderThickness(th);
        }
        return *this;
    }

    /// <summary>
    /// Sets uniform border thickness on all four edges (compatible with Control and Border).
    /// 設定均勻邊框粗細 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="uniform">Uniform border thickness in pixels. / 四邊統一之邊框粗細像素。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BorderThickness(float uniform) -> UIBuilder& { return BorderThickness(core::Thickness(uniform)); }

    /// <summary>
    /// Sets horizontal and vertical border thicknesses (compatible with Control and Border).
    /// 設定水平與垂直邊框粗細 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="h">Horizontal thickness (left/right). / 水平粗細 (左右)。</param>
    /// <param name="v">Vertical thickness (top/bottom). / 垂直粗細 (上下)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BorderThickness(float h, float v) -> UIBuilder& { return BorderThickness(core::Thickness(h, v)); }

    /// <summary>
    /// Sets individual border thicknesses for all four edges (compatible with Control and Border).
    /// 設定四邊獨立邊框粗細 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="l">Left border thickness. / 左邊框粗細。</param>
    /// <param name="t">Top border thickness. / 上邊框粗細。</param>
    /// <param name="r">Right border thickness. / 右邊框粗細。</param>
    /// <param name="b">Bottom border thickness. / 下邊框粗細。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BorderThickness(float l, float t, float r, float b) -> UIBuilder& { return BorderThickness(core::Thickness(l, t, r, b)); }

    /// <summary>
    /// Sets the corner radius (compatible with Control and Border).
    /// 設定圓角半徑 (相容 Control 與 Border)。
    /// </summary>
    /// <param name="r">Corner radius in pixels. / 圓角半徑像素。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto CornerRadius(float r) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetCornerRadius(r);
        } else if (auto* const b = dynamic_cast<layout::Border*>(m_element.get())) {
            b->SetCornerRadius(r);
        }
        return *this;
    }

    /// <summary>
    /// Sets the inner padding thickness.
    /// 設定內距 (Padding)。
    /// </summary>
    /// <param name="p">Thickness padding structure. / Thickness 內距結構。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Padding(const core::Thickness& p) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetPadding(p);
        } else if (auto* const b = dynamic_cast<layout::Border*>(m_element.get())) {
            b->SetPadding(p);
        }
        return *this;
    }

    /// <summary>
    /// Sets uniform inner padding on all four edges.
    /// 設定均勻內距 (Padding)。
    /// </summary>
    /// <param name="uniform">Uniform padding in pixels. / 四邊統一之內距像素。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Padding(float uniform) -> UIBuilder& { return Padding(core::Thickness(uniform)); }

    /// <summary>
    /// Sets horizontal and vertical inner paddings.
    /// 設定水平與垂直內距 (Padding)。
    /// </summary>
    /// <param name="h">Horizontal padding (left/right). / 水平內距 (左右)。</param>
    /// <param name="v">Vertical padding (top/bottom). / 垂直內距 (上下)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Padding(float h, float v) -> UIBuilder& { return Padding(core::Thickness(h, v)); }

    /// <summary>
    /// Sets individual inner paddings for all four edges.
    /// 設定四邊獨立內距 (Padding)。
    /// </summary>
    /// <param name="l">Left padding. / 左側內距。</param>
    /// <param name="t">Top padding. / 上方內距。</param>
    /// <param name="r">Right padding. / 右側內距。</param>
    /// <param name="b">Bottom padding. / 下方內距。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Padding(float l, float t, float r, float b) -> UIBuilder& { return Padding(core::Thickness(l, t, r, b)); }

    // --- Typography style properties / 文字排版樣式屬性 ---

    /// <summary>
    /// Sets the font size (compatible with Control, TextBlock, and TextBox).
    /// 設定字型大小 (相容 Control, TextBlock 與 TextBox)。
    /// </summary>
    /// <param name="size">Font size (pt/px). / 字級大小 (pt/px)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto FontSize(float size) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetFontSize(size);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetFontSize(size);
        }
        return *this;
    }

    /// <summary>
    /// Sets the font family name (compatible with Control, TextBlock, and TextBox).
    /// 設定字型家族名稱 (相容 Control, TextBlock 與 TextBox)。
    /// </summary>
    /// <param name="family">Font family string view (e.g. "Segoe UI"). / 字型家族字串 (如 "Segoe UI")。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto FontFamily(compat::string_view family) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetFontFamily(family);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetFontFamily(family);
        }
        return *this;
    }

    /// <summary>
    /// Sets the font weight (compatible with Control and TextBlock).
    /// 設定字型字重 (相容 Control 與 TextBlock)。
    /// </summary>
    /// <param name="weight">FontWeight enum value. / FontWeight 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto FontWeight(text::FontWeight weight) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetFontWeight(weight);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetFontWeight(weight);
        }
        return *this;
    }

    /// <summary>
    /// Sets the font style (compatible with Control and TextBlock).
    /// 設定字型樣式傾斜度 (相容 Control 與 TextBlock)。
    /// </summary>
    /// <param name="style">FontStyle enum value. / FontStyle 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto FontStyle(text::FontStyle style) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetFontStyle(style);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetFontStyle(style);
        }
        return *this;
    }

    // --- StackPanel specific properties / StackPanel 專屬屬性 ---

    /// <summary>
    /// Sets the spacing between child elements in StackPanel.
    /// 設定 StackPanel 子項目間距。
    /// </summary>
    /// <param name="s">Spacing value in pixels. / 間距像素值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Spacing(float s) -> UIBuilder& {
        if (auto* const sp = dynamic_cast<layout::StackPanel*>(m_element.get())) {
            sp->SetSpacing(s);
        }
        return *this;
    }

    /// <summary>
    /// Sets the layout or control orientation (compatible with StackPanel, ProgressBar, Slider, Separator).
    /// 設定排版或控制項方向 (相容 StackPanel, ProgressBar, Slider, Separator)。
    /// </summary>
    /// <param name="o">Orientation enum value (Horizontal or Vertical). / Orientation 列舉值 (Horizontal 或 Vertical)。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Orientation(layout::Orientation o) -> UIBuilder& {
        if (auto* const sp = dynamic_cast<layout::StackPanel*>(m_element.get())) {
            sp->SetOrientation(o);
        } else if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetOrientation(o);
        } else if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetOrientation(o);
        } else if (auto* const sep = dynamic_cast<controls::Separator*>(m_element.get())) {
            sep->SetOrientation(o);
        }
        return *this;
    }

    // --- Button specific events / Button 專屬事件掛載 ---

    /// <summary>
    /// Attaches a click event handler (compatible with Button).
    /// 掛載按鈕點擊事件回呼 (相容 Button)。
    /// </summary>
    /// <typeparam name="Handler">Callback callable type. / 回呼函數型別。</typeparam>
    /// <param name="handler">Click event handler. / 點擊事件處理常式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename Handler>
    auto OnClick(Handler&& handler) -> UIBuilder& {
        if (auto* const btn = dynamic_cast<controls::Button*>(m_element.get())) {
            btn->OnClick(std::forward<Handler>(handler));
        }
        return *this;
    }

    // --- CheckBox / RadioButton specific properties and events / CheckBox / RadioButton 專屬屬性與事件 ---

    /// <summary>
    /// Sets the checked/selected state (compatible with CheckBox and RadioButton).
    /// 設定核取/選取狀態 (相容 CheckBox 與 RadioButton)。
    /// </summary>
    /// <param name="isChecked">True if checked/selected. / true 表示已勾選/選取。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Checked(bool isChecked) -> UIBuilder& {
        if (auto* const cb = dynamic_cast<controls::CheckBox*>(m_element.get())) {
            cb->SetChecked(isChecked);
        } else if (auto* const rb = dynamic_cast<controls::RadioButton*>(m_element.get())) {
            rb->SetChecked(isChecked);
        }
        return *this;
    }

    /// <summary>
    /// Attaches a checked state changed event handler (compatible with CheckBox and RadioButton).
    /// 掛載核取/選取狀態變更事件回呼 (相容 CheckBox 與 RadioButton)。
    /// </summary>
    /// <typeparam name="Handler">Callback callable type. / 回呼函數型別。</typeparam>
    /// <param name="handler">State changed event handler. / 狀態變更事件處理常式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename Handler>
    auto OnCheckedChanged(Handler&& handler) -> UIBuilder& {
        if (auto* const cb = dynamic_cast<controls::CheckBox*>(m_element.get())) {
            cb->OnCheckedChanged(std::forward<Handler>(handler));
        } else if (auto* const rb = dynamic_cast<controls::RadioButton*>(m_element.get())) {
            rb->OnCheckedChanged(std::forward<Handler>(handler));
        }
        return *this;
    }

    // --- Control base properties and events / Control 基礎屬性與事件 ---

    /// <summary>
    /// Sets the control identifier name.
    /// 設定控制項名稱識別字串 (Name)。
    /// </summary>
    /// <param name="name">Name string view. / 名稱字串視圖。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Name(compat::string_view name) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetName(name);
        }
        return *this;
    }

    /// <summary>
    /// Sets the user-defined tag pointer.
    /// 設定附加使用者自訂資料指標 (Tag)。
    /// </summary>
    /// <param name="tag">Custom data shared_ptr. / 自訂資料 shared_ptr。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Tag(std::shared_ptr<void> tag) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetTag(std::move(tag));
        }
        return *this;
    }

    /// <summary>
    /// Sets whether the control is enabled.
    /// 設定控制項是否可用 (Enabled)。
    /// </summary>
    /// <param name="enabled">True to enable, false to disable. / true 啟用，false 停用。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Enabled(bool enabled) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetEnabled(enabled);
        }
        return *this;
    }

    /// <summary>
    /// Sets the mouse cursor style.
    /// 設定滑鼠游標樣式 (Cursor)。
    /// </summary>
    /// <param name="cursor">CursorType enum value. / CursorType 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Cursor(controls::CursorType cursor) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetCursor(cursor);
        }
        return *this;
    }

    /// <summary>
    /// Sets the anchor styles.
    /// 設定邊界錨定樣式 (Anchor)。
    /// </summary>
    /// <param name="anchor">AnchorStyles enum value. / AnchorStyles 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Anchor(controls::AnchorStyles anchor) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetAnchor(anchor);
        }
        return *this;
    }

    /// <summary>
    /// Sets the dock style mode.
    /// 設定邊界停靠模式 (Dock)。
    /// </summary>
    /// <param name="dock">DockStyle enum value. / DockStyle 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Dock(controls::DockStyle dock) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetDock(dock);
        }
        return *this;
    }

    /// <summary>
    /// Sets the control bounding rectangle.
    /// 設定控制項邊界矩形 (Bounds)。
    /// </summary>
    /// <param name="x">X coordinate in pixels. / X 軸像素。</param>
    /// <param name="y">Y coordinate in pixels. / Y 軸像素。</param>
    /// <param name="width">Width in pixels. / 寬度像素。</param>
    /// <param name="height">Height in pixels. / 高度像素。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Bounds(float x, float y, float width, float height) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetBounds(x, y, width, height);
        }
        return *this;
    }

    /// <summary>
    /// Sets the complete font descriptor.
    /// 設定完整字型描述項 (Font)。
    /// </summary>
    /// <param name="font">FontDescriptor reference. / FontDescriptor 引用。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Font(const text::FontDescriptor& font) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetFont(font);
        }
        return *this;
    }

    /// <summary>
    /// Attaches a GDI+-style custom Paint handler.
    /// 掛載 GDI+ 風格 Paint 繪圖回呼函式。
    /// </summary>
    /// <param name="handler">Paint callback function. / 繪圖回呼函式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto OnPaint(std::function<void(graphics::Graphics&)> handler) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->OnPaintHandler(std::move(handler));
        }
        return *this;
    }

    // --- TextBox specific properties and events / TextBox 專屬屬性與事件 ---

    /// <summary>
    /// Sets text content (compatible with Control and TextBlock).
    /// 設定文字內容 (相容 Control 與 TextBlock)。
    /// </summary>
    /// <param name="text">Text string view to set. / 欲設定之字串視圖。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Text(compat::string_view text) -> UIBuilder& {
        if (auto* const ctrl = dynamic_cast<controls::Control*>(m_element.get())) {
            ctrl->SetText(text);
        } else if (auto* const tb = dynamic_cast<controls::TextBlock*>(m_element.get())) {
            tb->SetText(text);
        }
        return *this;
    }

    /// <summary>
    /// Sets placeholder hint text (compatible with TextBox).
    /// 設定輸入提示文字 (相容 TextBox)。
    /// </summary>
    /// <param name="placeholder">Placeholder string view. / 佔位提示字串視圖。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Placeholder(compat::string_view placeholder) -> UIBuilder& {
        if (auto* const tbox = dynamic_cast<controls::TextBox*>(m_element.get())) {
            tbox->SetPlaceholder(placeholder);
        }
        return *this;
    }

    /// <summary>
    /// Attaches a text changed event handler (compatible with TextBox).
    /// 掛載文字變更事件回呼 (相容 TextBox)。
    /// </summary>
    /// <typeparam name="Handler">Callback callable type. / 回呼函數型別。</typeparam>
    /// <param name="handler">Text changed event handler. / 文字變更事件處理常式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename Handler>
    auto OnTextChanged(Handler&& handler) -> UIBuilder& {
        if (auto* const tbox = dynamic_cast<controls::TextBox*>(m_element.get())) {
            tbox->OnTextChanged(std::forward<Handler>(handler));
        }
        return *this;
    }

    // --- Signal reactive text binding / Signal 響應式文字綁定 ---

    /// <summary>
    /// Binds TextBlock or Control text to a reactive Signal, automatically formatting and updating the UI on value changes.
    /// 將 TextBlock 文字繫結至響應式 Signal，當數值異動時透過 formatter 自動格式化並更新 UI。
    /// </summary>
    /// <typeparam name="ValType">Value type held by Signal. / Signal 所持有的數值型別。</typeparam>
    /// <typeparam name="Formatter">Formatter callable accepting ValType and returning std::string. / 接受 ValType 並回傳 std::string 之格式化器型別。</typeparam>
    /// <param name="sig">Signal reference to subscribe to. / 欲訂閱之 Signal 引用。</param>
    /// <param name="formatter">Formatting conversion function. / 格式化轉換函式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename ValType, typename Formatter>
    auto BindText(reactive::Signal<ValType>& sig, Formatter formatter) -> UIBuilder& {
        if (dynamic_cast<controls::TextBlock*>(m_element.get())) {
            auto sharedTb = std::dynamic_pointer_cast<controls::TextBlock>(m_element);
            sig.Bind(sharedTb, [formatter](controls::TextBlock& t, const ValType& val) -> void {
                t.SetText(formatter(val));
            });
        } else if (dynamic_cast<controls::Control*>(m_element.get())) {
            auto sharedCtrl = std::dynamic_pointer_cast<controls::Control>(m_element);
            sig.Bind(sharedCtrl, [formatter](controls::Control& c, const ValType& val) -> void {
                c.SetText(formatter(val));
            });
        }
        return *this;
    }

    // --- MVVM command and DataContext binding / MVVM 命令與 DataContext 綁定 ---

    /// <summary>
    /// Binds an execution command to the button (compatible with Button).
    /// 綁定按鈕執行命令 (相容 Button)。
    /// </summary>
    /// <param name="cmd">ICommand instance shared pointer. / ICommand 命令實例指標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Command(std::shared_ptr<mvvm::ICommand> cmd) -> UIBuilder& {
        if (auto* const btn = dynamic_cast<controls::Button*>(m_element.get())) {
            btn->SetCommand(std::move(cmd));
        }
        return *this;
    }

    /// <summary>
    /// Sets the element's DataContext.
    /// 設定元件之資料上下文 (DataContext)。
    /// </summary>
    /// <param name="dc">ViewModel or model instance shared pointer. / ViewModel 或模型實例指標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto DataContext(std::shared_ptr<void> dc) -> UIBuilder& {
        if (m_element) {
            m_element->SetDataContext(std::move(dc));
        }
        return *this;
    }

    // --- PictureBox specific properties and image binding / PictureBox 專屬屬性與影像綁定 ---

    /// <summary>
    /// Sets the PictureBox image.
    /// 設定 PictureBox 圖片。
    /// </summary>
    /// <param name="bmp">Bitmap shared pointer. / Bitmap 共享指標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Image(std::shared_ptr<graphics::Bitmap> bmp) -> UIBuilder& {
        if (auto* const pic = dynamic_cast<controls::PictureBox*>(m_element.get())) {
            pic->SetImage(std::move(bmp));
        }
        return *this;
    }

    /// <summary>
    /// Sets the PictureBox sizing mode.
    /// 設定 PictureBox 尺寸呈現模式。
    /// </summary>
    /// <param name="mode">PictureBoxSizeMode enum value. / PictureBoxSizeMode 列舉值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto SizeMode(graphics::PictureBoxSizeMode mode) -> UIBuilder& {
        if (auto* const pic = dynamic_cast<controls::PictureBox*>(m_element.get())) {
            pic->SetSizeMode(mode);
        }
        return *this;
    }

    /// <summary>
    /// Binds a reactive Signal image source to PictureBox.
    /// 綁定 Signal 反應式圖片來源。
    /// </summary>
    /// <param name="sig">Signal reference holding a Bitmap shared pointer. / Bitmap 共享指標信號引用。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto BindImage(reactive::Signal<std::shared_ptr<graphics::Bitmap>>& sig) -> UIBuilder& {
        if (auto* const pic = dynamic_cast<controls::PictureBox*>(m_element.get())) {
            pic->SetImage(sig.Get());
            sig.Subscribe([elem = m_element](const std::shared_ptr<graphics::Bitmap>& val) -> void {
                if (auto* const p = dynamic_cast<controls::PictureBox*>(elem.get())) {
                    p->SetImage(val);
                }
            });
        }
        return *this;
    }

    // --- RadioButton specific properties / RadioButton 專屬屬性 ---

    /// <summary>
    /// Sets the group name (compatible with RadioButton).
    /// 設定群組名稱 (相容 RadioButton)。
    /// </summary>
    /// <param name="name">Group identifier string view. / 群組識別字串視圖。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto GroupName(compat::string_view name) -> UIBuilder& {
        if (auto* const rb = dynamic_cast<controls::RadioButton*>(m_element.get())) {
            rb->SetGroupName(name);
        }
        return *this;
    }

    // --- ProgressBar / Slider specific numeric properties and events / ProgressBar / Slider 專屬數值屬性與事件 ---

    /// <summary>
    /// Sets the control value (compatible with ProgressBar and Slider).
    /// 設定控制項數值 (相容 ProgressBar 與 Slider)。
    /// </summary>
    /// <param name="val">Target value. / 目標數值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Value(float val) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetValue(val);
        } else if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetValue(val);
        }
        return *this;
    }

    /// <summary>
    /// Sets the minimum bound value (compatible with ProgressBar and Slider).
    /// 設定數值下限 (相容 ProgressBar 與 Slider)。
    /// </summary>
    /// <param name="min">Minimum value. / 最小值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Minimum(float min) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetMinimum(min);
        } else if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetMinimum(min);
        }
        return *this;
    }

    /// <summary>
    /// Sets the maximum bound value (compatible with ProgressBar and Slider).
    /// 設定數值上限 (相容 ProgressBar 與 Slider)。
    /// </summary>
    /// <param name="max">Maximum value. / 最大值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Maximum(float max) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetMaximum(max);
        } else if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetMaximum(max);
        }
        return *this;
    }

    /// <summary>
    /// Sets the step increment amount (compatible with ProgressBar).
    /// 設定步進量數值 (相容 ProgressBar)。
    /// </summary>
    /// <param name="step">Step increment value. / 步進值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Step(float step) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetStep(step);
        }
        return *this;
    }

    /// <summary>
    /// Sets the small change increment amount (compatible with Slider).
    /// 設定微調步進量 (相容 Slider)。
    /// </summary>
    /// <param name="change">Small change amount. / 微調量。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto SmallChange(float change) -> UIBuilder& {
        if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetSmallChange(change);
        }
        return *this;
    }

    /// <summary>
    /// Sets the large change increment amount (compatible with Slider).
    /// 設定大幅度調整步進量 (相容 Slider)。
    /// </summary>
    /// <param name="change">Large change amount. / 大調整量。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto LargeChange(float change) -> UIBuilder& {
        if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->SetLargeChange(change);
        }
        return *this;
    }

    /// <summary>
    /// Sets whether indeterminate marquee mode is active (compatible with ProgressBar).
    /// 設定是否為未定進度跑馬燈狀態 (相容 ProgressBar)。
    /// </summary>
    /// <param name="indeterminate">True for indeterminate mode. / true 為未定狀態。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Indeterminate(bool indeterminate) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->SetIndeterminate(indeterminate);
        }
        return *this;
    }

    /// <summary>
    /// Attaches a value changed event handler (compatible with ProgressBar and Slider).
    /// 掛載數值變更事件處理常式 (相容 ProgressBar 與 Slider)。
    /// </summary>
    /// <typeparam name="Handler">Callback callable type. / 回呼函數型別。</typeparam>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename Handler>
    auto OnValueChanged(Handler&& handler) -> UIBuilder& {
        if (auto* const pb = dynamic_cast<controls::ProgressBar*>(m_element.get())) {
            pb->OnValueChanged(std::forward<Handler>(handler));
        } else if (auto* const sl = dynamic_cast<controls::Slider*>(m_element.get())) {
            sl->OnValueChanged(std::forward<Handler>(handler));
        }
        return *this;
    }

    // --- Separator specific properties / Separator 專屬屬性 ---

    /// <summary>
    /// Sets the line thickness (compatible with Separator).
    /// 設定線條厚度 (相容 Separator)。
    /// </summary>
    /// <param name="thickness">Thickness in pixels. / 厚度像素。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Thickness(float thickness) -> UIBuilder& {
        if (auto* const sep = dynamic_cast<controls::Separator*>(m_element.get())) {
            sep->SetThickness(thickness);
        }
        return *this;
    }

    // --- Label specific properties / Label 專屬屬性 ---

    /// <summary>
    /// Sets the associated target control (compatible with Label).
    /// 設定關聯之目標控制項 (相容 Label)。
    /// </summary>
    /// <param name="target">Target control pointer. / 目標控制項指標。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Target(controls::Control* target) -> UIBuilder& {
        if (auto* const lbl = dynamic_cast<controls::Label*>(m_element.get())) {
            lbl->SetTarget(target);
        }
        return *this;
    }

    // --- ListBox specific properties and events / ListBox 專屬屬性與事件 ---

    /// <summary>
    /// Appends a batch of string items (compatible with ListBox).
    /// 批次加入清單項目 (相容 ListBox)。
    /// </summary>
    /// <param name="items">Initializer list of item string views. / 字串項目初始化清單。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto Items(std::initializer_list<compat::string_view> items) -> UIBuilder& {
        if (auto* const lb = dynamic_cast<controls::ListBox*>(m_element.get())) {
            for (const auto& item : items) {
                lb->AddItem(item);
            }
        }
        return *this;
    }

    /// <summary>
    /// Sets the selected item index (compatible with ListBox).
    /// 設定選取索引 (相容 ListBox)。
    /// </summary>
    /// <param name="index">Selected index value. / 選取之索引數值。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    auto SelectedIndex(std::int32_t index) -> UIBuilder& {
        if (auto* const lb = dynamic_cast<controls::ListBox*>(m_element.get())) {
            lb->SetSelectedIndex(index);
        }
        return *this;
    }

    /// <summary>
    /// Attaches a selected index changed event handler (compatible with ListBox).
    /// 掛載選取索引變更事件處理常式 (相容 ListBox)。
    /// </summary>
    /// <typeparam name="Handler">Callback callable type. / 回呼函數型別。</typeparam>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    /// <returns>UIBuilder reference for method chaining. / UIBuilder 引用支援鏈式調用。</returns>
    template <typename Handler>
    auto OnSelectedIndexChanged(Handler&& handler) -> UIBuilder& {
        if (auto* const lb = dynamic_cast<controls::ListBox*>(m_element.get())) {
            lb->OnSelectedIndexChanged(std::forward<Handler>(handler));
        }
        return *this;
    }

private:
    // Held UI element smart pointer / 內部持有之 UI 元件智慧指標
    std::shared_ptr<T> m_element;
};

// =============================================================================
// Declarative DSL Factory Functions / 工廠與宣告式 DSL 輔助函式
// =============================================================================

/// <summary>
/// Creates a vertical stack layout container (VStack).
/// 建立垂直流式排版容器 (VStack)。
/// </summary>
/// <param name="children">Child element initializer list. / 子元件清單。</param>
/// <returns>UIBuilder wrapper for StackPanel. / StackPanel 的 UIBuilder 包裝實例。</returns>
inline auto VStack(std::initializer_list<std::shared_ptr<core::UIElement>> children = {}) -> UIBuilder<layout::StackPanel> {
    auto panel = std::make_shared<layout::StackPanel>();
    panel->SetOrientation(layout::Orientation::Vertical);
    for (const auto& child : children | std::views::filter([](const std::shared_ptr<core::UIElement>& c) noexcept -> bool { return c != nullptr; })) {
        panel->AddChild(child);
    }
    return UIBuilder<layout::StackPanel>(std::move(panel));
}

/// <summary>
/// Creates a horizontal stack layout container (HStack).
/// 建立水平流式排版容器 (HStack)。
/// </summary>
/// <param name="children">Child element initializer list. / 子元件清單。</param>
/// <returns>UIBuilder wrapper for StackPanel. / StackPanel 的 UIBuilder 包裝實例。</returns>
inline auto HStack(std::initializer_list<std::shared_ptr<core::UIElement>> children = {}) -> UIBuilder<layout::StackPanel> {
    auto panel = std::make_shared<layout::StackPanel>();
    panel->SetOrientation(layout::Orientation::Horizontal);
    for (const auto& child : children | std::views::filter([](const std::shared_ptr<core::UIElement>& c) noexcept -> bool { return c != nullptr; })) {
        panel->AddChild(child);
    }
    return UIBuilder<layout::StackPanel>(std::move(panel));
}

/// <summary>
/// Creates a Border container.
/// 建立邊框容器 (Border)。
/// </summary>
/// <param name="child">Optional single child element smart pointer. / 可選的單一子元件智慧指標。</param>
/// <returns>UIBuilder wrapper for Border. / Border 的 UIBuilder 包裝實例。</returns>
inline auto Border(std::shared_ptr<core::UIElement> child = nullptr) -> UIBuilder<layout::Border> {
    auto border = std::make_shared<layout::Border>();
    if (child) {
        border->SetChild(std::move(child));
    }
    return UIBuilder<layout::Border>(std::move(border));
}

/// <summary>
/// Creates a Grid layout container.
/// 建立網格排版容器 (Grid)。
/// </summary>
/// <param name="children">Child element initializer list. / 子元件清單。</param>
/// <returns>UIBuilder wrapper for Grid. / Grid 的 UIBuilder 包裝實例。</returns>
inline auto Grid(std::initializer_list<std::shared_ptr<core::UIElement>> children = {}) -> UIBuilder<layout::Grid> {
    auto grid = std::make_shared<layout::Grid>();
    for (const auto& child : children | std::views::filter([](const std::shared_ptr<core::UIElement>& c) noexcept -> bool { return c != nullptr; })) {
        grid->AddChild(child);
    }
    return UIBuilder<layout::Grid>(std::move(grid));
}

/// <summary>
/// Creates a TextBlock element.
/// 建立純文字區塊元件 (TextBlock)。
/// </summary>
/// <param name="text">Initial display text view. / 預設顯示文字視圖。</param>
/// <returns>UIBuilder wrapper for TextBlock. / TextBlock 的 UIBuilder 包裝實例。</returns>
inline auto TextBlock(compat::string_view text = "") -> UIBuilder<controls::TextBlock> {
    return UIBuilder<controls::TextBlock>(std::make_shared<controls::TextBlock>(text));
}

/// <summary>
/// Creates a Label control.
/// 建立文字標籤控制項 (Label)。
/// </summary>
/// <param name="text">Initial display text view. / 預設顯示文字視圖。</param>
/// <returns>UIBuilder wrapper for Label. / Label 的 UIBuilder 包裝實例。</returns>
inline auto Label(compat::string_view text = "") -> UIBuilder<controls::Label> {
    return UIBuilder<controls::Label>(std::make_shared<controls::Label>(text));
}

/// <summary>
/// Creates a Button control.
/// 建立按鈕元件 (Button)。
/// </summary>
/// <param name="text">Button caption text view. / 按鈕標題文字視圖。</param>
/// <returns>UIBuilder wrapper for Button. / Button 的 UIBuilder 包裝實例。</returns>
inline auto Button(compat::string_view text = "") -> UIBuilder<controls::Button> {
    return UIBuilder<controls::Button>(std::make_shared<controls::Button>(text));
}

/// <summary>
/// Creates a CheckBox control.
/// 建立核取方塊元件 (CheckBox)。
/// </summary>
/// <param name="label">CheckBox label text view. / 核取方塊標籤文字視圖。</param>
/// <returns>UIBuilder wrapper for CheckBox. / CheckBox 的 UIBuilder 包裝實例。</returns>
inline auto CheckBox(compat::string_view label = "") -> UIBuilder<controls::CheckBox> {
    return UIBuilder<controls::CheckBox>(std::make_shared<controls::CheckBox>(label));
}

/// <summary>
/// Creates a single-line TextBox control.
/// 建立單行文字輸入框 (TextBox)。
/// </summary>
/// <param name="placeholder">Placeholder hint text view. / 佔位提示字串視圖。</param>
/// <returns>UIBuilder wrapper for TextBox. / TextBox 的 UIBuilder 包裝實例。</returns>
inline auto TextBox(compat::string_view placeholder = "") -> UIBuilder<controls::TextBox> {
    return UIBuilder<controls::TextBox>(std::make_shared<controls::TextBox>(placeholder));
}

/// <summary>
/// Creates a PictureBox control.
/// 建立圖片顯示控制項 (PictureBox)。
/// </summary>
/// <param name="image">Initial Bitmap image pointer. / 預設點陣圖影像指標。</param>
/// <returns>UIBuilder wrapper for PictureBox. / PictureBox 的 UIBuilder 包裝實例。</returns>
inline auto PictureBox(std::shared_ptr<graphics::Bitmap> image = nullptr) -> UIBuilder<controls::PictureBox> {
    return UIBuilder<controls::PictureBox>(std::make_shared<controls::PictureBox>(std::move(image)));
}

/// <summary>
/// Creates a RadioButton control.
/// 建立單選按鈕控制項 (RadioButton)。
/// </summary>
/// <param name="label">RadioButton label text view. / 單選按鈕標籤文字視圖。</param>
/// <returns>UIBuilder wrapper for RadioButton. / RadioButton 的 UIBuilder 包裝實例。</returns>
inline auto RadioButton(compat::string_view label = "") -> UIBuilder<controls::RadioButton> {
    return UIBuilder<controls::RadioButton>(std::make_shared<controls::RadioButton>(label));
}

/// <summary>
/// Creates a ProgressBar control.
/// 建立進度指示條控制項 (ProgressBar)。
/// </summary>
/// <param name="min">Minimum value. / 下限值。</param>
/// <param name="max">Maximum value. / 上限值。</param>
/// <param name="val">Initial value. / 初始值。</param>
/// <returns>UIBuilder wrapper for ProgressBar. / ProgressBar 的 UIBuilder 包裝實例。</returns>
inline auto ProgressBar(float min = 0.0f, float max = 100.0f, float val = 0.0f) -> UIBuilder<controls::ProgressBar> {
    auto pb = std::make_shared<controls::ProgressBar>();
    pb->SetMinimum(min);
    pb->SetMaximum(max);
    pb->SetValue(val);
    return UIBuilder<controls::ProgressBar>(std::move(pb));
}

/// <summary>
/// Creates a Slider control.
/// 建立數值滑桿控制項 (Slider)。
/// </summary>
/// <param name="min">Minimum value. / 下限值。</param>
/// <param name="max">Maximum value. / 上限值。</param>
/// <param name="val">Initial value. / 初始值。</param>
/// <returns>UIBuilder wrapper for Slider. / Slider 的 UIBuilder 包裝實例。</returns>
inline auto Slider(float min = 0.0f, float max = 100.0f, float val = 0.0f) -> UIBuilder<controls::Slider> {
    return UIBuilder<controls::Slider>(std::make_shared<controls::Slider>(min, max, val));
}

/// <summary>
/// Creates a ListBox control.
/// 建立清單方塊控制項 (ListBox)。
/// </summary>
/// <returns>UIBuilder wrapper for ListBox. / ListBox 的 UIBuilder 包裝實例。</returns>
inline auto ListBox() -> UIBuilder<controls::ListBox> {
    return UIBuilder<controls::ListBox>(std::make_shared<controls::ListBox>());
}

/// <summary>
/// Creates a Separator control.
/// 建立分隔線控制項 (Separator)。
/// </summary>
/// <param name="orientation">Orientation (defaults to Horizontal). / 方向 (預設為 Horizontal)。</param>
/// <returns>UIBuilder wrapper for Separator. / Separator 的 UIBuilder 包裝實例。</returns>
inline auto Separator(layout::Orientation orientation = layout::Orientation::Horizontal) -> UIBuilder<controls::Separator> {
    return UIBuilder<controls::Separator>(std::make_shared<controls::Separator>(orientation));
}

} // namespace dsl
} // namespace cppui
