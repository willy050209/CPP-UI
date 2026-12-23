// filepath: tests/reliability_stability_test.cpp
/**
 * @file reliability_stability_test.cpp
 * @brief Unit tests verifying reliability and cross-platform stability defenses: EventRoute lifetime safety, Light-Dismiss cascade protection, LayoutManager oscillation guard, and NaN/Inf geometry sanitization.
 *        單元測試：可靠性與跨平台穩定性防禦機制驗證，涵蓋 EventRoute 生命週期保護、Light-Dismiss 迭代器防護、LayoutManager 震盪防護與 NaN/Inf 幾何消毒。
 */

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <string>
#include <system_error>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/ILightDismissable.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/pal/IClipboard.hpp"
#include "ui/dialogs/DialogCommon.hpp"
#include "ui/controls/ContextMenu.hpp"
#include "ui/controls/Popup.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/ToolTip.hpp"
#include "ui/controls/ToolTipService.hpp"

namespace cppui {
namespace test {

/// <summary>
/// Test UIElement supporting dynamic self-destruction during event dispatch.
/// 測試用動態銷毀元件，用於驗證事件派發期間自我銷毀之安全性。
/// </summary>
class SelfDestructElement : public core::UIElement {
public:
    std::shared_ptr<core::UIElement> child;
    bool handlerExecuted = false;

    SelfDestructElement() = default;
};

/// <summary>
/// Mock light-dismissable popup capable of cascading dismissal to a sibling popup.
/// 測試用相互關閉的模擬浮層，支援級聯關閉相鄰浮層。
/// </summary>
class MockPopup : public core::UIElement, public input::ILightDismissable {
public:
    explicit MockPopup(const compat::string_view name) : m_name(name) {}

    auto StaysOpen() const noexcept -> bool override { return false; }
    auto PlacementTarget() const noexcept -> core::UIElement* override { return nullptr; }

    auto SetIsOpen(const bool open) -> void override {
        m_isOpen = open;
        if (!open) {
            input::InputManager::Get().UnregisterOpenPopup(this);
            // Cascade close to sibling popup if specified
            // 級聯關閉另一個浮層 (若指定)
            if (m_siblingToClose && m_siblingToClose->m_isOpen) {
                m_siblingToClose->SetIsOpen(false);
            }
        }
    }

    auto SetSiblingToClose(MockPopup* const sibling) -> void {
        m_siblingToClose = sibling;
    }

    auto IsOpen() const noexcept -> bool { return m_isOpen; }
    auto GetName() const -> std::string { return m_name; }

private:
    std::string m_name;
    bool        m_isOpen = true;
    MockPopup*  m_siblingToClose = nullptr;
};

/// <summary>
/// Mock UIElement that invalidates measure during ArrangeOverride to trigger layout oscillation.
/// 測試用震盪排版元件（在 ArrangeOverride 中強制標記 InvalidateMeasure）。
/// </summary>
class OscillatingElement : public core::UIElement {
public:
    std::uint32_t arrangeCount = 0;
    bool shouldOscillate = true;

    auto MeasureOverride(const core::Size availableSize) -> core::Size override {
        return core::Size(std::min(availableSize.width, 100.0f), std::min(availableSize.height, 100.0f));
    }

