// filepath: src/pal/generic/PlatformWindowGeneric.cpp
/**
 * @file PlatformWindowGeneric.cpp
 * @brief Implements PlatformWindowGeneric using Pimpl encapsulation for headless and testing platforms.
 *        透過 Pimpl 封裝實作適用於無頭與測試平台之跨平台通用虛擬視窗。
 */

#include "ui/pal/PlatformWindowGeneric.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace cppui {
namespace pal {

namespace {

/// <summary>
/// Returns the current steady-clock timestamp in milliseconds.
/// 取得目前單調時鐘之時間戳記（毫秒）。
/// </summary>
/// <returns>Timestamp in milliseconds. / 毫秒時間戳。</returns>
static auto GetCurrentTimestampMs() noexcept -> std::uint64_t {
    const auto now = std::chrono::steady_clock::now();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()
    );
}

} // namespace

// Private implementation holding internal generic window state and synchronization primitives
// 私有實作結構，封裝通用虛擬視窗內部狀態與執行緒同步原語
struct PlatformWindowGeneric::Impl {
    // Window title string / 視窗標題字串
    std::string title;
    // Logical window width / 視窗邏輯寬度
    std::uint32_t width = 800;
    // Logical window height / 視窗邏輯高度
    std::uint32_t height = 600;
    // DPI scale factor / DPI 縮放比例
    float dpiScale = 1.0f;
    // Visibility state / 可見狀態
    bool isVisible = false;
    // Closed state / 關閉狀態
    bool isClosed = false;
    // Pending redraw flag / 待處理重繪旗標
    bool pendingRedraw = false;
    // Virtual native handle / 虛擬原生控制代碼
    void* nativeHandle = nullptr;

    // Input event callback / 輸入事件回呼
    EventCallback eventCallback;
    // Paint callback / 繪製回呼
    PaintCallback paintCallback;

    // Offscreen 32-bit pixel framebuffer / 離線 32-bit 像素幀緩衝區
    std::vector<std::uint32_t> framebuffer;
    // Thread-safe pending raw input event queue / 執行緒安全之待派發輸入事件佇列
    std::vector<RawInputEvent> eventQueue;
    // Mutex protecting eventQueue and wake state / 保護 eventQueue 與喚醒狀態的互斥鎖
    mutable std::mutex eventMutex;
    // Condition variable for WaitEvents / 用於 WaitEvents 阻塞等待的條件變數
    std::condition_variable eventCv;
};

PlatformWindowGeneric::PlatformWindowGeneric(const WindowDesc& desc)
    : m_impl(std::make_unique<Impl>()) {
    m_impl->title.assign(desc.title.data(), desc.title.size());
    m_impl->width = desc.width > 0 ? desc.width : 800;
    m_impl->height = desc.height > 0 ? desc.height : 600;
    m_impl->dpiScale = 1.0f;
    m_impl->isVisible = desc.visible;
    m_impl->isClosed = false;
    m_impl->pendingRedraw = false;
    m_impl->nativeHandle = nullptr;
    m_impl->framebuffer.resize(static_cast<std::size_t>(m_impl->width) * m_impl->height, 0xFF000000U);
}

// Destructor and move operations defined here where Impl is a complete type
// 解構子與移動操作於此定義，此時 Impl 為完整型別
PlatformWindowGeneric::~PlatformWindowGeneric() = default;
PlatformWindowGeneric::PlatformWindowGeneric(PlatformWindowGeneric&&) noexcept = default;
auto PlatformWindowGeneric::operator=(PlatformWindowGeneric&&) noexcept -> PlatformWindowGeneric& = default;

auto PlatformWindowGeneric::Show() -> void {
    m_impl->isVisible = true;
    m_impl->isClosed = false;
    RequestRedraw();
}

auto PlatformWindowGeneric::Hide() -> void {
    m_impl->isVisible = false;
}

auto PlatformWindowGeneric::Close() -> void {
    if (!m_impl->isClosed) {
        m_impl->isClosed = true;
        m_impl->isVisible = false;
        if (m_impl->eventCallback) {
            m_impl->eventCallback(RawInputEvent::MakeClose(GetCurrentTimestampMs()));
        }
    }
}

auto PlatformWindowGeneric::IsClosed() const noexcept -> bool {
    return m_impl->isClosed;
}

auto PlatformWindowGeneric::GetSize() const noexcept -> core::Size {
    return core::Size(static_cast<float>(m_impl->width), static_cast<float>(m_impl->height));
}

auto PlatformWindowGeneric::SetSize(const std::uint32_t width, const std::uint32_t height) -> void {
    if (m_impl->width == width && m_impl->height == height) {
        return;
    }
    m_impl->width = width > 0 ? width : 1;
    m_impl->height = height > 0 ? height : 1;
    m_impl->framebuffer.resize(static_cast<std::size_t>(m_impl->width) * m_impl->height, 0xFF000000U);

    if (m_impl->eventCallback) {
        m_impl->eventCallback(
            RawInputEvent::MakeResize(m_impl->width, m_impl->height, m_impl->dpiScale, GetCurrentTimestampMs())
        );
    }
    RequestRedraw();
}

