// filepath: src/layout/VirtualizingStackPanel.cpp
/**
 * @file VirtualizingStackPanel.cpp
 * @brief Implements VirtualizingStackPanel viewport calculation, container recycling,
 *        and Measure/Arrange passes using declarative ranges views.
 *        實作 VirtualizingStackPanel 視區範圍計算、容器回收機制與雙階段排版管線。
 */

#include "ui/layout/VirtualizingStackPanel.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace cppui {
namespace layout {

VirtualizingStackPanel::VirtualizingStackPanel(const Orientation orientation) noexcept
    : m_orientation(orientation) {}

auto VirtualizingStackPanel::SetOrientation(const Orientation orientation) -> void {
    if (m_orientation != orientation) {
        m_orientation = orientation;
        InvalidateMeasure();
        InvalidateArrange();
    }
}

auto VirtualizingStackPanel::SetItemCount(const std::size_t count) -> void {
    if (m_itemCount != count) {
        m_itemCount = count;
        InvalidateMeasure();
        InvalidateArrange();
    }
}

auto VirtualizingStackPanel::SetItemExtent(const float extent) -> void {
    if (extent > 0.0f && m_itemExtent != extent) {
        m_itemExtent = extent;
        InvalidateMeasure();
        InvalidateArrange();
    }
}

auto VirtualizingStackPanel::SetContainerGenerator(ContainerGenerator generator) -> void {
    m_generator = std::move(generator);
    ResetContainers();
}

auto VirtualizingStackPanel::SetContainerRecycler(ContainerRecycler recycler) -> void {
    m_recycler = std::move(recycler);
}

auto VirtualizingStackPanel::UpdateViewport(const float scrollOffset, const float viewportSize) -> void {
    m_scrollOffset = (std::max)(0.0f, scrollOffset);
    m_viewportSize = (std::max)(0.0f, viewportSize);
    RealizeContainers();
    InvalidateMeasure();
    InvalidateArrange();
}

auto VirtualizingStackPanel::ResetContainers() -> void {
    ClearChildren();
    m_activeContainers.clear();
    m_recycledPool.clear();
    InvalidateMeasure();
    InvalidateArrange();
}

auto VirtualizingStackPanel::RealizeContainers() -> void {
    if (m_itemCount == 0 || m_itemExtent <= 0.0f) {
        compat::ranges::for_each(m_activeContainers, [this](const auto& pair) -> void {
            RemoveChild(pair.second);
            m_recycledPool.push_back(pair.second);
        });
        m_activeContainers.clear();
        m_firstVisibleIndex = 0;
        m_lastVisibleIndex = 0;
        return;
    }

    const float effectiveVp = (m_viewportSize > 0.0f) ? m_viewportSize : 600.0f;
    const float maxOffset = (std::max)(0.0f, static_cast<float>(m_itemCount) * m_itemExtent - effectiveVp);
    const float clampedOffset = compat::clamp(m_scrollOffset, 0.0f, maxOffset);

    const std::int64_t rawFirst = static_cast<std::int64_t>(clampedOffset / m_itemExtent);
    const std::int64_t buffer = 2; // Buffer 2 extra items on both ends to prevent flicker / 上下多緩衝 2 個項目，滾動時零閃爍
    const std::size_t first = static_cast<std::size_t>((std::max)(std::int64_t{0}, rawFirst - buffer));
    const std::int64_t visibleItems = static_cast<std::int64_t>(std::ceil(effectiveVp / m_itemExtent)) + 1;
    const std::size_t last = static_cast<std::size_t>(
        (std::min)(static_cast<std::int64_t>(m_itemCount - 1), rawFirst + visibleItems + buffer)
    );

    m_firstVisibleIndex = first;
    m_lastVisibleIndex = last;

    // 1. Collect and recycle containers that moved outside the visible range / 回收超出當前視區的舊容器
    std::vector<std::size_t> toRemove;
    auto outOfRangeKeys = m_activeContainers
        | compat::views::filter([first, last](const auto& pair) noexcept -> bool {
            return pair.first < first || pair.first > last;
        })
        | compat::views::transform([](const auto& pair) noexcept -> std::size_t {
            return pair.first;
        });
    compat::ranges::for_each(outOfRangeKeys, [&toRemove](const std::size_t idx) -> void {
        toRemove.push_back(idx);
    });

    compat::ranges::for_each(toRemove, [this](const std::size_t idx) -> void {
        auto container = m_activeContainers[idx];
        m_activeContainers.erase(idx);
        RemoveChild(container);
        m_recycledPool.push_back(std::move(container));
    });

    // 2. Realize or recycle containers for newly visible indices / 為新進入可見範圍的索引產生或重用容器
    auto missingIndices = compat::views::iota(first, last + 1)
        | compat::views::filter([this](const std::size_t idx) -> bool {
            return m_activeContainers.find(idx) == m_activeContainers.end();
        });

    compat::ranges::for_each(missingIndices, [this](const std::size_t idx) -> void {
        std::shared_ptr<core::UIElement> container;
        if (!m_recycledPool.empty()) {
            container = m_recycledPool.back();
            m_recycledPool.pop_back();
            if (m_recycler) {
                m_recycler(idx, container.get());
            }
        } else if (m_generator) {
            container = m_generator(idx);
        }

        if (container) {
            AddChild(container);
            m_activeContainers[idx] = std::move(container);
        }
    });
}

auto VirtualizingStackPanel::MeasureOverride(const core::Size availableSize) -> core::Size {
    RealizeContainers();

    const bool isVertical = (m_orientation == Orientation::Vertical);
    const core::Size itemConstraint = isVertical
        ? core::Size(availableSize.width, m_itemExtent)
        : core::Size(m_itemExtent, availableSize.height);

    auto activeElements = m_activeContainers
        | compat::views::filter([](const auto& pair) noexcept -> bool { return pair.second != nullptr; })
        | compat::views::transform([](const auto& pair) noexcept -> const std::shared_ptr<core::UIElement>& {
            return pair.second;
        });

    compat::ranges::for_each(activeElements, [&itemConstraint](const std::shared_ptr<core::UIElement>& container) -> void {
        container->Measure(itemConstraint);
    });

    const float totalExtent = static_cast<float>(m_itemCount) * m_itemExtent;
    if (isVertical) {
        const float desiredW = (availableSize.width > 0.0f && availableSize.width < 1e9f)
            ? availableSize.width
            : 120.0f;
        return core::Size(desiredW, (std::max)(24.0f, totalExtent));
    }

    const float desiredH = (availableSize.height > 0.0f && availableSize.height < 1e9f)
        ? availableSize.height
        : 30.0f;
    return core::Size((std::max)(24.0f, totalExtent), desiredH);
}

auto VirtualizingStackPanel::ArrangeOverride(const core::Size finalSize) -> void {
    const bool isVertical = (m_orientation == Orientation::Vertical);
    auto activePairs = m_activeContainers | compat::views::filter(
        [](const auto& pair) noexcept -> bool { return pair.second != nullptr; }
    );

    compat::ranges::for_each(activePairs, [this, isVertical, &finalSize](const auto& pair) -> void {
        const std::size_t idx = pair.first;
        const float pos = static_cast<float>(idx) * m_itemExtent;
        if (isVertical) {
            pair.second->Arrange(core::Rect(0.0f, pos, finalSize.width, m_itemExtent));
        } else {
            pair.second->Arrange(core::Rect(pos, 0.0f, m_itemExtent, finalSize.height));
        }
    });
}

} // namespace layout
} // namespace cppui
