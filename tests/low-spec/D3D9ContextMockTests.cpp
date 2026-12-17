#include "pc/render/d3d9/PcD3D9Context.h"
#include "pc/render/d3d9/PcD3D9Internal.h"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <iostream>
PcD3D9Matrix pcD3D9MatrixIdentity(){return {};}
PcD3D9TextureRecord::~PcD3D9TextureRecord()=default;
PcD3D9BackendState state;
PcD3D9BackendState& pcD3D9State(){return state;}
void pcD3D9ClearQueries(){}
void pcD3D9ClearDisplayLists(){}
void pcD3D9ClearTextures(){}
void pcD3D9ReleaseDynamicMeshBuffer(){}
void pcD3D9ReleaseSharedMeshResources(){}
void pcD3D9CaptureStateForReset(){}
void pcD3D9RestoreStateAfterReset(){}
void pcD3D9RestoreDefaultState(){}
void check(bool v){if(!v)std::abort();}
void size(int w,int h){int x=0,y=0;check(pcD3D9GetBackBufferSize(&x,&y)&&x==w&&y==h);check(state.viewport[2]==w&&state.viewport[3]==h);}
int main(){
    setenv("OPTICRAFT_D3D9_PROFILE","3",1);
    GLFWwindow window{1920,1080};
    check(pcD3D9Initialize(&window,0));size(480,270);
    auto* d=pcD3D9GetDevice();check(d->scene);
    window={1280,720};pcD3D9RequestResize();check(pcD3D9ApplyPendingResize());size(480,270);check(d->resets==0);
    window={800,600};pcD3D9RequestResize();check(pcD3D9ApplyPendingResize());size(362,272);check(d->resets==1&&d->scene);
    window={0,0};pcD3D9RequestResize();check(pcD3D9ApplyPendingResize());size(362,272);check(d->resets==1);
    window={320,240};check(pcD3D9ApplyPendingResize());size(320,240);check(d->resets==2);
    check(pcD3D9Present());check(d->presents==1&&d->scene);
    d->nextPresent=D3DERR_DEVICELOST;d->cooperative=D3DERR_DEVICENOTRESET;
    check(!pcD3D9Present());size(320,240);check(d->resets==3&&d->scene);
    window={0,0};d->nextPresent=D3DERR_DEVICELOST;d->cooperative=D3DERR_DEVICENOTRESET;
    check(!pcD3D9Present());size(320,240);check(d->resets==3);
    window={320,240};d->nextPresent=D3DERR_DEVICELOST;
    check(!pcD3D9Present());size(320,240);check(d->resets==4&&d->scene);
    pcD3D9Shutdown();check(!pcD3D9GetBackBufferSize(nullptr,nullptr));
    unsetenv("OPTICRAFT_D3D9_PROFILE");window={1280,720};check(pcD3D9Initialize(&window,0));size(1280,720);
    pcD3D9Shutdown();
    setenv("OPTICRAFT_D3D9_PROFILE","3",1);setenv("OPTICRAFT_D3D9_NATIVE_GUI","1",1);
    window={1920,1080};check(pcD3D9Initialize(&window,4));size(1920,1080);
    d=pcD3D9GetDevice();int w=0,h=0;
    check(pcD3D9BeginLowResWorld(&w,&h)&&w==480&&h==270&&d->scene);
    check(pcD3D9GetTargetSize(&w,&h)&&w==480&&h==270);check(!pcD3D9BeginLowResWorld(&w,&h));
    check(pcD3D9EndLowResWorld());size(1920,1080);check(d->blits==1&&d->creates==2&&d->scene);
    check(pcD3D9BeginLowResWorld(&w,&h));check(pcD3D9EndLowResWorld());check(d->creates==2&&d->blits==2);
    window={800,600};pcD3D9RequestResize();check(pcD3D9ApplyPendingResize());size(800,600);
    check(pcD3D9BeginLowResWorld(&w,&h)&&w==362&&h==272);check(pcD3D9EndLowResWorld());check(d->creates==4);
    d->rejectBlit=true;check(pcD3D9BeginLowResWorld(&w,&h));check(!pcD3D9EndLowResWorld());size(800,600);check(d->scene&&!pcD3D9BeginLowResWorld(&w,&h));
    pcD3D9Shutdown();check(pcD3D9Initialize(&window,0));d=pcD3D9GetDevice();d->rejectTarget=true;
    check(!pcD3D9BeginLowResWorld(&w,&h));size(800,600);check(d->scene);
    pcD3D9Shutdown();unsetenv("OPTICRAFT_D3D9_NATIVE_GUI");unsetenv("OPTICRAFT_D3D9_PROFILE");
    window={800,600};
    mockHardwareTransform=true;mockRejectAA=true;mockMutateParameters=true;mockDeviceAttempts.clear();
    check(pcD3D9Initialize(&window,4));size(800,600);check(pcD3D9GetSamples()==0);
    check(mockDeviceAttempts.size()==2);
    check(mockDeviceAttempts[0].parameters.MultiSampleType==D3DMULTISAMPLE_4_SAMPLES);
    check(mockDeviceAttempts[1].parameters.MultiSampleType==D3DMULTISAMPLE_NONE);
    check(mockDeviceAttempts[1].parameters.BackBufferWidth==800);
    check((mockDeviceAttempts[1].behavior&D3DCREATE_HARDWARE_VERTEXPROCESSING)!=0);
    pcD3D9Shutdown();
    mockRequireDepth16=true;mockDeviceAttempts.clear();
    check(pcD3D9Initialize(&window,4));check(mockDeviceAttempts.size()==3);
    check(mockDeviceAttempts.back().parameters.AutoDepthStencilFormat==D3DFMT_D16);
    pcD3D9Shutdown();
    mockRejectAA=false;mockRequireDepth16=false;mockRejectHardware=true;mockDeviceAttempts.clear();
    check(pcD3D9Initialize(&window,0));check((mockDeviceAttempts.back().behavior&D3DCREATE_SOFTWARE_VERTEXPROCESSING)!=0);
    pcD3D9Shutdown();
    mockHardwareTransform=false;mockRejectAllDevices=true;mockDeviceAttempts.clear();
    check(!pcD3D9Initialize(&window,0));check(mockDeviceAttempts.size()==2);
    for(auto attempt:mockDeviceAttempts)check((attempt.behavior&D3DCREATE_SOFTWARE_VERTEXPROCESSING)!=0);
    check(!pcD3D9GetDevice());
    mockRejectAllDevices=false;mockRejectHardware=false;mockMutateParameters=false;
    check(pcD3D9Initialize(&window,0));pcD3D9Shutdown();
    std::cout<<"Actual context with mock D3D9: resize, caps, device reset PASS\n";
}
