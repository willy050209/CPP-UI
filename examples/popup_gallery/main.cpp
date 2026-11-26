// filepath: examples/popup_gallery/main.cpp
/**
 * @file main.cpp
 * @brief CPPUI Popup & Floating Controls Gallery showcasing OverlayLayer, Popup,
 *        ToolTip, ContextMenu, and ComboBox with Auto-Flip and Light-Dismiss.
 *        CPPUI 彈出層與浮動控制項展示庫 (Popup Gallery)，
 *        展示 OverlayLayer、Popup、ToolTip、ContextMenu 與 ComboBox 之智慧定位、自動邊界翻轉及外部點擊收合。
 */

#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/Button.hpp"
#include "ui/controls/ComboBox.hpp"
#include "ui/controls/ContextMenu.hpp"
#include "ui/controls/MenuItem.hpp"
#include "ui/controls/Separator.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/controls/ToolTip.hpp"
#include "ui/controls/ToolTipService.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace {

/// <summary>
/// Popup showcase window integrating interactive ToolTip, ContextMenu, and ComboBox demos.
/// 彈出層展示視窗 (PopupGalleryForm)，整合展示 ToolTip、ContextMenu 與 ComboBox 的互動操作。
/// </summary>
class PopupGalleryForm : public cppui::app::Form {
public:
    /// <summary>
    /// Constructs PopupGalleryForm, configures window geometry, and initializes controls.
    /// 建構子，初始化視窗與控制項。
    /// </summary>
    PopupGalleryForm() {
        SetTitle("CPPUI 彈出層與浮動控制項展示 (Popup & Floating Controls Gallery)");
        SetFormSize(820, 680);
        SetAutoSize(true);
        SetAutoSizeMode(cppui::app::AutoSizeMode::GrowOnly);
        SetStartPosition(cppui::app::FormStartPosition::CenterScreen);

        BuildUI();
    }

