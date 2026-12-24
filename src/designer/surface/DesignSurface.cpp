// filepath: src/designer/surface/DesignSurface.cpp
/**
 * @file DesignSurface.cpp
 * @brief Implementation of the visual canvas DesignSurface control including AST rendering,
 *        eight-way resizing, drag snapping, rubber-band selection, and 2D viewport scrolling.
 *        視覺化畫布設計表面主控制項實作。
 */

#include "ui/designer/surface/DesignSurface.hpp"
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "compat/Compat.hpp"
#include "ui/reactive/Signal.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/surface/DesignerHitTest.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/surface/SnapEngine.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/surface/AdornerOverlay.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/WidgetCommands.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/PropertyCommands.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/commands/MacroCommand.hpp"
#include "compat/Compat.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "compat/Compat.hpp"
#include "ui/text/Font.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <utility>

namespace cppui {
namespace designer {
namespace surface {

namespace {

struct ScrollLayout final {
    bool hasH = false;
    bool hasV = false;
    float viewW = 0.0f;
    float viewH = 0.0f;
    float maxScrollX = 0.0f;
    float maxScrollY = 0.0f;
    core::Rect hTrackRect;
    core::Rect hThumbRect;
    core::Rect vTrackRect;
    core::Rect vThumbRect;
    core::Rect cornerRect;
};

// Draws a four-edge rectangle outline onto the drawing context
// 於繪圖上下文繪製四邊矩形輪廓線
auto DrawRectOutline(
    rendering::DrawingContext& dc,
    const core::Rect& r,
    const core::Color color,
    const float strokeWidth = 1.0f
) -> void {
    dc.DrawLine(core::Point(r.x, r.y), core::Point(r.x + r.width, r.y), color, strokeWidth);
    dc.DrawLine(core::Point(r.x + r.width, r.y), core::Point(r.x + r.width, r.y + r.height), color, strokeWidth);
    dc.DrawLine(core::Point(r.x + r.width, r.y + r.height), core::Point(r.x, r.y + r.height), color, strokeWidth);
    dc.DrawLine(core::Point(r.x, r.y + r.height), core::Point(r.x, r.y), color, strokeWidth);
}

} // anonymous namespace

struct DesignSurface::Impl final {
    FormDocumentNode* document = nullptr;
    CommandHistoryManager* historyManager = nullptr;
    SelectionModel selectionModel;
    SurfaceOptions options;
    std::map<std::string, core::Rect> boundsMap;

    // Drag state machine / 拖曳狀態機
    DragMode dragMode = DragMode::None;
    HandleType activeHandle = HandleType::None;
    core::Point dragStartPos;
    core::Rect dragInitialBounds;
    core::Rect currentDragBounds;
    core::Rect rubberBandRect;
    std::vector<SnapLine> activeGuides;
    std::string draggedNodeUuid;
    bool dragInitialAutoSize = false;
    float fontScale = 1.0f;
    reactive::ScopedConnection selectionConn;
    mutable std::unordered_map<std::string, std::shared_ptr<graphics::Bitmap>> imageCache;

    auto GetOrLoadPreviewBitmap(const std::string& path) const -> std::shared_ptr<graphics::Bitmap> {
        if (path.empty()) {
            return nullptr;
        }
        if (const auto it = imageCache.find(path); it != imageCache.end()) {
            return it->second;
        }
        std::error_code ec;
        if (!compat::filesystem::exists(path, ec) || !compat::filesystem::is_regular_file(path, ec)) {
            imageCache[path] = nullptr;
            return nullptr;
        }
        try {
            auto bmp = std::make_shared<graphics::Bitmap>(path);
            imageCache[path] = bmp;
            return bmp;
        } catch (...) {
            imageCache[path] = nullptr;
            return nullptr;
        }
    }

    // 2D viewport scrolling state / 2D 畫布滾動視口狀態
    float scrollX = 0.0f;
    float scrollY = 0.0f;
    core::Point scrollDragStart;
    float scrollDragStartOffset = 0.0f;
    static constexpr float SCROLLBAR_SIZE = 14.0f;

    COMPAT_NODISCARD auto CalculateContentExtent() const noexcept -> core::Size {
        float maxX = 800.0f;
        float maxY = 600.0f;
        if (document) {
            const auto& s = document->GetSettings();
            if (s.initialSize.width > 0.0f) maxX = (std::max)(maxX, s.initialSize.width);
            if (s.initialSize.height > 0.0f) maxY = (std::max)(maxY, s.initialSize.height);
            if (const auto* root = document->GetRoot()) {
                if (const auto pw = root->GetProperty("Width")) {
                    if (const auto val = pw->Get<double>()) maxX = (std::max)(maxX, static_cast<float>(*val));
                }
                if (const auto ph = root->GetProperty("Height")) {
                    if (const auto val = ph->Get<double>()) maxY = (std::max)(maxY, static_cast<float>(*val));
                }
            }
        }
        return compat::ranges::fold_left(
            boundsMap,
            core::Size(maxX, maxY),
            [](const core::Size acc, const auto& kv) noexcept -> core::Size {
                return core::Size(
                    (std::max)(acc.width, kv.second.x + kv.second.width + 40.0f),
                    (std::max)(acc.height, kv.second.y + kv.second.height + 40.0f)
                );
            }
        );
    }

    COMPAT_NODISCARD auto GetScrollLayout(const float curW, const float curH) const noexcept -> ScrollLayout {
        ScrollLayout sl;
        const core::Size extent = CalculateContentExtent();
        sl.hasH = extent.width > curW;
        sl.hasV = extent.height > curH;
        if (sl.hasH && !sl.hasV && (extent.height > curH - SCROLLBAR_SIZE)) sl.hasV = true;
        if (sl.hasV && !sl.hasH && (extent.width > curW - SCROLLBAR_SIZE)) sl.hasH = true;

        sl.viewW = sl.hasV ? (curW - SCROLLBAR_SIZE) : curW;
        sl.viewH = sl.hasH ? (curH - SCROLLBAR_SIZE) : curH;

        sl.maxScrollX = (std::max)(0.0f, extent.width - sl.viewW);
        sl.maxScrollY = (std::max)(0.0f, extent.height - sl.viewH);

        if (sl.hasH) {
            sl.hTrackRect = core::Rect(0.0f, sl.viewH, sl.viewW, SCROLLBAR_SIZE);
            const float thumbW = (std::max)(24.0f, sl.viewW * (sl.viewW / extent.width));
            const float travel = sl.viewW - thumbW;
            const float thumbX = sl.hTrackRect.x + (scrollX / sl.maxScrollX) * travel;
            sl.hThumbRect = core::Rect(thumbX, sl.viewH + 2.0f, thumbW, SCROLLBAR_SIZE - 4.0f);
        }

        if (sl.hasV) {
            sl.vTrackRect = core::Rect(sl.viewW, 0.0f, SCROLLBAR_SIZE, sl.viewH);
            const float thumbH = (std::max)(24.0f, sl.viewH * (sl.viewH / extent.height));
            const float travel = sl.viewH - thumbH;
            const float thumbY = sl.vTrackRect.y + (scrollY / sl.maxScrollY) * travel;
            sl.vThumbRect = core::Rect(sl.viewW + 2.0f, thumbY, SCROLLBAR_SIZE - 4.0f, thumbH);
        }

        if (sl.hasH && sl.hasV) {
            sl.cornerRect = core::Rect(sl.viewW, sl.viewH, SCROLLBAR_SIZE, SCROLLBAR_SIZE);
        }

        return sl;
    }

