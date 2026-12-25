// piercer_richpresence_gtavi - Configuration, zone lookup, profile estimate and Discord payload builder.
// Pure logic with no game or Discord dependencies so tests/presence_test.cpp can verify it standalone.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "runtime_detect.h"
#include "vehicles.h"
#include "zones.h"

namespace prp {

constexpr uint32_t kJason = 0x072B3FF4u;  // VI_GET_PLAYER_CHARACTER_HASH
constexpr uint32_t kLucia = 0xD058819Fu;
constexpr int kTiers = 6;  // 0 = best (Professional), 5 = worst (Irredeemable)

struct Snapshot {
    bool loading = true;
    bool dead = false;
    bool inWater = false;
    bool shooting = false;
    bool melee = false;
    bool inVehicle = false;
    bool missionActive = false;
    bool isMultiplayer = false;
    uint32_t character = 0;
    int wanted = 0;
    int hour = -1;
    int minute = -1;
    float speedKmh = 0;
    float x = 0, y = 0;
    float heat = 0;
    int profile = -1;  // native tier when available, or -1 to fall back to the estimate
    std::string vehicle;
    std::string missionTitle;
    std::string mode;  // e.g. "VI:MP", "FasterMP", "VODKA", "SixM", "LeonidaMP", "Spofy", "VISE", or "" (Story)
};

// Fallback estimate used when the game profile cannot be read (read = 0 or non-lead model).
class ProfileEstimate {
public:
    struct Second {
        bool shot = false;
        bool melee = false;
        int wanted = 0;
        bool died = false;
    };

    void update(const Second& s) {
        float d = 0;
        if (s.shot) d += 4.f;
        if (s.melee) d += 3.f;
        if (s.wanted > lastWanted_) d += 10.f * static_cast<float>(s.wanted - lastWanted_);
        d += 0.4f * static_cast<float>(s.wanted);
        if (!s.shot && !s.melee) d -= 0.6f;
        heat_ = std::clamp(heat_ + d, 0.f, 100.f);
        if (s.died) heat_ *= 0.6f;
        lastWanted_ = s.wanted;
    }

    float heat() const { return heat_; }
    void set(float heat) { heat_ = std::clamp(heat, 0.f, 100.f); }

private:
    float heat_ = 0;
    int lastWanted_ = 0;
};

inline int tierOf(float heat) { return std::min(kTiers - 1, static_cast<int>(heat / (100.f / kTiers))); }

#define PRP_FACES "https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/"

inline bool isValidHttpUrl(const std::string& url) {
    return url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0;
}

struct Button {
    std::string label;
    std::string url;
    bool valid() const {
        return !label.empty() && isValidHttpUrl(url);
    }
};

constexpr const char* kDefaultClientId = "1585810306649694210";
constexpr const char* kDefaultDiscordUrl = "https://discord.gg/framezerodevelopment";

struct Config {
    std::string clientId = kDefaultClientId;
    std::string language = "auto";  // auto | en | pt-BR | es | fr | de | it | pl | ru
    std::string details = "{character} · {zone}";
    std::string state = "{profile} · {wanted}";
    std::string detailsUrl = kDefaultDiscordUrl;
    std::string stateUrl = kDefaultDiscordUrl;
    std::string wantedNone = "Not wanted";
    std::string wantedSome = "Wanted {stars}";
    std::string loading = "Loading…";
    std::string jason = "Jason";
    std::string lucia = "Lucia";
    std::string other = "Someone else";
    std::string offshore = "Off the coast of Leonida";
    std::string profileText = "{character}: {profile}";
    std::string estimated = "{profile} (estimated)";
    std::string statusIdle = "Exploring";
    std::string statusMoving = "On the move";
    std::string statusFast = "{speed} km/h";
    std::string statusWater = "In water";
    std::string statusCombat = "In combat";
    std::string statusWanted = "Evading police";
    std::string statusDead = "Wasted";
    std::string driving = "{vehicle}";
    std::string drivingUnknown = "Driving";
    std::string missionPrefix = "Mission: {mission}";
    std::string missionGeneric = "On a mission";
    std::string modeStory = "Story Mode";
    std::string tiers[kTiers] = {"Professional", "Hardened", "Violent", "Sadistic", "Psycho", "Irredeemable"};
    std::string logoImage =
        "https://wsrv.nl/?url=www.rockstargames.com/VI/_next/static/media/"
        "poster_logo.0gjrky9to8luz.png&cx=315&cy=394&cw=1130&ch=1130&precrop&w=512&output=png";
    std::string logoText = "Grand Theft Auto VI";
    std::string logoUrl = kDefaultDiscordUrl;
    std::string smallUrl = kDefaultDiscordUrl;
    std::string tierImages[kTiers] = {PRP_FACES "professional.png", PRP_FACES "hardened.png", PRP_FACES "violent.png",
                                      PRP_FACES "sadistic.png",     PRP_FACES "psycho.png",   PRP_FACES "irredeemable.png"};
    Button button1{"Discord", kDefaultDiscordUrl};
    Button button2{"Site", "https://framezero.store"};
    bool readProfile = true;
    int profileValues[kTiers] = {4, 3, 2, 1, 7, 5};
    int maxStars = 5;
    int updateIntervalSec = 5;
    bool showZone = true;
    bool showWanted = true;
    bool showProfile = true;
    bool showElapsed = true;
    bool showTime = true;
    bool showVehicle = true;
    bool showMission = true;
    bool showMode = true;
    bool clearOnLoading = false;
    bool notifyOnConnect = true;
    int simIntervalMinSec = 15;
    int simIntervalMaxSec = 45;
    bool simRandomOrder = true;
};

#undef PRP_FACES

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

inline std::string unquote(std::string s) {
    s = trim(s);
    if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') || (s.front() == '\'' && s.back() == '\''))) {
        return trim(s.substr(1, s.size() - 2));
    }
    return s;
}

