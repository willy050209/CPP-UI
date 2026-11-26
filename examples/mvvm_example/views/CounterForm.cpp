// filepath: examples/mvvm_example/views/CounterForm.cpp
/**
 * @file CounterForm.cpp
 * @brief Counter example window form view implementation with Fluent DSL layout and MVVM bindings.
 *        MVVM 範例之計數器視窗表單視圖實作，結合 Fluent DSL 版面配置與資料繫結。
 */

#include "CounterForm.hpp"
#include "ui/dsl/Fluent.hpp"
#include <stdexcept>
#include <utility>

CounterForm::CounterForm(std::shared_ptr<CounterViewModel> viewModel)
    : m_viewModel(std::move(viewModel)) {
    namespace core = cppui::core;
    namespace dsl = cppui::dsl;

    if (!m_viewModel) {
        throw std::invalid_argument("viewModel must not be null");
    }

    SetTitle("CPPUI - MVVM Architecture Example");
    SetFormSize(560, 360);
    SetDataContext(m_viewModel);

    m_countLabel = dsl::TextBlock(m_viewModel->GetCountText())
        .FontSize(28.0f)
        .Foreground(core::Color(100, 200, 255, 255));

    m_statusLabel = dsl::TextBlock(m_viewModel->GetStatusMessage())
        .FontSize(14.0f)
        .Foreground(core::Color(180, 180, 180, 255));

    // Subscribe to ViewModel property change notifications / 訂閱 ViewModel 屬性通知
    m_viewModel->AddPropertyChangedHandler([this](const compat::string_view prop) -> void {
        if (prop == "CountText" && m_countLabel && m_viewModel) {
            m_countLabel->SetText(m_viewModel->GetCountText());
        } else if (prop == "StatusMessage" && m_statusLabel && m_viewModel) {
            m_statusLabel->SetText(m_viewModel->GetStatusMessage());
        }
        InvalidateForm();
    });

    SetContent(
        dsl::VStack({
            dsl::Label("MVVM 雙向狀態驅動展示")
                .FontSize(20.0f)
                .Foreground(core::Colors::White),

            dsl::Border(
                dsl::VStack({
                    m_countLabel,
                    m_statusLabel
                })
                .Spacing(8.0f)
            )
            .Padding(core::Thickness(16.0f))
            .Background(core::Color(36, 40, 52, 255))
            .BorderBrush(core::Color(60, 68, 88, 255))
            .BorderThickness(1.0f)
            .CornerRadius(8.0f),

            dsl::HStack({
                dsl::Button("＋ 增加")
                    .FontSize(15.0f)
                    .Padding(core::Thickness(20.0f, 10.0f, 20.0f, 10.0f))
                    .Background(core::Color(40, 167, 69, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(6.0f)
                    .Command(m_viewModel->IncrementCommand),

                dsl::Button("－ 減少")
                    .FontSize(15.0f)
                    .Padding(core::Thickness(20.0f, 10.0f, 20.0f, 10.0f))
                    .Background(core::Color(220, 53, 69, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(6.0f)
                    .Command(m_viewModel->DecrementCommand),

                dsl::Button("重設歸零")
                    .FontSize(15.0f)
                    .Padding(core::Thickness(20.0f, 10.0f, 20.0f, 10.0f))
                    .Background(core::Color(108, 117, 125, 255))
                    .Foreground(core::Colors::White)
                    .CornerRadius(6.0f)
                    .Command(m_viewModel->ResetCommand)
            })
            .Spacing(12.0f)
        })
        .Padding(core::Thickness(28.0f))
        .Spacing(20.0f)
    );
}
