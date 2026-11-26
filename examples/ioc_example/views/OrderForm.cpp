// filepath: examples/ioc_example/views/OrderForm.cpp
/**
 * @file OrderForm.cpp
 * @brief Implements OrderForm layout and UI data bindings for the IoC sample.
 *        實作 IoC 範例中 OrderForm 之版面配置與介面資料繫結。
 */

#include "OrderForm.hpp"
#include "ui/dsl/Fluent.hpp"
#include <stdexcept>
#include <utility>

OrderForm::OrderForm(std::shared_ptr<OrderViewModel> viewModel)
    : m_viewModel(std::move(viewModel)) {
    namespace dsl = cppui::dsl;
    namespace core = cppui::core;

    if (!m_viewModel) {
        throw std::invalid_argument("viewModel must not be null");
    }

    SetTitle("CPPUI - Enterprise IoC & Dependency Injection Example");
    SetFormSize(620, 380);
    SetDataContext(m_viewModel);

    m_summaryLabel = dsl::TextBlock(m_viewModel->GetSummaryText())
        .FontSize(18.0f)
        .Foreground(core::Color(100, 220, 255, 255));

    m_actionLabel = dsl::TextBlock(m_viewModel->GetLastActionText())
        .FontSize(14.0f)
        .Foreground(core::Color(200, 200, 200, 255));

    // Subscribe to ViewModel property change notifications to trigger repaint / 監聽 ViewModel 變更以自動重繪
    m_viewModel->AddPropertyChangedHandler([this](const compat::string_view prop) -> void {
        if (prop == "SummaryText" && m_summaryLabel && m_viewModel) {
            m_summaryLabel->SetText(m_viewModel->GetSummaryText());
        } else if (prop == "LastActionText" && m_actionLabel && m_viewModel) {
            m_actionLabel->SetText(m_viewModel->GetLastActionText());
        }
        InvalidateForm();
    });

    auto orderBtn = dsl::Button("＋ 透過 IoC 服務建立新訂單")
        .FontSize(15.0f)
        .Padding(core::Thickness(20.0f, 10.0f, 20.0f, 10.0f))
        .Background(core::Color(13, 110, 253, 255))
        .Foreground(core::Colors::White)
        .CornerRadius(6.0f);

    if (m_viewModel->PlaceOrderCommand) {
        orderBtn.Command(m_viewModel->PlaceOrderCommand);
    }

    SetContent(
        dsl::VStack({
            dsl::Label("依賴注入與服務容器架構展示 (IoC Container)")
                .FontSize(20.0f)
                .Foreground(core::Colors::White),

            dsl::Border(
                dsl::VStack({
                    m_summaryLabel,
                    m_actionLabel
                })
                .Spacing(10.0f)
            )
            .Padding(core::Thickness(18.0f))
            .Background(core::Color(30, 34, 46, 255))
            .BorderBrush(core::Color(64, 76, 102, 255))
            .BorderThickness(1.0f)
            .CornerRadius(8.0f),

            dsl::HStack({
                orderBtn,

                dsl::Button("關閉系統")
                    .FontSize(15.0f)
                    .Padding(core::Thickness(20.0f, 10.0f, 20.0f, 10.0f))
                    .Background(core::Color(108, 117, 125, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(6.0f)
                    .OnClick([this]() -> void {
                        Close();
                    })
            })
            .Spacing(12.0f)
        })
        .Padding(core::Thickness(28.0f))
        .Spacing(20.0f)
    );
}
