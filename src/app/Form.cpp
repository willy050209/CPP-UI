// filepath: src/app/Form.cpp
/**
 * @file Form.cpp
 * @brief Implements Form desktop window lifecycle, layout fitting, rendering loop, and input handling.
 *        實作 Form 桌面視窗生命週期、內容自適應佈局、渲染迴圈與輸入事件處理。
 */

#include "ui/app/Form.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Navigator.hpp"
#include "ui/app/Page.hpp"
#include "ui/controls/OverlayLayer.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/layout/Grid.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/theme/Theme.hpp"
#include "../rendering/backend/SoftwareRenderContext.hpp"
#include "../rendering/backend/SkiaRenderContext.hpp"
#include "ui/graphics/Bitmap.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace cppui {
namespace app {

Form::Form() {
    SetPadding(core::Thickness(0.0f));
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(theme.Colors().windowBackground);
    m_hasExplicitBackground = false;

    m_overlayLayer = std::make_shared<controls::OverlayLayer>();
    m_overlayLayer->SetWidth(static_cast<float>(m_width));
    m_overlayLayer->SetHeight(static_cast<float>(m_height));
    AddVisualChild(m_overlayLayer);

    // Subscribe to runtime theme changes / 訂閱執行期佈景主題變更通知
    m_themeHandlerId = theme::ThemeManager::Get().AddThemeChangedHandler([this](const theme::Theme& t) -> void {
        if (!m_hasExplicitBackground) {
            SetBackground(t.Colors().windowBackground);
            m_hasExplicitBackground = false;
        }
        ApplyTheme(t);
        InvalidateForm();
    });
}

Form::~Form() {
    const bool wasDisposed = m_isDisposed;
    m_isDisposed = true;
    if (m_themeHandlerId != 0) {
        theme::ThemeManager::Get().RemoveThemeChangedHandler(m_themeHandlerId);
        m_themeHandlerId = 0;
    }
    if (m_window) {
        m_window->SetEventCallback(nullptr);
        m_window->SetPaintCallback(nullptr);
        m_window->Close();
        m_window.reset();
    }
    if (m_renderContext) {
        m_renderContext->Destroy();
        m_renderContext.reset();
    }
    if (m_navigator) {
        m_navigator->HandleOwnerClosed();
        m_navigator.reset();
    }
    if (!wasDisposed) {
        Application::UnregisterForm(this);
    }
}

auto Form::SetTitle(const compat::string_view title) -> void {
    m_title = std::string(title.data(), title.size());
    if (m_window) {
        m_window->SetTitle(m_title);
    }
}

auto Form::SetFormSize(const std::uint32_t width, const std::uint32_t height) -> void {
    m_width = width;
    m_height = height;
    if (m_sizeToContent == SizeToContent::Manual) {
        core::UIElement::SetWidth(static_cast<float>(width));
        core::UIElement::SetHeight(static_cast<float>(height));
    }
    m_overlayLayer->SetWidth(static_cast<float>(width));
    m_overlayLayer->SetHeight(static_cast<float>(height));
    if (m_window) {
        m_window->SetSize(width, height);
        const core::Size fb = m_window->GetFramebufferSize();
        HandleWindowResize(
            static_cast<std::uint32_t>(fb.width),
            static_cast<std::uint32_t>(fb.height)
        );
    }
}

auto Form::SetWidth(const float width) -> void {
    core::UIElement::SetWidth(width);
    const std::uint32_t uWidth = width > 0.0f ? static_cast<std::uint32_t>(width) : 0;
    if (uWidth > 0 && uWidth != m_width) {
        SetFormSize(uWidth, m_height);
    }
}

auto Form::SetHeight(const float height) -> void {
    core::UIElement::SetHeight(height);
    const std::uint32_t uHeight = height > 0.0f ? static_cast<std::uint32_t>(height) : 0;
    if (uHeight > 0 && uHeight != m_height) {
        SetFormSize(m_width, uHeight);
    }
}

auto Form::GetAutoSize() const noexcept -> bool {
    return m_sizeToContent == SizeToContent::WidthAndHeight;
}

auto Form::SetAutoSize(const bool autoSize) -> void {
    SetSizeToContent(autoSize ? SizeToContent::WidthAndHeight : SizeToContent::Manual);
}

auto Form::SetSizeToContent(const SizeToContent mode) -> void {
    m_sizeToContent = mode;
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }
}

auto Form::SetAutoSizeMode(const AutoSizeMode mode) noexcept -> void {
    m_autoSizeMode = mode;
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }
}

