#ifndef _WIN32
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <stdint.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <locale.h>
#include <dlfcn.h>
#include <ctype.h>
#include <poll.h>

/* Minimal X11 ABI declarations: the binary loads libX11.so.6 at runtime. */
typedef struct _XDisplay Display;
typedef unsigned long XID;
typedef XID Window;
typedef XID Drawable;
typedef unsigned long Atom;
typedef unsigned long Time;
typedef unsigned long KeySym;
typedef int Bool;
typedef int Status;
typedef void *Visual;
typedef void *GC;
typedef void *XIM;
typedef void *XIC;
typedef struct {
    int width, height;
    int xoffset, format;
    char *data;
    int byte_order, bitmap_unit, bitmap_bit_order, bitmap_pad, depth, bytes_per_line, bits_per_pixel;
    unsigned long red_mask, green_mask, blue_mask;
    void *obdata;
    struct { void *(*create_image)(void); int (*destroy_image)(void *); unsigned long (*get_pixel)(void); int (*put_pixel)(void); void *(*sub_image)(void); int (*add_pixel)(void); } f;
} XImage;
typedef struct {
    long flags;
    int x, y, width, height, min_width, min_height, max_width, max_height;
    int width_inc, height_inc;
    struct { int x, y; } min_aspect, max_aspect;
    int base_width, base_height, win_gravity;
} XSizeHints;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root, subwindow;
    Time time;
    int x, y, x_root, y_root;
    unsigned int state, keycode;
    Bool same_screen;
} XKeyEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root, subwindow;
    Time time;
    int x, y, x_root, y_root;
    unsigned int state, button;
    Bool same_screen;
} XButtonEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root, subwindow;
    Time time;
    int x, y, x_root, y_root;
    unsigned int state;
    char is_hint;
    Bool same_screen;
} XMotionEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    int x, y, width, height, count;
} XExposeEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    Atom message_type;
    int format;
    union { char b[20]; short s[10]; long l[5]; } data;
} XClientMessageEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window event, window;
    int x, y, width, height, border_width;
    Window above;
    Bool override_redirect;
} XConfigureEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window owner, requestor;
    Atom selection, target, property;
    Time time;
} XSelectionRequestEvent;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window requestor;
    Atom selection, target, property;
    Time time;
} XSelectionEvent;
typedef union {
    int type;
    XKeyEvent xkey;
    XButtonEvent xbutton;
    XMotionEvent xmotion;
    XExposeEvent xexpose;
    XConfigureEvent xconfigure;
    XClientMessageEvent xclient;
    XSelectionRequestEvent xselectionrequest;
    XSelectionEvent xselection;
    long pad[24];
} XEvent;
#define False 0
#define True 1
#define None 0L
#define ZPixmap 2
#define PropModeReplace 0
#define PPosition (1L << 2)
#define PMinSize (1L << 4)
#define PMaxSize (1L << 5)
#define KeyPressMask (1L << 0)
#define ButtonPressMask (1L << 2)
#define ButtonReleaseMask (1L << 3)
#define PointerMotionMask (1L << 6)
#define LeaveWindowMask (1L << 5)
#define ExposureMask (1L << 15)
#define StructureNotifyMask (1L << 17)
#define FocusChangeMask (1L << 21)
#define KeyPress 2
#define ButtonPress 4
#define ButtonRelease 5
#define MotionNotify 6
#define LeaveNotify 8
#define FocusIn 9
#define FocusOut 10
#define Expose 12
#define ConfigureNotify 22
#define SelectionRequest 30
#define SelectionNotify 31
#define ClientMessage 33
#define XBufferOverflow -1
#define ShiftMask (1 << 0)
#define ControlMask (1 << 2)
#define Button1 1
#define XNInputStyle "inputStyle"
#define XNClientWindow "clientWindow"
#define XNFocusWindow "focusWindow"
#define XIMPreeditNothing 0x0008L
#define XIMStatusNothing 0x0400L
#define XK_Return 0xff0d
#define XK_Escape 0xff1b
#define XK_BackSpace 0xff08
#define XK_Delete 0xffff
#define XK_Tab 0xff09
#define XK_Home 0xff50
#define XK_Left 0xff51
#define XK_Up 0xff52
#define XK_Right 0xff53
#define XK_Down 0xff54
#define XK_End 0xff57
#define XK_a 0x0061
#define XK_c 0x0063
#define XK_v 0x0076
#define XK_x 0x0078
#define Button1Mask (1 << 8)
extern int XDefaultScreen(Display *);
extern Window XRootWindow(Display *, int);
extern Visual *XDefaultVisual(Display *, int);
extern int XDefaultDepth(Display *, int);
extern int XDisplayWidth(Display *, int);
extern int XDisplayHeight(Display *, int);
extern GC XDefaultGC(Display *, int);
extern Display *XOpenDisplay(const char *);
extern int XCloseDisplay(Display *);
extern Window XCreateSimpleWindow(Display *, Window, int, int, unsigned int, unsigned int, unsigned int, unsigned long, unsigned long);
extern void XDestroyWindow(Display *, Window);
extern void XMapWindow(Display *, Window);
extern void XMoveWindow(Display *, Window, int, int);
extern void XMoveResizeWindow(Display *, Window, int, int, unsigned int, unsigned int);
extern void XIconifyWindow(Display *, Window, int);
extern void XStoreName(Display *, Window, const char *);
extern Atom XInternAtom(Display *, const char *, Bool);
extern void XChangeProperty(Display *, Window, Atom, Atom, int, int, const unsigned char *, int);
extern void XSetWMNormalHints(Display *, Window, XSizeHints *);
extern Status XSetWMProtocols(Display *, Window, Atom *, int);
extern void XSelectInput(Display *, Window, long);
extern int XPending(Display *);
extern void XNextEvent(Display *, XEvent *);
extern void XSync(Display *, Bool);
extern void XSetSelectionOwner(Display *, Atom, Window, Time);
extern Status XSendEvent(Display *, Window, Bool, long, XEvent *);
extern void XFree(void *);
extern XImage *XCreateImage(Display *, Visual *, unsigned int, int, int, char *, unsigned int, unsigned int, int, int);
extern void XPutImage(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned int, unsigned int);
extern XIM XOpenIM(Display *, void *, char *, char *);
extern XIC XCreateIC(XIM, ...);
extern void XDestroyIC(XIC);
extern void XSetICFocus(XIC);
extern void XUnsetICFocus(XIC);
extern Bool XFilterEvent(XEvent *, Window);
extern char *XSetLocaleModifiers(const char *);
extern int XConnectionNumber(Display *);
extern int Xutf8LookupString(XIC, XKeyEvent *, char *, int, KeySym *, Status *);
extern int XLookupString(XKeyEvent *, char *, int, KeySym *, void *);
static int (*pXutf8LookupString)(XIC, XKeyEvent *, char *, int, KeySym *, Status *);
static int (*pXLookupString)(XKeyEvent *, char *, int, KeySym *, void *);
static void (*pXSync)(Display *, Bool);
static void (*pXSetSelectionOwner)(Display *, Atom, Window, Time);

/* stb_truetype software text rendering. */
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "third_party/stb_truetype.h"

static int WINW = 1280, WINH = 752;
static int W = 1280, H = 720;
static int dx = 224, dy = 72;
static uint32_t *fbBase;
static uint32_t *fb;
static XImage *gXImage;
static int titleHoverSlot = -1;
static int dragWindow = 0, dragWinDx = 0, dragWinDy = 0;
static int winX = 0, winY = 0;
static int maximized = 0, restoreX, restoreY, restoreW, restoreH;
static int gRunning = 1;
static int dialogKind = 0;
static Display *gDpy;
static Window gWin;
static Atom gClipboard, gUtf8;
static char clipText[1024];
static int ctxOpen=0,ctxX=0,ctxY=0,ctxKind=0,ctxIdx=-1,ctxHover=-1;
static int ctxItemCount(void){return ctxKind==1?10:5;}
static stbtt_fontinfo gFont;
static int gFontReady;
static float uiScale=1.0f;
static int scaledSize(int size){int v=(int)lroundf((float)size*uiScale);return v<8?8:v;}

#define RGB(r,g,b) (((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b))
#define PAPER RGB(240,240,245)
#define TEXT RGB(32,33,44)
#define MUTED RGB(150,152,161)
#define BLUE RGB(49,120,211)
#define BLUE_HOVER RGB(60,131,219)
#define GREEN RGB(47,178,73)
#define BORDER RGB(214,218,225)

/* damage rectangle in full-window coordinates, and current surface Y offset */
static int gDmgX0=0,gDmgY0=0,gDmgX1=1280,gDmgY1=752,gSurfY=0;
static int clipX0,clipY0,clipX1,clipY1;
static void clipAll(void){
    clipX0=gDmgX0<0?0:gDmgX0; clipX1=gDmgX1>W?W:gDmgX1;
    clipY0=gDmgY0-gSurfY; if(clipY0<0)clipY0=0; clipY1=gDmgY1-gSurfY; if(clipY1>H)clipY1=H;
    if(clipX1<clipX0)clipX1=clipX0; if(clipY1<clipY0)clipY1=clipY0;
}
static void clipSet(int x,int y,int w,int h){
    int x0=x<0?0:x,x1=x+w>W?W:x+w;
    int y0=y<0?0:y,y1=y+h>H?H:y+h;
    int d0=gDmgX0,d1=gDmgX1>W?W:gDmgX1,dy0=gDmgY0-gSurfY,dy1=gDmgY1-gSurfY;
    if(x0<d0)x0=d0; if(x1>d1)x1=d1; if(y0<dy0)y0=dy0; if(y1>dy1)y1=dy1;
    if(x1<x0)x1=x0; if(y1<y0)y1=y0;
    clipX0=x0;clipX1=x1;clipY0=y0;clipY1=y1;
}
static void fillRect(int x,int y,int w,int h,uint32_t c){
    int x0=x,x1=x+w,y0=y,y1=y+h;
    if(x0<clipX0)x0=clipX0; if(y0<clipY0)y0=clipY0; if(x1>clipX1)x1=clipX1; if(y1>clipY1)y1=clipY1;
    if(x1<=x0||y1<=y0)return;
    for(int j=y0;j<y1;j++){uint32_t *p=fb+j*W+x0;for(int i=x0;i<x1;i++)p[i-x0]=c;}
}
static void blend(int x,int y,uint32_t c,float a){
    if(x<clipX0||x>=clipX1||y<clipY0||y>=clipY1||a<=0)return;
    if(a>1)a=1;
    uint32_t d=fb[y*W+x];
    int dr=(d>>16)&255,dg=(d>>8)&255,db=d&255;
    int sr=(c>>16)&255,sg=(c>>8)&255,sb=c&255;
    int r=(int)(dr+(sr-dr)*a+0.5f),g=(int)(dg+(sg-dg)*a+0.5f),b=(int)(db+(sb-db)*a+0.5f);
    fb[y*W+x]=RGB(r,g,b);
}
static float distRound(float px,float py,float w,float h,float r){
    float a=fmaxf(0,fabsf(px-w/2)-w/2+r), b=fmaxf(0,fabsf(py-h/2)-h/2+r);
    return sqrtf(a*a+b*b)-r;
}
static void boxAA(int x,int y,int w,int h,int r,uint32_t c){
    if(w<=0||h<=0)return;
    int i0=clipX0-x;if(i0<0)i0=0; int i1=clipX1-x;if(i1>w)i1=w;
    int j0=clipY0-y;if(j0<0)j0=0; int j1=clipY1-y;if(j1>h)j1=h;
    if(i1<=i0||j1<=j0)return;
    if(r<=0){fillRect(x,y,w,h,c);return;}
    for(int j=j0;j<j1;j++){
        for(int i=i0;i<i1;i++){
            float d=distRound(i+0.5f,j+0.5f,(float)w,(float)h,(float)r);
            float a=0.5f-d;
            if(a>0)blend(x+i,y+j,c,a>1?1:a);
        }
    }
}
static void box(int x,int y,int w,int h,int r,uint32_t c){ boxAA(x,y,w,h,r,c); }
static void frameRect(int x,int y,int w,int h,uint32_t c,int t){
    fillRect(x,y,w,t,c);fillRect(x,y+h-t,w,t,c);fillRect(x,y,t,h,c);fillRect(x+w-t,y,t,h,c);
}
static void line(int x0,int y0,int x1,int y1,uint32_t c,int t){
    if(y0==y1){fillRect(x0,y0,x1-x0,t,c);return;}
    if(x0==x1){fillRect(x0,y0,t,y1-y0,c);return;}
}

static void setDamage(int x0,int y0,int x1,int y1){
    if(x0<0)x0=0;if(y0<0)y0=0;if(x1>WINW)x1=WINW;if(y1>WINH)y1=WINH;
    gDmgX0=x0;gDmgY0=y0;gDmgX1=x1;gDmgY1=y1;
}
static void damageAll(void){setDamage(0,0,WINW,WINH);}

typedef struct { int cp,size,w,h,xoff,yoff; unsigned char *bmp; } Glyph;
#define GCACHE 4096
static Glyph gcache[GCACHE];
static Glyph *glyphFor(int cp,int size){
    unsigned h=((unsigned)cp*2654435761u^(unsigned)size*97u)&(GCACHE-1);
    for(int k=0;k<GCACHE;k++){
        Glyph *g=&gcache[(h+k)&(GCACHE-1)];
        if(g->cp==cp&&g->size==size&&g->bmp)return g;
        if(!g->cp){
            float scale=stbtt_ScaleForPixelHeight(&gFont,(float)size);
            int w=0,hgt=0,xoff=0,yoff=0;
            unsigned char *b=stbtt_GetCodepointBitmap(&gFont,scale,scale,cp,&w,&hgt,&xoff,&yoff);
            if(!b||w<=0||hgt<=0){stbtt_FreeBitmap(b,0);g->cp=cp;g->size=size;g->w=0;g->h=0;g->bmp=(unsigned char*)1;return g;}
            g->cp=cp;g->size=size;g->w=w;g->h=hgt;g->xoff=xoff;g->yoff=yoff;
            g->bmp=(unsigned char*)malloc((size_t)w*hgt);
            if(g->bmp)memcpy(g->bmp,b,(size_t)w*hgt);
            stbtt_FreeBitmap(b,0);
            return g;
        }
    }
    return NULL;
}
static int utf8Next(const char **pp){
    const unsigned char *p=(const unsigned char*)*pp; int cp=0,n=1;
    if(p[0]<0x80){cp=p[0];}
    else if((p[0]&0xE0)==0xC0){cp=((p[0]&31)<<6)|(p[1]&63);n=2;}
    else if((p[0]&0xF0)==0xE0){cp=((p[0]&15)<<12)|((p[1]&63)<<6)|(p[2]&63);n=3;}
    else if((p[0]&0xF8)==0xF0){cp=((p[0]&7)<<18)|((p[1]&63)<<12)|((p[2]&63)<<6)|(p[3]&63);n=4;}
    else {cp=p[0];}
    *pp+=n;
    return cp;
}
static int textWidth(const char *s,int size){
    if(!gFontReady||!s)return 0;
    size=scaledSize(size);
    float scale=stbtt_ScaleForPixelHeight(&gFont,(float)size);
    int x=0;const char *p=s;
    while(*p){int cp=utf8Next(&p);int adv=0,lsb=0;stbtt_GetCodepointHMetrics(&gFont,cp,&adv,&lsb);x+=(int)lroundf(adv*scale);}
    return x;
}
static void drawTextClip(int x,int y,int size,uint32_t c,const char *s){
    if(!gFontReady||!s)return;
    size=scaledSize(size);
    float scale=stbtt_ScaleForPixelHeight(&gFont,(float)size);
    int asc=0,desc=0,gap=0;stbtt_GetFontVMetrics(&gFont,&asc,&desc,&gap);
    int base=y+(int)lroundf(asc*scale);
    const char *p=s;
    while(*p){
        int cp=utf8Next(&p);
        if(cp=='\n')continue;
        Glyph *g=glyphFor(cp,size);
        int adv=0,lsb=0;stbtt_GetCodepointHMetrics(&gFont,cp,&adv,&lsb);
        if(g&&g->w>0&&g->bmp){
            int ox=x+g->xoff,oy=base+g->yoff;
            for(int j=0;j<g->h;j++){
                int py=oy+j; if(py<clipY0||py>=clipY1)continue;
                for(int i=0;i<g->w;i++){
                    int px=ox+i; if(px<clipX0||px>=clipX1)continue;
                    unsigned char a=g->bmp[j*g->w+i];
                    if(a)blend(px,py,c,a/255.0f);
                }
            }
        }
        x+=(int)lroundf(adv*scale);
    }
}
static void drawText(int x,int y,int size,uint32_t c,const char *s){ drawTextClip(x,y,size,c,s); }
static void drawTextC(int cx,int y,int size,uint32_t c,const char *s){ int w=textWidth(s,size); drawTextClip(cx-w/2,y,size,c,s); }
static void drawTextR(int rx,int y,int size,uint32_t c,const char *s){ int w=textWidth(s,size); drawTextClip(rx-w,y,size,c,s); }

/* UTF helpers */
static int u16_len(const WCHAR *s){return s?lstrlenW(s):0;}
static void u16_to_u8(const WCHAR *w,char *out,int cap){
    if(!out||cap<=0)return; if(!w){out[0]=0;return;}
    int o=0;
    for(int i=0;w[i]&&o<cap-1;i++){
        uint32_t cp=w[i];
        if(cp>=0xD800&&cp<=0xDBFF&&w[i+1]>=0xDC00&&w[i+1]<=0xDFFF){cp=0x10000+((cp-0xD800)<<10)+(w[i+1]-0xDC00);i++;}
        if(cp<0x80){if(o+1>=cap)break;out[o++]=(char)cp;}
        else if(cp<0x800){if(o+3>=cap)break;out[o++]=(char)(0xC0|(cp>>6));out[o++]=(char)(0x80|(cp&63));}
        else if(cp<0x10000){if(o+3>=cap)break;out[o++]=(char)(0xE0|(cp>>12));out[o++]=(char)(0x80|((cp>>6)&63));out[o++]=(char)(0x80|(cp&63));}
        else {if(o+3>=cap)break;out[o++]=(char)(0xF0|(cp>>18));out[o++]=(char)(0x80|((cp>>12)&63));out[o++]=(char)(0x80|((cp>>6)&63));out[o++]=(char)(0x80|(cp&63));}
    }
    out[o]=0;
}
static void u8_to_u16(const char *s,WCHAR *out,int cap){
    if(!out||cap<=0)return; if(!s){out[0]=0;return;}
    int o=0;const char *p=s;
    while(*p&&o<cap-1){int cp=utf8Next(&p);if(cp>=0x10000&&o+1<cap-1){cp-=0x10000;out[o++]=(WCHAR)(0xD800+(cp>>10));out[o++]=(WCHAR)(0xDC00+(cp&1023));}else out[o++]=(WCHAR)cp;}
    out[o]=0;
}
static void u16_append_u8(WCHAR *dst,int cap,const char *u8){
    int n=u16_len(dst); const char *p=u8;
    while(*p&&n<cap-1){int cp=utf8Next(&p);if(cp>=0x10000&&n+1<cap-1){cp-=0x10000;dst[n++]=(WCHAR)(0xD800+(cp>>10));dst[n++]=(WCHAR)(0xDC00+(cp&1023));}else dst[n++]=(WCHAR)cp;}
    dst[n]=0;
}
static void u16_backspace(WCHAR *s){int n=u16_len(s);if(n>0)s[n-1]=0;}
static void u16_clear(WCHAR *s){s[0]=0;}

