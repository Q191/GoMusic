typedef struct {
    int threads,lyric,name,scale;
    WCHAR cache[MAX_PATH];
} Preferences;
extern int cfgGetInt(const char*);
extern int cfgSetInt(const char*,int);
extern int cfgGetStr(const char*,WCHAR*,int);
extern int cfgSetStr(const char*,WCHAR*);
extern int cfgSave(void);
static Preferences prefs,defaults={4,1,0,1};
static void loadPrefs(void){
    defaults.threads=4;defaults.lyric=1;defaults.name=0;defaults.scale=1;
    cfgGetStr("default_cache",defaults.cache,MAX_PATH);
    prefs.threads=cfgGetInt("threads");
    prefs.lyric=cfgGetInt("lyric");
    prefs.name=cfgGetInt("name");
    prefs.scale=cfgGetInt("scale");
    if(!cfgGetStr("cache",prefs.cache,MAX_PATH)||!prefs.cache[0])lstrcpyW(prefs.cache,defaults.cache);
    if(prefs.threads<1||prefs.threads>16||(unsigned)prefs.scale>2||(unsigned)prefs.name>1)prefs=defaults;
}
static void fillPrefs(HWND h,Preferences p){
    SetDlgItemInt(h,50,p.threads,FALSE);
    CheckDlgButton(h,51,p.lyric);
    SendDlgItemMessage(h,54,CB_SETCURSEL,p.name,0);
    SendDlgItemMessage(h,55,CB_SETCURSEL,p.scale,0);
    SetDlgItemText(h,57,p.cache);
}
static void savePrefs(HWND h){
    Preferences p={0};
    p.threads=GetDlgItemInt(h,50,NULL,FALSE);
    if(p.threads<1||p.threads>16){MessageBox(h,L"请输入 1 到 16 的线程数。",L"设置",MB_ICONWARNING);return;}
    p.lyric=IsDlgButtonChecked(h,51);
    p.name=SendDlgItemMessage(h,54,CB_GETCURSEL,0,0);
    p.scale=SendDlgItemMessage(h,55,CB_GETCURSEL,0,0);
    if(GetWindowTextLength(GetDlgItem(h,57))>=MAX_PATH){MessageBox(h,L"缓存目录路径过长。",L"设置",MB_ICONWARNING);return;}
    GetDlgItemText(h,57,p.cache,MAX_PATH);
    cfgSetInt("threads",p.threads);cfgSetInt("lyric",p.lyric);
    cfgSetInt("name",p.name);cfgSetInt("scale",p.scale);cfgSetStr("cache",p.cache);
    if(!cfgSave()){MessageBox(h,L"无法写入程序目录的配置文件。",L"设置",MB_ICONERROR);return;}
    prefs=p;CheckDlgButton(win,22,p.lyric);EndDialog(h,IDOK);
}
typedef struct {BOOL active,lyrics,canceled,onlyLyrics,started,failed,histRecorded;int progress;WCHAR result[MAX_PATH];} Job;
static Job jobs[ARRAYSIZE(songs)];
static int tab;
static BOOL running;
static void pauseQueue(void){
    running=FALSE;
    for(int i=0;i<ARRAYSIZE(jobs);i++)if(jobs[i].started){
        Job *j=&jobs[i];
        int n=mediaStatus(i,j->result);
        releaseMedia(i);j->started=FALSE;
        j->progress=n==100?100:0;
        j->failed=n<0;
    }
}
static void queueView(HWND h,BOOL tick){
    HWND table=GetDlgItem(h,20);
    int n=0,total=0,slots=prefs.threads,left=0,lyrics=0;
    double size=0;
    WCHAR b[180];
    SendMessage(table,WM_SETREDRAW,FALSE,0);
    for(int i=0;i<ARRAYSIZE(jobs);i++){
        Job *j=&jobs[i];Song *s=&songs[i];
        if(!j->active)continue;
        if(!j->failed&&!j->canceled && j->progress<100 && running && slots>0){
            slots--;
            if(!j->started){
                WCHAR dir[MAX_PATH];GetWindowText(ctl(16),dir,MAX_PATH);
                if(j->onlyLyrics)beginLyricsDownload(i,i,dir,prefs.name);
                else beginMedia(i,i,dir,prefs.name);
                j->started=TRUE;
            }
            int n=mediaStatus(i,j->result);
            if(n<0)j->failed=TRUE;else j->progress=n;
            if(n<0||n==100){releaseMedia(i);j->started=FALSE;}
        }
        BOOL done=j->progress==100;
        if(!done&&!j->canceled&&!j->failed)left++;
        if(!j->histRecorded){
            WCHAR histTitle[300];
            swprintf(histTitle,300,L"%ls - %ls",s->title,s->artist);
            if(done){j->histRecorded=TRUE;dlAddHistory(histTitle,j->onlyLyrics?L"已保存（歌词）":L"已保存",100);}
            else if(j->failed){j->histRecorded=TRUE;dlAddHistory(histTitle,j->result[0]?j->result:L"失败",j->progress);}
            else if(j->canceled){j->histRecorded=TRUE;dlAddHistory(histTitle,L"已取消",j->progress);}
        }
        if(tab==11||(tab==12&&!done))continue;
        total+=j->progress;if(!j->onlyLyrics)size+=s->mb;lyrics+=j->lyrics;
        swprintf(b,180,L"♫  %ls - %ls",prefs.name?s->artist:s->title,prefs.name?s->title:s->artist);
        if(n>=ListView_GetItemCount(table)){
            LVITEM item={.mask=LVIF_TEXT,.iItem=n,.pszText=b};
            ListView_InsertItem(table,&item);
        }else ListView_SetItemText(table,n,0,b);
        ListView_SetItemText(table,n,1,j->onlyLyrics?L"lrc":s->format);
        swprintf(b,180,L"%.2f MB",s->mb);ListView_SetItemText(table,n,2,j->onlyLyrics?L"—":b);
        swprintf(b,180,L"%d%%",j->progress);ListView_SetItemText(table,n,3,b);
        WCHAR *state=done?L"已保存":j->failed?j->result:j->canceled?L"已取消":j->started?L"下载中":L"等待中";
        ListView_SetItemText(table,n,4,state);
        n++;
    }
    if(tab==11){
        int hn=dlHistoryCount(),shown=0;
        for(int k=hn-1;k>=0&&shown<200;k--){
            WCHAR title[300],state[64];int pr=0;
            if(!dlHistoryAt(k,title,state,&pr))continue;
            swprintf(b,180,L"♫  %ls",title);
            if(shown>=ListView_GetItemCount(table)){
                LVITEM item={.mask=LVIF_TEXT,.iItem=shown,.pszText=b};
                ListView_InsertItem(table,&item);
            }else ListView_SetItemText(table,shown,0,b);
            ListView_SetItemText(table,shown,1,L"—");
            ListView_SetItemText(table,shown,2,L"—");
            swprintf(b,180,L"%d%%",pr);ListView_SetItemText(table,shown,3,b);
            ListView_SetItemText(table,shown,4,state);
            shown++;
        }
        n=shown;
    }
    while(ListView_GetItemCount(table)>n)ListView_DeleteItem(table,n);
    SendMessage(table,WM_SETREDRAW,TRUE,0);
    if(!left){running=FALSE;KillTimer(h,1);}
    SendDlgItemMessage(h,21,PBM_SETPOS,n?total/n:0,0);
    swprintf(b,180,L"共 %d 首  ·  进度 %d%%",n,n?total/n:0);
    SetDlgItemText(h,22,b);
    SetDlgItemText(h,31,running?L"暂停":L"继续");
    for(int i=30;i<=32;i++)EnableWindow(GetDlgItem(h,i),tab==10&&left);
}
static HWND hotClose;
static void closeHover(HWND h,UINT message,LPARAM point){
    RECT r;GetClientRect(h,&r);
    r.left=r.right-40;
    r.bottom=h==win?32:40;
    POINT p={(short)LOWORD(point),(short)HIWORD(point)};
    BOOL hot=message==WM_MOUSEMOVE && PtInRect(&r,p);
    if(hot==(hotClose==h))return;
    if(hot){
        TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,h,0};
        TrackMouseEvent(&track);
    }
    hotClose=hot?h:NULL;
    InvalidateRect(h,&r,FALSE);
}
static void titleBar(HWND h,HDC dc,int height,BOOL mainWindow){
    RECT r;GetClientRect(h,&r);
    int right=r.right,mid=height/2;
    r.bottom=height;
    box(dc,r,RGB(232,233,239),0);
    box(dc,(RECT){0,height-1,right,height},RGB(213,215,223),0);
    WCHAR title[96];GetWindowText(h,title,96);
    HGDIOBJ old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(32,34,45));
    r.left=14;
    if(mainWindow){
        DrawIconEx(dc,9,mid-9,LoadIcon(GetModuleHandle(NULL),MAKEINTRESOURCE(1)),18,18,0,NULL,DI_NORMAL);
        r.left=34;
    }
    DrawText(dc,title,-1,&r,DT_SINGLELINE|DT_VCENTER);
    if(mainWindow){
        sprite(dc,right-240,mid-14,0,36,120,28);
        MoveToEx(dc,right-107,mid,NULL);LineTo(dc,right-93,mid);
        HGDIOBJ brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
        int x=right-60;
        if(IsZoomed(h)){
            Rectangle(dc,x-4,mid-7,x+7,mid+4);
            box(dc,(RECT){x-7,mid-4,x+4,mid+7},RGB(232,233,239),0);
            Rectangle(dc,x-7,mid-4,x+4,mid+7);
        }else Rectangle(dc,x-6,mid-6,x+7,mid+7);
        SelectObject(dc,brush);
    }
    if(hotClose==h){
        box(dc,(RECT){right-40,0,right,height},RGB(196,43,28),0);
        SelectObject(dc,GetStockObject(WHITE_PEN));
    }
    MoveToEx(dc,right-26,mid-6,NULL);LineTo(dc,right-13,mid+7);
    MoveToEx(dc,right-26,mid+6,NULL);LineTo(dc,right-13,mid-7);
    if(hotClose==h)SelectObject(dc,GetStockObject(BLACK_PEN));
    SelectObject(dc,old);
}
static void framePanel(HWND h,int kind){
    int width=kind==201?860:kind==202?590:562;
    int height=kind==201?528:kind==202?464:442;
    int top=40;
    SetWindowLongPtr(h,GWLP_USERDATA,top);
    RECT orig,owner;GetClientRect(h,&orig);GetWindowRect(win,&owner);
    SetWindowLongPtr(h,GWL_STYLE,(GetWindowLongPtr(h,GWL_STYLE)&~(WS_CAPTION|WS_SYSMENU))|WS_CLIPCHILDREN);
    int x=(owner.left+owner.right-width)/2,y=(owner.top+owner.bottom-height)/2;
    MONITORINFO mi={sizeof mi};
    GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
    x=max(mi.rcWork.left,min(x,mi.rcWork.right-width));
    y=max(mi.rcWork.top,min(y,mi.rcWork.bottom-height));
    SetWindowPos(h,NULL,x,y,width,height,SWP_FRAMECHANGED|SWP_NOZORDER);
    SetWindowRgn(h,CreateRoundRectRgn(0,0,width+1,height+1,16,16),TRUE);
    for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
        RECT r;GetWindowRect(c,&r);MapWindowPoints(NULL,h,(POINT*)&r,2);
        int cx=MulDiv(r.right-r.left,width,orig.right);
        int cy=MulDiv(r.bottom-r.top,height-top,orig.bottom);
        int id=GetDlgCtrlID(c);
        if(kind==202 && id>=54 && id<=56)cy=140;
        MoveWindow(c,MulDiv(r.left,width,orig.right),top+MulDiv(r.top,height-top,orig.bottom),cx,cy,FALSE);
    }
}
static INT_PTR CALLBACK dialogProc(HWND h,UINT m,WPARAM w,LPARAM l){
    int id=LOWORD(w);
    switch(m){
    case WM_MOUSEMOVE:case WM_MOUSELEAVE:case WM_DESTROY:
        closeHover(h,m,l);return FALSE;
    case WM_INITDIALOG:{
        framePanel(h,l);
        SendMessage(h,WM_SETICON,ICON_SMALL,(LPARAM)LoadIcon(GetModuleHandle(NULL),MAKEINTRESOURCE(1)));
        if(l==202){
            WCHAR *items[][3]={{L"歌名 - 歌手",L"歌手 - 歌名"},{L"小（14 px）",L"标准（16 px）",L"大（18 px）"},
                {L"双语（原文 + 译文）",L"仅原文",L"仅译文"}};
            for(int i=0;i<3;i++)for(int k=0;k<3 && items[i][k];k++)
                SendDlgItemMessage(h,54+i,CB_ADDSTRING,0,(LPARAM)items[i][k]);
            fillPrefs(h,prefs);
        }else if(l==201){
            HWND table=GetDlgItem(h,20);
            ListView_SetExtendedListViewStyle(table,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
            ListView_SetBkColor(table,PAPER);ListView_SetTextBkColor(table,PAPER);
            RECT r;GetClientRect(table,&r);
            WCHAR *heads[]={L"歌曲",L"格式",L"大小",L"进度",L"状态"};
            int widths[]={43,9,13,12,23};
            for(int i=0;i<5;i++){
                LVCOLUMN col={.mask=LVCF_TEXT|LVCF_WIDTH,.pszText=heads[i],.cx=(r.right-24)*widths[i]/100};
                ListView_InsertColumn(table,i,&col);
            }
            tab=10;queueView(h,FALSE);
        }
        return TRUE;
    }
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        FillRect(dc,&ps.rcPaint,bg);
        titleBar(h,dc,GetWindowLongPtr(h,GWLP_USERDATA),FALSE);
        EndPaint(h,&ps);return TRUE;
    }
    case WM_LBUTTONDOWN:
        if(HIWORD(l)<GetWindowLongPtr(h,GWLP_USERDATA)){
            RECT r;GetClientRect(h,&r);
            if(LOWORD(l)>=r.right-40)EndDialog(h,IDCANCEL);
            else {ReleaseCapture();SendMessage(h,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());}
            return TRUE;
        }
        return FALSE;
    case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)w,TRANSPARENT);return (INT_PTR)bg;
    case WM_DRAWITEM:{
        DRAWITEMSTRUCT *d=(void*)l;
        WCHAR b[48];GetWindowText(d->hwndItem,b,48);
        BOOL active=id==tab||id==30||id==IDOK||(id==IDCANCEL&&!GetDlgItem(h,20)&&!GetDlgItem(h,50));
        BOOL inactiveTab=id>=10&&id<=12&&!active;
        FillRect(d->hDC,&d->rcItem,bg);
        box(d->hDC,d->rcItem,inactiveTab?PAPER:d->itemState&ODS_DISABLED?RGB(161,166,175):
            d->itemState&ODS_SELECTED?RGB(42,62,95):active?RGB(50,123,214):RGB(69,70,80),10);
        SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,inactiveTab?RGB(128,131,145):RGB(255,255,255));
        DrawText(d->hDC,b,-1,&d->rcItem,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
        return TRUE;
    }
    case WM_TIMER:queueView(h,TRUE);return TRUE;
    case WM_CLOSE:EndDialog(h,IDCANCEL);return TRUE;
    case WM_COMMAND:
        switch(id){
        case IDCANCEL:EndDialog(h,id);return TRUE;
        case IDOK:if(GetDlgItem(h,50))savePrefs(h);return TRUE;
        case 61:SendMessage(win,WM_APP+1,17,(LPARAM)GetDlgItem(h,57));return TRUE;
        case 62:SetDlgItemText(h,57,defaults.cache);return TRUE;
        case 64:fillPrefs(h,defaults);return TRUE;
        case 34:case 63:{
            WCHAR path[MAX_PATH];
            GetWindowText(id==34?ctl(16):GetDlgItem(h,57),path,MAX_PATH);
            if((INT_PTR)ShellExecute(h,L"open",path,NULL,NULL,SW_SHOW)<=32)
                MessageBox(h,L"无法打开目录。",L"GoMusic",MB_ICONERROR);
            return TRUE;
        }
        case 10:case 11:case 12:tab=id;InvalidateRect(h,NULL,TRUE);break;
        case 30:case 31:
            running=id==30||!running;
            if(running)SetTimer(h,1,150,NULL);else {KillTimer(h,1);pauseQueue();}
            break;
        case 32:case 33:
            if(tab==10)pauseQueue();
            for(int i=0;i<ARRAYSIZE(jobs);i++){
                Job *j=&jobs[i];
                if(id==32){if(j->active&&j->progress<100)j->canceled=TRUE;}
                else if(tab==10||j->progress==100||(tab==11&&j->canceled))*j=(Job){0};
            }
            break;
        default:return FALSE;
        }
        queueView(h,FALSE);return TRUE;
    }
    return FALSE;
}
static void panel(int id){
    RECT r;GetWindowRect(win,&r);
    HWND shade=CreateWindowEx(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",NULL,
        WS_POPUP|SS_BLACKRECT,r.left,r.top,r.right-r.left,r.bottom-r.top,win,NULL,NULL,NULL);
    SetLayeredWindowAttributes(shade,0,62,LWA_ALPHA);
    ShowWindow(shade,SW_SHOWNOACTIVATE);
    INT_PTR result=DialogBoxParam(GetModuleHandle(NULL),MAKEINTRESOURCE(id),win,dialogProc,id);
    if(shade)DestroyWindow(shade);
    if(result==-1)
        MessageBox(win,L"无法打开窗口。",L"GoMusic",MB_ICONERROR);
    if(id==201)pauseQueue();
}
