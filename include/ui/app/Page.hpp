// filepath: include/ui/app/Page.hpp
/**
 * @file Page.hpp
 * @brief Declares the decoupled Page base class, single-shot ResultSettlement helpers,
 *        and strongly-typed TypedPage<TResult> (including TypedPage<void>) views.
 *        宣告解耦視窗外殼之 Page 基底類別、單次結果結算器與強型別 TypedPage<TResult>（含 void 特化）。
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/app/NavigationTypes.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/LifetimeToken.hpp"

namespace cppui {
namespace app {

class Form;
class Navigator;
class PageHostForm;

namespace detail {

/// <summary>
/// Thread-safe single-shot settlement channel delivering an optional typed result exactly once.
/// 執行緒安全之單次結果結算通道，保證可選強型別回呼最多執行一次。
/// </summary>
/// <typeparam name="TResult">Value result type. / 返回值型別。</typeparam>
template <typename TResult>
class ResultSettlement final {
public:
    using Callback = std::function<void(compat::optional<TResult>)>;

    /// <summary>
    /// Constructs a settlement bound to an optional caller LifetimeToken and callback.
    /// 以可選之呼叫端生命週期權杖與回呼建構結果結算器。
    /// </summary>
    /// <param name="callerToken">Optional caller token guarding invocation. / 可選之呼叫端權杖。</param>
    /// <param name="callback">Callback receiving optional result. / 接收結果之回呼。</param>
    ResultSettlement(core::LifetimeToken callerToken, Callback callback) noexcept
        : m_callerToken(std::move(callerToken))
        , m_callback(std::move(callback)) {}

    /// <summary>
    /// Destructor ensuring unsettled results default to compat::nullopt.
    /// 解構子，確保尚未結算時自動以 compat::nullopt 結算一次。
    /// </summary>
    ~ResultSettlement() {
        Settle(compat::nullopt);
    }

    ResultSettlement(const ResultSettlement&) = delete;
    auto operator=(const ResultSettlement&) -> ResultSettlement& = delete;

    /// <summary>
    /// Settles the result exactly once; subsequent calls are no-ops.
    /// 僅執行一次結果結算；後續重複呼叫將直接忽略。
    /// </summary>
    /// <param name="value">Optional result value (nullopt on cancel/close). / 結果值（取消或關窗時為 nullopt）。</param>
    /// <returns>True if this call performed the settlement; false if already settled. / 若本次完成結算回傳 true。</returns>
    auto Settle(compat::optional<TResult> value) -> bool {
        if (m_settled.exchange(true, std::memory_order_acq_rel)) {
            return false;
        }
        Callback cb = std::move(m_callback);
        if (cb && (!m_callerToken.HasHandle() || m_callerToken.IsAlive())) {
            cb(std::move(value));
        }
        return true;
    }

    /// <summary>
    /// Queries whether the settlement has already been completed or cancelled.
    /// 查詢結果是否已完成或取消結算。
    /// </summary>
    /// <returns>True if settled; otherwise false. / 若已結算回傳 true。</returns>
    COMPAT_NODISCARD auto IsSettled() const noexcept -> bool {
        return m_settled.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool>   m_settled{ false };
    core::LifetimeToken m_callerToken;
    Callback            m_callback;
};

/// <summary>
/// Void specialization delivering a completion boolean (true = Complete, false = Cancel/Back/Close) exactly once.
/// 無返回值特化版本，保證完成狀態旗標（true 表正常完成、false 表取消或關閉）僅回呼一次。
/// </summary>
template <>
class ResultSettlement<void> final {
public:
    using Callback = std::function<void(bool)>;

    /// <summary>
    /// Constructs a void settlement bound to an optional caller LifetimeToken and callback.
    /// 以可選之呼叫端生命週期權杖與回呼建構無返回值結算器。
    /// </summary>
    /// <param name="callerToken">Optional caller token guarding invocation. / 可選之呼叫端權杖。</param>
    /// <param name="callback">Callback receiving completion status. / 接收完成旗標之回呼。</param>
    ResultSettlement(core::LifetimeToken callerToken, Callback callback) noexcept
        : m_callerToken(std::move(callerToken))
        , m_callback(std::move(callback)) {}

    /// <summary>
    /// Destructor ensuring unsettled pages default to completed = false.
    /// 解構子，確保未結算頁面自動以 false 結算一次。
    /// </summary>
    ~ResultSettlement() {
        Settle(false);
    }

    ResultSettlement(const ResultSettlement&) = delete;
    auto operator=(const ResultSettlement&) -> ResultSettlement& = delete;

    /// <summary>
    /// Settles the void outcome exactly once; subsequent calls are no-ops.
    /// 僅執行一次結算；後續重複呼叫將直接忽略。
    /// </summary>
    /// <param name="completed">True for Complete(); false for cancel/back/close. / true 表完成，false 表取消或關閉。</param>
    /// <returns>True if this call performed the settlement; false if already settled. / 若本次完成結算回傳 true。</returns>
    auto Settle(const bool completed) -> bool {
        if (m_settled.exchange(true, std::memory_order_acq_rel)) {
            return false;
        }
        Callback cb = std::move(m_callback);
        if (cb && (!m_callerToken.HasHandle() || m_callerToken.IsAlive())) {
            cb(completed);
        }
        return true;
    }

    /// <summary>
    /// Queries whether the settlement has already been completed or cancelled.
    /// 查詢結果是否已完成或取消結算。
    /// </summary>
    /// <returns>True if settled; otherwise false. / 若已結算回傳 true。</returns>
    COMPAT_NODISCARD auto IsSettled() const noexcept -> bool {
        return m_settled.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool>   m_settled{ false };
    core::LifetimeToken m_callerToken;
    Callback            m_callback;
};

} // namespace detail

/// <summary>
/// Designable UI screen decoupled from OS window chrome (Form).
/// Can be hosted inline (Push/Replace/ModalOverlay) or wrapped in a PageHostForm (NewWindow/ModalWindow).
/// 與作業系統視窗外殼 (Form) 解耦之可設計畫面單位 (Page)，
/// 可依呼叫端選擇以堆疊覆蓋、遮罩浮層或獨立視窗方式呈現。
/// </summary>
class CPPUI_API Page : public controls::ContentControl {
public:
    /// <summary>
    /// Constructs a blank Page instance.
    /// 建構空白 Page 實例。
    /// </summary>
    Page();

    /// <summary>
    /// Destroys the Page instance (defined in .cpp where Impl is complete).
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~Page() override;

    Page(const Page&) = delete;
    auto operator=(const Page&) -> Page& = delete;
    Page(Page&&) = delete;
    auto operator=(Page&&) -> Page& = delete;

    /// <summary>
    /// Gets the page display title.
    /// 取得頁面標題。
    /// </summary>
    /// <returns>Title string view. / 頁面標題字串視圖。</returns>
    COMPAT_NODISCARD auto GetTitle() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the page display title (used by PageHostForm when windowTitle is empty).
    /// 設定頁面標題（當 windowTitle 未指定時供 PageHostForm 使用）。
    /// </summary>
    /// <param name="title">Title string view. / 標題字串視圖。</param>
    auto SetTitle(compat::string_view title) -> void;

    /// <summary>
    /// Gets the preferred logical size for overlay or new window hosting.
    /// 取得頁面作為浮層或新視窗呈現時之偏好邏輯尺寸。
    /// </summary>
    /// <returns>Preferred logical size. / 偏好邏輯尺寸。</returns>
    COMPAT_NODISCARD auto GetPreferredSize() const noexcept -> core::Size;

    /// <summary>
    /// Sets the preferred logical size.
    /// 設定頁面偏好邏輯尺寸。
    /// </summary>
    /// <param name="size">Preferred size (width and height &gt;= 0). / 偏好尺寸。</param>
    auto SetPreferredSize(core::Size size) noexcept -> void;

    /// <summary>
    /// Sets the preferred logical size by width and height.
    /// 以寬高設定頁面偏好邏輯尺寸。
    /// </summary>
    /// <param name="width">Preferred width in logical pixels. / 偏好寬度。</param>
    /// <param name="height">Preferred height in logical pixels. / 偏好高度。</param>
    auto SetPreferredSize(float width, float height) noexcept -> void;

    /// <summary>
    /// Gets the Navigator currently hosting or owning this page, or nullptr if detached.
    /// 取得目前承載或擁有此頁面之 Navigator 指標，未掛載時回傳 nullptr。
    /// </summary>
    /// <returns>Navigator pointer or nullptr. / Navigator 指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetNavigator() const noexcept -> Navigator*;

    /// <summary>
    /// Gets the Form currently hosting this page, or nullptr if detached.
    /// 取得目前承載此頁面之 Form 視窗指標，未掛載時回傳 nullptr。
    /// </summary>
    /// <returns>Host Form pointer or nullptr. / 宿主 Form 指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetHostForm() const noexcept -> Form*;

    /// <summary>
    /// Queries whether the page is currently mounted inside a Navigator or PageHostForm.
    /// 查詢頁面目前是否處於啟用/掛載狀態。
    /// </summary>
    /// <returns>True if active; otherwise false. / 若已掛載回傳 true。</returns>
    COMPAT_NODISCARD auto IsActive() const noexcept -> bool;

    /// <summary>
    /// Virtual hook called when the page becomes visible in its host.
    /// 當頁面進入宿主並顯示時呼叫之虛擬掛鉤。
    /// </summary>
    /// <param name="context">Navigation context details. / 導覽上下文資訊。</param>
    virtual auto OnNavigatedTo(const NavigationContext& context) -> void;

    /// <summary>
    /// Virtual hook called before leaving or closing; set e.cancel = true to block dismissal.
    /// 頁面離開或視窗關閉前呼叫之虛擬掛鉤，設 e.cancel = true 可阻擋離開。
    /// </summary>
    /// <param name="e">Cancellation event arguments. / 離開攔截事件參數。</param>
    virtual auto OnNavigatingFrom(NavigatingFromEventArgs& e) -> void;

    /// <summary>
    /// Virtual hook called after the page has been removed from its host.
    /// 頁面已從宿主移除後呼叫之虛擬掛鉤。
    /// </summary>
    /// <param name="context">Navigation context details. / 導覽上下文資訊。</param>
    virtual auto OnNavigatedFrom(const NavigationContext& context) -> void;

    /// <summary>
    /// Cancels the page, settles any pending result as nullopt/false once, and requests host dismissal.
    /// 取消目前頁面、以 nullopt/false 單次結算結果並請求宿主關閉或返回。
    /// </summary>
    auto Cancel() -> void;

    /// <summary>
    /// Requests closing or dismissing the page (equivalent to Cancel()).
    /// 請求關閉或返回此頁面（等價於 Cancel()）。
    /// </summary>
    auto RequestClose() -> void;

    /// <summary>
    /// Queries whether a host-initiated dismissal triggered by Complete()/Cancel() is currently running.
    /// 查詢目前是否正執行由 Complete()/Cancel() 觸發之關閉流程。
    /// </summary>
    /// <returns>True if dismiss is in progress. / 若正關閉中回傳 true。</returns>
    COMPAT_NODISCARD auto IsDismissInProgress() const noexcept -> bool;

    /// <summary>
    /// Queries whether this page still holds an unsettled result callback.
    /// 查詢此頁面是否仍持有尚未結算之結果回呼。
    /// </summary>
    /// <returns>True if a pending result exists. / 若尚有未結算結果回呼回傳 true。</returns>
    COMPAT_NODISCARD virtual auto HasPendingResult() const noexcept -> bool;

    /// <summary>
    /// Ensures any pending result is settled as cancelled (nullopt / false) once.
    /// 確保任何未結算之結果回呼皆以取消狀態（nullopt / false）單次結算。
    /// </summary>
    virtual auto SettleCancelled() -> void;

protected:
    /// <summary>
    /// Marks the bound void settlement as completed (true) once and triggers host dismissal.
    /// 將綁定之無返回值結算器標記為完成（true）並觸發宿主關閉。
    /// </summary>
    auto SettleVoidCompleted() -> void;

    /// <summary>
    /// Triggers the host's dismiss callback (called internally by Complete()/Cancel()).
    /// 觸發宿主之關閉回呼（由 Complete()/Cancel() 內部呼叫）。
    /// </summary>
    /// <param name="completed">True if completed normally; false if cancelled. / true 表正常完成，false 表取消。</param>
    auto TriggerDismiss(bool completed) -> void;

private:
    friend class Navigator;
    friend class PageHostForm;

    using DismissHandler = std::function<void(bool completed)>;

    /// <summary>
    /// Attaches hosting references and dismissal callback to this page.
    /// 綁定宿主 Navigator、Form 與關閉回呼。
    /// </summary>
    auto AttachHost(Navigator* navigator, Form* hostForm, DismissHandler onDismiss) -> void;

    /// <summary>
    /// Clears hosting references when the page leaves its host.
    /// 當頁面卸載時清除宿主參考。
    /// </summary>
    auto DetachHost() noexcept -> void;

    /// <summary>
    /// Binds a single-shot void settlement channel onto this page.
    /// 綁定單次無返回值結果結算通道。
    /// </summary>
    auto BindVoidSettlement(std::shared_ptr<detail::ResultSettlement<void>> settlement) -> void;

    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

/// <summary>
/// Strongly-typed Page yielding an optional TResult to its caller exactly once.
/// 強型別頁面類別，保證向呼叫端回傳一次且僅一次 compat::optional&lt;TResult&gt; 結果。
/// </summary>
/// <typeparam name="TResult">Value type returned on Complete(). / 正常完成時之返回值型別。</typeparam>
template <typename TResult = void>
class TypedPage : public Page {
public:
    using ResultType = TResult;

    /// <summary>
    /// Completes the page with a typed result value and dismisses it from its host.
    /// 以強型別結果值完成頁面並通知宿主關閉或返回。
    /// </summary>
    /// <param name="value">Result value to deliver to caller. / 回傳給呼叫端之結果值。</param>
    auto Complete(TResult value) -> void {
        if (m_settlement) {
            (void)m_settlement->Settle(compat::optional<TResult>(std::move(value)));
        }
        TriggerDismiss(true);
    }

    /// <summary>
    /// Queries whether the typed result settlement is still pending.
    /// 查詢強型別結果是否尚未結算。
    /// </summary>
    /// <returns>True if unsettled; otherwise false. / 若尚未結算回傳 true。</returns>
    COMPAT_NODISCARD auto HasPendingResult() const noexcept -> bool override {
        return m_settlement != nullptr && !m_settlement->IsSettled();
    }

    /// <summary>
    /// Settles the typed result with compat::nullopt if not yet settled.
    /// 若尚未結算，則以 compat::nullopt 進行單次取消結算。
    /// </summary>
    auto SettleCancelled() -> void override {
        if (m_settlement) {
            (void)m_settlement->Settle(compat::nullopt);
        }
        Page::SettleCancelled();
    }

private:
    friend class Navigator;

    /// <summary>
    /// Binds a single-shot typed result settlement channel onto this page.
    /// 綁定單次強型別結果結算通道。
    /// </summary>
    auto BindResultSettlement(std::shared_ptr<detail::ResultSettlement<TResult>> settlement) -> void {
        m_settlement = std::move(settlement);
    }

    std::shared_ptr<detail::ResultSettlement<TResult>> m_settlement;
};

/// <summary>
/// Void specialization of TypedPage providing a zero-argument Complete() method.
/// TypedPage 之 void 特化版本，提供無參數 Complete() 方法。
/// </summary>
template <>
class TypedPage<void> : public Page {
public:
    using ResultType = void;

    /// <summary>
    /// Completes the void page normally (delivering completed = true once) and dismisses it.
    /// 正常完成無返回值頁面（以 completed = true 單次結算）並請求宿主關閉或返回。
    /// </summary>
    auto Complete() -> void {
        SettleVoidCompleted();
    }
};

} // namespace app
} // namespace cppui