auto Form::FitContentSize() -> void {
    if (m_isFittingContent || m_sizeToContent == SizeToContent::Manual) {
        return;
    }

    /// <summary>
    /// RAII re-entrancy guard for content fitting.
    /// 內容自適應重入防護之 RAII 守衛結構。
    /// </summary>
    struct FitGuard final {
        bool& flag;
        explicit FitGuard(bool& f) noexcept : flag(f) { flag = true; }
        ~FitGuard() noexcept { flag = false; }
    };
    const FitGuard guard(m_isFittingContent);

    // Prepare available measurement bounds: current size on manual axis, unconstrained on auto axis
    // 準備可用空間測量邊界 (非自適應軸採用當前尺寸，自適應軸提供未約束大空間)
    const float availW = (m_sizeToContent == SizeToContent::Width || m_sizeToContent == SizeToContent::WidthAndHeight)
                             ? 1000000.0f
                             : static_cast<float>(m_width);
    const float availH = (m_sizeToContent == SizeToContent::Height || m_sizeToContent == SizeToContent::WidthAndHeight)
                             ? 1000000.0f
                             : static_cast<float>(m_height);

    const float savedElemW = core::UIElement::GetWidth();
    const float savedElemH = core::UIElement::GetHeight();

    if (m_sizeToContent == SizeToContent::Width || m_sizeToContent == SizeToContent::WidthAndHeight) {
        core::UIElement::SetWidth(-1.0f);
    }
    if (m_sizeToContent == SizeToContent::Height || m_sizeToContent == SizeToContent::WidthAndHeight) {
        core::UIElement::SetHeight(-1.0f);
    }

    InvalidateMeasure();
    Measure(core::Size(availW, availH));

    const core::Size desired = GetDesiredSize();

    if (m_sizeToContent != SizeToContent::Width && m_sizeToContent != SizeToContent::WidthAndHeight) {
        core::UIElement::SetWidth(savedElemW);
    }
    if (m_sizeToContent != SizeToContent::Height && m_sizeToContent != SizeToContent::WidthAndHeight) {
        core::UIElement::SetHeight(savedElemH);
    }

    std::uint32_t targetW = m_width;
    std::uint32_t targetH = m_height;

    if (m_sizeToContent == SizeToContent::Width || m_sizeToContent == SizeToContent::WidthAndHeight) {
        const float calcW = compat::clamp(std::ceil(desired.width), GetMinWidth(), GetMaxWidth());
        const std::uint32_t newW = static_cast<std::uint32_t>(calcW);
        targetW = (m_autoSizeMode == AutoSizeMode::GrowOnly) ? (std::max)(targetW, newW) : newW;
    }

    if (m_sizeToContent == SizeToContent::Height || m_sizeToContent == SizeToContent::WidthAndHeight) {
        const float calcH = compat::clamp(std::ceil(desired.height), GetMinHeight(), GetMaxHeight());
        const std::uint32_t newH = static_cast<std::uint32_t>(calcH);
        targetH = (m_autoSizeMode == AutoSizeMode::GrowOnly) ? (std::max)(targetH, newH) : newH;
    }

    if (targetW == 0) {
        targetW = 100;
    }
    if (targetH == 0) {
        targetH = 100;
    }

    if (targetW != m_width || targetH != m_height) {
        m_width = targetW;
        m_height = targetH;
        m_overlayLayer->SetWidth(static_cast<float>(targetW));
        m_overlayLayer->SetHeight(static_cast<float>(targetH));
        if (m_window) {
            m_window->SetSize(targetW, targetH);
            HandleWindowResize(targetW, targetH);
        }
    }
}

auto Form::SetContent(std::shared_ptr<core::UIElement> content) -> void {
    controls::ContentControl::SetContent(std::move(content));
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }
}

auto Form::SetContent(const compat::string_view text) -> void {
    controls::ContentControl::SetContent(text);
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }
}

auto Form::SetWindowState(const WindowState state) -> void {
    m_windowState = state;
#if defined(_WIN32)
    if (m_window && m_window->GetNativeHandle()) {
        const HWND hwnd = static_cast<HWND>(m_window->GetNativeHandle());
        if (state == WindowState::Maximized) {
            ::ShowWindow(hwnd, SW_MAXIMIZE);
        } else if (state == WindowState::Minimized) {
            ::ShowWindow(hwnd, SW_MINIMIZE);
        } else {
            ::ShowWindow(hwnd, SW_RESTORE);
        }
    }
#endif
}

