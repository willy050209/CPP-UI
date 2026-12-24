// filepath: src/controls/Control.cpp
/**
 * @file Control.cpp
 * @brief Implementation of the base Control class covering Windows Forms / WPF properties,
 *        layout constraints, hierarchy navigation, focus/capture, and rendering.
 *        基礎控制項基底類別實作，涵蓋 Windows Forms / WPF 規格對標之屬性、排版與繪圖。
 */

#include "ui/controls/Control.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "compat/Compat.hpp"
#include "ui/graphics/Graphics.hpp"
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "compat/Compat.hpp"
#include "ui/input/FocusManager.hpp"
#include "compat/Compat.hpp"
#include "ui/input/InputManager.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/Theme.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

Control::Control() {
    SetFocusable(false);

    // Attach pointer enter and leave event forwarding
    // 掛載指標進入與離開事件轉發
    OnPointerEntered([this](input::PointerEventArgs&) -> void {
        if (!m_enabled) {
            return;
        }
        if (m_mouseEnterHandler) {
            m_mouseEnterHandler();
        }
    });

    OnPointerExited([this](input::PointerEventArgs&) -> void {
        if (!m_enabled) {
            return;
        }
        if (m_mouseLeaveHandler) {
            m_mouseLeaveHandler();
        }
    });
}

Control::~Control() {
    // Automatically release mouse capture on destruction to avoid dangling capture
    // 若當前捕獲滑鼠則自動釋放，避免懸空游標捕獲
    if (HasMouseCapture()) {
        ReleaseMouseCapture();
    }
}

// --- 1. Identity & Tag / 識別與自訂資料 ---

auto Control::SetName(compat::string_view name) -> void {
    m_name = std::string(name.data(), name.size());
}

// --- 2. Text Protocol / 文字協定與同步 ---

auto Control::GetText() const noexcept -> compat::string_view {
    return m_text;
}

auto Control::SetText(compat::string_view text) -> void {
    std::string newStr(text.data(), text.size());
    if (m_text != newStr) {
        m_text = std::move(newStr);
        InvalidateMeasure();
        InvalidateVisual();
        OnTextChangedCore(m_text);
        if (m_textChangedHandler) {
            m_textChangedHandler(m_text);
        }
    }
}

// --- 3. State & Availability / 可用狀態與可見性 ---

auto Control::SetEnabled(const bool enabled) -> void {
    if (m_enabled != enabled) {
        m_enabled = enabled;
        SetFocusable(enabled);
        InvalidateVisual();
        OnEnabledChangedCore(enabled);
        if (m_enabledChangedHandler) {
            m_enabledChangedHandler(enabled);
        }
    }
}

auto Control::IsVisible() const noexcept -> bool {
    return core::Visual::IsVisible() && (GetVisibility() == layout::Visibility::Visible);
}

auto Control::SetVisible(const bool visible) -> void {
    const bool oldVisible = IsVisible();
    core::Visual::SetVisible(visible);
    SetVisibility(visible ? layout::Visibility::Visible : layout::Visibility::Collapsed);
    if (oldVisible != visible) {
        InvalidateMeasure();
        InvalidateVisual();
        OnVisibleChangedCore(visible);
        if (m_visibleChangedHandler) {
            m_visibleChangedHandler(visible);
        }
    }
}

// --- 4. Bounds & Client Area / 幾何座標、邊界與客戶區 ---

auto Control::GetRight() const noexcept -> float {
    return GetLeft() + GetSize().width;
}

auto Control::GetBottom() const noexcept -> float {
    return GetTop() + GetSize().height;
}

auto Control::GetLocation() const noexcept -> core::Point {
    if (m_isArrangeValid) {
        return core::Point(m_renderBounds.x, m_renderBounds.y);
    }
    return m_location;
}

auto Control::SetLocation(const core::Point location) -> void {
    if (m_location != location) {
        m_location = location;
        m_renderBounds.x = location.x;
        m_renderBounds.y = location.y;
        SetVisualOffset(location);
        InvalidateArrange();
        OnMoveCore(location);
        if (m_locationChangedHandler) {
            m_locationChangedHandler(location);
        }
    }
}

