// filepath: src/app/Navigator.cpp
/**
 * @file Navigator.cpp
 * @brief Implements the unified Navigator managing back stacks, input-blocking ModalOverlay hosts,
 *        dependent PageHostForm windows, and single-shot result guarantees.
 *        實作統一導覽器 (Navigator)，管理返回堆疊、輸入攔截式遮罩浮層與獨立視窗生命週期。
 */

#include "ui/app/Navigator.hpp"
#include "ui/app/Form.hpp"
#include "ui/app/PageHostForm.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cppui {
namespace app {

namespace {

static constexpr float kDefaultOverlayWidth = 420.0f;
static constexpr float kDefaultOverlayHeight = 300.0f;

/// <summary>
/// Checks whether a visual node is equal to or a descendant of ancestor.
/// 檢查視覺節點是否等於或位於指定祖先節點之子樹內。
/// </summary>
auto isDescendantOrSelf(const core::Visual* current, const core::Visual* const ancestor) noexcept -> bool {
    while (current != nullptr) {
        if (current == ancestor) {
            return true;
        }
        current = current->GetVisualParent();
    }
    return false;
}

/// <summary>
/// Input-blocking backdrop container mounted onto Form::GetOverlayLayer() for ModalOverlay mode.
/// 掛載於 Form::GetOverlayLayer() 之遮罩容器，攔截底層所有指標事件並置中承載子頁面。
/// </summary>
class ModalOverlayHost final : public layout::Panel {
public:
    ModalOverlayHost(
        std::shared_ptr<Page> page,
        const NavigationOptions& options,
        std::function<void()> onBackdropDismiss
    )
        : m_page(std::move(page))
        , m_backdropColor(options.backdropColor)
        , m_dismissOnBackdropClick(options.dismissOnBackdropClick)
        , m_dismissOnEscape(options.dismissOnEscape)
        , m_onBackdropDismiss(std::move(onBackdropDismiss)) {
        if (m_page) {
            AddChild(m_page);
        }
    }

    COMPAT_NODISCARD auto GetPage() const noexcept -> const std::shared_ptr<Page>& { return m_page; }
    COMPAT_NODISCARD auto DismissOnEscape() const noexcept -> bool { return m_dismissOnEscape; }

    auto OnRender(rendering::DrawingContext& dc) -> void override {
        const core::Size sz = GetActualSize();
        const core::Rect fullBounds(0.0f, 0.0f, sz.width, sz.height);
        if (!fullBounds.IsEmpty()) {
            dc.DrawRectangle(fullBounds, m_backdropColor);
        }
        layout::Panel::OnRender(dc);
    }

    auto HitTest(const core::Point localPoint) -> core::Visual* override {
        if (GetVisibility() != layout::Visibility::Visible || !IsHitTestVisible()) {
            return nullptr;
        }
        const core::Size sz = GetActualSize();
        const core::Rect bounds(0.0f, 0.0f, sz.width, sz.height);
        if (!bounds.Contains(localPoint)) {
            return nullptr;
        }
        // Check hosted page first / 優先檢查子頁面命中
        if (m_page) {
            const core::Rect pageBounds = m_page->GetRenderBounds();
            const core::Point childLocal(localPoint.x - pageBounds.x, localPoint.y - pageBounds.y);
            if (auto* const hit = m_page->HitTest(childLocal)) {
                return hit;
            }
        }
        // Block all pointer events from reaching underlying form content
        // 攔截所有指標事件，禁止穿透至底層視窗內容
        return this;
    }

protected:
    auto MeasureOverride(const core::Size availableSize) -> core::Size override {
        if (m_page) {
            const core::Size pref = m_page->GetPreferredSize();
            const float targetW = (pref.width > 0.0f) ? (std::min)(pref.width, availableSize.width)
                                : (std::min)(kDefaultOverlayWidth, availableSize.width);
            const float targetH = (pref.height > 0.0f) ? (std::min)(pref.height, availableSize.height)
                                : (std::min)(kDefaultOverlayHeight, availableSize.height);
            m_page->Measure(core::Size(targetW, targetH));
        }
        return availableSize;
    }

