// Standalone Discord Rich Presence simulator (no game required).
// Usage:
//   simulator.exe [ini_path] [--character jason|lucia] [--wanted 0-5] [--profile 0-5] [--interval sec] [--once]
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "discord_ipc.h"
#include "presence.h"

static std::atomic<bool> g_stop{false};

static BOOL WINAPI consoleHandler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT) {
        g_stop = true;
        return TRUE;
    }
    return FALSE;
}

static uint64_t fileWriteTime(const std::string& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data)) return 0;
    return (static_cast<uint64_t>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
}

static prp::Config loadConfig(const std::string& path) {
    std::string text;
    if (FILE* f = fopen(path.c_str(), "rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
        fclose(f);
    }
    return prp::configFrom(prp::parseIni(text));
}

static int randomBetween(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

static std::vector<int> collectNamedZones() {
    std::vector<int> out;
    for (int i = 0; i < static_cast<int>(std::size(kZones)); i++) {
        if (kZones[i].kind >= 3 && kZones[i].named) out.push_back(i);
    }
    return out;
}

struct Options {
    std::string iniPath = "piercer_richpresence_gtavi.ini";
    int fixedCharacter = -1;  // 0 = Jason, 1 = Lucia
    int fixedWanted = -1;
    int fixedProfile = -1;
    int fixedInterval = -1;
    bool once = false;
};

static Options parseArgs(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--once") {
            o.once = true;
        } else if (a == "--character" && i + 1 < argc) {
            std::string v = argv[++i];
            if (v == "jason" || v == "Jason") o.fixedCharacter = 0;
            else if (v == "lucia" || v == "Lucia") o.fixedCharacter = 1;
        } else if (a == "--wanted" && i + 1 < argc) {
            o.fixedWanted = std::clamp(atoi(argv[++i]), 0, 5);
        } else if (a == "--profile" && i + 1 < argc) {
            o.fixedProfile = std::clamp(atoi(argv[++i]), 0, prp::kTiers - 1);
        } else if (a == "--interval" && i + 1 < argc) {
            o.fixedInterval = std::clamp(atoi(argv[++i]), 5, 600);
        } else if (!a.empty() && a[0] != '-') {
            o.iniPath = a;
        }
    }
    return o;
}

struct SimState {
    uint32_t character = prp::kLucia;
    int wanted = 0;
    int profile = 0;
    float speedKmh = 0;
    bool shooting = false;
    bool melee = false;
    bool inWater = false;
    int zonePos = 0;

