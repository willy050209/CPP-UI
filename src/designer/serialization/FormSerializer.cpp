// filepath: src/designer/serialization/FormSerializer.cpp
/**
 * @file FormSerializer.cpp
 * @brief Implementation of FormSerializer deterministic JSON serialization,
 *        default value elision, and fault-tolerant deserialization.
 *        FormSerializer 實作 (確定性 JSON 序列化、預設值剔除與容錯反序列化)。
 */

#include "ui/designer/serialization/FormSerializer.hpp"
#include "designer/serialization/JsonParserInternal.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include "ui/designer/serialization/SchemaVersion.hpp"
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

namespace cppui {
namespace designer {

namespace {

static auto colorToHex(const core::Color& c) -> std::string {
    std::ostringstream ss;
    ss << "#"
       << std::hex << std::setfill('0')
       << std::setw(2) << static_cast<std::uint32_t>(c.a)
       << std::setw(2) << static_cast<std::uint32_t>(c.r)
       << std::setw(2) << static_cast<std::uint32_t>(c.g)
       << std::setw(2) << static_cast<std::uint32_t>(c.b);
    return ss.str();
}

static auto hexToColor(const compat::string_view hex) -> compat::optional<core::Color> {
    if (hex.size() != 9 || hex[0] != '#') {
        return compat::nullopt;
    }
    try {
        const std::uint32_t val = static_cast<std::uint32_t>(std::stoul(std::string(hex.substr(1)), nullptr, 16));
        const std::uint8_t a = static_cast<std::uint8_t>((val >> 24) & 0xFFU);
        const std::uint8_t r = static_cast<std::uint8_t>((val >> 16) & 0xFFU);
        const std::uint8_t g = static_cast<std::uint8_t>((val >> 8) & 0xFFU);
        const std::uint8_t b = static_cast<std::uint8_t>(val & 0xFFU);
        return core::Color{ r, g, b, a };
    } catch (...) {
        return compat::nullopt;
    }
}

static auto propertyValueToJson(const PropertyValue& val) -> detail::JsonValue {
    const auto& var = val.GetVariant();

    if (const bool* const b = std::get_if<bool>(&var)) {
        return detail::JsonValue(*b);
    }
    if (const std::int32_t* const i32 = std::get_if<std::int32_t>(&var)) {
        return detail::JsonValue(*i32);
    }
    if (const std::int64_t* const i64 = std::get_if<std::int64_t>(&var)) {
        return detail::JsonValue(*i64);
    }
    if (const double* const d = std::get_if<double>(&var)) {
        return detail::JsonValue(*d);
    }
    if (const std::string* const s = std::get_if<std::string>(&var)) {
        return detail::JsonValue(*s);
    }
    if (const core::Point* const pt = std::get_if<core::Point>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["x"] = detail::JsonValue(pt->x);
        obj["y"] = detail::JsonValue(pt->y);
        return detail::JsonValue(std::move(obj));
    }
    if (const core::Size* const sz = std::get_if<core::Size>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["height"] = detail::JsonValue(sz->height);
        obj["width"] = detail::JsonValue(sz->width);
        return detail::JsonValue(std::move(obj));
    }
    if (const core::Rect* const rc = std::get_if<core::Rect>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["height"] = detail::JsonValue(rc->height);
        obj["width"] = detail::JsonValue(rc->width);
        obj["x"] = detail::JsonValue(rc->x);
        obj["y"] = detail::JsonValue(rc->y);
        return detail::JsonValue(std::move(obj));
    }
    if (const core::Thickness* const th = std::get_if<core::Thickness>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["bottom"] = detail::JsonValue(th->bottom);
        obj["left"] = detail::JsonValue(th->left);
        obj["right"] = detail::JsonValue(th->right);
        obj["top"] = detail::JsonValue(th->top);
        return detail::JsonValue(std::move(obj));
    }
    if (const layout::HorizontalAlignment* const ha = std::get_if<layout::HorizontalAlignment>(&var)) {
        switch (*ha) {
            case layout::HorizontalAlignment::Left:    return detail::JsonValue("Left");
            case layout::HorizontalAlignment::Center:  return detail::JsonValue("Center");
            case layout::HorizontalAlignment::Right:   return detail::JsonValue("Right");
            case layout::HorizontalAlignment::Stretch: return detail::JsonValue("Stretch");
        }
    }
    if (const layout::VerticalAlignment* const va = std::get_if<layout::VerticalAlignment>(&var)) {
        switch (*va) {
            case layout::VerticalAlignment::Top:     return detail::JsonValue("Top");
            case layout::VerticalAlignment::Center:  return detail::JsonValue("Center");
            case layout::VerticalAlignment::Bottom:  return detail::JsonValue("Bottom");
            case layout::VerticalAlignment::Stretch: return detail::JsonValue("Stretch");
        }
    }
    if (const layout::Orientation* const o = std::get_if<layout::Orientation>(&var)) {
        return detail::JsonValue((*o == layout::Orientation::Horizontal) ? "Horizontal" : "Vertical");
    }
    if (const layout::Visibility* const v = std::get_if<layout::Visibility>(&var)) {
        switch (*v) {
            case layout::Visibility::Visible:   return detail::JsonValue("Visible");
            case layout::Visibility::Hidden:    return detail::JsonValue("Hidden");
            case layout::Visibility::Collapsed: return detail::JsonValue("Collapsed");
        }
    }
    if (const core::Color* const c = std::get_if<core::Color>(&var)) {
        return detail::JsonValue(colorToHex(*c));
    }
    if (const BrushDescriptor* const brush = std::get_if<BrushDescriptor>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["type"] = (brush->type == BrushDescriptorType::Solid)
            ? detail::JsonValue("Solid")
            : detail::JsonValue("LinearGradient");
        obj["color"] = detail::JsonValue(colorToHex(brush->color));
        if (brush->type == BrushDescriptorType::LinearGradient) {
            obj["gradientEndColor"] = detail::JsonValue(colorToHex(brush->gradientEndColor));
        }
        return detail::JsonValue(std::move(obj));
    }
    if (const text::FontDescriptor* const font = std::get_if<text::FontDescriptor>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["family"] = detail::JsonValue(std::string(font->GetFamily()));
        obj["size"] = detail::JsonValue(font->GetSize());
        return detail::JsonValue(std::move(obj));
    }
    if (const ThemeTokenRef* const tok = std::get_if<ThemeTokenRef>(&var)) {
        detail::JsonValue::ObjectType obj;
        obj["$token"] = detail::JsonValue(tok->tokenName);
        obj["$tokenType"] = (tok->tokenType == ThemeTokenType::Color) ? detail::JsonValue("Color")
                          : (tok->tokenType == ThemeTokenType::Metric) ? detail::JsonValue("Metric") : detail::JsonValue("Typography");
        return detail::JsonValue(std::move(obj));
    }

    return detail::JsonValue(nullptr);
}

static auto jsonToPropertyValue(const detail::JsonValue& j) -> PropertyValue {
    if (j.IsBoolean()) {
        return PropertyValue(j.AsBool());
    }
    if (j.IsNumber()) {
        return PropertyValue(j.AsDouble());
    }
    if (j.IsString()) {
        const std::string& s = j.AsString();
        if (s.size() == 9 && s[0] == '#') {
            const auto c = hexToColor(s);
            if (c.has_value()) return PropertyValue(*c);
        }
        if (s == "Left") return PropertyValue(layout::HorizontalAlignment::Left);
        if (s == "Center") return PropertyValue(layout::HorizontalAlignment::Center);
        if (s == "Right") return PropertyValue(layout::HorizontalAlignment::Right);
        if (s == "Stretch") return PropertyValue(layout::HorizontalAlignment::Stretch);
        if (s == "Top") return PropertyValue(layout::VerticalAlignment::Top);
        if (s == "Bottom") return PropertyValue(layout::VerticalAlignment::Bottom);
        if (s == "Horizontal") return PropertyValue(layout::Orientation::Horizontal);
        if (s == "Vertical") return PropertyValue(layout::Orientation::Vertical);
        if (s == "Visible") return PropertyValue(layout::Visibility::Visible);
        if (s == "Hidden") return PropertyValue(layout::Visibility::Hidden);
        if (s == "Collapsed") return PropertyValue(layout::Visibility::Collapsed);
        return PropertyValue(s);
    }
    if (j.IsObject()) {
        const auto& obj = j.AsObject();
        if (obj.count("$token") > 0) {
            ThemeTokenRef ref;
            ref.tokenName = obj.at("$token").AsString();
            if (obj.count("$tokenType") > 0) {
                const std::string& t = obj.at("$tokenType").AsString();
                if (t == "Metric") ref.tokenType = ThemeTokenType::Metric;
                else if (t == "Typography") ref.tokenType = ThemeTokenType::Typography;
                else ref.tokenType = ThemeTokenType::Color;
            }
            return PropertyValue(std::move(ref));
        }
        if (obj.count("x") > 0 && obj.count("y") > 0 && obj.count("width") > 0 && obj.count("height") > 0) {
            return PropertyValue(core::Rect(
                static_cast<float>(obj.at("x").AsDouble()),
                static_cast<float>(obj.at("y").AsDouble()),
                static_cast<float>(obj.at("width").AsDouble()),
                static_cast<float>(obj.at("height").AsDouble())
            ));
        }
        if (obj.count("x") > 0 && obj.count("y") > 0) {
            return PropertyValue(core::Point(
                static_cast<float>(obj.at("x").AsDouble()),
                static_cast<float>(obj.at("y").AsDouble())
            ));
        }
        if (obj.count("width") > 0 && obj.count("height") > 0) {
            return PropertyValue(core::Size(
                static_cast<float>(obj.at("width").AsDouble()),
                static_cast<float>(obj.at("height").AsDouble())
            ));
        }
        if (obj.count("left") > 0 && obj.count("top") > 0 && obj.count("right") > 0 && obj.count("bottom") > 0) {
            return PropertyValue(core::Thickness(
                static_cast<float>(obj.at("left").AsDouble()),
                static_cast<float>(obj.at("top").AsDouble()),
                static_cast<float>(obj.at("right").AsDouble()),
                static_cast<float>(obj.at("bottom").AsDouble())
            ));
        }
        if (obj.count("family") > 0 && obj.count("size") > 0) {
            return PropertyValue(text::FontDescriptor(
                obj.at("family").AsString(),
                static_cast<float>(obj.at("size").AsDouble())
            ));
        }
        if (obj.count("type") > 0 && obj.at("type").AsString() == "Solid" && obj.count("color") > 0) {
            BrushDescriptor b;
            b.type = BrushDescriptorType::Solid;
            const auto c = hexToColor(obj.at("color").AsString());
            if (c.has_value()) b.color = *c;
            return PropertyValue(b);
        }
    }

    return PropertyValue{};
}

static auto serializeNode(const WidgetNode* const node) -> detail::JsonValue {
    if (!node) {
        return detail::JsonValue(nullptr);
    }

    detail::JsonValue::ObjectType nodeObj;
    nodeObj["id"] = detail::JsonValue(node->GetName());
    nodeObj["uuid"] = detail::JsonValue(node->GetUuid());
    nodeObj["type"] = detail::JsonValue(std::string(NodeTypeName(node->GetType())));

    // 1. Own properties (Default Value Elision) / 自身屬性 (預設值剔除)
    detail::JsonValue::ObjectType propsObj;
    for (const auto& kv : node->GetAllProperties()) {
        if (!PropertyMetadataRegistry::IsDefaultValue(node->GetType(), kv.first, kv.second)) {
            propsObj[kv.first] = propertyValueToJson(kv.second);
        }
    }
    nodeObj["properties"] = detail::JsonValue(std::move(propsObj));

    // 2. Attached properties / 附加屬性
    detail::JsonValue::ObjectType attachedObj;
    for (const auto& kv : node->GetAllAttachedProperties()) {
        attachedObj[kv.first] = propertyValueToJson(kv.second);
    }
    nodeObj["attachedProperties"] = detail::JsonValue(std::move(attachedObj));

    // 3. Event bindings / 事件綁定
    detail::JsonValue::ArrayType eventsArr;
    for (const auto& ev : node->GetEventBindings()) {
        detail::JsonValue::ObjectType evObj;
        evObj["eventName"] = detail::JsonValue(ev.eventName);
        evObj["handlerName"] = detail::JsonValue(ev.handlerName);
        eventsArr.push_back(detail::JsonValue(std::move(evObj)));
    }
    nodeObj["events"] = detail::JsonValue(std::move(eventsArr));

    // 4. Data bindings / 資料綁定
    detail::JsonValue::ArrayType bindingsArr;
    for (const auto& b : node->GetDataBindings()) {
        detail::JsonValue::ObjectType bObj;
        bObj["mode"] = detail::JsonValue((b.mode == BindingMode::OneWay) ? "OneWay" : "TwoWay");
        bObj["propertyName"] = detail::JsonValue(b.propertyName);
        bObj["sourcePath"] = detail::JsonValue(b.sourcePath);
        bindingsArr.push_back(detail::JsonValue(std::move(bObj)));
    }
    nodeObj["bindings"] = detail::JsonValue(std::move(bindingsArr));

    // 5. Grid row/column definitions / Grid 行列定義
    if (node->GetType() == NodeType::Grid) {
        detail::JsonValue::ObjectType layoutDefObj;
        detail::JsonValue::ArrayType rowsArr;
        for (const auto& row : node->GetRowDefinitions()) {
            detail::JsonValue::ObjectType rowObj;
            rowObj["type"] = (row.height.type == layout::GridUnitType::Pixel) ? detail::JsonValue("Pixel")
                           : (row.height.type == layout::GridUnitType::Auto)  ? detail::JsonValue("Auto") : detail::JsonValue("Star");
            rowObj["value"] = detail::JsonValue(row.height.value);
            rowsArr.push_back(detail::JsonValue(std::move(rowObj)));
        }
        layoutDefObj["rows"] = detail::JsonValue(std::move(rowsArr));

        detail::JsonValue::ArrayType colsArr;
        for (const auto& col : node->GetColumnDefinitions()) {
            detail::JsonValue::ObjectType colObj;
            colObj["type"] = (col.width.type == layout::GridUnitType::Pixel) ? detail::JsonValue("Pixel")
                           : (col.width.type == layout::GridUnitType::Auto)  ? detail::JsonValue("Auto") : detail::JsonValue("Star");
            colObj["value"] = detail::JsonValue(col.width.value);
            colsArr.push_back(detail::JsonValue(std::move(colObj)));
        }
        layoutDefObj["columns"] = detail::JsonValue(std::move(colsArr));
        nodeObj["layoutDefinitions"] = detail::JsonValue(std::move(layoutDefObj));
    }

    // 6. Recursive child list / 遞迴子節點清單
    detail::JsonValue::ArrayType childrenArr;
    for (const auto& child : node->GetChildren()) {
        childrenArr.push_back(serializeNode(child.get()));
    }
    nodeObj["children"] = detail::JsonValue(std::move(childrenArr));

    return detail::JsonValue(std::move(nodeObj));
}

static auto deserializeNode(
    const detail::JsonValue& j,
    const std::string& path
) -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError> {
    if (!j.IsObject()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidJson;
        err.message = "Node at path must be an object";
        err.jsonPointer = path;
        return compat::unexpected(std::move(err));
    }

    const auto* const typeVal = j.Find("type");
    if (!typeVal || !typeVal->IsString()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidJson;
        err.message = "Node missing 'type' string property";
        err.jsonPointer = path + "/type";
        return compat::unexpected(std::move(err));
    }

    const auto nodeTypeOpt = NodeTypeFromString(typeVal->AsString());
    if (!nodeTypeOpt.has_value()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidJson;
        err.message = "Unknown node type: " + typeVal->AsString();
        err.jsonPointer = path + "/type";
        return compat::unexpected(std::move(err));
    }

    std::string idStr;
    if (const auto* const idVal = j.Find("id")) {
        if (idVal->IsString()) idStr = idVal->AsString();
    }

    std::string uuidStr;
    if (const auto* const uuidVal = j.Find("uuid")) {
        if (uuidVal->IsString()) uuidStr = uuidVal->AsString();
    }

    auto node = std::make_unique<WidgetNode>(nodeTypeOpt.value(), std::move(uuidStr), std::move(idStr));

    // 1. Own properties / 自身屬性
    if (const auto* const propsVal = j.Find("properties")) {
        if (propsVal->IsObject()) {
            for (const auto& kv : propsVal->AsObject()) {
                node->SetProperty(kv.first, jsonToPropertyValue(kv.second));
            }
        }
    }

    // 2. Attached properties / 附加屬性
    if (const auto* const attVal = j.Find("attachedProperties")) {
        if (attVal->IsObject()) {
            for (const auto& kv : attVal->AsObject()) {
                node->SetAttachedProperty(kv.first, jsonToPropertyValue(kv.second));
            }
        }
    }

    // 3. Events / 事件
    if (const auto* const evArr = j.Find("events")) {
        if (evArr->IsArray()) {
            for (const auto& item : evArr->AsArray()) {
                if (item.IsObject()) {
                    EventBindingDescriptor ev;
                    if (const auto* const en = item.Find("eventName")) ev.eventName = en->AsString();
                    if (const auto* const hn = item.Find("handlerName")) ev.handlerName = hn->AsString();
                    node->AddEventBinding(std::move(ev));
                }
            }
        }
    }

    // 4. Data bindings / 綁定
    if (const auto* const bArr = j.Find("bindings")) {
        if (bArr->IsArray()) {
            for (const auto& item : bArr->AsArray()) {
                if (item.IsObject()) {
                    DataBindingDescriptor bd;
                    if (const auto* const pn = item.Find("propertyName")) bd.propertyName = pn->AsString();
                    if (const auto* const sp = item.Find("sourcePath")) bd.sourcePath = sp->AsString();
                    if (const auto* const md = item.Find("mode")) {
                        bd.mode = (md->AsString() == "TwoWay") ? BindingMode::TwoWay : BindingMode::OneWay;
                    }
                    node->AddDataBinding(std::move(bd));
                }
            }
        }
    }

    // 5. Grid row/column definitions / Grid 行列定義
    if (nodeTypeOpt.value() == NodeType::Grid) {
        if (const auto* const ldef = j.Find("layoutDefinitions")) {
            if (ldef->IsObject()) {
                if (const auto* const rows = ldef->Find("rows")) {
                    if (rows->IsArray()) {
                        std::vector<layout::RowDefinition> rowList;
                        for (const auto& r : rows->AsArray()) {
                            if (r.IsObject()) {
                                const std::string t = r.Find("type") ? r.Find("type")->AsString() : "Star";
                                const float val = r.Find("value") ? static_cast<float>(r.Find("value")->AsDouble()) : 1.0f;
                                const auto unit = (t == "Pixel") ? layout::GridUnitType::Pixel
                                                : (t == "Auto")  ? layout::GridUnitType::Auto : layout::GridUnitType::Star;
                                rowList.emplace_back(layout::GridLength(val, unit));
                            }
                        }
                        node->SetRowDefinitions(std::move(rowList));
                    }
                }
                if (const auto* const cols = ldef->Find("columns")) {
                    if (cols->IsArray()) {
                        std::vector<layout::ColumnDefinition> colList;
                        for (const auto& c : cols->AsArray()) {
                            if (c.IsObject()) {
                                const std::string t = c.Find("type") ? c.Find("type")->AsString() : "Star";
                                const float val = c.Find("value") ? static_cast<float>(c.Find("value")->AsDouble()) : 1.0f;
                                const auto unit = (t == "Pixel") ? layout::GridUnitType::Pixel
                                                : (t == "Auto")  ? layout::GridUnitType::Auto : layout::GridUnitType::Star;
                                colList.emplace_back(layout::GridLength(val, unit));
                            }
                        }
                        node->SetColumnDefinitions(std::move(colList));
                    }
                }
            }
        }
    }

    // 6. Children / 子節點
    if (const auto* const chVal = j.Find("children")) {
        if (chVal->IsArray()) {
            const auto& arr = chVal->AsArray();
            for (std::size_t i = 0; i < arr.size(); ++i) {
                const std::string childPath = path + "/children/" + std::to_string(i);
                auto childRes = deserializeNode(arr[i], childPath);
                if (!childRes.has_value()) {
                    return compat::unexpected(childRes.error());
                }
                auto addRes = node->AddChild(std::move(childRes.value()));
                if (!addRes.has_value()) {
                    DesignerError err = addRes.error();
                    err.jsonPointer = childPath;
                    return compat::unexpected(std::move(err));
                }
            }
        }
    }

    return node;
}

} // anonymous namespace

auto FormSerializer::Serialize(const FormDocumentNode& doc) -> compat::expected<std::string, DesignerError> {
    detail::JsonValue::ObjectType rootObj;
    rootObj["schemaVersion"] = detail::JsonValue(CurrentSchemaVersion);

    // FormSettings / 表單組態
    const auto& s = doc.GetSettings();
    detail::JsonValue::ObjectType settingsObj;
    if (s.documentKind == DocumentKind::Page) {
        settingsObj["documentKind"] = detail::JsonValue("Page");
    }
    if (!s.resultType.empty()) {
        settingsObj["resultType"] = detail::JsonValue(s.resultType);
    }
    settingsObj["className"] = detail::JsonValue(s.className);
    settingsObj["targetNamespace"] = detail::JsonValue(s.targetNamespace);
    settingsObj["title"] = detail::JsonValue(s.title);
    settingsObj["defaultTheme"] = detail::JsonValue(s.defaultTheme);
    settingsObj["startPosition"] = detail::JsonValue(s.startPosition);
    settingsObj["windowState"] = detail::JsonValue(s.windowState);
    settingsObj["useMvvm"] = detail::JsonValue(s.useMvvm);
    settingsObj["useIoC"] = detail::JsonValue(s.useIoC);
    settingsObj["topmost"] = detail::JsonValue(s.topmost);
    settingsObj["showInTaskbar"] = detail::JsonValue(s.showInTaskbar);
    settingsObj["autoSize"] = detail::JsonValue(s.autoSize);
    settingsObj["autoSizeMode"] = detail::JsonValue(s.autoSizeMode);

    detail::JsonValue::ObjectType sizeObj;
    sizeObj["width"] = detail::JsonValue(s.initialSize.width);
    sizeObj["height"] = detail::JsonValue(s.initialSize.height);
    settingsObj["initialSize"] = detail::JsonValue(std::move(sizeObj));

    rootObj["formSettings"] = detail::JsonValue(std::move(settingsObj));

    // Root Widget / 根控制項
    if (doc.GetRoot()) {
        rootObj["root"] = serializeNode(doc.GetRoot());
    } else {
        rootObj["root"] = detail::JsonValue(nullptr);
    }

    const detail::JsonValue jsonRoot(std::move(rootObj));
    return jsonRoot.ToString(0);
}

auto FormSerializer::Deserialize(const compat::string_view jsonText) -> compat::expected<std::unique_ptr<FormDocumentNode>, DesignerError> {
    return detail::JsonValue::Parse(jsonText)
        .and_then([](const detail::JsonValue& rootVal) -> compat::expected<std::unique_ptr<FormDocumentNode>, DesignerError> {
            if (!rootVal.IsObject()) {
                DesignerError err;
                err.code = DesignerErrorCode::InvalidJson;
                err.message = "JSON root must be an object";
                err.jsonPointer = "/";
                return compat::unexpected(std::move(err));
            }

            // Check schemaVersion / 檢查 schemaVersion
            const auto* const verVal = rootVal.Find("schemaVersion");
            if (!verVal || !verVal->IsString()) {
                DesignerError err;
                err.code = DesignerErrorCode::SchemaMismatch;
                err.message = "Missing or invalid schemaVersion";
                err.jsonPointer = "/schemaVersion";
                return compat::unexpected(std::move(err));
            }

            FormSettings settings;
            if (const auto* const setVal = rootVal.Find("formSettings")) {
                if (setVal->IsObject()) {
                    if (const auto* const dk = setVal->Find("documentKind")) {
                        settings.documentKind = (dk->AsString() == "Page") ? DocumentKind::Page : DocumentKind::Form;
                    }
                    if (const auto* const rt = setVal->Find("resultType")) settings.resultType = rt->AsString();
                    if (const auto* const cn = setVal->Find("className")) settings.className = cn->AsString();
                    if (const auto* const ns = setVal->Find("targetNamespace")) settings.targetNamespace = ns->AsString();
                    if (const auto* const tl = setVal->Find("title")) settings.title = tl->AsString();
                    if (const auto* const dt = setVal->Find("defaultTheme")) settings.defaultTheme = dt->AsString();
                    if (const auto* const sp = setVal->Find("startPosition")) settings.startPosition = sp->AsString();
                    if (const auto* const ws = setVal->Find("windowState")) settings.windowState = ws->AsString();
                    if (const auto* const mv = setVal->Find("useMvvm")) settings.useMvvm = mv->AsBool();
                    if (const auto* const ic = setVal->Find("useIoC")) settings.useIoC = ic->AsBool();
                    if (const auto* const tm = setVal->Find("topmost")) settings.topmost = tm->AsBool();
                    if (const auto* const tb = setVal->Find("showInTaskbar")) settings.showInTaskbar = tb->AsBool();
                    if (const auto* const as = setVal->Find("autoSize")) settings.autoSize = as->AsBool();
                    if (const auto* const asm_ = setVal->Find("autoSizeMode")) settings.autoSizeMode = asm_->AsString();
                    if (const auto* const sz = setVal->Find("initialSize")) {
                        if (sz->IsObject()) {
                            if (const auto* const w = sz->Find("width")) settings.initialSize.width = static_cast<float>(w->AsDouble());
                            if (const auto* const h = sz->Find("height")) settings.initialSize.height = static_cast<float>(h->AsDouble());
                        }
                    }
                }
            }

            auto doc = std::make_unique<FormDocumentNode>(std::move(settings));
            if (const auto* const idVal = rootVal.Find("documentId"); idVal && idVal->IsString()) {
                doc->SetDocumentId(idVal->AsString());
            }

            if (const auto* const rVal = rootVal.Find("root")) {
                if (!rVal->IsNull()) {
                    return deserializeNode(*rVal, "/root")
                        .transform([&doc](std::unique_ptr<WidgetNode> rootNode) -> std::unique_ptr<FormDocumentNode> {
                            doc->SetRoot(std::move(rootNode));
                            return std::move(doc);
                        });
                }
            }

            return doc;
        });
}

} // namespace designer
} // namespace cppui
