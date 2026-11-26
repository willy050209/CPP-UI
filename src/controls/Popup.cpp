// filepath: src/controls/Popup.cpp
/**
 * @file Popup.cpp
 * @brief Implements the Popup floating control with smart placement engine, boundary auto-flip, and light-dismiss lifecycle.
 *        實作 Popup 懸浮彈出控制項，包含智慧定位計算、邊界自動翻轉及 Light-Dismiss 生命週期管理。
 */

#include "ui/controls/Popup.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/input/InputManager.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Pure helper computing clamped popup origin with boundary auto-flip.
/// 純函數：計算套用邊界自動翻轉與視窗夾限後之彈出層起始座標。
/// </summary>
/// <param name="mode">Placement mode. / 停靠定位模式。</param>
/// <param name="targetRect">Target bounding rect in window coordinates. / 目標元件之視窗座標矩形。</param>
/// <param name="popupSize">Desired popup size. / 彈出層期望尺寸。</param>
/// <param name="windowSize">Owning window or overlay layer size. / 視窗或浮層尺寸。</param>
/// <param name="offset">Additional user offset. / 使用者自訂偏移量。</param>
/// <returns>Final clamped top-left coordinates. / 夾限後之最終左上角座標。</returns>
COMPAT_NODISCARD auto ComputePlacementOrigin(
    const PlacementMode mode,
    const core::Rect& targetRect,
    const core::Size& popupSize,
    const core::Size& windowSize,
    const core::Point& offset
) noexcept -> core::Point {
    const auto computeRaw = [&]() noexcept -> core::Point {
        switch (mode) {
            case PlacementMode::Bottom: {
                const float initialY = targetRect.y + targetRect.height + offset.y;
                // Auto-flip upward if bottom overflows and top has enough room
                // 邊界溢出自動翻轉：若下方超出且上方有足夠空間，翻轉至上方
                const float finalY = (initialY + popupSize.height > windowSize.height && targetRect.y - popupSize.height >= 0.0f)
                    ? (targetRect.y - popupSize.height - offset.y)
                    : initialY;
                return core::Point(targetRect.x + offset.x, finalY);
            }

            case PlacementMode::Top: {
                const float initialY = targetRect.y - popupSize.height - offset.y;
                // Auto-flip downward if top overflows and bottom has enough room
                // 邊界溢出自動翻轉：若上方超出且下方有空間，翻轉至下方
                const float finalY = (initialY < 0.0f && targetRect.y + targetRect.height + popupSize.height <= windowSize.height)
                    ? (targetRect.y + targetRect.height + offset.y)
                    : initialY;
                return core::Point(targetRect.x + offset.x, finalY);
            }

            case PlacementMode::Right: {
                const float initialX = targetRect.x + targetRect.width + offset.x;
                // Auto-flip leftward if right overflows and left has enough room
                // 邊界溢出自動翻轉：若右方超出且左方有空間，翻轉至左方
                const float finalX = (initialX + popupSize.width > windowSize.width && targetRect.x - popupSize.width >= 0.0f)
                    ? (targetRect.x - popupSize.width - offset.x)
                    : initialX;
                return core::Point(finalX, targetRect.y + offset.y);
            }

            case PlacementMode::Left: {
                const float initialX = targetRect.x - popupSize.width - offset.x;
                // Auto-flip rightward if left overflows and right has enough room
                // 邊界溢出自動翻轉：若左方超出且右方有空間，翻轉至右方
                const float finalX = (initialX < 0.0f && targetRect.x + targetRect.width + popupSize.width <= windowSize.width)
                    ? (targetRect.x + targetRect.width + offset.x)
                    : initialX;
                return core::Point(finalX, targetRect.y + offset.y);
            }

            case PlacementMode::Mouse:
            case PlacementMode::Custom:
            default:
                return core::Point(targetRect.x + offset.x, targetRect.y + offset.y);
        }
    };

    const core::Point raw = computeRaw();
    // Clamp within window bounds to avoid clipping outside viewport
    // 邊界限制 Clamp：防止超出視窗畫面
    return core::Point(
        compat::clamp(raw.x, 0.0f, (std::max)(0.0f, windowSize.width - popupSize.width)),
        compat::clamp(raw.y, 0.0f, (std::max)(0.0f, windowSize.height - popupSize.height))
    );
}

} // namespace

Popup::Popup() {
    SetHitTestVisible(true);
    SetVisible(false);
}

Popup::Popup(std::shared_ptr<core::UIElement> content)
    : ContentControl(std::move(content)) {
    SetHitTestVisible(true);
    SetVisible(false);
}

Popup::~Popup() {
    if (m_isOpen) {
        Close();
    }
}

