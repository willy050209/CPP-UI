// filepath: examples/ioc_example/services/ConsoleLogger.hpp
/**
 * @file ConsoleLogger.hpp
 * @brief Declares ConsoleLogger implementing ILogger using standard terminal output.
 *        宣告實作 ILogger 介面之主控台日誌記錄器 ConsoleLogger。
 */

#pragma once

#include "ILogger.hpp"
#include "compat/Compat.hpp"

/// <summary>
/// Console-based ILogger implementation writing formatted entries via compat::println.
/// 透過 compat::println 輸出格式化日誌之主控台記錄器實作。
/// </summary>
class ConsoleLogger : public ILogger {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ConsoleLogger() = default;

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~ConsoleLogger() override = default;

    /// <summary>
    /// Logs a formatted message to the console.
    /// 將格式化訊息輸出至終端主控台。
    /// </summary>
    /// <param name="message">Message text to log. / 欲記錄之訊息文字。</param>
    auto Log(compat::string_view message) -> void override;
};
