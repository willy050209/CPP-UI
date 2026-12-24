// filepath: tools/designer/DesignerMainWindow.cpp
/**
 * @file DesignerMainWindow.cpp
 * @brief Implementation of the official standalone CPPUI visual form designer main window.
 *        CPPUI 官方獨立視覺化表單設計器主視窗實作。
 */

#include "DesignerMainWindow.hpp"
#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/CheckBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Label.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ListBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBlock.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBox.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/preview/CodePreviewWindow.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/serialization/FormSerializer.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/serialization/ProjectSerializer.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/toolbox/ToolboxPanel.hpp"
#include "compat/Compat.hpp"
#include "ui/dialogs/FolderBrowserDialog.hpp"
#include "compat/Compat.hpp"
#include "ui/dialogs/MessageBox.hpp"
#include "compat/Compat.hpp"
#include "ui/dialogs/OpenFileDialog.hpp"
#include "compat/Compat.hpp"
#include "ui/dialogs/SaveFileDialog.hpp"
#include "compat/Compat.hpp"
#include "ui/dsl/Fluent.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Border.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Grid.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/StackPanel.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace cppui {
namespace designer {
namespace tool {

namespace {

auto CreateInitialSettings() -> FormSettings {
    FormSettings s;
    s.className = "MainForm";
    s.targetNamespace = "MyAPP";
    s.initialSize = core::Size(800.0f, 600.0f);
    s.title = "MainForm";
    return s;
}

auto GetNodeIcon(const NodeType type) noexcept -> const char* {
    switch (type) {
    case NodeType::Canvas: return "🎨 ";
    case NodeType::Grid: return "⊞ ";
    case NodeType::StackPanel: return "☰ ";
    case NodeType::VirtualizingStackPanel: return "☰ ";
    case NodeType::Border: return "🔲 ";
    case NodeType::ScrollViewer: return "📜 ";
    case NodeType::Popup: return "💬 ";
    case NodeType::TreeView: return "🌲 ";
    case NodeType::ContextMenu: return "📑 ";
    case NodeType::MenuItem: return "📄 ";
    case NodeType::Button: return "🔘 ";
    case NodeType::TextBox: return "🔤 ";
    case NodeType::Label: return "🏷 ";
    case NodeType::TextBlock: return "📝 ";
    case NodeType::CheckBox: return "☑ ";
    case NodeType::RadioButton: return "⚪ ";
    case NodeType::ComboBox: return "▼ ";
    case NodeType::ListBox: return "📋 ";
    case NodeType::DataGrid: return "▦ ";
    case NodeType::PictureBox: return "🖼 ";
    case NodeType::ProgressBar: return "📊 ";
    case NodeType::Slider: return "🎚 ";
    case NodeType::Separator: return "➖ ";
    case NodeType::Timer: return "⏱ ";
    case NodeType::SerialPort: return "🔌 ";
    case NodeType::BluetoothPort: return "📡 ";
    case NodeType::OpenFileDialog:
    case NodeType::SaveFileDialog: return "📁 ";
    case NodeType::MessageBox: return "💡 ";
    default: return "📦 ";
    }
}

auto GetNodeTypeName(const NodeType type) noexcept -> const char* {
    switch (type) {
    case NodeType::FormDocument: return "Form";
    case NodeType::Canvas: return "Canvas";
    case NodeType::Grid: return "Grid";
    case NodeType::StackPanel: return "StackPanel";
    case NodeType::VirtualizingStackPanel: return "VirtualizingStackPanel";
    case NodeType::Border: return "Border";
    case NodeType::ScrollViewer: return "ScrollViewer";
    case NodeType::Popup: return "Popup";
    case NodeType::TreeView: return "TreeView";
    case NodeType::ContextMenu: return "ContextMenu";
    case NodeType::MenuItem: return "MenuItem";
    case NodeType::Button: return "Button";
    case NodeType::TextBox: return "TextBox";
    case NodeType::TextBlock: return "TextBlock";
    case NodeType::Label: return "Label";
    case NodeType::CheckBox: return "CheckBox";
    case NodeType::RadioButton: return "RadioButton";
    case NodeType::ComboBox: return "ComboBox";
    case NodeType::ListBox: return "ListBox";
    case NodeType::DataGrid: return "DataGrid";
    case NodeType::PictureBox: return "PictureBox";
    case NodeType::ProgressBar: return "ProgressBar";
    case NodeType::Slider: return "Slider";
    case NodeType::Separator: return "Separator";
    case NodeType::Timer: return "Timer";
    case NodeType::SerialPort: return "SerialPort";
    case NodeType::BluetoothPort: return "BluetoothPort";
    case NodeType::OpenFileDialog: return "OpenFileDialog";
    case NodeType::SaveFileDialog: return "SaveFileDialog";
    case NodeType::MessageBox: return "MessageBox";
    default: return "Widget";
    }
}

auto ToLowerString(std::string s) -> std::string {
    compat::ranges::transform(s, s.begin(), [](const char c) noexcept -> char {
        return static_cast<char>(std::tolower(static_cast<std::uint8_t>(c)));
    });
    return s;
}

struct HierarchyWorkItem final {
    const WidgetNode* node;
    std::size_t depth;
};

// Tail-recursive pre-order DFS traversal appending hierarchy rows using a worklist accumulator
// 採用工作清單累加器之尾遞迴前序深度優先走訪，建立階層樹項目
auto AppendHierarchyTailRec(
    std::vector<HierarchyWorkItem>& worklist,
    const std::string& lowerFilter,
    controls::ListBox& hierarchyBox,
    std::vector<std::string>& hierarchyUuids
) -> void {
    if (worklist.empty()) {
        return;
    }

    const HierarchyWorkItem item = worklist.back();
    worklist.pop_back();

    if (item.node) {
        const std::string indent(item.depth * 3, ' ');
        const std::string typeName = GetNodeTypeName(item.node->GetType());
        std::string nodeLabel = item.node->GetName();
        if (const auto disp = item.node->GetProperty("DisplayName");
            disp.has_value() && disp->Is<std::string>() && !disp->Get<std::string>().value().empty() &&
            disp->Get<std::string>().value() != item.node->GetName()) {
            nodeLabel = disp->Get<std::string>().value() + " (" + item.node->GetName() + ")";
        }
        const std::string itemText = indent + GetNodeIcon(item.node->GetType()) + nodeLabel + " (" + typeName + ")";

        const bool matches = lowerFilter.empty() ||
            (ToLowerString(itemText).find(lowerFilter) != std::string::npos);

        if (matches) {
            hierarchyBox.AddItem(itemText);
            hierarchyUuids.push_back(item.node->GetUuid());
        }

        // Push children in reverse order so child 0 is processed first
        // 反向壓入子節點使索引 0 優先被彈出處理
        for (std::size_t i = item.node->GetChildCount(); i > 0; --i) {
            worklist.push_back({ item.node->GetChild(i - 1), item.depth + 1 });
        }
    }

    AppendHierarchyTailRec(worklist, lowerFilter, hierarchyBox, hierarchyUuids);
}

} // anonymous namespace

struct DesignerMainWindow::Impl final {
    ProjectDocument m_project{ "MyCppUIApp", "MyApp" };
    std::map<std::string, std::unique_ptr<CommandHistoryManager>> m_histories;
    std::shared_ptr<surface::DesignSurface> m_surface;
    std::shared_ptr<toolbox::ToolboxPanel> m_toolbox;
    std::shared_ptr<preview::CodePreviewWindow> m_codeWindow;
    std::shared_ptr<inspector::InspectorPanel> m_inspector;
    std::shared_ptr<controls::ListBox> m_hierarchyBox;
    std::shared_ptr<layout::StackPanel> m_docTabBar;
    std::vector<std::string> m_hierarchyUuids;
    std::string m_hierarchyFilter;
    bool m_isSyncingHierarchy = false;