/* 24/32bpp uncompressed BMP loader */
typedef struct { int w,h; uint32_t *px; } Image;
static Image loadBMP(const unsigned char *d,int len){
    Image im={0};
    if(!d||len<54||d[0]!='B'||d[1]!='M')return im;
    int off=d[10]|(d[11]<<8)|(d[12]<<16)|(d[13]<<24);
    int w=d[18]|(d[19]<<8)|(d[20]<<16)|(d[21]<<24);
    int h=d[22]|(d[23]<<8)|(d[24]<<16)|(d[25]<<24);
    int bpp=d[28]|(d[29]<<8);
    if(w<=0||h==0||(bpp!=24&&bpp!=32))return im;
    int bottomUp=h>0; if(h<0)h=-h;
    int stride=((w*bpp+31)/32)*4;
    if(off+stride*h>len)return im;
    im.w=w;im.h=h;im.px=(uint32_t*)malloc((size_t)w*h*4);
    if(!im.px)return im;
    for(int y=0;y<h;y++){
        int sy=bottomUp?h-1-y:y;
        const unsigned char *row=d+off+sy*stride;
        for(int x=0;x<w;x++){
            uint32_t c;
            if(bpp==24)c=RGB(row[x*3+2],row[x*3+1],row[x*3]);
            else c=RGB(row[x*4+2],row[x*4+1],row[x*4]);
            im.px[y*w+x]=c;
        }
    }
    return im;
}
static Image iconsImg, discImg, playImg, pauseImg;
static void drawImageRegion(const Image *im,int dx0,int dy0,int sx,int sy,int w,int h,int keyed,uint32_t key){
    if(!im||!im->px)return;
    for(int j=0;j<h;j++){
        int yy=dy0+j; if(yy<clipY0||yy>=clipY1)continue;
        int syy=sy+j; if(syy<0||syy>=im->h)continue;
        for(int i=0;i<w;i++){
            int xx=dx0+i; if(xx<clipX0||xx>=clipX1)continue;
            int sxx=sx+i; if(sxx<0||sxx>=im->w)continue;
            uint32_t c=im->px[syy*im->w+sxx];
            if(keyed&&c==key)continue;
            if(keyed)blend(xx,yy,c,1); else fb[yy*W+xx]=c;
        }
    }
}

/* Go exports */
extern void startSearch(WCHAR*,int,int,int);
extern int pollSearch(void);
extern int completedSources(void);
extern int searchErrors(WCHAR*,int);
extern int loadCachedSongs(void);
extern int dropCachedSong(int);
extern void beginMedia(int,int,WCHAR*,int);
extern void beginLyricsDownload(int,int,WCHAR*,int);
extern int mediaStatus(int,WCHAR*);
extern int colGet(int);
extern void colSet(int,int);
extern void dlAddHistory(WCHAR*,WCHAR*,int);
extern int dlHistoryCount(void);
extern int dlHistoryAt(int,WCHAR*,WCHAR*,int*);
extern void releaseMedia(int);
extern int cfgSave(void);
extern int cfgGetInt(const char*);
extern int cfgSetInt(const char*,int);
extern int cfgGetStr(const char*,WCHAR*,int);
extern int cfgSetStr(const char*,WCHAR*);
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
extern void beginLyrics(int);
extern int lyricsStatus(void);
extern int lyricsCount(void);
extern int lyricsTime(int);
extern void lyricsLine(int,WCHAR*,int);
extern int historyCount(void);
extern int historyMeta(int,int*,WCHAR*,WCHAR*,WCHAR*,int*);
extern int historyActivate(int);
extern int historyDownloaded(int);
extern int songDownloaded(int);
extern int deleteCatalogSong(int);
extern int deleteHistorySong(int);

typedef struct { WCHAR *title,*artist,*album,*format; int seconds,source; double mb; BOOL checked; } Song;
static Song songs[500];
static Song nowSong;
static WCHAR nowMeta[3][256];
static int nowValid=0;
static WCHAR meta[500][3][256];
static const WCHAR *sourceNames[]={L"酷我",L"网易云",L"酷狗",L"QQ音乐",L"咪咕",L"音乐库"};
static int songCount,received,rows[500],count,current=-1,pos=0,listScroll;
static BOOL online,busy,cachedView,opened,loading,playing,paused,repeatMode;
static int selectedRow=-1,volume=80,searchTotal,searchDone,activeSources;
static int sourceOn[6]={1,1,1,1,0,1};
static int formatSel=0,comboOpen=0;
static const char *formatNames[]={"全部格式","FLAC","MP3"};
static int prefLyric=1,prefName=0,prefThreads=4;
static int setThreads=4,setLyric=1,setName=0,setScale=1;
static char setThreadsU8[8]="4",setCacheU8[520]="";
static int dlTab=0,dlPaused=0;
static WCHAR searchText[256],filterText[256],limitText[32],outputPath[520],cachePath[520],currentPath[520];
static char statusText[1024]="输入歌名或歌手开始搜索";
static int focusField=0;
static long long lastClickMs=0; static int lastClickRow=-1;
static int hoverRow=-1,playlistHover=-1,playlistScroll=0,dragKind=0,dragOffset=0;
static long long nowMs(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return (long long)ts.tv_sec*1000+ts.tv_nsec/1000000;}
static void setStatus(const char *s){snprintf(statusText,sizeof statusText,"%s",s?s:"");}
static void setStatusU16(const WCHAR *w){u16_to_u8(w,statusText,sizeof statusText);}

void acceptTrack(int src,WCHAR *name,WCHAR *artist,WCHAR *album,int seconds,int bytes){
    if(received>=500||received<0)return;
    int i=received;
    lstrcpynW(meta[i][0],name?name:L"",256);
    lstrcpynW(meta[i][1],artist?artist:L"",256);
    lstrcpynW(meta[i][2],album?album:L"",256);
    songs[i]=(Song){meta[i][0],meta[i][1],meta[i][2],bytes>0?L"mp3":L"—",seconds,src,bytes/1048576.0,FALSE};
    received++;
}

static void summary(void){
    int n=0;double mb=0;
    for(int i=0;i<count;i++)if(songs[rows[i]].checked){n++;mb+=songs[rows[i]].mb;}
    char b[160];
    if(n)snprintf(b,sizeof b,"已选 %d / %d 首 · 合计约 %.2f MB",n,count,mb);
    else snprintf(b,sizeof b,"已选 0 / %d 首 · 合计约 0 B",count);
    static char summaryText[160];snprintf(summaryText,sizeof summaryText,"%s",b);
    /* stored for drawing */
    extern char gSummary[160]; snprintf(gSummary,160,"%s",b);
}
char gSummary[160]="已选 0 / 0 首 · 合计约 0 B";
static BOOL matchesText(const Song *s,const WCHAR *key){
    if(!key||!*key)return TRUE;
    char k[512],t[512],a[512],al[512];
    u16_to_u8(key,k,sizeof k);u16_to_u8(s->title,t,sizeof t);u16_to_u8(s->artist,a,sizeof a);u16_to_u8(s->album,al,sizeof al);
    char kl[512];int n=0;for(;k[n]&&n<511;n++)kl[n]=(char)tolower((unsigned char)k[n]);kl[n]=0;
    char tl[512],al2[512],all[512];
    for(int i=0;t[i]&&i<511;i++)tl[i]=(char)tolower((unsigned char)t[i]);tl[0]=tl[0];
    snprintf(tl,sizeof tl,"%s",t);snprintf(al2,sizeof al2,"%s",a);snprintf(all,sizeof all,"%s",al);
    for(char *p=tl;*p;p++)*p=(char)tolower((unsigned char)*p);
    for(char *p=al2;*p;p++)*p=(char)tolower((unsigned char)*p);
    for(char *p=all;*p;p++)*p=(char)tolower((unsigned char)*p);
    return strstr(tl,kl)||strstr(al2,kl)||strstr(all,kl);
}
/* ---- text field editing: caret, selection, clipboard ---- */
static void setClipboard(const char *s);
static char paddr[1024]="/";
static int caretField=-1,selAnchor=0,selCaret=0,editDrag=0;
static long long caretEpoch=0;
static void fieldRect(int f,int *rx,int *ry,int *rsize){
    if(f==1){*rx=46+8;*ry=17;*rsize=16;}
    else if(f==2){*rx=47+8;*ry=131;*rsize=16;}
    else if(f==3){*rx=974+dx+8;*ry=17;*rsize=16;}
    else if(f==4){int x=(W-720)/2,y=(H-540)/2;*rx=x+26;*ry=y+61;*rsize=15;}
    else if(f==5){int w=590,h=464,x=(W-w)/2,y=(H-h)/2;*rx=x+430;*ry=y+61;*rsize=15;}
    else if(f==6){int w=590,h=464,x=(W-w)/2,y=(H-h)/2;*rx=x+34;*ry=y+255;*rsize=14;}
    else {*rx=0;*ry=0;*rsize=16;}
}
static int fieldToU8(int f,char *out,int cap){
    out[0]=0;
    switch(f){
    case 1:u16_to_u8(searchText,out,cap);break;
    case 2:u16_to_u8(filterText,out,cap);break;
    case 3:u16_to_u8(limitText,out,cap);break;
    case 4:snprintf(out,cap,"%s",paddr);break;
    case 5:snprintf(out,cap,"%s",setThreadsU8);break;
    case 6:snprintf(out,cap,"%s",setCacheU8);break;
    default:break;
    }
    return (int)strlen(out);
}
static void fieldSetU8(int f,const char *u8){
    switch(f){
    case 1:u8_to_u16(u8,searchText,256);break;
    case 2:u8_to_u16(u8,filterText,256);break;
    case 3:{char d[8];int n=0;for(const char *p=u8;*p&&n<3;p++)if(*p>='0'&&*p<='9')d[n++]=*p;d[n]=0;u8_to_u16(d,limitText,32);}break;
    case 4:snprintf(paddr,sizeof paddr,"%s",u8);break;
    case 5:{char d[8];int n=0;for(const char *p=u8;*p&&n<2;p++)if(*p>='0'&&*p<='9')d[n++]=*p;d[n]=0;snprintf(setThreadsU8,sizeof setThreadsU8,"%s",d);}break;
    case 6:snprintf(setCacheU8,sizeof setCacheU8,"%s",u8);break;
    default:break;
    }
}
static int u8PrevPos(const char *s,int pos){if(pos<=0)return 0;pos--;while(pos>0&&((unsigned char)s[pos]&0xC0)==0x80)pos--;return pos;}
static int u8NextPos(const char *s,int pos){int n=(int)strlen(s);if(pos>=n)return n;pos++;while(pos<n&&((unsigned char)s[pos]&0xC0)==0x80)pos++;return pos;}
static int fieldLen(int f){char b[1200];return fieldToU8(f,b,sizeof b);}
static void refresh(void);
static void fieldChanged(int f){if(f==2)refresh();caretEpoch=nowMs();}
static void editDeleteSelection(int f){
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int a=selAnchor,b=selCaret;if(a>b){int t=a;a=b;b=t;}
    if(a<0)a=0;if(b>n)b=n;if(b<=a)return;
    memmove(buf+a,buf+b,(size_t)(n-b+1));
    fieldSetU8(f,buf);selCaret=selAnchor=a;fieldChanged(f);
}
static void editInsert(int f,const char *s){
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int a=selAnchor,b=selCaret;if(a>b){int t=a;a=b;b=t;}
    if(a<0)a=0;if(b>n)b=n;
    int sl=(int)strlen(s);if(n-(b-a)+sl>=(int)sizeof buf-1)return;
    char out[1200];memcpy(out,buf,(size_t)a);memcpy(out+a,s,(size_t)sl);memcpy(out+a+sl,buf+b,(size_t)(n-b+1));
    fieldSetU8(f,out);selCaret=selAnchor=a+sl;fieldChanged(f);
}
static void editCopy(int f,int cut){
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int a=selAnchor,b=selCaret;if(a>b){int t=a;a=b;b=t;}
    if(a<0)a=0;if(b>n)b=n;if(b<=a)return;
    char tmp[1200];int l=b-a;if(l>(int)sizeof tmp-1)l=(int)sizeof tmp-1;
    memcpy(tmp,buf+a,(size_t)l);tmp[l]=0;setClipboard(tmp);
    if(cut)editDeleteSelection(f);
}
static int textWidthU8(const char *s,int len,int size){
    if(len<=0)return 0;char tmp[1200];if(len>(int)sizeof tmp-1)len=(int)sizeof tmp-1;
    memcpy(tmp,s,(size_t)len);tmp[len]=0;return textWidth(tmp,size);
}
static void fieldFocusAt(int f,int mx){
    if(caretField!=f){caretField=f;selAnchor=selCaret=fieldLen(f);}
    int rx,ry,sz;fieldRect(f,&rx,&ry,&sz);
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int dx0=mx-rx,pos=0;
    for(int i=0;i<n;){int nx=u8NextPos(buf,i);if(textWidthU8(buf,nx,sz)>=dx0)break;i=nx;pos=i;}
    selCaret=selAnchor=pos;editDrag=f;caretEpoch=nowMs();
}
static int fieldCaretFromMouse(int f,int mx){
    int rx,ry,sz;fieldRect(f,&rx,&ry,&sz);
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int dx0=mx-rx,pos=0;
    for(int i=0;i<n;){int nx=u8NextPos(buf,i);if(textWidthU8(buf,nx,sz)>=dx0)break;i=nx;pos=i;}
    return pos;
}
static void drawFieldText(int f,int x,int y,int size,uint32_t color){
    char buf[1200];int n=fieldToU8(f,buf,sizeof buf);
    int hasSel=0,a=0,b=0;
    if(caretField==f){
        a=selAnchor;b=selCaret;if(a>b){int t=a;a=b;b=t;}
        if(a<0)a=0;if(b>n)b=n;if(a>n)a=n;
        if(b>a){
            int x0=x+textWidthU8(buf,a,size),x1=x+textWidthU8(buf,b,size);
            if(x0<clipX0)x0=clipX0;if(x1>clipX1)x1=clipX1;
            if(x1>x0)fillRect(x0,y,x1-x0,size+2,RGB(180,205,240));
            hasSel=1;
        }
    }
    drawText(x,y,size,color,buf);
    if(caretField==f&&!hasSel){
        long long ph=(nowMs()-caretEpoch)/530;
        if((ph&1)==0){
            int cx=x+textWidthU8(buf,selCaret,size);
            if(cx<clipX0)cx=clipX0;if(cx>clipX1-1)cx=clipX1-1;
            fillRect(cx,y-1,2,size+3,TEXT);
        }
    }
}
static void editKey(int f,KeySym ks,char *buf,int n,unsigned state){
    if(f<1||f>6)return;
    char cur[1200];int len=fieldToU8(f,cur,sizeof cur);
    int ctrl=(state&ControlMask)!=0,shift=(state&ShiftMask)!=0;
    if(selCaret>len)selCaret=len;if(selAnchor>len)selAnchor=len;
    if(ctrl){
        if(ks==XK_a||ks==0x41){selAnchor=0;selCaret=len;caretEpoch=nowMs();return;}
        if(ks==XK_c||ks==0x43){editCopy(f,0);return;}
        if(ks==XK_x||ks==0x58){editCopy(f,1);return;}
        if(ks==XK_v||ks==0x56){editInsert(f,clipText);return;}
        return;
    }
    if(ks==XK_BackSpace){
        if(selCaret!=selAnchor){editDeleteSelection(f);return;}
        if(selCaret<=0)return;
        int p=u8PrevPos(cur,selCaret);selAnchor=p;selCaret=selCaret;editDeleteSelection(f);return;
    }
    if(ks==XK_Delete||ks==0xffff){
        if(selCaret!=selAnchor){editDeleteSelection(f);return;}
        if(selCaret>=len)return;
        int nx=u8NextPos(cur,selCaret);selAnchor=selCaret;selCaret=nx;editDeleteSelection(f);return;
    }
    if(ks==XK_Left||ks==XK_Right||ks==XK_Home||ks==XK_End){
        int target=selCaret;
        if(ks==XK_Left){
            if(!shift&&selCaret!=selAnchor){target=selAnchor<selCaret?selAnchor:selCaret;selCaret=selAnchor=target;caretEpoch=nowMs();return;}
            target=u8PrevPos(cur,selCaret);
        } else if(ks==XK_Right){
            if(!shift&&selCaret!=selAnchor){target=selAnchor>selCaret?selAnchor:selCaret;selCaret=selAnchor=target;caretEpoch=nowMs();return;}
            target=u8NextPos(cur,selCaret);
        } else if(ks==XK_Home)target=0;
        else target=len;
        selCaret=target;if(!shift)selAnchor=target;caretEpoch=nowMs();return;
    }
    for(int i=0;i<n;i++){
        if((unsigned char)buf[i]<32)continue;
        char piece[8]={0};int l=1;
        unsigned char c=(unsigned char)buf[i];
        if(c>=0xF0)l=4;else if(c>=0xE0)l=3;else if(c>=0xC0)l=2;
        if(i+l>n)break;
        memcpy(piece,buf+i,(size_t)l);piece[l]=0;editInsert(f,piece);i+=l-1;
    }
}

static int limitValue(void){
    char b[16];u16_to_u8(limitText,b,sizeof b);int n=atoi(b);if(n<1)n=20;if(n>100)n=100;return n;
}
static void setLimit(int v){
    if(v<1)v=1;if(v>100)v=100;
    char b[16];snprintf(b,sizeof b,"%d",v);u8_to_u16(b,limitText,32);
}
static void refresh(void){
    int limit=limitValue();
    int used[6]={0};
    count=0;
    for(int i=0;i<songCount;i++){
        Song *s=&songs[i];
        if(s->source<0||s->source>5)continue;
        if(!cachedView){
            if(!sourceOn[s->source])continue;
            if(used[s->source]++>=limit)continue;
        }
        if(!matchesText(s,filterText))continue;
        if(formatSel){
            char fm[16];u16_to_u8(s->format,fm,sizeof fm);
            if(strcasecmp(fm,formatSel==1?"flac":"mp3")!=0)continue;
        }
        if(count<500)rows[count++]=i;
    }
    if(selectedRow>=count)selectedRow=count?count-1:-1;
    if(listScroll>count-1)listScroll=count>0?count-1:0; if(listScroll<0)listScroll=0;
    summary();
    char b[180];
    if(cachedView)snprintf(b,sizeof b,"已缓存：%d 首 · 双击播放",count);
    else if(online)snprintf(b,sizeof b,"在线搜索：%d 首",count);
    else snprintf(b,sizeof b,"%s",statusText);
    if(!cachedView&&online&&!busy&&searchDone==0)snprintf(statusText,sizeof statusText,"在线搜索：%d 首",count);
}

