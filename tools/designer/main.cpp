// filepath: tools/designer/main.cpp
/**
 * @file main.cpp
 * @brief Entry point for the official standalone CPPUI visual form designer tool.
 *        CPPUI 官方獨立視覺化表單設計器進入點。
 */

#include "DesignerMainWindow.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/preview/CodePreviewWindow.hpp"
#include "ui/designer/preview/LiveFormRunner.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <memory>
#include <string>

/// <summary>
/// Application entry point supporting --live-run, --preview-code, and --dump-layout CLI modes.
/// 應用程式進入點，支援 --live-run、--preview-code 與 --dump-layout 命令列模式。
/// </summary>
/// <param name="argc">Argument count. / 引數數量。</param>
/// <param name="argv">Argument vector. / 引數陣列。</param>
/// <returns>Process exit code. / 程序結束碼。</returns>
int main(int argc, char* argv[]) {
    const auto mainWindow = std::make_shared<cppui::designer::tool::DesignerMainWindow>();

    // Launch live preview form directly via --live-run for screenshots and CI verification
    // 支援 --live-run 引數直接啟動真實表單試運行視窗（方便截圖與 CI 自動化驗證）
    if (argc > 1 && compat::string_view(argv[1]) == "--live-run") {
        const auto liveForm = cppui::designer::preview::LiveFormRunner::CreateForm(mainWindow->GetDocument());
        if (liveForm) {
            liveForm->SetTitle("【試運行 (Live Run)】" + mainWindow->GetDocument().GetSettings().className);
            return cppui::app::Application::Run(liveForm);
        }
    }

    // Launch standalone syntax-highlighted code preview window via --preview-code
    // 支援 --preview-code 引數直接啟動獨立語法高亮代碼預覽視窗
    if (argc > 1 && compat::string_view(argv[1]) == "--preview-code") {
        const auto codeWin = std::make_shared<cppui::designer::preview::CodePreviewWindow>(&mainWindow->GetDocument());
        return cppui::app::Application::Run(codeWin);
    }

    // Dump designer window layout to bitmap via --dump-layout
    // 支援 --dump-layout 引數輸出設計器版面截圖
    if (argc > 1 && compat::string_view(argv[1]) == "--dump-layout") {
        const std::string outPath = (argc > 2) ? argv[2] : "designer_dump.bmp";
        if (argc > 3 && compat::string_view(argv[3]) == "--resize") {
            mainWindow->SetFormSize(1280, 729);
        }
        const auto bmp = mainWindow->CaptureToBitmap();
        if (bmp) {
            const bool ok = bmp->Save(outPath);
            compat::println("Captured to {}: {}", outPath, ok ? "SUCCESS" : "FAILED");
        }
        return 0;
    }

    return cppui::app::Application::Run(mainWindow);
}