auto Form::Show() -> void {
    if (m_isDisposed) {
        return;
    }
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }
    EnsurePlatformWindow();

    if (!m_isLoaded) {
        m_isLoaded = true;
        OnLoad();
    }

#if defined(_WIN32)
    if (m_windowState == WindowState::Maximized) {
        const HWND hwnd = static_cast<HWND>(m_window->GetNativeHandle());
        if (hwnd) {
            ::ShowWindow(hwnd, SW_MAXIMIZE);
        } else {
            m_window->Show();
        }
    } else if (m_windowState == WindowState::Minimized) {
        const HWND hwnd = static_cast<HWND>(m_window->GetNativeHandle());
        if (hwnd) {
            ::ShowWindow(hwnd, SW_MINIMIZE);
        } else {
            m_window->Show();
        }
    } else {
        m_window->Show();
    }
#else
    m_window->Show();
#endif

    if (!m_isShown) {
        m_isShown = true;
        OnShown();
        OnActivated();
    }

    InvalidateForm();

    try {
        Application::RegisterForm(std::static_pointer_cast<Form>(shared_from_this()));
    } catch (...) {
        // Tolerate non-shared_ptr managed instances in unit test environments / 在非 shared_ptr 託管或單元測試環境下容錯
    }
}

auto Form::Hide() -> void {
    if (m_window) {
        m_window->Hide();
    }
    OnDeactivate();
}

auto Form::Close() -> void {
    if (m_isDisposed) {
        return;
    }

    FormClosingEventArgs closingArgs;
    closingArgs.Cancel = false;
    closingArgs.CloseReasonIsUser = true;

    OnFormClosing(closingArgs);
    for (const auto& handler : m_closingHandlers) {
        handler(*this, closingArgs);
    }
    if (!closingArgs.Cancel && m_navigator) {
        m_navigator->HandleOwnerClosing(closingArgs);
    }

    if (closingArgs.Cancel) {
        // User code canceled closing / 使用者程式碼取消關閉操作
        return;
    }

    m_isDisposed = true;
    m_inModalLoop = false;

    if (m_renderContext) {
        m_renderContext->Destroy();
        m_renderContext.reset();
    }

    if (m_window) {
        m_window->SetEventCallback(nullptr);
        m_window->SetPaintCallback(nullptr);
        m_window->Close();
    }

    if (m_navigator) {
        m_navigator->HandleOwnerClosed();
    }

    FormClosedEventArgs closedArgs;
    closedArgs.CloseReasonIsUser = true;

    OnFormClosed(closedArgs);
    for (const auto& handler : m_closedHandlers) {
        handler(*this, closedArgs);
    }

    Application::UnregisterForm(this);
}

auto Form::ShowDialog(std::shared_ptr<Form> owner) -> DialogResult {
    if (owner) {
        owner->SetEnabled(false);
#if defined(_WIN32)
        if (owner->GetPlatformWindow() && owner->GetPlatformWindow()->GetNativeHandle()) {
            ::EnableWindow(static_cast<HWND>(owner->GetPlatformWindow()->GetNativeHandle()), FALSE);
        }
#endif
    }

    Show();
    m_inModalLoop = true;

    while (m_inModalLoop && !m_isDisposed && m_window && !m_window->IsClosed()) {
        Application::DoEvents();
        m_window->WaitEvents(16);
        if (m_dialogResult != DialogResult::None) {
            Close();
            break;
        }
    }

    m_inModalLoop = false;

    if (owner) {
        owner->SetEnabled(true);
#if defined(_WIN32)
        if (owner->GetPlatformWindow() && owner->GetPlatformWindow()->GetNativeHandle()) {
            const HWND ownerHwnd = static_cast<HWND>(owner->GetPlatformWindow()->GetNativeHandle());
            ::EnableWindow(ownerHwnd, TRUE);
            ::SetForegroundWindow(ownerHwnd);
        }
#endif
    }

    return m_dialogResult;
}

auto Form::OnLoad() -> void {}

auto Form::OnShown() -> void {}

auto Form::OnActivated() -> void {}

auto Form::OnDeactivate() -> void {}

auto Form::OnFormClosing(FormClosingEventArgs& /*e*/) -> void {}

auto Form::OnFormClosed(FormClosedEventArgs& /*e*/) -> void {}

auto Form::AddClosingHandler(FormClosingHandler handler) -> void {
    if (handler) {
        m_closingHandlers.push_back(std::move(handler));
    }
}

