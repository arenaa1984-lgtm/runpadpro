
#include "include.h"

/* ARENA: resolve the administrator-configured licensed shortcut at click time.
   Never launch a generic CS2 executable or invent a license pool. */
static const char *ARENA_CS2_ACTION = "arena-internal:cs2-prime";

static int ArenaPrimeRank(const CShortcut& sh)
{
  if ( IsStrEmpty(sh.GetFloatLic()) )
     return 0;
  const char *name = sh.GetName();
  if ( !lstrcmpi(name,"CS2 Prime") ||
       !lstrcmpi(name,"CS Prime") ||
       !lstrcmpi(name,"Counter-Strike 2 Prime") ||
       !lstrcmpi(name,"Counter Strike 2 Prime") )
     return 3;
  if ( StrStrI(name,"prime") &&
       (StrStrI(name,"cs2") || StrStrI(name,"counter-strike") || StrStrI(name,"counter strike")) )
     return 2;
  if ( !lstrcmpi(name,"Counter-Strike 2") ||
       !lstrcmpi(name,"Counter Strike 2") ||
       !lstrcmpi(name,"CS2") )
     return 1;
  return 0;
}

static const CShortcut* FindArenaPrimeShortcut(const CSheet **out_sheet)
{
  const CShortcut *found = NULL;
  int best = 0;
  BOOL ambiguous = FALSE;
  *out_sheet = NULL;
  for ( int n = 0; n < g_content.GetCount(); ++n )
     {
       const CSheet *sheet = &g_content[n];
       if ( !sheet->IsCurrentlyEnabled() ||
            (sheet->GetRulesPath()[0] && sheet != GetActiveSheet()) )
          continue;
       for ( int k = 0; k < sheet->GetCount(); ++k )
          {
            const CShortcut& sh = (*sheet)[k];
            int rank = ArenaPrimeRank(sh);
            if ( rank && dont_show_empty_icons && CRealShortcut(sh).IsEmptyShortcut(det_empty_icons_by_icon_path) )
               continue;
            if ( rank > best )
               {
                 best = rank;
                 found = &sh;
                 *out_sheet = sheet;
                 ambiguous = FALSE;
               }
            else if ( rank && rank == best )
               ambiguous = TRUE;
          }
     }
  if ( ambiguous )
     {
       *out_sheet = NULL;
       return NULL;
     }
  return found;
}

