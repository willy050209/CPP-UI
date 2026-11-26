// filepath: examples/ioc_example/views/OrderForm.hpp
/**
 * @file OrderForm.hpp
 * @brief Declares OrderForm view for the IoC sample application.
 *        宣告 IoC 範例應用程式之 OrderForm 訂單管理視窗視圖。
 */

#pragma once

#include "../viewmodels/OrderViewModel.hpp"
#include "ui/app/Form.hpp"
#include <memory>

namespace cppui {
namespace controls {
class TextBlock;
} // namespace controls
} // namespace cppui

/// <summary>
/// Order management window view bound to OrderViewModel.
/// 訂單管理表單畫面，繫結至 OrderViewModel。
/// </summary>
class OrderForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs OrderForm and binds UI elements to the provided ViewModel.
    /// 建構 OrderForm 並綁定 ViewModel。
    /// </summary>
    /// <param name="viewModel">Order presentation ViewModel (must not be null). / 訂單展示視圖模型（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when viewModel is null. / 當 viewModel 為空指標時擲出。</exception>
    explicit OrderForm(std::shared_ptr<OrderViewModel> viewModel);

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~OrderForm() override = default;

private:
    // Bound order ViewModel / 繫結之訂單視圖模型
    std::shared_ptr<OrderViewModel> m_viewModel;
    // Order summary display label / 訂單摘要顯示標籤
    std::shared_ptr<cppui::controls::TextBlock> m_summaryLabel;
    // Last action feedback label / 最近操作回饋標籤
    std::shared_ptr<cppui::controls::TextBlock> m_actionLabel;
};
