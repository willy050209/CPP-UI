// filepath: tests/popup_test.cpp
/**
 * @file popup_test.cpp
 * @brief Comprehensive unit tests for OverlayLayer, Popup, Smart Placement, Light-Dismiss, ToolTip, ContextMenu, and ComboBox controls.
 *        OverlayLayer、Popup、智慧定位引擎、Light-Dismiss、ToolTip、ContextMenu 與 ComboBox 控制項單元測試。
 */

#include <cassert>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/controls/Popup.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/ToolTip.hpp"
#include "ui/controls/ToolTipService.hpp"
#include "ui/controls/MenuItem.hpp"
#include "ui/controls/ContextMenu.hpp"
#include "ui/controls/ComboBox.hpp"
#include "ui/input/InputManager.hpp"

namespace {

/// <summary>
/// Tests Popup open/close lifecycle, events, and OverlayLayer floating element count.
/// 測試 Popup 開啟/關閉生命週期、事件觸發與 OverlayLayer 浮動元件數量。
/// </summary>
static auto TestPopupOpenCloseLifecycle() -> void {
    auto form = std::make_shared<cppui::app::Form>();
    form->SetFormSize(800, 600);

    auto btn = std::make_shared<cppui::controls::Button>("Target Button");
    btn->SetWidth(120.0f);
    btn->SetHeight(32.0f);
    form->SetContent(btn);

    auto popupContent = std::make_shared<cppui::controls::Button>("Popup Child");
    popupContent->SetWidth(100.0f);
    popupContent->SetHeight(40.0f);

    auto popup = std::make_shared<cppui::controls::Popup>(popupContent);
    popup->SetPlacementTarget(btn.get());
    popup->SetPlacementMode(cppui::controls::PlacementMode::Bottom);

    [[maybe_unused]] bool openedFired = false;
    [[maybe_unused]] bool closedFired = false;
    popup->AddOpenedHandler([&openedFired](cppui::controls::Popup&) -> void { openedFired = true; });
    popup->AddClosedHandler([&closedFired](cppui::controls::Popup&) -> void { closedFired = true; });

    assert(!popup->IsOpen());
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    // Open Popup
    // 開啟 Popup
    popup->SetIsOpen(true);
    assert(popup->IsOpen());
    assert(openedFired);
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 1);

    // Close Popup
    // 關閉 Popup
    popup->SetIsOpen(false);
    assert(!popup->IsOpen());
    assert(closedFired);
    assert(form->GetOverlayLayer()->GetFloatingElementCount() == 0);

    compat::println("[PASS] TestPopupOpenCloseLifecycle");
}

/// <summary>
/// Tests automatic placement flipping and viewport edge clamping in SmartPlacementEngine.
/// 測試智慧定位引擎的自動翻轉與視窗邊緣鎖定夾緊行為。
/// </summary>
static auto TestSmartPlacementEngineAutoFlip() -> void {
    auto form = std::make_shared<cppui::app::Form>();
    form->SetFormSize(800, 600);

    auto btn = std::make_shared<cppui::controls::Button>("Bottom Button");
    btn->SetWidth(100.0f);
    btn->SetHeight(30.0f);
    // Place button near the bottom of the window (y = 550, height = 30 -> bottom = 580)
    // 將按鈕放置在靠近視窗底部的位置 (y = 550, height = 30 -> bottom = 580)
    btn->SetVisualOffset(cppui::core::Point(50.0f, 550.0f));
    form->SetContent(btn);

    auto popupContent = std::make_shared<cppui::controls::Button>("Popup Content");
    popupContent->SetWidth(100.0f);
    popupContent->SetHeight(60.0f);

    auto popup = std::make_shared<cppui::controls::Popup>(popupContent);
    popup->SetWidth(100.0f);
    popup->SetHeight(60.0f);
    popup->SetPlacementTarget(btn.get());
    popup->SetPlacementMode(cppui::controls::PlacementMode::Bottom);

    // Space below: 600 - 580 = 20px < 60px; space above: 550px >= 60px
    // Should auto-flip above (y = 550 - 60 = 490px)
    // 下方空間：600 - 580 = 20px < 60px，上方空間：550px >= 60px
    // 應自動翻轉至上方 (y = 550 - 60 = 490px)
    popup->SetIsOpen(true);
    assert(popup->IsOpen());
    assert(popup->GetVisualOffset().y == 490.0f);

    popup->SetIsOpen(false);

    // Horizontal right-edge clamp test: place button near right edge (x = 750, width = 100)
    // 水平右側 Clamp 測試：將按鈕放置在靠右邊緣 (x = 750, width = 100)
    btn->SetVisualOffset(cppui::core::Point(750.0f, 100.0f));
    popup->SetPlacementMode(cppui::controls::PlacementMode::Bottom);
    popup->SetIsOpen(true);

    // Window width 800, Popup width 100 -> max X should be clamped to 700
    // 視窗寬度 800，Popup 寬度 100，最大 X 應被鎖定於 700
    assert(popup->GetVisualOffset().x <= 700.0f);

    popup->SetIsOpen(false);

    compat::println("[PASS] TestSmartPlacementEngineAutoFlip");
}

