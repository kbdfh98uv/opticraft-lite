void drawLauncherSurface(HDC dc,HWND hwnd) {
    RECT client{}; GetClientRect(hwnd,&client);
    const int w=client.right,h=client.bottom,footer=h-FOOTER_HEIGHT,bodyTop=TITLE_HEIGHT+TABS_HEIGHT;
    FillRect(dc,&client,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    RECT body{0,bodyTop,w,footer};
    if(backgroundBitmap) {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.DrawImage(backgroundBitmap,
            static_cast<int>(body.left), static_cast<int>(body.top),
            static_cast<int>(body.right-body.left), static_cast<int>(body.bottom-body.top));
        graphics.Flush(Gdiplus::FlushIntentionSync);
    } else FillRect(dc,&body,backgroundBrush);
    alphaPanel(dc,body,RGB(7,13,25),88,RGB(7,12,23),0);

    RECT header{0,0,w,TITLE_HEIGHT}; HBRUSH hb=CreateSolidBrush(HEADER); FillRect(dc,&header,hb); DeleteObject(hb);
    RECT nav{0,TITLE_HEIGHT,w,bodyTop}; HBRUSH nb=CreateSolidBrush(NAV); FillRect(dc,&nav,nb); DeleteObject(nb);
    RECT footerRect{0,footer,w,h}; HBRUSH fb=CreateSolidBrush(HEADER); FillRect(dc,&footerRect,fb); DeleteObject(fb);
    line(dc,0,TITLE_HEIGHT,w,TITLE_HEIGHT,RGB(47,55,82));
    line(dc,0,bodyTop,w,bodyTop,RGB(48,57,82));
    line(dc,0,footer,w,footer,RGB(47,55,82));

    drawGrassBlock(dc,28,17,54);
    RECT titleRect{100,15,520,70};
    drawText(dc,L"OptiCraft",titleRect,pixelFont,TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
#if defined(PC_RETRO_XP_PROBE)
    RECT versionRect{520,48,800,76}; drawText(dc,L"COMPATIBILIDAD RETRO",versionRect,normalFont,MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
#else
    RECT versionRect{520,48,800,76}; drawText(dc,L"LOW-SPEC EDITION",versionRect,normalFont,MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
#endif
    const int border=IsWindowEnabled(hwnd)?RGB(10,14,28):RGB(65,65,75);
    HPEN p=CreatePen(PS_SOLID,1,border); HGDIOBJ old=SelectObject(dc,p);
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH)); Rectangle(dc,0,0,w,h);
    SelectObject(dc,oldBrush); SelectObject(dc,old); DeleteObject(p);

    if(currentPage==Page::Home) {
        RECT card{28,bodyTop+22,w-28,bodyTop+226};
        alphaPanel(dc,card,RGB(11,17,31),148,RGB(91,111,145),14);
        const int userX=std::max(48,w/22)+16;
        drawUserIcon(dc,userX,bodyTop+43);
    } else if(currentPage==Page::Settings) {
        RECT left{28,bodyTop+18,w/2-12,footer-18};
        RECT right{w/2+12,bodyTop+18,w-28,footer-18};
        alphaPanel(dc,left,RGB(10,16,31),194,RGB(77,86,115),12);
        alphaPanel(dc,right,RGB(10,16,31),194,RGB(77,86,115),12);
    } else {
        RECT card{28,bodyTop+28,w-28,footer-24};
        alphaPanel(dc,card,RGB(10,16,31),202,RGB(77,86,115),12);
    }
}

void drawOwnerStatic(const DRAWITEMSTRUCT& item) {
    if(!item.hwndItem) return;
    const int id=GetDlgCtrlID(item.hwndItem);
    const int length=GetWindowTextLengthW(item.hwndItem);
    if(length<=0) return;
    std::vector<wchar_t> value(static_cast<std::size_t>(length)+1,L'\0');
    GetWindowTextW(item.hwndItem,value.data(),length+1);
    RECT r=item.rcItem;
    HFONT font=normalFont;
    COLORREF ink=TEXT_SOFT;
    UINT flags=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX;
    switch(id) {
    case ID_HOME_HEADING:
    case ID_SETTINGS_HEADING:
    case ID_DISPLAY_HEADING:
        font=sectionFont; ink=TEXT; break;
    case ID_USER_HINT:
        font=normalFont; ink=MUTED; break;
    case ID_GRAPHICS_LABEL:
    case ID_DISTANCE_LABEL:
    case ID_WINDOW_LABEL:
        font=buttonFont; ink=TEXT_SOFT; break;
    case ID_SUMMARY:
        font=normalFont; ink=TEXT; flags=DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX; break;
    case ID_ADVICE:
        font=normalFont; ink=MUTED; break;
    case ID_ABOUT_TEXT:
        font=normalFont; ink=TEXT_SOFT; flags=DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX; break;
    case ID_STATUS:
        font=normalFont; ink=TEXT_SOFT; break;
    default:
        font=normalFont; ink=TEXT_SOFT; break;
    }
    drawText(item.hDC,value.data(),r,font,ink,flags);
}
void drawOwnerCombo(const DRAWITEMSTRUCT& item) {
    RECT r=item.rcItem;
    const int count=static_cast<int>(SendMessageW(item.hwndItem,CB_GETCOUNT,0,0));
    int index=static_cast<int>(item.itemID);
    const bool editPart=(item.itemState&ODS_COMBOBOXEDIT)!=0;
    if(index<0||index>=count) index=static_cast<int>(SendMessageW(item.hwndItem,CB_GETCURSEL,0,0));
    HBRUSH fill=CreateSolidBrush(editPart?RGB(28,34,55):((item.itemState&ODS_SELECTED)?RGB(48,60,89):RGB(34,42,67)));
    FillRect(item.hDC,&r,fill); DeleteObject(fill);
    if(editPart) {
        HPEN pen=CreatePen(PS_SOLID,1,RGB(94,108,144)); HGDIOBJ oldP=SelectObject(item.hDC,pen);
        HGDIOBJ oldB=SelectObject(item.hDC,GetStockObject(HOLLOW_BRUSH)); RoundRect(item.hDC,r.left,r.top,r.right,r.bottom,8,8);
        SelectObject(item.hDC,oldB); SelectObject(item.hDC,oldP); DeleteObject(pen);
    }
    if(index>=0&&index<count) {
        const LRESULT len=SendMessageW(item.hwndItem,CB_GETLBTEXTLEN,index,0);
        if(len>=0&&len<256) {
            std::vector<wchar_t> text(static_cast<std::size_t>(len)+1);
            SendMessageW(item.hwndItem,CB_GETLBTEXT,index,reinterpret_cast<LPARAM>(text.data()));
            RECT label=r;
            if(GetDlgCtrlID(item.hwndItem)==ID_USER_SELECTOR) {
                drawGrassBlock(item.hDC,r.left+23,r.top+9,42); label.left+=86;
            } else label.left+=16;
            label.right-=38;
            drawText(item.hDC,text.data(),label,buttonFont,TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
    }
}
void drawOwnerButton(const DRAWITEMSTRUCT& item) {
    const int id=GetDlgCtrlID(item.hwndItem); RECT r=item.rcItem;
    const bool disabled=(item.itemState&ODS_DISABLED)!=0,pressed=(item.itemState&ODS_SELECTED)!=0,hot=(item.itemState&ODS_HOTLIGHT)!=0;
    if(id==ID_MINIMIZE||id==ID_MAXIMIZE||id==ID_CLOSE) { drawWindowGlyph(item.hDC,id,r,hot); return; }
    if(id==ID_HOME_TAB||id==ID_SETTINGS_TAB||id==ID_ABOUT_TAB) {
        HBRUSH base=CreateSolidBrush(NAV); FillRect(item.hDC,&r,base); DeleteObject(base);
        const bool active=(id==ID_HOME_TAB&&currentPage==Page::Home)||(id==ID_SETTINGS_TAB&&currentPage==Page::Settings)||(id==ID_ABOUT_TAB&&currentPage==Page::About);
        if(active) { HBRUSH b=CreateSolidBrush(RGB(23,30,56)); FillRect(item.hDC,&r,b); DeleteObject(b); }
        else if(hot) { HBRUSH b=CreateSolidBrush(RGB(25,34,57)); FillRect(item.hDC,&r,b); DeleteObject(b); }
        const COLORREF ink=active?RGB(107,190,255):TEXT_SOFT;
        drawTabIcon(item.hDC,id,r,ink);
        RECT label=r; label.left+=60;
        const wchar_t* text=id==ID_HOME_TAB?L"Inicio":id==ID_SETTINGS_TAB?L"Configuración":L"Acerca de";
        drawText(item.hDC,text,label,buttonFont,ink,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        if(active) { HBRUSH b=CreateSolidBrush(BLUE); RECT u{r.left+1,r.bottom-5,r.right-1,r.bottom}; FillRect(item.hDC,&u,b); DeleteObject(b); }
        return;
    }
    if(isToggleId(id)) {
        HBRUSH b=CreateSolidBrush(disabled?RGB(34,38,52):(hot?RGB(49,59,83):PANEL_ALT)); FillRect(item.hDC,&r,b); DeleteObject(b);
        HPEN pen=CreatePen(PS_SOLID,1,RGB(75,87,119)); HGDIOBJ oldP=SelectObject(item.hDC,pen);
        HGDIOBJ oldB=SelectObject(item.hDC,GetStockObject(HOLLOW_BRUSH)); RoundRect(item.hDC,r.left,r.top,r.right,r.bottom,9,9);
        SelectObject(item.hDC,oldB); SelectObject(item.hDC,oldP); DeleteObject(pen);
        RECT label=r; label.left+=16; label.right-=76;
        const int len=GetWindowTextLengthW(item.hwndItem); std::vector<wchar_t> text(static_cast<std::size_t>(len)+1);
        GetWindowTextW(item.hwndItem,text.data(),len+1);
        drawText(item.hDC,text.data(),label,normalFont,disabled?MUTED:TEXT_SOFT,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        RECT track{r.right-58,r.top+(r.bottom-r.top-22)/2,r.right-18,r.top+(r.bottom-r.top+22)/2};
        HBRUSH tb=CreateSolidBrush(toggleValue(id)?GREEN:RGB(81,91,116)); FillRect(item.hDC,&track,tb); DeleteObject(tb);
        const int cx=toggleValue(id)?track.right-11:track.left+11,cy=(track.top+track.bottom)/2;
        HBRUSH knob=CreateSolidBrush(RGB(245,247,252)); HGDIOBJ old=SelectObject(item.hDC,knob); Ellipse(item.hDC,cx-8,cy-8,cx+8,cy+8); SelectObject(item.hDC,old); DeleteObject(knob);
        return;
    }
    COLORREF fill=RGB(35,43,66),ink=TEXT;
    if(id==ID_PLAY) { fill=disabled?RGB(59,101,61):(hot?GREEN_HOVER:GREEN); ink=RGB(255,255,255); }
    else if(id==ID_ADD_USER||id==ID_DELETE_USER) fill=disabled?RGB(34,39,55):(hot?RGB(54,66,96):RGB(31,38,59));
    else fill=disabled?RGB(34,39,55):(pressed?RGB(31,39,61):(hot?RGB(51,61,88):RGB(33,40,64)));
    HBRUSH b=CreateSolidBrush(fill); FillRect(item.hDC,&r,b); DeleteObject(b);
    HPEN pen=CreatePen(PS_SOLID,1,id==ID_PLAY?RGB(35,112,41):RGB(87,99,132)); HGDIOBJ oldP=SelectObject(item.hDC,pen);
    HGDIOBJ oldB=SelectObject(item.hDC,GetStockObject(HOLLOW_BRUSH)); RoundRect(item.hDC,r.left,r.top,r.right,r.bottom,id==ID_PLAY?15:9,id==ID_PLAY?15:9);
    SelectObject(item.hDC,oldB); SelectObject(item.hDC,oldP); DeleteObject(pen);
    if(id==ID_ADD_USER) {
        const int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2; line(item.hDC,cx-13,cy,cx+13,cy,TEXT,4); line(item.hDC,cx,cy-13,cx,cy+13,TEXT,4); return;
    }
    if(id==ID_DELETE_USER) {
        const int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2;
        line(item.hDC,cx-12,cy-12,cx+12,cy-12,TEXT,2); line(item.hDC,cx-7,cy-17,cx+7,cy-17,TEXT,2);
        HPEN tp=CreatePen(PS_SOLID,2,TEXT); HGDIOBJ op=SelectObject(item.hDC,tp); HGDIOBJ ob=SelectObject(item.hDC,GetStockObject(HOLLOW_BRUSH)); Rectangle(item.hDC,cx-9,cy-10,cx+9,cy+15); SelectObject(item.hDC,ob); SelectObject(item.hDC,op); DeleteObject(tp);
        line(item.hDC,cx-3,cy-5,cx-3,cy+9,TEXT,1); line(item.hDC,cx+3,cy-5,cx+3,cy+9,TEXT,1); return;
    }
    if(id==ID_PLAY) {
        POINT triangle[]={
            {r.left+std::max<LONG>(28L,(r.right-r.left)/2-112L),r.top+(r.bottom-r.top)/2-18L},
            {r.left+std::max<LONG>(28L,(r.right-r.left)/2-112L),r.top+(r.bottom-r.top)/2+18L},
            {r.left+std::max<LONG>(52L,(r.right-r.left)/2-76L),r.top+(r.bottom-r.top)/2}
        };
        HBRUSH white=CreateSolidBrush(RGB(255,255,255)); HGDIOBJ old=SelectObject(item.hDC,white); Polygon(item.hDC,triangle,3); SelectObject(item.hDC,old); DeleteObject(white);
        RECT label=r; label.left=(r.left+r.right)/2-60; drawText(item.hDC,L"Jugar",label,titleFont,ink,DT_LEFT|DT_VCENTER|DT_SINGLELINE); return;
    }
    if(id==ID_SECONDARY) {
        const int len=GetWindowTextLengthW(item.hwndItem); std::vector<wchar_t> text(static_cast<std::size_t>(len)+1); GetWindowTextW(item.hwndItem,text.data(),len+1);
        drawText(item.hDC,text.data(),r,buttonFont,ink,DT_CENTER|DT_VCENTER|DT_SINGLELINE); return;
    }
    if(id==ID_FOLDER) {
        drawText(item.hDC,L"Abrir carpeta",r,buttonFont,ink,DT_CENTER|DT_VCENTER|DT_SINGLELINE); return;
    }
    if(id==ID_ADD_USER_SAVE||id==ID_ADD_USER_CANCEL) {
        const int len=GetWindowTextLengthW(item.hwndItem); std::vector<wchar_t> text(static_cast<std::size_t>(len)+1); GetWindowTextW(item.hwndItem,text.data(),len+1);
        drawText(item.hDC,text.data(),r,buttonFont,ink,DT_CENTER|DT_VCENTER|DT_SINGLELINE); return;
    }
}
