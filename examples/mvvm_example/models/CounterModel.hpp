// filepath: examples/mvvm_example/models/CounterModel.hpp
/**
 * @file CounterModel.hpp
 * @brief Declares CounterModel domain entity managing counter value bounds and mutation logic.
 *        宣告維護計數器數值與上下限邊界業務規則之 CounterModel 領域模型。
 */

#pragma once

#include "compat/Compat.hpp"
#include <cstdint>

/// <summary>
/// Counter domain model enforcing lower and upper bound business rules.
/// 計數器領域模型 (Domain Model)，負責維護計數器數值與上下限邊界條件之業務規則。
/// </summary>
class CounterModel {
public:
    /// <summary>
    /// Constructs a CounterModel instance.
    /// 建構 CounterModel 實例。
    /// </summary>
    /// <param name="initialValue">Initial counter value. / 初始數值。</param>
    /// <param name="minValue">Inclusive lower bound. / 數值下限。</param>
    /// <param name="maxValue">Inclusive upper bound. / 數值上限。</param>
    explicit CounterModel(
        std::int32_t initialValue = 0,
        std::int32_t minValue = 0,
        std::int32_t maxValue = 10);

    /// <summary>
    /// Gets the current counter value.
    /// 取得目前計數器數值。
    /// </summary>
    /// <returns>Current value. / 目前數值。</returns>
    COMPAT_NODISCARD auto GetValue() const noexcept -> std::int32_t;

    /// <summary>
    /// Gets the inclusive minimum allowed value.
    /// 取得允許之最小下限數值。
    /// </summary>
    /// <returns>Minimum value. / 最小下限值。</returns>
    COMPAT_NODISCARD auto GetMinValue() const noexcept -> std::int32_t;

    /// <summary>
    /// Gets the inclusive maximum allowed value.
    /// 取得允許之最大上限數值。
    /// </summary>
    /// <returns>Maximum value. / 最大上限值。</returns>
    COMPAT_NODISCARD auto GetMaxValue() const noexcept -> std::int32_t;

    /// <summary>
    /// Checks whether the counter can be incremented without exceeding maxValue.
    /// 檢查目前是否可安全遞增。
    /// </summary>
    /// <returns>True if value is below maxValue. / 若小於上限則回傳 true。</returns>
    COMPAT_NODISCARD auto CanIncrement() const noexcept -> bool;

    /// <summary>
    /// Checks whether the counter can be decremented without falling below minValue.
    /// 檢查目前是否可安全遞減。
    /// </summary>
    /// <returns>True if value is above minValue. / 若大於下限則回傳 true。</returns>
    COMPAT_NODISCARD auto CanDecrement() const noexcept -> bool;

    /// <summary>
    /// Increments the counter by 1 if within bounds.
    /// 若未達上限則將計數器加 1。
    /// </summary>
    /// <returns>True if incremented; otherwise false. / 成功遞增回傳 true，否則回傳 false。</returns>
    auto Increment() noexcept -> bool;

    /// <summary>
    /// Decrements the counter by 1 if within bounds.
    /// 若未達下限則將計數器減 1。
    /// </summary>
    /// <returns>True if decremented; otherwise false. / 成功遞減回傳 true，否則回傳 false。</returns>
    auto Decrement() noexcept -> bool;

    /// <summary>
    /// Resets the counter value back to minValue.
    /// 將計數器重設回最小下限值。
    /// </summary>
    auto Reset() noexcept -> void;

private:
    // Current counter value / 目前計數器數值
    std::int32_t m_value;
    // Inclusive minimum bound / 數值下限
    std::int32_t m_minValue;
    // Inclusive maximum bound / 數值上限
    std::int32_t m_maxValue;
};