/* folder picker */
typedef struct { char name[300]; long long mtime; } PEntry;
static PEntry pent[512];
static int pcount,psel=-1,pscroll=0,pickerOpen=0,pAddrFocus=0,pickerTarget=0;
static char pdir[1024]="/";
static long long pLastClickMs=0;static int pLastClickRow=-1;
static int isDirPath(const char *p){struct stat st;return p&&*p&&stat(p,&st)==0&&S_ISDIR(st.st_mode);}
static void parentPath(const char *in,char *out,int cap){
    snprintf(out,cap,"%s",in);
    int n=(int)strlen(out);while(n>1&&out[n-1]=='/')out[--n]=0;
    if(strcmp(out,"/")==0)return;
    char *p=strrchr(out,'/');
    if(!p){snprintf(out,cap,"/");return;}
    if(p==out)out[1]=0;else *p=0;
}
static int pentryCmp(const void *a,const void *b){
    const PEntry *x=(const PEntry*)a,*y=(const PEntry*)b;return strcasecmp(x->name,y->name);
}
static void listPicker(void){
    pcount=0;snprintf(pent[pcount].name,sizeof pent[pcount].name,"..");pent[pcount].mtime=0;pcount++;
    DIR *d=opendir(pdir);
    if(d){
        struct dirent *e;
        while((e=readdir(d))&&pcount<512){
            if(e->d_name[0]=='.')continue;
            char full[1400];snprintf(full,sizeof full,"%s/%s",pdir,e->d_name);
            struct stat st;if(stat(full,&st)!=0||!S_ISDIR(st.st_mode))continue;
            snprintf(pent[pcount].name,sizeof pent[pcount].name,"%s",e->d_name);
            pent[pcount].mtime=(long long)st.st_mtime;pcount++;
        }
        closedir(d);
    }
    qsort(pent+1,(size_t)(pcount>1?pcount-1:0),sizeof(PEntry),pentryCmp);
    pscroll=0;psel=-1;
}
static void pickerNormalize(char *dir){
    if(!isDirPath(dir)){const char *home=getenv("HOME");snprintf(dir,1024,"%s",home?home:"/");}
    char real[1024];if(realpath(dir,real))snprintf(dir,1024,"%s",real);
    int n=(int)strlen(dir);while(n>1&&dir[n-1]=='/')dir[--n]=0;
    if(!dir[0])snprintf(dir,1024,"/");
}
static void pickerOpenDialog(void){
    WCHAR w[520];
    const char *key=pickerTarget==1?"cache":"output";
    if(cfgGetStr(key,w,520)&&w[0])u16_to_u8(w,pdir,sizeof pdir);else snprintf(pdir,sizeof pdir,"/");
    pickerNormalize(pdir);
    snprintf(paddr,sizeof paddr,"%s",pdir);
    listPicker();
    pickerOpen=1;pAddrFocus=0;focusField=0;
}
static void pickerGoto(const char *to){
    char tmp[1024];snprintf(tmp,sizeof tmp,"%s",to);
    if(!isDirPath(tmp)){setStatus("目录不存在");return;}
    char real[1024];if(realpath(tmp,real))snprintf(tmp,sizeof tmp,"%s",real);
    int n=(int)strlen(tmp);while(n>1&&tmp[n-1]=='/')tmp[--n]=0;
    snprintf(pdir,sizeof pdir,"%s",tmp);
    snprintf(paddr,sizeof paddr,"%s",pdir);
    listPicker();
}
static void pickerConfirm(void){
    char chosen[1200];
    if(psel==0){parentPath(pdir,chosen,sizeof chosen);}
    else if(psel>0&&psel<pcount){snprintf(chosen,sizeof chosen,"%s/%s",pdir,pent[psel].name);}
    else snprintf(chosen,sizeof chosen,"%s",pdir);
    if(!isDirPath(chosen)){setStatus("请选择有效目录");return;}
    WCHAR w[520];u8_to_u16(chosen,w,520);
    if(pickerTarget==1){
        cfgSetStr("cache",w);cfgSave();
        cfgGetStr("cache",cachePath,520);
        snprintf(setCacheU8,sizeof setCacheU8,"%s",chosen);
        pickerOpen=0;setStatus("缓存目录已更新");
        return;
    }
    cfgSetStr("output",w);cfgSave();
    cfgGetStr("output",outputPath,520);
    pickerOpen=0;setStatus("输出目录已更新");
}

/* playback */
static void stopAudio(void){
    audioStop();releaseMedia(500);opened=loading=playing=paused=FALSE;pos=0;
}
static void beginPlayIndex(int index);
static void playbackFailed(void){
    WCHAR err[256]={0};audioLastError(err,256);
    stopAudio();
    if(dropCachedSong(current)){
        songs[current].source=-1;refresh();
        current=count?rows[0]:-1;
        setStatus("缓存文件不可播放，已从列表移除");
    }else if(err[0])setStatusU16(err);
    else setStatus("播放失败");
}
static void beginPlayIndex(int index){
    if(index<0||index>=songCount)return;
    stopAudio();current=index;selectedRow=-1;
    lstrcpynW(nowMeta[0],songs[index].title,256);
    lstrcpynW(nowMeta[1],songs[index].artist,256);
    lstrcpynW(nowMeta[2],songs[index].album,256);
    nowSong=(Song){nowMeta[0],nowMeta[1],nowMeta[2],songs[index].format,songs[index].seconds,songs[index].source,songs[index].mb,FALSE};
    nowValid=1;
    if(!cachePath[0]){if(!cfgGetStr("cache",cachePath,520)||!cachePath[0])cfgGetStr("default_cache",cachePath,520);}
    beginMedia(index,500,cachePath,0);loading=TRUE;
    beginLyrics(index);
    setStatus("正在获取播放直链…");
}
static int playFrom=0; /* 0 = 搜索列表, 1 = 播放列表 */
static int historyCurrentIndex(void){
    if(!nowValid)return -1;
    int hn=historyCount();
    for(int i=0;i<hn;i++){
        int src=0,secs=0;WCHAR title[256],artist[256],album[256];
        if(!historyMeta(i,&src,title,artist,album,&secs))continue;
        if(src==nowSong.source&&u16_len(title)==u16_len(nowSong.title)&&memcmp(title,nowSong.title,(size_t)(u16_len(title)+1)*sizeof(WCHAR))==0
           &&u16_len(artist)==u16_len(nowSong.artist)&&memcmp(artist,nowSong.artist,(size_t)(u16_len(artist)+1)*sizeof(WCHAR))==0)return i;
    }
    return -1;
}
static void playHistoryAt(int idx);
static void stepPlay(int delta){
    if(playFrom==1){
        int hn=historyCount();
        if(!hn){setStatus("没有可切换的歌曲");return;}
        int cur=historyCurrentIndex();
        int next=cur<0?0:(cur+delta+hn)%hn;
        playHistoryAt(next);
        return;
    }
    if(!count){setStatus("没有可切换的歌曲");return;}
    int i=0;while(i<count&&rows[i]!=current)i++;
    int n=i==count?0:(i+delta+count)%count;
    beginPlayIndex(rows[n]);
}
static void tick(void){
    nowMs();
    if(busy){
        int errors=pollSearch();
        if(errors<0){int done=completedSources();if(done!=searchDone){searchDone=done;char b[100];snprintf(b,sizeof b,"正在搜索… 已完成 %d / %d 个音源",done,searchTotal);setStatus(b);}}
        else {
            busy=FALSE;searchDone=searchTotal;
            if(received||!errors){
                for(int i=0;i<songCount;i++)releaseMedia(i);
                online=TRUE;cachedView=FALSE;songCount=received;
                if(!nowValid){current=pos=0;playing=FALSE;}
                if(!received){songs[0]=(Song){L"暂无结果",L"",L"",L"",0,0,0,FALSE};}
                u16_clear(filterText);refresh();
            }
            if(errors){
                char b[1800];int n=snprintf(b,sizeof b,"%s",received?"在线搜索成功，部分音源失败：":"未取得新结果，失败音源：");
                for(int i=0;i<6;i++)if(errors&(1<<i)){
                    char nm[64];u16_to_u8(sourceNames[i],nm,sizeof nm);
                    if(n<(int)sizeof b-80){n+=snprintf(b+n,sizeof b-n,"%s ",nm);}
                }
                WCHAR eb[800];char eu[1200];
                if(searchErrors(eb,800)>0){u16_to_u8(eb,eu,sizeof eu);if(eu[0]&&n<(int)sizeof b-20){snprintf(b+n,sizeof b-n," · %s",eu);}}
                setStatus(b);
            }else {char b[100];snprintf(b,sizeof b,"在线搜索：%d 首",received);setStatus(b);}
        }
    }
    if(loading){
        WCHAR path[520]={0};
        int n=mediaStatus(500,path);
        if(n>=0&&n<100){char b[64];snprintf(b,sizeof b,"正在缓冲 %d%%",n);setStatus(b);}
        else if(n<0){loading=FALSE;if(n==-2)setStatus("播放直链获取失败");else {WCHAR err[256]={0};audioLastError(err,256);if(err[0])setStatusU16(err);else setStatus("获取播放直链失败");}playbackFailed();}
        else {
            loading=FALSE;lstrcpynW(currentPath,path,520);
            if(audioPlay(path,volume)){
                opened=TRUE;playing=TRUE;paused=FALSE;setStatus("正在播放");
                int ms=audioLengthMs();if(ms>0&&nowValid)nowSong.seconds=(ms+500)/1000;
            }else playbackFailed();
        }
    }
    if(opened){
        int ms=audioPositionMs();if(ms<0)ms=0;pos=ms/1000;
        if(playing&&audioEnded()){
            if(repeatMode){playing=audioRestart()!=0;paused=!playing;}
            else if(playFrom==1){
                int hn=historyCount();int cur=historyCurrentIndex();
                if(!hn){stopAudio();}
                else {
                    int next=cur<0?0:(cur+1)%hn;
                    if(next==cur)stopAudio();else playHistoryAt(next);
                }
            }
            else {
                int i=0;while(i<count&&rows[i]!=current)i++;
                int next=-1;if(count)next=rows[(i+1)%count];
                if(next>=0&&next!=current)beginPlayIndex(next);
                else {stopAudio();}
            }
        }
    }
}

/* download queue accessed from click handlers */
#define DL_SLOTS 16
static int dlSlots[DL_SLOTS];
static int dlSlotLyric[DL_SLOTS];
static int dlPending[500],dlPendingLyric[500],dlHead=0,dlTail=0,dlBusy=0;
static void recordDlHistory(int idx,const char *state,int progress){
    if(idx<0||idx>=songCount)return;
    char t[512],a[512],title[600];u16_to_u8(songs[idx].title,t,sizeof t);u16_to_u8(songs[idx].artist,a,sizeof a);
    snprintf(title,sizeof title,"%s - %s",t,a);
    WCHAR wt[300],ws[64];u8_to_u16(title,wt,300);u8_to_u16(state,ws,64);
    dlAddHistory(wt,ws,progress);
}
void linuxQueueDownload(int index){ if(dlTail<500){dlPending[dlTail]=index;dlPendingLyric[dlTail]=0;dlTail++;} dlBusy=1; }
void linuxQueueLyrics(int index){ if(dlTail<500){dlPending[dlTail]=index;dlPendingLyric[dlTail]=1;dlTail++;} dlBusy=1; }
static void pollDownloads(void){
    if(!dlBusy&&dlHead>=dlTail)return;
    int any=0;
    int active=0;
    for(int s=0;s<DL_SLOTS;s++)if(dlSlots[s]>=0)active++;
    int maxSlots=prefThreads;if(maxSlots<1)maxSlots=1;if(maxSlots>DL_SLOTS)maxSlots=DL_SLOTS;
    for(int s=0;s<DL_SLOTS;s++){
        if(dlSlots[s]<0&&dlHead<dlTail&&!dlPaused&&active<maxSlots){
            int idx=dlPending[dlHead];int lyr=dlPendingLyric[dlHead];dlHead++;
            dlSlots[s]=idx;dlSlotLyric[s]=lyr;active++;
            WCHAR folder[520];if(!cfgGetStr("output",folder,520)||!folder[0])cfgGetStr("default_output",folder,520);
            if(lyr)beginLyricsDownload(idx,s,folder,prefName);
            else beginMedia(idx,s,folder,prefName);
        }
        if(dlSlots[s]>=0){
            any=1;WCHAR info[520]={0};int p=mediaStatus(s,info);
            if(p<0&&p!=-2){
                char b[600];snprintf(b,sizeof b,"下载失败：%s",p==-1?"请检查网络或音源":"未知错误");
                if(info[0]){char u[520];u16_to_u8(info,u,sizeof u);snprintf(b,sizeof b,"下载失败：%s",u);if(!u[0])snprintf(b,sizeof b,"下载失败");}
                setStatus(b);recordDlHistory(dlSlots[s],"失败",0);releaseMedia(s);dlSlots[s]=-1;
            }else if(p>=100){
                char u[520];u16_to_u8(info,u,sizeof u);char b[600];snprintf(b,sizeof b,"已下载：%s",u);setStatus(b);recordDlHistory(dlSlots[s],dlSlotLyric[s]?"已保存（歌词）":"已保存",100);releaseMedia(s);dlSlots[s]=-1;
            }else if(p>=0){
                char b[100];snprintf(b,sizeof b,"正在下载 %d%%",p);setStatus(b);
            }
        }
    }
    if(any||dlHead<dlTail)dlBusy=1;else {dlBusy=0;setStatus("下载完成");}
}
void linuxClearDownloads(int all){
    for(int s=0;s<DL_SLOTS;s++){
        if(dlSlots[s]>=0){
            if(all)recordDlHistory(dlSlots[s],"已取消",0);
            releaseMedia(s);dlSlots[s]=-1;
        }
    }
    dlHead=dlTail=0;dlBusy=0;dlPaused=0;
    setStatus(all?"已清空下载队列":"已取消下载");
}
static void pauseActiveDownloads(void){
    for(int s=0;s<DL_SLOTS;s++){
        if(dlSlots[s]>=0){
            int idx=dlSlots[s];
            if(dlTail<500){dlPending[dlTail]=idx;dlPendingLyric[dlTail]=dlSlotLyric[s];dlTail++;}
            releaseMedia(s);dlSlots[s]=-1;
        }
    }
    dlPaused=1;
    setStatus("已暂停下载");
}

static void startSearchNow(void){
    if(busy)return;
    int len=u16_len(searchText),mask=0;
    for(int i=0;i<6;i++)if(sourceOn[i])mask|=1<<i;
    char lb[16];u16_to_u8(limitText,lb,sizeof lb);int limit=atoi(lb);if(limit<1||limit>100){setStatus("每源条数应为 1–100");return;}
    if(!len||!mask){setStatus("请输入关键词，至少选择一个音源");return;}
    busy=TRUE;received=0;searchTotal=0;searchDone=0;
    for(int i=0;i<6;i++)if(mask&(1<<i))searchTotal++;
    setStatus("正在搜索所选音源…");
    startSearch(searchText,len,mask,limit);
}
static void selectAll(BOOL on){for(int i=0;i<count;i++)songs[rows[i]].checked=on;summary();}
static void queueSelected(BOOL onlySelected){
    int queued=0;
    for(int i=0;i<count;i++){
        int idx=rows[i];if(onlySelected?i!=selectedRow:!songs[idx].checked)continue;
        songs[idx].checked=TRUE;linuxQueueDownload(idx);queued++;
    }
    if(!queued)setStatus("请先勾选或选中对应歌曲");
    else {char b[80];snprintf(b,sizeof b,"已加入下载：%d 首",queued);setStatus(b);pollDownloads();}
}

/* layout helpers */
static int lcols[9];static int lcolsW=0;
static int lcolsBase[9]={0,40,320,460,600,666,732,838,928};
static int dragCol=-1,dragStartX=0,dragColsSaved[9];
static void loadColumnPrefs(void){
    int c[9];for(int i=0;i<9;i++)c[i]=colGet(i);
    if(c[1]!=40||c[2]<100)return;
    for(int i=3;i<=8;i++)if(c[i]<=c[i-1]+40)return;
    if(c[8]>1400)return;
    for(int i=0;i<9;i++)lcolsBase[i]=c[i];
}
static void resetCols(void){
    int extra=dx>0?dx:0;
    for(int i=0;i<9;i++)lcols[i]=lcolsBase[i]+(i>=2?(i-1)*extra/7:0);
    lcolsW=1;
}
static void saveColumnPrefs(void){
    int extra=dx>0?dx:0;
    for(int i=0;i<9;i++){
        int base=i>=2?lcols[i]-(i-1)*extra/7:lcols[i];
        lcolsBase[i]=base;colSet(i,base);
    }
    cfgSave();
}
static int colX(int i){
    if(!lcolsW)resetCols();
    if(i<0||i>8)return 0;
    return lcols[i];
}
static int hitColDivider(int mx,int my){
    if(my<162||my>=192)return -1;
    for(int i=2;i<=8;i++){int bx=12+colX(i);if(mx>=bx-5&&mx<=bx+5)return i;}
    return -1;
}
static int hit(int mx,int my,int x,int y,int w,int h){return mx>=x&&my>=y&&mx<x+w&&my<y+h;}
static void buttonDraw(int x,int y,int w,int h,const char *label,uint32_t color,int radius){
    box(x,y,w,h,radius,color);
    drawTextC(x+w/2,y+(h-16)/2-1,16,RGB(255,255,255),label);
}
static void checkboxDraw(int x,int y,int checked,int enabled,const char *label,int labelColor){
    box(x,y,18,18,5,checked?RGB(230,239,250):RGB(255,255,255));
    frameRect(x,y,18,18,checked?RGB(128,165,220):(enabled?RGB(181,188,202):RGB(222,226,233)),1);
    if(checked){
        uint32_t c=enabled?RGB(45,120,214):RGB(160,174,195);
        for(int t=0;t<2;t++){
            int pts[3][2]={{x+4,y+9+t},{x+8,y+13+t},{x+14,y+5+t}};
            for(int k=0;k<2;k++){int x0=pts[k][0],y0=pts[k][1],x1=pts[k+1][0],y1=pts[k+1][1];int steps=12;for(int s=0;s<=steps;s++){int px=x0+(x1-x0)*s/steps,py=y0+(y1-y0)*s/steps;blend(px,py,c,1);}}
        }
    }
    if(label)drawText(x+25,y+1,16,enabled?TEXT:RGB(135,135,145),label);
}
static int formatTime(char *out,int cap,int sec){if(sec<0)sec=0;return snprintf(out,cap,"%d:%02d",sec/60,sec%60);}

