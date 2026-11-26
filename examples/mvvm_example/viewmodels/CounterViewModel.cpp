// filepath: examples/mvvm_example/viewmodels/CounterViewModel.cpp
/**
 * @file CounterViewModel.cpp
 * @brief Implements CounterViewModel command wiring and property change notifications.
 *        實作 CounterViewModel 命令掛載與屬性變更通知邏輯。
 */

#include "CounterViewModel.hpp"
#include <string>

CounterViewModel::CounterViewModel()
    : m_model(0, 0, 10) {
    IncrementCommand = cppui::mvvm::MakeCommand(
        [this]() -> void {
            if (m_model.Increment()) {
                UpdatePropertiesAndCommands();
            }
        },
        [this]() -> bool {
            return m_model.CanIncrement();
        });

    DecrementCommand = cppui::mvvm::MakeCommand(
        [this]() -> void {
            if (m_model.Decrement()) {
                UpdatePropertiesAndCommands();
            }
        },
        [this]() -> bool {
            return m_model.CanDecrement();
        });

    ResetCommand = cppui::mvvm::MakeCommand(
        [this]() -> void {
            m_model.Reset();
            UpdatePropertiesAndCommands();
        },
        [this]() -> bool {
            return m_model.GetValue() != m_model.GetMinValue();
        });

    UpdatePropertiesAndCommands();
}

auto CounterViewModel::GetCountText() const noexcept -> compat::string_view {
    return m_countText;
}

auto CounterViewModel::GetStatusMessage() const noexcept -> compat::string_view {
    return m_statusMessage;
}

auto CounterViewModel::UpdatePropertiesAndCommands() -> void {
    const std::string newCount = "計數數值: " + compat::to_string(m_model.GetValue());
    SetProperty(m_countText, newCount, "CountText");

    std::string newStatus;
    if (!m_model.CanIncrement()) {
        newStatus = "狀態：已達最大上限 (10)，無法繼續增加！";
    } else if (!m_model.CanDecrement()) {
        newStatus = "狀態：已處於初始最小值 (0)，無法繼續減少。";
    } else {
        newStatus = "狀態：正常計數範圍內 (0 ~ 10)。";
    }
    SetProperty(m_statusMessage, newStatus, "StatusMessage");

    if (IncrementCommand) {
        IncrementCommand->NotifyCanExecuteChanged();
    }
    if (DecrementCommand) {
        DecrementCommand->NotifyCanExecuteChanged();
    }
    if (ResetCommand) {
        ResetCommand->NotifyCanExecuteChanged();
    }
}
