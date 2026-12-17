#include "pc/render/d3d9/PcD3D9Matrix.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
void check(bool v){if(!v)std::abort();}
void near(float a,float b){check(std::fabs(a-b)<0.001f);}
int main(){
    unsigned count=0;
    for(int w:{1,320,480,640,960,1280,1920}) for(int h:{1,240,272,360,540,720,1080}) {
        const auto p=pcD3D9MatrixOrtho(0,w,h,0,1,100);
        const auto original=pcD3D9ProjectionToD3D(p,0,0);
        const auto m=pcD3D9ProjectionToD3D(p,w,h);
        // Clip-to-viewport transform: X right, Y down.
        near((m.m[3][0]-original.m[3][0])*w*0.5f,-0.5f);
        near((m.m[3][1]-original.m[3][1])*h*(-0.5f),-0.5f);
        for(int r=0;r<4;++r)for(int c=0;c<4;++c)
            if(r!=3||c>=2)near(m.m[r][c],original.m[r][c]);
        const auto perspective=pcD3D9MatrixFrustum(-1,1,-1,1,1,100);
        const auto a=pcD3D9ProjectionToD3D(perspective,0,0), b=pcD3D9ProjectionToD3D(perspective,w,h);
        for(int r=0;r<4;++r)for(int c=0;c<4;++c)check(a.m[r][c]==b.m[r][c]);
        ++count;
    }
    std::cout<<count<<" viewport sizes; orthographic pixel alignment and unchanged perspective PASS\n";
}