auto PlatformWindowGeneric::GetFramebufferSize() const noexcept -> core::Size {
    return core::Size(
        static_cast<float>(m_impl->width) * m_impl->dpiScale,
        static_cast<float>(m_impl->height) * m_impl->dpiScale
    );
}

auto PlatformWindowGeneric::GetDpiScale() const noexcept -> float {
    return m_impl->dpiScale;
}

auto PlatformWindowGeneric::SetDpiScale(const float dpiScale) noexcept -> void {
    if (dpiScale <= 0.0f) {
        return;
    }
    if (std::abs(m_impl->dpiScale - dpiScale) < 0.001f) {
        return;
    }
    m_impl->dpiScale = dpiScale;

    if (m_impl->eventCallback) {
        m_impl->eventCallback(
            RawInputEvent::MakeDpiChange(m_impl->dpiScale, m_impl->width, m_impl->height, GetCurrentTimestampMs())
        );
    }
    RequestRedraw();
}

auto PlatformWindowGeneric::SetTitle(const compat::string_view title) -> void {
    m_impl->title.assign(title.data(), title.size());
}

auto PlatformWindowGeneric::GetTitle() const noexcept -> compat::string_view {
    return compat::string_view(m_impl->title.data(), m_impl->title.size());
}

auto PlatformWindowGeneric::GetNativeHandle() const noexcept -> void* {
    return m_impl->nativeHandle;
}

auto PlatformWindowGeneric::SetNativeHandle(void* const handle) noexcept -> void {
    m_impl->nativeHandle = handle;
}

auto PlatformWindowGeneric::SetEventCallback(EventCallback callback) -> void {
    m_impl->eventCallback = std::move(callback);
}

auto PlatformWindowGeneric::PollEvents() -> void {
    if (m_impl->isClosed) {
        return;
    }

    std::vector<RawInputEvent> pendingEvents;
    {
        const std::lock_guard<std::mutex> lock(m_impl->eventMutex);
        if (!m_impl->eventQueue.empty()) {
            pendingEvents.swap(m_impl->eventQueue);
        }
    }

    if (m_impl->eventCallback) {
        for (const auto& ev : pendingEvents) {
            m_impl->eventCallback(ev);
            if (m_impl->isClosed) {
                break;
            }
        }
    }

    if (m_impl->pendingRedraw && m_impl->paintCallback && !m_impl->isClosed) {
        m_impl->pendingRedraw = false;
        m_impl->paintCallback();
    }
}

auto PlatformWindowGeneric::WaitEvents(const std::int32_t timeoutMs) -> bool {
    if (m_impl->isClosed) {
        return false;
    }

    {
        std::unique_lock<std::mutex> lock(m_impl->eventMutex);
        if (!m_impl->eventQueue.empty() || m_impl->pendingRedraw) {
            lock.unlock();
            PollEvents();
            return true;
        }

        if (timeoutMs > 0) {
            m_impl->eventCv.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this]() -> bool {
                return !m_impl->eventQueue.empty() || m_impl->pendingRedraw || m_impl->isClosed;
            });
        } else if (timeoutMs < 0) {
            m_impl->eventCv.wait(lock, [this]() -> bool {
                return !m_impl->eventQueue.empty() || m_impl->pendingRedraw || m_impl->isClosed;
            });
        }
    }

    PollEvents();
    return true;
}

auto PlatformWindowGeneric::WakeUp() -> void {
    m_impl->eventCv.notify_all();
}

auto PlatformWindowGeneric::RequestRedraw() -> void {
    m_impl->pendingRedraw = true;
    m_impl->eventCv.notify_all();
}

auto PlatformWindowGeneric::SetPaintCallback(PaintCallback callback) -> void {
    m_impl->paintCallback = std::move(callback);
}

auto PlatformWindowGeneric::PresentFramebuffer(
    const compat::span<const std::uint32_t> pixelBuffer,
    const std::uint32_t width,
    const std::uint32_t height
) -> void {
    if (pixelBuffer.empty() || width == 0 || height == 0) {
        return;
    }

    const std::size_t pixelCount = static_cast<std::size_t>(width) * height;
    if (m_impl->framebuffer.size() != pixelCount) {
        m_impl->framebuffer.resize(pixelCount);
    }

    const std::size_t copyCount = std::min(pixelCount, pixelBuffer.size());
    std::copy(pixelBuffer.data(), pixelBuffer.data() + copyCount, m_impl->framebuffer.data());

    m_impl->pendingRedraw = false;
}

auto PlatformWindowGeneric::InjectEvent(const RawInputEvent& event) -> void {
    if (m_impl->isClosed) {
        return;
    }
    {
        const std::lock_guard<std::mutex> lock(m_impl->eventMutex);
        m_impl->eventQueue.push_back(event);
    }
    m_impl->eventCv.notify_all();
}

auto PlatformWindowGeneric::GetFramebufferPixels() const noexcept -> compat::span<const std::uint32_t> {
    return compat::span<const std::uint32_t>(m_impl->framebuffer.data(), m_impl->framebuffer.size());
}

auto PlatformWindowGeneric::HasPendingRedraw() const noexcept -> bool {
    return m_impl->pendingRedraw;
}

auto PlatformWindowGeneric::ClearRedrawRequest() noexcept -> void {
    m_impl->pendingRedraw = false;
}

} // namespace pal
} // namespace cppui
