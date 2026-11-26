// filepath: include/ui/rendering/DrawOp.hpp
/**
 * @file DrawOp.hpp
 * @brief Binary definitions for drawing operation opcodes and compact payload structures
 *        (DrawOpType, DrawOpHeader, DrawRectOp, etc.).
 *        繪圖指令與操作負載二進位結構定義 (DrawOpType, DrawOpHeader, DrawRectOp 等)。
 */

#pragma once

#include <cstdint>
#include <type_traits>
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace rendering {

#ifdef DrawText
#undef DrawText
#endif

/// <summary>
/// Enumeration of drawing operation opcodes.
/// 繪圖操作類型列舉。
/// </summary>
enum class DrawOpType : std::uint16_t {
    None = 0,
    Save,
    Restore,
    PushClipRect,
    PopClip,
    PushOpacity,
    PopOpacity,
    DrawRectangle,
    DrawRoundedRectangle,
    DrawLine,
    DrawText,
    DrawTextLayout,
    DrawEllipse,
    FillEllipse,
    DrawPath,
    FillPath,
    DrawImage
};

#pragma pack(push, 4)

/// <summary>
/// Compact 8-byte binary header for a drawing operation.
/// 繪圖操作二進位標頭 (緊湊 8 字節)。
/// </summary>
struct DrawOpHeader {
    // Operation opcode / 操作指令類型
    DrawOpType    type;
    // Operation flags / 操作標誌位元
    std::uint16_t flags;
    // Total byte length including header and trailing payload / 包含 Header 本身與後續 Payload 的總字節長度
    std::uint32_t size;
};

/// <summary>
/// Payload for filled rectangle drawing operations.
/// 矩形繪製操作負載。
/// </summary>
struct DrawRectOp {
    // Target rectangle bounds / 目標矩形邊界
    core::Rect  rect;
    // Fill color / 填色色彩
    core::Color color;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawRectOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawRectOp with bounds and fill color.
    /// 以邊界與填色色彩建構矩形繪製操作負載。
    /// </summary>
    /// <param name="r">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="c">Fill color. / 填色色彩。</param>
    DrawRectOp(const core::Rect& r, const core::Color& c) noexcept
        : rect(r), color(c) {}
};

/// <summary>
/// Payload for filled rounded rectangle drawing operations.
/// 圓角矩形繪製操作負載。
/// </summary>
struct DrawRoundedRectOp {
    // Target rectangle bounds / 目標矩形邊界
    core::Rect  rect;
    // Corner radius in DIPs / 圓角半徑 (DIP)
    float       radius = 0.0f;
    // Fill color / 填色色彩
    core::Color color;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawRoundedRectOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawRoundedRectOp with bounds, corner radius, and color.
    /// 以邊界、圓角半徑與色彩建構圓角矩形繪製操作負載。
    /// </summary>
    /// <param name="r">Rectangle bounds. / 矩形邊界。</param>
    /// <param name="rad">Corner radius. / 圓角半徑。</param>
    /// <param name="c">Fill color. / 填色色彩。</param>
    DrawRoundedRectOp(const core::Rect& r, float rad, const core::Color& c) noexcept
        : rect(r), radius(rad), color(c) {}
};

/// <summary>
/// Payload for line segment drawing operations.
/// 線段繪製操作負載。
/// </summary>
struct DrawLineOp {
    // Line start point / 線段起點
    core::Point p1;
    // Line end point / 線段終點
    core::Point p2;
    // Stroke color / 線條色彩
    core::Color color;
    // Stroke width in DIPs / 線條寬度 (DIP)
    float       strokeWidth = 1.0f;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawLineOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawLineOp with endpoints, color, and stroke width.
    /// 以起終點、色彩與線寬建構線段繪製操作負載。
    /// </summary>
    /// <param name="pt1">Start point. / 起點。</param>
    /// <param name="pt2">End point. / 終點。</param>
    /// <param name="c">Stroke color. / 線條色彩。</param>
    /// <param name="width">Stroke width (default 1.0f). / 線條寬度，預設為 1.0f。</param>
    DrawLineOp(const core::Point& pt1, const core::Point& pt2, const core::Color& c, float width = 1.0f) noexcept
        : p1(pt1), p2(pt2), color(c), strokeWidth(width) {}
};

/// <summary>
/// Payload for pushing a clipping rectangle onto the render stack.
/// 剪裁矩形壓棧操作負載。
/// </summary>
struct PushClipRectOp {
    // Clipping rectangle bounds / 剪裁矩形邊界
    core::Rect rect;

    /// <summary>Default constructor. / 預設建構子。</summary>
    PushClipRectOp() noexcept = default;

    /// <summary>
    /// Constructs a PushClipRectOp with the specified clip rectangle.
    /// 以指定剪裁矩形建構壓棧操作負載。
    /// </summary>
    /// <param name="r">Clipping rectangle. / 剪裁矩形。</param>
    explicit PushClipRectOp(const core::Rect& r) noexcept : rect(r) {}
};

/// <summary>
/// Payload for pushing an opacity factor onto the render stack.
/// 透明度壓棧操作負載。
/// </summary>
struct PushOpacityOp {
    // Opacity multiplier [0.0f, 1.0f] / 不透明度乘數 [0.0f, 1.0f]
    float opacity = 1.0f;

    /// <summary>Default constructor. / 預設建構子。</summary>
    PushOpacityOp() noexcept = default;

    /// <summary>
    /// Constructs a PushOpacityOp with the specified opacity value.
    /// 以指定不透明度建構壓棧操作負載。
    /// </summary>
    /// <param name="op">Opacity value. / 不透明度數值。</param>
    explicit PushOpacityOp(float op) noexcept : opacity(op) {}
};

/// <summary>
/// Payload for single-line UTF-8 text drawing operations (followed inline by family and text bytes).
/// 文字繪製操作負載 (含字型規格與內聯 UTF-8 字串長度)。
/// </summary>
struct DrawTextOp {
    // Baseline origin point / 文字繪製原點
    core::Point   origin;
    // Text color / 文字色彩
    core::Color   color;
    // Font size in DIPs / 字型大小 (DIP)
    float         fontSize     = 14.0f;
    // Font weight / 字型粗細
    std::uint16_t fontWeight   = 400;
    // Font style / 字型樣式
    std::uint8_t  fontStyle    = 0;
    // Padding reserved byte / 保留對齊位元組
    std::uint8_t  reserved     = 0;
    // Byte length of trailing font family UTF-8 string / 後續字型家族名稱之 UTF-8 位元組長度
    std::uint32_t familyLength = 0;
    // Byte length of trailing text UTF-8 string / 後續文字內容之 UTF-8 位元組長度
    std::uint32_t textLength   = 0;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawTextOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawTextOp with text styling and inline buffer lengths.
    /// 以字型樣式與內聯緩衝區長度建構文字繪製操作負載。
    /// </summary>
    /// <param name="orig">Text origin. / 文字原點。</param>
    /// <param name="col">Text color. / 文字色彩。</param>
    /// <param name="fSize">Font size. / 字型大小。</param>
    /// <param name="fWeight">Font weight. / 字型粗細。</param>
    /// <param name="fStyle">Font style. / 字型樣式。</param>
    /// <param name="famLen">Font family byte length. / 字型家族名稱位元組長度。</param>
    /// <param name="txtLen">Text content byte length. / 文字內容位元組長度。</param>
    DrawTextOp(core::Point orig, core::Color col, float fSize = 14.0f, std::uint16_t fWeight = 400,
               std::uint8_t fStyle = 0, std::uint32_t famLen = 0, std::uint32_t txtLen = 0) noexcept
        : origin(orig), color(col), fontSize(fSize), fontWeight(fWeight),
          fontStyle(fStyle), reserved(0), familyLength(famLen), textLength(txtLen) {}
};

/// <summary>
/// Payload for multi-line TextLayout drawing operations.
/// 多行 TextLayout 排版繪製操作負載。
/// </summary>
struct DrawTextLayoutOp {
    // Top-left origin point / 排版繪製原點
    core::Point origin;
    // Text color / 文字色彩
    core::Color color;
    // Opaque native layout handle owned via DisplayList retention / 由 DisplayList 維持生命週期的原生排版控制代碼
    void*       nativeLayoutHandle = nullptr;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawTextLayoutOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawTextLayoutOp with origin, color, and native handle.
    /// 以原點、色彩與原生控制代碼建構多行排版繪製操作負載。
    /// </summary>
    /// <param name="orig">Origin point. / 繪製原點。</param>
    /// <param name="col">Text color. / 文字色彩。</param>
    /// <param name="handle">Native layout handle. / 原生排版控制代碼。</param>
    DrawTextLayoutOp(core::Point orig, core::Color col, void* handle = nullptr) noexcept
        : origin(orig), color(col), nativeLayoutHandle(handle) {}
};

/// <summary>
/// Payload for stroked ellipse drawing operations.
/// 橢圓描邊繪製操作負載。
/// </summary>
struct DrawEllipseOp {
    // Bounding rectangle / 外接矩形邊界
    core::Rect  rect;
    // Stroke color / 描邊色彩
    core::Color color;
    // Stroke width / 描邊寬度
    float       strokeWidth = 1.0f;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawEllipseOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawEllipseOp with bounds, color, and stroke width.
    /// 以邊界、色彩與描邊寬度建構橢圓描邊操作負載。
    /// </summary>
    /// <param name="r">Bounding rectangle. / 外接矩形。</param>
    /// <param name="c">Stroke color. / 描邊色彩。</param>
    /// <param name="width">Stroke width. / 描邊寬度。</param>
    DrawEllipseOp(const core::Rect& r, const core::Color& c, float width = 1.0f) noexcept
        : rect(r), color(c), strokeWidth(width) {}
};

/// <summary>
/// Payload for filled ellipse drawing operations.
/// 橢圓填滿繪製操作負載。
/// </summary>
struct FillEllipseOp {
    // Bounding rectangle / 外接矩形邊界
    core::Rect  rect;
    // Fill color / 填滿色彩
    core::Color color;

    /// <summary>Default constructor. / 預設建構子。</summary>
    FillEllipseOp() noexcept = default;

    /// <summary>
    /// Constructs a FillEllipseOp with bounds and fill color.
    /// 以邊界與填滿色彩建構橢圓填滿操作負載。
    /// </summary>
    /// <param name="r">Bounding rectangle. / 外接矩形。</param>
    /// <param name="c">Fill color. / 填滿色彩。</param>
    FillEllipseOp(const core::Rect& r, const core::Color& c) noexcept
        : rect(r), color(c) {}
};

/// <summary>
/// Payload for stroked geometry path drawing operations (followed inline by pointCount Points).
/// 幾何路徑描邊繪製操作負載 (後方緊接 pointCount 個座標點)。
/// </summary>
struct DrawPathOp {
    // Stroke color / 描邊色彩
    core::Color   color;
    // Stroke width / 描邊寬度
    float         strokeWidth = 1.0f;
    // Number of flattened path points / 展開後之路徑頂點數量
    std::uint32_t pointCount  = 0;
    // Optional GraphicsResourcePool path handle (0 if none) / 選用之資源池路徑控制碼
    std::uint64_t pathHandle  = 0;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawPathOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawPathOp with color, stroke width, point count, and optional handle.
    /// 以色彩、描邊寬度、頂點數量與控制碼建構路徑描邊操作負載。
    /// </summary>
    /// <param name="col">Stroke color. / 描邊色彩。</param>
    /// <param name="width">Stroke width. / 描邊寬度。</param>
    /// <param name="count">Number of points. / 頂點數量。</param>
    /// <param name="handle">Pooled path handle. / 資源池路徑控制碼。</param>
    DrawPathOp(
        core::Color col,
        float width = 1.0f,
        std::uint32_t count = 0,
        std::uint64_t handle = 0
    ) noexcept
        : color(col), strokeWidth(width), pointCount(count), pathHandle(handle) {}
};

/// <summary>
/// Payload for filled geometry path drawing operations (followed inline by pointCount Points).
/// 幾何路徑填滿繪製操作負載 (後方緊接 pointCount 個座標點)。
/// </summary>
struct FillPathOp {
    // Fallback solid fill color / 備用純色填滿色彩
    core::Color   color;
    // Fill rule (0 = Alternate/EvenOdd, 1 = Winding) / 填色規則
    std::uint8_t  fillMode       = 0;
    // Flag indicating linear gradient fill / 是否啟用線性漸層填色旗標
    std::uint8_t  hasGradient    = 0;
    // Padding reserved bytes / 保留對齊位元組
    std::uint16_t reserved       = 0;
    // Number of flattened path points / 展開後之路徑頂點數量
    std::uint32_t pointCount     = 0;
    // Path bounding box / 路徑外接矩形
    core::Rect    bounds;
    // Linear gradient start point / 線性漸層起點
    core::Point   gradStart;
    // Linear gradient end point / 線性漸層終點
    core::Point   gradEnd;
    // Linear gradient start color / 線性漸層起始色彩
    core::Color   gradStartColor;
    // Linear gradient end color / 線性漸層終止色彩
    core::Color   gradEndColor;
    // Optional GraphicsResourcePool path handle (0 if none) / 選用之資源池路徑控制碼
    std::uint64_t pathHandle     = 0;
    // Optional GraphicsResourcePool brush handle (0 if solid) / 選用之資源池畫刷控制碼
    std::uint64_t brushHandle    = 0;

    /// <summary>Default constructor. / 預設建構子。</summary>
    FillPathOp() noexcept = default;
};

/// <summary>
/// Payload for bitmap image drawing operations.
/// 點陣影像繪製操作負載。
/// </summary>
struct DrawImageOp {
    // Destination rectangle / 目標繪製矩形
    core::Rect  destRect;
    // Source crop rectangle / 來源影像裁切矩形
    core::Rect  srcRect;
    // Non-owning pointer to source Bitmap / 指向來源 Bitmap 的非擁有權指標
    const void* bitmapPtr = nullptr;
    // Opacity multiplier [0.0f, 1.0f] / 不透明度乘數 [0.0f, 1.0f]
    float       opacity   = 1.0f;

    /// <summary>Default constructor. / 預設建構子。</summary>
    DrawImageOp() noexcept = default;

    /// <summary>
    /// Constructs a DrawImageOp with destination rect, source rect, bitmap pointer, and opacity.
    /// 以目標矩形、來源矩形、點陣圖指標與不透明度建構影像繪製操作負載。
    /// </summary>
    /// <param name="dest">Destination rectangle. / 目標矩形。</param>
    /// <param name="src">Source rectangle. / 來源矩形。</param>
    /// <param name="bmp">Bitmap pointer. / 點陣圖指標。</param>
    /// <param name="op">Opacity value. / 不透明度。</param>
    DrawImageOp(const core::Rect& dest, const core::Rect& src, const void* bmp = nullptr, float op = 1.0f) noexcept
        : destRect(dest), srcRect(src), bitmapPtr(bmp), opacity(op) {}
};

#pragma pack(pop)

// Static assertions: verify all command payloads are trivially destructible so arena Reset() never leaks resources
// 靜態斷言：驗證所有繪圖指令負載結構皆為平凡解構 (Trivially Destructible)，防範未呼叫解構子造成記憶體或資源洩漏
static_assert(std::is_trivially_destructible<DrawOpHeader>::value, "DrawOpHeader must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawRectOp>::value, "DrawRectOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawRoundedRectOp>::value, "DrawRoundedRectOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawLineOp>::value, "DrawLineOp must be trivially destructible");
static_assert(std::is_trivially_destructible<PushClipRectOp>::value, "PushClipRectOp must be trivially destructible");
static_assert(std::is_trivially_destructible<PushOpacityOp>::value, "PushOpacityOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawTextOp>::value, "DrawTextOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawTextLayoutOp>::value, "DrawTextLayoutOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawEllipseOp>::value, "DrawEllipseOp must be trivially destructible");
static_assert(std::is_trivially_destructible<FillEllipseOp>::value, "FillEllipseOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawPathOp>::value, "DrawPathOp must be trivially destructible");
static_assert(std::is_trivially_destructible<FillPathOp>::value, "FillPathOp must be trivially destructible");
static_assert(std::is_trivially_destructible<DrawImageOp>::value, "DrawImageOp must be trivially destructible");

} // namespace rendering
} // namespace cppui