    std::shared_ptr<controls::TextBlock> m_titleBlock;
    std::shared_ptr<controls::TextBlock> m_toolboxHeader;
    std::shared_ptr<controls::TextBlock> m_treeHeader;
    std::shared_ptr<controls::TextBlock> m_surfaceHeader;
    std::shared_ptr<controls::TextBlock> m_inspectorHeader;
    std::shared_ptr<controls::Label> m_statusLabel;
    std::shared_ptr<controls::TextBox> m_toolboxSearch;
    std::shared_ptr<controls::TextBox> m_treeSearch;

    std::vector<reactive::ScopedConnection> m_connections;
    std::vector<reactive::ScopedConnection> m_activeDocConnections;
    float m_fontScale = 1.0f;

    std::string m_lastExportDir;

    auto GetActiveDoc() noexcept -> FormDocumentNode* {
        return m_project.GetActiveDocument();
    }

    auto GetHistoryFor(const std::string& docId) -> CommandHistoryManager* {
        auto it = m_histories.find(docId);
        if (it == m_histories.end()) {
            auto inserted = m_histories.emplace(docId, std::make_unique<CommandHistoryManager>());
            it = inserted.first;
        }
        return it->second.get();
    }

    auto GetActiveHistory() -> CommandHistoryManager* {
        auto* const doc = GetActiveDoc();
        return doc ? GetHistoryFor(doc->GetDocumentId()) : nullptr;
    }

    auto BindActiveDocumentSignals() -> void {
        m_activeDocConnections.clear();
        auto* const doc = GetActiveDoc();
        if (!doc) return;

        m_activeDocConnections.push_back(
            doc->NodeAddedSignal().Connect([this](const NodeAddedPayload&) -> void {
                RebuildHierarchyTree();
                UpdateStatus();
            })
        );
        m_activeDocConnections.push_back(
            doc->NodeRemovedSignal().Connect([this](const NodeRemovedPayload&) -> void {
                RebuildHierarchyTree();
                UpdateStatus();
            })
        );
        m_activeDocConnections.push_back(
            doc->NodeMovedSignal().Connect([this](const NodeMovedPayload&) -> void {
                RebuildHierarchyTree();
                UpdateStatus();
            })
        );
        m_activeDocConnections.push_back(
            doc->PropertyChangedSignal().Connect([this](const PropertyChangedPayload& p) -> void {
                if (p.propertyName == "Name" || p.propertyName == "DisplayName" || p.propertyName == "MemberName") {
                    RebuildHierarchyTree();
                }
                if (m_surface) m_surface->InvalidateVisual();
                if (m_inspector) m_inspector->InvalidateVisual();
                UpdateStatus();
            })
        );
        m_activeDocConnections.push_back(
            doc->SettingsChangedSignal().Connect([this](const FormSettingsChangedPayload&) -> void {
                RebuildTabBar();
                RebuildHierarchyTree();
                if (m_surface) m_surface->InvalidateVisual();
                if (m_inspector) m_inspector->InvalidateVisual();
                UpdateStatus();
            })
        );
    }

    auto SwitchToActiveDocument() -> void {
        auto* const doc = GetActiveDoc();
        if (!doc) return;
        auto* const hist = GetHistoryFor(doc->GetDocumentId());

        if (m_surface) {
            m_surface->SetDocument(doc);
            m_surface->SetHistoryManager(hist);
            if (doc->GetRoot()) {
                m_surface->SetNodeBounds(
                    doc->GetRoot()->GetUuid(),
                    core::Rect(0.0f, 0.0f, doc->GetSettings().initialSize.width, doc->GetSettings().initialSize.height)
                );
            }
            m_surface->GetSelectionModel().ClearSelection();
            m_surface->InvalidateVisual();
        }
        if (m_inspector) {
            m_inspector->SetDocument(doc);
            m_inspector->SetHistoryManager(hist);
            m_inspector->InvalidateVisual();
        }
        if (m_codeWindow && !m_codeWindow->IsDisposed()) {
            m_codeWindow->SetDocument(doc);
            m_codeWindow->RefreshCode();
        }
        BindActiveDocumentSignals();
        RebuildTabBar();
        RebuildHierarchyTree();
        UpdateStatus();
    }

