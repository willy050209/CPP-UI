// filepath: src/core/UIElement.cpp
/**
 * @file UIElement.cpp
 * @brief Implementation of the UIElement class handling two-pass Measure/Arrange layout,
 *        dirty-flag propagation, MVVM DataContext lookup, and routed event dispatch.
 *        UIElement 類別實作檔，負責雙階段 Measure/Arrange 佈局管線、髒標記冒泡、
 *        MVVM DataContext 繼承查詢與路由事件派發。
 */

#include "ui/core/UIElement.hpp"
#include "compat/Compat.hpp"
#include "ui/input/EventRoute.hpp"
#include "compat/Compat.hpp"
#include "ui/input/FocusManager.hpp"
#include "compat/Compat.hpp"
#include "ui/input/InputManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace cppui {
namespace core {

namespace {

// Upper layout clamp bound substituting infinity / 取代無窮大之排版上限常數
constexpr float kMaxLayoutBound = 1000000.0f;

/// <summary>
/// Sanitizes a floating-point dimension to be finite and non-negative.
/// 消毒浮點數尺寸，將 NaN 或負值正規化為 0.0f，並將無限大夾限為安全上限。
/// </summary>
/// <param name="value">Input dimension value. / 輸入尺寸數值。</param>
/// <returns>Sanitized non-negative finite float. / 消毒後之非負有限浮點數。</returns>
COMPAT_NODISCARD auto SanitizeNonNegativeFinite(const float value) noexcept -> float {
    if (std::isnan(value) || value < 0.0f) {
        return 0.0f;
    }
    if (std::isinf(value)) {
        return kMaxLayoutBound;
    }
    return value;
}

/// <summary>
/// Sanitizes a floating-point coordinate to be finite.
/// 消毒浮點數座標，將 NaN 或無限大正規化為 0.0f。
/// </summary>
/// <param name="value">Input coordinate value. / 輸入座標數值。</param>
/// <returns>Sanitized finite float. / 消毒後之有限浮點數。</returns>
COMPAT_NODISCARD auto SanitizeFinite(const float value) noexcept -> float {
    if (std::isnan(value) || std::isinf(value)) {
        return 0.0f;
    }
    return value;
}

/// <summary>
/// Sanitizes an available Size against NaN, negative values, and infinity.
/// 針對 NaN、負值與無窮大消毒可用尺寸 Size。
/// </summary>
/// <param name="size">Input Size. / 輸入尺寸。</param>
/// <returns>Sanitized Size. / 消毒後之尺寸。</returns>
COMPAT_NODISCARD auto SanitizeAvailableSize(const Size& size) noexcept -> Size {
    return Size(
        SanitizeNonNegativeFinite(size.width),
        SanitizeNonNegativeFinite(size.height)
    );
}

/// <summary>
/// Sanitizes a final Rect against NaN, negative dimensions, and infinity.
/// 針對 NaN、負尺寸與無窮大消毒最終佈局矩形 Rect。
/// </summary>
/// <param name="rect">Input Rect. / 輸入矩形。</param>
/// <returns>Sanitized Rect. / 消毒後之矩形。</returns>
COMPAT_NODISCARD auto SanitizeFinalRect(const Rect& rect) noexcept -> Rect {
    return Rect(
        SanitizeFinite(rect.x),
        SanitizeFinite(rect.y),
        SanitizeNonNegativeFinite(rect.width),
        SanitizeNonNegativeFinite(rect.height)
    );
}

/// <summary>
/// Pure helper computing horizontal arrangement X offset from alignment mode.
/// 純函數：根據水平對齊模式計算排列 X 軸偏移量。
/// </summary>
/// <param name="alignment">Horizontal alignment mode. / 水平對齊方式。</param>
/// <param name="margin">Element margin. / 元件外邊距。</param>
/// <param name="finalWidth">Total final slot width. / 分配總寬度。</param>
/// <param name="availWidth">Available content width. / 可用內容寬度。</param>
/// <param name="arrangeWidth">Arranged element width. / 實際排列寬度。</param>
/// <returns>Computed X offset. / 計算後之 X 軸偏移。</returns>
COMPAT_NODISCARD auto ComputeHorizontalOffset(
    const layout::HorizontalAlignment alignment,
    const Thickness& margin,
    const float finalWidth,
    const float availWidth,
    const float arrangeWidth
) noexcept -> float {
    switch (alignment) {
        case layout::HorizontalAlignment::Center:
            return margin.left + (availWidth - arrangeWidth) * 0.5f;
        case layout::HorizontalAlignment::Right:
            return finalWidth - margin.right - arrangeWidth;
        case layout::HorizontalAlignment::Left:
        case layout::HorizontalAlignment::Stretch:
        default:
            return margin.left;
    }
}

/// <summary>
/// Pure helper computing vertical arrangement Y offset from alignment mode.
/// 純函數：根據垂直對齊模式計算排列 Y 軸偏移量。
/// </summary>
/// <param name="alignment">Vertical alignment mode. / 垂直對齊方式。</param>
/// <param name="margin">Element margin. / 元件外邊距。</param>
/// <param name="finalHeight">Total final slot height. / 分配總高度。</param>
/// <param name="availHeight">Available content height. / 可用內容高度。</param>
/// <param name="arrangeHeight">Arranged element height. / 實際排列高度。</param>
/// <returns>Computed Y offset. / 計算後之 Y 軸偏移。</returns>
COMPAT_NODISCARD auto ComputeVerticalOffset(
    const layout::VerticalAlignment alignment,
    const Thickness& margin,
    const float finalHeight,
    const float availHeight,
    const float arrangeHeight
) noexcept -> float {
    switch (alignment) {
        case layout::VerticalAlignment::Center:
            return margin.top + (availHeight - arrangeHeight) * 0.5f;
        case layout::VerticalAlignment::Bottom:
            return finalHeight - margin.bottom - arrangeHeight;
        case layout::VerticalAlignment::Top:
        case layout::VerticalAlignment::Stretch:
        default:
            return margin.top;
    }
}

/// <summary>
/// Iterates all visible child UIElements using a declarative ranges pipeline.
/// 使用宣告式 ranges 管線走訪所有可見的子 UIElement。
/// </summary>
/// <typeparam name="TFunc">Callable accepting UIElement*. / 接受 UIElement* 之可呼叫物件。</typeparam>
/// <param name="children">Visual children container. / 視覺子節點容器。</param>
/// <param name="func">Callback invoked per visible UIElement child. / 針對每個可見子 UIElement 呼叫的函式。</param>
template <typename TFunc>
auto ForEachVisibleUIElement(
    const std::vector<std::shared_ptr<Visual>>& children,
    TFunc&& func
) -> void {
    for (const std::shared_ptr<Visual>& childVisual : children) {
        auto* const childUI = dynamic_cast<UIElement*>(childVisual.get());
        if (childUI != nullptr && childUI->IsVisible()) {
            func(childUI);
        }
    }
}

/// <summary>
/// Attempts to cast RoutedEventArgs to TEventArgs and invoke the corresponding UIElement core hook.
/// 嘗試將 RoutedEventArgs 轉型為 TEventArgs 並呼叫對應的 UIElement 核心虛擬掛鉤。
/// </summary>
/// <typeparam name="TEventArgs">Concrete event args type. / 具體事件參數型別。</typeparam>
/// <typeparam name="TMethod">UIElement member function pointer type. / UIElement 成員函式指標型別。</typeparam>
/// <param name="element">Target UIElement. / 目標 UIElement。</param>
/// <param name="e">Routed event args reference. / 路由事件參數參考。</param>
/// <param name="method">Member hook pointer to invoke. / 欲呼叫之成員掛鉤指標。</param>
template <typename TEventArgs, typename TMethod>
auto TryDispatchCore(
    UIElement& element,
    input::RoutedEventArgs& e,
    const TMethod method
) -> void {
    if (auto* const typedArgs = dynamic_cast<TEventArgs*>(&e)) {
        (element.*method)(*typedArgs);
    }
}

/// <summary>
/// Dispatches a routed event to the matching virtual On*Core class handler.
/// 依據路由事件識別碼將事件派發至對應的 On*Core 虛擬類別處理常式。
/// </summary>
/// <param name="element">Target UIElement. / 目標 UIElement。</param>
/// <param name="eventId">Routed event identifier. / 路由事件識別碼。</param>
/// <param name="e">Routed event args reference. / 路由事件參數參考。</param>
auto DispatchCoreEvent(
    UIElement& element,
    const std::uint32_t eventId,
    input::RoutedEventArgs& e
) -> void {
    if (eventId == input::StandardEvents::PointerPressed.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerPressedCore);
    } else if (eventId == input::StandardEvents::PointerReleased.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerReleasedCore);
    } else if (eventId == input::StandardEvents::PointerMoved.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerMovedCore);
    } else if (eventId == input::StandardEvents::PointerWheel.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerWheelCore);
    } else if (eventId == input::StandardEvents::PointerEntered.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerEnteredCore);
    } else if (eventId == input::StandardEvents::PointerExited.GetId()) {
        TryDispatchCore<input::PointerEventArgs>(element, e, &UIElement::OnPointerExitedCore);
    } else if (eventId == input::StandardEvents::KeyDown.GetId()) {
        TryDispatchCore<input::KeyEventArgs>(element, e, &UIElement::OnKeyDownCore);
    } else if (eventId == input::StandardEvents::KeyUp.GetId()) {
        TryDispatchCore<input::KeyEventArgs>(element, e, &UIElement::OnKeyUpCore);
    } else if (eventId == input::StandardEvents::TextInput.GetId()) {
        TryDispatchCore<input::TextInputEventArgs>(element, e, &UIElement::OnTextInputCore);
    } else if (eventId == input::StandardEvents::ImeComposition.GetId()) {
        TryDispatchCore<input::ImeCompositionEventArgs>(element, e, &UIElement::OnImeCompositionCore);
    } else if (eventId == input::StandardEvents::GotFocus.GetId()) {
        TryDispatchCore<input::FocusEventArgs>(element, e, &UIElement::OnGotFocusCore);
    } else if (eventId == input::StandardEvents::LostFocus.GetId()) {
        TryDispatchCore<input::FocusEventArgs>(element, e, &UIElement::OnLostFocusCore);
    }
}