inline bool isValidClientId(const std::string& id) {
    return !id.empty() && id.size() >= 15 && id.find_first_not_of("0123456789") == std::string::npos;
}

inline std::map<std::string, std::string> parseIni(std::string text) {
    std::map<std::string, std::string> out;
    if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
    std::string section;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            section = trim(line.substr(1, line.size() - 2));
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(line.substr(0, eq));
        std::string val = unquote(line.substr(eq + 1));
        out[section + "." + key] = val;
    }
    return out;
}

inline std::string toLowerAscii(std::string s) {
    for (char& ch : s) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return s;
}

inline std::string detectSystemLanguage() {
#ifdef _WIN32
    const LANGID id = GetUserDefaultUILanguage();
    switch (PRIMARYLANGID(id)) {
    case 0x16: return "pt-br";  // LANG_PORTUGUESE
    case 0x0a: return "es";     // LANG_SPANISH
    case 0x0c: return "fr";     // LANG_FRENCH
    case 0x07: return "de";     // LANG_GERMAN
    case 0x10: return "it";     // LANG_ITALIAN
    case 0x15: return "pl";     // LANG_POLISH
    case 0x19: return "ru";     // LANG_RUSSIAN
    default: break;
    }
#endif
    return "en";
}

inline std::string normalizeLanguage(std::string lang) {
    lang = toLowerAscii(trim(lang));
    if (lang.empty() || lang == "auto") return detectSystemLanguage();
    if (lang == "pt" || lang == "pt_br" || lang == "pt-br" || lang == "pt-pt") return "pt-br";
    if (lang.rfind("es", 0) == 0) return "es";
    if (lang.rfind("fr", 0) == 0) return "fr";
    if (lang.rfind("de", 0) == 0) return "de";
    if (lang.rfind("it", 0) == 0) return "it";
    if (lang.rfind("pl", 0) == 0) return "pl";
    if (lang.rfind("ru", 0) == 0) return "ru";
    return "en";
}

