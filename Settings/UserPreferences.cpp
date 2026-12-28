#include "UserPreferences.h"

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <variant>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#endif

namespace probhat_feri::settings {

namespace {

// ---------------------------------------------------------------------------
// Minimal strict JSON AST, parser, and writer (zero external dependencies)
// ---------------------------------------------------------------------------
struct JsonValue;
using JsonObject = std::map<std::string, JsonValue>;
using JsonArray = std::vector<JsonValue>;

struct JsonValue {
    std::variant<std::nullptr_t, bool, std::int64_t, std::string, JsonArray, JsonObject> data =
        nullptr;

    [[nodiscard]] bool IsBool() const noexcept { return std::holds_alternative<bool>(data); }
    [[nodiscard]] bool IsInt() const noexcept { return std::holds_alternative<std::int64_t>(data); }
    [[nodiscard]] bool IsString() const noexcept { return std::holds_alternative<std::string>(data); }
    [[nodiscard]] bool IsArray() const noexcept { return std::holds_alternative<JsonArray>(data); }
    [[nodiscard]] bool IsObject() const noexcept { return std::holds_alternative<JsonObject>(data); }
};

class JsonParser {
public:
    explicit JsonParser(std::string_view input) : input_(input) {}

    [[nodiscard]] Status Parse(JsonValue& outRoot) {
        SkipWhitespace();
        Status status = ParseValue(outRoot, 0);
        if (!status.IsOk()) {
            return status;
        }
        SkipWhitespace();
        if (pos_ != input_.size()) {
            return Error("Unexpected trailing characters in JSON.");
        }
        return Status::Ok();
    }

private:
    static constexpr int kMaxDepth = 16;

    void SkipWhitespace() noexcept {
        while (pos_ < input_.size() &&
               (input_[pos_] == ' ' || input_[pos_] == '\t' ||
                input_[pos_] == '\r' || input_[pos_] == '\n')) {
            ++pos_;
        }
    }

    [[nodiscard]] Status Error(const std::string& msg) const {
        return Status::MakeError(
            StatusCode::EncodingError,
            msg + " (at offset " + std::to_string(pos_) + ")");
    }

    [[nodiscard]] Status ParseValue(JsonValue& out, int depth) {
        if (depth > kMaxDepth) {
            return Error("JSON nesting depth exceeded.");
        }
        SkipWhitespace();
        if (pos_ >= input_.size()) {
            return Error("Unexpected end of JSON input.");
        }

        const char ch = input_[pos_];
        if (ch == '{') {
            return ParseObject(out, depth + 1);
        }
        if (ch == '[') {
            return ParseArray(out, depth + 1);
        }
        if (ch == '"') {
            std::string str;
            Status s = ParseString(str);
            if (!s.IsOk()) {
                return s;
            }
            out.data = std::move(str);
            return Status::Ok();
        }
        if (ch == 't') {
            return ParseLiteral("true", true, out);
        }
        if (ch == 'f') {
            return ParseLiteral("false", false, out);
        }
        if (ch == 'n') {
            if (input_.substr(pos_, 4) == "null") {
                pos_ += 4;
                out.data = nullptr;
                return Status::Ok();
            }
            return Error("Invalid literal.");
        }
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) {
            return ParseInteger(out);
        }
        return Error("Unexpected token in JSON.");
    }

    [[nodiscard]] Status ParseLiteral(std::string_view literal, bool value, JsonValue& out) {
        if (input_.substr(pos_, literal.size()) != literal) {
            return Error("Invalid literal.");
        }
        pos_ += literal.size();
        out.data = value;
        return Status::Ok();
    }

    [[nodiscard]] Status ParseInteger(JsonValue& out) {
        const std::size_t start = pos_;
        if (input_[pos_] == '-') {
            ++pos_;
        }
        if (pos_ >= input_.size() || !std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            return Error("Invalid number.");
        }
        while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
        if (pos_ < input_.size() && (input_[pos_] == '.' || input_[pos_] == 'e' || input_[pos_] == 'E')) {
            return Error("Only integer numbers are supported in preferences JSON.");
        }
        const std::string token(input_.substr(start, pos_ - start));
        try {
            out.data = static_cast<std::int64_t>(std::stoll(token));
            return Status::Ok();
        } catch (...) {
            return Error("Integer overflow in JSON.");
        }
    }

