// filepath: examples/mvvm_example/models/CounterModel.cpp
/**
 * @file CounterModel.cpp
 * @brief Implements CounterModel bounds checking and state manipulation methods.
 *        實作 CounterModel 邊界檢查與狀態操作方法。
 */

#include "CounterModel.hpp"
#include <cstdint>

CounterModel::CounterModel(
    const std::int32_t initialValue,
    const std::int32_t minValue,
    const std::int32_t maxValue)
    : m_value(initialValue), m_minValue(minValue), m_maxValue(maxValue) {}

auto CounterModel::GetValue() const noexcept -> std::int32_t {
    return m_value;
}

auto CounterModel::GetMinValue() const noexcept -> std::int32_t {
    return m_minValue;
}

auto CounterModel::GetMaxValue() const noexcept -> std::int32_t {
    return m_maxValue;
}

auto CounterModel::CanIncrement() const noexcept -> bool {
    return m_value < m_maxValue;
}

auto CounterModel::CanDecrement() const noexcept -> bool {
    return m_value > m_minValue;
}

auto CounterModel::Increment() noexcept -> bool {
    if (CanIncrement()) {
        m_value++;
        return true;
    }
    return false;
}

auto CounterModel::Decrement() noexcept -> bool {
    if (CanDecrement()) {
        m_value--;
        return true;
    }
    return false;
}

auto CounterModel::Reset() noexcept -> void {
    m_value = m_minValue;
}
