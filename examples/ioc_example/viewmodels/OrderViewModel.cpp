// filepath: examples/ioc_example/viewmodels/OrderViewModel.cpp
/**
 * @file OrderViewModel.cpp
 * @brief Implements OrderViewModel presentation logic and command handlers.
 *        實作 OrderViewModel 顯示邏輯與命令處理常式。
 */

#include "OrderViewModel.hpp"
#include <cstdint>
#include <stdexcept>
#include <utility>

OrderViewModel::OrderViewModel(std::shared_ptr<IOrderService> orderService)
    : m_orderService(std::move(orderService)) {
    if (!m_orderService) {
        throw std::invalid_argument("orderService must not be null");
    }

    PlaceOrderCommand = std::make_shared<cppui::mvvm::RelayCommand>([this]() -> void {
        if (!m_orderService) {
            return;
        }
        static std::int32_t customerIdx = 1;
        const std::string customer = "企業客戶 #" + compat::to_string(customerIdx++);
        const double amount = 1200.0 + (static_cast<double>(customerIdx) * 350.0);

        m_orderService->CreateOrder(customer, amount);

        const std::string action = "最新操作：成功建立 " + customer + " 訂單 ($"
                                 + compat::to_string(static_cast<std::int32_t>(amount)) + ")";
        SetProperty(m_lastActionText, action, "LastActionText");

        RefreshSummary();
    });

    RefreshSummary();
    m_lastActionText = "系統就緒，點擊下方按鈕以 IoC 注入之服務建立新訂單。";
}

auto OrderViewModel::GetSummaryText() const noexcept -> compat::string_view {
    return m_summaryText;
}

auto OrderViewModel::GetLastActionText() const noexcept -> compat::string_view {
    return m_lastActionText;
}

auto OrderViewModel::RefreshSummary() -> void {
    if (!m_orderService) {
        return;
    }
    const std::int32_t count = m_orderService->GetOrderCount();
    const double revenue = m_orderService->GetTotalRevenue();

    const std::string summary = "累計訂單總數: " + compat::to_string(count)
                              + " 筆  |  總營收金額: $"
                              + compat::to_string(static_cast<std::int32_t>(revenue));
    SetProperty(m_summaryText, summary, "SummaryText");
}