    [[nodiscard]] Status ParseHex4(std::uint32_t& outCode) {
        if (pos_ + 4 > input_.size()) {
            return Error("Incomplete \\u escape sequence.");
        }
        std::uint32_t val = 0;
        for (int i = 0; i < 4; ++i) {
            const char h = input_[pos_++];
            val <<= 4;
            if (h >= '0' && h <= '9') {
                val |= static_cast<std::uint32_t>(h - '0');
            } else if (h >= 'a' && h <= 'f') {
                val |= static_cast<std::uint32_t>(10 + (h - 'a'));
            } else if (h >= 'A' && h <= 'F') {
                val |= static_cast<std::uint32_t>(10 + (h - 'A'));
            } else {
                return Error("Invalid hex digit in \\u escape.");
            }
        }
        outCode = val;
        return Status::Ok();
    }

    static void AppendUtf8(std::string& target, std::uint32_t cp) {
        if (cp <= 0x7Fu) {
            target.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FFu) {
            target.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            target.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp <= 0xFFFFu) {
            target.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            target.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            target.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            target.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            target.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            target.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            target.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }

    [[nodiscard]] Status ParseString(std::string& out) {
        if (pos_ >= input_.size() || input_[pos_] != '"') {
            return Error("Expected '\"'.");
        }
        ++pos_;
        out.clear();
        while (pos_ < input_.size()) {
            const char ch = input_[pos_++];
            if (ch == '"') {
                return Status::Ok();
            }
            if (static_cast<unsigned char>(ch) < 0x20u) {
                return Error("Unescaped control character in JSON string.");
            }
            if (ch != '\\') {
                out.push_back(ch);
                continue;
            }
            if (pos_ >= input_.size()) {
                return Error("Unterminated escape sequence.");
            }
            const char esc = input_[pos_++];
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    std::uint32_t code = 0;
                    Status s = ParseHex4(code);
                    if (!s.IsOk()) {
                        return s;
                    }
                    if (code >= 0xD800u && code <= 0xDBFFu) {
                        if (pos_ + 2 > input_.size() || input_[pos_] != '\\' || input_[pos_ + 1] != 'u') {
                            return Error("Unpaired UTF-16 high surrogate.");
                        }
                        pos_ += 2;
                        std::uint32_t low = 0;
                        s = ParseHex4(low);
                        if (!s.IsOk() || low < 0xDC00u || low > 0xDFFFu) {
                            return Error("Invalid UTF-16 low surrogate.");
                        }
                        code = 0x10000u + (((code - 0xD800u) << 10) | (low - 0xDC00u));
                    }
                    AppendUtf8(out, code);
                    break;
                }
                default:
                    return Error("Invalid escape character in JSON string.");
            }
        }
        return Error("Unterminated JSON string.");
    }

    [[nodiscard]] Status ParseArray(JsonValue& out, int depth) {
        ++pos_;  // '['
        JsonArray arr;
        SkipWhitespace();
        if (pos_ < input_.size() && input_[pos_] == ']') {
            ++pos_;
            out.data = std::move(arr);
            return Status::Ok();
        }
        while (pos_ < input_.size()) {
            JsonValue item;
            Status s = ParseValue(item, depth);
            if (!s.IsOk()) {
                return s;
            }
            arr.push_back(std::move(item));
            SkipWhitespace();
            if (pos_ >= input_.size()) {
                return Error("Unterminated JSON array.");
            }
            if (input_[pos_] == ']') {
                ++pos_;
                out.data = std::move(arr);
                return Status::Ok();
            }
            if (input_[pos_] != ',') {
                return Error("Expected ',' or ']' in JSON array.");
            }
            ++pos_;
        }
        return Error("Unterminated JSON array.");
    }

