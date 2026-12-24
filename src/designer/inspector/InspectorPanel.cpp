// filepath: src/designer/inspector/InspectorPanel.cpp
/**
 * @file InspectorPanel.cpp
 * @brief Implementation of the property and event InspectorPanel control.
 *        CPPUI Designer 屬性與事件檢查器主控制項實作。
 */

#include "ui/designer/inspector/InspectorPanel.hpp"
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "compat/Compat.hpp"
#include "ui/reactive/Signal.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/inspector/InheritanceMetadataRegistry.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/inspector/PropertyEditors.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/ast/IdentifierValidator.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/PropertyCommands.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/WidgetCommands.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/MacroCommand.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBox.hpp"
#include "compat/Compat.hpp"
#include "ui/dialogs/OpenFileDialog.hpp"
#include "compat/Compat.hpp"
#include "ui/input/FocusManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <utility>

namespace cppui {
namespace designer {
namespace inspector {

namespace {

struct CategoryGroupDef final {
    PropertyCategory cat;
    const char* title;
};

constexpr std::array<CategoryGroupDef, 5> kCategoryGroups = {{
    { PropertyCategory::Common,     "一般屬性 (Common)" },
    { PropertyCategory::Layout,     "版面與尺寸 (Layout)" },
    { PropertyCategory::Appearance, "外觀與色彩 (Appearance)" },
    { PropertyCategory::Text,       "文字排版 (Text)" },
    { PropertyCategory::Behavior,   "行為狀態 (Behavior)" }
}};

auto ToLower(std::string s) -> std::string {
    compat::ranges::transform(s, s.begin(), [](const char c) noexcept -> char {
        return static_cast<char>(std::tolower(static_cast<std::uint8_t>(c)));
    });
    return s;
}

auto ContainsIgnoreCase(const compat::string_view haystack, const compat::string_view needle) -> bool {
    const std::string h = ToLower(std::string(haystack));
    const std::string n = ToLower(std::string(needle));
    return h.find(n) != std::string::npos;
}

auto FormatValueString(const PropertyValue& val, const compat::string_view propName = "") -> std::string {
    if (val.IsEmpty()) return "";
    if (const auto v = val.Get<layout::Visibility>()) {
        switch (*v) {
            case layout::Visibility::Visible:   return "Visible";
            case layout::Visibility::Hidden:    return "Hidden";
            case layout::Visibility::Collapsed: return "Collapsed";
        }
    }
    if (const auto h = val.Get<layout::HorizontalAlignment>()) {
        switch (*h) {
            case layout::HorizontalAlignment::Left:    return "Left";
            case layout::HorizontalAlignment::Center:  return "Center";
            case layout::HorizontalAlignment::Right:   return "Right";
            case layout::HorizontalAlignment::Stretch: return "Stretch";
        }
    }
    if (const auto va = val.Get<layout::VerticalAlignment>()) {
        switch (*va) {
            case layout::VerticalAlignment::Top:     return "Top";
            case layout::VerticalAlignment::Center:  return "Center";
            case layout::VerticalAlignment::Bottom:  return "Bottom";
            case layout::VerticalAlignment::Stretch: return "Stretch";
        }
    }
    if (const auto o = val.Get<layout::Orientation>()) {
        switch (*o) {
            case layout::Orientation::Horizontal: return "Horizontal";
            case layout::Orientation::Vertical:   return "Vertical";
        }
    }
    if (const auto i = val.Get<std::int32_t>()) {
        if (propName == "FontWeight") {
            switch (*i) {
                case 100: return "Thin";
                case 200: return "ExtraLight";
                case 300: return "Light";
                case 350: return "SemiLight";
                case 400: return "Normal";
                case 500: return "Medium";
                case 600: return "SemiBold";
                case 700: return "Bold";
                case 800: return "ExtraBold";
                case 900: return "Black";
                case 950: return "ExtraBlack";
                default: break;
            }
        }
        return std::to_string(*i);
    }
    if (const auto d = val.Get<double>()) {
        if (propName == "FontWeight") {
            const std::int32_t w = static_cast<std::int32_t>(std::llround(*d));
            switch (w) {
                case 100: return "Thin";
                case 200: return "ExtraLight";
                case 300: return "Light";
                case 350: return "SemiLight";
                case 400: return "Normal";
                case 500: return "Medium";
                case 600: return "SemiBold";
                case 700: return "Bold";
                case 800: return "ExtraBold";
                case 900: return "Black";
                case 950: return "ExtraBlack";
                default: return std::to_string(w);
            }
        }
        std::array<char, 32> buf{};
        std::snprintf(buf.data(), buf.size(), "%.1f", *d);
        return std::string(buf.data());
    }
    if (const auto s = val.Get<std::string>()) return *s;
    if (const auto c = val.Get<core::Color>()) {
        std::array<char, 32> buf{};
        std::snprintf(buf.data(), buf.size(), "#%02X%02X%02X", c->r, c->g, c->b);
        return std::string(buf.data());
    }
    if (const auto t = val.Get<core::Thickness>()) {
        std::array<char, 64> buf{};
        std::snprintf(buf.data(), buf.size(), "%.0f, %.0f, %.0f, %.0f", t->left, t->top, t->right, t->bottom);
        return std::string(buf.data());
    }
    return "...";
}

auto DrawRectOutline(
    rendering::DrawingContext& dc,
    const core::Rect& rect,
    const core::Color color,
    const float stroke = 1.0f
) -> void {
    dc.DrawLine(core::Point(rect.x, rect.y), core::Point(rect.x + rect.width, rect.y), color, stroke);
    dc.DrawLine(core::Point(rect.x + rect.width, rect.y), core::Point(rect.x + rect.width, rect.y + rect.height), color, stroke);
    dc.DrawLine(core::Point(rect.x + rect.width, rect.y + rect.height), core::Point(rect.x, rect.y + rect.height), color, stroke);
    dc.DrawLine(core::Point(rect.x, rect.y + rect.height), core::Point(rect.x, rect.y), color, stroke);
}

auto CollectCategoryProps(
    const std::vector<InspectedProperty>& props,
    const PropertyCategory cat
) -> std::vector<const InspectedProperty*> {
    std::vector<const InspectedProperty*> result;
    for (const auto& p : props | compat::views::filter([cat](const InspectedProperty& item) noexcept -> bool {
             return item.category == cat;
         })) {
        result.push_back(&p);
    }
    return result;
}

} // anonymous namespace

struct InspectorPanel::Impl final {
    InspectorPanel* owner = nullptr;
    FormDocumentNode* document = nullptr;
    CommandHistoryManager* historyManager = nullptr;
    surface::SelectionModel* selectionModel = nullptr;

    InspectorTab currentTab = InspectorTab::Properties;
    std::string filterText;
    float scrollY = 0.0f;
    float fontScale = 1.0f;

    // Filter search box and inline editor control instances
    // 搜尋與行內文字編輯器控制項實例
    std::shared_ptr<controls::TextBox> searchTextBox;
    std::shared_ptr<controls::TextBox> inlineEditor;

    std::string editingPropName;
    bool isEditingAttached = false;
    core::Rect editingRect;

    // Floating enum dropdown popup state
    // 列舉浮動下拉選單狀態
    struct ActiveDropdown final {
        std::string propName;
        bool isAttached = false;
        core::Rect popupRect;
        std::vector<std::string> options;
    };
    compat::optional<ActiveDropdown> activeDropdown;

    auto StartInlineEdit(
        const std::string& name,
        bool isAttached,
        const std::string& initialText,
        const core::Rect& rect
    ) -> void;
    auto CommitInlineEdit() -> void;

    auto CancelInlineEdit() -> void {
        editingPropName.clear();
        inlineEditor->SetVisible(false);
        activeDropdown = compat::nullopt;
        owner->InvalidateVisual();
    }

    DesignerEvent<PropertyChangePayload> propertyChangedSignal;
    DesignerEvent<EventChangePayload> eventChangedSignal;
    DesignerEvent<InspectorTab> tabChangedSignal;
    reactive::ScopedConnection selectionConn;

