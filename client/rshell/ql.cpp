
#include "include.h"

/* ARENA: resolve the administrator-configured licensed shortcut at click time.
   Never launch a generic CS2 executable or invent a license pool. */
static const char *ARENA_CS2_ACTION = "arena-internal:cs2-prime";

// Game IDs are fixed; no client-supplied paths or license names.
struct ArenaGameInfo { LPCWSTR title; LPCWSTR mark; COLORREF accent; };
static const ArenaGameInfo arenaGames[]={
  {L"Counter-Strike 2",L"CS2",RGB(255,173,50)},
  {L"PUBG: BATTLEGROUNDS",L"PUBG",RGB(242,190,52)},
  {L"GTA Online",L"GTA",RGB(105,205,117)},
  {L"Rust",L"RUST",RGB(246,113,91)}
};
struct ArenaLaunchData { HICON icon; int game; };
// Normalize punctuation, spaces, underscores and case, without using license paths.
static std::string ArenaGameNameKey(const char *s)
{
  std::string key;
  for(;s&&*s;++s){
    unsigned char c=(unsigned char)*s;
    if(c>='A'&&c<='Z')c=(unsigned char)(c-'A'+'a');
    if((c>='a'&&c<='z')||(c>='0'&&c<='9'))key+=(char)c;
  }
  return key;
}
static int ArenaOtherRank(const CShortcut& sh,int game)
{
  if(IsStrEmpty(sh.GetFloatLic()))return 0;
  const char *n=sh.GetName();
  if(game==3){
    if(!lstrcmpi(n,"Rust")||!lstrcmpi(n,"Rust Online")||!lstrcmpi(n,"Rust Club")||!lstrcmpi(n,"Rust Account"))return 3;
    if(!lstrcmpi(n,"Rust Prime"))return 2;
    if(!StrStrI(n,"rustdesk")&&StrStrI(n,"rust")&&(StrStrI(n,"club")||StrStrI(n,"prime")||StrStrI(n,"account")))return 1;
    return 0;
  }
  const std::string key=ArenaGameNameKey(n);
  if(game==1){
    if(key.find("mobile")!=std::string::npos||key.find("gameloop")!=std::string::npos||key.find("testserver")!=std::string::npos||key.find("pubglite")!=std::string::npos)return 0;
    if(key=="arenapubg")return 10;
    if(key=="pubgprime"||key=="pubgclub"||key=="pubgaccount"||key=="battlegroundprime"||key=="battlegroundsprime")return 7;
    if(key=="pubg"||key=="pubgbattleground"||key=="pubgbattlegrounds"||key=="battleground"||key=="battlegrounds"||key=="playerunknownsbattlegrounds")return 5;
    if(key.find("pubg")!=std::string::npos||key.find("battleground")!=std::string::npos)return 2;
  }
  if(game==2){
    if(key.find("fivem")!=std::string::npos||key.find("rage")!=std::string::npos||key.find("samp")!=std::string::npos||key.find("roleplay")!=std::string::npos)return 0;
    if(key=="arenagtaonline")return 10;
    if(key=="gtaonlineclub"||key=="gtaclub"||key=="gtaonlineaccount"||key=="gtaonlineprime")return 7;
    if(key=="gtaonline"||key=="gtavonline"||key=="gta5online"||key=="grandtheftautoonline"||key=="grandtheftautovonline"||key=="grandtheftauto5online")return 6;
    if(key=="gta"||key=="gtav"||key=="gta5"||key=="grandtheftautov"||key=="grandtheftauto5")return 4;
    if(key.find("gtaonline")!=std::string::npos||key.find("gtavonline")!=std::string::npos||key.find("gta5online")!=std::string::npos||key.find("grandtheftautoonline")!=std::string::npos)return 3;
    if(key.find("gtav")==0||key.find("gta5")==0||key.find("grandtheftautov")==0||key.find("grandtheftauto5")==0)return 2;
  }
  return 0;
}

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

static const CShortcut* FindArenaPrimeShortcut(const CSheet **out_sheet,int game=0)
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
            int rank = game==0?ArenaPrimeRank(sh):ArenaOtherRank(sh,game);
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

