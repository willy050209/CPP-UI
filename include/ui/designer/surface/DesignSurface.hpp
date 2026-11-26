// filepath: include/ui/designer/surface/DesignSurface.hpp
/**
 * @file DesignSurface.hpp
 * @brief Visual canvas design surface primary control supporting AST rendering, selection, handles, snapping, and 2D scrolling.
 *        視覺化畫布設計表面主控制項 (DesignSurface)。
 */

#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/controls/Control.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/commands/CommandHistoryManager.hpp"
#include "ui/designer/surface/SurfaceTypes.hpp"
#include "ui/designer/surface/SelectionModel.hpp"

namespace cppui {
namespace designer {
namespace surface {

/// <summary>
/// Visual canvas design surface primary control (DesignSurface).
/// Encapsulates AST widget tree rendering, selection state machine, eight-way resize handles,
/// smart alignment snap guides, and pointer drag interactions using Pimpl with deep const propagation.
/// 視覺化畫布設計表面主控制項 (DesignSurface)。
/// 封裝 AST 元件樹渲染、選取狀態機、八向縮放控制柄、智慧吸附導引線與指標拖曳互動。
/// </summary>
class CPPUI_API DesignSurface : public controls::Control {
public:
    /// <summary>
    /// Constructs a DesignSurface instance.
    /// 建構設計表面實例。
    /// </summary>
    /// <param name="document">Form document AST root pointer. / 表單文件 AST 根指標。</param>
    /// <param name="historyManager">Undo/Redo command history manager pointer. / Undo/Redo 歷史命令管理員指標。</param>
    explicit DesignSurface(
        FormDocumentNode* document = nullptr,
        CommandHistoryManager* historyManager = nullptr
    );

    /// <summary>
    /// Virtual destructor defined in .cpp where Impl is complete.
    /// 虛擬解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~DesignSurface() override;

    DesignSurface(const DesignSurface&) = delete;
    auto operator=(const DesignSurface&) -> DesignSurface& = delete;
    DesignSurface(DesignSurface&&) = delete;
    auto operator=(DesignSurface&&) -> DesignSurface& = delete;

    // --- Document & History Manager Attachment / 表單文件與歷史管理員掛載 ---

    /// <summary>
    /// Attaches a FormDocumentNode to the surface.
    /// 設定設計表面所連結之表單文件。
    /// </summary>
    /// <param name="document">Form document AST pointer. / 表單文件 AST 指標。</param>
    auto SetDocument(FormDocumentNode* document) -> void;

    /// <summary>
    /// Returns the attached FormDocumentNode pointer.
    /// 取得當前連結之表單文件指標。
    /// </summary>
    /// <returns>FormDocumentNode pointer. / 表單文件指標。</returns>
    COMPAT_NODISCARD auto GetDocument() const noexcept -> FormDocumentNode*;

    /// <summary>
    /// Attaches a CommandHistoryManager to the surface.
    /// 設定 Undo/Redo 歷史命令管理員。
    /// </summary>
    /// <param name="historyManager">Command history manager pointer. / 命令歷史管理員指標。</param>
    auto SetHistoryManager(CommandHistoryManager* historyManager) -> void;

    /// <summary>
    /// Returns the attached CommandHistoryManager pointer.
    /// 取得當前命令歷史管理員指標。
    /// </summary>
    /// <returns>CommandHistoryManager pointer. / 命令歷史管理員指標。</returns>
    COMPAT_NODISCARD auto GetHistoryManager() const noexcept -> CommandHistoryManager*;

    // --- Selection Model & Options / 選取模型與組態選項 ---

    /// <summary>
    /// Returns mutable reference to the selection model.
    /// 取得選取模型之可變參照。
    /// </summary>
    /// <returns>SelectionModel reference. / 選取模型參照。</returns>
    COMPAT_NODISCARD auto GetSelectionModel() noexcept -> SelectionModel&;

    /// <summary>
    /// Returns const reference to the selection model.
    /// 取得選取模型之唯讀參照。
    /// </summary>
    /// <returns>Const SelectionModel reference. / 選取模型常數參照。</returns>
    COMPAT_NODISCARD auto GetSelectionModel() const noexcept -> const SelectionModel&;

    /// <summary>
    /// Returns mutable reference to the surface options.
    /// 取得畫布表面組態選項之可變參照。
    /// </summary>
    /// <returns>SurfaceOptions reference. / 表面選項參照。</returns>
    COMPAT_NODISCARD auto GetOptions() noexcept -> SurfaceOptions&;

