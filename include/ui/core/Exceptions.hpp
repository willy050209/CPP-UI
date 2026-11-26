// filepath: include/ui/core/Exceptions.hpp
/**
 * @file Exceptions.hpp
 * @brief Defines core domain exception types for CPPUI runtime errors,
 *        invalid operations, and unsupported capabilities.
 *        定義 CPPUI 核心領域例外型別，涵蓋執行期錯誤、無效操作與不支援的功能。
 */

#pragma once

#include <stdexcept>
#include <string>
#include "compat/Compat.hpp"

namespace cppui {
namespace core {

/// <summary>
/// Base class for all domain-level exceptions in CPPUI. Inherits from std::runtime_error.
/// CPPUI 所有領域層級例外的基底類別，繼承自 std::runtime_error。
/// </summary>
class Exception : public std::runtime_error {
public:
    /// <summary>
    /// Constructs a new Exception with a string_view error message.
    /// 以 string_view 錯誤訊息建構 Exception 實例。
    /// </summary>
    /// <param name="message">The descriptive error message view. / 描述錯誤的訊息視圖。</param>
    explicit Exception(compat::string_view message)
        : std::runtime_error(std::string(message)) {}
};

/// <summary>
/// Exception thrown when an operation is invalid for the object's current state.
/// 當操作對物件目前狀態無效時擲出的例外。
/// </summary>
class InvalidOperationException : public Exception {
public:
    /// <summary>
    /// Constructs a new InvalidOperationException with a string_view message.
    /// 以 string_view 訊息建構 InvalidOperationException 實例。
    /// </summary>
    /// <param name="message">The descriptive error message view. / 描述錯誤的訊息視圖。</param>
    explicit InvalidOperationException(compat::string_view message)
        : Exception(message) {}
};

/// <summary>
/// Exception thrown when an invoked method or feature is not supported.
/// 當呼叫的方法或功能不被支援時擲出的例外。
/// </summary>
class NotSupportedException : public Exception {
public:
    /// <summary>
    /// Constructs a new NotSupportedException with a string_view message.
    /// 以 string_view 訊息建構 NotSupportedException 實例。
    /// </summary>
    /// <param name="message">The descriptive error message view. / 描述錯誤的訊息視圖。</param>
    explicit NotSupportedException(compat::string_view message)
        : Exception(message) {}
};

} // namespace core
} // namespace cppui