    COMPAT_NODISCARD auto GetSelectedNodes() const -> std::vector<WidgetNode*> {
        if (!document || !selectionModel) {
            return {};
        }
        std::vector<WidgetNode*> nodes;
        for (const auto& uuid : selectionModel->GetSelectedUuids()) {
            if (auto* const node = document->FindByUuid(uuid)) {
                nodes.push_back(node);
            }
        }
        return nodes;
    }

    auto ApplyEditedValue(
        const compat::string_view name,
        const bool attached,
        const PropertyValue& val
    ) const -> void {
        if (attached) {
            [[maybe_unused]] const bool ok = owner->ChangeAttachedProperty(name, val);
        } else {
            [[maybe_unused]] const bool ok = owner->ChangeProperty(name, val);
        }
    }
};

InspectorPanel::InspectorPanel(
    FormDocumentNode* const document,
    CommandHistoryManager* const historyManager,
    surface::SelectionModel* const selectionModel
) : m_impl(std::make_unique<Impl>()) {
    m_impl->owner = this;
    m_impl->document = document;
    m_impl->historyManager = historyManager;
    m_impl->selectionModel = selectionModel;
    if (m_impl->selectionModel) {
        m_impl->selectionConn = m_impl->selectionModel->SelectionChangedSignal().Connect(
            GetLifetimeToken(),
            [this](const std::vector<std::string>&) -> void {
                m_impl->scrollY = 0.0f;
                m_impl->CancelInlineEdit();
                InvalidateVisual();
            }
        );
    }

    // Create real search filter TextBox
    // 建立搜尋篩選文字框 (Real TextBox)
    m_impl->searchTextBox = std::make_shared<controls::TextBox>();
    m_impl->searchTextBox->SetPlaceholder("🔍 搜尋屬性或事件 (Filter)...");
    m_impl->searchTextBox->SetFontSize(12.0f);
    m_impl->searchTextBox->SetCornerRadius(3.0f);
    m_impl->searchTextBox->SetPadding(core::Thickness(6.0f, 3.0f, 6.0f, 3.0f));
    m_impl->searchTextBox->OnTextChanged([this](const compat::string_view text) -> void {
        if (m_impl->filterText != text) {
            m_impl->filterText = std::string(text);
            m_impl->scrollY = 0.0f;
            InvalidateVisual();
        }
    });
    AddVisualChild(m_impl->searchTextBox);

    // Create real inline property editor TextBox with selection, caret & clipboard support
    // 建立行內屬性設定文字框 (Real TextBox with Selection, Caret & Clipboard support)
    m_impl->inlineEditor = std::make_shared<controls::TextBox>();
    m_impl->inlineEditor->SetVisible(false);
    m_impl->inlineEditor->SetFontSize(11.5f);
    m_impl->inlineEditor->SetCornerRadius(3.0f);
    m_impl->inlineEditor->SetPadding(core::Thickness(4.0f, 2.0f, 4.0f, 2.0f));
    m_impl->inlineEditor->OnKeyDown([this](input::KeyEventArgs& e) -> void {
        const auto k = e.GetKey();
        if (k == input::Key::Enter) {
            m_impl->CommitInlineEdit();
            e.SetHandled(true);
        } else if (k == input::Key::Escape) {
            m_impl->CancelInlineEdit();
            e.SetHandled(true);
        }
    });
    m_impl->inlineEditor->OnLostFocus([this]([[maybe_unused]] input::FocusEventArgs& e) -> void {
        m_impl->CommitInlineEdit();
    });
    AddVisualChild(m_impl->inlineEditor);

    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    m_impl->searchTextBox->ApplyTheme(theme);
    m_impl->inlineEditor->ApplyTheme(theme);

    SetClipToBounds(true);
    SetFocusable(true);
}

InspectorPanel::~InspectorPanel() = default;

auto InspectorPanel::SetDocument(FormDocumentNode* const document) -> void {
    m_impl->document = document;
}

auto InspectorPanel::GetDocument() const noexcept -> FormDocumentNode* {
    return m_impl->document;
}

auto InspectorPanel::SetHistoryManager(CommandHistoryManager* const historyManager) -> void {
    m_impl->historyManager = historyManager;
}

auto InspectorPanel::GetHistoryManager() const noexcept -> CommandHistoryManager* {
    return m_impl->historyManager;
}

auto InspectorPanel::SetSelectionModel(surface::SelectionModel* const selectionModel) -> void {
    m_impl->selectionModel = selectionModel;
    if (m_impl->selectionModel) {
        m_impl->selectionConn = m_impl->selectionModel->SelectionChangedSignal().Connect(
            GetLifetimeToken(),
            [this](const std::vector<std::string>&) -> void {
                m_impl->scrollY = 0.0f;
                m_impl->CancelInlineEdit();
                InvalidateVisual();
            }
        );
    }
}

auto InspectorPanel::GetSelectionModel() const noexcept -> surface::SelectionModel* {
    return m_impl->selectionModel;
}

auto InspectorPanel::SetCurrentTab(const InspectorTab tab) -> void {
    if (m_impl->currentTab != tab) {
        m_impl->CommitInlineEdit();
        m_impl->currentTab = tab;
        m_impl->scrollY = 0.0f;
        m_impl->tabChangedSignal.Notify(tab);
    }
}

auto InspectorPanel::GetCurrentTab() const noexcept -> InspectorTab {
    return m_impl->currentTab;
}

auto InspectorPanel::SetFilterText(const compat::string_view filter) -> void {
    m_impl->filterText = std::string(filter);
    if (m_impl->searchTextBox->GetText() != filter) {
        m_impl->searchTextBox->SetText(std::string(filter));
    }
    m_impl->scrollY = 0.0f;
    InvalidateVisual();
}

auto InspectorPanel::GetFilterText() const noexcept -> const std::string& {
    return m_impl->filterText;
}

auto InspectorPanel::SetFontScale(const float scale) -> void {
    m_impl->fontScale = compat::clamp(scale, 0.5f, 5.0f);
    m_impl->searchTextBox->SetFontSize(12.0f * m_impl->fontScale);
    m_impl->inlineEditor->SetFontSize(11.5f * m_impl->fontScale);
    InvalidateVisual();
}

auto InspectorPanel::GetFontScale() const noexcept -> float {
    return m_impl->fontScale;
}

auto InspectorPanel::MeasureOverride(const core::Size availableSize) -> core::Size {
    float w = availableSize.width;
    if (std::isinf(w) || w <= 0.0f) {
        w = (GetWidth() > 0.0f) ? GetWidth() : 310.0f;
    }
    m_impl->searchTextBox->Measure(core::Size((std::max)(0.0f, w - 16.0f), 26.0f));
    if (m_impl->inlineEditor->IsVisible()) {
        m_impl->inlineEditor->Measure(m_impl->editingRect.GetSize());
    }
    return availableSize;
}

auto InspectorPanel::ArrangeOverride(const core::Size finalSize) -> void {
    m_impl->searchTextBox->Arrange(core::Rect(8.0f, 74.0f, (std::max)(0.0f, finalSize.width - 16.0f), 26.0f));
    if (m_impl->inlineEditor->IsVisible()) {
        m_impl->inlineEditor->Arrange(m_impl->editingRect);
    }
}

auto InspectorPanel::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    m_impl->searchTextBox->ApplyTheme(theme);
    m_impl->inlineEditor->ApplyTheme(theme);
}

auto InspectorPanel::Impl::StartInlineEdit(
    const std::string& name,
    const bool isAttached,
    const std::string& initialText,
    const core::Rect& rect
) -> void {
    CommitInlineEdit();
    editingPropName = name;
    isEditingAttached = isAttached;
    editingRect = rect;
    inlineEditor->SetText(initialText);
    inlineEditor->SetVisible(true);
    inlineEditor->Measure(rect.GetSize());
    inlineEditor->Arrange(rect);
    input::FocusManager::Get().SetFocus(inlineEditor.get());
    inlineEditor->SelectAll();
    owner->InvalidateVisual();
}

auto InspectorPanel::Impl::CommitInlineEdit() -> void {
    if (editingPropName.empty()) {
        return;
    }
    const std::string name = editingPropName;
    const bool attached = isEditingAttached;
    const std::string buf(inlineEditor->GetText());
    inlineEditor->SetVisible(false);
    editingPropName.clear();

    const auto p = owner->FindProperty(name);
    if (!p) {
        owner->InvalidateVisual();
        return;
    }

    if (p->currentValue.Is<double>()) {
        if (const auto res = PropertyEditorModel::ParseNumber(buf, false); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        }
    } else if (p->currentValue.Is<std::int32_t>()) {
        if (const auto res = PropertyEditorModel::ParseNumber(buf, true); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        }
    } else if (p->currentValue.Is<bool>()) {
        if (const auto res = PropertyEditorModel::ParseBool(buf); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        }
    } else if (p->currentValue.Is<core::Thickness>()) {
        if (const auto res = PropertyEditorModel::ParseThickness(buf); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        }
    } else if (p->currentValue.Is<core::Color>()) {
        if (const auto res = PropertyEditorModel::ParseColor(buf); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        }
    } else if (!p->enumOptions.empty()) {
        if (const auto res = PropertyEditorModel::ParseEnum(name, buf); res.has_value()) {
            ApplyEditedValue(name, attached, res.value());
        } else {
            ApplyEditedValue(name, attached, PropertyValue(buf));
        }
    } else {
        ApplyEditedValue(name, attached, PropertyValue(buf));
    }

    owner->InvalidateVisual();
}

auto InspectorPanel::GetInspectedProperties() const -> std::vector<InspectedProperty> {
    if (!m_impl->document) {
        return {};
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();
    std::vector<InspectedProperty> results;

    // 1. When nothing is selected, inspect FormDocument root window properties
    // 1. 若尚未選取任何節點，呈現 FormDocument 根視窗屬性
    if (selectedNodes.empty()) {
        const auto& docDescriptors = InheritanceMetadataRegistry::GetDescriptorsForType(NodeType::FormDocument);
        const auto& s = m_impl->document->GetSettings();

        for (const auto& desc : docDescriptors | compat::views::filter([&](const PropertyDescriptor& d) -> bool {
                 return m_impl->filterText.empty() || ContainsIgnoreCase(d.name, m_impl->filterText);
             })) {
            InspectedProperty p;
            p.name = desc.name;
            p.displayName = desc.name;
            p.category = desc.category;
            p.typeName = InheritanceMetadataRegistry::GetFriendlyTypeName(desc.defaultValue);
            p.defaultValue = desc.defaultValue;
            p.isAttached = false;
            p.isReadOnly = desc.isReadOnly;
            p.valueState = MultiValueState::SingleValue;
            p.enumOptions = InheritanceMetadataRegistry::GetEnumOptions(desc.name);

            if (desc.name == "DocumentKind") {
                p.currentValue = PropertyValue(std::string(s.documentKind == DocumentKind::Page ? "Page" : "Form"));
            } else if (desc.name == "ResultType") {
                p.currentValue = PropertyValue(s.resultType);
            } else if (desc.name == "ClassName") {
                p.currentValue = PropertyValue(s.className);
            } else if (desc.name == "TargetNamespace") {
                p.currentValue = PropertyValue(s.targetNamespace);
            } else if (desc.name == "Title") {
                p.currentValue = PropertyValue(s.title);
            } else if (desc.name == "Width") {
                p.currentValue = PropertyValue(static_cast<double>(s.initialSize.width));
            } else if (desc.name == "Height") {
                p.currentValue = PropertyValue(static_cast<double>(s.initialSize.height));
            } else if (desc.name == "DefaultTheme") {
                p.currentValue = PropertyValue(s.defaultTheme);
            } else if (desc.name == "UseMvvm") {
                p.currentValue = PropertyValue(s.useMvvm);
            } else if (desc.name == "UseIoC") {
                p.currentValue = PropertyValue(s.useIoC);
            } else if (desc.name == "Background") {
                p.currentValue = m_impl->document->GetRoot()
                    ? m_impl->document->GetRoot()->GetProperty("Background").value_or(desc.defaultValue)
                    : desc.defaultValue;
            } else if (desc.name == "Padding") {
                p.currentValue = m_impl->document->GetRoot()
                    ? m_impl->document->GetRoot()->GetProperty("Padding").value_or(desc.defaultValue)
                    : desc.defaultValue;
            } else if (desc.name == "StartPosition") {
                p.currentValue = PropertyValue(s.startPosition);
            } else if (desc.name == "WindowState") {
                p.currentValue = PropertyValue(s.windowState);
            } else if (desc.name == "Topmost") {
                p.currentValue = PropertyValue(s.topmost);
            } else if (desc.name == "ShowInTaskbar") {
                p.currentValue = PropertyValue(s.showInTaskbar);
            } else if (desc.name == "AutoSize") {
                p.currentValue = PropertyValue(s.autoSize);
            } else if (desc.name == "AutoSizeMode") {
                p.currentValue = PropertyValue(s.autoSizeMode);
            } else {
                p.currentValue = desc.defaultValue;
            }

            results.push_back(std::move(p));
        }
        return results;
    }

    // 2. Collect node types across selection
    // 2. 收集所有選取節點之型別
    std::vector<NodeType> nodeTypes;
    nodeTypes.reserve(selectedNodes.size());
    for (const auto* const n : selectedNodes) {
        nodeTypes.push_back(n->GetType());
    }

    // 3. Compute shared property intersection
    // 3. 計算交集屬性
    auto commonProps = InheritanceMetadataRegistry::ComputePropertyIntersection(nodeTypes);

    // 4. Context-aware parent attached properties
    // 4. 動態感知父容器附加屬性 (Context-Aware Attached Properties)
    compat::optional<NodeType> commonParentType;
    bool allSameParentType = true;
    for (std::size_t i = 0; i < selectedNodes.size(); ++i) {
        const WidgetNode* const parent = selectedNodes[i]->GetParent();
        const compat::optional<NodeType> pType = parent ? compat::make_optional(parent->GetType()) : compat::nullopt;
        if (i == 0) {
            commonParentType = pType;
        } else if (commonParentType != pType) {
            allSameParentType = false;
            break;
        }
    }

    auto attachedProps = allSameParentType
        ? InheritanceMetadataRegistry::GetAttachedPropertiesForParent(commonParentType)
        : InheritanceMetadataRegistry::GetAttachedPropertiesForParent(compat::nullopt);

    // 5. Combine attached properties (top) and intrinsic properties
    // 5. 組合附加屬性（置頂）與固有屬性
    std::vector<std::pair<PropertyDescriptor, bool>> allDescriptors;
    allDescriptors.reserve(attachedProps.size() + commonProps.size());
    for (auto&& ap : attachedProps) {
        allDescriptors.emplace_back(std::move(ap), true);
    }
    for (auto&& cp : commonProps) {
        allDescriptors.emplace_back(std::move(cp), false);
    }

    // 6. Determine multi-selection value consistency (SingleValue vs Mixed)
    // 6. 遍歷並判斷多選數值一致性 (SingleValue vs Mixed)
    for (const auto& [desc, isAttached] : allDescriptors) {
        if (!m_impl->filterText.empty() && !ContainsIgnoreCase(desc.name, m_impl->filterText)) {
            continue;
        }

        InspectedProperty ip;
        ip.name = desc.name;
        ip.displayName = desc.name;
        ip.category = desc.category;
        ip.typeName = InheritanceMetadataRegistry::GetFriendlyTypeName(desc.defaultValue);
        ip.defaultValue = desc.defaultValue;
        ip.isAttached = isAttached;
        ip.isReadOnly = desc.isReadOnly;
        ip.enumOptions = InheritanceMetadataRegistry::GetEnumOptions(desc.name);
        ip.themeTokenSuggestions = InheritanceMetadataRegistry::GetThemeTokenSuggestions(desc.name);

        const auto readNodeValue = [&](const WidgetNode* const n) -> PropertyValue {
            if (!isAttached && desc.name == "Name") {
                if (const auto disp = n->GetProperty("DisplayName")) {
                    if (const auto s = disp->Get<std::string>(); s.has_value() && !s->empty()) {
                        return *disp;
                    }
                }
                return PropertyValue(n->GetName());
            }
            if (!isAttached && desc.name == "MemberName") {
                return PropertyValue(n->GetName());
            }
            return isAttached
                ? n->GetAttachedProperty(desc.name).value_or(desc.defaultValue)
                : n->GetProperty(desc.name).value_or(desc.defaultValue);
        };

        const PropertyValue firstVal = readNodeValue(selectedNodes[0]);
        const bool isMixed = compat::ranges::any_of(
            selectedNodes | compat::views::drop(1),
            [&](const WidgetNode* const n) -> bool {
                return readNodeValue(n) != firstVal;
            }
        );

        ip.currentValue = firstVal;
        ip.valueState = isMixed ? MultiValueState::Mixed : MultiValueState::SingleValue;

        results.push_back(std::move(ip));
    }

    return results;
}

auto InspectorPanel::GetInspectedEvents() const -> std::vector<EventBindingState> {
    if (!m_impl->document) {
        return {};
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        const auto& formEvents = InheritanceMetadataRegistry::GetEventDescriptorsForType(NodeType::FormDocument);
        std::vector<EventBindingState> results;
        for (const auto& evDesc : formEvents | compat::views::filter([&](const EventDescriptor& ev) -> bool {
                 return m_impl->filterText.empty() || ContainsIgnoreCase(ev.eventName, m_impl->filterText);
             })) {
            EventBindingState state;
            state.descriptor = evDesc;
            state.isMvvmCommand = false;

            if (m_impl->document->GetRoot()) {
                const auto& bindings = m_impl->document->GetRoot()->GetEventBindings();
                if (const auto it = compat::ranges::find_if(bindings, [&](const auto& b) -> bool {
                        return b.eventName == evDesc.eventName;
                    }); it != bindings.end()) {
                    state.boundHandlerOrCommand = it->handlerName;
                    state.isBound = true;
                }
            }

            results.push_back(std::move(state));
        }
        return results;
    }

    std::vector<NodeType> nodeTypes;
    nodeTypes.reserve(selectedNodes.size());
    for (const auto* const n : selectedNodes) {
        nodeTypes.push_back(n->GetType());
    }

    const auto commonEvents = InheritanceMetadataRegistry::ComputeEventIntersection(nodeTypes);
    std::vector<EventBindingState> results;

    for (const auto& evDesc : commonEvents | compat::views::filter([&](const EventDescriptor& ev) -> bool {
             return m_impl->filterText.empty() || ContainsIgnoreCase(ev.eventName, m_impl->filterText);
         })) {
        EventBindingState state;
        state.descriptor = evDesc;
        state.isMvvmCommand = evDesc.isCommand;

        const auto& bindings = selectedNodes[0]->GetEventBindings();
        if (const auto it = compat::ranges::find_if(bindings, [&](const auto& b) -> bool {
                return b.eventName == evDesc.eventName;
            }); it != bindings.end()) {
            state.boundHandlerOrCommand = it->handlerName;
            state.isBound = true;
        }

        if (!state.isBound && evDesc.isCommand) {
            const auto& dataBindings = selectedNodes[0]->GetDataBindings();
            if (const auto it = compat::ranges::find_if(dataBindings, [&](const auto& db) -> bool {
                    return db.propertyName == evDesc.eventName;
                }); it != dataBindings.end()) {
                state.boundHandlerOrCommand = it->sourcePath;
                state.isBound = true;
                state.isMvvmCommand = true;
            }
        }

        results.push_back(std::move(state));
    }

    return results;
}

auto InspectorPanel::FindProperty(const compat::string_view name) const -> compat::optional<InspectedProperty> {
    const auto props = GetInspectedProperties();
    const auto it = compat::ranges::find_if(props, [name](const InspectedProperty& p) -> bool {
        return p.name == name;
    });
    if (it != props.end()) {
        return *it;
    }
    return compat::nullopt;
}

auto InspectorPanel::ChangeProperty(const compat::string_view propName, const PropertyValue& newValue) -> bool {
    if (!m_impl->document) {
        return false;
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();

    // 1. When nothing is selected, edit FormDocument root settings
    // 1. 若無選取節點，修改 FormDocument 根視窗屬性
    if (selectedNodes.empty()) {
        auto s = m_impl->document->GetSettings();
        bool handled = false;
        if (propName == "DocumentKind" && newValue.Is<std::string>()) {
            const std::string kindStr = newValue.Get<std::string>().value_or("Form");
            if (kindStr != "Form" && kindStr != "Page") {
                return false;
            }
            s.documentKind = (kindStr == "Page") ? DocumentKind::Page : DocumentKind::Form;
            handled = true;
        } else if (propName == "ResultType" && newValue.Is<std::string>()) {
            s.resultType = newValue.Get<std::string>().value_or("");
            handled = true;
        } else if (propName == "ClassName" && newValue.Is<std::string>()) {
            s.className = newValue.Get<std::string>().value();
            handled = true;
        } else if (propName == "TargetNamespace" && newValue.Is<std::string>()) {
            s.targetNamespace = newValue.Get<std::string>().value();
            handled = true;
        } else if (propName == "Title" && newValue.Is<std::string>()) {
            s.title = newValue.Get<std::string>().value();
            handled = true;
        } else if (propName == "Width") {
            double w = 0.0;
            if (newValue.Is<double>()) w = newValue.Get<double>().value();
            else if (newValue.Is<std::int32_t>()) w = static_cast<double>(newValue.Get<std::int32_t>().value());
            else return false;

            if (w < 0.0) return false;
            s.initialSize.width = static_cast<float>(w);
            handled = true;
        } else if (propName == "Height") {
            double h = 0.0;
            if (newValue.Is<double>()) h = newValue.Get<double>().value();
            else if (newValue.Is<std::int32_t>()) h = static_cast<double>(newValue.Get<std::int32_t>().value());
            else return false;

            if (h < 0.0) return false;
            s.initialSize.height = static_cast<float>(h);
            handled = true;
        } else if (propName == "DefaultTheme" && newValue.Is<std::string>()) {
            s.defaultTheme = newValue.Get<std::string>().value();
            handled = true;
        } else if (propName == "UseMvvm" && newValue.Is<bool>()) {
            s.useMvvm = newValue.Get<bool>().value_or(false);
            handled = true;
        } else if (propName == "UseIoC" && newValue.Is<bool>()) {
            s.useIoC = newValue.Get<bool>().value_or(false);
            handled = true;
        } else if (propName == "Background" && m_impl->document->GetRoot()) {
            m_impl->document->GetRoot()->SetProperty("Background", newValue);
            handled = true;
        } else if (propName == "Padding" && m_impl->document->GetRoot()) {
            m_impl->document->GetRoot()->SetProperty("Padding", newValue);
            handled = true;
        } else if (propName == "StartPosition" && newValue.Is<std::string>()) {
            s.startPosition = newValue.Get<std::string>().value_or("");
            handled = true;
        } else if (propName == "WindowState" && newValue.Is<std::string>()) {
            s.windowState = newValue.Get<std::string>().value_or("");
            handled = true;
        } else if (propName == "Topmost" && newValue.Is<bool>()) {
            s.topmost = newValue.Get<bool>().value_or(false);
            handled = true;
        } else if (propName == "ShowInTaskbar" && newValue.Is<bool>()) {
            s.showInTaskbar = newValue.Get<bool>().value_or(false);
            handled = true;
        } else if (propName == "AutoSize" && newValue.Is<bool>()) {
            s.autoSize = newValue.Get<bool>().value_or(false);
            handled = true;
        } else if (propName == "AutoSizeMode" && newValue.Is<std::string>()) {
            s.autoSizeMode = newValue.Get<std::string>().value_or("GrowAndShrink");
            handled = true;
        }

        if (handled) {
            m_impl->document->SetSettings(s);
            m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
            return true;
        }
        return false;
    }

    // 2. Single-node edit mode
    // 2. 單選節點模式
    if (selectedNodes.size() == 1) {
        if (propName == "Name" || propName == "MemberName") {
            if (!newValue.Is<std::string>()) {
                return false;
            }
            const std::string candidate = newValue.Get<std::string>().value();
            if (candidate.empty()) {
                return false;
            }
            WidgetNode* const targetNode = selectedNodes[0];

            std::string nextDisplay = candidate;
            std::string nextMember = targetNode->GetName();

            if (propName == "MemberName") {
                if (!IdentifierValidator::ValidateIdentifier(candidate).has_value() ||
                    !IdentifierValidator::IsUniqueInDocument(*m_impl->document, candidate, targetNode->GetUuid())) {
                    return false;
                }
                nextMember = candidate;
                // Keep existing custom DisplayName if explicitly set; otherwise follow MemberName
                // 若先前未自訂 DisplayName，則跟隨新識別碼名稱
                if (const auto disp = targetNode->GetProperty("DisplayName");
                    disp.has_value() && disp->Is<std::string>() && !disp->Get<std::string>().value().empty()) {
                    nextDisplay = disp->Get<std::string>().value();
                } else {
                    nextDisplay = candidate;
                }
            } else {
                // propName == "Name": arbitrary label allowed; if also a valid unique C++ identifier, sync MemberName
                // Name 可輸入任意顯示標籤；若同時為合法且唯一的 C++ 識別碼則同步更新成員名稱
                if (IdentifierValidator::ValidateIdentifier(candidate).has_value() &&
                    IdentifierValidator::IsUniqueInDocument(*m_impl->document, candidate, targetNode->GetUuid())) {
                    nextMember = candidate;
                }
            }

            auto renameCmd = std::make_unique<RenameWidgetCommand>(
                targetNode->GetUuid(),
                nextDisplay,
                nextMember
            );
            if (m_impl->historyManager) {
                const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(renameCmd));
                if (!res.has_value()) {
                    return false;
                }
            } else {
                if (nextMember != targetNode->GetName()) {
                    targetNode->SetName(nextMember);
                }
                if (nextDisplay.empty() || nextDisplay == targetNode->GetName()) {
                    targetNode->RemoveProperty("DisplayName");
                } else {
                    targetNode->SetProperty("DisplayName", PropertyValue(nextDisplay));
                }
            }
            m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
            return true;
        }

        auto cmd = std::make_unique<SetPropertyCommand>(
            selectedNodes[0]->GetUuid(),
            std::string(propName),
            newValue
        );
        if (m_impl->historyManager) {
            const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(cmd));
            if (!res.has_value()) {
                return false;
            }
        } else {
            selectedNodes[0]->SetProperty(std::string(propName), newValue);
        }
        m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
        return true;
    }

    // Disallow batch renaming multiple nodes to the same identifier / 禁止多選時批次修改名稱
    if (propName == "Name" || propName == "MemberName") {
        return false;
    }

    // 3. Multi-selection batch mode (wrapped in a single MacroCommand)
    // 3. 多選節點批次模式（打包為單一 MacroCommand）
    auto macro = std::make_unique<MacroCommand>("Change Property " + std::string(propName));
    for (auto* const node : selectedNodes) {
        macro->AddCommand(std::make_unique<SetPropertyCommand>(
            node->GetUuid(),
            std::string(propName),
            newValue
        ));
    }

    if (m_impl->historyManager) {
        const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(macro));
        if (!res.has_value()) {
            return false;
        }
    } else {
        for (auto* const node : selectedNodes) {
            node->SetProperty(std::string(propName), newValue);
        }
    }

