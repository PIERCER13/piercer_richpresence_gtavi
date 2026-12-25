// Standalone Discord Rich Presence preview tool (no game required).
// Usage: rpc_test.exe [path\to\piercer_richpresence_gtavi.ini] [seconds=20] [tier=random(0-5)]
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>

#include "discord_ipc.h"
#include "presence.h"

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);

    const char* path = argc > 1 ? argv[1] : "piercer_richpresence_gtavi.ini";
    const int seconds = argc > 2 && atoi(argv[2]) > 0 ? atoi(argv[2]) : 20;
    const int forcedTier = argc > 3 ? atoi(argv[3]) : -1;

    std::string text;
    if (FILE* f = fopen(path, "rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
        fclose(f);
    } else {
        printf("[ERROR] Could not open: %s\n", path);
        return 2;
    }

    prp::Config cfg = prp::configFrom(prp::parseIni(text));
    if (!prp::isValidClientId(cfg.clientId)) {
        printf("[ERROR] Missing or invalid client_id under [discord] in: %s\n", path);
        return 2;
    }

    DiscordIpc ipc(cfg.clientId);
    if (!ipc.connect()) {
        printf("[ERROR] Could not reach Discord: %s\n", ipc.lastError().c_str());
        return 1;
    }
    for (int i = 0; i < 50 && !ipc.isReady(); i++) {
        if (!ipc.poll()) break;
        Sleep(100);
    }
    if (!ipc.isReady()) {
        printf("[ERROR] Discord refused connection: %s\n", ipc.lastError().c_str());
        return 1;
    }

    prp::Snapshot g;
    g.loading = false;
    g.character = prp::kLucia;
    g.wanted = 3;
    g.speedKmh = 88.f;
    g.x = -1146.3f;
    g.y = 77.1f;
    srand(static_cast<unsigned>(time(nullptr)));
    g.profile = (forcedTier >= 0 && forcedTier < prp::kTiers) ? forcedTier : (rand() % prp::kTiers);

    printf("[OK] Connected. Previewing (%s) for %ds...\n", cfg.tiers[g.profile].c_str(), seconds);
    const std::string activity = prp::activityJson(g, cfg, static_cast<long long>(time(nullptr)));
    printf("[INFO] Payload: %s\n", activity.c_str());
    ipc.setActivity(activity);

    for (int i = 0; i < seconds * 10; i++) {
        ipc.poll();
        if (!ipc.lastError().empty() && ipc.lastError().find("ERROR") != std::string::npos) {
            printf("[ERROR] Discord returned: %s\n", ipc.lastError().c_str());
            return 1;
        }
        Sleep(100);
    }
    printf("[OK] Test completed.\n");
    return 0;
}
