#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "RetroNativeSmoke.c"

static void check(int ok) { if(!ok) abort(); }
static WNDPROC proc;
static int scenario,quit,exitCode,count,drawCount,beginCount,endCount,unregistered;
static HWND handle=(HWND)(uintptr_t)1;
HDC BeginPaint(HWND w,PAINTSTRUCT* p){(void)w;++beginCount;p->rcPaint=(RECT){0,0,320,240};return handle;}
BOOL EndPaint(HWND w,const PAINTSTRUCT* p){(void)w;(void)p;++endCount;return 1;}
BOOL GetClientRect(HWND w,RECT* r){(void)w;*r=(RECT){0,0,320,240};return 1;}
BOOL IsRectEmpty(const RECT* r){return r->left>=r->right||r->top>=r->bottom;}
int SetStretchBltMode(HDC dc,int mode){check(dc==handle && mode==COLORONCOLOR);return 1;}
int StretchDIBits(HDC dc,int x,int y,int w,int h,int sx,int sy,int sw,int sh,const void* data,const BITMAPINFO* info,UINT usage,DWORD op)
{
    const DWORD* p=data;
    check(dc==handle && x==0 && y==0 && w==320 && h==240 && sx==0 && sy==0);
    check(sw==WIDTH && sh==HEIGHT && usage==DIB_RGB_COLORS && op==SRCCOPY);
    check(info->bmiHeader.biBitCount==32 && info->bmiHeader.biHeight==HEIGHT && info->bmiHeader.biWidth==WIDTH);
    check(p[0]==0x00203458UL && p[8]==0x00b0e080UL && p[WIDTH*8]==0x00b0e080UL);
    ++drawCount;return scenario==1?0:HEIGHT;
}
int wsprintfA(char* dst,const char* format,...){int n;va_list a;va_start(a,format);n=vsnprintf(dst,160,format,a);va_end(a);return n;}
BOOL SetWindowTextA(HWND w,const char* text){(void)w;check(strstr(text,"OptiCraft")!=0);return 1;}
BOOL InvalidateRect(HWND w,const RECT* r,BOOL erase){(void)w;(void)r;(void)erase;return 1;}
BOOL DestroyWindow(HWND w){proc(w,WM_DESTROY,0,0);return 1;}
BOOL KillTimer(HWND w,uintptr_t id){(void)w;check(id==TIMER_ID);return 1;}
void PostQuitMessage(int code){quit=1;exitCode=code;}
LRESULT DefWindowProcA(HWND w,UINT m,WPARAM wp,LPARAM lp){(void)w;(void)m;(void)wp;(void)lp;return 0;}
int lstrcmpiA(const char* a,const char* b){return strcmp(a,b);}
HCURSOR LoadCursorA(HINSTANCE i,const char* c){(void)i;(void)c;return handle;}
unsigned short RegisterClassA(const WNDCLASSA* wc){proc=wc->lpfnWndProc;return scenario!=2;}
HWND CreateWindowExA(DWORD ex,const char* c,const char* title,DWORD style,int x,int y,int w,int h,HWND parent,void* menu,HINSTANCE i,void* param)
{
    (void)ex;(void)c;(void)title;(void)style;(void)x;(void)y;(void)w;(void)h;(void)parent;(void)menu;(void)i;(void)param;
    if(scenario==3)return 0;
    proc(handle,WM_SIZE,0,0);return handle;
}
BOOL UnregisterClassA(const char* c,HINSTANCE i){(void)c;(void)i;++unregistered;return 1;}
BOOL ShowWindow(HWND w,int state){(void)w;(void)state;return 1;}
BOOL UpdateWindow(HWND w){proc(w,WM_PAINT,0,0);return 1;}
uintptr_t SetTimer(HWND w,uintptr_t id,UINT ms,void* cb){(void)w;(void)ms;(void)cb;return scenario==4?0:id;}
BOOL GetMessageA(MSG* msg,HWND w,UINT min,UINT max)
{
    (void)w;(void)min;(void)max;
    if(scenario==5)return -1;
    if(quit){msg->wParam=(WPARAM)exitCode;return 0;}
    memset(msg,0,sizeof(*msg));
    switch(count++)
    {
        case 0:msg->message=WM_KEYDOWN;msg->wParam='A';break;
        case 1:msg->message=WM_LBUTTONDOWN;break;
        default:msg->message=WM_TIMER;msg->wParam=TIMER_ID;break;
    }
    return 1;
}
BOOL TranslateMessage(const MSG* msg){(void)msg;return 1;}
LRESULT DispatchMessageA(const MSG* msg){return proc(handle,msg->message,msg->wParam,msg->lParam);}

int main(void)
{
    int expected[]={0,3,1,2,4,5};
    for(scenario=0;scenario<6;scenario++)
    {
        painted=autoClose=paintFailed=0;keyEvents=mouseEvents=sizeEvents=0;
        quit=exitCode=count=drawCount=beginCount=endCount=unregistered=0;
        check(WinMain(handle,0,"--auto",1)==expected[scenario]);
        check(beginCount==endCount);
        if(scenario==0)check(drawCount==1 && keyEvents==1 && mouseEvents==1 && sizeEvents==1);
        if(scenario==1)check(paintFailed==1 && !painted);
        if(scenario!=2)check(unregistered==1);
    }
    puts("Native ANSI/GDI smoke control flow: PASS (6 simulated scenarios)");
    return 0;
}
