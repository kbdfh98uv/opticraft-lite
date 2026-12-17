#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>
#include "Profiles.h"
#include "HardwareAdvice.h"

namespace fs = std::filesystem;
namespace {
HWND selector, summary, status, play, nativeGui, greedy, capture, performance, distanceSelector, windowSelector;
HANDLE gameProcess = nullptr;
HFONT normalFont = nullptr, titleFont = nullptr, sectionFont = nullptr, buttonFont = nullptr;
HBRUSH backgroundBrush = nullptr, cardBrush = nullptr, panelBrush = nullptr;
bool nativeGuiChecked = false, greedyChecked = false, captureChecked = false, performanceChecked = false;
constexpr int ID_PROFILE=100, ID_PLAY=101, ID_TIMER=102, ID_PERFORMANCE=103, ID_DISTANCE=105, ID_WINDOW=106, ID_FOLDER=107;
constexpr int ID_NATIVE_GUI=108, ID_GREEDY=109, ID_CAPTURE=110;
constexpr int ID_TITLE=200, ID_SUBTITLE=201, ID_VERSION=202, ID_PROFILE_HEADING=203, ID_PROFILE_LABEL=204;
constexpr int ID_SUMMARY=205, ID_ADVANCED_HEADING=206, ID_DISPLAY_HEADING=207, ID_DISTANCE_LABEL=208;
constexpr int ID_WINDOW_LABEL=209, ID_ADVICE=210, ID_STATUS=211, ID_FOOTER=212;
constexpr COLORREF BG = RGB(13, 18, 27);
constexpr COLORREF PANEL = RGB(23, 31, 44);
constexpr COLORREF PANEL_ALT = RGB(30, 41, 56);
constexpr COLORREF BORDER = RGB(48, 62, 81);
constexpr COLORREF ACCENT = RGB(91, 218, 178);
constexpr COLORREF ACCENT_HOVER = RGB(119, 232, 196);
constexpr COLORREF TEXT = RGB(239, 244, 250);
constexpr COLORREF TEXT_SOFT = RGB(191, 203, 217);
constexpr COLORREF MUTED = RGB(137, 153, 173);
int recommendedProfile=1;
std::wstring widen(const char* s) { std::wstring out; while (*s) out += static_cast<wchar_t>(*s++); return out; }
fs::path root() {
    std::vector<wchar_t> path(32768);
    DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!n || n >= path.size()) throw std::runtime_error("No se pudo localizar el launcher.");
    return fs::path(std::wstring(path.data(), n)).parent_path();
}
void error(HWND hwnd, const wchar_t* message) { MessageBoxW(hwnd, message, L"OptiCraft Lite", MB_OK | MB_ICONERROR); }
int selectedProfileSetting() {
    const LRESULT n = SendMessageW(selector, CB_GETCURSEL, 0, 0);
    return n >= 0 && n <= static_cast<LRESULT>(lowSpec::profiles.size())
        ? lowSpec::profileSettingFromComboIndex(static_cast<int>(n))
        : lowSpec::automaticProfile;
}
int selection() {
    return lowSpec::resolveProfileSelection(selectedProfileSetting(), recommendedProfile);
}
int selectedDistance() {
    if(!distanceSelector) return 0;
    const auto n=SendMessageW(distanceSelector,CB_GETCURSEL,0,0);
    return n>=0 && n<static_cast<LRESULT>(lowSpec::distanceChoices.size()) ? lowSpec::distanceChoices[static_cast<std::size_t>(n)] : 0;
}
int selectedWindow() {
    if(!windowSelector) return 0;
    const auto n=SendMessageW(windowSelector,CB_GETCURSEL,0,0);
    return n>=0 && n<static_cast<LRESULT>(lowSpec::windowChoices.size()) ? static_cast<int>(n) : 0;
}
void updateSummary() {
    const int activeProfile = selection();
    const auto p = lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[activeProfile],selectedDistance()),selectedWindow());
    std::wstring s;
    if (selectedProfileSetting() == lowSpec::automaticProfile)
        s = L"Automatico: " + widen(lowSpec::profiles[activeProfile].name) + L" | ";
    s += std::to_wstring(p.width) + L" x " + std::to_wstring(p.height) + L" | " + std::to_wstring(p.distance) + L" bloques de vision\r\n";
    s += p.detail ? L"Efectos ligeros y animaciones activas." : p.animation ? L"Efectos minimos, animaciones activas." : L"Efectos y animaciones minimos.";
    s += activeProfile >= 2 ? L"\r\nD3D9 | Resolucion interna limitada" : L"\r\nDirect3D 9 obligatorio";
    s += performanceChecked ? L" | Sin limite de FPS" : L" | 40 FPS";
    SetWindowTextW(summary, s.c_str());
    if (nativeGui) EnableWindow(nativeGui, activeProfile >= 2);
    if (greedy) EnableWindow(greedy, activeProfile >= 2);
}
void applyOptions(const fs::path& dir, const lowSpec::Profile& profile, bool fast) {
    fs::create_directories(dir);
    const auto options = dir / L"options.txt";
    const auto backup = dir / L"options.low-spec.bak";
    const auto temporary = dir / L"options.low-spec.tmp";
    std::string original;
    if (fs::exists(options)) {
        std::ifstream in(options, std::ios::binary);
        if (!in) throw std::runtime_error("No se pudo leer options.txt.");
        original.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (in.bad()) throw std::runtime_error("Error leyendo options.txt.");
        if (!fs::exists(backup)) fs::copy_file(options, backup);
    }
    const auto merged = lowSpec::mergeOptions(original, lowSpec::profileOptions(profile, fast));
    if (merged == original) return; // Avoid a write/flush on unchanged settings.
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out << merged;
        out.close();
        if (!out) throw std::runtime_error("No se pudieron guardar los ajustes.");
    }
    if (!MoveFileExW(temporary.c_str(), options.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::error_code ec; fs::remove(temporary, ec);
        throw std::runtime_error("No se pudo reemplazar options.txt.");
    }
}
void launch(HWND hwnd) {
    if (gameProcess) return;
    try {
        auto dir = root();
        auto exe = dir / L"OptiCraft.exe";
        if (!fs::is_regular_file(exe)) { error(hwnd, L"Coloca OptiCraft.exe (build LowSpec) junto al launcher."); return; }
        if (!fs::is_regular_file(dir / L"assets.pak") && !fs::exists(dir / L"assets" / L"terrain.png")) {
            error(hwnd, L"Faltan los recursos del juego. Genera assets.pak con build_assets_gui.py y copialo junto al EXE."); return;
        }
        if (captureChecked && fs::exists(dir / L"low-spec-perf.csv")) {
            if (MessageBoxW(hwnd,L"Ya existe low-spec-perf.csv. Esta captura lo reemplazara. Continuar?",L"OptiCraft Lite",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES) return;
        }
        const auto p = lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[selection()],selectedDistance()),selectedWindow());
        const int activeProfile = selection();
        const lowSpec::Preferences prefs{selectedProfileSetting(), nativeGuiChecked, greedyChecked,
            captureChecked, performanceChecked, selectedDistance(), selectedWindow()};
        const auto prefTemp=dir / L"low-spec-profile.tmp";
        bool saved=false;
        { std::ofstream out(prefTemp); lowSpec::writePreferences(out,prefs); out.close();
          if (out) saved=MoveFileExW(prefTemp.c_str(),(dir / L"low-spec-profile.txt").c_str(),MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0; }
        if(!saved) {
            std::error_code ec; fs::remove(prefTemp,ec);
            error(hwnd,L"No se pudieron guardar las preferencias del launcher. Comprueba los permisos de la carpeta.");
            return;
        }
        applyOptions(dir / L".minecraft", p, prefs.performance);
        std::wstring cmd = L"\"" + exe.wstring() + L"\" --d3d9 --require-d3d9 --window-size " + std::to_wstring(p.width) + L"x" + std::to_wstring(p.height);
        // Child inherits only the selected graphics budget; no credentials are exported.
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_PROFILE", std::to_wstring(activeProfile).c_str()))
            throw std::runtime_error("No se pudo aplicar el perfil D3D9.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_NATIVE_GUI", activeProfile >= 2 && nativeGuiChecked ? L"1" : L"0"))
            throw std::runtime_error("No se pudo aplicar la resolucion GUI.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_GREEDY", activeProfile >= 2 && greedyChecked ? L"1" : L"0"))
            throw std::runtime_error("No se pudo aplicar greedy meshing.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_LOW_SPEC_CAPTURE", captureChecked ? L"1" : L"0"))
            throw std::runtime_error("No se pudo configurar la medicion.");
        // Reserve the process watcher before starting; never hide an unwatched launcher.
        if (!SetTimer(hwnd, ID_TIMER, 1000, nullptr)) {
            error(hwnd,L"No se pudo iniciar el monitor del juego.");
            return;
        }
        STARTUPINFOW si{}; si.cb = sizeof(si); PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) {
            const auto code=GetLastError();
            KillTimer(hwnd,ID_TIMER);
            const auto message=L"No se pudo iniciar el juego. Error de Windows: "+std::to_wstring(code)+L". Revisa el EXE y sus dependencias.";
            error(hwnd,message.c_str()); return;
        }
        CloseHandle(pi.hThread); gameProcess = pi.hProcess;
        EnableWindow(play,FALSE);
        ShowWindow(hwnd, SW_HIDE);
    } catch (const std::exception&) { error(hwnd, L"No se pudo preparar el juego. Comprueba permisos y cierra otras instancias."); }
}
HWND control(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, int x,int y,int w,int h,int id=0) {
    DWORD flags = style;
    if (lstrcmpW(cls,L"BUTTON")==0)
        flags = (flags & ~0x0fUL) | BS_OWNERDRAW;
    else if (lstrcmpW(cls,L"COMBOBOX")==0)
        flags |= CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
    HWND c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|flags,x,y,w,h,parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(c) SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);
    return c;
}

