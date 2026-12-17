#include "Profiles.h"
#include <iostream>
#include <cstdlib>
void check(bool ok, const char* what) { if (!ok) { std::cerr << what << '\n'; std::exit(1); } }
int main() {
    using namespace lowSpec;
    Preferences defaults;
    check(defaults.profile == automaticProfile, "automatic is the default profile mode");
    check(profileComboIndex(automaticProfile) == 0, "automatic combo position");
    check(profileSettingFromComboIndex(0) == automaticProfile, "automatic combo mapping");
    for (int i = 0; i < automaticProfile; ++i) {
        check(profileComboIndex(i) == i + 1, "manual combo position");
        check(profileSettingFromComboIndex(i + 1) == i, "manual combo mapping");
        check(resolveProfileSelection(i, 3) == i, "manual profile does not change");
    }
    for (int suggested = 0; suggested < automaticProfile; ++suggested)
        check(resolveProfileSelection(automaticProfile, suggested) == suggested,
              "automatic resolves to the hardware recommendation");
    check(resolveProfileSelection(automaticProfile, 99) == 1,
          "invalid recommendation uses safe fallback");
    std::stringstream automaticSaved;
    writePreferences(automaticSaved, defaults);
    check(readPreferences(automaticSaved).profile == automaticProfile,
          "automatic preference persists");

    constexpr std::array<const char*, 4> expectedNames{{
        "Equilibrado", "Ligero", "Muy ligero", "Ultra ligero"
    }};
    constexpr std::array<int, 4> expectedWidths{{960, 640, 640, 480}};
    constexpr std::array<int, 4> expectedHeights{{540, 360, 360, 272}};
    constexpr std::array<int, 4> expectedDistances{{64, 48, 32, 32}};
    constexpr std::array<bool, 4> expectedDetail{{true, false, false, false}};
    constexpr std::array<bool, 4> expectedAnimation{{true, true, false, false}};
    constexpr std::array<int, 4> expectedParticles{{1, 2, 2, 2}};
    for (int i = 0; i < static_cast<int>(profiles.size()); ++i) {
        const auto& p = profiles[static_cast<std::size_t>(i)];
        check(std::string(p.name) == expectedNames[static_cast<std::size_t>(i)], "generic profile name");
        check(p.width == expectedWidths[static_cast<std::size_t>(i)] &&
              p.height == expectedHeights[static_cast<std::size_t>(i)] &&
              p.distance == expectedDistances[static_cast<std::size_t>(i)] &&
              p.detail == expectedDetail[static_cast<std::size_t>(i)] &&
              p.animation == expectedAnimation[static_cast<std::size_t>(i)] &&
              p.particles == expectedParticles[static_cast<std::size_t>(i)],
              "profile settings unchanged");
        for (int j = 0; j < i; ++j)
            check(std::string(p.name) != profiles[static_cast<std::size_t>(j)].name, "unique profile names");
    }
    std::string old="\xef\xbb\xbf" "renderBackend:opengl\r\nlastServer:localhost:25565\r\nkey_key.forward:17\nplayerName:Franco\nofRenderDistanceFine:256\nviewDistance:0\nrenderBackend:software\n";
    for (auto& p : profiles) {
        auto changes=profileOptions(p); auto merged=mergeOptions(old,changes);
        check(merged.find("lastServer:localhost:25565\n")!=std::string::npos,"server preserved");
        check(merged.find("playerName:Franco\n")!=std::string::npos,"name preserved");
        check(merged.find("key_key.forward:17\n")!=std::string::npos,"controls preserved");
        check(merged.find("renderBackend:opengl")==std::string::npos && merged.find("renderBackend:software")==std::string::npos,"stale renderer removed");
        check(merged.find("renderBackend:d3d9\n")!=std::string::npos,"d3d9 forced");
        check(merged.find("viewDistance:")<merged.find("ofRenderDistanceFine:"),"distance ordering");
        check(mergeOptions(merged,changes)==merged,"idempotent merge");
        check(p.distance>=32 && p.distance<=64,"legacy grid bounds");
    }
    check(profileOptions(profiles.back()).at("ofAnimatedWater")=="2","water animation off");
    check(profileOptions(profiles.back()).at("ofAaLevel")=="0","AA off");
    check(mergeOptions("",profileOptions(profiles[0])).find("renderBackend:d3d9")!=std::string::npos,"fresh installation");
    for (int i=0;i<4;++i) for(int mask=0;mask<16;++mask) {
        Preferences p{i,bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
        std::stringstream data; writePreferences(data,p); auto q=readPreferences(data);
        check(p.profile==q.profile && p.nativeGui==q.nativeGui && p.greedy==q.greedy &&
            p.capture==q.capture && p.performance==q.performance,"preferences roundtrip");
        check(profileOptions(profiles[i],q.performance).at("fpsLimit")== (p.performance?"0":"2"),"FPS mode");
    }
    for(const char* value : {"3", "3 1 0", "3 1 0 2 1"}) {
        std::istringstream data(value); auto p=readPreferences(data);
        check(p.profile==3 && !p.nativeGui && !p.greedy && !p.capture && !p.performance,"legacy or malformed preferences");
    }
    std::istringstream bad("99 1 1 1 1"); check(readPreferences(bad).profile==automaticProfile,"invalid profile falls back to automatic");
    std::cout << "All four profile tests passed.\n";
}