    auto RebuildTabBar() -> void {
        if (!m_docTabBar) return;
        m_docTabBar->ClearChildren();

        const std::string activeId(m_project.GetActiveDocumentId());
        const std::string startupId(m_project.GetStartupDocumentId());

        for (std::size_t i = 0U; i < m_project.GetDocumentCount(); ++i) {
            const FormDocumentNode* const doc = m_project.GetDocument(i);
            if (!doc) continue;
            const std::string docId = doc->GetDocumentId();
            const bool isActive = (docId == activeId);
            const bool isStartup = (docId == startupId);
            const std::string kindTag = (doc->GetSettings().documentKind == DocumentKind::Page) ? "Page" : "Form";
            const std::string label = doc->GetSettings().className + " [" + kindTag + (isStartup ? " ★]" : "]");

            auto tabBtn = std::make_shared<controls::Button>(label);
            tabBtn->SetPadding(core::Thickness(10.0f, 4.0f, 10.0f, 4.0f));
            tabBtn->SetMargin(core::Thickness(2.0f, 0.0f, 2.0f, 0.0f));
            if (isActive) {
                tabBtn->SetBackground(core::Color(0, 122, 204));
                tabBtn->SetForeground(core::Color(255, 255, 255));
            }
            tabBtn->OnClick([this, docId]() -> void {
                if (m_project.SetActiveDocument(docId).has_value()) {
                    SwitchToActiveDocument();
                }
            });
            m_docTabBar->AddChild(tabBtn);
        }

        auto addFormBtn = std::make_shared<controls::Button>("+ Form");
        addFormBtn->SetPadding(core::Thickness(8.0f, 4.0f, 8.0f, 4.0f));
        addFormBtn->SetMargin(core::Thickness(6.0f, 0.0f, 2.0f, 0.0f));
        addFormBtn->OnClick([this]() -> void {
            const auto res = m_project.CreateDocument(DocumentKind::Form);
            if (res.has_value() && m_project.SetActiveDocument(*res).has_value()) {
                SwitchToActiveDocument();
            }
        });
        m_docTabBar->AddChild(addFormBtn);

        auto addPageBtn = std::make_shared<controls::Button>("+ Page");
        addPageBtn->SetPadding(core::Thickness(8.0f, 4.0f, 8.0f, 4.0f));
        addPageBtn->SetMargin(core::Thickness(2.0f, 0.0f, 2.0f, 0.0f));
        addPageBtn->OnClick([this]() -> void {
            const auto res = m_project.CreateDocument(DocumentKind::Page);
            if (res.has_value() && m_project.SetActiveDocument(*res).has_value()) {
                SwitchToActiveDocument();
            }
        });
        m_docTabBar->AddChild(addPageBtn);

        auto setStartupBtn = std::make_shared<controls::Button>("★ 設為啟動");
        setStartupBtn->SetPadding(core::Thickness(8.0f, 4.0f, 8.0f, 4.0f));
        setStartupBtn->SetMargin(core::Thickness(4.0f, 0.0f, 2.0f, 0.0f));
        setStartupBtn->OnClick([this]() -> void {
            (void)m_project.SetStartupDocument(m_project.GetActiveDocumentId());
            RebuildTabBar();
            UpdateStatus();
        });
        m_docTabBar->AddChild(setStartupBtn);

        auto removeBtn = std::make_shared<controls::Button>("✕ 刪除頁");
        removeBtn->SetPadding(core::Thickness(8.0f, 4.0f, 8.0f, 4.0f));
        removeBtn->SetMargin(core::Thickness(2.0f, 0.0f, 2.0f, 0.0f));
        removeBtn->OnClick([this]() -> void {
            const std::string curId(m_project.GetActiveDocumentId());
            const auto rem = m_project.RemoveDocument(curId);
            if (rem.has_value()) {
                m_histories.erase(curId);
                SwitchToActiveDocument();
            } else if (m_statusLabel) {
                m_statusLabel->SetText("無法刪除: " + rem.error().message);
            }
        });
        m_docTabBar->AddChild(removeBtn);
    }

    auto RebuildHierarchyTree() -> void {
        auto* const doc = GetActiveDoc();
        if (!m_hierarchyBox || !doc) return;

        std::string currentSelectedUuid;
        if (m_surface) {
            const auto sel = m_surface->GetSelectionModel().GetPrimarySelection();
            if (sel.has_value()) {
                currentSelectedUuid = sel.value();
            }
        }

        m_hierarchyBox->ClearItems();
        m_hierarchyUuids.clear();

        // 0: Active document root (empty UUID denotes Form/Page settings)
        // 0: 作用中根文件節點（空 UUID 代表 Form/Page 組態本身）
        const std::string kindLabel = (doc->GetSettings().documentKind == DocumentKind::Page) ? "Page" : "Form";
        const std::string formTitle = "▾ 📄 " + doc->GetSettings().className + " (" + kindLabel + ")";
        m_hierarchyBox->AddItem(formTitle);
        m_hierarchyUuids.push_back("");

        if (doc->GetRoot()) {
            const std::string lowerFilter = m_hierarchyFilter.empty() ? std::string() : ToLowerString(m_hierarchyFilter);
            std::vector<HierarchyWorkItem> worklist;
            worklist.push_back({ doc->GetRoot(), 1 });
            AppendHierarchyTailRec(worklist, lowerFilter, *m_hierarchyBox, m_hierarchyUuids);
        }

        // Restore selection in ListBox / 還原 ListBox 選取索引
        std::int32_t selectIdx = -1;
        if (currentSelectedUuid.empty()) {
            selectIdx = 0;
        } else {
            const auto it = compat::ranges::find(m_hierarchyUuids, currentSelectedUuid);
            if (it != m_hierarchyUuids.end()) {
                selectIdx = static_cast<std::int32_t>(std::distance(m_hierarchyUuids.begin(), it));
            }
        }

        m_isSyncingHierarchy = true;
        m_hierarchyBox->SetSelectedIndex(selectIdx);
        m_isSyncingHierarchy = false;
    }