    auto ArrangeOverride(const core::Size finalSize) -> void override {
        if (m_page) {
            const core::Size pref = m_page->GetPreferredSize();
            const float desiredW = (pref.width > 0.0f) ? pref.width : kDefaultOverlayWidth;
            const float desiredH = (pref.height > 0.0f) ? pref.height : kDefaultOverlayHeight;
            const float w = (finalSize.width > 0.0f) ? (std::min)(desiredW, finalSize.width) : desiredW;
            const float h = (finalSize.height > 0.0f) ? (std::min)(desiredH, finalSize.height) : desiredH;
            const float x = (finalSize.width > w) ? ((finalSize.width - w) * 0.5f) : 0.0f;
            const float y = (finalSize.height > h) ? ((finalSize.height - h) * 0.5f) : 0.0f;
            m_page->Arrange(core::Rect(x, y, w, h));
        }
    }

    auto OnPointerPressedCore(input::PointerEventArgs& e) -> void override {
        e.SetHandled(true);
        if (m_dismissOnBackdropClick && e.GetSource() == this && m_onBackdropDismiss) {
            // Keep host alive until RaiseEventInternal finishes unwinding
            // 保留自身 shared_ptr 直到 RaiseEventInternal 結束，防範自我銷毀引發 UAF
            std::shared_ptr<core::Visual> selfKeepAlive;
            try {
                selfKeepAlive = shared_from_this();
            } catch (...) {
                // Tolerate non-shared_ptr managed hosts in tests
            }
            auto dismissCb = m_onBackdropDismiss;
            dismissCb();
        }
    }

private:
    std::shared_ptr<Page> m_page;
    core::Color           m_backdropColor{ 0, 0, 0, 140 };
    bool                  m_dismissOnBackdropClick = false;
    bool                  m_dismissOnEscape = true;
    std::function<void()> m_onBackdropDismiss{};
};

struct OverlayEntry final {
    std::shared_ptr<Page>             page;
    std::shared_ptr<ModalOverlayHost> host;
    core::UIElement*                  savedFocus = nullptr;
    core::LifetimeToken               savedFocusToken;
};

struct StackEntry final {
    std::shared_ptr<Page> page;
    PresentationMode      mode = PresentationMode::Push;
};

} // namespace

struct Navigator::Impl final {
    Form* hostForm = nullptr;
    std::vector<StackEntry> backStack;
    std::vector<OverlayEntry> overlays;
    std::vector<std::shared_ptr<PageHostForm>> openWindows;
    bool ownerTearingDown = false;

    explicit Impl(Form* const form) noexcept
        : hostForm(form) {}

    /// <summary>
    /// Helper creating the host dismiss callback for a Push or Replace stack page.
    /// 為堆疊頁面建立關閉回呼，依 completed 狀態決定是否略過 OnNavigatingFrom。
    /// </summary>
    auto MakeStackDismissCallback(Navigator* const nav, Page* const rawPage) -> Page::DismissHandler {
        return [this, nav, rawPage](const bool completed) -> void {
            if (backStack.empty() || backStack.back().page.get() != rawPage) {
                return;
            }
            const auto top = backStack.back();
            if (!completed) {
                NavigatingFromEventArgs navArgs;
                navArgs.mode = top.mode;
                navArgs.cancel = false;
                navArgs.isWindowClose = false;
                top.page->OnNavigatingFrom(navArgs);
                if (navArgs.cancel) {
                    return;
                }
            }
            backStack.pop_back();
            NavigationContext leaveCtx;
            leaveCtx.mode = top.mode;
            leaveCtx.isBackNavigation = true;
            top.page->OnNavigatedFrom(leaveCtx);
            top.page->DetachHost();
            top.page->SettleCancelled();

            if (!backStack.empty()) {
                auto& prev = backStack.back();
                hostForm->SetContent(prev.page);
                NavigationContext enterCtx;
                enterCtx.mode = prev.mode;
                enterCtx.isBackNavigation = true;
                prev.page->OnNavigatedTo(enterCtx);
            } else {
                // ContentControl::SetContent enforces non-null; mount an empty Panel to clear the screen
                // ContentControl::SetContent 要求非空；掛載空白 Panel 以安全清空畫面
                hostForm->SetContent(std::make_shared<layout::Panel>());
            }
            (void)nav;
        };
    }

