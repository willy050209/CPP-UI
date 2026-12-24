// filepath: include/ui/app/Form.hpp
/**
 * @file Form.hpp
 * @brief Base class for modern desktop windows, encapsulating native window lifecycle, event loop, styling, and content presentation.
 *        現代化桌面視窗基底類別，封裝原生視窗生命週期、事件迴圈、樣式與子內容呈現。
 */

#pragma once

#include "compat/Compat.hpp"
#include "FormEventArgs.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/core/CoordinateTransform.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace cppui {
namespace controls {
class OverlayLayer;
} // namespace controls

namespace graphics {
class Bitmap;
} // namespace graphics

namespace rendering {
class SoftwareRenderTarget;
class IRenderContext;
} // namespace rendering

namespace app {

class Navigator;
class Page;

/// <summary>
/// Base class for modern desktop windows (Form), encapsulating platform window handles, message loop integration, two-pass layout, presentation, and lifecycle events.
/// 現代化桌面視窗基底類別 (Form)，封裝底層平台視窗、訊息泵接駁、雙階段佈局、畫面呈現與生命週期事件。
/// </summary>
class Form : public controls::ContentControl {
public:
    /// <summary>
    /// Constructs a blank Form instance.
    /// 建構空白表單實例。
    /// </summary>
    Form();

    /// <summary>
    /// Virtual destructor that releases window resources and performs close cleanup.
    /// 虛擬解構子，釋放視窗資源並觸發關閉清理。
    /// </summary>
    ~Form() override;

    // --- Window Appearance and Properties / 視窗外觀與屬性 ---

    /// <summary>
    /// Gets the window title string view.
    /// 取得視窗標題字串視圖。
    /// </summary>
    /// <returns>Title string view. / 標題字串視圖。</returns>
    COMPAT_NODISCARD auto GetTitle() const noexcept -> compat::string_view { return m_title; }

    /// <summary>
    /// Sets the window title.
    /// 設定視窗標題。
    /// </summary>
    /// <param name="title">Title string view. / 標題字串視圖。</param>
    auto SetTitle(compat::string_view title) -> void;

    /// <summary>
    /// Gets the client area size of the window.
    /// 取得視窗客戶區尺寸。
    /// </summary>
    /// <returns>Size structure. / 尺寸結構 (Size)。</returns>
    COMPAT_NODISCARD auto GetFormSize() const noexcept -> core::Size {
        return core::Size(static_cast<float>(m_width), static_cast<float>(m_height));
    }

    /// <summary>
    /// Sets the client area width and height of the window.
    /// 設定視窗客戶區寬度與高度。
    /// </summary>
    /// <param name="width">Width in pixels. / 寬度像素。</param>
    /// <param name="height">Height in pixels. / 高度像素。</param>
    auto SetFormSize(std::uint32_t width, std::uint32_t height) -> void;

    /// <summary>
    /// Sets the constrained form width in pixels and synchronizes the native window width.
    /// 設定表單約束寬度 (像素值)。同步更新表單與原生視窗寬度。
    /// </summary>
    /// <param name="width">Width in pixels. / 寬度像素值。</param>
    auto SetWidth(float width) -> void;

    /// <summary>
    /// Sets the constrained form height in pixels and synchronizes the native window height.
    /// 設定表單約束高度 (像素值)。同步更新表單與原生視窗高度。
    /// </summary>
    /// <param name="height">Height in pixels. / 高度像素值。</param>
    auto SetHeight(float height) -> void;

    /// <summary>
    /// Checks whether content auto-sizing (AutoSize) is enabled (equivalent to GetSizeToContent() == SizeToContent::WidthAndHeight).
    /// 檢查是否啟用內容自適應 (AutoSize)，等價於 GetSizeToContent() == SizeToContent::WidthAndHeight。
    /// </summary>
    /// <returns>True if auto-sizing is enabled; otherwise false. / 若啟用自適應回傳 true，否則回傳 false。</returns>
    COMPAT_NODISCARD auto GetAutoSize() const noexcept -> bool;

