// filepath: examples/mvvm_example/views/CounterForm.hpp
/**
 * @file CounterForm.hpp
 * @brief Counter example window form view declaration demonstrating MVVM property and command binding.
 *        MVVM 範例之計數器視窗表單視圖宣告，展示屬性變更與命令繫結機制。
 */

#pragma once

#include "../viewmodels/CounterViewModel.hpp"
#include "ui/app/Form.hpp"
#include <memory>

namespace cppui {
namespace controls {
class TextBlock;
} // namespace controls
} // namespace cppui

/// <summary>
/// Counter example form view demonstrating MVVM property notifications and command binding.
/// 計數器範例表單視圖，展示 MVVM 屬性變更與命令繫結機制。
/// </summary>
class CounterForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs CounterForm bound to the given CounterViewModel.
    /// 建構計數器表單視圖。
    /// </summary>
    /// <param name="viewModel">Bound CounterViewModel instance (must not be null). / 繫結之 CounterViewModel 實例（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when viewModel is null. / 當 viewModel 為空指標時擲出。</exception>
    explicit CounterForm(std::shared_ptr<CounterViewModel> viewModel);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~CounterForm() override = default;

private:
    // Bound counter ViewModel / 繫結之計數器視圖模型
    std::shared_ptr<CounterViewModel> m_viewModel;
    // Counter value display label / 計數數值顯示標籤
    std::shared_ptr<cppui::controls::TextBlock> m_countLabel;
    // Counter bounds status label / 計數狀態顯示標籤
    std::shared_ptr<cppui::controls::TextBlock> m_statusLabel;
};