    /// <summary>
    /// Returns const reference to the surface options.
    /// 取得畫布表面組態選項之唯讀參照。
    /// </summary>
    /// <returns>Const SurfaceOptions reference. / 表面選項常數參照。</returns>
    COMPAT_NODISCARD auto GetOptions() const noexcept -> const SurfaceOptions&;

    /// <summary>
    /// Updates surface options and triggers redraw.
    /// 設定畫布表面組態選項並觸發重繪。
    /// </summary>
    /// <param name="options">New surface options. / 新表面選項。</param>
    auto SetOptions(const SurfaceOptions& options) -> void;

    /// <summary>
    /// Sets the canvas font zoom scale factor.
    /// 設定畫布字體縮放比例。
    /// </summary>
    /// <param name="scale">Zoom scale factor (default 1.0f). / 縮放倍率 (預設 1.0f)。</param>
    auto SetFontScale(float scale) -> void;

    /// <summary>
    /// Returns the current canvas font zoom scale factor.
    /// 取得畫布當前字體縮放比例。
    /// </summary>
    /// <returns>Zoom scale factor. / 縮放倍率。</returns>
    COMPAT_NODISCARD auto GetFontScale() const noexcept -> float;

    // --- Bounds Cache Management / 邊界快取管理 ---

    /// <summary>
    /// Updates cached canvas bounds for a widget UUID.
    /// 設定指定節點 UUID 的畫布邊界快取。
    /// </summary>
    /// <param name="nodeUuid">Target node UUID. / 目標節點 UUID。</param>
    /// <param name="bounds">Bounding rectangle in canvas space. / 畫布座標邊界矩形。</param>
    auto SetNodeBounds(const std::string& nodeUuid, const core::Rect& bounds) -> void;

    /// <summary>
    /// Retrieves cached or estimated canvas bounds for a widget UUID.
    /// 取得指定節點 UUID 的畫布邊界矩形。
    /// </summary>
    /// <param name="nodeUuid">Target node UUID. / 目標節點 UUID。</param>
    /// <returns>Node bounding Rect. / 節點邊界矩形。</returns>
    COMPAT_NODISCARD auto GetNodeBounds(const std::string& nodeUuid) const -> core::Rect;

    /// <summary>
    /// Returns the map of all cached node bounds.
    /// 取得所有節點邊界快取映射表。
    /// </summary>
    /// <returns>Const map from UUID to Rect. / UUID 至 Rect 的唯讀映射表。</returns>
    COMPAT_NODISCARD auto GetAllNodeBounds() const noexcept -> const std::map<std::string, core::Rect>&;

    // --- Editing Command Shortcuts / 編輯命令操作捷徑 ---

    /// <summary>
    /// Adds a new widget to the canvas via AddWidgetCommand pushed onto history.
    /// 新增控制項至畫布中（建立 AddWidgetCommand 並推入歷史堆疊）。
    /// </summary>
    /// <param name="type">Widget node type. / 節點型別。</param>
    /// <param name="position">Canvas drop coordinates. / 放置畫布座標。</param>
    /// <param name="parentUuid">Parent container UUID; empty uses document root. / 父容器節點 UUID，若為空則預設加入根容器中。</param>
    /// <returns>Created node UUID on success, or empty string on failure. / 新增成功回傳該節點的 UUID，若失敗則回傳空字串。</returns>
    auto AddNewWidget(NodeType type, const core::Point& position, const std::string& parentUuid = "") -> std::string;

    /// <summary>
    /// Deletes all currently selected widgets via RemoveWidgetCommand.
    /// 刪除當前選取的元件（建立 RemoveWidgetCommand 並推入歷史堆疊）。
    /// </summary>
    /// <returns>True if at least one widget was deleted. / 若成功刪除至少一個元件回傳 true。</returns>
    auto DeleteSelected() -> bool;

    /// <summary>
    /// Executes Undo on the attached history manager.
    /// 執行撤銷 (Undo)。
    /// </summary>
    /// <returns>True if undo succeeded. / 若成功撤銷回傳 true。</returns>
    auto Undo() -> bool;

    /// <summary>
    /// Executes Redo on the attached history manager.
    /// 執行重做 (Redo)。
    /// </summary>
    /// <returns>True if redo succeeded. / 若成功重做回傳 true。</returns>
    auto Redo() -> bool;