    /// <summary>
    /// Enables or disables content auto-sizing (sets SizeToContent to WidthAndHeight when true, or Manual when false).
    /// 設定是否啟用內容自適應 (AutoSize)；若為 true 設為 WidthAndHeight，false 設為 Manual。
    /// </summary>
    /// <param name="autoSize">Whether auto-sizing is enabled. / 是否啟用。</param>
    auto SetAutoSize(bool autoSize) -> void;

    /// <summary>
    /// Gets the window content auto-sizing mode (SizeToContent).
    /// 取得視窗內容自適應模式 (SizeToContent)。
    /// </summary>
    /// <returns>SizeToContent enumeration value. / SizeToContent 列舉值。</returns>
    COMPAT_NODISCARD auto GetSizeToContent() const noexcept -> SizeToContent { return m_sizeToContent; }

    /// <summary>
    /// Sets the window content auto-sizing mode.
    /// 設定視窗內容自適應模式。
    /// </summary>
    /// <param name="mode">SizeToContent enumeration value. / SizeToContent 列舉值。</param>
    auto SetSizeToContent(SizeToContent mode) -> void;

    /// <summary>
    /// Gets the auto-size scaling constraint mode (AutoSizeMode).
    /// 取得自適應縮放約束模式 (AutoSizeMode)。
    /// </summary>
    /// <returns>AutoSizeMode enumeration value. / AutoSizeMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetAutoSizeMode() const noexcept -> AutoSizeMode { return m_autoSizeMode; }

    /// <summary>
    /// Sets the auto-size scaling constraint mode.
    /// 設定自適應縮放約束模式。
    /// </summary>
    /// <param name="mode">AutoSizeMode enumeration value. / AutoSizeMode 列舉值。</param>
    auto SetAutoSizeMode(AutoSizeMode mode) noexcept -> void;

    /// <summary>
    /// Measures the desired size of the child tree and resizes the window accordingly.
    /// 依據內部元件樹期望尺寸執行自適應度量並重設視窗大小。
    /// </summary>
    auto FitContentSize() -> void;

    /// <summary>
    /// Sets the child content element and automatically resizes the window when AutoSize is enabled.
    /// 設定子內容元件並於啟用 AutoSize 時自動重整視窗尺寸。
    /// </summary>
    /// <param name="content">Shared pointer to the child element. / 子元件智慧指標。</param>
    auto SetContent(std::shared_ptr<core::UIElement> content) -> void;

    /// <summary>
    /// Sets the child content element by transferring ownership from a unique_ptr.
    /// 設定子內容元件 (由 unique_ptr 轉移所有權)。
    /// </summary>
    /// <typeparam name="T">Element type derived from core::UIElement. / 衍生自 core::UIElement 之元件型別。</typeparam>
    /// <param name="content">Unique pointer to the child element. / 子元件唯一擁有權智慧指標。</param>
    template <typename T>
        requires std::is_base_of_v<core::UIElement, T>
    auto SetContent(std::unique_ptr<T> content) -> void {
        SetContent(std::shared_ptr<core::UIElement>(std::move(content)));
    }

    /// <summary>
    /// Sets plain text content and automatically resizes the window when AutoSize is enabled.
    /// 設定純文字內容並於啟用 AutoSize 時自動重整視窗尺寸。
    /// </summary>
    /// <param name="text">Text content string view. / 字串內容視圖。</param>
    auto SetContent(compat::string_view text) -> void;

    /// <summary>
    /// Gets the initial window start position policy.
    /// 取得視窗初始啟動位置模式。
    /// </summary>
    /// <returns>FormStartPosition enumeration value. / FormStartPosition 列舉值。</returns>
    COMPAT_NODISCARD auto GetStartPosition() const noexcept -> FormStartPosition { return m_startPosition; }

