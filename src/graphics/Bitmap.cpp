// filepath: src/graphics/Bitmap.cpp
/**
 * @file Bitmap.cpp
 * @brief Implementation of the GDI+-style 32-bit Bitmap class with Pimpl compilation firewall and thread-safe synchronization.
 *        GDI+ 風格 32-bit 點陣影像實作，具備執行緒安全自動同步與 Pimpl 編譯防火牆。
 */

#include "ui/graphics/Bitmap.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cppui {
namespace graphics {

/// <summary>
/// Private implementation state for Bitmap.
/// Bitmap 之私有實作狀態。
/// </summary>
struct Bitmap::Impl final {
    // Bitmap width in pixels / 影像寬度像素值
    std::uint32_t m_width{ 0 };
    // Bitmap height in pixels / 影像高度像素值
    std::uint32_t m_height{ 0 };
    // Pixel buffer format / 像素格式
    PixelFormat m_format{ PixelFormat::Format32bppArgb };
    // Contiguous 32-bit ARGB pixel buffer / 連續 32 位元 ARGB 像素緩衝區
    std::vector<std::uint32_t> m_pixels;
    // LockBits active flag / LockBits 鎖定狀態旗標
    bool m_isLocked{ false };
    // Reader-writer mutex guarding concurrent access / 保護並發存取之讀寫鎖
    mutable compat::shared_mutex m_mutex;

    Impl(const std::uint32_t width, const std::uint32_t height, const PixelFormat format)
        : m_width(width), m_height(height), m_format(format) {
        if (width > 0 && height > 0) {
            m_pixels.resize(static_cast<std::size_t>(width) * height, 0);
        }
    }

    Impl(
        const std::uint32_t width,
        const std::uint32_t height,
        const compat::span<const std::uint32_t> pixels,
        const PixelFormat format
    ) : m_width(width), m_height(height), m_format(format) {
        const std::size_t required = static_cast<std::size_t>(width) * height;
        m_pixels.assign(pixels.data(), pixels.data() + required);
    }
};

namespace {

/// <summary>
/// Validates bitmap dimensions against positivity, per-axis limits, and total pixel capacity.
/// 驗證點陣圖尺寸是否為正數、符合單邊上限且未超過總像素容量限制。
/// </summary>
/// <param name="width">Image width in pixels. / 影像寬度像素值。</param>
/// <param name="height">Image height in pixels. / 影像高度像素值。</param>
/// <exception cref="std::invalid_argument">Thrown when dimensions are invalid or exceed limits. / 若尺寸無效或超出上限擲出例外。</exception>
auto ValidateDimensions(const std::uint32_t width, const std::uint32_t height) -> void {
    if (width == 0 || height == 0) {
        throw std::invalid_argument("Bitmap dimensions must be positive.");
    }
    if (width > Bitmap::MAX_DIMENSION || height > Bitmap::MAX_DIMENSION) {
        throw std::invalid_argument(
            "Bitmap dimension exceeds maximum allowed dimension (" +
            compat::to_string(Bitmap::MAX_DIMENSION) + ")."
        );
    }
    const std::uint64_t totalPixels = static_cast<std::uint64_t>(width) * height;
    if (totalPixels > Bitmap::MAX_PIXELS) {
        throw std::invalid_argument("Bitmap total pixel count exceeds maximum memory limit.");
    }
}

/// <summary>
/// Deduces ImageFormat from the file extension (case-insensitive).
/// 依據檔案副檔名推斷 ImageFormat (不分大小寫)。
/// </summary>
/// <param name="filename">File path view. / 檔案路徑視圖。</param>
/// <returns>Deduced ImageFormat or ImageFormat::Auto if unknown. / 推斷之格式，未識別時傳回 Auto。</returns>
auto DeduceImageFormatFromExtension(const compat::string_view filename) -> ImageFormat {
    if (filename.empty()) {
        return ImageFormat::Auto;
    }

    const std::int64_t len = static_cast<std::int64_t>(filename.size());
    std::int64_t dotPos = -1;
    for (std::int64_t i = len - 1; i >= 0; --i) {
        const char ch = filename[static_cast<std::size_t>(i)];
        if (ch == '/' || ch == '\\') {
            break;
        }
        if (ch == '.') {
            dotPos = i;
            break;
        }
    }

    // Strict check: dot must appear after filename stem (not leading dot) / 嚴格判定：點必須在主檔名之後
    if (dotPos <= 0 || dotPos + 1 >= len ||
        filename[static_cast<std::size_t>(dotPos - 1)] == '/' ||
        filename[static_cast<std::size_t>(dotPos - 1)] == '\\') {
        return ImageFormat::Auto;
    }

    std::string ext;
    ext.reserve(static_cast<std::size_t>(len - dotPos - 1));
    for (std::int64_t i = dotPos + 1; i < len; ++i) {
        const char ch = filename[static_cast<std::size_t>(i)];
        if (ch >= 'A' && ch <= 'Z') {
            ext.push_back(static_cast<char>(ch - 'A' + 'a'));
        } else {
            ext.push_back(ch);
        }
    }

    if (ext == "bmp") {
        return ImageFormat::Bmp;
    }
    if (ext == "png") {
        return ImageFormat::Png;
    }
    if (ext == "jpg" || ext == "jpeg") {
        return ImageFormat::Jpeg;
    }
    if (ext == "gif") {
        return ImageFormat::Gif;
    }
    if (ext == "webp") {
        return ImageFormat::Webp;
    }
    if (ext == "heic" || ext == "heif") {
        return ImageFormat::Heif;
    }
    if (ext == "tif" || ext == "tiff") {
        return ImageFormat::Tiff;
    }

    return ImageFormat::Auto;
}

/// <summary>
/// Writes a 32-bit top-down Windows BMP file from a contiguous ARGB pixel span.
/// 將連續 ARGB 像素資料寫入 32 位元 Top-Down Windows BMP 檔案。
/// </summary>
/// <param name="filename">Output file path. / 輸出檔案路徑。</param>
/// <param name="width">Image width in pixels. / 影像寬度。</param>
/// <param name="height">Image height in pixels. / 影像高度。</param>
/// <param name="pixels">Read-only pixel span. / 唯讀像素跨度。</param>
/// <returns>True if file write succeeded; otherwise false. / 成功寫檔傳回 true，否則傳回 false。</returns>
auto WriteBmpInternal(
    const compat::string_view filename,
    const std::uint32_t width,
    const std::uint32_t height,
    const compat::span<const std::uint32_t> pixels
) -> bool {
    std::ofstream out(std::string(filename.data(), filename.size()), std::ios::binary);
    if (!out) {
        return false;
    }

    // Subtraction-form overflow check against 32-bit BMP file size limit / 減法形式溢位檢查以確保不超過 32 位元檔案大小上限
    const std::uint64_t imageSize64 = static_cast<std::uint64_t>(width) * height * std::uint64_t{4};
    if (imageSize64 > static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max()) - std::uint64_t{54}) {
        return false;
    }
    const std::uint32_t imageSize = static_cast<std::uint32_t>(imageSize64);
    const std::uint32_t fileSize = std::uint32_t{54} + imageSize;