    m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
    return true;
}

auto InspectorPanel::ChangeAttachedProperty(const compat::string_view propName, const PropertyValue& newValue) -> bool {
    if (!m_impl->document) {
        return false;
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        return false;
    }

    if (selectedNodes.size() == 1) {
        auto cmd = std::make_unique<SetAttachedPropertyCommand>(
            selectedNodes[0]->GetUuid(),
            std::string(propName),
            newValue
        );
        if (m_impl->historyManager) {
            const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(cmd));
            if (!res.has_value()) {
                return false;
            }
        } else {
            selectedNodes[0]->SetAttachedProperty(std::string(propName), newValue);
        }
        m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
        return true;
    }

    auto macro = std::make_unique<MacroCommand>("Change Attached Property " + std::string(propName));
    for (auto* const node : selectedNodes) {
        macro->AddCommand(std::make_unique<SetAttachedPropertyCommand>(
            node->GetUuid(),
            std::string(propName),
            newValue
        ));
    }

    if (m_impl->historyManager) {
        const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(macro));
        if (!res.has_value()) {
            return false;
        }
    } else {
        for (auto* const node : selectedNodes) {
            node->SetAttachedProperty(std::string(propName), newValue);
        }
    }

    m_impl->propertyChangedSignal.Notify({ std::string(propName), newValue });
    return true;
}