    /// <summary>
    /// Sets the initial window start position policy.
    /// 設定視窗初始啟動位置模式。
    /// </summary>
    /// <param name="startPos">FormStartPosition enumeration value. / FormStartPosition 列舉值。</param>
    auto SetStartPosition(FormStartPosition startPos) noexcept -> void { m_startPosition = startPos; }

    /// <summary>
    /// Gets the current window display state (Normal / Minimized / Maximized).
    /// 取得視窗顯示狀態 (正常/最小化/最大化)。
    /// </summary>
    /// <returns>WindowState enumeration value. / WindowState 列舉值。</returns>
    COMPAT_NODISCARD auto GetWindowState() const noexcept -> WindowState { return m_windowState; }

    /// <summary>
    /// Sets the current window display state.
    /// 設定視窗顯示狀態。
    /// </summary>
    /// <param name="state">WindowState enumeration value. / WindowState 列舉值。</param>
    auto SetWindowState(WindowState state) -> void;

    /// <summary>
    /// Gets the interactive dialog result (DialogResult).
    /// 取得互動對話框結果 (DialogResult)。
    /// </summary>
    /// <returns>DialogResult enumeration value. / DialogResult 列舉值。</returns>
    COMPAT_NODISCARD auto GetDialogResult() const noexcept -> DialogResult { return m_dialogResult; }

    /// <summary>
    /// Sets the interactive dialog result.
    /// 設定互動對話框結果。
    /// </summary>
    /// <param name="result">DialogResult enumeration value. / DialogResult 列舉值。</param>
    auto SetDialogResult(DialogResult result) noexcept -> void { m_dialogResult = result; }

    /// <summary>
    /// Checks whether the window has been disposed.
    /// 檢查視窗是否已被銷毀。
    /// </summary>
    /// <returns>True if disposed; otherwise false. / 若已銷毀傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsDisposed() const noexcept -> bool { return m_isDisposed; }

    // --- Window Display and Control / 視窗顯示與控制 ---

    /// <summary>
    /// Displays the window non-modally.
    /// 顯示非強制回應視窗。
    /// </summary>
    virtual auto Show() -> void;

    /// <summary>
    /// Hides the window.
    /// 隱藏視窗。
    /// </summary>
    virtual auto Hide() -> void;

    /// <summary>
    /// Closes the window and triggers Closing and Closed lifecycle events.
    /// 關閉視窗，觸發 Closing 與 Closed 生命週期。
    /// </summary>
    virtual auto Close() -> void;

    /// <summary>
    /// Displays the window as a modal dialog box.
    /// 以強制回應對話框形式顯示視窗。
    /// </summary>
    /// <param name="owner">Optional owner form shared_ptr. / 可選之主控擁有者表單 shared_ptr。</param>
    /// <returns>Dialog operation result. / 對話框操作結果。</returns>
    virtual auto ShowDialog(std::shared_ptr<Form> owner = nullptr) -> DialogResult;

    // --- Virtual Lifecycle Hooks / 虛擬生命週期回呼點 (可供衍生類別覆寫) ---

    /// <summary>
    /// Virtual hook invoked when the form is first loaded.
    /// 表單載入時虛擬掛鉤。
    /// </summary>
    virtual auto OnLoad() -> void;

    /// <summary>
    /// Virtual hook invoked when the form is first shown.
    /// 表單初次顯示時虛擬掛鉤。
    /// </summary>
    virtual auto OnShown() -> void;

    /// <summary>
    /// Virtual hook invoked when the form becomes active.
    /// 表單獲得焦點作用中時虛擬掛鉤。
    /// </summary>
    virtual auto OnActivated() -> void;

    /// <summary>
    /// Virtual hook invoked when the form loses activation.
    /// 表單失去焦點非作用中時虛擬掛鉤。
    /// </summary>
    virtual auto OnDeactivate() -> void;