// Diagnostic shows only configured shortcut display names, never account data,
// license paths, command lines or credentials. Do not guess an ambiguous pool.
static void ArenaReportMissingGame(int game)
{
  std::wstring msg=L"\u041d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d \u043e\u0434\u0438\u043d \u043f\u043e\u0434\u0445\u043e\u0434\u044f\u0449\u0438\u0439 \u044f\u0440\u043b\u044b\u043a \u0441 \u043f\u043b\u0430\u0432\u0430\u044e\u0449\u0435\u0439 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0435\u0439.\r\n";
  msg+=game==1?L"\u0414\u043b\u044f \u0442\u043e\u0447\u043d\u043e\u0439 \u043f\u0440\u0438\u0432\u044f\u0437\u043a\u0438 \u043d\u0430\u0437\u043e\u0432\u0438\u0442\u0435 \u043d\u0443\u0436\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a ARENA PUBG.\r\n":L"\u0414\u043b\u044f \u0442\u043e\u0447\u043d\u043e\u0439 \u043f\u0440\u0438\u0432\u044f\u0437\u043a\u0438 \u043d\u0430\u0437\u043e\u0432\u0438\u0442\u0435 \u043d\u0443\u0436\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a ARENA GTA ONLINE.\r\n";
  msg+=L"\r\n\u0414\u043e\u0441\u0442\u0443\u043f\u043d\u044b\u0435 \u044f\u0440\u043b\u044b\u043a\u0438 \u0441 \u043f\u043b\u0430\u0432\u0430\u044e\u0449\u0435\u0439 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0435\u0439:\r\n";
  int total=0;
  for(int n=0;n<g_content.GetCount();++n){
    const CSheet *sheet=&g_content[n];
    if(!sheet->IsCurrentlyEnabled()||(sheet->GetRulesPath()[0]&&sheet!=GetActiveSheet()))continue;
    for(int k=0;k<sheet->GetCount();++k){
      const CShortcut& sh=(*sheet)[k];
      if(IsStrEmpty(sh.GetFloatLic()))continue;
      ++total;
      if(total>22)continue;
      WCHAR name[128]={0};
      MultiByteToWideChar(CP_ACP,0,sh.GetName(),-1,name,128);
      msg+=L"  - ";msg+=name;
      if(ArenaOtherRank(sh,game))msg+=L" *";
      if(dont_show_empty_icons&&CRealShortcut(sh).IsEmptyShortcut(det_empty_icons_by_icon_path))msg+=L" (\u043f\u0443\u0441\u0442\u043e\u0439)";
      msg+=L"\r\n";
    }
  }
  if(!total)msg+=L"(\u043d\u0435\u0442)\r\n";
  if(total>22)msg+=L"...\r\n";
  msg+=L"\r\n* \u2014 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0435 \u043f\u043e \u043d\u0430\u0437\u0432\u0430\u043d\u0438\u044e. \u041f\u043e\u043a\u0430\u0436\u0438\u0442\u0435 \u044d\u0442\u043e \u043e\u043a\u043d\u043e \u0430\u0434\u043c\u0438\u043d\u0438\u0441\u0442\u0440\u0430\u0442\u043e\u0440\u0443.";
  MessageBoxW(GetMainWnd(),msg.c_str(),arenaGames[game].title,MB_OK|MB_ICONINFORMATION);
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
  ArenaLaunchData *data=(ArenaLaunchData*)(msg==WM_INITDIALOG?(HANDLE)lp:GetPropA(w,"ArenaLaunchData"));
  int game=data?data->game:0;
  const ArenaGameInfo& info=arenaGames[game];
  const COLORREF bg=RGB(17,22,28), muted=RGB(159,173,188), white=RGB(241,244,248), orange=info.accent;
  if(msg==WM_INITDIALOG){
    SetPropA(w,"ArenaLaunchData",(HANDLE)lp);
    SetWindowTextW(GetDlgItem(w,IDC_BUTTON1),game==0?L"\u0411\u044b\u0441\u0442\u0440\u044b\u0439 \u0437\u0430\u043f\u0443\u0441\u043a PRIME":L"\u0411\u044b\u0441\u0442\u0440\u044b\u0439 \u0437\u0430\u043f\u0443\u0441\u043a");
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
    RECT cover=ArenaMenuRect(w,13,13,78,72);ArenaMenuFill(dc,cover,game==0?RGB(246,153,38):orange);
    HICON icon=data?data->icon:NULL;
    if(icon){
      int sz=ArenaMenuPx(w,36);
      DrawIconEx(dc,(cover.left+cover.right-sz)/2,(cover.top+cover.bottom-sz)/2,icon,sz,sz,0,NULL,DI_NORMAL);
    } else ArenaMenuText(dc,cover,info.mark,RGB(27,28,31),FW_BOLD,ArenaMenuPx(w,18),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    ArenaMenuText(dc,ArenaMenuRect(w,88,12,309,23),L"ARENA 5x5 GAMING",muted,FW_BOLD,ArenaMenuPx(w,8),DT_SINGLELINE|DT_VCENTER);
    ArenaMenuText(dc,ArenaMenuRect(w,88,24,337,45),info.title,white,FW_BOLD,ArenaMenuPx(w,game==1?12:16),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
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
    if(d->itemState&ODS_SELECTED)fill=primary?(game==0?RGB(230,140,30):RGB(GetRValue(orange)*8/10,GetGValue(orange)*8/10,GetBValue(orange)*8/10)):RGB(53,65,77);
    ArenaMenuFill(d->hDC,r,fill);
    if(close){ArenaMenuText(d->hDC,r,L"\u00d7",white,FW_BOLD,ArenaMenuPx(w,14),DT_CENTER|DT_VCENTER|DT_SINGLELINE);return TRUE;}
    int pad=ArenaMenuPx(w,9), h=r.bottom-r.top;
    RECT icon=r;icon.left+=pad;icon.right=icon.left+ArenaMenuPx(w,23);icon.top+=h/4;icon.bottom-=h/4;
    ArenaMenuFill(d->hDC,icon,primary?(game==0?RGB(228,140,25):RGB(GetRValue(orange)*8/10,GetGValue(orange)*8/10,GetBValue(orange)*8/10)):RGB(54,64,76));
    LPCWSTR mark=primary?L"\u25b6":id==IDC_BUTTON2?L"P":L"S";
    ArenaMenuText(d->hDC,icon,mark,primary?RGB(28,24,17):orange,FW_BOLD,ArenaMenuPx(w,13),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    LPCWSTR title=primary?(game==0?L"\u0411\u042b\u0421\u0422\u0420\u042b\u0419 \u0417\u0410\u041f\u0423\u0421\u041a PRIME":L"\u0411\u042b\u0421\u0422\u0420\u042b\u0419 \u0417\u0410\u041f\u0423\u0421\u041a"):id==IDC_BUTTON2?L"\u0412\u044b\u0431\u0440\u0430\u0442\u044c \u043a\u043b\u0443\u0431\u043d\u044b\u0439 \u0430\u043a\u043a\u0430\u0443\u043d\u0442":L"\u0412\u043e\u0439\u0442\u0438 \u0432 \u0441\u0432\u043e\u0439 Steam";
    LPCWSTR sub=primary?L"\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0432\u044b\u0431\u043e\u0440 \u0441\u0432\u043e\u0431\u043e\u0434\u043d\u043e\u0433\u043e \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0430":id==IDC_BUTTON2?(game==0?L"\u0420\u0443\u0447\u043d\u043e\u0439 \u0432\u044b\u0431\u043e\u0440 PRIME":L"\u0420\u0443\u0447\u043d\u043e\u0439 \u0432\u044b\u0431\u043e\u0440 \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0430"):L"\u0418\u0433\u0440\u0430\u0442\u044c \u043d\u0430 \u043b\u0438\u0447\u043d\u043e\u043c \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u0435";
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
  if(msg==WM_NCDESTROY)RemovePropA(w,"ArenaLaunchData");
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

void RunArenaGameMode(int game,int requested)
{
  if(requested!=0&&requested!=IDC_BUTTON1&&requested!=IDC_BUTTON2&&requested!=IDC_BUTTON3)return;
  if(game<0||game>3)return;
  const CSheet *sheet = NULL;
  const CShortcut *sh = FindArenaPrimeShortcut(&sheet,game);
  if ( !sh )
     {
       if(game==1||game==2){ArenaReportMissingGame(game);return;}
       MessageBoxW(GetMainWnd(),
         game==0?L"No unique enabled CS2 Prime shortcut with a configured floating license was found. In Runpad settings, name the licensed game shortcut CS2 Prime. If its section has access rules, open that section first.":L"\u041d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d \u043e\u0434\u043d\u043e\u0437\u043d\u0430\u0447\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a \u0438\u0433\u0440\u044b \u0441 \u043f\u043b\u0430\u0432\u0430\u044e\u0449\u0435\u0439 \u043b\u0438\u0446\u0435\u043d\u0437\u0438\u0435\u0439. \u041f\u0440\u043e\u0432\u0435\u0440\u044c\u0442\u0435 \u043d\u0430\u0437\u0432\u0430\u043d\u0438\u0435 \u0438 \u0434\u043e\u0441\u0442\u0443\u043f\u043d\u043e\u0441\u0442\u044c \u0440\u0430\u0437\u0434\u0435\u043b\u0430 \u0432 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430\u0445 Runpad.",
         arenaGames[game].title,MB_OK | MB_ICONINFORMATION);
       return;
     }
  static BOOL choosing=FALSE;
  if(choosing)return;
  choosing=TRUE;
  int choice=requested;
  if(!choice){
    CRealShortcut r(*sh);
    HICON icon=NULL;
    if(!IsStrEmpty(r.GetIconPath())&&!IsPictureFile(r.GetIconPath()))
       ExtractIconEx(r.GetIconPath(),r.GetIconIdx(),&icon,NULL,1);
    ArenaLaunchData data={icon,game};
    choice=(int)DialogBoxParamW(our_instance,MAKEINTRESOURCEW(IDD_ARENA_LAUNCH),GetMainWnd(),ArenaLaunchProc,(LPARAM)&data);
    if(icon)DestroyIcon(icon);
  }
  // Resolve again after the modal dialog, since the shell may refresh its configuration.
  if(choice==IDC_BUTTON3)ArenaRunPersonalSteam();
  else if(choice==IDC_BUTTON1||choice==IDC_BUTTON2){
    sheet=NULL;sh=FindArenaPrimeShortcut(&sheet,game);
    int mode=game==0?(choice==IDC_BUTTON1?2:1):(2+game*2+(choice==IDC_BUTTON2?1:0));
    if(sh)RunProgram(sh,FALSE,sheet,TRUE,mode);
  }
  choosing=FALSE;
}

void RunArenaGame(int game){RunArenaGameMode(game,0);}
void RunArenaPrime(){RunArenaGame(0);}

// Fixed, administrator-configured shortcuts only. Never execute a path supplied by HTML.
static BOOL ArenaToolName(const char *name,int tool)
{
  WCHAR n[256]={0};
  if(!MultiByteToWideChar(CP_ACP,0,name,-1,n,256))return FALSE;
  switch(tool){
    case 1:return !lstrcmpiW(n,L"Discord");
    case 2:return !lstrcmpiW(n,L"FACEIT")||!lstrcmpiW(n,L"FACEIT AC")||!lstrcmpiW(n,L"FACEIT Anti-Cheat");
    case 3:return !lstrcmpiW(n,L"Telegram");
    case 4:return !lstrcmpiW(n,L"Chrome")||!lstrcmpiW(n,L"Google Chrome")||!lstrcmpiW(n,L"\u0411\u0440\u0430\u0443\u0437\u0435\u0440")||!lstrcmpiW(n,L"Browser")||!lstrcmpiW(n,L"\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442")||!lstrcmpiW(n,L"Internet")||!lstrcmpiW(n,L"Yandex Browser")||!lstrcmpiW(n,L"\u042f\u043d\u0434\u0435\u043a\u0441 \u0411\u0440\u0430\u0443\u0437\u0435\u0440")||!lstrcmpiW(n,L"Microsoft Edge")||!lstrcmpiW(n,L"Firefox");
    case 5:return !lstrcmpiW(n,L"\u041a\u0430\u0437\u0430\u0445\u0442\u0435\u043b\u0435\u043a\u043e\u043c")||!lstrcmpiW(n,L"Kazakhtelecom")||!lstrcmpiW(n,L"Kazaktelecom")||!lstrcmpiW(n,L"KTZ")||!lstrcmpiW(n,L"KAZ")||!lstrcmpiW(n,L"ARENA KAZ");
    case 6:return !lstrcmpiW(n,L"Freedom")||!lstrcmpiW(n,L"FRE")||!lstrcmpiW(n,L"ARENA FRE");
  }
  return FALSE;
}
// Network actions resolve only existing administrator-configured shortcuts.
// Never synthesize router commands or search arbitrary files on the client.
static BOOL ArenaNetworkFile(const char *path,int tool)
{
  if(tool<5||tool>6||IsStrEmpty(path))return FALSE;
  const char *ext=PathFindExtension(path);
  if(lstrcmpi(ext,".bat")&&lstrcmpi(ext,".cmd")&&lstrcmpi(ext,".exe"))return FALSE;
  char base[MAX_PATH]="";
  lstrcpyn(base,PathFindFileName(path),MAX_PATH);
  PathRemoveExtension(base);
  return ArenaToolName(base,tool);
}
// The original section is opened using the same enabled-index route as
// window.external.setSheetActive. Do not bypass its access restrictions.
// Dedicated provider section outranks generic Internet / browser sections.
static BOOL ArenaIsProviderSheet(const CSheet *sheet)
{
  WCHAR n[256]={0};
  if(!MultiByteToWideChar(CP_ACP,0,sheet->GetName(),-1,n,256))return FALSE;
  std::wstring key;
  for(int i=0;n[i];++i){
    WCHAR c=n[i];
    if(c==L' '||c==L'-'||c==L'_'||c==L'/'||c==L':')continue;
    key+=c;
  }
  return !lstrcmpiW(key.c_str(),L"\u0412\u044b\u0431\u043e\u0440\u0438\u043d\u0442\u0435\u0440\u043d\u0435\u0442\u0430")||
         !lstrcmpiW(key.c_str(),L"\u041f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0435\u043d\u0438\u0435\u0438\u043d\u0442\u0435\u0440\u043d\u0435\u0442\u0430")||
         !lstrcmpiW(key.c_str(),L"\u0412\u044b\u0431\u043e\u0440\u043f\u0440\u043e\u0432\u0430\u0439\u0434\u0435\u0440\u0430")||
         !lstrcmpiW(key.c_str(),L"Internetselection");
}
static BOOL ArenaOpenInternetSheet(BOOL providers=FALSE)
{
  int idx=0,found=-1,count=0,best=0;
  SYSTEMTIME st;GetLocalTime(&st);
  for(int n=0;n<g_content.GetCount();++n){
    const CSheet *sheet=&g_content[n];
    if(!sheet->IsCurrentlyEnabled(&st))continue;
    WCHAR name[256]={0};
    MultiByteToWideChar(CP_ACP,0,sheet->GetName(),-1,name,256);
    BOOL dedicated=ArenaIsProviderSheet(sheet);
    BOOL internet=sheet->IsInternetSheet()||!lstrcmpiW(name,L"\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442")||!lstrcmpiW(name,L"Internet");
    int rank=providers?(dedicated?2:internet?1:0):(internet&&!dedicated?2:0);
    if(rank>best){best=rank;found=idx;count=1;}
    else if(rank&&rank==best)++count;
    ++idx;
  }
  if(count==1){PostMessage(GetMainWnd(),RS_SETSHEETACTIVEBYIDX,found,TRUE);return TRUE;}
  return FALSE;
}
// Recognize common configured browser executables, without inventing a path.
static BOOL ArenaBrowserFile(const char *path)
{
  const char *f=PathFindFileName(path);
  return !lstrcmpi(f,"chrome.exe")||!lstrcmpi(f,"browser.exe")||
         !lstrcmpi(f,"msedge.exe")||!lstrcmpi(f,"firefox.exe")||
         !lstrcmpi(f,"opera.exe");
}
// Only names containing a full provider name, or explicit aliases, are
// considered. Do not guess at numbered per-PC scripts or their arguments.
static int ArenaShortcutRank(const char *name,const char *path,int tool)
{
  if(ArenaToolName(name,tool))return 3;
  if(tool==4&&ArenaBrowserFile(path))return 1;
  if(tool>=5){
    if(ArenaNetworkFile(path,tool))return 2;
    WCHAR n[256]={0};
    MultiByteToWideChar(CP_ACP,0,name,-1,n,256);
    // No fuzzy matching of arbitrary numbered scripts.
    if(tool==5&&(!lstrcmpiW(n,L"\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442 \u041a\u0430\u0437\u0430\u0445\u0442\u0435\u043b\u0435\u043a\u043e\u043c")||!lstrcmpiW(n,L"\u041a\u0430\u0437\u0430\u0445\u0442\u0435\u043b\u0435\u043a\u043e\u043c \u0438\u043d\u0442\u0435\u0440\u043d\u0435\u0442")||!lstrcmpiW(n,L"Kazakhtelecom Internet")||!lstrcmpiW(n,L"Kazaktelecom Internet")))return 3;
    if(tool==6&&(!lstrcmpiW(n,L"Freedom Internet")||!lstrcmpiW(n,L"\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442 Freedom")||!lstrcmpiW(n,L"Freedom \u0438\u043d\u0442\u0435\u0440\u043d\u0435\u0442")))return 3;
  }
  return 0;
}
static BOOL ArenaConfirmNetwork(int tool)
{
  if(tool<5)return TRUE;
  return MessageBoxW(GetMainWnd(),tool==5?
    L"\u041f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0438\u0442\u044c \u044d\u0442\u043e\u0442 \u043a\u043e\u043c\u043f\u044c\u044e\u0442\u0435\u0440 \u043d\u0430 \u041a\u0430\u0437\u0430\u0445\u0442\u0435\u043b\u0435\u043a\u043e\u043c? \u0412\u043e \u0432\u0440\u0435\u043c\u044f \u0438\u0433\u0440\u044b \u0432\u043e\u0437\u043c\u043e\u0436\u0435\u043d \u0440\u0430\u0437\u0440\u044b\u0432 \u0441\u043e\u0435\u0434\u0438\u043d\u0435\u043d\u0438\u044f.":
    L"\u041f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0438\u0442\u044c \u044d\u0442\u043e\u0442 \u043a\u043e\u043c\u043f\u044c\u044e\u0442\u0435\u0440 \u043d\u0430 Freedom? \u0412\u043e \u0432\u0440\u0435\u043c\u044f \u0438\u0433\u0440\u044b \u0432\u043e\u0437\u043c\u043e\u0436\u0435\u043d \u0440\u0430\u0437\u0440\u044b\u0432 \u0441\u043e\u0435\u0434\u0438\u043d\u0435\u043d\u0438\u044f.",
    L"ARENA 5x5 | \u0421\u0435\u0442\u044c",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
}
void RunArenaDesktopTool(int tool)
{
  if(tool==0){ArenaRunPersonalSteam();return;}
  if(tool<1||tool>6)return;
  if(!ArenaConfirmNetwork(tool))return;
  const CShortcut *found=NULL;const CSheet *foundSheet=NULL;
  int count=0,best=0;
  BOOL hasProviderSheet=FALSE;
  if(tool>=5)for(int n=0;n<g_content.GetCount();++n){
    const CSheet *sheet=&g_content[n];
    if(sheet->IsCurrentlyEnabled()&&ArenaIsProviderSheet(sheet))hasProviderSheet=TRUE;
  }
  for(int n=0;n<g_content.GetCount();++n){
    const CSheet *sheet=&g_content[n];
    if(!sheet->IsCurrentlyEnabled()||(sheet->GetRulesPath()[0]&&sheet!=GetActiveSheet()))continue;
    if(tool>=5&&hasProviderSheet&&!ArenaIsProviderSheet(sheet))continue;
    for(int k=0;k<sheet->GetCount();++k){
      const CShortcut& sh=(*sheet)[k];
      if(!IsStrEmpty(sh.GetFloatLic()))continue;
      CRealShortcut r(sh);
      int rank=ArenaShortcutRank(sh.GetName(),r.GetExePath(),tool);
      if(!rank)continue;
      if(dont_show_empty_icons&&CRealShortcut(sh).IsEmptyShortcut(det_empty_icons_by_icon_path))continue;
      if(rank>best){best=rank;found=&sh;foundSheet=sheet;count=1;}
      else if(rank==best)++count;
    }
  }
  if(count==1){RunProgram(found,FALSE,foundSheet,FALSE);return;}
  if(tool>=5&&hasProviderSheet&&ArenaOpenInternetSheet(TRUE))return;
  if(!count){
    TCFGLIST2& list=user_tools;char path[MAX_PATH]="";int matches=0,top=0;
    for(int n=0;n<list.size();++n){
      if(!list[n].IsActive())continue;
      CPathExpander p(list[n].GetParm2());
      int rank=ArenaShortcutRank(list[n].GetParm1(),p.GetPath(),tool);
      if(!rank||!IsFileExist(p.GetPath()))continue;
      if(rank>top){top=rank;matches=1;lstrcpyn(path,p.GetPath(),MAX_PATH);}
      else if(rank==top&&lstrcmpi(path,p.GetPath()))++matches;
    }
    if(matches==1){CShortcut sh("ARENA",path,"");RunProgram(&sh,FALSE,NULL,FALSE);return;}
  }
  if(tool==4||tool>=5){
    if(ArenaOpenInternetSheet(tool>=5))return;
    // Report names only; never include BAT contents, arguments or credentials.
    std::wstring msg=L"\u041d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d \u043e\u0434\u0438\u043d \u0434\u043e\u0441\u0442\u0443\u043f\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a. \u041f\u0440\u043e\u0432\u0435\u0440\u044c\u0442\u0435 \u043d\u0430\u0437\u0432\u0430\u043d\u0438\u044f \u043d\u0438\u0436\u0435 \u0438\u043b\u0438 \u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u0438\u0441\u0445\u043e\u0434\u043d\u044b\u0439 \u0440\u0430\u0437\u0434\u0435\u043b Runpad.\r\n\r\n";
    int shown=0;
    SYSTEMTIME st;GetLocalTime(&st);
    for(int n=0;n<g_content.GetCount();++n){
      const CSheet *sheet=&g_content[n];
      if(!sheet->IsCurrentlyEnabled(&st))continue;
      WCHAR name[256]={0};MultiByteToWideChar(CP_ACP,0,sheet->GetName(),-1,name,256);
      BOOL internet=sheet->IsInternetSheet()||ArenaIsProviderSheet(sheet)||!lstrcmpiW(name,L"\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442")||!lstrcmpiW(name,L"Internet");
      if(!internet)continue;
      msg+=L"[";msg+=name;msg+=L"]\r\n";
      if(sheet->GetRulesPath()[0]&&sheet!=GetActiveSheet()){msg+=L"(\u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u0440\u0430\u0437\u0434\u0435\u043b \u0447\u0435\u0440\u0435\u0437 Runpad)\r\n";continue;}
      for(int k=0;k<sheet->GetCount()&&shown<16;++k){
        const CShortcut& sh=(*sheet)[k];
        if(!IsStrEmpty(sh.GetFloatLic()))continue;
        WCHAR label[128]={0};MultiByteToWideChar(CP_ACP,0,sh.GetName(),-1,label,128);
        msg+=L" - ";msg+=label;msg+=L"\r\n";++shown;
      }
    }
    if(!shown)msg+=L"\u041e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u00ab\u0412\u0441\u0435 \u0438\u0433\u0440\u044b \u0438 \u043f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u044b\u00bb, \u0437\u0430\u0442\u0435\u043c \u00ab\u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442\u00bb.";
    MessageBoxW(GetMainWnd(),msg.c_str(),L"ARENA | \u0418\u043d\u0442\u0435\u0440\u043d\u0435\u0442",MB_OK|MB_ICONINFORMATION);
    return;
  }
  MessageBoxW(GetMainWnd(),tool>=5?L"\u041d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d \u0435\u0434\u0438\u043d\u0441\u0442\u0432\u0435\u043d\u043d\u044b\u0439 \u043d\u0430\u0441\u0442\u0440\u043e\u0435\u043d\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a \u043f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0435\u043d\u0438\u044f \u043f\u0440\u043e\u0432\u0430\u0439\u0434\u0435\u0440\u0430. \u0410\u0434\u043c\u0438\u043d\u0438\u0441\u0442\u0440\u0430\u0442\u043e\u0440 \u043c\u043e\u0436\u0435\u0442 \u0434\u043e\u0431\u0430\u0432\u0438\u0442\u044c \u0441\u0443\u0449\u0435\u0441\u0442\u0432\u0443\u044e\u0449\u0438\u0439 BAT \u0432 Runpad \u043f\u043e\u0434 \u0438\u043c\u0435\u043d\u0435\u043c ARENA KAZ \u0438\u043b\u0438 ARENA FRE.":L"\u041d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d \u0435\u0434\u0438\u043d\u0441\u0442\u0432\u0435\u043d\u043d\u044b\u0439 \u0434\u043e\u0441\u0442\u0443\u043f\u043d\u044b\u0439 \u044f\u0440\u043b\u044b\u043a \u043f\u0440\u0438\u043b\u043e\u0436\u0435\u043d\u0438\u044f. \u041e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u043d\u0443\u0436\u043d\u044b\u0439 \u0440\u0430\u0437\u0434\u0435\u043b Runpad \u0438\u043b\u0438 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u0442\u0435 \u044f\u0440\u043b\u044b\u043a.",L"ARENA 5x5",MB_OK|MB_ICONINFORMATION);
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
