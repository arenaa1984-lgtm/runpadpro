// ARENA 3.4.1: presentation only, shared by both original license checks.
// No changes to network messages, capture, timers 1/2 or dialog results.
#ifndef ARENA_LICWAIT_INC
#define ARENA_LICWAIT_INC
static const UINT ARENA_LICWAIT_TIMER=0xA351;
static const UINT ARENA_FRAME_RECHECK=WM_APP+92;

// Resource compilers can implicitly add WS_CAPTION for CAPTION statements.
// Strip actual nonclient styles as well; preserve the original client size.
static void ArenaBorderless(HWND w)
{
  RECT outer,client;
  if(!GetWindowRect(w,&outer)||!GetClientRect(w,&client))return;
  LONG_PTR style=GetWindowLongPtr(w,GWL_STYLE);
  LONG_PTR ex=GetWindowLongPtr(w,GWL_EXSTYLE);
  LONG_PTR clean=style&~(LONG_PTR)(WS_CAPTION|WS_BORDER|WS_DLGFRAME|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|DS_MODALFRAME);
  LONG_PTR cleanEx=ex&~(LONG_PTR)(WS_EX_DLGMODALFRAME|WS_EX_CLIENTEDGE|WS_EX_WINDOWEDGE|WS_EX_STATICEDGE);
  if(style==clean && ex==cleanEx &&
     outer.right-outer.left==client.right && outer.bottom-outer.top==client.bottom)return;
  SetWindowLongPtr(w,GWL_STYLE,clean);
  SetWindowLongPtr(w,GWL_EXSTYLE,cleanEx);
  int x=outer.left+(outer.right-outer.left-client.right)/2;
  int y=outer.top+(outer.bottom-outer.top-client.bottom)/2;
  SetWindowPos(w,NULL,x,y,client.right,client.bottom,
    SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE);
  InvalidateRect(w,NULL,FALSE);
}