static void downloadSongAtIndex(int idx){
    if(idx<0||idx>=songCount)return;
    hoverRow=-1;playlistHover=-1;
    songs[idx].checked=TRUE;linuxQueueDownload(idx);pollDownloads();
    setStatus("已加入下载");
}
static void deleteSongAtIndex(int idx){
    if(idx<0||idx>=songCount)return;
    BOOL wasCurrent=(idx==current);
    deleteCatalogSong(idx);
    songs[idx].source=-1;
    if(wasCurrent){stopAudio();current=-1;}
    hoverRow=-1;playlistHover=-1;
    refresh();
    setStatus("已删除歌曲");
}
static int activateHistorySong(int idx){
    int src=0,secs=0;WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return -1;
    int ci=historyActivate(idx);
    if(ci<0||ci>=500)return -1;
    lstrcpynW(meta[ci][0],title,256);lstrcpynW(meta[ci][1],artist,256);lstrcpynW(meta[ci][2],album,256);
    songs[ci]=(Song){meta[ci][0],meta[ci][1],meta[ci][2],L"mp3",secs,src,0,TRUE};
    if(ci>=songCount)songCount=ci+1;
    if(ci>=received)received=ci+1;
    return ci;
}
static void dlPlayHistoryDownload(int idx){
    int ci=activateHistorySong(idx);
    if(ci>=0)downloadSongAtIndex(ci);
}
static void deleteHistoryAt(int idx){
    int src=0,secs=0;WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return;
    int wasCurrent=nowValid&&nowSong.source==src&&
        u16_len(nowSong.title)==u16_len(title)&&memcmp(nowSong.title,title,(size_t)(u16_len(title)+1)*sizeof(WCHAR))==0&&
        u16_len(nowSong.artist)==u16_len(artist)&&memcmp(nowSong.artist,artist,(size_t)(u16_len(artist)+1)*sizeof(WCHAR))==0;
    deleteHistorySong(idx);
    playlistHover=-1;
    if(wasCurrent){stopAudio();current=-1;}
    setStatus("已删除歌曲");
}
static void drawMainTable(void){
    int listX=12,listY=194,listW=1035+dx,listH=346+dy;
    /* header */
    clipSet(listX,162,listW,30);
    box(listX,162,listW,30,0,RGB(225,228,234));
    const char *heads[]={"歌名","歌手","专辑","时长","格式","大小","来源"};
    for(int i=1;i<=8;i++){
        int x=listX+colX(i);
        box(x,162,1,30,0,RGB(213,216,224));
        if(i<=7){clipSet(x+8,162,listX+colX(i+1)-8-(x+8),30);drawText(x+8,168,16,TEXT,heads[i-1]);}
    }
    clipSet(listX,162,listW,30);
    for(int i=0;i<=count;i++);
    /* header select all checkbox */
    box(listX+13,170,14,14,3,RGB(255,255,255));frameRect(listX+13,170,14,14,RGB(173,181,196),1);
    if(count>0){
        int all=1;for(int i=0;i<count;i++)if(!songs[rows[i]].checked){all=0;break;}
        if(all){for(int t=0;t<2;t++){int x0=listX+16,y0=175+t,x1=listX+19,y1=178+t,x2=listX+24,y2=171+t;for(int s=0;s<=10;s++){blend(x0+(x1-x0)*s/10,y0+(y1-y0)*s/10,BLUE,1);blend(x1+(x2-x1)*s/10,y1+(y2-y1)*s/10,BLUE,1);}}}
    }
    clipAll();
    int rowH=26,vis=listH/rowH;
    if(vis<1)vis=1;
    if(listScroll>count-vis&&count>vis)listScroll=count-vis;if(listScroll<0)listScroll=0;
    clipSet(listX,listY,listW-10,listH);
    for(int j=0;j<vis;j++){
        int ri=listScroll+j;if(ri>=count)break;
        Song *s=&songs[rows[ri]];int y=listY+j*rowH;
        if(ri==selectedRow)fillRect(listX,y,listW-10,rowH,RGB(178,199,229));
        /* checkbox */
        int cx=listX+13,cy=y+6;
        box(cx,cy,14,14,4,s->checked?RGB(230,239,250):RGB(255,255,255));
        frameRect(cx,cy,14,14,s->checked?RGB(90,151,235):RGB(193,201,214),1);
        if(s->checked){for(int t=0;t<2;t++){int x0=cx+4,y0=cy+7+t,x1=cx+7,y1=cy+10+t,x2=cx+11,y2=cy+3+t;for(int k=0;k<=8;k++){blend(x0+(x1-x0)*k/8,y0+(y1-y0)*k/8,RGB(45,130,238),1);blend(x1+(x2-x1)*k/8,y1+(y2-y1)*k/8,RGB(45,130,238),1);}}}
        drawImageRegion(&iconsImg,listX+44,y+4,32,0,19,18,1,PAPER);
        char buf[512],t[512],a[512],al[512];
        u16_to_u8(s->title,t,sizeof t);u16_to_u8(s->artist,a,sizeof a);u16_to_u8(s->album,al,sizeof al);
        clipSet(listX+72,y,listX+colX(2)-8-(listX+72),rowH);drawText(listX+72,y+5,16,TEXT,t);
        clipSet(listX+colX(2)+8,y,listX+colX(3)-8-(listX+colX(2)+8),rowH);drawText(listX+colX(2)+8,y+5,16,TEXT,a);
        clipSet(listX+colX(3)+8,y,listX+colX(4)-8-(listX+colX(3)+8),rowH);drawText(listX+colX(3)+8,y+5,16,TEXT,al);
        if(s->seconds>0)formatTime(buf,sizeof buf,s->seconds);else snprintf(buf,sizeof buf,"–:–");
        clipSet(listX+colX(4)+8,y,listX+colX(5)-8-(listX+colX(4)+8),rowH);drawText(listX+colX(4)+8,y+5,16,TEXT,buf);
        u16_to_u8(s->format,buf,sizeof buf);
        clipSet(listX+colX(5)+8,y,listX+colX(6)-8-(listX+colX(5)+8),rowH);drawText(listX+colX(5)+8,y+5,16,TEXT,buf);
        if(s->mb>0)snprintf(buf,sizeof buf,"%.2f MB",s->mb);else snprintf(buf,sizeof buf,"—");
        clipSet(listX+colX(6)+8,y,listX+colX(7)-8-(listX+colX(6)+8),rowH);drawTextR(listX+colX(7)-8,y+5,16,TEXT,buf);
        u16_to_u8(sourceNames[s->source<0||s->source>5?0:s->source],buf,sizeof buf);
        clipSet(listX+colX(7)+8,y,listX+colX(8)-8-(listX+colX(7)+8),rowH);drawText(listX+colX(7)+8,y+5,16,TEXT,buf);
    }
    clipAll();
    if(count>vis){
        int bh=listH*vis/count;int by=listY+(count?listScroll*listH/count:0);
        box(listX+listW-8,listY,5,listH,2,RGB(230,232,238));
        box(listX+listW-8,by,5,bh,2,RGB(190,196,208));
    }
    fillRect(listX,listY+listH,listW,1,RGB(214,218,225));
}

static int showLyrics=0,showPlaylist=0,overlayInside=0,lyricPinned=0,lyricInside=0,playlistInside=0;
static void drawOverlayIconsLinux(int x,int y){
    uint32_t lc=showLyrics?RGB(32,33,44):RGB(160,163,172);
    uint32_t pc=showPlaylist?RGB(32,33,44):RGB(160,163,172);
    int lx=x+8,ly=y+12;
    fillRect(lx,ly,18,2,lc);fillRect(lx,ly+16,18,2,lc);fillRect(lx,ly,2,18,lc);fillRect(lx+16,ly,2,18,lc);
    fillRect(lx+4,ly+5,10,2,lc);fillRect(lx+4,ly+9,10,2,lc);fillRect(lx+4,ly+13,8,2,lc);
    int px=x+43,py=y+12;
    fillRect(px+5,py,13,2,pc);fillRect(px+5,py+8,13,2,pc);fillRect(px+5,py+16,13,2,pc);
    fillRect(px,py+5,1,6,pc);fillRect(px+1,py+4,1,8,pc);fillRect(px+2,py+3,1,10,pc);fillRect(px+3,py+2,1,12,pc);
}
static void drawPlayerArea(void){
    int py=590+dy;
    /* separator and search progress */
    int sepY=544+dy;
    box(12,sepY,1035+dx,6,3,RGB(214,218,225));
    if(searchTotal>0&&searchDone>0){int w=(1035+dx)*searchDone/searchTotal;if(w>0)box(12,sepY,w>6?w:6,6,3,GREEN);}
    /* status */
    drawText(12,555+dy,16,TEXT,statusText);
    drawText(884+dx,555+dy,16,MUTED,"双击播放 · 右键更多");
    /* disc */
    if(discImg.px){
        int frame=(playing?pos*1000+ (int)(nowMs()%1000):0); frame=(int)((nowMs()/66)%36);
        clipSet(11,py,46,46);drawImageRegion(&discImg,11,py,frame*46,0,46,46,1,PAPER);clipAll();
    }
    char t[512],a[512];
    Song *s=nowValid?&nowSong:NULL;
    u16_to_u8(s?s->title:L"未播放",t,sizeof t);u16_to_u8(s?s->artist:L"",a,sizeof a);
    clipSet(64,py-2,190,26);drawText(64,py-2,16,TEXT,t);clipAll();
    clipSet(64,py+22,190,26);drawText(64,py+22,16,TEXT,a);clipAll();
    /* time */
    char tb[64];int sec=s?s->seconds:0;formatTime(tb,sizeof tb,pos);char tb2[64];formatTime(tb2,sizeof tb2,sec);
    char tline[96];snprintf(tline,sizeof tline,"%s / %s",tb,tb2);
    int tx=273,ty=600+dy,tw=255+dx,th=30;
    /* track */
    box(tx+3,ty+11,tw-6,8,4,RGB(214,218,225));
    int kx=tx+7;
    if(sec>0){int f=pos*tw/sec;if(f<0)f=0;if(f>tw-14)f=tw-14;kx=tx+7+f;box(tx+3,ty+11,kx-tx-3+3,8,4,RGB(60,131,219));}
    box(kx-5,ty+6,10,18,9,RGB(255,255,255));
    box(kx-4,ty+7,8,16,8,RGB(57,132,228));
    drawText(536+dx,ty+6,15,TEXT,tline);
    /* transport sprites */
    int bx=640+dx,by=598+dy;
    clipSet(bx,by,39,32);drawImageRegion(&iconsImg,bx,by,54,0,39,32,1,PAPER);clipAll();
    if(playing)drawImageRegion(&pauseImg,bx+40,by,0,0,45,32,1,PAPER);
    else drawImageRegion(&playImg,bx+40,by,0,0,45,32,1,PAPER);
    clipSet(bx+87,by,40,32);drawImageRegion(&iconsImg,bx+87,by,138,0,40,32,1,PAPER);clipAll();
    /* mode */
    int mx=772+dx,my=597+dy;
    if(repeatMode){box(mx,my,40,28,6,RGB(66,67,79));drawTextC(mx+20,my+5,15,RGB(255,255,255),"单曲");}
    else {clipSet(mx,my,34,32);drawImageRegion(&iconsImg,mx,my,178,0,32,32,1,PAPER);clipAll();}
    /* volume */
    char vb[16];snprintf(vb,sizeof vb,"%d%%",volume);drawText(810+dx,my+6,15,TEXT,vb);
    int vx=847+dx;
    box(vx+3,my+11,62-6,8,4,RGB(214,218,225));
    int vk=vx+7+(62-14)*volume/100;box(vx+3,my+11,vk-vx-3+3,8,4,RGB(60,131,219));
    box(vk-7,my+7,15,16,8,RGB(194,199,212));
    /* rescan + overlay toggle */
    buttonDraw(923+dx,601+dy,48,32,"重扫",RGB(66,67,79),6);
    drawOverlayIconsLinux(976+dx,593+dy);
}

static void drawPlaybackFrame(void){
    fb=fbBase+32*WINW;W=WINW;H=WINH-32;dx=W-1056;dy=H-648;clipAll();
    drawPlayerArea();
}
/* lyric and playlist overlays */
static char lyricLines[200][256];static int lyricCount=0,lyricCur=-1,lyricStatus=0;
static int lyricFollow=1,lyricManual=-1;
static void syncLyrics(void){
    if(!showLyrics)return;
    int st=lyricsStatus();
    if(st==0){lyricStatus=0;return;}
    lyricStatus=st;
    if(st==1)return; /* loading */
    int n=lyricsCount();if(n<0)n=0;if(n>200)n=200;
    for(int i=0;i<n;i++){WCHAR w[256];lyricsLine(i,w,256);u16_to_u8(w,lyricLines[i],sizeof lyricLines[i]);}
    lyricCount=n;lyricCur=-1;
    for(int i=0;i<n;i++)if(lyricsTime(i)<=pos)lyricCur=i;
}
#define LYRIC_W 560
#define LYRIC_H 300
#define PLAYLIST_W 340
#define PLAYLIST_H 270
static void drawLyricsPanel(void){
    int pw=LYRIC_W,ph=LYRIC_H;
    int px=W-32-pw,py=H-65-ph;
    box(px+4,py+5,pw,ph,12,RGB(224,226,234));
    box(px,py,pw,ph,12,RGB(255,255,255));
    frameRect(px,py,pw,ph,RGB(220,224,232),1);
    drawText(px+18,py+12,16,TEXT,"歌词");line(px+14,py+38,px+pw-14,py+38,RGB(230,232,238),1);
    if(lyricStatus==0)drawTextC(px+pw/2,py+140,16,MUTED,"暂无歌词");
    else if(lyricStatus==1)drawTextC(px+pw/2,py+140,16,MUTED,"歌词加载中…");
    else if(lyricCount==0)drawTextC(px+pw/2,py+140,16,MUTED,"暂无歌词");
    else {
        int cur=(lyricFollow||lyricManual<0)?(lyricCur<0?0:lyricCur):lyricManual;
        if(cur>=lyricCount)cur=lyricCount-1;if(cur<0)cur=0;
        int center=py+150;
        for(int d=-5;d<=5;d++){
            int i=cur+d;if(i<0||i>=lyricCount)continue;
            int yy=center+d*26;clipSet(px+16,yy,pw-32,26);
            if(d==0)drawTextC(px+pw/2,yy,17,BLUE,lyricLines[i]);
            else drawTextC(px+pw/2,yy,15,MUTED,lyricLines[i]);
            clipAll();
        }
    }
    int pinX=px+pw-84,pinY=py+10,pinW=70,pinH=26;
    box(pinX,pinY,pinW,pinH,11,RGB(234,235,241));
    drawTextC(pinX+pinW/2,pinY+5,14,RGB(76,80,94),lyricPinned?"已固定":"固定");
    int backX=px+pw-138,backY=py+ph-38;
    box(backX,backY,124,26,11,RGB(234,235,241));
    drawTextC(backX+62,backY+5,14,RGB(76,80,94),"回到当前句");
}
static void playHistoryAt(int idx){
    int src=0,secs=0;WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return;
    int ci=historyActivate(idx);
    if(ci<0||ci>=500)return;
    lstrcpynW(meta[ci][0],title,256);lstrcpynW(meta[ci][1],artist,256);lstrcpynW(meta[ci][2],album,256);
    songs[ci]=(Song){meta[ci][0],meta[ci][1],meta[ci][2],L"mp3",secs,src,0,TRUE};
    if(ci>=songCount)songCount=ci+1;
    if(ci>=received)received=ci+1;
    playFrom=1;
    beginPlayIndex(ci);
}
static void drawPlaylistPanel(void){
    int pw=PLAYLIST_W,ph=PLAYLIST_H;
    int px=W-32-pw,py=H-65-ph;
    box(px+4,py+5,pw,ph,12,RGB(224,226,234));
    box(px,py,pw,ph,12,RGB(255,255,255));
    frameRect(px,py,pw,ph,RGB(220,224,232),1);
    drawText(px+18,py+12,16,TEXT,"播放列表");line(px+14,py+38,px+pw-14,py+38,RGB(230,232,238),1);
    int hn=historyCount(),vis=(ph-52)/24;if(vis<1)vis=1;
    int maxScroll=hn-vis;if(maxScroll<0)maxScroll=0;
    if(playlistScroll>maxScroll)playlistScroll=maxScroll;if(playlistScroll<0)playlistScroll=0;
    clipSet(px+8,py+44,pw-16,ph-52);
    for(int j=0;j<vis;j++){
        int i=playlistScroll+j;if(i>=hn)break;
        int src=0,secs=0;WCHAR title[256],artist[256],album[256];
        if(!historyMeta(i,&src,title,artist,album,&secs))continue;
        int y=py+46+j*24;
        int cur=nowValid&&nowSong.source==src&&u16_len(nowSong.title)==u16_len(title)&&memcmp(nowSong.title,title,(size_t)(u16_len(title)+1)*sizeof(WCHAR))==0&&u16_len(nowSong.artist)==u16_len(artist)&&memcmp(nowSong.artist,artist,(size_t)(u16_len(artist)+1)*sizeof(WCHAR))==0;
        if(cur)box(px+8,y,pw-16,24,5,RGB(230,239,250));
        drawImageRegion(&iconsImg,px+16,y+3,32,0,19,18,1,PAPER);
        char t[512],a[512],b[1100];u16_to_u8(title,t,sizeof t);u16_to_u8(artist,a,sizeof a);
        snprintf(b,sizeof b,"%s - %s",t,a);
        int hover=(playlistHover==i);
        int showDl=(hover&&!historyDownloaded(i));
        clipSet(px+40,y,pw-(hover?114:60),24);drawText(px+40,y+3,15,cur?BLUE:TEXT,b);clipAll();
        if(hover){
            int by=y+3;
            if(showDl){
                int bx=px+pw-66;
                box(bx,by,20,18,9,RGB(66,67,79));
                fillRect(bx+9,by+4,2,6,RGB(255,255,255));fillRect(bx+6,by+10,8,2,RGB(255,255,255));
            }
            int dxp=px+pw-42;
            box(dxp,by,20,18,9,RGB(190,54,54));
            fillRect(dxp+5,by+8,2,2,RGB(255,255,255));fillRect(dxp+13,by+8,2,2,RGB(255,255,255));
            fillRect(dxp+6,by+9,2,2,RGB(255,255,255));fillRect(dxp+12,by+9,2,2,RGB(255,255,255));
            fillRect(dxp+8,by+11,4,2,RGB(255,255,255));
            fillRect(dxp+9,by+13,2,2,RGB(255,255,255));
        }
    }
    clipAll();
    if(hn>vis){
        int barX=px+pw-15,barTop=py+44,barH=ph-52;
        box(barX,barTop,4,barH,2,RGB(231,233,239));
        int thumbH=barH*vis/hn;if(thumbH<24)thumbH=24;if(thumbH>barH)thumbH=barH;
        int thumbY=barTop+(barH-thumbH)*playlistScroll/(maxScroll?maxScroll:1);
        box(barX-1,thumbY,6,thumbH,3,RGB(155,172,201));
    }
}
static void drawFormatPopup(void){
    int x=564+dx,y=44,w=105,rh=28;
    box(x+3,y+4,w,rh*3,8,RGB(200,204,214));
    box(x,y,w,rh*3,8,RGB(255,255,255));
    frameRect(x,y,w,rh*3,RGB(214,218,225),1);
    for(int i=0;i<3;i++){
        int ry=y+i*rh;
        if(i==formatSel)box(x+3,ry+2,w-6,rh-4,5,RGB(230,239,250));
        drawText(x+12,ry+6,15,TEXT,formatNames[i]);
    }
}
static void drawTopControls(void){
    clipAll();
    drawImageRegion(&iconsImg,10,12,0,0,32,34,1,PAPER);
    int sx=46,sy=10,sw=374+dx,sh=32;
    box(sx,sy,sw,sh,8,RGB(255,255,255));if(focusField==1)frameRect(sx,sy,sw,sh,BLUE,1);
    clipSet(sx+8,sy,sw-16,sh);
    if(focusField==1||fieldLen(1)>0)drawFieldText(1,sx+8,sy+7,16,TEXT);
    else drawText(sx+8,sy+7,16,MUTED,"输入歌名或歌手…");
    clipAll();
    buttonDraw(427+dx,10,90,32,"搜索",busy?RGB(120,150,195):BLUE,8);
    drawText(525+dx,16,16,TEXT,"格式");
    int cx=564+dx,cy=10,cw=105,ch=32;
    box(cx,cy,cw,ch,7,RGB(255,255,255));frameRect(cx,cy,cw,ch,comboOpen?BLUE:RGB(214,218,225),1);
    drawText(cx+10,cy+7,16,TEXT,formatNames[formatSel]);
    for(int k=0;k<3;k++)fillRect(cx+cw-22+k,cy+13+k,7-k*2,2,MUTED);
    checkboxDraw(674+dx,15,0,0,"显示未找到直链",0);
    buttonDraw(824+dx,10,76,32,"重试隐藏",RGB(66,67,79),8);
    drawText(904+dx,16,16,TEXT,"每源条数");
    char lim[16];u16_to_u8(limitText,lim,sizeof lim);
    int lx=974+dx,ly=10,lw=70,lh=32;
    box(lx,ly,lw,lh,7,RGB(255,255,255));frameRect(lx,ly,lw,lh,focusField==3?BLUE:RGB(214,218,225),1);
    clipSet(lx+8,ly,lw-26,lh);if(focusField==3||fieldLen(3)>0)drawFieldText(3,lx+8,ly+7,16,TEXT);else drawText(lx+8,ly+7,16,TEXT,lim);clipAll();
    fillRect(lx+lw-19,ly+6,1,lh-12,RGB(214,218,225));
    for(int k=0;k<3;k++)fillRect(lx+lw-14+k,ly+11+k,5-k*2,2,MUTED);
    for(int k=0;k<3;k++)fillRect(lx+lw-14+k,ly+21-k,5-k*2,2,MUTED);
    /* row 2 */
    drawText(10,56,16,TEXT,"音源：");
    int xs[]={58,128,211,281,379,449};
    for(int i=0;i<6;i++){
        const char *names[]={"酷我","网易云","酷狗","QQ音乐","咪咕","音乐库"};
        checkboxDraw(xs[i],55,sourceOn[i],i!=4,names[i],TEXT);
        if(i==4){frameRect(xs[i],55,18,18,RGB(222,226,233),1);}
    }
    drawText(685,56,16,TEXT,"输出目录：");
    char op[1024];u16_to_u8(outputPath,op,sizeof op);
    clipSet(779,52,1175-779,28);drawText(779,56,15,TEXT,op[0]?op:"(默认)");clipAll();
    buttonDraw(958+dx,48,88,32,"选择目录",BLUE,8);
    /* row 3 */
    buttonDraw(10,88,140,32,"下载勾选",BLUE,8);
    buttonDraw(158,88,120,32,"下载选中行",BLUE,8);
    checkboxDraw(284,95,prefLyric,1,"同时下载歌词",TEXT);
    buttonDraw(418,88,70,32,"全选",RGB(66,67,79),8);
    buttonDraw(496,88,70,32,"全不选",RGB(66,67,79),8);
    drawText(586,95,15,TEXT,gSummary);
    /* row 4 filter */
    drawText(10,132,16,TEXT,"筛选");
    int fx=47,fy=124,fw=919+dx,fh=31;
    box(fx,fy,fw,fh,7,RGB(255,255,255));frameRect(fx,fy,fw,fh,focusField==2?BLUE:RGB(214,218,225),1);
    clipSet(fx+8,fy,fw-16,fh);
    if(focusField==2||fieldLen(2)>0)drawFieldText(2,fx+8,fy+7,16,TEXT);
    else drawText(fx+8,fy+7,16,MUTED,"筛选歌名 / 歌手 / 专辑…");clipAll();
    buttonDraw(975+dx,124,71,32,"清除筛选",RGB(66,67,79),8);
}

