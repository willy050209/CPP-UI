// filepath: examples/ioc_example/services/OrderService.hpp
/**
 * @file OrderService.hpp
 * @brief Declares OrderService implementing IOrderService for order lifecycle processing.
 *        宣告實作 IOrderService 之訂單生命週期處理服務 OrderService。
 */

#pragma once

#include "ILogger.hpp"
#include "IOrderService.hpp"
#include <cstdint>
#include <memory>
#include <vector>

/// <summary>
/// Concrete implementation of IOrderService with injected logging dependency.
/// 訂單業務邏輯服務實作，透過建構子注入日誌依賴。
/// </summary>
class OrderService : public IOrderService {
public:
    /// <summary>
    /// Constructs an OrderService instance.
    /// 建構 OrderService 實例。
    /// </summary>
    /// <param name="logger">Logger service shared pointer (must not be null). / 記錄器服務智慧指標（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when logger is null. / 當 logger 為空指標時擲出。</exception>
    explicit OrderService(std::shared_ptr<ILogger> logger);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~OrderService() override = default;

    /// <summary>
    /// Retrieves all recorded orders.
    /// 取得所有已建立之訂單清單。
    /// </summary>
    /// <returns>Copy of stored orders. / 訂單清單副本。</returns>
    COMPAT_NODISCARD auto GetOrders() const -> std::vector<Order> override;

    /// <summary>
    /// Returns the total count of recorded orders.
    /// 取得目前訂單總筆數。
    /// </summary>
    /// <returns>Order count. / 訂單筆數。</returns>
    COMPAT_NODISCARD auto GetOrderCount() const -> std::int32_t override;

    /// <summary>
    /// Computes total revenue from all orders.
    /// 計算所有訂單之累計總金額。
    /// </summary>
    /// <returns>Total revenue. / 總營收金額。</returns>
    COMPAT_NODISCARD auto GetTotalRevenue() const -> double override;

    /// <summary>
    /// Creates a new order and logs the operation.
    /// 建立新訂單並寫入日誌記錄。
    /// </summary>
    /// <param name="customer">Customer name string view. / 客戶名稱字串視圖。</param>
    /// <param name="amount">Order monetary amount. / 訂單金額。</param>
    auto CreateOrder(compat::string_view customer, double amount) -> void override;

private:
    // Injected logger service / 注入之日誌記錄服務
    std::shared_ptr<ILogger> m_logger;
    // In-memory order storage / 記憶體內訂單儲存清單
    std::vector<Order> m_orders;
    // Auto-incrementing order ID seed / 自動遞增訂單編號種子
    std::int32_t m_nextId{1001};
};