    auto SyncBoundsFromDocument() -> void {
        if (!document) return;
        for (auto& kv : boundsMap) {
            if (WidgetNode* const node = document->FindByUuid(kv.first)) {
                const auto left = node->GetAttachedProperty("Canvas.Left");
                const auto top = node->GetAttachedProperty("Canvas.Top");
                const auto w = node->GetProperty("Width");
                const auto h = node->GetProperty("Height");
                if (left.has_value() && left->Is<double>()) kv.second.x = static_cast<float>(left->Get<double>().value());
                if (top.has_value() && top->Is<double>()) kv.second.y = static_cast<float>(top->Get<double>().value());
                if (w.has_value() && w->Is<double>()) kv.second.width = static_cast<float>(w->Get<double>().value());
                if (h.has_value() && h->Is<double>()) kv.second.height = static_cast<float>(h->Get<double>().value());
            }
        }
    }
};

DesignSurface::DesignSurface(
    FormDocumentNode* const document,
    CommandHistoryManager* const historyManager
) : m_impl(std::make_unique<Impl>()) {
    m_impl->document = document;
    m_impl->historyManager = historyManager;
    m_impl->selectionConn = m_impl->selectionModel.SelectionChangedSignal().Connect(GetLifetimeToken(), [this](const std::vector<std::string>&) -> void {
        InvalidateVisual();
    });
    SetClipToBounds(true);
    SetFocusable(true);
}

DesignSurface::~DesignSurface() = default;

auto DesignSurface::SetFontScale(const float scale) -> void {
    m_impl->fontScale = compat::clamp(scale, 0.5f, 5.0f);
    InvalidateVisual();
}

auto DesignSurface::GetFontScale() const noexcept -> float {
    return m_impl->fontScale;
}

auto DesignSurface::SetDocument(FormDocumentNode* const document) -> void {
    m_impl->document = document;
    m_impl->selectionModel.ClearSelection();
    m_impl->boundsMap.clear();
}

auto DesignSurface::GetDocument() const noexcept -> FormDocumentNode* {
    return m_impl->document;
}

auto DesignSurface::SetHistoryManager(CommandHistoryManager* const historyManager) -> void {
    m_impl->historyManager = historyManager;
}

auto DesignSurface::GetHistoryManager() const noexcept -> CommandHistoryManager* {
    return m_impl->historyManager;
}

auto DesignSurface::GetSelectionModel() noexcept -> SelectionModel& {
    return m_impl->selectionModel;
}

auto DesignSurface::GetSelectionModel() const noexcept -> const SelectionModel& {
    return m_impl->selectionModel;
}

auto DesignSurface::GetOptions() noexcept -> SurfaceOptions& {
    return m_impl->options;
}

auto DesignSurface::GetOptions() const noexcept -> const SurfaceOptions& {
    return m_impl->options;
}

auto DesignSurface::SetOptions(const SurfaceOptions& options) -> void {
    m_impl->options = options;
    InvalidateVisual();
}

auto DesignSurface::GetScrollOffset() const noexcept -> core::Point {
    return core::Point(m_impl->scrollX, m_impl->scrollY);
}

auto DesignSurface::SetScrollOffset(const float x, const float y) -> void {
    float curW = GetActualSize().width > 0.0f ? GetActualSize().width : GetWidth();
    float curH = GetActualSize().height > 0.0f ? GetActualSize().height : GetHeight();
    if (curW <= 0.0f) curW = 800.0f;
    if (curH <= 0.0f) curH = 520.0f;

    const auto sl = m_impl->GetScrollLayout(curW, curH);
    const float clampedX = compat::clamp(x, 0.0f, sl.maxScrollX);
    const float clampedY = compat::clamp(y, 0.0f, sl.maxScrollY);

    if (m_impl->scrollX != clampedX || m_impl->scrollY != clampedY) {
        m_impl->scrollX = clampedX;
        m_impl->scrollY = clampedY;
        InvalidateVisual();
    }
}

auto DesignSurface::GetContentExtent() const noexcept -> core::Size {
    return m_impl->CalculateContentExtent();
}

auto DesignSurface::SetNodeBounds(const std::string& nodeUuid, const core::Rect& bounds) -> void {
    m_impl->boundsMap[nodeUuid] = bounds;
}

auto DesignSurface::GetNodeBounds(const std::string& nodeUuid) const -> core::Rect {
    const auto it = m_impl->boundsMap.find(nodeUuid);
    if (it != m_impl->boundsMap.end()) {
        return it->second;
    }
    if (m_impl->document) {
        if (const WidgetNode* const n = m_impl->document->FindByUuid(nodeUuid)) {
            return DesignerHitTest::EstimateNodeBounds(*n);
        }
    }
    return core::Rect(0.0f, 0.0f, 100.0f, 30.0f);
}

auto DesignSurface::GetAllNodeBounds() const noexcept -> const std::map<std::string, core::Rect>& {
    return m_impl->boundsMap;
}

auto DesignSurface::AddNewWidget(const NodeType type, const core::Point& position, const std::string& parentUuid) -> std::string {
    if (!m_impl->document || !m_impl->historyManager) {
        return "";
    }

    WidgetNode* parent = nullptr;
    if (!parentUuid.empty()) {
        parent = m_impl->document->FindByUuid(parentUuid);
    }
    if (!parent) {
        parent = m_impl->document->GetRoot();
    }
    if (!parent) {
        return "";
    }

    // Automatically generate a unique identifier
    // 自動產生唯一的標識符 (Unique Identifier)
    std::string baseName(NodeTypeName(type));
    baseName[0] = static_cast<char>(std::tolower(static_cast<std::uint8_t>(baseName[0])));
    std::string candidateName;
    std::int32_t counter = 1;
    while (true) {
        candidateName = baseName + std::to_string(counter++);
        if (!m_impl->document->FindByName(candidateName)) {
            break;
        }
    }

    auto newNode = std::make_unique<WidgetNode>(type, candidateName);
    const std::string nodeUuid = newNode->GetUuid();

    // Configure default size and typography based on widget type
    // 依元件類型配置預設尺寸與文字
    float defaultWidth = 120.0f;
    float defaultHeight = 32.0f;

    switch (type) {
        case NodeType::Button:
            newNode->SetProperty("Content", PropertyValue(candidateName));
            newNode->SetProperty("Background", PropertyValue(core::Color(14, 110, 210)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(255, 255, 255)));
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            break;
        case NodeType::TextBox:
            newNode->SetProperty("Text", PropertyValue(std::string("")));
            newNode->SetProperty("Placeholder", PropertyValue(candidateName));
            newNode->SetProperty("Background", PropertyValue(core::Color(36, 40, 50)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(240, 240, 240)));
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            defaultWidth = 180.0f;
            break;
        case NodeType::Label:
        case NodeType::TextBlock:
            newNode->SetProperty("Content", PropertyValue(candidateName));
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(240, 240, 240)));
            defaultWidth = 120.0f;
            defaultHeight = 24.0f;
            break;
        case NodeType::CheckBox:
            newNode->SetProperty("Content", PropertyValue(candidateName));
            newNode->SetProperty("IsChecked", PropertyValue(false));
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(240, 240, 240)));
            defaultWidth = 160.0f;
            defaultHeight = 24.0f;
            break;
        case NodeType::RadioButton:
            newNode->SetProperty("Content", PropertyValue(candidateName));
            newNode->SetProperty("IsChecked", PropertyValue(false));
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(240, 240, 240)));
            defaultWidth = 160.0f;
            defaultHeight = 24.0f;
            break;
        case NodeType::ComboBox:
        case NodeType::ListBox:
            newNode->SetProperty("FontSize", PropertyValue(13.0));
            newNode->SetProperty("FontFamily", PropertyValue(std::string("Segoe UI")));
            newNode->SetProperty("FontWeight", PropertyValue(std::int32_t(400)));
            newNode->SetProperty("Foreground", PropertyValue(core::Color(240, 240, 240)));
            defaultWidth = 160.0f;
            defaultHeight = (type == NodeType::ListBox) ? 120.0f : 32.0f;
            break;
        case NodeType::DataGrid:
            defaultWidth = 320.0f;
            defaultHeight = 180.0f;
            break;
        case NodeType::Slider:
        case NodeType::ProgressBar:
            defaultWidth = 180.0f;
            defaultHeight = 24.0f;
            break;
        case NodeType::PictureBox:
            defaultWidth = 160.0f;
            defaultHeight = 120.0f;
            break;
        case NodeType::Grid:
        case NodeType::StackPanel:
        case NodeType::Canvas:
        case NodeType::Border:
        case NodeType::ScrollViewer:
            defaultWidth = 240.0f;
            defaultHeight = 180.0f;
            break;
        default:
            break;
    }

    newNode->SetProperty("Visibility", PropertyValue(layout::Visibility::Visible));
    newNode->SetProperty("Width", PropertyValue(static_cast<double>(defaultWidth)));
    newNode->SetProperty("Height", PropertyValue(static_cast<double>(defaultHeight)));
    newNode->SetAttachedProperty("Canvas.Left", PropertyValue(static_cast<double>(position.x)));
    newNode->SetAttachedProperty("Canvas.Top", PropertyValue(static_cast<double>(position.y)));

    const core::Rect bounds(position.x, position.y, defaultWidth, defaultHeight);

    auto cmd = std::make_unique<AddWidgetCommand>(parent->GetUuid(), std::move(newNode));
    const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(cmd));
    if (res.has_value()) {
        SetNodeBounds(nodeUuid, bounds);
        m_impl->selectionModel.SetSelection(nodeUuid);
        InvalidateVisual();
        return nodeUuid;
    }

    return "";
}