static void ArenaFrameLog(HWND w)
{
  char file[MAX_PATH];
  DWORD n=GetTempPathA(MAX_PATH,file);
  if(!n||n>=MAX_PATH-32)return;
  lstrcatA(file,"ARENA-frame-check.log");
  HANDLE h=CreateFileA(file,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
    NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
  if(h==INVALID_HANDLE_VALUE)return;
  RECT wr={0},cr={0};GetWindowRect(w,&wr);GetClientRect(w,&cr);
  char line[180];
  wsprintfA(line,"ARENA 3.4.2 %s style=%08lX ex=%08lX outer=%dx%d client=%dx%d\r\n",
    GetDlgItem(w,IDC_LABEL5)?"grid":"wait",(unsigned long)GetWindowLongPtr(w,GWL_STYLE),
    (unsigned long)GetWindowLongPtr(w,GWL_EXSTYLE),wr.right-wr.left,wr.bottom-wr.top,
    cr.right-cr.left,cr.bottom-cr.top);
  DWORD written;WriteFile(h,line,lstrlenA(line),&written,NULL);CloseHandle(h);
}
static RECT ArenaWaitRect(HWND w,int x,int y,int r,int b)
{
  RECT q={x,y,r,b};MapDialogRect(w,&q);return q;
}
static void ArenaWaitFill(HDC dc,RECT r,COLORREF c)
{
  HBRUSH b=CreateSolidBrush(c);if(b){FillRect(dc,&r,b);DeleteObject(b);}
}
// Native, local-only game artwork. No network requests in the shell.
static const char* const ArenaArtNames[]={"cs2","pubg","gta","rust","l4d2","l4d","dota2","r6","cs16","back4blood","dyinglight2","mafia","warface"};
static int ArenaArtId(LPCWSTR name)
{
  WCHAR s[512];lstrcpynW(s,name?name:L"",512);CharLowerBuffW(s,lstrlenW(s));
  if(wcsstr(s,L"left 4 dead 2")||wcsstr(s,L"left4dead2")||wcsstr(s,L"l4d2"))return 4;
  if(wcsstr(s,L"left 4 dead")||wcsstr(s,L"left4dead")||wcsstr(s,L"l4d"))return 5;
  if(wcsstr(s,L"counter-strike 1.6")||wcsstr(s,L"cs 1.6")||wcsstr(s,L"cs16"))return 8;
  if(wcsstr(s,L"cs2")||wcsstr(s,L"cs 2")||wcsstr(s,L"counter-strike 2")||wcsstr(s,L"csgo")||wcsstr(s,L"cs:go"))return 0;
  if(wcsstr(s,L"pubg")||wcsstr(s,L"battlegrounds"))return 1;
  if(wcsstr(s,L"gta")||wcsstr(s,L"grand theft auto"))return 2;
  if(wcsstr(s,L"rust"))return 3;
  if(wcsstr(s,L"dota"))return 6;
  if(wcsstr(s,L"rainbow six")||wcsstr(s,L"r6 siege"))return 7;
  if(wcsstr(s,L"back 4 blood")||wcsstr(s,L"back4blood"))return 9;
  if(wcsstr(s,L"dying light 2"))return 10;
  if(wcsstr(s,L"mafia"))return 11;
  if(wcsstr(s,L"warface"))return 12;
  return -1;
}
struct ArenaArtCache
{
  int id; HBITMAP bitmap;
  ArenaArtCache():id(-2),bitmap(NULL){}
  ~ArenaArtCache(){if(bitmap)DeleteObject(bitmap);}
};
static void ArenaArtRelease(HWND w)
{
  ArenaArtCache* c=(ArenaArtCache*)RemovePropA(w,"ARENA_ART_CACHE");
  delete c;
}
static HBITMAP ArenaArtBitmap(HWND w,int id)
{
  if(id<0||id>=sizeof(ArenaArtNames)/sizeof(ArenaArtNames[0]))return NULL;
  ArenaArtCache* c=(ArenaArtCache*)GetPropA(w,"ARENA_ART_CACHE");
  if(!c){c=new ArenaArtCache;if(!SetPropA(w,"ARENA_ART_CACHE",(HANDLE)c)){delete c;return NULL;}}
  if(c->id==id)return c->bitmap;
  if(c->bitmap)DeleteObject(c->bitmap);
  c->bitmap=NULL;c->id=id;
  char root[MAX_PATH],file[MAX_PATH],leaf[80];
  DWORD n=GetModuleFileNameA(NULL,root,MAX_PATH);
  if(!n||n>=MAX_PATH||!PathRemoveFileSpecA(root))return NULL;
  wsprintfA(leaf,"arena-banner-%s.jpg",ArenaArtNames[id]);
  if(lstrlenA(root)+lstrlenA(leaf)+2<MAX_PATH)
  {
    lstrcpyA(file,root);lstrcatA(file,"\\");lstrcatA(file,leaf);
    if(GetFileAttributesA(file)!=INVALID_FILE_ATTRIBUTES)c->bitmap=LoadPicAsHBitmap(file);
  }
  if(!c->bitmap&&id<4)
  {
    wsprintfA(leaf,"default\\themes\\01\\arena2-%s.jpg",ArenaArtNames[id]);
    if(lstrlenA(root)+lstrlenA(leaf)+2<MAX_PATH)
    {
      lstrcpyA(file,root);lstrcatA(file,"\\");lstrcatA(file,leaf);
      if(GetFileAttributesA(file)!=INVALID_FILE_ATTRIBUTES)c->bitmap=LoadPicAsHBitmap(file);
    }
  }
  return c->bitmap;
}
static void ArenaArtHeader(HWND w,HDC dc,RECT r,LPCWSTR game)
{
  ArenaWaitFill(dc,r,RGB(23,29,36));
  int width=r.right-r.left,height=r.bottom-r.top;
  if(width<=0||height<=0)return;
  RECT photo=r;photo.left=r.left+width*49/100;
  HBITMAP b=ArenaArtBitmap(w,ArenaArtId(game));
  BITMAP bm={0};
  if(b&&GetObject(b,sizeof(bm),&bm)&&bm.bmWidth>0&&bm.bmHeight>0)
  {
    HDC src=CreateCompatibleDC(dc);
    if(src)
    {
      HGDIOBJ old=SelectObject(src,b);
      int dw=photo.right-photo.left,dh=height,sw=bm.bmWidth,sh=bm.bmHeight;
      int cw=sw,ch=sh;
      if(sw*dh>sh*dw)cw=sh*dw/dh;else ch=sw*dh/dw;
      if(cw>0&&ch>0)
      {
        int mode=SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,photo.left,photo.top,dw,dh,src,(sw-cw)/2,(sh-ch)/2,cw,ch,SRCCOPY);
        SetStretchBltMode(dc,mode);
      }
      SelectObject(src,old);DeleteDC(src);
    }
  }
  else
  {
    ArenaWaitFill(dc,photo,RGB(38,43,50));
    HBRUSH brush=CreateSolidBrush(RGB(65,46,31));
    if(brush)
    {
      HGDIOBJ old=SelectObject(dc,brush),pen=SelectObject(dc,GetStockObject(NULL_PEN));
      int x=photo.left+(photo.right-photo.left)/3;
      POINT p[4]={{x,photo.bottom},{x+height/2,photo.top},{photo.right,photo.top},{photo.right-height/2,photo.bottom}};
      Polygon(dc,p,4);SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(brush);
    }
  }
  // Soft left edge; text remains on a solid dark panel.
  Gdiplus::Graphics g(dc);
  Gdiplus::Rect fade(photo.left,photo.top,(photo.right-photo.left)/3,height);
  if(fade.Width>0)
  {
    Gdiplus::LinearGradientBrush gr(fade,Gdiplus::Color(255,23,29,36),Gdiplus::Color(0,23,29,36),Gdiplus::LinearGradientModeHorizontal);
    g.FillRectangle(&gr,fade);
  }
}

