// filepath: include/ui/controls/ToolTip.hpp
/**
 * @file ToolTip.hpp
 * @brief Declares ToolTip visual control for displaying hover help text or custom content.
 *        宣告輕量懸停提示控制項 (ToolTip)，用於呈現輔助說明文字或自訂視覺內容。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Lightweight hover tooltip control (ToolTip) displaying helper text or custom visual content.
/// 輕量懸停提示控制項 (ToolTip)，顯示輔助說明文字或自訂視覺內容之浮動提示標籤。
/// </summary>
class ToolTip : public ContentControl {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ToolTip();

    /// <summary>
    /// Constructs a plain-text ToolTip instance.
    /// 建構純文字提示實例。
    /// </summary>
    /// <param name="text">Tooltip text view. / 提示字串視圖。</param>
    explicit ToolTip(compat::string_view text);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ToolTip() override = default;

    /// <summary>
    /// Applies theme styling tokens to the tooltip.
    /// 套用主題樣式。
    /// </summary>
    /// <param name="theme">Const reference to the Theme. / Theme 常數引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;
};

} // namespace controls
} // namespace cppui