bool isToggleId(int id) {
    return id==ID_NATIVE_GUI || id==ID_GREEDY || id==ID_CAPTURE || id==ID_PERFORMANCE;
}
bool toggleValue(int id) {
    switch(id) {
    case ID_NATIVE_GUI: return nativeGuiChecked;
    case ID_GREEDY: return greedyChecked;
    case ID_CAPTURE: return captureChecked;
    case ID_PERFORMANCE: return performanceChecked;
    default: return false;
    }
}
void setToggleValue(HWND parent, int id, bool value) {
    switch(id) {
    case ID_NATIVE_GUI: nativeGuiChecked=value; break;
    case ID_GREEDY: greedyChecked=value; break;
    case ID_CAPTURE: captureChecked=value; break;
    case ID_PERFORMANCE: performanceChecked=value; break;
    }
    HWND controlWindow = GetDlgItem(parent,id);
    if(controlWindow) InvalidateRect(controlWindow,nullptr,TRUE);
}
void roundedRect(HDC dc,const RECT& r,COLORREF fill,COLORREF edge,int radius=12) {
    HBRUSH brush=CreateSolidBrush(fill);
    HPEN pen=CreatePen(PS_SOLID,1,edge);
    HGDIOBJ oldBrush=SelectObject(dc,brush);
    HGDIOBJ oldPen=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    SelectObject(dc,oldBrush);
    SelectObject(dc,oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}
void drawLauncherSurface(HDC dc,HWND hwnd) {
    RECT client{};
    GetClientRect(hwnd,&client);
    FillRect(dc,&client,backgroundBrush);

    const RECT profileCard{24,100,736,244};
    const RECT optionsCard{24,260,372,500};
    const RECT displayCard{388,260,736,500};
    roundedRect(dc,profileCard,PANEL,BORDER,16);
    roundedRect(dc,optionsCard,PANEL,BORDER,16);
    roundedRect(dc,displayCard,PANEL,BORDER,16);

    RECT logo{24,22,70,68};
    roundedRect(dc,logo,ACCENT,ACCENT,13);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,RGB(13,25,31));
    HGDIOBJ oldFont=SelectObject(dc,sectionFont ? sectionFont : normalFont);
    DrawTextW(dc,L"OC",-1,&logo,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,oldFont);

    RECT topAccent{24,84,736,86};
    HBRUSH accentBrush=CreateSolidBrush(ACCENT);
    FillRect(dc,&topAccent,accentBrush);
    DeleteObject(accentBrush);

    RECT profileAccent{42,114,46,134};
    HBRUSH edgeBrush=CreateSolidBrush(ACCENT);
    FillRect(dc,&profileAccent,edgeBrush);
    DeleteObject(edgeBrush);
}
void drawOwnerButton(const DRAWITEMSTRUCT& item) {
    const int id=GetDlgCtrlID(item.hwndItem);
    RECT r=item.rcItem;
    const bool disabled=(item.itemState&ODS_DISABLED)!=0;
    const bool pressed=(item.itemState&ODS_SELECTED)!=0;
    const bool hot=(item.itemState&ODS_HOTLIGHT)!=0;
    const bool toggle=isToggleId(id);
    const bool checked=toggleValue(id);
    COLORREF fill=PANEL_ALT,edge=BORDER,ink=TEXT;

    if(toggle) {
        fill=disabled?RGB(24,30,40):(hot?RGB(36,50,67):PANEL_ALT);
        edge=disabled?RGB(39,48,61):BORDER;
        roundedRect(item.hDC,r,fill,edge,9);

        RECT label=r;
        label.left+=15;
        label.right-=68;
        SetBkMode(item.hDC,TRANSPARENT);
        SetTextColor(item.hDC,disabled?MUTED:TEXT_SOFT);
        HGDIOBJ oldFont=SelectObject(item.hDC,normalFont);
        const int length=GetWindowTextLengthW(item.hwndItem);
        std::vector<wchar_t> text(static_cast<std::size_t>(length)+1);
        GetWindowTextW(item.hwndItem,text.data(),length+1);
        DrawTextW(item.hDC,text.data(),-1,&label,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        SelectObject(item.hDC,oldFont);

        RECT track{r.right-51,r.top+(r.bottom-r.top-20)/2,r.right-17,r.top+(r.bottom-r.top+20)/2};
        roundedRect(item.hDC,track,checked?ACCENT:RGB(65,78,96),checked?ACCENT:RGB(65,78,96),18);
        const int cy=(track.top+track.bottom)/2;
        const int cx=checked?track.right-10:track.left+10;
        HBRUSH knob=CreateSolidBrush(checked?RGB(18,43,42):RGB(232,238,245));
        HPEN knobPen=CreatePen(PS_SOLID,1,checked?RGB(18,43,42):RGB(232,238,245));
        HGDIOBJ oldBrush=SelectObject(item.hDC,knob);
        HGDIOBJ oldPen=SelectObject(item.hDC,knobPen);
        Ellipse(item.hDC,cx-7,cy-7,cx+7,cy+7);
        SelectObject(item.hDC,oldBrush);
        SelectObject(item.hDC,oldPen);
        DeleteObject(knob);
        DeleteObject(knobPen);
    } else {
        const bool primary=id==ID_PLAY;
        if(primary) {
            fill=disabled?RGB(55,79,78):(pressed?RGB(55,164,139):(hot?ACCENT_HOVER:ACCENT));
            edge=fill;
            ink=RGB(13,30,31);
        } else {
            fill=disabled?RGB(28,35,46):(pressed?RGB(35,49,65):(hot?RGB(42,58,76):PANEL_ALT));
            edge=disabled?RGB(39,48,61):BORDER;
            ink=disabled?MUTED:TEXT;
        }
        roundedRect(item.hDC,r,fill,edge,10);
        SetBkMode(item.hDC,TRANSPARENT);
        SetTextColor(item.hDC,ink);
        HGDIOBJ oldFont=SelectObject(item.hDC,buttonFont ? buttonFont : normalFont);
        int len=GetWindowTextLengthW(item.hwndItem);
        std::vector<wchar_t> text(static_cast<std::size_t>(len)+1);
        GetWindowTextW(item.hwndItem,text.data(),len+1);
        RECT label=r;
        DrawTextW(item.hDC,text.data(),-1,&label,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        SelectObject(item.hDC,oldFont);
    }
    if((item.itemState&ODS_FOCUS)!=0) {
        RECT focus=r;
        InflateRect(&focus,-5,-5);
        DrawFocusRect(item.hDC,&focus);
    }
}
void drawOwnerCombo(const DRAWITEMSTRUCT& item) {
    RECT r=item.rcItem;
    const int count=static_cast<int>(SendMessageW(item.hwndItem,CB_GETCOUNT,0,0));
    int index=static_cast<int>(item.itemID);
    const bool editPart=(item.itemState&ODS_COMBOBOXEDIT)!=0;
    if(index<0 || index>=count) index=static_cast<int>(SendMessageW(item.hwndItem,CB_GETCURSEL,0,0));

    if(editPart) {
        roundedRect(item.hDC,r,PANEL_ALT,BORDER,8);
    } else {
        const COLORREF fill=(item.itemState&ODS_SELECTED)?RGB(43,59,77):PANEL_ALT;
        HBRUSH brush=CreateSolidBrush(fill);
        FillRect(item.hDC,&r,brush);
        DeleteObject(brush);
    }

    if(index>=0 && index<count) {
        const LRESULT length=SendMessageW(item.hwndItem,CB_GETLBTEXTLEN,index,0);
        if(length>=0 && length<256) {
            std::vector<wchar_t> text(static_cast<std::size_t>(length)+1);
            SendMessageW(item.hwndItem,CB_GETLBTEXT,index,reinterpret_cast<LPARAM>(text.data()));
            RECT label=r;
            label.left+=13;
            if(editPart) label.right-=38;
            SetBkMode(item.hDC,TRANSPARENT);
            SetTextColor(item.hDC,TEXT);
            HGDIOBJ oldFont=SelectObject(item.hDC,normalFont);
            DrawTextW(item.hDC,text.data(),-1,&label,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            SelectObject(item.hDC,oldFont);
        }
    }
    if(editPart) {
        SetBkMode(item.hDC,TRANSPARENT);
        SetTextColor(item.hDC,MUTED);
        HGDIOBJ oldFont=SelectObject(item.hDC,normalFont);
        RECT arrow=r;
        arrow.left=arrow.right-31;
        DrawTextW(item.hDC,L"v",-1,&arrow,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(item.hDC,oldFont);
    }
}
LRESULT CALLBACK wndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        normalFont=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        titleFont=CreateFontW(-29,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        sectionFont=CreateFontW(-17,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        buttonFont=CreateFontW(-15,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");

        HWND title=control(hwnd,L"STATIC",L"OPTICRAFT LITE",0,86,19,390,38,ID_TITLE);
        SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
#if defined(PC_RETRO_XP_PROBE)
        control(hwnd,L"STATIC",L"XP EXPERIMENTAL  |  D3D9",0,88,54,390,22,ID_SUBTITLE);
        control(hwnd,L"STATIC",L"COMPATIBILIDAD RETRO",SS_RIGHT,590,29,145,30,ID_VERSION);
#else
        control(hwnd,L"STATIC",L"LOW-SPEC EDITION  |  CONFIGURACION RAPIDA",0,88,54,420,22,ID_SUBTITLE);
        control(hwnd,L"STATIC",L"v0.13.7  |  D3D9",SS_RIGHT,590,29,145,30,ID_VERSION);
#endif

        HWND profileHeading=control(hwnd,L"STATIC",L"Perfil de rendimiento",0,54,114,300,26,ID_PROFILE_HEADING);
        SendMessageW(profileHeading,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont),TRUE);
        control(hwnd,L"STATIC",L"Elige el punto de partida para tu equipo.",0,54,142,280,20,ID_PROFILE_LABEL);

        selector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,46,168,272,160,ID_PROFILE);
        SendMessageW(selector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Automatico"));
        for(auto& p:lowSpec::profiles)
            SendMessageW(selector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(widen(p.name).c_str()));

        summary=control(hwnd,L"STATIC",L"",0,350,151,356,67,ID_SUMMARY);
        lowSpec::Preferences prefs;
        try { std::ifstream preference(root()/L"low-spec-profile.txt"); prefs=lowSpec::readPreferences(preference); } catch (...) {}
        SendMessageW(selector,CB_SETCURSEL,lowSpec::profileComboIndex(prefs.profile),0);

        nativeGuiChecked=prefs.nativeGui;
        greedyChecked=prefs.greedy;
        captureChecked=prefs.capture;
        performanceChecked=prefs.performance;

        nativeGui=control(hwnd,L"BUTTON",L"Interfaz nitida (experimental)",WS_TABSTOP,46,316,302,37,ID_NATIVE_GUI);
        greedy=control(hwnd,L"BUTTON",L"Fusion de caras (greedy, experimental)",WS_TABSTOP,46,359,302,37,ID_GREEDY);
        capture=control(hwnd,L"BUTTON",L"Registrar FPS y memoria (CSV)",WS_TABSTOP,46,402,302,37,ID_CAPTURE);
        performance=control(hwnd,L"BUTTON",L"Sin limite de FPS",WS_TABSTOP,46,445,302,37,ID_PERFORMANCE);

        HWND advancedHeading=control(hwnd,L"STATIC",L"Ajustes avanzados",0,54,278,280,28,ID_ADVANCED_HEADING);
        SendMessageW(advancedHeading,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont),TRUE);
        HWND displayHeading=control(hwnd,L"STATIC",L"Pantalla",0,418,278,280,28,ID_DISPLAY_HEADING);
        SendMessageW(displayHeading,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont),TRUE);

        control(hwnd,L"STATIC",L"Distancia de vision",0,418,321,280,21,ID_DISTANCE_LABEL);
        distanceSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,410,344,300,150,ID_DISTANCE);
        for(const wchar_t* label:{L"Segun perfil",L"32 bloques",L"48 bloques",L"64 bloques"})
            SendMessageW(distanceSelector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
        int distanceIndex=0;
        for(std::size_t i=0;i<lowSpec::distanceChoices.size();++i)
            if(lowSpec::distanceChoices[i]==prefs.distance) distanceIndex=static_cast<int>(i);
        SendMessageW(distanceSelector,CB_SETCURSEL,distanceIndex,0);

        control(hwnd,L"STATIC",L"Ventana inicial",0,418,406,280,21,ID_WINDOW_LABEL);
        windowSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,410,429,300,180,ID_WINDOW);
        for(const auto& choice:lowSpec::windowChoices) {
            const std::wstring label=choice.width?std::to_wstring(choice.width)+L" x "+std::to_wstring(choice.height):L"Segun perfil";
            SendMessageW(windowSelector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        }
        SendMessageW(windowSelector,CB_SETCURSEL,prefs.window,0);

        MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
        const std::uint64_t ram=GlobalMemoryStatusEx(&memory)?memory.ullTotalPhys/(1024ull*1024ull):0;
        SYSTEM_INFO info{}; GetSystemInfo(&info);
        recommendedProfile=lowSpec::recommendProfile(ram,info.dwNumberOfProcessors);
        std::wstring advice=(ram?std::to_wstring(ram)+L" MiB RAM":L"RAM desconocida");
        advice+=L"  |  "+std::to_wstring(info.dwNumberOfProcessors)+L" hilos";
        advice+=L"  |  Automatico: "+widen(lowSpec::profiles[recommendedProfile].name);
        HWND adviceLabel=control(hwnd,L"STATIC",advice.c_str(),0,350,210,356,24,ID_ADVICE);
        SendMessageW(adviceLabel,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);
        updateSummary();

        status=control(hwnd,L"STATIC",L"Tus mundos y cuentas se conservan.",0,28,548,440,24,ID_STATUS);
        control(hwnd,L"STATIC",L"LISTO PARA JUGAR",0,28,578,300,18,ID_FOOTER);
        control(hwnd,L"BUTTON",L"ABRIR CARPETA",WS_TABSTOP,410,574,128,48,ID_FOLDER);
        play=control(hwnd,L"BUTTON",L"JUGAR",BS_DEFPUSHBUTTON|WS_TABSTOP,550,574,186,48,ID_PLAY);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc=reinterpret_cast<HDC>(wp);
        const int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));
        COLORREF ink=TEXT_SOFT;
        if(id==ID_TITLE) ink=TEXT;
        else if(id==ID_SUBTITLE || id==ID_PROFILE_LABEL || id==ID_DISTANCE_LABEL ||
                id==ID_WINDOW_LABEL || id==ID_ADVICE || id==ID_FOOTER) ink=MUTED;
        else if(id==ID_PROFILE_HEADING || id==ID_ADVANCED_HEADING || id==ID_DISPLAY_HEADING) ink=TEXT;
        else if(id==ID_SUMMARY || id==ID_STATUS) ink=TEXT_SOFT;
        else if(id==ID_VERSION) ink=ACCENT;
        SetTextColor(dc,ink);
        const bool onCard = id==ID_PROFILE_HEADING || id==ID_PROFILE_LABEL || id==ID_SUMMARY ||
            id==ID_ADVANCED_HEADING || id==ID_DISPLAY_HEADING || id==ID_DISTANCE_LABEL ||
            id==ID_WINDOW_LABEL || id==ID_ADVICE;
        SetBkMode(dc,OPAQUE);
        SetBkColor(dc,onCard?PANEL:BG);
        return reinterpret_cast<LRESULT>(onCard?cardBrush:backgroundBrush);
    }
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT: {
        HDC dc=reinterpret_cast<HDC>(wp);
        SetTextColor(dc,TEXT);
        SetBkColor(dc,PANEL_ALT);
        SetBkMode(dc,OPAQUE);
        return reinterpret_cast<LRESULT>(panelBrush);
    }
    case WM_ERASEBKGND: {
        RECT r; GetClientRect(hwnd,&r);
        FillRect(reinterpret_cast<HDC>(wp),&r,backgroundBrush);
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(hwnd,&ps);
        drawLauncherSurface(dc,hwnd);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_DRAWITEM: {
        const auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if(item->CtlType==ODT_BUTTON) {
            drawOwnerButton(*item);
            return TRUE;
        }
        if(item->CtlType==ODT_COMBOBOX) {
            drawOwnerCombo(*item);
            return TRUE;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    case WM_MEASUREITEM: {
        auto* item=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if(item->CtlType==ODT_COMBOBOX) {
            item->itemHeight=31;
            return TRUE;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    case WM_SYSCOLORCHANGE:
        InvalidateRect(hwnd,nullptr,TRUE);
        return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_COMMAND: {
        const int id=LOWORD(wp);
        const int notification=HIWORD(wp);
        if(id==ID_PROFILE && notification==CBN_SELCHANGE) updateSummary();
        if((id==ID_DISTANCE || id==ID_WINDOW) && notification==CBN_SELCHANGE) updateSummary();
        if(notification==BN_CLICKED && isToggleId(id)) {
            setToggleValue(hwnd,id,!toggleValue(id));
            if(id==ID_PERFORMANCE) updateSummary();
            return 0;
        }
        if(id==ID_FOLDER && notification==BN_CLICKED) {
            try {
                if(reinterpret_cast<INT_PTR>(ShellExecuteW(hwnd,L"open",root().c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                    error(hwnd,L"No se pudo abrir la carpeta del juego.");
            } catch (...) { error(hwnd,L"No se pudo localizar la carpeta del juego."); }
            return 0;
        }
        if(id==ID_PLAY && notification==BN_CLICKED) launch(hwnd);
        return 0;
    }
    case WM_TIMER:
        if(wp==ID_TIMER && gameProcess && WaitForSingleObject(gameProcess,0)==WAIT_OBJECT_0) {
            DWORD code=0; const bool known=GetExitCodeProcess(gameProcess,&code)!=0;
            CloseHandle(gameProcess); gameProcess=nullptr; KillTimer(hwnd,ID_TIMER);
            EnableWindow(play,TRUE);
            const std::wstring message=!known ? L"Juego cerrado; codigo no disponible." :
                code==0 ? L"Juego cerrado. Puedes elegir otro perfil." : L"Juego cerrado con codigo "+std::to_wstring(code)+L".";
            SetWindowTextW(status,message.c_str());
            ShowWindow(hwnd,SW_SHOW); SetForegroundWindow(hwnd);
        } return 0;
    case WM_CLOSE:
        if(gameProcess) return 0;
        return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_DESTROY:
        if(gameProcess) CloseHandle(gameProcess);
        if(normalFont) DeleteObject(normalFont);
        if(titleFont) DeleteObject(titleFont);
        if(sectionFont) DeleteObject(sectionFont);
        if(buttonFont) DeleteObject(buttonFont);
        PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int show) {
    if (args && std::string(args)=="--self-test") {
        std::stringstream saved;
        lowSpec::Preferences p{3,true,false,true,false,48,1};
        lowSpec::writePreferences(saved,p);
        const auto q=lowSpec::readPreferences(saved);
        lowSpec::Preferences automatic;
        std::stringstream automaticSaved;
        lowSpec::writePreferences(automaticSaved,automatic);
        const auto automaticRoundTrip=lowSpec::readPreferences(automaticSaved);
        return q.profile==3 && q.nativeGui && !q.greedy && q.capture && !q.performance && q.distance==48 && q.window==1 &&
            lowSpec::effectiveWindow(lowSpec::profiles[3],q.window).width==320 &&
            lowSpec::effectiveProfile(lowSpec::profiles[3],q.distance).distance==48 &&
            lowSpec::recommendProfile(512,2)==3 &&
            automaticRoundTrip.profile==lowSpec::automaticProfile &&
            lowSpec::resolveProfileSelection(automaticRoundTrip.profile,2)==2 &&
            lowSpec::profileOptions(lowSpec::profiles[3]).at("fpsLimit")=="2" ? 0 : 1;
    }
    // A second launcher cannot rewrite the same settings while a game is running.
    HANDLE mutex = CreateMutexW(nullptr,FALSE,L"Local\\OptiCraftLowSpecLauncher");
    if (!mutex) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(mutex); return 1; }
    backgroundBrush=CreateSolidBrush(BG);
    cardBrush=CreateSolidBrush(PANEL);
    panelBrush=CreateSolidBrush(PANEL_ALT);
    WNDCLASSW wc{}; wc.lpfnWndProc=wndProc; wc.hInstance=instance; wc.lpszClassName=L"OptiCraftLowSpecLauncher"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=backgroundBrush;
    if(!RegisterClassW(&wc)) { DeleteObject(backgroundBrush); DeleteObject(cardBrush); DeleteObject(panelBrush); CloseHandle(mutex); return 1; }
    RECT r{0,0,760,650}; AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);
    HWND w=CreateWindowExW(0,wc.lpszClassName,L"OptiCraft Lite",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!w) { DeleteObject(backgroundBrush); DeleteObject(cardBrush); DeleteObject(panelBrush); CloseHandle(mutex); return 1; }
    ShowWindow(w,show); MSG msg; int result; while((result=GetMessageW(&msg,nullptr,0,0))>0) { if(!IsDialogMessageW(w,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
    DeleteObject(backgroundBrush);
    DeleteObject(cardBrush);
    DeleteObject(panelBrush);
    CloseHandle(mutex);
    return result<0 ? 1 : static_cast<int>(msg.wParam);
}
