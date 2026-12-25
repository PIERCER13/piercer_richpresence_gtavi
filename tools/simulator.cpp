// Standalone Discord Rich Presence simulator (no game required).
// Supports:
//   - Realistic neighbor routing across Leonida zones
//   - Simulated in-game clock ({time})
//   - System Tray mode (--tray / --silent) with Pause, Next Scene, Open .ini, Open Folder, Exit
//   - Live hot-reload of .ini every 3 seconds
//
// Usage:
//   simulator.exe [ini_path] [--tray|--silent] [--character jason|lucia] [--wanted 0-5] [--profile 0-5] [--interval sec] [--once]
#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

#include "discord_ipc.h"
#include "presence.h"

namespace {

constexpr UINT kTrayMsg = WM_APP + 1;
constexpr UINT kTrayId = 1001;
enum MenuId : UINT {
    ID_PAUSE = 2001,
    ID_NEXT = 2002,
    ID_OPEN_INI = 2003,
    ID_OPEN_DIR = 2004,
    ID_JOIN_DISCORD = 2005,
    ID_EXIT = 2006
};

std::atomic<bool> g_stop{false};
std::atomic<bool> g_paused{false};
std::atomic<bool> g_forceNext{false};
std::string g_iniPath;
HWND g_trayHwnd = nullptr;
NOTIFYICONDATAW g_nid{};

BOOL WINAPI consoleHandler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT) {
        g_stop = true;
        if (g_trayHwnd) PostMessageW(g_trayHwnd, WM_CLOSE, 0, 0);
        return TRUE;
    }
    return FALSE;
}

uint64_t fileWriteTime(const std::string& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data)) return 0;
    return (static_cast<uint64_t>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
}

prp::Config loadConfig(const std::string& path) {
    std::string text;
    if (FILE* f = fopen(path.c_str(), "rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
        fclose(f);
    }
    return prp::configFrom(prp::parseIni(text));
}

int randomBetween(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

std::string dirOf(const std::string& path) {
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

std::vector<int> collectNamedZones() {
    std::vector<int> out;
    for (int i = 0; i < static_cast<int>(std::size(kZones)); i++) {
        if (kZones[i].kind >= 3 && kZones[i].named) out.push_back(i);
    }
    return out;
}

int pickNeighborZone(const std::vector<int>& zones, int currentPos) {
    if (zones.size() <= 1) return currentPos;
    const int curIdx = zones[currentPos];
    const float cx = kZones[curIdx].x;
    const float cy = kZones[curIdx].y;

    struct Cand {
        int pos;
        float distSq;
    };
    std::vector<Cand> cands;
    cands.reserve(zones.size() - 1);
    for (int pos = 0; pos < static_cast<int>(zones.size()); pos++) {
        if (pos == currentPos) continue;
        const int idx = zones[pos];
        const float dx = kZones[idx].x - cx;
        const float dy = kZones[idx].y - cy;
        cands.push_back({pos, dx * dx + dy * dy});
    }
    const size_t k = std::min<size_t>(8, cands.size());
    std::partial_sort(cands.begin(), cands.begin() + static_cast<ptrdiff_t>(k), cands.end(),
                      [](const Cand& a, const Cand& b) { return a.distSq < b.distSq; });
    return cands[rand() % static_cast<int>(k)].pos;
}

struct Options {
    std::string iniPath = "piercer_richpresence_gtavi.ini";
    int fixedCharacter = -1;
    int fixedWanted = -1;
    int fixedProfile = -1;
    int fixedInterval = -1;
    bool once = false;
    bool tray = false;
};

Options parseArgs(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--once") {
            o.once = true;
        } else if (a == "--tray" || a == "--silent") {
            o.tray = true;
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
    int minutesOfDay = 20 * 60 + 15;  // starts at 20:15
    float speedKmh = 0;
    bool shooting = false;
    bool melee = false;
    bool inWater = false;
    int zonePos = 0;

    void advance(const std::vector<int>& zones, bool randomOrder, const Options& opt) {
        if (zones.empty()) return;
        // Move to a neighboring area 85% of the time for realistic routing.
        if (randomOrder && (rand() % 100 < 85)) {
            zonePos = pickNeighborZone(zones, zonePos);
        } else {
            zonePos = randomOrder ? (rand() % static_cast<int>(zones.size()))
                                  : ((zonePos + 1) % static_cast<int>(zones.size()));
        }

        // Advance simulated in-game clock by 10-35 minutes.
        minutesOfDay = (minutesOfDay + randomBetween(10, 35)) % (24 * 60);

        if (opt.fixedCharacter == 0) character = prp::kJason;
        else if (opt.fixedCharacter == 1) character = prp::kLucia;
        else if (rand() % 6 == 0) character = (character == prp::kLucia) ? prp::kJason : prp::kLucia;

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
            if (wanted == 0) wanted = (roll < 30) ? (1 + rand() % 2) : 0;
            else if (roll < 42) wanted = std::max(0, wanted - 1);
            else if (roll < 72) wanted = std::min(5, wanted + 1);
        }

        shooting = (wanted > 0 && rand() % 3 == 0);
        melee = (!shooting && wanted > 0 && rand() % 4 == 0);
        inWater = (wanted == 0 && rand() % 10 == 0);
        speedKmh = wanted > 0 ? static_cast<float>(randomBetween(45, 195))
                              : static_cast<float>(randomBetween(0, 105));
    }
};

void updateTrayTip(const wchar_t* tip) {
    if (!g_trayHwnd) return;
    wcsncpy(g_nid.szTip, tip, 127);
    g_nid.szTip[127] = L'\0';
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

void showTrayMenu(HWND hwnd) {
    POINT pt{};
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, ID_PAUSE, g_paused ? L"Resume" : L"Pause");
    AppendMenuW(menu, MF_STRING, ID_NEXT, L"Next scene now");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_OPEN_INI, L"Open config (.ini)");
    AppendMenuW(menu, MF_STRING, ID_OPEN_DIR, L"Open folder");
    AppendMenuW(menu, MF_STRING, ID_JOIN_DISCORD, L"Join Framezero Discord");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_EXIT, L"Exit");
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
}