static void drawPicker(void){
    int x=(W-720)/2,y=(H-540)/2,w=720,h=540;
    for(int i=3;i>=1;i--)boxAA(x-i,y-i+2,w+i*2,h+i*2,13,RGB(196,200,212));
    box(x,y,w,h,12,RGB(255,255,255));
    frameRect(x,y,w,h,RGB(205,210,220),1);
    /* title bar */
    drawText(x+18,y+10,17,TEXT,"选择文件夹");
    int cx=x+w-36,cy=y+10;
    box(cx,cy,22,22,6,RGB(246,247,250));
    drawTextC(cx+11,cy+3,16,RGB(90,94,105),"×");
    line(x,y+42,x+w,y+42,RGB(230,232,238),1);
    /* address bar */
    box(x+16,y+52,w-32,36,7,RGB(250,251,253));frameRect(x+16,y+52,w-32,36,focusField==4?BLUE:RGB(205,211,222),1);
    clipSet(x+26,y+61,w-52,26);drawFieldText(4,x+26,y+61,15,TEXT);clipAll();
    /* column header */
    fillRect(x+16,y+102,w-32,28,RGB(246,247,250));
    drawText(x+50,y+108,14,MUTED,"名称");
    drawText(x+500,y+108,14,MUTED,"修改日期");
    /* list */
    int listY=y+130,rowH=32,vis=(y+h-58-listY)/rowH;
    if(vis<1)vis=1;
    if(pscroll>pcount-vis&&pcount>vis)pscroll=pcount-vis;if(pscroll<0)pscroll=0;
    clipSet(x+16,listY,w-32,vis*rowH);
    for(int j=0;j<vis;j++){
        int idx=pscroll+j;if(idx>=pcount)break;
        int ry=listY+j*rowH;
        if(idx==psel)fillRect(x+16,ry,w-32,rowH,RGB(219,232,252));
        /* folder icon */
        int ix=x+28,iy=ry+9;
        fillRect(ix,iy+3,18,11,RGB(242,183,64));
        fillRect(ix,iy,8,4,RGB(242,183,64));
        fillRect(ix+2,iy+5,14,1,RGB(255,213,125));
        clipSet(x+52,ry,w-52-190,rowH);
        if(strcmp(pent[idx].name,"..")==0)drawText(x+52,ry+7,15,TEXT,"..  (返回上级)");
        else drawText(x+52,ry+7,15,TEXT,pent[idx].name);
        if(pent[idx].mtime>0){
            struct tm *tm=localtime((time_t*)&pent[idx].mtime);char tb[40]="";
            if(tm)strftime(tb,sizeof tb,"%Y-%m-%d %H:%M",tm);
            drawText(x+500,ry+8,14,MUTED,tb);
        }
    }
    clipAll();
    if(pcount>vis){
        int bh=vis*rowH*vis/pcount;if(bh<24)bh=24;int by=listY+(pscroll*(vis*rowH-bh))/(pcount-vis?pcount-vis:1);
        box(x+w-24,listY,6,vis*rowH,3,RGB(235,237,242));
        box(x+w-24,by,6,bh,3,RGB(190,196,208));
    }
    line(x+16,y+h-58,x+w-16,y+h-58,RGB(230,232,238),1);
    /* buttons */
    int by=y+h-48;
    int cw=82,ch=34;
    int cancelX=x+w-16-cw,confirmX=cancelX-10-cw;
    box(cancelX,by,cw,ch,7,RGB(255,255,255));frameRect(cancelX,by,cw,ch,RGB(200,206,218),1);drawTextC(cancelX+cw/2,by+8,15,TEXT,"取消");
    buttonDraw(confirmX,by,cw,ch,"确认",BLUE,7);
}

static void markHover(int x,int y){ (void)x;(void)y; }

static void ring(int cx,int cy,int r,uint32_t c){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
        float d=sqrtf((float)(i*i+j*j));
        if(fabsf(d-r)<0.8f)blend(cx+i,cy+j,c,1);
    }
}
static void drawTitleBar(void){
    fillRect(0,0,WINW,32,RGB(232,233,239));
    fillRect(0,31,WINW,1,RGB(213,215,223));
    drawImageRegion(&iconsImg,9,7,0,0,18,19,1,PAPER);
    drawText(34,8,15,TEXT,"GoMusic");
    int tx=WINW-240,cy=16;
    /* about */
    ring(tx+20,cy,7,RGB(55,58,68));fillRect(tx+19,cy-2,2,2,RGB(55,58,68));fillRect(tx+19,cy+1,2,5,RGB(55,58,68));
    /* settings */
    ring(tx+60,cy,6,RGB(55,58,68));fillRect(tx+59,cy-9,2,4,RGB(55,58,68));fillRect(tx+59,cy+5,2,4,RGB(55,58,68));
    fillRect(tx+53,cy-1,4,2,RGB(55,58,68));fillRect(tx+63,cy-1,4,2,RGB(55,58,68));fillRect(tx+59,cy-1,2,2,RGB(55,58,68));
    /* download */
    fillRect(tx+99,cy-8,2,11,RGB(55,58,68));fillRect(tx+97,cy-2,6,2,RGB(55,58,68));fillRect(tx+96,cy-3,2,2,RGB(55,58,68));fillRect(tx+102,cy-3,2,2,RGB(55,58,68));
    fillRect(tx+91,cy+5,18,2,RGB(55,58,68));fillRect(tx+91,cy+2,2,5,RGB(55,58,68));fillRect(tx+107,cy+2,2,5,RGB(55,58,68));
    /* min */
    fillRect(tx+133,cy,14,2,RGB(55,58,68));
    /* max */
    fillRect(tx+173,cy-6,14,2,RGB(55,58,68));fillRect(tx+173,cy+5,14,2,RGB(55,58,68));
    fillRect(tx+173,cy-6,2,13,RGB(55,58,68));fillRect(tx+185,cy-6,2,13,RGB(55,58,68));
    /* close */
    if(titleHoverSlot==5)fillRect(WINW-40,0,40,32,RGB(196,43,28));
    uint32_t xc=titleHoverSlot==5?RGB(255,255,255):RGB(55,58,68);
    for(int k=0;k<2;k++){
        for(int s=0;s<14;s++){
            blend(WINW-26+s,cy-6+s+k,xc,1);blend(WINW-13-s,cy-6+s+k,xc,1);
            blend(WINW-26+s,cy+7-s+k,xc,1);blend(WINW-13-s,cy+7-s+k,xc,1);
        }
    }
}
static void closeDialogButton(int x,int y,int w,int h,uint32_t c){
    box(x,y,w,h,8,c);drawTextC(x+w/2,y+(h-16)/2-1,15,RGB(255,255,255),"关闭");
}
static void pillButton(int x,int y,int w,int h,const char *label,uint32_t c){
    box(x,y,w,h,8,c);drawTextC(x+w/2,y+(h-16)/2-1,14,RGB(255,255,255),label);
}
static void drawDialog(void){
    for(int j=clipY0;j<clipY1;j++)for(int i=clipX0;i<clipX1;i++){
        uint32_t d=fb[j*W+i];int r=(d>>16)&255,g=(d>>8)&255,b=d&255;
        fb[j*W+i]=RGB(r*55/100,g*55/100,b*55/100);
    }
    int w=dialogKind==1?562:dialogKind==2?590:860;
    int h=dialogKind==1?442:dialogKind==2?464:528;
    int x=(W-w)/2,y=(H-h)/2;
    box(x,y,w,h,12,RGB(255,255,255));frameRect(x,y,w,h,RGB(205,210,220),1);
    const char *title=dialogKind==1?"关于 GoMusic":dialogKind==2?"设置":"下载";
    drawText(x+18,y+10,17,TEXT,title);
    int cx=x+w-36,cy=y+10;
    box(cx,cy,22,22,6,RGB(246,247,250));drawTextC(cx+11,cy+3,16,RGB(90,94,105),"×");
    line(x,y+42,x+w,y+42,RGB(230,232,238),1);
    if(dialogKind==1){
        drawImageRegion(&iconsImg,x+20,y+60,0,0,32,34,1,PAPER);
        drawText(x+64,y+62,18,TEXT,"GoMusic");
        drawText(x+64,y+90,14,MUTED,"Linux 桌面版  ·  Go + C / X11 软件渲染");
        line(x+22,y+130,x+w-22,y+130,RGB(230,232,238),1);
        drawText(x+24,y+146,16,TEXT,"在线音乐搜索");
        drawText(x+24,y+174,14,MUTED,"双击歌曲即可播放，支持酷我、网易云、酷狗、QQ音乐、音乐库。");
        drawText(x+24,y+200,14,MUTED,"播放过的歌曲会自动进入播放列表，并保存在缓存中。");
        drawText(x+24,y+226,14,MUTED,"下载、缓存、歌词与播放历史保存在程序同目录。");
        drawText(x+24,y+266,14,MUTED,"界面与图标源自 LenoMusic（Apache-2.0）。");
        int bx=x+w/2-40,by=y+h-56;
        box(bx,by,80,34,8,RGB(245,246,249));frameRect(bx,by,80,34,RGB(205,210,220),1);drawTextC(bx+40,by+9,15,TEXT,"关闭");
    } else if(dialogKind==2){
        drawText(x+24,y+62,15,TEXT,"并行下载线程数（多首歌同时下）");
        int ex=x+420,ey=y+54,ew=92,eh=30;
        box(ex,ey,ew,eh,7,RGB(250,251,253));frameRect(ex,ey,ew,eh,focusField==5?BLUE:RGB(205,211,222),1);
        clipSet(ex+8,ey,ew-12,eh);drawFieldText(5,ex+10,ey+7,15,TEXT);clipAll();
        checkboxDraw(x+24,y+96,setLyric,1,"默认同时保存歌词（.lrc）",TEXT);
        drawText(x+24,y+140,15,TEXT,"下载文件名");
        box(x+196,y+132,230,32,7,RGB(250,251,253));frameRect(x+196,y+132,230,32,RGB(205,211,222),1);
        drawText(x+206,y+139,15,TEXT,setName?"歌手 - 歌名":"歌名 - 歌手");
        for(int k=0;k<3;k++)fillRect(x+196+230-20+k,y+144+k,5-k*2,2,MUTED);
        drawText(x+24,y+184,15,TEXT,"界面字号（重启生效）");
        box(x+196,y+176,230,32,7,RGB(250,251,253));frameRect(x+196,y+176,230,32,RGB(205,211,222),1);
        drawText(x+206,y+183,15,TEXT,setScale==0?"小":setScale==1?"中":"大");
        for(int k=0;k<3;k++)fillRect(x+196+230-20+k,y+188+k,5-k*2,2,MUTED);
        drawText(x+24,y+228,14,MUTED,"试听缓存目录");
        box(x+24,y+248,360,32,7,RGB(250,251,253));frameRect(x+24,y+248,360,32,focusField==6?BLUE:RGB(205,211,222),1);
        clipSet(x+34,y+255,340,26);drawFieldText(6,x+34,y+255,14,TEXT);clipAll();
        pillButton(x+390,y+248,58,32,"选择…",BLUE);
        pillButton(x+454,y+248,48,32,"默认",RGB(66,67,79));
        pillButton(x+508,y+248,58,32,"打开",RGB(66,67,79));
        drawText(x+24,y+296,13,MUTED,"下载音频时按开关同时保存同名 .lrc 歌词。");
        int by=y+h-50;
        pillButton(x+90,by,86,34,"恢复默认",RGB(66,67,79));
        box(x+w-156,by,64,34,8,RGB(245,246,249));frameRect(x+w-156,by,64,34,RGB(205,210,220),1);drawTextC(x+w-124,by+9,15,TEXT,"取消");
        pillButton(x+w-84,by,64,34,"保存",BLUE);
    } else {
        int tx=x+20,ty=y+50;
        const char *tabs[]={"下载","历史","已下载"};
        for(int i=0;i<3;i++){
            int bw=i==0?64:72;
            box(tx,ty,bw,28,7,i==dlTab?BLUE:RGB(234,236,242));
            drawTextC(tx+bw/2,ty+6,14,i==dlTab?RGB(255,255,255):TEXT,tabs[i]);
            tx+=bw+8;
        }
        line(x+16,y+86,x+w-16,y+86,RGB(230,232,238),1);
        if(dlTab==0){
            int hx=x+16,hy=y+94,hw=w-32;
            fillRect(hx,hy,hw,28,RGB(246,247,250));
            int c1=hx+10,c2=hx+330,c3=hx+404,c4=hx+500,c5=hx+580;
            drawText(c1,hy+6,13,MUTED,"歌曲");drawText(c2,hy+6,13,MUTED,"格式");drawText(c3,hy+6,13,MUTED,"大小");drawText(c4,hy+6,13,MUTED,"进度");drawText(c5,hy+6,13,MUTED,"状态");
            int row=0,maxRows=(y+h-136-(hy+32))/26;
            clipSet(hx,hy+30,hw,maxRows*26);
            for(int s=0;s<DL_SLOTS;s++){
                if(dlSlots[s]<0)continue;
                int idx=dlSlots[s];if(idx<0||idx>=songCount)continue;
                Song *sg=&songs[idx];WCHAR inf[520]={0};int p=mediaStatus(s,inf);
                int ry=hy+32+row*26;
                char t[512],ar[512],tb[1100],fbuf[32],pb[32];
                u16_to_u8(sg->title,t,sizeof t);u16_to_u8(sg->artist,ar,sizeof ar);snprintf(tb,sizeof tb,"%s - %s",t,ar);
                u16_to_u8(sg->format,fbuf,sizeof fbuf);if(dlSlotLyric[s])snprintf(fbuf,sizeof fbuf,"lrc");
                snprintf(pb,sizeof pb,"%d%%",p<0?0:p);
                clipSet(c1,ry,c2-c1-8,26);drawText(c1,ry+5,14,TEXT,tb);clipAll();
                drawText(c2,ry+5,14,TEXT,fbuf);
                if(dlSlotLyric[s])drawText(c3,ry+5,14,TEXT,"—");
                else{char mb[32];snprintf(mb,sizeof mb,"%.2f MB",sg->mb);drawText(c3,ry+5,14,TEXT,mb);}
                drawText(c4,ry+5,14,TEXT,pb);drawText(c5,ry+5,14,p<0?RGB(190,54,54):TEXT,p<0?"失败":p>=100?"已保存":"下载中");
                row++;
            }
            for(int i=dlHead;i<dlTail&&row<maxRows;i++){
                int idx=dlPending[i];if(idx<0||idx>=songCount)continue;
                Song *sg=&songs[idx];int ry=hy+32+row*26;
                char t[512],ar[512],tb[1100];u16_to_u8(sg->title,t,sizeof t);u16_to_u8(sg->artist,ar,sizeof ar);snprintf(tb,sizeof tb,"%s - %s",t,ar);
                clipSet(c1,ry,c2-c1-8,26);drawText(c1,ry+5,14,TEXT,tb);clipAll();
                drawText(c2,ry+5,14,TEXT,dlPendingLyric[i]?"lrc":"—");
                if(dlPendingLyric[i])drawText(c3,ry+5,14,TEXT,"—");else{char mb[32];snprintf(mb,sizeof mb,"%.2f MB",sg->mb);drawText(c3,ry+5,14,TEXT,mb);}
                drawText(c4,ry+5,14,TEXT,"0%");drawText(c5,ry+5,14,MUTED,"等待中");
                row++;
            }
            clipAll();
            if(row==0)drawTextC(x+w/2,y+230,16,MUTED,"暂无下载任务");
            int total=row;
            char sum[120];snprintf(sum,sizeof sum,"共 %d 首  ·  %s",total,dlPaused?"已暂停":"自动下载");
            drawText(x+20,y+h-104,14,MUTED,sum);
            int barX=x+20,barY=y+h-82,barW=w-40;
            box(barX,barY,barW,8,4,RGB(224,228,236));box(barX,barY,barW/3,8,4,BLUE);
        } else if(dlTab==1){
            int hx=x+16,hy=y+94,hw=w-32;
            fillRect(hx,hy,hw,28,RGB(246,247,250));
            drawText(hx+10,hy+6,13,MUTED,"歌曲");drawText(hx+500,hy+6,13,MUTED,"进度");drawText(hx+580,hy+6,13,MUTED,"状态");
            int maxRows=(y+h-136-(hy+32))/26;if(maxRows<1)maxRows=1;
            int row=0;
            clipSet(hx,hy+30,hw,maxRows*26);
            int hn=dlHistoryCount();
            for(int i=hn-1;i>=0&&row<maxRows;i--,row++){
                WCHAR wt[300],ws[64];int pr=0;
                if(!dlHistoryAt(i,wt,ws,&pr))continue;
                char title[1200],state[200],pb[32];
                u16_to_u8(wt,title,sizeof title);u16_to_u8(ws,state,sizeof state);
                snprintf(pb,sizeof pb,"%d%%",pr);
                int ry=hy+32+row*26;
                clipSet(hx+10,ry,470,26);drawText(hx+10,ry+5,14,TEXT,title);clipAll();
                drawText(hx+500,ry+5,14,TEXT,pb);clipSet(hx+580,ry,hw-590,26);drawText(hx+580,ry+5,14,TEXT,state);clipAll();
            }
            clipAll();
            if(row==0)drawTextC(x+w/2,y+230,16,MUTED,"暂无历史记录");
        } else {
            char odir[1024];u16_to_u8(outputPath,odir,sizeof odir);
            char names[100][300];int nn=0;
            DIR *dd=opendir(odir);
            if(dd){
                struct dirent *de;
                while((de=readdir(dd))&&nn<100){
                    if(de->d_name[0]=='.')continue;
                    char full[1400];snprintf(full,sizeof full,"%s/%s",odir,de->d_name);
                    struct stat st;if(stat(full,&st)!=0||!S_ISREG(st.st_mode))continue;
                    const char *dot=strrchr(de->d_name,'.');if(!dot)continue;
                    if(strcasecmp(dot,".mp3")&&strcasecmp(dot,".flac")&&strcasecmp(dot,".ogg")&&strcasecmp(dot,".m4a")&&strcasecmp(dot,".wav"))continue;
                    snprintf(names[nn],sizeof names[nn],"%s",de->d_name);nn++;
                }
                closedir(dd);
            }
            if(nn==0)drawTextC(x+w/2,y+230,16,MUTED,"输出目录中暂无已下载歌曲");
            else{
                int maxRows=(y+h-136-(y+126))/26;if(maxRows<1)maxRows=1;
                clipSet(x+16,y+126,w-32,maxRows*26);
                for(int i=0;i<nn&&i<maxRows;i++){
                    int ry=y+126+i*26;
                    drawImageRegion(&iconsImg,x+22,ry+4,32,0,19,18,1,PAPER);
                    clipSet(x+48,ry,w-64,26);drawText(x+48,ry+5,14,TEXT,names[i]);clipAll();
                }
                clipAll();
            }
        }
        int by=y+h-50;
        pillButton(x+30,by,86,34,dlPaused?"继续":"开始下载",BLUE);
        pillButton(x+126,by,62,34,dlPaused?"继续":"暂停",RGB(66,67,79));
        pillButton(x+198,by,62,34,"取消",RGB(66,67,79));
        pillButton(x+270,by,62,34,"清空",RGB(66,67,79));
        pillButton(x+342,by,86,34,"打开目录",RGB(66,67,79));
        pillButton(x+w-94,by,64,34,"关闭",RGB(66,67,79));
    }
}
static void drawContextMenu(void);
static void drawAll(void){
    if(caretField!=focusField){caretField=focusField;selAnchor=selCaret=fieldLen(focusField);caretEpoch=nowMs();}
    W=WINW;H=WINH;fb=fbBase;gSurfY=0;
    clipAll();
    fillRect(0,0,WINW,WINH,PAPER);
    drawTitleBar();
    fb=fbBase+32*WINW;W=WINW;H=WINH-32;dx=W-1056;dy=H-648;gSurfY=32;
    clipAll();
    fillRect(0,0,W,H,PAPER);
    drawTopControls();
    if(comboOpen)drawFormatPopup();
    drawMainTable();
    if(showLyrics)drawLyricsPanel();
    if(showPlaylist)drawPlaylistPanel();
    drawPlayerArea();
    if(dialogKind)drawDialog();
    if(pickerOpen){
        for(int j=clipY0;j<clipY1;j++)for(int i=clipX0;i<clipX1;i++){
            uint32_t d=fb[j*W+i];int r=(d>>16)&255,g=(d>>8)&255,b=d&255;
            fb[j*W+i]=RGB(r*55/100,g*55/100,b*55/100);
        }
        drawPicker();
    }
    if(ctxOpen&&!pickerOpen&&!dialogKind)drawContextMenu();
}

