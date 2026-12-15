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
HFONT normalFont = nullptr, titleFont = nullptr;
constexpr int ID_PROFILE=100, ID_PLAY=101, ID_TIMER=102, ID_PERFORMANCE=103, ID_RECOMMEND=104, ID_DISTANCE=105, ID_WINDOW=106, ID_FOLDER=107;
int recommendedProfile=1;
std::wstring widen(const char* s) { std::wstring out; while (*s) out += static_cast<wchar_t>(*s++); return out; }
fs::path root() {
    std::vector<wchar_t> path(32768);
    DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!n || n >= path.size()) throw std::runtime_error("No se pudo localizar el launcher.");
    return fs::path(std::wstring(path.data(), n)).parent_path();
}
void error(HWND hwnd, const wchar_t* message) { MessageBoxW(hwnd, message, L"OptiCraft Lite", MB_OK | MB_ICONERROR); }
int selection() { LRESULT n = SendMessageW(selector, CB_GETCURSEL, 0, 0); return n >= 0 && n < 4 ? static_cast<int>(n) : 1; }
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
    const auto p = lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[selection()],selectedDistance()),selectedWindow());
    std::wstring s = std::to_wstring(p.width) + L" x " + std::to_wstring(p.height) + L" | " + std::to_wstring(p.distance) + L" bloques de vision\r\n";
    s += p.detail ? L"Efectos ligeros y animaciones activas." : p.animation ? L"Efectos minimos, animaciones activas." : L"Efectos y animaciones minimos.";
    s += selection() >= 2 ? L"\r\nD3D9 | Resolucion interna limitada" : L"\r\nDirect3D 9 obligatorio";
    s += performance && SendMessageW(performance,BM_GETCHECK,0,0)==BST_CHECKED ? L" | Rendimiento" : L" | 40 FPS";
    SetWindowTextW(summary, s.c_str());
    if (nativeGui) EnableWindow(nativeGui, selection() >= 2);
    if (greedy) EnableWindow(greedy, selection() >= 2);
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
        if (SendMessageW(capture,BM_GETCHECK,0,0)==BST_CHECKED && fs::exists(dir / L"low-spec-perf.csv")) {
            if (MessageBoxW(hwnd,L"Ya existe low-spec-perf.csv. Esta captura lo reemplazara. Continuar?",L"OptiCraft Lite",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES) return;
        }
        const auto p = lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[selection()],selectedDistance()),selectedWindow());
        const lowSpec::Preferences prefs{selection(), SendMessageW(nativeGui,BM_GETCHECK,0,0)==BST_CHECKED,
            SendMessageW(greedy,BM_GETCHECK,0,0)==BST_CHECKED, SendMessageW(capture,BM_GETCHECK,0,0)==BST_CHECKED,
            SendMessageW(performance,BM_GETCHECK,0,0)==BST_CHECKED,selectedDistance(),selectedWindow()};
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
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_PROFILE", std::to_wstring(selection()).c_str()))
            throw std::runtime_error("No se pudo aplicar el perfil D3D9.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_NATIVE_GUI", selection() >= 2 && SendMessageW(nativeGui,BM_GETCHECK,0,0)==BST_CHECKED ? L"1" : L"0"))
            throw std::runtime_error("No se pudo aplicar la resolucion GUI.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_GREEDY", selection() >= 2 && SendMessageW(greedy,BM_GETCHECK,0,0)==BST_CHECKED ? L"1" : L"0"))
            throw std::runtime_error("No se pudo aplicar greedy meshing.");
        if (!SetEnvironmentVariableW(L"OPTICRAFT_LOW_SPEC_CAPTURE", SendMessageW(capture,BM_GETCHECK,0,0)==BST_CHECKED ? L"1" : L"0"))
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
    HWND c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE); return c;
}
LRESULT CALLBACK wndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        normalFont=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        titleFont=CreateFontW(-30,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        HWND title=control(hwnd,L"STATIC",L"OPTICRAFT LITE",0,24,10,410,38);
        SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
#if defined(PC_RETRO_XP_PROBE)
        control(hwnd,L"STATIC",L"XP experimental | Sin audio/mando | D3D9",0,25,50,420,24);
#else
        control(hwnd,L"STATIC",L"v0.13.5  |  DirectX 9  |  x86 / SSE2",0,25,50,420,24);
#endif
        control(hwnd,L"STATIC",L"Nivel de optimizacion",0,25,76,410,22);
        selector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,25,100,400,170,ID_PROFILE);
        for (auto& p : lowSpec::profiles) SendMessageW(selector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(widen(p.name).c_str()));
        lowSpec::Preferences prefs;
        try { std::ifstream preference(root() / L"low-spec-profile.txt"); prefs=lowSpec::readPreferences(preference); } catch (...) {}
        SendMessageW(selector,CB_SETCURSEL,prefs.profile,0);
        summary=control(hwnd,L"STATIC",L"",0,25,133,405,64);
        nativeGui=control(hwnd,L"BUTTON",L"Interfaz nitida (experimental)",BS_AUTOCHECKBOX|WS_TABSTOP,25,200,400,24);
        greedy=control(hwnd,L"BUTTON",L"Fusion de caras (greedy, experimental)",BS_AUTOCHECKBOX|WS_TABSTOP,25,225,400,24);
        capture=control(hwnd,L"BUTTON",L"Registrar FPS y memoria (CSV, 30 min max.)",BS_AUTOCHECKBOX|WS_TABSTOP,25,250,400,24);
        performance=control(hwnd,L"BUTTON",L"Rendimiento (sin limitador de 40 FPS)",BS_AUTOCHECKBOX|WS_TABSTOP,25,275,400,24,ID_PERFORMANCE);
        SendMessageW(nativeGui,BM_SETCHECK,prefs.nativeGui?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(greedy,BM_SETCHECK,prefs.greedy?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(capture,BM_SETCHECK,prefs.capture?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(performance,BM_SETCHECK,prefs.performance?BST_CHECKED:BST_UNCHECKED,0);
        control(hwnd,L"STATIC",L"Distancia de vision",0,25,307,190,22);
        distanceSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,25,330,190,150,ID_DISTANCE);
        for(const wchar_t* label:{L"Segun perfil",L"32 bloques",L"48 bloques",L"64 bloques"})
            SendMessageW(distanceSelector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
        int distanceIndex=0;
        for(std::size_t i=0;i<lowSpec::distanceChoices.size();++i)
            if(lowSpec::distanceChoices[i]==prefs.distance) distanceIndex=static_cast<int>(i);
        SendMessageW(distanceSelector,CB_SETCURSEL,distanceIndex,0);
        control(hwnd,L"STATIC",L"Ventana inicial",0,230,307,195,22);
        windowSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,230,330,195,180,ID_WINDOW);
        for(const auto& choice:lowSpec::windowChoices) {
            const std::wstring label=choice.width?std::to_wstring(choice.width)+L" x "+std::to_wstring(choice.height):L"Segun perfil";
            SendMessageW(windowSelector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        }
        SendMessageW(windowSelector,CB_SETCURSEL,prefs.window,0);
        updateSummary();
        MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
        const std::uint64_t ram=GlobalMemoryStatusEx(&memory)?memory.ullTotalPhys/(1024ull*1024ull):0;
        SYSTEM_INFO info{}; GetSystemInfo(&info);
        recommendedProfile=lowSpec::recommendProfile(ram,info.dwNumberOfProcessors);
        std::wstring advice=(ram?std::to_wstring(ram)+L" MiB":L"RAM desconocida");
        advice+=L" | "+std::to_wstring(info.dwNumberOfProcessors)+L" hilos\r\nSugerido: "+widen(lowSpec::profiles[recommendedProfile].name);
        control(hwnd,L"STATIC",advice.c_str(),0,25,365,282,43);
        control(hwnd,L"BUTTON",L"Usar sugerido",BS_PUSHBUTTON|WS_TABSTOP,309,365,116,38,ID_RECOMMEND);
        play=control(hwnd,L"BUTTON",L"JUGAR",BS_DEFPUSHBUTTON|WS_TABSTOP,25,415,250,42,ID_PLAY);
        control(hwnd,L"BUTTON",L"Abrir carpeta",BS_PUSHBUTTON|WS_TABSTOP,285,415,140,42,ID_FOLDER);
        status=control(hwnd,L"STATIC",L"Tus mundos y cuentas se conservan.",0,25,467,400,25);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetTextColor(reinterpret_cast<HDC>(wp),GetSysColor(COLOR_BTNTEXT));
        SetBkColor(reinterpret_cast<HDC>(wp),GetSysColor(COLOR_BTNFACE));
        SetBkMode(reinterpret_cast<HDC>(wp),OPAQUE);
        return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
    case WM_ERASEBKGND: { RECT r; GetClientRect(hwnd,&r); FillRect(reinterpret_cast<HDC>(wp),&r,GetSysColorBrush(COLOR_BTNFACE)); return 1; }
    case WM_SYSCOLORCHANGE:
        InvalidateRect(hwnd,nullptr,TRUE);
        return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_COMMAND:
        if(LOWORD(wp)==ID_PROFILE && HIWORD(wp)==CBN_SELCHANGE) updateSummary();
        if((LOWORD(wp)==ID_DISTANCE || LOWORD(wp)==ID_WINDOW) && HIWORD(wp)==CBN_SELCHANGE) updateSummary();
        if(LOWORD(wp)==ID_PERFORMANCE && HIWORD(wp)==BN_CLICKED) updateSummary();
        if(LOWORD(wp)==ID_RECOMMEND && HIWORD(wp)==BN_CLICKED) {
            SendMessageW(selector,CB_SETCURSEL,recommendedProfile,0);
            SendMessageW(distanceSelector,CB_SETCURSEL,0,0);
            SendMessageW(windowSelector,CB_SETCURSEL,0,0);
            // A conservative recommendation never turns on experimental paths.
            SendMessageW(nativeGui,BM_SETCHECK,BST_UNCHECKED,0);
            SendMessageW(greedy,BM_SETCHECK,BST_UNCHECKED,0);
            SendMessageW(performance,BM_SETCHECK,BST_UNCHECKED,0);
            updateSummary();
        }
        if(LOWORD(wp)==ID_FOLDER && HIWORD(wp)==BN_CLICKED) {
            try {
                if(reinterpret_cast<INT_PTR>(ShellExecuteW(hwnd,L"open",root().c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                    error(hwnd,L"No se pudo abrir la carpeta del juego.");
            } catch (...) { error(hwnd,L"No se pudo localizar la carpeta del juego."); }
        }
        if(LOWORD(wp)==ID_PLAY && HIWORD(wp)==BN_CLICKED) launch(hwnd);
        return 0;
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
        return q.profile==3 && q.nativeGui && !q.greedy && q.capture && !q.performance && q.distance==48 && q.window==1 &&
            lowSpec::effectiveWindow(lowSpec::profiles[3],q.window).width==320 &&
            lowSpec::effectiveProfile(lowSpec::profiles[3],q.distance).distance==48 &&
            lowSpec::recommendProfile(512,2)==3 &&
            lowSpec::profileOptions(lowSpec::profiles[3]).at("fpsLimit")=="2" ? 0 : 1;
    }
    // A second launcher cannot rewrite the same settings while a game is running.
    HANDLE mutex = CreateMutexW(nullptr,FALSE,L"Local\\OptiCraftLowSpecLauncher");
    if (!mutex) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(mutex); return 1; }
    WNDCLASSW wc{}; wc.lpfnWndProc=wndProc; wc.hInstance=instance; wc.lpszClassName=L"OptiCraftLowSpecLauncher"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc)) { CloseHandle(mutex); return 1; }
    RECT r{0,0,450,500}; AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);
    HWND w=CreateWindowExW(0,wc.lpszClassName,L"OptiCraft Lite",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!w) { CloseHandle(mutex); return 1; }
    ShowWindow(w,show); MSG msg; int result; while((result=GetMessageW(&msg,nullptr,0,0))>0) { if(!IsDialogMessageW(w,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
    CloseHandle(mutex);
    return result<0 ? 1 : static_cast<int>(msg.wParam);
}
