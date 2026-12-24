// filepath: include/ui/app/NavigationTypes.hpp
/**
 * @file NavigationTypes.hpp
 * @brief Declares presentation modes, navigation options, and lifecycle event argument types
 *        for decoupled Page and Form navigation.
 *        宣告解耦 Page 與 Form 導覽所需之呈現模式、導覽選項與生命週期事件參數型別。
 */

#pragma once

#include <cstdint>
#include <string>
#include "compat/Compat.hpp"
#include "ui/app/FormEventArgs.hpp"
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace app {

/// <summary>
/// Controls how a Page is presented relative to the caller's host Form.
/// 控制 Page 相對於呼叫端宿主視窗之呈現方式。
/// </summary>
enum class PresentationMode : std::uint8_t {
    Push,         // Push onto the host Form's back stack and cover the current view / 推入返回堆疊並覆蓋當前畫面
    Replace,      // Replace the current view without adding to the back stack / 替換目前畫面且不保留於返回堆疊
    ModalOverlay, // Stack above Form::GetOverlayLayer() with input-blocking backdrop / 於 OverlayLayer 疊加遮罩並攔截底層輸入
    NewWindow,    // Wrap in PageHostForm and show as a non-modal window / 以 PageHostForm 包裝開啟非強制回應新視窗
    ModalWindow   // Wrap in PageHostForm and show via ShowDialog(owner) / 以 PageHostForm 包裝開啟強制回應新視窗
};

/// <summary>
/// Configuration options governing page presentation, overlay dismissal, and window hosting.
/// 控制頁面呈現、浮層關閉互動與視窗包裝參數之組態選項。
/// </summary>
struct NavigationOptions {
    // Target presentation mode / 目標呈現模式
    PresentationMode mode = PresentationMode::Push;
    // Allow clicking outside a ModalOverlay to cancel and dismiss it / 是否允許點擊 ModalOverlay 遮罩背景取消關閉
    bool dismissOnBackdropClick = false;
    // Allow pressing Escape to cancel and dismiss the top ModalOverlay / 是否允許按 Escape 鍵取消並關閉頂層 ModalOverlay
    bool dismissOnEscape = true;
    // Backdrop tint color used in ModalOverlay mode / ModalOverlay 遮罩顏色
    core::Color backdropColor{ 0, 0, 0, 140 };
    // Close dependent NewWindow instances when the owner Form/Navigator closes / 父視窗關閉時是否自動關閉相依 NewWindow
    bool closeWithOwner = true;
    // Optional override title for NewWindow/ModalWindow (defaults to Page::GetTitle()) / 新視窗標題覆寫（空字串時採用 Page 標題）
    std::string windowTitle{};
    // Optional override client size for NewWindow/ModalWindow (0 uses Page preferred size) / 新視窗尺寸覆寫（為 0 時採用 Page 偏好尺寸）
    core::Size windowSize{ 0.0f, 0.0f };
    // Initial start position for NewWindow/ModalWindow / 新視窗初始啟動位置
    FormStartPosition startPosition = FormStartPosition::CenterScreen;
};

/// <summary>
/// Contextual information passed to Page::OnNavigatedTo and Page::OnNavigatedFrom.
/// 傳入 Page::OnNavigatedTo 與 Page::OnNavigatedFrom 之導覽上下文資訊。
/// </summary>
struct NavigationContext {
    // Presentation mode under which the page is hosted / 頁面呈現模式
    PresentationMode mode = PresentationMode::Push;
    // True when restoring a previous page via GoBack() or overlay/window dismissal / 若為返回前頁時觸發則為 true
    bool isBackNavigation = false;
};

/// <summary>
/// Event arguments passed to Page::OnNavigatingFrom, supporting cancellation via cancel = true.
/// 傳入 Page::OnNavigatingFrom 之事件參數，可設 cancel = true 攔截離開或關閉。
/// </summary>
struct NavigatingFromEventArgs {
    // Active presentation mode of the departing page / 離開頁面之目前呈現模式
    PresentationMode mode = PresentationMode::Push;
    // Set true to abort the navigation or window close / 設為 true 可取消導覽或關閉
    bool cancel = false;
    // True when triggered by closing a host window rather than stack navigation / 若由關閉視窗觸發則為 true
    bool isWindowClose = false;
};

} // namespace app
} // namespace cppui
