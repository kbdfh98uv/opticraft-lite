LRESULT CALLBACK wndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_NCCALCSIZE:
        if(wp) return 0;
        return 0;
    case WM_NCPAINT: return 0;
    case WM_NCACTIVATE: return TRUE;
    case WM_NCHITTEST: {
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; RECT r{}; GetWindowRect(hwnd,&r);
        const int edge=8; const bool maxed=IsZoomed(hwnd)!=FALSE;
        if(!maxed) {
            const bool left=pt.x<r.left+edge,right=pt.x>=r.right-edge,top=pt.y<r.top+edge,bottom=pt.y>=r.bottom-edge;
            if(top&&left) return HTTOPLEFT; if(top&&right) return HTTOPRIGHT;
            if(bottom&&left) return HTBOTTOMLEFT; if(bottom&&right) return HTBOTTOMRIGHT;
            if(left) return HTLEFT; if(right) return HTRIGHT; if(top) return HTTOP; if(bottom) return HTBOTTOM;
        }
        if(pt.y<r.top+TITLE_HEIGHT && pt.x<r.right-164) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_GETMINMAXINFO: {
        auto* m=reinterpret_cast<MINMAXINFO*>(lp); m->ptMinTrackSize.x=900; m->ptMinTrackSize.y=700; return 0;
    }
    case WM_CREATE: {
        normalFont=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        titleFont=CreateFontW(-31,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        sectionFont=CreateFontW(-20,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        buttonFont=CreateFontW(-18,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
        pixelFont=CreateFontW(-43,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Consolas");

        homeTab=control(hwnd,L"BUTTON",L"Inicio",WS_TABSTOP,0,0,0,0,ID_HOME_TAB);
        settingsTab=control(hwnd,L"BUTTON",L"Configuración",WS_TABSTOP,0,0,0,0,ID_SETTINGS_TAB);
        aboutTab=control(hwnd,L"BUTTON",L"Acerca de",WS_TABSTOP,0,0,0,0,ID_ABOUT_TAB);
        minimizeButton=control(hwnd,L"BUTTON",L"",WS_TABSTOP,0,0,0,0,ID_MINIMIZE);
        maximizeButton=control(hwnd,L"BUTTON",L"",WS_TABSTOP,0,0,0,0,ID_MAXIMIZE);
        closeButton=control(hwnd,L"BUTTON",L"",WS_TABSTOP,0,0,0,0,ID_CLOSE);

        homeHeading=control(hwnd,L"STATIC",L"Selecciona un perfil:",0,0,0,0,0,ID_HOME_HEADING);
        userHint=control(hwnd,L"STATIC",L"Perfiles locales del launcher. No modifican tus cuentas ni mundos.",0,0,0,0,0,ID_USER_HINT);
        userSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,0,0,0,0,ID_USER_SELECTOR);
        userProfiles=loadUserProfiles(); loadSelectedUserIndex(); updateUserSelector(); saveUserProfiles();
        addUserButton=control(hwnd,L"BUTTON",L"+",WS_TABSTOP,0,0,0,0,ID_ADD_USER);
        deleteUserButton=control(hwnd,L"BUTTON",L"",WS_TABSTOP,0,0,0,0,ID_DELETE_USER);
        updateUserSelector();
        addUserEdit=control(hwnd,L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,0,0,0,0,150);
        addUserSave=control(hwnd,L"BUTTON",L"Guardar",WS_TABSTOP,0,0,0,0,ID_ADD_USER_SAVE);
        addUserCancel=control(hwnd,L"BUTTON",L"Cancelar",WS_TABSTOP,0,0,0,0,ID_ADD_USER_CANCEL);
        showControl(addUserEdit,false); showControl(addUserSave,false); showControl(addUserCancel,false);

        settingsHeading=control(hwnd,L"STATIC",L"Configuración gráfica",0,0,0,0,0,ID_SETTINGS_HEADING);
        graphicsLabel=control(hwnd,L"STATIC",L"Perfil de rendimiento",0,0,0,0,0,ID_GRAPHICS_LABEL);
        graphicsSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,0,0,0,0,ID_PROFILE);
        addComboItem(graphicsSelector,L"Automático");
        for(const auto& p:lowSpec::profiles) addComboItem(graphicsSelector,widen(p.name).c_str());
        configureComboDropDown(graphicsSelector,34,5);
        summary=control(hwnd,L"STATIC",L"",0,0,0,0,0,ID_SUMMARY);
        hardwareAdvice=control(hwnd,L"STATIC",L"",0,0,0,0,0,ID_ADVICE);
        nativeGui=control(hwnd,L"BUTTON",L"Interfaz nítida (experimental)",WS_TABSTOP,0,0,0,0,ID_NATIVE_GUI);
        greedy=control(hwnd,L"BUTTON",L"Fusión de caras (Greedy, experimental)",WS_TABSTOP,0,0,0,0,ID_GREEDY);
        capture=control(hwnd,L"BUTTON",L"Registrar FPS y memoria (CSV)",WS_TABSTOP,0,0,0,0,ID_CAPTURE);
        performance=control(hwnd,L"BUTTON",L"Sin límite de FPS",WS_TABSTOP,0,0,0,0,ID_PERFORMANCE);
        displayHeading=control(hwnd,L"STATIC",L"Pantalla",0,0,0,0,0,ID_DISPLAY_HEADING);
        distanceLabel=control(hwnd,L"STATIC",L"Distancia de visión",0,0,0,0,0,ID_DISTANCE_LABEL);
        distanceSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,0,0,0,0,ID_DISTANCE);
        for(const wchar_t* label:{L"Según perfil",L"32 bloques",L"48 bloques",L"64 bloques"}) addComboItem(distanceSelector,label);
        configureComboDropDown(distanceSelector,34,4);
        windowLabel=control(hwnd,L"STATIC",L"Ventana inicial",0,0,0,0,0,ID_WINDOW_LABEL);
        windowSelector=control(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,0,0,0,0,ID_WINDOW);
        for(const auto& choice:lowSpec::windowChoices) {
            const std::wstring label=choice.width?std::to_wstring(choice.width)+L" × "+std::to_wstring(choice.height):L"Según perfil";
            addComboItem(windowSelector,label.c_str());
        }
        configureComboDropDown(windowSelector,34,7);
        aboutText=control(hwnd,L"STATIC",L"OptiCraft Lite\r\n\r\nUn launcher ligero para la edición Low-Spec de OptiCraft.\r\n\r\nVersión 0.13.7\r\nMotor nativo C/C++ · Windows x86 · Direct3D 9\r\n\r\nLos perfiles locales de esta ventana son etiquetas guardadas en el launcher. Las cuentas de juego se administran por separado.",SS_LEFT,0,0,0,0,ID_ABOUT_TEXT);
        folderButton=control(hwnd,L"BUTTON",L"Abrir carpeta",WS_TABSTOP,0,0,0,0,ID_FOLDER);

        status=control(hwnd,L"STATIC",L"Listo para jugar",0,0,0,0,0,ID_STATUS);
        play=control(hwnd,L"BUTTON",L"Jugar",WS_TABSTOP,0,0,0,0,ID_PLAY);
        secondaryButton=control(hwnd,L"BUTTON",L"Opciones",WS_TABSTOP,0,0,0,0,ID_SECONDARY);

        lowSpec::Preferences prefs;
        try { std::ifstream preference(root()/L"low-spec-profile.txt"); prefs=lowSpec::readPreferences(preference); } catch(...) {}
        SendMessageW(graphicsSelector,CB_SETCURSEL,lowSpec::profileComboIndex(prefs.profile),0);
        nativeGuiChecked=prefs.nativeGui; greedyChecked=prefs.greedy; captureChecked=prefs.capture; performanceChecked=prefs.performance;
        int di=0; for(std::size_t i=0;i<lowSpec::distanceChoices.size();++i) if(lowSpec::distanceChoices[i]==prefs.distance) di=static_cast<int>(i);
        SendMessageW(distanceSelector,CB_SETCURSEL,di,0); SendMessageW(windowSelector,CB_SETCURSEL,prefs.window,0);
        MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
        const std::uint64_t ram=GlobalMemoryStatusEx(&memory)?memory.ullTotalPhys/(1024ull*1024ull):0;
        SYSTEM_INFO system{}; GetSystemInfo(&system);
        recommendedProfile=lowSpec::recommendProfile(ram,system.dwNumberOfProcessors);
        std::wstring recommendation=(ram?std::to_wstring(ram)+L" MiB RAM":L"RAM no disponible");
        recommendation+=L"   ·   "+std::to_wstring(system.dwNumberOfProcessors)+L" procesadores lógicos";
        recommendation+=L"   ·   Automático: "+widen(lowSpec::profiles[recommendedProfile].name);
        SetWindowTextW(hardwareAdvice,recommendation.c_str());

        loadBackgroundResource(GetModuleHandleW(nullptr));
        loadLauncherIcons();
        backgroundBrush=CreateSolidBrush(BG); panelBrush=CreateSolidBrush(PANEL_ALT);
        layoutControls(hwnd); showPage(hwnd,Page::Home);
        return 0;
    }
    case WM_SIZE: {
        const int width=LOWORD(lp),height=HIWORD(lp);
        if(width>0&&height>0) {
            HRGN square=CreateRectRgn(0,0,width,height);
            if(square) SetWindowRgn(hwnd,square,TRUE);
        }
        layoutControls(hwnd); InvalidateRect(hwnd,nullptr,TRUE); return 0;
    }
    case WM_COMMAND: {
        const int id=LOWORD(wp),notification=HIWORD(wp);
        if(id==ID_HOME_TAB&&notification==BN_CLICKED) { showPage(hwnd,Page::Home); return 0; }
        if(id==ID_SETTINGS_TAB&&notification==BN_CLICKED) { showPage(hwnd,Page::Settings); return 0; }
        if(id==ID_ABOUT_TAB&&notification==BN_CLICKED) { showPage(hwnd,Page::About); return 0; }
        if(id==ID_PROFILE&&notification==CBN_SELCHANGE) { updateSummary(); return 0; }
        if((id==ID_DISTANCE||id==ID_WINDOW)&&notification==CBN_SELCHANGE) { updateSummary(); return 0; }
        if(id==ID_USER_SELECTOR&&notification==CBN_SELCHANGE) {
            const LRESULT n=SendMessageW(userSelector,CB_GETCURSEL,0,0);
            if(n>=0&&n<static_cast<LRESULT>(userProfiles.size())) selectedUser=static_cast<int>(n);
            saveUserProfiles(); showErrorOrStatus((L"Perfil local seleccionado: "+userProfiles[selectedUser]).c_str()); return 0;
        }
        if(notification==BN_CLICKED&&isToggleId(id)) {
            setToggleValue(hwnd,id,!toggleValue(id)); if(id==ID_PERFORMANCE) updateSummary(); return 0;
        }
        if(id==ID_ADD_USER&&notification==BN_CLICKED) { beginAddUser(hwnd); return 0; }
        if(id==ID_ADD_USER_SAVE&&notification==BN_CLICKED) { addNewUser(hwnd); return 0; }
        if(id==ID_ADD_USER_CANCEL&&notification==BN_CLICKED) { cancelAddUser(); return 0; }
        if(id==ID_DELETE_USER&&notification==BN_CLICKED) { deleteSelectedUser(hwnd); return 0; }
        if(id==ID_SECONDARY&&notification==BN_CLICKED) { showPage(hwnd,currentPage==Page::Home?Page::Settings:Page::Home); return 0; }
        if(id==ID_FOLDER&&notification==BN_CLICKED) {
            try { if(reinterpret_cast<INT_PTR>(ShellExecuteW(hwnd,L"open",root().c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32) error(hwnd,L"No se pudo abrir la carpeta del juego."); }
            catch(...) { error(hwnd,L"No se pudo localizar la carpeta del juego."); } return 0;
        }
        if(id==ID_PLAY&&notification==BN_CLICKED) { launch(hwnd); return 0; }
        if(id==ID_MINIMIZE&&notification==BN_CLICKED) { ShowWindow(hwnd,SW_MINIMIZE); return 0; }
        if(id==ID_MAXIMIZE&&notification==BN_CLICKED) { ShowWindow(hwnd,IsZoomed(hwnd)?SW_RESTORE:SW_MAXIMIZE); return 0; }
        if(id==ID_CLOSE&&notification==BN_CLICKED) { if(!gameProcess) DestroyWindow(hwnd); return 0; }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc=reinterpret_cast<HDC>(wp);
        SetTextColor(dc,TEXT_SOFT);
        SetBkColor(dc,BG);
        return reinterpret_cast<LRESULT>(backgroundBrush?backgroundBrush:GetStockObject(BLACK_BRUSH));
    }
    case WM_CTLCOLOREDIT: {
        HDC dc=reinterpret_cast<HDC>(wp); SetTextColor(dc,TEXT); SetBkColor(dc,RGB(31,39,62));
        return reinterpret_cast<LRESULT>(panelBrush);
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc=reinterpret_cast<HDC>(wp); SetTextColor(dc,TEXT); SetBkColor(dc,RGB(31,39,62));
        return reinterpret_cast<LRESULT>(panelBrush);
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps); drawLauncherSurface(dc,hwnd); EndPaint(hwnd,&ps); return 0;
    }
    case WM_DRAWITEM: {
        const auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if(item->CtlType==ODT_STATIC) { drawOwnerStatic(*item); return TRUE; }
        if(item->CtlType==ODT_BUTTON) { drawOwnerButton(*item); return TRUE; }
        if(item->CtlType==ODT_COMBOBOX) { drawOwnerCombo(*item); return TRUE; }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    case WM_MEASUREITEM: {
        auto* item=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if(item->CtlType==ODT_COMBOBOX) { item->itemHeight=(static_cast<int>(item->CtlID)==ID_USER_SELECTOR)?54:34; return TRUE; }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    case WM_TIMER:
        if(wp==ID_TIMER&&gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_OBJECT_0) {
            DWORD code=0; const bool known=GetExitCodeProcess(gameProcess,&code)!=0;
            CloseHandle(gameProcess); gameProcess=nullptr; KillTimer(hwnd,ID_TIMER); EnableWindow(play,TRUE);
            const std::wstring message=!known?L"El juego se cerró; código no disponible.":code==0?L"Juego cerrado. Puedes volver a jugar.":L"Juego cerrado con código "+std::to_wstring(code)+L".";
            SetWindowTextW(status,message.c_str()); ShowWindow(hwnd,SW_SHOW); SetForegroundWindow(hwnd);
        } return 0;
    case WM_CLOSE: if(gameProcess) return 0; return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_DESTROY:
        if(gameProcess) CloseHandle(gameProcess);
        if(backgroundBitmap) { delete backgroundBitmap; backgroundBitmap=nullptr; }
        if(backgroundStream) { backgroundStream->Release(); backgroundStream=nullptr; }
        if(settingsIconBitmap) { delete settingsIconBitmap; settingsIconBitmap=nullptr; }
        if(trashIconBitmap) { delete trashIconBitmap; trashIconBitmap=nullptr; }
        if(grassIconBitmap) { delete grassIconBitmap; grassIconBitmap=nullptr; }
        if(settingsIconStream) { settingsIconStream->Release(); settingsIconStream=nullptr; }
        if(trashIconStream) { trashIconStream->Release(); trashIconStream=nullptr; }
        if(grassIconStream) { grassIconStream->Release(); grassIconStream=nullptr; }
        if(backgroundBrush) DeleteObject(backgroundBrush); if(panelBrush) DeleteObject(panelBrush);
        if(normalFont) DeleteObject(normalFont); if(titleFont) DeleteObject(titleFont); if(sectionFont) DeleteObject(sectionFont);
        if(buttonFont) DeleteObject(buttonFont); if(pixelFont) DeleteObject(pixelFont);
        PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int show) {
    if(args&&std::string(args)=="--self-test") {
        std::stringstream saved; lowSpec::Preferences p{3,true,false,true,false,48,1};
        lowSpec::writePreferences(saved,p); const auto q=lowSpec::readPreferences(saved);
        std::stringstream automaticSaved; lowSpec::Preferences automatic; lowSpec::writePreferences(automaticSaved,automatic);
        const auto automaticRoundTrip=lowSpec::readPreferences(automaticSaved);
        return q.profile==3&&q.nativeGui&&!q.greedy&&q.capture&&!q.performance&&q.distance==48&&q.window==1&&
            lowSpec::effectiveWindow(lowSpec::profiles[3],q.window).width==320&&
            lowSpec::effectiveProfile(lowSpec::profiles[3],q.distance).distance==48&&
            lowSpec::recommendProfile(512,2)==3&&automaticRoundTrip.profile==lowSpec::automaticProfile&&
            lowSpec::resolveProfileSelection(automaticRoundTrip.profile,2)==2&&
            lowSpec::profileOptions(lowSpec::profiles[3]).at("fpsLimit")=="2"?0:1;
    }
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\OptiCraftLowSpecLauncher");
    if(!mutex) return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS) { CloseHandle(mutex); return 1; }
    Gdiplus::GdiplusStartupInput gdiplusInput;
    if(Gdiplus::GdiplusStartup(&gdiplusToken,&gdiplusInput,nullptr)!=Gdiplus::Ok) gdiplusToken=0;
    WNDCLASSW wc{}; wc.lpfnWndProc=wndProc; wc.hInstance=instance; wc.lpszClassName=L"OptiCraftLowSpecLauncher";
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if(!RegisterClassW(&wc)) { if(gdiplusToken) Gdiplus::GdiplusShutdown(gdiplusToken); CloseHandle(mutex); return 1; }
    const DWORD style=WS_POPUP|WS_THICKFRAME|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_CLIPCHILDREN;
    HWND window=CreateWindowExW(0,wc.lpszClassName,L"OptiCraft",style,CW_USEDEFAULT,CW_USEDEFAULT,1080,740,nullptr,nullptr,instance,nullptr);
    if(!window) { if(gdiplusToken) Gdiplus::GdiplusShutdown(gdiplusToken); CloseHandle(mutex); return 1; }
    ShowWindow(window,show); UpdateWindow(window);
    MSG msg{}; int result=0;
    while((result=GetMessageW(&msg,nullptr,0,0))>0) { if(!IsDialogMessageW(window,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
    if(gdiplusToken) Gdiplus::GdiplusShutdown(gdiplusToken);
    CloseHandle(mutex);
    return result<0?1:static_cast<int>(msg.wParam);
}