    [[nodiscard]] Status ParseObject(JsonValue& out, int depth) {
        ++pos_;  // '{'
        JsonObject obj;
        SkipWhitespace();
        if (pos_ < input_.size() && input_[pos_] == '}') {
            ++pos_;
            out.data = std::move(obj);
            return Status::Ok();
        }
        while (pos_ < input_.size()) {
            SkipWhitespace();
            std::string key;
            Status s = ParseString(key);
            if (!s.IsOk()) {
                return s;
            }
            SkipWhitespace();
            if (pos_ >= input_.size() || input_[pos_] != ':') {
                return Error("Expected ':' after JSON object key.");
            }
            ++pos_;
            JsonValue val;
            s = ParseValue(val, depth);
            if (!s.IsOk()) {
                return s;
            }
            obj[std::move(key)] = std::move(val);
            SkipWhitespace();
            if (pos_ >= input_.size()) {
                return Error("Unterminated JSON object.");
            }
            if (input_[pos_] == '}') {
                ++pos_;
                out.data = std::move(obj);
                return Status::Ok();
            }
            if (input_[pos_] != ',') {
                return Error("Expected ',' or '}' in JSON object.");
            }
            ++pos_;
        }
        return Error("Unterminated JSON object.");
    }

    std::string_view input_;
    std::size_t pos_ = 0;
};

[[nodiscard]] std::string EscapeJsonString(std::string_view raw) {
    std::string out;
    out.reserve(raw.size() + 2);
    out.push_back('"');
    for (char ch : raw) {
        const unsigned char u = static_cast<unsigned char>(ch);
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (u < 0x20u) {
                    static constexpr char kHex[] = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(kHex[(u >> 4) & 0x0Fu]);
                    out.push_back(kHex[u & 0x0Fu]);
                } else {
                    out.push_back(ch);
                }
                break;
        }
    }
    out.push_back('"');
    return out;
}

void WriteHotkeyJson(std::ostringstream& os, const HotkeyBinding& binding, const char* indent) {
    os << "{\n";
    os << indent << "  \"modifiers\": [";
    const auto mods = HotkeySettings::ModifiersToStrings(binding.modifiers);
    for (std::size_t i = 0; i < mods.size(); ++i) {
        if (i > 0) {
            os << ", ";
        }
        os << EscapeJsonString(mods[i]);
    }
    os << "],\n";
    os << indent << "  \"key\": "
       << EscapeJsonString(HotkeySettings::VirtualKeyToLabel(binding.virtualKey)) << ",\n";
    os << indent << "  \"display\": " << EscapeJsonString(binding.displayText) << "\n";
    os << indent << "}";
}

[[nodiscard]] const JsonValue* FindField(const JsonObject& obj, const std::string& key) noexcept {
    const auto it = obj.find(key);
    return (it != obj.end()) ? &it->second : nullptr;
}

void ReadBool(const JsonObject& obj, const std::string& key, bool& target) {
    if (const JsonValue* v = FindField(obj, key); v != nullptr && v->IsBool()) {
        target = std::get<bool>(v->data);
    }
}

void ReadString(const JsonObject& obj, const std::string& key, std::string& target) {
    if (const JsonValue* v = FindField(obj, key); v != nullptr && v->IsString()) {
        target = std::get<std::string>(v->data);
    }
}

void ReadInt(const JsonObject& obj, const std::string& key, int& target) {
    if (const JsonValue* v = FindField(obj, key); v != nullptr && v->IsInt()) {
        const std::int64_t raw = std::get<std::int64_t>(v->data);
        if (raw >= -32768 && raw <= 32768) {
            target = static_cast<int>(raw);
        }
    }
}

