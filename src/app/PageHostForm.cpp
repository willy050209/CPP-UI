// filepath: src/app/PageHostForm.cpp
/**
 * @file PageHostForm.cpp
 * @brief Implements PageHostForm wrapping any decoupled Page as a standalone Form window.
 *        實作 PageHostForm 輕量視窗外殼，將解耦之 Page 包裝為獨立視窗並保證生命週期與單次結果結算。
 */

#include "ui/app/PageHostForm.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace cppui {
namespace app {

namespace {

static constexpr std::uint32_t kDefaultHostWidth = 640U;
static constexpr std::uint32_t kDefaultHostHeight = 480U;

} // namespace

struct PageHostForm::Impl final {
    std::shared_ptr<Page> page;
    PresentationMode mode = PresentationMode::NewWindow;
    bool closeWithOwner = true;
    bool navigatedToFired = false;
    bool navigatedFromFired = false;
    bool bypassNavigatingFrom = false;
    std::function<void(PageHostForm*)> onHostClosed{};
};

PageHostForm::PageHostForm(std::shared_ptr<Page> page, const NavigationOptions& options)
    : m_impl(std::make_unique<Impl>()) {
    if (!page) {
        throw std::invalid_argument("PageHostForm: hosted page cannot be nullptr.");
    }
    if (page->IsActive()) {
        throw std::invalid_argument("PageHostForm: hosted page is already active.");
    }

    m_impl->page = std::move(page);
    m_impl->mode = (options.mode == PresentationMode::ModalWindow)
        ? PresentationMode::ModalWindow
        : PresentationMode::NewWindow;
    m_impl->closeWithOwner = options.closeWithOwner;

    // Resolve window title: NavigationOptions override > Page title > default
    // 決定視窗標題：NavigationOptions 覆寫 > Page 標題 > 預設
    if (!options.windowTitle.empty()) {
        SetTitle(options.windowTitle);
    } else if (!m_impl->page->GetTitle().empty()) {
        SetTitle(m_impl->page->GetTitle());
    } else {
        SetTitle("CPPUI Page");
    }

    // Resolve initial window size: NavigationOptions override > Page preferred > 640x480
    // 決定視窗尺寸：NavigationOptions 覆寫 > Page 偏好尺寸 > 640x480
    const core::Size pref = m_impl->page->GetPreferredSize();
    const float w = (options.windowSize.width > 0.0f) ? options.windowSize.width
                  : (pref.width > 0.0f) ? pref.width
                  : static_cast<float>(kDefaultHostWidth);
    const float h = (options.windowSize.height > 0.0f) ? options.windowSize.height
                  : (pref.height > 0.0f) ? pref.height
                  : static_cast<float>(kDefaultHostHeight);
    SetFormSize(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h));
    SetStartPosition(options.startPosition);

    m_impl->page->AttachHost(
        nullptr,
        this,
        [this](const bool completed) -> void {
            SetDialogResult(completed ? DialogResult::OK : DialogResult::Cancel);
            m_impl->bypassNavigatingFrom = true;
            Close();
        }
    );

    SetContent(m_impl->page);
}

PageHostForm::~PageHostForm() {
    if (m_impl && m_impl->page) {
        if (!m_impl->navigatedFromFired && m_impl->navigatedToFired) {
            m_impl->navigatedFromFired = true;
            NavigationContext ctx;
            ctx.mode = m_impl->mode;
            ctx.isBackNavigation = true;
            m_impl->page->OnNavigatedFrom(ctx);
        }
        m_impl->page->DetachHost();
        m_impl->page->SettleCancelled();
    }
}

auto PageHostForm::GetHostedPage() const noexcept -> std::shared_ptr<Page> {
    return m_impl->page;
}

auto PageHostForm::Show() -> void {
    Form::Show();
    if (!m_impl->navigatedToFired && m_impl->page) {
        m_impl->navigatedToFired = true;
        NavigationContext ctx;
        ctx.mode = m_impl->mode;
        ctx.isBackNavigation = false;
        m_impl->page->OnNavigatedTo(ctx);
    }
}

auto PageHostForm::ShowDialog(std::shared_ptr<Form> owner) -> DialogResult {
    m_impl->mode = PresentationMode::ModalWindow;
    if (!m_impl->navigatedToFired && m_impl->page) {
        m_impl->navigatedToFired = true;
        NavigationContext ctx;
        ctx.mode = PresentationMode::ModalWindow;
        ctx.isBackNavigation = false;
        m_impl->page->OnNavigatedTo(ctx);
    }
    // If page synchronously completed/cancelled during OnNavigatedTo, avoid entering modal loop
    // 若頁面於 OnNavigatedTo 期間已完成或取消結算，避免進入阻塞訊息迴圈
    if (IsDisposed() || GetDialogResult() != DialogResult::None) {
        if (!IsDisposed()) {
            m_impl->bypassNavigatingFrom = true;
            Close();
        }
        return GetDialogResult();
    }
    return Form::ShowDialog(std::move(owner));
}

auto PageHostForm::OnFormClosing(FormClosingEventArgs& e) -> void {
    if (!m_impl->bypassNavigatingFrom && m_impl->page && !m_impl->page->IsDismissInProgress()) {
        NavigatingFromEventArgs navArgs;
        navArgs.mode = m_impl->mode;
        navArgs.cancel = false;
        navArgs.isWindowClose = true;
        m_impl->page->OnNavigatingFrom(navArgs);
        if (navArgs.cancel) {
            e.Cancel = true;
            return;
        }
    }
    Form::OnFormClosing(e);
}

auto PageHostForm::OnFormClosed(FormClosedEventArgs& e) -> void {
    if (m_impl->page) {
        if (!m_impl->navigatedFromFired) {
            m_impl->navigatedFromFired = true;
            NavigationContext ctx;
            ctx.mode = m_impl->mode;
            ctx.isBackNavigation = true;
            m_impl->page->OnNavigatedFrom(ctx);
        }
        m_impl->page->DetachHost();
        // Guarantee single-shot cancellation if closed via window X button without Complete()
        // 確保使用者點擊右上角 X 關窗時亦觸發一次 nullopt/false 結算
        m_impl->page->SettleCancelled();
    }

    auto cb = m_impl->onHostClosed;
    m_impl->onHostClosed = nullptr;
    if (cb) {
        cb(this);
    }

    Form::OnFormClosed(e);
}

auto PageHostForm::SetOwningNavigator(Navigator* const navigator) -> void {
    if (m_impl->page) {
        m_impl->page->AttachHost(
            navigator,
            this,
            [this](const bool completed) -> void {
                SetDialogResult(completed ? DialogResult::OK : DialogResult::Cancel);
                m_impl->bypassNavigatingFrom = true;
                Close();
            }
        );
    }
}

auto PageHostForm::SetCloseWithOwner(const bool closeWithOwner) noexcept -> void {
    m_impl->closeWithOwner = closeWithOwner;
}

auto PageHostForm::ShouldCloseWithOwner() const noexcept -> bool {
    return m_impl->closeWithOwner;
}

auto PageHostForm::SetHostClosedCallback(std::function<void(PageHostForm*)> callback) -> void {
    m_impl->onHostClosed = std::move(callback);
}

auto PageHostForm::CloseByOwner() -> void {
    if (IsDisposed()) {
        return;
    }
    m_impl->bypassNavigatingFrom = true;
    SetDialogResult(DialogResult::Cancel);
    Close();
}

} // namespace app
} // namespace cppui