    auto ArrangeOverride([[maybe_unused]] const core::Size finalSize) -> void override {
        arrangeCount++;
        if (shouldOscillate) {
            InvalidateMeasure();
        }
    }
};

/// <summary>
/// Tests EventRoute LifetimeToken UAF protection when elements are destroyed mid-dispatch.
/// 測試元件於事件派發中途銷毀時 EventRoute 的 LifetimeToken UAF 防護機制。
/// </summary>
static auto TestEventRouteUafProtection() -> void {
    compat::println("[Test] 1. EventRoute LifetimeToken UAF Protection...");

    // Case A: Multiple handlers on the same element; first handler destroys itself
    // 案例 A：同一元件內部多個回呼，第一次回呼直接銷毀自身
    {
        auto target = std::make_shared<SelfDestructElement>();
        [[maybe_unused]] bool secondHandlerCalled = false;

        target->OnPointerPressed([&target]([[maybe_unused]] input::PointerEventArgs& e) -> void {
            target.reset(); // Destroy self and invalidate token / 銷毀自身，觸發 Invalidate()
        });

        target->OnPointerPressed([&secondHandlerCalled]([[maybe_unused]] input::PointerEventArgs& e) -> void {
            secondHandlerCalled = true;
        });

        core::UIElement* const rawTarget = target.get();
        input::PointerEventArgs args(
            input::StandardEvents::PointerPressed,
            rawTarget,
            core::Point(10.0f, 10.0f),
            pal::RawMouseButton::Left,
            pal::KeyModifiers::None
        );

        input::EventRoute route(rawTarget);
        route.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, args);

        assert(!secondHandlerCalled);
        compat::println("  -> PASSED (Case A): Self-destructing element safely skipped second handler.");
    }

