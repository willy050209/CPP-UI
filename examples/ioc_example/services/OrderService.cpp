// filepath: examples/ioc_example/services/OrderService.cpp
/**
 * @file OrderService.cpp
 * @brief Implements OrderService order registration, aggregation, and logging.
 *        實作 OrderService 訂單註冊、金額彙總與日誌記錄邏輯。
 */

#include "OrderService.hpp"
#include "compat/Compat.hpp"
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

OrderService::OrderService(std::shared_ptr<ILogger> logger)
    : m_logger(std::move(logger)) {
    if (!m_logger) {
        throw std::invalid_argument("logger must not be null");
    }
    m_logger->Log("OrderService 實例建立 (由 IoC 容器瞬態工廠建構)");
}

auto OrderService::GetOrders() const -> std::vector<Order> {
    return m_orders;
}

auto OrderService::GetOrderCount() const -> std::int32_t {
    return static_cast<std::int32_t>(m_orders.size());
}

auto OrderService::GetTotalRevenue() const -> double {
    // Accumulate total order revenue declaratively via views and fold_left / 透過 views 與 fold_left 宣告式累加訂單總營收
    return compat::ranges::fold_left(
        m_orders | compat::views::transform([](const Order& ord) noexcept -> double {
            return ord.amount;
        }),
        0.0,
        std::plus<>{});
}

auto OrderService::CreateOrder(const compat::string_view customer, const double amount) -> void {
    Order ord;
    ord.id = m_nextId++;
    ord.customerName = std::string(customer.data(), customer.size());
    ord.amount = amount;
    ord.status = "已確認付款";

    m_orders.push_back(ord);

    if (m_logger) {
        m_logger->Log("新訂單建立成功：#" + compat::to_string(ord.id) + " - 客戶: " + ord.customerName);
    }
}
