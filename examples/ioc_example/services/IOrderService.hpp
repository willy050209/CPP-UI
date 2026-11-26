// filepath: examples/ioc_example/services/IOrderService.hpp
/**
 * @file IOrderService.hpp
 * @brief Declares the IOrderService interface for order management business operations.
 *        宣告訂單管理業務操作介面 IOrderService。
 */

#pragma once

#include "../models/Order.hpp"
#include "compat/Compat.hpp"
#include <cstdint>
#include <vector>

/// <summary>
/// Business logic service interface for managing orders.
/// 訂單業務邏輯服務介面。
/// </summary>
class IOrderService {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IOrderService() = default;

    /// <summary>
    /// Retrieves all registered orders.
    /// 取得所有訂單清單。
    /// </summary>
    /// <returns>Vector of Order entities. / 訂單 vector 清單。</returns>
    COMPAT_NODISCARD virtual auto GetOrders() const -> std::vector<Order> = 0;

    /// <summary>
    /// Gets the total number of orders.
    /// 取得目前訂單總數。
    /// </summary>
    /// <returns>Total order count. / 訂單總筆數。</returns>
    COMPAT_NODISCARD virtual auto GetOrderCount() const -> std::int32_t = 0;

    /// <summary>
    /// Calculates the aggregate revenue across all orders.
    /// 取得目前所有訂單總金額。
    /// </summary>
    /// <returns>Total revenue amount. / 訂單總金額數值。</returns>
    COMPAT_NODISCARD virtual auto GetTotalRevenue() const -> double = 0;

    /// <summary>
    /// Creates and records a new customer order.
    /// 建立新訂單。
    /// </summary>
    /// <param name="customer">Customer name string view. / 客戶名稱字串視圖。</param>
    /// <param name="amount">Order amount. / 訂單金額。</param>
    virtual auto CreateOrder(compat::string_view customer, double amount) -> void = 0;
};