inline void applyLanguageDefaults(Config& c, const std::string& lang) {
    if (lang == "pt-br") {
        c.wantedNone = "Sem estrelas";
        c.wantedSome = "Procurado {stars}";
        c.loading = "Carregando…";
        c.other = "Outro personagem";
        c.offshore = "Litoral de Leonida";
        c.estimated = "{profile} (estimado)";
        c.statusIdle = "Explorando";
        c.statusMoving = "Em movimento";
        c.statusWater = "Na água";
        c.statusCombat = "Em combate";
        c.statusWanted = "Fugindo da polícia";
        c.statusDead = "Eliminado";
        c.driving = "Dirigindo {vehicle}";
        c.drivingUnknown = "Dirigindo";
        c.missionPrefix = "Missão: {mission}";
        c.missionGeneric = "Em missão";
        c.modeStory = "Modo História";
        const char* t[kTiers] = {"Profissional", "Endurecido", "Violento", "Sádico", "Psicopata", "Irrecuperável"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "es") {
        c.wantedNone = "Sin estrellas";
        c.wantedSome = "Buscado {stars}";
        c.loading = "Cargando…";
        c.other = "Otro personaje";
        c.offshore = "Costa de Leonida";
        c.estimated = "{profile} (estimado)";
        c.statusIdle = "Explorando";
        c.statusMoving = "En movimiento";
        c.statusWater = "En el agua";
        c.statusCombat = "En combate";
        c.statusWanted = "Huyendo de la policía";
        c.statusDead = "Eliminado";
        const char* t[kTiers] = {"Profesional", "Endurecido", "Violento", "Sádico", "Psicópata", "Irrecuperable"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "fr") {
        c.wantedNone = "Non recherché";
        c.wantedSome = "Recherché {stars}";
        c.loading = "Chargement…";
        c.other = "Quelqu'un d'autre";
        c.offshore = "Au large de Leonida";
        c.estimated = "{profile} (estimé)";
        c.statusIdle = "Exploration";
        c.statusMoving = "En mouvement";
        c.statusWater = "Dans l'eau";
        c.statusCombat = "En combat";
        c.statusWanted = "Fuit la police";
        c.statusDead = "Éliminé";
        const char* t[kTiers] = {"Professionnel", "Endurci", "Violent", "Sadique", "Psychopathe", "Irrécupérable"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "de") {
        c.wantedNone = "Nicht gesucht";
        c.wantedSome = "Gesucht {stars}";
        c.loading = "Lädt…";
        c.other = "Jemand anderes";
        c.offshore = "Vor der Küste von Leonida";
        c.estimated = "{profile} (geschätzt)";
        c.statusIdle = "Erkundet";
        c.statusMoving = "Unterwegs";
        c.statusWater = "Im Wasser";
        c.statusCombat = "Im Kampf";
        c.statusWanted = "Auf der Flucht";
        c.statusDead = "Erledigt";
        const char* t[kTiers] = {"Profi", "Abgehärtet", "Gewalttätig", "Sadistisch", "Psychopath", "Unverbesserlich"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "it") {
        c.wantedNone = "Non ricercato";
        c.wantedSome = "Ricercato {stars}";
        c.loading = "Caricamento…";
        c.other = "Qualcun altro";
        c.offshore = "Al largo di Leonida";
        c.estimated = "{profile} (stimato)";
        c.statusIdle = "Esplorando";
        c.statusMoving = "In movimento";
        c.statusWater = "In acqua";
        c.statusCombat = "In combattimento";
        c.statusWanted = "In fuga dalla polizia";
        c.statusDead = "Eliminato";
        const char* t[kTiers] = {"Professionista", "Indurito", "Violento", "Sadico", "Psicopatico", "Irrecuperabile"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "pl") {
        c.wantedNone = "Nieposzukiwany";
        c.wantedSome = "Poszukiwany {stars}";
        c.loading = "Ładowanie…";
        c.other = "Ktoś inny";
        c.offshore = "U wybrzeży Leonidy";
        c.estimated = "{profile} (szac.)";
        c.statusIdle = "Eksploruje";
        c.statusMoving = "W ruchu";
        c.statusWater = "W wodzie";
        c.statusCombat = "W walce";
        c.statusWanted = "Ucieka przed policją";
        c.statusDead = "Zmarł";
        const char* t[kTiers] = {"Profesjonalista", "Zahartowany", "Brutalny", "Sadystyczny", "Psychopata", "Niepoprawny"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    } else if (lang == "ru") {
        c.wantedNone = "Нет розыска";
        c.wantedSome = "Розыск {stars}";
        c.loading = "Загрузка…";
        c.other = "Другой персонаж";
        c.offshore = "У берегов Леониды";
        c.estimated = "{profile} (оценка)";
        c.statusIdle = "Исследует";
        c.statusMoving = "В движении";
        c.statusWater = "В воде";
        c.statusCombat = "В бою";
        c.statusWanted = "Уходит от полиции";
        c.statusDead = "Потрачено";
        const char* t[kTiers] = {"Профессионал", "Закалённый", "Жестокий", "Садист", "Психопат", "Неисправимый"};
        for (int i = 0; i < kTiers; i++) c.tiers[i] = t[i];
    }
}

inline Config configFrom(const std::map<std::string, std::string>& ini) {
    Config c;
    auto str = [&](const std::string& key, std::string& v) {
        auto it = ini.find(key);
        if (it != ini.end()) v = it->second;
    };
    auto flag = [&](const char* key, bool& v) {
        auto it = ini.find(key);
        if (it != ini.end()) {
            const std::string& s = it->second;
            v = (s == "1" || s == "true" || s == "TRUE" || s == "yes" || s == "sim");
        }
    };
    auto integer = [&](const char* key, int& v, int lo, int hi) {
        auto it = ini.find(key);
        if (it != ini.end() && !it->second.empty()) {
            v = std::clamp(atoi(it->second.c_str()), lo, hi);
        }
    };

    str("general.language", c.language);
    applyLanguageDefaults(c, normalizeLanguage(c.language));

    str("discord.client_id", c.clientId);
    if (c.clientId.empty()) c.clientId = kDefaultClientId;
    str("text.details", c.details);
    str("text.state", c.state);
    str("text.details_url", c.detailsUrl);
    str("text.state_url", c.stateUrl);
    str("text.wanted_none", c.wantedNone);
    str("text.wanted_some", c.wantedSome);
    str("text.loading", c.loading);
    str("text.jason", c.jason);
    str("text.lucia", c.lucia);
    str("text.other", c.other);
    str("text.offshore", c.offshore);
    str("text.profile_hover", c.profileText);
    str("text.estimated", c.estimated);
    str("text.status_idle", c.statusIdle);
    str("text.status_moving", c.statusMoving);
    str("text.status_fast", c.statusFast);
    str("text.status_water", c.statusWater);
    str("text.status_combat", c.statusCombat);
    str("text.status_wanted", c.statusWanted);
    str("text.status_dead", c.statusDead);
    str("text.driving", c.driving);
    str("text.driving_unknown", c.drivingUnknown);
    str("text.mission_prefix", c.missionPrefix);
    str("text.mission_generic", c.missionGeneric);
    str("text.mode_story", c.modeStory);
    str("images.logo", c.logoImage);
    str("images.logo_text", c.logoText);
    str("images.logo_url", c.logoUrl);
    str("images.small_url", c.smallUrl);
    str("buttons.label_1", c.button1.label);
    str("buttons.url_1", c.button1.url);
    str("buttons.label_2", c.button2.label);
    str("buttons.url_2", c.button2.url);
    for (int i = 0; i < kTiers; i++) {
        str("criminal_profile.tier_" + std::to_string(i), c.tiers[i]);
        str("images.profile_" + std::to_string(i), c.tierImages[i]);
        auto it = ini.find("criminal_profile.value_" + std::to_string(i));
        if (it != ini.end() && !it->second.empty()) c.profileValues[i] = atoi(it->second.c_str());
    }
    flag("criminal_profile.read", c.readProfile);
    flag("show.zone", c.showZone);
    flag("show.wanted", c.showWanted);
    flag("show.profile", c.showProfile);
    flag("show.elapsed", c.showElapsed);
    flag("show.time", c.showTime);
    flag("show.vehicle", c.showVehicle);
    flag("show.mission", c.showMission);
    flag("show.mode", c.showMode);
    flag("options.clear_on_loading", c.clearOnLoading);
    flag("options.notify_on_connect", c.notifyOnConnect);
    integer("text.max_stars", c.maxStars, 1, 10);
    integer("options.update_interval", c.updateIntervalSec, 5, 60);
    integer("simulator.interval_min", c.simIntervalMinSec, 5, 600);
    integer("simulator.interval_max", c.simIntervalMaxSec, 5, 600);
    if (c.simIntervalMaxSec < c.simIntervalMinSec) c.simIntervalMaxSec = c.simIntervalMinSec;
    flag("simulator.random_order", c.simRandomOrder);
    return c;
}

inline std::string defaultIniContent(const std::string& clientId = "") {
    return "; piercer_richpresence_gtavi - Configuration (save as UTF-8 next to the .asi)\n"
           "; Any saved change reloads automatically in-game within 3 seconds.\n\n"
           "[general]\n"
           "; auto | en | pt-BR | es | fr | de | it | pl | ru\n"
           "language = auto\n\n"
           "[discord]\n"
           "; Optional: leave empty to use the built-in default Application ID\n"
           "client_id = " + clientId + "\n\n"
           "[text]\n"
           "; Placeholders: {character}, {zone}, {region}, {wanted}, {stars}, {level}, {profile}, {speed}, {status}, {time}, {vehicle}, {mission}, {mode}\n"
           "details = {character} · {zone}\n"
           "state = {profile} · {wanted}\n"
           "details_url = https://discord.gg/framezerodevelopment\n"
           "state_url = https://discord.gg/framezerodevelopment\n"
           "wanted_some = Wanted {stars}\n"
           "wanted_none = Not wanted\n"
           "max_stars = 5\n"
           "loading = Loading…\n"
           "jason = Jason\n"
           "lucia = Lucia\n"
           "other = Someone else\n"
           "offshore = Off the coast of Leonida\n"
           "profile_hover = {character}: {profile}\n"
           "estimated = {profile} (estimated)\n"
           "status_idle = Exploring\n"
           "status_moving = On the move\n"
           "status_fast = {speed} km/h\n"
           "status_water = In water\n"
           "status_combat = In combat\n"
           "status_wanted = Evading police\n"
           "status_dead = Wasted\n"
           "driving = {vehicle}\n"
           "driving_unknown = Driving\n"
           "mission_prefix = Mission: {mission}\n"
           "mission_generic = On a mission\n"
           "mode_story = Story Mode\n\n"
           "[criminal_profile]\n"
           "tier_0 = Professional\n"
           "tier_1 = Hardened\n"
           "tier_2 = Violent\n"
           "tier_3 = Sadistic\n"
           "tier_4 = Psycho\n"
           "tier_5 = Irredeemable\n"
           "read = 1\n"
           "value_0 = 4\n"
           "value_1 = 3\n"
           "value_2 = 2\n"
           "value_3 = 1\n"
           "value_4 = 7\n"
           "value_5 = 5\n\n"
           "[images]\n"
           "logo = https://wsrv.nl/?url=www.rockstargames.com/VI/_next/static/media/poster_logo.0gjrky9to8luz.png&cx=315&cy=394&cw=1130&ch=1130&precrop&w=512&output=png\n"
           "logo_text = Grand Theft Auto VI\n"
           "logo_url = https://discord.gg/framezerodevelopment\n"
           "small_url = https://discord.gg/framezerodevelopment\n"
           "profile_0 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/professional.png\n"
           "profile_1 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/hardened.png\n"
           "profile_2 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/violent.png\n"
           "profile_3 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/sadistic.png\n"
           "profile_4 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/psycho.png\n"
           "profile_5 = https://cdn.jsdelivr.net/gh/Clovis500c/gta6-rich-presence@main/assets/profile/irredeemable.png\n\n"
           "[buttons]\n"
           "; Up to 2 clickable buttons (leave label empty to hide)\n"
           "label_1 = Discord\n"
           "url_1 = https://discord.gg/framezerodevelopment\n"
           "label_2 = Site\n"
           "url_2 = https://framezero.store\n\n"
           "[show]\n"
           "zone = 1\n"
           "wanted = 1\n"
           "profile = 1\n"
           "elapsed = 1\n"
           "time = 1\n"
           "vehicle = 1\n"
           "mission = 1\n"
           "mode = 1\n\n"
           "[options]\n"
           "; Minimum update interval sent to Discord (5 to 60 seconds)\n"
           "update_interval = 5\n"
           "; 1 = clear card during loading screens\n"
           "clear_on_loading = 0\n"
           "; 1 = show in-game notification when connected to Discord\n"
           "notify_on_connect = 1\n\n"
           "[simulator]\n"
           "; Standalone simulator settings (no game required)\n"
           "interval_min = 15\n"
           "interval_max = 45\n"
           "random_order = 1\n";
}

inline int namedUp(int i) {
    while (i >= 0 && !kZones[i].named) i = kZones[i].parent;
    return i;
}

inline std::string regionName(float x, float y, const std::string& offshore) {
    int best = -1;
    float bestD = 0;
    for (int i = 0; i < static_cast<int>(std::size(kZones)); i++) {
        if (kZones[i].kind < 3) continue;
        float dx = kZones[i].x - x, dy = kZones[i].y - y, d = dx * dx + dy * dy;
        if (best < 0 || d < bestD) best = i, bestD = d;
    }
    if (best < 0 || std::sqrt(bestD) > 2500.f) return offshore;
    int cur = namedUp(best);
    while (cur >= 0 && kZones[cur].kind > 1) cur = namedUp(kZones[cur].parent);
    if (cur < 0 || kZones[cur].kind < 1) return offshore;
    return kZones[cur].name;
}

inline std::string zoneName(float x, float y, const std::string& offshore) {
    int best = -1;
    float bestD = 0;
    for (int i = 0; i < static_cast<int>(std::size(kZones)); i++) {
        if (kZones[i].kind < 3) continue;
        float dx = kZones[i].x - x, dy = kZones[i].y - y, d = dx * dx + dy * dy;
        if (best < 0 || d < bestD) best = i, bestD = d;
    }
    if (best < 0 || std::sqrt(bestD) > 2500.f) return offshore;
    int a = namedUp(best);
    if (a < 0 || kZones[a].kind < 1) return offshore;
    int b = namedUp(kZones[a].parent);
    if (kZones[a].kind == 1 || b < 0 || kZones[b].kind < 1) return kZones[a].name;
    return std::string(kZones[a].name) + ", " + kZones[b].name;
}

inline std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    for (size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) {
        s.replace(p, from.size(), to);
    }
    return s;
}

inline std::string jsonString(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += static_cast<char>(c);
        } else if (c < 0x20) {
            char b[8];
            snprintf(b, sizeof(b), "\\u%04x", c);
            o += b;
        } else {
            o += static_cast<char>(c);
        }
    }
    return o + "\"";
}

inline std::string fit(std::string s, size_t maxBytes = 120) {
    s = trim(s);
    if (s.size() > maxBytes) {
        size_t cut = maxBytes;
        while (cut && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) cut--;
        s = s.substr(0, cut) + "…";
    }
    while (s.size() < 2) s += ' ';
    return s;
}

inline std::string stars(int level, int maxStars) {
    if (level > maxStars) maxStars = level;
    std::string s;
    for (int i = 0; i < maxStars; i++) s += i < level ? "★" : "☆";
    return s;
}

inline int tierOfValue(const Config& c, int64_t value) {
    for (int i = 0; i < kTiers; i++)
        if (c.profileValues[i] == value) return i;
    if (value == 0) return tierOfValue(c, 7);
    return -1;
}

inline std::string statusText(const Snapshot& g, const Config& c) {
    if (g.loading) return c.loading;
    if (g.dead) return c.statusDead;
    if (g.shooting || g.melee) return c.statusCombat;
    if (g.wanted > 0) return c.statusWanted;
    if (g.inWater) return c.statusWater;
    const int spd = static_cast<int>(std::round(std::max(0.f, g.speedKmh)));
    if (spd >= 45) return replaceAll(c.statusFast, "{speed}", std::to_string(spd));
    if (spd >= 8) return c.statusMoving;
    return c.statusIdle;
}

inline std::string cleanSeparators(std::string t) {
    const std::string seps[] = {"·", "|", "—", "-"};
    bool changed = true;
    while (changed) {
        changed = false;
        t = trim(t);
        for (const auto& sep : seps) {
            const std::string dbl = sep + "  " + sep;
            const std::string dbl2 = sep + " " + sep;
            if (t.find(dbl) != std::string::npos) {
                t = replaceAll(t, dbl, sep);
                changed = true;
            }
            if (t.find(dbl2) != std::string::npos) {
                t = replaceAll(t, dbl2, sep);
                changed = true;
            }
            if (t.rfind(sep, 0) == 0) {
                t.erase(0, sep.size());
                changed = true;
            }
            if (t.size() >= sep.size() && t.compare(t.size() - sep.size(), sep.size(), sep) == 0) {
                t.erase(t.size() - sep.size());
                changed = true;
            }
        }
    }
    return t;
}

inline std::string activityJson(const Snapshot& g, const Config& c, long long startEpoch) {
    if (g.loading && c.clearOnLoading) return "null";

    const bool jason = g.character == kJason, lucia = g.character == kLucia;
    const std::string character = jason ? c.jason : lucia ? c.lucia : c.other;
    const bool real = g.profile >= 0 && g.profile < kTiers;
    const int tier = real ? g.profile : tierOf(g.heat);
    const std::string zone = c.showZone ? zoneName(g.x, g.y, c.offshore) : "";
    const std::string region = c.showZone ? regionName(g.x, g.y, c.offshore) : "";
    const std::string profile =
        !c.showProfile ? "" : real ? c.tiers[tier] : replaceAll(c.estimated, "{profile}", c.tiers[tier]);
    std::string wanted;
    if (c.showWanted) {
        wanted = g.wanted > 0
                     ? replaceAll(replaceAll(c.wantedSome, "{stars}", stars(g.wanted, c.maxStars)), "{level}",
                                  std::to_string(g.wanted))
                     : c.wantedNone;
    }
    std::string vehicleStr;
    if (c.showVehicle && g.inVehicle) {
        vehicleStr = g.vehicle.empty() ? c.drivingUnknown : replaceAll(c.driving, "{vehicle}", g.vehicle);
    }
    std::string missionStr;
    if (c.showMission && g.missionActive) {
        missionStr = g.missionTitle.empty() ? c.missionGeneric : replaceAll(c.missionPrefix, "{mission}", g.missionTitle);
    }
    const std::string modeStr = !c.showMode ? "" : (!g.mode.empty() ? g.mode : c.modeStory);
    const std::string speed = std::to_string(static_cast<int>(std::round(std::max(0.f, g.speedKmh))));
    const std::string status = statusText(g, c);
    std::string clockStr;
    if (c.showTime && g.hour >= 0 && g.hour <= 23 && g.minute >= 0 && g.minute <= 59) {
        char tb[8];
        snprintf(tb, sizeof(tb), "%02d:%02d", g.hour, g.minute);
        clockStr = tb;
    }

    auto fill = [&](std::string t) {
        t = replaceAll(t, "{character}", character);
        t = replaceAll(t, "{zone}", zone);
        t = replaceAll(t, "{region}", region);
        t = replaceAll(t, "{wanted}", wanted);
        t = replaceAll(t, "{profile}", profile);
        t = replaceAll(t, "{speed}", speed);
        t = replaceAll(t, "{status}", status);
        t = replaceAll(t, "{time}", clockStr);
        t = replaceAll(t, "{vehicle}", vehicleStr);
        t = replaceAll(t, "{mission}", missionStr);
        t = replaceAll(t, "{mode}", modeStr);
        return fit(cleanSeparators(t));
    };

    const std::string details = g.loading ? fit(c.loading) : fill(c.details);
    const std::string state = g.loading ? "" : fill(c.state);

    std::string j = "{\"type\":0,\"details\":" + jsonString(details);
    if (!g.loading && isValidHttpUrl(c.detailsUrl)) j += ",\"details_url\":" + jsonString(c.detailsUrl);
    if (!trim(state).empty()) {
        j += ",\"state\":" + jsonString(state);
        if (isValidHttpUrl(c.stateUrl)) j += ",\"state_url\":" + jsonString(c.stateUrl);
    }
    if (c.showElapsed) j += ",\"timestamps\":{\"start\":" + std::to_string(startEpoch) + "}";

    std::string assets;
    if (!c.logoImage.empty()) {
        assets += "\"large_image\":" + jsonString(c.logoImage) + ",\"large_text\":" + jsonString(fit(c.logoText));
        if (isValidHttpUrl(c.logoUrl)) assets += ",\"large_url\":" + jsonString(c.logoUrl);
    }
    if (!g.loading && c.showProfile && !c.tierImages[tier].empty()) {
        if (!assets.empty()) assets += ",";
        assets +=
            "\"small_image\":" + jsonString(c.tierImages[tier]) + ",\"small_text\":" + jsonString(fill(c.profileText));
        if (isValidHttpUrl(c.smallUrl)) assets += ",\"small_url\":" + jsonString(c.smallUrl);
    }
    if (!assets.empty()) j += ",\"assets\":{" + assets + "}";

    std::string buttons;
    if (c.button1.valid()) {
        buttons += "{\"label\":" + jsonString(fit(c.button1.label, 30)) + ",\"url\":" + jsonString(c.button1.url) + "}";
    }
    if (c.button2.valid()) {
        if (!buttons.empty()) buttons += ",";
        buttons += "{\"label\":" + jsonString(fit(c.button2.label, 30)) + ",\"url\":" + jsonString(c.button2.url) + "}";
    }
    if (!buttons.empty()) j += ",\"buttons\":[" + buttons + "]";

    return j + "}";
}

}  // namespace prp