/* actions */
static void updateOutputWide(void){
    if(!cfgGetStr("output",outputPath,520)||!outputPath[0])cfgGetStr("default_output",outputPath,520);
}
static void initState(void){
    u16_clear(searchText);u16_clear(filterText);
    const WCHAR *lim=L"20";int i=0;for(;lim[i];i++)limitText[i]=lim[i];limitText[i]=0;
    updateOutputWide();
    if(!cfgGetStr("cache",cachePath,520)||!cachePath[0])cfgGetStr("default_cache",cachePath,520);
    volume=80;repeatMode=FALSE;selectedRow=-1;current=-1;
    prefLyric=cfgGetInt("lyric");prefName=cfgGetInt("name");prefThreads=cfgGetInt("threads");
    if(prefThreads<1||prefThreads>16)prefThreads=4;
    int sc=cfgGetInt("scale");uiScale=sc==0?0.9f:sc==2?1.15f:1.0f;
    for(int i=0;i<DL_SLOTS;i++)dlSlots[i]=-1;
    dlHead=dlTail=0;dlBusy=0;dlPaused=0;
    received=0;songCount=0;online=FALSE;cachedView=FALSE;
    refresh();
    extern char gSummary[160];snprintf(gSummary,160,"已选 0 / %d 首 · 合计约 0 B",count);
}
static void clickMain(int mx,int my);
static void keyMain(XKeyEvent *k,char *buf,int n);
static void keyPicker(XKeyEvent *k,char *buf,int n);

