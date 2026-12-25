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

    // 64-bit MM3-64 hash parity with VISE (banshee = 0x4892BE1F9E76DE37, cheetah2 = 0xA7F6AF9F0637077C)
    check(prp::mm3_64("banshee") == 0x4892BE1F9E76DE37ULL, "mm3_64('banshee') matches GTA VI 1.0.2.1");
    check(prp::mm3_64("CHEETAH2") == 0xA7F6AF9F0637077CULL, "mm3_64 case-insensitive matches GTA VI 1.0.2.1");
    check(prp::mm3_64("airgator") == 0x10880FEC5B245C35ULL, "mm3_64('airgator') matches GTA VI 1.0.2.1");

    // Vehicle registry built-in + VehicleForge addons.tsv parsing
    prp::VehicleRegistry vreg;
    const auto* stockBanshee = vreg.findByHash64(0x4892BE1F9E76DE37ULL);
    check(stockBanshee != nullptr && stockBanshee->displayName == "Bravado Banshee", "built-in banshee lookup");
    const size_t addonCount = vreg.parseAddonsTsv(
        "id\tname\tmaker\tcategory\thash\n"
        "fz_gtr_r34\tNissan Skyline GT-R R34\tNissan\tSports\t\n"
        "fz_vcpd_chgr\tVCPD Charger Pursuit\tBravado\tEmergency\t0x1122334455667788\n");
    check(addonCount == 2 && vreg.addonCount() == 2, "parsed 2 VehicleForge addons.tsv entries");
    const auto* r34 = vreg.findByHash64(prp::mm3_64("fz_gtr_r34"));
    check(r34 != nullptr && r34->displayName == "Nissan Skyline GT-R R34" && r34->isAddon, "addon lookup by computed mm3_64");
    const auto* chgr = vreg.findByHash64(0x1122334455667788ULL);
    check(chgr != nullptr && chgr->displayName == "VCPD Charger Pursuit", "addon lookup by explicit hex hash");

    // Runtime & Multiplayer client auto-detection
    check(!prp::detectRuntimeFromModules({}).isMultiplayer, "empty modules -> Story Mode");
    check(prp::detectRuntimeFromModules({"vise_core.dll"}).id == "vise", "vise_core.dll -> VISE");
    auto rtVimp = prp::detectRuntimeFromModules({"vise_core.dll", "vimp_client.dll"});
    check(rtVimp.isMultiplayer && rtVimp.label == "VI:MP", "vimp_client.dll -> VI:MP");
    auto rtFaster = prp::detectRuntimeFromModules({"FasterMP.dll"});
    check(rtFaster.isMultiplayer && rtFaster.label == "FasterMP", "FasterMP.dll -> FasterMP");
    auto rtVodka = prp::detectRuntimeFromModules({"vodka_core.dll"});
    check(rtVodka.isMultiplayer && rtVodka.label == "VODKA", "vodka_core.dll -> VODKA");
    auto rtSixm = prp::detectRuntimeFromModules({"sixm_client.dll"});
    check(rtSixm.isMultiplayer && rtSixm.label == "SixM", "sixm_client.dll -> SixM");

    // VISE bridge JSON parsing
    auto br = prp::parseViseBridgeJson(
        "{\"mission_active\":true,\"mission_title\":\"Vice Keys Heist\",\"mission_chapter\":2,"
        "\"vehicle_name\":\"Nissan Skyline GT-R R34\",\"updated_at\":1750000000}");
    check(br.valid && br.missionActive && br.missionTitle == "Vice Keys Heist" && br.missionChapter == 2,
          "VISE bridge mission JSON parsed");
    check(br.vehicleName == "Nissan Skyline GT-R R34" && br.updatedAt == 1750000000, "VISE bridge vehicle JSON parsed");

    // New placeholders: {vehicle}, {mission}, {mode}, {region} in PT-BR preset
    auto ptPreset = prp::configFrom(prp::parseIni(
        "[general]\nlanguage = pt-BR\n"
        "[text]\ndetails = {mode} · {region}\nstate = {mission} · {vehicle}\n"));
    prp::Snapshot mpSnap;
    mpSnap.loading = false;
    mpSnap.character = prp::kJason;
    mpSnap.x = -1146.3f;
    mpSnap.y = 77.1f;
    mpSnap.inVehicle = true;
    mpSnap.vehicle = "Bravado Banshee";
    mpSnap.missionActive = true;
    mpSnap.missionTitle = "Vice Keys Heist";
    mpSnap.mode = "VI:MP";
    mpSnap.isMultiplayer = true;
    const std::string mpJson = prp::activityJson(mpSnap, ptPreset, 1700000000);
    check(mpJson.find("VI:MP · ") != std::string::npos, "{mode} placeholder rendered");
    check(mpJson.find("Missão: Vice Keys Heist · Dirigindo Bravado Banshee") != std::string::npos,
          "{mission} and {vehicle} placeholders rendered in PT-BR");

    // Clean separators when on foot & no mission active
    mpSnap.inVehicle = false;
    mpSnap.missionActive = false;
    ptPreset.state = "{mission} · {vehicle} · {wanted}";
    const std::string footJson = prp::activityJson(mpSnap, ptPreset, 1700000000);
    check(footJson.find("\"state\":\"Sem estrelas\"") != std::string::npos,
          "empty {mission} and {vehicle} leave no dangling separators");

    printf("all tests passed\n");
    return 0;
}