    /// <summary>
    /// Removes and settles a specific ModalOverlay entry, optionally skipping OnNavigatingFrom.
    /// 移除並結算指定 ModalOverlay 項目，可選擇是否略過 OnNavigatingFrom 攔截。
    /// </summary>
    auto RemoveOverlayByPage(Page* const rawPage, const bool bypassCancel) -> bool {
        const auto it = std::find_if(
            overlays.begin(),
            overlays.end(),
            [rawPage](const OverlayEntry& e) noexcept -> bool {
                return e.page.get() == rawPage;
            }
        );
        if (it == overlays.end()) {
            return false;
        }
        const OverlayEntry entry = *it;
        if (!bypassCancel) {
            NavigatingFromEventArgs navArgs;
            navArgs.mode = PresentationMode::ModalOverlay;
            navArgs.cancel = false;
            navArgs.isWindowClose = false;
            entry.page->OnNavigatingFrom(navArgs);
            if (navArgs.cancel) {
                return false;
            }
        }
        overlays.erase(it);
        if (auto* const layer = hostForm->GetOverlayLayer()) {
            layer->RemoveFloatingElement(entry.host);
        }
        if (entry.savedFocus && (!entry.savedFocusToken.HasHandle() || entry.savedFocusToken.IsAlive())) {
            input::FocusManager::Get().SetFocus(entry.savedFocus);
        }
        NavigationContext leaveCtx;
        leaveCtx.mode = PresentationMode::ModalOverlay;
        leaveCtx.isBackNavigation = true;
        entry.page->OnNavigatedFrom(leaveCtx);
        entry.page->DetachHost();
        entry.page->SettleCancelled();
        hostForm->InvalidateForm();
        return true;
    }