auto InspectorPanel::ResetPropertyToDefault(const compat::string_view propName) -> bool {
    const auto propOpt = FindProperty(propName);
    if (!propOpt.has_value()) {
        return false;
    }

    if (propOpt->isAttached) {
        return ChangeAttachedProperty(propName, propOpt->defaultValue);
    }
    return ChangeProperty(propName, propOpt->defaultValue);
}

auto InspectorPanel::BindEvent(const compat::string_view eventName, const compat::string_view handlerName) -> bool {
    if (!m_impl->document) {
        return false;
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        if (m_impl->document->GetRoot()) {
            m_impl->document->GetRoot()->RemoveEventBinding(eventName);
            m_impl->document->GetRoot()->AddEventBinding(EventBindingDescriptor{
                std::string(eventName),
                std::string(handlerName)
            });
            m_impl->eventChangedSignal.Notify({ std::string(eventName), std::string(handlerName) });
            return true;
        }
        return false;
    }

    for (auto* const node : selectedNodes) {
        node->RemoveEventBinding(eventName);
        node->AddEventBinding(EventBindingDescriptor{
            std::string(eventName),
            std::string(handlerName)
        });
    }

    m_impl->eventChangedSignal.Notify({ std::string(eventName), std::string(handlerName) });
    return true;
}