    auto UpdateStatus() -> void {
        auto* const doc = GetActiveDoc();
        auto* const hist = GetActiveHistory();
        if (!m_statusLabel || !m_surface || !doc) return;
        const std::size_t undoCount = hist ? hist->GetUndoCount() : 0U;
        const std::string kindLabel = (doc->GetSettings().documentKind == DocumentKind::Page) ? "Page" : "Form";
        const auto sel = m_surface->GetSelectionModel().GetPrimarySelection();
        if (!sel.has_value() || sel.value().empty()) {
            m_statusLabel->SetText(
                "狀態: 就緒 | 當前文件: " + doc->GetSettings().className +
                " (" + kindLabel + ") | 尺寸: " +
                std::to_string(static_cast<std::int32_t>(doc->GetSettings().initialSize.width)) + " x " +
                std::to_string(static_cast<std::int32_t>(doc->GetSettings().initialSize.height)) +
                " | 文件數: " + std::to_string(m_project.GetDocumentCount()) +
                " | 歷史: " + std::to_string(undoCount) + " 步"
            );
        } else {
            const std::string& uuid = sel.value();
            const auto* const node = doc->FindByUuid(uuid);
            const auto bounds = m_surface->GetNodeBounds(uuid);
            std::string name = uuid;
            if (node) {
                name = node->GetName();
                if (const auto disp = node->GetProperty("DisplayName");
                    disp.has_value() && disp->Is<std::string>() && !disp->Get<std::string>().value().empty() &&
                    disp->Get<std::string>().value() != node->GetName()) {
                    name = disp->Get<std::string>().value() + " (" + node->GetName() + ")";
                }
            }
            const std::string typeName = node ? GetNodeTypeName(node->GetType()) : "Widget";
            const std::string boundsStr = " | 位置: (" + std::to_string(static_cast<std::int32_t>(bounds.x)) + ", " +
                                          std::to_string(static_cast<std::int32_t>(bounds.y)) + ") 尺寸: " +
                                          std::to_string(static_cast<std::int32_t>(bounds.width)) + " x " +
                                          std::to_string(static_cast<std::int32_t>(bounds.height));
            m_statusLabel->SetText(
                "狀態: 就緒 | 當前選取: " + name + " (" + typeName + ")" +
                boundsStr + " | 導引線: 啟用 | 歷史: " +
                std::to_string(undoCount) + " 步"
            );
        }
    }

    auto BuildDefaultAst() -> void {
        auto initialDoc = std::make_unique<FormDocumentNode>(CreateInitialSettings());
        auto rootGrid = std::make_unique<WidgetNode>(NodeType::Canvas, "mainCanvas");
        rootGrid->SetProperty("Background", PropertyValue(core::Color(28, 30, 36)));
        rootGrid->SetProperty("Padding", PropertyValue(core::Thickness(16.0f)));
        const std::string rootUuid = rootGrid->GetUuid();
        initialDoc->SetRoot(std::move(rootGrid));

        const auto addRes = m_project.AddDocument(std::move(initialDoc));
        if (addRes.has_value()) {
            (void)GetHistoryFor(*addRes);
            m_surface->SetNodeBounds(rootUuid, core::Rect(0.0f, 0.0f, 800.0f, 600.0f));
        }
        m_surface->GetSelectionModel().ClearSelection();
    }
};

DesignerMainWindow::DesignerMainWindow()
    : m_impl(std::make_unique<Impl>()) {
    SetTitle("CPPUI Visual Form Designer - 視覺化表單設計器 (v1.0)");
    SetFormSize(1280, 820);
    SetWindowState(app::WindowState::Maximized);

    // Instantiate surface and inspector with Stretch alignment
    // 實例化畫布與檢查器（使用 Stretch 自適應展開）
    m_impl->m_surface = std::make_shared<surface::DesignSurface>(nullptr, nullptr);
    m_impl->m_surface->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    m_impl->m_surface->SetVerticalAlignment(layout::VerticalAlignment::Stretch);

    m_impl->m_inspector = std::make_shared<inspector::InspectorPanel>(
        nullptr,
        nullptr,
        &m_impl->m_surface->GetSelectionModel()
    );
    m_impl->m_inspector->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    m_impl->m_inspector->SetVerticalAlignment(layout::VerticalAlignment::Stretch);

    // Instantiate collapsible categorized toolbox
    // 實例化垂直分類折疊式工具箱
    m_impl->m_toolbox = std::make_shared<toolbox::ToolboxPanel>();
    m_impl->m_toolbox->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    m_impl->m_toolbox->SetVerticalAlignment(layout::VerticalAlignment::Stretch);

    // Double-click or drag-drop adds widget to surface
    // 雙擊項目或拖曳放置新增至畫布
    m_impl->m_toolbox->OnItemDoubleClicked([this](const NodeType type) -> void {
        if (m_impl->m_surface) {
            [[maybe_unused]] const auto added = m_impl->m_surface->AddNewWidget(type, core::Point(60.0f, 60.0f));
        }
    });
    m_impl->m_toolbox->OnItemDropped([this](const NodeType type, const core::Point& pt) -> void {
        if (m_impl->m_surface) {
            [[maybe_unused]] const auto added = m_impl->m_surface->AddNewWidget(type, pt);
        }
    });

    // Instantiate hierarchy tree ListBox
    // 實例化元件層級樹 ListBox
    m_impl->m_hierarchyBox = std::make_shared<controls::ListBox>();
    m_impl->m_hierarchyBox->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    m_impl->m_hierarchyBox->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    m_impl->m_hierarchyBox->SetItemHeight(24.0f);

    m_impl->m_hierarchyBox->OnSelectedIndexChanged([this](const std::int32_t index) -> void {
        if (m_impl->m_isSyncingHierarchy) return;
        if (index >= 0 && static_cast<std::size_t>(index) < m_impl->m_hierarchyUuids.size()) {
            m_impl->m_isSyncingHierarchy = true;
            const std::string& uuid = m_impl->m_hierarchyUuids[static_cast<std::size_t>(index)];
            if (uuid.empty()) {
                m_impl->m_surface->GetSelectionModel().ClearSelection();
            } else {
                m_impl->m_surface->GetSelectionModel().SetSelection(uuid);
            }
            m_impl->m_isSyncingHierarchy = false;
            m_impl->UpdateStatus();
        }
    });

    // Build initial project AST / 建立初始多頁面專案 AST
    m_impl->BuildDefaultAst();
    m_impl->SwitchToActiveDocument();

    m_impl->m_connections.push_back(
        m_impl->m_inspector->EventChangedSignal().Connect([this](const inspector::EventChangePayload&) -> void {
            m_impl->UpdateStatus();
        })
    );

    // Subscribe to SelectionModel changes (bidirectional sync with ListBox)
    // 訂閱 SelectionModel 變更信號（雙向同步至 ListBox）
    m_impl->m_connections.push_back(
        m_impl->m_surface->GetSelectionModel().SelectionChangedSignal().Connect([this](const std::vector<std::string>& selected) -> void {
            if (m_impl->m_isSyncingHierarchy) return;
            m_impl->m_isSyncingHierarchy = true;
            if (selected.empty()) {
                m_impl->m_hierarchyBox->SetSelectedIndex(0);
            } else {
                const std::string& primaryUuid = selected.front();
                std::int32_t foundIdx = -1;
                const auto it = compat::ranges::find(m_impl->m_hierarchyUuids, primaryUuid);
                if (it != m_impl->m_hierarchyUuids.end()) {
                    foundIdx = static_cast<std::int32_t>(std::distance(m_impl->m_hierarchyUuids.begin(), it));
                }
                m_impl->m_hierarchyBox->SetSelectedIndex(foundIdx);
            }
            m_impl->m_isSyncingHierarchy = false;
            m_impl->UpdateStatus();
        })
    );

    // Initial hierarchy tree build / 初次建置階層樹與狀態列
    m_impl->RebuildHierarchyTree();

    // 1. Top Toolbar / 頂部工具列 (Top Toolbar)
    m_impl->m_titleBlock = std::make_shared<controls::TextBlock>("💠 CPPUI Designer");
    m_impl->m_titleBlock->SetFontSize(16.0f);
    m_impl->m_titleBlock->SetFontWeight(text::FontWeight::Bold);
    m_impl->m_titleBlock->SetForeground(core::Color(80, 160, 255));
    m_impl->m_titleBlock->SetVerticalAlignment(layout::VerticalAlignment::Center);
    m_impl->m_titleBlock->SetMargin(core::Thickness(8.0f, 0.0f, 16.0f, 0.0f));

    auto undoBtn = std::make_shared<controls::Button>("↶ 復原");
    undoBtn->SetPadding(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f));
    undoBtn->SetMargin(core::Thickness(2.0f));
    undoBtn->OnClick([this]() -> void {
        [[maybe_unused]] const bool ok = m_impl->m_surface->Undo();
    });