auto DesignSurface::DeleteSelected() -> bool {
    if (!m_impl->document || !m_impl->historyManager) {
        return false;
    }

    const auto uuids = m_impl->selectionModel.GetSelectedUuids();
    if (uuids.empty()) {
        return false;
    }

    bool anyDeleted = false;
    for (const auto& uuid : uuids) {
        WidgetNode* const node = m_impl->document->FindByUuid(uuid);
        if (node && node->GetParent()) {
            const std::string parentUuid = node->GetParent()->GetUuid();
            auto cmd = std::make_unique<RemoveWidgetCommand>(parentUuid, uuid);
            const auto res = m_impl->historyManager->Execute(*m_impl->document, std::move(cmd));
            if (res.has_value()) {
                m_impl->boundsMap.erase(uuid);
                anyDeleted = true;
            }
        }
    }

    m_impl->selectionModel.ClearSelection();
    return anyDeleted;
}

auto DesignSurface::Undo() -> bool {
    if (m_impl->historyManager && m_impl->document && m_impl->historyManager->CanUndo()) {
        const auto res = m_impl->historyManager->Undo(*m_impl->document);
        if (res.has_value()) {
            m_impl->SyncBoundsFromDocument();
            InvalidateVisual();
            return true;
        }
    }
    return false;
}

auto DesignSurface::Redo() -> bool {
    if (m_impl->historyManager && m_impl->document && m_impl->historyManager->CanRedo()) {
        const auto res = m_impl->historyManager->Redo(*m_impl->document);
        if (res.has_value()) {
            m_impl->SyncBoundsFromDocument();
            InvalidateVisual();
            return true;
        }
    }
    return false;
}

auto DesignSurface::GetCurrentDragMode() const noexcept -> DragMode {
    return m_impl->dragMode;
}

auto DesignSurface::GetActiveHandle() const noexcept -> HandleType {
    return m_impl->activeHandle;
}

auto DesignSurface::GetActiveGuides() const noexcept -> const std::vector<SnapLine>& {
    return m_impl->activeGuides;
}

auto DesignSurface::GetRubberBandRect() const noexcept -> core::Rect {
    return m_impl->rubberBandRect;
}