[[nodiscard]] Status ReadHotkeyBinding(const JsonObject& obj,
                                       const std::string& key,
                                       EngineId targetEngine,
                                       HotkeyBinding& target) {
    const JsonValue* v = FindField(obj, key);
    if (v == nullptr) {
        return Status::Ok();
    }
    if (!v->IsObject()) {
        return Status::MakeError(
            StatusCode::EncodingError, "Hotkey entry '" + key + "' must be a JSON object.");
    }
    const auto& entry = std::get<JsonObject>(v->data);
    HotkeyBinding parsed = target;
    parsed.targetEngine = targetEngine;

    if (const JsonValue* modsVal = FindField(entry, "modifiers")) {
        if (!modsVal->IsArray()) {
            return Status::MakeError(
                StatusCode::EncodingError, "Hotkey modifiers for '" + key + "' must be an array.");
        }
        std::vector<std::string> modNames;
        for (const auto& item : std::get<JsonArray>(modsVal->data)) {
            if (!item.IsString()) {
                return Status::MakeError(
                    StatusCode::EncodingError, "Hotkey modifier name must be a string.");
            }
            modNames.push_back(std::get<std::string>(item.data));
        }
        ModifierFlags flags = ModifierFlags::None;
        const Status modStatus = HotkeySettings::StringsToModifiers(modNames, flags);
        if (!modStatus.IsOk()) {
            return modStatus;
        }
        parsed.modifiers = flags;
    }

    if (const JsonValue* keyVal = FindField(entry, "key")) {
        if (!keyVal->IsString()) {
            return Status::MakeError(
                StatusCode::EncodingError, "Hotkey key for '" + key + "' must be a string.");
        }
        const std::uint32_t vk = HotkeySettings::LabelToVirtualKey(std::get<std::string>(keyVal->data));
        if (vk == 0) {
            return Status::MakeError(
                StatusCode::InvalidArgument,
                "Unsupported hotkey key label: " + std::get<std::string>(keyVal->data));
        }
        parsed.virtualKey = vk;
    }

    if (const JsonValue* dispVal = FindField(entry, "display"); dispVal != nullptr && dispVal->IsString()) {
        parsed.displayText = std::get<std::string>(dispVal->data);
    } else {
        parsed.displayText = HotkeySettings::FormatDisplayText(parsed.modifiers, parsed.virtualKey);
    }

    target = parsed;
    return Status::Ok();
}

[[nodiscard]] std::filesystem::path PathFromUtf8(const std::string& utf8) {
    const std::u8string u8(utf8.begin(), utf8.end());
    return std::filesystem::path(u8);
}

#ifdef _WIN32
[[nodiscard]] std::string WideToUtf8(const wchar_t* wide) {
    if (wide == nullptr || wide[0] == L'\0') {
        return {};
    }
    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed - 1), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, out.data(), needed, nullptr, nullptr);
    return out;
}
#endif

}  // namespace

UserPreferences UserPreferences::CreateDefault() {
    return UserPreferences{};
}

Status UserPreferences::Validate() const {
    if (schemaVersion != kCurrentSchemaVersion) {
        return Status::MakeError(
            StatusCode::Unsupported,
            "Unsupported preferences schema version: " + std::to_string(schemaVersion));
    }
    Status status = general.Validate();
    if (!status.IsOk()) {
        return status;
    }
    status = layout.Validate();
    if (!status.IsOk()) {
        return status;
    }
    status = fonts.Validate();
    if (!status.IsOk()) {
        return status;
    }
    return hotkeys.Validate();
}

