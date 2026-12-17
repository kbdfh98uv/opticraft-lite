#include "HardwareAdvice.h"
#include <cstdlib>
int main() {
    using lowSpec::recommendProfile;
    if (recommendProfile(0,4)!=1 || recommendProfile(8192,0)!=1 ||
        recommendProfile(512,2)!=3 || recommendProfile(1024,4)!=3 ||
        recommendProfile(1025,2)!=2 || recommendProfile(2048,8)!=2 ||
        recommendProfile(2049,4)!=1 || recommendProfile(4096,8)!=1 ||
        recommendProfile(8192,1)!=3 || recommendProfile(8192,2)!=1 ||
        recommendProfile(4097,4)!=0) return 1;
    for (unsigned cpu=1;cpu<=16;++cpu) for(unsigned ram=256;ram<16384;ram+=256)
        if (recommendProfile(ram,cpu)<0 || recommendProfile(ram,cpu)>3 ||
            recommendProfile(ram+256,cpu)>recommendProfile(ram,cpu)) return 1;
    return 0;
}