/// <summary>
/// Registers a typed event handler adapter onto a UIElement via AddHandler.
/// 透過 AddHandler 將具型別的事件處理常式配接並註冊至 UIElement。
/// </summary>
/// <typeparam name="TEventArgs">Concrete event args type. / 具體事件參數型別。</typeparam>
/// <typeparam name="THandler">Handler functor type. / 處理常式函式物件型別。</typeparam>
/// <param name="element">Target UIElement. / 目標 UIElement。</param>
/// <param name="routedEvent">Routed event descriptor. / 路由事件描述項。</param>
/// <param name="handler">Typed event handler. / 具型別事件處理常式。</param>
template <typename TEventArgs, typename THandler>
auto RegisterTypedHandler(
    UIElement& element,
    const input::RoutedEvent& routedEvent,
    THandler handler
) -> void {
    if (!handler) {
        return;
    }
    element.AddHandler(routedEvent, [h = std::move(handler)](input::RoutedEventArgs& e) -> void {
        if (auto* const typedArgs = dynamic_cast<TEventArgs*>(&e)) {
            h(*typedArgs);
        }
    });
}

} // namespace

UIElement::~UIElement() {
    m_lifetimeToken.Invalidate();
    m_managedConnections.clear();
    m_attachedServices.clear();
    input::FocusManager::Get().NotifyElementDestroyed(this);
    input::InputManager::Get().NotifyElementDestroyed(this);
}

