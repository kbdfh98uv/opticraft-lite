#pragma once
#include <array>
#include <map>
#include <sstream>
#include <string>
#include <stdexcept>

namespace lowSpec {
struct Profile { const char* name; int width, height, distance; bool detail, animation; int particles; };
inline constexpr std::array<Profile, 4> profiles{{
    {"Equilibrado", 960, 540, 64, true, true, 1},
    {"Ligero", 640, 360, 48, false, true, 2},
    {"Muy ligero", 640, 360, 32, false, false, 2},
    {"Ultra ligero", 480, 272, 32, false, false, 2},
}};
inline constexpr int automaticProfile = static_cast<int>(profiles.size());
inline constexpr bool validProfileSetting(int value) {
    return value == automaticProfile || (value >= 0 && value < automaticProfile);
}
inline constexpr int profileComboIndex(int setting) {
    return setting == automaticProfile ? 0 : setting + 1;
}
inline constexpr int profileSettingFromComboIndex(int index) {
    return index == 0 ? automaticProfile : index - 1;
}
inline constexpr int resolveProfileSelection(int setting, int suggested) {
    if (setting == automaticProfile)
        return suggested >= 0 && suggested < automaticProfile ? suggested : 1;
    return setting >= 0 && setting < automaticProfile ? setting : 1;
}
inline constexpr std::array<int,4> distanceChoices{{0,32,48,64}};
inline constexpr bool validDistance(int value) {
    return value==0 || value==32 || value==48 || value==64;
}
inline Profile effectiveProfile(Profile p, int distance) {
    if (validDistance(distance) && distance!=0) p.distance=distance;
    return p;
}
struct WindowChoice { int width, height; };
inline constexpr std::array<WindowChoice,7> windowChoices{{
    {0,0},{320,240},{480,272},{640,360},{800,450},{960,540},{1280,720}
}};
inline constexpr bool validWindowChoice(int value) {
    return value>=0 && value<static_cast<int>(windowChoices.size());
}
inline Profile effectiveWindow(Profile p, int choice) {
    if (validWindowChoice(choice) && choice!=0) {
        p.width=windowChoices[choice].width; p.height=windowChoices[choice].height;
    }
    return p;
}
struct Preferences {
    int profile = automaticProfile;
    bool nativeGui = false, greedy = false, capture = false, performance = false;
    int distance = 0;
    int window = 0;
};
inline Preferences readPreferences(std::istream& in) {
    Preferences p;
    int profile;
    if (!(in >> profile) || !validProfileSetting(profile)) return p;
    p.profile = profile;
    int g, m, c, f;
    if (in >> g >> m >> c >> f && (g == 0 || g == 1) && (m == 0 || m == 1) &&
        (c == 0 || c == 1) && (f == 0 || f == 1)) {
        p.nativeGui = g != 0; p.greedy = m != 0; p.capture = c != 0; p.performance = f != 0;
        int distance;
        if (in >> distance && validDistance(distance)) {
            p.distance=distance;
            int window;
            if (in >> window && validWindowChoice(window)) p.window=window;
        }
    }
    return p;
}
inline void writePreferences(std::ostream& out, const Preferences& p) {
    out << p.profile << ' ' << int(p.nativeGui) << ' ' << int(p.greedy) << ' '
        << int(p.capture) << ' ' << int(p.performance) << ' ' << p.distance << ' ' << p.window << '\n';
}
using Options = std::map<std::string, std::string>;
inline Options profileOptions(const Profile& p, bool performance = false) {
    const std::string detail = p.detail ? "true" : "false";
    const std::string animation = p.animation ? "true" : "false";
    return {
        {"renderBackend", "d3d9"}, {"viewDistance", p.distance <= 32 ? "3" : "2"},
        {"ofRenderDistanceFine", std::to_string(p.distance)}, {"particles", std::to_string(p.particles)},
        {"fancyGraphics", detail}, {"ao", detail}, {"ofAoLevel", p.detail ? "0.5" : "0.0"},
        {"dynamicLights", "false"}, {"pocketOptimizations", "true"}, {"advancedOpengl", "false"},
        {"fpsLimit", performance ? "0" : "2"}, {"ofAaLevel", "0"}, {"ofAfLevel", "1"}, {"ofMipmapLevel", "0"},
        {"ofMipmapLinear", "false"}, {"ofClouds", p.detail ? "1" : "3"},
        {"ofTrees", "1"}, {"ofGrass", "1"}, {"ofRain", p.detail ? "1" : "3"}, {"ofWater", "1"},
        {"ofWeather", "true"}, {"ofSky", "true"}, {"ofStars", detail}, {"ofSunMoon", "true"},
        {"ofChunkUpdates", "1"}, {"ofChunkUpdatesDynamic", "false"}, {"ofLoadFar", "false"},
        {"ofPreloadedChunks", "0"}, {"ofFarView", "false"}, {"ofFogOff", "false"},
        {"ofConnectedTextures", "3"}, {"ofNaturalTextures", "false"}, {"ofBetterGrass", "3"},
        {"ofSmoothBiomes", detail}, {"ofRandomMobs", "false"}, {"ofCustomColors", detail},
        {"ofAnimatedTerrain", animation}, {"ofAnimatedItems", animation}, {"ofAnimatedTextures", animation},
        {"ofAnimatedWater", p.animation ? "0" : "2"}, {"ofAnimatedLava", p.animation ? "0" : "2"},
        {"ofAnimatedFire", animation}, {"ofAnimatedPortal", animation}, {"ofAnimatedRedstone", animation},
        {"ofAnimatedExplosion", animation}, {"ofAnimatedFlame", animation}, {"ofAnimatedSmoke", animation},
        {"ofVoidParticles", detail}, {"ofWaterParticles", detail}, {"ofRainSplash", detail},
        {"ofPortalParticles", detail}, {"ofDrippingWaterLava", detail}, {"anaglyph3d", "false"},
    };
}
// Preserve unrelated lines (including server addresses, key bindings and future keys).
// Emit viewDistance before ofRenderDistanceFine: the game's parser is order-sensitive.
inline std::string mergeOptions(const std::string& original, const Options& changes) {
    std::istringstream in(original);
    std::ostringstream out;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first && line.compare(0, 3, "\xef\xbb\xbf") == 0) line.erase(0, 3);
        first = false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto split = line.find(':');
        if (split != std::string::npos && changes.count(line.substr(0, split))) continue;
        out << line << '\n';
    }
    auto view = changes.find("viewDistance");
    if (view != changes.end()) out << view->first << ':' << view->second << '\n';
    for (const auto& kv : changes) if (kv.first != "viewDistance") out << kv.first << ':' << kv.second << '\n';
    return out.str();
}
}
