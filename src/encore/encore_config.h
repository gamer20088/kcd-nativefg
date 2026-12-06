#pragma once
#include <string>
#include <vector>

// RTX Encore's own settings file (rtx-encore.jsonc next to the game), edited in place: only the value token of one
// "section" -> "key" is replaced, so its comments, order and BOM stay exactly as Encore wrote them.
//
// RTX Encore's worker watches the file's write time and applies its live frame-generation controls from it
// (0x127060..0x12716E: mode, multiplier, dynamicTargetFrameRate, dynamicExperimental56; "Ignored an invalid live
// control config update" otherwise), the path RTX Encore Hub uses. Other keys are read at the next game start.
namespace kc::encore_config {

void set_path(const std::wstring& path);
bool available();
// Raw value: strings without quotes, numbers and booleans as written. Empty if absent.
std::string get(const char* section, const char* key);
// The member exists (get() also returns "" for a missing one).
bool has(const char* section, const char* key);
// `json` is the value as JSON (e.g. "3", "true", "\"fixed\""). Missing keys are added at the start of the section.
// The first write of a session keeps a backup (rtx-encore.jsonc.nativefg-backup, never overwritten).
bool set(const char* section, const char* key, const std::string& json);
struct Entry {
    const char* section;
    const char* key;
    std::string json;
};
// Several values in one file replace (RTX Encore never sees a half-updated set).
bool set_many(const std::vector<Entry>& entries);
// The same lookup on any JSON / JSONC text (e.g. rtx-encore-status.json). Empty if absent.
std::string value_in(const std::string& text, const char* section, const char* key);
inline std::string str(const char* s) { return std::string("\"") + s + "\""; }

}  // namespace kc::encore_config
