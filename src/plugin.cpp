// piercer_richpresence_gtavi - ViceHook plugin for GTA VI story mode.
// Features: live zone, wanted stars, criminal profile, speed, status, auto .ini hot-reload,
// auto config creation, optional Discord buttons and non-blocking IPC reconnect.
#include <ctime>
#include <memory>

#include "natives.h"

#include "discord_ipc.h"
#include "presence.h"

static HMODULE g_module;
static std::unique_ptr<DiscordIpc> g_ipc;

static void logMsg(const std::string& line) { logLine(("piercer_richpresence_gtavi: " + line).c_str()); }

static bool yes(BOOL v) { return (v & 0xFF) != 0; }

static std::wstring besideMe(const wchar_t* suffix) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring p(path, n);
    size_t dot = p.find_last_of(L'.');
    return (dot == std::wstring::npos ? p : p.substr(0, dot)) + suffix;
}

static uint64_t fileWriteTime(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) return 0;
    return (static_cast<uint64_t>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
}

static int criminalProfile(uint32_t character) {
    const int v = PLAYER::_0x6FD083FFCF8D1155(static_cast<Hash>(character));
    if (v != 6) return v;
    const uint32_t scope = character == prp::kLucia ? 0xB3634B85u : 0x25350E5Cu;
    return PLAYER::_0x6FD083FFCF8D1155(static_cast<Hash>(scope));
}

static prp::Config loadConfig(const std::wstring& iniPath, bool createIfMissing) {
    std::string text;
    if (FILE* f = _wfopen(iniPath.c_str(), L"rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
        fclose(f);
    } else if (createIfMissing) {
        const std::string def = prp::defaultIniContent();
        if (FILE* out = _wfopen(iniPath.c_str(), L"wb")) {
            fwrite(def.data(), 1, def.size(), out);
            fclose(out);
            logMsg("created default .ini next to the .asi");
        }
        text = def;
    }
    return prp::configFrom(prp::parseIni(text));
}

static void onUnload() {
    if (!g_ipc) return;
    g_ipc->setActivity("null");
    g_ipc->close();
}

static void scriptMain() {
    const std::wstring iniPath = besideMe(L".ini");
    prp::Config cfg = loadConfig(iniPath, true);
    uint64_t lastIniTime = fileWriteTime(iniPath);

    unloadHandlerRegister(g_module, onUnload);
    g_ipc = std::make_unique<DiscordIpc>(cfg.clientId);

    const long long start = static_cast<long long>(time(nullptr));
    prp::ProfileEstimate estimate;
    prp::ProfileEstimate::Second second;
    int64_t lastProfileValue = INT64_MIN;
    bool wasDead = false;
    bool warnedNoClientId = false;
    bool announced = false;
    std::string sent, lastError;
    ULONGLONG lastTick = GetTickCount64(), lastTry = 0, lastSend = 0, lastConfigCheck = 0;

    for (;;) {
        WAIT(0);

        const bool loading = yes(DLC::GET_IS_LOADING_SCREEN_ACTIVE());
        const Ped me = loading ? Ped{} : PLAYER::PLAYER_PED_ID();
        if (me.valid()) {
            second.shot |= yes(PED::IS_PED_SHOOTING(me));
            second.melee |= yes(PED::IS_PED_IN_MELEE_COMBAT(me));
        }

        const ULONGLONG now = GetTickCount64();
        if (now - lastTick < 1000) continue;
        lastTick = now;

        // Auto hot-reload .ini every 3 seconds when modified on disk.
        if (now - lastConfigCheck >= 3000) {
            lastConfigCheck = now;
            const uint64_t mtime = fileWriteTime(iniPath);
            if (mtime != 0 && mtime != lastIniTime) {
                lastIniTime = mtime;
                cfg = loadConfig(iniPath, false);
                g_ipc->setClientId(cfg.clientId);
                sent.clear();
                announced = false;
                warnedNoClientId = false;
                logMsg("config reloaded");
            }
        }

        if (!prp::isValidClientId(cfg.clientId)) {
            if (!warnedNoClientId) {
                warnedNoClientId = true;
                logMsg("set a valid client_id under [discord] in piercer_richpresence_gtavi.ini");
                showNotification("piercer_richpresence_gtavi: set client_id in .ini");
            }
            continue;
        }

        prp::Snapshot s;
        if (me.valid()) {
            s.loading = false;
            s.character = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(PLAYER::GET_PLAYER_INDEX()));
            s.wanted = PLAYER::GET_PLAYER_WANTED_LEVEL(me);
            if (s.wanted < 0 || s.wanted > 10) s.wanted = 0;
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
            s.x = p.x;
            s.y = p.y;
            s.dead = yes(ENTITY::IS_ENTITY_DEAD(me));
            s.inWater = yes(ENTITY::IS_ENTITY_IN_WATER(me));
            s.shooting = second.shot;
            s.melee = second.melee;
            const float rawSpeed = ENTITY::GET_ENTITY_SPEED(me);
            s.speedKmh = (rawSpeed > 0.f && rawSpeed < 200.f) ? (rawSpeed * 3.6f) : 0.f;
            const int hh = CLOCK::GET_CLOCK_HOURS();
            const int mm = CLOCK::GET_CLOCK_MINUTES();
            if (hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59) {
                s.hour = hh;
                s.minute = mm;
            }

            second.wanted = s.wanted;
            second.died = s.dead && !wasDead;
            wasDead = s.dead;
            estimate.update(second);

            if (cfg.readProfile && (s.character == prp::kJason || s.character == prp::kLucia)) {
                const int v = criminalProfile(s.character);
                s.profile = prp::tierOfValue(cfg, v);
                if (v != lastProfileValue) {
                    lastProfileValue = v;
                    logMsg(std::string(s.character == prp::kLucia ? "Lucia" : "Jason") + " criminal profile: " +
                           std::to_string(v) +
                           (s.profile < 0 ? " (unmapped tier; using estimate)" : " = " + cfg.tiers[s.profile]));
                }
            }
        }
        second = {};
        s.heat = estimate.heat();
        const std::string activity = prp::activityJson(s, cfg, start);

        if (g_ipc->state() == DiscordIpc::State::Disconnected && (lastTry == 0 || now - lastTry > 15000)) {
            lastTry = now;
            sent.clear();
            announced = false;
            g_ipc->connect();
        }
        g_ipc->poll();
        if (g_ipc->lastError() != lastError) {
            lastError = g_ipc->lastError();
            if (!lastError.empty()) logMsg("Discord: " + lastError);
        }
        if (g_ipc->isReady()) {
            if (!announced) {
                announced = true;
                logMsg("connected to Discord");
                if (cfg.notifyOnConnect)
                    showNotification("Discord Rich Presence connected · discord.gg/framezerodevelopment");
            }
            const ULONGLONG minGap = static_cast<ULONGLONG>(cfg.updateIntervalSec) * 1000ull;
            if (activity != sent && (sent.empty() || now - lastSend >= minGap) && g_ipc->setActivity(activity)) {
                sent = activity;
                lastSend = now;
            }
        }
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
        g_ipc.reset();
    }
    return TRUE;
}
