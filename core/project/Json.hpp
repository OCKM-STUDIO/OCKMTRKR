#pragma once
// A small JSON reader for project files. Plain C++17, no dependencies.
// Parses the whole document into a tree of Json values; numbers are doubles.
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace tracker {

struct Json {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool boolean = false;
    double number = 0;
    std::string string;
    std::vector<Json> array;
    std::map<std::string, Json> object;

    bool isObject() const { return type == Object; }
    bool isArray() const { return type == Array; }
    bool isString() const { return type == String; }
    bool isNumber() const { return type == Number; }
    // Missing keys and wrong types read as Null.
    const Json& operator[](const std::string& key) const {
        static const Json missing;
        if (type != Object) return missing;
        auto it = object.find(key);
        return it == object.end() ? missing : it->second;
    }
    const Json& operator[](size_t i) const {
        static const Json missing;
        return type == Array && i < array.size() ? array[i] : missing;
    }
    size_t size() const { return type == Array ? array.size() : type == Object ? object.size() : 0; }
    bool has(const std::string& key) const { return type == Object && object.count(key); }
    // An integer within [low, high], as the Mac's validator requires (booleans count as 0/1).
    bool isInt(int low, int high) const {
        double v = type == Bool ? (boolean ? 1 : 0) : number;
        if (type != Number && type != Bool) return false;
        return std::isfinite(v) && v == std::floor(v) && v >= low && v <= high;
    }
    int toInt() const { return type == Bool ? (boolean ? 1 : 0) : int(number); }
};

class JsonParser {
    const std::string& s;
    size_t i = 0;
    int depth = 0;
    std::string error;

    void space() { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++; }
    bool fail(const char* why) { if (error.empty()) error = std::string(why) + " at byte " + std::to_string(i); return false; }
    bool literal(const char* word) {
        size_t n = std::char_traits<char>::length(word);
        if (s.compare(i, n, word) != 0) return fail("unexpected text");
        i += n;
        return true;
    }
    static void utf8(std::string& out, uint32_t c) {
        if (c < 0x80) out += char(c);
        else if (c < 0x800) { out += char(0xC0 | (c >> 6)); out += char(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { out += char(0xE0 | (c >> 12)); out += char(0x80 | ((c >> 6) & 0x3F)); out += char(0x80 | (c & 0x3F)); }
        else { out += char(0xF0 | (c >> 18)); out += char(0x80 | ((c >> 12) & 0x3F)); out += char(0x80 | ((c >> 6) & 0x3F)); out += char(0x80 | (c & 0x3F)); }
    }
    bool hex4(uint32_t& c) {
        if (i + 4 > s.size()) return fail("short \\u escape");
        c = 0;
        for (int k = 0; k < 4; k++) {
            char h = s[i++];
            c <<= 4;
            if (h >= '0' && h <= '9') c |= uint32_t(h - '0');
            else if (h >= 'a' && h <= 'f') c |= uint32_t(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') c |= uint32_t(h - 'A' + 10);
            else return fail("bad \\u escape");
        }
        return true;
    }
    bool str(std::string& out) {
        i++;  // opening quote
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return true;
            if (static_cast<unsigned char>(c) < 0x20) return fail("control character in string");
            if (c != '\\') { out += c; continue; }
            if (i >= s.size()) break;
            char e = s[i++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                uint32_t c1;
                if (!hex4(c1)) return false;
                if (c1 >= 0xD800 && c1 < 0xDC00 && i + 1 < s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                    i += 2;
                    uint32_t c2;
                    if (!hex4(c2)) return false;
                    if (c2 >= 0xDC00 && c2 < 0xE000) c1 = 0x10000 + ((c1 - 0xD800) << 10) + (c2 - 0xDC00);
                }
                utf8(out, c1);
                break;
            }
            default: return fail("bad escape");
            }
        }
        return fail("unterminated string");
    }
    bool num(Json& v) {
        size_t start = i;
        if (s[i] == '-') i++;
        while (i < s.size() && (isdigit(static_cast<unsigned char>(s[i])) || s[i] == '.' || s[i] == 'e' || s[i] == 'E' || s[i] == '+' || s[i] == '-')) i++;
        try {
            size_t used = 0;
            v.number = std::stod(s.substr(start, i - start), &used);
            if (used != i - start) return fail("bad number");
        } catch (...) { return fail("bad number"); }
        v.type = Json::Number;
        return true;
    }
    bool value(Json& v) {
        if (++depth > 64) return fail("nested too deeply");
        space();
        if (i >= s.size()) return fail("unexpected end");
        bool ok = true;
        char c = s[i];
        if (c == '{') {
            v.type = Json::Object;
            i++; space();
            if (i < s.size() && s[i] == '}') { i++; }
            else for (;;) {
                space();
                if (i >= s.size() || s[i] != '"') { ok = fail("expected a key"); break; }
                std::string key;
                if (!str(key)) { ok = false; break; }
                space();
                if (i >= s.size() || s[i] != ':') { ok = fail("expected ':'"); break; }
                i++;
                if (!value(v.object[key])) { ok = false; break; }
                space();
                if (i < s.size() && s[i] == ',') { i++; continue; }
                if (i < s.size() && s[i] == '}') { i++; break; }
                ok = fail("expected ',' or '}'"); break;
            }
        } else if (c == '[') {
            v.type = Json::Array;
            i++; space();
            if (i < s.size() && s[i] == ']') { i++; }
            else for (;;) {
                v.array.emplace_back();
                if (!value(v.array.back())) { ok = false; break; }
                space();
                if (i < s.size() && s[i] == ',') { i++; continue; }
                if (i < s.size() && s[i] == ']') { i++; break; }
                ok = fail("expected ',' or ']'"); break;
            }
        } else if (c == '"') { v.type = Json::String; ok = str(v.string); }
        else if (c == 't') { ok = literal("true"); v.type = Json::Bool; v.boolean = true; }
        else if (c == 'f') { ok = literal("false"); v.type = Json::Bool; }
        else if (c == 'n') { ok = literal("null"); }
        else if (c == '-' || isdigit(static_cast<unsigned char>(c))) ok = num(v);
        else ok = fail("unexpected character");
        depth--;
        return ok;
    }

public:
    explicit JsonParser(const std::string& text) : s(text) {}
    bool parse(Json& out, std::string& why) {
        out = Json{};
        bool ok = value(out);
        if (ok) { space(); if (i != s.size()) ok = fail("text after the end"); }
        why = error;
        return ok;
    }
};

inline bool parseJson(const std::string& text, Json& out, std::string& error) { return JsonParser(text).parse(out, error); }

} // namespace tracker
