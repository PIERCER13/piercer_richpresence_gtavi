// piercer_richpresence_gtavi - ViceHook plugin for GTA VI (Story Mode, VISE, VI:MP, FasterMP, VODKA, SixM, LeonidaMP).
// Features: live Leonida zone & region, current vehicle (64-bit MM3-64 DB + VehicleForge addons.tsv),
// mission status (native + VISE story bridge), automatic multiplayer detection, wanted stars,
// criminal profile, speed, status, auto .ini hot-reload, PT-BR presets, Discord buttons & non-blocking IPC.
#include <ctime>
#include <memory>
#include <string>
#include <vector>

#include "natives.h"

#include "discord_ipc.h"
#include "presence.h"

static HMODULE g_module;
static std::unique_ptr<DiscordIpc> g_ipc;

static void logMsg(const std::string& line) { logLine(("piercer_richpresence_gtavi: " + line).c_str()); }

static bool yes(BOOL v) { return (v & 0xFF) != 0; }

static std::wstring moduleDir(HMODULE mod) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(mod, path, MAX_PATH);
    std::wstring p(path, n);
    size_t slash = p.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : p.substr(0, slash);
}

static std::wstring besideMe(const wchar_t* suffix) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring p(path, n);
    size_t dot = p.find_last_of(L'.');
    return (dot == std::wstring::npos ? p : p.substr(0, dot)) + suffix;
}

static std::wstring localAppDataDir() {
    wchar_t buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    return (n > 0 && n < MAX_PATH) ? std::wstring(buf, n) : L"";
}

static uint64_t fileWriteTime(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) return 0;
    return (static_cast<uint64_t>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
}

static std::string readFileUtf8(const std::wstring& path) {
    std::string text;
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
        fclose(f);
    }
    return text;
}

// Reads full 64-bit GTA VI model hash (MM3-64) without 32-bit Hash truncation.
static uint64_t entityModelHash64(Entity e) {
    if (!e.valid()) return 0;
    return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e);
}

static int criminalProfile(uint32_t character) {
    const int v = PLAYER::_0x6FD083FFCF8D1155(static_cast<Hash>(character));
    if (v != 6) return v;
    const uint32_t scope = character == prp::kLucia ? 0xB3634B85u : 0x25350E5Cu;
    return PLAYER::_0x6FD083FFCF8D1155(static_cast<Hash>(scope));
}

static void refreshVehicleAddons(prp::VehicleRegistry& reg, uint64_t& lastCombinedMtime) {
    const std::wstring gameDir = moduleDir(nullptr);
    const std::wstring asiDir = moduleDir(g_module);
    const std::wstring appData = localAppDataDir();

    std::vector<std::wstring> candidates = {
        gameDir + L"\\mods\\stream\\VehicleForge\\addons.tsv",
        gameDir + L"\\mods\\stream\\VehicleSDKStudio\\addons.tsv",
        asiDir + L"\\..\\mods\\stream\\VehicleForge\\addons.tsv",
    };
    if (!appData.empty()) {
        candidates.push_back(appData + L"\\VehicleForge\\addons.tsv");
    }

    uint64_t combined = 0;
    for (const auto& p : candidates) combined ^= (fileWriteTime(p) + 0x9e3779b97f4a7c15ULL);
    if (combined == lastCombinedMtime) return;
    lastCombinedMtime = combined;

    reg.clearAddons();
    size_t loaded = 0;
    for (const auto& p : candidates) {
        const std::string content = readFileUtf8(p);
        if (!content.empty()) loaded += reg.parseAddonsTsv(content);
    }
    if (loaded > 0) {
        logMsg("loaded " + std::to_string(loaded) + " VehicleForge add-on vehicle entries");
    }
}