/// <summary>
/// Tests Light-Dismiss behavior on external pointer clicks and StaysOpen preservation.
/// 測試外部指標點擊時的 Light-Dismiss 自動關閉與 StaysOpen 保持開啟行為。
/// </summary>
static auto TestLightDismissExternalPointer() -> void {
    auto form = std::make_shared<cppui::app::Form>();
    form->SetFormSize(800, 600);

    auto btn = std::make_shared<cppui::controls::Button>("Button");
    btn->SetWidth(100.0f);
    btn->SetHeight(30.0f);
    btn->SetVisualOffset(cppui::core::Point(50.0f, 50.0f));
    form->SetContent(btn);

    auto popup = std::make_shared<cppui::controls::Popup>(std::make_shared<cppui::controls::Button>("Inside"));
    popup->SetWidth(80.0f);
    popup->SetHeight(40.0f);
    popup->SetPlacementTarget(btn.get());
    popup->SetStaysOpen(false);

    popup->SetIsOpen(true);
    assert(popup->IsOpen());

    // Simulate external click at (400, 400), outside both button and Popup
    // 模擬外部點擊 (座標 400, 400，完全落在按鈕與 Popup 之外)
    cppui::pal::RawMouseEventData mouseData;
    mouseData.position = cppui::core::Point(400.0f, 400.0f);
    mouseData.button = cppui::pal::RawMouseButton::Left;
    mouseData.clickCount = 1;
    cppui::input::InputManager::Get().ProcessMouseDown(*form, mouseData, cppui::pal::KeyModifiers::None);

    // Should trigger Light-Dismiss automatically
    // 應自動觸發 Light-Dismiss 收合
    assert(!popup->IsOpen());

    // Test StaysOpen == true mode: external clicks must not dismiss
    // 測試 StaysOpen == true 模式：點擊外部不應收合
    popup->SetStaysOpen(true);
    popup->SetIsOpen(true);
    assert(popup->IsOpen());

    cppui::input::InputManager::Get().ProcessMouseDown(*form, mouseData, cppui::pal::KeyModifiers::None);
    assert(popup->IsOpen());

    popup->SetIsOpen(false);

    compat::println("[PASS] TestLightDismissExternalPointer");
}

/// <summary>
/// Tests Light-Dismiss behavior when pressing the Escape key.
/// 測試按下 ESC 鍵時的 Light-Dismiss 自動收合行為。
/// </summary>
static auto TestLightDismissEscapeKey() -> void {
    auto form = std::make_shared<cppui::app::Form>();
    form->SetFormSize(800, 600);

    auto popup = std::make_shared<cppui::controls::Popup>(std::make_shared<cppui::controls::Button>("Content"));
    popup->SetPlacementTarget(form.get());
    popup->SetIsOpen(true);
    assert(popup->IsOpen());

    // Simulate pressing the ESC key
    // 模擬按下 ESC 鍵
    cppui::pal::RawKeyEventData keyData;
    keyData.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::Escape);
    keyData.scanCode = 1;
    keyData.isRepeat = false;
    cppui::input::InputManager::Get().ProcessKeyDown(*form, keyData, cppui::pal::KeyModifiers::None);

    // Should dismiss automatically
    // 應自動收合
    assert(!popup->IsOpen());

    compat::println("[PASS] TestLightDismissEscapeKey");
}

/// <summary>
/// Tests ComboBox item population, selection tracking, and dropdown open/close state.
/// 測試 ComboBox 項目新增、選取索引變更事件與下拉選單開關狀態。
/// </summary>
static auto TestComboBoxDropdownSelection() -> void {
    auto combo = std::make_shared<cppui::controls::ComboBox>();
    combo->SetWidth(150.0f);
    combo->SetHeight(32.0f);

    combo->AddItem("C++14");
    combo->AddItem("C++17");
    combo->AddItem("C++20");
    combo->AddItem("C++23");

    assert(combo->GetItemCount() == 4);
    assert(combo->GetSelectedIndex() == 0);
    assert(combo->GetSelectedItem() == "C++14");

    [[maybe_unused]] std::int32_t selectedIndexRecorded = -1;
    combo->AddSelectionChangedHandler([&selectedIndexRecorded](cppui::controls::ComboBox&, const std::int32_t idx) -> void {
        selectedIndexRecorded = idx;
    });

    combo->SetSelectedIndex(2);
    assert(combo->GetSelectedIndex() == 2);
    assert(combo->GetSelectedItem() == "C++20");
    assert(selectedIndexRecorded == 2);

    assert(!combo->IsDropDownOpen());
    combo->SetIsDropDownOpen(true);
    assert(combo->IsDropDownOpen());

    combo->SetIsDropDownOpen(false);
    assert(!combo->IsDropDownOpen());

    compat::println("[PASS] TestComboBoxDropdownSelection");
}

