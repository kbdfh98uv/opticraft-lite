void layoutControls(HWND hwnd) {
    RECT c{}; GetClientRect(hwnd,&c);
    const int w=c.right,h=c.bottom;
    const int footer=h-FOOTER_HEIGHT;
    const int bodyTop=TITLE_HEIGHT+TABS_HEIGHT;
    const int usable=std::max(300,footer-bodyTop);
    const int margin=std::max(32,w/22);
    const int tabW=std::min(260,(w-2*margin)/3);
    if(homeTab) MoveWindow(homeTab,margin,TITLE_HEIGHT,tabW,TABS_HEIGHT,TRUE);
    if(settingsTab) MoveWindow(settingsTab,margin+tabW,TITLE_HEIGHT,tabW,TABS_HEIGHT,TRUE);
    if(aboutTab) MoveWindow(aboutTab,margin+2*tabW,TITLE_HEIGHT,tabW,TABS_HEIGHT,TRUE);
    if(minimizeButton) MoveWindow(minimizeButton,w-154,18,42,48,TRUE);
    if(maximizeButton) MoveWindow(maximizeButton,w-108,18,42,48,TRUE);
    if(closeButton) MoveWindow(closeButton,w-62,18,42,48,TRUE);

    if(homeHeading) MoveWindow(homeHeading,margin+60,bodyTop+40,std::min(500,w-2*margin-60),42,TRUE);
    const int selectorY=bodyTop+122;
    const int actionW=68,actionGap=18;
    const int userComboW=std::max(300,w-2*margin-2*actionW-2*actionGap-20);
    if(userSelector) MoveWindow(userSelector,margin+12,selectorY,userComboW,66,TRUE);
    if(addUserButton) MoveWindow(addUserButton,margin+12+userComboW+actionGap,selectorY,actionW,66,TRUE);
    if(deleteUserButton) MoveWindow(deleteUserButton,margin+12+userComboW+actionGap+actionW+actionGap,selectorY,actionW,66,TRUE);
    if(addUserEdit) MoveWindow(addUserEdit,margin+12,selectorY,userComboW,66,TRUE);
    if(addUserSave) MoveWindow(addUserSave,margin+12+userComboW+actionGap,selectorY,actionW,66,TRUE);
    if(addUserCancel) MoveWindow(addUserCancel,margin+12+userComboW+actionGap+actionW+actionGap,selectorY,actionW,66,TRUE);
    if(userHint) MoveWindow(userHint,margin+18,selectorY+77,std::min(600,w-2*margin),28,TRUE);

    const int contentW=w-2*margin-24;
    const int colGap=24, leftW=std::max(330,(contentW-colGap)/2),rightX=margin+12+leftW+colGap;
    if(settingsHeading) MoveWindow(settingsHeading,margin+12,bodyTop+20,contentW,32,TRUE);
    if(graphicsLabel) MoveWindow(graphicsLabel,margin+22,bodyTop+66,leftW-30,22,TRUE);
    if(graphicsSelector) MoveWindow(graphicsSelector,margin+22,bodyTop+92,leftW-30,42,TRUE);
    if(summary) MoveWindow(summary,rightX,bodyTop+72,std::max(250,w-rightX-margin-22),80,TRUE);
    if(hardwareAdvice) MoveWindow(hardwareAdvice,rightX,bodyTop+154,std::max(250,w-rightX-margin-22),26,TRUE);
    const int toggleY=bodyTop+190;
    if(nativeGui) MoveWindow(nativeGui,margin+12,toggleY,leftW-30,43,TRUE);
    if(greedy) MoveWindow(greedy,margin+12,toggleY+51,leftW-30,43,TRUE);
    if(capture) MoveWindow(capture,margin+12,toggleY+102,leftW-30,43,TRUE);
    if(performance) MoveWindow(performance,margin+12,toggleY+153,leftW-30,43,TRUE);
    if(displayHeading) MoveWindow(displayHeading,rightX,bodyTop+205,std::max(250,w-rightX-margin-22),28,TRUE);
    if(distanceLabel) MoveWindow(distanceLabel,rightX,bodyTop+246,220,22,TRUE);
    if(distanceSelector) MoveWindow(distanceSelector,rightX,bodyTop+272,std::max(250,w-rightX-margin-22),42,TRUE);
    if(windowLabel) MoveWindow(windowLabel,rightX,bodyTop+330,220,22,TRUE);
    if(windowSelector) MoveWindow(windowSelector,rightX,bodyTop+356,std::max(250,w-rightX-margin-22),42,TRUE);

    if(aboutText) MoveWindow(aboutText,margin+28,bodyTop+50,w-2*margin-56,std::min(260,usable-70),TRUE);
    if(folderButton) MoveWindow(folderButton,margin+28,bodyTop+330,230,48,TRUE);
    if(status) MoveWindow(status,margin+4,footer+5,w-2*margin,25,TRUE);
    const int btnY=footer+35;
    const int buttonH=footer>bodyTop?75:64;
    const int secondaryW=std::min(270,std::max(210,w/4));
    const int primaryW=w-2*margin-secondaryW-22;
    if(play) MoveWindow(play,margin,btnY,primaryW,buttonH,TRUE);
    if(secondaryButton) MoveWindow(secondaryButton,margin+primaryW+22,btnY,secondaryW,buttonH,TRUE);
}
void showPage(HWND hwnd,Page page) {
    currentPage=page;
    const bool home=page==Page::Home,settings=page==Page::Settings,about=page==Page::About;
    for(HWND h:{homeHeading,userHint,userSelector,addUserButton,deleteUserButton}) showControl(h,home);
    for(HWND h:{addUserEdit,addUserSave,addUserCancel}) showControl(h,home&&addingUser);
    for(HWND h:{settingsHeading,graphicsLabel,graphicsSelector,summary,hardwareAdvice,nativeGui,greedy,capture,performance,displayHeading,distanceLabel,distanceSelector,windowLabel,windowSelector}) showControl(h,settings);
    showControl(aboutText,about); showControl(folderButton,about);
    if(secondaryButton) SetWindowTextW(secondaryButton,home?L"⚙   Opciones":L"⌂   Inicio");
    SetWindowTextW(play,L"▶   Jugar");
    if(homeTab) InvalidateRect(homeTab,nullptr,TRUE);
    if(settingsTab) InvalidateRect(settingsTab,nullptr,TRUE);
    if(aboutTab) InvalidateRect(aboutTab,nullptr,TRUE);
    updateSummary(); layoutControls(hwnd); InvalidateRect(hwnd,nullptr,TRUE);
}

void loadBackgroundResource(HINSTANCE instance) {
    if(!gdiplusToken) return;
    const HRSRC resource=FindResourceW(instance,MAKEINTRESOURCEW(IDR_LAUNCHER_BACKGROUND),RT_RCDATA);
    if(!resource) return;
    const DWORD size=SizeofResource(instance,resource);
    HGLOBAL loaded=LoadResource(instance,resource);
    const void* source=loaded?LockResource(loaded):nullptr;
    if(!source||size==0) return;
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,size);
    if(!memory) return;
    void* target=GlobalLock(memory);
    if(!target) { GlobalFree(memory); return; }
    std::memcpy(target,source,size);
    GlobalUnlock(memory);
    IStream* stream=nullptr;
    if(CreateStreamOnHGlobal(memory,TRUE,&stream)!=S_OK) { GlobalFree(memory); return; }
    backgroundStream=stream;
    backgroundBitmap=Gdiplus::Bitmap::FromStream(backgroundStream,FALSE);
    if(backgroundBitmap&&backgroundBitmap->GetLastStatus()!=Gdiplus::Ok) {
        delete backgroundBitmap; backgroundBitmap=nullptr;
    }
}
