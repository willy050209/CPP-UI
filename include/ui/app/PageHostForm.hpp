// filepath: include/ui/app/PageHostForm.hpp
/**
 * @file PageHostForm.hpp
 * @brief Lightweight Form shell that wraps any decoupled Page for NewWindow or ModalWindow presentation.
 *        輕量級 Form 視窗外殼，將解耦之 Page 包裝為獨立非強制回應或強制回應視窗。
 */

#pragma once

#include <functional>
#include <memory>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/app/Form.hpp"
#include "ui/app/NavigationTypes.hpp"
#include "ui/app/Page.hpp"
#include "ui/core/Exports.hpp"

namespace cppui {
namespace app {

/// <summary>
/// Lightweight Form host wrapping a decoupled Page instance for NewWindow and ModalWindow modes.
/// Guarantees Page lifecycle hooks and single-shot result settlement even when closed via the window X button.
/// 包裝任意 Page 實例之輕量級視窗外殼 (PageHostForm)，
/// 確保即使使用者直接點擊右上角 X 關窗，也能正確觸發生命週期與單次結果結算。
/// </summary>
class CPPUI_API PageHostForm : public Form {
public:
    /// <summary>
    /// Constructs a PageHostForm wrapping the given non-null, inactive Page.
    /// 以指定之非空且尚未掛載的 Page 建構 PageHostForm。
    /// </summary>
    /// <param name="page">Page instance to host; must not be nullptr or already active. / 待承載頁面，不可為空或重複啟用。</param>
    /// <param name="options">Presentation and window options. / 呈現與視窗選項。</param>
    /// <exception cref="std::invalid_argument">Thrown when page is nullptr or already active. / 當 page 為空或已啟用時擲出。</exception>
    explicit PageHostForm(std::shared_ptr<Page> page, const NavigationOptions& options = {});

    /// <summary>
    /// Destroys the PageHostForm (defined in .cpp where Impl is complete).
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~PageHostForm() override;

    PageHostForm(const PageHostForm&) = delete;
    auto operator=(const PageHostForm&) -> PageHostForm& = delete;

    /// <summary>
    /// Gets the hosted Page instance.
    /// 取得所承載之 Page 實例。
    /// </summary>
    /// <returns>Shared pointer to hosted Page. / 承載之 Page 智慧指標。</returns>
    COMPAT_NODISCARD auto GetHostedPage() const noexcept -> std::shared_ptr<Page>;

    /// <summary>
    /// Displays the hosted page in a non-modal window and fires OnNavigatedTo on first show.
    /// 以非強制回應視窗顯示頁面，並於首次顯示時觸發 OnNavigatedTo。
    /// </summary>
    auto Show() -> void override;

    /// <summary>
    /// Displays the hosted page modally; returns immediately if settled synchronously inside OnNavigatedTo.
    /// 以強制回應對話框顯示頁面；若於 OnNavigatedTo 內同步完成結算則立即回傳。
    /// </summary>
    /// <param name="owner">Optional owner form. / 可選之擁有者視窗。</param>
    /// <returns>DialogResult reflecting completion (OK) or cancellation (Cancel/None). / 對話框結果。</returns>
    auto ShowDialog(std::shared_ptr<Form> owner = nullptr) -> DialogResult override;

    /// <summary>
    /// Bridges FormClosing into Page::OnNavigatingFrom unless dismissed by Complete()/Cancel().
    /// 將視窗關閉前事件轉發至 Page::OnNavigatingFrom（由 Complete()/Cancel() 觸發時略過）。
    /// </summary>
    /// <param name="e">Form closing event arguments. / 視窗關閉前事件參數。</param>
    auto OnFormClosing(FormClosingEventArgs& e) -> void override;

    /// <summary>
    /// Notifies Page::OnNavigatedFrom, detaches host, settles any pending result as nullopt/false,
    /// and notifies the owning Navigator.
    /// 視窗關閉完成後通知 OnNavigatedFrom、解除掛載、以 nullopt/false 單次結算未完成結果並通知所屬 Navigator。
    /// </summary>
    /// <param name="e">Form closed event arguments. / 視窗關閉完成事件參數。</param>
    auto OnFormClosed(FormClosedEventArgs& e) -> void override;

    /// <summary>
    /// Attaches an owning Navigator reference to the hosted page without replacing dismissal handling.
    /// 設定所屬 Navigator 參考，供頁面內部查詢 GetNavigator()。
    /// </summary>
    /// <param name="navigator">Owning Navigator pointer or nullptr. / 所屬 Navigator 指標。</param>
    auto SetOwningNavigator(Navigator* navigator) -> void;

    /// <summary>
    /// Sets whether this window should be closed automatically when its owning Navigator closes.
    /// 設定父視窗關閉時是否自動關閉此視窗。
    /// </summary>
    /// <param name="closeWithOwner">True to close with owner. / 是否隨父視窗關閉。</param>
    auto SetCloseWithOwner(bool closeWithOwner) noexcept -> void;

    /// <summary>
    /// Queries whether this window closes automatically with its owner.
    /// 查詢此視窗是否隨父視窗關閉。
    /// </summary>
    /// <returns>True if closing with owner. / 若隨父視窗關閉回傳 true。</returns>
    COMPAT_NODISCARD auto ShouldCloseWithOwner() const noexcept -> bool;

    /// <summary>
    /// Registers an internal closed notification callback used by Navigator to untrack windows.
    /// 註冊視窗關閉通知回呼供 Navigator 移除追蹤。
    /// </summary>
    /// <param name="callback">Closed callback. / 關閉回呼。</param>
    auto SetHostClosedCallback(std::function<void(PageHostForm*)> callback) -> void;

    /// <summary>
    /// Forces closing this host window without invoking OnNavigatingFrom (used during owner teardown).
    /// 於父視窗銷毀時強制關閉此視窗，不額外觸發攔截。
    /// </summary>
    auto CloseByOwner() -> void;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace app
} // namespace cppui