static void ArenaWaitText(HWND w,HDC dc,RECT r,LPCWSTR txt,int size,int weight,COLORREF c)
{
  RECT scale=ArenaWaitRect(w,0,0,0,size);
  HFONT f=CreateFontW(-scale.bottom,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
    OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  HGDIOBJ old=f?SelectObject(dc,f):NULL;
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
  DrawTextW(dc,txt,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
  if(old)SelectObject(dc,old);if(f)DeleteObject(f);
}
static void ArenaWaitPaint(HWND w,HDC dc)
{
  RECT all;GetClientRect(w,&all);
  const COLORREF bg=RGB(15,20,25),edge=RGB(250,161,55);
  ArenaWaitFill(dc,all,bg);
  WCHAR artworkTitle[512]=L"";
  GetDlgItemTextW(w,IDC_LABEL,artworkTitle,512);
  ArenaArtHeader(w,dc,ArenaWaitRect(w,1,1,329,69),artworkTitle);
  ArenaWaitFill(dc,ArenaWaitRect(w,1,67,329,69),edge);
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,7,160,32),L"ARENA 5x5",16,FW_BOLD,edge);
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,36,160,56),L"\u041f\u0440\u043e\u0432\u0435\u0440\u043a\u0430 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0439",10,FW_BOLD,RGB(234,239,244));
  WCHAR title[512]=L"";
  GetDlgItemTextW(w,IDC_LABEL,title,512);
  if(!title[0])lstrcpyW(title,L"\u041a\u043b\u0443\u0431\u043d\u044b\u0435 \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u044b");
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,74,318,94),title,12,FW_BOLD,RGB(246,247,249));
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,95,318,113),L"\u041f\u0440\u043e\u0432\u0435\u0440\u044f\u0435\u043c \u0434\u043e\u0441\u0442\u0443\u043f\u043d\u043e\u0441\u0442\u044c \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0439...",10,FW_NORMAL,RGB(189,204,215));
  RECT track=ArenaWaitRect(w,12,119,318,126);
  ArenaWaitFill(dc,track,RGB(43,53,60));
  int width=track.right-track.left;
  int segment=width/4;
  if(segment>0)
  {
    int pos=(int)((GetTickCount()/8)%(width+segment))-segment;
    RECT bar=track;
    bar.left=track.left+(pos>0?pos:0);
    int end=pos+segment;bar.right=track.left+(end<width?end:width);
    if(bar.right>bar.left)ArenaWaitFill(dc,bar,RGB(131,236,49));
  }
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,133,318,151),L"\u041f\u043e\u043b\u0443\u0447\u0430\u0435\u043c \u0434\u0430\u043d\u043d\u044b\u0435 \u043e\u0442 Runpad",9,FW_NORMAL,RGB(151,167,179));
  HBRUSH border=CreateSolidBrush(edge);
  if(border){FrameRect(dc,&all,border);DeleteObject(border);}
}
static BOOL ArenaWaitMessage(HWND w,UINT msg,WPARAM wp)
{
  if(msg==WM_INITDIALOG){SetTimer(w,ARENA_LICWAIT_TIMER,45,NULL);return FALSE;}
  if(msg==ARENA_FRAME_RECHECK){ArenaBorderless(w);ArenaFrameLog(w);return TRUE;}
  if(msg==WM_DESTROY){KillTimer(w,ARENA_LICWAIT_TIMER);ArenaArtRelease(w);return FALSE;}
  if(msg==WM_TIMER && wp==ARENA_LICWAIT_TIMER){InvalidateRect(w,NULL,FALSE);return TRUE;}
  if(msg==WM_ERASEBKGND)return TRUE;
  if(msg==WM_PAINT)
  {
    PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
    RECT r;GetClientRect(w,&r);
    HDC mem=CreateCompatibleDC(dc);
    HBITMAP bmp=mem?CreateCompatibleBitmap(dc,r.right,r.bottom):NULL;
    if(mem&&bmp)
    {
      HGDIOBJ old=SelectObject(mem,bmp);
      ArenaWaitPaint(w,mem);
      BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,SRCCOPY);
      SelectObject(mem,old);
    }
    else ArenaWaitPaint(w,dc);
    if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);
    EndPaint(w,&ps);return TRUE;
  }
  return FALSE;
}
#endif
