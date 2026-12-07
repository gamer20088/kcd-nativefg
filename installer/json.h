// Minimal JSON for the installer's state file (Bin\Win64\.kcd-encore\manifest.json). The same file is written by the
// PowerShell installer of earlier releases, so installs made with either tool can be updated or removed by the other.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace json {

struct Value {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<Value> a;
    std::vector<std::pair<std::string, Value>> o;  // insertion order kept

    static Value str(std::string v) { Value x; x.type = String; x.s = std::move(v); return x; }
    static Value arr() { Value x; x.type = Array; return x; }
    static Value obj() { Value x; x.type = Object; return x; }

    const Value* get(const std::string& key) const;
    Value& set(const std::string& key, Value v);  // replaces or appends
    void erase(const std::string& key);
};

// Throws std::runtime_error on malformed input. A UTF-8 BOM is skipped.
Value parse(const std::string& text);
std::string dump(const Value& v, int indent = 0);

}  // namespace json
