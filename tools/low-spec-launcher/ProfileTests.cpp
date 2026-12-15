#include "Profiles.h"
#include <iostream>
#include <cstdlib>
void check(bool ok, const char* what) { if (!ok) { std::cerr << what << '\n'; std::exit(1); } }
int main() {
    using namespace lowSpec;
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
    std::cout << "All four profile tests passed.\n";
}