    /// <summary>
    /// Virtual hook invoked right before the form closes; set e.Cancel = true to abort closing.
    /// 表單即將關閉前之虛擬掛鉤，可透過 e.Cancel = true 取消關閉。
    /// </summary>
    /// <param name="e">Closing event arguments. / 關閉事件參數。</param>
    virtual auto OnFormClosing(FormClosingEventArgs& e) -> void;

    /// <summary>
    /// Virtual hook invoked after the form has closed.
    /// 表單已關閉後之虛擬掛鉤。
    /// </summary>
    /// <param name="e">Closed event arguments. / 關閉完成事件參數。</param>
    virtual auto OnFormClosed(FormClosedEventArgs& e) -> void;

    // --- External Event Listeners / 外部回呼事件監聽 ---

    // Delegate for form closing events / 表單關閉前處理常式委派
    using FormClosingHandler = std::function<void(Form&, FormClosingEventArgs&)>;
    // Delegate for form closed events / 表單關閉後處理常式委派
    using FormClosedHandler = std::function<void(Form&, FormClosedEventArgs&)>;

    /// <summary>
    /// Registers a listener for the form closing event.
    /// 註冊表單即將關閉事件監聽常式。
    /// </summary>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    auto AddClosingHandler(FormClosingHandler handler) -> void;

    /// <summary>
    /// Registers a listener for the form closed event.
    /// 註冊表單已關閉事件監聽常式。
    /// </summary>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    auto AddClosedHandler(FormClosedHandler handler) -> void;

    /// <summary>
    /// Registers a listener for the form closing event (convenience method).
    /// 註冊表單即將關閉事件監聽常式 (便利方法)。
    /// </summary>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    auto OnClosing(FormClosingHandler handler) -> void { AddClosingHandler(std::move(handler)); }

    /// <summary>
    /// Registers a listener for the form closed event (convenience method).
    /// 註冊表單已關閉事件監聽常式 (便利方法)。
    /// </summary>
    /// <param name="handler">Event callback handler. / 事件回呼常式。</param>
    auto OnClosed(FormClosedHandler handler) -> void { AddClosedHandler(std::move(handler)); }

    // --- Native Window and Low-Level Access / 原生視窗與底層存取 ---

    /// <summary>
    /// Gets the associated underlying abstract platform window shared_ptr.
    /// 取得關聯之底層抽象平台視窗 shared_ptr。
    /// </summary>
    /// <returns>Platform window pointer. / 平台視窗指標。</returns>
    COMPAT_NODISCARD auto GetPlatformWindow() const noexcept -> std::shared_ptr<pal::IPlatformWindow> { return m_window; }

    /// <summary>
    /// Gets the top-level floating overlay layer (OverlayLayer) of the form.
    /// 取得視窗頂層懸浮圖層 (OverlayLayer)。
    /// </summary>
    /// <returns>OverlayLayer pointer. / OverlayLayer 指標。</returns>
    COMPAT_NODISCARD auto GetOverlayLayer() const noexcept -> controls::OverlayLayer*;

    /// <summary>
    /// Returns the lazily created Navigator bound to this Form.
    /// 取得綁定於此表單之延遲建立 Navigator 實例。
    /// </summary>
    /// <returns>Navigator reference. / Navigator 參考。</returns>
    COMPAT_NODISCARD auto GetNavigator() -> Navigator&;

    /// <summary>
    /// Queries whether a Navigator has been created for this Form.
    /// 查詢此表單是否已建立 Navigator。
    /// </summary>
    /// <returns>True if initialized. / 若已初始化回傳 true。</returns>
    COMPAT_NODISCARD auto HasNavigator() const noexcept -> bool;

    /// <summary>
    /// Convenience method setting the initial root Page on this Form's Navigator.
    /// 便利方法：於此表單之 Navigator 設定根頁面。
    /// </summary>
    /// <param name="page">Non-null, inactive root Page. / 非空且尚未啟用之根頁面。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    auto SetRootPage(std::shared_ptr<Page> page) -> void;