// Native C++ launch menu. Only existing Runpad-approved launch paths are used.
static void ArenaMenuFill(HDC dc,RECT r,COLORREF color)
{
  HBRUSH b=CreateSolidBrush(color);
  if(b){FillRect(dc,&r,b);DeleteObject(b);}
}
static RECT ArenaMenuRect(HWND w,int x,int y,int r,int b)
{
  RECT rc={x,y,r,b};MapDialogRect(w,&rc);return rc;
}
static void ArenaMenuText(HDC dc,RECT r,LPCWSTR text,COLORREF color,int weight,int size,UINT flags)
{
  HFONT f=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  HGDIOBJ old=f?SelectObject(dc,f):NULL;
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
  DrawTextW(dc,text,-1,&r,flags|DT_NOPREFIX);
  if(old)SelectObject(dc,old);
  if(f)DeleteObject(f);
}
static int ArenaMenuPx(HWND w,int h){return ArenaMenuRect(w,0,0,0,h).bottom;}
static BOOL CALLBACK ArenaLaunchProc(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{
  const COLORREF bg=RGB(17,22,28), muted=RGB(159,173,188), white=RGB(241,244,248), orange=RGB(255,173,50);
  if(msg==WM_INITDIALOG){
    SetPropA(w,"ArenaLaunchIcon",(HANDLE)lp);
    SetWindowTextW(GetDlgItem(w,IDC_BUTTON1),L"\u0411\u044b\u0441\u0442\u0440\u044b\u0439 \u0437\u0430\u043f\u0443\u0441\u043a PRIME");
    SetWindowTextW(GetDlgItem(w,IDC_BUTTON2),L"\u0412\u044b\u0431\u0440\u0430\u0442\u044c \u043a\u043b\u0443\u0431\u043d\u044b\u0439 \u0430\u043a\u043a\u0430\u0443\u043d\u0442");
    SetWindowTextW(GetDlgItem(w,IDC_BUTTON3),L"\u0412\u043e\u0439\u0442\u0438 \u0432 \u0441\u0432\u043e\u0439 Steam");
    SetWindowTextW(GetDlgItem(w,IDCANCEL),L"\u0417\u0430\u043a\u0440\u044b\u0442\u044c");
    SetFocus(GetDlgItem(w,IDC_BUTTON1));return FALSE;
  }
  if(msg==WM_CTLCOLORDLG){static HBRUSH b=CreateSolidBrush(RGB(17,22,28));return (BOOL)b;}
  if(msg==WM_PAINT){
    PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT all;GetClientRect(w,&all);
    ArenaMenuFill(dc,all,bg);
    ArenaMenuFill(dc,ArenaMenuRect(w,0,0,350,82),RGB(26,32,39));
    ArenaMenuFill(dc,ArenaMenuRect(w,0,0,350,2),orange);
    RECT cover=ArenaMenuRect(w,13,13,78,72);ArenaMenuFill(dc,cover,RGB(246,153,38));
    HICON icon=(HICON)GetPropA(w,"ArenaLaunchIcon");
    if(icon){
      int sz=ArenaMenuPx(w,36);
      DrawIconEx(dc,(cover.left+cover.right-sz)/2,(cover.top+cover.bottom-sz)/2,icon,sz,sz,0,NULL,DI_NORMAL);
    } else ArenaMenuText(dc,cover,L"CS2",RGB(27,28,31),FW_BOLD,ArenaMenuPx(w,18),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    ArenaMenuText(dc,ArenaMenuRect(w,88,12,309,23),L"ARENA 5x5 GAMING",muted,FW_BOLD,ArenaMenuPx(w,8),DT_SINGLELINE|DT_VCENTER);
    ArenaMenuText(dc,ArenaMenuRect(w,88,24,337,45),L"Counter-Strike 2",white,FW_BOLD,ArenaMenuPx(w,16),DT_SINGLELINE|DT_VCENTER);
    ArenaMenuText(dc,ArenaMenuRect(w,88,46,337,57),L"\u25cf \u0412\u044b\u0431\u0435\u0440\u0438\u0442\u0435 \u0441\u043f\u043e\u0441\u043e\u0431 \u0437\u0430\u043f\u0443\u0441\u043a\u0430",RGB(109,222,142),FW_SEMIBOLD,ArenaMenuPx(w,8),DT_SINGLELINE|DT_VCENTER);
    ArenaMenuText(dc,ArenaMenuRect(w,88,59,337,72),L"Steam  /  Multiplayer",muted,FW_NORMAL,ArenaMenuPx(w,8),DT_SINGLELINE|DT_VCENTER);
    ArenaMenuFill(dc,ArenaMenuRect(w,13,240,337,241),RGB(52,62,72));
    ArenaMenuText(dc,ArenaMenuRect(w,13,244,337,258),L"ARENA 5x5  \u2022  CYBERSPORT CLUB",muted,FW_SEMIBOLD,ArenaMenuPx(w,8),DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    EndPaint(w,&ps);return TRUE;
  }
  if(msg==WM_DRAWITEM){
    DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lp;if(!d)return FALSE;
    int id=d->CtlID;BOOL primary=id==IDC_BUTTON1, close=id==IDCANCEL;
    if(!primary&&!close&&id!=IDC_BUTTON2&&id!=IDC_BUTTON3)return FALSE;
    RECT r=d->rcItem;
    COLORREF fill=close?RGB(48,55,65):primary?orange:RGB(37,46,56);
    if(d->itemState&ODS_SELECTED)fill=primary?RGB(230,140,30):RGB(53,65,77);
    ArenaMenuFill(d->hDC,r,fill);
    if(close){ArenaMenuText(d->hDC,r,L"\u00d7",white,FW_BOLD,ArenaMenuPx(w,14),DT_CENTER|DT_VCENTER|DT_SINGLELINE);return TRUE;}
    int pad=ArenaMenuPx(w,9), h=r.bottom-r.top;
    RECT icon=r;icon.left+=pad;icon.right=icon.left+ArenaMenuPx(w,23);icon.top+=h/4;icon.bottom-=h/4;
    ArenaMenuFill(d->hDC,icon,primary?RGB(228,140,25):RGB(54,64,76));
    LPCWSTR mark=primary?L"\u25b6":id==IDC_BUTTON2?L"P":L"S";
    ArenaMenuText(d->hDC,icon,mark,primary?RGB(28,24,17):orange,FW_BOLD,ArenaMenuPx(w,13),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    LPCWSTR title=primary?L"\u0411\u042b\u0421\u0422\u0420\u042b\u0419 \u0417\u0410\u041f\u0423\u0421\u041a PRIME":id==IDC_BUTTON2?L"\u0412\u044b\u0431\u0440\u0430\u0442\u044c \u043a\u043b\u0443\u0431\u043d\u044b\u0439 \u0430\u043a\u043a\u0430\u0443\u043d\u0442":L"\u0412\u043e\u0439\u0442\u0438 \u0432 \u0441\u0432\u043e\u0439 Steam";
    LPCWSTR sub=primary?L"\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0432\u044b\u0431\u043e\u0440 \u0441\u0432\u043e\u0431\u043e\u0434\u043d\u043e\u0433\u043e \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0430":id==IDC_BUTTON2?L"\u0420\u0443\u0447\u043d\u043e\u0439 \u0432\u044b\u0431\u043e\u0440 PRIME":L"\u0418\u0433\u0440\u0430\u0442\u044c \u043d\u0430 \u043b\u0438\u0447\u043d\u043e\u043c \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0435";
    RECT tx=r;tx.left=icon.right+pad;tx.right-=ArenaMenuPx(w,18);tx.top+=h/9;tx.bottom=r.top+h/2+2;
    ArenaMenuText(d->hDC,tx,title,primary?RGB(26,23,18):white,FW_BOLD,ArenaMenuPx(w,11),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    tx.top=r.top+h/2;tx.bottom=r.bottom-h/9;
    ArenaMenuText(d->hDC,tx,sub,primary?RGB(75,48,15):muted,FW_NORMAL,ArenaMenuPx(w,8),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    RECT arrow=r;arrow.left=arrow.right-ArenaMenuPx(w,17);
    ArenaMenuText(d->hDC,arrow,L"\u203a",primary?RGB(26,23,18):white,FW_BOLD,ArenaMenuPx(w,15),DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    if(d->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(d->hDC,&r);}return TRUE;
  }
  if(msg==WM_COMMAND){
    int id=LOWORD(wp);
    if(id==IDC_BUTTON1||id==IDC_BUTTON2||id==IDC_BUTTON3){EndDialog(w,id);return TRUE;}
    if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
  }
  if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
  if(msg==WM_NCDESTROY)RemovePropA(w,"ArenaLaunchIcon");
  return FALSE;
}
// The personal route never uses a floating license, password, launch script or
// an invented executable. It respects enabled sections and RunProgram.
static const char *ARENA_STEAM_MAIN="steam://open/main";
static BOOL ArenaSafeSteamArgs(const char *arg)
{
  return IsStrEmpty(arg)||!lstrcmpi(arg,"-silent")||!lstrcmpi(arg,ARENA_STEAM_MAIN);
}
static const CShortcut* ArenaFindSteam(const CSheet **out)
{
  const CShortcut *found=NULL;*out=NULL;
  int best=0;BOOL ambiguous=FALSE;
  for(int n=0;n<g_content.GetCount();++n){
    const CSheet *sheet=&g_content[n];
    if(!sheet->IsCurrentlyEnabled()||(sheet->GetRulesPath()[0]&&sheet!=GetActiveSheet()))continue;
    for(int k=0;k<sheet->GetCount();++k){
      const CShortcut& sh=(*sheet)[k];
      CRealShortcut r(sh);
      if(!IsStrEmpty(r.GetFloatLic())||!ArenaSafeSteamArgs(r.GetArg())||
        !IsStrEmpty(r.GetScript1())||lstrcmpi(PathFindFileName(r.GetExePath()),"steam.exe")||
        !IsFileExist(r.GetExePath()))continue;
      int rank=!lstrcmpi(sh.GetName(),"Steam Personal")?3:!lstrcmpi(sh.GetName(),"Steam")?2:1;
      if(rank>best){best=rank;found=&sh;*out=sheet;ambiguous=FALSE;}
      else if(rank==best)ambiguous=TRUE;
    }
  }
  if(ambiguous){*out=NULL;return NULL;}return found;
}
static BOOL ArenaPersonalBlocked()
{
  if(CFloatLic::HasActiveLicenses()||FindProcess("cs2.exe")!=-1){
    MessageBoxW(GetMainWnd(),L"\u0421\u043d\u0430\u0447\u0430\u043b\u0430 \u0437\u0430\u0432\u0435\u0440\u0448\u0438\u0442\u0435 \u0438\u0433\u0440\u0443 \u0438 \u0432\u044b\u0439\u0434\u0438\u0442\u0435 \u0438\u0437 \u043a\u043b\u0443\u0431\u043d\u043e\u0433\u043e \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0430 Steam. \u0415\u0441\u043b\u0438 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u044f \u0435\u0449\u0451 \u0437\u0430\u043d\u044f\u0442\u0430, \u043e\u0431\u0440\u0430\u0442\u0438\u0442\u0435\u0441\u044c \u043a \u0430\u0434\u043c\u0438\u043d\u0438\u0441\u0442\u0440\u0430\u0442\u043e\u0440\u0443.",L"ARENA 5x5",MB_OK|MB_ICONINFORMATION);
    return TRUE;
  }
  return FALSE;
}
static BOOL ArenaInstalledSteam(char *path)
{
  char dir[MAX_PATH]="";
  ReadRegStr(HKLM,"SOFTWARE\\Valve\\Steam","InstallPath",dir,"");
  if(IsStrEmpty(dir))ReadRegStr64(HKLM,"SOFTWARE\\Valve\\Steam","InstallPath",dir,"");
  if(IsStrEmpty(dir))lstrcpyn(dir,"%ProgramFiles(x86)%\\Steam",MAX_PATH);
  DoEnvironmentSubst(dir,MAX_PATH);
  if(!PathAppend(dir,"steam.exe")||!IsFileExist(dir))return FALSE;
  lstrcpyn(path,dir,MAX_PATH);return TRUE;
}
static void ArenaRunPersonalSteam()
{
  if(ArenaPersonalBlocked())return;
  // Use the actual Steam executable and request its visible main window,
  // even when Steam is already running in the tray. Never pass credentials.
  const CSheet *sheet=NULL;
  const CShortcut *sh=ArenaFindSteam(&sheet);
  if(sh){
    CRealShortcut r(*sh);
    CShortcut personal(r.GetName(),r.GetExePath(),ARENA_STEAM_MAIN,r.GetCWD(),
      r.GetIconPath(),r.GetIconIdx(),r.GetPassword(),r.GetAllowOnlyOne(),
      r.GetRunAsDomain(),r.GetRunAsUser(),r.GetRunAsPassword(),SW_SHOWNORMAL,
      r.GetVCDNum(),r.GetVCDPath(),r.GetSaver(),r.GetSShotPath(),
      r.GetDescription(),r.GetScript1(),r.GetGroup(),r.GetFloatLic());
    // A configured shortcut uses the same execution path as CSheetWindow::ExecShortcut.
    RunProgram(&personal,FALSE,sheet,TRUE,3);return;
  }
  TCFGLIST2 &list=user_tools;
  char path[MAX_PATH]="";int matches=0;
  for(int n=0;n<list.size();++n){
    if(!list[n].IsActive())continue;
    CPathExpander p(list[n].GetParm2());
    if(!lstrcmpi(PathFindFileName(p.GetPath()),"steam.exe")&&IsFileExist(p.GetPath())){
      if(!matches||lstrcmpi(path,p.GetPath()))++matches;
      lstrcpyn(path,p.GetPath(),MAX_PATH);
    }
  }
  if(matches!=1&&!ArenaInstalledSteam(path)){
    MessageBoxW(GetMainWnd(),L"Steam.exe \u043d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d. \u041f\u0440\u043e\u0432\u0435\u0440\u044c\u0442\u0435 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0443 Steam \u043d\u0430 \u044d\u0442\u043e\u043c \u043a\u043e\u043c\u043f\u044c\u044e\u0442\u0435\u0440\u0435.",L"ARENA 5x5",MB_OK|MB_ICONERROR);
    return;
  }
  // Administrator-installed ARENA button is a dedicated Steam shortcut, not an arbitrary
  // file-open operation. Match CQLItem::Execute for this fixed steam.exe target only.
  // All session, service, shell and license manager checks in RunProgram remain active.
  CShortcut personal("Steam",path,ARENA_STEAM_MAIN);
  RunProgram(&personal,FALSE,NULL,FALSE,3);
}

void RunArenaPrime()
{
  const CSheet *sheet = NULL;
  const CShortcut *sh = FindArenaPrimeShortcut(&sheet);
  if ( !sh )
     {
       MessageBoxW(GetMainWnd(),
         L"No unique enabled CS2 Prime shortcut with a configured floating license was found. In Runpad settings, name the licensed game shortcut CS2 Prime. If its section has access rules, open that section first.",
         L"ARENA 5x5 - CS2 Prime",MB_OK | MB_ICONINFORMATION);
       return;
     }
  static BOOL choosing=FALSE;
  if(choosing)return;
  choosing=TRUE;
  CRealShortcut r(*sh);
  HICON icon=NULL;
  if(!IsStrEmpty(r.GetIconPath())&&!IsPictureFile(r.GetIconPath()))
     ExtractIconEx(r.GetIconPath(),r.GetIconIdx(),&icon,NULL,1);
  int choice=(int)DialogBoxParamW(our_instance,MAKEINTRESOURCEW(IDD_ARENA_LAUNCH),GetMainWnd(),ArenaLaunchProc,(LPARAM)icon);
  if(icon)DestroyIcon(icon);
  // Resolve again after the modal dialog, since the shell may refresh its configuration.
  if(choice==IDC_BUTTON3)ArenaRunPersonalSteam();
  else if(choice==IDC_BUTTON1||choice==IDC_BUTTON2){
    sheet=NULL;sh=FindArenaPrimeShortcut(&sheet);
    if(sh)RunProgram(sh,FALSE,sheet,TRUE,choice==IDC_BUTTON1?2:TRUE);
  }
  choosing=FALSE;
}





CQLItem::CQLItem()
{
  name[0] = 0;
  exe[0] = 0;
  arg[0] = 0;
  icon_big = NULL;
  icon_small = NULL;
}


CQLItem::CQLItem(const CQLItem &other)
{
  lstrcpy(name,other.name);
  lstrcpy(exe,other.exe);
  lstrcpy(arg,other.arg);
  icon_big = other.icon_big ? CopyIcon(other.icon_big) : NULL;
  icon_small = other.icon_small ? CopyIcon(other.icon_small) : NULL;
}


CQLItem::~CQLItem()
{
  Free();
}


CQLItem& CQLItem::operator = (const CQLItem &other)
{
  Free();

  lstrcpy(name,other.name);
  lstrcpy(exe,other.exe);
  lstrcpy(arg,other.arg);
  icon_big = other.icon_big ? CopyIcon(other.icon_big) : NULL;
  icon_small = other.icon_small ? CopyIcon(other.icon_small) : NULL;

  return *this;
}


void CQLItem::Load(const char *s_exe,const char *s_arg,const char *s_name)
{
  Free();

  SHFILEINFO i;
  ZeroMemory(&i,sizeof(i));
  SHGetFileInfo(s_exe,0,&i,sizeof(i),SHGFI_ICON | SHGFI_SMALLICON);
  icon_small = i.hIcon ? i.hIcon : CopyIcon(LoadIcon(NULL,IDI_APPLICATION));
  ZeroMemory(&i,sizeof(i));
  SHGetFileInfo(s_exe,0,&i,sizeof(i),SHGFI_ICON | SHGFI_LARGEICON);
  icon_big = i.hIcon ? i.hIcon : CopyIcon(LoadIcon(NULL,IDI_APPLICATION));

  lstrcpy(name,s_name);
  lstrcpy(exe,s_exe);
  lstrcpy(arg,s_arg);
}


void CQLItem::Free()
{
  if ( icon_big )
     DestroyIcon(icon_big);
  if ( icon_small )
     DestroyIcon(icon_small);

  icon_big = NULL;
  icon_small = NULL;
  name[0] = 0;
  exe[0] = 0;
  arg[0] = 0;
}


void CQLItem::Execute()
{
  if ( !lstrcmpi(exe,ARENA_CS2_ACTION) )
     {
       RunArenaPrime();
       return;
     }
  CShortcut sh(name,exe,arg);
  RunProgram(&sh,FALSE,NULL,FALSE);
}


CQuickLaunch::CQuickLaunch(HWND main_window,HWND panel_window)
{
  w_main = main_window;
  w_panel = panel_window;
  
  tooltip = CreateWindowEx(WS_EX_TOPMOST,TOOLTIPS_CLASS,NULL,TTS_NOPREFIX | TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,NULL,NULL,our_instance,NULL);
  SetWindowPos(tooltip,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  SendMessage(tooltip,TTM_ACTIVATE,TRUE,0);

  LoadItems();
  SetTooltips();
}


CQuickLaunch::~CQuickLaunch()
{
  DestroyWindow(tooltip);
}


int CQuickLaunch::GetCount() const
{
  return qlitems.size();
}


CQLItem* CQuickLaunch::GetItemAt(int num)
{
  if ( num >= 0 && num < GetCount() )
     {
       return &qlitems[num];
     }
  else
     {
       return NULL;
     }
}


const CQLItem* CQuickLaunch::GetItemAt(int num) const
{
  if ( num >= 0 && num < GetCount() )
     {
       return &qlitems[num];
     }
  else
     {
       return NULL;
     }
}


void CQuickLaunch::GetItemDim(int *_w,int *_h)
{
  const int pad = 3;
  *_w = 16+2*pad;
  *_h = 16+2*pad;
}


void CQuickLaunch::GetItemRect(int num,RECT *r)
{
  if ( num < 0 || num >= GetCount() )
     {
       SetRectEmpty(r);
     }
  else
     {
       const THEME2D *i = Get2DTheme();
       int w,h;
       
       GetItemDim(&w,&h);
       r->left = i->button_pad+i->divider_width+num*w;
       r->right = r->left+w;
       r->top = i->transparent_pad + (i->panel_height-h)/2;
       r->bottom = r->top + h;
     }
}


void CQuickLaunch::SetTooltips(void)
{
  if ( w_panel )
     {
       const int old_count = SendMessage(tooltip,TTM_GETTOOLCOUNT,0,0);
       
       for ( int n = 0; n < old_count; n++ )
           {
             TOOLINFO i;

             ZeroMemory(&i,sizeof(i));
             i.cbSize = sizeof(i);
             i.hwnd = w_panel;
             i.uId = n;
             
             SendMessage(tooltip,TTM_DELTOOL,0,(int)&i);
           }
       
       for ( int n = 0; n < GetCount(); n++ )
           {
             TOOLINFO i;

             ZeroMemory(&i,sizeof(i));
             i.cbSize = sizeof(i);
             i.uFlags = TTF_SUBCLASS;
             i.hwnd = w_panel;
             i.uId = n;
             i.hinst = NULL;
             i.lpszText = LPSTR_TEXTCALLBACK;
             GetItemRect(n,&i.rect);
             
             SendMessage(tooltip,TTM_ADDTOOL,0,(int)&i);
           }
     }
}


void CQuickLaunch::OnNotifyMessage(NMHDR *i)
{
  if ( i && i->hwndFrom == tooltip && i->code == TTN_GETDISPINFO )
     DisplayTip((NMTTDISPINFO*)i);
}


void CQuickLaunch::DisplayTip(NMTTDISPINFO *i)
{
  SendMessage(tooltip,TTM_SETTIPBKCOLOR,theme.tooltip_back,0);
  SendMessage(tooltip,TTM_SETTIPTEXTCOLOR,theme.tooltip_text,0);
  SendMessage(tooltip,TTM_SETMAXTIPWIDTH,0,300);

  int idx = i->hdr.idFrom;

  if ( idx >= 0 && idx < GetCount() )
     {
       static char s[MAX_PATH];  //must be static!
       lstrcpyn(s,qlitems[idx].name,sizeof(s)-1);
       i->lpszText = s;
     }
  else
     {
       i->lpszText = "";
     }

  i->szText[0] = 0;
  i->hinst = NULL;
  i->uFlags = 0;
}


int CQuickLaunch::GetControlWidth(void)
{
  if ( GetCount() == 0 )
     {
       return 0;
     }
  else
     {
       int w,h;
       GetItemDim(&w,&h);
       return w * GetCount() + Get2DTheme()->divider_width;
     }
}


void CQuickLaunch::OnPaint(HDC hdc,int hl,BOOL down)
{
  if ( GetCount() )
     {
       for ( int n = 0; n < GetCount(); n++ )
           {
             RECT r;
             int x,y,w,h;

             GetItemRect(n,&r);

             w = r.right - r.left;
             h = r.bottom - r.top;
             x = r.left + (w - 16)/2;
             y = r.top + (h - 16)/2;

             if ( hl == n )
                {
                  DrawIconHLInternal(hdc,&r,100);

                  if ( down )
                     {
                       x++;
                       y++;
                     }
                }

             DrawIconEx(hdc,x,y,qlitems[n].icon_small,16,16,0,NULL,DI_NORMAL);
           }

       //divider
       {
         const THEME2D *i = Get2DTheme();
         RECT r;
         int w,h;
         
         GetItemDim(&w,&h);
         r.left = i->button_pad + i->divider_width + GetCount() * w;
         r.right = r.left + i->divider_width;
         r.top = i->transparent_pad;
         r.bottom = r.top + i->panel_height;
         Draw_Theme_Bitmap(hdc,&r,i->divider);
       }
     }
}


void CQuickLaunch::OnClick(int message,int wParam,int lParam)
{
  if ( message == WM_LBUTTONDOWN || message == WM_LBUTTONUP )
     {
       int n;
       POINT p;

       p.x = LOWORD(lParam);
       p.y = HIWORD(lParam);

       for ( n = 0; n < GetCount(); n++ )
           {
             RECT r;
             
             GetItemRect(n,&r);
             
             if ( PtInRect(&r,p) )
                {
                  InvalidateRect(w_panel,&r,FALSE);
                  if ( message == WM_LBUTTONUP )
                     {
                       if ( !IsAnyChildWindows() )
                          ExecItem(n);
                     }
                  break;
                }
           }
     }
}


void CQuickLaunch::LoadItems(void)
{
  qlitems.clear();

  TCFGLIST2 &list = user_tools;
  
  for ( int n = 0; n < list.size(); n++ )
      {
        if ( list[n].IsActive() )
           {
             CPathExpander cmd(list[n].GetParm2());
             qlitems.push_back(CQLItem());
             qlitems.back().Load(cmd.GetPath(),"",list[n].GetParm1());
           }
      }


}


void CQuickLaunch::ExecItem(int num)
{
  if ( num >= 0 && num < GetCount() )
     {
       qlitems[num].Execute();
     }
}


void CQuickLaunch::OnConfigChange()
{
  LoadItems();
  SetTooltips();
}


void CQuickLaunch::OnDisplayChange(int sw,int sh)
{
  SetTooltips();
}


void ExecQLItem(void *obj)
{
  CQLItem *ql = (CQLItem*)obj;
  if ( ql )
     ql->Execute();
}