std::string UserPreferences::SerializeToJson() const {
    const char* bijoyModeStr =
        (layout.bijoyOutputMode == bijoy::BijoyOutputMode::ClassicAnsi)
            ? "classic_ansi"
            : "unicode";

    std::ostringstream os;
    os << "{\n";
    os << "  \"schemaVersion\": " << schemaVersion << ",\n";

    os << "  \"general\": {\n";
    os << "    \"uiLanguage\": " << EscapeJsonString(general.uiLanguage) << ",\n";
    os << "    \"launchOnStartup\": " << (general.launchOnStartup ? "true" : "false") << ",\n";
    os << "    \"interfaceMode\": " << EscapeJsonString(InterfaceModeToKey(general.interfaceMode)) << ",\n";
    os << "    \"floatingBarX\": " << general.floatingBarX << ",\n";
    os << "    \"floatingBarY\": " << general.floatingBarY << ",\n";
    os << "    \"showStatusIndicator\": " << (general.showStatusIndicator ? "true" : "false") << ",\n";
    os << "    \"showPreviewBar\": " << (general.showPreviewBar ? "true" : "false") << ",\n";
    os << "    \"soundFeedback\": " << (general.soundFeedback ? "true" : "false") << ",\n";
    os << "    \"commitCompositionOnFocusLoss\": "
       << (general.commitCompositionOnFocusLoss ? "true" : "false") << ",\n";
    os << "    \"commitCompositionOnEngineSwitch\": "
       << (general.commitCompositionOnEngineSwitch ? "true" : "false") << "\n";
    os << "  },\n";

    os << "  \"layout\": {\n";
    os << "    \"defaultActiveEngine\": "
       << EscapeJsonString(EngineIdToKey(layout.defaultActiveEngine)) << ",\n";
    os << "    \"provatFeriEnabled\": " << (layout.provatFeriEnabled ? "true" : "false") << ",\n";
    os << "    \"bijoy52Enabled\": " << (layout.bijoy52Enabled ? "true" : "false") << ",\n";
    os << "    \"englishEnabled\": " << (layout.englishEnabled ? "true" : "false") << ",\n";
    os << "    \"provatUseBengaliDigits\": "
       << (layout.provatUseBengaliDigits ? "true" : "false") << ",\n";
    os << "    \"bijoyOutputMode\": " << EscapeJsonString(bijoyModeStr) << ",\n";
    os << "    \"bijoyUseBengaliDigits\": "
       << (layout.bijoyUseBengaliDigits ? "true" : "false") << ",\n";
    os << "    \"englishPassThroughMode\": "
       << (layout.englishPassThroughMode ? "true" : "false") << "\n";
    os << "  },\n";

    os << "  \"fonts\": {\n";
    os << "    \"provat_feri\": " << EscapeJsonString(fonts.provatFeriFont) << ",\n";
    os << "    \"bijoy_52\": " << EscapeJsonString(fonts.bijoy52Font) << ",\n";
    os << "    \"english\": " << EscapeJsonString(fonts.englishFont) << "\n";
    os << "  },\n";

    os << "  \"hotkeys\": {\n";
    os << "    \"allowUserCustomization\": "
       << (hotkeys.allowUserCustomization ? "true" : "false") << ",\n";
    os << "    \"preventDuplicateRegistration\": "
       << (hotkeys.preventDuplicateRegistration ? "true" : "false") << ",\n";
    os << "    \"reportConflictsWithoutSilentOverride\": "
       << (hotkeys.reportConflictsWithoutSilentOverride ? "true" : "false") << ",\n";
    os << "    \"altGrAware\": " << (hotkeys.altGrAware ? "true" : "false") << ",\n";
    os << "    \"provat_feri\": ";
    WriteHotkeyJson(os, hotkeys.provatFeri, "    ");
    os << ",\n";
    os << "    \"bijoy_52\": ";
    WriteHotkeyJson(os, hotkeys.bijoy52, "    ");
    os << ",\n";
    os << "    \"english\": ";
    WriteHotkeyJson(os, hotkeys.english, "    ");
    os << "\n";
    os << "  }\n";
    os << "}\n";
    return os.str();
}