    void advance(const std::vector<int>& zones, bool randomOrder, const Options& opt) {
        if (zones.empty()) return;
        zonePos = randomOrder ? (rand() % static_cast<int>(zones.size()))
                              : ((zonePos + 1) % static_cast<int>(zones.size()));

        if (opt.fixedCharacter == 0) character = prp::kJason;
        else if (opt.fixedCharacter == 1) character = prp::kLucia;
        else if (rand() % 5 == 0) character = (character == prp::kLucia) ? prp::kJason : prp::kLucia;

        if (opt.fixedProfile >= 0) {
            profile = opt.fixedProfile;
        } else {
            const int delta = (rand() % 3) - 1;
            profile = std::clamp(profile + delta, 0, prp::kTiers - 1);
        }

        if (opt.fixedWanted >= 0) {
            wanted = opt.fixedWanted;
        } else {
            const int roll = rand() % 100;
            if (wanted == 0) wanted = (roll < 35) ? (1 + rand() % 2) : 0;
            else if (roll < 40) wanted = std::max(0, wanted - 1);
            else if (roll < 70) wanted = std::min(5, wanted + 1);
        }

        shooting = (wanted > 0 && rand() % 3 == 0);
        melee = (!shooting && wanted > 0 && rand() % 4 == 0);
        inWater = (wanted == 0 && rand() % 10 == 0);
        speedKmh = wanted > 0 ? static_cast<float>(randomBetween(45, 195))
                              : static_cast<float>(randomBetween(0, 105));
    }
};

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCtrlHandler(consoleHandler, TRUE);
    srand(static_cast<unsigned>(time(nullptr)) ^ GetCurrentProcessId());

    const Options opt = parseArgs(argc, argv);
    prp::Config cfg = loadConfig(opt.iniPath);
    uint64_t lastIniTime = fileWriteTime(opt.iniPath);

    if (!prp::isValidClientId(cfg.clientId)) {
        printf("[ERROR] Missing or invalid client_id under [discord] in: %s\n", opt.iniPath.c_str());
        return 2;
    }

    const std::vector<int> zones = collectNamedZones();
    if (zones.empty()) {
        printf("[ERROR] No map zones loaded.\n");
        return 2;
    }

    const int minSec = opt.fixedInterval > 0 ? opt.fixedInterval : cfg.simIntervalMinSec;
    const int maxSec = opt.fixedInterval > 0 ? opt.fixedInterval : cfg.simIntervalMaxSec;

    printf("======================================================\n");
    printf("  piercer_richpresence_gtavi - Simulator\n");
    printf("  Hover: %s\n", cfg.logoText.c_str());
    printf("  Interval: %ds-%ds | Ctrl+C to quit\n", minSec, maxSec);
    printf("======================================================\n\n");

    DiscordIpc ipc(cfg.clientId);
    SimState sim;
    sim.zonePos = rand() % static_cast<int>(zones.size());
    const long long startEpoch = static_cast<long long>(time(nullptr));

    int step = 0;
    int nextWaitSec = 0;
    bool announced = false;
    ULONGLONG lastTry = 0, lastSwitch = 0, lastCfgCheck = 0;

    while (!g_stop) {
        const ULONGLONG now = GetTickCount64();

        if (now - lastCfgCheck >= 3000) {
            lastCfgCheck = now;
            const uint64_t mtime = fileWriteTime(opt.iniPath);
            if (mtime != 0 && mtime != lastIniTime) {
                lastIniTime = mtime;
                cfg = loadConfig(opt.iniPath);
                ipc.setClientId(cfg.clientId);
                announced = false;
                nextWaitSec = 0;
                printf("[INFO] Config reloaded.\n");
            }
        }

        if (ipc.state() == DiscordIpc::State::Disconnected && (lastTry == 0 || now - lastTry >= 5000)) {
            lastTry = now;
            announced = false;
            if (!ipc.connect()) {
                printf("[WARN] %s - retrying in 5s...\n", ipc.lastError().c_str());
            }
        }

        ipc.poll();

        if (ipc.isReady()) {
            if (!announced) {
                announced = true;
                printf("[OK] Connected to Discord.\n");
                nextWaitSec = 0;
            }
            if (lastSwitch == 0 || (now - lastSwitch) >= static_cast<ULONGLONG>(nextWaitSec) * 1000ull) {
                sim.advance(zones, cfg.simRandomOrder, opt);
                const int zIdx = zones[sim.zonePos];

                prp::Snapshot g;
                g.loading = false;
                g.character = sim.character;
                g.wanted = sim.wanted;
                g.profile = sim.profile;
                g.speedKmh = sim.speedKmh;
                g.shooting = sim.shooting;
                g.melee = sim.melee;
                g.inWater = sim.inWater;
                g.x = kZones[zIdx].x;
                g.y = kZones[zIdx].y;

                ipc.setActivity(prp::activityJson(g, cfg, startEpoch));

                lastSwitch = now;
                nextWaitSec = opt.fixedInterval > 0 ? opt.fixedInterval : randomBetween(cfg.simIntervalMinSec, cfg.simIntervalMaxSec);
                step++;

                const std::string zone = prp::zoneName(g.x, g.y, cfg.offshore);
                printf("[%02d] %s | %s | %s | %d star(s) | %.0f km/h | next in %ds\n",
                       step,
                       sim.character == prp::kLucia ? cfg.lucia.c_str() : cfg.jason.c_str(),
                       zone.c_str(),
                       cfg.tiers[sim.profile].c_str(),
                       sim.wanted,
                       sim.speedKmh,
                       nextWaitSec);
                fflush(stdout);

                if (opt.once) {
                    Sleep(1500);
                    break;
                }
            }
        }

        Sleep(200);
    }

    printf("\n[INFO] Clearing Discord status...\n");
    ipc.setActivity("null");
    Sleep(300);
    ipc.close();
    return 0;
}
