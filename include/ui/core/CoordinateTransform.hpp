// filepath: include/ui/core/CoordinateTransform.hpp
/**
 * @file CoordinateTransform.hpp
 * @brief Declares the CoordinateTransform class for bidirectional conversions between
 *        physical screen pixels and device-independent logical pixels (DIP).
 *        宣告 CoordinateTransform 類別，提供物理螢幕像素與設備無關邏輯像素 (DIP) 之間的雙向轉換與邊界保護。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace core {

/// <summary>
/// Manages bidirectional conversions between physical pixels and device-independent
/// logical pixels (DIP) for Point, Size, Rect, Thickness, and scalar values under any DPI scale.
/// 座標轉換管理類別 (CoordinateTransform)，封裝物理像素與設備無關邏輯像素 (Logical DIP) 之間的相互轉換，
/// 提供 Point, Size, Rect, Thickness 與純量值在任意 DPI 縮放下的嚴格換算與邊界保護。
/// </summary>
class CoordinateTransform {
public:
    /// <summary>
    /// Constructs a CoordinateTransform with the specified DPI scale factor (defaults to 1.0f).
    /// 建構函式：指定當前 DPI 縮放係數 (預設 1.0f)。
    /// </summary>
    /// <param name="dpiScale">DPI scale ratio; falls back to 1.0f if &lt;= 0. / DPI 縮放比率，若小於等於 0 則預設為 1.0f。</param>
    COMPAT_CONSTEXPR_14 explicit CoordinateTransform(float dpiScale = 1.0f) noexcept
        : m_dpiScale(NormalizeScale(dpiScale)) {}

    /// <summary>
    /// Gets the current DPI scale factor (e.g., 1.0f, 1.25f, 1.5f, 2.0f).
    /// 取得當前 DPI 縮放係數 (例如 1.0f, 1.25f, 1.5f, 2.0f)。
    /// </summary>
    /// <returns>The DPI scale factor. / DPI 縮放比率。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetDpiScale() const noexcept -> float {
        return m_dpiScale;
    }

    /// <summary>
    /// Sets the current DPI scale factor (falls back to 1.0f if &lt;= 0).
    /// 設定當前 DPI 縮放係數 (小於或等於 0 自動回退為 1.0f)。
    /// </summary>
    /// <param name="dpiScale">The new DPI scale ratio. / DPI 縮放比率。</param>
    COMPAT_CONSTEXPR_14 auto SetDpiScale(float dpiScale) noexcept -> void {
        m_dpiScale = NormalizeScale(dpiScale);
    }

    // =========================================================================
    // Instance Methods: Physical Pixels -> Logical DIP
    // 實例方法：物理像素 (Physical Pixels) -> 邏輯像素 (Logical DIP)
    // =========================================================================

    /// <summary>
    /// Converts a physical pixel point to a logical DIP point.
    /// 將物理像素座標點轉換為邏輯 DIP 座標點。
    /// </summary>
    /// <param name="physicalPoint">Physical pixel point. / 物理像素座標點。</param>
    /// <returns>Logical DIP point. / 邏輯 DIP 座標點。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToLogical(Point physicalPoint) const noexcept -> Point {
        return PhysicalToLogical(physicalPoint, m_dpiScale);
    }

    /// <summary>
    /// Converts a physical pixel size to a logical DIP size.
    /// 將物理像素尺寸轉換為邏輯 DIP 尺寸。
    /// </summary>
    /// <param name="physicalSize">Physical pixel size. / 物理像素尺寸。</param>
    /// <returns>Logical DIP size. / 邏輯 DIP 尺寸。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToLogical(Size physicalSize) const noexcept -> Size {
        return PhysicalToLogical(physicalSize, m_dpiScale);
    }

    /// <summary>
    /// Converts a physical pixel rectangle to a logical DIP rectangle.
    /// 將物理像素矩形轉換為邏輯 DIP 矩形。
    /// </summary>
    /// <param name="physicalRect">Physical pixel rectangle. / 物理像素矩形。</param>
    /// <returns>Logical DIP rectangle. / 邏輯 DIP 矩形。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToLogical(Rect physicalRect) const noexcept -> Rect {
        return PhysicalToLogical(physicalRect, m_dpiScale);
    }

    /// <summary>
    /// Converts a physical pixel thickness to a logical DIP thickness.
    /// 將物理像素厚度轉換為邏輯 DIP 厚度。
    /// </summary>
    /// <param name="physicalThickness">Physical pixel thickness. / 物理像素厚度。</param>
    /// <returns>Logical DIP thickness. / 邏輯 DIP 厚度。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToLogical(Thickness physicalThickness) const noexcept -> Thickness {
        return PhysicalToLogical(physicalThickness, m_dpiScale);
    }

    /// <summary>
    /// Converts a physical pixel scalar to a logical DIP scalar.
    /// 將物理像素數值純量轉換為邏輯 DIP 純量。
    /// </summary>
    /// <param name="physicalValue">Physical pixel scalar value. / 物理像素浮點值。</param>
    /// <returns>Logical DIP scalar value. / 邏輯 DIP 浮點值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToLogical(float physicalValue) const noexcept -> float {
        return PhysicalToLogical(physicalValue, m_dpiScale);
    }

    // =========================================================================
    // Instance Methods: Logical DIP -> Physical Pixels
    // 實例方法：邏輯像素 (Logical DIP) -> 物理像素 (Physical Pixels)
    // =========================================================================

    /// <summary>
    /// Converts a logical DIP point to a physical pixel point.
    /// 將邏輯 DIP 座標點轉換為物理像素座標點。
    /// </summary>
    /// <param name="logicalPoint">Logical DIP point. / 邏輯 DIP 座標點。</param>
    /// <returns>Physical pixel point. / 物理像素座標點。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToPhysical(Point logicalPoint) const noexcept -> Point {
        return LogicalToPhysical(logicalPoint, m_dpiScale);
    }

    /// <summary>
    /// Converts a logical DIP size to a physical pixel size.
    /// 將邏輯 DIP 尺寸轉換為物理像素尺寸。
    /// </summary>
    /// <param name="logicalSize">Logical DIP size. / 邏輯 DIP 尺寸。</param>
    /// <returns>Physical pixel size. / 物理像素尺寸。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToPhysical(Size logicalSize) const noexcept -> Size {
        return LogicalToPhysical(logicalSize, m_dpiScale);
    }

    /// <summary>
    /// Converts a logical DIP rectangle to a physical pixel rectangle.
    /// 將邏輯 DIP 矩形轉換為物理像素矩形。
    /// </summary>
    /// <param name="logicalRect">Logical DIP rectangle. / 邏輯 DIP 矩形。</param>
    /// <returns>Physical pixel rectangle. / 物理像素矩形。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToPhysical(Rect logicalRect) const noexcept -> Rect {
        return LogicalToPhysical(logicalRect, m_dpiScale);
    }

    /// <summary>
    /// Converts a logical DIP thickness to a physical pixel thickness.
    /// 將邏輯 DIP 厚度轉換為物理像素厚度。
    /// </summary>
    /// <param name="logicalThickness">Logical DIP thickness. / 邏輯 DIP 厚度。</param>
    /// <returns>Physical pixel thickness. / 物理像素厚度。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToPhysical(Thickness logicalThickness) const noexcept -> Thickness {
        return LogicalToPhysical(logicalThickness, m_dpiScale);
    }

    /// <summary>
    /// Converts a logical DIP scalar to a physical pixel scalar.
    /// 將邏輯 DIP 數值純量轉換為物理像素純量。
    /// </summary>
    /// <param name="logicalValue">Logical DIP scalar value. / 邏輯 DIP 浮點值。</param>
    /// <returns>Physical pixel scalar value. / 物理像素浮點值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ToPhysical(float logicalValue) const noexcept -> float {
        return LogicalToPhysical(logicalValue, m_dpiScale);
    }

    // =========================================================================
    // Stateless Static Helpers
    // 靜態無狀態輔助方法 (Stateless Helpers)
    // =========================================================================

    /// <summary>
    /// Converts a physical pixel point to logical DIP using the given scale.
    /// 以指定縮放比將物理像素座標點轉換為邏輯 DIP。
    /// </summary>
    /// <param name="pt">Physical pixel point. / 物理像素座標點。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Logical DIP point. / 邏輯 DIP 座標點。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto PhysicalToLogical(Point pt, float scale) noexcept -> Point {
        const float safeScale = NormalizeScale(scale);
        return Point(pt.x / safeScale, pt.y / safeScale);
    }

    /// <summary>
    /// Converts a logical DIP point to physical pixels using the given scale.
    /// 以指定縮放比將邏輯 DIP 座標點轉換為物理像素。
    /// </summary>
    /// <param name="pt">Logical DIP point. / 邏輯 DIP 座標點。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Physical pixel point. / 物理像素座標點。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto LogicalToPhysical(Point pt, float scale) noexcept -> Point {
        const float safeScale = NormalizeScale(scale);
        return Point(pt.x * safeScale, pt.y * safeScale);
    }

    /// <summary>
    /// Converts a physical pixel size to logical DIP using the given scale.
    /// 以指定縮放比將物理像素尺寸轉換為邏輯 DIP。
    /// </summary>
    /// <param name="sz">Physical pixel size. / 物理像素尺寸。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Logical DIP size. / 邏輯 DIP 尺寸。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto PhysicalToLogical(Size sz, float scale) noexcept -> Size {
        const float safeScale = NormalizeScale(scale);
        return Size(sz.width / safeScale, sz.height / safeScale);
    }

    /// <summary>
    /// Converts a logical DIP size to physical pixels using the given scale.
    /// 以指定縮放比將邏輯 DIP 尺寸轉換為物理像素。
    /// </summary>
    /// <param name="sz">Logical DIP size. / 邏輯 DIP 尺寸。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Physical pixel size. / 物理像素尺寸。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto LogicalToPhysical(Size sz, float scale) noexcept -> Size {
        const float safeScale = NormalizeScale(scale);
        return Size(sz.width * safeScale, sz.height * safeScale);
    }

    /// <summary>
    /// Converts a physical pixel rectangle to logical DIP using the given scale.
    /// 以指定縮放比將物理像素矩形轉換為邏輯 DIP。
    /// </summary>
    /// <param name="r">Physical pixel rectangle. / 物理像素矩形。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Logical DIP rectangle. / 邏輯 DIP 矩形。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto PhysicalToLogical(Rect r, float scale) noexcept -> Rect {
        const float safeScale = NormalizeScale(scale);
        return Rect(r.x / safeScale, r.y / safeScale, r.width / safeScale, r.height / safeScale);
    }

    /// <summary>
    /// Converts a logical DIP rectangle to physical pixels using the given scale.
    /// 以指定縮放比將邏輯 DIP 矩形轉換為物理像素。
    /// </summary>
    /// <param name="r">Logical DIP rectangle. / 邏輯 DIP 矩形。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Physical pixel rectangle. / 物理像素矩形。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto LogicalToPhysical(Rect r, float scale) noexcept -> Rect {
        const float safeScale = NormalizeScale(scale);
        return Rect(r.x * safeScale, r.y * safeScale, r.width * safeScale, r.height * safeScale);
    }

    /// <summary>
    /// Converts a physical pixel thickness to logical DIP using the given scale.
    /// 以指定縮放比將物理像素厚度轉換為邏輯 DIP。
    /// </summary>
    /// <param name="t">Physical pixel thickness. / 物理像素厚度。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Logical DIP thickness. / 邏輯 DIP 厚度。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto PhysicalToLogical(Thickness t, float scale) noexcept -> Thickness {
        const float safeScale = NormalizeScale(scale);
        return Thickness(t.left / safeScale, t.top / safeScale, t.right / safeScale, t.bottom / safeScale);
    }

    /// <summary>
    /// Converts a logical DIP thickness to physical pixels using the given scale.
    /// 以指定縮放比將邏輯 DIP 厚度轉換為物理像素。
    /// </summary>
    /// <param name="t">Logical DIP thickness. / 邏輯 DIP 厚度。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Physical pixel thickness. / 物理像素厚度。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto LogicalToPhysical(Thickness t, float scale) noexcept -> Thickness {
        const float safeScale = NormalizeScale(scale);
        return Thickness(t.left * safeScale, t.top * safeScale, t.right * safeScale, t.bottom * safeScale);
    }

    /// <summary>
    /// Converts a physical pixel scalar to logical DIP using the given scale.
    /// 以指定縮放比將物理像素純量轉換為邏輯 DIP。
    /// </summary>
    /// <param name="val">Physical pixel scalar value. / 物理像素浮點值。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Logical DIP scalar value. / 邏輯 DIP 浮點值。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto PhysicalToLogical(float val, float scale) noexcept -> float {
        const float safeScale = NormalizeScale(scale);
        return val / safeScale;
    }

    /// <summary>
    /// Converts a logical DIP scalar to physical pixels using the given scale.
    /// 以指定縮放比將邏輯 DIP 純量轉換為物理像素。
    /// </summary>
    /// <param name="val">Logical DIP scalar value. / 邏輯 DIP 浮點值。</param>
    /// <param name="scale">DPI scale ratio. / DPI 縮放比。</param>
    /// <returns>Physical pixel scalar value. / 物理像素浮點值。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto LogicalToPhysical(float val, float scale) noexcept -> float {
        const float safeScale = NormalizeScale(scale);
        return val * safeScale;
    }

private:
    /// <summary>
    /// Normalizes a DPI scale factor, clamping non-positive values to 1.0f.
    /// 正規化 DPI 縮放係數，若小於或等於 0 則回退為 1.0f。
    /// </summary>
    /// <param name="scale">Input DPI scale ratio. / 輸入之 DPI 縮放比率。</param>
    /// <returns>Positive DPI scale ratio. / 正數 DPI 縮放比率。</returns>
    COMPAT_NODISCARD static COMPAT_CONSTEXPR_14 auto NormalizeScale(float scale) noexcept -> float {
        return (scale > 0.0f) ? scale : 1.0f;
    }

    // Current DPI scale ratio / 當前 DPI 縮放比率
    float m_dpiScale = 1.0f;
};

} // namespace core
} // namespace cppui
