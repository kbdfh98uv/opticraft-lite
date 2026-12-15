#include "Profiles.h"
#include <cstdlib>
#include <sstream>
int main() {
    using namespace lowSpec;
    for (int i=0;i<4;++i) for(int mask=0;mask<16;++mask) for(int d:distanceChoices) {
        Preferences p{i,bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),d};
        std::stringstream saved; writePreferences(saved,p); const auto q=readPreferences(saved);
        if(q.profile!=i || q.distance!=d || q.nativeGui!=p.nativeGui || q.greedy!=p.greedy || q.capture!=p.capture || q.performance!=p.performance) return 1;
        const auto effective=effectiveProfile(profiles[i],q.distance);
        const auto opts=profileOptions(effective,q.performance);
        if(effective.distance!=(d?d:profiles[i].distance) || effective.width!=profiles[i].width || effective.height!=profiles[i].height ||
            opts.at("ofRenderDistanceFine")!=std::to_string(effective.distance) || opts.at("viewDistance")!=(effective.distance<=32?"3":"2")) return 2;
        const auto merged=mergeOptions("lastServer:example:25565\n",opts);
        if(mergeOptions(merged,opts)!=merged || merged.find("lastServer:example:25565\n")==std::string::npos) return 3;
    }
    for(const char* v:{"3", "3 1 1 0 1", "3 1 1 0 1 -32", "3 1 1 0 1 256", "3 1 1 0 1 bad"}) {
        std::istringstream in(v); const auto p=readPreferences(in);
        if(p.profile!=3 || p.distance!=0) return 4;
    }
    if(effectiveProfile(profiles[1],33).distance!=48) return 5;
    return 0;
}