    // --- Viewport Scrolling Management / 視口滾動管理 (2D Viewport Scrolling) ---

    /// <summary>
    /// Returns the current canvas scroll offset (X: horizontal, Y: vertical).
    /// 取得當前畫布滾動偏移量（X: 橫向, Y: 垂直）。
    /// </summary>
    /// <returns>Scroll offset point. / 滾動偏移量座標。</returns>
    COMPAT_NODISCARD auto GetScrollOffset() const noexcept -> core::Point;

    /// <summary>
    /// Sets the canvas scroll offset clamped to valid content extent.
    /// 設定畫布滾動偏移量。
    /// </summary>
    /// <param name="x">Horizontal offset. / 橫向偏移量。</param>
    /// <param name="y">Vertical offset. / 垂直偏移量。</param>
    auto SetScrollOffset(float x, float y) -> void;

    /// <summary>
    /// Returns the total canvas content extent encompassing form and widgets.
    /// 取得畫布內容全域外接尺寸（包含 Form 與所有元件）。
    /// </summary>
    /// <returns>Content extent size. / 內容外接尺寸。</returns>
    COMPAT_NODISCARD auto GetContentExtent() const noexcept -> core::Size;

    // --- Drag Interaction Queries (For Tests & Diagnostics) / 拖曳互動狀態查詢 (供單元測試與診斷) ---

    /// <summary>
    /// Returns the active drag interaction mode.
    /// 取得當前拖曳互動模式。
    /// </summary>
    /// <returns>Current DragMode. / 當前 DragMode。</returns>
    COMPAT_NODISCARD auto GetCurrentDragMode() const noexcept -> DragMode;

    /// <summary>
    /// Returns the currently active resize handle during a resize drag.
    /// 取得當前作用中之縮放控制點。
    /// </summary>
    /// <returns>Active HandleType. / 作用中 HandleType。</returns>
    COMPAT_NODISCARD auto GetActiveHandle() const noexcept -> HandleType;

    /// <summary>
    /// Returns currently displayed snap guide lines.
    /// 取得當前顯示之智慧吸附導引線清單。
    /// </summary>
    /// <returns>Const vector of SnapLine. / SnapLine 唯讀清單。</returns>
    COMPAT_NODISCARD auto GetActiveGuides() const noexcept -> const std::vector<SnapLine>&;

    /// <summary>
    /// Returns the current rubber-band selection rectangle.
    /// 取得當前框選矩形區域。
    /// </summary>
    /// <returns>Rubber-band Rect. / 框選矩形。</returns>
    COMPAT_NODISCARD auto GetRubberBandRect() const noexcept -> core::Rect;

    // Public pointer event handlers (for test simulation and manual dispatch)
    // 公開指標事件處理常式（支援測試模擬與手動觸發）

    /// <summary>
    /// Dispatches a pointer pressed event to the surface.
    /// 處理指標按下事件。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto OnPointerPressed(input::PointerEventArgs& e) -> void;

    /// <summary>
    /// Dispatches a pointer moved event to the surface.
    /// 處理指標移動事件。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto OnPointerMoved(input::PointerEventArgs& e) -> void;

    /// <summary>
    /// Dispatches a pointer released event to the surface.
    /// 處理指標釋放事件。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto OnPointerReleased(input::PointerEventArgs& e) -> void;

    /// <summary>
    /// Dispatches a pointer wheel event to the surface.
    /// 處理指標滾輪事件。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto OnPointerWheel(input::PointerEventArgs& e) -> void;

protected:
    /// <summary>
    /// Renders canvas grid, form boundary, and AST widgets.
    /// 繪製畫布網格、表單邊界與 AST 控制項。
    /// </summary>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Renders selection adorners, snap guides, rubber-band box, and scrollbars.
    /// 繪製選取飾條、吸附導引線、框選框與卷軸。
    /// </summary>
    auto OnPostRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Core pointer pressed handler.
    /// 核心指標按下處理常式。
    /// </summary>
    auto OnPointerPressedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer moved handler.
    /// 核心指標移動處理常式。
    /// </summary>
    auto OnPointerMovedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer released handler.
    /// 核心指標釋放處理常式。
    /// </summary>
    auto OnPointerReleasedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer wheel handler.
    /// 核心指標滾輪處理常式。
    /// </summary>
    auto OnPointerWheelCore(input::PointerEventArgs& e) -> void override;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace surface
} // namespace designer
} // namespace cppui
