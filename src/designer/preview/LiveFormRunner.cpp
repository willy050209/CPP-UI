// filepath: src/designer/preview/LiveFormRunner.cpp
/**
 * @file LiveFormRunner.cpp
 * @brief Implementation of the LiveFormRunner AST-to-UIElement instantiation factory and modal runner.
 *        CPPUI Designer AST 表單實例化工廠與試運行實作。
 */

#include "ui/designer/preview/LiveFormRunner.hpp"
#include "compat/Compat.hpp"
#include "ui/app/PageHostForm.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/CheckBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ComboBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/DataGrid.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Label.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ListBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/PictureBox.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Popup.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ProgressBar.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/RadioButton.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/ScrollViewer.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Separator.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Slider.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBlock.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/TextBox.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/inspector/PropertyEditors.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Border.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Canvas.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Grid.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/StackPanel.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/VirtualizingStackPanel.hpp"
#include "compat/Compat.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <system_error>
#include <utility>

namespace cppui {
namespace designer {
namespace preview {

namespace {

auto ParseColorHelper(const PropertyValue& val, const core::Color defaultColor = core::Color(0, 0, 0, 0)) -> core::Color {
    if (const auto c = val.Get<core::Color>()) return *c;
    if (const auto s = val.Get<std::string>()) {
        const auto parsed = inspector::PropertyEditorModel::ParseColor(*s);
        if (parsed.has_value() && parsed->Is<core::Color>()) {
            return parsed->Get<core::Color>().value();
        }
    }
    return defaultColor;
}

auto ParseVisibilityHelper(const PropertyValue& val) -> layout::Visibility {
    if (const auto v = val.Get<layout::Visibility>()) return *v;
    if (const auto s = val.Get<std::string>()) {
        if (*s == "Hidden") return layout::Visibility::Hidden;
        if (*s == "Collapsed") return layout::Visibility::Collapsed;
        return layout::Visibility::Visible;
    }
    return layout::Visibility::Visible;
}

auto ParseHAlignHelper(const PropertyValue& val) -> layout::HorizontalAlignment {
    if (const auto h = val.Get<layout::HorizontalAlignment>()) return *h;
    if (const auto s = val.Get<std::string>()) {
        if (*s == "Left") return layout::HorizontalAlignment::Left;
        if (*s == "Center") return layout::HorizontalAlignment::Center;
        if (*s == "Right") return layout::HorizontalAlignment::Right;
        if (*s == "Stretch") return layout::HorizontalAlignment::Stretch;
    }
    return layout::HorizontalAlignment::Stretch;
}

auto ParseVAlignHelper(const PropertyValue& val) -> layout::VerticalAlignment {
    if (const auto v = val.Get<layout::VerticalAlignment>()) return *v;
    if (const auto s = val.Get<std::string>()) {
        if (*s == "Top") return layout::VerticalAlignment::Top;
        if (*s == "Center") return layout::VerticalAlignment::Center;
        if (*s == "Bottom") return layout::VerticalAlignment::Bottom;
        if (*s == "Stretch") return layout::VerticalAlignment::Stretch;
    }
    return layout::VerticalAlignment::Stretch;
}

auto ParseFontWeightHelper(const PropertyValue& val) -> text::FontWeight {
    if (const auto i = val.Get<std::int32_t>()) return static_cast<text::FontWeight>(*i);
    if (const auto i64 = val.Get<std::int64_t>()) return static_cast<text::FontWeight>(*i64);
    if (const auto d = val.Get<double>()) return static_cast<text::FontWeight>(static_cast<std::int32_t>(std::llround(*d)));
    if (const auto s = val.Get<std::string>()) {
        if (*s == "Thin") return text::FontWeight::Thin;
        if (*s == "ExtraLight") return text::FontWeight::ExtraLight;
        if (*s == "Light") return text::FontWeight::Light;
        if (*s == "SemiLight") return text::FontWeight::SemiLight;
        if (*s == "Normal" || *s == "Regular") return text::FontWeight::Normal;
        if (*s == "Medium") return text::FontWeight::Medium;
        if (*s == "SemiBold") return text::FontWeight::SemiBold;
        if (*s == "Bold") return text::FontWeight::Bold;
        if (*s == "ExtraBold") return text::FontWeight::ExtraBold;
        if (*s == "Black") return text::FontWeight::Black;
        if (*s == "ExtraBlack") return text::FontWeight::ExtraBlack;
    }
    return text::FontWeight::Normal;
}

auto ParseFloatHelper(const PropertyValue& val, const float defaultVal = 0.0f) -> float {
    if (const auto d = val.Get<double>()) return static_cast<float>(*d);
    if (const auto i = val.Get<std::int32_t>()) return static_cast<float>(*i);
    if (const auto s = val.Get<std::string>()) {
        float parsed = defaultVal;
        const auto [ptr, ec] = compat::from_chars(s->data(), s->data() + s->size(), parsed);
        if (ec == std::errc{} && ptr == s->data() + s->size()) {
            return parsed;
        }
    }
    return defaultVal;
}

auto ApplyCommonProperties(const WidgetNode& node, const std::shared_ptr<core::UIElement>& elem) -> void {
    if (!elem) return;

    if (const auto p = node.GetProperty("Width")) {
        elem->SetWidth(ParseFloatHelper(*p));
    }
    if (const auto p = node.GetProperty("Height")) {
        elem->SetHeight(ParseFloatHelper(*p));
    }
    if (const auto p = node.GetProperty("Margin")) {
        if (p->Is<core::Thickness>()) elem->SetMargin(p->Get<core::Thickness>().value());
    }
    if (const auto p = node.GetProperty("HorizontalAlignment")) {
        elem->SetHorizontalAlignment(ParseHAlignHelper(*p));
    }
    if (const auto p = node.GetProperty("VerticalAlignment")) {
        elem->SetVerticalAlignment(ParseVAlignHelper(*p));
    }
    if (const auto p = node.GetProperty("Visibility")) {
        elem->SetVisibility(ParseVisibilityHelper(*p));
    }
    if (const auto p = node.GetProperty("IsEnabled")) {
        if (p->Is<bool>()) {
            if (const auto ctrl = std::dynamic_pointer_cast<controls::Control>(elem)) {
                ctrl->SetEnabled(p->Get<bool>().value());
            }
        }
    }
    if (const auto p = node.GetProperty("Opacity")) {
        elem->SetOpacity(ParseFloatHelper(*p, 1.0f));
    }

    // Attached properties (Canvas.Left/Top, Grid.Row/Column/Span)
    // 附加屬性 (Canvas.Left / Top, Grid.Row / Column)
    if (const auto p = node.GetAttachedProperty("Canvas.Left")) {
        layout::Canvas::SetLeft(elem, ParseFloatHelper(*p));
    }
    if (const auto p = node.GetAttachedProperty("Canvas.Top")) {
        layout::Canvas::SetTop(elem, ParseFloatHelper(*p));
    }
    if (const auto p = node.GetAttachedProperty("Grid.Row")) {
        if (p->Is<std::int32_t>()) layout::Grid::SetRow(*elem, static_cast<std::size_t>(p->Get<std::int32_t>().value()));
    }
    if (const auto p = node.GetAttachedProperty("Grid.Column")) {
        if (p->Is<std::int32_t>()) layout::Grid::SetColumn(*elem, static_cast<std::size_t>(p->Get<std::int32_t>().value()));
    }
    if (const auto p = node.GetAttachedProperty("Grid.RowSpan")) {
        if (p->Is<std::int32_t>()) layout::Grid::SetRowSpan(*elem, static_cast<std::size_t>(p->Get<std::int32_t>().value()));
    }
    if (const auto p = node.GetAttachedProperty("Grid.ColumnSpan")) {
        if (p->Is<std::int32_t>()) layout::Grid::SetColumnSpan(*elem, static_cast<std::size_t>(p->Get<std::int32_t>().value()));
    }
}

auto ApplyControlProperties(const WidgetNode& node, const std::shared_ptr<controls::Control>& ctrl) -> void {
    if (!ctrl) return;

    if (const auto p = node.GetProperty("Background")) {
        ctrl->SetBackground(ParseColorHelper(*p));
    }
    if (const auto p = node.GetProperty("Foreground")) {
        ctrl->SetForeground(ParseColorHelper(*p, core::Color(255, 255, 255, 255)));
    }
    if (const auto p = node.GetProperty("FontSize")) {
        ctrl->SetFontSize(ParseFloatHelper(*p, 14.0f));
    }
    if (const auto p = node.GetProperty("FontFamily")) {
        if (const auto s = p->Get<std::string>()) ctrl->SetFontFamily(*s);
    }
    if (const auto p = node.GetProperty("FontWeight")) {
        ctrl->SetFontWeight(ParseFontWeightHelper(*p));
    }
    if (const auto p = node.GetProperty("Padding")) {
        if (p->Is<core::Thickness>()) ctrl->SetPadding(p->Get<core::Thickness>().value());
    }
    if (const auto p = node.GetProperty("BorderBrush")) {
        ctrl->SetBorderBrush(ParseColorHelper(*p));
    }
    if (const auto p = node.GetProperty("BorderThickness")) {
        if (p->Is<core::Thickness>()) ctrl->SetBorderThickness(p->Get<core::Thickness>().value());
    }
    if (const auto p = node.GetProperty("CornerRadius")) {
        ctrl->SetCornerRadius(ParseFloatHelper(*p));
    }
    if (const auto p = node.GetProperty("AutoSize")) {
        if (p->Is<bool>()) {
            ctrl->SetAutoSize(p->Get<bool>().value());
        }
    }
}

// Tail-recursive child panel builder with index accumulator
// 使用索引累加器之尾遞迴子元件建構輔助函式
template <typename PanelPtr>
auto AddChildrenTailRec(
    const WidgetNode& node,
    const PanelPtr& panel,
    const LiveEventCallback& eventCallback,
    const std::size_t idx
) -> void {
    if (idx >= node.GetChildCount()) {
        return;
    }
    panel->AddChild(LiveFormRunner::CreateWidget(*node.GetChild(idx), eventCallback));
    AddChildrenTailRec(node, panel, eventCallback, idx + 1);
}

} // anonymous namespace

auto LiveFormRunner::CreateWidget(
    const WidgetNode& node,
    LiveEventCallback eventCallback
) -> std::shared_ptr<core::UIElement> {
    std::shared_ptr<core::UIElement> element;
    const std::string uuid = node.GetUuid();

    switch (node.GetType()) {
        case NodeType::Canvas: {
            auto canvas = std::make_shared<layout::Canvas>();
            AddChildrenTailRec(node, canvas, eventCallback, 0);
            element = canvas;
            break;
        }
        case NodeType::StackPanel: {
            auto orientation = layout::Orientation::Vertical;
            if (const auto p = node.GetProperty("Orientation")) {
                if (p->Is<layout::Orientation>()) orientation = p->Get<layout::Orientation>().value();
            }
            auto stack = std::make_shared<layout::StackPanel>(orientation);
            if (const auto p = node.GetProperty("Spacing")) {
                if (p->Is<double>()) stack->SetSpacing(static_cast<float>(p->Get<double>().value()));
            }
            AddChildrenTailRec(node, stack, eventCallback, 0);
            element = stack;
            break;
        }
        case NodeType::VirtualizingStackPanel: {
            element = std::make_shared<layout::VirtualizingStackPanel>();
            break;
        }
        case NodeType::Grid: {
            auto grid = std::make_shared<layout::Grid>();
            for (const auto& rowDef : node.GetRowDefinitions()) {
                grid->AddRow(rowDef);
            }
            for (const auto& colDef : node.GetColumnDefinitions()) {
                grid->AddColumn(colDef);
            }
            AddChildrenTailRec(node, grid, eventCallback, 0);
            element = grid;
            break;
        }
        case NodeType::Border: {
            auto border = std::make_shared<layout::Border>();
            if (const auto p = node.GetProperty("Background")) {
                border->SetBackground(ParseColorHelper(*p));
            }
            if (const auto p = node.GetProperty("BorderBrush")) {
                border->SetBorderBrush(ParseColorHelper(*p));
            }
            if (const auto p = node.GetProperty("BorderThickness")) {
                if (p->Is<core::Thickness>()) border->SetBorderThickness(p->Get<core::Thickness>().value());
            }
            if (const auto p = node.GetProperty("CornerRadius")) {
                if (p->Is<double>()) border->SetCornerRadius(static_cast<float>(p->Get<double>().value()));
            }
            if (const auto p = node.GetProperty("Padding")) {
                if (p->Is<core::Thickness>()) border->SetPadding(p->Get<core::Thickness>().value());
            }
            if (node.GetChildCount() > 0) {
                border->SetChild(CreateWidget(*node.GetChild(0), eventCallback));
            }
            element = border;
            break;
        }
        case NodeType::Button: {
            std::string content;
            if (const auto p = node.GetProperty("Content")) {
                if (p->Is<std::string>()) content = p->Get<std::string>().value();
            }
            auto btn = std::make_shared<controls::Button>(content);
            if (eventCallback) {
                btn->OnClick([eventCallback, uuid]() -> void {
                    eventCallback(uuid, "Click");
                });
            }
            element = btn;
            break;
        }
        case NodeType::TextBox: {
            std::string text;
            if (const auto p = node.GetProperty("Text")) {
                if (p->Is<std::string>()) text = p->Get<std::string>().value();
            }
            auto tb = std::make_shared<controls::TextBox>();
            if (!text.empty()) {
                tb->SetText(text);
            }
            if (const auto p = node.GetProperty("Placeholder")) {
                if (p->Is<std::string>()) tb->SetPlaceholder(p->Get<std::string>().value());
            }
            if (const auto p = node.GetProperty("IsReadOnly")) {
                if (p->Is<bool>()) tb->SetReadOnly(p->Get<bool>().value());
            }
            element = tb;
            break;
        }
        case NodeType::TextBlock: {
            std::string text;
            if (const auto pt = node.GetProperty("Text")) {
                if (pt->Is<std::string>()) text = pt->Get<std::string>().value();
            } else if (const auto pc = node.GetProperty("Content")) {
                if (pc->Is<std::string>()) text = pc->Get<std::string>().value();
            }
            auto txt = std::make_shared<controls::TextBlock>(text);
            if (const auto p = node.GetProperty("Foreground")) {
                txt->SetForeground(ParseColorHelper(*p, core::Color(255, 255, 255, 255)));
            }
            if (const auto p = node.GetProperty("FontSize")) {
                txt->SetFontSize(ParseFloatHelper(*p, 14.0f));
            }
            if (const auto p = node.GetProperty("FontFamily")) {
                if (const auto s = p->Get<std::string>()) txt->SetFontFamily(*s);
            }
            if (const auto p = node.GetProperty("FontWeight")) {
                txt->SetFontWeight(ParseFontWeightHelper(*p));
            }
            element = txt;
            break;
        }
        case NodeType::CheckBox: {
            std::string content;
            if (const auto p = node.GetProperty("Content")) {
                if (p->Is<std::string>()) content = p->Get<std::string>().value();
            }
            auto cb = std::make_shared<controls::CheckBox>(content);
            if (const auto p = node.GetProperty("IsChecked")) {
                if (p->Is<bool>()) cb->SetChecked(p->Get<bool>().value());
            }
            element = cb;
            break;
        }
        case NodeType::RadioButton: {
            std::string content;
            if (const auto p = node.GetProperty("Content")) {
                if (p->Is<std::string>()) content = p->Get<std::string>().value();
            }
            auto rb = std::make_shared<controls::RadioButton>(content);
            if (const auto p = node.GetProperty("IsChecked")) {
                if (p->Is<bool>()) rb->SetChecked(p->Get<bool>().value());
            }
            element = rb;
            break;
        }
        case NodeType::Slider: {
            auto sl = std::make_shared<controls::Slider>();
            if (const auto p = node.GetProperty("Minimum")) {
                if (p->Is<double>()) sl->SetMinimum(static_cast<float>(p->Get<double>().value()));
            }
            if (const auto p = node.GetProperty("Maximum")) {
                if (p->Is<double>()) sl->SetMaximum(static_cast<float>(p->Get<double>().value()));
            }
            if (const auto p = node.GetProperty("Value")) {
                if (p->Is<double>()) sl->SetValue(static_cast<float>(p->Get<double>().value()));
            }
            element = sl;
            break;
        }
        case NodeType::ProgressBar: {
            auto pb = std::make_shared<controls::ProgressBar>();
            if (const auto p = node.GetProperty("Minimum")) {
                if (p->Is<double>()) pb->SetMinimum(static_cast<float>(p->Get<double>().value()));
            }
            if (const auto p = node.GetProperty("Maximum")) {
                if (p->Is<double>()) pb->SetMaximum(static_cast<float>(p->Get<double>().value()));
            }
            if (const auto p = node.GetProperty("Value")) {
                if (p->Is<double>()) pb->SetValue(static_cast<float>(p->Get<double>().value()));
            }
            element = pb;
            break;
        }
        case NodeType::ComboBox: {
            element = std::make_shared<controls::ComboBox>();
            break;
        }
        case NodeType::ListBox: {
            element = std::make_shared<controls::ListBox>();
            break;
        }
        case NodeType::DataGrid: {
            element = std::make_shared<controls::DataGrid>();
            break;
        }
        case NodeType::Label: {
            std::string text;
            if (const auto p = node.GetProperty("Content")) {
                if (p->Is<std::string>()) text = p->Get<std::string>().value();
            }
            element = std::make_shared<controls::Label>(text);
            break;
        }
        case NodeType::PictureBox: {
            auto pb = std::make_shared<controls::PictureBox>();
            if (const auto p = node.GetProperty("AutoSize")) {
                if (p->Is<bool>() && p->Get<bool>().value()) {
                    pb->SetSizeMode(graphics::PictureBoxSizeMode::AutoSize);
                }
            }
            element = pb;
            break;
        }
        case NodeType::Separator: {
            element = std::make_shared<controls::Separator>();
            break;
        }
        case NodeType::ScrollViewer: {
            auto sv = std::make_shared<controls::ScrollViewer>();
            if (node.GetChildCount() > 0) {
                sv->SetContent(CreateWidget(*node.GetChild(0), eventCallback));
            }
            element = sv;
            break;
        }
        case NodeType::Popup: {
            element = std::make_shared<controls::Popup>();
            break;
        }
        case NodeType::ContentControl:
        default: {
            auto cc = std::make_shared<controls::ContentControl>();
            if (node.GetChildCount() > 0) {
                cc->SetContent(CreateWidget(*node.GetChild(0), eventCallback));
            }
            element = cc;
            break;
        }
    }

    if (const auto ctrl = std::dynamic_pointer_cast<controls::Control>(element)) {
        ApplyControlProperties(node, ctrl);
    }
    ApplyCommonProperties(node, element);
    return element;
}

auto LiveFormRunner::CreatePage(
    const FormDocumentNode& doc,
    LiveEventCallback eventCallback
) -> std::shared_ptr<app::Page> {
    auto page = std::make_shared<app::Page>();
    const auto& settings = doc.GetSettings();
    page->SetTitle(settings.title);
    page->SetPreferredSize(settings.initialSize.width, settings.initialSize.height);

    if (const auto* const rootNode = doc.GetRoot()) {
        page->SetContent(CreateWidget(*rootNode, std::move(eventCallback)));
        if (const auto p = rootNode->GetProperty("Background")) {
            page->SetBackground(ParseColorHelper(*p));
        }
        if (const auto p = rootNode->GetProperty("Padding")) {
            if (p->Is<core::Thickness>()) page->SetPadding(p->Get<core::Thickness>().value());
        }
    }

    return page;
}

auto LiveFormRunner::CreateForm(
    const FormDocumentNode& doc,
    LiveEventCallback eventCallback
) -> std::shared_ptr<app::Form> {
    const auto& settings = doc.GetSettings();
    if (settings.documentKind == DocumentKind::Page) {
        auto page = CreatePage(doc, std::move(eventCallback));
        app::NavigationOptions opts;
        opts.mode = app::PresentationMode::NewWindow;
        opts.windowTitle = settings.title;
        opts.windowSize = settings.initialSize;
        return std::make_shared<app::PageHostForm>(std::move(page), opts);
    }

    auto form = std::make_shared<app::Form>();

    form->SetTitle(settings.title);
    form->SetFormSize(
        static_cast<std::uint32_t>(settings.initialSize.width),
        static_cast<std::uint32_t>(settings.initialSize.height)
    );

    if (settings.autoSize) {
        form->SetAutoSize(true);
        if (settings.autoSizeMode == "GrowOnly") {
            form->SetAutoSizeMode(app::AutoSizeMode::GrowOnly);
        } else {
            form->SetAutoSizeMode(app::AutoSizeMode::GrowAndShrink);
        }
    }

    if (const auto* const rootNode = doc.GetRoot()) {
        form->SetContent(CreateWidget(*rootNode, std::move(eventCallback)));
        if (const auto p = rootNode->GetProperty("Background")) {
            form->SetBackground(ParseColorHelper(*p));
        }
        if (const auto p = rootNode->GetProperty("Padding")) {
            if (p->Is<core::Thickness>()) form->SetPadding(p->Get<core::Thickness>().value());
        }
    }

    return form;
}

auto LiveFormRunner::RunModal(
    const FormDocumentNode& doc,
    const std::shared_ptr<app::Form> owner,
    LiveEventCallback eventCallback
) -> app::DialogResult {
    const auto form = CreateForm(doc, std::move(eventCallback));
    return form->ShowDialog(owner);
}

} // namespace preview
} // namespace designer
} // namespace cppui