Status UserPreferences::DeserializeFromJson(const std::string& jsonText,
                                            UserPreferences& outPreferences) {
    JsonValue root;
    JsonParser parser(jsonText);
    const Status parseStatus = parser.Parse(root);
    if (!parseStatus.IsOk()) {
        return parseStatus;
    }
    if (!root.IsObject()) {
        return Status::MakeError(
            StatusCode::EncodingError, "Preferences JSON root must be an object.");
    }

    const auto& rootObj = std::get<JsonObject>(root.data);
    UserPreferences parsed = UserPreferences::CreateDefault();

    if (const JsonValue* ver = FindField(rootObj, "schemaVersion")) {
        if (!ver->IsInt()) {
            return Status::MakeError(
                StatusCode::EncodingError, "schemaVersion must be an integer.");
        }
        const std::int64_t versionVal = std::get<std::int64_t>(ver->data);
        if (versionVal < 0 || versionVal > 0xFFFFFFFFLL) {
            return Status::MakeError(
                StatusCode::Unsupported, "Invalid preferences schemaVersion.");
        }
        parsed.schemaVersion = static_cast<std::uint32_t>(versionVal);
    }

    if (const JsonValue* gen = FindField(rootObj, "general")) {
        if (!gen->IsObject()) {
            return Status::MakeError(
                StatusCode::EncodingError, "'general' section must be a JSON object.");
        }
        const auto& g = std::get<JsonObject>(gen->data);
        ReadString(g, "uiLanguage", parsed.general.uiLanguage);
        ReadBool(g, "launchOnStartup", parsed.general.launchOnStartup);
        std::string modeKey;
        ReadString(g, "interfaceMode", modeKey);
        if (!modeKey.empty()) {
            InterfaceMode parsedMode = InterfaceMode::FloatingBar;
            if (!ParseInterfaceMode(modeKey, parsedMode)) {
                return Status::MakeError(
                    StatusCode::InvalidArgument,
                    "Unknown interfaceMode: " + modeKey);
            }
            parsed.general.interfaceMode = parsedMode;
        }
        ReadInt(g, "floatingBarX", parsed.general.floatingBarX);
        ReadInt(g, "floatingBarY", parsed.general.floatingBarY);
        ReadBool(g, "showStatusIndicator", parsed.general.showStatusIndicator);
        ReadBool(g, "showPreviewBar", parsed.general.showPreviewBar);
        ReadBool(g, "soundFeedback", parsed.general.soundFeedback);
        ReadBool(g, "commitCompositionOnFocusLoss", parsed.general.commitCompositionOnFocusLoss);
        ReadBool(g, "commitCompositionOnEngineSwitch", parsed.general.commitCompositionOnEngineSwitch);
    }

    if (const JsonValue* lay = FindField(rootObj, "layout")) {
        if (!lay->IsObject()) {
            return Status::MakeError(
                StatusCode::EncodingError, "'layout' section must be a JSON object.");
        }
        const auto& l = std::get<JsonObject>(lay->data);
        std::string defaultEngKey;
        ReadString(l, "defaultActiveEngine", defaultEngKey);
        if (!defaultEngKey.empty()) {
            if (defaultEngKey == "provat_feri") {
                parsed.layout.defaultActiveEngine = EngineId::ProvatFeri;
            } else if (defaultEngKey == "bijoy_52") {
                parsed.layout.defaultActiveEngine = EngineId::Bijoy52;
            } else if (defaultEngKey == "english") {
                parsed.layout.defaultActiveEngine = EngineId::English;
            } else {
                return Status::MakeError(
                    StatusCode::InvalidArgument,
                    "Unknown defaultActiveEngine: " + defaultEngKey);
            }
        }
        ReadBool(l, "provatFeriEnabled", parsed.layout.provatFeriEnabled);
        ReadBool(l, "bijoy52Enabled", parsed.layout.bijoy52Enabled);
        ReadBool(l, "englishEnabled", parsed.layout.englishEnabled);
        ReadBool(l, "provatUseBengaliDigits", parsed.layout.provatUseBengaliDigits);
        ReadBool(l, "bijoyUseBengaliDigits", parsed.layout.bijoyUseBengaliDigits);
        ReadBool(l, "englishPassThroughMode", parsed.layout.englishPassThroughMode);

        std::string bijoyMode;
        ReadString(l, "bijoyOutputMode", bijoyMode);
        if (!bijoyMode.empty()) {
            if (bijoyMode == "unicode") {
                parsed.layout.bijoyOutputMode = bijoy::BijoyOutputMode::Unicode;
            } else if (bijoyMode == "classic_ansi") {
                parsed.layout.bijoyOutputMode = bijoy::BijoyOutputMode::ClassicAnsi;
            } else {
                return Status::MakeError(
                    StatusCode::InvalidArgument,
                    "Unknown bijoyOutputMode: " + bijoyMode);
            }
        }
    }

    if (const JsonValue* fnt = FindField(rootObj, "fonts")) {
        if (!fnt->IsObject()) {
            return Status::MakeError(
                StatusCode::EncodingError, "'fonts' section must be a JSON object.");
        }
        const auto& f = std::get<JsonObject>(fnt->data);
        ReadString(f, "provat_feri", parsed.fonts.provatFeriFont);
        ReadString(f, "bijoy_52", parsed.fonts.bijoy52Font);
        ReadString(f, "english", parsed.fonts.englishFont);
    }

    if (const JsonValue* hk = FindField(rootObj, "hotkeys")) {
        if (!hk->IsObject()) {
            return Status::MakeError(
                StatusCode::EncodingError, "'hotkeys' section must be a JSON object.");
        }
        const auto& h = std::get<JsonObject>(hk->data);
        ReadBool(h, "allowUserCustomization", parsed.hotkeys.allowUserCustomization);
        ReadBool(h, "preventDuplicateRegistration", parsed.hotkeys.preventDuplicateRegistration);
        ReadBool(h, "reportConflictsWithoutSilentOverride",
                 parsed.hotkeys.reportConflictsWithoutSilentOverride);
        ReadBool(h, "altGrAware", parsed.hotkeys.altGrAware);

        Status s = ReadHotkeyBinding(h, "provat_feri", EngineId::ProvatFeri, parsed.hotkeys.provatFeri);
        if (!s.IsOk()) {
            return s;
        }
        s = ReadHotkeyBinding(h, "bijoy_52", EngineId::Bijoy52, parsed.hotkeys.bijoy52);
        if (!s.IsOk()) {
            return s;
        }
        s = ReadHotkeyBinding(h, "english", EngineId::English, parsed.hotkeys.english);
        if (!s.IsOk()) {
            return s;
        }
    }

    const Status valid = parsed.Validate();
    if (!valid.IsOk()) {
        return valid;
    }

    outPreferences = std::move(parsed);
    return Status::Ok();
}

