
#include "include.h"


static const char *szClassName = "_RSAboutClass";

static unsigned starttime = 0;
static DWORD thread_id;
static HANDLE thread = NULL;

static char s_progress[MAX_PATH];
static char s_lic_name[MAX_PATH];
static int i_lic_machines;
static BOOL g_b_warn;


// ARENA 4.0.25 native startup splash: real status, indeterminate animation.
static void ArenaFill(HDC dc,int x,int y,int w,int h,COLORREF color)
{
 RECT r={x,y,x+w,y+h}; HBRUSH b=CreateSolidBrush(color);
 FillRect(dc,&r,b); DeleteObject(b);
}
static void ArenaText(HDC dc,const WCHAR *text,int x,int y,int w,int h,int size,int weight,COLORREF color,UINT flags)
{
 HFONT f=CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HFONT old=(HFONT)SelectObject(dc,f); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
 RECT r={x,y,x+w,y+h}; DrawTextW(dc,text,-1,&r,flags|DT_NOPREFIX);
 SelectObject(dc,old); DeleteObject(f);
}
static void Paint(HWND hwnd,HDC hdc,HBITMAP bitmap)
{
 RECT r; if(!GetClientRect(hwnd,&r)||r.right<=0||r.bottom<=0)return;
 int w=r.right,h=r.bottom; RBUFF buff; RB_CreateNormal(&buff,w,h); HDC dc=buff.hdc;
 ArenaFill(dc,0,0,w,h,RGB(9,13,23));
 ArenaFill(dc,0,0,w,1,RGB(73,135,196)); ArenaFill(dc,0,h-1,w,1,RGB(40,61,92));
 ArenaFill(dc,0,0,1,h,RGB(40,61,92)); ArenaFill(dc,w-1,0,1,h,RGB(40,61,92));
 ArenaFill(dc,24,29,4,51,RGB(255,54,91));
 ArenaText(dc,L"ARENA 5\u00D75",39,19,w-78,49,37,FW_BOLD,RGB(246,249,255),DT_LEFT|DT_SINGLELINE|DT_VCENTER);
 ArenaText(dc,L"CYBERSPORT  /  GAMING SYSTEM",41,68,w-82,18,12,FW_SEMIBOLD,RGB(143,164,193),DT_SINGLELINE|DT_VCENTER);
 ArenaFill(dc,24,99,w-48,1,RGB(40,55,79));
 ArenaText(dc,L"\u0417\u0430\u043f\u0443\u0441\u043a \u0438\u0433\u0440\u043e\u0432\u043e\u0439 \u0441\u0438\u0441\u0442\u0435\u043c\u044b",25,112,w-50,31,22,FW_SEMIBOLD,RGB(231,239,252),DT_SINGLELINE|DT_VCENTER);
 ArenaFill(dc,24,151,w-48,91,g_b_warn?RGB(42,22,30):RGB(16,25,39));
 ArenaFill(dc,24,151,3,91,g_b_warn?RGB(255,105,100):RGB(70,185,255));
 WCHAR status[MAX_PATH*2]=L"";
 if(s_progress[0]) lstrcpynW(status,CUnicode(s_progress).Text(),MAX_PATH*2);
 else lstrcpyW(status,L"\u0418\u043d\u0438\u0446\u0438\u0430\u043b\u0438\u0437\u0430\u0446\u0438\u044f \u0441\u0438\u0441\u0442\u0435\u043c\u044b...");
 ArenaText(dc,status,38,160,w-76,73,16,FW_NORMAL,g_b_warn?RGB(255,147,135):RGB(111,207,255),DT_LEFT|DT_WORDBREAK|DT_END_ELLIPSIS);
 int barW=w-48,pos=(int)((GetTickCount()/12)%(barW+110))-110;
 ArenaFill(dc,24,255,barW,5,RGB(32,49,73));
 if(!g_b_warn){int l=pos<0?0:pos,rr=pos+110>barW?barW:pos+110;if(rr>l)ArenaFill(dc,24+l,255,rr-l,5,RGB(81,193,255));}
 else ArenaFill(dc,24,255,barW,5,RGB(202,74,79));
 WCHAR lic[MAX_PATH*3]=L"";
 if(s_lic_name[0])wsprintfW(lic,L"%s  /  %s: %d",CUnicodeRus(s_lic_name).Text(),CUnicode(LS(3000)).Text(),i_lic_machines);
 else lstrcpyW(lic,L"ARENA SYSTEM");
 ArenaText(dc,lic,24,271,w-173,30,12,FW_NORMAL,RGB(137,156,184),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
 ArenaText(dc,L"4.0.25 FULL",w-146,271,122,30,12,FW_SEMIBOLD,RGB(177,195,221),DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
 RB_PaintTo(&buff,hdc); RB_Destroy(&buff);
}


static LRESULT CALLBACK AboutWindowProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  switch ( message )
  {
    case WM_USER:
                       if ( wParam )
                          {
                            lstrcpyn(s_progress,(char*)wParam,sizeof(s_progress));
                            sys_free((char*)wParam);
                            g_b_warn = (BOOL)lParam;
                            InvalidateRect(hwnd,NULL,FALSE);
                            UpdateWindow(hwnd);
                            //GdiFlush();
                          }
                       return 1;
    
    case WM_USER+1:
                       if ( wParam )
                          {
                            lstrcpyn(s_lic_name,(char*)wParam,sizeof(s_lic_name));
                            sys_free((char*)wParam);
                            i_lic_machines = lParam;
                            InvalidateRect(hwnd,NULL,FALSE);
                            UpdateWindow(hwnd);
                            //GdiFlush();
                          }
                       return 1;

    case WM_TIMER:
                       InvalidateRect(hwnd,NULL,FALSE);
                       return 0;
                       
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
    case WM_CLOSE:
                       return 0;

    case WM_PAINT:
                       {
                         PAINTSTRUCT ps;
                         HDC hdc = BeginPaint(hwnd,&ps);
                         Paint(hwnd,hdc,(HBITMAP)GetProp(hwnd,"hbitmap"));
                         EndPaint(hwnd,&ps);
                       }
                       return 0;
  }
  
  return DefWindowProc(hwnd,message,wParam,lParam);
}



static DWORD WINAPI AboutThreadProc(LPVOID lpParameter)
{
  CoInitialize(0);
  
  GdiSetBatchLimit(1);
  GdiFlush(); //ensure all is redrawed

  BOOL old_ds = FALSE;
  SystemParametersInfo(SPI_GETDROPSHADOW,0,(void*)&old_ds,0);
  SystemParametersInfo(SPI_SETDROPSHADOW,0,(void*)TRUE,0);
  
  s_progress[0] = 0;
  s_lic_name[0] = 0;
  i_lic_machines = 0;
  g_b_warn = FALSE;

  int w = 560, h = 316;
  HBITMAP hbitmap = NULL;

  if ( w > 0 && h > 0 )   
     {
       int x = (GetSystemMetrics(SM_CXSCREEN)-w)/2;
       int y = (GetSystemMetrics(SM_CYSCREEN)-h)/2;
       
       WNDCLASS wc;
       ZeroMemory(&wc,sizeof(wc));
       wc.style = is_w2k ? 0 : CS_DROPSHADOW;
       wc.hCursor = LoadCursor(NULL,IDC_WAIT);
       wc.lpfnWndProc = AboutWindowProc;
       wc.hInstance = our_instance;
       wc.lpszClassName = szClassName;
       RegisterClass(&wc);

       HWND hwnd = CreateWindowEx(WS_EX_TOOLWINDOW,szClassName,NULL,WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_POPUP,x,y,w,h,NULL,NULL,our_instance,NULL);
       ShowWindow(hwnd,SW_SHOW);
       UpdateWindow(hwnd);

       SetTimer(hwnd,1,80,NULL);

       MSG msg;
       while ( GetMessage(&msg,NULL,0,0) )
             DispatchMessage(&msg);        

       DestroyWindow(hwnd);
       UnregisterClass(szClassName,our_instance);
     }

  if ( hbitmap )
     DeleteObject(hbitmap);

  SystemParametersInfo(SPI_SETDROPSHADOW,0,(void*)old_ds,0);

  CoUninitialize();
  
  return 1;
}


void ShowAboutBox(void)
{
  thread = MyCreateThreadDontCare(AboutThreadProc,NULL,&thread_id);
  starttime = GetTickCount();

  do {
    HWND w = FindWindow(szClassName,NULL);
    if ( w )
       break;
    Sleep(50);
  } while ( GetTickCount()-starttime < 2000 );
}


void HideAboutBox(void)
{
//  int show_time = is_vista ? 4000 : 3000;
  int show_time = is_vista ? 2000 : 1000;
  
  while ( GetTickCount() - starttime < show_time )
  {
    Sleep(10);
  };
  
  if ( thread )
     {
       PostThreadMessage(thread_id,WM_QUIT,0,0);

       if ( WaitForSingleObject(thread,2000) == WAIT_TIMEOUT )
          TerminateThread(thread,1);
       CloseHandle(thread);
       thread = NULL;
     }

  GdiFlush(); //ensure all is redrawed
}


void AboutBoxUpdateProgress(const char *text,BOOL b_warn)
{
  if ( thread )
     {
       HWND w = FindWindow(szClassName,NULL);
       if ( w )
          {
            char *t = sys_copystring(text);
            SendMessage(w,WM_USER,(unsigned)t,b_warn);
          }
     }
}


void AboutBoxUpdateLicInfo(const char *lic_name,int lic_machines)
{
  if ( thread )
     {
       HWND w = FindWindow(szClassName,NULL);
       if ( w )
          {
            char *t = sys_copystring(lic_name);
            int i = lic_machines;
            SendMessage(w,WM_USER+1,(unsigned)t,i);
          }
     }
}

