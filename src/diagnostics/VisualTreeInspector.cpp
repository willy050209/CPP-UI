// filepath: src/diagnostics/VisualTreeInspector.cpp
/**
 * @file VisualTreeInspector.cpp
 * @brief Implements VisualTreeInspector (F12 DevTools) using Pimpl encapsulation,
 *        declarative visual tree traversal, and geometry HUD overlay rendering.
 *        實作視覺樹診斷器與 F12 DevTools 控制項檢查工具（採用 Pimpl 封裝）。
 */

#include "ui/diagnostics/VisualTreeInspector.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/text/Font.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <typeinfo>
#include <utility>

namespace cppui {
namespace diagnostics {

namespace {

// Recursively traverses the visual tree with depth and vector accumulator / 帶深度與輸出累加器之視覺樹遞迴走訪輔助函式
static auto TraverseVisualTree(
    core::UIElement* const node,
    const std::uint32_t depth,
    std::vector<VisualNodeInfo>& out
) -> void {
    if (!node) {
        return;
    }

    VisualNodeInfo info;
    info.element = node;
    info.typeName = typeid(*node).name();
    info.bounds = node->GetVisualBounds();
    info.depth = depth;
    out.push_back(std::move(info));

    const std::size_t childCount = node->GetVisualChildrenCount();
    auto childElements = compat::views::iota(std::size_t{0}, childCount)
        | compat::views::transform([node](const std::size_t idx) noexcept -> core::UIElement* {
            return dynamic_cast<core::UIElement*>(node->GetVisualChild(idx));
        })
        | compat::views::filter([](const core::UIElement* const elem) noexcept -> bool {
            return elem != nullptr;
        });

    compat::ranges::for_each(childElements, [depth, &out](core::UIElement* const childElement) -> void {
        TraverseVisualTree(childElement, depth + 1, out);
    });
}

// Draws a translucent fill and solid four-edge highlight border around bounds / 繪製目標矩形邊界的半透明填色與四邊高亮外框
static auto DrawHighlightBox(
    rendering::DrawingContext& dc,
    const core::Rect& bounds,
    const core::Color fillColor,
    const core::Color borderColor
) -> void {
    dc.DrawRectangle(bounds, fillColor);

    const std::array<std::pair<core::Point, core::Point>, 4> edges = {{
        { core::Point(bounds.x, bounds.y),        core::Point(bounds.Right(), bounds.y) },
        { core::Point(bounds.x, bounds.Bottom()), core::Point(bounds.Right(), bounds.Bottom()) },
        { core::Point(bounds.x, bounds.y),        core::Point(bounds.x, bounds.Bottom()) },
        { core::Point(bounds.Right(), bounds.y),  core::Point(bounds.Right(), bounds.Bottom()) }
    }};

    compat::ranges::for_each(edges, [&dc, borderColor](const auto& segment) -> void {
        dc.DrawLine(segment.first, segment.second, borderColor, 2.0f);
    });
}

} // namespace

// Private Pimpl state / 私有 Pimpl 狀態
struct VisualTreeInspector::Impl final {
    bool             visible = false;
    bool             pickerMode = false;
    core::UIElement* inspectedElement = nullptr;
    core::UIElement* hoveredElement = nullptr;
};

auto VisualTreeInspector::Get() noexcept -> VisualTreeInspector& {
    static VisualTreeInspector s_instance;
    return s_instance;
}

VisualTreeInspector::VisualTreeInspector()
    : m_impl(std::make_unique<Impl>()) {
    input::InputManager::Get().SetInspectorHook(this);
}

VisualTreeInspector::~VisualTreeInspector() {
    if (input::InputManager::Get().GetInspectorHook() == this) {
        input::InputManager::Get().SetInspectorHook(nullptr);
    }
}

auto VisualTreeInspector::IsVisible() const noexcept -> bool {
    return m_impl->visible;
}

auto VisualTreeInspector::SetVisible(const bool visible) -> void {
    m_impl->visible = visible;
    if (!m_impl->visible) {
        m_impl->pickerMode = false;
        m_impl->hoveredElement = nullptr;
    }
}

auto VisualTreeInspector::Toggle() -> void {
    SetVisible(!m_impl->visible);
}

auto VisualTreeInspector::IsPickerModeEnabled() const noexcept -> bool {
    return m_impl->pickerMode;
}

auto VisualTreeInspector::EnablePickerMode(const bool enabled) -> void {
    m_impl->pickerMode = enabled;
    if (!enabled) {
        m_impl->hoveredElement = nullptr;
    }
}

auto VisualTreeInspector::SetHoveredElement(core::UIElement* const element) -> void {
    m_impl->hoveredElement = element;
}

auto VisualTreeInspector::InspectElement(core::UIElement* const element) -> void {
    m_impl->inspectedElement = element;
}

auto VisualTreeInspector::GetInspectedElement() const noexcept -> core::UIElement* {
    return m_impl->inspectedElement;
}

auto VisualTreeInspector::IsPickerActive() const noexcept -> bool {
    return m_impl->pickerMode;
}

auto VisualTreeInspector::OnMouseMove(core::UIElement* const hitUI) -> void {
    SetHoveredElement(hitUI);
}

auto VisualTreeInspector::OnMouseDown(core::UIElement* const hitUI) -> void {
    InspectElement(hitUI);
    EnablePickerMode(false);
}

auto VisualTreeInspector::OnF12Pressed(core::UIElement& root) -> void {
    if (DirtyRectTracker::Get().GetOptions().enableVisualTreeInspector) {
        Toggle();
        root.InvalidateVisual();
    }
}

auto VisualTreeInspector::BuildVisualTree(core::UIElement* const root) const -> std::vector<VisualNodeInfo> {
    std::vector<VisualNodeInfo> tree;
    if (root) {
        TraverseVisualTree(root, 0, tree);
    }
    return tree;
}

auto VisualTreeInspector::RenderOverlay(
    rendering::DrawingContext& dc,
    const float windowWidth,
    const float windowHeight
) -> void {
    if (!m_impl->visible && !m_impl->pickerMode) {
        return;
    }
    if (windowWidth <= 0.0f || windowHeight <= 0.0f) {
        return;
    }

    const text::Font hudFont("Segoe UI", 12.0f);
    const text::Font headerFont("Segoe UI", 13.0f, text::FontWeight::Bold);

    // 1. Render hovered element highlight and dimension badge in picker mode / 若處於元素吸管拾取模式，繪製懸停元素的高亮邊框與度量浮標
    if (m_impl->pickerMode && m_impl->hoveredElement) {
        const core::Rect bounds = m_impl->hoveredElement->GetVisualBounds();
        if (bounds.width > 0.0f && bounds.height > 0.0f) {
            DrawHighlightBox(dc, bounds, core::Color(0, 160, 240, 45), core::Color(0, 160, 240, 230));

            const std::string tipText = compat::format(
                "{:.1f} x {:.1f}",
                static_cast<double>(bounds.width),
                static_cast<double>(bounds.height)
            );
            const float tipY = (std::max)(4.0f, bounds.y - 20.0f);
            const core::Rect tipRect(bounds.x, tipY, 90.0f, 18.0f);
            dc.DrawRoundedRectangle(tipRect, 3.0f, core::Color(0, 120, 215, 220));
            dc.DrawText(tipText, core::Point(bounds.x + 6.0f, tipY + 2.0f), hudFont, core::Color(255, 255, 255, 255));
        }
    }

    // 2. Render solid blue selection outline for inspected element / 若有選中之元素，繪製藍色固態外框
    if (m_impl->inspectedElement) {
        const core::Rect bounds = m_impl->inspectedElement->GetVisualBounds();
        if (bounds.width > 0.0f && bounds.height > 0.0f) {
            DrawHighlightBox(dc, bounds, core::Color(0, 120, 215, 30), core::Color(0, 120, 215, 255));
        }
    }

    // 3. Render DevTools HUD diagnostic panel when visible / 若處於可見模式，繪製 DevTools 診斷面板
    if (m_impl->visible) {
        const float panelW = 280.0f;
        const float panelH = 160.0f;
        const float panelX = (std::max)(10.0f, windowWidth - panelW - 16.0f);
        const float panelY = (std::max)(10.0f, windowHeight - panelH - 16.0f);

        const core::Rect panelRect(panelX, panelY, panelW, panelH);
        dc.DrawRoundedRectangle(panelRect, 6.0f, core::Color(30, 30, 36, 235));
        dc.DrawLine(
            core::Point(panelX, panelY + 28.0f),
            core::Point(panelX + panelW, panelY + 28.0f),
            core::Color(80, 80, 90, 200),
            1.0f
        );

        // Panel header bar / 標題列
        dc.DrawText(
            "DevTools | Visual Tree Inspector [F12]",
            core::Point(panelX + 10.0f, panelY + 6.0f),
            headerFont,
            core::Color(240, 240, 245, 255)
        );

        // Picker status & inspected element details / 吸管狀態與選中元件資訊
        float lineY = panelY + 36.0f;
        const std::string pickerStatus = m_impl->pickerMode
            ? "Picker Mode: ACTIVE (Click to select)"
            : "Picker Mode: OFF (Press F12 to inspect)";
        dc.DrawText(
            pickerStatus,
            core::Point(panelX + 10.0f, lineY),
            hudFont,
            m_impl->pickerMode ? core::Color(100, 220, 255, 255) : core::Color(180, 180, 180, 255)
        );
        lineY += 22.0f;

        if (const core::UIElement* const elem = m_impl->inspectedElement) {
            std::string typeName = typeid(*elem).name();
            const std::size_t colon = typeName.rfind(':');
            if (colon != std::string::npos) {
                typeName = typeName.substr(colon + 1);
            }

            const std::string elemText = compat::format("Selected: {}", typeName);
            dc.DrawText(elemText, core::Point(panelX + 10.0f, lineY), hudFont, core::Color(255, 215, 0, 255));
            lineY += 20.0f;

            const core::Rect b = m_impl->inspectedElement->GetVisualBounds();
            const std::string boundText = compat::format(
                "Bounds: [{:.1f}, {:.1f}] {:.1f} x {:.1f}",
                static_cast<double>(b.x),
                static_cast<double>(b.y),
                static_cast<double>(b.width),
                static_cast<double>(b.height)
            );
            dc.DrawText(boundText, core::Point(panelX + 10.0f, lineY), hudFont, core::Color(220, 220, 225, 255));
            lineY += 20.0f;

            const core::Size actualSize = m_impl->inspectedElement->GetActualSize();
            const std::string sizeText = compat::format(
                "ActualSize: {:.1f} x {:.1f}",
                static_cast<double>(actualSize.width),
                static_cast<double>(actualSize.height)
            );
            dc.DrawText(sizeText, core::Point(panelX + 10.0f, lineY), hudFont, core::Color(180, 220, 180, 255));
        } else {
            dc.DrawText(
                "Selected: None (Use picker to select element)",
                core::Point(panelX + 10.0f, lineY),
                hudFont,
                core::Color(160, 160, 170, 255)
            );
        }
    }
}

} // namespace diagnostics
} // namespace cppui
