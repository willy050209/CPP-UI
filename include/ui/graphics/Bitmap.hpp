// filepath: include/ui/graphics/Bitmap.hpp
/**
 * @file Bitmap.hpp
 * @brief GDI+-style 32-bit bitmap image class with Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格 32-bit 點陣影像類別，具備 Pimpl 編譯防火牆與執行緒安全自動同步。
 */

#pragma once

#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/graphics/GraphicsTypes.hpp"

namespace cppui {
namespace graphics {

/// <summary>
/// 32-bit ARGB/BGRA bitmap image class (Bitmap).
/// Built-in reader-writer lock supports concurrent access, fast region locking, and rotation/flipping.
/// 32-bit ARGB/BGRA 點陣圖形影像類別 (Bitmap)。
/// 內建讀寫鎖支援多執行緒並發讀寫、高效區塊鎖定與旋轉翻轉。
/// </summary>
class Bitmap : public std::enable_shared_from_this<Bitmap> {
public:
    // Maximum allowed pixel dimension along a single axis (32768) / 點陣圖單邊最大允許像素維度 (32768)
    static constexpr std::uint32_t MAX_DIMENSION = 32768;

    // Maximum allowed total pixel count (268,435,456, approx. 1GB memory) / 點陣圖最大允許總像素數 (268,435,456，約 1GB 記憶體容量)
    static constexpr std::uint64_t MAX_PIXELS = std::uint64_t{256} * std::uint64_t{1024} * std::uint64_t{1024};

    /// <summary>
    /// Constructs a fully transparent bitmap with the specified width and height.
    /// 以指定寬度與高度建構全透明初始點陣圖。
    /// </summary>
    /// <param name="width">Image width in pixels (must be in [1, MAX_DIMENSION]). / 影像寬度像素值 (必須介於 1 ~ MAX_DIMENSION)。</param>
    /// <param name="height">Image height in pixels (must be in [1, MAX_DIMENSION]). / 影像高度像素值 (必須介於 1 ~ MAX_DIMENSION)。</param>
    /// <param name="format">Pixel format (defaults to Format32bppArgb). / 像素資料格式，預設為 Format32bppArgb。</param>
    /// <exception cref="std::invalid_argument">Thrown if width/height is zero, exceeds limit, or overflows. / 若 width 或 height 為 0、超出上限或乘積溢位擲出例外。</exception>
    Bitmap(std::uint32_t width, std::uint32_t height, PixelFormat format = PixelFormat::Format32bppArgb);

    /// <summary>
    /// Constructs a bitmap from an external span of 32-bit ARGB pixel data.
    /// 從外部像素記憶體跨度建構點陣圖。
    /// </summary>
    /// <param name="width">Image width in pixels. / 影像寬度像素值。</param>
    /// <param name="height">Image height in pixels. / 影像高度像素值。</param>
    /// <param name="pixels">Span of 32-bit ARGB pixels. / 32-bit ARGB 像素陣列跨度。</param>
    /// <param name="format">Pixel format. / 像素格式。</param>
    /// <exception cref="std::invalid_argument">Thrown if pixel span size is smaller than width * height. / 若像素跨度大小小於 width * height 擲出例外。</exception>
    Bitmap(std::uint32_t width, std::uint32_t height, compat::span<const std::uint32_t> pixels, PixelFormat format = PixelFormat::Format32bppArgb);

    /// <summary>
    /// Loads or initializes a bitmap from the specified file path.
    /// 從檔案路徑載入影像。
    /// </summary>
    /// <param name="filename">Image file path. / 影像檔案路徑。</param>
    /// <exception cref="std::invalid_argument">Thrown if path is empty or loading fails. / 若路徑為空或載入失敗擲出例外。</exception>
    explicit Bitmap(compat::string_view filename);

    /// <summary>
    /// Thread-safe copy constructor.
    /// 執行緒安全拷貝建構子。
    /// </summary>
    /// <param name="other">Source bitmap. / 來源影像。</param>
    Bitmap(const Bitmap& other);

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    /// <param name="other">Source rvalue bitmap. / 來源右值影像。</param>
    Bitmap(Bitmap&& other) noexcept;

    /// <summary>
    /// Thread-safe copy assignment operator.
    /// 執行緒安全拷貝賦值運算子。
    /// </summary>
    /// <param name="other">Source bitmap. / 來源影像。</param>
    /// <returns>Reference to this bitmap. / 自我引用。</returns>
    auto operator=(const Bitmap& other) -> Bitmap&;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source rvalue bitmap. / 來源右值影像。</param>
    /// <returns>Reference to this bitmap. / 自我引用。</returns>
    auto operator=(Bitmap&& other) noexcept -> Bitmap&;

    /// <summary>
    /// Destructor.
    /// 解構子。
    /// </summary>
    ~Bitmap();

    /// <summary>
    /// Gets the image width in pixels.
    /// 取得影像寬度像素值。
    /// </summary>
    /// <returns>Width in pixels. / 寬度。</returns>
    COMPAT_NODISCARD auto GetWidth() const noexcept -> std::uint32_t;

    /// <summary>
    /// Gets the image height in pixels.
    /// 取得影像高度像素值。
    /// </summary>
    /// <returns>Height in pixels. / 高度。</returns>
    COMPAT_NODISCARD auto GetHeight() const noexcept -> std::uint32_t;

    /// <summary>
    /// Gets the pixel data format.
    /// 取得像素資料格式。
    /// </summary>
    /// <returns>PixelFormat enumeration value. / PixelFormat 列舉值。</returns>
    COMPAT_NODISCARD auto GetPixelFormat() const noexcept -> PixelFormat;

