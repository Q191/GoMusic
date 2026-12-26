#define MAX_LYRIC_LINES 400
extern void beginLyrics(int);
extern int lyricsStatus(void);
extern int lyricsCount(void);
extern int lyricsTime(int);
extern void lyricsLine(int,WCHAR*,int);
extern int historyCount(void);
extern int historyMeta(int,int*,WCHAR*,WCHAR*,WCHAR*,int*);
extern int historyActivate(int);
extern int historyDownloaded(int);
extern int deleteHistorySong(int);

static WCHAR lyricText[MAX_LYRIC_LINES][256];
static int lyricTimeMs[MAX_LYRIC_LINES];
static int lyricCount, lyricState, lyricReq;
static HWND lyricWin, playlistWin;
static HFONT lyricBigFont;
static BOOL lyricVisible, lyricPinned, lyricFollow = TRUE;
static int lyricManualCenter = -1;
static BOOL playlistVisible;
static int playlistScroll;
static BOOL playlistDragging;
static int playlistDragOffset;
static int playlistHover=-1;

static void loadLyricsFor(int index){
    lyricCount=0;lyricState=0;lyricReq=index;lyricManualCenter=-1;lyricFollow=TRUE;
    beginLyrics(index);
    if(lyricWin&&lyricVisible)InvalidateRect(lyricWin,NULL,FALSE);
}
static void syncLyrics(void){
    int st=lyricsStatus();
    if(st==lyricState)return;
    lyricState=st;
    if(st==1){
        int n=lyricsCount();if(n>MAX_LYRIC_LINES)n=MAX_LYRIC_LINES;
        for(int i=0;i<n;i++){
            lyricTimeMs[i]=lyricsTime(i);
            lyricsLine(i,lyricText[i],256);
        }
        lyricCount=n;
    }else lyricCount=0;
    if(lyricWin&&lyricVisible)InvalidateRect(lyricWin,NULL,FALSE);
}
static int lyricCurrentIndex(void){
    int ms=pos*1000,idx=0;
    for(int i=0;i<lyricCount;i++){
        if(lyricTimeMs[i]<=ms)idx=i;else break;
    }
    return idx;
}
static void drawPill(HDC dc,RECT r,const WCHAR *text,BOOL hot){
    box(dc,r,hot?RGB(219,227,240):RGB(234,235,241),11);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(76,80,94));SelectObject(dc,font);
    DrawText(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_CENTER);
}
static void paintLyricPanel(HWND h,HDC target,int w,int hgt){
    HDC dc=CreateCompatibleDC(target);
    HBITMAP bmp=CreateCompatibleBitmap(target,w,hgt);
    HGDIOBJ old=SelectObject(dc,bmp);
    FillRect(dc,&(RECT){0,0,w,hgt},GetStockObject(WHITE_BRUSH));
    SelectObject(dc,font);
    if(lyricCount>0){
        int cur=lyricCurrentIndex();
        int center=lyricFollow?cur:(lyricManualCenter>=0?lyricManualCenter:cur);
        if(center<0)center=0;if(center>=lyricCount)center=lyricCount-1;
        int middle=hgt/2-2;
        int saved=SaveDC(dc);
        IntersectClipRect(dc,10,34,w-10,hgt-44);
        for(int off=-4;off<=4;off++){
            int idx=center+off;
            if(idx<0||idx>=lyricCount)continue;
            HFONT f=off==0?lyricBigFont:font;
            SelectObject(dc,f);
            COLORREF c;
            int a=abs(off);
            if(off==0)c=RGB(26,27,34);
            else if(a==1)c=RGB(132,136,150);
            else if(a==2)c=RGB(160,163,176);
            else if(a==3)c=RGB(187,190,200);
            else c=RGB(210,212,220);
            SetTextColor(dc,c);
            RECT r={16,middle+off*34-14,w-16,middle+off*34+14};
            DrawText(dc,lyricText[idx],-1,&r,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        }
        RestoreDC(dc,saved);
    }else{
        SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(145,148,160));
        RECT r={20,80,w-20,hgt-70};
        DrawText(dc,lyricState==0?L"正在加载歌词…":L"暂无歌词",-1,&r,DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    }
    RECT pin={w-84,10,w-14,36};
    drawPill(dc,pin,lyricPinned?L"已固定":L"固定",0);
    RECT back={w-138,hgt-38,w-14,hgt-12};
    drawPill(dc,back,L"回到当前句",0);
    HPEN pen=CreatePen(PS_SOLID,1,RGB(221,224,232));
    HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
    RoundRect(dc,0,0,w,hgt,16,16);
    SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
    BitBlt(target,0,0,w,hgt,dc,0,0,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
static int activateHistorySong(int idx){
    int src=0,secs=0;
    WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return -1;
    int ci=historyActivate(idx);
    if(ci<0||ci>=ARRAYSIZE(songs))return -1;
    lstrcpynW(metadata[ci][0],title,256);
    lstrcpynW(metadata[ci][1],artist,256);
    lstrcpynW(metadata[ci][2],album,256);
    songs[ci]=(Song){metadata[ci][0],metadata[ci][1],metadata[ci][2],L"mp3",secs,src,0,TRUE};
    if(ci>=songCount)songCount=ci+1;
    if(ci>=received)received=ci+1;
    return ci;
}
static void playHistoryAt(int idx){
    int ci=activateHistorySong(idx);
    if(ci>=0){playFrom=1;playIndex(ci);}
}
static int historyCurrentIndex(void){
    if(!nowValid)return -1;
    int hn=historyCount();
    for(int i=0;i<hn;i++){
        int src=0,secs=0;WCHAR title[256],artist[256],album[256];
        if(!historyMeta(i,&src,title,artist,album,&secs))continue;
        if(src==nowSong.source&&lstrcmpW(title,nowSong.title)==0&&lstrcmpW(artist,nowSong.artist)==0)return i;
    }
    return -1;
}
static void historyStep(int delta){
    int hn=historyCount();
    if(!hn){text(31,L"没有可切换的歌曲");return;}
    int cur=historyCurrentIndex();
    int next=cur<0?0:(cur+delta+hn)%hn;
    playHistoryAt(next);
}
static void historyAutoNext(void){
    int hn=historyCount();
    if(!hn){stopAudio();player();return;}
    int cur=historyCurrentIndex();
    int next=cur<0?0:(cur+1)%hn;
    if(next==cur){stopAudio();player();return;}
    playHistoryAt(next);
}
static void downloadHistoryAt(int idx){
    int ci=activateHistorySong(idx);
    if(ci>=0){jobs[ci]=(Job){.active=TRUE,.lyrics=prefs.lyric};panel(201);}
}
static void deleteHistoryAt(int idx){
    int src=0,secs=0;WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return;
    BOOL wasCurrent=nowValid&&nowSong.source==src&&
        lstrcmpW(nowSong.title,title)==0&&lstrcmpW(nowSong.artist,artist)==0;
    deleteHistorySong(idx);
    playlistHover=-1;
    if(wasCurrent){stopAudio();current=-1;player();}
    if(playlistWin)InvalidateRect(playlistWin,NULL,FALSE);
}
static void paintPlaylistPanel(HWND h,HDC target,int w,int hgt){
    HDC dc=CreateCompatibleDC(target);
    HBITMAP bmp=CreateCompatibleBitmap(target,w,hgt);
    HGDIOBJ old=SelectObject(dc,bmp);
    FillRect(dc,&(RECT){0,0,w,hgt},GetStockObject(WHITE_BRUSH));
    const int rowH=29,top=8;
    int vis=(hgt-top-8)/rowH;if(vis<1)vis=1;
    int hn=historyCount();
    int maxScroll=hn-vis;if(maxScroll<0)maxScroll=0;
    if(playlistScroll>maxScroll)playlistScroll=maxScroll;
    if(playlistScroll<0)playlistScroll=0;
    SelectObject(dc,font);
    for(int r=0;r<vis;r++){
        int idx=playlistScroll+r;
        if(idx>=hn)break;
        int src=0,secs=0;
        WCHAR title[256],artist[256],album[256];
        if(!historyMeta(idx,&src,title,artist,album,&secs))continue;
        BOOL cur=nowValid&&nowSong.source==src&&
            lstrcmpW(nowSong.title,title)==0&&lstrcmpW(nowSong.artist,artist)==0;
        RECT rr={6,top+r*rowH,w-16,top+(r+1)*rowH};
        if(cur) box(dc,rr,RGB(229,237,251),6);
        sprite(dc,12,top+r*rowH+5,32,0,19,18);
        WCHAR b[300];swprintf(b,300,L"%ls - %ls",title,artist);
        BOOL hover=playlistHover==idx;
        BOOL showDl=hover&&!historyDownloaded(idx);
        RECT tr={38,top+r*rowH,hover?w-68:w-20,top+(r+1)*rowH};
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(37,40,51));
        DrawText(dc,b,-1,&tr,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        if(hover){
            if(showDl){
                RECT br={w-66,top+r*rowH+4,w-46,top+r*rowH+24};
                box(dc,br,RGB(66,67,79),10);
                HPEN pen=CreatePen(PS_SOLID,2,RGB(255,255,255));
                HGDIOBJ op=SelectObject(dc,pen);
                MoveToEx(dc,w-56,top+r*rowH+8,NULL);LineTo(dc,w-56,top+r*rowH+17);
                MoveToEx(dc,w-60,top+r*rowH+13,NULL);LineTo(dc,w-56,top+r*rowH+17);LineTo(dc,w-52,top+r*rowH+13);
                SelectObject(dc,op);DeleteObject(pen);
            }
            RECT dr={w-42,top+r*rowH+4,w-22,top+r*rowH+24};
            box(dc,dr,RGB(190,54,54),10);
            HPEN pen=CreatePen(PS_SOLID,2,RGB(255,255,255));
            HGDIOBJ op=SelectObject(dc,pen);
            MoveToEx(dc,w-35,top+r*rowH+10,NULL);LineTo(dc,w-29,top+r*rowH+16);
            MoveToEx(dc,w-29,top+r*rowH+10,NULL);LineTo(dc,w-35,top+r*rowH+16);
            SelectObject(dc,op);DeleteObject(pen);
        }
    }
    if(hn>vis){
        int barX=w-11,barTop=top,barH=hgt-top-8;
        box(dc,(RECT){barX,barTop,barX+3,barTop+barH},RGB(231,233,239),2);
        int thumbH=barH*vis/hn;if(thumbH<24)thumbH=24;
        int thumbY=barTop+(barH-thumbH)*playlistScroll/(maxScroll?maxScroll:1);
        box(dc,(RECT){barX-1,thumbY,barX+4,thumbY+thumbH},RGB(155,172,201),5);
    }
    HPEN pen=CreatePen(PS_SOLID,1,RGB(219,223,232));
    HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
    RoundRect(dc,0,0,w,hgt,16,16);
    SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
    BitBlt(target,0,0,w,hgt,dc,0,0,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
static LRESULT CALLBACK lyricProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        RECT r;GetClientRect(h,&r);
        paintLyricPanel(h,dc,r.right,r.bottom);
        EndPaint(h,&ps);return 0;
    }
    if(m==WM_MOUSELEAVE){
        if(lyricPinned)return 0;
        lyricVisible=FALSE;ShowWindow(h,SW_HIDE);return 0;
    }
    if(m==WM_MOUSEMOVE){
        TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);return 0;
    }
    if(m==WM_LBUTTONDOWN){
        RECT r;GetClientRect(h,&r);int x=LOWORD(l),y=HIWORD(l);
        RECT pin={r.right-84,10,r.right-14,36};
        RECT back={r.right-138,r.bottom-38,r.right-14,r.bottom-12};
        POINT p={x,y};
        if(PtInRect(&pin,p)){lyricPinned=!lyricPinned;InvalidateRect(h,NULL,FALSE);return 0;}
        if(PtInRect(&back,p)){lyricFollow=TRUE;lyricManualCenter=-1;InvalidateRect(h,NULL,FALSE);return 0;}
        return 0;
    }
    if(m==WM_MOUSEWHEEL&&lyricCount>0){
        int delta=GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA;
        int cur=lyricFollow?lyricCurrentIndex():(lyricManualCenter>=0?lyricManualCenter:lyricCurrentIndex());
        cur-=delta;
        if(cur<0)cur=0;if(cur>=lyricCount)cur=lyricCount-1;
        lyricFollow=FALSE;lyricManualCenter=cur;
        InvalidateRect(h,NULL,FALSE);return 0;
    }
    return DefWindowProc(h,m,w,l);
}
static LRESULT CALLBACK playlistProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        RECT r;GetClientRect(h,&r);
        paintPlaylistPanel(h,dc,r.right,r.bottom);
        EndPaint(h,&ps);return 0;
    }
    if(m==WM_MOUSELEAVE){
        if(playlistDragging)return 0;
        playlistVisible=FALSE;ShowWindow(h,SW_HIDE);return 0;
    }
    if(m==WM_MOUSEMOVE){
        RECT r;GetClientRect(h,&r);
        if(!playlistDragging){
            int y=(int)HIWORD(l);const int top=8,rowH=29;
            int vis=(r.bottom-top-8)/rowH;if(vis<1)vis=1;
            int idx=(y>=top)?playlistScroll+(y-top)/rowH:-1;
            int nh=(idx>=0&&idx<historyCount()&&idx<playlistScroll+vis)?idx:-1;
            if(nh!=playlistHover){playlistHover=nh;InvalidateRect(h,NULL,FALSE);}
        }
        if(playlistDragging){
            const int top=8;int vis=(r.bottom-top-8)/29;if(vis<1)vis=1;
            int hn=historyCount(),maxScroll=hn-vis;if(maxScroll<0)maxScroll=0;
            int barH=r.bottom-top-8,thumbH=barH*vis/(hn?hn:1);if(thumbH<24)thumbH=24;
            if(thumbH>barH)thumbH=barH;
            int range=barH-thumbH;
            int pos=(int)HIWORD(l)-top-playlistDragOffset;
            if(range>0)playlistScroll=pos*maxScroll/range;
            if(playlistScroll>maxScroll)playlistScroll=maxScroll;
            if(playlistScroll<0)playlistScroll=0;
            InvalidateRect(h,NULL,FALSE);return 0;
        }
        TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);return 0;
    }
    if(m==WM_LBUTTONUP&&playlistDragging){playlistDragging=FALSE;ReleaseCapture();return 0;}
    if(m==WM_CAPTURECHANGED){playlistDragging=FALSE;return 0;}
    if(m==WM_LBUTTONDOWN){
        RECT r;GetClientRect(h,&r);int x=LOWORD(l),y=HIWORD(l);
        const int rowH=29,top=8;int vis=(r.bottom-top-8)/rowH;if(vis<1)vis=1;
        int hn=historyCount();
        int maxScroll=hn-vis;if(maxScroll<0)maxScroll=0;
        if(x>=r.right-22&&hn>vis&&maxScroll>0){
            int barH=r.bottom-top-8,thumbH=barH*vis/hn;if(thumbH<24)thumbH=24;if(thumbH>barH)thumbH=barH;
            int thumbY=top+(barH-thumbH)*playlistScroll/maxScroll;
            if(y>=top&&y<=top+barH){
                if(y>=thumbY&&y<=thumbY+thumbH)playlistDragOffset=y-thumbY;
                else {playlistDragOffset=thumbH/2;int range=barH-thumbH;if(range>0){int pos=y-top-playlistDragOffset;playlistScroll=pos*maxScroll/range;if(playlistScroll>maxScroll)playlistScroll=maxScroll;if(playlistScroll<0)playlistScroll=0;}}
                playlistDragging=TRUE;SetCapture(h);InvalidateRect(h,NULL,FALSE);
            }
            return 0;
        }
        if(y>=top&&x<r.right-22){
            int idx=playlistScroll+(y-top)/rowH;
            if(idx>=0&&idx<hn&&idx<playlistScroll+vis){
                if(x>=r.right-42&&x<r.right-22)deleteHistoryAt(idx);
                else if(x>=r.right-66&&x<r.right-46&&!historyDownloaded(idx))downloadHistoryAt(idx);
                else playHistoryAt(idx);
                InvalidateRect(h,NULL,FALSE);
            }
        }
        return 0;
    }
    if(m==WM_MOUSEWHEEL){
        int delta=GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA;
        RECT r;GetClientRect(h,&r);
        const int rowH=29,top=8;int vis=(r.bottom-top-8)/rowH;if(vis<1)vis=1;
        playlistScroll-=delta;
        int maxScroll=historyCount()-vis;if(maxScroll<0)maxScroll=0;
        if(playlistScroll>maxScroll)playlistScroll=maxScroll;
        if(playlistScroll<0)playlistScroll=0;
        InvalidateRect(h,NULL,FALSE);return 0;
    }
    return DefWindowProc(h,m,w,l);
}
static void layoutOverlays(int width,int height){
    if(!lyricWin||!playlistWin)return;
    int right=width-32;
    int bottom=height-65;
    int lw=560,lh=300;
    MoveWindow(lyricWin,right-lw,bottom-lh,lw,lh,FALSE);
    int pw=340,ph=270;
    MoveWindow(playlistWin,right-pw,bottom-ph,pw,ph,FALSE);
    SetWindowRgn(lyricWin,CreateRoundRectRgn(0,0,lw+1,lh+1,16,16),TRUE);
    SetWindowRgn(playlistWin,CreateRoundRectRgn(0,0,pw+1,ph+1,16,16),TRUE);
    if(lyricVisible)InvalidateRect(lyricWin,NULL,FALSE);
    if(playlistVisible)InvalidateRect(playlistWin,NULL,FALSE);
}
static void toggleLyricPanel(void){
    lyricVisible=!lyricVisible;
    if(lyricVisible){
        ShowWindow(lyricWin,SW_SHOW);SetWindowPos(lyricWin,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    }else ShowWindow(lyricWin,SW_HIDE);
}
static void togglePlaylistPanel(void){
    playlistVisible=!playlistVisible;
    if(playlistVisible){
        if(!lyricPinned){lyricVisible=FALSE;ShowWindow(lyricWin,SW_HIDE);}
        ShowWindow(playlistWin,SW_SHOW);SetWindowPos(playlistWin,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    }else ShowWindow(playlistWin,SW_HIDE);
}
static void initOverlays(void){
    HINSTANCE app=GetModuleHandle(NULL);
    WNDCLASS c={0};
    c.lpfnWndProc=lyricProc;c.hInstance=app;c.lpszClassName=L"GoMusicLyricPanel";c.hCursor=LoadCursor(NULL,IDC_ARROW);c.hbrBackground=NULL;
    RegisterClass(&c);
    c.lpfnWndProc=playlistProc;c.lpszClassName=L"GoMusicPlaylistPanel";RegisterClass(&c);
    lyricBigFont=CreateFont(-21,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    lyricWin=CreateWindowEx(0,L"GoMusicLyricPanel",NULL,WS_CHILD|WS_CLIPSIBLINGS,0,0,10,10,win,NULL,app,NULL);
    playlistWin=CreateWindowEx(0,L"GoMusicPlaylistPanel",NULL,WS_CHILD|WS_CLIPSIBLINGS,0,0,10,10,win,NULL,app,NULL);
    lyricVisible=FALSE;playlistVisible=FALSE;
    ShowWindow(lyricWin,SW_HIDE);ShowWindow(playlistWin,SW_HIDE);
}
static void iconLine(HDC dc,int x0,int y0,int x1,int y1,COLORREF c){
    HPEN pen=CreatePen(PS_SOLID,2,c);
    HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x0,y0,NULL);LineTo(dc,x1,y1);
    SelectObject(dc,old);DeleteObject(pen);
}
static void drawOverlayIcons(HDC dc,int x,int y){
    COLORREF lc=lyricVisible?RGB(32,33,44):RGB(160,163,172);
    COLORREF pc=playlistVisible?RGB(32,33,44):RGB(160,163,172);
    int lx=x+8,ly=y+12;
    /* lyrics: 18x18 page with three lines */
    iconLine(dc,lx,ly,lx+17,ly,lc);
    iconLine(dc,lx,ly,lx,ly+17,lc);
    iconLine(dc,lx+17,ly,lx+17,ly+17,lc);
    iconLine(dc,lx,ly+17,lx+17,ly+17,lc);
    iconLine(dc,lx+4,ly+5,lx+13,ly+5,lc);
    iconLine(dc,lx+4,ly+9,lx+13,ly+9,lc);
    iconLine(dc,lx+4,ly+13,lx+11,ly+13,lc);
    /* playlist: 18x18 list with three rows and small play triangle */
    int px=x+43,py=y+12;
    iconLine(dc,px+5,py,px+17,py,pc);
    iconLine(dc,px+5,py+8,px+17,py+8,pc);
    iconLine(dc,px+5,py+16,px+17,py+16,pc);
    iconLine(dc,px,py+4,px+4,py+8,pc);
    iconLine(dc,px,py+12,px+4,py+8,pc);
    iconLine(dc,px,py+12,px,py+4,pc);
}
static void refreshOverlays(void){
    if(playlistVisible)InvalidateRect(playlistWin,NULL,FALSE);
    if(lyricVisible)InvalidateRect(lyricWin,NULL,FALSE);
}