auto UIElement::SetAttachedService(const std::uint32_t key, std::shared_ptr<void> service) -> void {
    for (auto it = m_attachedServices.begin(); it != m_attachedServices.end(); ++it) {
        if (it->key == key) {
            if (service) {
                it->value = std::move(service);
            } else {
                m_attachedServices.erase(it);
            }
            return;
        }
    }
    if (service) {
        AttachedServiceEntry entry;
        entry.key = key;
        entry.value = std::move(service);
        m_attachedServices.push_back(std::move(entry));
    }
}

auto UIElement::GetAttachedService(const std::uint32_t key) const noexcept -> std::shared_ptr<void> {
    for (const auto& entry : m_attachedServices) {
        if (entry.key == key) {
            return entry.value;
        }
    }
    return nullptr;
}

auto UIElement::SetMargin(const Thickness& margin) -> void {
    if (m_margin != margin) {
        m_margin = margin;
        InvalidateMeasure();
    }
}

auto UIElement::SetWidth(const float width) -> void {
    if (m_width != width) {
        m_width = width;
        InvalidateMeasure();
    }
}

auto UIElement::SetHeight(const float height) -> void {
    if (m_height != height) {
        m_height = height;
        InvalidateMeasure();
    }
}

auto UIElement::SetAutoSize(const bool autoSize) -> void {
    if (m_autoSize != autoSize) {
        m_autoSize = autoSize;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto UIElement::SetMinWidth(const float minWidth) -> void {
    if (m_minWidth != minWidth) {
        m_minWidth = minWidth;
        InvalidateMeasure();
    }
}

auto UIElement::SetMaxWidth(const float maxWidth) -> void {
    if (m_maxWidth != maxWidth) {
        m_maxWidth = maxWidth;
        InvalidateMeasure();
    }
}

auto UIElement::SetMinHeight(const float minHeight) -> void {
    if (m_minHeight != minHeight) {
        m_minHeight = minHeight;
        InvalidateMeasure();
    }
}

auto UIElement::SetMaxHeight(const float maxHeight) -> void {
    if (m_maxHeight != maxHeight) {
        m_maxHeight = maxHeight;
        InvalidateMeasure();
    }
}

auto UIElement::SetHorizontalAlignment(const layout::HorizontalAlignment alignment) -> void {
    if (m_horizontalAlignment != alignment) {
        m_horizontalAlignment = alignment;
        InvalidateArrange();
    }
}

auto UIElement::SetVerticalAlignment(const layout::VerticalAlignment alignment) -> void {
    if (m_verticalAlignment != alignment) {
        m_verticalAlignment = alignment;
        InvalidateArrange();
    }
}

auto UIElement::SetVisibility(const layout::Visibility visibility) -> void {
    if (m_visibility != visibility) {
        m_visibility = visibility;
        SetVisible(visibility == layout::Visibility::Visible);
        InvalidateMeasure();
    }
}

auto UIElement::GetParentUIElement() const noexcept -> UIElement* {
    return dynamic_cast<UIElement*>(GetVisualParent());
}

auto UIElement::InvalidateMeasure() -> void {
    if (!m_isMeasureValid) {
        return;
    }
    m_isMeasureValid = false;
    m_isArrangeValid = false;

    // Tail-recursively propagate dirty state up the parent chain
    // 沿父節點鏈尾遞迴向上冒泡髒標記
    if (auto* const parent = GetParentUIElement()) {
        parent->InvalidateMeasure();
    }
}

auto UIElement::InvalidateArrange() -> void {
    if (!m_isArrangeValid) {
        return;
    }
    m_isArrangeValid = false;

    // Tail-recursively propagate arrange invalidation up the parent chain
    // 沿父節點鏈尾遞迴向上冒泡排列髒標記
    if (auto* const parent = GetParentUIElement()) {
        parent->InvalidateArrange();
    }
}

auto UIElement::InvalidateVisual() -> void {
    m_isVisualValid = false;
}

auto UIElement::Measure(const Size availableSize) -> void {
    if (m_visibility == layout::Visibility::Collapsed) {
        m_desiredSize = Size(0.0f, 0.0f);
        m_isMeasureValid = true;
        return;
    }

    // Sanitize against NaN and infinity / 消毒與非數值防護 (NaN / Infinity)
    const Size sanitizedSize = SanitizeAvailableSize(availableSize);

    if (m_isMeasureValid && sanitizedSize == m_previousAvailableSize) {
        // Cache hit / 快取命中
        return;
    }

    // Subtract margin space / 扣除 Margin 保留空間
    const float marginW = m_margin.Horizontal();
    const float marginH = m_margin.Vertical();
    const float rawAvailW = std::max(0.0f, sanitizedSize.width - marginW);
    const float rawAvailH = std::max(0.0f, sanitizedSize.height - marginH);

    // Apply explicit Width / Height constraints / 套用明確 Width / Height 約束
    const float constrainedW = (m_width >= 0.0f) ? std::min(rawAvailW, m_width) : rawAvailW;
    const float constrainedH = (m_height >= 0.0f) ? std::min(rawAvailH, m_height) : rawAvailH;

    // Apply Min/Max bounds / 套用 Min/Max 約束
    const float contentAvailableW = compat::clamp(constrainedW, m_minWidth, m_maxWidth);
    const float contentAvailableH = compat::clamp(constrainedH, m_minHeight, m_maxHeight);

    // Invoke derived measurement hook and sanitize result / 呼叫內容測量自訂點並消毒結果
    const Size rawContentSize = MeasureOverride(Size(contentAvailableW, contentAvailableH));
    const Size unconstrainedContentSize = SanitizeAvailableSize(rawContentSize);

    // Combine explicit sizing with measured content sizing / 結合明確尺寸與測量尺寸
    const float combinedW = (!m_autoSize && m_width >= 0.0f) ? m_width : unconstrainedContentSize.width;
    const float combinedH = (!m_autoSize && m_height >= 0.0f) ? m_height : unconstrainedContentSize.height;

    // Re-clamp against Min/Max constraints / 再次約束於 Min/Max
    const float finalContentW = compat::clamp(combinedW, m_minWidth, m_maxWidth);
    const float finalContentH = compat::clamp(combinedH, m_minHeight, m_maxHeight);

    // Cache DesiredSize including margin / 快取 DesiredSize (包含 Margin)
    m_desiredSize = Size(finalContentW + marginW, finalContentH + marginH);
    m_previousAvailableSize = sanitizedSize;
    m_isMeasureValid = true;
    m_isArrangeValid = false;
}

auto UIElement::Arrange(const Rect finalRect) -> void {
    if (m_visibility == layout::Visibility::Collapsed) {
        m_renderBounds = Rect(0.0f, 0.0f, 0.0f, 0.0f);
        SetVisualOffset(Point(0.0f, 0.0f));
        SetVisualBounds(Rect(0.0f, 0.0f, 0.0f, 0.0f));
        m_isArrangeValid = true;
        return;
    }

    // Sanitize against NaN and infinity / 消毒與非數值防護 (NaN / Infinity)
    const Rect sanitizedRect = SanitizeFinalRect(finalRect);

    if (m_isArrangeValid && sanitizedRect == m_previousFinalRect) {
        // Cache hit / 快取命中
        return;
    }

    // Subtract margin geometry / 扣除 Margin 幾何
    const float marginW = m_margin.Horizontal();
    const float marginH = m_margin.Vertical();
    const float availW = std::max(0.0f, sanitizedRect.width - marginW);
    const float availH = std::max(0.0f, sanitizedRect.height - marginH);

    // Compute target content dimensions / 計算內容目標寬高
    const float contentDesiredW = std::max(0.0f, m_desiredSize.width - marginW);
    const float contentDesiredH = std::max(0.0f, m_desiredSize.height - marginH);

    const float baseArrangeW = (!m_autoSize && m_width >= 0.0f) ? m_width : contentDesiredW;
    const float baseArrangeH = (!m_autoSize && m_height >= 0.0f) ? m_height : contentDesiredH;

    const float stretchedW = (m_horizontalAlignment == layout::HorizontalAlignment::Stretch && m_width < 0.0f)
        ? availW
        : std::min(availW, baseArrangeW);
    const float stretchedH = (m_verticalAlignment == layout::VerticalAlignment::Stretch && m_height < 0.0f)
        ? availH
        : std::min(availH, baseArrangeH);

    const float arrangeW = compat::clamp(stretchedW, m_minWidth, m_maxWidth);
    const float arrangeH = compat::clamp(stretchedH, m_minHeight, m_maxHeight);

    // Compute aligned offsets / 根據對齊模式計算偏移量
    const float offsetX = ComputeHorizontalOffset(
        m_horizontalAlignment, m_margin, sanitizedRect.width, availW, arrangeW
    );
    const float offsetY = ComputeVerticalOffset(
        m_verticalAlignment, m_margin, sanitizedRect.height, availH, arrangeH
    );

    const float finalX = sanitizedRect.x + offsetX;
    const float finalY = sanitizedRect.y + offsetY;

    m_renderBounds = Rect(finalX, finalY, arrangeW, arrangeH);
    SetVisualOffset(Point(finalX, finalY));
    SetVisualBounds(Rect(0.0f, 0.0f, arrangeW, arrangeH));

    // Dispatch to derived ArrangeOverride / 派發給子類別 ArrangeOverride
    ArrangeOverride(Size(arrangeW, arrangeH));

    m_previousFinalRect = sanitizedRect;
    if (m_isMeasureValid) {
        m_isArrangeValid = true;
    }
}

auto UIElement::MeasureOverride(const Size availableSize) -> Size {
    // Default implementation: measure all visible UIElement children and take maximum bounds
    // 預設實作：測量所有可見的 UIElement 子視覺節點並取最大邊界
    float maxW = 0.0f;
    float maxH = 0.0f;
    ForEachVisibleUIElement(m_visualChildren, [availableSize, &maxW, &maxH](UIElement* const childUI) -> void {
        childUI->Measure(availableSize);
        const Size desired = childUI->GetDesiredSize();
        maxW = std::max(maxW, desired.width);
        maxH = std::max(maxH, desired.height);
    });
    return Size(maxW, maxH);
}

auto UIElement::ArrangeOverride(const Size finalSize) -> void {
    // Default implementation: arrange all visible UIElement children into full finalSize
    // 預設實作：將所有可見的 UIElement 子節點直接排滿 finalSize
    const Rect childRect(0.0f, 0.0f, finalSize.width, finalSize.height);
    ForEachVisibleUIElement(m_visualChildren, [&childRect](UIElement* const childUI) -> void {
        childUI->Arrange(childRect);
    });
}

auto UIElement::AddHandler(
    const input::RoutedEvent& routedEvent,
    RoutedEventHandler handler,
    const bool handledEventsToo
) -> void {
    if (!handler) {
        return;
    }
    m_eventHandlers.emplace_back(routedEvent.GetId(), std::move(handler), handledEventsToo);
}

auto UIElement::RemoveHandler(const input::RoutedEvent& routedEvent) -> void {
    const std::uint32_t id = routedEvent.GetId();
    m_eventHandlers.erase(
        std::remove_if(
            m_eventHandlers.begin(),
            m_eventHandlers.end(),
            [id](const HandlerEntry& entry) noexcept -> bool {
                return entry.eventId == id;
            }
        ),
        m_eventHandlers.end()
    );
}

auto UIElement::RaiseEvent(input::RoutedEventArgs& e) -> void {
    const auto* const routedEvent = e.GetRoutedEvent();
    if (routedEvent == nullptr) {
        return;
    }
    input::EventRoute route(this);
    if (routedEvent->GetStrategy() == input::RoutingStrategy::Direct) {
        route.DispatchDirect(*routedEvent, e);
    } else if (routedEvent->GetStrategy() == input::RoutingStrategy::Bubble) {
        route.DispatchBubble(*routedEvent, e);
    } else {
        route.DispatchTunnel(*routedEvent, e);
    }
}

auto UIElement::RaiseEventInternal(
    const input::RoutedEvent& routedEvent,
    input::RoutedEventArgs& e
) -> void {
    const std::uint32_t id = routedEvent.GetId();

    // Capture lifetime token before core handler in case handler destroys this element
    // 於核心回呼前先取得權杖，防止回呼內銷毀元件後觸發 UAF
    const LifetimeToken token = m_lifetimeToken;

    // 1. Invoke virtual class handler hook if not already handled
    // 1. 若尚未處理，呼叫虛擬掛載點
    if (!e.IsHandled()) {
        DispatchCoreEvent(*this, id, e);
    }

    if (!token.IsAlive()) {
        return;
    }

    // 2. Dispatch to registered listeners (snapshot copy prevents iterator invalidation during callbacks)
    // 2. 派發給註冊的監聽器列表 (複製一份避免回呼中修改容器引發迭代器失效)
    const auto handlersCopy = m_eventHandlers;
    for (const auto& entry : handlersCopy) {
        if (!token.IsAlive()) {
            break;
        }
        if (entry.eventId == id) {
            if (!e.IsHandled() || entry.handledEventsToo) {
                entry.handler(e);
            }
        }
    }
}

auto UIElement::OnPointerPressed(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerPressed, std::move(handler)
    );
}

auto UIElement::OnPointerReleased(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerReleased, std::move(handler)
    );
}

