#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <uxtheme.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <objidl.h>
#include <gdiplus.h>
#include "Profiles.h"
#include "HardwareAdvice.h"
#include "LauncherResources.h"
#include "LauncherIcons.inl"

namespace fs = std::filesystem;
namespace {
enum class Page { Home, Settings, About };

HWND graphicsSelector=nullptr, summary=nullptr, status=nullptr, play=nullptr;
HWND nativeGui=nullptr, greedy=nullptr, capture=nullptr, performance=nullptr;
HWND distanceSelector=nullptr, windowSelector=nullptr;
HWND userSelector=nullptr, addUserButton=nullptr, deleteUserButton=nullptr;
HWND addUserEdit=nullptr, addUserSave=nullptr, addUserCancel=nullptr;
HWND homeTab=nullptr, settingsTab=nullptr, aboutTab=nullptr;
HWND secondaryButton=nullptr, folderButton=nullptr, aboutText=nullptr;
HWND minimizeButton=nullptr, maximizeButton=nullptr, closeButton=nullptr;
HWND homeHeading=nullptr, userHint=nullptr, settingsHeading=nullptr, displayHeading=nullptr;
HWND graphicsLabel=nullptr, distanceLabel=nullptr, windowLabel=nullptr, hardwareAdvice=nullptr;

HANDLE gameProcess=nullptr;
HFONT normalFont=nullptr, titleFont=nullptr, sectionFont=nullptr, buttonFont=nullptr, pixelFont=nullptr;
HBRUSH backgroundBrush=nullptr, panelBrush=nullptr;
Gdiplus::Bitmap* backgroundBitmap=nullptr;
IStream* backgroundStream=nullptr;
Gdiplus::Bitmap* settingsIconBitmap=nullptr;
Gdiplus::Bitmap* trashIconBitmap=nullptr;
Gdiplus::Bitmap* grassIconBitmap=nullptr;
IStream* settingsIconStream=nullptr;
IStream* trashIconStream=nullptr;
IStream* grassIconStream=nullptr;
ULONG_PTR gdiplusToken=0;
Page currentPage=Page::Home;
std::vector<std::wstring> userProfiles;
int selectedUser=0;
int recommendedProfile=1;
bool nativeGuiChecked=false, greedyChecked=false, captureChecked=false, performanceChecked=false;
bool addingUser=false;

constexpr int ID_PROFILE=100, ID_PLAY=101, ID_TIMER=102, ID_PERFORMANCE=103;
constexpr int ID_DISTANCE=105, ID_WINDOW=106, ID_FOLDER=107;
constexpr int ID_NATIVE_GUI=108, ID_GREEDY=109, ID_CAPTURE=110;
constexpr int ID_HOME_TAB=120, ID_SETTINGS_TAB=121, ID_ABOUT_TAB=122;
constexpr int ID_SECONDARY=123, ID_USER_SELECTOR=124, ID_ADD_USER=125, ID_DELETE_USER=126;
constexpr int ID_ADD_USER_SAVE=127, ID_ADD_USER_CANCEL=128;
constexpr int ID_MINIMIZE=129, ID_MAXIMIZE=130, ID_CLOSE=131;
constexpr int ID_TITLE=200, ID_SUBTITLE=201, ID_VERSION=202, ID_SUMMARY=205;
constexpr int ID_ABOUT_TEXT=206, ID_STATUS=207, ID_HOME_HEADING=208, ID_USER_HINT=209;
constexpr int ID_SETTINGS_HEADING=210, ID_DISPLAY_HEADING=211, ID_GRAPHICS_LABEL=212;
constexpr int ID_DISTANCE_LABEL=213, ID_WINDOW_LABEL=214, ID_ADVICE=215;
constexpr int TITLE_HEIGHT=88, TABS_HEIGHT=78, FOOTER_HEIGHT=118;

constexpr COLORREF BG=RGB(18,22,39);
constexpr COLORREF HEADER=RGB(24,28,48);
constexpr COLORREF NAV=RGB(18,22,42);
constexpr COLORREF PANEL=RGB(25,30,49);
constexpr COLORREF PANEL_ALT=RGB(32,39,61);
constexpr COLORREF BORDER=RGB(10,14,26);
constexpr COLORREF BLUE=RGB(45,157,244);
constexpr COLORREF GREEN=RGB(57,190,55);
constexpr COLORREF GREEN_HOVER=RGB(76,211,71);
constexpr COLORREF TEXT=RGB(245,247,252);
constexpr COLORREF TEXT_SOFT=RGB(206,214,228);
constexpr COLORREF MUTED=RGB(157,169,190);

std::wstring widen(const char* s) {
    if(!s) return {};
    const int n=MultiByteToWideChar(CP_UTF8,0,s,-1,nullptr,0);
    if(n<=1) return {};
    std::wstring out(static_cast<std::size_t>(n),L'\0');
    MultiByteToWideChar(CP_UTF8,0,s,-1,out.data(),n);
    out.resize(static_cast<std::size_t>(n-1));
    return out;
}
std::string utf8(const std::wstring& s) {
    if(s.empty()) return {};
    const int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
    if(n<=0) return {};
    std::string out(static_cast<std::size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n,nullptr,nullptr);
    return out;
}
fs::path root() {
    std::vector<wchar_t> path(32768);
    const DWORD n=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(!n || n>=path.size()) throw std::runtime_error("No se pudo localizar el launcher.");
    return fs::path(std::wstring(path.data(),n)).parent_path();
}
void error(HWND hwnd,const wchar_t* message) {
    MessageBoxW(hwnd,message,L"OptiCraft",MB_OK|MB_ICONERROR);
}
void info(HWND hwnd,const wchar_t* message) {
    MessageBoxW(hwnd,message,L"OptiCraft",MB_OK|MB_ICONINFORMATION);
}
void drawText(HDC dc,const wchar_t* value,RECT r,HFONT font,COLORREF color,UINT flags=DT_LEFT|DT_VCENTER|DT_SINGLELINE) {
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    HGDIOBJ old=SelectObject(dc,font?font:normalFont);
    DrawTextW(dc,value,-1,&r,flags);
    SelectObject(dc,old);
}
void line(HDC dc,int x1,int y1,int x2,int y2,COLORREF color,int width=1) {
    HPEN pen=CreatePen(PS_SOLID,width,color);
    HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x1,y1,nullptr); LineTo(dc,x2,y2);
    SelectObject(dc,old); DeleteObject(pen);
}
void drawPng(HDC dc,Gdiplus::Bitmap* bitmap,int x,int y,int width,int height) {
    if(!bitmap) return;
    Gdiplus::Graphics graphics(dc);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    graphics.DrawImage(bitmap,x,y,width,height);
}
std::vector<unsigned char> decodeBase64Png(const char* encoded) {
    static constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<unsigned char> bytes;
    std::uint32_t accumulator=0;
    int bits=0;
    for(const char* p=encoded; p&&*p; ++p) {
        if(*p=='=') break;
        const char* digit=std::strchr(alphabet,*p);
        if(!digit) continue;
        accumulator=(accumulator<<6)|static_cast<std::uint32_t>(digit-alphabet);
        bits+=6;
        if(bits>=8) {
            bits-=8;
            bytes.push_back(static_cast<unsigned char>((accumulator>>bits)&0xffu));
        }
    }
    return bytes;
}
bool loadEmbeddedPng(const char* encoded,Gdiplus::Bitmap*& bitmap,IStream*& stream) {
    const auto bytes=decodeBase64Png(encoded);
    if(bytes.empty()) return false;
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes.size());
    if(!memory) return false;
    void* target=GlobalLock(memory);
    if(!target) { GlobalFree(memory); return false; }
    std::memcpy(target,bytes.data(),bytes.size());
    GlobalUnlock(memory);
    if(CreateStreamOnHGlobal(memory,TRUE,&stream)!=S_OK) {
        GlobalFree(memory); stream=nullptr; return false;
    }
    bitmap=Gdiplus::Bitmap::FromStream(stream,FALSE);
    if(!bitmap || bitmap->GetLastStatus()!=Gdiplus::Ok) {
        if(bitmap) { delete bitmap; bitmap=nullptr; }
        stream->Release(); stream=nullptr;
        return false;
    }
    return true;
}
void loadLauncherIcons() {
    if(!gdiplusToken) return;
    loadEmbeddedPng(kSettingsIconBase64,settingsIconBitmap,settingsIconStream);
    loadEmbeddedPng(kTrashIconBase64,trashIconBitmap,trashIconStream);
    loadEmbeddedPng(kGrassIconBase64,grassIconBitmap,grassIconStream);
}
constexpr wchar_t kComboOriginalProcProperty[]=L"OptiCraft.Combo.OriginalProc";
LRESULT CALLBACK comboControlProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    const auto original=reinterpret_cast<WNDPROC>(GetPropW(hwnd,kComboOriginalProcProperty));
    if(!original) return DefWindowProcW(hwnd,msg,wp,lp);
    const LRESULT result=CallWindowProcW(original,hwnd,msg,wp,lp);
    if(msg==WM_PAINT) {
        HDC dc=GetDC(hwnd);
        if(dc) {
            RECT client{}; GetClientRect(hwnd,&client);
            const int buttonWidth=std::max(16,GetSystemMetrics(SM_CXVSCROLL));
            RECT button{std::max<LONG>(0L,client.right-static_cast<LONG>(buttonWidth)),client.top,client.right,client.bottom};
            HBRUSH fill=CreateSolidBrush(RGB(34,42,67));
            FillRect(dc,&button,fill); DeleteObject(fill);
            line(dc,button.left,button.top+3,button.left,button.bottom-3,RGB(88,101,137));
            const int cx=(button.left+button.right)/2,cy=(button.top+button.bottom)/2;
            line(dc,cx-5,cy-2,cx,cy+3,TEXT_SOFT,2);
            line(dc,cx,cy+3,cx+5,cy-2,TEXT_SOFT,2);
            ReleaseDC(hwnd,dc);
        }
    }
    if(msg==WM_NCDESTROY) RemovePropW(hwnd,kComboOriginalProcProperty);
    return result;
}
void skinComboControl(HWND combo) {
    if(!combo) return;
    SetWindowTheme(combo,L"",L"");
    SetLastError(0);
    const auto original=reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(combo,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(comboControlProc)));
    if(original) SetPropW(combo,kComboOriginalProcProperty,reinterpret_cast<HANDLE>(original));
}
void drawGrassBlock(HDC dc,int x,int y,int size) {
    const int mid=size/2, top=size/4, bottom=size*3/4;
    POINT upper[]={{x+mid,y},{x+size,y+top},{x+mid,y+2*top},{x,y+top}};
    POINT left[]={{x,y+top},{x+mid,y+2*top},{x+mid,y+size},{x,y+bottom}};
    POINT right[]={{x+size,y+top},{x+mid,y+2*top},{x+mid,y+size},{x+size,y+bottom}};
    HBRUSH dirt=CreateSolidBrush(RGB(116,76,43));
    HBRUSH dirtLight=CreateSolidBrush(RGB(146,94,49));
    HBRUSH grass=CreateSolidBrush(RGB(72,177,48));
    HBRUSH grassLight=CreateSolidBrush(RGB(108,207,51));
    HPEN edge=CreatePen(PS_SOLID,1,RGB(27,43,29));
    HGDIOBJ oldPen=SelectObject(dc,edge);
    HGDIOBJ oldBrush=SelectObject(dc,dirt);
    Polygon(dc,right,4);
    SelectObject(dc,dirtLight); Polygon(dc,left,4);
    SelectObject(dc,grass); Polygon(dc,upper,4);
    SelectObject(dc,grassLight);
    POINT patch1[]={{x+mid/2,y+top/2},{x+mid,y+top/4},{x+mid+mid/2,y+top/2},{x+mid,y+top}};
    Polygon(dc,patch1,4);
    SelectObject(dc,oldBrush); SelectObject(dc,oldPen);
    DeleteObject(edge); DeleteObject(dirt); DeleteObject(dirtLight); DeleteObject(grass); DeleteObject(grassLight);
    const int p=std::max(3,size/10);
    HBRUSH speck=CreateSolidBrush(RGB(70,112,47));
    RECT a{x+size/7,y+size/2,x+size/7+p,y+size/2+p};
    RECT b{x+size/3,y+size*2/3,x+size/3+p,y+size*2/3+p};
    FillRect(dc,&a,speck); FillRect(dc,&b,speck); DeleteObject(speck);
}
void alphaPanel(HDC dc,RECT r,COLORREF color,BYTE alpha,COLORREF edge=RGB(12,17,30),int radius=10) {
    HDC src=CreateCompatibleDC(dc);
    HBITMAP pixel=CreateCompatibleBitmap(dc,1,1);
    HGDIOBJ oldBmp=SelectObject(src,pixel);
    HBRUSH fill=CreateSolidBrush(color);
    RECT one{0,0,1,1}; FillRect(src,&one,fill);
    BLENDFUNCTION blend{AC_SRC_OVER,0,alpha,0};
    AlphaBlend(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,src,0,0,1,1,blend);
    SelectObject(src,oldBmp); DeleteObject(pixel); DeleteObject(fill); DeleteDC(src);
    HBRUSH hollow=static_cast<HBRUSH>(GetStockObject(HOLLOW_BRUSH));
    HPEN pen=CreatePen(PS_SOLID,1,edge);
    HGDIOBJ oldBrush=SelectObject(dc,hollow),oldPen=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    SelectObject(dc,oldBrush); SelectObject(dc,oldPen); DeleteObject(pen);
}
void drawWindowGlyph(HDC dc,int id,RECT r,bool hot) {
    HBRUSH base=CreateSolidBrush(HEADER); FillRect(dc,&r,base); DeleteObject(base);
    const COLORREF ink=id==ID_CLOSE && hot?RGB(255,255,255):TEXT_SOFT;
    const int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2;
    if(hot) {
        HBRUSH b=CreateSolidBrush(id==ID_CLOSE?RGB(186,47,61):RGB(54,62,86));
        FillRect(dc,&r,b); DeleteObject(b);
    }
    if(id==ID_MINIMIZE) line(dc,cx-7,cy+2,cx+7,cy+2,ink,2);
    else if(id==ID_MAXIMIZE) {
        HPEN p=CreatePen(PS_SOLID,2,ink); HGDIOBJ old=SelectObject(dc,p);
        HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc,cx-7,cy-7,cx+7,cy+7);
        SelectObject(dc,oldBrush); SelectObject(dc,old); DeleteObject(p);
    } else {
        line(dc,cx-7,cy-7,cx+7,cy+7,ink,2); line(dc,cx+7,cy-7,cx-7,cy+7,ink,2);
    }
}
void drawUserIcon(HDC dc,int x,int y) {
    HBRUSH white=CreateSolidBrush(TEXT_SOFT);
    HGDIOBJ old=SelectObject(dc,white);
    Ellipse(dc,x+8,y,x+28,y+20);
    RoundRect(dc,x+2,y+21,x+34,y+48,10,10);
    SelectObject(dc,old); DeleteObject(white);
}
void drawTabIcon(HDC dc,int id,RECT r,COLORREF ink) {
    const int cx=r.left+30,cy=(r.top+r.bottom)/2;
    if(id==ID_HOME_TAB) {
        POINT roof[]={{cx-13,cy-2},{cx,cy-15},{cx+13,cy-2}};
        HPEN p=CreatePen(PS_SOLID,2,ink); HBRUSH b=CreateSolidBrush(ink);
        HGDIOBJ op=SelectObject(dc,p),ob=SelectObject(dc,b);
        Polygon(dc,roof,3); Rectangle(dc,cx-9,cy-2,cx+9,cy+13);
        SelectObject(dc,ob); SelectObject(dc,op); DeleteObject(b); DeleteObject(p);
    } else if(id==ID_SETTINGS_TAB) {
        drawPng(dc,settingsIconBitmap,cx-16,cy-16,32,32);
    } else {
        HPEN p=CreatePen(PS_SOLID,3,ink); HGDIOBJ old=SelectObject(dc,p);
        HGDIOBJ ob=SelectObject(dc,GetStockObject(HOLLOW_BRUSH)); Ellipse(dc,cx-14,cy-14,cx+14,cy+14);
        SelectObject(dc,ob); SelectObject(dc,old); DeleteObject(p);
        RECT q{cx-9,cy-13,cx+9,cy+14}; drawText(dc,L"i",q,sectionFont,ink,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
}
