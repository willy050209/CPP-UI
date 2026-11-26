// filepath: examples/mvvm_example/viewmodels/CounterViewModel.hpp
/**
 * @file CounterViewModel.hpp
 * @brief Declares CounterViewModel mediating between CounterModel and CounterForm.
 *        宣告協調 CounterModel 與 CounterForm 之視圖模型 CounterViewModel。
 */

#pragma once

#include "../models/CounterModel.hpp"
#include "compat/Compat.hpp"
#include "ui/mvvm/RelayCommand.hpp"
#include "ui/mvvm/ViewModelBase.hpp"
#include <memory>
#include <string>

/// <summary>
/// Counter ViewModel exposing formatted state properties and increment/decrement/reset commands.
/// 計數器展示視圖模型 (ViewModel)，提供狀態屬性與遞增/遞減/重設命令繫結。
/// </summary>
class CounterViewModel : public cppui::mvvm::ViewModelBase {
public:
    /// <summary>
    /// Constructs CounterViewModel and initializes commands and initial property values.
    /// 建構 CounterViewModel 並初始化指令與狀態。
    /// </summary>
    CounterViewModel();

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~CounterViewModel() override = default;

    /// <summary>
    /// Gets the formatted counter value text view.
    /// 取得格式化之計數數值文字視圖。
    /// </summary>
    /// <returns>Count text string view. / 計數文字字串視圖。</returns>
    COMPAT_NODISCARD auto GetCountText() const noexcept -> compat::string_view;

    /// <summary>
    /// Gets the formatted counter bounds status message view.
    /// 取得格式化之計數器邊界狀態訊息視圖。
    /// </summary>
    /// <returns>Status message string view. / 狀態訊息字串視圖。</returns>
    COMPAT_NODISCARD auto GetStatusMessage() const noexcept -> compat::string_view;

    // Command incrementing the counter / 遞增計數器命令
    std::shared_ptr<cppui::mvvm::RelayCommand> IncrementCommand;
    // Command decrementing the counter / 遞減計數器命令
    std::shared_ptr<cppui::mvvm::RelayCommand> DecrementCommand;
    // Command resetting the counter / 重設歸零計數器命令
    std::shared_ptr<cppui::mvvm::RelayCommand> ResetCommand;

private:
    /// <summary>
    /// Synchronizes property notifications and refreshes command CanExecute states.
    /// 同步更新屬性通知並刷新各命令之 CanExecute 狀態。
    /// </summary>
    auto UpdatePropertiesAndCommands() -> void;

    // Underlying domain counter model / 底層計數器領域模型
    CounterModel m_model;
    // Cached count display text / 快取之計數顯示文字
    std::string m_countText;
    // Cached status message / 快取之狀態訊息
    std::string m_statusMessage;
};