auto Form::AddClosedHandler(FormClosedHandler handler) -> void {
    if (handler) {
        m_closedHandlers.push_back(std::move(handler));
    }
}

auto Form::InvalidateForm() -> void {
    if (m_isDisposed || (m_window && m_window->IsClosed())) {
        return;
    }
    InvalidateVisual();
    if (m_window) {
        m_window->RequestRedraw();
    }
}

auto Form::CaptureToBitmap() -> std::shared_ptr<graphics::Bitmap> {
    if (m_sizeToContent != SizeToContent::Manual) {
        FitContentSize();
    }

    const std::uint32_t w = m_width > 0 ? m_width : 400;
    const std::uint32_t h = m_height > 0 ? m_height : 300;

    const core::Size avail(static_cast<float>(w), static_cast<float>(h));
    layout::LayoutManager::Get().UpdateLayout(*this, avail);
    m_overlayLayer->SetWidth(avail.width);
    m_overlayLayer->SetHeight(avail.height);
    layout::LayoutManager::Get().UpdateLayout(*m_overlayLayer, avail);
    BringVisualChildToFront(m_overlayLayer.get());

    rendering::SoftwareRenderTarget target;
    target.Resize(w, h);
    target.Clear(GetBackground());

    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);
    Render(dc);

    rendering::DisplayListRenderer renderer;
    renderer.Render(dl, &target);

    return std::make_shared<graphics::Bitmap>(w, h, target.GetPixelSpan());
}

auto Form::GetOverlayLayer() const noexcept -> controls::OverlayLayer* {
    return m_overlayLayer.get();
}

auto Form::GetNavigator() -> Navigator& {
    if (!m_navigator) {
        m_navigator = std::make_unique<Navigator>(this);
    }
    return *m_navigator;
}

auto Form::HasNavigator() const noexcept -> bool {
    return m_navigator != nullptr;
}

auto Form::SetRootPage(std::shared_ptr<Page> page) -> void {
    GetNavigator().SetRootPage(std::move(page));
}

auto Form::EnsurePlatformWindow() -> void {
    if (m_window) {
        return;
    }

    pal::WindowDesc desc;
    desc.title = m_title;
    desc.width = m_width;
    desc.height = m_height;
    desc.resizable = true;
    desc.visible = false;
    desc.centerScreen = (m_startPosition == FormStartPosition::CenterScreen);

    m_window = pal::PlatformWindowFactory::Create(desc);
    const core::Size actualFb = m_window->GetFramebufferSize();
    const float dpiScale = m_window->GetDpiScale();
    const core::Size logSize = m_window->GetSize();
    if (logSize.width > 0.0f && logSize.height > 0.0f) {
        m_width = static_cast<std::uint32_t>(std::round(logSize.width));
        m_height = static_cast<std::uint32_t>(std::round(logSize.height));
        if (m_sizeToContent == SizeToContent::Manual) {
            core::UIElement::SetWidth(logSize.width);
            core::UIElement::SetHeight(logSize.height);
        }
    }

    const std::uint32_t fbW = static_cast<std::uint32_t>(actualFb.width);
    const std::uint32_t fbH = static_cast<std::uint32_t>(actualFb.height);
    if (Application::GetPlatformBackend() == PlatformBackend::Skia) {
        auto skiaCtx = std::make_unique<rendering::SkiaRenderContext>();
        skiaCtx->Init(m_window->GetNativeHandle(), fbW, fbH);
        m_renderContext = std::move(skiaCtx);
    } else {
        m_renderTarget = std::make_unique<rendering::SoftwareRenderTarget>();
        m_renderTarget->Resize(fbW, fbH);
        m_renderTarget->SetDpiScale(dpiScale);
    }
    SetupPlatformEvents();
}

auto Form::SetupPlatformEvents() -> void {
    if (!m_window) {
        return;
    }

    m_window->SetEventCallback([this](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::WindowClose) {
            Close();
            return;
        }

        if (e.type == pal::RawEventType::WindowResize || e.type == pal::RawEventType::DpiChanged) {
            HandleWindowResize(e.window.width, e.window.height);
            return;
        }

        if (m_navigator && m_navigator->HasActiveOverlay() && m_navigator->HandleOverlayRawInput(e)) {
            InvalidateForm();
            return;
        }

        input::InputManager::Get().ProcessRawEvent(*this, e);
        InvalidateForm();
    });

    m_window->SetPaintCallback([this]() -> void {
        RenderFrame();
    });
}