auto Control::GetSize() const noexcept -> core::Size {
    if (m_isArrangeValid && m_renderBounds.width > 0.0f && m_renderBounds.height > 0.0f) {
        return core::Size(m_renderBounds.width, m_renderBounds.height);
    }
    const float w = GetWidth();
    const float h = GetHeight();
    return core::Size((std::max)(0.0f, w >= 0.0f ? w : m_desiredSize.width),
                      (std::max)(0.0f, h >= 0.0f ? h : m_desiredSize.height));
}

auto Control::SetSize(const core::Size size) -> void {
    const core::Size oldSize = GetSize();
    SetWidth(size.width);
    SetHeight(size.height);
    if (oldSize != size) {
        OnResizeCore(size);
        if (m_sizeChangedHandler) {
            m_sizeChangedHandler(size);
        }
    }
}

auto Control::GetBounds() const noexcept -> core::Rect {
    const core::Point loc = GetLocation();
    const core::Size sz = GetSize();
    return core::Rect(loc, sz);
}

auto Control::SetBounds(const float x, const float y, const float width, const float height) -> void {
    SetLocation(x, y);
    SetSize(width, height);
}

auto Control::SetBounds(const core::Rect& bounds) -> void {
    SetBounds(bounds.x, bounds.y, bounds.width, bounds.height);
}

auto Control::GetClientRectangle() const noexcept -> core::Rect {
    const core::Size clientSz = GetClientSize();
    return core::Rect(0.0f, 0.0f, clientSz.width, clientSz.height);
}

auto Control::GetClientSize() const noexcept -> core::Size {
    return DeflateSize(GetSize());
}

// --- 5. Layout Constraints (Anchor & Dock) / 排版約束 ---

auto Control::SetAnchor(const AnchorStyles anchor) -> void {
    if (m_anchor != anchor) {
        m_anchor = anchor;
        InvalidateArrange();
    }
}

auto Control::SetDock(const DockStyle dock) -> void {
    if (m_dock != dock) {
        m_dock = dock;
        InvalidateArrange();
    }
}

// --- 6. Font & Style Hierarchy / 字型與環境屬性 ---

auto Control::GetFontFamily() const noexcept -> compat::string_view {
    if (m_hasExplicitFont && !m_fontFamily.empty()) {
        return compat::string_view(m_fontFamily.data(), m_fontFamily.size());
    }
    if (const auto* const parentCtrl = GetParent()) {
        return parentCtrl->GetFontFamily();
    }
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    return compat::string_view(theme.Typography().fontFamily.data(), theme.Typography().fontFamily.size());
}

auto Control::SetFontFamily(compat::string_view family) -> void {
    m_fontFamily = std::string(family.data(), family.size());
    m_hasExplicitFont = true;
    InvalidateMeasure();
    InvalidateVisual();
}

auto Control::GetFontSize() const noexcept -> float {
    if (m_hasExplicitFont && m_fontSize > 0.0f) {
        return m_fontSize;
    }
    if (const auto* const parentCtrl = GetParent()) {
        return parentCtrl->GetFontSize();
    }
    return theme::ThemeManager::Get().GetCurrentTheme().Typography().fontSizeBody;
}

auto Control::SetFontSize(const float size) -> void {
    m_fontSize = (std::max)(1.0f, size);
    m_hasExplicitFont = true;
    InvalidateMeasure();
    InvalidateVisual();
}

auto Control::GetFontWeight() const noexcept -> text::FontWeight {
    if (m_hasExplicitFont) {
        return m_fontWeight;
    }
    if (const auto* const parentCtrl = GetParent()) {
        return parentCtrl->GetFontWeight();
    }
    return text::FontWeight::Normal;
}

auto Control::SetFontWeight(const text::FontWeight weight) -> void {
    m_fontWeight = weight;
    m_hasExplicitFont = true;
    InvalidateMeasure();
    InvalidateVisual();
}

auto Control::GetFontStyle() const noexcept -> text::FontStyle {
    if (m_hasExplicitFont) {
        return m_fontStyle;
    }
    if (const auto* const parentCtrl = GetParent()) {
        return parentCtrl->GetFontStyle();
    }
    return text::FontStyle::Normal;
}

auto Control::SetFontStyle(const text::FontStyle style) -> void {
    m_fontStyle = style;
    m_hasExplicitFont = true;
    InvalidateMeasure();
    InvalidateVisual();
}

auto Control::GetFont() const -> text::FontDescriptor {
    return text::FontDescriptor(GetFontFamily(), GetFontSize(), GetFontWeight(), GetFontStyle());
}