auto DesignSurface::OnRender(rendering::DrawingContext& dc) -> void {
    float curW = GetActualSize().width > 0.0f ? GetActualSize().width : GetWidth();
    float curH = GetActualSize().height > 0.0f ? GetActualSize().height : GetHeight();
    if (curW <= 0.0f) curW = 800.0f;
    if (curH <= 0.0f) curH = 520.0f;

    const auto sl = m_impl->GetScrollLayout(curW, curH);

    dc.PushClip(core::Rect(0.0f, 0.0f, sl.viewW, sl.viewH));
    dc.PushOffset(core::Point(-m_impl->scrollX, -m_impl->scrollY));

    const core::Size extent = m_impl->CalculateContentExtent();

    if (m_impl->options.showGrid) {
        AdornerOverlay::RenderGrid(dc, extent, m_impl->options.gridSize, m_impl->options.gridColor);
    }

    // Draw form canvas bounds and background
    // 繪製表單畫布邊界與背景
    core::Size formSize(800.0f, 600.0f);
    core::Color formBg(32, 34, 42);
    if (m_impl->document) {
        formSize = m_impl->document->GetSettings().initialSize;
        if (const auto* root = m_impl->document->GetRoot()) {
            if (const auto p = root->GetProperty("Background")) {
                if (const auto c = p->Get<core::Color>()) formBg = *c;
            }
        }
    }
    dc.DrawRoundedRectangle(core::Rect(0.0f, 0.0f, formSize.width, formSize.height), 0.0f, formBg);
    DrawRectOutline(dc, core::Rect(0.0f, 0.0f, formSize.width, formSize.height), core::Color(65, 70, 85), 1.0f);

    // Render all AST widgets on the canvas
    // 繪製畫布上的所有控制項 (AST Widgets Rendering)
    if (m_impl->document && m_impl->document->GetRoot()) {
        for (const auto& kv : m_impl->boundsMap) {
            const std::string& uuid = kv.first;
            const core::Rect rect = kv.second;
            WidgetNode* const node = m_impl->document->FindByUuid(uuid);
            if (!node || node->GetType() == NodeType::Grid || node->GetType() == NodeType::Canvas) {
                continue;
            }

            // Check Visibility: render Collapsed or Hidden dimmed for visual editing
            // 檢查 Visibility：Collapsed 或 Hidden 狀態以半透明呈現，便於視覺化編輯
            layout::Visibility vis = layout::Visibility::Visible;
            if (const auto vp = node->GetProperty("Visibility")) {
                if (const auto v = vp->Get<layout::Visibility>()) vis = *v;
                else if (const auto s = vp->Get<std::string>()) {
                    if (*s == "Collapsed") vis = layout::Visibility::Collapsed;
                    else if (*s == "Hidden") vis = layout::Visibility::Hidden;
                }
            }
            const bool isDimmed = (vis != layout::Visibility::Visible);
            if (isDimmed) {
                dc.PushOpacity(0.35f);
            }

            // Extract background, foreground, and typography styles
            // 擷取背景色、前景色與字體樣式
            core::Color bg(14, 110, 210);
            if (node->GetType() == NodeType::TextBox) bg = core::Color(36, 40, 50);
            else if (node->GetType() == NodeType::ComboBox || node->GetType() == NodeType::ListBox) bg = core::Color(45, 50, 62);
            else if (node->GetType() == NodeType::Border) bg = core::Color(40, 44, 56);
            else if (node->GetType() == NodeType::Label || node->GetType() == NodeType::TextBlock) bg = core::Color(0, 0, 0, 0);

            if (const auto bp = node->GetProperty("Background")) {
                if (const auto c = bp->Get<core::Color>()) bg = *c;
            }

            core::Color fg(240, 240, 240);
            if (node->GetType() == NodeType::Button) fg = core::Color(255, 255, 255);
            if (const auto fp = node->GetProperty("Foreground")) {
                if (const auto c = fp->Get<core::Color>()) fg = *c;
            }

            float fontSize = 12.0f;
            if (const auto fsp = node->GetProperty("FontSize")) {
                if (const auto d = fsp->Get<double>()) fontSize = static_cast<float>(*d);
                else if (const auto i = fsp->Get<std::int32_t>()) fontSize = static_cast<float>(*i);
            }

            std::string fontFamily = "Segoe UI";
            if (const auto ffp = node->GetProperty("FontFamily")) {
                if (const auto s = ffp->Get<std::string>()) fontFamily = *s;
            }

            text::FontWeight fontWeight = text::FontWeight::Normal;
            if (const auto fwp = node->GetProperty("FontWeight")) {
                if (const auto i = fwp->Get<std::int32_t>()) fontWeight = static_cast<text::FontWeight>(*i);
                else if (const auto i64 = fwp->Get<std::int64_t>()) fontWeight = static_cast<text::FontWeight>(*i64);
                else if (const auto d = fwp->Get<double>()) fontWeight = static_cast<text::FontWeight>(static_cast<std::int32_t>(std::llround(*d)));
                else if (const auto s = fwp->Get<std::string>()) {
                    if (*s == "Thin") fontWeight = text::FontWeight::Thin;
                    else if (*s == "ExtraLight") fontWeight = text::FontWeight::ExtraLight;
                    else if (*s == "Light") fontWeight = text::FontWeight::Light;
                    else if (*s == "SemiLight") fontWeight = text::FontWeight::SemiLight;
                    else if (*s == "Medium") fontWeight = text::FontWeight::Medium;
                    else if (*s == "SemiBold") fontWeight = text::FontWeight::SemiBold;
                    else if (*s == "Bold") fontWeight = text::FontWeight::Bold;
                    else if (*s == "ExtraBold") fontWeight = text::FontWeight::ExtraBold;
                    else if (*s == "Black") fontWeight = text::FontWeight::Black;
                    else if (*s == "ExtraBlack") fontWeight = text::FontWeight::ExtraBlack;
                }
            }

            // Draw widget visual geometry
            // 繪製控制項幾何外觀
            if (node->GetType() == NodeType::Button) {
                dc.DrawRoundedRectangle(rect, 4.0f, bg);
            } else if (node->GetType() == NodeType::TextBox) {
                dc.DrawRoundedRectangle(rect, 3.0f, bg);
            } else if (node->GetType() == NodeType::CheckBox) {
                const core::Rect chk(rect.x, rect.y + 4.0f, 16.0f, 16.0f);
                dc.DrawRoundedRectangle(chk, 2.0f, core::Color(24, 134, 75));
            } else if (node->GetType() == NodeType::RadioButton) {
                const core::Rect rad(rect.x + 2.0f, rect.y + 4.0f, 14.0f, 14.0f);
                dc.DrawEllipse(rad, core::Color(0, 122, 204), 1.5f);
                dc.FillEllipse(core::Rect(rad.x + 3.0f, rad.y + 3.0f, 8.0f, 8.0f), core::Color(0, 122, 204));
            } else if (node->GetType() == NodeType::ComboBox) {
                dc.DrawRoundedRectangle(rect, 3.0f, bg);
                dc.DrawText("▾", core::Point(rect.x + rect.width - 18.0f, rect.y + 6.0f),
                            text::FontDescriptor("Segoe UI", 12.0f * m_impl->fontScale), core::Color(200, 200, 200));
            } else if (node->GetType() == NodeType::ListBox) {
                dc.DrawRoundedRectangle(rect, 3.0f, bg);
            } else if (node->GetType() == NodeType::Border) {
                float corner = 0.0f;
                if (const auto cp = node->GetProperty("CornerRadius")) {
                    if (const auto d = cp->Get<double>()) corner = static_cast<float>(*d);
                }
                if (bg.a > 0) dc.DrawRoundedRectangle(rect, corner, bg);
                core::Color borderBrush(70, 75, 90);
                if (const auto bp = node->GetProperty("BorderBrush")) {
                    if (const auto c = bp->Get<core::Color>()) borderBrush = *c;
                }
                DrawRectOutline(dc, rect, borderBrush, 1.0f);
            } else if (node->GetType() == NodeType::Slider) {
                const float midY = rect.y + rect.height / 2.0f;
                dc.DrawLine(core::Point(rect.x + 6.0f, midY), core::Point(rect.x + rect.width - 6.0f, midY),
                            core::Color(70, 75, 90), 4.0f);
                const core::Rect thumb(rect.x + rect.width * 0.4f - 6.0f, midY - 8.0f, 12.0f, 16.0f);
                dc.DrawRoundedRectangle(thumb, 2.0f, core::Color(0, 122, 255));
            } else if (node->GetType() == NodeType::ProgressBar) {
                dc.DrawRoundedRectangle(rect, 3.0f, core::Color(40, 45, 55));
                const core::Rect fillRect(rect.x, rect.y, rect.width * 0.6f, rect.height);
                dc.DrawRoundedRectangle(fillRect, 3.0f, core::Color(24, 134, 75));
            } else if (node->GetType() == NodeType::PictureBox) {
                dc.DrawRoundedRectangle(rect, 4.0f, core::Color(32, 36, 44));
                DrawRectOutline(dc, rect, core::Color(70, 75, 90), 1.0f);
                bool drewImage = false;
                if (const auto srcProp = node->GetProperty("Source");
                    srcProp.has_value() && srcProp->Is<std::string>()) {
                    const std::string srcPath = srcProp->Get<std::string>().value();
                    if (const auto bmp = m_impl->GetOrLoadPreviewBitmap(srcPath)) {
                        const float imgW = static_cast<float>(bmp->GetWidth());
                        const float imgH = static_cast<float>(bmp->GetHeight());
                        if (imgW > 0.0f && imgH > 0.0f && rect.width > 4.0f && rect.height > 4.0f) {
                            const float scale = (std::min)(rect.width / imgW, rect.height / imgH);
                            const float drawW = imgW * scale;
                            const float drawH = imgH * scale;
                            const core::Rect destRect(
                                rect.x + (rect.width - drawW) * 0.5f,
                                rect.y + (rect.height - drawH) * 0.5f,
                                drawW,
                                drawH
                            );
                            dc.DrawImage(bmp.get(), destRect, core::Rect(0.0f, 0.0f, imgW, imgH));
                            drewImage = true;
                        }
                    }
                }
                if (!drewImage) {
                    dc.DrawText("🖼 [PictureBox]", core::Point(rect.x + 12.0f, rect.y + rect.height / 2.0f - 8.0f),
                                text::FontDescriptor("Segoe UI", 11.5f * m_impl->fontScale), core::Color(140, 145, 160));
                }
            } else if (node->GetType() == NodeType::Separator) {
                const float midY = rect.y + rect.height / 2.0f;
                dc.DrawLine(core::Point(rect.x, midY), core::Point(rect.x + rect.width, midY),
                            core::Color(70, 75, 90), 1.0f);
            } else if (node->GetType() == NodeType::Timer || node->GetType() == NodeType::SerialPort ||
                       node->GetType() == NodeType::BluetoothPort || node->GetType() == NodeType::MessageBox ||
                       node->GetType() == NodeType::OpenFileDialog || node->GetType() == NodeType::SaveFileDialog) {
                dc.DrawRoundedRectangle(rect, 4.0f, core::Color(45, 50, 62));
                if (node->GetType() == NodeType::SerialPort) {
                    std::string portLabel = "COM1";
                    if (const auto pp = node->GetProperty("PortName")) {
                        if (const auto s = pp->Get<std::string>(); s.has_value() && !s->empty()) {
                            portLabel = *s;
                        }
                    }
                    dc.DrawText("🔌 " + portLabel, core::Point(rect.x + 8.0f, rect.y + 6.0f),
                                text::FontDescriptor(fontFamily, 11.0f * m_impl->fontScale), core::Color(205, 220, 240));
                } else if (node->GetType() == NodeType::BluetoothPort) {
                    std::string btLabel = "Bluetooth";
                    if (const auto np = node->GetProperty("DeviceName")) {
                        if (const auto s = np->Get<std::string>(); s.has_value() && !s->empty()) {
                            btLabel = *s;
                        }
                    }
                    dc.DrawText("📡 " + btLabel, core::Point(rect.x + 8.0f, rect.y + 6.0f),
                                text::FontDescriptor(fontFamily, 11.0f * m_impl->fontScale), core::Color(180, 215, 255));
                }
            }

            // Draw widget text (Content / Text / Placeholder)
            // 繪製控制項文字 (Content / Text / Placeholder)
            std::string text;
            if (const auto cp = node->GetProperty("Content")) {
                if (const auto s = cp->Get<std::string>()) text = *s;
            } else if (const auto tp = node->GetProperty("Text")) {
                if (const auto s = tp->Get<std::string>()) text = *s;
            }
            if (text.empty() && node->GetType() == NodeType::TextBox) {
                if (const auto pp = node->GetProperty("Placeholder")) {
                    if (const auto s = pp->Get<std::string>()) text = *s;
                }
            }

            if (!text.empty()) {
                core::Point origin(rect.x + 8.0f, rect.y + 6.0f);
                core::Color textColor = fg;
                if (node->GetType() == NodeType::TextBox && !node->GetProperty("Text")) {
                    textColor = core::Color(130, 135, 150);
                }
                if (node->GetType() == NodeType::CheckBox || node->GetType() == NodeType::RadioButton) {
                    origin.x = rect.x + 24.0f;
                    origin.y = rect.y + 4.0f;
                }
                const text::FontDescriptor fontDesc(fontFamily, fontSize * m_impl->fontScale, fontWeight);
                dc.DrawText(text, origin, fontDesc, textColor);
            }

            if (isDimmed) {
                dc.PopOpacity();
            }
        }
    }

    dc.PopOffset();
    dc.PopClip();
}

