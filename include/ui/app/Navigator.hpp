// filepath: include/ui/app/Navigator.hpp
/**
 * @file Navigator.hpp
 * @brief Declares the unified Navigator managing back-stack (Push/Replace), input-blocking
 *        ModalOverlay stacks, dependent PageHostForm windows (NewWindow/ModalWindow),
 *        and single-shot strongly-typed result delivery.
 *        宣告統一導覽器 (Navigator)，管理返回堆疊、輸入攔截式遮罩浮層、獨立視窗與單次強型別返回值。
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/app/NavigationTypes.hpp"
#include "ui/app/Page.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/pal/IPlatformWindow.hpp"

namespace cppui {
namespace app {

class Form;
class PageHostForm;

/// <summary>
/// Unified navigation controller attached to a host Form (or used standalone in tests).
/// Supports Android-style Push/Replace back stack, ModalOverlay with input blocking,
/// NewWindow/ModalWindow via PageHostForm, and single-shot optional typed results.
/// 統一導覽控制器 (Navigator)，支援 Android 式返回堆疊 (Push/Replace)、
/// 遮罩覆蓋浮層 (ModalOverlay)、獨立視窗包裝 (NewWindow/ModalWindow) 與單次強型別結果回呼。
/// </summary>
class CPPUI_API Navigator {
public:
    /// <summary>
    /// Constructs a Navigator bound to a non-null host Form.
    /// 以非空宿主 Form 建構 Navigator。
    /// </summary>
    /// <param name="hostForm">Owning host Form pointer; must not be nullptr. / 宿主 Form 指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when hostForm is nullptr. / 當 hostForm 為 nullptr 時擲出。</exception>
    explicit Navigator(Form* hostForm);

    /// <summary>
    /// Destroys the Navigator and settles any remaining unsettled pages safely.
    /// 解構子，安全關閉相依視窗並結算尚未完成之頁面結果。
    /// </summary>
    ~Navigator();

    Navigator(const Navigator&) = delete;
    auto operator=(const Navigator&) -> Navigator& = delete;

    /// <summary>
    /// Gets the host Form pointer associated with this Navigator.
    /// 取得所屬宿主 Form 指標。
    /// </summary>
    /// <returns>Host Form pointer. / 宿主 Form 指標。</returns>
    COMPAT_NODISCARD auto GetHostForm() const noexcept -> Form*;

    /// <summary>
    /// Replaces the entire navigation stack with a root page mounted on the host Form.
    /// 將整個導覽堆疊重設為指定根頁面並掛載於宿主 Form。
    /// </summary>
    /// <param name="rootPage">Non-null, inactive root Page. / 非空且尚未啟用之根頁面。</param>
    /// <exception cref="std::invalid_argument">Thrown when rootPage is nullptr or already active. / 當頁面為空或重複啟用時擲出。</exception>
    auto SetRootPage(std::shared_ptr<Page> rootPage) -> void;

    /// <summary>
    /// Gets the currently visible page on the back stack (nullptr if empty).
    /// 取得目前顯示於堆疊頂端之頁面（空堆疊時回傳 nullptr）。
    /// </summary>
    /// <returns>Current Page shared pointer or nullptr. / 目前頁面或 nullptr。</returns>
    COMPAT_NODISCARD auto GetCurrentPage() const noexcept -> std::shared_ptr<Page>;

    /// <summary>
    /// Gets the number of pages currently in the back stack.
    /// 取得目前返回堆疊深度。
    /// </summary>
    /// <returns>Back stack depth. / 返回堆疊深度。</returns>
    COMPAT_NODISCARD auto GetBackStackDepth() const noexcept -> std::size_t;

    /// <summary>
    /// Gets the number of active ModalOverlay pages stacked on the OverlayLayer.
    /// 取得目前作用中之 ModalOverlay 數量。
    /// </summary>
    /// <returns>Overlay count. / 浮層數量。</returns>
    COMPAT_NODISCARD auto GetOverlayCount() const noexcept -> std::size_t;

    /// <summary>
    /// Gets the number of currently tracked open NewWindow / ModalWindow hosts.
    /// 取得目前追蹤中之已開啟獨立視窗數量。
    /// </summary>
    /// <returns>Open child window count. / 已開啟子視窗數量。</returns>
    COMPAT_NODISCARD auto GetOpenWindowCount() const noexcept -> std::size_t;

    /// <summary>
    /// Queries whether at least one ModalOverlay is currently active.
    /// 查詢目前是否存在作用中之 ModalOverlay。
    /// </summary>
    /// <returns>True if an overlay is active. / 若存在浮層回傳 true。</returns>
    COMPAT_NODISCARD auto HasActiveOverlay() const noexcept -> bool;

    /// <summary>
    /// Queries whether GoBack() can pop a page from the back stack (depth &gt; 1).
    /// 查詢是否可執行返回前頁（堆疊深度大於 1）。
    /// </summary>
    /// <returns>True if back navigation is possible. / 若可返回回傳 true。</returns>
    COMPAT_NODISCARD auto CanGoBack() const noexcept -> bool;

    /// <summary>
    /// Pops the top page of the back stack (unless blocked by OnNavigatingFrom), settles it as cancelled,
    /// and restores the previous page.
    /// 彈出堆疊頂端頁面（若未被 OnNavigatingFrom 攔截）、以取消結算並還原前頁。
    /// </summary>
    /// <returns>True if a page was popped; false if stack depth &lt;= 1 or cancelled. / 若成功返回回傳 true。</returns>
    auto GoBack() -> bool;

    /// <summary>
    /// Dismisses the topmost ModalOverlay (unless blocked by OnNavigatingFrom), restores focus,
    /// and settles it as cancelled.
    /// 關閉最頂層 ModalOverlay（若未被 OnNavigatingFrom 攔截）、還原焦點並以取消結算。
    /// </summary>
    /// <returns>True if dismissed; false if no overlay exists or cancelled. / 若成功關閉回傳 true。</returns>
    auto DismissTopOverlay() -> bool;

    // --- Typed Result Navigation / 強型別返回值導覽 ---

    /// <summary>
    /// Presents a strongly-typed page using the requested PresentationMode and delivers its optional result once.
    /// 依指定模式呈現強型別頁面，並保證回呼收到一次且僅一次 compat::optional&lt;TResult&gt;。
    /// </summary>
    /// <typeparam name="TResult">Value result type. / 返回值型別。</typeparam>
    /// <param name="page">Non-null, inactive TypedPage instance. / 非空且尚未啟用之強型別頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="callerToken">Optional caller LifetimeToken guarding callback invocation. / 可選之呼叫端生命週期權杖。</param>
    /// <param name="onResult">Optional callback invoked exactly once. / 保證僅呼叫一次之結果回呼。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    template <typename TResult>
    auto Navigate(
        std::shared_ptr<TypedPage<TResult>> page,
        const NavigationOptions& options,
        core::LifetimeToken callerToken,
        std::function<void(compat::optional<TResult>)> onResult
    ) -> void {
        if (!page) {
            throw std::invalid_argument("Navigator::Navigate: page cannot be nullptr.");
        }
        if (page->IsActive()) {
            throw std::invalid_argument("Navigator::Navigate: page is already active.");
        }
        auto settlement = std::make_shared<detail::ResultSettlement<TResult>>(
            std::move(callerToken),
            std::move(onResult)
        );
        page->BindResultSettlement(std::move(settlement));
        PresentPageInternal(std::static_pointer_cast<Page>(page), options);
    }

    /// <summary>
    /// Presents a strongly-typed page without an explicit caller LifetimeToken.
    /// 呈現強型別頁面（未指定外部 LifetimeToken）。
    /// </summary>
    /// <typeparam name="TResult">Value result type. / 返回值型別。</typeparam>
    /// <param name="page">Non-null, inactive TypedPage instance. / 非空且尚未啟用之強型別頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="onResult">Optional callback invoked exactly once. / 保證僅呼叫一次之結果回呼。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    template <typename TResult>
    auto Navigate(
        std::shared_ptr<TypedPage<TResult>> page,
        const NavigationOptions& options = {},
        std::function<void(compat::optional<TResult>)> onResult = nullptr
    ) -> void {
        Navigate<TResult>(std::move(page), options, core::LifetimeToken{}, std::move(onResult));
    }

    // --- Void / Base Page Navigation / 無返回值與基底 Page 導覽 ---

    /// <summary>
    /// Presents a Page (including TypedPage&lt;void&gt;) and delivers completed = true/false exactly once.
    /// 呈現無返回值頁面，並保證回呼收到一次完成狀態（true=完成、false=取消/返回/關窗）。
    /// </summary>
    /// <param name="page">Non-null, inactive Page instance. / 非空且尚未啟用之頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="callerToken">Optional caller LifetimeToken guarding callback invocation. / 可選之呼叫端生命週期權杖。</param>
    /// <param name="onResult">Optional completion callback. / 可選之完成狀態回呼。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    auto Navigate(
        std::shared_ptr<Page> page,
        const NavigationOptions& options,
        core::LifetimeToken callerToken,
        std::function<void(bool)> onResult
    ) -> void;

    /// <summary>
    /// Presents a Page (including TypedPage&lt;void&gt;) without an explicit caller LifetimeToken.
    /// 呈現無返回值頁面（未指定外部 LifetimeToken）。
    /// </summary>
    /// <param name="page">Non-null, inactive Page instance. / 非空且尚未啟用之頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="onResult">Optional completion callback (bool completed). / 可選之完成狀態回呼。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    auto Navigate(
        std::shared_ptr<Page> page,
        const NavigationOptions& options = {},
        std::function<void(bool)> onResult = nullptr
    ) -> void;

    /// <summary>
    /// Presents a Page with a zero-argument completion callback guarded by a caller LifetimeToken.
    /// 以受 LifetimeToken 保護之無參數回呼呈現無返回值頁面。
    /// </summary>
    /// <typeparam name="Fn">Zero-argument invocable callback type. / 無參數可呼叫型別。</typeparam>
    /// <param name="page">Non-null, inactive Page instance. / 非空且尚未啟用之頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="callerToken">Caller LifetimeToken. / 呼叫端生命週期權杖。</param>
    /// <param name="onDone">Zero-argument callback invoked once. / 保證僅呼叫一次之無參數回呼。</param>
    template <typename Fn>
        requires (std::is_invocable_v<Fn> && !std::is_invocable_v<Fn, bool>)
    auto Navigate(
        std::shared_ptr<Page> page,
        const NavigationOptions& options,
        core::LifetimeToken callerToken,
        Fn&& onDone
    ) -> void {
        auto fn = std::forward<Fn>(onDone);
        Navigate(
            std::move(page),
            options,
            std::move(callerToken),
            std::function<void(bool)>([cb = std::move(fn)](const bool) mutable -> void {
                cb();
            })
        );
    }

    /// <summary>
    /// Presents a Page with a zero-argument completion callback.
    /// 以無參數回呼呈現無返回值頁面。
    /// </summary>
    /// <typeparam name="Fn">Zero-argument invocable callback type. / 無參數可呼叫型別。</typeparam>
    /// <param name="page">Non-null, inactive Page instance. / 非空且尚未啟用之頁面。</param>
    /// <param name="options">Presentation and hosting options. / 呈現選項。</param>
    /// <param name="onDone">Zero-argument callback invoked once. / 保證僅呼叫一次之無參數回呼。</param>
    template <typename Fn>
        requires (std::is_invocable_v<Fn> && !std::is_invocable_v<Fn, bool>)
    auto Navigate(
        std::shared_ptr<Page> page,
        const NavigationOptions& options,
        Fn&& onDone
    ) -> void {
        Navigate(std::move(page), options, core::LifetimeToken{}, std::forward<Fn>(onDone));
    }

    // --- Synchronous ModalWindow Helpers / 同步強制回應視窗便利方法 ---

    /// <summary>
    /// Synchronously presents a strongly-typed page inside a modal PageHostForm and returns its optional result.
    /// 以強制回應視窗同步呈現強型別頁面並直接回傳 compat::optional&lt;TResult&gt;。
    /// </summary>
    /// <typeparam name="TResult">Value result type. / 返回值型別。</typeparam>
    /// <param name="page">Non-null, inactive TypedPage instance. / 非空且尚未啟用之強型別頁面。</param>
    /// <param name="options">Window options (mode is forced to ModalWindow). / 視窗選項。</param>
    /// <returns>Optional result (nullopt if cancelled or closed via X). / 強型別結果或 nullopt。</returns>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    template <typename TResult>
    COMPAT_NODISCARD auto ShowModal(
        std::shared_ptr<TypedPage<TResult>> page,
        NavigationOptions options = {}
    ) -> compat::optional<TResult> {
        options.mode = PresentationMode::ModalWindow;
        compat::optional<TResult> result = compat::nullopt;
        Navigate<TResult>(
            std::move(page),
            options,
            [&result](compat::optional<TResult> value) -> void {
                result = std::move(value);
            }
        );
        return result;
    }

    /// <summary>
    /// Synchronously presents a void/base Page inside a modal PageHostForm.
    /// 以強制回應視窗同步呈現無返回值頁面並回傳是否正常完成。
    /// </summary>
    /// <param name="page">Non-null, inactive Page instance. / 非空且尚未啟用之頁面。</param>
    /// <param name="options">Window options (mode is forced to ModalWindow). / 視窗選項。</param>
    /// <returns>True if Complete() was called; false if cancelled or closed. / 若正常完成回傳 true。</returns>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當頁面為空或已啟用時擲出。</exception>
    COMPAT_NODISCARD auto ShowModal(
        std::shared_ptr<Page> page,
        NavigationOptions options = {}
    ) -> bool;

    // --- Form Integration Hooks / 宿主視窗整合掛鉤 ---

    /// <summary>
    /// Intercepts raw keyboard/text input when a ModalOverlay is active to block underlying input.
    /// 當 ModalOverlay 作用中時攔截底層鍵盤與文字輸入事件。
    /// </summary>
    /// <param name="e">Incoming platform raw input event. / 平台原始輸入事件。</param>
    /// <returns>True if input was consumed/handled by the overlay interceptor. / 若已由浮層攔截處理回傳 true。</returns>
    auto HandleOverlayRawInput(const pal::RawInputEvent& e) -> bool;

    /// <summary>
    /// Gives active overlays and current page a chance to cancel owner Form closing.
    /// 於宿主 Form 關閉前詢問作用中浮層與當前頁面是否取消關閉。
    /// </summary>
    /// <param name="e">Form closing event arguments. / 表單關閉事件參數。</param>
    auto HandleOwnerClosing(FormClosingEventArgs& e) -> void;

    /// <summary>
    /// Tears down dependent NewWindow instances, overlays, and stack pages when owner Form has closed.
    /// 於宿主 Form 關閉後關閉相依視窗、浮層並單次結算堆疊內所有未完成頁面。
    /// </summary>
    auto HandleOwnerClosed() -> void;

private:
    /// <summary>
    /// Internal presentation dispatcher shared by all Navigate overloads.
    /// 供所有 Navigate 多載共用之內部呈現分派方法。
    /// </summary>
    auto PresentPageInternal(std::shared_ptr<Page> page, const NavigationOptions& options) -> void;

    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace app
} // namespace cppui