auto Control::SetFont(const text::FontDescriptor& font) -> void {
    SetFontFamily(font.GetFamily());
    SetFontSize(font.GetSize());
    SetFontWeight(font.GetWeight());
    SetFontStyle(font.GetStyle());
}

// --- 8. Appearance & Padding / 外觀色彩與邊框 ---

auto Control::SetPadding(const core::Thickness& padding) -> void {
    if (m_padding != padding) {
        m_padding = padding;
        InvalidateMeasure();
    }
}

auto Control::SetBackground(const core::Color bg) -> void {
    m_hasExplicitBackground = true;
    if (m_background != bg) {
        m_background = bg;
        InvalidateVisual();
    }
}

auto Control::SetForeground(const core::Color fg) -> void {
    m_hasExplicitForeground = true;
    if (m_foreground != fg) {
        m_foreground = fg;
        InvalidateVisual();
    }
}

auto Control::SetBorderBrush(const core::Color brush) -> void {
    m_hasExplicitBorder = true;
    if (m_borderBrush != brush) {
        m_borderBrush = brush;
        InvalidateVisual();
    }
}

auto Control::ApplyTheme(const theme::Theme& theme) -> void {
    if (!m_hasExplicitForeground) {
        m_foreground = theme.Colors().textPrimary;
    }
    // Propagate theme tokens recursively to child controls
    // 遞迴將主題規格套用至所有子控制項
    for (const auto i : compat::views::iota(std::size_t{0}, GetVisualChildrenCount())) {
        if (auto* const childCtrl = dynamic_cast<Control*>(GetVisualChild(i))) {
            childCtrl->ApplyTheme(theme);
        }
    }
    InvalidateVisual();
}

auto Control::SetBorderThickness(const core::Thickness& thickness) -> void {
    if (m_borderThickness != thickness) {
        m_borderThickness = thickness;
        InvalidateMeasure();
    }
}

auto Control::SetCornerRadius(const float radius) -> void {
    if (m_cornerRadius != radius) {
        m_cornerRadius = (std::max)(0.0f, radius);
        InvalidateVisual();
    }
}

auto Control::DeflateSize(const core::Size size) const noexcept -> core::Size {
    const float hInset = m_padding.Horizontal() + m_borderThickness.Horizontal();
    const float vInset = m_padding.Vertical() + m_borderThickness.Vertical();
    return core::Size(
        (std::max)(0.0f, size.width - hInset),
        (std::max)(0.0f, size.height - vInset)
    );
}

auto Control::InflateSize(const core::Size size) const noexcept -> core::Size {
    const float hInset = m_padding.Horizontal() + m_borderThickness.Horizontal();
    const float vInset = m_padding.Vertical() + m_borderThickness.Vertical();
    return core::Size(size.width + hInset, size.height + vInset);
}

auto Control::RenderBackgroundAndBorder(rendering::DrawingContext& dc, const core::Rect& bounds) -> void {
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    // 1. Render background fill / 繪製背景
    if (m_background.a > 0) {
        if (m_cornerRadius > 0.5f) {
            dc.DrawRoundedRectangle(bounds, m_cornerRadius, m_background);
        } else {
            dc.DrawRectangle(bounds, m_background);
        }
    }

    // 2. Render border edges / 繪製邊框
    if (m_borderBrush.a > 0) {
        if (m_borderThickness.top > 0.0f) {
            dc.DrawLine(core::Point(bounds.x, bounds.y),
                        core::Point(bounds.Right(), bounds.y),
                        m_borderBrush, m_borderThickness.top);
        }
        if (m_borderThickness.bottom > 0.0f) {
            dc.DrawLine(core::Point(bounds.x, bounds.Bottom()),
                        core::Point(bounds.Right(), bounds.Bottom()),
                        m_borderBrush, m_borderThickness.bottom);
        }
        if (m_borderThickness.left > 0.0f) {
            dc.DrawLine(core::Point(bounds.x, bounds.y),
                        core::Point(bounds.x, bounds.Bottom()),
                        m_borderBrush, m_borderThickness.left);
        }
        if (m_borderThickness.right > 0.0f) {
            dc.DrawLine(core::Point(bounds.Right(), bounds.y),
                        core::Point(bounds.Right(), bounds.Bottom()),
                        m_borderBrush, m_borderThickness.right);
        }
    }
}