    /// <summary>
    /// Default virtual destructor.
    /// 預設虛擬解構子。
    /// </summary>
    ~PopupGalleryForm() override = default;

private:
    /// <summary>
    /// Builds the gallery UI layout and binds popup interaction handlers.
    /// 構建展示介面與事件綁定。
    /// </summary>
    auto BuildUI() -> void {
        namespace controls = cppui::controls;
        namespace core = cppui::core;
        namespace layout = cppui::layout;
        namespace themeNs = cppui::theme;

        const auto& theme = themeNs::ThemeManager::Get().GetCurrentTheme();
        const auto& colors = theme.Colors();
        const auto& metrics = theme.Metrics();

        auto rootBorder = std::make_shared<layout::Border>();
        rootBorder->SetBackground(colors.windowBackground);
        rootBorder->SetBorderBrush(colors.surfaceBorder);
        rootBorder->SetBorderThickness(metrics.borderThicknessDefault);
        rootBorder->SetPadding(core::Thickness(24.0f, 20.0f, 24.0f, 20.0f));

        auto mainStack = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
        mainStack->SetSpacing(16.0f);

        // 1. Header and theme switcher / 1. 標頭與主題切換
        auto headerStack = std::make_shared<layout::StackPanel>(layout::Orientation::Horizontal);
        headerStack->SetSpacing(12.0f);

        auto titleBlock = std::make_shared<controls::TextBlock>("浮動彈出層展示 (Popup Gallery)");
        titleBlock->SetFontSize(20.0f);
        titleBlock->SetForeground(colors.textPrimary);
        titleBlock->SetWidth(450.0f);
        headerStack->AddChild(titleBlock);

        auto themeBtn = std::make_shared<controls::Button>("切換主題 (Dark / Light)");
        themeBtn->SetWidth(200.0f);
        themeBtn->SetHeight(32.0f);
        themeBtn->OnClick([]() -> void {
            const auto currentMode = themeNs::ThemeManager::Get().GetCurrentTheme().GetMode();
            if (currentMode == themeNs::ThemeMode::Dark) {
                themeNs::ThemeManager::Get().SetThemeMode(themeNs::ThemeMode::Light);
            } else {
                themeNs::ThemeManager::Get().SetThemeMode(themeNs::ThemeMode::Dark);
            }
        });
        headerStack->AddChild(themeBtn);

        mainStack->AddChild(headerStack);

        // 2. Status feedback text line / 2. 狀態回饋文字列
        m_statusText = std::make_shared<controls::TextBlock>("目前狀態：請操作下方控制項體驗浮層效果。");
        m_statusText->SetFontSize(13.0f);
        m_statusText->SetForeground(colors.textSecondary);
        mainStack->AddChild(m_statusText);

        auto sep1 = std::make_shared<controls::Separator>();
        mainStack->AddChild(sep1);

        // 3. ToolTip hover showcase / 3. ToolTip 懸停提示展示
        auto ttHeader = std::make_shared<controls::TextBlock>("1. 懸停提示 (ToolTip & ToolTipService)");
        ttHeader->SetFontSize(15.0f);
        ttHeader->SetForeground(colors.textPrimary);
        mainStack->AddChild(ttHeader);

        auto ttRow = std::make_shared<layout::StackPanel>(layout::Orientation::Horizontal);
        ttRow->SetSpacing(16.0f);

        auto btnTt1 = std::make_shared<controls::Button>("懸停以檢視提示 1");
        btnTt1->SetWidth(180.0f);
        btnTt1->SetHeight(32.0f);
        controls::ToolTipService::SetToolTip(btnTt1.get(), "這是標準的 ToolTip 浮層提示訊息！");
        ttRow->AddChild(btnTt1);

        auto btnTt2 = std::make_shared<controls::Button>("多行詳細提示 2");
        btnTt2->SetWidth(180.0f);
        btnTt2->SetHeight(32.0f);
        controls::ToolTipService::SetToolTip(
            btnTt2.get(),
            "支援智慧邊界翻轉與自適應主題對比色的 ToolTip。\n點擊視窗任意處或移開滑鼠即可自動隱藏。");
        ttRow->AddChild(btnTt2);

        mainStack->AddChild(ttRow);

        auto sep2 = std::make_shared<controls::Separator>();
        mainStack->AddChild(sep2);

        // 4. ContextMenu and nested submenu showcase / 4. ContextMenu 右鍵選單與 Submenu 展示
        auto cmHeader = std::make_shared<controls::TextBlock>("2. 右鍵選單與巢狀次級選單 (ContextMenu & Submenu)");
        cmHeader->SetFontSize(15.0f);
        cmHeader->SetForeground(colors.textPrimary);
        mainStack->AddChild(cmHeader);

        auto cmRow = std::make_shared<layout::StackPanel>(layout::Orientation::Horizontal);
        cmRow->SetSpacing(16.0f);

        auto btnMenu = std::make_shared<controls::Button>("在此按鈕按右鍵開啟上下文選單");
        btnMenu->SetWidth(280.0f);
        btnMenu->SetHeight(36.0f);

        // Build ContextMenu items / 構建 ContextMenu
        auto contextMenu = std::make_shared<controls::ContextMenu>();

        auto itemNew = std::make_shared<controls::MenuItem>("新增檔案 (New File)");
        itemNew->SetInputGestureText("Ctrl+N");
        itemNew->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：觸發 [新增檔案]");
        });
        contextMenu->AddMenuItem(itemNew);

        auto itemOpen = std::make_shared<controls::MenuItem>("開啟檔案 (Open...)");
        itemOpen->SetInputGestureText("Ctrl+O");
        itemOpen->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：觸發 [開啟檔案]");
        });
        contextMenu->AddMenuItem(itemOpen);

        // Nested submenu / 次級選單 (Submenu)
        auto itemExport = std::make_shared<controls::MenuItem>("匯出為 (Export)");
        auto itemPng = std::make_shared<controls::MenuItem>("PNG 點陣圖");
        itemPng->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：匯出格式 -> [PNG 點陣圖]");
        });
        auto itemSvg = std::make_shared<controls::MenuItem>("SVG 向量圖");
        itemSvg->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：匯出格式 -> [SVG 向量圖]");
        });
        auto itemPdf = std::make_shared<controls::MenuItem>("PDF 文件");
        itemPdf->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：匯出格式 -> [PDF 文件]");
        });
        itemExport->AddMenuItem(itemPng);
        itemExport->AddMenuItem(itemSvg);
        itemExport->AddMenuItem(itemPdf);
        contextMenu->AddMenuItem(itemExport);

        auto itemExit = std::make_shared<controls::MenuItem>("關閉選單 (Exit)");
        itemExit->AddClickHandler([this](controls::MenuItem&) -> void {
            UpdateStatus("選單操作：點擊 [關閉選單]");
        });
        contextMenu->AddMenuItem(itemExit);

        // Attach ContextMenu to button / 綁定至按鈕右鍵
        controls::ContextMenuService::SetContextMenu(btnMenu.get(), contextMenu);
        cmRow->AddChild(btnMenu);

        mainStack->AddChild(cmRow);

        auto sep3 = std::make_shared<controls::Separator>();
        mainStack->AddChild(sep3);

        // 5. ComboBox dropdown with boundary auto-flip / 5. ComboBox 下拉選單展示
        auto cbHeader = std::make_shared<controls::TextBlock>("3. 下拉選單 (ComboBox) 與智慧邊界防溢出 (Auto-Flip)");
        cbHeader->SetFontSize(15.0f);
        cbHeader->SetForeground(colors.textPrimary);
        mainStack->AddChild(cbHeader);

        auto cbRow = std::make_shared<layout::StackPanel>(layout::Orientation::Horizontal);
        cbRow->SetSpacing(20.0f);

        auto cbLabel1 = std::make_shared<controls::TextBlock>("編譯標準：");
        cbLabel1->SetWidth(80.0f);
        cbRow->AddChild(cbLabel1);

        auto comboStd = std::make_shared<controls::ComboBox>();
        comboStd->SetWidth(160.0f);
        comboStd->SetHeight(32.0f);
        comboStd->AddItem("ISO C++14");
        comboStd->AddItem("ISO C++17");
        comboStd->AddItem("ISO C++20");
        comboStd->AddItem("ISO C++23");
        comboStd->SetSelectedIndex(2);
        comboStd->AddSelectionChangedHandler([this](controls::ComboBox&, const std::int32_t index) -> void {
            static constexpr std::array<compat::string_view, 4> s_names = {
                "ISO C++14", "ISO C++17", "ISO C++20", "ISO C++23"
            };
            if (index >= 0 && static_cast<std::size_t>(index) < s_names.size()) {
                UpdateStatus("下拉選取變更：編譯標準 -> " + std::string(s_names[static_cast<std::size_t>(index)]));
            }
        });
        cbRow->AddChild(comboStd);

        mainStack->AddChild(cbRow);

        // Bottom-anchored ComboBox verifying upward Auto-Flip / 置底 ComboBox (測試向下空間不足時自動向上展開)
        auto bottomSection = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
        bottomSection->SetSpacing(8.0f);

        auto cbLabel2 = std::make_shared<controls::TextBlock>("視窗底部下拉測試 (向下空間不足時自動向上展開)：");
        cbLabel2->SetForeground(colors.textSecondary);
        bottomSection->AddChild(cbLabel2);

        auto comboBottom = std::make_shared<controls::ComboBox>();
        comboBottom->SetWidth(260.0f);
        comboBottom->SetHeight(32.0f);
        comboBottom->AddItem("最佳化等級: -O0 (無最佳化)");
        comboBottom->AddItem("最佳化等級: -O2 (生產發布)");
        comboBottom->AddItem("最佳化等級: -O3 (極限效能)");
        comboBottom->AddItem("最佳化等級: -Oz (體積最小化)");
        comboBottom->SetSelectedIndex(1);
        comboBottom->AddSelectionChangedHandler([this](controls::ComboBox&, const std::int32_t index) -> void {
            UpdateStatus("置底選單變更：索引 " + compat::to_string(index));
        });
        bottomSection->AddChild(comboBottom);

        mainStack->AddChild(bottomSection);

        rootBorder->SetChild(mainStack);
        SetContent(rootBorder);
    }

    /// <summary>
    /// Updates the status feedback TextBlock message.
    /// 更新狀態列字串。
    /// </summary>
    /// <param name="msg">Status message string view. / 狀態訊息字串視圖。</param>
    auto UpdateStatus(const compat::string_view msg) -> void {
        if (m_statusText) {
            m_statusText->SetText(msg);
        }
    }

    // Status feedback TextBlock / 狀態回饋文字區塊
    std::shared_ptr<cppui::controls::TextBlock> m_statusText;
};

} // namespace

/// <summary>
/// Application entry point launching PopupGalleryForm.
/// 應用程式進入點，啟動 PopupGalleryForm。
/// </summary>
/// <param name="argc">Argument count (unused). / 引數個數（未使用）。</param>
/// <param name="argv">Argument vector (unused). / 引數字串陣列（未使用）。</param>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    auto form = std::make_shared<PopupGalleryForm>();
    return cppui::app::Application::Run(form);
}
