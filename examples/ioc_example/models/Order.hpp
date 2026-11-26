// filepath: examples/ioc_example/models/Order.hpp
/**
 * @file Order.hpp
 * @brief Declares the Order data entity model for the IoC sample application.
 *        宣告 IoC 範例應用程式之 Order 訂單資料實體模型。
 */

#pragma once

#include <cstdint>
#include <string>

/// <summary>
/// Domain data entity representing a customer order.
/// 訂單資料實體模型。
/// </summary>
struct Order {
    // Unique order identifier / 訂單唯一識別碼
    std::int32_t id{0};
    // Customer display name / 客戶名稱
    std::string customerName;
    // Total monetary order amount / 訂單總金額
    double amount{0.0};
    // Current fulfillment or payment status / 目前訂單狀態
    std::string status;
};
