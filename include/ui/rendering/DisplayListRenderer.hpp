// filepath: include/ui/rendering/DisplayListRenderer.hpp
/**
 * @file DisplayListRenderer.hpp
 * @brief DisplayList command stream playback renderer that maintains clip and opacity stacks
 *        and dispatches drawing operations to the backend IRenderTarget.
 *        DisplayList 指令重播器，維護狀態棧並將繪圖指令派發至後端 RenderTarget。
 */

#pragma once

#include <cstddef>
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"

namespace cppui {
namespace rendering {

/// <summary>
/// Rendering statistics collected during a DisplayList playback pass.
/// 重播期間蒐集之渲染統計資訊。
/// </summary>
struct RenderStats {
    // Total drawing operations visited / 走訪的總繪圖指令數
    std::size_t totalOps = 0;
    // Operations actually dispatched for rendering / 實際執行繪製的指令數
    std::size_t renderedOps = 0;
    // Operations culled due to empty clip or zero opacity / 因空剪裁區或零不透明度而剔除的指令數
    std::size_t culledOps = 0;
};

/// <summary>
/// DisplayList command stream playback renderer (DisplayListRenderer).
/// Traverses the command stream, maintains clip and opacity stacks, culls primitives,
/// and dispatches them to an IRenderTarget.
/// DisplayList 命令重播器 (DisplayListRenderer)。
/// 遍歷 Command Stream，維護 Clip Stack 與 Opacity Stack，執行圖元剪裁並分發至 RenderTarget。
/// </summary>
class DisplayListRenderer {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    DisplayListRenderer() = default;

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~DisplayListRenderer() = default;

    /// <summary>
    /// Replays DisplayList drawing commands onto the target render canvas.
    /// 重播 DisplayList 指令至目標畫布。
    /// </summary>
    /// <param name="displayList">DisplayList reference to replay. / 待重播之 DisplayList 引用。</param>
    /// <param name="target">Target render target interface pointer. / 目標渲染目標介面指標。</param>
    /// <returns>RenderStats summary for this pass. / RenderStats 渲染統計結構。</returns>
    auto Render(const DisplayList& displayList, IRenderTarget* target) -> RenderStats;
};

} // namespace rendering
} // namespace cppui
