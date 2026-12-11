#pragma once
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace zeronex {

struct JsonValue;
using JsonArray = std::vector<JsonValue>;
using JsonObject = std::map<std::string, JsonValue>;

struct JsonValue {
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, JsonArray, JsonObject>;
    Storage data{nullptr};

    JsonValue() = default;
    JsonValue(std::nullptr_t) : data(nullptr) {}
    JsonValue(bool b) : data(b) {}
    JsonValue(int i) : data(static_cast<double>(i)) {}
    JsonValue(double d) : data(d) {}
    JsonValue(const char* s) : data(std::string(s ? s : "")) {}
    JsonValue(std::string s) : data(std::move(s)) {}
    JsonValue(JsonArray a) : data(std::move(a)) {}
    JsonValue(JsonObject o) : data(std::move(o)) {}

    bool is_null() const { return std::holds_alternative<std::nullptr_t>(data); }
    bool is_bool() const { return std::holds_alternative<bool>(data); }
    bool is_number() const { return std::holds_alternative<double>(data); }
    bool is_string() const { return std::holds_alternative<std::string>(data); }
    bool is_array() const { return std::holds_alternative<JsonArray>(data); }
    bool is_object() const { return std::holds_alternative<JsonObject>(data); }

    bool as_bool(bool def = false) const {
        return is_bool() ? std::get<bool>(data) : def;
    }
    double as_number(double def = 0.0) const {
        return is_number() ? std::get<double>(data) : def;
    }
    float as_float(float def = 0.0f) const {
        return is_number() ? static_cast<float>(std::get<double>(data)) : def;
    }
    int as_int(int def = 0) const {
        return is_number() ? static_cast<int>(std::get<double>(data)) : def;
    }
    std::string as_string(const std::string& def = "") const {
        return is_string() ? std::get<std::string>(data) : def;
    }
    const JsonArray* as_array() const {
        return is_array() ? &std::get<JsonArray>(data) : nullptr;
    }
    const JsonObject* as_object() const {
        return is_object() ? &std::get<JsonObject>(data) : nullptr;
    }

    const JsonValue& get(const std::string& key) const {
        static const JsonValue kNull;
        if (auto* obj = as_object()) {
            auto it = obj->find(key);
            if (it != obj->end()) return it->second;
        }
        return kNull;
    }

    static std::string escape(const std::string& s) {
        std::ostringstream out;
        out << '"';
        for (unsigned char c : s) {
            switch (c) {
                case '"': out << "\\\""; break;
                case '\\': out << "\\\\"; break;
                case '\b': out << "\\b"; break;
                case '\f': out << "\\f"; break;
                case '\n': out << "\\n"; break;
                case '\r': out << "\\r"; break;
                case '\t': out << "\\t"; break;
                default:
                    if (c < 0x20) {
                        out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                    } else {
                        out << static_cast<char>(c);
                    }
            }
        }
        out << '"';
        return out.str();
    }

    std::string dump() const {
        if (is_null()) return "null";
        if (is_bool()) return as_bool() ? "true" : "false";
        if (is_number()) {
            std::ostringstream out;
            out << std::setprecision(7) << as_number();
            return out.str();
        }
        if (is_string()) return escape(as_string());
        if (is_array()) {
            std::ostringstream out;
            out << '[';
            const auto& arr = std::get<JsonArray>(data);
            for (size_t i = 0; i < arr.size(); ++i) {
                if (i > 0) out << ',';
                out << arr[i].dump();
            }
            out << ']';
            return out.str();
        }
        std::ostringstream out;
        out << '{';
        const auto& obj = std::get<JsonObject>(data);
        bool first = true;
        for (const auto& [k, v] : obj) {
            if (!first) out << ',';
            first = false;
            out << escape(k) << ':' << v.dump();
        }
        out << '}';
        return out.str();
    }
};

class JsonParser {
public:
    static std::optional<JsonValue> parse(const std::string& input) {
        JsonParser p(input);
        auto v = p.parse_value();
        p.skip_ws();
        if (!v || p.pos_ != p.src_.size()) return std::nullopt;
        return v;
    }

private:
    explicit JsonParser(const std::string& s) : src_(s) {}
    const std::string& src_;
    size_t pos_{0};

    void skip_ws() {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
            ++pos_;
        }
    }

    bool consume(char c) {
        skip_ws();
        if (pos_ < src_.size() && src_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }

    std::optional<JsonValue> parse_value() {
        skip_ws();
        if (pos_ >= src_.size()) return std::nullopt;
        char c = src_[pos_];
        if (c == '{') return parse_object();
        if (c == '[') return parse_array();
        if (c == '"') {
            auto s = parse_string();
            return s ? std::optional<JsonValue>(JsonValue(*s)) : std::nullopt;
        }
        if (c == 't' && src_.compare(pos_, 4, "true") == 0) { pos_ += 4; return JsonValue(true); }
        if (c == 'f' && src_.compare(pos_, 5, "false") == 0) { pos_ += 5; return JsonValue(false); }
        if (c == 'n' && src_.compare(pos_, 4, "null") == 0) { pos_ += 4; return JsonValue(nullptr); }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parse_number();
        return std::nullopt;
    }

    std::optional<std::string> parse_string() {
        if (src_[pos_] != '"') return std::nullopt;
        ++pos_;
        std::string out;
        while (pos_ < src_.size()) {
            char c = src_[pos_++];
            if (c == '"') return out;
            if (c == '\\') {
                if (pos_ >= src_.size()) return std::nullopt;
                char e = src_[pos_++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: out.push_back(e); break;
                }
            } else {
                out.push_back(c);
            }
        }
        return std::nullopt;
    }

    std::optional<JsonValue> parse_number() {
        const char* start = src_.c_str() + pos_;
        char* end = nullptr;
        double val = std::strtod(start, &end);
        if (end == start) return std::nullopt;
        pos_ = static_cast<size_t>(end - src_.c_str());
        return JsonValue(val);
    }

    std::optional<JsonValue> parse_array() {
        ++pos_;
        JsonArray arr;
        if (consume(']')) return JsonValue(std::move(arr));
        while (true) {
            auto v = parse_value();
            if (!v) return std::nullopt;
            arr.push_back(std::move(*v));
            if (consume(']')) return JsonValue(std::move(arr));
            if (!consume(',')) return std::nullopt;
        }
    }

    std::optional<JsonValue> parse_object() {
        ++pos_;
        JsonObject obj;
        if (consume('}')) return JsonValue(std::move(obj));
        while (true) {
            skip_ws();
            if (pos_ >= src_.size() || src_[pos_] != '"') return std::nullopt;
            auto k = parse_string();
            if (!k || !consume(':')) return std::nullopt;
            auto v = parse_value();
            if (!v) return std::nullopt;
            obj[*k] = std::move(*v);
            if (consume('}')) return JsonValue(std::move(obj));
            if (!consume(',')) return std::nullopt;
        }
    }
};

} // namespace zeronex
