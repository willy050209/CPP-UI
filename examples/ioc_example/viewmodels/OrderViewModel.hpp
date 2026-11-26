// filepath: examples/ioc_example/viewmodels/OrderViewModel.hpp
/**
 * @file OrderViewModel.hpp
 * @brief Declares OrderViewModel mediating between IOrderService and OrderForm.
 *        宣告協調 IOrderService 與 OrderForm 之視圖模型 OrderViewModel。
 */

#pragma once

#include "../services/IOrderService.hpp"
#include "compat/Compat.hpp"
#include "ui/mvvm/RelayCommand.hpp"
#include "ui/mvvm/ViewModelBase.hpp"
#include <memory>
#include <string>

/// <summary>
/// ViewModel exposing order summary state and order creation command for OrderForm.
/// 訂單管理視圖模型，提供訂單摘要狀態與建立訂單命令供 OrderForm 繫結。
/// </summary>
class OrderViewModel : public cppui::mvvm::ViewModelBase {
public:
    /// <summary>
    /// Constructs OrderViewModel with an injected IOrderService dependency.
    /// 建構 OrderViewModel 並注入 IOrderService 依賴。
    /// </summary>
    /// <param name="orderService">Order service shared pointer (must not be null). / 訂單服務智慧指標（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when orderService is null. / 當 orderService 為空指標時擲出。</exception>
    explicit OrderViewModel(std::shared_ptr<IOrderService> orderService);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~OrderViewModel() override = default;

    /// <summary>
    /// Gets the formatted order summary text view.
    /// 取得格式化之訂單摘要文字視圖。
    /// </summary>
    /// <returns>Order summary string view. / 訂單摘要字串視圖。</returns>
    COMPAT_NODISCARD auto GetSummaryText() const noexcept -> compat::string_view;

    /// <summary>
    /// Gets the description of the most recent user action.
    /// 取得最近一次操作之說明文字視圖。
    /// </summary>
    /// <returns>Last action string view. / 最近操作說明字串視圖。</returns>
    COMPAT_NODISCARD auto GetLastActionText() const noexcept -> compat::string_view;

    // Command triggered by UI to create a sample order / 由 UI 觸發以建立示範訂單之命令
    std::shared_ptr<cppui::mvvm::RelayCommand> PlaceOrderCommand;

private:
    /// <summary>
    /// Recomputes and notifies updated order count and revenue summary text.
    /// 重新計算並通知更新訂單總筆數與營收摘要文字。
    /// </summary>
    auto RefreshSummary() -> void;

    // Injected order domain service / 注入之訂單領域服務
    std::shared_ptr<IOrderService> m_orderService;
    // Cached formatted summary text / 快取之格式化摘要文字
    std::string m_summaryText;
    // Cached last action status text / 快取之最近操作狀態文字
    std::string m_lastActionText;
};
