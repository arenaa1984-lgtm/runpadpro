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
  ArenaWaitFill(dc,ArenaWaitRect(w,1,1,329,31),RGB(29,34,40));
  ArenaWaitFill(dc,ArenaWaitRect(w,1,30,329,32),edge);
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,3,160,28),L"ARENA 5x5",16,FW_BOLD,edge);
  ArenaWaitText(w,dc,ArenaWaitRect(w,164,4,318,28),L"\u041f\u0440\u043e\u0432\u0435\u0440\u043a\u0430 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0439",10,FW_BOLD,RGB(234,239,244));
  WCHAR title[512]=L"";
  GetDlgItemTextW(w,IDC_LABEL,title,512);
  if(!title[0])lstrcpyW(title,L"\u041a\u043b\u0443\u0431\u043d\u044b\u0435 \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u044b");
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,37,318,57),title,12,FW_BOLD,RGB(246,247,249));
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,58,318,76),L"\u041f\u0440\u043e\u0432\u0435\u0440\u044f\u0435\u043c \u0434\u043e\u0441\u0442\u0443\u043f\u043d\u043e\u0441\u0442\u044c \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0439...",10,FW_NORMAL,RGB(189,204,215));
  RECT track=ArenaWaitRect(w,12,82,318,89);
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
  ArenaWaitText(w,dc,ArenaWaitRect(w,12,96,318,114),L"\u041f\u043e\u043b\u0443\u0447\u0430\u0435\u043c \u0434\u0430\u043d\u043d\u044b\u0435 \u043e\u0442 Runpad",9,FW_NORMAL,RGB(151,167,179));
  HBRUSH border=CreateSolidBrush(edge);
  if(border){FrameRect(dc,&all,border);DeleteObject(border);}
}
static BOOL ArenaWaitMessage(HWND w,UINT msg,WPARAM wp)
{
  if(msg==WM_INITDIALOG){SetTimer(w,ARENA_LICWAIT_TIMER,45,NULL);return FALSE;}
  if(msg==ARENA_FRAME_RECHECK){ArenaBorderless(w);ArenaFrameLog(w);return TRUE;}
  if(msg==WM_DESTROY){KillTimer(w,ARENA_LICWAIT_TIMER);return FALSE;}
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
