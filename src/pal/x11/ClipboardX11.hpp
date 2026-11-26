// filepath: src/pal/x11/ClipboardX11.hpp
/**
 * @file ClipboardX11.hpp
 * @brief Declares the Linux X11 native clipboard implementation using the X11 Selection protocol.
 *        宣告使用 X11 Selection 機制實作之 Linux X11 原生剪貼簿類別。
 */

#pragma once

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include "compat/Compat.hpp"
#include "ui/pal/IClipboard.hpp"

#include <X11/Xlib.h>
#include <X11/Xatom.h>

// Undefine X11 macros that pollute C++ identifiers / 清除 X11 巨集污染
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif
#ifdef Bool
#undef Bool
#endif
#ifdef Success
#undef Success
#endif
#ifdef Always
#undef Always
#endif

namespace cppui {
namespace pal {
namespace x11 {

/// <summary>
/// Linux X11 native clipboard implementation using CLIPBOARD/UTF8_STRING selection exchange.
/// Automatically falls back to an in-memory cache when running headless without an X11 DISPLAY server.
/// Linux X11 原生剪貼簿實作類別 (ClipboardX11)，使用 X11 Selection 與其他應用程式交換文字；
/// 若於無 DISPLAY 伺服器之無頭環境運行，自動平滑降級為記憶體快取模式。
/// </summary>
class ClipboardX11 : public IClipboard {
public:
    /// <summary>
    /// Default constructor deferring X11 connection initialization until first use or attachment.
    /// 建構子：延遲初始化 X11 連線、Atom 與隱藏輔助視窗。
    /// </summary>
    ClipboardX11();

    /// <summary>
    /// Destructor releasing any owned helper window and X11 display connection.
    /// 解構子：釋放隱藏輔助視窗與 X11 連線資源。
    /// </summary>
    ~ClipboardX11() override;

    // Non-copyable / 禁止拷貝
    ClipboardX11(const ClipboardX11&) = delete;
    auto operator=(const ClipboardX11&) -> ClipboardX11& = delete;

    /// <summary>
    /// Queries whether the X11 clipboard or fallback cache currently contains text.
    /// 查詢剪貼簿目前是否包含文字。
    /// </summary>
    /// <returns>True if text is available, otherwise false. / 若包含文字傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto ContainsText() const -> bool override;

    /// <summary>
    /// Reads UTF-8 encoded text from the X11 clipboard or fallback cache.
    /// 自 X11 剪貼簿取得 UTF-8 編碼之文字。
    /// </summary>
    /// <returns>UTF-8 string. / UTF-8 字串。</returns>
    COMPAT_NODISCARD auto GetText() const -> std::string override;

    /// <summary>
    /// Sets plain UTF-8 text into the X11 clipboard and claims selection ownership.
    /// 將純文字設定至 X11 剪貼簿。
    /// </summary>
    /// <param name="text">UTF-8 string view to store. / 字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Clears the X11 clipboard and releases selection ownership if held.
    /// 清空 X11 剪貼簿內容。
    /// </summary>
    auto Clear() -> void override;

    /// <summary>
    /// Shares an existing X11 Display and main Window connection with the clipboard.
    /// 設定與主視窗共享之 X11 Display 與 Window 連線。
    /// </summary>
    /// <param name="display">X11 Display pointer. / X11 Display 連線指標。</param>
    /// <param name="window">Main window X11 Window ID. / 主視窗 Window 控制代碼。</param>
    auto SetConnection(Display* display, Window window) -> void;

    /// <summary>
    /// Detaches a shared X11 Display connection when its owning window closes.
    /// 重設與特定主視窗之 X11 連線綁定。
    /// </summary>
    /// <param name="display">X11 Display pointer being closed. / 待解除之 X11 Display 連線指標。</param>
    auto ResetConnection(Display* display) -> void;

    /// <summary>
    /// Handles SelectionRequest events from external X11 applications requesting clipboard data.
    /// 處理來自其他外部 X11 程式之 SelectionRequest 請求事件。
    /// </summary>
    /// <param name="req">XSelectionRequestEvent structure. / XSelectionRequestEvent 事件結構。</param>
    auto HandleSelectionRequest(const XSelectionRequestEvent& req) -> void;

    /// <summary>
    /// Handles SelectionClear events when clipboard ownership is taken by another application.
    /// 處理系統剪貼簿擁有權被搶佔之 SelectionClear 事件。
    /// </summary>
    /// <param name="clr">XSelectionClearEvent structure. / XSelectionClearEvent 事件結構。</param>
    auto HandleSelectionClear(const XSelectionClearEvent& clr) -> void;

    /// <summary>
    /// Handles SelectionNotify responses when querying clipboard content from another application.
    /// 處理向外部應用程式請求剪貼簿內容之 SelectionNotify 回應事件。
    /// </summary>
    /// <param name="notify">XSelectionEvent structure. / XSelectionEvent 事件結構。</param>
    auto HandleSelectionNotify(const XSelectionEvent& notify) -> void;

private:
    /// <summary>
    /// Lazily opens an X11 connection and creates a hidden helper window if not yet connected.
    /// 延遲建立 X11 連線與隱藏輔助視窗。
    /// </summary>
    auto EnsureInitialized() -> void;

    /// <summary>
    /// Drains pending selection-related events on the X11 display connection.
    /// 處理 X11 連線中待處理的選取區事件。
    /// </summary>
    auto ProcessPendingEvents() const -> void;

    // Mutex guarding X11 clipboard state / 保護剪貼簿狀態之互斥鎖
    mutable std::mutex  m_mutex;
    // Active X11 display connection / 使用中之 X11 Display 連線
    Display*            m_display = nullptr;
    // Helper or shared X11 window ID / 輔助或共享之 X11 Window ID
    Window              m_window = 0;
    // True if this instance owns m_display / 是否擁有 m_display 生命週期
    bool                m_ownsDisplay = false;
    // True if this instance owns m_window / 是否擁有 m_window 生命週期
    bool                m_ownsWindow = false;
    // X11 CLIPBOARD atom / CLIPBOARD Atom
    Atom                m_clipboardAtom = 0;
    // X11 UTF8_STRING atom / UTF8_STRING Atom
    Atom                m_utf8StringAtom = 0;
    // X11 TARGETS atom / TARGETS Atom
    Atom                m_targetsAtom = 0;
    // X11 property atom for selection transfer / 用於選取傳輸的屬性 Atom
    Atom                m_propertyAtom = 0;
    // Local UTF-8 text cache / 本地 UTF-8 文字快取
    mutable std::string m_localText;
    // True if this instance currently owns the X11 clipboard selection / 目前是否擁有剪貼簿選取權
    mutable bool        m_ownsClipboard = false;
    // Initialization completion flag / 是否已完成初始化
    bool                m_isInitialized = false;
};

} // namespace x11
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_X11
