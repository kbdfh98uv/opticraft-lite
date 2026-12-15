#include "pc/render/d3d9/LowSpecTelemetry.h"
#include <cstdlib>
#include <iostream>
using namespace lowSpecPerf;
void check(bool v) { if (!v) std::abort(); }
int main() {
    FrameClock c; std::int64_t e=0,d=0;
    check(!c.observe(100000,e,d));
    check(c.observe(125000,e,d) && e==25000 && d==25000);
    check(!c.observe(125000,e,d));
    check(c.observe(158333,e,d) && e==58333 && d==33333);
    check(!c.observe(100,e,d));
    check(c.observe(150,e,d) && e==50 && d==50);
    check(sampleDue(0,-1) && !sampleDue(999999,0) && sampleDue(1000000,0));
    check(captureLimitUs==1800000000LL);
    std::cout << "Telemetry clock and sampling policy: PASS\n";
}