    auto redoBtn = std::make_shared<controls::Button>("↷ 重做");
    redoBtn->SetPadding(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f));
    redoBtn->SetMargin(core::Thickness(2.0f));
    redoBtn->OnClick([this]() -> void {
        [[maybe_unused]] const bool ok = m_impl->m_surface->Redo();
    });

    auto deleteBtn = std::make_shared<controls::Button>("🗑 刪除");
    deleteBtn->SetPadding(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f));
    deleteBtn->SetMargin(core::Thickness(2.0f));
    deleteBtn->OnClick([this]() -> void {
        [[maybe_unused]] const bool ok = m_impl->m_surface->DeleteSelected();
    });

    // Font zoom controls (A- / 100% / A+) / 字型縮放控制組 (A- / 100% / A+)
    auto fontMinusBtn = std::make_shared<controls::Button>("A-");
    fontMinusBtn->SetPadding(core::Thickness(8.0f, 5.0f, 8.0f, 5.0f));
    fontMinusBtn->SetMargin(core::Thickness(2.0f));

    auto fontResetBtn = std::make_shared<controls::Button>("100%");
    fontResetBtn->SetPadding(core::Thickness(8.0f, 5.0f, 8.0f, 5.0f));
    fontResetBtn->SetMargin(core::Thickness(2.0f));

    auto fontPlusBtn = std::make_shared<controls::Button>("A+");
    fontPlusBtn->SetPadding(core::Thickness(8.0f, 5.0f, 8.0f, 5.0f));
    fontPlusBtn->SetMargin(core::Thickness(2.0f));

    const auto updateFontZoom = [this, fontResetBtn](const float newScale) -> void {
        m_impl->m_fontScale = compat::clamp(newScale, 0.5f, 5.0f);
        const std::int32_t pct = static_cast<std::int32_t>(std::round(m_impl->m_fontScale * 100.0f));
        fontResetBtn->SetContent(std::to_string(pct) + "%");

        if (m_impl->m_toolbox) {
            m_impl->m_toolbox->SetFontScale(m_impl->m_fontScale);
        }
        if (m_impl->m_inspector) {
            m_impl->m_inspector->SetFontScale(m_impl->m_fontScale);
        }
        if (m_impl->m_surface) {
            m_impl->m_surface->SetFontScale(m_impl->m_fontScale);
        }
        if (m_impl->m_hierarchyBox) {
            m_impl->m_hierarchyBox->SetItemHeight(24.0f * m_impl->m_fontScale);
            m_impl->m_hierarchyBox->SetFontSize(12.0f * m_impl->m_fontScale);
        }
        if (m_impl->m_titleBlock) {
            m_impl->m_titleBlock->SetFontSize(16.0f * m_impl->m_fontScale);
        }
        if (m_impl->m_toolboxHeader) {
            m_impl->m_toolboxHeader->SetFontSize(14.5f * m_impl->m_fontScale);
        }
        if (m_impl->m_treeHeader) {
            m_impl->m_treeHeader->SetFontSize(14.5f * m_impl->m_fontScale);
        }
        if (m_impl->m_surfaceHeader) {
            m_impl->m_surfaceHeader->SetFontSize(14.5f * m_impl->m_fontScale);
        }
        if (m_impl->m_inspectorHeader) {
            m_impl->m_inspectorHeader->SetFontSize(14.5f * m_impl->m_fontScale);
        }
        if (m_impl->m_statusLabel) {
            m_impl->m_statusLabel->SetFontSize(12.0f * m_impl->m_fontScale);
        }
        if (m_impl->m_toolboxSearch) {
            m_impl->m_toolboxSearch->SetFontSize(12.0f * m_impl->m_fontScale);
            m_impl->m_toolboxSearch->SetHeight(28.0f * m_impl->m_fontScale);
        }
        if (m_impl->m_treeSearch) {
            m_impl->m_treeSearch->SetFontSize(12.0f * m_impl->m_fontScale);
            m_impl->m_treeSearch->SetHeight(28.0f * m_impl->m_fontScale);
        }

        InvalidateVisual();
        InvalidateForm();
    };

    fontMinusBtn->OnClick([this, updateFontZoom]() -> void {
        updateFontZoom(m_impl->m_fontScale - 0.1f);
    });
    fontResetBtn->OnClick([updateFontZoom]() -> void {
        updateFontZoom(1.0f);
    });
    fontPlusBtn->OnClick([this, updateFontZoom]() -> void {
        updateFontZoom(m_impl->m_fontScale + 0.1f);
    });

    auto openBtn = std::make_shared<controls::Button>("📂 載入");
    openBtn->SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    openBtn->SetMargin(core::Thickness(2.0f));
    openBtn->OnClick([this]() -> void {
        dialogs::OpenFileDialog dlg;
        dlg.SetTitle("載入表單 AST 模型");
        dlg.SetFilter("Form JSON (*.form.json;*.json)|*.form.json;*.json|All Files (*.*)|*.*");
        dlg.SetDefaultExt("form.json");
        if (dlg.ShowDialog() == app::DialogResult::OK) {
            const std::string path(dlg.GetFileName());
            std::ifstream ifs(path);
            if (ifs.is_open()) {
                std::stringstream buffer;
                buffer << ifs.rdbuf();
                const std::string content = buffer.str();
                ifs.close();
                auto projRes = ProjectSerializer::Deserialize(content);
                if (projRes.has_value()) {
                    m_impl->m_project = std::move(*projRes.value());
                    m_impl->m_histories.clear();
                    m_impl->SwitchToActiveDocument();
                    InvalidateVisual();
                    if (m_impl->m_statusLabel) {
                        m_impl->m_statusLabel->SetText("已成功載入專案: " + path + " (" + std::to_string(m_impl->m_project.GetDocumentCount()) + " 頁)");
                    }
                } else {
                    if (m_impl->m_statusLabel) {
                        m_impl->m_statusLabel->SetText("載入反序列化失敗: " + projRes.error().message);
                    }
                }
            } else {
                if (m_impl->m_statusLabel) {
                    m_impl->m_statusLabel->SetText("載入失敗: 無法開啟檔案 " + path);
                }
            }
        }
    });

    auto saveBtn = std::make_shared<controls::Button>("💾 儲存");
    saveBtn->SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    saveBtn->SetMargin(core::Thickness(2.0f));
    saveBtn->OnClick([this]() -> void {
        dialogs::SaveFileDialog dlg;
        dlg.SetTitle("儲存表單 AST 模型");
        dlg.SetFilter("Form JSON (*.form.json;*.json)|*.form.json;*.json|All Files (*.*)|*.*");
        dlg.SetDefaultExt("form.json");
        const std::string defName = std::string(m_impl->m_project.GetProjectName()) + ".cppui.json";
        dlg.SetFileName(defName);
        if (dlg.ShowDialog() == app::DialogResult::OK) {
            const std::string path(dlg.GetFileName());
            const auto jsonRes = ProjectSerializer::Serialize(m_impl->m_project);
            if (jsonRes.has_value()) {
                std::ofstream ofs(path, std::ios::out | std::ios::trunc);
                if (ofs.is_open()) {
                    ofs << jsonRes.value();
                    ofs.close();
                    if (m_impl->m_statusLabel) {
                        m_impl->m_statusLabel->SetText("專案已成功儲存至: " + path);
                    }
                } else {
                    if (m_impl->m_statusLabel) {
                        m_impl->m_statusLabel->SetText("儲存失敗: 無法寫入檔案 " + path);
                    }
                }
            } else {
                if (m_impl->m_statusLabel) {
                    m_impl->m_statusLabel->SetText("序列化失敗: " + jsonRes.error().message);
                }
            }
        }
    });

    auto runBtn = std::make_shared<controls::Button>("▶ 預覽執行 (Live Run)");
    runBtn->SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    runBtn->SetMargin(core::Thickness(6.0f, 2.0f, 2.0f, 2.0f));
    runBtn->SetBackground(core::Color(24, 134, 75));
    runBtn->SetForeground(core::Color(255, 255, 255));
    runBtn->OnClick([this]() -> void { TriggerLiveRun(); });

    auto codeBtn = std::make_shared<controls::Button>("⚡ 程式碼預覽 (Code)");
    codeBtn->SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    codeBtn->SetMargin(core::Thickness(2.0f));
    codeBtn->SetBackground(core::Color(0, 122, 204));
    codeBtn->SetForeground(core::Color(255, 255, 255));
    codeBtn->OnClick([this]() -> void { TriggerCodePreview(); });

    auto themeBtn = std::make_shared<controls::Button>("🎨 主題");
    themeBtn->SetPadding(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f));
    themeBtn->SetMargin(core::Thickness(2.0f));
    themeBtn->OnClick([this]() -> void { ToggleTheme(); });

    auto exportBtn = std::make_shared<controls::Button>("📦 匯出 CMake");
    exportBtn->SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    exportBtn->SetMargin(core::Thickness(2.0f));
    exportBtn->SetBackground(core::Color(130, 70, 210));
    exportBtn->SetForeground(core::Color(255, 255, 255));
    exportBtn->OnClick([this]() -> void { TriggerExportProject(); });

    const auto toolbar = dsl::HStack({
        m_impl->m_titleBlock,
        openBtn,
        saveBtn,
        undoBtn,
        redoBtn,
        deleteBtn,
        fontMinusBtn,
        fontResetBtn,
        fontPlusBtn,
        runBtn,
        codeBtn,
        themeBtn,
        exportBtn
    })
    .Spacing(3)
    .Height(44)
    .Padding(8, 4)
    .Get();

    // 2. Left Sidebar (Toolbox & Hierarchy Tree) / 左側欄（工具箱與元件層級樹）
    m_impl->m_toolboxHeader = std::make_shared<controls::TextBlock>("🛠 控制項工具箱 (Toolbox)");
    m_impl->m_toolboxHeader->SetFontSize(14.5f);
    m_impl->m_toolboxHeader->SetFontWeight(text::FontWeight::Bold);
    m_impl->m_toolboxHeader->SetMargin(core::Thickness(4.0f, 6.0f, 4.0f, 2.0f));

    m_impl->m_toolboxSearch = std::make_shared<controls::TextBox>();
    m_impl->m_toolboxSearch->SetPlaceholder("🔍 搜尋控制項...");
    m_impl->m_toolboxSearch->SetFontSize(12.0f);
    m_impl->m_toolboxSearch->SetHeight(28.0f);
    m_impl->m_toolboxSearch->SetMargin(core::Thickness(2.0f, 2.0f, 2.0f, 4.0f));
    m_impl->m_toolboxSearch->OnTextChanged([this](const compat::string_view text) -> void {
        if (m_impl->m_toolbox) {
            m_impl->m_toolbox->SetFilterText(text);
        }
    });

    m_impl->m_treeHeader = std::make_shared<controls::TextBlock>("🌳 元件層級樹 (Hierarchy)");
    m_impl->m_treeHeader->SetFontSize(14.5f);
    m_impl->m_treeHeader->SetFontWeight(text::FontWeight::Bold);
    m_impl->m_treeHeader->SetMargin(core::Thickness(4.0f, 6.0f, 4.0f, 2.0f));

    m_impl->m_treeSearch = std::make_shared<controls::TextBox>();
    m_impl->m_treeSearch->SetPlaceholder("🔍 篩選元件樹...");
    m_impl->m_treeSearch->SetFontSize(12.0f);
    m_impl->m_treeSearch->SetHeight(28.0f);
    m_impl->m_treeSearch->SetMargin(core::Thickness(2.0f, 2.0f, 2.0f, 4.0f));
    m_impl->m_treeSearch->OnTextChanged([this](const compat::string_view text) -> void {
        m_impl->m_hierarchyFilter = std::string(text);
        m_impl->RebuildHierarchyTree();
    });

    auto leftSidebar = std::make_shared<layout::Grid>();
    leftSidebar->SetWidth(240.0f);
    leftSidebar->SetHorizontalAlignment(layout::HorizontalAlignment::Left);
    leftSidebar->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Pixel(26.0f)));
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Pixel(30.0f)));
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Star(1.1f)));
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Pixel(26.0f)));
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Pixel(30.0f)));
    leftSidebar->AddRow(layout::RowDefinition(layout::GridLength::Star(0.9f)));

    layout::Grid::SetRow(*m_impl->m_toolboxHeader, 0);
    layout::Grid::SetRow(*m_impl->m_toolboxSearch, 1);
    layout::Grid::SetRow(*m_impl->m_toolbox, 2);
    layout::Grid::SetRow(*m_impl->m_treeHeader, 3);
    layout::Grid::SetRow(*m_impl->m_treeSearch, 4);
    layout::Grid::SetRow(*m_impl->m_hierarchyBox, 5);

    leftSidebar->AddChild(m_impl->m_toolboxHeader);
    leftSidebar->AddChild(m_impl->m_toolboxSearch);
    leftSidebar->AddChild(m_impl->m_toolbox);
    leftSidebar->AddChild(m_impl->m_treeHeader);
    leftSidebar->AddChild(m_impl->m_treeSearch);
    leftSidebar->AddChild(m_impl->m_hierarchyBox);

    // 3. Center Main Workspace (Document Tabs + Design Surface) / 中央主工作區（多頁面分頁列 + 畫布表面）
    m_impl->m_surfaceHeader = std::make_shared<controls::TextBlock>("🎨 設計畫布表面 (Design Surface)");
    m_impl->m_surfaceHeader->SetFontSize(14.5f);
    m_impl->m_surfaceHeader->SetFontWeight(text::FontWeight::Bold);
    m_impl->m_surfaceHeader->SetMargin(core::Thickness(4.0f, 6.0f, 4.0f, 4.0f));

    m_impl->m_docTabBar = std::make_shared<layout::StackPanel>();
    m_impl->m_docTabBar->SetOrientation(layout::Orientation::Horizontal);
    m_impl->m_docTabBar->SetSpacing(2.0f);
    m_impl->m_docTabBar->SetMargin(core::Thickness(2.0f, 0.0f, 2.0f, 2.0f));
    m_impl->RebuildTabBar();

    auto centerArea = std::make_shared<layout::Grid>();
    centerArea->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    centerArea->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    centerArea->AddRow(layout::RowDefinition(layout::GridLength::Pixel(26.0f)));
    centerArea->AddRow(layout::RowDefinition(layout::GridLength::Pixel(34.0f)));
    centerArea->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f)));

    layout::Grid::SetRow(*m_impl->m_surfaceHeader, 0);
    layout::Grid::SetRow(*m_impl->m_docTabBar, 1);
    layout::Grid::SetRow(*m_impl->m_surface, 2);

    centerArea->AddChild(m_impl->m_surfaceHeader);
    centerArea->AddChild(m_impl->m_docTabBar);
    centerArea->AddChild(m_impl->m_surface);

    // 4. Right Sidebar (Property & Event Inspector) / 右側欄（屬性與事件檢查器）
    m_impl->m_inspectorHeader = std::make_shared<controls::TextBlock>("⚙ 屬性與事件檢查器 (Inspector)");
    m_impl->m_inspectorHeader->SetFontSize(14.5f);
    m_impl->m_inspectorHeader->SetFontWeight(text::FontWeight::Bold);
    m_impl->m_inspectorHeader->SetMargin(core::Thickness(4.0f, 6.0f, 4.0f, 4.0f));

    auto rightSidebar = std::make_shared<layout::Grid>();
    rightSidebar->SetWidth(310.0f);
    rightSidebar->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    rightSidebar->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    rightSidebar->AddRow(layout::RowDefinition(layout::GridLength::Pixel(26.0f)));
    rightSidebar->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f)));

    layout::Grid::SetRow(*m_impl->m_inspectorHeader, 0);
    layout::Grid::SetRow(*m_impl->m_inspector, 1);

    rightSidebar->AddChild(m_impl->m_inspectorHeader);
    rightSidebar->AddChild(m_impl->m_inspector);

    // 5. Bottom Status Bar / 底部狀態列 (Bottom Status Bar)
    m_impl->m_statusLabel = std::make_shared<controls::Label>("");
    m_impl->m_statusLabel->SetFontSize(12.0f);
    m_impl->m_statusLabel->SetForeground(core::Color(160, 164, 175));
    m_impl->m_statusLabel->SetMargin(core::Thickness(12.0f, 4.0f, 12.0f, 4.0f));
    m_impl->UpdateStatus();

    // Main workspace 3-column grid (240px, 1*, 310px)
    // 主工作區（三欄水平網格排版：左欄 240px，中欄 1* Star，右欄 310px）
    auto mainWorkspace = std::make_shared<layout::Grid>();
    mainWorkspace->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    mainWorkspace->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    mainWorkspace->AddColumn(layout::ColumnDefinition(layout::GridLength::Pixel(240.0f)));
    mainWorkspace->AddColumn(layout::ColumnDefinition(layout::GridLength::Star(1.0f)));
    mainWorkspace->AddColumn(layout::ColumnDefinition(layout::GridLength::Pixel(310.0f)));
    mainWorkspace->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f)));

    layout::Grid::SetColumn(*leftSidebar, 0);
    layout::Grid::SetColumn(*centerArea, 1);
    layout::Grid::SetColumn(*rightSidebar, 2);

    mainWorkspace->AddChild(leftSidebar);
    mainWorkspace->AddChild(centerArea);
    mainWorkspace->AddChild(rightSidebar);

    // Full window vertical grid (44px toolbar, 1* workspace, 28px status bar)
    // 全視窗垂直網格排版（頂部工具列 44px，中間工作區 1*，底部狀態列 28px）
    auto rootGrid = std::make_shared<layout::Grid>();
    rootGrid->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
    rootGrid->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
    rootGrid->AddRow(layout::RowDefinition(layout::GridLength::Pixel(44.0f)));
    rootGrid->AddRow(layout::RowDefinition(layout::GridLength::Star(1.0f)));
    rootGrid->AddRow(layout::RowDefinition(layout::GridLength::Pixel(28.0f)));

    layout::Grid::SetRow(*toolbar, 0);
    layout::Grid::SetRow(*mainWorkspace, 1);
    layout::Grid::SetRow(*m_impl->m_statusLabel, 2);

    rootGrid->AddChild(toolbar);
    rootGrid->AddChild(mainWorkspace);
    rootGrid->AddChild(m_impl->m_statusLabel);

    SetContent(rootGrid);
}

