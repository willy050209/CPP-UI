// filepath: tests/treeview_test.cpp
/**
 * @file treeview_test.cpp
 * @brief Unit tests for TreeView, TreeViewItem hierarchy, expansion, selection, lazy loading, and validation.
 *        樹狀檢視控制項 (TreeView, TreeViewItem, 延遲載入) 單元測試。
 */

#include <cassert>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "compat/Compat.hpp"
#include "ui/controls/TreeView.hpp"

namespace {

/// <summary>
/// Tests basic TreeView item hierarchy, expand/collapse flattening, and selection notifications.
/// 測試 TreeView 基本階層、展開/收合扁平化清單與選取變更通知。
/// </summary>
static auto TestTreeViewBasicHierarchy() -> void {
    cppui::controls::TreeView tree;
    assert(tree.GetItems().empty());
    assert(tree.GetSelectedItem() == nullptr);

    auto root1 = tree.AddRootItem("Documents");
    [[maybe_unused]] auto root2 = tree.AddRootItem("Pictures");
    assert(tree.GetItems().size() == 2);

    auto sub1 = root1->AddItem("Work");
    [[maybe_unused]] auto sub2 = root1->AddItem("Personal");
    assert(root1->HasChildren());
    assert(!root2->HasChildren());
    assert(root1->GetItems().size() == 2);
    assert(sub1->GetParent() == root1.get());

    // Initial collapsed state: only 2 root nodes visible
    // 初始收合狀態：僅 2 個根節點可見
    auto flat = tree.GetFlattenedVisibleItems();
    assert(flat.size() == 2);
    assert(flat[0].level == 0);
    assert(flat[0].item == root1.get());
    assert(flat[1].level == 0);
    assert(flat[1].item == root2.get());

    // Expand root1: visible nodes become Documents, Work, Personal, Pictures (4 items)
    // 展開 root1：可見節點變為 Documents, Work, Personal, Pictures (4 個)
    root1->SetExpanded(true);
    assert(root1->IsExpanded());
    flat = tree.GetFlattenedVisibleItems();
    assert(flat.size() == 4);
    assert(flat[1].level == 1);
    assert(flat[1].item == sub1.get());
    assert(flat[2].level == 1);
    assert(flat[2].item == sub2.get());
    assert(flat[3].level == 0);
    assert(flat[3].item == root2.get());

    // Select item and verify callback
    // 選取節點並驗證回呼
    [[maybe_unused]] cppui::controls::TreeViewItem* notifiedItem = nullptr;
    tree.OnSelectedItemChanged([&notifiedItem](cppui::controls::TreeViewItem* item) -> void {
        notifiedItem = item;
    });

    tree.SetSelectedItem(sub1.get());
    assert(tree.GetSelectedItem() == sub1.get());
    assert(notifiedItem == sub1.get());

    // Collapse root1
    // 收合 root1
    root1->SetExpanded(false);
    assert(!root1->IsExpanded());
    flat = tree.GetFlattenedVisibleItems();
    assert(flat.size() == 2);

    compat::println("[PASS] TestTreeViewBasicHierarchy");
}

/// <summary>
/// Tests lazy loading of child items when expanding a TreeViewItem.
/// 測試展開 TreeViewItem 時的延遲載入子節點機制。
/// </summary>
static auto TestTreeViewLazyLoading() -> void {
    cppui::controls::TreeView tree;
    auto lazyRoot = tree.AddRootItem("Remote Drive");
    assert(!lazyRoot->HasChildren());

    [[maybe_unused]] bool handlerInvoked = false;
    lazyRoot->SetExpandingHandler([&handlerInvoked](cppui::controls::TreeViewItem& item) -> void {
        handlerInvoked = true;
        item.AddItem("Folder A");
        item.AddItem("Folder B");
    });
    assert(lazyRoot->HasExpandingHandler());

    // Trigger expansion so lazy-loading callback injects child nodes
    // 觸發展開，延遲載入回呼應被呼叫並注入子節點
    lazyRoot->SetExpanded(true);
    assert(handlerInvoked);
    assert(lazyRoot->HasChildren());
    assert(lazyRoot->GetItems().size() == 2);

    [[maybe_unused]] const auto flat = tree.GetFlattenedVisibleItems();
    assert(flat.size() == 3); // Remote Drive, Folder A, Folder B / 遠端磁碟、資料夾 A、資料夾 B

    compat::println("[PASS] TestTreeViewLazyLoading");
}

/// <summary>
/// Tests fail-fast invalid argument exceptions on TreeView and TreeViewItem APIs.
/// 測試 TreeView 與 TreeViewItem API 的 Fail-Fast 無效引數例外防護。
/// </summary>
static auto TestTreeViewFailFast() -> void {
    cppui::controls::TreeView tree;
    [[maybe_unused]] bool caught1 = false;
    try {
        tree.AddRootItem(std::shared_ptr<cppui::controls::TreeViewItem>(nullptr));
    } catch (const std::invalid_argument&) {
        caught1 = true;
    }
    assert(caught1);

    auto root = tree.AddRootItem("Root");
    [[maybe_unused]] bool caught2 = false;
    try {
        root->AddItem(std::shared_ptr<cppui::controls::TreeViewItem>(nullptr));
    } catch (const std::invalid_argument&) {
        caught2 = true;
    }
    assert(caught2);

    [[maybe_unused]] bool caught3 = false;
    try {
        tree.SetItemHeight(0.0f);
    } catch (const std::invalid_argument&) {
        caught3 = true;
    }
    assert(caught3);

    compat::println("[PASS] TestTreeViewFailFast");
}

} // namespace

/// <summary>
/// Entry point executing all TreeView unit tests.
/// 測試進入點，執行所有 TreeView 單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    TestTreeViewBasicHierarchy();
    TestTreeViewLazyLoading();
    TestTreeViewFailFast();
    compat::println("All TreeView Tests Passed Successfully!");
    return 0;
}