auto Popup::SetPlacementTarget(core::UIElement* const target) -> void {
    m_placementTarget = target;
    if (m_isOpen) {
        UpdatePlacement();
    }
}

auto Popup::SetPlacementMode(const PlacementMode mode) noexcept -> void {
    m_placementMode = mode;
    if (m_isOpen) {
        UpdatePlacement();
    }
}

auto Popup::SetOffset(const core::Point offset) noexcept -> void {
    m_offset = offset;
    if (m_isOpen) {
        UpdatePlacement();
    }
}

auto Popup::SetHorizontalOffset(const float x) noexcept -> void {
    m_offset.x = x;
    if (m_isOpen) {
        UpdatePlacement();
    }
}

auto Popup::SetVerticalOffset(const float y) noexcept -> void {
    m_offset.y = y;
    if (m_isOpen) {
        UpdatePlacement();
    }
}

auto Popup::SetIsOpen(const bool value) -> void {
    if (m_isOpen == value) {
        return;
    }

    if (value) {
        m_isOpen = true;
        SetVisible(true);

        OverlayLayer* layer = nullptr;
        if (m_placementTarget != nullptr) {
            layer = OverlayLayer::GetOverlayLayer(m_placementTarget);
        }
        if (layer == nullptr) {
            layer = OverlayLayer::GetOverlayLayer(this);
        }

        if (layer != nullptr) {
            m_currentOverlayLayer = layer;
            m_overlayToken = layer->GetLifetimeToken();
            try {
                layer->AddFloatingElement(std::static_pointer_cast<core::UIElement>(shared_from_this()));
            } catch (const std::bad_weak_ptr&) {
                // Skip attaching to overlay if Popup is not managed by shared_ptr (e.g. stack-allocated)
                // Popup 未透過 shared_ptr 管理 (例如配置於 stack)，略過浮層裝載
            }
        }

        UpdatePlacement();
        input::InputManager::Get().RegisterOpenPopup(this, GetLifetimeToken());

        OnOpened();
        for (const auto& handler : m_openedHandlers) {
            if (handler) {
                handler(*this);
            }
        }
    } else {
        m_isOpen = false;
        SetVisible(false);

        input::InputManager::Get().UnregisterOpenPopup(this);

        if (m_currentOverlayLayer != nullptr) {
            if (m_overlayToken.IsAlive()) {
                m_currentOverlayLayer->RemoveFloatingElement(this);
            }
            m_currentOverlayLayer = nullptr;
            m_overlayToken = core::LifetimeToken{};
        }

        OnClosed();
        for (const auto& handler : m_closedHandlers) {
            if (handler) {
                handler(*this);
            }
        }
    }
}

auto Popup::UpdatePlacement() -> void {
    Measure(core::Size(10000.0f, 10000.0f));
    const core::Size desired = GetDesiredSize();
    const core::Size size(
        (desired.width <= 0.0f) ? ((GetWidth() > 0.0f) ? GetWidth() : 120.0f) : desired.width,
        (desired.height <= 0.0f) ? ((GetHeight() > 0.0f) ? GetHeight() : 36.0f) : desired.height
    );

    const core::Size windowSize =
        (m_currentOverlayLayer != nullptr && m_currentOverlayLayer->GetRenderBounds().width > 0.0f)
        ? core::Size(m_currentOverlayLayer->GetRenderBounds().width, m_currentOverlayLayer->GetRenderBounds().height)
        : core::Size(800.0f, 600.0f);

    const core::Rect targetRect = [&]() -> core::Rect {
        if (m_placementTarget == nullptr) {
            return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
        }
        const core::Point p = m_placementTarget->PointToScreen(core::Point(0.0f, 0.0f));
        const core::Rect tb = m_placementTarget->GetRenderBounds();
        const float targetW = tb.width > 0.0f ? tb.width : m_placementTarget->GetWidth();
        const float targetH = tb.height > 0.0f ? tb.height : m_placementTarget->GetHeight();
        return core::Rect(p.x, p.y, targetW, targetH);
    }();

    const core::Point origin = ComputePlacementOrigin(m_placementMode, targetRect, size, windowSize, m_offset);
    SetVisualOffset(origin);
    Arrange(core::Rect(origin, size));
}

auto Popup::AddOpenedHandler(PopupEventHandler handler) -> void {
    if (handler) {
        m_openedHandlers.push_back(std::move(handler));
    }
}

auto Popup::AddClosedHandler(PopupEventHandler handler) -> void {
    if (handler) {
        m_closedHandlers.push_back(std::move(handler));
    }
}

auto Popup::OnOpened() -> void {}

auto Popup::OnClosed() -> void {}

} // namespace controls
} // namespace cppui