    // Case B: Parent destroys child during tunneling; subsequent tunneling skips destroyed child safely
    // 案例 B：父子結構中，父元件於隧道階段銷毀子節點，後續隧道派發安全略過已銷毀子節點
    {
        const auto root = std::make_shared<SelfDestructElement>();
        auto child = std::make_shared<SelfDestructElement>();
        root->AddVisualChild(child);
        core::UIElement* const rawChild = child.get();

        [[maybe_unused]] bool childHandlerExecuted = false;

        root->AddHandler(input::StandardEvents::PreviewPointerPressed, [&root]([[maybe_unused]] input::RoutedEventArgs& e) -> void {
            root->ClearVisualChildren(); // Destroy the sole child node / 銷毀唯一的 child 節點
        });

        child->AddHandler(input::StandardEvents::PreviewPointerPressed, [&childHandlerExecuted]([[maybe_unused]] input::RoutedEventArgs& e) -> void {
            childHandlerExecuted = true;
        });

        // Release local child shared_ptr so root holds the only reference
        // 釋放局部 child shared_ptr，使 root 成為唯一持有者
        child.reset();

        input::PointerEventArgs args(
            input::StandardEvents::PointerPressed,
            rawChild,
            core::Point(10.0f, 10.0f),
            pal::RawMouseButton::Left,
            pal::KeyModifiers::None
        );

        input::EventRoute route(rawChild);
        route.Dispatch(input::StandardEvents::PreviewPointerPressed, input::StandardEvents::PointerPressed, args);

        assert(!childHandlerExecuted);
        compat::println("  -> PASSED (Case B): Child destroyed during tunneling was safely skipped.");
    }
}

/// <summary>
/// Tests Light-Dismiss cascade dismissal without iterator invalidation.
/// 測試級聯關閉浮層時的 Light-Dismiss 迭代器失效防護機制。
/// </summary>
static auto TestLightDismissCascadeProtection() -> void {
    compat::println("[Test] 2. LightDismiss Iterator Invalidation Protection...");

    auto& im = input::InputManager::Get();
    im.ResetState();

    const auto popup1 = std::make_shared<MockPopup>("Popup1");
    const auto popup2 = std::make_shared<MockPopup>("Popup2");

    // Configure popup1 to cascade close popup2 when dismissed
    // 設定 popup1 關閉時會連帶關閉 popup2
    popup1->SetSiblingToClose(popup2.get());

    im.RegisterOpenPopup(popup1.get());
    im.RegisterOpenPopup(popup2.get());

    assert(im.GetOpenPopups().size() == 2);

    // Simulate external mouse click triggering Light-Dismiss
    // 模擬滑鼠在外部點擊觸發 Light-Dismiss
    core::UIElement root;
    pal::RawMouseEventData mouseData;
    mouseData.position = core::Point(500.0f, 500.0f);
    mouseData.button = pal::RawMouseButton::Left;
    im.ProcessMouseDown(root, mouseData, pal::KeyModifiers::None);

    // Verify both popups closed safely with no iterator crash
    // 驗證兩個浮層皆已安全關閉，且無迭代器崩潰
    assert(!popup1->IsOpen());
    assert(!popup2->IsOpen());
    assert(im.GetOpenPopups().empty());
    compat::println("  -> PASSED: Cascading popup dismissal executed without iterator invalidation.");
}

/// <summary>
/// Tests LayoutManager oscillation cycle detection and iteration limit guard.
/// 測試 LayoutManager 排版震盪循環偵測與最大迭代上限防禦。
/// </summary>
static auto TestLayoutManagerOscillationDefense() -> void {
    compat::println("[Test] 3. LayoutManager Oscillation Cycle Defense...");

    auto& lm = layout::LayoutManager::Get();
    lm.ResetStats();
    lm.SetMaxIterations(10); // Configure a small limit for testing / 設定較小的上限以便測試

    const auto root = std::make_shared<OscillatingElement>();
    root->shouldOscillate = true;

    // Trigger layout update and verify the loop terminates safely at the cap
    // 觸發排版更新，驗證迴圈是否在達到上限後安全中斷
    lm.UpdateLayout(*root, core::Size(300.0f, 300.0f));

    [[maybe_unused]] const auto stats = lm.GetStats();
    assert(stats.totalOscillations == 1);
    assert(stats.totalArranges == 10);
    assert(stats.totalMeasures == 10);

    // Restore default iteration limit
    // 恢復預設上限
    lm.SetMaxIterations(layout::LayoutManager::kDefaultMaxLayoutIterations);
    compat::println("  -> PASSED: Oscillation terminated safely at max iteration threshold.");
}

/// <summary>
/// Tests UIElement geometry sanitization against NaN and Infinity Measure/Arrange inputs.
/// 測試 UIElement 對 NaN 與 Infinity 測量及排列幾何輸入之消毒防護。
/// </summary>
static auto TestUIElementNanInfinitySanitization() -> void {
    compat::println("[Test] 4. UIElement NaN & Infinity Sanitization...");

    core::UIElement elem;
    elem.SetWidth(150.0f);
    elem.SetHeight(80.0f);

    const float nanVal = std::numeric_limits<float>::quiet_NaN();
    const float infVal = std::numeric_limits<float>::infinity();

    // Test Measure with NaN dimensions
    // 測試傳入 NaN 尺寸
    elem.Measure(core::Size(nanVal, nanVal));
    assert(!std::isnan(elem.GetDesiredSize().width));
    assert(!std::isnan(elem.GetDesiredSize().height));
    assert(elem.GetDesiredSize().width == 150.0f);
    assert(elem.GetDesiredSize().height == 80.0f);

    // Test Measure with Infinity dimensions
    // 測試傳入 Infinity 尺寸
    elem.Measure(core::Size(infVal, infVal));
    assert(!std::isinf(elem.GetDesiredSize().width));
    assert(!std::isinf(elem.GetDesiredSize().height));
    assert(elem.GetDesiredSize().width == 150.0f);

    // Test Arrange with NaN / Infinity
    // 測試 Arrange 傳入 NaN / Infinity
    elem.Arrange(core::Rect(nanVal, nanVal, infVal, infVal));
    assert(!std::isnan(elem.GetRenderBounds().x));
    assert(!std::isnan(elem.GetRenderBounds().y));
    assert(!std::isinf(elem.GetRenderBounds().width));
    assert(!std::isinf(elem.GetRenderBounds().height));

    compat::println("  -> PASSED: Geometry bounds safely sanitized against NaN and Infinity.");
}

/// <summary>
/// Tests non-throwing filesystem directory iteration using error_code.
/// 測試使用 error_code 的無例外安全檔案系統目錄遍歷邏輯。
/// </summary>
static auto TestSafeDirectoryIterationLogic() -> void {
    compat::println("[Test] 5. Safe Filesystem Non-throwing Inspection...");

    std::error_code ec;
    const auto options = compat::filesystem::directory_options::skip_permission_denied;
    // Iterate over current working directory
    // 遍歷當前工作目錄
    compat::filesystem::directory_iterator it(".", options, ec);
    const compat::filesystem::directory_iterator endIt;

    std::size_t count = 0;
    while (!ec && it != endIt) {
        std::error_code statusEc;
        const bool isDir = it->is_directory(statusEc);
        if (!statusEc && isDir) {
            count++;
        }
        it.increment(ec);
    }

    assert(!ec);
    assert(count > 0);
    compat::println("  -> PASSED: Non-throwing filesystem iteration succeeded with {} directories.", count);
}

/// <summary>
/// Tests safe Popup destruction while open without std::bad_weak_ptr or dangling registration.
/// 測試 Popup 於開啟狀態下安全銷毀，不拋出 std::bad_weak_ptr 或殘留懸空註冊。
/// </summary>
static auto TestPopupDestructionWhileOpen() -> void {
    compat::println("[Test] 6. Popup Destruction While Open Safety...");
    auto& im = input::InputManager::Get();
    im.ResetState();

    auto overlay = std::make_shared<controls::OverlayLayer>();
    const auto content = std::make_shared<controls::TextBlock>("Popup Content");
    auto popup = std::make_shared<controls::Popup>(content);
    overlay->AddFloatingElement(popup);

    popup->SetIsOpen(true);
    assert(popup->IsOpen());
    assert(im.GetOpenPopups().size() == 1);

    // Simulate parent container destruction or external holder release while Popup is open
    // Verify destructor safely calls Close() and unregisters from InputManager without std::bad_weak_ptr
    // 模擬父容器銷毀或外部持有者釋放 (Popup 於開啟狀態下被銷毀)
    // 驗證解構子安全呼叫 Close() 並從 InputManager 卸載，且不拋出 std::bad_weak_ptr
    popup.reset();
    overlay.reset();

    assert(im.GetOpenPopups().empty());
    compat::println("  -> PASSED: Popup destroyed while open safely unregistered from InputManager and OverlayLayer.");
}

/// <summary>
/// Tests InputManager automatic pruning of popups with invalidated LifetimeTokens.
/// 測試 InputManager 自動清理已失效 LifetimeToken 浮層的防禦行為。
/// </summary>
static auto TestInputManagerLifetimeTokenInvalidation() -> void {
    compat::println("[Test] 7. InputManager LifetimeToken Invalidation Defense...");
    auto& im = input::InputManager::Get();
    im.ResetState();

    const auto aliveFlag = std::make_shared<std::atomic<bool>>(true);
    core::LifetimeToken token(aliveFlag);

    const auto popup = std::make_shared<MockPopup>("TokenPopup");
    im.RegisterOpenPopup(popup.get(), token);
    assert(im.GetOpenPopups().size() == 1);

    // Invalidate the token externally
    // 從外部使權杖失效
    token.Invalidate();

    // im.GetOpenPopups() must automatically prune the dead popup
    // im.GetOpenPopups() 必須自動修剪已失效的浮層
    assert(im.GetOpenPopups().empty());

    // Process ESC key should safely prune without crash
    // 處理 ESC 鍵事件應安全清理且不發生崩潰
    core::UIElement root;
    pal::RawKeyEventData keyData;
    keyData.virtualKey = static_cast<std::uint32_t>(input::Key::Escape);
    keyData.scanCode = 1;
    keyData.isRepeat = false;
    im.ProcessKeyDown(root, keyData, pal::KeyModifiers::None);

    assert(im.GetOpenPopups().empty());
    compat::println("  -> PASSED: Dead LifetimeToken popups safely ignored and pruned.");
}

/// <summary>
/// Regression test ensuring attached properties and services never leak across ABA address reuse.
/// 回歸測試：驗證附加排版屬性與附屬服務於相同記憶體位址重用 (ABA) 時不會殘留舊狀態。
/// </summary>
static auto TestAttachedPropertyAddressReuse() -> void {
    compat::println("[Test] 8. Attached Property & Service ABA Address Reuse Defense...");

    alignas(core::UIElement) std::uint8_t storage[sizeof(core::UIElement)]{};
    auto menu = std::make_shared<controls::ContextMenu>();
    auto tip = std::make_shared<controls::ToolTip>("ReusedTip");

    // 1. Construct first instance at fixed address and populate all attached properties/services
    // 於固定位址建構第一個元件實例並設定所有附加屬性與附屬服務
    core::UIElement* const first = ::new (storage) core::UIElement();
    layout::Canvas::SetLeft(*first, 123.5f);
    layout::Canvas::SetTop(*first, 456.25f);
    layout::Grid::SetRow(*first, 3);
    layout::Grid::SetColumn(*first, 4);
    layout::Grid::SetRowSpan(*first, 2);
    layout::Grid::SetColumnSpan(*first, 5);
    controls::ContextMenuService::SetContextMenu(first, menu);
    controls::ToolTipService::SetToolTip(first, tip);
    // Repeated overwrite and clear should remain consistent
    controls::ContextMenuService::SetContextMenu(first, nullptr);
    assert(controls::ContextMenuService::GetContextMenu(first) == nullptr);
    controls::ContextMenuService::SetContextMenu(first, menu);
    controls::ToolTipService::SetToolTip(first, std::shared_ptr<controls::ToolTip>{});
    assert(controls::ToolTipService::GetToolTip(first) == nullptr);
    controls::ToolTipService::SetToolTip(first, tip);
    assert(controls::ContextMenuService::GetContextMenu(first) == menu);
    assert(controls::ToolTipService::GetToolTip(first) == tip);
    first->~UIElement();

    // 2. Construct second instance at the exact same address and verify clean defaults
    // 於完全相同位址建構第二個元件實例，確認無任何舊屬性或服務殘留
    core::UIElement* const second = ::new (storage) core::UIElement();
    assert(second == first);
    assert(layout::Canvas::GetLeft(*second) == 0.0f);
    assert(layout::Canvas::GetTop(*second) == 0.0f);
    assert(layout::Grid::GetRow(*second) == 0);
    assert(layout::Grid::GetColumn(*second) == 0);
    assert(layout::Grid::GetRowSpan(*second) == 1);
    assert(layout::Grid::GetColumnSpan(*second) == 1);
    assert(controls::ContextMenuService::GetContextMenu(second) == nullptr);
    assert(controls::ToolTipService::GetToolTip(second) == nullptr);
    second->~UIElement();

    compat::println("  -> PASSED: Zero stale attached state after ABA address reuse.");
}

} // namespace test
} // namespace cppui

/// <summary>
/// Entry point executing all reliability and stability defense unit tests.
/// 測試進入點，執行所有可靠性與穩定性防禦機制單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Reliability & Cross-Platform Stability Test ");
    compat::println("==========================================================");

    cppui::test::TestEventRouteUafProtection();
    cppui::test::TestLightDismissCascadeProtection();
    cppui::test::TestLayoutManagerOscillationDefense();
    cppui::test::TestUIElementNanInfinitySanitization();
    cppui::test::TestSafeDirectoryIterationLogic();
    cppui::test::TestPopupDestructionWhileOpen();
    cppui::test::TestInputManagerLifetimeTokenInvalidation();
    cppui::test::TestAttachedPropertyAddressReuse();

    compat::println("==========================================================");
    compat::println(" ALL RELIABILITY & STABILITY TESTS PASSED (100% SUCCESS)  ");
    compat::println("==========================================================");
    return 0;
}