auto InspectorPanel::UnbindEvent(const compat::string_view eventName) -> bool {
    if (!m_impl->document) {
        return false;
    }

    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        if (m_impl->document->GetRoot()) {
            m_impl->document->GetRoot()->RemoveEventBinding(eventName);
            m_impl->eventChangedSignal.Notify({ std::string(eventName), "" });
            return true;
        }
        return false;
    }

    for (auto* const node : selectedNodes) {
        node->RemoveEventBinding(eventName);
    }

    m_impl->eventChangedSignal.Notify({ std::string(eventName), "" });
    return true;
}

auto InspectorPanel::AutoBindEvent(const compat::string_view eventName) -> std::string {
    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        const std::string handlerName = "On" + m_impl->document->GetSettings().className + std::string(eventName);
        if (m_impl->document->GetRoot()) {
            m_impl->document->GetRoot()->RemoveEventBinding(eventName);
            m_impl->document->GetRoot()->AddEventBinding(EventBindingDescriptor{
                std::string(eventName),
                handlerName
            });
            m_impl->eventChangedSignal.Notify({ std::string(eventName), handlerName });
        }
        return handlerName;
    }

    const std::string handlerName = InheritanceMetadataRegistry::GenerateDefaultHandlerName(
        selectedNodes[0]->GetName(),
        eventName
    );

    [[maybe_unused]] const bool bound = BindEvent(eventName, handlerName);
    return handlerName;
}

auto InspectorPanel::PropertyChangedSignal() noexcept -> DesignerEvent<PropertyChangePayload>& {
    return m_impl->propertyChangedSignal;
}

auto InspectorPanel::EventChangedSignal() noexcept -> DesignerEvent<EventChangePayload>& {
    return m_impl->eventChangedSignal;
}

auto InspectorPanel::TabChangedSignal() noexcept -> DesignerEvent<InspectorTab>& {
    return m_impl->tabChangedSignal;
}