auto DesignSurface::OnPostRender(rendering::DrawingContext& dc) -> void {
    float curW = GetActualSize().width > 0.0f ? GetActualSize().width : GetWidth();
    float curH = GetActualSize().height > 0.0f ? GetActualSize().height : GetHeight();
    if (curW <= 0.0f) curW = 800.0f;
    if (curH <= 0.0f) curH = 520.0f;

    const auto sl = m_impl->GetScrollLayout(curW, curH);

    // 1-3. Render adorners, selection boxes, and snap guides in world coordinates
    // 1-3. 在世界座標系繪製飾條、選取框與導引線
    dc.PushClip(core::Rect(0.0f, 0.0f, sl.viewW, sl.viewH));
    dc.PushOffset(core::Point(-m_impl->scrollX, -m_impl->scrollY));

    // 1. Render selection boxes and handles for selected nodes
    // 1. 繪製所有被選取節點的飾條與 Handle
    const auto& selectedUuids = m_impl->selectionModel.GetSelectedUuids();
    for (const auto& uuid : selectedUuids) {
        const core::Rect r = GetNodeBounds(uuid);
        const bool isPrimary = (uuid == selectedUuids.back());
        AdornerOverlay::RenderSelection(dc, r, m_impl->options, isPrimary);
    }

    // 2. Render rubber-band box
    // 2. 繪製框選外框 (Rubber-band)
    if (m_impl->dragMode == DragMode::RubberBand && !m_impl->rubberBandRect.IsEmpty()) {
        AdornerOverlay::RenderRubberBand(
            dc,
            m_impl->rubberBandRect,
            m_impl->options.selectionBorderColor,
            m_impl->options.selectionFillColor
        );
    }

    // 3. Render snap guide lines
    // 3. 繪製吸附導引線
    if (!m_impl->activeGuides.empty()) {
        AdornerOverlay::RenderSnapGuides(dc, m_impl->activeGuides);
    }

    dc.PopOffset();
    dc.PopClip();

    // 4. Render horizontal and vertical scrollbars in viewport space
    // 4. 繪製水平與垂直捲軸（在視口座標系）
    dc.PushClip(core::Rect(0.0f, 0.0f, curW, curH));
    if (sl.hasH) {
        dc.DrawRoundedRectangle(sl.hTrackRect, 0.0f, core::Color(32, 35, 44));
        const core::Color thumbColor = (m_impl->dragMode == DragMode::ScrollH) ? core::Color(110, 115, 130) : core::Color(70, 75, 90);
        dc.DrawRoundedRectangle(sl.hThumbRect, 4.0f, thumbColor);
    }
    if (sl.hasV) {
        dc.DrawRoundedRectangle(sl.vTrackRect, 0.0f, core::Color(32, 35, 44));
        const core::Color thumbColor = (m_impl->dragMode == DragMode::ScrollV) ? core::Color(110, 115, 130) : core::Color(70, 75, 90);
        dc.DrawRoundedRectangle(sl.vThumbRect, 4.0f, thumbColor);
    }
    if (sl.hasH && sl.hasV) {
        dc.DrawRoundedRectangle(sl.cornerRect, 0.0f, core::Color(26, 28, 36));
    }
    dc.PopClip();
}

