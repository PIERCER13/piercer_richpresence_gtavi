// piercer_richpresence_gtavi - GTA VI 64-bit MM3-64 Vehicle Hash DB & VehicleForge addons.tsv loader.
// Pure C++17 logic with zero game dependencies so tests/presence_test.cpp can verify it standalone.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

namespace prp {

// Exact GTA VI 1.0.2.1 64-bit model hash: case-insensitive ASCII MurmurHash3_x64_128 (seed 0, low 64 bits).
// Matches VISE `vise.mm3_64(name)` and `ViseHelpers.model_hash64(name)`.
inline uint64_t rotl64(uint64_t x, int8_t r) { return (x << r) | (x >> (64 - r)); }

inline uint64_t fmix64(uint64_t k) {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdULL;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ULL;
    k ^= k >> 33;
    return k;
}

inline uint64_t mm3_64(const std::string& raw) {
    constexpr uint64_t c1 = 0x87c37b91114253d5ULL;
    constexpr uint64_t c2 = 0x4cf5ad432745937fULL;

    std::string lower;
    lower.reserve(raw.size());
    for (unsigned char ch : raw) {
        if (ch >= 'A' && ch <= 'Z')
            lower.push_back(static_cast<char>(ch - 'A' + 'a'));
        else if (ch == '\\')
            lower.push_back('/');
        else
            lower.push_back(static_cast<char>(ch));
    }

    const uint8_t* data = reinterpret_cast<const uint8_t*>(lower.data());
    const size_t len = lower.size();
    const size_t nblocks = len / 16;

    uint64_t h1 = 0;
    uint64_t h2 = 0;

    auto read64 = [](const uint8_t* p) -> uint64_t {
        return static_cast<uint64_t>(p[0]) | (static_cast<uint64_t>(p[1]) << 8) |
               (static_cast<uint64_t>(p[2]) << 16) | (static_cast<uint64_t>(p[3]) << 24) |
               (static_cast<uint64_t>(p[4]) << 32) | (static_cast<uint64_t>(p[5]) << 40) |
               (static_cast<uint64_t>(p[6]) << 48) | (static_cast<uint64_t>(p[7]) << 56);
    };

    for (size_t i = 0; i < nblocks; ++i) {
        uint64_t k1 = read64(data + i * 16);
        uint64_t k2 = read64(data + i * 16 + 8);

        k1 *= c1;
        k1 = rotl64(k1, 31);
        k1 *= c2;
        h1 ^= k1;
        h1 = rotl64(h1, 27);
        h1 += h2;
        h1 = h1 * 5 + 0x52dce729ULL;

        k2 *= c2;
        k2 = rotl64(k2, 33);
        k2 *= c1;
        h2 ^= k2;
        h2 = rotl64(h2, 31);
        h2 += h1;
        h2 = h2 * 5 + 0x38495ab5ULL;
    }

    const uint8_t* tail = data + nblocks * 16;
    uint64_t k1 = 0;
    uint64_t k2 = 0;
    switch (len & 15) {
    case 15: k2 ^= static_cast<uint64_t>(tail[14]) << 48; [[fallthrough]];
    case 14: k2 ^= static_cast<uint64_t>(tail[13]) << 40; [[fallthrough]];
    case 13: k2 ^= static_cast<uint64_t>(tail[12]) << 32; [[fallthrough]];
    case 12: k2 ^= static_cast<uint64_t>(tail[11]) << 24; [[fallthrough]];
    case 11: k2 ^= static_cast<uint64_t>(tail[10]) << 16; [[fallthrough]];
    case 10: k2 ^= static_cast<uint64_t>(tail[9]) << 8; [[fallthrough]];
    case 9:
        k2 ^= static_cast<uint64_t>(tail[8]);
        k2 *= c2;
        k2 = rotl64(k2, 33);
        k2 *= c1;
        h2 ^= k2;
        [[fallthrough]];
    case 8: k1 ^= static_cast<uint64_t>(tail[7]) << 56; [[fallthrough]];
    case 7: k1 ^= static_cast<uint64_t>(tail[6]) << 48; [[fallthrough]];
    case 6: k1 ^= static_cast<uint64_t>(tail[5]) << 40; [[fallthrough]];
    case 5: k1 ^= static_cast<uint64_t>(tail[4]) << 32; [[fallthrough]];
    case 4: k1 ^= static_cast<uint64_t>(tail[3]) << 24; [[fallthrough]];
    case 3: k1 ^= static_cast<uint64_t>(tail[2]) << 16; [[fallthrough]];
    case 2: k1 ^= static_cast<uint64_t>(tail[1]) << 8; [[fallthrough]];
    case 1:
        k1 ^= static_cast<uint64_t>(tail[0]);
        k1 *= c1;
        k1 = rotl64(k1, 31);
        k1 *= c2;
        h1 ^= k1;
        break;
    default: break;
    }

    h1 ^= static_cast<uint64_t>(len);
    h2 ^= static_cast<uint64_t>(len);
    h1 += h2;
    h2 += h1;
    h1 = fmix64(h1);
    h2 = fmix64(h2);
    h1 += h2;
    return h1;
}

inline uint32_t joaat32(const std::string& raw) {
    uint32_t hash = 0;
    for (unsigned char ch : raw) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<unsigned char>(ch - 'A' + 'a');
        hash += ch;
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

struct VehicleInfo {
    std::string model;
    std::string displayName;
    std::string maker;
    std::string category;
    bool isAddon = false;
};

class VehicleRegistry {
public:
    VehicleRegistry() { loadBuiltinCatalog(); }

    void clearAddons() {
        addonsByHash64_.clear();
        addonsByHash32_.clear();
    }

    // Parses VehicleForge / VehicleSDKStudio addons.tsv content:
    // Accepts either headered or headerless TSV rows:
    //   id \t name \t maker \t category [\t hash]
    size_t parseAddonsTsv(const std::string& tsvContent) {
        size_t added = 0;
        size_t pos = 0;
        while (pos < tsvContent.size()) {
            size_t end = tsvContent.find('\n', pos);
            if (end == std::string::npos) end = tsvContent.size();
            std::string line = tsvContent.substr(pos, end - pos);
            pos = end + 1;

            while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
            if (line.empty() || line[0] == '#') continue;

            std::vector<std::string> cols;
            size_t start = 0;
            while (start <= line.size()) {
                size_t tab = line.find('\t', start);
                if (tab == std::string::npos) {
                    cols.push_back(line.substr(start));
                    break;
                }
                cols.push_back(line.substr(start, tab - start));
                start = tab + 1;
            }
            if (cols.empty() || cols[0].empty()) continue;

            std::string idLower = cols[0];
            for (char& ch : idLower)
                if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
            if (idLower == "id" || idLower == "model" || idLower == "model_id") continue;

            VehicleInfo info;
            info.model = cols[0];
            info.displayName = (cols.size() >= 2 && !cols[1].empty()) ? cols[1] : cols[0];
            info.maker = (cols.size() >= 3) ? cols[2] : "";
            info.category = (cols.size() >= 4) ? cols[3] : "";
            info.isAddon = true;

            uint64_t h64 = mm3_64(info.model);
            if (cols.size() >= 5 && !cols[4].empty()) {
                const char* s = cols[4].c_str();
                if (cols[4].rfind("0x", 0) == 0 || cols[4].rfind("0X", 0) == 0) s += 2;
                char* endPtr = nullptr;
                unsigned long long parsed = std::strtoull(s, &endPtr, 16);
                if (endPtr && *endPtr == '\0' && parsed != 0) h64 = static_cast<uint64_t>(parsed);
            }
            addonsByHash64_[h64] = info;
            addonsByHash32_[static_cast<uint32_t>(h64 & 0xFFFFFFFFu)] = info;
            addonsByHash32_[joaat32(info.model)] = info;
            ++added;
        }
        return added;
    }

    // Lookup prefers VehicleForge addons first, then built-in GTA VI catalog.
    const VehicleInfo* findByHash64(uint64_t hash64) const {
        if (hash64 == 0) return nullptr;
        if (auto it = addonsByHash64_.find(hash64); it != addonsByHash64_.end()) return &it->second;
        if (auto it = builtinByHash64_.find(hash64); it != builtinByHash64_.end()) return &it->second;
        return findByHash32(static_cast<uint32_t>(hash64 & 0xFFFFFFFFu));
    }

    const VehicleInfo* findByHash32(uint32_t hash32) const {
        if (hash32 == 0) return nullptr;
        if (auto it = addonsByHash32_.find(hash32); it != addonsByHash32_.end()) return &it->second;
        if (auto it = builtinByHash32_.find(hash32); it != builtinByHash32_.end()) return &it->second;
        return nullptr;
    }

    size_t addonCount() const { return addonsByHash64_.size(); }

private:
    void addBuiltin(const char* model, const char* display, const char* maker, const char* cat) {
        VehicleInfo info{model, display, maker, cat, false};
        const uint64_t h64 = mm3_64(info.model);
        builtinByHash64_[h64] = info;
        builtinByHash32_[static_cast<uint32_t>(h64 & 0xFFFFFFFFu)] = info;
        builtinByHash32_[joaat32(info.model)] = info;
    }

    void loadBuiltinCatalog() {
        // Curated GTA VI 1.0.2.1 & Leonida vehicle catalog (exact MM3-64 + JOAAT32 lookup)
        struct Row {
            const char* model;
            const char* name;
            const char* maker;
            const char* cat;
        };
        static constexpr Row kStock[] = {
            // Super / Sports / Classic
            {"banshee", "Bravado Banshee", "Bravado", "Sports"},
            {"banshee2", "Bravado Banshee 900R", "Bravado", "Super"},
            {"cheetah", "Grotti Cheetah", "Grotti", "Super"},
            {"cheetah2", "Grotti Cheetah Classic", "Grotti", "Sports Classics"},
            {"carbonizzare", "Grotti Carbonizzare", "Grotti", "Sports"},
            {"turismo2", "Grotti Turismo Classic", "Grotti", "Sports Classics"},
            {"turismor", "Grotti Turismo R", "Grotti", "Super"},
            {"furia", "Grotti Furia", "Grotti", "Super"},
            {"infernus", "Pegassi Infernus", "Pegassi", "Super"},
            {"infernus2", "Pegassi Infernus Classic", "Pegassi", "Sports Classics"},
            {"zentorno", "Pegassi Zentorno", "Pegassi", "Super"},
            {"torero", "Pegassi Torero", "Pegassi", "Sports Classics"},
            {"comet2", "Pfister Comet", "Pfister", "Sports"},
            {"comet6", "Pfister Comet S2", "Pfister", "Sports"},
            {"coquette", "Invetero Coquette", "Invetero", "Sports"},
            {"coquette4", "Invetero Coquette D10", "Invetero", "Sports"},
            {"elegy", "Annis Elegy Retro", "Annis", "Sports"},
            {"elegy2", "Annis Elegy RH8", "Annis", "Sports"},
            {"sultan", "Karin Sultan", "Karin", "Sports"},
            {"sultanrs", "Karin Sultan RS", "Karin", "Super"},
            {"jester", "Dinka Jester", "Dinka", "Sports"},
            {"futo", "Karin Futo", "Karin", "Sports"},
            {"penumbra", "Maibatsu Penumbra", "Maibatsu", "Sports"},
            {"feltzer2", "Benefactor Feltzer", "Benefactor", "Sports"},
            {"schwarzer", "Benefactor Schwartzer", "Benefactor", "Sports"},
            {"ninef", "Obey 9F", "Obey", "Sports"},
            {"rapidgt", "Dewbauchee Rapid GT", "Dewbauchee", "Sports"},
            {"massacro", "Dewbauchee Massacro", "Dewbauchee", "Sports"},
            // Muscle / Lowriders / Leonida Classics
            {"dominator", "Vapid Dominator", "Vapid", "Muscle"},
            {"dominator3", "Vapid Dominator GTX", "Vapid", "Muscle"},
            {"gauntlet", "Bravado Gauntlet", "Bravado", "Muscle"},
            {"gauntlet4", "Bravado Gauntlet Hellfire", "Bravado", "Muscle"},
            {"buffalo", "Bravado Buffalo", "Bravado", "Sports"},
            {"buffalo4", "Bravado Buffalo STX", "Bravado", "Muscle"},
            {"ruiner", "Imponte Ruiner", "Imponte", "Muscle"},
            {"phoenix", "Imponte Phoenix", "Imponte", "Muscle"},
            {"dukes", "Imponte Dukes", "Imponte", "Muscle"},
            {"sabregt", "Declasse Sabre Turbo", "Declasse", "Muscle"},
            {"tulip", "Declasse Tulip", "Declasse", "Muscle"},
            {"vigero", "Declasse Vigero", "Declasse", "Muscle"},
            {"buccaneer", "Albany Buccaneer", "Albany", "Muscle"},
            {"tornado", "Declasse Tornado", "Declasse", "Sports Classics"},
            {"voodoo", "Declasse Voodoo", "Declasse", "Muscle"},
            {"manana", "Albany Manana", "Albany", "Sports Classics"},
            {"peyote", "Vapid Peyote", "Vapid", "Sports Classics"},
            {"picador", "Cheval Picador", "Cheval", "Muscle"},
            {"oceanic", "Vapid Oceanic", "Vapid", "Classic"},
            // Trucks / Off-Road / SUVs
            {"sandking", "Vapid Sandking XL", "Vapid", "Off-Road"},
            {"sandking_4dr", "Vapid Sandking 4-Door", "Vapid", "Off-Road"},
            {"caracara2", "Vapid Caracara 4x4", "Vapid", "Off-Road"},
            {"yosemite", "Declasse Yosemite", "Declasse", "Muscle"},
            {"rancherxl", "Declasse Rancher XL", "Declasse", "Off-Road"},
            {"kamacho", "Canis Kamacho", "Canis", "Off-Road"},
            {"mesa", "Canis Mesa", "Canis", "Off-Road"},
            {"seminole", "Canis Seminole", "Canis", "SUV"},
            {"patriot", "Mammoth Patriot", "Mammoth", "SUV"},
            {"cavalcade", "Albany Cavalcade", "Albany", "SUV"},
            {"granger", "Declasse Granger", "Declasse", "SUV"},
            {"baller", "Gallivanter Baller", "Gallivanter", "SUV"},
            {"dubsta", "Benefactor Dubsta", "Benefactor", "SUV"},
            {"trailergooseneck", "Gooseneck Trailer", "Utility", "Utility"},
            // Motorcycles & Bikes
            {"akane", "Shitzu Akane", "Shitzu", "Motorcycles"},
            {"bati", "Pegassi Bati 801", "Pegassi", "Motorcycles"},
            {"pcj", "Shitzu PCJ 600", "Shitzu", "Motorcycles"},
            {"hakuchou", "Shitzu Hakuchou", "Shitzu", "Motorcycles"},
            {"sanchez", "Maibatsu Sanchez", "Maibatsu", "Motorcycles"},
            {"faggio", "Pegassi Faggio", "Pegassi", "Motorcycles"},
            {"bmx", "BMX", "Cycle", "Cycles"},
            // Boats & Leonida Grassrivers Airboats
            {"airgator", "Airgator Airboat", "Leonida", "Boats"},
            {"seashark", "Speedophile Seashark", "Speedophile", "Boats"},
            {"dinghy", "Nagasaki Dinghy", "Nagasaki", "Boats"},
            {"speeder", "Pegassi Speeder", "Pegassi", "Boats"},
            {"squalo", "Shitzu Squalo", "Shitzu", "Boats"},
            {"tropic", "Shitzu Tropic", "Shitzu", "Boats"},
            {"suntrap", "Shitzu Suntrap", "Shitzu", "Boats"},
            {"marquis", "Dinka Marquis", "Dinka", "Boats"},
            {"jetmax", "Shitzu Jetmax", "Shitzu", "Boats"},
            // Aviation & Military
            {"hydra", "Mammoth Hydra", "Mammoth", "Planes"},
            {"buzzard", "Nagasaki Buzzard", "Nagasaki", "Helicopters"},
            {"maverick", "Buckingham Maverick", "Buckingham", "Helicopters"},
            {"frogger", "Maibatsu Frogger", "Maibatsu", "Helicopters"},
            {"sparrow", "Sea Sparrow", "Buckingham", "Helicopters"},
            {"dodo", "Mammoth Dodo", "Mammoth", "Planes"},
            {"velum", "JoBuilt Velum", "JoBuilt", "Planes"},
            {"mallard", "Western Mallard", "Western", "Planes"},
            {"luxor", "Buckingham Luxor", "Buckingham", "Planes"},
            {"rhino", "Rhino Tank", "Military", "Military"},
            // Emergency & Service
            {"police", "VCPD Cruiser", "VCPD", "Emergency"},
            {"police2", "VCPD Interceptor", "VCPD", "Emergency"},
            {"police3", "VCPD Patrol", "VCPD", "Emergency"},
            {"sheriff", "Leonida County Sheriff", "LCSD", "Emergency"},
            {"fbi", "FIB Unmarked", "FIB", "Emergency"},
            {"ambulance", "Leonida EMS Ambulance", "EMS", "Emergency"},
            {"firetruk", "Vice City Fire Truck", "VCFD", "Emergency"},
            {"taxi", "Vice City Cab", "Vapid", "Service"},
            {"bus", "Metro Bus", "Brute", "Service"},
            {"trash", "Trashmaster", "JoBuilt", "Service"},
        };
        for (const auto& r : kStock) addBuiltin(r.model, r.name, r.maker, r.cat);
    }

    std::unordered_map<uint64_t, VehicleInfo> builtinByHash64_;
    std::unordered_map<uint32_t, VehicleInfo> builtinByHash32_;
    std::unordered_map<uint64_t, VehicleInfo> addonsByHash64_;
    std::unordered_map<uint32_t, VehicleInfo> addonsByHash32_;
};

}  // namespace prp
