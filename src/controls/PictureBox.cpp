// filepath: src/controls/PictureBox.cpp
/**
 * @file PictureBox.cpp
 * @brief Implementation of the WinForms-style PictureBox image display control.
 *        WinForms 風格圖片顯示控制項實作。
 */

#include "ui/controls/PictureBox.hpp"
#include "ui/graphics/Graphics.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

PictureBox::PictureBox() = default;

PictureBox::PictureBox(std::shared_ptr<graphics::Bitmap> image)
    : m_image(std::move(image)) {}

auto PictureBox::GetImage() const -> std::shared_ptr<graphics::Bitmap> {
    return m_image;
}

auto PictureBox::SetImage(std::shared_ptr<graphics::Bitmap> image) -> void {
    if (m_image != image) {
        m_image = std::move(image);
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto PictureBox::GetSizeMode() const -> graphics::PictureBoxSizeMode {
    return m_sizeMode;
}

auto PictureBox::SetSizeMode(const graphics::PictureBoxSizeMode mode) -> void {
    if (m_sizeMode != mode) {
        m_sizeMode = mode;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto PictureBox::SetImageLocation(compat::string_view path) -> void {
    m_imageLocation = std::string(path.data(), path.size());
    if (!m_imageLocation.empty()) {
        Load(m_imageLocation);
    }
}

auto PictureBox::Load(compat::string_view path) -> bool {
    if (path.empty()) {
        throw std::invalid_argument("PictureBox::Load: path cannot be empty.");
    }
    m_imageLocation = std::string(path.data(), path.size());
    try {
        auto bmp = std::make_shared<graphics::Bitmap>(path);
        SetImage(std::move(bmp));
        return true;
    } catch (...) {
        return false;
    }
}

auto PictureBox::MeasureOverride(const core::Size availableSize) -> core::Size {
    if (!m_image) {
        return core::Size(0.0f, 0.0f);
    }

    const float imgW = static_cast<float>(m_image->GetWidth());
    const float imgH = static_cast<float>(m_image->GetHeight());

    if (m_sizeMode == graphics::PictureBoxSizeMode::AutoSize) {
        return core::Size(imgW, imgH);
    }

    if (m_sizeMode == graphics::PictureBoxSizeMode::Zoom) {
        if (availableSize.width < imgW || availableSize.height < imgH) {
            const float scaleW = availableSize.width > 0.0f ? availableSize.width / imgW : 1.0f;
            const float scaleH = availableSize.height > 0.0f ? availableSize.height / imgH : 1.0f;
            const float scale = (std::min)(scaleW, scaleH);
            return core::Size(imgW * scale, imgH * scale);
        }
        return core::Size(imgW, imgH);
    }

    return core::Size(imgW, imgH);
}

auto PictureBox::ArrangeOverride([[maybe_unused]] const core::Size finalSize) -> void {
}

auto PictureBox::OnRender(rendering::DrawingContext& dc) -> void {
    Control::OnRender(dc);

    if (!m_image) {
        return;
    }

    const core::Rect bounds = GetRenderBounds();
    const float viewW = bounds.width;
    const float viewH = bounds.height;
    if (viewW <= 0.0f || viewH <= 0.0f) {
        return;
    }

    const float imgW = static_cast<float>(m_image->GetWidth());
    const float imgH = static_cast<float>(m_image->GetHeight());
    if (imgW <= 0.0f || imgH <= 0.0f) {
        return;
    }

    graphics::Graphics g(dc);

    switch (m_sizeMode) {
        case graphics::PictureBoxSizeMode::Normal: {
            const core::Rect destRect(0.0f, 0.0f, (std::min)(viewW, imgW), (std::min)(viewH, imgH));
            const core::Rect srcRect(0.0f, 0.0f, destRect.width, destRect.height);
            g.DrawImage(m_image, destRect, srcRect);
            break;
        }

        case graphics::PictureBoxSizeMode::StretchImage: {
            const core::Rect destRect(0.0f, 0.0f, viewW, viewH);
            g.DrawImage(m_image, destRect);
            break;
        }

        case graphics::PictureBoxSizeMode::AutoSize: {
            g.DrawImage(m_image, 0.0f, 0.0f);
            break;
        }

        case graphics::PictureBoxSizeMode::CenterImage: {
            const float cx = (viewW - imgW) * 0.5f;
            const float cy = (viewH - imgH) * 0.5f;
            const core::Rect destRect(cx, cy, imgW, imgH);
            g.DrawImage(m_image, destRect);
            break;
        }

        case graphics::PictureBoxSizeMode::Zoom: {
            const float scale = (std::min)(viewW / imgW, viewH / imgH);
            const float drawW = imgW * scale;
            const float drawH = imgH * scale;
            const float cx = (viewW - drawW) * 0.5f;
            const float cy = (viewH - drawH) * 0.5f;
            const core::Rect destRect(cx, cy, drawW, drawH);
            g.DrawImage(m_image, destRect);
            break;
        }
    }
}

} // namespace controls
} // namespace cppui
