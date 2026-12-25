// piercer_richpresence_gtavi - Multiplayer client detection & VISE story/vehicle bridge JSON parser.
// Pure C++17 logic with optional Win32 module probing so unit tests run cleanly without GTA VI.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace prp {

struct RuntimeMode {
    std::string id = "story";         // story | vise | vimp | fastermp | vodka | sixm | leonidamp | spofy
    std::string label = "Story Mode"; // Display name (overridden by config language when story/vise)
    bool isMultiplayer = false;
    bool hasVise = false;
};

struct ViseBridgeState {
    bool valid = false;
    bool missionActive = false;
    std::string missionTitle;
    int missionChapter = 0;
    std::string vehicleName;
    std::string vehicleMaker;
    long long updatedAt = 0;
};

inline std::string lowerAsciiCopy(std::string s) {
    for (char& ch : s) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return s;
}

// Pure detection from a list of loaded DLL / module filenames (case-insensitive).
inline RuntimeMode detectRuntimeFromModules(const std::vector<std::string>& modules) {
    RuntimeMode mode;
    for (const auto& raw : modules) {
        const std::string m = lowerAsciiCopy(raw);
        if (m.find("vise_core") != std::string::npos || m.find("vise-luau") != std::string::npos) {
            mode.hasVise = true;
        }
        if (m.find("vimp") != std::string::npos || m.find("vi-mp") != std::string::npos) {
            mode.id = "vimp";
            mode.label = "VI:MP";
            mode.isMultiplayer = true;
            return mode;
        }
        if (m.find("fastermp") != std::string::npos || m.find("faster-mp") != std::string::npos) {
            mode.id = "fastermp";
            mode.label = "FasterMP";
            mode.isMultiplayer = true;
            return mode;
        }
        if (m.find("vodka") != std::string::npos) {
            mode.id = "vodka";
            mode.label = "VODKA";
            mode.isMultiplayer = true;
            return mode;
        }
        if (m.find("sixm") != std::string::npos) {
            mode.id = "sixm";
            mode.label = "SixM";
            mode.isMultiplayer = true;
            return mode;
        }
        if (m.find("leonidamp") != std::string::npos) {
            mode.id = "leonidamp";
            mode.label = "LeonidaMP";
            mode.isMultiplayer = true;
            return mode;
        }
        if (m.find("spofy") != std::string::npos) {
            mode.id = "spofy";
            mode.label = "Spofy";
            mode.isMultiplayer = true;
            return mode;
        }
    }
    if (mode.hasVise) {
        mode.id = "vise";
        mode.label = "VISE";
    }
    return mode;
}

#ifdef _WIN32
// Fast, zero-dependency Win32 probe for loaded MP / VISE DLLs in the host process.
inline RuntimeMode detectCurrentRuntime() {
    static constexpr const wchar_t* kProbeModules[] = {
        L"vimp.dll",        L"vimp_client.dll",     L"vimp-client.dll",     L"vimp_core.dll",
        L"fastermp.dll",    L"fastermp_client.dll", L"fastermp-client.dll", L"fastermp_core.dll",
        L"vodka.dll",       L"vodka_client.dll",    L"vodka_core.dll",      L"vodka-mp.dll",
        L"sixm.dll",        L"sixm_client.dll",     L"sixm_core.dll",       L"leonidamp.dll",
        L"leonidamp_client.dll", L"spofy.dll",      L"spofy_client.dll",    L"vise_core.dll",
        L"vise-luau.asi",
    };
    std::vector<std::string> found;
    for (const wchar_t* name : kProbeModules) {
        if (GetModuleHandleW(name) != nullptr) {
            std::string narrow;
            for (const wchar_t* p = name; *p; ++p) narrow.push_back(static_cast<char>(*p & 0x7F));
            found.push_back(narrow);
        }
    }
    return detectRuntimeFromModules(found);
}
#else
inline RuntimeMode detectCurrentRuntime() { return RuntimeMode{}; }
#endif

// Lightweight JSON extractors for vise.storage's flat JSON file (`scripts/.data/vise_rpc_bridge.json`).
inline bool jsonExtractString(const std::string& json, const std::string& key, std::string& out) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n'))
        ++pos;
    if (pos >= json.size() || json[pos] != '"') return false;
    ++pos;
    std::string res;
    while (pos < json.size() && json[pos] != '"') {
        if (json[pos] == '\\' && pos + 1 < json.size()) {
            char next = json[++pos];
            if (next == '"' || next == '\\' || next == '/')
                res.push_back(next);
            else if (next == 'n')
                res.push_back(' ');
            else
                res.push_back(next);
        } else {
            res.push_back(json[pos]);
        }
        ++pos;
    }
    out = res;
    return true;
}

inline bool jsonExtractBool(const std::string& json, const std::string& key, bool& out) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n'))
        ++pos;
    if (json.compare(pos, 4, "true") == 0) {
        out = true;
        return true;
    }
    if (json.compare(pos, 5, "false") == 0) {
        out = false;
        return true;
    }
    return false;
}

inline bool jsonExtractInt64(const std::string& json, const std::string& key, long long& out) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n'))
        ++pos;
    if (pos >= json.size()) return false;
    char* endPtr = nullptr;
    long long v = std::strtoll(json.c_str() + pos, &endPtr, 10);
    if (endPtr == json.c_str() + pos) return false;
    out = v;
    return true;
}

inline ViseBridgeState parseViseBridgeJson(const std::string& json) {
    ViseBridgeState st;
    if (json.empty()) return st;
    bool hasAny = false;
    hasAny |= jsonExtractBool(json, "mission_active", st.missionActive);
    hasAny |= jsonExtractString(json, "mission_title", st.missionTitle);
    long long ch = 0;
    if (jsonExtractInt64(json, "mission_chapter", ch)) {
        st.missionChapter = static_cast<int>(ch);
        hasAny = true;
    }
    hasAny |= jsonExtractString(json, "vehicle_name", st.vehicleName);
    hasAny |= jsonExtractString(json, "vehicle_maker", st.vehicleMaker);
    hasAny |= jsonExtractInt64(json, "updated_at", st.updatedAt);
    st.valid = hasAny;
    return st;
}

}  // namespace prp