static prp::ViseBridgeState readViseBridge(uint64_t& lastBridgeMtime, prp::ViseBridgeState& cached) {
    const std::wstring gameDir = moduleDir(nullptr);
    const std::wstring asiDir = moduleDir(g_module);
    const std::wstring candidates[2] = {
        gameDir + L"\\scripts\\.data\\vise_rpc_bridge.json",
        asiDir + L"\\..\\scripts\\.data\\vise_rpc_bridge.json",
    };

    for (const auto& p : candidates) {
        const uint64_t mtime = fileWriteTime(p);
        if (mtime == 0) continue;
        if (mtime != lastBridgeMtime) {
            lastBridgeMtime = mtime;
            cached = prp::parseViseBridgeJson(readFileUtf8(p));
        }
        if (cached.valid) {
            const long long nowSec = static_cast<long long>(time(nullptr));
            if (cached.updatedAt > 0 && (nowSec - cached.updatedAt) <= 25) {
                return cached;
            }
        }
        break;
    }
    return prp::ViseBridgeState{};
}

static prp::Config loadConfig(const std::wstring& iniPath, bool createIfMissing) {
    std::string text = readFileUtf8(iniPath);
    if (text.empty() && createIfMissing) {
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

    prp::VehicleRegistry vehicles;
    uint64_t lastAddonsMtime = 0;
    refreshVehicleAddons(vehicles, lastAddonsMtime);

    prp::RuntimeMode runtime = prp::detectCurrentRuntime();
    logMsg("runtime detected: " + runtime.label + (runtime.isMultiplayer ? " (multiplayer)" : " (singleplayer)"));

    uint64_t lastBridgeMtime = 0;
    prp::ViseBridgeState bridgeCache;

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
    ULONGLONG lastTick = GetTickCount64(), lastTry = 0, lastSend = 0, lastConfigCheck = 0, lastAddonCheck = 0;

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

        // Refresh VehicleForge addons.tsv and late-loaded MP modules every 15 seconds.
        if (now - lastAddonCheck >= 15000) {
            lastAddonCheck = now;
            refreshVehicleAddons(vehicles, lastAddonsMtime);
            const prp::RuntimeMode nextRt = prp::detectCurrentRuntime();
            if (nextRt.id != runtime.id) {
                runtime = nextRt;
                logMsg("runtime updated: " + runtime.label);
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

        const prp::ViseBridgeState bridge = readViseBridge(lastBridgeMtime, bridgeCache);

        prp::Snapshot s;
        s.isMultiplayer = runtime.isMultiplayer;
        if (runtime.isMultiplayer || runtime.hasVise) {
            s.mode = runtime.label;
        }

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

            // Detect network script session as an additional MP fallback.
            if (!s.isMultiplayer && NETWORK::NETWORK_GET_THIS_SCRIPT_IS_NETWORK_SCRIPT() != 0) {
                s.isMultiplayer = true;
                if (s.mode.empty()) s.mode = "Multiplayer";
            }

            // Current vehicle detection (64-bit MM3-64 hash -> VehicleForge addons -> stock DB -> VISE bridge).
            const Vehicle veh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            if (veh.valid() && yes(ENTITY::DOES_ENTITY_EXIST(veh))) {
                s.inVehicle = true;
                const uint64_t modelHash = entityModelHash64(veh);
                if (const prp::VehicleInfo* info = vehicles.findByHash64(modelHash)) {
                    s.vehicle = info->displayName;
                } else if (!bridge.vehicleName.empty()) {
                    s.vehicle = bridge.vehicleName;
                }
            }

            // Mission status detection (VISE story bridge primary + native entity mission fallback).
            if (bridge.valid && bridge.missionActive) {
                s.missionActive = true;
                s.missionTitle = bridge.missionTitle;
            } else if (!s.isMultiplayer && yes(ENTITY::IS_ENTITY_A_MISSION_ENTITY(me))) {
                s.missionActive = true;
            }

            second.wanted = s.wanted;
            second.died = s.dead && !wasDead;
            wasDead = s.dead;
            estimate.update(second);

            // Skip Story-only criminal profile native when running inside a Multiplayer client.
            if (!s.isMultiplayer && cfg.readProfile && (s.character == prp::kJason || s.character == prp::kLucia)) {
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
                    showNotification("PIERCER RPC connected · discord.gg/framezerodevelopment");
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