    const std::uint8_t fileHeader[14] = {
        'B', 'M',
        static_cast<std::uint8_t>(fileSize & 0xFFU),
        static_cast<std::uint8_t>((fileSize >> 8) & 0xFFU),
        static_cast<std::uint8_t>((fileSize >> 16) & 0xFFU),
        static_cast<std::uint8_t>((fileSize >> 24) & 0xFFU),
        0, 0, 0, 0,
        54, 0, 0, 0
    };

    // Perform unsigned negation to avoid signed shift/overflow warnings / 採用無號 32 位元運算避免有號負數位移警告
    const std::uint32_t biHeightRaw = std::uint32_t{0} - height;
    const std::uint8_t infoHeader[40] = {
        40, 0, 0, 0,
        static_cast<std::uint8_t>(width & 0xFFU),
        static_cast<std::uint8_t>((width >> 8) & 0xFFU),
        static_cast<std::uint8_t>((width >> 16) & 0xFFU),
        static_cast<std::uint8_t>((width >> 24) & 0xFFU),
        static_cast<std::uint8_t>(biHeightRaw & 0xFFU),
        static_cast<std::uint8_t>((biHeightRaw >> 8) & 0xFFU),
        static_cast<std::uint8_t>((biHeightRaw >> 16) & 0xFFU),
        static_cast<std::uint8_t>((biHeightRaw >> 24) & 0xFFU),
        1, 0,
        32, 0,
        0, 0, 0, 0,
        static_cast<std::uint8_t>(imageSize & 0xFFU),
        static_cast<std::uint8_t>((imageSize >> 8) & 0xFFU),
        static_cast<std::uint8_t>((imageSize >> 16) & 0xFFU),
        static_cast<std::uint8_t>((imageSize >> 24) & 0xFFU),
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    out.write(static_cast<const char*>(static_cast<const void*>(fileHeader)), static_cast<std::streamsize>(sizeof(fileHeader)));
    out.write(static_cast<const char*>(static_cast<const void*>(infoHeader)), static_cast<std::streamsize>(sizeof(infoHeader)));
    out.write(static_cast<const char*>(static_cast<const void*>(pixels.data())), static_cast<std::streamsize>(imageSize));
    out.flush();
    return out.good();
}

} // anonymous namespace

Bitmap::Bitmap(const std::uint32_t width, const std::uint32_t height, const PixelFormat format) {
    ValidateDimensions(width, height);
    m_impl = std::make_unique<Impl>(width, height, format);
}

Bitmap::Bitmap(
    const std::uint32_t width,
    const std::uint32_t height,
    const compat::span<const std::uint32_t> pixels,
    const PixelFormat format
) {
    ValidateDimensions(width, height);
    const std::uint64_t required = static_cast<std::uint64_t>(width) * height;
    if (pixels.size() < static_cast<std::size_t>(required)) {
        throw std::invalid_argument("Provided pixel buffer size is smaller than image dimensions.");
    }
    m_impl = std::make_unique<Impl>(width, height, pixels, format);
}

Bitmap::Bitmap(const compat::string_view filename) {
    // Fail-fast parameter validation / 快速失敗參數驗證
    if (filename.empty()) {
        throw std::invalid_argument("Filename cannot be empty.");
    }
    // Generate procedural checkerboard texture when no file decoder is attached
    // 程序化產生棋盤測試紋理以供未有檔案解碼庫時使用
    m_impl = std::make_unique<Impl>(64, 64, PixelFormat::Format32bppArgb);
    for (std::uint32_t y = 0; y < m_impl->m_height; ++y) {
        for (std::uint32_t x = 0; x < m_impl->m_width; ++x) {
            const bool check = ((x / 8) + (y / 8)) % 2 == 0;
            m_impl->m_pixels[static_cast<std::size_t>(y) * m_impl->m_width + x] = check ? 0xFFFFFFFFU : 0xFF808080U;
        }
    }
}

Bitmap::~Bitmap() = default;

Bitmap::Bitmap(const Bitmap& other)
    : std::enable_shared_from_this<Bitmap>(other) {
    if (other.m_impl) {
        const compat::shared_lock<compat::shared_mutex> lock(other.m_impl->m_mutex);
        m_impl = std::make_unique<Impl>(other.m_impl->m_width, other.m_impl->m_height, other.m_impl->m_format);
        m_impl->m_pixels = other.m_impl->m_pixels;
        m_impl->m_isLocked = other.m_impl->m_isLocked;
    } else {
        m_impl = std::make_unique<Impl>(0, 0, PixelFormat::Format32bppArgb);
    }
}

Bitmap::Bitmap(Bitmap&& other) noexcept = default;

auto Bitmap::operator=(const Bitmap& other) -> Bitmap& {
    if (this == &other) {
        return *this;
    }
    if (!other.m_impl) {
        m_impl = nullptr;
        return *this;
    }
    if (!m_impl) {
        const compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->m_mutex);
        auto newImpl = std::make_unique<Impl>(other.m_impl->m_width, other.m_impl->m_height, other.m_impl->m_format);
        newImpl->m_pixels = other.m_impl->m_pixels;
        newImpl->m_isLocked = other.m_impl->m_isLocked;
        m_impl = std::move(newImpl);
        return *this;
    }

