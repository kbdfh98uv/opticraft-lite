/* Minimal behavioral host mock for the diagnostic only; not a Windows SDK. */
#ifndef MOCK_RETRO_NATIVE_WINDOWS_H
#define MOCK_RETRO_NATIVE_WINDOWS_H
#include <stdint.h>
#include <stddef.h>
#define WINAPI
#define CALLBACK
typedef uint32_t DWORD; typedef unsigned int UINT; typedef int BOOL;
typedef uintptr_t WPARAM; typedef intptr_t LPARAM; typedef intptr_t LRESULT;
typedef void *HWND,*HINSTANCE,*HDC,*HCURSOR;
typedef char *LPSTR;
typedef struct { long left,top,right,bottom; } RECT;
typedef struct { RECT rcPaint; } PAINTSTRUCT;
typedef struct { DWORD biSize; long biWidth,biHeight; unsigned short biPlanes,biBitCount; DWORD biCompression; } BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER bmiHeader; } BITMAPINFO;
typedef LRESULT (*WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct { WNDPROC lpfnWndProc; HINSTANCE hInstance; HCURSOR hCursor; const char *lpszClassName; } WNDCLASSA;
typedef struct { UINT message; WPARAM wParam; LPARAM lParam; } MSG;
#define FALSE 0
#define BI_RGB 0
#define COLORONCOLOR 3
#define DIB_RGB_COLORS 0
#define SRCCOPY 0xcc0020
#define WM_PAINT 15
#define WM_SIZE 5
#define WM_KEYDOWN 256
#define WM_KEYUP 257
#define WM_LBUTTONDOWN 513
#define WM_LBUTTONUP 514
#define WM_RBUTTONDOWN 516
#define WM_RBUTTONUP 517
#define WM_MOUSEWHEEL 522
#define WM_TIMER 275
#define WM_CLOSE 16
#define WM_DESTROY 2
#define SIZE_MINIMIZED 1
#define VK_ESCAPE 27
#define IDC_ARROW ((const char*)32512)
#define WS_OVERLAPPEDWINDOW 0xcf0000
#define CW_USEDEFAULT 0
#define SW_SHOWNORMAL 1
HDC BeginPaint(HWND,PAINTSTRUCT*);
BOOL EndPaint(HWND,const PAINTSTRUCT*);
BOOL GetClientRect(HWND,RECT*);
BOOL IsRectEmpty(const RECT*);
int SetStretchBltMode(HDC,int);
int StretchDIBits(HDC,int,int,int,int,int,int,int,int,const void*,const BITMAPINFO*,UINT,DWORD);
int wsprintfA(char*,const char*,...);
BOOL SetWindowTextA(HWND,const char*);
BOOL InvalidateRect(HWND,const RECT*,BOOL);
BOOL DestroyWindow(HWND);
BOOL KillTimer(HWND,uintptr_t);
void PostQuitMessage(int);
LRESULT DefWindowProcA(HWND,UINT,WPARAM,LPARAM);
int lstrcmpiA(const char*,const char*);
HCURSOR LoadCursorA(HINSTANCE,const char*);
unsigned short RegisterClassA(const WNDCLASSA*);
HWND CreateWindowExA(DWORD,const char*,const char*,DWORD,int,int,int,int,HWND,void*,HINSTANCE,void*);
BOOL UnregisterClassA(const char*,HINSTANCE);
BOOL ShowWindow(HWND,int);
BOOL UpdateWindow(HWND);
uintptr_t SetTimer(HWND,uintptr_t,UINT,void*);
BOOL GetMessageA(MSG*,HWND,UINT,UINT);
BOOL TranslateMessage(const MSG*);
LRESULT DispatchMessageA(const MSG*);
#endif
