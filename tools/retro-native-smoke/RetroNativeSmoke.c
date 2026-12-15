/* Independent Win32 ANSI/GDI smoke probe. No GLFW, C++ runtime, assets,
 * D3D, OpenGL, network, audio or file writes. The selected C compiler's
 * CRT/import libraries still need auditing against the real guest OS.
 */
#include <windows.h>
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif

enum { WIDTH=64, HEIGHT=48, TIMER_ID=1 };
static DWORD pixels[WIDTH*HEIGHT];
static BITMAPINFO bitmap;
static int painted, autoClose, paintFailed;
static unsigned long keyEvents, mouseEvents, sizeEvents;
static const char className[]="OptiCraftRetroNativeSmoke";

static void prepareBitmap(void)
{
    int x,y;
    bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bitmap.bmiHeader.biWidth=WIDTH;
    bitmap.bmiHeader.biHeight=HEIGHT;
    bitmap.bmiHeader.biPlanes=1;
    bitmap.bmiHeader.biBitCount=32;
    bitmap.bmiHeader.biCompression=BI_RGB;
    /* Positive DIB height: row zero is the bottom. */
    for(y=0;y<HEIGHT;y++)
        for(x=0;x<WIDTH;x++)
            pixels[y*WIDTH+x]=((x/8+y/8)&1)?0x00b0e080UL:0x00203458UL;
}

static void updateTitle(HWND window)
{
    char title[160];
    /* All substitutions are bounded unsigned longs; no user strings. */
    wsprintfA(title,"OptiCraft Win32 smoke | paint %s | keys %lu | mouse %lu | resize %lu",
              painted?"OK":"pending",keyEvents,mouseEvents,sizeEvents);
    SetWindowTextA(window,title);
}

static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    switch(message)
    {
        case WM_PAINT:
        {
            RECT rc;
            PAINTSTRUCT ps;
            HDC dc=BeginPaint(window,&ps);
            if(dc && GetClientRect(window,&rc) && rc.right>0 && rc.bottom>0 &&
               !IsRectEmpty(&ps.rcPaint))
            {
                int result;
                SetStretchBltMode(dc,COLORONCOLOR);
                result=StretchDIBits(dc,0,0,rc.right,rc.bottom,0,0,WIDTH,HEIGHT,
                    pixels,&bitmap,DIB_RGB_COLORS,SRCCOPY);
                if(result>0) { painted=1;updateTitle(window); }
                else paintFailed=1;
            }
            EndPaint(window,&ps);
            return 0;
        }
        case WM_SIZE:
            if(wp!=SIZE_MINIMIZED)
            {
                ++sizeEvents;
                updateTitle(window);
                InvalidateRect(window,0,FALSE);
            }
            return 0;
        case WM_KEYDOWN: case WM_KEYUP:
            ++keyEvents;updateTitle(window);
            if(message==WM_KEYDOWN && wp==VK_ESCAPE) DestroyWindow(window);
            return 0;
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
        case WM_RBUTTONUP: case WM_MOUSEWHEEL:
            ++mouseEvents;updateTitle(window);return 0;
        case WM_TIMER:
            if(wp==TIMER_ID) { DestroyWindow(window);return 0; }
            break;
        case WM_CLOSE:
            DestroyWindow(window);return 0;
        case WM_DESTROY:
            KillTimer(window,TIMER_ID);
            PostQuitMessage(painted && !paintFailed?0:3);
            return 0;
    }
    return DefWindowProcA(window,message,wp,lp);
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR command,int show)
{
    WNDCLASSA wc={0};
    HWND window;
    MSG msg;
    BOOL status;
    (void)previous;
    (void)show;
    autoClose=command && lstrcmpiA(command,"--auto")==0;
    prepareBitmap();
    wc.lpfnWndProc=windowProc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursorA(0,IDC_ARROW);
    wc.lpszClassName=className;
    if(!RegisterClassA(&wc)) return 1;
    window=CreateWindowExA(0,className,"OptiCraft Win32 smoke",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,360,280,
        0,0,instance,0);
    if(!window) { UnregisterClassA(className,instance);return 2; }
    ShowWindow(window,SW_SHOWNORMAL);
    UpdateWindow(window);
    if(autoClose && !SetTimer(window,TIMER_ID,3000,0))
    {
        DestroyWindow(window);
        UnregisterClassA(className,instance);
        return 4;
    }
    while((status=GetMessageA(&msg,0,0,0))>0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if(status==-1) { DestroyWindow(window);UnregisterClassA(className,instance);return 5; }
    UnregisterClassA(className,instance);
    return (int)msg.wParam;
}
