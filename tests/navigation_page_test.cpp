// filepath: tests/navigation_page_test.cpp
/**
 * @file navigation_page_test.cpp
 * @brief Comprehensive unit and window-host tests for decoupled Page, TypedPage<TResult>,
 *        TypedPage<void>, PageHostForm, Navigator, and all 5 PresentationModes.
 *        解耦 Page、強型別 TypedPage、PageHostForm、Navigator 與五種呈現模式完整測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/CppUI.hpp"
#include "ui/app/Navigator.hpp"
#include "ui/app/Page.hpp"
#include "ui/app/PageHostForm.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace {

using cppui::app::Form;
using cppui::app::FormClosingEventArgs;
using cppui::app::NavigatingFromEventArgs;
using cppui::app::NavigationContext;
using cppui::app::NavigationOptions;
using cppui::app::Navigator;
using cppui::app::Page;
using cppui::app::PageHostForm;
using cppui::app::PresentationMode;
using cppui::app::TypedPage;

/// <summary>
/// Helper asserting a callable throws the specified exception type.
/// 驗證可呼叫物件擲出預期例外之輔助函式。
/// </summary>
template <typename Ex>
auto ExpectThrows(const std::function<void()>& fn) -> void {
    bool caught = false;
    try {
        fn();
    } catch (const Ex&) {
        caught = true;
    }
    assert(caught);
}

/// <summary>
/// Test custom value result struct verifying arbitrary TResult support.
/// 驗證任意自訂值型別返回值支援之結構。
/// </summary>
struct UserChoice final {
    std::int32_t id = 0;
    std::string label;
};

/// <summary>
/// Reusable typed page recording lifecycle callbacks and optional blocking/auto-complete hooks.
/// 可重用之強型別測試頁面，記錄生命週期並支援攔截離開或自動完成。
/// </summary>
template <typename TResult>
class TestTypedPage final : public TypedPage<TResult> {
public:
    explicit TestTypedPage(const compat::string_view title = "TypedPage") {
        this->SetTitle(title);
        this->SetPreferredSize(320.0f, 200.0f);
    }

    auto OnNavigatedTo(const NavigationContext& ctx) -> void override {
        ++navigatedToCount;
        lastMode = ctx.mode;
        lastWasBack = ctx.isBackNavigation;
        if (onNavigatedToAction) {
            onNavigatedToAction(*this, ctx);
        }
    }

    auto OnNavigatingFrom(NavigatingFromEventArgs& e) -> void override {
        ++navigatingFromCount;
        lastWindowClose = e.isWindowClose;
        if (blockNavigatingFrom) {
            e.cancel = true;
        }
    }

    auto OnNavigatedFrom(const NavigationContext& ctx) -> void override {
        ++navigatedFromCount;
        lastLeaveMode = ctx.mode;
        (void)ctx;
    }

    std::size_t navigatedToCount = 0U;
    std::size_t navigatingFromCount = 0U;
    std::size_t navigatedFromCount = 0U;
    PresentationMode lastMode = PresentationMode::Push;
    PresentationMode lastLeaveMode = PresentationMode::Push;
    bool lastWasBack = false;
    bool lastWindowClose = false;
    bool blockNavigatingFrom = false;
    std::function<void(TestTypedPage<TResult>&, const NavigationContext&)> onNavigatedToAction{};
};

/// <summary>
/// Reusable void page recording lifecycle callbacks.
/// 記錄生命週期回呼之無返回值測試頁面。
/// </summary>
class TestVoidPage final : public TypedPage<void> {
public:
    explicit TestVoidPage(const compat::string_view title = "VoidPage") {
        SetTitle(title);
        SetPreferredSize(280.0f, 180.0f);
    }

    auto OnNavigatedTo(const NavigationContext& ctx) -> void override {
        ++navigatedToCount;
        if (autoAction) {
            autoAction(*this, ctx);
        }
    }

    auto OnNavigatingFrom(NavigatingFromEventArgs& e) -> void override {
        ++navigatingFromCount;
        if (blockNavigatingFrom) {
            e.cancel = true;
        }
    }

    auto OnNavigatedFrom(const NavigationContext&) -> void override {
        ++navigatedFromCount;
    }

    std::size_t navigatedToCount = 0U;
    std::size_t navigatingFromCount = 0U;
    std::size_t navigatedFromCount = 0U;
    bool blockNavigatingFrom = false;
    std::function<void(TestVoidPage&, const NavigationContext&)> autoAction{};
};

/// <summary>
/// Tests fail-fast null/duplicate-active argument guards across Navigator, Form, and PageHostForm.
/// 測試 Navigator、Form 與 PageHostForm 對空指標與重複啟用頁面之快速失敗防護。
/// </summary>
static auto TestFailFastGuards() -> void {
    ExpectThrows<std::invalid_argument>([]() -> void {
        const Navigator bad(nullptr);
        (void)bad;
    });

    ExpectThrows<std::invalid_argument>([]() -> void {
        const PageHostForm bad(nullptr);
        (void)bad;
    });

    auto host = std::make_shared<Form>();
    assert(!host->HasNavigator());
    auto& nav = host->GetNavigator();
    assert(host->HasNavigator());
    assert(nav.GetHostForm() == host.get());
    assert(nav.GetCurrentPage() == nullptr);
    assert(nav.GetBackStackDepth() == 0U);
    assert(!nav.CanGoBack());
    assert(!nav.GoBack());
    assert(!nav.DismissTopOverlay());

    ExpectThrows<std::invalid_argument>([&]() -> void {
        nav.SetRootPage(nullptr);
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        nav.Navigate<std::string>(std::shared_ptr<TypedPage<std::string>>{});
    });
    ExpectThrows<std::invalid_argument>([&]() -> void {
        nav.Navigate(std::shared_ptr<Page>{});
    });

    auto root = std::make_shared<TestVoidPage>("Root");
    host->SetRootPage(root);
    assert(root->IsActive());
    assert(root->GetNavigator() == &nav);
    assert(root->GetHostForm() == host.get());

    // Duplicate active page must throw across all entry points
    ExpectThrows<std::invalid_argument>([&]() -> void { nav.SetRootPage(root); });
    ExpectThrows<std::invalid_argument>([&]() -> void { nav.Navigate(root); });
    ExpectThrows<std::invalid_argument>([&]() -> void { const PageHostForm bad(root); (void)bad; });

    // Base Page property checks
    root->SetPreferredSize(cppui::core::Size(-10.0f, 120.0f));
    assert(root->GetPreferredSize().width == 0.0f && root->GetPreferredSize().height == 120.0f);
    assert(root->GetTitle() == "Root");

    // Plain base Page defaults
    Page plain;
    NavigationContext ctx{};
    NavigatingFromEventArgs args{};
    plain.OnNavigatedTo(ctx);
    plain.OnNavigatingFrom(args);
    plain.OnNavigatedFrom(ctx);
    assert(!plain.HasPendingResult());
    plain.RequestClose();

    host->Close();
    compat::println("[PASS] TestFailFastGuards");
}

/// <summary>
/// Tests Push and Replace back-stack semantics, OnNavigatingFrom cancellation, and single-shot results.
/// 測試 Push / Replace 返回堆疊、OnNavigatingFrom 攔截與單次結果結算保證。
/// </summary>
static auto TestPushReplaceAndBackStack() -> void {
    auto host = std::make_shared<Form>();
    auto root = std::make_shared<TestVoidPage>("Home");
    host->SetRootPage(root);
    auto& nav = host->GetNavigator();

    // 1. Push typed page and complete normally -> double Complete() fires callback only once
    auto p1 = std::make_shared<TestTypedPage<UserChoice>>("Picker");
    std::size_t p1Calls = 0U;
    compat::optional<UserChoice> p1Result;
    NavigationOptions pushOpts;
    pushOpts.mode = PresentationMode::Push;
    nav.Navigate<UserChoice>(p1, pushOpts, [&](compat::optional<UserChoice> r) -> void {
        ++p1Calls;
        p1Result = std::move(r);
    });
    assert(nav.GetBackStackDepth() == 2U);
    assert(nav.CanGoBack());
    assert(nav.GetCurrentPage() == p1);
    assert(p1->HasPendingResult());
    assert(root->navigatedFromCount == 1U);

    // Calling Complete twice must fire only once
    p1->Complete(UserChoice{ 42, "Admin" });
    p1->Complete(UserChoice{ 99, "Duplicate" });
    p1->Cancel();
    assert(p1Calls == 1U);
    assert(p1Result.has_value() && p1Result->id == 42 && p1Result->label == "Admin");
    assert(!p1->HasPendingResult());
    assert(nav.GetBackStackDepth() == 1U);
    assert(nav.GetCurrentPage() == root);
    assert(root->navigatedToCount == 2U);

    // 2. Push and cancel via GoBack with OnNavigatingFrom guard blocking first attempt
    auto p2 = std::make_shared<TestTypedPage<std::int32_t>>("Editor");
    std::size_t p2Calls = 0U;
    bool p2WasNullopt = false;
    p2->blockNavigatingFrom = true;
    nav.Navigate<std::int32_t>(p2, pushOpts, [&](compat::optional<std::int32_t> r) -> void {
        ++p2Calls;
        p2WasNullopt = !r.has_value();
    });
    assert(!nav.GoBack()); // blocked by OnNavigatingFrom
    assert(nav.GetBackStackDepth() == 2U);
    assert(p2Calls == 0U);

    // Also verify p2->Cancel() is blocked by OnNavigatingFrom
    // Note: Cancel() calls SettleCancelled() before dismissing; test fresh page for GoBack success
    auto p3 = std::make_shared<TestTypedPage<std::string>>("Sub");
    std::size_t p3Calls = 0U;
    compat::optional<std::string> p3Res = "sentinel";
    nav.Navigate<std::string>(p3, pushOpts, [&](compat::optional<std::string> r) -> void {
        ++p3Calls;
        p3Res = std::move(r);
    });
    assert(nav.GetBackStackDepth() == 3U);
    assert(nav.GoBack());
    assert(p3Calls == 1U && !p3Res.has_value());
    assert(nav.GetBackStackDepth() == 2U);

    // 3. Replace unsettled p2 -> automatically settles p2 with nullopt once, depth unchanged
    auto p4 = std::make_shared<TestVoidPage>("Replaced");
    std::size_t p4Calls = 0U;
    bool p4Completed = false;
    NavigationOptions replaceOpts;
    replaceOpts.mode = PresentationMode::Replace;
    nav.Navigate(std::static_pointer_cast<Page>(p4), replaceOpts, [&](const bool ok) -> void {
        ++p4Calls;
        p4Completed = ok;
    });
    assert(p2Calls == 1U && p2WasNullopt);
    assert(nav.GetBackStackDepth() == 2U);
    assert(nav.GetCurrentPage() == p4);

    p4->Complete();
    p4->Complete();
    assert(p4Calls == 1U && p4Completed);
    assert(nav.GetBackStackDepth() == 1U);

    // 4. Zero-argument void callback overload + SetRootPage replacing unsettled stack
    auto p5 = std::make_shared<TestVoidPage>("ZeroArg");
    std::size_t zeroArgCalls = 0U;
    nav.Navigate(std::static_pointer_cast<Page>(p5), pushOpts, [&]() -> void {
        ++zeroArgCalls;
    });
    auto newRoot = std::make_shared<TestVoidPage>("NewRoot");
    nav.SetRootPage(newRoot);
    assert(zeroArgCalls == 1U);
    assert(nav.GetBackStackDepth() == 1U && nav.GetCurrentPage() == newRoot);

    // 5. LifetimeToken expiration prevents callback UAF
    auto deadToken = cppui::core::LifetimeToken::Create();
    deadToken.Invalidate();
    std::size_t deadCalls = 0U;
    auto p6 = std::make_shared<TestTypedPage<std::int32_t>>("TokenGuard");
    nav.Navigate<std::int32_t>(p6, pushOpts, deadToken, [&](compat::optional<std::int32_t>) -> void {
        ++deadCalls;
    });
    p6->Complete(7);
    assert(deadCalls == 0U);

    host->Close();
    compat::println("[PASS] TestPushReplaceAndBackStack");
}

/// <summary>
/// Tests ModalOverlay presentation, input blocking, Escape/backdrop dismissal, and focus restoration.
/// 測試 ModalOverlay 遮罩浮層、指標與鍵盤攔截、Escape/背景點擊關閉及焦點還原。
/// </summary>
static auto TestModalOverlayBlockingAndDismissal() -> void {
    auto host = std::make_shared<Form>();
    host->SetFormSize(600U, 400U);

    auto basePage = std::make_shared<TestVoidPage>("Base");
    auto baseBtn = std::make_shared<cppui::controls::Button>("BaseBtn");
    baseBtn->SetWidth(120.0f);
    baseBtn->SetHeight(40.0f);
    basePage->SetContent(baseBtn);
    host->SetRootPage(basePage);

    cppui::input::FocusManager::Get().SetFocus(baseBtn.get());
    auto& nav = host->GetNavigator();

    // 1. Escape blocked when dismissOnEscape=false, still consumes event
    NavigationOptions opts;
    opts.mode = PresentationMode::ModalOverlay;
    opts.dismissOnEscape = false;
    opts.dismissOnBackdropClick = true;

    auto ov1 = std::make_shared<TestTypedPage<std::string>>("Overlay1");
    std::size_t ov1Calls = 0U;
    compat::optional<std::string> ov1Res = "unset";
    nav.Navigate<std::string>(ov1, opts, [&](compat::optional<std::string> r) -> void {
        ++ov1Calls;
        ov1Res = std::move(r);
    });
    assert(nav.HasActiveOverlay() && nav.GetOverlayCount() == 1U);
    assert(host->GetOverlayLayer()->GetFloatingElementCount() == 1U);

    // Measure, arrange & render overlay for coverage of ModalOverlayHost layout/render/HitTest
    host->GetOverlayLayer()->Measure(cppui::core::Size(600.0f, 400.0f));
    host->GetOverlayLayer()->Arrange(cppui::core::Rect(0.0f, 0.0f, 600.0f, 400.0f));
    cppui::rendering::DisplayList dl;
    dl.BeginRecord();
    cppui::rendering::DrawingContext dc(dl);
    host->GetOverlayLayer()->Render(dc);
    dl.EndRecord();
    assert(dl.GetOpCount() > 0U);

    // HitTest on backdrop returns non-null overlay host (blocks base button!)
    auto* const backdropHit = host->GetOverlayLayer()->HitTest(cppui::core::Point(5.0f, 5.0f));
    assert(backdropHit != nullptr && backdropHit != baseBtn.get());

    // Escape is consumed without closing
    cppui::pal::RawInputEvent escEvt{};
    escEvt.type = cppui::pal::RawEventType::KeyDown;
    escEvt.key.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::Escape);
    assert(nav.HandleOverlayRawInput(escEvt));
    assert(nav.GetOverlayCount() == 1U && ov1Calls == 0U);

    // KeyDown / KeyUp / TextInput intercepted (never leaked to base)
    cppui::pal::RawInputEvent keyEvt{};
    keyEvt.type = cppui::pal::RawEventType::KeyDown;
    keyEvt.key.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::A);
    assert(nav.HandleOverlayRawInput(keyEvt));
    keyEvt.type = cppui::pal::RawEventType::KeyUp;
    assert(nav.HandleOverlayRawInput(keyEvt));
    cppui::pal::RawInputEvent txtEvt{};
    txtEvt.type = cppui::pal::RawEventType::TextInput;
    txtEvt.text.codepoint = 'A';
    assert(nav.HandleOverlayRawInput(txtEvt));
    cppui::pal::RawInputEvent mouseEvt{};
    mouseEvt.type = cppui::pal::RawEventType::MouseMove;
    assert(!nav.HandleOverlayRawInput(mouseEvt));

    // Backdrop click dismisses ov1 with nullopt
    auto* const backdropUi = dynamic_cast<cppui::core::UIElement*>(backdropHit);
    assert(backdropUi != nullptr);
    cppui::input::PointerEventArgs pressArgs(
        cppui::input::StandardEvents::PointerPressed,
        backdropUi,
        cppui::core::Point(5.0f, 5.0f),
        cppui::pal::RawMouseButton::Left,
        cppui::pal::KeyModifiers::None
    );
    backdropUi->RaiseEvent(pressArgs);
    assert(pressArgs.IsHandled());
    assert(ov1Calls == 1U && !ov1Res.has_value());
    assert(nav.GetOverlayCount() == 0U);

    // 2. Escape enabled closes overlay and restores focus; OnNavigatingFrom can block dismissal
    NavigationOptions escOpts;
    escOpts.mode = PresentationMode::ModalOverlay;
    escOpts.dismissOnEscape = true;
    auto ov2 = std::make_shared<TestVoidPage>("Overlay2");
    ov2->blockNavigatingFrom = true;
    std::size_t ov2Calls = 0U;
    bool ov2Ok = true;
    nav.Navigate(std::static_pointer_cast<Page>(ov2), escOpts, [&](const bool ok) -> void {
        ++ov2Calls;
        ov2Ok = ok;
    });
    assert(nav.HandleOverlayRawInput(escEvt)); // blocked
    assert(nav.GetOverlayCount() == 1U);
    ov2->blockNavigatingFrom = false;
    assert(nav.HandleOverlayRawInput(escEvt)); // dismissed
    assert(nav.GetOverlayCount() == 0U && ov2Calls == 1U && !ov2Ok);
    assert(!nav.HandleOverlayRawInput(escEvt)); // no overlay left

    // 3. Complete() on ModalOverlay returns value once
    auto ov3 = std::make_shared<TestTypedPage<std::int32_t>>("Overlay3");
    std::int32_t ov3Val = -1;
    nav.Navigate<std::int32_t>(ov3, escOpts, [&](compat::optional<std::int32_t> r) -> void {
        ov3Val = r.value_or(-99);
    });
    ov3->Complete(123);
    assert(ov3Val == 123 && nav.GetOverlayCount() == 0U);

    // 4. Zero-arg overload on ModalOverlay with owner close
    auto ov4 = std::make_shared<TestVoidPage>("Overlay4");
    std::size_t ov4Calls = 0U;
    nav.Navigate(std::static_pointer_cast<Page>(ov4), escOpts, cppui::core::LifetimeToken::Create(), [&]() -> void {
        ++ov4Calls;
    });
    // Exercise focus inside overlay + KeyDown/KeyUp/TextInput + HitTest inside/outside/invisible
    auto ovBtn = std::make_shared<cppui::controls::Button>("OvBtn");
    ovBtn->SetWidth(100.0f);
    ovBtn->SetHeight(36.0f);
    ov4->SetContent(ovBtn);
    host->GetOverlayLayer()->Measure(cppui::core::Size(600.0f, 400.0f));
    host->GetOverlayLayer()->Arrange(cppui::core::Rect(0.0f, 0.0f, 600.0f, 400.0f));
    cppui::input::FocusManager::Get().SetFocus(ovBtn.get());
    assert(nav.HandleOverlayRawInput(keyEvt));
    assert(nav.HandleOverlayRawInput(txtEvt));
    auto* const insideHit = host->GetOverlayLayer()->HitTest(cppui::core::Point(300.0f, 200.0f));
    assert(insideHit != nullptr);
    auto* const outsideHit = host->GetOverlayLayer()->HitTest(cppui::core::Point(999.0f, 999.0f));
    assert(outsideHit == nullptr);
    // Cancel on Push stack (blocked + unblocked + root cancel clears content)
    auto stackP = std::make_shared<TestVoidPage>("StackCancel");
    stackP->blockNavigatingFrom = true;
    nav.Navigate(stackP, NavigationOptions{ PresentationMode::Push });
    stackP->Cancel();
    assert(nav.GetCurrentPage() == stackP);
    stackP->blockNavigatingFrom = false;
    stackP->Cancel();
    assert(nav.GetCurrentPage() == basePage);

    host->Close();
    assert(ov4Calls == 1U);

    // Popping last page via Cancel() clears host Form content
    Form stackHost;
    auto soloRoot = std::make_shared<TestVoidPage>("Solo");
    stackHost.SetRootPage(soloRoot);
    soloRoot->Cancel();
    assert(stackHost.GetNavigator().GetBackStackDepth() == 0U);

    compat::println("[PASS] TestModalOverlayBlockingAndDismissal");
}

/// <summary>
/// Tests NewWindow and ModalWindow modes via PageHostForm, window X close, owner closing, and ShowModal.
/// 測試 NewWindow / ModalWindow、右上角 X 關窗、父視窗關閉連動與同步 ShowModal 便利方法。
/// </summary>
static auto TestNewWindowAndModalWindow() -> void {
    auto owner = std::make_shared<Form>();
    owner->SetFormSize(400U, 300U);
    auto& nav = owner->GetNavigator();

    // 1. NewWindow closed via window X button (Form::Close) -> delivers nullopt once
    auto w1 = std::make_shared<TestTypedPage<std::string>>("Win1");
    std::size_t w1Calls = 0U;
    compat::optional<std::string> w1Res = "unset";
    NavigationOptions winOpts;
    winOpts.mode = PresentationMode::NewWindow;
    winOpts.windowTitle = "Custom Win Title";
    winOpts.windowSize = cppui::core::Size(360.0f, 240.0f);
    winOpts.closeWithOwner = true;
    nav.Navigate<std::string>(w1, winOpts, [&](compat::optional<std::string> r) -> void {
        ++w1Calls;
        w1Res = std::move(r);
    });
    assert(nav.GetOpenWindowCount() == 1U);
    assert(w1->GetHostForm() != nullptr);
    assert(w1->GetHostForm()->GetTitle() == "Custom Win Title");
    assert(w1->navigatedToCount == 1U);

    // Block window close once via OnNavigatingFrom -> must NOT settle!
    w1->blockNavigatingFrom = true;
    w1->GetHostForm()->Close();
    assert(!w1->GetHostForm()->IsDisposed());
    assert(w1Calls == 0U && w1->lastWindowClose);

    // Unblock and close via X -> settles nullopt once
    w1->blockNavigatingFrom = false;
    w1->GetHostForm()->Close();
    assert(w1Calls == 1U && !w1Res.has_value());
    assert(nav.GetOpenWindowCount() == 0U);

    // 2. NewWindow with Complete() closes window cleanly and ignores OnNavigatingFrom
    auto w2 = std::make_shared<TestTypedPage<std::int32_t>>("Win2");
    w2->blockNavigatingFrom = true;
    std::int32_t w2Val = 0;
    std::size_t w2Calls = 0U;
    nav.Navigate<std::int32_t>(w2, winOpts, [&](compat::optional<std::int32_t> r) -> void {
        ++w2Calls;
        w2Val = r.value_or(-1);
    });
    w2->Complete(777);
    assert(w2Calls == 1U && w2Val == 777);
    assert(nav.GetOpenWindowCount() == 0U);

    // 3. Synchronous ShowModal<TResult> completing inside OnNavigatedTo (non-blocking)
    auto m1 = std::make_shared<TestTypedPage<std::string>>("ModalStr");
    m1->onNavigatedToAction = [](TestTypedPage<std::string>& p, const NavigationContext& ctx) -> void {
        assert(ctx.mode == PresentationMode::ModalWindow);
        p.Complete("ModalAccepted");
    };
    const auto modalRes = nav.ShowModal<std::string>(m1);
    assert(modalRes.has_value() && *modalRes == "ModalAccepted");
    assert(nav.GetOpenWindowCount() == 0U);

    // 4. Synchronous ShowModal() void cancelling inside OnNavigatedTo
    auto m2 = std::make_shared<TestVoidPage>("ModalVoid");
    m2->autoAction = [](TestVoidPage& p, const NavigationContext&) -> void {
        p.Cancel();
    };
    assert(!nav.ShowModal(m2));

    // 5. Dependent NewWindow automatically closed when owner Form closes
    auto w3 = std::make_shared<TestTypedPage<std::string>>("DependentWin");
    std::size_t w3Calls = 0U;
    compat::optional<std::string> w3Res = "unset";
    nav.Navigate<std::string>(w3, winOpts, [&](compat::optional<std::string> r) -> void {
        ++w3Calls;
        w3Res = std::move(r);
    });
    assert(nav.GetOpenWindowCount() == 1U);

    // Owner closing blocked by overlay -> dependent window stays alive
    auto blockerOverlay = std::make_shared<TestVoidPage>("Blocker");
    blockerOverlay->blockNavigatingFrom = true;
    NavigationOptions ovOpts;
    ovOpts.mode = PresentationMode::ModalOverlay;
    nav.Navigate(blockerOverlay, ovOpts);
    FormClosingEventArgs closeArgs;
    nav.HandleOwnerClosing(closeArgs);
    assert(closeArgs.Cancel);
    assert(w3Calls == 0U && nav.GetOpenWindowCount() == 1U);

    // Unblock and close owner -> dependent window closes and settles nullopt once
    blockerOverlay->blockNavigatingFrom = false;
    owner->Close();
    assert(w3Calls == 1U && !w3Res.has_value());
    assert(nav.GetOpenWindowCount() == 0U);

    // 6. Owner closing blocked by back-stack page
    auto owner2 = std::make_shared<Form>();
    auto root2 = std::make_shared<TestVoidPage>("Root2");
    root2->blockNavigatingFrom = true;
    owner2->SetRootPage(root2);
    owner2->Close();
    assert(!owner2->IsDisposed());
    root2->blockNavigatingFrom = false;
    owner2->Close();
    assert(owner2->IsDisposed());

    // 7. Standalone PageHostForm: default title, Complete() without owning Navigator,
    //    destructor cleanup after Show(), and CloseByOwner() on disposed form.
    {
        auto orphanPage = std::make_shared<TestVoidPage>("");
        PageHostForm hostForm(orphanPage);
        assert(hostForm.GetTitle() == "CPPUI Page");
        assert(hostForm.GetHostedPage() == orphanPage);
        orphanPage->Complete();
        assert(hostForm.IsDisposed());
        hostForm.CloseByOwner(); // idempotent when already disposed
    }
    {
        auto dtorPage = std::make_shared<TestVoidPage>("DtorCleanup");
        {
            PageHostForm hostForm(dtorPage);
            hostForm.Show();
            assert(dtorPage->navigatedToCount == 1U);
        }
        assert(dtorPage->navigatedFromCount == 1U);
    }
    // 8. Stack-allocated host Form calling ShowModal (exercises shared_from_this fallback)
    {
        Form stackOwner;
        auto mStack = std::make_shared<TestVoidPage>("StackModal");
        mStack->autoAction = [](TestVoidPage& p, const NavigationContext&) -> void {
            p.Complete();
        };
        assert(stackOwner.GetNavigator().ShowModal(mStack));
    }

    compat::println("[PASS] TestNewWindowAndModalWindow");
}

/// <summary>
/// Exercises remaining branch coverage in ModalOverlayHost, Navigator, and PageHostForm.
/// 補齊 ModalOverlayHost、Navigator 與 PageHostForm 剩餘分支覆蓋率。
/// </summary>
static auto TestNavigatorAndPageHostBranchCoverage() -> void {
    // 1. Replace on empty back stack + HandleOwnerClosed idempotency + non-owned child window
    {
        auto owner = std::make_shared<Form>();
        owner->SetFormSize(500U, 400U);
        auto& nav = owner->GetNavigator();

        auto pFirst = std::make_shared<TestVoidPage>("ReplaceEmpty");
        NavigationOptions replaceOpts;
        replaceOpts.mode = PresentationMode::Replace;
        nav.Navigate(pFirst, replaceOpts);
        assert(nav.GetBackStackDepth() == 1U && nav.GetCurrentPage() == pFirst);

        auto freeWin = std::make_shared<TestVoidPage>("FreeWin");
        NavigationOptions freeOpts;
        freeOpts.mode = PresentationMode::NewWindow;
        freeOpts.closeWithOwner = false;
        nav.Navigate(freeWin, freeOpts);
        assert(nav.GetOpenWindowCount() == 1U);

        owner->Close();
        // Calling HandleOwnerClosed again hits ownerTearingDown early return
        nav.HandleOwnerClosed();
        assert(freeWin->GetHostForm() != nullptr && !freeWin->GetHostForm()->IsDisposed());
        freeWin->GetHostForm()->Close();
    }

    // 2. ModalOverlayHost edge cases: empty preferred size, oversized preferred size,
    //    Collapsed visibility HitTest, non-printable/non-ASCII TextInput, destroyed saved focus token,
    //    and OnPointerPressedCore with dismissOnBackdropClick=false / source != host.
    {
        auto host = std::make_shared<Form>();
        host->SetFormSize(200U, 150U);
        auto base = std::make_shared<TestVoidPage>("Base");
        host->SetRootPage(base);

        // Give saved focus a short-lived button that is destroyed before overlay closes
        {
            auto ephemeral = std::make_shared<cppui::controls::Button>("Ephemeral");
            cppui::input::FocusManager::Get().SetFocus(ephemeral.get());
        }

        auto ovNoDismiss = std::make_shared<TestVoidPage>("NoDismiss");
        ovNoDismiss->SetPreferredSize(0.0f, 0.0f); // hits default 420x300 clamped to 200x150
        NavigationOptions ovOpts;
        ovOpts.mode = PresentationMode::ModalOverlay;
        ovOpts.dismissOnBackdropClick = false;
        ovOpts.dismissOnEscape = true;
        host->GetNavigator().Navigate(ovNoDismiss, ovOpts);

        auto* const layer = host->GetOverlayLayer();
        layer->Measure(cppui::core::Size(200.0f, 150.0f));
        layer->Arrange(cppui::core::Rect(0.0f, 0.0f, 200.0f, 150.0f));

        // Backdrop click with dismissOnBackdropClick=false does not close
        auto* const hitHost = layer->HitTest(cppui::core::Point(2.0f, 2.0f));
        auto* const hitUi = dynamic_cast<cppui::core::UIElement*>(hitHost);
        assert(hitUi != nullptr);
        cppui::input::PointerEventArgs pressArgs(
            cppui::input::StandardEvents::PointerPressed,
            hitUi,
            cppui::core::Point(2.0f, 2.0f),
            cppui::pal::RawMouseButton::Left,
            cppui::pal::KeyModifiers::None
        );
        hitUi->RaiseEvent(pressArgs);
        assert(host->GetNavigator().GetOverlayCount() == 1U);

        // Empty-bounds OnRender on collapsed/zero-size host + Collapsed HitTest returns nullptr
        hitUi->SetVisibility(cppui::layout::Visibility::Collapsed);
        assert(hitUi->HitTest(cppui::core::Point(2.0f, 2.0f)) == nullptr);
        hitUi->SetVisibility(cppui::layout::Visibility::Visible);
        hitUi->Arrange(cppui::core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        cppui::rendering::DisplayList dl;
        dl.BeginRecord();
        cppui::rendering::DrawingContext dc(dl);
        hitUi->Render(dc);
        dl.EndRecord();

        // Non-printable & non-ASCII TextInput while focus is inside overlay
        auto ovChild = std::make_shared<cppui::controls::Button>("OvChild");
        ovNoDismiss->SetContent(ovChild);
        cppui::input::FocusManager::Get().SetFocus(ovChild.get());

        cppui::pal::RawInputEvent ctrlTxt{};
        ctrlTxt.type = cppui::pal::RawEventType::TextInput;
        ctrlTxt.text.codepoint = 0x0AU;
        assert(host->GetNavigator().HandleOverlayRawInput(ctrlTxt));
        ctrlTxt.text.codepoint = 0x100U;
        assert(host->GetNavigator().HandleOverlayRawInput(ctrlTxt));

        // KeyUp with focus inside overlay
        cppui::pal::RawInputEvent keyUp{};
        keyUp.type = cppui::pal::RawEventType::KeyUp;
        keyUp.key.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::B);
        assert(host->GetNavigator().HandleOverlayRawInput(keyUp));

        assert(host->GetNavigator().DismissTopOverlay());
        host->Close();
    }

    // 3. PageHostForm default size (0,0 preferred -> 640x480) & ShowDialog when already disposed in OnNavigatedTo
    {
        auto pDefault = std::make_shared<TestVoidPage>("");
        pDefault->SetPreferredSize(0.0f, 0.0f);
        PageHostForm hostDefault(pDefault);
        assert(hostDefault.GetTitle() == "CPPUI Page");
        assert(hostDefault.GetFormSize().width == 640.0f && hostDefault.GetFormSize().height == 480.0f);
        hostDefault.Close();

        auto pSelfClose = std::make_shared<TestVoidPage>("SelfClose");
        auto hostSelfClose = std::make_shared<PageHostForm>(pSelfClose);
        PageHostForm* const rawSelfClose = hostSelfClose.get();
        pSelfClose->autoAction = [rawSelfClose](TestVoidPage&, const NavigationContext&) -> void {
            rawSelfClose->Close();
        };
        (void)hostSelfClose->ShowDialog(nullptr);
        assert(hostSelfClose->IsDisposed());
    }

    // 4. Form::SetContent / HandleOwnerClosing with no active overlay and no active stack page
    {
        Form bare;
        FormClosingEventArgs closeArgs;
        bare.GetNavigator().HandleOwnerClosing(closeArgs);
        assert(!closeArgs.Cancel);
        bare.Close();
    }

    // 5. Stacked ModalOverlay where BOTTOM overlay completes first,
    //    IsHitTestVisible(false) HitTest, source != host OnPointerPressedCore,
    //    TextInput with focus outside overlay, KeyDown/KeyUp with null focus.
    {
        auto host = std::make_shared<Form>();
        host->SetFormSize(400U, 300U);
        auto base = std::make_shared<TestVoidPage>("StackBase");
        auto baseBtn = std::make_shared<cppui::controls::Button>("OutsideBtn");
        base->SetContent(baseBtn);
        host->SetRootPage(base);

        NavigationOptions ovOpts;
        ovOpts.mode = PresentationMode::ModalOverlay;
        ovOpts.dismissOnBackdropClick = true;
        auto bottomOv = std::make_shared<TestTypedPage<std::int32_t>>("BottomOv");
        auto topOv = std::make_shared<TestVoidPage>("TopOv");
        std::int32_t bottomVal = -1;
        host->GetNavigator().Navigate<std::int32_t>(bottomOv, ovOpts, [&](compat::optional<std::int32_t> r) -> void {
            bottomVal = r.value_or(-9);
        });
        host->GetNavigator().Navigate(topOv, ovOpts);
        assert(host->GetNavigator().GetOverlayCount() == 2U);

        // KeyDown/KeyUp with null focus & TextInput with focus outside overlay
        cppui::input::FocusManager::Get().SetFocus(nullptr);
        cppui::pal::RawInputEvent kd{};
        kd.type = cppui::pal::RawEventType::KeyDown;
        kd.key.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::C);
        assert(host->GetNavigator().HandleOverlayRawInput(kd));
        kd.type = cppui::pal::RawEventType::KeyUp;
        assert(host->GetNavigator().HandleOverlayRawInput(kd));

        cppui::input::FocusManager::Get().SetFocus(baseBtn.get());
        cppui::pal::RawInputEvent txt{};
        txt.type = cppui::pal::RawEventType::TextInput;
        txt.text.codepoint = 'X';
        assert(host->GetNavigator().HandleOverlayRawInput(txt));

        // IsHitTestVisible(false) + source != host in OnPointerPressedCore
        auto* const layer = host->GetOverlayLayer();
        layer->Measure(cppui::core::Size(400.0f, 300.0f));
        layer->Arrange(cppui::core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        auto* const topHitUi = dynamic_cast<cppui::core::UIElement*>(layer->HitTest(cppui::core::Point(2.0f, 2.0f)));
        assert(topHitUi != nullptr);
        topHitUi->SetHitTestVisible(false);
        assert(topHitUi->HitTest(cppui::core::Point(2.0f, 2.0f)) == nullptr);
        topHitUi->SetHitTestVisible(true);

        auto topChild = std::make_shared<cppui::controls::Button>("TopChild");
        topOv->SetContent(topChild);
        layer->Measure(cppui::core::Size(400.0f, 300.0f));
        layer->Arrange(cppui::core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        cppui::input::PointerEventArgs childSrcPress(
            cppui::input::StandardEvents::PointerPressed,
            topChild.get(),
            cppui::core::Point(200.0f, 150.0f),
            cppui::pal::RawMouseButton::Left,
            cppui::pal::KeyModifiers::None
        );
        topChild->RaiseEvent(childSrcPress);
        assert(host->GetNavigator().GetOverlayCount() == 2U);

        // Complete the BOTTOM overlay while topOv is on top (hits std::find_if skip branch)
        bottomOv->Complete(55);
        assert(bottomVal == 55 && host->GetNavigator().GetOverlayCount() == 1U);
        host->Close();
    }

    // 6. PageHostForm ShowDialog when OnNavigatedTo sets DialogResult without calling Close(),
    //    double Show() skipping duplicate OnNavigatedTo, and ModalWindow title fallback to page title.
    {
        auto pSetRes = std::make_shared<TestVoidPage>("PageTitleFallback");
        NavigationOptions mOpts;
        mOpts.mode = PresentationMode::ModalWindow;
        auto hostSetRes = std::make_shared<PageHostForm>(pSetRes, mOpts);
        assert(hostSetRes->GetTitle() == "PageTitleFallback");
        PageHostForm* const rawSetRes = hostSetRes.get();
        pSetRes->autoAction = [rawSetRes](TestVoidPage&, const NavigationContext&) -> void {
            rawSetRes->SetDialogResult(cppui::app::DialogResult::OK);
        };
        assert(hostSetRes->ShowDialog(nullptr) == cppui::app::DialogResult::OK);
        assert(hostSetRes->IsDisposed());

        auto pDoubleShow = std::make_shared<TestVoidPage>("DoubleShow");
        PageHostForm hostDoubleShow(pDoubleShow);
        hostDoubleShow.Show();
        hostDoubleShow.Show();
        assert(pDoubleShow->navigatedToCount == 1U);
        hostDoubleShow.Close();
    }

    // 7. Extra Navigator & UIElement alignment branches:
    //    out-of-bounds HitTest, ArrangeOverride(0,0), ModalOverlay with null focus,
    //    completing non-top stack page, HandleOwnerClosing when backStack top allows close,
    //    and UIElement horizontal/vertical alignment offsets.
    {
        Form host;
        host.SetFormSize(400U, 300U);
        auto pA = std::make_shared<TestTypedPage<std::int32_t>>("NonTopA");
        auto pB = std::make_shared<TestVoidPage>("TopB");
        NavigationOptions pushOpts;
        pushOpts.mode = PresentationMode::Push;
        host.GetNavigator().Navigate<std::int32_t>(pA, pushOpts, [](compat::optional<std::int32_t>) -> void {});
        host.GetNavigator().Navigate(pB, pushOpts);
        assert(host.GetNavigator().GetBackStackDepth() == 2U);

        // Complete pA while pB is on top: stack dismiss guard keeps pB intact
        pA->Complete(42);
        assert(host.GetNavigator().GetBackStackDepth() == 2U);

        // HandleOwnerClosing when backStack top does NOT cancel
        FormClosingEventArgs closeArgs;
        host.GetNavigator().HandleOwnerClosing(closeArgs);
        assert(!closeArgs.Cancel);

        // Open ModalOverlay when focus is null
        cppui::input::FocusManager::Get().SetFocus(nullptr);
        auto ov = std::make_shared<TestVoidPage>("NullFocusOv");
        NavigationOptions ovOpts;
        ovOpts.mode = PresentationMode::ModalOverlay;
        host.GetNavigator().Navigate(ov, ovOpts);
        auto* const layer = host.GetOverlayLayer();
        layer->Measure(cppui::core::Size(400.0f, 300.0f));
        layer->Arrange(cppui::core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        auto* const ovUi = dynamic_cast<cppui::core::UIElement*>(layer->HitTest(cppui::core::Point(2.0f, 2.0f)));
        assert(ovUi != nullptr);
        // Out-of-bounds direct HitTest -> nullptr
        assert(ovUi->HitTest(cppui::core::Point(999.0f, 999.0f)) == nullptr);
        // ArrangeOverride with finalSize = (0, 0)
        ovUi->Arrange(cppui::core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        assert(host.GetNavigator().DismissTopOverlay());
        host.Close();

        // UIElement horizontal & vertical alignment offsets on explicit 40x20 child inside 200x100 slot
        cppui::controls::Button alignBtn("Align");
        alignBtn.SetWidth(40.0f);
        alignBtn.SetHeight(20.0f);
        const cppui::core::Rect slot(0.0f, 0.0f, 200.0f, 100.0f);

        alignBtn.SetHorizontalAlignment(cppui::layout::HorizontalAlignment::Center);
        alignBtn.SetVerticalAlignment(cppui::layout::VerticalAlignment::Center);
        alignBtn.Measure(cppui::core::Size(200.0f, 100.0f));
        alignBtn.Arrange(slot);
        assert(alignBtn.GetRenderBounds().x == 80.0f && alignBtn.GetRenderBounds().y == 40.0f);

        alignBtn.SetHorizontalAlignment(cppui::layout::HorizontalAlignment::Right);
        alignBtn.SetVerticalAlignment(cppui::layout::VerticalAlignment::Bottom);
        alignBtn.Measure(cppui::core::Size(200.0f, 100.0f));
        alignBtn.Arrange(slot);
        assert(alignBtn.GetRenderBounds().x == 160.0f && alignBtn.GetRenderBounds().y == 80.0f);

        alignBtn.SetHorizontalAlignment(cppui::layout::HorizontalAlignment::Left);
        alignBtn.SetVerticalAlignment(cppui::layout::VerticalAlignment::Top);
        alignBtn.Measure(cppui::core::Size(200.0f, 100.0f));
        alignBtn.Arrange(slot);
        assert(alignBtn.GetRenderBounds().x == 0.0f && alignBtn.GetRenderBounds().y == 0.0f);
    }

    // 8. PageHostForm & Form lifecycle, sizing, window state, CaptureToBitmap, and closing branches
    {
        // PageHostForm destructor teardown when Show() was called without Close()
        auto pDtor = std::make_shared<TestVoidPage>("DtorCleanup");
        {
            PageHostForm hostDtor(pDtor);
            hostDtor.Show();
            assert(pDtor->navigatedToCount == 1U);
        }
        assert(pDtor->navigatedFromCount == 1U);

        // Partial windowSize overrides
        auto pPart1 = std::make_shared<TestVoidPage>("Part1");
        pPart1->SetPreferredSize(0.0f, 200.0f);
        NavigationOptions optsPart1;
        optsPart1.windowSize = cppui::core::Size(320.0f, 0.0f);
        PageHostForm hostPart1(pPart1, optsPart1);
        assert(hostPart1.GetFormSize().width == 320.0f && hostPart1.GetFormSize().height == 200.0f);
        hostPart1.Close();

        auto pPart2 = std::make_shared<TestVoidPage>("Part2");
        pPart2->SetPreferredSize(300.0f, 0.0f);
        NavigationOptions optsPart2;
        optsPart2.windowSize = cppui::core::Size(0.0f, 240.0f);
        PageHostForm hostPart2(pPart2, optsPart2);
        assert(hostPart2.GetFormSize().width == 300.0f && hostPart2.GetFormSize().height == 240.0f);
        hostPart2.Close();

        // OnFormClosing cancelled by page->OnNavigatingFrom, SetCloseWithOwner, CloseByOwner x2, callback
        auto pCancel = std::make_shared<TestVoidPage>("CancelClose");
        pCancel->blockNavigatingFrom = true;
        PageHostForm hostCancel(pCancel);
        std::size_t closedCbCount = 0U;
        hostCancel.SetHostClosedCallback([&closedCbCount](PageHostForm*) -> void { ++closedCbCount; });
        hostCancel.SetCloseWithOwner(false);
        assert(!hostCancel.ShouldCloseWithOwner());
        hostCancel.SetCloseWithOwner(true);
        assert(hostCancel.ShouldCloseWithOwner());
        hostCancel.Close();
        assert(!hostCancel.IsDisposed());
        pCancel->blockNavigatingFrom = false;
        hostCancel.CloseByOwner();
        hostCancel.CloseByOwner();
        assert(hostCancel.IsDisposed() && closedCbCount == 1U);

        // Close with null host closed callback
        auto pNoCb = std::make_shared<TestVoidPage>("NoCb");
        PageHostForm hostNoCb(pNoCb);
        hostNoCb.SetHostClosedCallback(nullptr);
        hostNoCb.Close();
        assert(hostNoCb.IsDisposed());

        // Form AutoSize, SizeToContent, SetWidth/SetHeight guards, Hide, null handlers, closing cancel
        Form f;
        f.SetAutoSize(true);
        assert(f.GetAutoSize());
        f.SetAutoSizeMode(cppui::app::AutoSizeMode::GrowOnly);
        f.SetAutoSizeMode(cppui::app::AutoSizeMode::GrowAndShrink);
        f.SetSizeToContent(cppui::app::SizeToContent::Width);
        f.SetSizeToContent(cppui::app::SizeToContent::Height);
        f.SetContent("AutoSizeText");
        (void)f.CaptureToBitmap();
        f.SetAutoSize(false);
        assert(!f.GetAutoSize());
        f.SetWidth(0.0f);
        f.SetWidth(f.GetFormSize().width);
        f.SetHeight(0.0f);
        f.SetHeight(f.GetFormSize().height);
        f.Hide();
        f.AddClosingHandler(nullptr);
        f.AddClosedHandler(nullptr);
        bool cancelOnce = true;
        f.AddClosingHandler([&cancelOnce](Form&, FormClosingEventArgs& args) -> void {
            if (cancelOnce) {
                args.Cancel = true;
                cancelOnce = false;
            }
        });
        f.Close();
        assert(!f.IsDisposed());
        f.Close();
        f.Close();
        f.InvalidateForm();
        assert(f.IsDisposed());

        // Form WindowState transitions before and after Show()
        Form fMax;
        fMax.SetWindowState(cppui::app::WindowState::Maximized);
        fMax.Show();
        fMax.SetWindowState(cppui::app::WindowState::Minimized);
        fMax.SetWindowState(cppui::app::WindowState::Normal);
        fMax.Hide();
        fMax.Close();

        Form fMin;
        fMin.SetWindowState(cppui::app::WindowState::Minimized);
        fMin.Show();
        fMin.SetWindowState(cppui::app::WindowState::Maximized);
        fMin.Close();

        // CaptureToBitmap with zero FormSize fallback
        Form fZero;
        fZero.SetFormSize(0U, 0U);
        const auto zeroBmp = fZero.CaptureToBitmap();
        assert(zeroBmp != nullptr && zeroBmp->GetWidth() > 0U && zeroBmp->GetHeight() > 0U);
        fZero.Close();
    }

    // 9. Wave 6 exact zero-count targets: Navigator, PageHostForm, UIElement, InputManager, Signal
    {
        // Navigator KeyUp outside overlay, TextInput null focus, backdrop dismiss disabled,
        // Collapsed HitTest, empty bounds OnRender, and destroyed savedFocus.
        Form host;
        host.SetFormSize(400U, 300U);
        auto base = std::make_shared<TestVoidPage>("W6Base");
        auto baseBtn = std::make_shared<cppui::controls::Button>("W6BaseBtn");
        base->SetContent(baseBtn);
        host.SetRootPage(base);

        NavigationOptions ovOpts;
        ovOpts.mode = PresentationMode::ModalOverlay;
        ovOpts.dismissOnBackdropClick = false;
        auto ov = std::make_shared<TestVoidPage>("W6Ov");
        host.GetNavigator().Navigate(ov, ovOpts);

        cppui::input::FocusManager::Get().SetFocus(baseBtn.get());
        cppui::pal::RawInputEvent keyUp{};
        keyUp.type = cppui::pal::RawEventType::KeyUp;
        keyUp.key.virtualKey = static_cast<std::uint32_t>(cppui::input::Key::A);
        assert(host.GetNavigator().HandleOverlayRawInput(keyUp));

        cppui::input::FocusManager::Get().SetFocus(nullptr);
        cppui::pal::RawInputEvent txt{};
        txt.type = cppui::pal::RawEventType::TextInput;
        txt.text.codepoint = 'A';
        assert(host.GetNavigator().HandleOverlayRawInput(txt));

        auto* const layer = host.GetOverlayLayer();
        layer->Measure(cppui::core::Size(400.0f, 300.0f));
        layer->Arrange(cppui::core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        auto* const ovUi = dynamic_cast<cppui::core::UIElement*>(layer->HitTest(cppui::core::Point(2.0f, 2.0f)));
        assert(ovUi != nullptr);
        cppui::input::PointerEventArgs selfPress(
            cppui::input::StandardEvents::PointerPressed,
            ovUi,
            cppui::core::Point(2.0f, 2.0f),
            cppui::pal::RawMouseButton::Left,
            cppui::pal::KeyModifiers::None
        );
        ovUi->RaiseEvent(selfPress);
        assert(host.GetNavigator().GetOverlayCount() == 1U);

        ovUi->SetVisibility(cppui::layout::Visibility::Collapsed);
        assert(ovUi->HitTest(cppui::core::Point(2.0f, 2.0f)) == nullptr);
        ovUi->SetVisibility(cppui::layout::Visibility::Visible);
        ovUi->Arrange(cppui::core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
        cppui::rendering::DisplayList emptyDl;
        emptyDl.BeginRecord();
        cppui::rendering::DrawingContext emptyDc(emptyDl);
        ovUi->Render(emptyDc);
        emptyDl.EndRecord();
        assert(host.GetNavigator().DismissTopOverlay());

        auto tmpFocus = std::make_shared<cppui::controls::Button>("TmpFocus");
        cppui::input::FocusManager::Get().SetFocus(tmpFocus.get());
        auto ov2 = std::make_shared<TestVoidPage>("W6Ov2");
        host.GetNavigator().Navigate(ov2, ovOpts);
        tmpFocus.reset();
        assert(host.GetNavigator().DismissTopOverlay());
        host.Close();

        // PageHostForm direct Cancel() sets DialogResult::Cancel
        auto pDirectCancel = std::make_shared<TestVoidPage>("DirectCancel");
        PageHostForm hostDirectCancel(pDirectCancel);
        pDirectCancel->Cancel();
        assert(hostDirectCancel.GetDialogResult() == cppui::app::DialogResult::Cancel);

        // UIElement attached service replace/erase/null, AutoSize explicit dims, redundant focus, non-UI Visual child
        cppui::controls::Button svcBtn("Svc");
        svcBtn.SetAttachedService(0x1111U, nullptr);
        svcBtn.SetAttachedService(0x2222U, std::make_shared<std::int32_t>(1));
        svcBtn.SetAttachedService(0x2222U, std::make_shared<std::int32_t>(2));
        svcBtn.SetAttachedService(0x2222U, nullptr);
        svcBtn.SetAutoSize(true);
        svcBtn.SetWidth(100.0f);
        svcBtn.SetHeight(40.0f);
        svcBtn.Measure(cppui::core::Size(200.0f, 100.0f));
        svcBtn.Arrange(cppui::core::Rect(0.0f, 0.0f, 200.0f, 100.0f));
        cppui::input::FocusManager::Get().SetFocus(&svcBtn);
        cppui::input::FocusManager::Get().SetFocus(&svcBtn);
        cppui::input::FocusManager::Get().SetFocus(nullptr);

        cppui::layout::StackPanel sp;
        sp.AddVisualChild(std::make_shared<cppui::core::Visual>());
        auto hiddenBtn = std::make_shared<cppui::controls::Button>("Hidden");
        hiddenBtn->SetVisible(false);
        sp.AddVisualChild(hiddenBtn);
        sp.Measure(cppui::core::Size(200.0f, 100.0f));
        sp.Arrange(cppui::core::Rect(0.0f, 0.0f, 200.0f, 100.0f));

        // InputManager ProcessRawEvent (MouseMove, WindowFocusLost, default) & dead popup purging
        Form evtHost;
        evtHost.SetFormSize(200U, 200U);
        auto pop = std::make_shared<cppui::controls::Popup>(std::make_shared<cppui::controls::Button>("P"));
        auto deadTok = cppui::core::LifetimeToken::Create();
        deadTok.Invalidate();
        cppui::input::InputManager::Get().RegisterOpenPopup(pop.get(), deadTok);

        cppui::pal::RawInputEvent mm{};
        mm.type = cppui::pal::RawEventType::MouseMove;
        cppui::input::InputManager::Get().ProcessRawEvent(evtHost, mm);
        cppui::pal::RawInputEvent md{};
        md.type = cppui::pal::RawEventType::MouseDown;
        md.mouse.button = cppui::pal::RawMouseButton::Left;
        cppui::input::InputManager::Get().ProcessRawEvent(evtHost, md);
        cppui::pal::RawInputEvent fl{};
        fl.type = cppui::pal::RawEventType::WindowFocusLost;
        cppui::input::InputManager::Get().ProcessRawEvent(evtHost, fl);
        cppui::pal::RawInputEvent defEvt{};
        defEvt.type = cppui::pal::RawEventType::WindowResize;
        cppui::input::InputManager::Get().ProcessRawEvent(evtHost, defEvt);
        evtHost.Close();

        // Signal.hpp branches (same value, Unsubscribe missing, Connection self-move/double-disconnect, Bind null/expired)
        cppui::reactive::Signal<std::int32_t> sig(5);
        sig.Set(5);
        sig.Unsubscribe(999999U);
        cppui::reactive::Connection conn = sig.Connect([](const std::int32_t&, const std::int32_t&) -> void {});
        cppui::reactive::Connection* const pConn = &conn;
        conn = std::move(*pConn);
        conn.Disconnect();
        conn.Disconnect();
        (void)sig.Bind<cppui::controls::Button>(nullptr, [](cppui::controls::Button&, const std::int32_t&) -> void {});
        auto tmpBindBtn = std::make_shared<cppui::controls::Button>("Bind");
        (void)sig.Bind(tmpBindBtn, [](cppui::controls::Button&, const std::int32_t&) -> void {});
        tmpBindBtn.reset();
        sig.Set(10);
    }

    compat::println("[PASS] TestNavigatorAndPageHostBranchCoverage");
}

} // namespace

/// <summary>
/// Test executable entry point for Page, PageHostForm, and Navigator.
/// 測試執行檔進入點。
/// </summary>
int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Page / Navigator / PresentationMode Suite   ");
    compat::println("==========================================================");

    TestFailFastGuards();
    TestPushReplaceAndBackStack();
    TestModalOverlayBlockingAndDismissal();
    TestNewWindowAndModalWindow();
    TestNavigatorAndPageHostBranchCoverage();

    compat::println("==========================================================");
    compat::println(" ALL NAVIGATION & PAGE TESTS PASSED!                      ");
    compat::println("==========================================================");
    return 0;
}