auto InspectorPanel::OnRender(rendering::DrawingContext& dc) -> void {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    const auto& colors = theme.Colors();

    const float w = GetActualSize().width > 0.0f ? GetActualSize().width : (GetWidth() > 0.0f ? GetWidth() : 310.0f);
    const float h = GetActualSize().height > 0.0f ? GetActualSize().height : (GetHeight() > 0.0f ? GetHeight() : 720.0f);

    // Panel background and left border line
    // 面板背景與左側邊框線
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, w, h), colors.surfaceBackground);
    dc.DrawLine(core::Point(0.0f, 0.0f), core::Point(0.0f, h), colors.surfaceBorder, 1.0f);

    constexpr float contentTop = 104.0f;
    constexpr float rowHeight = 28.0f;
    constexpr float catHeight = 26.0f;
    constexpr float col1Width = 125.0f;

    float curY = contentTop - m_impl->scrollY;
    float totalContentH = 0.0f;
    const bool isPropTab = (m_impl->currentTab == InspectorTab::Properties);

    if (isPropTab) {
        const auto props = GetInspectedProperties();

        for (const auto& group : kCategoryGroups) {
            const auto groupProps = CollectCategoryProps(props, group.cat);
            if (groupProps.empty()) continue;

            // Category header / 分類標頭
            if (curY + catHeight >= contentTop && curY <= h) {
                const core::Rect catRect(4.0f, curY, w - 8.0f, catHeight);
                dc.DrawRoundedRectangle(catRect, 2.0f, colors.controlBackground);
                const std::string catTitle = std::string("▼ ") + group.title + " (" + std::to_string(groupProps.size()) + ")";
                dc.DrawText(catTitle, core::Point(8.0f, curY + 5.0f),
                            text::FontDescriptor("Segoe UI", 12.0f, text::FontWeight::Bold),
                            colors.textPrimary);
            }
            curY += catHeight + 2.0f;

            // Property rows / 逐筆屬性列
            for (const auto* const p : groupProps) {
                if (curY + rowHeight >= contentTop && curY <= h) {
                    // Left column: property name / 左欄：屬性名稱
                    const core::Rect nameRect(8.0f, curY, col1Width, rowHeight);
                    std::string propName = p->name;
                    if (p->isAttached) {
                        propName += " *";
                    }
                    dc.DrawText(propName, core::Point(nameRect.x + 2.0f, curY + 6.0f * m_impl->fontScale),
                                text::FontDescriptor("Segoe UI", 12.0f * m_impl->fontScale),
                                p->isAttached ? core::Color(78, 160, 220) : colors.textPrimary);

                    // Right column: property value box / 右欄：屬性值方塊
                    const core::Rect valRect(col1Width + 12.0f, curY + 2.0f, w - col1Width - 24.0f, rowHeight - 4.0f);
                    dc.DrawRoundedRectangle(valRect, 3.0f, colors.controlBackground);

                    if (m_impl->editingPropName == p->name) {
                        // Active inline editing state is rendered by m_impl->inlineEditor child control
                        // 作用中行內編輯態：由 m_impl->inlineEditor 子元件負責渲染
                    } else {
                        DrawRectOutline(dc, valRect, colors.controlBorder, 1.0f);

                        if (p->IsMixed()) {
                            dc.DrawText("<Mixed Values>", core::Point(valRect.x + 6.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textDisabled);
                        } else if (const auto c = p->currentValue.Get<core::Color>()) {
                            // Color preview swatch / 顏色預覽色塊
                            const core::Rect swatch(valRect.x + 4.0f, valRect.y + 4.0f, 16.0f, 16.0f);
                            dc.DrawRectangle(swatch, *c);
                            DrawRectOutline(dc, swatch, colors.controlBorder, 1.0f);

                            std::array<char, 16> hexBuf{};
                            std::snprintf(hexBuf.data(), hexBuf.size(), "#%02X%02X%02X", c->r, c->g, c->b);
                            dc.DrawText(hexBuf.data(), core::Point(valRect.x + 26.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
                        } else if (const auto b = p->currentValue.Get<bool>()) {
                            const bool val = *b;
                            const core::Rect checkSquare(valRect.x + 6.0f, valRect.y + 5.0f, 14.0f, 14.0f);
                            DrawRectOutline(dc, checkSquare, colors.controlBorder, 1.0f);
                            if (val) {
                                dc.DrawRoundedRectangle(core::Rect(checkSquare.x + 2.0f, checkSquare.y + 2.0f, 10.0f, 10.0f),
                                                        1.0f, colors.accentPrimary);
                            }
                            dc.DrawText(val ? "True (點擊切換)" : "False (點擊切換)", core::Point(valRect.x + 26.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
                        } else if (!p->enumOptions.empty()) {
                            const std::string valStr = FormatValueString(p->currentValue, p->name);
                            dc.DrawText(valStr, core::Point(valRect.x + 6.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
                            dc.DrawText("▼", core::Point(valRect.x + valRect.width - 16.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 9.0f * m_impl->fontScale), colors.textSecondary);
                        } else if (p->name == "Source" && p->currentValue.Is<std::string>()) {
                            constexpr float browseW = 26.0f;
                            const core::Rect textRect(valRect.x + 6.0f, valRect.y, (std::max)(0.0f, valRect.width - browseW - 10.0f), valRect.height);
                            const core::Rect browseRect(valRect.x + valRect.width - browseW, valRect.y + 1.0f, browseW - 1.0f, valRect.height - 2.0f);
                            const std::string valStr = FormatValueString(p->currentValue, p->name);
                            dc.PushClip(textRect);
                            dc.DrawText(valStr, core::Point(textRect.x, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
                            dc.PopClip();
                            dc.DrawRoundedRectangle(browseRect, 2.0f, colors.controlHoverBackground);
                            DrawRectOutline(dc, browseRect, colors.controlBorder, 1.0f);
                            dc.DrawText("...", core::Point(browseRect.x + 6.0f, valRect.y + 2.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale, text::FontWeight::Bold), colors.textPrimary);
                        } else {
                            const std::string valStr = FormatValueString(p->currentValue, p->name);
                            dc.DrawText(valStr, core::Point(valRect.x + 6.0f, valRect.y + 4.0f * m_impl->fontScale),
                                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
                        }
                    }
                }
                curY += rowHeight;
            }
            curY += 4.0f;
        }
        totalContentH = (curY + m_impl->scrollY) - contentTop;
    } else {
        // Events tab / 事件分頁
        const auto events = GetInspectedEvents();
        if (curY + catHeight >= contentTop && curY <= h) {
            const core::Rect catRect(4.0f, curY, w - 8.0f, catHeight);
            dc.DrawRoundedRectangle(catRect, 2.0f, colors.controlBackground);
            const std::string catTitle = "▼ 控制項事件綁定 (Events & Commands - " + std::to_string(events.size()) + ")";
            dc.DrawText(catTitle, core::Point(8.0f, curY + 5.0f),
                        text::FontDescriptor("Segoe UI", 12.0f, text::FontWeight::Bold),
                        colors.textPrimary);
        }
        curY += catHeight + 2.0f;

        for (const auto& evt : events) {
            if (curY + rowHeight >= contentTop && curY <= h) {
                dc.DrawText(evt.descriptor.eventName, core::Point(10.0f, curY + 6.0f),
                            text::FontDescriptor("Segoe UI", 12.0f), colors.textPrimary);

                const core::Rect valRect(col1Width + 12.0f, curY + 2.0f, w - col1Width - 24.0f, rowHeight - 4.0f);
                dc.DrawRoundedRectangle(valRect, 3.0f, colors.controlBackground);
                DrawRectOutline(dc, valRect, colors.controlBorder, 1.0f);

                if (evt.isBound) {
                    dc.DrawText("⚡ " + evt.boundHandlerOrCommand, core::Point(valRect.x + 6.0f, valRect.y + 4.0f),
                                text::FontDescriptor("Segoe UI", 11.5f, text::FontWeight::Bold),
                                core::Color(30, 160, 90));
                    // Unbind [✕] button / 繪製解除綁定按鈕 [✕]
                    const core::Rect delRect(valRect.x + valRect.width - 30.0f, valRect.y + 2.0f, 26.0f, valRect.height - 4.0f);
                    dc.DrawRoundedRectangle(delRect, 2.0f, core::Color(65, 30, 30));
                    DrawRectOutline(dc, delRect, core::Color(180, 50, 50), 1.0f);
                    dc.DrawText("✕", core::Point(delRect.x + 8.0f, delRect.y + 2.0f),
                                text::FontDescriptor("Segoe UI", 11.0f, text::FontWeight::Bold),
                                core::Color(255, 100, 100));
                } else {
                    dc.DrawText("[+ 點擊建立常式]", core::Point(valRect.x + 6.0f, valRect.y + 4.0f),
                                text::FontDescriptor("Segoe UI", 11.0f),
                                colors.accentPrimary);
                }
            }
            curY += rowHeight;
        }
        totalContentH = (curY + m_impl->scrollY) - contentTop;
    }

    // Right vertical scrollbar / 右側垂直滾動條 (Scrollbar)
    const float scrollTrackH = h - contentTop - 2.0f;
    if (totalContentH > scrollTrackH && scrollTrackH > 20.0f) {
        constexpr float barW = 6.0f;
        const float thumbH = (std::max)(24.0f, (scrollTrackH / totalContentH) * scrollTrackH);
        const float maxScroll = totalContentH - scrollTrackH;
        const float ratio = compat::clamp(m_impl->scrollY / maxScroll, 0.0f, 1.0f);
        const float thumbY = contentTop + ratio * (scrollTrackH - thumbH);
        const core::Rect thumbRect(w - barW - 2.0f, thumbY, barW, thumbH);
        dc.DrawRoundedRectangle(thumbRect, 3.0f, core::Color(100, 100, 105));
    }

    // Fixed top header mask preventing scrolled rows from bleeding into headers
    // 頂部固定區域遮罩與渲染（防止滾動內容滲透標頭）
    dc.DrawRectangle(core::Rect(0.0f, 0.0f, w, contentTop), colors.surfaceBackground);

    // 1. Selected component header / 選取元件標頭 (Selected Component Header)
    const core::Rect headerRect(0.0f, 0.0f, w, 38.0f);
    dc.DrawRectangle(headerRect, colors.controlBackground);
    dc.DrawLine(core::Point(0.0f, 38.0f), core::Point(w, 38.0f), colors.surfaceBorder, 1.0f);

    const auto selectedNodes = m_impl->GetSelectedNodes();
    if (selectedNodes.empty()) {
        const std::string formName = (m_impl->document ? m_impl->document->GetSettings().className : "Form");
        const std::string headerTitle = "📄 " + formName + " : FormDocument";
        dc.DrawText(headerTitle, core::Point(10.0f, 10.0f),
                    text::FontDescriptor("Segoe UI", 12.5f, text::FontWeight::Bold), colors.textPrimary);
    } else {
        const WidgetNode* const primary = selectedNodes[0];
        std::string label = primary->GetName();
        if (const auto disp = primary->GetProperty("DisplayName");
            disp.has_value() && disp->Is<std::string>() && !disp->Get<std::string>().value().empty() &&
            disp->Get<std::string>().value() != primary->GetName()) {
            label = disp->Get<std::string>().value() + " (" + primary->GetName() + ")";
        }
        std::string headerTitle = "🎯 " + label + " : " + std::string(NodeTypeName(primary->GetType()));
        if (selectedNodes.size() > 1) {
            headerTitle += " (+" + std::to_string(selectedNodes.size() - 1) + " 選取中)";
        }
        dc.DrawText(headerTitle, core::Point(10.0f, 10.0f),
                    text::FontDescriptor("Segoe UI", 12.5f, text::FontWeight::Bold), colors.textPrimary);
    }

    // 2. Properties / Events tab bar / 屬性 / 事件分頁列 (Tabs)
    constexpr float tabY = 42.0f;
    constexpr float tabH = 28.0f;
    const float tabW = (w - 16.0f) / 2.0f;

    const core::Rect propTabRect(8.0f, tabY, tabW, tabH);
    const core::Rect eventTabRect(8.0f + tabW, tabY, tabW, tabH);

    dc.DrawRoundedRectangle(propTabRect, 3.0f, isPropTab ? colors.controlHoverBackground : colors.controlBackground);
    dc.DrawRoundedRectangle(eventTabRect, 3.0f, !isPropTab ? colors.controlHoverBackground : colors.controlBackground);

    if (isPropTab) {
        dc.DrawLine(core::Point(propTabRect.x, tabY + tabH - 2.0f),
                    core::Point(propTabRect.x + tabW, tabY + tabH - 2.0f),
                    colors.accentPrimary, 2.0f);
    } else {
        dc.DrawLine(core::Point(eventTabRect.x, tabY + tabH - 2.0f),
                    core::Point(eventTabRect.x + tabW, tabY + tabH - 2.0f),
                    colors.accentPrimary, 2.0f);
    }

    dc.DrawText("屬性 (Properties)", core::Point(propTabRect.x + 18.0f, tabY + 6.0f),
                text::FontDescriptor("Segoe UI", 12.0f, isPropTab ? text::FontWeight::Bold : text::FontWeight::Normal),
                isPropTab ? colors.accentPrimary : colors.textSecondary);

    dc.DrawText("事件 (Events)", core::Point(eventTabRect.x + 24.0f, tabY + 6.0f),
                text::FontDescriptor("Segoe UI", 12.0f, !isPropTab ? text::FontWeight::Bold : text::FontWeight::Normal),
                !isPropTab ? colors.accentPrimary : colors.textSecondary);

    // 3. Filter Box is rendered by child control m_impl->searchTextBox
    // 3. 搜尋篩選列 (Filter Box) 由 m_impl->searchTextBox 子元件自行繪製

    // 4. Floating dropdown overlay / 浮動下拉選單 (Dropdown Overlay)
    if (m_impl->activeDropdown.has_value()) {
        const auto& dd = m_impl->activeDropdown.value();
        dc.DrawRectangle(dd.popupRect, colors.cardBackground);
        DrawRectOutline(dc, dd.popupRect, colors.accentPrimary, 1.5f);

        float itemY = dd.popupRect.y + 2.0f;
        const float itemH = 24.0f * m_impl->fontScale;
        for (const auto& opt : dd.options) {
            const core::Rect itemRect(dd.popupRect.x + 2.0f, itemY, dd.popupRect.width - 4.0f, itemH);
            dc.DrawText(opt, core::Point(itemRect.x + 8.0f, itemRect.y + 3.0f * m_impl->fontScale),
                        text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), colors.textPrimary);
            dc.DrawLine(core::Point(itemRect.x + 4.0f, itemY + itemH),
                        core::Point(itemRect.x + itemRect.width - 4.0f, itemY + itemH),
                        colors.controlBorder, 0.5f);
            itemY += itemH;
        }
    }
}

auto InspectorPanel::OnPointerWheelCore(input::PointerEventArgs& e) -> void {
    const std::int32_t delta = e.GetWheelDeltaY();
    if (delta == 0) return;

    m_impl->CommitInlineEdit();

    float h = GetHeight();
    if (h <= 0.0f) h = 720.0f;
    constexpr float contentTop = 104.0f;
    const float scrollTrackH = h - contentTop - 2.0f;

    float totalContentH = 0.0f;
    if (m_impl->currentTab == InspectorTab::Properties) {
        const auto props = GetInspectedProperties();
        totalContentH = static_cast<float>(props.size()) * 28.0f + 5.0f * 26.0f + 20.0f;
    } else {
        const auto events = GetInspectedEvents();
        totalContentH = static_cast<float>(events.size()) * 28.0f + 30.0f;
    }

    const float maxScroll = (std::max)(0.0f, totalContentH - scrollTrackH);
    constexpr float step = 28.0f * 2.0f;

    if (delta > 0) {
        m_impl->scrollY = (std::max)(0.0f, m_impl->scrollY - step);
    } else {
        m_impl->scrollY = (std::min)(maxScroll, m_impl->scrollY + step);
    }
    InvalidateVisual();
    e.SetHandled(true);
}

auto InspectorPanel::OnPointerPressedCore(input::PointerEventArgs& e) -> void {
    if (e.IsHandled()) {
        return;
    }
    const core::Point pt = e.GetPosition(this);
    const float w = GetActualSize().width > 0.0f ? GetActualSize().width : (GetWidth() > 0.0f ? GetWidth() : 310.0f);

    // 0. Intercept clicks on floating dropdown popup
    // 0. 浮動下拉選單選項點擊攔截
    if (m_impl->activeDropdown.has_value()) {
        const auto dd = m_impl->activeDropdown.value();
        m_impl->activeDropdown = compat::nullopt; // Close dropdown / 關閉下拉選單
        if (dd.popupRect.Contains(pt)) {
            const float itemH = 24.0f * m_impl->fontScale;
            const float relY = pt.y - dd.popupRect.y - 2.0f;
            if (relY >= 0.0f) {
                const std::size_t selIdx = static_cast<std::size_t>(relY / itemH);
                if (selIdx < dd.options.size()) {
                    const std::string& chosen = dd.options[selIdx];
                    const auto parsedEnum = PropertyEditorModel::ParseEnum(dd.propName, chosen);
                    const PropertyValue valToSet = parsedEnum.has_value() ? parsedEnum.value() : PropertyValue(chosen);
                    m_impl->ApplyEditedValue(dd.propName, dd.isAttached, valToSet);
                }
            }
            InvalidateVisual();
            e.SetHandled(true);
            return;
        }
        InvalidateVisual();
    }

    // 1. Tab switching / 分頁切換
    constexpr float tabY = 42.0f;
    constexpr float tabH = 28.0f;
    const float tabW = (w - 16.0f) / 2.0f;

    const core::Rect propTabRect(8.0f, tabY, tabW, tabH);
    const core::Rect eventTabRect(8.0f + tabW, tabY, tabW, tabH);

    if (propTabRect.Contains(pt)) {
        SetCurrentTab(InspectorTab::Properties);
        InvalidateVisual();
        e.SetHandled(true);
        return;
    }
    if (eventTabRect.Contains(pt)) {
        SetCurrentTab(InspectorTab::Events);
        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    constexpr float contentTop = 104.0f;
    constexpr float rowHeight = 28.0f;
    constexpr float catHeight = 26.0f;
    constexpr float col1Width = 125.0f;

    // 2. Inline property editing & toggling
    // 2. 屬性互動與就地修改 (Inline Editing & Toggling)
    if (m_impl->currentTab == InspectorTab::Properties) {
        const auto props = GetInspectedProperties();
        float curY = contentTop - m_impl->scrollY;

        for (const auto& group : kCategoryGroups) {
            const auto groupProps = CollectCategoryProps(props, group.cat);
            if (groupProps.empty()) continue;

            curY += catHeight + 2.0f;

            for (const auto* const p : groupProps) {
                const core::Rect rowRect(0.0f, curY, w, rowHeight);
                const core::Rect valRect(col1Width + 12.0f, curY + 2.0f, w - col1Width - 24.0f, rowHeight - 4.0f);

                if (rowRect.Contains(pt)) {
                    // Boolean properties toggle on full-row click / 布林值屬性支援整列點擊切換
                    if (p->currentValue.Is<bool>()) {
                        m_impl->CommitInlineEdit();
                        const bool curVal = p->currentValue.Get<bool>().value_or(false);
                        m_impl->ApplyEditedValue(p->name, p->isAttached, PropertyValue(!curVal));
                        InvalidateVisual();
                        e.SetHandled(true);
                        return;
                    }

                    if (valRect.Contains(pt)) {
                        if (!p->enumOptions.empty()) {
                            m_impl->CommitInlineEdit();
                            Impl::ActiveDropdown dd;
                            dd.propName = p->name;
                            dd.isAttached = p->isAttached;
                            dd.options = p->enumOptions;
                            const float popH = static_cast<float>(p->enumOptions.size()) * 24.0f * m_impl->fontScale + 4.0f;
                            dd.popupRect = core::Rect(valRect.x, valRect.y + valRect.height + 2.0f, valRect.width, popH);
                            m_impl->activeDropdown = std::move(dd);
                        } else if (p->currentValue.Is<core::Color>()) {
                            const core::Rect swatch(valRect.x + 4.0f, valRect.y + 4.0f, 16.0f, 16.0f);
                            if (swatch.Contains(pt)) {
                                m_impl->CommitInlineEdit();
                                static const std::array<core::Color, 5> s_presetColors = {{
                                    core::Color(14, 110, 210),
                                    core::Color(24, 134, 75),
                                    core::Color(210, 50, 45),
                                    core::Color(130, 70, 210),
                                    core::Color(60, 64, 75)
                                }};
                                static std::size_t s_colorIdx = 0;
                                s_colorIdx = (s_colorIdx + 1) % s_presetColors.size();
                                m_impl->ApplyEditedValue(p->name, p->isAttached, PropertyValue(s_presetColors[s_colorIdx]));
                            } else {
                                // Start inline hex text edit / 點擊色塊右側文字區域：啟動行內文字編輯模式 (#RRGGBB)
                                const core::Rect editRect(valRect.x + 24.0f, valRect.y, valRect.width - 24.0f, valRect.height);
                                m_impl->StartInlineEdit(p->name, p->isAttached, FormatValueString(p->currentValue, p->name), editRect);
                            }
                        } else if (p->name == "Source" && p->currentValue.Is<std::string>()) {
                            constexpr float browseW = 26.0f;
                            const core::Rect browseRect(valRect.x + valRect.width - browseW, valRect.y, browseW, valRect.height);
                            if (browseRect.Contains(pt)) {
                                m_impl->CommitInlineEdit();
                                dialogs::OpenFileDialog dlg;
                                dlg.SetTitle("選擇圖片來源 (Select Image)");
                                dlg.SetFilter("Image Files (*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.webp)|*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.webp|All Files (*.*)|*.*");
                                if (const auto curPath = p->currentValue.Get<std::string>(); curPath.has_value() && !curPath->empty()) {
                                    dlg.SetFileName(*curPath);
                                }
                                if (dlg.ShowDialog() == app::DialogResult::OK) {
                                    m_impl->ApplyEditedValue(p->name, p->isAttached, PropertyValue(std::string(dlg.GetFileName())));
                                }
                            } else {
                                const core::Rect editRect(valRect.x, valRect.y, (std::max)(0.0f, valRect.width - browseW - 2.0f), valRect.height);
                                m_impl->StartInlineEdit(p->name, p->isAttached, FormatValueString(p->currentValue, p->name), editRect);
                            }
                        } else {
                            // Start inline text edit / 啟動行內文字編輯模式
                            m_impl->StartInlineEdit(p->name, p->isAttached, FormatValueString(p->currentValue, p->name), valRect);
                        }
                        InvalidateVisual();
                        e.SetHandled(true);
                        return;
                    }
                }
                curY += rowHeight;
            }
            curY += 4.0f;
        }

        // Click on empty area commits active inline edit
        // 點擊其他空白處，提交當前文字編輯
        m_impl->CommitInlineEdit();
        InvalidateVisual();
    }

    // 3. Event auto-binding and unbinding
    // 3. 點擊事件自動綁定與解除
    if (m_impl->currentTab == InspectorTab::Events) {
        const auto events = GetInspectedEvents();
        float curY = contentTop + catHeight + 2.0f - m_impl->scrollY;

        for (const auto& evt : events) {
            const core::Rect valRect(col1Width + 12.0f, curY + 2.0f, w - col1Width - 24.0f, rowHeight - 4.0f);
            if (valRect.Contains(pt)) {
                if (evt.isBound) {
                    // Enlarge unbind button hit zone (40px right edge across full row height)
                    // 擴大解除綁定按鈕命中熱區（覆蓋右側 40px 及完整列高）
                    const core::Rect delHitRect(valRect.x + valRect.width - 40.0f, curY, 40.0f, rowHeight);
                    if (delHitRect.Contains(pt)) {
                        [[maybe_unused]] const bool ok = UnbindEvent(evt.descriptor.eventName);
                        InvalidateVisual();
                        e.SetHandled(true);
                        return;
                    }
                } else {
                    [[maybe_unused]] const auto handler = AutoBindEvent(evt.descriptor.eventName);
                    InvalidateVisual();
                    e.SetHandled(true);
                    return;
                }
            }
            curY += rowHeight;
        }
    }
}

auto InspectorPanel::OnKeyDownCore(input::KeyEventArgs& e) -> void {
    if (e.GetKey() == input::Key::Escape) {
        if (m_impl->activeDropdown.has_value()) {
            m_impl->activeDropdown = compat::nullopt;
            InvalidateVisual();
            e.SetHandled(true);
            return;
        }
        if (!m_impl->editingPropName.empty()) {
            m_impl->CancelInlineEdit();
            InvalidateVisual();
            e.SetHandled(true);
            return;
        }
    } else if (e.GetKey() == input::Key::Enter) {
        if (!m_impl->editingPropName.empty()) {
            m_impl->CommitInlineEdit();
            InvalidateVisual();
            e.SetHandled(true);
            return;
        }
    }
}

auto InspectorPanel::OnTextInputCore([[maybe_unused]] input::TextInputEventArgs& e) -> void {
}

} // namespace inspector
} // namespace designer
} // namespace cppui
