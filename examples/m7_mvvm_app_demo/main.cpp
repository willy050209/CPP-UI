// filepath: examples/m7_mvvm_app_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 7 demo illustrating Application host builder, IoC DI, Form lifecycle, and MVVM patterns.
 *        Milestone 7 展示範例，示範 Application 宿主建構器、IoC 相依性注入、Form 生命週期與 MVVM 架構。
 */

#include "compat/Compat.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Form.hpp"
#include "ui/dsl/Fluent.hpp"
#include "ui/mvvm/RelayCommand.hpp"
#include "ui/mvvm/ViewModelBase.hpp"
#include "ui/reactive/Signal.hpp"
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace m7_demo {

// =============================================================================
// 1. Domain Service Interface & Implementation for IoC / 1. 領域服務介面與實作
// =============================================================================

/// <summary>
/// Abstraction for querying weather reports by city name.
/// 依城市名稱查詢天氣報告之抽象介面。
/// </summary>
class IWeatherService {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IWeatherService() = default;

    /// <summary>
    /// Retrieves a formatted weather report for the requested city.
    /// 取得指定城市之格式化天氣資訊報告。
    /// </summary>
    /// <param name="city">Target city name string view. / 目標城市名稱字串視圖。</param>
    /// <returns>Formatted weather report string. / 格式化天氣報告字串。</returns>
    virtual auto GetWeatherReport(compat::string_view city) -> std::string = 0;
};

/// <summary>
/// Simulated weather service tracking query counts.
/// 模擬天氣查詢服務實作，記錄累計查詢次數。
/// </summary>
class WeatherService : public IWeatherService {
public:
    /// <summary>
    /// Returns a simulated weather report and increments the query counter.
    /// 回傳模擬天氣報告並遞增查詢計數器。
    /// </summary>
    /// <param name="city">Target city name string view. / 目標城市名稱字串視圖。</param>
    /// <returns>Formatted weather report string. / 格式化天氣報告字串。</returns>
    auto GetWeatherReport(const compat::string_view city) -> std::string override {
        m_queryCount++;
        std::string c(city.data(), city.size());
        if (c.empty()) {
            c = "Taipei";
        }
        return c + " - 晴時多雲 26°C (查詢次數: " + compat::to_string(m_queryCount) + ")";
    }

private:
    // Accumulated weather query count / 累計天氣查詢次數
    std::int32_t m_queryCount{0};
};

// =============================================================================
// 2. ViewModel with ViewModelBase, RelayCommand, and Signals / 2. 視圖模型
// =============================================================================

/// <summary>
/// Dashboard ViewModel coordinating counter state, weather service calls, and UI commands.
/// 儀表板視圖模型，協調計數器狀態、天氣服務呼叫與介面命令繫結。
/// </summary>
class DashboardViewModel : public cppui::mvvm::ViewModelBase {
public:
    /// <summary>
    /// Constructs DashboardViewModel with injected IWeatherService dependency.
    /// 建構 DashboardViewModel 並注入 IWeatherService 依賴。
    /// </summary>
    /// <param name="weatherService">Weather service shared pointer (must not be null). / 天氣服務智慧指標（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when weatherService is null. / 當 weatherService 為空指標時擲出。</exception>
    explicit DashboardViewModel(std::shared_ptr<IWeatherService> weatherService)
        : m_weatherService(std::move(weatherService)) {
        if (!m_weatherService) {
            throw std::invalid_argument("weatherService must not be null");
        }

        // Bind RelayCommand actions / 綁定指令動作 (RelayCommand)
        IncrementCommand = std::make_shared<cppui::mvvm::RelayCommand>([this]() -> void {
            Counter = Counter.Get() + 1;
            StatusMessage = "計數器已更新為: " + compat::to_string(Counter.Get());
        });

        ResetCommand = std::make_shared<cppui::mvvm::RelayCommand>(
            [this]() -> void {
                Counter = 0;
                StatusMessage = "計數器已歸零！";
            },
            [this]() -> bool {
                return Counter.Get() > 0;
            });

        FetchWeatherCommand = std::make_shared<cppui::mvvm::RelayCommand>([this]() -> void {
            if (m_weatherService) {
                WeatherReport = m_weatherService->GetWeatherReport(CityName.Get());
                StatusMessage = "已成功擷取天氣資料！";
            }
        });

        // Subscribe to Counter updates to refresh ResetCommand CanExecute state / 監聽 Counter 改變以更新 ResetCommand 狀態
        Counter.Subscribe([this](const std::int32_t) -> void {
            ResetCommand->NotifyCanExecuteChanged();
        });
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~DashboardViewModel() override = default;

    // Reactive counter signal / 響應式計數器信號
    cppui::reactive::Signal<std::int32_t> Counter{0};
    // Target city name signal / 目標城市名稱信號
    cppui::reactive::Signal<std::string> CityName{"Taipei"};
    // Weather report display signal / 天氣報告顯示信號
    cppui::reactive::Signal<std::string> WeatherReport{"點擊按鈕查詢天氣..."};
    // Footer status message signal / 底部狀態列訊息信號
    cppui::reactive::Signal<std::string> StatusMessage{"歡迎體驗 CPPUI M7 現代化 Application 與 MVVM 架構！"};

    // Increment counter command / 遞增計數器命令
    std::shared_ptr<cppui::mvvm::RelayCommand> IncrementCommand;
    // Reset counter command / 歸零重設計數器命令
    std::shared_ptr<cppui::mvvm::RelayCommand> ResetCommand;
    // Fetch weather report command / 查詢天氣資訊命令
    std::shared_ptr<cppui::mvvm::RelayCommand> FetchWeatherCommand;

private:
    // Injected weather service / 注入之天氣服務
    std::shared_ptr<IWeatherService> m_weatherService;
};

// =============================================================================
// 3. Form View with Fluent DSL, Command Binding, and Lifecycle / 3. 視窗表單
// =============================================================================

/// <summary>
/// Main dashboard window showcasing Fluent DSL layout, command binding, and Form lifecycle hooks.
/// 主儀表板視窗表單，展示 Fluent DSL 排版、命令繫結與 Form 生命週期事件。
/// </summary>
class MainDashboardForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs MainDashboardForm bound to the injected DashboardViewModel.
    /// 建構 MainDashboardForm 並繫結注入之 DashboardViewModel。
    /// </summary>
    /// <param name="vm">Dashboard ViewModel shared pointer (must not be null). / 儀表板視圖模型（不可為空）。</param>
    /// <exception cref="std::invalid_argument">Thrown when vm is null. / 當 vm 為空指標時擲出。</exception>
    explicit MainDashboardForm(std::shared_ptr<DashboardViewModel> vm)
        : m_vm(std::move(vm)) {
        namespace app = cppui::app;
        namespace core = cppui::core;
        namespace dsl = cppui::dsl;
        namespace layout = cppui::layout;
        namespace text = cppui::text;

        if (!m_vm) {
            throw std::invalid_argument("vm must not be null");
        }

        SetTitle("CPPUI M7 - Modern Application & MVVM Architecture Showcase");
        SetFormSize(1024, 700);
        SetStartPosition(app::FormStartPosition::CenterScreen);
        SetDataContext(m_vm);

        // Declare window UI via Fluent RAD DSL / 使用 Fluent RAD DSL 宣告視窗介面
        SetContent(
            dsl::Border(
                dsl::VStack({
                    // Header banner / Header 橫幅
                    dsl::Border(
                        dsl::HStack({
                            dsl::Label("CPPUI M7")
                                .FontSize(22.0f)
                                .FontWeight(text::FontWeight::Bold)
                                .Foreground(core::Color(255, 255, 255, 255)),
                            dsl::Label("Application.Run + Form Lifecycle + MVVM & IoC Container")
                                .FontSize(13.0f)
                                .Foreground(core::Color(140, 175, 225, 255))
                                .Margin(14.0f, 6.0f, 0.0f, 0.0f)
                        })
                    )
                    .Background(core::Color(26, 30, 42, 255))
                    .BorderBrush(core::Color(45, 54, 75, 255))
                    .BorderThickness(0.0f, 0.0f, 0.0f, 1.0f)
                    .Padding(24.0f, 16.0f),

                    // Main workspace Grid / 主工作區
                    dsl::Grid({
                        // Col 0: MVVM counter and command binding / 左側卡片: MVVM 計數器與指令綁定
                        dsl::Border(
                            dsl::VStack({
                                dsl::Label("MVVM 響應式狀態 (ViewModel)")
                                    .FontSize(16.0f)
                                    .FontWeight(text::FontWeight::SemiBold)
                                    .Foreground(core::Color(230, 240, 255, 255)),

                                dsl::Label("計數器數值: 0")
                                    .FontSize(20.0f)
                                    .FontWeight(text::FontWeight::Bold)
                                    .Foreground(core::Color(80, 220, 140, 255))
                                    .Margin(0.0f, 8.0f)
                                    .BindText(m_vm->Counter, [](const std::int32_t val) -> std::string {
                                        return "計數器數值: " + compat::to_string(val);
                                    }),

                                dsl::HStack({
                                    dsl::Button("+1 增加 (Increment)")
                                        .Width(170.0f)
                                        .Height(36.0f)
                                        .Background(core::Color(40, 115, 210, 255))
                                        .Foreground(core::Color(255, 255, 255, 255))
                                        .CornerRadius(4.0f)
                                        .Command(m_vm->IncrementCommand),

                                    dsl::Button("歸零 (Reset)")
                                        .Width(130.0f)
                                        .Height(36.0f)
                                        .Background(core::Color(180, 50, 60, 255))
                                        .Foreground(core::Color(255, 255, 255, 255))
                                        .CornerRadius(4.0f)
                                        .Command(m_vm->ResetCommand)
                                }).Spacing(12.0f)
                            }).Spacing(10.0f)
                        )
                        .Row(0).Column(0)
                        .Background(core::Color(22, 25, 34, 255))
                        .BorderBrush(core::Color(42, 48, 65, 255))
                        .BorderThickness(1.0f)
                        .CornerRadius(8.0f)
                        .Padding(20.0f)
                        .Margin(16.0f),

                        // Col 1: IoC injected weather service / 右側卡片: IoC 依賴注入天氣服務
                        dsl::Border(
                            dsl::VStack({
                                dsl::Label("依賴反轉服務 (IoC Service)")
                                    .FontSize(16.0f)
                                    .FontWeight(text::FontWeight::SemiBold)
                                    .Foreground(core::Color(230, 240, 255, 255)),

                                dsl::Label("天氣資訊查詢結果:")
                                    .FontSize(13.0f)
                                    .Foreground(core::Color(160, 175, 195, 255)),

                                dsl::Label("點擊按鈕查詢天氣...")
                                    .FontSize(15.0f)
                                    .FontWeight(text::FontWeight::Medium)
                                    .Foreground(core::Color(240, 190, 80, 255))
                                    .Margin(0.0f, 6.0f)
                                    .BindText(m_vm->WeatherReport, [](const std::string& rep) -> std::string {
                                        return rep;
                                    }),

                                dsl::Button("查詢天氣 (Fetch Weather)")
                                    .Width(200.0f)
                                    .Height(36.0f)
                                    .Background(core::Color(50, 130, 90, 255))
                                    .Foreground(core::Color(255, 255, 255, 255))
                                    .CornerRadius(4.0f)
                                    .Command(m_vm->FetchWeatherCommand)
                            }).Spacing(10.0f)
                        )
                        .Row(0).Column(1)
                        .Background(core::Color(22, 25, 34, 255))
                        .BorderBrush(core::Color(42, 48, 65, 255))
                        .BorderThickness(1.0f)
                        .CornerRadius(8.0f)
                        .Padding(20.0f)
                        .Margin(16.0f)
                    })
                    .Height(480.0f),

                    // Footer status bar bound to ViewModel / Footer 狀態列 (自動雙向綁定 ViewModel)
                    dsl::Border(
                        dsl::Label("狀態: 系統準備就緒")
                            .FontSize(12.0f)
                            .FontFamily("Consolas")
                            .Foreground(core::Color(140, 165, 205, 255))
                            .BindText(m_vm->StatusMessage, [](const std::string& msg) -> std::string {
                                return "狀態: " + msg;
                            })
                    )
                    .Background(core::Color(18, 20, 28, 255))
                    .BorderBrush(core::Color(36, 42, 58, 255))
                    .BorderThickness(0.0f, 1.0f, 0.0f, 0.0f)
                    .Padding(20.0f, 10.0f)
                })
            )
            .Background(core::Color(15, 17, 24, 255))
            .Get()
        );

        // Configure main Grid column and row definitions / 設定主 Grid 的欄列定義 (左右各佔 1 Star)
        if (auto* const vstack = dynamic_cast<layout::StackPanel*>(GetContent().get())) {
            if (vstack->GetChildren().size() >= 2) {
                if (const auto mainGrid = std::dynamic_pointer_cast<layout::Grid>(vstack->GetChildren()[1])) {
                    mainGrid->AddColumn(layout::GridLength::Star(1.0f));
                    mainGrid->AddColumn(layout::GridLength::Star(1.0f));
                    mainGrid->AddRow(layout::GridLength::Star(1.0f));
                }
            }
        }
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~MainDashboardForm() override = default;

    /// <summary>
    /// Form load lifecycle callback.
    /// 視窗載入生命週期回呼。
    /// </summary>
    auto OnLoad() -> void override {
        Form::OnLoad();
        compat::println("[Lifecycle] MainDashboardForm::OnLoad() 觸發！視窗即將呈現。");
    }

    /// <summary>
    /// Form shown lifecycle callback.
    /// 視窗顯示完成生命週期回呼。
    /// </summary>
    auto OnShown() -> void override {
        Form::OnShown();
        compat::println("[Lifecycle] MainDashboardForm::OnShown() 觸發！視窗已呈現於螢幕。");
    }

    /// <summary>
    /// Form closing lifecycle callback.
    /// 視窗即將關閉生命週期回呼。
    /// </summary>
    /// <param name="e">Closing event arguments. / 視窗關閉事件參數。</param>
    auto OnFormClosing(cppui::app::FormClosingEventArgs& e) -> void override {
        Form::OnFormClosing(e);
        compat::println("[Lifecycle] MainDashboardForm::OnFormClosing() 觸發！");
    }

    /// <summary>
    /// Form closed lifecycle callback.
    /// 視窗已關閉生命週期回呼。
    /// </summary>
    /// <param name="e">Closed event arguments. / 視窗已關閉事件參數。</param>
    auto OnFormClosed(cppui::app::FormClosedEventArgs& e) -> void override {
        Form::OnFormClosed(e);
        compat::println("[Lifecycle] MainDashboardForm::OnFormClosed() 觸發！視窗已關閉。");
    }

private:
    // Bound dashboard ViewModel / 繫結之儀表板視圖模型
    std::shared_ptr<DashboardViewModel> m_vm;
};

} // namespace m7_demo

// =============================================================================
// 4. Entry Point (Host DI & Application::Run) / 4. 程式進入點
// =============================================================================

/// <summary>
/// Application entry point configuring DI container and launching MainDashboardForm.
/// 應用程式進入點，組態 DI 容器並啟動 MainDashboardForm。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace appNs = cppui::app;
    namespace ioc = cppui::ioc;

    compat::println("==================================================");
    compat::println(" CPPUI Milestone 7: Application & MVVM Demo");
    compat::println("==================================================");

    // Create modern application Generic Host Builder / 建立現代化應用程式建構器
    auto builder = appNs::Application::CreateBuilder();

    // 1. Register service (IoC Dependency Injection) / 1. 註冊服務
    builder.Services().AddSingleton<m7_demo::IWeatherService, m7_demo::WeatherService>();

    // 2. Register ViewModel via transient factory / 2. 註冊 ViewModel (Transient 工廠注入)
    builder.Services().AddTransient<m7_demo::DashboardViewModel>(
        [](ioc::IServiceProvider& sp) -> std::shared_ptr<m7_demo::DashboardViewModel> {
            auto weatherSvc = sp.GetRequiredService<m7_demo::IWeatherService>();
            return std::make_shared<m7_demo::DashboardViewModel>(weatherSvc);
        });

    // 3. Register main Form / 3. 註冊 Form 主表單
    builder.Services().AddTransient<m7_demo::MainDashboardForm>(
        [](ioc::IServiceProvider& sp) -> std::shared_ptr<m7_demo::MainDashboardForm> {
            auto vm = sp.GetRequiredService<m7_demo::DashboardViewModel>();
            return std::make_shared<m7_demo::MainDashboardForm>(vm);
        });

    // 4. Build host and run main form / 4. 構建 Host 並啟動應用程式
    auto app = builder.Build();
    return app.Run<m7_demo::MainDashboardForm>();
}
