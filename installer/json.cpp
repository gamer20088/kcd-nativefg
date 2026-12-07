#include "json.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace json {

const Value* Value::get(const std::string& key) const {
    for (const auto& [k, v] : o)
        if (k == key)
            return &v;
    return nullptr;
}

Value& Value::set(const std::string& key, Value v) {
    for (auto& [k, old] : o)
        if (k == key)
            return old = std::move(v);
    o.emplace_back(key, std::move(v));
    return o.back().second;
}

void Value::erase(const std::string& key) {
    for (auto it = o.begin(); it != o.end(); ++it)
        if (it->first == key) {
            o.erase(it);
            return;
        }
}

namespace {

struct Parser {
    const std::string& t;
    size_t i = 0;

    [[noreturn]] void fail(const char* what) {
        throw std::runtime_error(std::string("state file: ") + what + " at offset " + std::to_string(i));
    }
    void ws() {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n'))
            ++i;
    }
    bool lit(const char* s) {
        size_t n = strlen(s);
        if (t.compare(i, n, s) == 0) {
            i += n;
            return true;
        }
        return false;
    }
    static void utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) {
            out += char(cp);
        } else if (cp < 0x800) {
            out += char(0xC0 | (cp >> 6));
            out += char(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += char(0xE0 | (cp >> 12));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        } else {
            out += char(0xF0 | (cp >> 18));
            out += char(0x80 | ((cp >> 12) & 0x3F));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        }
    }
    unsigned hex4() {
        if (i + 4 > t.size())
            fail("bad escape");
        unsigned v = 0;
        for (int k = 0; k < 4; ++k) {
            char c = t[i++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else fail("bad escape");
        }
        return v;
    }
    std::string string() {
        if (t[i] != '"')
            fail("expected string");
        ++i;
        std::string out;
        while (i < t.size() && t[i] != '"') {
            char c = t[i++];
            if (c != '\\') {
                out += c;
                continue;
            }
            if (i >= t.size())
                fail("bad escape");
            char e = t[i++];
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
                unsigned cp = hex4();
                if (cp >= 0xD800 && cp < 0xDC00 && lit("\\u")) {
                    unsigned lo = hex4();
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                utf8(out, cp);
                break;
            }
            default: fail("bad escape");
            }
        }
        if (i >= t.size())
            fail("unterminated string");
        ++i;
        return out;
    }
    Value value() {
        ws();
        if (i >= t.size())
            fail("unexpected end");
        Value v;
        char c = t[i];
        if (c == '{') {
            ++i;
            v.type = Value::Object;
            ws();
            if (t[i] == '}') {
                ++i;
                return v;
            }
            for (;;) {
                ws();
                std::string k = string();
                ws();
                if (t[i++] != ':')
                    fail("expected ':'");
                v.o.emplace_back(std::move(k), value());
                ws();
                if (t[i] == ',') { ++i; continue; }
                if (t[i] == '}') { ++i; return v; }
                fail("expected ',' or '}'");
            }
        }
        if (c == '[') {
            ++i;
            v.type = Value::Array;
            ws();
            if (t[i] == ']') {
                ++i;
                return v;
            }
            for (;;) {
                v.a.push_back(value());
                ws();
                if (t[i] == ',') { ++i; continue; }
                if (t[i] == ']') { ++i; return v; }
                fail("expected ',' or ']'");
            }
        }
        if (c == '"') {
            v.type = Value::String;
            v.s = string();
            return v;
        }
        if (lit("true")) { v.type = Value::Bool; v.b = true; return v; }
        if (lit("false")) { v.type = Value::Bool; return v; }
        if (lit("null")) return v;
        char* end = nullptr;
        v.n = strtod(t.c_str() + i, &end);
        if (end == t.c_str() + i)
            fail("unexpected character");
        i = end - t.c_str();
        v.type = Value::Number;
        return v;
    }
};

void quote(std::string& out, const std::string& s) {
    out += '"';
    for (unsigned char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char b[8];
                snprintf(b, sizeof(b), "\\u%04x", c);
                out += b;
            } else {
                out += char(c);
            }
        }
    }
    out += '"';
}

void dump_to(std::string& out, const Value& v, int ind) {
    std::string pad(ind + 2, ' '), end(ind, ' ');
    switch (v.type) {
    case Value::Null: out += "null"; break;
    case Value::Bool: out += v.b ? "true" : "false"; break;
    case Value::Number: {
        char b[32];
        snprintf(b, sizeof(b), "%.17g", v.n);
        out += b;
        break;
    }
    case Value::String: quote(out, v.s); break;
    case Value::Array:
        if (v.a.empty()) { out += "[]"; break; }
        out += "[\n";
        for (size_t k = 0; k < v.a.size(); ++k) {
            out += pad;
            dump_to(out, v.a[k], ind + 2);
            out += k + 1 < v.a.size() ? ",\n" : "\n";
        }
        out += end + "]";
        break;
    case Value::Object:
        if (v.o.empty()) { out += "{}"; break; }
        out += "{\n";
        for (size_t k = 0; k < v.o.size(); ++k) {
            out += pad;
            quote(out, v.o[k].first);
            out += ": ";
            dump_to(out, v.o[k].second, ind + 2);
            out += k + 1 < v.o.size() ? ",\n" : "\n";
        }
        out += end + "}";
        break;
    }
}

}  // namespace

Value parse(const std::string& text) {
    Parser p{text};
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
        p.i = 3;
    Value v = p.value();
    p.ws();
    if (p.i != text.size())
        p.fail("trailing characters");
    return v;
}

std::string dump(const Value& v, int indent) {
    std::string out;
    dump_to(out, v, indent);
    return out;
}

}  // namespace json