auto DesignSurface::OnPointerPressed(input::PointerEventArgs& e) -> void {
    OnPointerPressedCore(e);
}

auto DesignSurface::OnPointerMoved(input::PointerEventArgs& e) -> void {
    OnPointerMovedCore(e);
}

auto DesignSurface::OnPointerReleased(input::PointerEventArgs& e) -> void {
    OnPointerReleasedCore(e);
}

auto DesignSurface::OnPointerWheel(input::PointerEventArgs& e) -> void {
    OnPointerWheelCore(e);
}

auto DesignSurface::OnPointerPressedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);
    float curW = GetActualSize().width > 0.0f ? GetActualSize().width : GetWidth();
    float curH = GetActualSize().height > 0.0f ? GetActualSize().height : GetHeight();
    if (curW <= 0.0f) curW = 800.0f;
    if (curH <= 0.0f) curH = 520.0f;
    const auto sl = m_impl->GetScrollLayout(curW, curH);

    if (e.IsLeftButton()) {
        // 0. Check scrollbar hits first
        // 0. 優先檢驗捲軸點擊
        if (sl.hasH && sl.hTrackRect.Contains(pt)) {
            if (sl.hThumbRect.Contains(pt)) {
                m_impl->dragMode = DragMode::ScrollH;
                m_impl->scrollDragStart = pt;
                m_impl->scrollDragStartOffset = m_impl->scrollX;
            } else {
                if (pt.x < sl.hThumbRect.x) {
                    SetScrollOffset(m_impl->scrollX - sl.viewW * 0.8f, m_impl->scrollY);
                } else {
                    SetScrollOffset(m_impl->scrollX + sl.viewW * 0.8f, m_impl->scrollY);
                }
            }
            e.SetHandled(true);
            return;
        }

        if (sl.hasV && sl.vTrackRect.Contains(pt)) {
            if (sl.vThumbRect.Contains(pt)) {
                m_impl->dragMode = DragMode::ScrollV;
                m_impl->scrollDragStart = pt;
                m_impl->scrollDragStartOffset = m_impl->scrollY;
            } else {
                if (pt.y < sl.vThumbRect.y) {
                    SetScrollOffset(m_impl->scrollX, m_impl->scrollY - sl.viewH * 0.8f);
                } else {
                    SetScrollOffset(m_impl->scrollX, m_impl->scrollY + sl.viewH * 0.8f);
                }
            }
            e.SetHandled(true);
            return;
        }

        if (sl.hasH && sl.hasV && sl.cornerRect.Contains(pt)) {
            e.SetHandled(true);
            return;
        }

        const core::Point worldPt(pt.x + m_impl->scrollX, pt.y + m_impl->scrollY);

        // 1. Check 8-way resize handles on the primary selection
        // 1. 檢驗是否點擊主選取元件之 8 向 Handle
        if (const auto prim = m_impl->selectionModel.GetPrimarySelection()) {
            const core::Rect primBounds = GetNodeBounds(*prim);
            const HandleType h = DesignerHitTest::HitTestHandle(primBounds, worldPt, m_impl->options.handleSize);
            if (h != HandleType::None) {
                m_impl->dragMode = DragMode::Resize;
                m_impl->activeHandle = h;
                m_impl->dragStartPos = worldPt;
                m_impl->dragInitialBounds = primBounds;
                m_impl->currentDragBounds = primBounds;
                m_impl->draggedNodeUuid = *prim;
                m_impl->dragInitialAutoSize = false;
                if (m_impl->document) {
                    if (const WidgetNode* const node = m_impl->document->FindByUuid(*prim)) {
                        if (const auto p = node->GetProperty("AutoSize")) {
                            if (p->Is<bool>() && p->Get<bool>().value_or(false)) {
                                m_impl->dragInitialAutoSize = true;
                            }
                        }
                    }
                }
                e.SetHandled(true);
                return;
            }
        }

        // 2. Check widget node hit
        // 2. 檢驗是否命中元件節點
        WidgetNode* const root = m_impl->document ? m_impl->document->GetRoot() : nullptr;
        WidgetNode* const hit = DesignerHitTest::HitTestNode(root, m_impl->boundsMap, worldPt);
        if (hit) {
            const std::string hitUuid = hit->GetUuid();
            const bool isMultiKey = (e.GetModifiers() == pal::KeyModifiers::Shift || e.GetModifiers() == pal::KeyModifiers::Control);

            if (isMultiKey) {
                m_impl->selectionModel.AddToSelection(hitUuid);
            } else if (!m_impl->selectionModel.IsSelected(hitUuid)) {
                m_impl->selectionModel.SetSelection(hitUuid);
            }

            m_impl->dragMode = DragMode::Move;
            m_impl->draggedNodeUuid = hitUuid;
            m_impl->dragStartPos = worldPt;
            m_impl->dragInitialBounds = GetNodeBounds(hitUuid);
            m_impl->currentDragBounds = m_impl->dragInitialBounds;
            e.SetHandled(true);
            return;
        }

        // 3. Empty canvas click: clear selection or start rubber-band selection
        // 3. 點擊畫布空白處：清空選取或啟動框選
        const bool isMultiKey = (e.GetModifiers() == pal::KeyModifiers::Shift || e.GetModifiers() == pal::KeyModifiers::Control);
        if (!isMultiKey) {
            m_impl->selectionModel.ClearSelection();
        }

        m_impl->dragMode = DragMode::RubberBand;
        m_impl->dragStartPos = worldPt;
        m_impl->rubberBandRect = core::Rect(worldPt.x, worldPt.y, 0.0f, 0.0f);
        e.SetHandled(true);
    }
}

