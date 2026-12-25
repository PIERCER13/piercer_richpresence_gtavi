// Unit tests for piercer_richpresence_gtavi (no game or Discord required).
#include <cstdio>
#include <cstdlib>
#include <string>

#include "presence.h"

static void check(bool cond, const char* msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        exit(1);
    }
}

int main() {
    auto ini = prp::parseIni("\xEF\xBB\xBF[discord]\r\nclient_id = \"1234567890123456789\"\r\n[show]\r\nzone = 0\r\n");
    auto cfg = prp::configFrom(ini);
    check(cfg.clientId == "1234567890123456789", "client_id strips BOM and quotes");
    check(prp::isValidClientId(cfg.clientId), "valid client_id accepted");
    check(!prp::isValidClientId("abc"), "invalid client_id rejected");
    check(!cfg.showZone, "show.zone = 0 disables zone");

    auto def = prp::configFrom(prp::parseIni(prp::defaultIniContent("1234567890123456789")));
    check(def.logoText == "Grand Theft Auto VI", "default logo_text is clean game title");
    check(def.wantedNone == "Not wanted", "default wanted_none");
    check(def.tiers[0] == "Professional", "default tier_0");
    check(def.tiers[5] == "Irredeemable", "default tier_5");
    check(def.readProfile, "readProfile defaults to true");

    check(prp::tierOfValue(def, 4) == 0, "4 -> Professional");
    check(prp::tierOfValue(def, 3) == 1, "3 -> Hardened");
    check(prp::tierOfValue(def, 2) == 2, "2 -> Violent");
    check(prp::tierOfValue(def, 1) == 3, "1 -> Sadistic");
    check(prp::tierOfValue(def, 7) == 4, "7 -> Psycho");
    check(prp::tierOfValue(def, 0) == 4, "0 -> Psycho");
    check(prp::tierOfValue(def, 5) == 5, "5 -> Irredeemable");
    check(prp::tierOfValue(def, 6) == -1, "6 -> unmapped");

    prp::Snapshot g;
    g.loading = false;
    g.character = prp::kLucia;
    g.wanted = 3;
    g.x = -1146.3f;
    g.y = 77.1f;
    g.profile = 2;
    g.speedKmh = 92.f;

    std::string json = prp::activityJson(g, def, 1700000000);
    check(json.find("Lucia · ") != std::string::npos, "character and separator included");
    check(json.find("Violent · Wanted ★★★☆☆") != std::string::npos, "profile and wanted stars included");
    check(json.find("violent.png") != std::string::npos, "profile icon included");
    check(json.find("\"large_text\":\"Grand Theft Auto VI\"") != std::string::npos, "hover text included");

    def.showZone = false;
    def.showWanted = false;
    json = prp::activityJson(g, def, 1700000000);
    check(json.find("\"details\":\"Lucia\"") != std::string::npos, "no dangling separator in details");
    check(json.find("\"state\":\"Violent\"") != std::string::npos, "no dangling separator in state");

    def.details = "{character} · {status}";
    def.showZone = true;
    g.wanted = 0;
    g.speedKmh = 110.f;
    json = prp::activityJson(g, def, 1700000000);
    check(json.find("110 km/h") != std::string::npos, "speed status formatted");

    def.button1.label = "Discord";
    def.button1.url = "https://discord.gg/framezerodevelopment";
    def.button2.label = "Invalid";
    def.button2.url = "ftp://blocked";
    json = prp::activityJson(g, def, 1700000000);
    check(json.find("\"buttons\":[{\"label\":\"Discord\",\"url\":\"https://discord.gg/framezerodevelopment\"}]") !=
              std::string::npos,
          "only valid http/https button included");

    auto emptyIdCfg = prp::configFrom(prp::parseIni("[discord]\nclient_id =\n"));
    check(emptyIdCfg.clientId == prp::kDefaultClientId, "empty client_id falls back to built-in default");
    check(emptyIdCfg.button1.label == "Discord" && emptyIdCfg.button2.label == "Site",
          "default buttons include Discord and Site");

    def.details = "{character} · {zone} · {time}";
    g.hour = 22;
    g.minute = 40;
    json = prp::activityJson(g, def, 1700000000);
    check(json.find("22:40") != std::string::npos, "in-game clock formatted as HH:MM");

    def.showTime = false;
    json = prp::activityJson(g, def, 1700000000);
    check(json.find("22:40") == std::string::npos, "show.time = 0 hides clock");

    def.clearOnLoading = true;
    g.loading = true;
    check(prp::activityJson(g, def, 1700000000) == "null", "clear_on_loading returns null");

    // Clickable URLs (large_url, small_url, details_url, state_url)
    auto clickable = prp::configFrom(prp::parseIni("[general]\nlanguage = en\n"));
    g.loading = false;
    g.wanted = 2;
    g.profile = 1;
    json = prp::activityJson(g, clickable, 1700000000);
    check(json.find("\"large_url\":\"https://discord.gg/framezerodevelopment\"") != std::string::npos,
          "large_url included");
    check(json.find("\"small_url\":\"https://discord.gg/framezerodevelopment\"") != std::string::npos,
          "small_url included");
    check(json.find("\"details_url\":\"https://discord.gg/framezerodevelopment\"") != std::string::npos,
          "details_url included");
    check(json.find("\"state_url\":\"https://discord.gg/framezerodevelopment\"") != std::string::npos,
          "state_url included");

    // Multi-language defaults + explicit override
    auto pt = prp::configFrom(prp::parseIni("[general]\nlanguage = pt-BR\n"));
    check(pt.wantedNone == "Sem estrelas" && pt.tiers[0] == "Profissional", "pt-BR language defaults");
    auto es = prp::configFrom(prp::parseIni("[general]\nlanguage = es\n"));
    check(es.wantedNone == "Sin estrellas" && es.tiers[0] == "Profesional", "es language defaults");
    auto fr = prp::configFrom(prp::parseIni("[general]\nlanguage = fr\n"));
    check(fr.wantedNone == "Non recherché" && fr.tiers[0] == "Professionnel", "fr language defaults");
    auto de = prp::configFrom(prp::parseIni("[general]\nlanguage = de\n"));
    check(de.wantedNone == "Nicht gesucht" && de.tiers[0] == "Profi", "de language defaults");
    auto ru = prp::configFrom(prp::parseIni("[general]\nlanguage = ru\n"));
    check(ru.tiers[0] == "Профессионал", "ru language defaults");
    auto ov = prp::configFrom(prp::parseIni("[general]\nlanguage = es\n[text]\nwanted_none = Custom\n"));
    check(ov.wantedNone == "Custom" && ov.tiers[0] == "Profesional", "explicit override beats language default");

    printf("all tests passed\n");
    return 0;
}
