// filepath: examples/ioc_example/services/ILogger.hpp
/**
 * @file ILogger.hpp
 * @brief Declares the ILogger abstraction interface for diagnostic logging services.
 *        宣告診斷日誌記錄服務之抽象介面 ILogger。
 */

#pragma once

#include "compat/Compat.hpp"

/// <summary>
/// Abstract logging service interface for dependency injection.
/// 用於依賴注入之抽象日誌記錄服務介面。
/// </summary>
class ILogger {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~ILogger() = default;

    /// <summary>
    /// Writes a log message to the configured sink.
    /// 將日誌訊息寫入設定之輸出目標。
    /// </summary>
    /// <param name="message">Log message string view. / 日誌訊息字串視圖。</param>
    virtual auto Log(compat::string_view message) -> void = 0;
};