    /// <summary>
    /// Triggers internal layout invalidation and visual redraw.
    /// 觸發內部畫面重新佈局與重繪。
    /// </summary>
    auto InvalidateForm() -> void;

    /// <summary>
    /// Renders the current form visual tree and layout into an offscreen Bitmap for screenshots and headless verification.
    /// 將表單當前視覺內容與佈局渲染至離線點陣圖 (Bitmap)，支援離線視窗截圖與無頭驗證。
    /// </summary>
    /// <returns>Shared pointer to the rendered Bitmap. / 點陣圖共享指標。</returns>
    COMPAT_NODISCARD auto CaptureToBitmap() -> std::shared_ptr<graphics::Bitmap>;

protected:
    /// <summary>
    /// Ensures the underlying native platform window has been created and initialized.
    /// 確保底層平台原生視窗已初始化建立。
    /// </summary>
    auto EnsurePlatformWindow() -> void;

    /// <summary>
    /// Connects platform window events to Form's internal event channels.
    /// 連接平台視窗事件至 Form 內部事件通道。
    /// </summary>
    auto SetupPlatformEvents() -> void;

    /// <summary>
    /// Executes single-frame rendering and presentation.
    /// 執行畫面單影格渲染與呈現 (Presentation)。
    /// </summary>
    auto RenderFrame() -> void;

    /// <summary>
    /// Handles window resize notifications and re-layouts internal content.
    /// 處理視窗大小改變通知並重新佈局內部內容。
    /// </summary>
    /// <param name="width">New width in physical pixels. / 新寬度。</param>
    /// <param name="height">New height in physical pixels. / 新高度。</param>
    auto HandleWindowResize(std::uint32_t width, std::uint32_t height) -> void;

private:
    // Window title / 視窗標題
    std::string m_title = "CPPUI Form";
    // Client width in logical pixels / 邏輯寬度像素
    std::uint32_t m_width = 800;
    // Client height in logical pixels / 邏輯高度像素
    std::uint32_t m_height = 600;
    // Initial window start position / 初始啟動位置
    FormStartPosition m_startPosition = FormStartPosition::CenterScreen;
    // Current window display state / 視窗顯示狀態
    WindowState m_windowState = WindowState::Normal;
    // Modal dialog result / 強制回應對話框結果
    DialogResult m_dialogResult = DialogResult::None;
    // Content auto-sizing mode / 內容自適應模式
    SizeToContent m_sizeToContent = SizeToContent::Manual;
    // Auto-sizing constraint mode / 自適應縮放約束模式
    AutoSizeMode m_autoSizeMode = AutoSizeMode::GrowAndShrink;
    // Re-entrancy guard for FitContentSize / FitContentSize 重入防護旗標
    bool m_isFittingContent = false;

    // Lifecycle state flags / 生命週期狀態旗標
    bool m_isLoaded = false;
    bool m_isShown = false;
    bool m_isDisposed = false;
    bool m_inModalLoop = false;

    // Platform window and rendering resources / 平台視窗與渲染資源
    std::shared_ptr<pal::IPlatformWindow> m_window;
    std::unique_ptr<rendering::SoftwareRenderTarget> m_renderTarget;
    std::unique_ptr<rendering::IRenderContext> m_renderContext;
    rendering::DisplayList         m_frameDisplayList;
    rendering::DisplayListRenderer m_renderer;
    core::CoordinateTransform m_coordTransform;

    // Event handlers and overlay / 事件處理常式與懸浮圖層
    std::vector<FormClosingHandler> m_closingHandlers;
    std::vector<FormClosedHandler> m_closedHandlers;
    std::size_t m_themeHandlerId = 0;
    std::shared_ptr<controls::OverlayLayer> m_overlayLayer;
    std::unique_ptr<Navigator> m_navigator;
};

} // namespace app
} // namespace cppui
