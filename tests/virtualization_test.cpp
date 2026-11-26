// filepath: tests/virtualization_test.cpp
/**
 * @file virtualization_test.cpp
 * @brief Unit tests for UI virtualization layout core (VirtualizingStackPanel) and large-dataset ListBox.
 *        UI 虛擬化排版核心 (VirtualizingStackPanel) 與 ListBox 巨量資料單元測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/layout/VirtualizingStackPanel.hpp"
#include "ui/controls/ListBox.hpp"
#include "ui/controls/TextBlock.hpp"

namespace {

/// <summary>
/// Tests VirtualizingStackPanel container generation, viewport scrolling, recycling, and pool clearing.
/// 測試 VirtualizingStackPanel 容器生成、視區捲動、回收複用與池清空。
/// </summary>
static auto TestVirtualizingStackPanelBasic() -> void {
    auto panel = std::make_shared<cppui::layout::VirtualizingStackPanel>();
    panel->SetItemCount(10000);
    panel->SetItemHeight(24.0f);
    assert(panel->GetItemCount() == 10000);
    assert(panel->GetItemHeight() == 24.0f);

    [[maybe_unused]] std::size_t generateCount = 0;
    [[maybe_unused]] std::size_t recycleCount = 0;

    panel->SetContainerGenerator([&generateCount]([[maybe_unused]] const std::size_t index) -> std::shared_ptr<cppui::core::UIElement> {
        generateCount++;
        return std::make_shared<cppui::controls::TextBlock>("Item");
    });

    panel->SetContainerRecycler([&recycleCount]([[maybe_unused]] const std::size_t index, [[maybe_unused]] cppui::core::UIElement* const container) -> void {
        recycleCount++;
    });

    // Viewport height 120px (approx. 5 visible items + buffer)
    // 視區高度 120px (約 5 個項目可見 + 緩衝區)
    panel->UpdateViewport(0.0f, 120.0f);
    assert(panel->GetActiveContainerCount() > 0);
    assert(panel->GetActiveContainerCount() <= 10);
    assert(generateCount == panel->GetActiveContainerCount());

    // Measured height should match virtual total height: 10000 * 24 = 240000px
    // 測量高度應為總量虛擬估算高 10000 * 24 = 240000px
    panel->Measure(cppui::core::Size(200.0f, 600.0f));
    assert(panel->GetDesiredSize().height == 240000.0f);

    // Scroll viewport to item 5000
    // 滾動視區至第 5000 項目
    const float offset = 5000.0f * 24.0f;
    panel->UpdateViewport(offset, 120.0f);
    // Containers should be recycled from pool without unbounded allocations
    // 容器應自池中回收複用，總生成數不應大幅暴增
    assert(panel->GetActiveContainerCount() > 0);
    assert(recycleCount > 0);

    // Clear and reset pool
    // 清空重置
    panel->ClearPool();
    assert(panel->GetActiveContainerCount() == 0);
    assert(panel->GetRecycledPoolCount() == 0);

    compat::println("[PASS] TestVirtualizingStackPanelBasic");
}

/// <summary>
/// Tests ListBox virtualization with 50,000 items, selection, scroll-into-view, and toggle behavior.
/// 測試 ListBox 於 50,000 筆資料下的虛擬化排版、選取、捲動定位與開關切換。
/// </summary>
static auto TestListBoxVirtualization() -> void {
    cppui::controls::ListBox listBox;
    assert(listBox.IsVirtualizationEnabled());

    // Rapidly populate 50,000 items
    // 快速注入 50,000 筆資料
    for (std::size_t i = 0; i < 50000; ++i) {
        listBox.AddItem("Virtual Row #" + std::to_string(i));
    }
    assert(listBox.GetItemCount() == 50000);

    // Measure phase
    // 測量階段
    [[maybe_unused]] const cppui::core::Size desired = listBox.MeasureOverride(cppui::core::Size(300.0f, 500.0f));
    assert(desired.height > 100000.0f);

    // Scrolling and selection test
    // 滾動與選取測試
    listBox.SetSelectedIndex(25000);
    assert(listBox.GetSelectedIndex() == 25000);
    assert(listBox.GetSelectedItem() == "Virtual Row #25000");

    listBox.ScrollIntoView(25000);
    assert(listBox.GetScrollOffset() > 0.0f);

    // Toggle virtualization flag
    // 虛擬化開關切換
    listBox.SetVirtualizationEnabled(false);
    assert(!listBox.IsVirtualizationEnabled());
    listBox.SetVirtualizationEnabled(true);
    assert(listBox.IsVirtualizationEnabled());

    compat::println("[PASS] TestListBoxVirtualization");
}

} // namespace

/// <summary>
/// Entry point executing all virtualization unit tests.
/// 測試進入點，執行所有虛擬化單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    TestVirtualizingStackPanelBasic();
    TestListBoxVirtualization();
    compat::println("All Virtualization Tests Passed Successfully!");
    return 0;
}