DesignerMainWindow::~DesignerMainWindow() = default;

auto DesignerMainWindow::GetDocument() noexcept -> FormDocumentNode& {
    return *m_impl->GetActiveDoc();
}

auto DesignerMainWindow::GetProject() noexcept -> ProjectDocument& {
    return m_impl->m_project;
}

auto DesignerMainWindow::TriggerLiveRun() -> void {
    auto* const activeDoc = m_impl->GetActiveDoc();
    if (!activeDoc) return;
    const auto liveForm = preview::LiveFormRunner::CreateForm(*activeDoc);
    if (liveForm) {
        liveForm->SetTitle("【試運行 (Live Run)】" + activeDoc->GetSettings().className);
        liveForm->Show();
    }
}

auto DesignerMainWindow::TriggerCodePreview() -> void {
    auto* const activeDoc = m_impl->GetActiveDoc();
    if (!activeDoc) return;
    if (!m_impl->m_codeWindow || m_impl->m_codeWindow->IsDisposed()) {
        m_impl->m_codeWindow = std::make_shared<preview::CodePreviewWindow>(
            activeDoc,
            &m_impl->m_surface->GetSelectionModel()
        );
        m_impl->m_codeWindow->OnClosed([this](app::Form&, const app::FormClosedEventArgs&) -> void {
            m_impl->m_codeWindow = nullptr;
        });
    } else {
        m_impl->m_codeWindow->SetDocument(activeDoc);
    }
    m_impl->m_codeWindow->RefreshCode();
    m_impl->m_codeWindow->Show();
}

