std::vector<std::wstring> loadUserProfiles() {
    std::vector<std::wstring> values;
    try {
        std::ifstream in(root()/L"launcher-users.txt",std::ios::binary);
        std::string lineText;
        while(std::getline(in,lineText) && values.size()<32) {
            if(!lineText.empty() && lineText.back()=='\r') lineText.pop_back();
            auto name=widen(lineText.c_str());
            if(name.empty()) continue;
            if(std::find(values.begin(),values.end(),name)==values.end()) values.push_back(name);
        }
    } catch(...) {}
    if(values.empty()) values.push_back(L"Franco");
    return values;
}
void saveUserProfiles() {
    try {
        const auto path=root()/L"launcher-users.txt";
        const auto temp=root()/L"launcher-users.tmp";
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);
        for(const auto& name:userProfiles) out<<utf8(name)<<"\n";
        out.close();
        if(out) MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    } catch(...) {}
    try { std::ofstream out(root()/L"launcher-user-index.txt",std::ios::trunc); out<<selectedUser<<"\n"; } catch(...) {}
}
void configureComboDropDown(HWND combo,int itemHeight,int maxVisible) {
    if(!combo) return;
    const int count=static_cast<int>(SendMessageW(combo,CB_GETCOUNT,0,0));
    if(count<=0) return;
    const int visible=std::max(1,std::min(count,maxVisible));
    // Set both the visible-item floor and physical popup height. The second
    // message also covers older Windows versions that ignore CB_SETMINVISIBLE.
    SendMessageW(combo,CB_SETMINVISIBLE,static_cast<WPARAM>(visible),0);
    SendMessageW(combo,CB_SETDROPPEDHEIGHT,static_cast<WPARAM>(visible*itemHeight),0);
}
bool validMinecraftUsername(const std::wstring& name) {
    if(name.size()<3 || name.size()>16) return false;
    for(const wchar_t ch:name) {
        const bool letter=(ch>=L'a'&&ch<=L'z')||(ch>=L'A'&&ch<=L'Z');
        const bool digit=ch>=L'0'&&ch<=L'9';
        if(!letter&&!digit&&ch!=L'_') return false;
    }
    return true;
}
void updateUserSelector() {
    if(!userSelector) return;
    SendMessageW(userSelector,CB_RESETCONTENT,0,0);
    for(const auto& name:userProfiles) SendMessageW(userSelector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
    if(selectedUser<0 || selectedUser>=static_cast<int>(userProfiles.size())) selectedUser=0;
    SendMessageW(userSelector,CB_SETCURSEL,selectedUser,0);
    configureComboDropDown(userSelector,54,8);
    if(deleteUserButton) EnableWindow(deleteUserButton,userProfiles.size()>1);
}
void loadSelectedUserIndex() {
    selectedUser=0;
    try { std::ifstream in(root()/L"launcher-user-index.txt"); int value=-1; if(in>>value && value>=0 && value<static_cast<int>(userProfiles.size())) selectedUser=value; } catch(...) {}
}
void showErrorOrStatus(const wchar_t* text) {
    if(status) SetWindowTextW(status,text);
}

int selectedProfileSetting() {
    if(!graphicsSelector) return lowSpec::automaticProfile;
    const LRESULT n=SendMessageW(graphicsSelector,CB_GETCURSEL,0,0);
    return n>=0 && n<=static_cast<LRESULT>(lowSpec::profiles.size())
        ? lowSpec::profileSettingFromComboIndex(static_cast<int>(n))
        : lowSpec::automaticProfile;
}
int selection() { return lowSpec::resolveProfileSelection(selectedProfileSetting(),recommendedProfile); }
int selectedDistance() {
    if(!distanceSelector) return 0;
    const auto n=SendMessageW(distanceSelector,CB_GETCURSEL,0,0);
    return n>=0 && n<static_cast<LRESULT>(lowSpec::distanceChoices.size())
        ? lowSpec::distanceChoices[static_cast<std::size_t>(n)] : 0;
}
int selectedWindow() {
    if(!windowSelector) return 0;
    const auto n=SendMessageW(windowSelector,CB_GETCURSEL,0,0);
    return n>=0 && n<static_cast<LRESULT>(lowSpec::windowChoices.size())?static_cast<int>(n):0;
}
void updateSummary() {
    const int active=selection();
    const auto p=lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[active],selectedDistance()),selectedWindow());
    std::wstring text;
    if(selectedProfileSetting()==lowSpec::automaticProfile) text=L"Automático → "+widen(lowSpec::profiles[active].name)+L"\r\n";
    else text=L"Perfil manual: "+widen(lowSpec::profiles[active].name)+L"\r\n";
    text+=std::to_wstring(p.width)+L" × "+std::to_wstring(p.height)+L"  |  "+std::to_wstring(p.distance)+L" bloques\r\n";
    text+=p.detail?L"Calidad equilibrada y animaciones activas.":p.animation?L"Efectos reducidos y animaciones activas.":L"Efectos y animaciones reducidos.";
    text+=performanceChecked?L"\r\nLímite de FPS desactivado.":L"\r\nLímite del motor: 40 FPS.";
    if(summary) SetWindowTextW(summary,text.c_str());
    if(nativeGui) EnableWindow(nativeGui,active>=2);
    if(greedy) EnableWindow(greedy,active>=2);
}
void setToggleValue(HWND parent,int id,bool value) {
    switch(id) {
    case ID_NATIVE_GUI:nativeGuiChecked=value;break;
    case ID_GREEDY:greedyChecked=value;break;
    case ID_CAPTURE:captureChecked=value;break;
    case ID_PERFORMANCE:performanceChecked=value;break;
    }
    HWND control=GetDlgItem(parent,id); if(control) InvalidateRect(control,nullptr,TRUE);
}
bool toggleValue(int id) {
    switch(id) {
    case ID_NATIVE_GUI:return nativeGuiChecked;
    case ID_GREEDY:return greedyChecked;
    case ID_CAPTURE:return captureChecked;
    case ID_PERFORMANCE:return performanceChecked;
    default:return false;
    }
}
bool isToggleId(int id) { return id==ID_NATIVE_GUI||id==ID_GREEDY||id==ID_CAPTURE||id==ID_PERFORMANCE; }