// --- 9. Hierarchy Navigation / 視覺樹與階層導航 ---

auto Control::GetParent() const noexcept -> Control* {
    core::Visual* cur = GetVisualParent();
    while (cur != nullptr) {
        if (auto* const ctrl = dynamic_cast<Control*>(cur)) {
            return ctrl;
        }
        cur = cur->GetVisualParent();
    }
    return nullptr;
}

auto Control::FindForm() const noexcept -> app::Form* {
    const core::Visual* cur = this;
    while (cur != nullptr) {
        if (const auto* const form = dynamic_cast<const app::Form*>(cur)) {
            return const_cast<app::Form*>(form);
        }
        cur = cur->GetVisualParent();
    }
    return nullptr;
}

auto Control::GetTopLevelControl() const noexcept -> Control* {
    Control* top = const_cast<Control*>(this);
    Control* parent = top->GetParent();
    while (parent != nullptr) {
        top = parent;
        parent = top->GetParent();
    }
    return top;
}

auto Control::Contains(const Control* const control) const noexcept -> bool {
    if (control == nullptr) {
        return false;
    }
    const core::Visual* cur = control->GetVisualParent();
    while (cur != nullptr) {
        if (cur == this) {
            return true;
        }
        cur = cur->GetVisualParent();
    }
    return false;
}

auto Control::GetChildControls() const -> std::vector<Control*> {
    auto result = std::vector<Control*>{};
    const std::size_t count = GetVisualChildrenCount();
    result.reserve(count);
    for (const auto i : compat::views::iota(std::size_t{0}, count)) {
        if (auto* const ctrl = dynamic_cast<Control*>(GetVisualChild(i))) {
            result.push_back(ctrl);
        }
    }
    return result;
}

// --- 10. Z-Order Management / Z-Order 圖層堆疊管理 ---

auto Control::BringToFront() -> void {
    if (auto* const parent = GetVisualParent()) {
        parent->BringVisualChildToFront(this);
        InvalidateVisual();
    }
}

auto Control::SendToBack() -> void {
    if (auto* const parent = GetVisualParent()) {
        parent->SendVisualChildToBack(this);
        InvalidateVisual();
    }
}

// --- 11. Focus & Selection / 焦點與互動選擇 ---

auto Control::Focus() -> bool {
    if (!IsFocusable() || !IsEnabled() || !IsVisible()) {
        return false;
    }
    return input::FocusManager::Get().SetFocus(this);
}

auto Control::ContainsFocus() const noexcept -> bool {
    if (IsFocused()) {
        return true;
    }
    const std::size_t count = GetVisualChildrenCount();
    return compat::ranges::any_of(compat::views::iota(std::size_t{0}, count), [this](const std::size_t i) noexcept -> bool {
        const core::Visual* const child = GetVisualChild(i);
        if (const auto* const childCtrl = dynamic_cast<const Control*>(child)) {
            return childCtrl->ContainsFocus();
        }
        if (const auto* const childElem = dynamic_cast<const core::UIElement*>(child)) {
            return childElem->IsFocused();
        }
        return false;
    });
}

// --- 12. Mouse Capture / 滑鼠指標捕獲 ---

auto Control::CaptureMouse() -> bool {
    return input::InputManager::Get().CapturePointer(this);
}

auto Control::ReleaseMouseCapture() -> void {
    input::InputManager::Get().ReleasePointerCapture(this);
}

auto Control::HasMouseCapture() const noexcept -> bool {
    return input::InputManager::Get().GetCapturedElement() == this;
}

// --- 13. Layout Lifecycle / 佈局生命週期管理 ---

auto Control::SuspendLayout() noexcept -> void {
    ++m_layoutSuspendCount;
}

auto Control::ResumeLayout(const bool performLayout) -> void {
    if (m_layoutSuspendCount > 0) {
        --m_layoutSuspendCount;
        if (m_layoutSuspendCount == 0 && (performLayout || m_isLayoutPending)) {
            m_isLayoutPending = false;
            PerformLayout();
        }
    }
}

auto Control::PerformLayout() -> void {
    InvalidateMeasure();
    InvalidateArrange();
}

// --- 14. Repaint & Refresh / 重繪與即時更新 ---

auto Control::Invalidate() -> void {
    InvalidateVisual();
}