    /// <summary>
    /// Gets the scanline stride in bytes.
    /// 取得每行掃描線跨度位元組數 (Stride)。
    /// </summary>
    /// <returns>Stride in bytes. / 跨度字節數。</returns>
    COMPAT_NODISCARD auto GetStride() const noexcept -> std::uint32_t;

    /// <summary>
    /// Reads the pixel color at the specified coordinates.
    /// 讀取指定座標之像素色彩。
    /// </summary>
    /// <param name="x">X coordinate. / X 座標。</param>
    /// <param name="y">Y coordinate. / Y 座標。</param>
    /// <returns>Pixel Color value. / Color 色彩物件。</returns>
    /// <exception cref="std::out_of_range">Thrown if coordinates are out of bounds. / 若座標超出邊界擲出例外。</exception>
    COMPAT_NODISCARD auto GetPixel(std::uint32_t x, std::uint32_t y) const -> core::Color;

    /// <summary>
    /// Sets the pixel color at the specified coordinates.
    /// 設定指定座標之像素色彩。
    /// </summary>
    /// <param name="x">X coordinate. / X 座標。</param>
    /// <param name="y">Y coordinate. / Y 座標。</param>
    /// <param name="color">Target color. / 目標色彩。</param>
    /// <exception cref="std::out_of_range">Thrown if coordinates are out of bounds. / 若座標超出邊界擲出例外。</exception>
    auto SetPixel(std::uint32_t x, std::uint32_t y, core::Color color) -> void;

    /// <summary>
    /// Fills the entire bitmap with the specified color.
    /// 以指定色彩填滿清除整幅影像。
    /// </summary>
    /// <param name="color">Fill color. / 填滿色彩。</param>
    auto Clear(core::Color color) -> void;

    /// <summary>
    /// Gets a read-only contiguous span over the pixel buffer.
    /// 取得唯讀連續像素陣列跨度。
    /// </summary>
    /// <returns>Read-only pixel span. / span 跨度。</returns>
    COMPAT_NODISCARD auto GetPixelSpan() const -> compat::span<const std::uint32_t>;

    /// <summary>
    /// Gets a mutable contiguous span over the pixel buffer.
    /// 取得可寫入之連續像素陣列跨度。
    /// </summary>
    /// <returns>Mutable pixel span. / span 跨度。</returns>
    COMPAT_NODISCARD auto GetPixelSpanMut() -> compat::span<std::uint32_t>;

    /// <summary>
    /// Locks a rectangular memory region for direct pixel access.
    /// 鎖定記憶體區塊以供直接讀寫。
    /// </summary>
    /// <param name="rect">Lock rectangle region. / 鎖定矩形範圍。</param>
    /// <param name="flags">Read/write access flags. / 讀寫標記。</param>
    /// <returns>Pointer to the start of the pixel buffer. / 指向像素起始緩衝區的指針。</returns>
    auto LockBits(const core::Rect& rect, std::uint32_t flags) -> void*;

    /// <summary>
    /// Unlocks the previously locked pixel buffer region.
    /// 解除記憶體區塊鎖定。
    /// </summary>
    auto UnlockBits() -> void;

    /// <summary>
    /// Deep-copies the entire bitmap into a new Bitmap instance via contiguous memory copy.
    /// 深拷貝複製整幅點陣圖為新 Bitmap 物件。
    /// </summary>
    /// <returns>Shared pointer to the newly created Bitmap. / 新建立之 Bitmap 共享指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown if source bitmap dimensions are invalid. / 若來源影像寬高不合法擲出例外。</exception>
    COMPAT_NODISCARD auto Clone() const -> std::shared_ptr<Bitmap>;

    /// <summary>
    /// Crops a rectangular region and deep-copies it into a new Bitmap.
    /// 擷取局部矩形並深拷貝為新 Bitmap。
    /// </summary>
    /// <param name="rect">Source crop rectangle. / 來源裁切矩形。</param>
    /// <param name="format">Target pixel format. / 目標像素格式。</param>
    /// <returns>Shared pointer to the newly created Bitmap. / 新建立之 Bitmap 共享指標。</returns>
    /// <exception cref="std::invalid_argument">Thrown if source bitmap is uninitialized or rectangle dimensions are non-positive. / 若來源影像未初始化或矩形寬高非正數擲出例外。</exception>
    COMPAT_NODISCARD auto Clone(const core::Rect& rect, PixelFormat format) const -> std::shared_ptr<Bitmap>;

    /// <summary>
    /// Rotates or flips the bitmap pixels in place.
    /// 旋轉或翻轉影像像素。
    /// </summary>
    /// <param name="rotateFlipType">Rotation and flip transformation type. / 旋轉與翻轉類型。</param>
    auto RotateFlip(RotateFlipType rotateFlipType) -> void;

    /// <summary>
    /// Saves the bitmap to a file in the specified image format.
    /// 將影像儲存為指定格式之圖檔。
    /// </summary>
    /// <param name="filename">Output file path. / 輸出檔案路徑。</param>
    /// <param name="format">Target image format (defaults to Auto extension deduction). / 目標影像格式，預設為 ImageFormat::Auto (依副檔名自動判斷)。</param>
    /// <returns>True on success; false on failure or unsupported format. / 成功寫出傳回 true，失敗或格式未支援傳回 false。</returns>
    COMPAT_NODISCARD auto Save(compat::string_view filename, ImageFormat format = ImageFormat::Auto) const -> bool;

private:
    // Forward declaration for Pimpl compilation firewall / Pimpl 編譯防火牆前置宣告
    struct Impl;
    // Deep const-propagating pointer to private implementation / 具備深層常數傳播之私有實作指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace graphics
} // namespace cppui