auto DesignerMainWindow::ToggleTheme() -> void {
    const auto currentMode = theme::ThemeManager::Get().GetCurrentTheme().GetMode();
    if (currentMode == theme::ThemeMode::Dark) {
        theme::ThemeManager::Get().SetThemeMode(theme::ThemeMode::Light);
    } else {
        theme::ThemeManager::Get().SetThemeMode(theme::ThemeMode::Dark);
    }
}

auto DesignerMainWindow::TriggerExportProject() -> void {
    dialogs::FolderBrowserDialog dlg;
    dlg.SetTitle("選擇 CMake 專案匯出資料夾");
    if (!m_impl->m_lastExportDir.empty()) {
        dlg.SetInitialDirectory(m_impl->m_lastExportDir);
    } else {
        std::error_code ec;
        const auto cwd = compat::filesystem::current_path(ec);
        if (!ec) {
            dlg.SetInitialDirectory(cwd.string());
        }
    }

    if (dlg.ShowDialog() != app::DialogResult::OK) {
        if (m_impl->m_statusLabel) {
            m_impl->m_statusLabel->SetText("已取消匯出 CMake 專案");
        }
        return;
    }

    const std::string chosenDir(dlg.GetSelectedPath());
    if (chosenDir.empty()) {
        return;
    }
    m_impl->m_lastExportDir = chosenDir;

    const compat::filesystem::path dirPath(chosenDir);
    std::string derivedProject = dirPath.filename().string();
    if (derivedProject.empty()) {
        derivedProject = std::string(m_impl->m_project.GetProjectName());
    }
    if (derivedProject.empty()) {
        derivedProject = "CppUIApp";
    }

    auto* const startupDoc = m_impl->m_project.GetStartupDocument();
    exporter::ProjectExportOptions opts;
    opts.outputDirectory = chosenDir;
    opts.projectName = derivedProject;
    opts.formClassName = startupDoc ? startupDoc->GetSettings().className : "MainForm";
    opts.targetNamespace = startupDoc ? startupDoc->GetSettings().targetNamespace : std::string(m_impl->m_project.GetDefaultNamespace());
    opts.incrementalUserCode = true;

    const auto result = exporter::ProjectExporter::ExportMultiPageProject(m_impl->m_project, opts);
    if (result.success) {
        if (m_impl->m_statusLabel) {
            m_impl->m_statusLabel->SetText("專案匯出成功！目標路徑: " + opts.outputDirectory);
        }
        dialogs::MessageBox::Show(
            "CMake 專案匯出成功！\n\n專案名稱: " + opts.projectName +
            "\n匯出路徑: " + opts.outputDirectory +
            "\n新增檔案: " + std::to_string(result.generatedFiles.size()) +
            " | 更新檔案: " + std::to_string(result.updatedFiles.size()),
            "匯出 CMake 成功",
            dialogs::MessageBoxButtons::OK,
            dialogs::MessageBoxIcon::Information
        );
    } else {
        if (m_impl->m_statusLabel) {
            m_impl->m_statusLabel->SetText("專案匯出失敗: " + result.errorMessage);
        }
        dialogs::MessageBox::Show(
            "CMake 專案匯出失敗：\n" + result.errorMessage,
            "匯出錯誤",
            dialogs::MessageBoxButtons::OK,
            dialogs::MessageBoxIcon::Error
        );
    }
}

} // namespace tool
} // namespace designer
} // namespace cppui