std::string UserPreferences::GetDefaultFilePath() {
#ifdef _WIN32
    PWSTR appDataPath = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appDataPath)) &&
        appDataPath != nullptr) {
        std::string base = WideToUtf8(appDataPath);
        CoTaskMemFree(appDataPath);
        if (!base.empty()) {
            return base + "\\ProbhatFeri\\user_preferences.json";
        }
    }
    return "user_preferences.json";
#else
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr && xdg[0] != '\0') {
        return std::string(xdg) + "/probhat-feri/user_preferences.json";
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
        return std::string(home) + "/.config/probhat-feri/user_preferences.json";
    }
    return "user_preferences.json";
#endif
}

Status UserPreferences::SaveToFile(const std::string& filePath) const {
    if (filePath.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Settings file path must not be empty.");
    }
    const Status valid = Validate();
    if (!valid.IsOk()) {
        return valid;
    }

    const std::filesystem::path targetPath = PathFromUtf8(filePath);
    const std::filesystem::path tempPath = PathFromUtf8(filePath + ".tmp");

    std::error_code ec;
    if (targetPath.has_parent_path()) {
        std::filesystem::create_directories(targetPath.parent_path(), ec);
        if (ec) {
            return Status::MakeError(
                StatusCode::InternalError,
                "Failed to create settings directory: " + ec.message());
        }
    }

    const std::string json = SerializeToJson();
    {
        std::ofstream out(tempPath, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            return Status::MakeError(
                StatusCode::InternalError, "Failed to open temporary settings file for writing.");
        }
        out.write(json.data(), static_cast<std::streamsize>(json.size()));
        out.flush();
        if (!out.good()) {
            out.close();
            std::filesystem::remove(tempPath, ec);
            return Status::MakeError(
                StatusCode::InternalError, "Failed while writing temporary settings file.");
        }
    }

#ifdef _WIN32
    if (!MoveFileExW(
            tempPath.c_str(),
            targetPath.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::filesystem::remove(tempPath, ec);
        return Status::MakeError(
            StatusCode::InternalError,
            "Failed to atomically replace settings file via MoveFileExW.");
    }
#else
    std::filesystem::rename(tempPath, targetPath, ec);
    if (ec) {
        std::error_code rmEc;
        std::filesystem::remove(tempPath, rmEc);
        return Status::MakeError(
            StatusCode::InternalError,
            "Failed to atomically replace settings file: " + ec.message());
    }
#endif

    return Status::Ok();
}

Status UserPreferences::LoadFromFile(const std::string& filePath,
                                     UserPreferences& outPreferences) {
    if (filePath.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Settings file path must not be empty.");
    }

    const std::filesystem::path targetPath = PathFromUtf8(filePath);
    std::error_code ec;
    if (!std::filesystem::exists(targetPath, ec)) {
        return Status::MakeError(
            StatusCode::NotFound, "Settings file does not exist.");
    }

    constexpr std::uintmax_t kMaxPreferencesFileBytes = 1024u * 1024u;  // 1 MiB
    const std::uintmax_t fileSize = std::filesystem::file_size(targetPath, ec);
    if (ec || fileSize > kMaxPreferencesFileBytes) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Settings file is unreadable or exceeds the 1 MiB size limit.");
    }

    std::ifstream in(targetPath, std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        return Status::MakeError(
            StatusCode::InternalError, "Failed to open settings file for reading.");
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    if (!in.good() && !in.eof()) {
        return Status::MakeError(
            StatusCode::InternalError, "Failed while reading settings file.");
    }

    return DeserializeFromJson(buffer.str(), outPreferences);
}

}  // namespace probhat_feri::settings