/// <summary>
/// Tests ContextMenu and MenuItem hierarchical submenus and click trigger callbacks.
/// 測試 ContextMenu 與 MenuItem 子選單階層結構與點擊觸發回呼。
/// </summary>
static auto TestContextMenuAndMenuItemHierarchy() -> void {
    auto menu = std::make_shared<cppui::controls::ContextMenu>();
    auto itemFile = std::make_shared<cppui::controls::MenuItem>("File");
    auto itemEdit = std::make_shared<cppui::controls::MenuItem>("Edit");

    auto itemNew = std::make_shared<cppui::controls::MenuItem>("New");
    auto itemOpen = std::make_shared<cppui::controls::MenuItem>("Open");
    itemFile->AddMenuItem(itemNew);
    itemFile->AddMenuItem(itemOpen);

    assert(itemFile->HasSubmenu());
    assert(itemFile->GetSubmenuItems().size() == 2);
    assert(!itemEdit->HasSubmenu());

    menu->AddMenuItem(itemFile);
    menu->AddMenuItem(itemEdit);
    assert(menu->GetMenuItemCount() == 2);

    [[maybe_unused]] bool clicked = false;
    itemOpen->AddClickHandler([&clicked](cppui::controls::MenuItem&) -> void {
        clicked = true;
    });

    itemOpen->TriggerClick();
    assert(clicked);

    compat::println("[PASS] TestContextMenuAndMenuItemHierarchy");
}