static void clickPicker(int mx,int my){
    int x=(W-720)/2,y=(H-540)/2,w=720,h=540;
    if(hit(mx,my,x+w-38,y+8,26,26)){pickerOpen=0;return;}
    if(hit(mx,my,x+16,y+52,w-32,36)){focusField=4;fieldFocusAt(4,mx);return;}
    int listY=y+130,rowH=32,vis=(y+h-58-listY)/rowH;
    if(hit(mx,my,x+16,listY,w-32,vis*rowH)){
        int row=(my-listY)/rowH+pscroll;
        if(row>=0&&row<pcount){
            long long now=nowMs();
            int dbl=(now-pLastClickMs<420&&pLastClickRow==row);
            pLastClickMs=now;pLastClickRow=row;psel=row;
            if(dbl){
                if(row==0){char up[1024];parentPath(pdir,up,sizeof up);pickerGoto(up);}
                else {char to[1400];snprintf(to,sizeof to,"%s/%s",pdir,pent[row].name);pickerGoto(to);}
                pLastClickRow=-1;
            }
        }
        return;
    }
    int by=y+h-48,cw=82,ch=34,cancelX=x+w-16-cw,confirmX=cancelX-10-cw;
    if(hit(mx,my,confirmX,by,cw,ch)){pickerConfirm();return;}
    if(hit(mx,my,cancelX,by,cw,ch)){pickerOpen=0;return;}
}
static int startScrollDrag(int mx,int my){
    if(pickerOpen)return 0;
    int listX=12,listY=194,listW=1035+dx,listH=346+dy,vis=listH/26;
    if(count>vis&&mx>=listX+listW-12&&mx<listX+listW-2&&my>=listY&&my<listY+listH){
        int maxScroll=count-vis;if(maxScroll<0)maxScroll=0;
        int thumbH=listH*vis/count;if(thumbH<24)thumbH=24;if(thumbH>listH)thumbH=listH;
        int thumbY=listY+(listH-thumbH)*listScroll/(maxScroll?maxScroll:1);
        if(my>=thumbY&&my<=thumbY+thumbH)dragOffset=my-thumbY;else dragOffset=thumbH/2;
        dragKind=1;
        int range=listH-thumbH;if(range>0){int pos=my-listY-dragOffset;listScroll=pos*maxScroll/range;if(listScroll>maxScroll)listScroll=maxScroll;if(listScroll<0)listScroll=0;}
        return 1;
    }
    if(showPlaylist){
        int pw=PLAYLIST_W,ph=PLAYLIST_H,px=W-32-pw,py=H-65-ph,hn=historyCount(),pvis=(ph-52)/24;if(pvis<1)pvis=1;
        int maxScroll=hn-pvis;if(maxScroll<0)maxScroll=0;
        if(hn>pvis&&mx>=px+pw-22&&mx<px+pw-6&&my>=py+44&&my<py+ph-8){
            int barH=ph-52,thumbH=barH*pvis/hn;if(thumbH<24)thumbH=24;if(thumbH>barH)thumbH=barH;
            int thumbY=py+44+(barH-thumbH)*playlistScroll/(maxScroll?maxScroll:1);
            if(my>=thumbY&&my<=thumbY+thumbH)dragOffset=my-thumbY;else dragOffset=thumbH/2;
            dragKind=2;
            int range=barH-thumbH;if(range>0){int pos=my-(py+44)-dragOffset;playlistScroll=pos*maxScroll/range;if(playlistScroll>maxScroll)playlistScroll=maxScroll;if(playlistScroll<0)playlistScroll=0;}
            return 1;
        }
    }
    return 0;
}
static void dragScrollTo(int my){
    if(dragKind==1){
        int listY=194,listH=346+dy,vis=listH/26;if(count<=vis)return;
        int maxScroll=count-vis,thumbH=listH*vis/count;if(thumbH<24)thumbH=24;if(thumbH>listH)thumbH=listH;
        int range=listH-thumbH;if(range>0)listScroll=(my-listY-dragOffset)*maxScroll/range;
        if(listScroll>maxScroll)listScroll=maxScroll;if(listScroll<0)listScroll=0;
    } else if(dragKind==2){
        int ph=PLAYLIST_H,hn=historyCount(),pvis=(ph-52)/24;if(pvis<1)pvis=1;if(hn<=pvis)return;
        int py=H-65-ph;int maxScroll=hn-pvis,barH=ph-52,thumbH=barH*pvis/hn;if(thumbH<24)thumbH=24;if(thumbH>barH)thumbH=barH;
        int range=barH-thumbH;if(range>0)playlistScroll=(my-(py+44)-dragOffset)*maxScroll/range;
        if(playlistScroll>maxScroll)playlistScroll=maxScroll;if(playlistScroll<0)playlistScroll=0;
    }
}
static void clickMain(int mx,int my){
    int div=hitColDivider(mx,my);
    if(div>=0){dragCol=div;dragStartX=mx;memcpy(dragColsSaved,lcols,sizeof lcols);return;}
    if(comboOpen){
        int x=564+dx,y=44,w=105,rh=28;
        if(hit(mx,my,x,y,w,rh*3)){
            int i=(my-y)/rh;if(i>=0&&i<3){formatSel=i;refresh();}
            comboOpen=0;return;
        }
        comboOpen=0;
    }
    if(showPlaylist){
        int pw=PLAYLIST_W,ph=PLAYLIST_H,px=W-32-pw,py=H-65-ph,vis=(ph-52)/24;if(vis<1)vis=1;
        if(hit(mx,my,px,py,pw,ph)){
            if(hit(mx,my,px+8,py+46,pw-16,ph-52)){
                int row=playlistScroll+(my-(py+46))/24;
                if(row>=0&&row<historyCount()&&row<playlistScroll+vis){
                    int bx=px+pw-42;
                    if(mx>=bx&&mx<bx+22)deleteHistoryAt(row);
                    else if(mx>=bx-24&&mx<bx-2&&!historyDownloaded(row))dlPlayHistoryDownload(row);
                    else playHistoryAt(row);
                }
            }
            return;
        }
    }
    if(showLyrics){
        int pw=LYRIC_W,ph=LYRIC_H,px=W-32-pw,py=H-65-ph;
        if(hit(mx,my,px,py,pw,ph)){
            int pinX=px+pw-84,pinY=py+10;
            if(hit(mx,my,pinX,pinY,70,26))lyricPinned=!lyricPinned;
            int backX=px+pw-138,backY=py+ph-38;
            if(hit(mx,my,backX,backY,124,26)){lyricFollow=1;lyricManual=-1;}
            return;
        }
    }
    /* bottom-right overlay toggle */
    if(hit(mx,my,976+dx,593+dy,35,42)){showLyrics=!showLyrics;overlayInside=0;lyricInside=0;if(showLyrics){beginLyrics(current);syncLyrics();}return;}
    if(hit(mx,my,976+dx+35,593+dy,35,42)){showPlaylist=!showPlaylist;overlayInside=0;playlistInside=0;return;}
    if(hit(mx,my,46,10,374+dx,32)){focusField=1;comboOpen=0;fieldFocusAt(1,mx);return;}
    if(hit(mx,my,427+dx,10,90,32)){startSearchNow();return;}
    if(hit(mx,my,564+dx,10,105,32)){comboOpen=!comboOpen;focusField=0;return;}
    if(hit(mx,my,824+dx,10,76,32)){return;}
    if(hit(mx,my,974+dx+48,10,22,16)){setLimit(limitValue()+1);return;}
    if(hit(mx,my,974+dx+48,26,22,16)){setLimit(limitValue()-1);return;}
    if(hit(mx,my,974+dx,10,70,32)){focusField=3;fieldFocusAt(3,mx);return;}
    int xs[]={58,128,211,281,379,449};
    if(my>=55&&my<73){for(int i=0;i<6;i++){if(i!=4&&mx>=xs[i]&&mx<xs[i]+85){sourceOn[i]=!sourceOn[i];refresh();return;}}}
    if(hit(mx,my,958+dx,48,88,32)){pickerOpenDialog();return;}
    if(hit(mx,my,10,88,140,32)){focusField=0;queueSelected(FALSE);return;}
    if(hit(mx,my,158,88,120,32)){focusField=0;queueSelected(TRUE);return;}
    if(hit(mx,my,284,95,18,18)||hit(mx,my,313,95,110,22)){prefLyric=!prefLyric;cfgSetInt("lyric",prefLyric);cfgSave();return;}
    if(hit(mx,my,418,88,70,32)){selectAll(TRUE);return;}
    if(hit(mx,my,496,88,70,32)){selectAll(FALSE);return;}
    if(hit(mx,my,47,124,919+dx,31)){focusField=2;fieldFocusAt(2,mx);return;}
    if(hit(mx,my,975+dx,124,71,32)){u16_clear(filterText);refresh();return;}
    if(hit(mx,my,12,162,52,30)){selectAll(TRUE);/* toggle all */int all=1;for(int i=0;i<count;i++)if(!songs[rows[i]].checked){all=0;break;}if(all&&count)selectAll(FALSE);else selectAll(TRUE);return;}
    int listX=12,listY=194,listW=1035+dx,listH=346+dy,rowH=26;
    if(hit(mx,my,listX,listY,listW-10,listH)){
        int row=(my-listY)/rowH+listScroll;if(row<0||row>=count)return;
        int y=listY+(my-listY)/rowH*rowH;
        long long now=nowMs();int dbl=(now-lastClickMs<420&&lastClickRow==row);
        lastClickMs=now;lastClickRow=row;
        if(mx<listX+32 && !dbl){songs[rows[row]].checked=!songs[rows[row]].checked;selectedRow=row;summary();return;}
        selectedRow=row;
        if(dbl){playFrom=0;beginPlayIndex(rows[row]);return;}
        return;
    }
    /* transport */
    int bx=640+dx,by=598+dy;
    if(hit(mx,my,bx,by,39,32)){stepPlay(-1);return;}
    if(hit(mx,my,bx+40,by,45,32)){
        if(loading)stopAudio();
        else if(opened){playing=audioToggle()!=0;paused=!playing;}
        else if(count){playFrom=0;beginPlayIndex(rows[0]);}
        return;
    }
    if(hit(mx,my,bx+87,by,40,32)){stepPlay(1);return;}
    if(hit(mx,my,772+dx,597+dy,40,30)){repeatMode=!repeatMode;return;}
    /* seek */
    int tx=273,ty=600+dy,tw=255+dx;
    if(hit(mx,my,tx,ty,tw,30)&&opened){
        int sec=0;if(current>=0&&current<songCount)sec=songs[current].seconds;if(sec>0){int ns=(mx-tx)*sec/tw;if(ns<0)ns=0;if(ns>sec)ns=sec;if(audioSeek(ns))pos=ns;}
        return;
    }
    /* volume */
    int vx=847+dx;
    if(hit(mx,my,vx,597+dy,62,30)){
        int nv=(mx-(vx+7))*100/(62-14);if(nv<0)nv=0;if(nv>100)nv=100;volume=nv;audioSetVolume(volume);return;
    }
    if(hit(mx,my,923+dx,601+dy,48,32)){refresh();return;}
    focusField=0;
}
static void openDialog(int kind){
    dialogKind=kind;focusField=0;comboOpen=0;ctxOpen=0;
    if(kind==2){
        setThreads=cfgGetInt("threads");if(setThreads<1||setThreads>16)setThreads=4;
        setLyric=cfgGetInt("lyric");
        setName=cfgGetInt("name");if(setName<0||setName>1)setName=0;
        setScale=cfgGetInt("scale");if(setScale<0||setScale>2)setScale=1;
        snprintf(setThreadsU8,sizeof setThreadsU8,"%d",setThreads);
        WCHAR w[520];if(!cfgGetStr("cache",w,520)||!w[0])cfgGetStr("default_cache",w,520);
        u16_to_u8(w,setCacheU8,sizeof setCacheU8);
    } else if(kind==3){
        dlTab=0;
    }
}
static void defaultSettingsDialog(void){
    setThreads=4;setLyric=1;setName=0;setScale=1;
    snprintf(setThreadsU8,sizeof setThreadsU8,"4");
    WCHAR w[520];if(cfgGetStr("default_cache",w,520))u16_to_u8(w,setCacheU8,sizeof setCacheU8);
}
static void saveSettingsDialog(void){
    int threads=atoi(setThreadsU8);
    if(threads<1||threads>16){setStatus("线程数需为 1–16");return;}
    if(!setCacheU8[0]){setStatus("缓存目录不能为空");return;}
    cfgSetInt("threads",threads);prefThreads=threads;
    cfgSetInt("lyric",setLyric);prefLyric=setLyric;
    cfgSetInt("name",setName);prefName=setName;
    cfgSetInt("scale",setScale);
    WCHAR w[520];u8_to_u16(setCacheU8,w,520);cfgSetStr("cache",w);
    if(!cfgSave()){setStatus("无法写入配置文件");return;}
    cfgGetStr("cache",cachePath,520);
    dialogKind=0;focusField=0;setStatus("设置已保存");
}
static void openExternalPath(const char *p){
    if(!p||!*p)return;
    pid_t pid=fork();
    if(pid==0){execlp("xdg-open","xdg-open",p,(char*)0);_exit(1);}
}
static void cancelDownloadsAll(void){
    extern void linuxClearDownloads(int);
    linuxClearDownloads(1);
}
static void clickDialog(int mx,int my){
    int w=dialogKind==1?562:dialogKind==2?590:860;
    int h=dialogKind==1?442:dialogKind==2?464:528;
    int x=(W-w)/2,y=(H-h)/2;
    if(!hit(mx,my,x,y,w,h)||hit(mx,my,x+w-38,y+8,26,26)){dialogKind=0;focusField=0;return;}
    if(dialogKind==1){
        if(hit(mx,my,x+w/2-40,y+h-56,80,34)){dialogKind=0;focusField=0;}
        return;
    }
    if(dialogKind==2){
        if(hit(mx,my,x+420,y+54,92,30)){focusField=5;fieldFocusAt(5,mx);return;}
        if(hit(mx,my,x+24,y+96,320,24)){setLyric=!setLyric;return;}
        if(hit(mx,my,x+196,y+132,230,32)){setName=(setName+1)%2;focusField=0;return;}
        if(hit(mx,my,x+196,y+176,230,32)){setScale=(setScale+1)%3;focusField=0;return;}
        if(hit(mx,my,x+24,y+248,360,32)){focusField=6;fieldFocusAt(6,mx);return;}
        if(hit(mx,my,x+390,y+248,58,32)){focusField=0;pickerTarget=1;pickerOpenDialog();return;}
        if(hit(mx,my,x+454,y+248,48,32)){WCHAR ww[520];if(cfgGetStr("default_cache",ww,520))u16_to_u8(ww,setCacheU8,sizeof setCacheU8);return;}
        if(hit(mx,my,x+508,y+248,58,32)){openExternalPath(setCacheU8);return;}
        int by=y+h-50;
        if(hit(mx,my,x+90,by,86,34)){defaultSettingsDialog();return;}
        if(hit(mx,my,x+w-156,by,64,34)){dialogKind=0;focusField=0;return;}
        if(hit(mx,my,x+w-84,by,64,34)){saveSettingsDialog();return;}
        focusField=0;return;
    }
    if(dialogKind==3){
        int tx=x+20,ty=y+50;
        if(hit(mx,my,tx,ty,64,28)){dlTab=0;return;}
        if(hit(mx,my,tx+72,ty,72,28)){dlTab=1;return;}
        if(hit(mx,my,tx+152,ty,72,28)){dlTab=2;return;}
        int by=y+h-50;
        if(hit(mx,my,x+30,by,86,34)){dlPaused=0;pollDownloads();return;}
        if(hit(mx,my,x+126,by,62,34)){pauseActiveDownloads();return;}
        if(hit(mx,my,x+198,by,62,34)){extern void linuxClearDownloads(int);linuxClearDownloads(0);return;}
        if(hit(mx,my,x+270,by,62,34)){extern void linuxClearDownloads(int);linuxClearDownloads(1);return;}
        if(hit(mx,my,x+342,by,86,34)){char ob[520];u16_to_u8(outputPath,ob,sizeof ob);openExternalPath(ob);return;}
        if(hit(mx,my,x+w-94,by,64,34)){dialogKind=0;return;}
    }
}
static int ctxCheckedCount(void){
    int n=0;for(int i=0;i<count;i++)if(songs[rows[i]].checked)n++;
    return n;
}
static void openContext(int kind,int idx,int x,int y){
    ctxOpen=1;ctxKind=kind;ctxIdx=idx;ctxHover=-1;ctxX=x;ctxY=y;
    int h=ctxItemCount()*28;
    if(ctxX>W-234)ctxX=W-234;if(ctxY+h>H-6)ctxY=H-6-h;
    if(ctxX<2)ctxX=2;if(ctxY<2)ctxY=2;
}
static void setClipboard(const char *s){
    snprintf(clipText,sizeof clipText,"%s",s?s:"");
    pXSetSelectionOwner(gDpy,gClipboard,gWin,0);
    pXSync(gDpy,False);
}
static void copySongTitle(int songIdx){
    if(songIdx<0||songIdx>=songCount)return;
    char t[512],a[512],b[1100];u16_to_u8(songs[songIdx].title,t,sizeof t);u16_to_u8(songs[songIdx].artist,a,sizeof a);
    snprintf(b,sizeof b,"%s - %s",t,a);setClipboard(b);setStatus("已复制歌名和歌手");
}
static void copyHistoryTitle(int idx){
    int src=0,secs=0;WCHAR title[256],artist[256],album[256];
    if(!historyMeta(idx,&src,title,artist,album,&secs))return;
    char t[512],a[512],b[1100];u16_to_u8(title,t,sizeof t);u16_to_u8(artist,a,sizeof a);
    snprintf(b,sizeof b,"%s - %s",t,a);setClipboard(b);setStatus("已复制歌名和歌手");
}
static void ctxItemLabel(int i,char *out,int cap){
    if(ctxKind==1){
        static const char *items[]={"播放","下载这一首","只下这一首歌词","复制「歌名 - 歌手」","","","全选","全不选","删除本地文件…","打开下载目录"};
        if(i==4)snprintf(out,cap,"下载勾选的 %d 首",ctxCheckedCount());
        else if(i==5)snprintf(out,cap,"只下勾选的 %d 首歌词",ctxCheckedCount());
        else snprintf(out,cap,"%s",items[i]);
    }else{
        static const char *items[]={"播放","下载这一首","只下这一首歌词","复制「歌名 - 歌手」","删除本地文件…"};
        snprintf(out,cap,"%s",items[i]);
    }
}
static void drawContextMenu(void){
    int n=ctxItemCount(),w=230,ih=28,h=n*ih;
    box(ctxX+3,ctxY+4,w,h,9,RGB(196,201,212));
    box(ctxX,ctxY,w,h,9,RGB(255,255,255));frameRect(ctxX,ctxY,w,h,RGB(205,211,222),1);
    for(int i=0;i<n;i++){
        int y=ctxY+i*ih;
        if(i==ctxHover)box(ctxX+3,y+2,w-6,ih-4,5,RGB(230,239,250));
        char label[128];ctxItemLabel(i,label,sizeof label);
        drawText(ctxX+14,y+6,14,TEXT,label);
    }
}
extern void linuxQueueLyrics(int index);
static void queueSongLyrics(int song){
    if(song<0||song>=songCount)return;
    linuxQueueLyrics(song);pollDownloads();
    setStatus("已加入歌词下载");
}
static void queueChecked(BOOL lyricsOnly){
    int queued=0;
    for(int i=0;i<count;i++){
        int idx=rows[i];if(!songs[idx].checked)continue;
        if(lyricsOnly)linuxQueueLyrics(idx);else linuxQueueDownload(idx);
        queued++;
    }
    if(!queued){setStatus("请先勾选歌曲");return;}
    pollDownloads();
    char b[80];snprintf(b,sizeof b,"已加入%s：%d 首",lyricsOnly?"歌词下载":"下载",queued);setStatus(b);
}
static void clickContext(int mx,int my){
    int n=ctxItemCount(),w=230,h=n*28;
    if(!hit(mx,my,ctxX,ctxY,w,h)){ctxOpen=0;return;}
    int row=(my-ctxY)/28;ctxOpen=0;ctxHover=-1;
    if(row<0||row>=n)return;
    if(ctxKind==1){
        if(ctxIdx<0||ctxIdx>=count)return;
        int song=rows[ctxIdx];
        if(row==0){playFrom=0;beginPlayIndex(song);}
        else if(row==1)downloadSongAtIndex(song);
        else if(row==2)queueSongLyrics(song);
        else if(row==3)copySongTitle(song);
        else if(row==4)queueChecked(FALSE);
        else if(row==5)queueChecked(TRUE);
        else if(row==6)selectAll(TRUE);
        else if(row==7)selectAll(FALSE);
        else if(row==8)deleteSongAtIndex(song);
        else if(row==9){char ob[1024];u16_to_u8(outputPath,ob,sizeof ob);openExternalPath(ob);}
    } else {
        if(ctxIdx<0||ctxIdx>=historyCount())return;
        if(row==0)playHistoryAt(ctxIdx);
        else if(row==1)dlPlayHistoryDownload(ctxIdx);
        else if(row==2){int ci=activateHistorySong(ctxIdx);if(ci>=0)queueSongLyrics(ci);}
        else if(row==3)copyHistoryTitle(ctxIdx);
        else if(row==4)deleteHistoryAt(ctxIdx);
    }
}
static void click(int mx,int my){
    if(pickerOpen){clickPicker(mx,my);return;}
    if(dialogKind){clickDialog(mx,my);return;}
    if(ctxOpen){clickContext(mx,my);return;}
    clickMain(mx,my);
}
static void keyPicker(XKeyEvent *k,char *buf,int n){
    (void)k;KeySym ks=(KeySym)0;
    if(focusField==4){
        /* ks handled by caller via globals */
        if(n>0&&!((k->state&ControlMask))){
            int len=(int)strlen(paddr);if(len+n<(int)sizeof paddr-1){memcpy(paddr+len,buf,(size_t)n);paddr[len+n]=0;}
        }
    }
}
static void handleKey(XKeyEvent *e,XIM ic){
    KeySym ks=0;char buf[64]={0};Status st=0;
    int n=ic?pXutf8LookupString(ic,e,buf,sizeof buf-1,&ks,&st):pXLookupString(e,buf,sizeof buf-1,&ks,NULL);
    if(st==XBufferOverflow||n<0)n=0;buf[n]=0;
    if(dialogKind&&!pickerOpen){
        if(dialogKind==2){
            if(ks==XK_Escape){dialogKind=0;focusField=0;return;}
            if(focusField==5){
                if(ks==XK_Return||ks==XK_Tab){focusField=0;return;}
                editKey(5,ks,buf,n,e->state);return;
            }
            if(focusField==6){
                if(ks==XK_Return||ks==XK_Tab){focusField=0;return;}
                editKey(6,ks,buf,n,e->state);return;
            }
            if(ks==XK_Return){saveSettingsDialog();return;}
            return;
        }
        if(ks==XK_Escape||ks==XK_Return)dialogKind=0;
        return;
    }
    if(pickerOpen){
        if(ks==XK_Escape){pickerOpen=0;return;}
        if(focusField==4){
            if(ks==XK_Return){pickerGoto(paddr);focusField=0;return;}
            editKey(4,ks,buf,n,e->state);return;
        }
        if(ks==XK_Return){pickerConfirm();return;}
        return;
    }
    if(focusField==1){
        if(ks==XK_Return){startSearchNow();return;}
        if(ks==XK_Escape){focusField=0;return;}
        editKey(1,ks,buf,n,e->state);return;
    }
    if(focusField==2){
        if(ks==XK_Return||ks==XK_Escape){focusField=0;refresh();return;}
        editKey(2,ks,buf,n,e->state);return;
    }
    if(focusField==3){
        if(ks==XK_Return||ks==XK_Escape){focusField=0;return;}
        editKey(3,ks,buf,n,e->state);return;
    }
    if(ks==XK_Return&&count){playFrom=0;beginPlayIndex(rows[selectedRow>=0?selectedRow:0]);}
}
static void handleMouseButton(XButtonEvent *e,int down){
    if(!down){if(e->button==1){dragKind=0;editDrag=0;}return;}
    if(e->button==4){ /* wheel up */
        if(pickerOpen){int x=(W-720)/2,y=(H-540)/2,h=540;int lY=y+130,vis2=(y+h-58-lY)/32;if(pscroll>0)pscroll--;(void)vis2;}
        else if(showLyrics&&lyricCount>0&&hit(e->x,e->y,W-32-LYRIC_W,H-65-LYRIC_H,LYRIC_W,LYRIC_H)){
            int cur=lyricFollow?(lyricCur<0?0:lyricCur):(lyricManual<0?(lyricCur<0?0:lyricCur):lyricManual);
            if(cur>0)cur--;lyricFollow=0;lyricManual=cur;
        }
        else if(showPlaylist&&hit(e->x,e->y,W-32-PLAYLIST_W,H-65-PLAYLIST_H,PLAYLIST_W,PLAYLIST_H)){if(playlistScroll>0)playlistScroll--;}
        else if(listScroll>0)listScroll--;
        return;
    }
    if(e->button==5){
        int listH=346+dy,vis=listH/26;
        if(pickerOpen){int x=(W-720)/2,y=(H-540)/2,h=540;int lY=y+130,vis2=(y+h-58-lY)/32;if(pscroll+vis2<pcount)pscroll++;}
        else if(showLyrics&&lyricCount>0&&hit(e->x,e->y,W-32-LYRIC_W,H-65-LYRIC_H,LYRIC_W,LYRIC_H)){
            int cur=lyricFollow?(lyricCur<0?0:lyricCur):(lyricManual<0?(lyricCur<0?0:lyricCur):lyricManual);
            if(cur<lyricCount-1)cur++;lyricFollow=0;lyricManual=cur;
        }
        else if(showPlaylist&&hit(e->x,e->y,W-32-PLAYLIST_W,H-65-PLAYLIST_H,PLAYLIST_W,PLAYLIST_H)){int hn=historyCount(),pvis=(PLAYLIST_H-52)/24;if(pvis<1)pvis=1;if(playlistScroll+pvis<hn)playlistScroll++;}
        else if(listScroll+vis<count)listScroll++;
        return;
    }
    if(e->button==1){
        if(startScrollDrag(e->x,e->y))return;
        click(e->x,e->y);
    }
}

