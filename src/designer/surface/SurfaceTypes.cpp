// filepath: src/designer/surface/SurfaceTypes.cpp
/**
 * @file SurfaceTypes.cpp
 * @brief Implementation of design surface handle cursor mapping and geometric handle rectangle helpers.
 *        CPPUI Designer 設計表面基礎型別與幾何 Handle 計算實作。
 */

#include "ui/designer/surface/SurfaceTypes.hpp"

namespace cppui {
namespace designer {
namespace surface {

auto GetCursorForHandle(const HandleType handle) noexcept -> controls::CursorType {
    // Map each eight-way handle to its corresponding resize cursor
    // 將八向控制點映射至對應的縮放游標樣式
    switch (handle) {
        case HandleType::TopLeft:
        case HandleType::BottomRight:
            return controls::CursorType::SizeNWSE;
        case HandleType::TopRight:
        case HandleType::BottomLeft:
            return controls::CursorType::SizeNESW;
        case HandleType::TopCenter:
        case HandleType::BottomCenter:
            return controls::CursorType::SizeNS;
        case HandleType::MiddleLeft:
        case HandleType::MiddleRight:
            return controls::CursorType::SizeWE;
        default:
            return controls::CursorType::Default;
    }
}

auto GetHandleRect(const core::Rect& bounds, const HandleType handle, const float size) noexcept -> core::Rect {
    const float half = size * 0.5f;
    const float cx = bounds.x + bounds.width * 0.5f;
    const float cy = bounds.y + bounds.height * 0.5f;

    // Compute square handle rectangle centered on each edge/corner anchor
    // 計算每個邊緣或角落錨點為中心之控制點方塊矩形
    switch (handle) {
        case HandleType::TopLeft:
            return core::Rect(bounds.x - half, bounds.y - half, size, size);
        case HandleType::TopCenter:
            return core::Rect(cx - half, bounds.y - half, size, size);
        case HandleType::TopRight:
            return core::Rect(bounds.x + bounds.width - half, bounds.y - half, size, size);
        case HandleType::MiddleLeft:
            return core::Rect(bounds.x - half, cy - half, size, size);
        case HandleType::MiddleRight:
            return core::Rect(bounds.x + bounds.width - half, cy - half, size, size);
        case HandleType::BottomLeft:
            return core::Rect(bounds.x - half, bounds.y + bounds.height - half, size, size);
        case HandleType::BottomCenter:
            return core::Rect(cx - half, bounds.y + bounds.height - half, size, size);
        case HandleType::BottomRight:
            return core::Rect(bounds.x + bounds.width - half, bounds.y + bounds.height - half, size, size);
        default:
            return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }
}

} // namespace surface
} // namespace designer
} // namespace cppui