/// <summary>
/// Tests fail-fast invalid_argument checks on OverlayLayer, ToolTipService, ContextMenu, and MenuItem.
/// 測試 OverlayLayer、ToolTipService、ContextMenu 與 MenuItem 對空指標參數的 Fail-Fast 防護。
/// </summary>
static auto TestDefensiveNullParameters() -> void {
    cppui::controls::OverlayLayer layer;
    [[maybe_unused]] bool caught = false;
    try {
        layer.AddFloatingElement(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        layer.RemoveFloatingElement(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        cppui::controls::ToolTipService::SetToolTip(nullptr, "test");
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        cppui::controls::ContextMenuService::SetContextMenu(nullptr, nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        cppui::controls::ContextMenu menu;
        menu.AddMenuItem(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    caught = false;
    try {
        cppui::controls::MenuItem item("Test");
        item.AddMenuItem(nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);

    compat::println("[PASS] TestDefensiveNullParameters");
}

/// <summary>
/// Covers ToolTipService lifecycle/events and Popup placement, auto-flip,
/// open-state mutators, empty/null-target fallbacks, and stack-allocated destruction.
/// 覆蓋 ToolTipService 生命週期/事件與 Popup 各定位模式、自動翻轉、開啟中更新與堆疊解構分支。
/// </summary>
static auto TestToolTipAndPopupBranchCoverage() -> void {
    // 1. ToolTipService null guards & full lifecycle
    bool threwNullToolTipPtr = false;
    try {
        cppui::controls::ToolTipService::SetToolTip(nullptr, std::shared_ptr<cppui::controls::ToolTip>{});
    } catch (const std::invalid_argument&) {
        threwNullToolTipPtr = true;
    }
    assert(threwNullToolTipPtr);
    assert(cppui::controls::ToolTipService::GetToolTip(nullptr) == nullptr);
    cppui::controls::ToolTipService::ShowToolTip(nullptr);
    cppui::controls::ToolTipService::HideToolTip(nullptr);

    auto form = std::make_shared<cppui::app::Form>();
    form->SetFormSize(800, 600);
    auto btn = std::make_shared<cppui::controls::Button>("TipTarget");
    btn->SetWidth(100.0f);
    btn->SetHeight(30.0f);
    btn->SetVisualOffset(cppui::core::Point(100.0f, 200.0f));
    form->SetContent(btn);

    cppui::controls::ToolTipService::SetToolTip(btn.get(), std::shared_ptr<cppui::controls::ToolTip>{});
    cppui::controls::ToolTipService::SetToolTip(btn.get(), "First Tip");
    assert(cppui::controls::ToolTipService::GetToolTip(btn.get()) != nullptr);
    cppui::controls::ToolTipService::ShowToolTip(btn.get());
    cppui::controls::ToolTipService::SetToolTip(btn.get(), "Second Tip");

    cppui::input::PointerEventArgs enteredEvt(
        cppui::input::StandardEvents::PointerEntered, btn.get(), cppui::core::Point(10.0f, 10.0f), cppui::pal::RawMouseButton::None);
    btn->RaiseEvent(enteredEvt);
    cppui::input::PointerEventArgs exitedEvt(
        cppui::input::StandardEvents::PointerExited, btn.get(), cppui::core::Point(10.0f, 10.0f), cppui::pal::RawMouseButton::None);
    btn->RaiseEvent(exitedEvt);
    cppui::input::PointerEventArgs pressedEvt(
        cppui::input::StandardEvents::PointerPressed, btn.get(), cppui::core::Point(10.0f, 10.0f), cppui::pal::RawMouseButton::Left);
    btn->RaiseEvent(pressedEvt);

    cppui::controls::ToolTipService::SetToolTip(btn.get(), std::shared_ptr<cppui::controls::ToolTip>{});
    cppui::controls::ToolTipService::ShowToolTip(btn.get());
    cppui::controls::ToolTipService::HideToolTip(btn.get());

    // 2. Popup placement modes & auto-flip branches
    auto popup = std::make_shared<cppui::controls::Popup>(std::make_shared<cppui::controls::Button>("Pop"));
    popup->SetWidth(100.0f);
    popup->SetHeight(60.0f);
    popup->AddOpenedHandler(nullptr);
    popup->AddClosedHandler(nullptr);
    popup->SetPlacementTarget(btn.get());

    // Top (normal & auto-flip downward)
    btn->SetVisualOffset(cppui::core::Point(100.0f, 200.0f));
    popup->SetPlacementMode(cppui::controls::PlacementMode::Top);
    popup->SetIsOpen(true);
    btn->SetVisualOffset(cppui::core::Point(100.0f, 5.0f));
    popup->UpdatePlacement();

    // Right (normal & auto-flip leftward)
    btn->SetVisualOffset(cppui::core::Point(100.0f, 200.0f));
    popup->SetPlacementMode(cppui::controls::PlacementMode::Right);
    btn->SetVisualOffset(cppui::core::Point(760.0f, 200.0f));
    popup->UpdatePlacement();

    // Left (normal & auto-flip rightward)
    btn->SetVisualOffset(cppui::core::Point(400.0f, 200.0f));
    popup->SetPlacementMode(cppui::controls::PlacementMode::Left);
    btn->SetVisualOffset(cppui::core::Point(5.0f, 200.0f));
    popup->UpdatePlacement();

    // Mouse & Custom
    popup->SetPlacementMode(cppui::controls::PlacementMode::Mouse);
    popup->SetPlacementMode(cppui::controls::PlacementMode::Custom);

    // Open-state mutators & idempotent SetIsOpen(true)
    popup->SetIsOpen(true);
    popup->SetPlacementTarget(btn.get());
    popup->SetPlacementMode(cppui::controls::PlacementMode::Bottom);
    popup->SetOffset(cppui::core::Point(2.0f, 2.0f));
    popup->SetHorizontalOffset(3.0f);
    popup->SetVerticalOffset(4.0f);
    popup->SetIsOpen(false);

    // Null target & empty content fallback sizing (120x36 -> explicit width/height)
    auto emptyPopup = std::make_shared<cppui::controls::Popup>();
    emptyPopup->SetPlacementTarget(nullptr);
    emptyPopup->SetIsOpen(true);
    emptyPopup->SetWidth(80.0f);
    emptyPopup->SetHeight(24.0f);
    emptyPopup->UpdatePlacement();
    emptyPopup->SetIsOpen(false);

    // Stack-allocated Popup (covers bad_weak_ptr catch & ~Popup closing open popup)
    {
        cppui::controls::Popup stackPopup;
        stackPopup.SetIsOpen(true);
    }

    compat::println("[PASS] TestToolTipAndPopupBranchCoverage");
}

} // namespace

/// <summary>
/// Entry point executing all Popup and Overlay system unit tests.
/// 測試進入點，執行所有 Popup 與覆蓋層系統單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("========================================");
    compat::println(" Running Popup & Overlay System Tests   ");
    compat::println("========================================");

    TestPopupOpenCloseLifecycle();
    TestSmartPlacementEngineAutoFlip();
    TestLightDismissExternalPointer();
    TestLightDismissEscapeKey();
    TestComboBoxDropdownSelection();
    TestContextMenuAndMenuItemHierarchy();
    TestDefensiveNullParameters();
    TestToolTipAndPopupBranchCoverage();

    compat::println("");
    compat::println("All 7 Popup & Overlay test suites PASSED successfully!");
    compat::println("");
    return 0;
}
