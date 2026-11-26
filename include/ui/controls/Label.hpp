// filepath: include/ui/controls/Label.hpp
/**
 * @file Label.hpp
 * @brief Label control supporting text or custom element presentation and target focus association.
 *        標籤控制項，支援文字/任意內容呈現與目標控制項焦點關聯 (Target)。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Label control (Label) inheriting from ContentControl.
/// Renders plain text or custom child content and supports focus redirection to an associated Target control.
/// 標籤控制項 (Label)
/// 繼承自 ContentControl，提供純淨文字或內容標籤呈現，並支援目標控制項 (Target) 焦點導向關聯。
/// </summary>
class Label : public ContentControl {
public:
    /// <summary>
    /// Constructs an empty Label control.
    /// 建構預設空白標籤控制項。
    /// </summary>
    Label();

    /// <summary>
    /// Constructs a Label control with plain text content.
    /// 建構帶有指定純文字內容之標籤控制項。
    /// </summary>
    /// <param name="text">Text string view. / 文字字串視圖。</param>
    explicit Label(compat::string_view text);

    /// <summary>
    /// Constructs a Label control with a custom visual child element.
    /// 建構帶有自訂視覺節點內容之標籤控制項。
    /// </summary>
    /// <param name="content">Visual child pointer; must not be nullptr. / 視覺子節點指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when content is nullptr. / 當 content 為 nullptr 時擲出。</exception>
    explicit Label(std::shared_ptr<core::UIElement> content);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~Label() override = default;

    /// <summary>
    /// Gets the associated target control.
    /// 取得標籤關聯之目標控制項 (Target)。
    /// </summary>
    /// <returns>Target control pointer, or nullptr if unset. / 目標控制項指標，若未設定則傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetTarget() const noexcept -> Control* { return m_target; }

    /// <summary>
    /// Sets the associated target control.
    /// Clicking this label automatically transfers input focus to the target control.
    /// 設定標籤關聯之目標控制項 (Target)。
    /// 當使用者點擊此標籤時，將自動轉移輸入焦點至該目標控制項。
    /// </summary>
    /// <param name="target">Target control pointer, or nullptr to clear. / 目標控制項指標，可為 nullptr 以清除關聯。</param>
    auto SetTarget(Control* target) noexcept -> void { m_target = target; }

private:
    /// <summary>
    /// Initializes default Label appearance and pointer press focus redirection.
    /// 初始化標籤預設外觀與指標按下焦點轉移行為。
    /// </summary>
    auto InitializeLabel() -> void;

    // Target control receiving focus when the label is clicked / 點擊標籤時接收焦點之目標控制項
    Control* m_target = nullptr;
};

} // namespace controls
} // namespace cppui