auto UIElement::OnPointerMoved(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerMoved, std::move(handler)
    );
}

auto UIElement::OnPointerWheel(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerWheel, std::move(handler)
    );
}

auto UIElement::OnPointerEntered(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerEntered, std::move(handler)
    );
}

auto UIElement::OnPointerExited(PointerEventHandler handler) -> void {
    RegisterTypedHandler<input::PointerEventArgs>(
        *this, input::StandardEvents::PointerExited, std::move(handler)
    );
}

auto UIElement::OnKeyDown(KeyEventHandler handler) -> void {
    RegisterTypedHandler<input::KeyEventArgs>(
        *this, input::StandardEvents::KeyDown, std::move(handler)
    );
}

auto UIElement::OnKeyUp(KeyEventHandler handler) -> void {
    RegisterTypedHandler<input::KeyEventArgs>(
        *this, input::StandardEvents::KeyUp, std::move(handler)
    );
}

auto UIElement::OnTextInput(TextInputEventHandler handler) -> void {
    RegisterTypedHandler<input::TextInputEventArgs>(
        *this, input::StandardEvents::TextInput, std::move(handler)
    );
}

auto UIElement::OnImeComposition(ImeCompositionEventHandler handler) -> void {
    RegisterTypedHandler<input::ImeCompositionEventArgs>(
        *this, input::StandardEvents::ImeComposition, std::move(handler)
    );
}