LRESULT CALLBACK trayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case kTrayMsg:
        if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
            showTrayMenu(hwnd);
        } else if (lp == WM_LBUTTONDBLCLK) {
            g_forceNext = true;
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_PAUSE:
            g_paused = !g_paused;
            updateTrayTip(g_paused ? L"GTA VI Rich Presence (Paused)" : L"GTA VI Rich Presence (Active)");
            break;
        case ID_NEXT:
            g_forceNext = true;
            break;
        case ID_OPEN_INI:
            ShellExecuteA(nullptr, "open", g_iniPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case ID_OPEN_DIR:
            ShellExecuteA(nullptr, "open", dirOf(g_iniPath).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case ID_JOIN_DISCORD:
            ShellExecuteA(nullptr, "open", prp::kDefaultDiscordUrl, nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case ID_EXIT:
            g_stop = true;
            PostQuitMessage(0);
            break;
        default:
            break;
        }
        return 0;
    case WM_DESTROY:
        g_stop = true;
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

bool createTrayIcon() {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = trayWndProc;
    wc.hInstance = inst;
    wc.lpszClassName = L"PiercerGTAVITrayWnd";
    RegisterClassExW(&wc);

    g_trayHwnd = CreateWindowExW(0, wc.lpszClassName, L"GTA VI Rich Presence", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, inst, nullptr);
    if (!g_trayHwnd) return false;

    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_trayHwnd;
    g_nid.uID = kTrayId;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = kTrayMsg;
    g_nid.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    wcsncpy(g_nid.szTip, L"GTA VI Rich Presence (Active)", 127);
    return Shell_NotifyIconW(NIM_ADD, &g_nid) != FALSE;
}

void removeTrayIcon() {
    if (g_trayHwnd) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        DestroyWindow(g_trayHwnd);
        g_trayHwnd = nullptr;
    }
}

void pumpMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

}  // namespace

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCtrlHandler(consoleHandler, TRUE);
    srand(static_cast<unsigned>(time(nullptr)) ^ GetCurrentProcessId());

    const Options opt = parseArgs(argc, argv);
    g_iniPath = opt.iniPath;
    prp::Config cfg = loadConfig(opt.iniPath);
    uint64_t lastIniTime = fileWriteTime(opt.iniPath);

    if (!prp::isValidClientId(cfg.clientId)) {
        if (!opt.tray) printf("[ERROR] Missing or invalid client_id under [discord] in: %s\n", opt.iniPath.c_str());
        return 2;
    }

    const std::vector<int> zones = collectNamedZones();
    if (zones.empty()) {
        if (!opt.tray) printf("[ERROR] No map zones loaded.\n");
        return 2;
    }

    if (opt.tray) {
        if (HWND cw = GetConsoleWindow()) ShowWindow(cw, SW_HIDE);
        createTrayIcon();
    } else {
        const int minSec = opt.fixedInterval > 0 ? opt.fixedInterval : cfg.simIntervalMinSec;
        const int maxSec = opt.fixedInterval > 0 ? opt.fixedInterval : cfg.simIntervalMaxSec;
        printf("======================================================\n");
        printf("  piercer_richpresence_gtavi - Simulator\n");
        printf("  Hover: %s\n", cfg.logoText.c_str());
        printf("  Interval: %ds-%ds | Neighbor routing ON | Ctrl+C to quit\n", minSec, maxSec);
        printf("======================================================\n\n");
    }

    DiscordIpc ipc(cfg.clientId);
    SimState sim;
    sim.zonePos = rand() % static_cast<int>(zones.size());
    const long long startEpoch = static_cast<long long>(time(nullptr));

    int step = 0;
    int nextWaitSec = 0;
    bool announced = false;
    bool clearedForPause = false;
    ULONGLONG lastTry = 0, lastSwitch = 0, lastCfgCheck = 0;

    while (!g_stop) {
        if (opt.tray) pumpMessages();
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
                if (!opt.tray) printf("[INFO] Config reloaded.\n");
            }
        }

        if (g_paused) {
            if (!clearedForPause && ipc.isReady()) {
                ipc.setActivity("null");
                clearedForPause = true;
            }
            Sleep(150);
            continue;
        }
        if (clearedForPause) {
            clearedForPause = false;
            g_forceNext = true;
        }

        if (ipc.state() == DiscordIpc::State::Disconnected && (lastTry == 0 || now - lastTry >= 5000)) {
            lastTry = now;
            announced = false;
            if (!ipc.connect() && !opt.tray) {
                printf("[WARN] %s - retrying in 5s...\n", ipc.lastError().c_str());
            }
        }

        ipc.poll();

        if (ipc.isReady()) {
            if (!announced) {
                announced = true;
                if (!opt.tray) printf("[OK] Connected to Discord.\n");
                nextWaitSec = 0;
            }
            const bool due = g_forceNext.exchange(false) || lastSwitch == 0 ||
                             (now - lastSwitch) >= static_cast<ULONGLONG>(nextWaitSec) * 1000ull;
            if (due) {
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
                g.hour = sim.minutesOfDay / 60;
                g.minute = sim.minutesOfDay % 60;
                g.x = kZones[zIdx].x;
                g.y = kZones[zIdx].y;

                ipc.setActivity(prp::activityJson(g, cfg, startEpoch));

                lastSwitch = now;
                nextWaitSec = opt.fixedInterval > 0 ? opt.fixedInterval
                                                    : randomBetween(cfg.simIntervalMinSec, cfg.simIntervalMaxSec);
                step++;

                if (!opt.tray) {
                    const std::string zone = prp::zoneName(g.x, g.y, cfg.offshore);
                    printf("[%02d] %02d:%02d | %s | %s | %s | %d star(s) | %.0f km/h | next in %ds\n",
                           step, g.hour, g.minute,
                           sim.character == prp::kLucia ? cfg.lucia.c_str() : cfg.jason.c_str(),
                           zone.c_str(),
                           cfg.tiers[sim.profile].c_str(),
                           sim.wanted,
                           sim.speedKmh,
                           nextWaitSec);
                    fflush(stdout);
                }

                if (opt.once) {
                    Sleep(1500);
                    break;
                }
            }
        }

        Sleep(150);
    }

    if (!opt.tray) printf("\n[INFO] Clearing Discord status...\n");
    ipc.setActivity("null");
    Sleep(300);
    ipc.close();
    if (opt.tray) removeTrayIcon();
    return 0;
}
