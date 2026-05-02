/*
 =============================================================
  TP_TI  -  Traitement d'Images
  Version C++ Win32  -  IMPLEMENTATION 100% MANUELLE
  Tous les filtres codes pixel par pixel, aucune API externe
  Compatible Dev-C++ 5.11 / TDM-GCC 4.9.2
 =============================================================
*/

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <shlwapi.h>
#include <olectl.h>
#include <commctrl.h>
#include <objidl.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comctl32.lib")

/* ============================================================
   CONSTANTES & IDs de menus
============================================================ */
#define APP_TITLE       L"TP Traitement d'Images - Implementation Manuelle"
#define PANEL_W         500
#define PANEL_H         420
#define TOOLBAR_H       28
#define STATUS_H        22
#define WIN_W           (PANEL_W * 2 + 20)
#define WIN_H           (PANEL_H + TOOLBAR_H + STATUS_H + 60)

#define ID_OUVRIR       1001
#define ID_ENREGISTRER  1002
#define ID_QUITTER      1003
#define ID_CONTRASTE    1010
#define ID_HISTOGRAMME  1011
#define ID_DECALAGE     1012
#define ID_INVERSION    1013
#define ID_SEUILLAGE    1014
#define ID_ECHELLE      1015
#define ID_BRUIT_GAUSS  1020
#define ID_BRUIT_SP     1021
#define ID_MOY33        1030
#define ID_MOY55        1031
#define ID_GAUSS33      1032
#define ID_GAUSS55      1033
#define ID_CONIQUE      1034
#define ID_MEDIAN       1035
#define ID_ADAPTATIF    1036
#define ID_GRADIENT     1040
#define ID_SOBEL        1041
#define ID_PREWITT      1042
#define ID_ROBERTS      1043
#define ID_LAPLACIEN    1044
#define ID_KIRSCH       1045
#define ID_MARR         1046
#define ID_MARR_SOBEL   1047
#define ID_CANNY        1048
#define ID_PB_IDEAL     1050
#define ID_PB_BUTT      1051
#define ID_PH_IDEAL     1052
#define ID_PH_BUTT      1053
#define ID_REHAUSSE     1054
#define ID_PASSE_BANDE  1055
#define ID_SPECTRAL     1056
#define ID_REJET_BANDE  1057
#define ID_HOMOMORPH    1058
#define ID_EROSION      1060
#define ID_DILATATION   1061
#define ID_OUVERTURE    1062
#define ID_FERMETURE    1063
#define ID_GRAD_INT     1064
#define ID_GRAD_EXT     1065
#define ID_GRAD_MORPH   1066

/* ============================================================
   STRUCTURE IMAGE FLOTTANTE [0,1]
============================================================ */
typedef struct {
    double *data;
    int     w, h;
} FImg;

static FImg fimg_alloc(int w, int h){
    FImg f; f.w=w; f.h=h;
    f.data = (double*)calloc(w*h, sizeof(double));
    return f;
}
static void fimg_free(FImg *f){
    if(f->data){ free(f->data); f->data=NULL; }
    f->w=f->h=0;
}
static FImg fimg_clone(const FImg *s){
    FImg d = fimg_alloc(s->w, s->h);
    memcpy(d.data, s->data, s->w*s->h*sizeof(double));
    return d;
}
#define P(f,y,x) ((f).data[(y)*(f).w+(x)])
static double dclamp(double v){ return v<0?0:(v>1?1:v); }

static void fimg_normalize(FImg *f){
    int n=f->w*f->h; double mn=f->data[0], mx=f->data[0];
    for(int i=1;i<n;i++){
        if(f->data[i]<mn) mn=f->data[i];
        if(f->data[i]>mx) mx=f->data[i];
    }
    if(mx>mn) for(int i=0;i<n;i++) f->data[i]=(f->data[i]-mn)/(mx-mn);
}
static void fimg_clip(FImg *f){
    int n=f->w*f->h;
    for(int i=0;i<n;i++) f->data[i]=dclamp(f->data[i]);
}

/* ============================================================
   ETAT GLOBAL
============================================================ */
static HWND    g_hwnd     = NULL;
static HWND    g_hStatus  = NULL;
static FImg    g_orig     = {NULL,0,0};
static FImg    g_trt      = {NULL,0,0};
static HBITMAP g_bmp_orig = NULL;
static HBITMAP g_bmp_trt  = NULL;
static int     g_has_orig = 0;
static int     g_has_trt  = 0;
static char    g_orig_path[MAX_PATH] = "";