auto Control::Invalidate([[maybe_unused]] const core::Rect& rect) -> void {
    InvalidateVisual();
}

auto Control::Update() -> void {
    if (!IsArrangeValid()) {
        InvalidateArrange();
    }
}

auto Control::Refresh() -> void {
    Invalidate();
    Update();
}

// --- 15. Graphics Interop / 圖形互操作與自訂繪製 ---

auto Control::CreateGraphics() -> std::unique_ptr<graphics::Graphics> {
    const core::Size sz = GetClientSize();
    const auto w = static_cast<std::uint32_t>((std::max)(1.0f, sz.width));
    const auto h = static_cast<std::uint32_t>((std::max)(1.0f, sz.height));
    auto bmp = std::make_shared<graphics::Bitmap>(w, h);
    return std::make_unique<graphics::Graphics>(std::move(bmp));
}

auto Control::OnPaint([[maybe_unused]] graphics::Graphics& g) -> void {
}

auto Control::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Size curSize = GetSize();
    const core::Rect bounds(0.0f, 0.0f, curSize.width, curSize.height);
    RenderBackgroundAndBorder(dc, bounds);

    // Dispatch GDI+-style unified graphics scheduler
    // GDI+ 風格統一繪圖排程派發
    graphics::Graphics g = graphics::Graphics::FromDrawingContext(dc);
    OnPaint(g);
    if (m_paintHandler) {
        m_paintHandler(g);
    }
}

// --- 16. Coordinate Conversion / 座標與矩形轉換 ---

auto Control::RectangleToScreen(const core::Rect& clientRect) const -> core::Rect {
    const core::Point p = PointToScreen(core::Point(clientRect.x, clientRect.y));
    return core::Rect(p.x, p.y, clientRect.width, clientRect.height);
}

auto Control::RectangleToClient(const core::Rect& screenRect) const -> core::Rect {
    const core::Point p = PointToClient(core::Point(screenRect.x, screenRect.y));
    return core::Rect(p.x, p.y, screenRect.width, screenRect.height);
}

// --- 17. Event Listeners / 常用事件監聽器掛載 ---

auto Control::OnClick(std::function<void()> handler) -> void {
    m_clickHandler = std::move(handler);
}

auto Control::OnDoubleClick(std::function<void()> handler) -> void {
    m_doubleClickHandler = std::move(handler);
}

auto Control::OnTextChanged(std::function<void(compat::string_view)> handler) -> void {
    m_textChangedHandler = std::move(handler);
}

auto Control::OnEnabledChanged(std::function<void(bool)> handler) -> void {
    m_enabledChangedHandler = std::move(handler);
}

auto Control::OnVisibleChanged(std::function<void(bool)> handler) -> void {
    m_visibleChangedHandler = std::move(handler);
}

auto Control::OnSizeChanged(std::function<void(core::Size)> handler) -> void {
    m_sizeChangedHandler = std::move(handler);
}

auto Control::OnLocationChanged(std::function<void(core::Point)> handler) -> void {
    m_locationChangedHandler = std::move(handler);
}

auto Control::OnMouseEnter(std::function<void()> handler) -> void {
    m_mouseEnterHandler = std::move(handler);
}

auto Control::OnMouseLeave(std::function<void()> handler) -> void {
    m_mouseLeaveHandler = std::move(handler);
}

auto Control::OnPaintHandler(std::function<void(graphics::Graphics&)> handler) -> void {
    m_paintHandler = std::move(handler);
}

// --- Protected Virtual Hooks / 衍生類別虛擬回呼點 ---

auto Control::OnClickCore() -> void {
    if (m_clickHandler) {
        m_clickHandler();
    }
}

auto Control::OnDoubleClickCore() -> void {
    if (m_doubleClickHandler) {
        m_doubleClickHandler();
    }
}

auto Control::OnTextChangedCore([[maybe_unused]] compat::string_view newText) -> void {
}

auto Control::OnEnabledChangedCore([[maybe_unused]] const bool enabled) -> void {
}

auto Control::OnVisibleChangedCore([[maybe_unused]] const bool visible) -> void {
}

auto Control::OnResizeCore([[maybe_unused]] const core::Size newSize) -> void {
}

auto Control::OnMoveCore([[maybe_unused]] const core::Point newLocation) -> void {
}

} // namespace controls
} // namespace cppui