    /// <summary>
    /// Unregisters a closed child PageHostForm window from openWindows tracking.
    /// 從追蹤清單移除已關閉之子 PageHostForm 視窗。
    /// </summary>
    auto UntrackWindow(PageHostForm* const winPtr) -> void {
        const auto it = std::remove_if(
            openWindows.begin(),
            openWindows.end(),
            [winPtr](const std::shared_ptr<PageHostForm>& w) noexcept -> bool {
                return w.get() == winPtr;
            }
        );
        openWindows.erase(it, openWindows.end());
    }
};

Navigator::Navigator(Form* const hostForm)
    : m_impl(std::make_unique<Impl>(hostForm)) {
    if (!hostForm) {
        throw std::invalid_argument("Navigator: hostForm cannot be nullptr.");
    }
}

Navigator::~Navigator() {
    HandleOwnerClosed();
}

auto Navigator::GetHostForm() const noexcept -> Form* {
    return m_impl->hostForm;
}

auto Navigator::SetRootPage(std::shared_ptr<Page> rootPage) -> void {
    if (!rootPage) {
        throw std::invalid_argument("Navigator::SetRootPage: rootPage cannot be nullptr.");
    }
    if (rootPage->IsActive()) {
        throw std::invalid_argument("Navigator::SetRootPage: rootPage is already active.");
    }

    // Tear down any existing back stack entries cleanly / 安全卸載既有堆疊頁面
    while (!m_impl->backStack.empty()) {
        const auto top = m_impl->backStack.back();
        m_impl->backStack.pop_back();
        NavigationContext leaveCtx;
        leaveCtx.mode = top.mode;
        leaveCtx.isBackNavigation = false;
        top.page->OnNavigatedFrom(leaveCtx);
        top.page->DetachHost();
        top.page->SettleCancelled();
    }

    rootPage->AttachHost(
        this,
        m_impl->hostForm,
        m_impl->MakeStackDismissCallback(this, rootPage.get())
    );
    m_impl->backStack.push_back(StackEntry{ rootPage, PresentationMode::Push });
    m_impl->hostForm->SetContent(rootPage);

    NavigationContext enterCtx;
    enterCtx.mode = PresentationMode::Push;
    enterCtx.isBackNavigation = false;
    rootPage->OnNavigatedTo(enterCtx);
}

auto Navigator::GetCurrentPage() const noexcept -> std::shared_ptr<Page> {
    if (m_impl->backStack.empty()) {
        return nullptr;
    }
    return m_impl->backStack.back().page;
}

auto Navigator::GetBackStackDepth() const noexcept -> std::size_t {
    return m_impl->backStack.size();
}

auto Navigator::GetOverlayCount() const noexcept -> std::size_t {
    return m_impl->overlays.size();
}

auto Navigator::GetOpenWindowCount() const noexcept -> std::size_t {
    return m_impl->openWindows.size();
}

auto Navigator::HasActiveOverlay() const noexcept -> bool {
    return !m_impl->overlays.empty();
}

auto Navigator::CanGoBack() const noexcept -> bool {
    return m_impl->backStack.size() > 1U;
}

auto Navigator::GoBack() -> bool {
    if (m_impl->backStack.size() <= 1U) {
        return false;
    }
    const auto top = m_impl->backStack.back();
    NavigatingFromEventArgs navArgs;
    navArgs.mode = top.mode;
    navArgs.cancel = false;
    navArgs.isWindowClose = false;
    top.page->OnNavigatingFrom(navArgs);
    if (navArgs.cancel) {
        return false;
    }

    m_impl->backStack.pop_back();
    NavigationContext leaveCtx;
    leaveCtx.mode = top.mode;
    leaveCtx.isBackNavigation = true;
    top.page->OnNavigatedFrom(leaveCtx);
    top.page->DetachHost();
    top.page->SettleCancelled();

    const auto& prev = m_impl->backStack.back();
    m_impl->hostForm->SetContent(prev.page);
    NavigationContext enterCtx;
    enterCtx.mode = prev.mode;
    enterCtx.isBackNavigation = true;
    prev.page->OnNavigatedTo(enterCtx);
    return true;
}

auto Navigator::DismissTopOverlay() -> bool {
    if (m_impl->overlays.empty()) {
        return false;
    }
    Page* const topPage = m_impl->overlays.back().page.get();
    return m_impl->RemoveOverlayByPage(topPage, false);
}

auto Navigator::Navigate(
    std::shared_ptr<Page> page,
    const NavigationOptions& options,
    core::LifetimeToken callerToken,
    std::function<void(bool)> onResult
) -> void {
    if (!page) {
        throw std::invalid_argument("Navigator::Navigate: page cannot be nullptr.");
    }
    if (page->IsActive()) {
        throw std::invalid_argument("Navigator::Navigate: page is already active.");
    }
    auto settlement = std::make_shared<detail::ResultSettlement<void>>(
        std::move(callerToken),
        std::move(onResult)
    );
    page->BindVoidSettlement(std::move(settlement));
    PresentPageInternal(std::move(page), options);
}

auto Navigator::Navigate(
    std::shared_ptr<Page> page,
    const NavigationOptions& options,
    std::function<void(bool)> onResult
) -> void {
    Navigate(std::move(page), options, core::LifetimeToken{}, std::move(onResult));
}

auto Navigator::ShowModal(
    std::shared_ptr<Page> page,
    NavigationOptions options
) -> bool {
    options.mode = PresentationMode::ModalWindow;
    bool completed = false;
    Navigate(
        std::move(page),
        options,
        [&completed](const bool ok) -> void {
            completed = ok;
        }
    );
    return completed;
}

auto Navigator::PresentPageInternal(std::shared_ptr<Page> page, const NavigationOptions& options) -> void {
    switch (options.mode) {
        case PresentationMode::Push: {
            if (!m_impl->backStack.empty()) {
                const auto prev = m_impl->backStack.back();
                NavigationContext leaveCtx;
                leaveCtx.mode = prev.mode;
                leaveCtx.isBackNavigation = false;
                prev.page->OnNavigatedFrom(leaveCtx);
            }
            page->AttachHost(
                this,
                m_impl->hostForm,
                m_impl->MakeStackDismissCallback(this, page.get())
            );
            m_impl->backStack.push_back(StackEntry{ page, PresentationMode::Push });
            m_impl->hostForm->SetContent(page);

            NavigationContext enterCtx;
            enterCtx.mode = PresentationMode::Push;
            enterCtx.isBackNavigation = false;
            page->OnNavigatedTo(enterCtx);
            break;
        }
        case PresentationMode::Replace: {
            if (!m_impl->backStack.empty()) {
                const auto prev = m_impl->backStack.back();
                m_impl->backStack.pop_back();
                NavigationContext leaveCtx;
                leaveCtx.mode = prev.mode;
                leaveCtx.isBackNavigation = false;
                prev.page->OnNavigatedFrom(leaveCtx);
                prev.page->DetachHost();
                // Replacing an unsettled page settles it once as cancelled (nullopt/false)
                // 替換尚未完成之舊頁面時自動以取消結算一次
                prev.page->SettleCancelled();
            }
            page->AttachHost(
                this,
                m_impl->hostForm,
                m_impl->MakeStackDismissCallback(this, page.get())
            );
            m_impl->backStack.push_back(StackEntry{ page, PresentationMode::Replace });
            m_impl->hostForm->SetContent(page);

            NavigationContext enterCtx;
            enterCtx.mode = PresentationMode::Replace;
            enterCtx.isBackNavigation = false;
            page->OnNavigatedTo(enterCtx);
            break;
        }
        case PresentationMode::ModalOverlay: {
            auto* const overlayLayer = m_impl->hostForm->GetOverlayLayer();
            if (!overlayLayer) {
                throw std::invalid_argument("Navigator::Navigate: host Form has no OverlayLayer.");
            }
            OverlayEntry entry;
            entry.page = page;
            entry.savedFocus = input::FocusManager::Get().GetFocusedElement();
            if (entry.savedFocus) {
                entry.savedFocusToken = entry.savedFocus->GetLifetimeToken();
            }

            Page* const rawPage = page.get();
            entry.host = std::make_shared<ModalOverlayHost>(
                page,
                options,
                [this, rawPage]() -> void {
                    (void)m_impl->RemoveOverlayByPage(rawPage, false);
                }
            );
            const core::Size formSz = m_impl->hostForm->GetFormSize();
            entry.host->SetWidth(formSz.width);
            entry.host->SetHeight(formSz.height);

            page->AttachHost(
                this,
                m_impl->hostForm,
                [this, rawPage](const bool completed) -> void {
                    (void)m_impl->RemoveOverlayByPage(rawPage, completed);
                }
            );

            m_impl->overlays.push_back(entry);
            overlayLayer->AddFloatingElement(entry.host);
            m_impl->hostForm->InvalidateForm();

            NavigationContext enterCtx;
            enterCtx.mode = PresentationMode::ModalOverlay;
            enterCtx.isBackNavigation = false;
            page->OnNavigatedTo(enterCtx);
            break;
        }
        case PresentationMode::NewWindow: {
            auto hostWin = std::make_shared<PageHostForm>(page, options);
            hostWin->SetOwningNavigator(this);
            hostWin->SetCloseWithOwner(options.closeWithOwner);
            hostWin->SetHostClosedCallback([this](PageHostForm* const closedPtr) -> void {
                m_impl->UntrackWindow(closedPtr);
            });
            m_impl->openWindows.push_back(hostWin);
            hostWin->Show();
            break;
        }
        case PresentationMode::ModalWindow: {
            auto hostWin = std::make_shared<PageHostForm>(page, options);
            hostWin->SetOwningNavigator(this);
            hostWin->SetCloseWithOwner(options.closeWithOwner);
            hostWin->SetHostClosedCallback([this](PageHostForm* const closedPtr) -> void {
                m_impl->UntrackWindow(closedPtr);
            });
            m_impl->openWindows.push_back(hostWin);

            std::shared_ptr<Form> ownerPtr;
            try {
                ownerPtr = std::static_pointer_cast<Form>(m_impl->hostForm->shared_from_this());
            } catch (...) {
                // Host form may be stack-allocated in unit tests / 測試環境下宿主視窗可能位於堆疊
                ownerPtr.reset();
            }
            (void)hostWin->ShowDialog(ownerPtr);
            m_impl->UntrackWindow(hostWin.get());
            break;
        }
    }
}

auto Navigator::HandleOverlayRawInput(const pal::RawInputEvent& e) -> bool {
    if (m_impl->overlays.empty()) {
        return false;
    }

    const auto& top = m_impl->overlays.back();
    if (e.type == pal::RawEventType::KeyDown) {
        const auto key = static_cast<input::Key>(e.key.virtualKey);
        if (key == input::Key::Escape) {
            if (top.host->DismissOnEscape()) {
                (void)DismissTopOverlay();
            }
            // Always consume Escape when a ModalOverlay is active / 遮罩作用中時永遠攔截 Escape
            return true;
        }
        core::UIElement* target = input::FocusManager::Get().GetFocusedElement();
        if (!target || !isDescendantOrSelf(target, top.host.get())) {
            target = top.page.get();
        }
        input::KeyEventArgs args(
            input::StandardEvents::KeyDown,
            target,
            e.key.virtualKey,
            e.key.scanCode,
            e.key.isRepeat,
            e.modifiers
        );
        input::EventRoute route(target);
        route.Dispatch(input::StandardEvents::PreviewKeyDown, input::StandardEvents::KeyDown, args);
        return true;
    }

    if (e.type == pal::RawEventType::KeyUp) {
        core::UIElement* target = input::FocusManager::Get().GetFocusedElement();
        if (!target || !isDescendantOrSelf(target, top.host.get())) {
            target = top.page.get();
        }
        input::KeyEventArgs args(
            input::StandardEvents::KeyUp,
            target,
            e.key.virtualKey,
            e.key.scanCode,
            e.key.isRepeat,
            e.modifiers
        );
        input::EventRoute route(target);
        route.Dispatch(input::StandardEvents::PreviewKeyUp, input::StandardEvents::KeyUp, args);
        return true;
    }

    if (e.type == pal::RawEventType::TextInput) {
        core::UIElement* target = input::FocusManager::Get().GetFocusedElement();
        if (!target || !isDescendantOrSelf(target, top.host.get())) {
            return true;
        }
        if (e.text.codepoint >= 0x20U && e.text.codepoint <= 0x7FU) {
            const std::string utf8(1U, static_cast<char>(e.text.codepoint));
            input::TextInputEventArgs args(input::StandardEvents::TextInput, target, e.text.codepoint, utf8);
            input::EventRoute route(target);
            route.DispatchBubble(input::StandardEvents::TextInput, args);
        }
        return true;
    }

    return false;
}

auto Navigator::HandleOwnerClosing(FormClosingEventArgs& e) -> void {
    if (!m_impl->overlays.empty()) {
        const auto& top = m_impl->overlays.back();
        NavigatingFromEventArgs navArgs;
        navArgs.mode = PresentationMode::ModalOverlay;
        navArgs.cancel = false;
        navArgs.isWindowClose = true;
        top.page->OnNavigatingFrom(navArgs);
        if (navArgs.cancel) {
            e.Cancel = true;
            return;
        }
    }
    if (!m_impl->backStack.empty()) {
        const auto& top = m_impl->backStack.back();
        NavigatingFromEventArgs navArgs;
        navArgs.mode = top.mode;
        navArgs.cancel = false;
        navArgs.isWindowClose = true;
        top.page->OnNavigatingFrom(navArgs);
        if (navArgs.cancel) {
            e.Cancel = true;
            return;
        }
    }
}

auto Navigator::HandleOwnerClosed() -> void {
    if (m_impl->ownerTearingDown) {
        return;
    }
    m_impl->ownerTearingDown = true;

    // Close dependent child windows marked closeWithOwner / 關閉隨父視窗關閉之相依視窗
    const auto windowsCopy = m_impl->openWindows;
    for (const auto& win : windowsCopy) {
        if (win && win->ShouldCloseWithOwner() && !win->IsDisposed()) {
            win->CloseByOwner();
        }
    }
    m_impl->openWindows.clear();

    // Remove and settle overlays / 卸載並結算所有遮罩浮層
    while (!m_impl->overlays.empty()) {
        Page* const rawPage = m_impl->overlays.back().page.get();
        (void)m_impl->RemoveOverlayByPage(rawPage, true);
    }

    // Tear down and settle back stack pages / 卸載並結算返回堆疊所有頁面
    while (!m_impl->backStack.empty()) {
        const auto top = m_impl->backStack.back();
        m_impl->backStack.pop_back();
        NavigationContext leaveCtx;
        leaveCtx.mode = top.mode;
        leaveCtx.isBackNavigation = true;
        top.page->OnNavigatedFrom(leaveCtx);
        top.page->DetachHost();
        top.page->SettleCancelled();
    }
}

} // namespace app
} // namespace cppui