/* ============================================================
   CHARGEMENT / SAUVEGARDE (inchange - structure identique)
============================================================ */
static FImg load_bmp(const char *path){
    FImg f={NULL,0,0};
    HBITMAP hbm = (HBITMAP)LoadImageA(NULL, path,
        IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE|LR_CREATEDIBSECTION);
    if(!hbm) return f;
    BITMAP bm; GetObject(hbm, sizeof(BITMAP), &bm);
    int w=bm.bmWidth, h=bm.bmHeight;
    BITMAPINFOHEADER bi={0};
    bi.biSize=sizeof(bi); bi.biWidth=w; bi.biHeight=-h;
    bi.biPlanes=1; bi.biBitCount=24; bi.biCompression=BI_RGB;
    int stride=((w*3+3)&~3);
    BYTE *buf=(BYTE*)malloc(stride*h);
    HDC hdc=GetDC(NULL);
    GetDIBits(hdc, hbm, 0, h, buf, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
    ReleaseDC(NULL, hdc);
    DeleteObject(hbm);
    f=fimg_alloc(w,h);
    for(int y=0;y<h;y++)
        for(int x=0;x<w;x++){
            BYTE *p=buf+y*stride+x*3;
            P(f,y,x) = (0.2989*(p[2]/255.0)+0.5870*(p[1]/255.0)+0.1140*(p[0]/255.0));
        }
    free(buf);
    return f;
}

static FImg load_any(const wchar_t *wpath){
    FImg f={NULL,0,0};
    LPSTREAM pStream=NULL;
    HRESULT hr;
    hr = SHCreateStreamOnFileW(wpath, STGM_READ, &pStream);
    if(FAILED(hr)){
        char apath[MAX_PATH];
        WideCharToMultiByte(CP_ACP,0,wpath,-1,apath,MAX_PATH,NULL,NULL);
        return load_bmp(apath);
    }
    IPicture *pPic=NULL;
    hr = OleLoadPicture(pStream, 0, FALSE, IID_IPicture, (void**)&pPic);
    pStream->Release();
    if(FAILED(hr) || !pPic) return f;
    OLE_XSIZE_HIMETRIC cx; OLE_YSIZE_HIMETRIC cy;
    pPic->get_Width(&cx); pPic->get_Height(&cy);
    HDC hdc = GetDC(NULL);
    int w = MulDiv(cx, GetDeviceCaps(hdc,LOGPIXELSX), 2540);
    int h = MulDiv(cy, GetDeviceCaps(hdc,LOGPIXELSY), 2540);
    HDC hdcMem = CreateCompatibleDC(hdc);
    HBITMAP hbm = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hbm);
    RECT rc={0,0,w,h};
    FillRect(hdcMem,&rc,(HBRUSH)GetStockObject(WHITE_BRUSH));
    pPic->Render(hdcMem, 0, 0, w, h, 0, cy, cx, -cy, NULL);
    SelectObject(hdcMem, hOld); DeleteDC(hdcMem);
    ReleaseDC(NULL, hdc); pPic->Release();
    BITMAPINFOHEADER bi={0};
    bi.biSize=sizeof(bi); bi.biWidth=w; bi.biHeight=-h;
    bi.biPlanes=1; bi.biBitCount=24; bi.biCompression=BI_RGB;
    int stride=((w*3+3)&~3);
    BYTE *buf=(BYTE*)malloc(stride*h);
    HDC hdc2=GetDC(NULL);
    GetDIBits(hdc2, hbm, 0, h, buf, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
    ReleaseDC(NULL,hdc2); DeleteObject(hbm);
    f=fimg_alloc(w,h);
    for(int y=0;y<h;y++)
        for(int x=0;x<w;x++){
            BYTE *p=buf+y*stride+x*3;
            P(f,y,x)=(0.2989*(p[2]/255.0)+0.5870*(p[1]/255.0)+0.1140*(p[0]/255.0));
        }
    free(buf);
    return f;
}

static HBITMAP fimg_to_hbitmap(const FImg *f){
    if(!f->data) return NULL;
    int w=f->w, h=f->h, stride=((w*3+3)&~3);
    BYTE *buf=(BYTE*)malloc(stride*h);
    for(int y=0;y<h;y++)
        for(int x=0;x<w;x++){
            BYTE v=(BYTE)(dclamp(P(*f,y,x))*255.0);
            buf[y*stride+x*3+0]=v; buf[y*stride+x*3+1]=v; buf[y*stride+x*3+2]=v;
        }
    BITMAPINFOHEADER bi={0};
    bi.biSize=sizeof(bi); bi.biWidth=w; bi.biHeight=-h;
    bi.biPlanes=1; bi.biBitCount=24; bi.biCompression=BI_RGB;
    HDC hdc=GetDC(NULL);
    HBITMAP hbm=CreateDIBitmap(hdc,(BITMAPINFOHEADER*)&bi,
        CBM_INIT,buf,(BITMAPINFO*)&bi,DIB_RGB_COLORS);
    ReleaseDC(NULL,hdc); free(buf);
    return hbm;
}

static void save_bmp(const char *path, const FImg *f){
    int w=f->w,h=f->h,stride=((w*3+3)&~3);
    BITMAPFILEHEADER bfh={0}; BITMAPINFOHEADER bih={0};
    bih.biSize=sizeof(bih); bih.biWidth=w; bih.biHeight=h;
    bih.biPlanes=1; bih.biBitCount=24; bih.biCompression=BI_RGB;
    bih.biSizeImage=stride*h;
    bfh.bfType=0x4D42; bfh.bfOffBits=sizeof(bfh)+sizeof(bih);
    bfh.bfSize=bfh.bfOffBits+bih.biSizeImage;
    BYTE *buf=(BYTE*)calloc(stride,h);
    for(int y=0;y<h;y++)
        for(int x=0;x<w;x++){
            BYTE v=(BYTE)(dclamp(P(*f,y,x))*255.0);
            int ry=h-1-y;
            buf[ry*stride+x*3+0]=v; buf[ry*stride+x*3+1]=v; buf[ry*stride+x*3+2]=v;
        }
    FILE *fp=fopen(path,"wb");
    if(fp){ fwrite(&bfh,1,sizeof(bfh),fp); fwrite(&bih,1,sizeof(bih),fp);
            fwrite(buf,1,stride*h,fp); fclose(fp); }
    free(buf);
}

/* ============================================================
   DIALOGUE PARAMETRES (identique au code original)
============================================================ */
#define MAX_PARAM 5
typedef struct {
    const char *label;
    double      defval;
    double      result;
    char        buf[64];
} Param;
typedef struct {
    const char *title; Param *params; int n; BOOL ok;
} DlgData;
static DlgData *g_dlgdata = NULL;

static INT_PTR CALLBACK ParamDlgProc(HWND hdlg, UINT msg, WPARAM wp, LPARAM lp){
    static HWND edits[MAX_PARAM]; (void)lp;
    switch(msg){
    case WM_INITDIALOG:{
        DlgData *d = g_dlgdata;
        SetWindowTextA(hdlg, d->title);
        for(int i=0;i<d->n;i++){
            HWND hl=GetDlgItem(hdlg,200+i*2), he=GetDlgItem(hdlg,201+i*2);
            if(hl) SetWindowTextA(hl, d->params[i].label);
            if(he){ char buf[64]; snprintf(buf,sizeof(buf),"%g",d->params[i].defval);
                    SetWindowTextA(he,buf); edits[i]=he; }
        }
        return TRUE;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==IDOK){
            DlgData *d=g_dlgdata;
            for(int i=0;i<d->n;i++){
                char buf[64]; GetWindowTextA(edits[i],buf,sizeof(buf));
                d->params[i].result=atof(buf);
            }
            d->ok=TRUE; EndDialog(hdlg,IDOK);
        } else if(LOWORD(wp)==IDCANCEL) EndDialog(hdlg,IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

static BOOL ask_params(HWND hwnd, const char *title, Param *params, int n){
    int dlg_h=30+n*40+40, dlg_w=220;
    BYTE *buf=(BYTE*)calloc(4096,1); BYTE *p=buf;
    DLGTEMPLATE *dt=(DLGTEMPLATE*)p;
    dt->style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    dt->dwExtendedStyle=0; dt->cdit=(WORD)(n*2+2);
    dt->x=0; dt->y=0; dt->cx=(short)dlg_w; dt->cy=(short)dlg_h;
    p+=sizeof(DLGTEMPLATE);
    *(WORD*)p=0; p+=2; *(WORD*)p=0; p+=2;
    int tlen=(int)strlen(title)+1;
    MultiByteToWideChar(CP_ACP,0,title,-1,(WCHAR*)p,tlen); p+=tlen*2;
    while((size_t)(p-buf)%4) p++;
    #define ADD_ITEM(cls_,style_,txt_,iid_,ix_,iy_,iw_,ih_) \
    { while((size_t)(p-buf)%4) p++; \
      DLGITEMTEMPLATE *it=(DLGITEMTEMPLATE*)p; \
      it->style=(style_)|WS_CHILD|WS_VISIBLE; it->dwExtendedStyle=0; \
      it->x=(short)(ix_); it->y=(short)(iy_); it->cx=(short)(iw_); it->cy=(short)(ih_); \
      it->id=(WORD)(iid_); p+=sizeof(DLGITEMTEMPLATE); \
      *(WORD*)p=0xFFFF; p+=2; *(WORD*)p=(WORD)(cls_); p+=2; \
      int _tl=(int)strlen(txt_)+1; \
      MultiByteToWideChar(CP_ACP,0,(txt_),-1,(WCHAR*)p,_tl); p+=_tl*2; \
      *(WORD*)p=0; p+=2; while((size_t)(p-buf)%4) p++; }
    for(int i=0;i<n;i++){
        int yy=10+i*40;
        ADD_ITEM(0x0082,SS_LEFT,params[i].label,200+i*2,8,yy,dlg_w-16,14)
        ADD_ITEM(0x0081,ES_AUTOHSCROLL|WS_BORDER,"",201+i*2,8,yy+16,dlg_w-16,14)
    }
    int yb=10+n*40+6;
    ADD_ITEM(0x0080,BS_DEFPUSHBUTTON,"OK",IDOK,10,yb,60,16)
    ADD_ITEM(0x0080,BS_PUSHBUTTON,"Annuler",IDCANCEL,80,yb,60,16)
    #undef ADD_ITEM
    DlgData dd; dd.title=title; dd.params=params; dd.n=n; dd.ok=FALSE;
    g_dlgdata=&dd;
    DialogBoxIndirectA(GetModuleHandle(NULL),(DLGTEMPLATE*)buf,hwnd,ParamDlgProc);
    free(buf);
    return dd.ok;
}

static void set_status(const char *msg){ if(g_hStatus) SetWindowTextA(g_hStatus,msg); }
static void refresh(void){ InvalidateRect(g_hwnd,NULL,FALSE); }
static void show_trt(FImg img, const char *msg){
    fimg_free(&g_trt); g_trt=img; g_has_trt=1;
    if(g_bmp_trt){ DeleteObject(g_bmp_trt); g_bmp_trt=NULL; }
    g_bmp_trt=fimg_to_hbitmap(&g_trt);
    set_status(msg); refresh();
}
static int check_img(void){
    if(!g_has_orig){ MessageBoxA(g_hwnd,"Veuillez ouvrir une image d'abord.","Erreur",MB_ICONWARNING); return 0; }
    return 1;
}

/* ============================================================
   ¦¦¦¦¦¦¦¦¦¦  ALGORITHMES 100% MANUELS  ¦¦¦¦¦¦¦¦¦¦
============================================================ */

/* -- Padding par réplication (manuel) -- */
static double *pad_replicate(const FImg *s, int r){
    int pw=s->w+2*r, ph=s->h+2*r;
    double *out=(double*)calloc(pw*ph,sizeof(double));
    #define PO(y,x) out[(y)*pw+(x)]
    #define PS(y,x) s->data[(y)*s->w+(x)]
    for(int y=0;y<s->h;y++)
        for(int x=0;x<s->w;x++) PO(y+r,x+r)=PS(y,x);
    for(int i=0;i<r;i++)
        for(int x=0;x<s->w;x++){
            PO(i,x+r)=PS(0,x); PO(s->h+r+i,x+r)=PS(s->h-1,x);
        }
    for(int y=0;y<ph;y++)
        for(int j=0;j<r;j++){
            PO(y,j)=PO(y,r); PO(y,s->w+r+j)=PO(y,s->w+r-1);
        }
    #undef PO
    #undef PS
    return out;
}

/* -- Convolution 2D manuelle (pixel par pixel) -- */
static FImg conv2_manual(const FImg *s, const double *kern, int kh, int kw){
    int r=(kh>kw?kh:kw)/2;
    int pw=s->w+2*r;
    double *pad=pad_replicate(s,r);
    FImg d=fimg_alloc(s->w,s->h);
    for(int y=0;y<s->h;y++)
        for(int x=0;x<s->w;x++){
            double sum=0.0;
            for(int ky=0;ky<kh;ky++)
                for(int kx=0;kx<kw;kx++)
                    sum += kern[ky*kw+kx] * pad[(y+ky)*pw+(x+kx)];
            P(d,y,x)=sum;
        }
    free(pad);
    return d;
}

/* -- Gradient magnitude (deux noyaux) -- */
static FImg grad_magnitude(const FImg *f,
                            const double *hx, const double *hy,
                            int kh, int kw)
{
    FImg Gx=conv2_manual(f,hx,kh,kw);
    FImg Gy=conv2_manual(f,hy,kh,kw);
    FImg dst=fimg_alloc(f->w,f->h);
    int n=f->w*f->h;
    for(int i=0;i<n;i++)
        dst.data[i]=sqrt(Gx.data[i]*Gx.data[i]+Gy.data[i]*Gy.data[i]);
    fimg_normalize(&dst);
    fimg_free(&Gx); fimg_free(&Gy);
    return dst;
}

/* -- Morphologie (erosion/dilatation manuelles) -- */
static FImg morph_erode_manual(const FImg *s, int r){
    int sz=2*r+1, pw=s->w+2*r;
    double *pad=pad_replicate(s,r);
    FImg d=fimg_alloc(s->w,s->h);
    for(int y=0;y<s->h;y++)
        for(int x=0;x<s->w;x++){
            double mn=1e9;
            for(int ky=0;ky<sz;ky++)
                for(int kx=0;kx<sz;kx++){
                    double v=pad[(y+ky)*pw+(x+kx)];
                    if(v<mn) mn=v;
                }
            P(d,y,x)=mn;
        }
    free(pad); return d;
}

static FImg morph_dilate_manual(const FImg *s, int r){
    int sz=2*r+1, pw=s->w+2*r;
    double *pad=pad_replicate(s,r);
    FImg d=fimg_alloc(s->w,s->h);
    for(int y=0;y<s->h;y++)
        for(int x=0;x<s->w;x++){
            double mx=-1e9;
            for(int ky=0;ky<sz;ky++)
                for(int kx=0;kx<sz;kx++){
                    double v=pad[(y+ky)*pw+(x+kx)];
                    if(v>mx) mx=v;
                }
            P(d,y,x)=mx;
        }
    free(pad); return d;
}

/* -- FFT 1D Cooley-Tukey (codee manuellement) -- */
#define PI 3.14159265358979323846

typedef struct { double r, i; } Cx;
static Cx cx_mul(Cx a, Cx b){ Cx c; c.r=a.r*b.r-a.i*b.i; c.i=a.r*b.i+a.i*b.r; return c; }
static Cx cx_add(Cx a, Cx b){ Cx c; c.r=a.r+b.r; c.i=a.i+b.i; return c; }
static Cx cx_sub(Cx a, Cx b){ Cx c; c.r=a.r-b.r; c.i=a.i-b.i; return c; }

static void fft1d_manual(Cx *a, int n, int inv){
    /* Bit-reversal permutation */
    for(int i=1,j=0;i<n;i++){
        int bit=n>>1;
        for(;j&bit;bit>>=1) j^=bit;
        j^=bit;
        if(i<j){ Cx t=a[i]; a[i]=a[j]; a[j]=t; }
    }
    /* Butterfly passes */
    for(int len=2;len<=n;len<<=1){
        double ang=2.0*PI/len*(inv?-1:1);
        Cx wlen; wlen.r=cos(ang); wlen.i=sin(ang);
        for(int i=0;i<n;i+=len){
            Cx w; w.r=1.0; w.i=0.0;
            for(int j=0;j<len/2;j++){
                Cx u=a[i+j];
                Cx v=cx_mul(a[i+j+len/2],w);
                a[i+j]        =cx_add(u,v);
                a[i+j+len/2]  =cx_sub(u,v);
                w=cx_mul(w,wlen);
            }
        }
    }
    if(inv) for(int i=0;i<n;i++){ a[i].r/=n; a[i].i/=n; }
}

static int next_pow2_manual(int n){ int p=1; while(p<n)p<<=1; return p; }

/* FFT 2D avec fftshift - codage manuel complet */
static Cx *fft2d_shift_manual(const FImg *g, int *fw, int *fh){
    *fw=next_pow2_manual(g->w);
    *fh=next_pow2_manual(g->h);
    Cx *F=(Cx*)calloc((*fw)*(*fh),sizeof(Cx));
    /* Copier image dans tableau complexe */
    for(int y=0;y<g->h;y++)
        for(int x=0;x<g->w;x++)
            F[y*(*fw)+x].r=P(*g,y,x);
    /* FFT ligne par ligne */
    int sz=(*fw>*fh?*fw:*fh);
    Cx *tmp=(Cx*)malloc(sz*sizeof(Cx));
    for(int y=0;y<*fh;y++){
        memcpy(tmp,F+y*(*fw),(*fw)*sizeof(Cx));
        fft1d_manual(tmp,*fw,0);
        memcpy(F+y*(*fw),tmp,(*fw)*sizeof(Cx));
    }
    /* FFT colonne par colonne */
    for(int x=0;x<*fw;x++){
        for(int y=0;y<*fh;y++) tmp[y]=F[y*(*fw)+x];
        fft1d_manual(tmp,*fh,0);
        for(int y=0;y<*fh;y++) F[y*(*fw)+x]=tmp[y];
    }
    free(tmp);
    /* fftshift manuel : decaler les quadrants */
    int hy=(*fh)/2, hx=(*fw)/2;
    Cx *Fs=(Cx*)malloc((*fw)*(*fh)*sizeof(Cx));
    for(int y=0;y<*fh;y++)
        for(int x=0;x<*fw;x++)
            Fs[((y+hy)%(*fh))*(*fw)+(x+hx)%(*fw)]=F[y*(*fw)+x];
    free(F);
    return Fs;
}

/* IFFT 2D avec ifftshift */
static FImg ifft2d_shift_manual(Cx *F, int fw, int fh, int ow, int oh){
    int hy=fh/2, hx=fw/2;
    /* ifftshift */
    Cx *Fu=(Cx*)malloc(fw*fh*sizeof(Cx));
    for(int y=0;y<fh;y++)
        for(int x=0;x<fw;x++)
            Fu[((y+hy)%fh)*fw+(x+hx)%fw]=F[y*fw+x];
    int sz=(fw>fh?fw:fh);
    Cx *tmp=(Cx*)malloc(sz*sizeof(Cx));
    /* IFFT lignes */
    for(int y=0;y<fh;y++){
        memcpy(tmp,Fu+y*fw,fw*sizeof(Cx));
        fft1d_manual(tmp,fw,1);
        memcpy(Fu+y*fw,tmp,fw*sizeof(Cx));
    }
    /* IFFT colonnes */
    for(int x=0;x<fw;x++){
        for(int y=0;y<fh;y++) tmp[y]=Fu[y*fw+x];
        fft1d_manual(tmp,fh,1);
        for(int y=0;y<fh;y++) Fu[y*fw+x]=tmp[y];
    }
    free(tmp);
    /* Extraire la partie reelle */
    FImg dst=fimg_alloc(ow,oh);
    for(int y=0;y<oh;y++)
        for(int x=0;x<ow;x++)
            P(dst,y,x)=Fu[y*fw+x].r;
    free(Fu);
    return dst;
}

/* Application d'un filtre frequentiel (masque H(d)) */
typedef double (*HFunc)(double d, double p1, double p2);

static FImg freq_filter_manual(const FImg *f, HFunc H, double p1, double p2){
    int fw,fh;
    Cx *F=fft2d_shift_manual(f,&fw,&fh);
    /* Appliquer le masque frequentiel pixel par pixel */
    for(int y=0;y<fh;y++)
        for(int x=0;x<fw;x++){
            double dx=x-fw/2.0, dy=y-fh/2.0;
            double d=sqrt(dx*dx+dy*dy);
            double h=H(d,p1,p2);
            F[y*fw+x].r*=h; F[y*fw+x].i*=h;
        }
    FImg dst=ifft2d_shift_manual(F,fw,fh,f->w,f->h);
    free(F);
    fimg_normalize(&dst);
    return dst;
}

/* Masques frequentiels codes manuellement */
static double H_pb_ideal (double d,double D0,double n_){(void)n_; return d<=D0?1.0:0.0;}
static double H_ph_ideal (double d,double D0,double n_){(void)n_; return d>D0?1.0:0.0;}
static double H_pb_butt  (double d,double D0,double n_){return 1.0/(1.0+pow(d/D0,2.0*n_));}
static double H_ph_butt  (double d,double D0,double n_){return 1.0-1.0/(1.0+pow(d/D0,2.0*n_));}
static double H_rehausse (double d,double D0,double k){
    double hpb=1.0/(1.0+pow(d/D0,4.0)); return 1.0+k*(1.0-hpb);}
static double H_pb_bande (double d,double D1,double D2){return(d>=D1&&d<=D2)?1.0:0.0;}
static double H_rej_bande(double d,double D1,double D2){return(d>=D1&&d<=D2)?0.0:1.0;}

/* Filtre LoG (Marr-Hildreth) - noyau et zero-crossing manuels */
static FImg log_filter_manual(const FImg *f, double sigma, double seuil){
    int rr=(int)ceil(3.0*sigma), kn=2*rr+1;
    double *kern=(double*)malloc(kn*kn*sizeof(double));
    double sk=0.0;
    /* Construction manuelle du noyau LoG */
    for(int ky=-rr;ky<=rr;ky++)
        for(int kx=-rr;kx<=rr;kx++){
            double r2=(double)(ky*ky+kx*kx);
            kern[(ky+rr)*kn+(kx+rr)]=(r2-2.0*sigma*sigma)/pow(sigma,4.0)
                                     *exp(-r2/(2.0*sigma*sigma));
            sk+=kern[(ky+rr)*kn+(kx+rr)];
        }
    double mk=sk/(kn*kn);
    for(int i=0;i<kn*kn;i++) kern[i]-=mk;
    FImg ilog=conv2_manual(f,kern,kn,kn); free(kern);
    /* Detection des passages a zero (manuel) */
    FImg dst=fimg_alloc(f->w,f->h);
    for(int y=1;y<f->h-1;y++)
        for(int x=1;x<f->w-1;x++){
            double mx=-1e9,mn=1e9;
            for(int ky=-1;ky<=1;ky++)
                for(int kx=-1;kx<=1;kx++){
                    double v=P(ilog,y+ky,x+kx);
                    if(v>mx) mx=v; if(v<mn) mn=v;
                }
            P(dst,y,x)=(mx>seuil&&mn<-seuil)?1.0:0.0;
        }
    fimg_free(&ilog);
    return dst;
}

/* Lissage gaussien manuel */
static FImg gauss_smooth_manual(const FImg *f, double sigma){
    int rr=(int)ceil(3.0*sigma), kn=2*rr+1;
    double *hG=(double*)malloc(kn*kn*sizeof(double)); double s=0.0;
    /* Construction manuelle du noyau gaussien */
    for(int ky=-rr;ky<=rr;ky++)
        for(int kx=-rr;kx<=rr;kx++){
            double v=exp(-(ky*ky+kx*kx)/(2.0*sigma*sigma));
            hG[(ky+rr)*kn+(kx+rr)]=v; s+=v;
        }
    for(int i=0;i<kn*kn;i++) hG[i]/=s;
    FImg r=conv2_manual(f,hG,kn,kn); free(hG);
    return r;
}

/* Tri (selection sort) pour filtre median */
static void selection_sort(double *a, int n){
    for(int i=0;i<n-1;i++){
        int minj=i;
        for(int j=i+1;j<n;j++) if(a[j]<a[minj]) minj=j;
        double t=a[i]; a[i]=a[minj]; a[minj]=t;
    }
}

/* Generateur normal Box-Muller (manuel) */
static double randn_manual(void){
    double u=(rand()+1.0)/(RAND_MAX+2.0);
    double v=(rand()+1.0)/(RAND_MAX+2.0);
    return sqrt(-2.0*log(u))*cos(2.0*PI*v);
}

/* ============================================================
   OPERATIONS
============================================================ */

/* -- FICHIER -- */
static void op_ouvrir(void){
    OPENFILENAMEW ofn={0};
    wchar_t wpath[MAX_PATH]=L"";
    ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=g_hwnd;
    ofn.lpstrFilter=L"Images\0*.bmp;*.jpg;*.jpeg;*.png;*.gif\0Tous\0*.*\0";
    ofn.lpstrFile=wpath; ofn.nMaxFile=MAX_PATH;
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(!GetOpenFileNameW(&ofn)) return;
    FImg loaded=load_any(wpath);
    if(!loaded.data){ MessageBoxA(g_hwnd,"Impossible de charger l'image.","Erreur",MB_ICONERROR); return; }
    fimg_free(&g_orig); g_orig=loaded; g_has_orig=1;
    if(g_bmp_orig){ DeleteObject(g_bmp_orig); g_bmp_orig=NULL; }
    g_bmp_orig=fimg_to_hbitmap(&g_orig);
    fimg_free(&g_trt); g_has_trt=0;
    if(g_bmp_trt){ DeleteObject(g_bmp_trt); g_bmp_trt=NULL; }
    WideCharToMultiByte(CP_ACP,0,wpath,-1,g_orig_path,MAX_PATH,NULL,NULL);
    char msg[256]; snprintf(msg,sizeof(msg),"Image chargee : %dx%d px",g_orig.w,g_orig.h);
    set_status(msg); refresh();
}

static void op_enregistrer(void){
    if(!g_has_trt){ MessageBoxA(g_hwnd,"Aucune image traitee.","Erreur",MB_ICONWARNING); return; }
    OPENFILENAMEA ofn={0};
    char path[MAX_PATH]="image_traitee.bmp";
    ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=g_hwnd;
    ofn.lpstrFilter="BMP\0*.bmp\0"; ofn.lpstrFile=path; ofn.nMaxFile=MAX_PATH;
    ofn.lpstrDefExt="bmp"; ofn.Flags=OFN_OVERWRITEPROMPT;
    if(!GetSaveFileNameA(&ofn)) return;
    save_bmp(path,&g_trt); set_status("Image enregistree.");
}

/* -- OPERATIONS PONCTUELLES (calculs manuels pixel par pixel) -- */
static void op_contraste(void){
    if(!check_img()) return;
    int n=g_orig.w*g_orig.h;
    double mn=g_orig.data[0],mx=g_orig.data[0];
    for(int i=1;i<n;i++){
        if(g_orig.data[i]<mn) mn=g_orig.data[i];
        if(g_orig.data[i]>mx) mx=g_orig.data[i];
    }
    Param p[2]={{"Valeur minimale (0-1) :",mn,0,""},{"Valeur maximale (0-1) :",mx,0,""}};
    if(!ask_params(g_hwnd,"Ajustement du contraste",p,2)) return;
    double lo=p[0].result, hi=p[1].result;
    if(hi<=lo){ MessageBoxA(g_hwnd,"Max doit etre > Min","Erreur",MB_ICONWARNING); return; }
    FImg dst=fimg_clone(&g_orig);
    /* Etirement linéaire du contraste : pixel par pixel */
    for(int i=0;i<n;i++) dst.data[i]=dclamp((dst.data[i]-lo)/(hi-lo));
    show_trt(dst,"Contraste ajuste");
}

static void op_histogramme(void){
    if(!check_img()) return;
    /* Calcul de l'histogramme pixel par pixel */
    int hist[256]={0};
    int n=g_orig.w*g_orig.h;
    for(int i=0;i<n;i++){
        int v=(int)(dclamp(g_orig.data[i])*255.0);
        hist[v<255?v:255]++;
    }
    int mh=0; for(int i=0;i<256;i++) if(hist[i]>mh) mh=hist[i];
    int HW=512, HH=200;
    FImg hi_img=fimg_alloc(HW,HH);
    for(int i=0;i<HW*HH;i++) hi_img.data[i]=0.95;
    for(int x=0;x<256;x++){
        int bh=mh>0?(int)((double)hist[x]/mh*(HH-10)):0;
        for(int y=HH-bh;y<HH;y++){
            if(x*2<HW)   P(hi_img,y,x*2)  =0.18;
            if(x*2+1<HW) P(hi_img,y,x*2+1)=0.18;
        }
    }
    show_trt(hi_img,"Histogramme");
}

static void op_decalage(void){
    if(!check_img()) return;
    Param p[1]={{"Valeur additive :",0.1,0,""}};
    if(!ask_params(g_hwnd,"Decalage Additif",p,1)) return;
    double v=p[0].result; int n=g_orig.w*g_orig.h;
    FImg dst=fimg_clone(&g_orig);
    for(int i=0;i<n;i++) dst.data[i]=dclamp(dst.data[i]+v);
    char msg[64]; snprintf(msg,sizeof(msg),"Decalage Additif = %g",v);
    show_trt(dst,msg);
}

static void op_inversion(void){
    if(!check_img()) return;
    int n=g_orig.w*g_orig.h; FImg dst=fimg_clone(&g_orig);
    /* Inversion : I_out = 1 - I_in */
    for(int i=0;i<n;i++) dst.data[i]=1.0-dst.data[i];
    show_trt(dst,"Inversion (Negatif)");
}

static void op_seuillage(void){
    if(!check_img()) return;
    Param p[1]={{"Seuil (0 a 1) :",0.5,0,""}};
    if(!ask_params(g_hwnd,"Seuillage",p,1)) return;
    double s=p[0].result; int n=g_orig.w*g_orig.h; FImg dst=fimg_clone(&g_orig);
    for(int i=0;i<n;i++) dst.data[i]=(dst.data[i]>=s)?1.0:0.0;
    char msg[64]; snprintf(msg,sizeof(msg),"Seuillage (seuil=%g)",s);
    show_trt(dst,msg);
}

static void op_echelle(void){
    if(!check_img()) return;
    Param p[1]={{"Facteur multiplicatif :",1.5,0,""}};
    if(!ask_params(g_hwnd,"Mise a l'echelle",p,1)) return;
    double fv=p[0].result; int n=g_orig.w*g_orig.h; FImg dst=fimg_clone(&g_orig);
    for(int i=0;i<n;i++) dst.data[i]=dclamp(dst.data[i]*fv);
    char msg[64]; snprintf(msg,sizeof(msg),"Echelle x%g",fv);
    show_trt(dst,msg);
}

/* -- BRUIT (generation manuelle Box-Muller) -- */
static void op_bruit_gauss(void){
    if(!check_img()) return;
    Param p[2]={{"Moyenne :",0,0,""},{"Variance :",0.01,0,""}};
    if(!ask_params(g_hwnd,"Bruit Gaussien",p,2)) return;
    double mu=p[0].result, sig=p[1].result;
    int n=g_orig.w*g_orig.h; FImg dst=fimg_clone(&g_orig);
    /* Ajout de bruit gaussien pixel par pixel */
    for(int i=0;i<n;i++) dst.data[i]=dclamp(dst.data[i]+mu+sqrt(sig)*randn_manual());
    char msg[64]; snprintf(msg,sizeof(msg),"Bruit Gaussien (m=%g,v=%g)",mu,sig);
    show_trt(dst,msg);
}

static void op_bruit_sp(void){
    if(!check_img()) return;
    Param p[1]={{"Densite (0-1) :",0.05,0,""}};
    if(!ask_params(g_hwnd,"Bruit Poivre et Sel",p,1)) return;
    double dens=p[0].result; int n=g_orig.w*g_orig.h; FImg dst=fimg_clone(&g_orig);
    int nb=(int)(dens/2*n);
    /* Bruit poivre (0) et sel (1) aleatoire */
    for(int k=0;k<nb;k++) dst.data[rand()%n]=0.0;
    for(int k=0;k<nb;k++) dst.data[rand()%n]=1.0;
    char msg[64]; snprintf(msg,sizeof(msg),"Bruit Poivre & Sel (d=%g)",dens);
    show_trt(dst,msg);
}

/* -- FILTRES PASSE-BAS (convolution manuelle) -- */
static void op_moy33(void){
    if(!check_img()) return;
    /* Noyau moyenneur 3x3 : tous les coefficients = 1/9 */
    double k[9]; for(int i=0;i<9;i++) k[i]=1.0/9.0;
    FImg dst=conv2_manual(&g_orig,k,3,3); fimg_clip(&dst);
    show_trt(dst,"Filtre Moyenneur 3x3");
}

static void op_moy55(void){
    if(!check_img()) return;
    double k[25]; for(int i=0;i<25;i++) k[i]=1.0/25.0;
    FImg dst=conv2_manual(&g_orig,k,5,5); fimg_clip(&dst);
    show_trt(dst,"Filtre Moyenneur 5x5");
}

static void op_gauss33(void){
    if(!check_img()) return;
    /* Noyau gaussien 3x3 (approximation binomiale) */
    double k[]={1,2,1,2,4,2,1,2,1}; double s=0;
    for(int i=0;i<9;i++) s+=k[i]; for(int i=0;i<9;i++) k[i]/=s;
    FImg dst=conv2_manual(&g_orig,k,3,3); fimg_clip(&dst);
    show_trt(dst,"Filtre Gaussien 3x3");
}

static void op_gauss55(void){
    if(!check_img()) return;
    /* Noyau gaussien 5x5 */
    double k[]={1,4,7,4,1,4,16,26,16,4,7,26,41,26,7,4,16,26,16,4,1,4,7,4,1};
    double s=0; for(int i=0;i<25;i++) s+=k[i]; for(int i=0;i<25;i++) k[i]/=s;
    FImg dst=conv2_manual(&g_orig,k,5,5); fimg_clip(&dst);
    show_trt(dst,"Filtre Gaussien 5x5");
}

static void op_conique(void){
    if(!check_img()) return;
    /* Noyau conique 5x5 */
    double k[]={1,2,3,2,1,2,4,6,4,2,3,6,9,6,3,2,4,6,4,2,1,2,3,2,1};
    double s=0; for(int i=0;i<25;i++) s+=k[i]; for(int i=0;i<25;i++) k[i]/=s;
    FImg dst=conv2_manual(&g_orig,k,5,5); fimg_clip(&dst);
    show_trt(dst,"Filtre Conique 5x5");
}

static void op_median(void){
    if(!check_img()) return;
    Param p[1]={{"Taille voisinage (ex:3) :",3,0,""}};
    if(!ask_params(g_hwnd,"Filtre Median",p,1)) return;
    int n=(int)p[0].result; if(n<1)n=3;
    int r=n/2, pw=g_orig.w+2*r;
    double *pad=pad_replicate(&g_orig,r);
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    double *win=(double*)malloc(n*n*sizeof(double));
    /* Filtre median : tri du voisinage pixel par pixel */
    for(int y=0;y<g_orig.h;y++)
        for(int x=0;x<g_orig.w;x++){
            int k=0;
            for(int ky=0;ky<n;ky++)
                for(int kx=0;kx<n;kx++)
                    win[k++]=pad[(y+ky)*pw+(x+kx)];
            selection_sort(win,n*n);   /* tri manuel */
            P(dst,y,x)=win[n*n/2];
        }
    free(win); free(pad);
    char msg[64]; snprintf(msg,sizeof(msg),"Filtre Median %dx%d",n,n);
    show_trt(dst,msg);
}

static void op_adaptatif(void){
    if(!check_img()) return;
    Param p[1]={{"Taille voisinage (ex:5) :",5,0,""}};
    if(!ask_params(g_hwnd,"Filtre Adaptatif Wiener",p,1)) return;
    int n=(int)p[0].result; if(n<1)n=5;
    int r=n/2, pw=g_orig.w+2*r, tot=g_orig.w*g_orig.h;
    double *pad=pad_replicate(&g_orig,r);
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    /* Calcul de la variance globale */
    double mg=0.0;
    for(int i=0;i<tot;i++) mg+=g_orig.data[i]; mg/=tot;
    double vg=0.0;
    for(int i=0;i<tot;i++) vg+=(g_orig.data[i]-mg)*(g_orig.data[i]-mg); vg/=tot;
    /* Filtre Wiener adaptatif pixel par pixel */
    for(int y=0;y<g_orig.h;y++)
        for(int x=0;x<g_orig.w;x++){
            double mu=0.0,vl=0.0; int cnt=n*n;
            for(int ky=0;ky<n;ky++) for(int kx=0;kx<n;kx++) mu+=pad[(y+ky)*pw+(x+kx)];
            mu/=cnt;
            for(int ky=0;ky<n;ky++) for(int kx=0;kx<n;kx++){
                double dv=pad[(y+ky)*pw+(x+kx)]-mu; vl+=dv*dv;
            }
            vl/=cnt;
            P(dst,y,x)=vl<=vg?mu:mu+(vl-vg)/vl*(P(g_orig,y,x)-mu);
        }
    fimg_clip(&dst); free(pad);
    char msg[64]; snprintf(msg,sizeof(msg),"Filtre Wiener %dx%d",n,n);
    show_trt(dst,msg);
}

/* -- FILTRES PASSE-HAUT (noyaux codes manuellement) -- */
static void op_gradient(void){
    if(!check_img()) return;
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    /* Gradient : differences finies pixel par pixel */
    for(int y=0;y<g_orig.h;y++)
        for(int x=0;x<g_orig.w;x++){
            double gx=(x+1<g_orig.w?P(g_orig,y,x+1):P(g_orig,y,x))
                     -(x-1>=0     ?P(g_orig,y,x-1):P(g_orig,y,x));
            double gy=(y+1<g_orig.h?P(g_orig,y+1,x):P(g_orig,y,x))
                     -(y-1>=0     ?P(g_orig,y-1,x):P(g_orig,y,x));
            P(dst,y,x)=sqrt(gx*gx+gy*gy)*0.5;
        }
    fimg_normalize(&dst);
    show_trt(dst,"Gradient (magnitude)");
}

static void op_sobel(void){
    if(!check_img()) return;
    /* Masques Sobel codes manuellement */
    double hx[]={-1,0,1,-2,0,2,-1,0,1};
    double hy[]={-1,-2,-1,0,0,0,1,2,1};
    show_trt(grad_magnitude(&g_orig,hx,hy,3,3),"Filtre Sobel");
}

static void op_prewitt(void){
    if(!check_img()) return;
    /* Masques Prewitt codes manuellement */
    double hx[]={-1,0,1,-1,0,1,-1,0,1};
    double hy[]={-1,-1,-1,0,0,0,1,1,1};
    show_trt(grad_magnitude(&g_orig,hx,hy,3,3),"Filtre Prewitt");
}

static void op_roberts(void){
    if(!check_img()) return;
    /* Masques Roberts codes manuellement */
    double hx[]={1,0,0,-1};
    double hy[]={0,1,-1,0};
    show_trt(grad_magnitude(&g_orig,hx,hy,2,2),"Filtre Roberts");
}

static void op_laplacien(void){
    if(!check_img()) return;
    Param p[1]={{"Alpha (0 a 1) :",0,0,""}};
    if(!ask_params(g_hwnd,"Filtre Laplacien",p,1)) return;
    double a=p[0].result; if(a<0)a=0; if(a>1)a=1;
    /* Noyau Laplacien construit manuellement selon alpha */
    double h[]={a/4,(1-a)/4,a/4,(1-a)/4,-1,(1-a)/4,a/4,(1-a)/4,a/4};
    FImg dst=conv2_manual(&g_orig,h,3,3); fimg_normalize(&dst);
    char msg[64]; snprintf(msg,sizeof(msg),"Laplacien (alpha=%g)",a);
    show_trt(dst,msg);
}

static void op_kirsch(void){
    if(!check_img()) return;
    /* 8 masques Kirsch codes manuellement */
    static const double masks[8][9]={
        {-3,-3,5,-3,0,5,-3,-3,5},{-3,5,5,-3,0,5,-3,-3,-3},
        {5,5,5,-3,0,-3,-3,-3,-3},{5,5,-3,5,0,-3,-3,-3,-3},
        {5,-3,-3,5,0,-3,5,-3,-3},{-3,-3,-3,5,0,-3,5,5,-3},
        {-3,-3,-3,-3,0,-3,5,5,5},{-3,-3,-3,-3,0,5,-3,5,5}
    };
    int n=g_orig.w*g_orig.h;
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    for(int i=0;i<n;i++) dst.data[i]=0;
    /* Prendre le maximum sur les 8 directions */
    for(int k=0;k<8;k++){
        FImg r=conv2_manual(&g_orig,masks[k],3,3);
        for(int i=0;i<n;i++){
            double v=fabs(r.data[i]);
            if(v>dst.data[i]) dst.data[i]=v;
        }
        fimg_free(&r);
    }
    fimg_normalize(&dst);
    show_trt(dst,"Filtre Kirsch");
}

static void op_marr(void){
    if(!check_img()) return;
    Param p[2]={{"Sigma (ex:2) :",2,0,""},{"Seuil (ex:0.003) :",0.003,0,""}};
    if(!ask_params(g_hwnd,"Marr-Hildreth",p,2)) return;
    FImg dst=log_filter_manual(&g_orig,p[0].result,p[1].result);
    char msg[64]; snprintf(msg,sizeof(msg),"Marr-Hildreth (sigma=%g)",p[0].result);
    show_trt(dst,msg);
}

static void op_marr_sobel(void){
    if(!check_img()) return;
    double hx[]={-1,0,1,-2,0,2,-1,0,1};
    double hy[]={-1,-2,-1,0,0,0,1,2,1};
    FImg sobel_img=grad_magnitude(&g_orig,hx,hy,3,3);
    fimg_free(&g_orig); g_orig=sobel_img;
    if(g_bmp_orig){ DeleteObject(g_bmp_orig); g_bmp_orig=NULL; }
    g_bmp_orig=fimg_to_hbitmap(&g_orig);
    FImg mh=log_filter_manual(&g_orig,2.0,0.003);
    show_trt(mh,"Marr-Hildreth vs Sobel");
}

static void op_canny(void){
    if(!check_img()) return;
    Param p[3]={{"Seuil bas (0-1) :",0.1,0,""},
                {"Seuil haut (0-1) :",0.3,0,""},
                {"Sigma :",1.0,0,""}};
    if(!ask_params(g_hwnd,"Detecteur de Canny",p,3)) return;
    double tBas=p[0].result, tHaut=p[1].result, sig=p[2].result;

    /* Etape 1 : lissage gaussien manuel */
    FImg imgS=gauss_smooth_manual(&g_orig,sig);

    /* Etape 2 : gradient Sobel manuel */
    double hx[]={-1,0,1,-2,0,2,-1,0,1};
    double hy[]={-1,-2,-1,0,0,0,1,2,1};
    FImg Gx=conv2_manual(&imgS,hx,3,3), Gy=conv2_manual(&imgS,hy,3,3);
    fimg_free(&imgS);
    int H=g_orig.h, W=g_orig.w, nn=H*W;
    double *mag=(double*)malloc(nn*sizeof(double));
    double *ang=(double*)malloc(nn*sizeof(double));
    double mn=1e9, mx=-1e9;
    for(int i=0;i<nn;i++){
        mag[i]=sqrt(Gx.data[i]*Gx.data[i]+Gy.data[i]*Gy.data[i]);
        double a=atan2(Gy.data[i],Gx.data[i])*180.0/PI;
        ang[i]=a<0?a+180.0:a;
        if(mag[i]<mn) mn=mag[i]; if(mag[i]>mx) mx=mag[i];
    }
    if(mx>mn) for(int i=0;i<nn;i++) mag[i]=(mag[i]-mn)/(mx-mn);
    fimg_free(&Gx); fimg_free(&Gy);

    /* Etape 3 : suppression des non-maxima (manuel) */
    double *nms=(double*)calloc(nn,sizeof(double));
    for(int y=1;y<H-1;y++) for(int x=1;x<W-1;x++){
        double a=ang[y*W+x], m=mag[y*W+x], v1,v2;
        if((a>=0&&a<22.5)||(a>=157.5)){v1=mag[y*W+x+1]; v2=mag[y*W+x-1];}
        else if(a>=22.5&&a<67.5){v1=mag[(y-1)*W+x+1]; v2=mag[(y+1)*W+x-1];}
        else if(a>=67.5&&a<112.5){v1=mag[(y-1)*W+x]; v2=mag[(y+1)*W+x];}
        else{v1=mag[(y-1)*W+x-1]; v2=mag[(y+1)*W+x+1];}
        if(m>=v1&&m>=v2) nms[y*W+x]=m;
    }
    free(mag); free(ang);

    /* Etape 4 : double seuillage + hystérésis (manuel) */
    FImg dst=fimg_alloc(W,H);
    for(int i=0;i<nn;i++) dst.data[i]=(nms[i]>=tHaut)?1.0:0.0;
    for(int y=1;y<H-1;y++) for(int x=1;x<W-1;x++){
        if(nms[y*W+x]>=tBas && nms[y*W+x]<tHaut){
            int ok=0;
            for(int ky=-1;ky<=1&&!ok;ky++)
                for(int kx=-1;kx<=1&&!ok;kx++)
                    if(dst.data[(y+ky)*W+(x+kx)]>=1.0) ok=1;
            if(ok) dst.data[y*W+x]=1.0;
        }
    }
    free(nms);
    char msg[80]; snprintf(msg,sizeof(msg),"Canny (tb=%g,th=%g,sig=%g)",tBas,tHaut,sig);
    show_trt(dst,msg);
}

/* -- FILTRAGE FREQUENTIEL (FFT manuelle) -- */
static void op_pb_ideal(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon D0 :",30,0,""}};
    if(!ask_params(g_hwnd,"Passe-Bas Ideal",p,1)) return;
    char msg[64]; snprintf(msg,sizeof(msg),"PB Ideal (D0=%g)",p[0].result);
    show_trt(freq_filter_manual(&g_orig,H_pb_ideal,p[0].result,0),msg);
}
static void op_pb_butt(void){
    if(!check_img()) return;
    Param p[2]={{"Rayon D0 :",30,0,""},{"Ordre n :",2,0,""}};
    if(!ask_params(g_hwnd,"PB Butterworth",p,2)) return;
    char msg[64]; snprintf(msg,sizeof(msg),"PB Butterworth (D0=%g,n=%g)",p[0].result,p[1].result);
    show_trt(freq_filter_manual(&g_orig,H_pb_butt,p[0].result,p[1].result),msg);
}
static void op_ph_ideal(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon D0 :",30,0,""}};
    if(!ask_params(g_hwnd,"Passe-Haut Ideal",p,1)) return;
    char msg[64]; snprintf(msg,sizeof(msg),"PH Ideal (D0=%g)",p[0].result);
    show_trt(freq_filter_manual(&g_orig,H_ph_ideal,p[0].result,0),msg);
}
static void op_ph_butt(void){
    if(!check_img()) return;
    Param p[2]={{"Rayon D0 :",30,0,""},{"Ordre n :",2,0,""}};
    if(!ask_params(g_hwnd,"PH Butterworth",p,2)) return;
    char msg[64]; snprintf(msg,sizeof(msg),"PH Butterworth (D0=%g,n=%g)",p[0].result,p[1].result);
    show_trt(freq_filter_manual(&g_orig,H_ph_butt,p[0].result,p[1].result),msg);
}
static void op_rehausse(void){
    if(!check_img()) return;
    Param p[2]={{"D0 :",30,0,""},{"Facteur k :",1.5,0,""}};
    if(!ask_params(g_hwnd,"Rehaussement des HF",p,2)) return;
    char msg[64]; snprintf(msg,sizeof(msg),"Rehaussement HF (k=%g)",p[1].result);
    show_trt(freq_filter_manual(&g_orig,H_rehausse,p[0].result,p[1].result),msg);
}
static void op_passe_bande(void){
    if(!check_img()) return;
    Param p[2]={{"D1 (inf) :",20,0,""},{"D2 (sup) :",60,0,""}};
    if(!ask_params(g_hwnd,"Filtre Passe-Bande",p,2)) return;
    if(p[0].result>=p[1].result){ MessageBoxA(g_hwnd,"D1 doit etre < D2","Erreur",MB_ICONWARNING); return; }
    char msg[64]; snprintf(msg,sizeof(msg),"Passe-Bande [%g,%g]",p[0].result,p[1].result);
    show_trt(freq_filter_manual(&g_orig,H_pb_bande,p[0].result,p[1].result),msg);
}
static void op_spectral(void){
    if(!check_img()) return;
    int fw,fh;
    /* Calcul du spectre : log(1+|F|) pixel par pixel */
    Cx *F=fft2d_shift_manual(&g_orig,&fw,&fh);
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    for(int y=0;y<g_orig.h;y++)
        for(int x=0;x<g_orig.w;x++){
            double re=F[y*fw+x].r, im=F[y*fw+x].i;
            P(dst,y,x)=log(1.0+sqrt(re*re+im*im));
        }
    free(F); fimg_normalize(&dst);
    show_trt(dst,"Spectre de Fourier (log)");
}
static void op_rejet_bande(void){
    if(!check_img()) return;
    Param p[2]={{"D1 (inf) :",20,0,""},{"D2 (sup) :",60,0,""}};
    if(!ask_params(g_hwnd,"Filtre Rejet de Bande",p,2)) return;
    if(p[0].result>=p[1].result){ MessageBoxA(g_hwnd,"D1 doit etre < D2","Erreur",MB_ICONWARNING); return; }
    char msg[64]; snprintf(msg,sizeof(msg),"Rejet de Bande [%g,%g]",p[0].result,p[1].result);
    show_trt(freq_filter_manual(&g_orig,H_rej_bande,p[0].result,p[1].result),msg);
}
static void op_homomorph(void){
    if(!check_img()) return;
    Param p[4]={{"gammaL (< 1) :",0.5,0,""},{"gammaH (> 1) :",2.0,0,""},
                {"D0 :",30,0,""},{"c :",1,0,""}};
    if(!ask_params(g_hwnd,"Filtre Homomorphique",p,4)) return;
    double gL=p[0].result, gH=p[1].result, D0=p[2].result, c=p[3].result;
    int n=g_orig.w*g_orig.h;
    /* log(1+img) manuel */
    FImg flog=fimg_clone(&g_orig);
    for(int i=0;i<n;i++) flog.data[i]=log(1.0+flog.data[i]);
    /* FFT manuelle */
    int fw,fh;
    Cx *F=fft2d_shift_manual(&flog,&fw,&fh); fimg_free(&flog);
    /* Filtre homomorphique pixel par pixel dans le domaine frequentiel */
    for(int y=0;y<fh;y++)
        for(int x=0;x<fw;x++){
            double dx=x-fw/2.0, dy=y-fh/2.0, d=sqrt(dx*dx+dy*dy);
            double H=(gH-gL)*(1.0-exp(-c*d*d/(D0*D0)))+gL;
            F[y*fw+x].r*=H; F[y*fw+x].i*=H;
        }
    FImg dst=ifft2d_shift_manual(F,fw,fh,g_orig.w,g_orig.h); free(F);
    /* exp(dst) - 1 manuel */
    for(int i=0;i<n;i++) dst.data[i]=exp(dst.data[i])-1.0;
    fimg_normalize(&dst);
    char msg[80]; snprintf(msg,sizeof(msg),"Homomorphique (gL=%g,gH=%g)",gL,gH);
    show_trt(dst,msg);
}

/* -- MORPHOLOGIE (erosion/dilatation manuelles) -- */
static void op_erosion(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon :",3,0,""}};
    if(!ask_params(g_hwnd,"Erosion",p,1)) return;
    int r=(int)p[0].result; if(r<1)r=1;
    FImg dst=morph_erode_manual(&g_orig,r);
    char msg[64]; snprintf(msg,sizeof(msg),"Erosion (r=%d)",r);
    show_trt(dst,msg);
}
static void op_dilatation(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon :",3,0,""}};
    if(!ask_params(g_hwnd,"Dilatation",p,1)) return;
    int r=(int)p[0].result; if(r<1)r=1;
    FImg dst=morph_dilate_manual(&g_orig,r);
    char msg[64]; snprintf(msg,sizeof(msg),"Dilatation (r=%d)",r);
    show_trt(dst,msg);
}
static void op_ouverture(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon :",3,0,""}};
    if(!ask_params(g_hwnd,"Ouverture",p,1)) return;
    int r=(int)p[0].result; if(r<1)r=1;
    /* Ouverture = erosion puis dilatation */
    FImg e=morph_erode_manual(&g_orig,r);
    FImg dst=morph_dilate_manual(&e,r); fimg_free(&e);
    char msg[64]; snprintf(msg,sizeof(msg),"Ouverture (r=%d)",r);
    show_trt(dst,msg);
}
static void op_fermeture(void){
    if(!check_img()) return;
    Param p[1]={{"Rayon :",3,0,""}};
    if(!ask_params(g_hwnd,"Fermeture",p,1)) return;
    int r=(int)p[0].result; if(r<1)r=1;
    /* Fermeture = dilatation puis erosion */
    FImg d=morph_dilate_manual(&g_orig,r);
    FImg dst=morph_erode_manual(&d,r); fimg_free(&d);
    char msg[64]; snprintf(msg,sizeof(msg),"Fermeture (r=%d)",r);
    show_trt(dst,msg);
}
static void op_grad_int(void){
    if(!check_img()) return;
    int n=g_orig.w*g_orig.h;
    FImg e=morph_erode_manual(&g_orig,2);
    /* Gradient interne = image - erosion */
    for(int i=0;i<n;i++) e.data[i]=g_orig.data[i]-e.data[i];
    fimg_normalize(&e);
    show_trt(e,"Gradient Morphologique Interne");
}
static void op_grad_ext(void){
    if(!check_img()) return;
    int n=g_orig.w*g_orig.h;
    FImg d=morph_dilate_manual(&g_orig,2);
    /* Gradient externe = dilatation - image */
    for(int i=0;i<n;i++) d.data[i]=d.data[i]-g_orig.data[i];
    fimg_normalize(&d);
    show_trt(d,"Gradient Morphologique Externe");
}
static void op_grad_morph(void){
    if(!check_img()) return;
    int n=g_orig.w*g_orig.h;
    FImg e=morph_erode_manual(&g_orig,2);
    FImg d=morph_dilate_manual(&g_orig,2);
    FImg dst=fimg_alloc(g_orig.w,g_orig.h);
    /* Gradient de Beucher = dilatation - erosion */
    for(int i=0;i<n;i++) dst.data[i]=d.data[i]-e.data[i];
    fimg_normalize(&dst);
    fimg_free(&e); fimg_free(&d);
    show_trt(dst,"Gradient Morphologique (Beucher)");
}

/* ============================================================
   WINDOW PROCEDURE  (structure identique au code original)
============================================================ */
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                                 WPARAM wp, LPARAM lp)
{
    switch(msg){
    case WM_COMMAND:
        switch(LOWORD(wp)){
        case ID_OUVRIR:      op_ouvrir();     break;
        case ID_ENREGISTRER: op_enregistrer();break;
        case ID_QUITTER:
            if(MessageBoxW(hwnd, L"Voulez-vous quitter ?", APP_TITLE,
                           MB_YESNO|MB_ICONQUESTION)==IDYES)
                DestroyWindow(hwnd);
            break;
        case ID_CONTRASTE:   op_contraste();  break;
        case ID_HISTOGRAMME: op_histogramme();break;
        case ID_DECALAGE:    op_decalage();   break;
        case ID_INVERSION:   op_inversion();  break;
        case ID_SEUILLAGE:   op_seuillage();  break;
        case ID_ECHELLE:     op_echelle();    break;
        case ID_BRUIT_GAUSS: op_bruit_gauss();break;
        case ID_BRUIT_SP:    op_bruit_sp();   break;
        case ID_MOY33:       op_moy33();      break;
        case ID_MOY55:       op_moy55();      break;
        case ID_GAUSS33:     op_gauss33();    break;
        case ID_GAUSS55:     op_gauss55();    break;
        case ID_CONIQUE:     op_conique();    break;
        case ID_MEDIAN:      op_median();     break;
        case ID_ADAPTATIF:   op_adaptatif();  break;
        case ID_GRADIENT:    op_gradient();   break;
        case ID_SOBEL:       op_sobel();      break;
        case ID_PREWITT:     op_prewitt();    break;
        case ID_ROBERTS:     op_roberts();    break;
        case ID_LAPLACIEN:   op_laplacien();  break;
        case ID_KIRSCH:      op_kirsch();     break;
        case ID_MARR:        op_marr();       break;
        case ID_MARR_SOBEL:  op_marr_sobel(); break;
        case ID_CANNY:       op_canny();      break;
        case ID_PB_IDEAL:    op_pb_ideal();   break;
        case ID_PB_BUTT:     op_pb_butt();    break;
        case ID_PH_IDEAL:    op_ph_ideal();   break;
        case ID_PH_BUTT:     op_ph_butt();    break;
        case ID_REHAUSSE:    op_rehausse();   break;
        case ID_PASSE_BANDE: op_passe_bande();break;
        case ID_SPECTRAL:    op_spectral();   break;
        case ID_REJET_BANDE: op_rejet_bande();break;
        case ID_HOMOMORPH:   op_homomorph();  break;
        case ID_EROSION:     op_erosion();    break;
        case ID_DILATATION:  op_dilatation(); break;
        case ID_OUVERTURE:   op_ouverture();  break;
        case ID_FERMETURE:   op_fermeture();  break;
        case ID_GRAD_INT:    op_grad_int();   break;
        case ID_GRAD_EXT:    op_grad_ext();   break;
        case ID_GRAD_MORPH:  op_grad_morph(); break;
        }
        return 0;

    case WM_PAINT:{
        PAINTSTRUCT ps;
        HDC hdc=BeginPaint(hwnd,&ps);
        RECT cr; GetClientRect(hwnd,&cr);
        int cw=cr.right, ch=cr.bottom;
        HDC hmem=CreateCompatibleDC(hdc);
        HBITMAP hbuf=CreateCompatibleBitmap(hdc,cw,ch);
        HBITMAP hold=(HBITMAP)SelectObject(hmem,hbuf);
        HBRUSH bg=CreateSolidBrush(RGB(15,20,35));
        FillRect(hmem,(RECT*)&cr,bg); DeleteObject(bg);
        int avail_h = ch - TOOLBAR_H - STATUS_H - 10;
        int avail_w = cw - 16;
        int pw = (avail_w-8)/2;
        int ph = avail_h;
        int py = TOOLBAR_H + 4;

        /* Panneau gauche */
        RECT rc={8,py,8+pw,py+ph};
        HBRUSH br=CreateSolidBrush(RGB(20,25,40));
        FillRect(hmem,&rc,br); DeleteObject(br);
        HPEN pen=CreatePen(PS_SOLID,1,RGB(50,60,90));
        HPEN oldpen=(HPEN)SelectObject(hmem,pen);
        Rectangle(hmem,8,py,8+pw,py+ph);
        SelectObject(hmem,oldpen); DeleteObject(pen);
        SetBkMode(hmem,TRANSPARENT);
        RECT lr={8+4,py+2,8+pw-4,py+20};
        SetTextColor(hmem,RGB(100,160,220));
        DrawTextA(hmem,"Image Originale",-1,&lr,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        if(g_has_orig && g_bmp_orig){
            HDC hmem2=CreateCompatibleDC(hmem);
            HBITMAP hold2=(HBITMAP)SelectObject(hmem2,g_bmp_orig);
            BITMAP bm; GetObject(g_bmp_orig,sizeof(BITMAP),&bm);
            int iw=bm.bmWidth,ih=bm.bmHeight,cw2=pw-4,ch2=ph-24;
            double sx=(double)cw2/iw,sy=(double)ch2/ih,s=sx<sy?sx:sy;
            int dw=(int)(iw*s),dh=(int)(ih*s);
            int ox=8+2+(cw2-dw)/2,oy=py+22+(ch2-dh)/2;
            SetStretchBltMode(hmem,HALFTONE);
            StretchBlt(hmem,ox,oy,dw,dh,hmem2,0,0,iw,ih,SRCCOPY);
            SelectObject(hmem2,hold2); DeleteDC(hmem2);
        } else {
            RECT trc={8,py+ph/2-10,8+pw,py+ph/2+10};
            SetTextColor(hmem,RGB(60,70,100));
            DrawTextA(hmem,"Aucune image",-1,&trc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }

        /* Panneau droit */
        RECT rc2={8+pw+8,py,8+pw+8+pw,py+ph};
        HBRUSH br2=CreateSolidBrush(RGB(20,25,40));
        FillRect(hmem,&rc2,br2); DeleteObject(br2);
        HPEN pen2=CreatePen(PS_SOLID,1,RGB(50,60,90));
        HPEN oldpen2=(HPEN)SelectObject(hmem,pen2);
        Rectangle(hmem,8+pw+8,py,8+pw+8+pw,py+ph);
        SelectObject(hmem,oldpen2); DeleteObject(pen2);
        RECT lr2={8+pw+8+4,py+2,8+pw+8+pw-4,py+20};
        SetTextColor(hmem,RGB(100,200,140));
        DrawTextA(hmem,"Image Traitee",-1,&lr2,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        if(g_has_trt && g_bmp_trt){
            HDC hmem2=CreateCompatibleDC(hmem);
            HBITMAP hold2=(HBITMAP)SelectObject(hmem2,g_bmp_trt);
            BITMAP bm; GetObject(g_bmp_trt,sizeof(BITMAP),&bm);
            int iw=bm.bmWidth,ih=bm.bmHeight,cw2=pw-4,ch2=ph-24;
            double sx=(double)cw2/iw,sy=(double)ch2/ih,s=sx<sy?sx:sy;
            int dw=(int)(iw*s),dh=(int)(ih*s);
            int ox=8+pw+8+2+(cw2-dw)/2,oy=py+22+(ch2-dh)/2;
            SetStretchBltMode(hmem,HALFTONE);
            StretchBlt(hmem,ox,oy,dw,dh,hmem2,0,0,iw,ih,SRCCOPY);
            SelectObject(hmem2,hold2); DeleteDC(hmem2);
        } else {
            RECT trc={8+pw+8,py+ph/2-10,8+pw+8+pw,py+ph/2+10};
            SetTextColor(hmem,RGB(60,70,100));
            DrawTextA(hmem,"Aucune image",-1,&trc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }

        BitBlt(hdc,0,0,cw,ch,hmem,0,0,SRCCOPY);
        SelectObject(hmem,hold); DeleteObject(hbuf); DeleteDC(hmem);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_SIZE:
        if(g_hStatus) SendMessage(g_hStatus,WM_SIZE,0,0);
        InvalidateRect(hwnd,NULL,FALSE); return 0;
    case WM_DESTROY:
        fimg_free(&g_orig); fimg_free(&g_trt);
        if(g_bmp_orig) DeleteObject(g_bmp_orig);
        if(g_bmp_trt)  DeleteObject(g_bmp_trt);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ============================================================
   MENUS
============================================================ */
static HMENU build_menus(void){
    HMENU bar=CreateMenu();

    HMENU mF=CreatePopupMenu();
    AppendMenuA(mF,MF_STRING,ID_OUVRIR,     "Ouvrir...");
    AppendMenuA(mF,MF_STRING,ID_ENREGISTRER,"Enregistrer...");
    AppendMenuA(mF,MF_SEPARATOR,0,NULL);
    AppendMenuA(mF,MF_STRING,ID_QUITTER,    "Quitter");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mF,  L"Fichier");

    HMENU mOp=CreatePopupMenu();
    AppendMenuA(mOp,MF_STRING,ID_CONTRASTE,  "Contraste");
    AppendMenuA(mOp,MF_STRING,ID_HISTOGRAMME,"Histogramme");
    AppendMenuA(mOp,MF_STRING,ID_DECALAGE,   "Decalage Additif");
    AppendMenuA(mOp,MF_STRING,ID_INVERSION,  "Inversion");
    AppendMenuA(mOp,MF_STRING,ID_SEUILLAGE,  "Seuillage");
    AppendMenuA(mOp,MF_STRING,ID_ECHELLE,    "Mise a l'echelle");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mOp,  L"Operation ponctuelle");

    HMENU mBr=CreatePopupMenu();
    AppendMenuA(mBr,MF_STRING,ID_BRUIT_GAUSS,"Gaussien");
    AppendMenuA(mBr,MF_STRING,ID_BRUIT_SP,   "Poivre et Sel");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mBr,  L"Bruit");

    HMENU mMoy=CreatePopupMenu();
    AppendMenuA(mMoy,MF_STRING,ID_MOY33,"Moyenneur (3x3)");
    AppendMenuA(mMoy,MF_STRING,ID_MOY55,"Moyenneur (5x5)");
    HMENU mGF=CreatePopupMenu();
    AppendMenuA(mGF,MF_STRING,ID_GAUSS33,"Gaussien (3x3)");
    AppendMenuA(mGF,MF_STRING,ID_GAUSS55,"Gaussien (5x5)");
    HMENU mLin=CreatePopupMenu();
    AppendMenuW(mLin,MF_POPUP,(UINT_PTR)mMoy,L"Filtre Moyenneur");
    AppendMenuW(mLin,MF_POPUP,(UINT_PTR)mGF, L"Filtre Gaussien");
    AppendMenuA(mLin,MF_STRING,ID_CONIQUE,   "Conique");
    HMENU mNL=CreatePopupMenu();
    AppendMenuA(mNL,MF_STRING,ID_MEDIAN,   "Median");
    AppendMenuA(mNL,MF_STRING,ID_ADAPTATIF,"Adaptatif");
    HMENU mPB=CreatePopupMenu();
    AppendMenuW(mPB,MF_POPUP,(UINT_PTR)mLin,L"Filtres lineaires");
    AppendMenuW(mPB,MF_POPUP,(UINT_PTR)mNL, L"Filtres non-lineaires");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mPB, L"Filtres passe-bas");

    HMENU mPH=CreatePopupMenu();
    AppendMenuA(mPH,MF_STRING,ID_GRADIENT,  "Gradient");
    AppendMenuA(mPH,MF_STRING,ID_SOBEL,     "Sobel");
    AppendMenuA(mPH,MF_STRING,ID_PREWITT,   "Prewitt");
    AppendMenuA(mPH,MF_STRING,ID_ROBERTS,   "Roberts");
    AppendMenuA(mPH,MF_STRING,ID_LAPLACIEN, "Laplacien");
    AppendMenuA(mPH,MF_STRING,ID_KIRSCH,    "Kirsch");
    AppendMenuA(mPH,MF_STRING,ID_MARR,      "Marr-Hildreth");
    AppendMenuA(mPH,MF_STRING,ID_MARR_SOBEL,"Marr-Hildreth vs Sobel");
    AppendMenuA(mPH,MF_STRING,ID_CANNY,     "Canny");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mPH, L"Filtres passe-haut");

    HMENU mFPB=CreatePopupMenu();
    AppendMenuA(mFPB,MF_STRING,ID_PB_IDEAL,"Ideal");
    AppendMenuA(mFPB,MF_STRING,ID_PB_BUTT, "Butterworth");
    HMENU mFPH=CreatePopupMenu();
    AppendMenuA(mFPH,MF_STRING,ID_PH_IDEAL,"Ideal");
    AppendMenuA(mFPH,MF_STRING,ID_PH_BUTT, "Butterworth");
    HMENU mFF=CreatePopupMenu();
    AppendMenuW(mFF,MF_POPUP,(UINT_PTR)mFPB, L"Filtre Passe-Bas");
    AppendMenuW(mFF,MF_POPUP,(UINT_PTR)mFPH, L"Filtre Passe-Haut");
    AppendMenuA(mFF,MF_STRING,ID_REHAUSSE,   "Rehaussement des HF");
    AppendMenuA(mFF,MF_STRING,ID_PASSE_BANDE,"Filtre Passe-Bande");
    AppendMenuA(mFF,MF_STRING,ID_SPECTRAL,   "Filtre Spectral Local");
    AppendMenuA(mFF,MF_STRING,ID_REJET_BANDE,"Filtre Rejet de Bande");
    AppendMenuA(mFF,MF_STRING,ID_HOMOMORPH,  "Filtre Homomorphique");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mFF,  L"Filtrage frequentiel");

    HMENU mMo=CreatePopupMenu();
    AppendMenuA(mMo,MF_STRING,ID_EROSION,   "Erosion");
    AppendMenuA(mMo,MF_STRING,ID_DILATATION,"Dilatation");
    AppendMenuA(mMo,MF_STRING,ID_OUVERTURE, "Ouverture");
    AppendMenuA(mMo,MF_STRING,ID_FERMETURE, "Fermeture");
    AppendMenuA(mMo,MF_STRING,ID_GRAD_INT,  "Gradient Interne");
    AppendMenuA(mMo,MF_STRING,ID_GRAD_EXT,  "Gradient Externe");
    AppendMenuA(mMo,MF_STRING,ID_GRAD_MORPH,"Gradient Morphologique");
    AppendMenuW(bar,MF_POPUP,(UINT_PTR)mMo, L"Morphologie");

    return bar;
}

/* ============================================================
   WinMain  (identique au code original qui marche)
============================================================ */
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev,
                   LPSTR lpCmd, int nShow)
{
    (void)hPrev; (void)lpCmd;
    srand((unsigned)time(NULL));

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icc.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);

    HRESULT hr = OleInitialize(NULL);
    if(FAILED(hr)) {
        MessageBoxA(NULL, "Failed to initialize OLE", "Error", MB_ICONERROR);
        return 1;
    }

    WNDCLASSW wc={0};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = L"TPTI_WIN";
    wc.hIcon         = LoadIcon(NULL,IDI_APPLICATION);
    RegisterClassW(&wc);

    g_hwnd = CreateWindowW(L"TPTI_WIN", APP_TITLE,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WIN_W, WIN_H,
        NULL, build_menus(), hInst, NULL);

    if(!g_hwnd) { OleUninitialize(); return 1; }

    g_hStatus = CreateWindowW(
        STATUSCLASSNAME, NULL,
        WS_CHILD|WS_VISIBLE|SBARS_SIZEGRIP,
        0,0,0,0,
        g_hwnd,(HMENU)99,hInst,NULL);

    if(g_hStatus) SendMessageW(g_hStatus, SB_SETPARTS, 0, 0);

    set_status("Pret - Fichier > Ouvrir pour charger une image");

    ShowWindow(g_hwnd, nShow);
    UpdateWindow(g_hwnd);

    MSG msg;
    while(GetMessage(&msg,NULL,0,0)){
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    OleUninitialize();
    return (int)msg.wParam;
}

