#ifdef _WIN32
#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wchar.h>
#include <stdlib.h>

typedef struct {
    WCHAR *title,*artist,*album,*format;
    int seconds,source;
    double mb;
    BOOL checked;
} Song;
static Song songs[500];
static Song nowSong;
static WCHAR nowMeta[3][256];
static BOOL nowValid;
static WCHAR *sources[]={L"酷我",L"网易云",L"酷狗",L"QQ音乐",L"咪咕",L"音乐库"};
static HWND win,list;
static HFONT font;
static HBRUSH bg;
static HDC icons;
#define PAPER RGB(240,240,245)
static void sprite(HDC dc,int x,int y,int sx,int sy,int width,int height){
    BitBlt(dc,x,y,width,height,icons,sx,sy,SRCCOPY);
}
static void spriteKey(HDC dc,int x,int y,int sx,int sy,int width,int height){
    TransparentBlt(dc,x,y,width,height,icons,sx,sy,width,height,RGB(240,240,245));
}
static void box(HDC dc,RECT r,COLORREF color,int radius){
    HBRUSH brush=CreateSolidBrush(color);
    HGDIOBJ old=SelectObject(dc,brush),line=SelectObject(dc,GetStockObject(NULL_PEN));
    RoundRect(dc,r.left,r.top,r.right+1,r.bottom+1,radius,radius);
    SelectObject(dc,old); SelectObject(dc,line); DeleteObject(brush);
}
static int rows[ARRAYSIZE(songs)],count,current,pos;
static BOOL playing,refreshing,repeat;
extern void startSearch(WCHAR*,int,int,int);
extern int pollSearch(void);
extern int completedSources(void);
extern int searchErrors(WCHAR*,int);
static int searchTotal,searchDone,dx,dy;
static void progress(int done){
    searchDone=done;
    InvalidateRect(win,&(RECT){12,576+dy,1047+dx,582+dy},FALSE);
}
static int songCount,received;
static BOOL online,busy;
static WCHAR metadata[500][3][256];
void acceptTrack(int src,WCHAR *name,WCHAR *artist,WCHAR *album,int seconds,int bytes){
    if(received>=ARRAYSIZE(songs))return;
    WCHAR (*fields)[256]=metadata[received];
    lstrcpyn(fields[0],name,256);lstrcpyn(fields[1],artist,256);lstrcpyn(fields[2],album,256);
    songs[received++]=(Song){fields[0],fields[1],fields[2],bytes>0?L"mp3":L"—",seconds,src,bytes/1048576.0};
}
#define ctl(id) GetDlgItem(win,id)
#define text(id,s) SetWindowText(ctl(id),s)
static int selected;
static BOOL cachedView;
extern int dropCachedSong(int);
extern int songDownloaded(int);
extern int deleteCatalogSong(int);
static void downloadSongAtIndex(int song);
static void deleteSongAtIndex(int song);
static int hoverRow=-1;
static HDC paintDC;
static HBITMAP paintBmp;
static HGDIOBJ paintOld;
static int paintW,paintH;
static void ensureBackBuffer(HDC target,int w,int h){
    if(paintDC&&paintW==w&&paintH==h)return;
    if(paintDC){SelectObject(paintDC,paintOld);DeleteObject(paintBmp);DeleteDC(paintDC);}
    paintDC=CreateCompatibleDC(target);
    paintBmp=CreateCompatibleBitmap(target,w,h);
    paintOld=SelectObject(paintDC,paintBmp);
    paintW=w;paintH=h;
}
static void layoutOverlays(int,int);
static void refreshOverlays(void);
#ifndef EM_SETCUEBANNER
#define EM_SETCUEBANNER 0x1501
#endif
static void initOverlays(void);
static void toggleLyricPanel(void);
static void togglePlaylistPanel(void);
static void loadLyricsFor(int);
static void syncLyrics(void);
static ULONGLONG lastOverlayTick;
#define DISC_FRAMES 36
static HDC discDC,playDC,pauseDC;
static int discFrame,discPulse;
static void recordDisc(HDC dc,int y){
    if(!discDC)return;
    TransparentBlt(dc,11,y,46,46,discDC,discFrame*46,0,46,46,RGB(240,240,245));
}
static int columns[9]={0,40,320,460,600,666,732,838,928};
static const int minColWidth[7]={260,90,90,56,56,80,72};
static int column(int i){return columns[i]+(i>=2?MulDiv((i-1)*dx,1,7):0);}
static int dragCol=-1, dragStartX, dragHover=-1;
static int dragSaved[9];
static int playFrom;
extern int colGet(int);
extern int cfgSave(void);
extern void colSet(int,int);
extern void dlAddHistory(WCHAR*,WCHAR*,int);
extern int dlHistoryCount(void);
extern int dlHistoryAt(int,WCHAR*,WCHAR*,int*);
static void saveColumns(void){
    for(int i=0;i<9;i++)colSet(i,columns[i]);
    cfgSave();
}
static void loadColumns(void){
    int c[9];
    for(int i=0;i<9;i++)c[i]=colGet(i);
    if(c[1]!=40||c[2]<100||c[2]>800)return;
    for(int i=3;i<=8;i++)if(c[i]<=c[i-1]+40)return;
    if(c[8]>1027+400)return;
    memcpy(columns,c,sizeof c);
}
static struct { HWND c; int x,y,w,h; } layout[64];
static int controls;
static void syncColumns(void){
    if(!list)return;
    for(int i=0;i<7;i++){
        int left=i==0?0:column(i+1);
        int right=column(i+2);
        ListView_SetColumnWidth(list,i,right-left);
    }
}
static void invalidateHeader(void){
    RECT r={12,194,1047+dx,224};
    InvalidateRect(win,&r,FALSE);
}
static int hitDivider(int x,int y){
    if(y<194||y>=224)return -1;
    for(int i=2;i<=8;i++){
        int bx=12+column(i);
        if(x>=bx-5 && x<=bx+5)return i;
    }
    return -1;
}
static void applyColumnDrag(int x){
    if(dragCol<2||dragCol>8)return;
    int pos=dragSaved[dragCol]+(x-dragStartX);
    int leftMin=dragCol==2?minColWidth[0]:minColWidth[dragCol-2];
    int leftEdge=dragCol==2?0:dragSaved[dragCol-1];
    int minAllowed=leftEdge+leftMin;
    int maxAllowed=1027;
    if(dragCol<8){
        int rightMin=minColWidth[dragCol-1];
        int rightEdge=dragSaved[dragCol+1];
        maxAllowed=rightEdge-rightMin;
    }
    if(pos<minAllowed)pos=minAllowed;
    if(pos>maxAllowed)pos=maxAllowed;
    columns[dragCol]=pos;
    syncColumns();
    invalidateHeader();
    InvalidateRect(list,NULL,FALSE);
    UpdateWindow(list);
    UpdateWindow(win);
}
static void resize(int width,int height){
    dx=width-1056;dy=height-648;
    for(int i=0;i<controls;i++){
        HWND c=layout[i].c;
        int x=layout[i].x,y=layout[i].y,w=layout[i].w,h=layout[i].h;
        if(c==list){w+=dx;h+=dy;}
        else if(y>=555){
            y+=dy;
            if(x>=536)x+=dx;
            else if(c==ctl(34))w+=dx;
        }else if(c==ctl(1)||c==ctl(3)||c==ctl(16))w+=dx;
        else if((y<45 && x>=427)||x>=958)x+=dx;
        if(c==ctl(5))w-=18;
        if(c==ctl(8)){x=1026+dx;y=13;w=18;h=28;}
        MoveWindow(c,x,y+32,w,h,FALSE);
    }
    syncColumns();
    layoutOverlays(width,height+32);
    RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
static HWND add(int id,LPCWSTR cls,LPCWSTR label,DWORD style,int x,int y,int w,int h){
    HWND c=CreateWindow(cls,label,WS_CHILD|WS_VISIBLE|style,x,y,w,h,win,(HMENU)(INT_PTR)id,NULL,NULL);
    layout[controls++]=(typeof(layout[0])){c,x,y,w,h};
    SendMessage(c,WM_SETFONT,(WPARAM)font,TRUE);
    if(id==1||id==3||id==5)SendMessage(c,EM_SETMARGINS,EC_LEFTMARGIN,7);
    return c;
}
#define label(i,s,x,y,w) add(i,L"STATIC",s,SS_CENTERIMAGE|SS_ENDELLIPSIS,x,y,w,26)
#define button(i,s,x,y,w) add(i,L"BUTTON",s,BS_OWNERDRAW|WS_TABSTOP,x,y,w,32)
static void drawCheckBox(HDC dc,int x,int y,BOOL checked,BOOL enabled,BOOL pressed){
    RECT box={x,y,x+18,y+18};
    COLORREF fill,border,check;
    if(checked){
        fill=pressed?RGB(210,227,248):RGB(230,239,250);
        border=enabled?RGB(128,165,220):RGB(195,205,220);
        check=enabled?RGB(45,120,214):RGB(160,174,195);
    }else{
        fill=pressed?RGB(233,237,244):RGB(255,255,255);
        border=enabled?RGB(181,188,202):RGB(222,226,233);
        check=RGB(0,0,0);
    }
    HBRUSH brush=CreateSolidBrush(fill);
    HPEN pen=CreatePen(PS_SOLID,1,border);
    HGDIOBJ oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
    RoundRect(dc,box.left,box.top,box.right+1,box.bottom+1,6,6);
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);
    DeleteObject(brush);DeleteObject(pen);
    if(checked){
        HPEN cp=CreatePen(PS_SOLID,2,check);
        HGDIOBJ old=SelectObject(dc,cp);
        POINT pts[]={{x+4,y+9},{x+8,y+13},{x+14,y+5}};
        Polyline(dc,pts,3);
        SelectObject(dc,old);DeleteObject(cp);
    }
}
static LRESULT CALLBACK skin(HWND c,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
    if(id==1||id==3){
        if(m==WM_PAINT){
            LRESULT result=DefSubclassProc(c,m,w,l);
            if(!GetWindowTextLength(c) && GetFocus()!=c){
                HDC dc=GetDC(c);
                SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(150,152,161));
                RECT r;GetClientRect(c,&r);r.left=8;
                DrawText(dc,id==3?L"输入歌名 / 歌手 / 专辑...":L"输入歌名或歌手...",-1,&r,DT_SINGLELINE|DT_VCENTER);
                ReleaseDC(c,dc);
            }
            return result;
        }
        if(m==WM_SETFOCUS||m==WM_KILLFOCUS||m==WM_CHAR||m==WM_KEYDOWN||m==WM_PASTE||m==WM_CUT||m==WM_UNDO||m==WM_SETTEXT){
            LRESULT result=DefSubclassProc(c,m,w,l);
            InvalidateRect(c,NULL,TRUE);
            return result;
        }
        return DefSubclassProc(c,m,w,l);
    }
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){
        PAINTSTRUCT ps; HDC target=BeginPaint(c,&ps);
        RECT r; GetClientRect(c,&r);
        HDC dc=CreateCompatibleDC(target);
        HBITMAP bitmap=CreateCompatibleBitmap(target,r.right,r.bottom);
        HGDIOBJ old=SelectObject(dc,bitmap);
        FillRect(dc,&r,bg);
        if(id==34||id==37){
            int x=7+MulDiv(r.right-14,SendMessage(c,TBM_GETPOS,0,0),SendMessage(c,TBM_GETRANGEMAX,0,0));
            box(dc,(RECT){3,11,r.right-3,19},RGB(214,218,225),8);
            box(dc,(RECT){3,11,x+3,19},RGB(60,131,219),8);
            if(id==34){
                ULONGLONG now=GetTickCount64();
                box(dc,(RECT){x,14,r.right-6,16},RGB(238,240,245),2);
                box(dc,(RECT){5,12,x,14},RGB(96,165,235),2);
                if(playing){
                    int width=r.right/7;
                    int left=3-width+MulDiv(now%2400,x+width,2400);
                    int saved=SaveDC(dc);
                    IntersectClipRect(dc,4,11,x,19);
                    box(dc,(RECT){left,11,left+width,19},RGB(125,180,238),8);
                    RestoreDC(dc,saved);
                }
                int radius=playing?5+abs(600-(int)(now%1200))/120:5;
                box(dc,(RECT){x-radius,15-radius,x+radius+1,16+radius},RGB(176,205,245),18);
                box(dc,(RECT){x-4,11,x+5,20},RGB(255,255,255),9);
                box(dc,(RECT){x-3,12,x+4,19},RGB(57,132,228),7);
            }else box(dc,(RECT){x-7,7,x+8,23},RGB(194,199,212),16);
        }else{
            BOOL checked=SendMessage(c,BM_GETCHECK,0,0)==BST_CHECKED;
            BOOL pressed=(SendMessage(c,BM_GETSTATE,0,0)&BST_PUSHED)!=0;
            drawCheckBox(dc,4,4,checked,IsWindowEnabled(c),pressed);
            r.left=29;
            SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,IsWindowEnabled(c)?RGB(32,33,44):RGB(135,135,145));
            WCHAR b[60];GetWindowText(c,b,60);
            DrawText(dc,b,-1,&r,DT_SINGLELINE|DT_VCENTER);
        }
        BitBlt(target,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
        EndPaint(c,&ps);return 0;
    }
    LRESULT result=DefSubclassProc(c,m,w,l);
    if(m==BM_SETCHECK||m==TBM_SETPOS||m==WM_ENABLE||m==WM_LBUTTONUP||m==WM_LBUTTONDOWN||(m==WM_MOUSEMOVE && (w&MK_LBUTTON)))
        RedrawWindow(c,NULL,NULL,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOERASE);
    return result;
}
static void check(int i,LPCWSTR s,int x,int y,int w){
    SetWindowSubclass(add(i,L"BUTTON",s,BS_AUTOCHECKBOX,x,y,w,26),skin,i,0);
    CheckDlgButton(win,i,BST_CHECKED);
}
static LRESULT CALLBACK rowClick(HWND table,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
    if(m==WM_MOUSEMOVE){
        LVHITTESTINFO hit={.pt={(short)LOWORD(l),(short)HIWORD(l)}};
        int i=ListView_HitTest(table,&hit);
        int nh=(i>=0&&i<count)?i:-1;
        if(nh!=hoverRow){
            int old=hoverRow;hoverRow=nh;
            if(old>=0&&old<count)ListView_RedrawItems(table,old,old);
            if(nh>=0)ListView_RedrawItems(table,nh,nh);
        }
        TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,table,0};TrackMouseEvent(&t);
        return 0;
    }
    if(m==WM_MOUSELEAVE){
        if(hoverRow>=0){int old=hoverRow;hoverRow=-1;if(old<count)ListView_RedrawItems(table,old,old);}
        return 0;
    }
    if((m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK)&&LOWORD(l)<40){
        LVHITTESTINFO hit={.pt={(short)LOWORD(l),(short)HIWORD(l)}};
        int i=ListView_HitTest(table,&hit);
        if(i>=0 && i<count && m==WM_LBUTTONDOWN){
            BOOL checked=ListView_GetCheckState(table,i);
            ListView_SetCheckState(table,i,!checked);
            ListView_RedrawItems(table,i,i);
        }
        return 0;
    }
    if(m==WM_MOUSEWHEEL){
        LRESULT r=DefSubclassProc(table,m,w,l);
        RedrawWindow(table,NULL,NULL,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOERASE);
        return r;
    }
    return DefSubclassProc(table,m,w,l);
}
static void summary(void){
    int n=0; double size=0;
    for(int i=0;i<count;i++){
        Song *s=&songs[rows[i]];
        s->checked=ListView_GetCheckState(list,i);
        if(s->checked){ n++; size+=s->mb; }
    }
    WCHAR buf[100];
    if(n)swprintf(buf,100,L"已选 %d / %d 首 · 合计约 %.2f MB",n,count,size);
    else swprintf(buf,100,L"已选 0 / %d 首 · 合计约 0 B",count);
    text(30,buf);
    selected=n;
    InvalidateRect(win,&(RECT){12,194,53,224},FALSE);
}
static BOOL matches(Song *s,WCHAR *key){
    return !*key || FindStringOrdinal(FIND_FROMSTART,s->title,-1,key,-1,TRUE)>=0 ||
        FindStringOrdinal(FIND_FROMSTART,s->artist,-1,key,-1,TRUE)>=0 ||
        FindStringOrdinal(FIND_FROMSTART,s->album,-1,key,-1,TRUE)>=0;
}
static void refresh(void){
    WCHAR key[128],buf[100];
    GetWindowText(ctl(3),key,128);
    int fmt=SendMessage(ctl(4),CB_GETCURSEL,0,0),used[6]={0};
    int limit=GetDlgItemInt(win,5,NULL,FALSE);
    refreshing=TRUE;
    ListView_DeleteAllItems(list);
    count=0;
    for(int i=0;i<songCount;i++){
        Song *s=&songs[i];
        if(s->source<0||s->source>5)continue;
        if(!cachedView && (!IsDlgButtonChecked(win,10+s->source)||used[s->source]++>=limit))continue;
        if(!matches(s,key)||(fmt && wcscmp(s->format,fmt==1?L"flac":L"mp3")))continue;
        rows[count]=i;
        LVITEM item={.mask=LVIF_TEXT,.iItem=count,.pszText=s->title};
        ListView_InsertItem(list,&item);
        ListView_SetItemText(list,count,1,s->artist);
        ListView_SetItemText(list,count,2,s->album);
        swprintf(buf,100,L"%d:%02d",s->seconds/60,s->seconds%60);
        ListView_SetItemText(list,count,3,s->seconds?buf:L"–:–");
        ListView_SetItemText(list,count,4,s->format);
        swprintf(buf,100,L"%.2f MB",s->mb);
        ListView_SetItemText(list,count,5,s->mb>0?buf:L"—");
        ListView_SetItemText(list,count,6,sources[s->source]);
        ListView_SetCheckState(list,count,s->checked);
        count++;
    }
    refreshing=FALSE;
    summary();
    if(cachedView)swprintf(buf,100,L"已缓存：%d 首 · 双击播放",count);
    else swprintf(buf,100,online?L"在线搜索：%d 首":L"输入歌名或歌手开始搜索",count);
    text(31,buf);
    refreshOverlays();
}