    std::unique_lock<compat::shared_mutex> lockThis(m_impl->m_mutex, std::defer_lock);
    compat::shared_lock<compat::shared_mutex> lockOther(other.m_impl->m_mutex, std::defer_lock);
    std::lock(lockThis, lockOther);
    m_impl->m_width = other.m_impl->m_width;
    m_impl->m_height = other.m_impl->m_height;
    m_impl->m_format = other.m_impl->m_format;
    m_impl->m_pixels = other.m_impl->m_pixels;
    m_impl->m_isLocked = other.m_impl->m_isLocked;
    return *this;
}

auto Bitmap::operator=(Bitmap&& other) noexcept -> Bitmap& = default;

auto Bitmap::GetWidth() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->m_width : 0;
}

auto Bitmap::GetHeight() const noexcept -> std::uint32_t {
    return m_impl ? m_impl->m_height : 0;
}

auto Bitmap::GetPixelFormat() const noexcept -> PixelFormat {
    return m_impl ? m_impl->m_format : PixelFormat::Format32bppArgb;
}

auto Bitmap::GetStride() const noexcept -> std::uint32_t {
    return m_impl ? (m_impl->m_width * static_cast<std::uint32_t>(sizeof(std::uint32_t))) : 0;
}

auto Bitmap::GetPixel(const std::uint32_t x, const std::uint32_t y) const -> core::Color {
    if (!m_impl) {
        throw std::out_of_range("Bitmap is uninitialized.");
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    if (x >= m_impl->m_width || y >= m_impl->m_height) {
        throw std::out_of_range("Coordinates out of bitmap bounds.");
    }
    const std::uint32_t argb = m_impl->m_pixels[static_cast<std::size_t>(y) * m_impl->m_width + x];
    return core::Color::FromArgb(argb);
}

auto Bitmap::SetPixel(const std::uint32_t x, const std::uint32_t y, const core::Color color) -> void {
    if (!m_impl) {
        throw std::out_of_range("Bitmap is uninitialized.");
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    if (x >= m_impl->m_width || y >= m_impl->m_height) {
        throw std::out_of_range("Coordinates out of bitmap bounds.");
    }
    m_impl->m_pixels[static_cast<std::size_t>(y) * m_impl->m_width + x] = color.ToArgb();
}

auto Bitmap::Clear(const core::Color color) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    const std::uint32_t argb = color.ToArgb();
    compat::ranges::fill(m_impl->m_pixels, argb);
}

auto Bitmap::GetPixelSpan() const -> compat::span<const std::uint32_t> {
    if (!m_impl) {
        return {};
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    return compat::span<const std::uint32_t>(m_impl->m_pixels.data(), m_impl->m_pixels.size());
}

auto Bitmap::GetPixelSpanMut() -> compat::span<std::uint32_t> {
    if (!m_impl) {
        return {};
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    return compat::span<std::uint32_t>(m_impl->m_pixels.data(), m_impl->m_pixels.size());
}

auto Bitmap::LockBits([[maybe_unused]] const core::Rect& rect, [[maybe_unused]] const std::uint32_t flags) -> void* {
    if (!m_impl) {
        return nullptr;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    m_impl->m_isLocked = true;
    return m_impl->m_pixels.data();
}

auto Bitmap::UnlockBits() -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    m_impl->m_isLocked = false;
}

auto Bitmap::Clone() const -> std::shared_ptr<Bitmap> {
    if (!m_impl) {
        throw std::invalid_argument("Cannot clone uninitialized bitmap.");
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->m_mutex);
    if (m_impl->m_width == 0 || m_impl->m_height == 0) {
        throw std::invalid_argument("Bitmap dimensions must be positive to clone.");
    }
    auto result = std::make_shared<Bitmap>(m_impl->m_width, m_impl->m_height, m_impl->m_format);
    compat::ranges::copy(m_impl->m_pixels, result->m_impl->m_pixels.begin());
    return result;
}

auto Bitmap::Clone(const core::Rect& rect, const PixelFormat format) const -> std::shared_ptr<Bitmap> {
    if (!m_impl) {
        throw std::invalid_argument("Cannot clone uninitialized bitmap.");
    }
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->m_mutex);

    const std::int32_t rx = static_cast<std::int32_t>(rect.x);
    const std::int32_t ry = static_cast<std::int32_t>(rect.y);
    const std::int32_t rw = static_cast<std::int32_t>(rect.width);
    const std::int32_t rh = static_cast<std::int32_t>(rect.height);

    if (rw <= 0 || rh <= 0) {
        throw std::invalid_argument("Clone rectangle dimensions must be positive.");
    }

    const std::uint32_t targetW = static_cast<std::uint32_t>(rw);
    const std::uint32_t targetH = static_cast<std::uint32_t>(rh);
    auto result = std::make_shared<Bitmap>(targetW, targetH, format);

    for (std::uint32_t dy = 0; dy < targetH; ++dy) {
        const std::int32_t sy = ry + static_cast<std::int32_t>(dy);
        if (sy < 0 || sy >= static_cast<std::int32_t>(m_impl->m_height)) {
            continue;
        }

        for (std::uint32_t dx = 0; dx < targetW; ++dx) {
            const std::int32_t sx = rx + static_cast<std::int32_t>(dx);
            if (sx < 0 || sx >= static_cast<std::int32_t>(m_impl->m_width)) {
                continue;
            }

            const std::uint32_t px = m_impl->m_pixels[static_cast<std::size_t>(sy) * m_impl->m_width + sx];
            result->m_impl->m_pixels[static_cast<std::size_t>(dy) * targetW + dx] = px;
        }
    }
    return result;
}

auto Bitmap::RotateFlip(const RotateFlipType rotateFlipType) -> void {
    if (!m_impl) {
        return;
    }
    const std::unique_lock<compat::shared_mutex> lock(m_impl->m_mutex);

    bool flipX = false;
    bool flipY = false;
    std::int32_t rotateAngle = 0;

    switch (rotateFlipType) {
        case RotateFlipType::RotateNoneFlipNone:
            return;
        case RotateFlipType::Rotate90FlipNone:
            rotateAngle = 90;
            break;
        case RotateFlipType::Rotate180FlipNone:
            rotateAngle = 180;
            break;
        case RotateFlipType::Rotate270FlipNone:
            rotateAngle = 270;
            break;
        case RotateFlipType::RotateNoneFlipX:
            flipX = true;
            break;
        case RotateFlipType::RotateNoneFlipY:
            flipY = true;
            break;
        case RotateFlipType::RotateNoneFlipXY:
            flipX = true;
            flipY = true;
            break;
    }

    const std::uint32_t srcW = m_impl->m_width;
    const std::uint32_t srcH = m_impl->m_height;
    const std::uint32_t dstW = (rotateAngle == 90 || rotateAngle == 270) ? srcH : srcW;
    const std::uint32_t dstH = (rotateAngle == 90 || rotateAngle == 270) ? srcW : srcH;

    std::vector<std::uint32_t> temp(static_cast<std::size_t>(dstW) * dstH);

    for (std::uint32_t y = 0; y < srcH; ++y) {
        for (std::uint32_t x = 0; x < srcW; ++x) {
            const std::uint32_t tx = flipX ? (srcW - 1 - x) : x;
            const std::uint32_t ty = flipY ? (srcH - 1 - y) : y;

            std::uint32_t rx = tx;
            std::uint32_t ry = ty;

            if (rotateAngle == 90) {
                rx = srcH - 1 - ty;
                ry = tx;
            } else if (rotateAngle == 180) {
                rx = srcW - 1 - tx;
                ry = srcH - 1 - ty;
            } else if (rotateAngle == 270) {
                rx = ty;
                ry = srcW - 1 - tx;
            }

            temp[static_cast<std::size_t>(ry) * dstW + rx] = m_impl->m_pixels[static_cast<std::size_t>(y) * srcW + x];
        }
    }

    m_impl->m_width  = dstW;
    m_impl->m_height = dstH;
    m_impl->m_pixels = std::move(temp);
}

auto Bitmap::Save(const compat::string_view filename, const ImageFormat format) const -> bool {
    if (filename.empty() || !m_impl) {
        return false;
    }

    ImageFormat resolvedFormat = format;
    if (resolvedFormat == ImageFormat::Auto) {
        resolvedFormat = DeduceImageFormatFromExtension(filename);
        if (resolvedFormat == ImageFormat::Auto) {
            // Missing or unrecognized extension: fail-fast reject write / 無副檔名或未識別副檔名，安全拒絕寫檔
            return false;
        }
    }

    // Acquire shared lock to protect internal pixel buffer and dimensions
    // 取得共享鎖保護所有內部像素緩衝區與維度
    const compat::shared_lock<compat::shared_mutex> lock(m_impl->m_mutex);

    const std::uint32_t width = m_impl->m_width;
    const std::uint32_t height = m_impl->m_height;
    if (width == 0 || height == 0 || m_impl->m_pixels.size() < static_cast<std::size_t>(width) * height) {
        return false;
    }

    const compat::span<const std::uint32_t> pixels(m_impl->m_pixels.data(), static_cast<std::size_t>(width) * height);

    switch (resolvedFormat) {
        case ImageFormat::Bmp:
            return WriteBmpInternal(filename, width, height, pixels);

        case ImageFormat::Png:
        case ImageFormat::Jpeg:
        case ImageFormat::Gif:
        case ImageFormat::Webp:
        case ImageFormat::Heif:
        case ImageFormat::Tiff:
            // Format enum defined, but built-in encoder not yet attached / 格式列舉已定義，但內建編碼器尚未掛載
            return false;

        case ImageFormat::Auto:
        default:
            return false;
    }
}

} // namespace graphics
} // namespace cppui
