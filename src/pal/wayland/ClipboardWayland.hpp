// filepath: src/pal/wayland/ClipboardWayland.hpp
/**
 * @file ClipboardWayland.hpp
 * @brief Declares the Linux native Wayland clipboard implementation using wl_data_device_manager.
 *        宣告使用 wl_data_device_manager 實作之 Linux 原生 Wayland 剪貼簿類別。
 */

#pragma once

#if defined(CPPUI_HAS_WAYLAND) && CPPUI_HAS_WAYLAND

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include "compat/Compat.hpp"
#include "ui/pal/IClipboard.hpp"

#include <wayland-client.h>

namespace cppui {
namespace pal {
namespace wayland {

/// <summary>
/// Linux native Wayland clipboard implementation using wl_data_device_manager, wl_data_source, and wl_data_device.
/// Gracefully degrades to a thread-safe in-memory cache when running headless without a Wayland compositor.
/// Linux Wayland 原生剪貼簿實作類別 (ClipboardWayland)，透過 wl_data_device_manager 等協定交換文字；
/// 若於無 Wayland 合成器之無頭環境運行，自動平滑降級為執行緒安全之純記憶體快取模式。
/// </summary>
class ClipboardWayland : public IClipboard {
public:
    /// <summary>
    /// Default constructor initializing Wayland clipboard state.
    /// 建構子：初始化 Wayland 連線與剪貼簿狀態。
    /// </summary>
    ClipboardWayland();

    /// <summary>
    /// Destructor releasing Wayland data device, data source, and connection resources.
    /// 解構子：釋放 Wayland Data Device、Data Source 與連線資源。
    /// </summary>
    ~ClipboardWayland() override;

    // Non-copyable / 禁止拷貝
    ClipboardWayland(const ClipboardWayland&) = delete;
    auto operator=(const ClipboardWayland&) -> ClipboardWayland& = delete;

    /// <summary>
    /// Queries whether the Wayland clipboard or fallback cache contains text.
    /// 查詢剪貼簿目前是否包含文字。
    /// </summary>
    /// <returns>True if text is available, otherwise false. / 若包含文字傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto ContainsText() const -> bool override;

    /// <summary>
    /// Reads UTF-8 encoded text from the Wayland clipboard or fallback cache.
    /// 自 Wayland 剪貼簿取得 UTF-8 編碼之文字。
    /// </summary>
    /// <returns>UTF-8 string. / UTF-8 字串。</returns>
    COMPAT_NODISCARD auto GetText() const -> std::string override;

    /// <summary>
    /// Writes plain UTF-8 text to the Wayland clipboard selection.
    /// 將純文字設定至 Wayland 剪貼簿。
    /// </summary>
    /// <param name="text">UTF-8 string view to store. / 字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Clears the Wayland clipboard selection and cached text.
    /// 清空 Wayland 剪貼簿內容。
    /// </summary>
    auto Clear() -> void override;

    /// <summary>
    /// Attaches a shared Wayland Display, Seat, and Data Device Manager from the main window.
    /// 設定與主視窗共享之 Wayland Display、Seat 與 Data Device Manager。
    /// </summary>
    /// <param name="display">Wayland display connection pointer. / wl_display 連線指標。</param>
    /// <param name="seat">Wayland seat pointer. / wl_seat 指標。</param>
    /// <param name="dataDeviceManager">Wayland data device manager pointer. / wl_data_device_manager 指標。</param>
    auto SetWaylandContext(
        struct wl_display* display,
        struct wl_seat* seat,
        struct wl_data_device_manager* dataDeviceManager
    ) -> void;

    /// <summary>
    /// Detaches a shared Wayland Display connection when the main window closes.
    /// 重設 Wayland 共享連線。
    /// </summary>
    /// <param name="display">Wayland display pointer being closed. / 待解除之 wl_display 指標。</param>
    auto ResetWaylandContext(struct wl_display* display) -> void;

    /// <summary>
    /// Internal callback helper returning the cached UTF-8 text reference.
    /// 內部回呼使用：取得當前快取文字字串引用。
    /// </summary>
    /// <returns>Const reference to cached text. / 快取字串引用。</returns>
    COMPAT_NODISCARD auto GetCachedText() const noexcept -> const std::string& { return m_localText; }

    /// <summary>
    /// Internal callback invoked when the active data source is cancelled.
    /// 內部回呼使用：清除當前 Data Source 控制代碼。
    /// </summary>
    auto OnDataSourceCancelled() noexcept -> void;

    /// <summary>
    /// Internal callback invoked when a new Wayland data offer is advertised.
    /// 內部回呼使用：接收到新的 Data Offer。
    /// </summary>
    /// <param name="offer">New wl_data_offer pointer. / wl_data_offer 指標。</param>
    auto OnDataOffer(struct wl_data_offer* offer) noexcept -> void;

    /// <summary>
    /// Internal callback invoked when a selection offer becomes active.
    /// 內部回呼使用：選擇剪貼簿 Offer。
    /// </summary>
    /// <param name="offer">Selected wl_data_offer pointer. / wl_data_offer 指標。</param>
    auto OnSelection(struct wl_data_offer* offer) noexcept -> void;

    /// <summary>
    /// Internal callback invoked for each MIME type supported by the current offer.
    /// 內部回呼使用：Offer 支援之 MIME 類型回呼。
    /// </summary>
    /// <param name="mimeType">MIME type string view. / MIME 類型字串。</param>
    auto OnOfferMimeType(compat::string_view mimeType) noexcept -> void;

private:
    /// <summary>
    /// Lazily connects to the Wayland display and initializes the data device if needed.
    /// 延遲連接 Wayland Display 並初始化 Data Device。
    /// </summary>
    auto EnsureInitialized() -> void;

    /// <summary>
    /// Releases all owned Wayland objects and disconnects owned display connections.
    /// 釋放所有 Wayland 物件並中斷所擁有的連線。
    /// </summary>
    auto CleanupWayland() -> void;

    // Mutex protecting Wayland clipboard state / 保護剪貼簿狀態的互斥鎖
    mutable std::mutex             m_mutex;
    // Active Wayland display connection / Wayland Display 連線指標
    struct wl_display*             m_display = nullptr;
    // Wayland registry object / Wayland 註冊表物件
    struct wl_registry*            m_registry = nullptr;
    // Wayland seat object / Wayland Seat 物件
    struct wl_seat*                m_seat = nullptr;
    // Wayland data device manager / Wayland 資料裝置管理員
    struct wl_data_device_manager* m_dataDeviceManager = nullptr;
    // Wayland data device / Wayland 資料裝置
    struct wl_data_device*         m_dataDevice = nullptr;
    // Outgoing clipboard data source / 傳出剪貼簿資料來源
    struct wl_data_source*         m_dataSource = nullptr;
    // Incoming clipboard data offer / 傳入剪貼簿資料要約
    struct wl_data_offer*          m_currentOffer = nullptr;

    // True if this instance owns m_display / 是否擁有 m_display 生命週期
    bool                           m_ownsDisplay = false;
    // Initialization completion flag / 是否已完成初始化
    bool                           m_isInitialized = false;
    // True if the current offer advertises a text MIME type / 目前 Offer 是否支援文字 MIME 類型
    mutable bool                   m_offerHasText = false;
    // Local UTF-8 text cache / 本地 UTF-8 文字快取
    mutable std::string            m_localText;
};

} // namespace wayland
} // namespace pal
} // namespace cppui

#endif // CPPUI_HAS_WAYLAND