static void player(void){
    Song *s=&nowSong;
    WCHAR b[60];
    text(32,nowValid?s->title:L"未播放"); text(33,nowValid?s->artist:L"");
    text(41,playing?L"Ⅱ":L"▶");
    int sec=nowValid?s->seconds:0;
    SendMessage(ctl(34),TBM_SETRANGE,TRUE,MAKELONG(0,max(1,sec)));
    SendMessage(ctl(34),TBM_SETPOS,TRUE,pos);
    swprintf(b,60,L"%d:%02d / %d:%02d",pos/60,pos%60,sec/60,sec%60);
    text(35,b);
}
extern void beginMedia(int,int,WCHAR*,int);
extern void beginLyricsDownload(int,int,WCHAR*,int);
extern int mediaStatus(int,WCHAR*);
extern void releaseMedia(int);
extern void officialPage(int,WCHAR*);
extern int audioPlay(WCHAR*,int);
extern int audioToggle(void);
extern int audioSeek(int);
extern int audioRestart(void);
extern void audioSetVolume(int);
extern int audioPositionMs(void);
extern int audioLengthMs(void);
extern int audioEnded(void);
extern void audioStop(void);
extern void audioLastError(WCHAR*,int);
static BOOL opened,loading;
static void stopAudio(void){
    audioStop();
    releaseMedia(500);
    opened=loading=playing=FALSE;pos=0;
}
static void volume(void){
    if(opened)audioSetVolume((int)SendMessage(ctl(37),TBM_GETPOS,0,0));
}
static void playIndex(int index);
static void historyStep(int delta);
static void historyAutoNext(void);
static void step(int delta){
    if(playFrom==1){historyStep(delta);return;}
    if(!count){ text(31,L"没有可切换的歌曲");return; }
    int i=0;
    while(i<count && rows[i]!=current)i++;
    playIndex(rows[i==count?0:(i+count+delta)%count]);
}
#include "panels.h"
static void playIndex(int index){
    if(index<0||index>=songCount)return;
    stopAudio();current=index;
    lstrcpynW(nowMeta[0],songs[index].title,256);
    lstrcpynW(nowMeta[1],songs[index].artist,256);
    lstrcpynW(nowMeta[2],songs[index].album,256);
    nowSong=(Song){nowMeta[0],nowMeta[1],nowMeta[2],songs[index].format,songs[index].seconds,songs[index].source,songs[index].mb,FALSE};
    nowValid=TRUE;
    player();
    beginMedia(index,500,prefs.cache,0);loading=TRUE;
    loadLyricsFor(index);
    text(31,L"正在获取播放直链…");
}
static void playbackFailed(void){
    WCHAR err[256];audioLastError(err,256);
    stopAudio();
    if(dropCachedSong(current)){
        songs[current].source=-1;
        refresh();
        current=count?rows[0]:0;
        text(31,L"缓存文件不可播放，已从列表移除");
    }else if(err[0])text(31,err);
    player();
}
static void audioTick(void){
    WCHAR b[600],path[MAX_PATH];
    if(loading){
        int n=mediaStatus(500,path);
        if(n>=0&&n<100){swprintf(b,600,L"正在缓冲 %d%%",n);text(31,b);return;}
        loading=FALSE;
        if(n<0){playbackFailed();return;}
        int vol=(int)SendMessage(ctl(37),TBM_GETPOS,0,0);
        if(!audioPlay(path,vol)){playbackFailed();return;}
        opened=TRUE;playing=TRUE;text(31,L"正在播放");
        int ms=audioLengthMs();if(ms>0&&nowValid)nowSong.seconds=(ms+500)/1000;
    }
    if(!opened)return;
    pos=audioPositionMs()/1000;
    player();
    if(audioEnded()){
        if(repeat){playing=audioRestart()!=0;}
        else if(playFrom==1)historyAutoNext();
        else {
            int next=-1;
            for(int i=0;i<count;i++)if(rows[i]==current)next=rows[(i+1)%count];
            if(next>=0&&next!=current)playIndex(next);
            else {stopAudio();player();}
        }
    }
}
static void searchNow(void){
    if(busy)return;
    WCHAR key[128];
    int len=GetWindowText(ctl(1),key,128),mask=0;
    int limit=GetDlgItemInt(win,5,NULL,FALSE);
    for(int i=0;i<6;i++)if(IsDlgButtonChecked(win,10+i))mask|=1<<i;
    if(!len||!mask||limit<1||limit>100){text(31,L"请输入关键词，至少选择一个音源，每源条数为 1–100");return;}
    busy=TRUE;received=0;
    searchTotal=0;
    for(int i=0;i<6;i++)if(mask&(1<<i))searchTotal++;
    progress(0);
    EnableWindow(ctl(2),FALSE);text(31,L"正在搜索所选音源…");
    startSearch(key,len,mask,limit);
    SetTimer(win,3,100,NULL);
}
static void finishSearch(void){
    int errors=pollSearch();
    if(errors<0){
        int done=completedSources();
        if(done!=searchDone){
            progress(done);
            WCHAR status[80];
            swprintf(status,80,L"正在搜索… 已完成 %d / %d 个音源",done,searchTotal);
            text(31,status);
        }
        return;
    }
    progress(searchTotal);
    KillTimer(win,3);busy=FALSE;EnableWindow(ctl(2),TRUE);
    if(received||!errors){
        for(int i=0;i<songCount;i++)releaseMedia(i);
        memset(jobs,0,sizeof jobs);
        online=TRUE;cachedView=FALSE;songCount=received;
        if(!nowValid){current=pos=0;playing=FALSE;}
        if(!received)songs[0]=(Song){L"暂无结果",L"",L"",L"",0};
        text(3,L"");refresh();player();
    }
    if(errors){
        WCHAR b[1200];
        swprintf(b,1200,received?L"在线搜索 %d 首，失败音源：":L"未取得新结果，保留原列表。失败音源：",received);
        for(int i=0;i<6;i++)if(errors&(1<<i)){wcscat(b,sources[i]);wcscat(b,L" ");}
        WCHAR eb[600];
        if(searchErrors(eb,600)>0){wcscat(b,L" · ");wcsncat(b,eb,500);}
        text(31,b);
    }
}
static void copyTitle(Song *s){
    WCHAR b[256];
    swprintf(b,256,L"%ls - %ls",s->title,s->artist);
    SIZE_T bytes=(wcslen(b)+1)*sizeof(WCHAR);
    HGLOBAL block=GlobalAlloc(GMEM_MOVEABLE,bytes);
    void *p=GlobalLock(block);
    if(p){
        memcpy(p,b,bytes);GlobalUnlock(block);
        if(OpenClipboard(win)){
            BOOL ok=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,block);
            CloseClipboard();
            if(ok){text(31,L"已复制歌名和歌手");return;}
        }
    }
    GlobalFree(block);text(31,L"复制失败，请检查剪贴板是否被占用");
}
static void songMenu(int row,POINT pt){
    if(busy){text(31,L"请等待搜索完成");return;}
    WCHAR batch[48],lyrics[48];
    swprintf(batch,48,L"下载勾选的 %d 首",selected);
    swprintf(lyrics,48,L"只下勾选的 %d 首歌词",selected);
    WCHAR *labels[]={L"播放（边下边播）",L"下载这一首",L"只下这一首的歌词",L"复制「歌名 - 歌手」",
        batch,lyrics,L"全选",L"全不选",L"在资源管理器里定位",L"删除本地文件…",L"打开下载目录"};
    HMENU menu=CreatePopupMenu();
    for(int i=row<0?4:0;i<11;i++){
        if(i==6||i==8)AppendMenu(menu,MF_SEPARATOR,0,NULL);
        BOOL disabled=i==8||i==9||((i==4||i==5)&&!selected);
        AppendMenu(menu,MF_OWNERDRAW|(disabled?MF_GRAYED:0),100+i,labels[i]);
    }
    int song=row<0?-1:rows[row];
    int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,NULL);
    DestroyMenu(menu);
    switch(cmd){
    case 100:playFrom=0;playIndex(song);break;
    case 101:case 102:case 105:
        for(int i=0;i<count;i++){
            if(cmd==105?!songs[rows[i]].checked:rows[i]!=song)continue;
            jobs[rows[i]]=(Job){.active=TRUE,.lyrics=cmd!=101||IsDlgButtonChecked(win,22),.onlyLyrics=cmd!=101};
        }
        panel(201);break;
    case 103:copyTitle(&songs[song]);break;
    case 104:SendMessage(win,WM_COMMAND,20,0);break;
    case 106:case 107:SendMessage(win,WM_COMMAND,cmd-83,0);break;
    case 110:{
        WCHAR path[MAX_PATH];GetWindowText(ctl(16),path,MAX_PATH);
        if((INT_PTR)ShellExecute(win,L"open",path,NULL,NULL,SW_SHOW)<=32)text(31,L"无法打开下载目录");
        break;
    }
    }
}
static void downloadSongAtIndex(int song){
    if(song<0||song>=songCount)return;
    jobs[song]=(Job){.active=TRUE,.lyrics=prefs.lyric};
    panel(201);
}
static void deleteSongAtIndex(int song){
    if(song<0||song>=songCount)return;
    BOOL wasCurrent=(song==current);
    deleteCatalogSong(song);
    songs[song].source=-1;
    if(wasCurrent)stopAudio();
    refresh();
    if(wasCurrent&&count)current=rows[0];
    player();
    InvalidateRect(list,NULL,FALSE);
}
#include "overlays.h"
static void saveWindowState(void){
    WINDOWPLACEMENT wp={sizeof wp};
    if(GetWindowPlacement(win,&wp)){
        cfgSetInt("win_x",wp.rcNormalPosition.left);
        cfgSetInt("win_y",wp.rcNormalPosition.top);
        cfgSetInt("win_w",wp.rcNormalPosition.right-wp.rcNormalPosition.left);
        cfgSetInt("win_h",wp.rcNormalPosition.bottom-wp.rcNormalPosition.top);
        cfgSetInt("win_max",wp.showCmd==SW_SHOWMAXIMIZED||(wp.flags&WPF_RESTORETOMAXIMIZED)!=0);
    }
    if(ctl(16)){
        WCHAR out[MAX_PATH];
        if(GetWindowText(ctl(16),out,MAX_PATH)>0)cfgSetStr("output",out);
    }
    cfgSave();
}
static void init(void){
    loadPrefs();
    loadColumns();
    font=CreateFont(-14-2*prefs.scale,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    bg=CreateSolidBrush(PAPER);
    icons=CreateCompatibleDC(NULL);
    SelectObject(icons,LoadBitmap(GetModuleHandle(NULL),MAKEINTRESOURCE(101)));
    discDC=CreateCompatibleDC(NULL);
    SelectObject(discDC,LoadBitmap(GetModuleHandle(NULL),MAKEINTRESOURCE(104)));
    playDC=CreateCompatibleDC(NULL);
    SelectObject(playDC,LoadBitmap(GetModuleHandle(NULL),MAKEINTRESOURCE(103)));
    pauseDC=CreateCompatibleDC(NULL);
    SelectObject(pauseDC,LoadBitmap(GetModuleHandle(NULL),MAKEINTRESOURCE(105)));
    add(1,L"EDIT",L"",ES_AUTOHSCROLL,46,16,374,26);
    button(2,L"搜索",427,12,90);
    label(0,L"格式",525,14,36);
    HWND combo=add(4,L"COMBOBOX",L"",CBS_DROPDOWNLIST,564,13,105,130);
    SendMessage(combo,CB_ADDSTRING,0,(LPARAM)L"全部格式");
    SendMessage(combo,CB_ADDSTRING,0,(LPARAM)L"FLAC");
    SendMessage(combo,CB_ADDSTRING,0,(LPARAM)L"MP3");
    SendMessage(combo,CB_SETCURSEL,0,0);
    SetWindowSubclass(add(6,L"BUTTON",L"显示未找到直链",BS_AUTOCHECKBOX|WS_DISABLED,674,14,146,26),skin,6,0);
    button(7,L"重试隐藏",824,12,76);
    label(0,L"每源条数",904,14,68);
    add(5,L"EDIT",L"20",WS_BORDER|ES_NUMBER,974,13,70,28);
    HWND spin=add(8,UPDOWN_CLASS,L"",UDS_AUTOBUDDY|UDS_ALIGNRIGHT|UDS_SETBUDDYINT,0,0,0,0);
    SendMessage(spin,UDM_SETRANGE32,1,100);
    SendMessage(spin,UDM_SETPOS32,0,20);
    label(0,L"音源：",10,52,50);
    int xs[]={58,128,211,281,379,449,540};
    for(int i=0;i<6;i++)check(10+i,sources[i],xs[i],52,xs[i+1]-xs[i]);
    CheckDlgButton(win,14,0); EnableWindow(ctl(14),FALSE);
    label(0,L"输出目录：",685,52,88);
    WCHAR path[MAX_PATH]=L"";
    if(!cfgGetStr("output",path,MAX_PATH)||!path[0])cfgGetStr("default_output",path,MAX_PATH);
    label(16,path,779,52,172);
    button(17,L"选择目录",958,48,88);
    button(20,L"下载勾选",10,88,140); button(21,L"下载选中行",158,88,120);
    check(22,L"同时下载歌词",284,91,133);
    CheckDlgButton(win,22,prefs.lyric);
    button(23,L"全选",418,88,70); button(24,L"全不选",496,88,70);
    label(30,L"",586,91,450);
    label(0,L"筛选",10,128,36);
    add(3,L"EDIT",L"",ES_AUTOHSCROLL,47,129,919,24);
    button(25,L"清除筛选",975,125,71);
    list=add(26,WC_LISTVIEW,L"",LVS_REPORT|LVS_SHOWSELALWAYS|LVS_NOCOLUMNHEADER|LVS_OWNERDRAWFIXED|WS_CLIPSIBLINGS,12,192,1035,346);
    ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(list,PAPER);
    ListView_SetTextBkColor(list,PAPER);
    SetWindowSubclass(list,rowClick,26,0);
    WCHAR *heads[]={L"歌名",L"歌手",L"专辑",L"时长",L"格式",L"大小",L"来源"};
    int widths[]={320,140,140,66,66,106,90};
    for(int i=0;i<7;i++){
        LVCOLUMN col={.mask=LVCF_TEXT|LVCF_WIDTH,.pszText=heads[i],.cx=widths[i]};
        ListView_InsertColumn(list,i,&col);
    }
    HIMAGELIST heights=ImageList_Create(1,26,ILC_COLOR32,1,1);
    ListView_SetImageList(list,heights,LVSIL_SMALL);
    label(31,L"",12,555,780);
    label(39,L"双击播放 · 右键更多",884,555,166);
    label(32,L"",64,588,208); label(33,L"",64,612,208);
    add(34,TRACKBAR_CLASS,L"",TBS_NOTICKS,273,600,255,30);
    label(35,L"",536,600,107);
    button(40,L"◀◀",640,598,39); button(41,L"Ⅱ",680,598,45); button(42,L"▶▶",727,598,40);
    button(43,L"循环",772,597,32); label(36,L"80%",810,600,40);
    add(37,TRACKBAR_CLASS,L"",TBS_NOTICKS,847,600,62,30);
    button(44,L"重扫",923,601,48);
    SendMessage(ctl(37),TBM_SETPOS,TRUE,80);
    SetWindowSubclass(ctl(34),skin,34,0);
    SetWindowSubclass(ctl(37),skin,37,0);
    SetWindowSubclass(ctl(1),skin,1,0);
    SetWindowSubclass(ctl(3),skin,3,0);
    initOverlays();
    RECT cr;GetClientRect(win,&cr);layoutOverlays(cr.right,cr.bottom);
    received=0;
    refresh(); player(); SetTimer(win,1,1000,NULL);SetTimer(win,2,33,NULL);
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    int id=LOWORD(w);
    switch(m){
    case WM_CREATE: win=h; init(); return 0;
    case WM_MOUSEMOVE:{
        if(dragCol>=0){
            SetCursor(LoadCursor(NULL,IDC_SIZEWE));
            applyColumnDrag(LOWORD(l));
            return 0;
        }
        int hover=hitDivider(LOWORD(l),HIWORD(l));
        if(hover!=dragHover){
            dragHover=hover;
            invalidateHeader();
        }
        closeHover(h,m,l);
        break;
    }
    case WM_MOUSELEAVE:
        if(dragHover!=-1){dragHover=-1;invalidateHeader();}
        closeHover(h,m,l);break;
    case WM_NCMOUSEMOVE: closeHover(h,m,l);break;
    case WM_LBUTTONUP:
        if(dragCol>=0){
            applyColumnDrag(LOWORD(l));
            dragCol=-1;
            saveColumns();
            ReleaseCapture();
            dragHover=hitDivider(LOWORD(l),HIWORD(l));
            SetCursor(LoadCursor(NULL,dragHover>=0?IDC_SIZEWE:IDC_ARROW));
            invalidateHeader();
            return 0;
        }
        break;
    case WM_SETCURSOR:
        if(LOWORD(l)==HTCLIENT){
            POINT p;GetCursorPos(&p);ScreenToClient(h,&p);
            if(dragCol>=0||hitDivider(p.x,p.y)>=0){
                SetCursor(LoadCursor(NULL,IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_NCCALCSIZE:{
        RECT *area=(RECT*)l;
        int top=area->top;
        DefWindowProc(h,m,w,l);
        area->top=top+(IsZoomed(h)?GetSystemMetrics(SM_CYFRAME)+GetSystemMetrics(SM_CXPADDEDBORDER):1);
        return 0;
    }
    case WM_NCHITTEST:{
        POINT p={(short)LOWORD(l),(short)HIWORD(l)};
        ScreenToClient(h,&p);
        RECT r;GetClientRect(h,&r);
        if(!IsZoomed(h)&&p.y<5)return p.x<8?HTTOPLEFT:p.x>=r.right-8?HTTOPRIGHT:HTTOP;
        if(PtInRect(&r,p)&&p.y<32)return p.x<r.right-240?HTCAPTION:HTCLIENT;
        break;
    }
    case WM_GETMINMAXINFO:{
        RECT r={0,0,1056,457};
        AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
        ((MINMAXINFO*)l)->ptMinTrackSize=(POINT){r.right-r.left,r.bottom-r.top};
        return 0;
    }
    case WM_SIZE:
        if(list){
            if(w==SIZE_MINIMIZED){saveWindowState();return 0;}
            resize(LOWORD(l),HIWORD(l)-32);
        }
        return 0;
    case WM_CLOSE:
        saveWindowState();DestroyWindow(h);return 0;
    case WM_MOUSEWHEEL:{
        POINT pt={(short)LOWORD(l),(short)HIWORD(l)};
        HWND target=WindowFromPoint(pt);
        if(target==lyricWin||target==playlistWin)return SendMessage(target,WM_MOUSEWHEEL,w,l);
        break;
    }
    case WM_LBUTTONDOWN:
        if(HIWORD(l)<32 && LOWORD(l)>=816+dx){
            int slot=(LOWORD(l)-816-dx)/40;
            if(slot<3)SendMessage(h,WM_COMMAND,71+slot,0);
            else if(slot==3)ShowWindow(h,SW_MINIMIZE);
            else if(slot==4)ShowWindow(h,IsZoomed(h)?SW_RESTORE:SW_MAXIMIZE);
            else PostMessage(h,WM_CLOSE,0,0);
            return 0;
        }
        if(HIWORD(l)>=593+dy+32 && HIWORD(l)<635+dy+32 && LOWORD(l)>=976+dx && LOWORD(l)<1046+dx){
            if(LOWORD(l)<976+dx+35)toggleLyricPanel();else togglePlaylistPanel();
            return 0;
        }
        int div=hitDivider(LOWORD(l),HIWORD(l));
        if(div>=0){
            dragCol=div;
            dragStartX=LOWORD(l);
            memcpy(dragSaved,columns,sizeof columns);
            SetCapture(h);
            SetCursor(LoadCursor(NULL,IDC_SIZEWE));
            invalidateHeader();
            return 0;
        }
        if(LOWORD(l)>=12 && LOWORD(l)<52 && HIWORD(l)>=194 && HIWORD(l)<224)
            SendMessage(h,WM_COMMAND,selected==count?24:23,0);
        return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps; HDC target=BeginPaint(h,&ps);
        RECT cr;GetClientRect(h,&cr);
        ensureBackBuffer(target,cr.right,cr.bottom);
        HDC dc=paintDC;
        FillRect(dc,&cr,bg);
        titleBar(h,dc,32,TRUE);
        SetViewportOrgEx(dc,0,32,NULL);
        sprite(dc,10,12,0,0,32,34);
        recordDisc(dc,590+dy);
        drawOverlayIcons(dc,976+dx,593+dy);
        box(dc,(RECT){46,12,420+dx,46},RGB(255,255,255),8);
        box(dc,(RECT){46,126,967+dx,156},RGB(255,255,255),7);
        box(dc,(RECT){12,544+dy,1047+dx,550+dy},RGB(214,218,225),6);
        if(searchDone>0)
            box(dc,(RECT){12,544+dy,12+MulDiv(1035+dx,searchDone,searchTotal),550+dy},RGB(48,181,72),6);
        box(dc,(RECT){12,162,1047+dx,192},RGB(225,228,234),0);
        SelectObject(dc,font); SetBkMode(dc,TRANSPARENT);
        WCHAR *heads[]={L"歌名",L"歌手",L"专辑",L"时长",L"格式",L"大小",L"来源"};
        for(int i=1;i<=8;i++){
            int x=12+column(i);
            BOOL active=(dragCol==i || (dragCol<0 && dragHover==i));
            box(dc,(RECT){x,162,x+(active?2:1),192},active?RGB(60,131,219):RGB(213,216,224),0);
            if(i<=7){
                RECT cell={x+8,162,12+column(i+1)-8,192};
                DrawText(dc,heads[i-1],2,&cell,DT_SINGLELINE|DT_VCENTER|(i==6?DT_RIGHT:0));
            }
        }
        HBRUSH edge=CreateSolidBrush(RGB(173,181,196));
        FrameRect(dc,&(RECT){25,170,39,184},edge);DeleteObject(edge);
        if(selected)TextOut(dc,25,166,selected==count?L"✓":L"−",1);
        SetViewportOrgEx(dc,0,0,NULL);
        BitBlt(target,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
        EndPaint(h,&ps); return 0;
    }
    case WM_CONTEXTMENU:
        if((HWND)w==h && l!=-1){
            POINT pt={(short)LOWORD(l),(short)HIWORD(l)},local=pt;
            ScreenToClient(h,&local);
            if(local.y>=194 && local.y<224 && local.x>=12 && local.x<1047+dx){
                songMenu(-1,pt);
                return 0;
            }
        }
        if((HWND)w==list){
            POINT pt={(short)LOWORD(l),(short)HIWORD(l)};
            int row;
            if(l==-1){
                row=ListView_GetNextItem(list,-1,LVNI_FOCUSED);
                if(row<0)return 0;
                RECT r;ListView_GetItemRect(list,row,&r,LVIR_BOUNDS);
                pt=(POINT){75,r.bottom};ClientToScreen(list,&pt);
            }else{
                LVHITTESTINFO hit={.pt=pt};ScreenToClient(list,&hit.pt);
                row=ListView_HitTest(list,&hit);
            }
            if(row>=0&&row<count)songMenu(row,pt);
            return 0;
        }
        break;
    case WM_MEASUREITEM:{
        MEASUREITEMSTRUCT *item=(void*)l;
        item->itemHeight=item->CtlType==ODT_MENU?27:26;
        if(item->CtlType==ODT_MENU)item->itemWidth=196;
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN:
        SetBkMode((HDC)w,TRANSPARENT); return (LRESULT)bg;
    case WM_DRAWITEM:{
        DRAWITEMSTRUCT *d=(void*)l;
        HDC dc=d->hDC;
        RECT r=d->rcItem;
        SetBkMode(dc,TRANSPARENT); SelectObject(dc,font);
        if(d->CtlType==ODT_MENU){
            BOOL disabled=d->itemState&ODS_DISABLED;
            box(dc,r,!disabled&&(d->itemState&ODS_SELECTED)?RGB(61,133,219):RGB(232,233,239),0);
            HDC src=CreateCompatibleDC(dc);
            HBITMAP bmp=LoadBitmap(GetModuleHandle(NULL),MAKEINTRESOURCE(102));
            HGDIOBJ old=SelectObject(src,bmp);
            BitBlt(dc,r.left+8,r.top+3,20,20,src,0,20*(d->itemID-100),SRCCOPY);
            SelectObject(src,old);DeleteObject(bmp);DeleteDC(src);
            SetTextColor(dc,disabled?RGB(141,144,154):RGB(32,33,44));
            r.left+=36;
            DrawText(dc,(WCHAR*)d->itemData,-1,&r,DT_SINGLELINE|DT_VCENTER);
            return TRUE;
        }
        if(id==26){
            int i=d->itemID;
            if(i<0||i>=count)return TRUE;
            r.right=1035+dx;
            box(dc,r,d->itemState&ODS_SELECTED?RGB(169,178,190):PAPER,0);
            RECT mark={13,r.top+6,27,r.top+20};
            BOOL checked=ListView_GetCheckState(list,i);
            HBRUSH border=CreateSolidBrush(checked?RGB(90,151,235):RGB(193,201,214));
            FrameRect(dc,&mark,border);DeleteObject(border);
            if(checked){
                HPEN pen=CreatePen(PS_SOLID,2,RGB(45,130,238));
                HGDIOBJ old=SelectObject(dc,pen);
                MoveToEx(dc,16,r.top+13,NULL);LineTo(dc,19,r.top+16);LineTo(dc,25,r.top+9);
                SelectObject(dc,old);DeleteObject(pen);
            }
            sprite(dc,44,r.top+4,32,0,19,18);
            for(int j=0;j<7;j++){
                WCHAR b[128];ListView_GetItemText(list,i,j,b,128);
                RECT cell={j?column(j+1)+8:72,r.top,column(j+2)-8,r.bottom};
                DrawText(dc,b,-1,&cell,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|(j==5?DT_RIGHT:0));
            }
            return TRUE;
        }
        FillRect(dc,&r,bg);
        if(id==41){
            if(playing)TransparentBlt(dc,0,0,45,32,pauseDC,0,0,45,32,RGB(240,240,245));
            else TransparentBlt(dc,0,0,45,32,playDC,0,0,45,32,RGB(240,240,245));
            return TRUE;
        }
        if(id>=40 && id<=44 && (id!=43||!repeat)){
            int src[]={54,93,138,178,210};
            sprite(dc,0,0,src[id-40],0,r.right,r.bottom);return TRUE;
        }
        COLORREF color=id==20?RGB(47,178,73):id==7||id==25||id>=40?RGB(66,67,79):RGB(49,120,211);
        box(dc,r,d->itemState&ODS_SELECTED?RGB(35,65,110):color,11);
        WCHAR b[50]; GetWindowText(d->hwndItem,b,50);
        SetTextColor(d->hDC,RGB(255,255,255)); SetBkMode(d->hDC,TRANSPARENT);
        DrawText(d->hDC,b,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return TRUE;
    }
    case WM_APP+1:
    case WM_COMMAND:
        if(!list)return 0;
        if(HIWORD(w)==EN_CHANGE && (id==1||id==3)){
            InvalidateRect(ctl(id),NULL,TRUE);
            if(id==3)refresh();
            return 0;
        }
        if((id==4 && HIWORD(w)==CBN_SELCHANGE)||(id>=10 && id<=15)){refresh();return 0;}
        if(HIWORD(w)!=BN_CLICKED)return 0;
        switch(id){
        case 2: searchNow(); break;
        case 7: text(31,L"示例模式没有隐藏的在线结果"); break;
        case 71: panel(203);break;
        case 72: panel(202);break;
        case 73: if(!busy)panel(201);else text(31,L"请等待搜索完成");break;
        case 17:{
            HWND target=m==WM_APP+1?(HWND)l:ctl(16);
            HWND owner=GetParent(target);
            IFileOpenDialog *dialog=NULL;
            IShellItem *folder=NULL;
            PWSTR path=NULL;
            FILEOPENDIALOGOPTIONS options;
            HRESULT hr=CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,
                                        &IID_IFileOpenDialog,(void**)&dialog);
            if(SUCCEEDED(hr))hr=IFileOpenDialog_GetOptions(dialog,&options);
            if(SUCCEEDED(hr))hr=IFileOpenDialog_SetOptions(dialog,options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
            if(SUCCEEDED(hr))hr=IFileOpenDialog_SetTitle(dialog,L"选择文件夹");
            if(SUCCEEDED(hr))hr=IFileOpenDialog_Show(dialog,owner);
            if(SUCCEEDED(hr))hr=IFileOpenDialog_GetResult(dialog,&folder);
            if(SUCCEEDED(hr))hr=IShellItem_GetDisplayName(folder,SIGDN_FILESYSPATH,&path);
            if(SUCCEEDED(hr))SetWindowText(target,path);
            if(SUCCEEDED(hr)&&target==ctl(16)){cfgSetStr("output",path);cfgSave();}
            else if(hr!=HRESULT_FROM_WIN32(ERROR_CANCELLED))
                MessageBox(h,L"无法选择输出目录。",L"GoMusic",MB_ICONERROR);
            CoTaskMemFree(path);
            if(folder)IShellItem_Release(folder);
            if(dialog)IFileOpenDialog_Release(dialog);
            break;
        }
        case 20: case 21:{
            if(busy){text(31,L"请等待搜索完成");break;}
            int n=0;
            for(int i=0;i<count;i++){
                if(!(id==20?ListView_GetCheckState(list,i):ListView_GetItemState(list,i,LVIS_SELECTED)))continue;
                Job *job=&jobs[rows[i]];
                if(!job->active)*job=(Job){.active=TRUE,.lyrics=IsDlgButtonChecked(h,22)};
                n++;
            }
            if(n)panel(201);else text(31,L"请先勾选或选中对应歌曲");
            break;
        }
        case 23: case 24:
            refreshing=TRUE;
            for(int i=0;i<count;i++){ListView_SetCheckState(list,i,id==23);}
            refreshing=FALSE; summary(); break;
        case 25: text(3,L""); break;
        case 44: refresh(); break;
        case 40: step(-1); break;
        case 41:
            if(loading)stopAudio();
            else if(opened){playing=audioToggle()!=0;player();}
            else if(count){playFrom=0;playIndex(rows[0]);}
            break;
        case 42: step(1); break;
        case 43: repeat=!repeat; text(43,repeat?L"单曲":L"循环"); break;
        }
        return 0;
    case WM_NOTIFY:{
        NMHDR *n=(void*)l;
        if(n->hwndFrom!=list || !list)break;
        if(n->code==LVN_ITEMCHANGED && !refreshing)summary();
        if(n->code==NM_DBLCLK){
            int i=((NMITEMACTIVATE*)l)->iItem;
            if(i>=0 && i<count){playFrom=0;playIndex(rows[i]);}
        }
        if(n->code==NM_CUSTOMDRAW){
            NMLVCUSTOMDRAW *d=(void*)l;
            if(d->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
            if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT)
                d->clrTextBk=PAPER;
        }
        return 0;
    }
    case WM_HSCROLL:
        if((HWND)l==ctl(34)&&opened&&LOWORD(w)!=TB_THUMBTRACK){
            int to=SendMessage((HWND)l,TBM_GETPOS,0,0);
            if(audioSeek(to))pos=to;
            player();
        }
        if((HWND)l==ctl(37)){
            volume();
            WCHAR b[10]; swprintf(b,10,L"%d%%",(int)SendMessage((HWND)l,TBM_GETPOS,0,0)); text(36,b);
        }
        return 0;
    case WM_TIMER:
        if(w==3){finishSearch();return 0;}
        if(w==2){
            if(playing&&!IsIconic(h)){
                if(++discPulse>=2){discPulse=0;discFrame=(discFrame+1)%DISC_FRAMES;}
                InvalidateRect(h,&(RECT){11,622+dy,57,668+dy},FALSE);
                InvalidateRect(ctl(34),NULL,FALSE);
            }
            syncLyrics();
            if(GetTickCount64()-lastOverlayTick>=100){
                lastOverlayTick=GetTickCount64();
                if(lyricVisible)InvalidateRect(lyricWin,NULL,FALSE);
                if(playlistVisible)InvalidateRect(playlistWin,NULL,FALSE);
            }
            return 0;
        }
        audioTick();
        return 0;
    case WM_DESTROY:
        stopAudio();
        if(paintDC){SelectObject(paintDC,paintOld);DeleteObject(paintBmp);DeleteDC(paintDC);paintDC=NULL;}
        PostQuitMessage(0); return 0;
    }
    return DefWindowProc(h,m,w,l);
}
int desktop(void){
    SetProcessDPIAware();
    OleInitialize(NULL);
    InitCommonControls();
    WNDCLASS wc={.lpfnWndProc=proc,.hInstance=GetModuleHandle(NULL),.lpszClassName=L"GoMusic",
        .hIcon=LoadIcon(GetModuleHandle(NULL),MAKEINTRESOURCE(1)),
        .hCursor=LoadCursor(NULL,IDC_ARROW),.hbrBackground=GetSysColorBrush(COLOR_BTNFACE)};
    DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
    int wx=cfgGetInt("win_x"),wy=cfgGetInt("win_y"),ww=cfgGetInt("win_w"),wh=cfgGetInt("win_h");
    if(ww<820||wh<520){
        RECT r={0,0,1408,864};
        AdjustWindowRect(&r,style,FALSE);
        ww=r.right-r.left;wh=r.bottom-r.top;wx=-1;wy=-1;
    }
    RECT wa;SystemParametersInfo(SPI_GETWORKAREA,0,&wa,0);
    if(wx<0||wy<0){
        wx=wa.left+(wa.right-wa.left-ww)/2;if(wx<wa.left)wx=wa.left;
        wy=wa.top+(wa.bottom-wa.top-wh)/2;if(wy<wa.top)wy=wa.top;
    }else{
        if(wx>wa.right-ww)wx=wa.right-ww;if(wx<wa.left)wx=wa.left;
        if(wy>wa.bottom-wh)wy=wa.bottom-wh;if(wy<wa.top)wy=wa.top;
    }
    int cx=wx,cy=wy;
    if(!RegisterClass(&wc)||!CreateWindow(wc.lpszClassName,L"GoMusic",style|WS_VISIBLE,
        cx,cy,ww,wh,NULL,NULL,wc.hInstance,NULL)){
        MessageBox(NULL,L"窗口初始化失败",L"GoMusic",MB_ICONERROR);return 1;
    }
    if(cfgGetInt("win_max"))ShowWindow(win,SW_SHOWMAXIMIZED);
    MSG msg;
    while(GetMessage(&msg,NULL,0,0)>0){
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && msg.hwnd==ctl(1)){SendMessage(win,WM_COMMAND,2,0);continue;}
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && msg.hwnd==ctl(3))continue;
        {TranslateMessage(&msg);DispatchMessage(&msg);}
    }
    OleUninitialize();
    return 0;
}
#endif