auto DesignSurface::OnPointerMovedCore(input::PointerEventArgs& e) -> void {
    const core::Point pt = e.GetPosition(this);
    float curW = GetActualSize().width > 0.0f ? GetActualSize().width : GetWidth();
    float curH = GetActualSize().height > 0.0f ? GetActualSize().height : GetHeight();
    if (curW <= 0.0f) curW = 800.0f;
    if (curH <= 0.0f) curH = 520.0f;
    const auto sl = m_impl->GetScrollLayout(curW, curH);

    // Scrollbar thumb drag handling
    // 捲軸拖曳處理
    if (m_impl->dragMode == DragMode::ScrollH) {
        const float deltaX = pt.x - m_impl->scrollDragStart.x;
        const float travel = sl.viewW - sl.hThumbRect.width;
        if (travel > 0.0f && sl.maxScrollX > 0.0f) {
            const float deltaOffset = (deltaX / travel) * sl.maxScrollX;
            SetScrollOffset(m_impl->scrollDragStartOffset + deltaOffset, m_impl->scrollY);
        }
        e.SetHandled(true);
        return;
    }

    if (m_impl->dragMode == DragMode::ScrollV) {
        const float deltaY = pt.y - m_impl->scrollDragStart.y;
        const float travel = sl.viewH - sl.vThumbRect.height;
        if (travel > 0.0f && sl.maxScrollY > 0.0f) {
            const float deltaOffset = (deltaY / travel) * sl.maxScrollY;
            SetScrollOffset(m_impl->scrollX, m_impl->scrollDragStartOffset + deltaOffset);
        }
        e.SetHandled(true);
        return;
    }

    const core::Point worldPt(pt.x + m_impl->scrollX, pt.y + m_impl->scrollY);

    if (m_impl->dragMode == DragMode::Move) {
        const float dx = worldPt.x - m_impl->dragStartPos.x;
        const float dy = worldPt.y - m_impl->dragStartPos.y;

        const core::Rect targetRect(
            m_impl->dragInitialBounds.x + dx,
            m_impl->dragInitialBounds.y + dy,
            m_impl->dragInitialBounds.width,
            m_impl->dragInitialBounds.height
        );

        // Collect sibling widget bounds via declarative views
        // 使用宣告式視圖收集其他兄弟節點邊界
        std::vector<core::Rect> siblings;
        for (const auto& r : m_impl->boundsMap
            | compat::views::filter([&](const auto& kv) noexcept -> bool { return kv.first != m_impl->draggedNodeUuid; })
            | compat::views::transform([](const auto& kv) noexcept -> const core::Rect& { return kv.second; })) {
            siblings.push_back(r);
        }

        SnapResult snap = SnapEngine::CalculateSnap(targetRect, siblings, m_impl->options);
        m_impl->currentDragBounds.x = snap.snappedPos.x;
        m_impl->currentDragBounds.y = snap.snappedPos.y;
        m_impl->currentDragBounds.width = targetRect.width;
        m_impl->currentDragBounds.height = targetRect.height;
        m_impl->activeGuides = std::move(snap.activeGuides);

        SetNodeBounds(m_impl->draggedNodeUuid, m_impl->currentDragBounds);

        // Reflect immediately on AST node without recording history until pointer release
        // 即時反映至 AST 節點（不記錄至 history，待 Released 時透過 MacroCommand 提交）
        if (m_impl->document) {
            if (WidgetNode* const node = m_impl->document->FindByUuid(m_impl->draggedNodeUuid)) {
                node->SetAttachedProperty("Canvas.Left", static_cast<double>(m_impl->currentDragBounds.x));
                node->SetAttachedProperty("Canvas.Top", static_cast<double>(m_impl->currentDragBounds.y));
            }
        }

        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    if (m_impl->dragMode == DragMode::Resize) {
        const float dx = worldPt.x - m_impl->dragStartPos.x;
        const float dy = worldPt.y - m_impl->dragStartPos.y;

        core::Rect r = m_impl->dragInitialBounds;

        switch (m_impl->activeHandle) {
            case HandleType::TopLeft:
                r.x += dx; r.y += dy; r.width -= dx; r.height -= dy; break;
            case HandleType::TopCenter:
                r.y += dy; r.height -= dy; break;
            case HandleType::TopRight:
                r.y += dy; r.width += dx; r.height -= dy; break;
            case HandleType::MiddleLeft:
                r.x += dx; r.width -= dx; break;
            case HandleType::MiddleRight:
                r.width += dx; break;
            case HandleType::BottomLeft:
                r.x += dx; r.width -= dx; r.height += dy; break;
            case HandleType::BottomCenter:
                r.height += dy; break;
            case HandleType::BottomRight:
                r.width += dx; r.height += dy; break;
            default: break;
        }

        if (r.width < 10.0f) r.width = 10.0f;
        if (r.height < 10.0f) r.height = 10.0f;

        m_impl->currentDragBounds = r;
        SetNodeBounds(m_impl->draggedNodeUuid, m_impl->currentDragBounds);

        // Reflect immediately on AST node (clearing AutoSize if previously active)
        // 即時反映至 AST 節點（若原為 AutoSize 則立即解除）
        if (m_impl->document) {
            if (WidgetNode* const node = m_impl->document->FindByUuid(m_impl->draggedNodeUuid)) {
                node->SetProperty("Width", static_cast<double>(r.width));
                node->SetProperty("Height", static_cast<double>(r.height));
                if (m_impl->dragInitialAutoSize) {
                    node->SetProperty("AutoSize", PropertyValue(false));
                }
            }
        }

        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    if (m_impl->dragMode == DragMode::RubberBand) {
        const float minX = (std::min)(m_impl->dragStartPos.x, worldPt.x);
        const float minY = (std::min)(m_impl->dragStartPos.y, worldPt.y);
        const float maxX = (std::max)(m_impl->dragStartPos.x, worldPt.x);
        const float maxY = (std::max)(m_impl->dragStartPos.y, worldPt.y);

        m_impl->rubberBandRect = core::Rect(minX, minY, maxX - minX, maxY - minY);

        std::vector<std::string> hitUuids;
        for (const auto& uuid : m_impl->boundsMap
            | compat::views::filter([&](const auto& kv) noexcept -> bool { return !m_impl->rubberBandRect.Intersect(kv.second).IsEmpty(); })
            | compat::views::transform([](const auto& kv) noexcept -> const std::string& { return kv.first; })) {
            hitUuids.push_back(uuid);
        }
        m_impl->selectionModel.SetSelectionRange(hitUuids);

        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    // Idle pointer hover: check scrollbar tracks and handles
    // 閒置滑鼠懸停：檢查是否在捲軸上或 Handle 上
    if ((sl.hasH && sl.hTrackRect.Contains(pt)) || (sl.hasV && sl.vTrackRect.Contains(pt))) {
        SetCursor(controls::CursorType::Default);
        return;
    }

    if (const auto prim = m_impl->selectionModel.GetPrimarySelection()) {
        const core::Rect primBounds = GetNodeBounds(*prim);
        const HandleType h = DesignerHitTest::HitTestHandle(primBounds, worldPt, m_impl->options.handleSize);
        SetCursor(GetCursorForHandle(h));
    } else {
        SetCursor(controls::CursorType::Default);
    }
}

auto DesignSurface::OnPointerReleasedCore(input::PointerEventArgs& e) -> void {
    if (m_impl->dragMode == DragMode::ScrollH || m_impl->dragMode == DragMode::ScrollV) {
        m_impl->dragMode = DragMode::None;
        InvalidateVisual();
        e.SetHandled(true);
        return;
    }

    if (m_impl->dragMode == DragMode::Move) {
        if (m_impl->document && m_impl->historyManager && !m_impl->draggedNodeUuid.empty()) {
            if (m_impl->currentDragBounds.x != m_impl->dragInitialBounds.x ||
                m_impl->currentDragBounds.y != m_impl->dragInitialBounds.y) {
                // Restore pre-drag coordinates first so MacroCommand captures accurate old values
                // 先將 AST 節點數值還原為拖曳前數值，使 MacroCommand 執行時能正確捕捉到 m_oldValue
                if (WidgetNode* const node = m_impl->document->FindByUuid(m_impl->draggedNodeUuid)) {
                    node->SetAttachedProperty("Canvas.Left", static_cast<double>(m_impl->dragInitialBounds.x));
                    node->SetAttachedProperty("Canvas.Top", static_cast<double>(m_impl->dragInitialBounds.y));
                }

                auto macro = std::make_unique<MacroCommand>("Move Widget");
                macro->AddCommand(std::make_unique<SetAttachedPropertyCommand>(
                    m_impl->draggedNodeUuid,
                    "Canvas.Left",
                    static_cast<double>(m_impl->currentDragBounds.x)
                ));
                macro->AddCommand(std::make_unique<SetAttachedPropertyCommand>(
                    m_impl->draggedNodeUuid,
                    "Canvas.Top",
                    static_cast<double>(m_impl->currentDragBounds.y)
                ));
                [[maybe_unused]] const auto execRes = m_impl->historyManager->Execute(*m_impl->document, std::move(macro));
            }
        }
    } else if (m_impl->dragMode == DragMode::Resize) {
        if (m_impl->document && !m_impl->draggedNodeUuid.empty()) {
            if (m_impl->currentDragBounds.width != m_impl->dragInitialBounds.width ||
                m_impl->currentDragBounds.height != m_impl->dragInitialBounds.height) {
                const bool hadAutoSize = m_impl->dragInitialAutoSize;
                if (m_impl->historyManager) {
                    if (WidgetNode* const node = m_impl->document->FindByUuid(m_impl->draggedNodeUuid)) {
                        node->SetProperty("Width", static_cast<double>(m_impl->dragInitialBounds.width));
                        node->SetProperty("Height", static_cast<double>(m_impl->dragInitialBounds.height));
                        if (hadAutoSize) {
                            node->SetProperty("AutoSize", PropertyValue(true));
                        }
                    }

                    auto macro = std::make_unique<MacroCommand>("Resize Widget");
                    macro->AddCommand(std::make_unique<SetPropertyCommand>(
                        m_impl->draggedNodeUuid,
                        "Width",
                        static_cast<double>(m_impl->currentDragBounds.width)
                    ));
                    macro->AddCommand(std::make_unique<SetPropertyCommand>(
                        m_impl->draggedNodeUuid,
                        "Height",
                        static_cast<double>(m_impl->currentDragBounds.height)
                    ));
                    if (hadAutoSize) {
                        macro->AddCommand(std::make_unique<SetPropertyCommand>(
                            m_impl->draggedNodeUuid,
                            "AutoSize",
                            PropertyValue(false)
                        ));
                    }
                    [[maybe_unused]] const auto execRes = m_impl->historyManager->Execute(*m_impl->document, std::move(macro));
                } else {
                    if (WidgetNode* const node = m_impl->document->FindByUuid(m_impl->draggedNodeUuid)) {
                        node->SetProperty("Width", static_cast<double>(m_impl->currentDragBounds.width));
                        node->SetProperty("Height", static_cast<double>(m_impl->currentDragBounds.height));
                        if (hadAutoSize) {
                            node->SetProperty("AutoSize", PropertyValue(false));
                        }
                    }
                }
            }
        }
    }

    m_impl->dragMode = DragMode::None;
    m_impl->activeHandle = HandleType::None;
    m_impl->activeGuides.clear();
    m_impl->rubberBandRect = core::Rect();
    m_impl->dragInitialAutoSize = false;
    SetCursor(controls::CursorType::Default);
    InvalidateVisual();
    e.SetHandled(true);
}

auto DesignSurface::OnPointerWheelCore(input::PointerEventArgs& e) -> void {
    constexpr float step = 48.0f;
    if (e.GetModifiers() == pal::KeyModifiers::Shift) {
        const float dx = (e.GetWheelDeltaY() > 0 ? -step : step);
        SetScrollOffset(m_impl->scrollX + dx, m_impl->scrollY);
    } else {
        const float dy = (e.GetWheelDeltaY() > 0 ? -step : (e.GetWheelDeltaY() < 0 ? step : 0.0f));
        const float dx = (e.GetWheelDeltaX() > 0 ? step : (e.GetWheelDeltaX() < 0 ? -step : 0.0f));
        SetScrollOffset(m_impl->scrollX + dx, m_impl->scrollY + dy);
    }
    e.SetHandled(true);
}

} // namespace surface
} // namespace designer
} // namespace cppui