auto UIElement::OnGotFocus(FocusEventHandler handler) -> void {
    RegisterTypedHandler<input::FocusEventArgs>(
        *this, input::StandardEvents::GotFocus, std::move(handler)
    );
}

auto UIElement::OnLostFocus(FocusEventHandler handler) -> void {
    RegisterTypedHandler<input::FocusEventArgs>(
        *this, input::StandardEvents::LostFocus, std::move(handler)
    );
}

auto UIElement::HitTest(const Point localPoint) -> Visual* {
    if (!m_isHitTestVisible) {
        return nullptr;
    }
    return Visual::HitTest(localPoint);
}

auto UIElement::SetFocusedInternal(const bool focused) noexcept -> void {
    if (m_isFocused != focused) {
        m_isFocused = focused;
        InvalidateVisual();
    }
}

auto UIElement::GetDataContext() const -> std::shared_ptr<void> {
    if (m_dataContext) {
        return m_dataContext;
    }
    // Tail-recursively climb the UIElement visual hierarchy for inherited DataContext
    // 沿 UIElement 視覺樹向上尾遞迴繼承查詢 DataContext
    if (const auto* const parent = GetParentUIElement()) {
        return parent->GetDataContext();
    }
    return nullptr;
}

auto UIElement::SetDataContext(std::shared_ptr<void> dataContext) -> void {
    m_dataContext = std::move(dataContext);
}

} // namespace core
} // namespace cppui