HWND control(HWND parent,const wchar_t* cls,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0) {
    DWORD flags=style,exStyle=0;
    if(lstrcmpW(cls,L"BUTTON")==0) flags=(flags&~0x0fUL)|BS_OWNERDRAW;
    else if(lstrcmpW(cls,L"COMBOBOX")==0) {
        flags|=CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|CBS_NOINTEGRALHEIGHT;
    } else if(lstrcmpW(cls,L"STATIC")==0) {
        flags=(flags&~SS_TYPEMASK)|SS_OWNERDRAW;
        exStyle=WS_EX_TRANSPARENT;
    }
    HWND c=CreateWindowExW(exStyle,cls,text,WS_CHILD|WS_VISIBLE|flags,x,y,w,h,parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(c) {
        SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);
        if(lstrcmpW(cls,L"COMBOBOX")==0) SetWindowTheme(c,L"",L"");
    }
    return c;
}
void addComboItem(HWND combo,const wchar_t* text) { SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text)); }
void showControl(HWND controlHandle,bool show) { if(controlHandle) ShowWindow(controlHandle,show?SW_SHOW:SW_HIDE); }

void savePreferences(const fs::path& dir,const lowSpec::Preferences& prefs) {
    const auto temp=dir/L"low-spec-profile.tmp";
    const auto path=dir/L"low-spec-profile.txt";
    std::ofstream out(temp,std::ios::trunc);
    if(!out) throw std::runtime_error("No se pudieron guardar las preferencias.");
    lowSpec::writePreferences(out,prefs); out.close();
    if(!out||!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        std::error_code ec; fs::remove(temp,ec);
        throw std::runtime_error("No se pudieron guardar las preferencias del launcher.");
    }
}
void applyOptions(const fs::path& dir,const lowSpec::Profile& profile,bool fast) {
    fs::create_directories(dir);
    const auto options=dir/L"options.txt",backup=dir/L"options.low-spec.bak",temporary=dir/L"options.low-spec.tmp";
    std::string original;
    if(fs::exists(options)) {
        std::ifstream in(options,std::ios::binary);
        if(!in) throw std::runtime_error("No se pudo leer options.txt.");
        original.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
        if(in.bad()) throw std::runtime_error("Error leyendo options.txt.");
        if(!fs::exists(backup)) fs::copy_file(options,backup);
    }
    const auto merged=lowSpec::mergeOptions(original,lowSpec::profileOptions(profile,fast));
    if(merged==original) return;
    { std::ofstream out(temporary,std::ios::binary|std::ios::trunc); out<<merged; out.close();
      if(!out) throw std::runtime_error("No se pudieron guardar los ajustes."); }
    if(!MoveFileExW(temporary.c_str(),options.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        std::error_code ec; fs::remove(temporary,ec); throw std::runtime_error("No se pudo reemplazar options.txt.");
    }
}
void launch(HWND hwnd) {
    if(gameProcess) return;
    try {
        const auto dir=root(),exe=dir/L"OptiCraft.exe";
        if(!fs::is_regular_file(exe)) { error(hwnd,L"Coloca OptiCraft.exe junto al launcher."); return; }
        if(!fs::is_regular_file(dir/L"assets.pak")&&!fs::exists(dir/L"assets"/L"terrain.png")) {
            error(hwnd,L"Faltan los recursos del juego. Genera assets.pak y colócalo junto al ejecutable."); return;
        }
        if(captureChecked&&fs::exists(dir/L"low-spec-perf.csv")) {
            if(MessageBoxW(hwnd,L"Ya existe low-spec-perf.csv. La nueva captura lo reemplazará. ¿Continuar?",L"OptiCraft",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES) return;
        }
        if(selectedUser<0 || selectedUser>=static_cast<int>(userProfiles.size())) {
            error(hwnd,L"Selecciona un perfil de usuario antes de jugar."); return;
        }
        const std::wstring& selectedUsername=userProfiles[static_cast<std::size_t>(selectedUser)];
        if(!validMinecraftUsername(selectedUsername)) {
            error(hwnd,L"El nombre elegido no es válido para Minecraft. Usa entre 3 y 16 caracteres: letras, números o guion bajo (_).");
            return;
        }
        const int active=selection();
        const auto p=lowSpec::effectiveWindow(lowSpec::effectiveProfile(lowSpec::profiles[active],selectedDistance()),selectedWindow());
        const lowSpec::Preferences prefs{selectedProfileSetting(),nativeGuiChecked,greedyChecked,captureChecked,performanceChecked,selectedDistance(),selectedWindow()};
        savePreferences(dir,prefs);
        applyOptions(dir/L".minecraft",p,prefs.performance);
        // Main.cpp recognizes --username and uses it instead of username.txt.
        // Local launcher profiles therefore select the actual offline player name.
        std::wstring cmd=L"\""+exe.wstring()+L"\" --d3d9 --require-d3d9 --window-size "+
            std::to_wstring(p.width)+L"x"+std::to_wstring(p.height)+L" --username "+selectedUsername;
        if(!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_PROFILE",std::to_wstring(active).c_str())) throw std::runtime_error("No se pudo aplicar el perfil D3D9.");
        if(!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_NATIVE_GUI",active>=2&&nativeGuiChecked?L"1":L"0")) throw std::runtime_error("No se pudo aplicar la GUI nativa.");
        if(!SetEnvironmentVariableW(L"OPTICRAFT_D3D9_GREEDY",active>=2&&greedyChecked?L"1":L"0")) throw std::runtime_error("No se pudo aplicar greedy meshing.");
        if(!SetEnvironmentVariableW(L"OPTICRAFT_LOW_SPEC_CAPTURE",captureChecked?L"1":L"0")) throw std::runtime_error("No se pudo configurar la captura.");
        if(!SetTimer(hwnd,ID_TIMER,1000,nullptr)) { error(hwnd,L"No se pudo iniciar el monitor del juego."); return; }
        STARTUPINFOW si{}; si.cb=sizeof(si); PROCESS_INFORMATION pi{};
        if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)) {
            const DWORD code=GetLastError(); KillTimer(hwnd,ID_TIMER);
            const auto message=L"No se pudo iniciar el juego. Error de Windows: "+std::to_wstring(code)+L".";
            error(hwnd,message.c_str()); return;
        }
        CloseHandle(pi.hThread); gameProcess=pi.hProcess;
        EnableWindow(play,FALSE); ShowWindow(hwnd,SW_HIDE);
    } catch(const std::exception&) { error(hwnd,L"No se pudo preparar el juego. Comprueba los permisos y cierra otras instancias."); }
}

void addNewUser(HWND hwnd) {
    if(!addUserEdit) return;
    const int length=GetWindowTextLengthW(addUserEdit);
    if(length<=0||length>16) { error(hwnd,L"El nombre debe tener entre 3 y 16 caracteres."); SetFocus(addUserEdit); return; }
    std::wstring name(static_cast<std::size_t>(length)+1,L'\0');
    GetWindowTextW(addUserEdit,name.data(),length+1); name.resize(static_cast<std::size_t>(length));
    while(!name.empty()&&iswspace(name.front())) name.erase(name.begin());
    while(!name.empty()&&iswspace(name.back())) name.pop_back();
    if(!validMinecraftUsername(name)) {
        error(hwnd,L"Usa un nombre de Minecraft de 3 a 16 caracteres: solo letras A-Z, números y guion bajo (_).");
        SetFocus(addUserEdit); return;
    }
    for(const auto& existing:userProfiles) {
        const bool sameLength=existing.size()==name.size();
        const bool sameName=sameLength && std::equal(existing.begin(),existing.end(),name.begin(),
            [](wchar_t a,wchar_t b){ return std::towlower(a)==std::towlower(b); });
        if(sameName) { error(hwnd,L"Ya existe un perfil con ese nombre."); SetFocus(addUserEdit); return; }
    }
    if(userProfiles.size()>=32) { error(hwnd,L"Se alcanzó el máximo de 32 perfiles locales."); return; }
    userProfiles.push_back(name); selectedUser=static_cast<int>(userProfiles.size()-1);
    updateUserSelector(); saveUserProfiles();
    addingUser=false; showControl(addUserEdit,false); showControl(addUserSave,false); showControl(addUserCancel,false);
    showControl(userSelector,true); showControl(addUserButton,true); showControl(deleteUserButton,true);
    showErrorOrStatus((L"Perfil local seleccionado: "+name).c_str());
}
void beginAddUser(HWND hwnd) {
    if(addingUser) return;
    addingUser=true;
    showControl(userSelector,false); showControl(addUserButton,false); showControl(deleteUserButton,false);
    showControl(addUserEdit,true); showControl(addUserSave,true); showControl(addUserCancel,true);
    SetWindowTextW(addUserEdit,L""); SetFocus(addUserEdit);
}
void cancelAddUser() {
    addingUser=false;
    showControl(addUserEdit,false); showControl(addUserSave,false); showControl(addUserCancel,false);
    showControl(userSelector,true); showControl(addUserButton,true); showControl(deleteUserButton,true);
}
void deleteSelectedUser(HWND hwnd) {
    if(userProfiles.size()<=1) { info(hwnd,L"Debe quedar al menos un perfil local."); return; }
    if(MessageBoxW(hwnd,L"¿Eliminar este perfil local del selector? Esto no borra mundos ni cuentas del juego.",L"Eliminar perfil",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES) return;
    userProfiles.erase(userProfiles.begin()+selectedUser);
    if(selectedUser>=static_cast<int>(userProfiles.size())) selectedUser=static_cast<int>(userProfiles.size()-1);
    updateUserSelector(); saveUserProfiles();
    showErrorOrStatus(L"Perfil local eliminado. Tus mundos y cuentas no se modificaron.");
}