auto Form::RenderFrame() -> void {
    if (m_width == 0 || m_height == 0 || !m_window || m_isDisposed || m_window->IsClosed()) {
        return;
    }

    const core::Size avail(static_cast<float>(m_width), static_cast<float>(m_height));
    layout::LayoutManager::Get().UpdateLayout(*this, avail);
    m_overlayLayer->SetWidth(avail.width);
    m_overlayLayer->SetHeight(avail.height);
    layout::LayoutManager::Get().UpdateLayout(*m_overlayLayer, avail);
    BringVisualChildToFront(m_overlayLayer.get());

    const core::Size fbSize = m_window->GetFramebufferSize();
    const std::uint32_t fbW = static_cast<std::uint32_t>(fbSize.width);
    const std::uint32_t fbH = static_cast<std::uint32_t>(fbSize.height);
    if (fbW == 0 || fbH == 0) {
        return;
    }
    const float dpiScale = m_window->GetDpiScale();

    if (Application::GetPlatformBackend() == PlatformBackend::Skia) {
        if (!m_renderContext) {
            auto skiaCtx = std::make_unique<rendering::SkiaRenderContext>();
            skiaCtx->Init(m_window->GetNativeHandle(), fbW, fbH);
            m_renderContext = std::move(skiaCtx);
        } else {
            m_renderContext->Resize(fbW, fbH);
        }
        auto* const target = m_renderContext->BeginFrame();
        if (target) {
            target->SetDpiScale(dpiScale);
            target->Clear(GetBackground());
            m_frameDisplayList.Clear();
            m_frameDisplayList.BeginRecord();
            rendering::DrawingContext dc(m_frameDisplayList);
            Render(dc);
            m_frameDisplayList.EndRecord();
            m_renderer.Render(m_frameDisplayList, target);
            m_frameDisplayList.Clear();
        }
        m_renderContext->EndFrame();
        if (target && target->GetPixelBuffer()) {
            const std::uint32_t targetW = target->GetWidth();
            const std::uint32_t targetH = target->GetHeight();
            if (targetW > 0 && targetH > 0) {
                m_window->PresentFramebuffer(
                    compat::span<const std::uint32_t>(
                        target->GetPixelBuffer(),
                        static_cast<std::size_t>(targetW) * static_cast<std::size_t>(targetH)
                    ),
                    targetW,
                    targetH);
            }
        }
    } else {
        if (!m_renderTarget) {
            auto swTarget = std::make_unique<rendering::SoftwareRenderTarget>();
            swTarget->Resize(fbW, fbH);
            m_renderTarget = std::move(swTarget);
        } else if (m_renderTarget->GetWidth() != fbW || m_renderTarget->GetHeight() != fbH) {
            m_renderTarget->Resize(fbW, fbH);
        }

        m_renderTarget->SetDpiScale(dpiScale);
        m_renderTarget->Clear(GetBackground());
        m_frameDisplayList.Clear();
        m_frameDisplayList.BeginRecord();
        rendering::DrawingContext dc(m_frameDisplayList);
        Render(dc);
        m_frameDisplayList.EndRecord();
        m_renderer.Render(m_frameDisplayList, m_renderTarget.get());
        m_frameDisplayList.Clear();

        m_window->PresentFramebuffer(
            m_renderTarget->GetPixelSpan(),
            m_renderTarget->GetWidth(),
            m_renderTarget->GetHeight());
    }
}

auto Form::HandleWindowResize(const std::uint32_t width, const std::uint32_t height) -> void {
    const float dpiScale = m_window ? m_window->GetDpiScale() : 1.0f;
    const float logW = (dpiScale > 0.0f) ? (static_cast<float>(width) / dpiScale) : static_cast<float>(width);
    const float logH = (dpiScale > 0.0f) ? (static_cast<float>(height) / dpiScale) : static_cast<float>(height);

    m_width = static_cast<std::uint32_t>(std::round(logW));
    m_height = static_cast<std::uint32_t>(std::round(logH));
    if (m_sizeToContent == SizeToContent::Manual) {
        core::UIElement::SetWidth(logW);
        core::UIElement::SetHeight(logH);
    }
    m_overlayLayer->SetWidth(logW);
    m_overlayLayer->SetHeight(logH);
    if (m_renderContext) {
        m_renderContext->Resize(width, height);
    }
    if (m_renderTarget) {
        m_renderTarget->Resize(width, height);
        m_renderTarget->SetDpiScale(dpiScale);
    }
    InvalidateMeasure();
    InvalidateForm();
}

} // namespace app
} // namespace cppui