static int trySystemFont(const char *p){
    if(!p||!*p)return 0;
    FILE *f=fopen(p,"rb");if(!f)return 0;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    if(n<=0||n>(64<<20)){fclose(f);return 0;}
    unsigned char *buf=(unsigned char*)malloc((size_t)n);
    if(!buf){fclose(f);return 0;}
    if(fread(buf,1,(size_t)n,f)!=(size_t)n){free(buf);fclose(f);return 0;}
    fclose(f);
    for(int idx=0;idx<10;idx++){
        int off=stbtt_GetFontOffsetForIndex(buf,idx);
        if(off<0)break;
        if(stbtt_InitFont(&gFont,buf,off)){gFontReady=1;return 1;}
    }
    free(buf);
    return 0;
}
static long long lastTimer=0;
static void animateTick(void){
    tick();pollDownloads();
    if(showLyrics)syncLyrics();
    if(busy||loading||opened||dlBusy||busy)lastTimer=nowMs();
}
static int resizeBackbuffer(int nw,int nh){
    if(nw<1056)nw=1056;
    if(nh<680)nh=680;
    if(nw==WINW&&nh==WINH)return 0;
    uint32_t *nb=(uint32_t*)calloc((size_t)nw*(size_t)nh,sizeof(uint32_t));
    if(!nb)return 0;
    free(fbBase);
    fbBase=nb;WINW=nw;WINH=nh;W=WINW;H=WINH-32;dx=W-1056;dy=H-648;lcolsW=0;
    if(gXImage){
        gXImage->width=WINW;gXImage->height=WINH;
        gXImage->bytes_per_line=WINW*4;gXImage->data=(char*)fbBase;
    }
    return 1;
}
static GC gGC;
static void (*pXPutImage)(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned int, unsigned int);
static void presentDamage(void){
    int x0=gDmgX0,y0=gDmgY0,w=gDmgX1-x0,h=gDmgY1-y0;
    if(w<=0||h<=0||!pXPutImage)return;
    pXPutImage(gDpy,gWin,gGC,gXImage,x0,y0,x0,y0,(unsigned)w,(unsigned)h);
    pXSync(gDpy,False);
}
static void fieldDamage(int f){
    if(f==1)setDamage(46,32+10,46+374+dx,32+42);
    else if(f==2)setDamage(47,32+124,47+919+dx,32+155);
    else if(f==3)setDamage(974+dx,32+10,974+dx+70,32+42);
    else if(f==4){int px=(W-720)/2,py=(H-540)/2;setDamage(px+16,32+py+52,px+720-16,32+py+88);}
    else if(f==5){int w=590,h=464,x=(W-w)/2,y=(H-h)/2;setDamage(x+420,32+y+54,x+512,32+y+84);}
    else if(f==6){int w=590,h=464,x=(W-w)/2,y=(H-h)/2;setDamage(x+24,32+y+248,x+384,32+y+280);}
    else damageAll();
}
int linuxDesktop(const void *fontBytes,int fontLen,const void *iconsBytes,int iconsLen,const void *discBytes,int discLen,const void *playBytes,int playLen,const void *pauseBytes,int pauseLen){
    setlocale(LC_CTYPE,"");
    if(fontBytes&&fontLen>0){
        if(stbtt_InitFont(&gFont,fontBytes,stbtt_GetFontOffsetForIndex(fontBytes,0)))gFontReady=1;
    }
    if(!gFontReady){
        /* No bundled font: let fontconfig choose the desktop default font. */
        const char *cmds[]={
            "fc-match -f '%{file}' ':lang=zh' 2>/dev/null",
            "fc-match -f '%{file}' 2>/dev/null"
        };
        for(int ci=0;ci<2&&!gFontReady;ci++){
            FILE *pp=popen(cmds[ci],"r");
            if(!pp)continue;
            char fp[1024]={0};
            if(fgets(fp,sizeof fp,pp)){
                int n=(int)strlen(fp);
                while(n>0&&(fp[n-1]=='\n'||fp[n-1]=='\r'||fp[n-1]==' '))fp[--n]=0;
                trySystemFont(fp);
            }
            pclose(pp);
        }
    }
    iconsImg=loadBMP((const unsigned char*)iconsBytes,iconsLen);
    discImg=loadBMP((const unsigned char*)discBytes,discLen);
    playImg=loadBMP((const unsigned char*)playBytes,playLen);
    pauseImg=loadBMP((const unsigned char*)pauseBytes,pauseLen);
    void *lib=dlopen("libX11.so.6",RTLD_NOW|RTLD_LOCAL);
    if(!lib){fprintf(stderr,"GoMusic: 无法加载 libX11.so.6\n");return 2;}
#define LOAD(name) __typeof__(&name) name=dlsym(lib,#name); if(!name)return 2
    LOAD(XDefaultScreen);LOAD(XRootWindow);LOAD(XDefaultVisual);LOAD(XDefaultDepth);LOAD(XDefaultGC);
    LOAD(XDisplayWidth);LOAD(XDisplayHeight);
    LOAD(XOpenDisplay);LOAD(XCloseDisplay);LOAD(XCreateSimpleWindow);LOAD(XDestroyWindow);LOAD(XMapWindow);LOAD(XStoreName);
    LOAD(XMoveWindow);LOAD(XMoveResizeWindow);LOAD(XIconifyWindow);LOAD(XChangeProperty);
    LOAD(XSetSelectionOwner);LOAD(XSendEvent);LOAD(XFree);
    LOAD(XInternAtom);LOAD(XSetWMNormalHints);LOAD(XSetWMProtocols);LOAD(XSelectInput);LOAD(XPending);LOAD(XNextEvent);LOAD(XSync);
    LOAD(XConnectionNumber);
    LOAD(XCreateImage);LOAD(XPutImage);LOAD(XOpenIM);LOAD(XCreateIC);LOAD(XDestroyIC);LOAD(XSetICFocus);LOAD(XUnsetICFocus);LOAD(XFilterEvent);LOAD(XSetLocaleModifiers);LOAD(Xutf8LookupString);LOAD(XLookupString);
#undef LOAD
    pXutf8LookupString=Xutf8LookupString;
    pXLookupString=XLookupString;
    pXSync=XSync;
    pXPutImage=XPutImage;
    pXSetSelectionOwner=XSetSelectionOwner;
    XSetLocaleModifiers("");
    Display *d=XOpenDisplay(NULL);
    if(!d){fprintf(stderr,"GoMusic: 无法连接 X11 显示 (需要 DISPLAY)\n");return 2;}
    int scr=XDefaultScreen(d);
    int sw=XDisplayWidth(d,scr),sh=XDisplayHeight(d,scr);
    int cw=cfgGetInt("win_w"),ch=cfgGetInt("win_h"),cm=cfgGetInt("win_max");
    int cx=cfgGetInt("win_x"),cy=cfgGetInt("win_y");
    if(cw>=1056&&ch>=680){restoreW=cw;restoreH=ch;WINW=cw;WINH=ch;}
    if(WINW>sw)WINW=sw<1056?1056:sw;
    if(WINH>sh)WINH=sh<680?680:sh;
    if(cx>=0&&cy>=0&&cx<sw-80&&cy<sh-80){winX=cx;winY=cy;}
    else {winX=(sw-WINW)/2;winY=(sh-WINH)/2;}
    if(winX<0)winX=0;if(winY<0)winY=0;
    loadColumnPrefs();
    if(winX+WINW>sw)winX=sw-WINW>0?sw-WINW:0;
    if(winY+WINH>sh)winY=sh-WINH>0?sh-WINH:0;
    if(!restoreW){restoreX=winX;restoreY=winY;restoreW=WINW;restoreH=WINH;}
    W=WINW;H=WINH-32;dx=W-1056;dy=H-648;resetCols();
    fbBase=(uint32_t*)calloc((size_t)WINW*(size_t)WINH,sizeof(uint32_t));
    if(!fbBase)return 3;
    fb=fbBase+32*WINW;
    Window win=XCreateSimpleWindow(d,XRootWindow(d,scr),winX,winY,WINW,WINH,0,0,PAPER);
    Atom motif=XInternAtom(d,"_MOTIF_WM_HINTS",False);
    unsigned long motifHints[5]={2,0,0,0,0};
    XChangeProperty(d,win,motif,motif,32,PropModeReplace,(const unsigned char*)motifHints,5);
    XSizeHints sz={0};sz.flags=PMinSize;sz.min_width=1056;sz.min_height=680;
    XSetWMNormalHints(d,win,&sz);
    XStoreName(d,win,"GoMusic");
    Atom wmDelete=XInternAtom(d,"WM_DELETE_WINDOW",False);
    XSetWMProtocols(d,win,&wmDelete,1);
    gDpy=d;gWin=win;gClipboard=XInternAtom(d,"CLIPBOARD",False);gUtf8=XInternAtom(d,"UTF8_STRING",False);
    XSelectInput(d,win,ExposureMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|KeyPressMask|FocusChangeMask|LeaveWindowMask|StructureNotifyMask);
    XIM xim=XOpenIM(d,NULL,NULL,NULL);
    XIC ic=xim?XCreateIC(xim,XNInputStyle,(long)(XIMPreeditNothing|XIMStatusNothing),XNClientWindow,win,XNFocusWindow,win,NULL):NULL;
    XImage *im=XCreateImage(d,XDefaultVisual(d,scr),XDefaultDepth(d,scr),ZPixmap,0,NULL,(unsigned)WINW,(unsigned)WINH,32,0);
    if(!im)return 4;
    im->data=(char*)fbBase;gXImage=im;
    GC gc=XDefaultGC(d,scr);gGC=gc;
    XMapWindow(d,win);XSync(d,False);
    if(cm&&(WINW!=sw||WINH!=sh)){maximized=1;XMoveResizeWindow(d,win,0,0,(unsigned)sw,(unsigned)sh);}
    initState();
    damageAll();drawAll();presentDamage();
    XEvent ev;
    struct pollfd xfd={XConnectionNumber(d),POLLIN,0};
    int lastBlink=-1;
    while(gRunning){
        int anim=busy||loading||opened||dlBusy;
        if(!XPending(d)){
            int wasBusy=busy;
            animateTick();
            int timeout=anim?90:((focusField>0||dialogKind)?140:500);
            if(poll(&xfd,1,timeout)==0){
                if(wasBusy&&!busy){damageAll();drawAll();presentDamage();continue;}
                if(anim){
                    if(showLyrics||showPlaylist||pickerOpen||dialogKind){damageAll();}
                    else {int bandH=152;if(bandH>WINH)bandH=WINH;setDamage(0,WINH-bandH,WINW,WINH);}
                    drawAll();presentDamage();continue;
                }
                if(focusField>0||dialogKind){
                    int phase=(int)(((nowMs()-caretEpoch)/530)&1);
                    if(phase!=lastBlink){
                        lastBlink=phase;
                        if(focusField>0&&!dialogKind){fieldDamage(focusField);}
                        else damageAll();
                        drawAll();presentDamage();
                    }
                }
                continue;
            }
            XNextEvent(d,&ev);
        } else XNextEvent(d,&ev);
        if(ev.type&&XFilterEvent(&ev,None))continue;
        int hov0=hoverRow,pv0=playlistHover,ch0=ctxHover,th0=titleHoverSlot,sel0=selCaret;
        int ol0=showLyrics,olp0=showPlaylist,octx0=ctxOpen,odlg0=dialogKind;BOOL skipDraw=0;
        if(ev.type==FocusIn&&ic){XSetICFocus(ic);continue;}
        if(ev.type==FocusOut&&ic){XUnsetICFocus(ic);continue;}
        if(ev.type==SelectionRequest){
            XSelectionRequestEvent *r=&ev.xselectionrequest;
            Atom prop=r->property?r->property:r->target;
            XEvent reply={0};
            reply.xselection.type=SelectionNotify;reply.xselection.display=d;reply.xselection.requestor=r->requestor;
            reply.xselection.selection=r->selection;reply.xselection.target=r->target;reply.xselection.time=r->time;reply.xselection.property=prop;
            Atom targets=XInternAtom(d,"TARGETS",False);
            if(r->target==targets){Atom types[2]={targets,gUtf8};XChangeProperty(d,r->requestor,prop,XInternAtom(d,"ATOM",False),32,PropModeReplace,(const unsigned char*)types,2);}
            else if(r->target==gUtf8)XChangeProperty(d,r->requestor,prop,gUtf8,8,PropModeReplace,(const unsigned char*)clipText,(int)strlen(clipText));
            else reply.xselection.property=None;
            XSendEvent(d,r->requestor,False,0,&reply);XSync(d,False);continue;
        }
        if(ev.type==ClientMessage&&(Atom)ev.xclient.data.l[0]==wmDelete){gRunning=0;break;}
        if(ev.type==ConfigureNotify){
            int nw=ev.xconfigure.width,nh=ev.xconfigure.height;
            int resized=0;
            if(nw!=WINW||nh!=WINH){
                resizeBackbuffer(nw,nh);
                titleHoverSlot=-1;resized=1;
            }
            if(!dragWindow){winX=ev.xconfigure.x;winY=ev.xconfigure.y;}
            if(!resized){skipDraw=1;}
        }
        else if(ev.type==ButtonPress){
            int bx=ev.xbutton.x,by=ev.xbutton.y;
            if(ev.xbutton.button==1&&by<32){
                ctxOpen=0;
                if(bx>=WINW-240){
                    int slot=(bx-(WINW-240))/40;if(slot<0)slot=0;if(slot>5)slot=5;
                    if(slot==0)openDialog(1);
                    else if(slot==1)openDialog(2);
                    else if(slot==2)openDialog(3);
                    else if(slot==3)XIconifyWindow(d,win,scr);
                    else if(slot==4){
                        if(!maximized){restoreX=winX;restoreY=winY;restoreW=WINW;restoreH=WINH;maximized=1;XMoveResizeWindow(d,win,0,0,(unsigned)sw,(unsigned)sh);}
                        else {maximized=0;XMoveResizeWindow(d,win,restoreX,restoreY,(unsigned)restoreW,(unsigned)restoreH);}
                    } else gRunning=0;
                } else {dragWindow=1;dragWinDx=ev.xbutton.x_root-winX;dragWinDy=ev.xbutton.y_root-winY;}
            } else if(ev.xbutton.button==3&&by>=32){
                int my=by-32;ctxOpen=0;
                if(!dialogKind&&!pickerOpen){
                    int listX=12,listY=194,listW=1035+dx,listH=346+dy,rowH=26,opened=0;
                    if(hit(bx,my,listX,listY,listW-10,listH)){
                        int row=(my-listY)/rowH+listScroll;
                        if(row>=0&&row<count){openContext(1,row,bx,my);opened=1;}
                    }
                    if(!opened&&showPlaylist){
                        int pw=PLAYLIST_W,ph=PLAYLIST_H,px=W-32-pw,py=H-65-ph,vis=(ph-52)/24;if(vis<1)vis=1;
                        if(hit(bx,my,px+8,py+46,pw-16,ph-52)){
                            int row=playlistScroll+(my-(py+46))/24;
                            if(row>=0&&row<historyCount()&&row<playlistScroll+vis)openContext(2,row,bx,my);
                        }
                    }
                }
            } else if(by>=32){
                ev.xbutton.y=by-32;
                handleMouseButton(&ev.xbutton,1);
            }
        }
        else if(ev.type==ButtonRelease){
            if(dragWindow)dragWindow=0;
            else if(ev.xbutton.y>=32){
                if(dragCol>=0){dragCol=-1;saveColumnPrefs();}
                ev.xbutton.y-=32;handleMouseButton(&ev.xbutton,0);
            }
        }
        else if(ev.type==KeyPress)handleKey(&ev.xkey,ic);
        else if(ev.type==MotionNotify){
            if(dragWindow){
                int nx=ev.xmotion.x_root-dragWinDx,ny=ev.xmotion.y_root-dragWinDy;
                XMoveWindow(d,win,nx,ny);winX=nx;winY=ny;skipDraw=1;
            } else {
                int mx=ev.xmotion.x,my=ev.xmotion.y;
                if(my<32){
                    int hs=(mx>=WINW-240)?(mx-(WINW-240))/40:-1;if(hs>5)hs=5;
                    if(hs!=titleHoverSlot)titleHoverSlot=hs;
                } else {
                    titleHoverSlot=-1;my-=32;
                    if(editDrag&&(ev.xmotion.state&Button1Mask)&&focusField>=1){
                        selCaret=fieldCaretFromMouse(focusField,mx);caretEpoch=nowMs();goto motion_done;
                    }
                    if(ctxOpen){
                        int n=ctxItemCount(),hh=n*28;
                        if(hit(mx,my,ctxX,ctxY,230,hh))ctxHover=(my-ctxY)/28;else ctxHover=-1;
                        goto motion_done;
                    }
                    if(dragCol>=0){
                        int pos=dragColsSaved[dragCol]+(mx-dragStartX);
                        int listW=1035+dx;
                        int leftEdge=dragCol>=2?dragColsSaved[dragCol-1]:0;
                        int rightEdge=dragCol<8?dragColsSaved[dragCol+1]:listW;
                        if(pos<leftEdge+50)pos=leftEdge+50;
                        if(pos>rightEdge-50)pos=rightEdge-50;
                        lcols[dragCol]=pos;
                        goto motion_done;
                    }
                    if(dragKind){dragScrollTo(my);}
                    else if(showLyrics||showPlaylist){
                        int inL=0,inP=0;
                        if(showLyrics){int px=W-32-LYRIC_W,py=H-65-LYRIC_H;if(hit(mx,my,px,py,LYRIC_W,LYRIC_H))inL=1;}
                        if(showPlaylist){int px=W-32-PLAYLIST_W,py=H-65-PLAYLIST_H;if(hit(mx,my,px,py,PLAYLIST_W,PLAYLIST_H))inP=1;}
                        if(showPlaylist){
                            if(inP)playlistInside=1;
                            else if(playlistInside){showPlaylist=0;playlistInside=0;}
                        }
                        if(showLyrics){
                            if(inL)lyricInside=1;
                            else if(!lyricPinned&&lyricInside){showLyrics=0;lyricInside=0;}
                        }
                    }
                    if(!dragKind&&!pickerOpen&&!dialogKind){
                        if(showPlaylist){
                            int pw=PLAYLIST_W,ph=PLAYLIST_H,px=W-32-pw,py=H-65-ph,vis=(ph-52)/24;if(vis<1)vis=1;
                            if(hit(mx,my,px+8,py+46,pw-16,ph-52)){int i=playlistScroll+(my-(py+46))/24;playlistHover=(i>=0&&i<historyCount()&&i<playlistScroll+vis)?i:-1;}
                            else playlistHover=-1;
                            hoverRow=-1;
                        }else{
                            int nh=-1;int listX=12,listY=194,listW=1035+dx,listH=346+dy,rowH=26;
                            if(hit(mx,my,listX,listY,listW-10,listH)){int row=(my-listY)/rowH+listScroll;if(row>=0&&row<count)nh=row;}
                            if(nh!=hoverRow)hoverRow=nh;
                            playlistHover=-1;
                        }
                    } else {hoverRow=-1;if(!showPlaylist)playlistHover=-1;}
                }
motion_done:;
            }
        }
        else if(ev.type==LeaveNotify){
            titleHoverSlot=-1;hoverRow=-1;playlistHover=-1;
            showPlaylist=0;playlistInside=0;overlayInside=0;
            lyricInside=0;
            if(!lyricPinned)showLyrics=0;
        }
        else if(ev.type==Expose){animateTick();damageAll();drawAll();presentDamage();continue;}
        if(skipDraw)continue;
        int wasBusy=busy;
        animateTick();
        int full=1;
        if(!wasBusy||busy){
            if(ev.type==MotionNotify&&!dragKind&&dragCol<0&&!dragWindow&&
               ol0==showLyrics&&olp0==showPlaylist&&octx0==ctxOpen&&odlg0==dialogKind){
                full=0;
                if(editDrag&&focusField>=1){selCaret=fieldCaretFromMouse(focusField,ev.xmotion.x);caretEpoch=nowMs();fieldDamage(focusField);}
                else if(ctxOpen&&ch0!=ctxHover){setDamage(ctxX,32+ctxY,ctxX+230,32+ctxY+ctxItemCount()*28);}
                else if(dragCol>=0){int listH=346+dy;setDamage(0,32+162,WINW,32+194+listH);}
                else if(ol0==0&&olp0==0&&ctxOpen==0&&dialogKind==0&&titleHoverSlot==th0&&selCaret==sel0){
                    if(hov0!=hoverRow){
                        int listW=1035+dx,listH=346+dy;
                        if(hov0>=0||hoverRow>=0)setDamage(0,32+192,12+listW+2,32+194+listH+2);
                        else full=1;
                    } else if(pv0!=playlistHover&&showPlaylist){
                        int pw=PLAYLIST_W,ph=PLAYLIST_H,px=W-32-pw,py=H-65-ph;
                        setDamage(px,32+py,px+pw,32+py+ph);
                    } else if(th0!=titleHoverSlot){
                        setDamage(0,0,WINW,32);
                    } else full=1;
                } else full=1;
            }
        }
        if(full)damageAll();
        drawAll();presentDamage();
    }
    audioStop();releaseMedia(500);
    int sx=winX,sy=winY,sW=WINW,sH=WINH;
    if(maximized){sx=restoreX;sy=restoreY;sW=restoreW;sH=restoreH;}
    cfgSetInt("win_x",sx);cfgSetInt("win_y",sy);cfgSetInt("win_w",sW);cfgSetInt("win_h",sH);cfgSetInt("win_max",maximized);
    cfgSave();
    XDestroyIC(ic);XDestroyWindow(d,win);XCloseDisplay(d);
    return 0;
}
#endif
