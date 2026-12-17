
#include "include.h"



static void __cdecl D_OnError(const char *err_text)
{
  if ( !err_text )
     err_text = "";
  
  char filename[MAX_PATH] = "";
  GetErrLogFileName(filename);
  WriteFullFile(filename,err_text,lstrlen(err_text));

  if ( !dont_show_theme_errors )
     {
       char s[MAX_PATH*2];
       wsprintf(s,STR_010,filename);
       
       BalloonNotify(NIIF_WARNING,LS(LS_WARNING),s,15);
     }
}

static void __cdecl D_OnRClick()
{
  SheetsSelectPopup();
}

static void __cdecl D_OnMouseDown()
{
  WorkSpaceOnDeskMouseDown();
}

static const char* __cdecl D_GetMachineLoc()
{
  return machine_loc;
}

static const char* __cdecl D_GetMachineDesc()
{
  return machine_desc;
}

static const char* __cdecl D_GetVipSessionName()
{
  return vip_session;
}

static const char* __cdecl D_GetStatusString()
{
  return ExpandStatusText(html_status_text1);
}

static const char* __cdecl D_GetInfoText()
{
  static char s[8192];
  static BOOL first = TRUE;

  if ( first )  // optimization, but must be reloaded when config changed or theme re-navigated
     {
       first = FALSE;
       
       s[0] = 0;
       LoadTextFromDescriptionToken(html_status_text2,s,sizeof(s));
     }

  return s;
}

static int __cdecl D_GetNumSheets()
{
  int count = 0;

  SYSTEMTIME st;
  GetLocalTime(&st);

  for ( int n = 0; n < g_content.GetCount(); n++ )
      if ( g_content[n].IsCurrentlyEnabled(&st) )
         count++;

  return count;
}

static const char* __cdecl D_GetSheetName(int idx)
{
  int real_idx = 0;

  SYSTEMTIME st;
  GetLocalTime(&st);

  for ( int n = 0; n < g_content.GetCount(); n++ )
      if ( g_content[n].IsCurrentlyEnabled(&st) )
         {
           if ( real_idx == idx )
              {
                return g_content[n].GetName();
              }
           
           real_idx++;
         }

  return "";
}

static BOOL __cdecl D_IsSheetActive(int idx)
{
  int real_idx = 0;

  SYSTEMTIME st;
  GetLocalTime(&st);

  for ( int n = 0; n < g_content.GetCount(); n++ )
      if ( g_content[n].IsCurrentlyEnabled(&st) )
         {
           if ( real_idx == idx )
              {
                return GetActiveSheet() == &g_content[n];
              }
           
           real_idx++;
         }

  return FALSE;
}

static void __cdecl D_SetSheetActive(int idx, BOOL active)
{
  PostMessage(GetMainWnd(),RS_SETSHEETACTIVEBYIDX,idx,active);
}

static const char* __cdecl D_GetSheetBGPic(int idx)
{
  int real_idx = 0;

  SYSTEMTIME st;
  GetLocalTime(&st);

  for ( int n = 0; n < g_content.GetCount(); n++ )
      if ( g_content[n].IsCurrentlyEnabled(&st) )
         {
           if ( real_idx == idx )
              {
                static char filename[MAX_PATH];
                
                filename[0] = 0;
                g_content[n].GetRealBGThumbPicPathFast(filename);

                return filename;
              }
           
           real_idx++;
         }

  return "";
}


static BOOL __cdecl D_IsPageShaded()
{
  if ( !use_desk_shader || !CanUseGFX() )
     return FALSE;

  HWND w = GetActiveSheetWindowHandle();

  if ( w && IsWindow(w) && IsWindowVisible(w) && !IsIconic(w) )
     return TRUE;

  return FALSE;
}


static BOOL __cdecl D_IsWaitCursor()
{
  return CWaitCursor::IsWaitCursor();
}


static BOOL __cdecl D_CanUseGFX()
{
  return CanUseGFX();
}


// ARENA 4.0.23: expose only the existing enabled native mouse tool.
// Do not take paths or arguments from WebView; use the same RunProgram path as CQLItem::Execute.
static void ArenaRunMouseTool()
{
  if ( protect_run_from_api || D_IsPageShaded() )
     return;
  char target[MAX_PATH] = "";
  if ( !PathCombineA(target,our_currpath,"bodymouse.exe") )
     return;
  TCFGLIST2 &list = user_tools;
  for ( int n=0; n<list.size(); ++n )
      {
        if ( !list[n].IsActive() ) continue;
        CPathExpander cmd(list[n].GetParm2());
        if ( lstrcmpi(cmd.GetPath(),target) ) continue;
        DWORD attr=GetFileAttributesA(target);
        if ( attr==INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY) )
           {
             MessageBoxW(GetMainWnd(),L"\u0428\u0442\u0430\u0442\u043d\u0430\u044f \u0443\u0442\u0438\u043b\u0438\u0442\u0430 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u043c\u044b\u0448\u0438 \u043d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d\u0430. \u041e\u0431\u0440\u0430\u0442\u0438\u0442\u0435\u0441\u044c \u043a \u0430\u0434\u043c\u0438\u043d\u0438\u0441\u0442\u0440\u0430\u0442\u043e\u0440\u0443.",L"ARENA \u2014 \u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430 \u043c\u044b\u0448\u0438",MB_OK|MB_ICONINFORMATION);
             return;
           }
        CShortcut sh(list[n].GetParm1(),cmd.GetPath(),"");
        RunProgram(&sh,FALSE,NULL,FALSE);
        return;
      }
  MessageBoxW(GetMainWnd(),L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430 \u043c\u044b\u0448\u0438 \u043d\u0435\u0434\u043e\u0441\u0442\u0443\u043f\u043d\u0430 \u0432 \u0442\u0435\u043a\u0443\u0449\u0435\u043c \u043f\u0440\u043e\u0444\u0438\u043b\u0435 Runpad.",L"ARENA \u2014 \u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430 \u043c\u044b\u0448\u0438",MB_OK|MB_ICONINFORMATION);
}


static void __cdecl D_DoShellExec(const char *_exe,const char *args)
{
  // Internal action: never fall through to ShellExecute.
  // RunArenaPrime resolves the configured shortcut and uses RunProgram.
  if ( _exe && !lstrcmpi(_exe,"arena-internal:cs2-prime") )
     {
       if ( IsStrEmpty(args) )
          RunArenaPrime();
       return;
     }

  if(_exe && (!lstrcmpi(_exe,"arena-internal:pubg")||!lstrcmpi(_exe,"arena-internal:gta-online")||!lstrcmpi(_exe,"arena-internal:rust")))
     {
       if(IsStrEmpty(args))RunArenaGame(!lstrcmpi(_exe,"arena-internal:pubg")?1:!lstrcmpi(_exe,"arena-internal:gta-online")?2:3);
       return;
     }

  // ARENA 2.0 desktop: fixed actions, no arbitrary arguments.
  static const char *games[]={"cs2","pubg","gta","rust"};
  static const char *modes[]={"quick","manual","personal"};
  static const int choices[]={IDC_BUTTON1,IDC_BUTTON2,IDC_BUTTON3};
  if(_exe && StrStrI(_exe,"arena2:")==_exe){
    if(!IsStrEmpty(args)||D_IsPageShaded())return;
    if(!lstrcmpi(_exe,"arena2:mouse")){ArenaRunMouseTool();return;}
    char command[80];
    for(int g=0;g<4;++g)for(int m=0;m<3;++m){
      wsprintf(command,"arena2:%s-%s",games[g],modes[m]);
      if(!lstrcmpi(_exe,command)){RunArenaGameMode(g,choices[m]);return;}
    }
    static const char *tools[]={"arena2:steam","arena2:discord","arena2:faceit","arena2:telegram","arena2:browser","arena2:kaz","arena2:fre"};
    for(int t=0;t<7;++t)if(!lstrcmpi(_exe,tools[t])){RunArenaDesktopTool(t);return;}
    return;
  }

  if ( !IsStrEmpty(_exe) )
     {
       if ( PathIsURL(_exe) )
          {
            ShellExecute(NULL,NULL,_exe,NULL,NULL,SW_SHOWNORMAL);
          }
       else
          {
            char exe[MAX_PATH] = "";
            lstrcpyn(exe,_exe,MAX_PATH);
            StrReplaceI(exe,"/","\\");
            DoEnvironmentSubst(exe,MAX_PATH);

            char cwd[MAX_PATH] = "";
            lstrcpy(cwd,exe);
            PathRemoveFileSpec(cwd);

            ShellExecute(NULL,NULL,exe,IsStrEmpty(args)?NULL:args,cwd,SW_SHOWNORMAL);
          }
     }
}


static const char* __cdecl D_GetInputText(const char *title,const char *text)
{
  return GetString(title,text,0,1000,"");
}


static void __cdecl D_Alert(const char *text)
{
  WarnBox(text);
}


static const char* __cdecl D_GetInputTextPos(char pwdchar,int x,int y,int w,int h,int maxlen,const char *text)
{
  static char out[1001];

  maxlen = MIN(maxlen,sizeof(out)-1);
  maxlen = MAX(maxlen,1);

  out[0] = 0;

  if ( !GetInputTextPos(GetMainWnd(),pwdchar,x,y,w,h,maxlen,text,out) )
     {
       lstrcpyn(out,NNS(text),sizeof(out));
     }
  
  return out;
}



// !!!!!!!!!!!!
// must be changed in rshell.dll, ALL PLUGINS and plugin's test program too!!!!!
static const struct {
   void (__cdecl *OnError)(const char *err_text);
   void (__cdecl *OnRClick)();
   void (__cdecl *OnMouseDown)();
   const char* (__cdecl *GetMachineLoc)();
   const char* (__cdecl *GetMachineDesc)();
   const char* (__cdecl *GetVipSessionName)();
   const char* (__cdecl *GetStatusString)();
   const char* (__cdecl *GetInfoText)();
   int (__cdecl *GetNumSheets)();
   const char* (__cdecl *GetSheetName)(int idx);
   BOOL (__cdecl *IsSheetActive)(int idx);
   void (__cdecl *SetSheetActive)(int idx, BOOL active);
   const char* (__cdecl *GetSheetBGPic)(int idx);
   BOOL (__cdecl *IsPageShaded)();
   BOOL (__cdecl *IsWaitCursor)();
   BOOL (__cdecl *CanUseGFX)();
   void (__cdecl *DoShellExec)(const char *exe,const char *args);
   const char* (__cdecl *GetInputText)(const char *title,const char *text);
   void (__cdecl *Alert)(const char *text);
   const char* (__cdecl *GetInputTextPos)(char pwdchar,int x,int y,int w,int h,int maxlen,const char *text);
} g_desk_conn_table =
{
   D_OnError,
   D_OnRClick,
   D_OnMouseDown,
   D_GetMachineLoc,
   D_GetMachineDesc,
   D_GetVipSessionName,
   D_GetStatusString,
   D_GetInfoText,
   D_GetNumSheets,
   D_GetSheetName,
   D_IsSheetActive,
   D_SetSheetActive,
   D_GetSheetBGPic,
   D_IsPageShaded,
   D_IsWaitCursor,
   D_CanUseGFX,
   D_DoShellExec,
   D_GetInputText,
   D_Alert,
   D_GetInputTextPos,
};


// ABI is plain C, same x86 cdecl on VC9 and modern MSVC.
// A catalog is a snapshot of the original enabled Runpad shortcuts.
// Only names and groups cross the bridge. No paths, args or account data.
struct Arena31Entry {
  int sheet,shortcut;
  const CSheet* sheetPtr;
  const CShortcut* shortcutPtr;
  std::string sheetName,name,path,args;
};
static std::vector<Arena31Entry> arena31Entries;
static unsigned long arena31Epoch=0;
static std::wstring arena31Json;
static void Arena31Quote(std::wstring& out,const char* value){
  int n=MultiByteToWideChar(CP_ACP,0,value,-1,NULL,0);
  std::wstring w;
  if(n>1){w.resize(n);MultiByteToWideChar(CP_ACP,0,value,-1,&w[0],n);w.resize(n-1);}
  out+=L'"';
  for(size_t i=0;i<w.size();++i){
    WCHAR c=w[i];
    if(c==L'\\'||c==L'"'){out+=L'\\';out+=c;}
    else if(c<32||c==0x2028||c==0x2029){WCHAR b[8];wsprintfW(b,L"\\u%04x",(unsigned)c);out+=b;}
    else out+=c;
  }
  out+=L'"';
}
static BOOL Arena31Visible(const CShortcut& sh){
  CRealShortcut r(sh);
  return !IsStrEmpty(r.GetName())&&(PathIsURL(r.GetExePath())||!dont_show_empty_icons||!r.IsEmptyShortcut(det_empty_icons_by_icon_path));
}
static void Arena31Clear(){arena31Entries.clear();++arena31Epoch;}
static const WCHAR* __cdecl Arena31Catalog(int index){
  Arena31Clear();
  WCHAR num[32];wsprintfW(num,L"%lu",arena31Epoch);
  arena31Json=L"{\"catalog\":true,\"epoch\":";arena31Json+=num;
  arena31Json+=L",\"native\":false,\"items\":[";
  int found=-1,enabled=0;
  SYSTEMTIME st;GetLocalTime(&st);
  for(int n=0;n<g_content.GetCount();++n){
    if(!g_content[n].IsCurrentlyEnabled(&st))continue;
    if(enabled++==index){found=n;break;}
  }
  if(found<0){arena31Json+=L"]}";return arena31Json.c_str();}
  const CSheet* sheet=&g_content[found];
  if(!IsStrEmpty(sheet->GetRulesPath())){arena31Json=L"{\"catalog\":true,\"native\":true,\"items\":[]}";return arena31Json.c_str();}
  for(int k=0;k<sheet->GetCount()&&arena31Entries.size()<1000;++k){
    const CShortcut& sh=(*sheet)[k];
    if(!Arena31Visible(sh))continue;
    Arena31Entry e;e.sheet=found;e.shortcut=k;e.sheetPtr=sheet;e.shortcutPtr=&sh;
    e.sheetName=sheet->GetName();e.name=sh.GetName();e.path=sh.GetExePath();e.args=sh.GetArg();
    if(!arena31Entries.empty())arena31Json+=L",";
    wsprintfW(num,L"%u",(unsigned)arena31Entries.size());
    arena31Json+=L"{\"id\":";arena31Json+=num;arena31Json+=L",\"name\":";
    Arena31Quote(arena31Json,sh.GetName());arena31Json+=L",\"group\":";
    Arena31Quote(arena31Json,sh.GetGroup());arena31Json+=L",\"club\":";
    arena31Json+=IsStrEmpty(sh.GetFloatLic())?L"false":L"true";arena31Json+=L"}";
    arena31Entries.push_back(e);
  }
  arena31Json+=L"]}";return arena31Json.c_str();
}
static BOOL __cdecl Arena31Launch(unsigned long epoch,int idx){
  if(epoch!=arena31Epoch||idx<0||idx>=(int)arena31Entries.size())return FALSE;
  Arena31Entry e=arena31Entries[idx];Arena31Clear();
  if(e.sheet<0||e.sheet>=g_content.GetCount())return FALSE;
  const CSheet* sheet=&g_content[e.sheet];
  if(sheet!=e.sheetPtr||e.sheetName!=sheet->GetName()||!sheet->IsCurrentlyEnabled()||!IsStrEmpty(sheet->GetRulesPath()))return FALSE;
  if(e.shortcut<0||e.shortcut>=sheet->GetCount())return FALSE;
  const CShortcut& sh=(*sheet)[e.shortcut];
  if(&sh!=e.shortcutPtr||e.name!=sh.GetName()||e.path!=sh.GetExePath()||e.args!=sh.GetArg()||!Arena31Visible(sh))return FALSE;
  // Identical launch entry point to CSheetWindow::ExecShortcut.
  RunProgram(&sh,FALSE,sheet,TRUE);
  return TRUE;
}

struct Arena30Host {
  int (__cdecl *count)();
  const char* (__cdecl *sheet)(int);
  const char* (__cdecl *machine)();
  const char* (__cdecl *location)();
  const char* (__cdecl *status)();
  BOOL (__cdecl *blocked)();
  void (__cdecl *action)(const char*,const char*);
  void (__cdecl *select)(int,BOOL);
  void (__cdecl *mouse)();
  const WCHAR* (__cdecl *catalog)(int);
  BOOL (__cdecl *launch)(unsigned long,int);
};
static BOOL __cdecl Arena30Blocked(){
  HWND w=GetActiveSheetWindowHandle();
  return D_IsPageShaded()||(w&&IsWindowVisible(w)&&!IsIconic(w));
}
static const Arena30Host arena30host={
  D_GetNumSheets,D_GetSheetName,D_GetMachineDesc,D_GetMachineLoc,D_GetStatusString,
  Arena30Blocked,D_DoShellExec,D_SetSheetActive,D_OnMouseDown,Arena31Catalog,Arena31Launch
};
typedef BOOL (__cdecl *Arena30StartFn)(HWND,const WCHAR*,const Arena30Host*);
typedef void (__cdecl *Arena30StopFn)();
static HMODULE arena30module=NULL;
static Arena30StopFn arena30stop=NULL;
static void Arena30Stop(){Arena31Clear();if(arena30stop)arena30stop();}
static void Arena30Log(const char* stage,HRESULT hr=0){
  WCHAR file[MAX_PATH]={0};
  DWORD n=GetTempPathW(MAX_PATH,file);
  if(!n||n>MAX_PATH-32)return;
  lstrcatW(file,L"ARENA30-start.log");
  HANDLE f=CreateFileW(file,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
  if(f==INVALID_HANDLE_VALUE)return;
  char line[160];wsprintfA(line,"shell: %s (0x%08lX)\r\n",stage,(unsigned long)hr);
  DWORD wrote;WriteFile(f,line,lstrlenA(line),&wrote,NULL);CloseHandle(f);
}
static void Arena30Start(HWND parent){
  Arena30Log("start");
  WCHAR base[MAX_PATH]={0},dll[MAX_PATH]={0},page[MAX_PATH]={0};
  if(!parent||!GetModuleFileNameW(NULL,base,MAX_PATH))return;
  PathRemoveFileSpecW(base);
  if(lstrlenW(base)>MAX_PATH-64)return;
  lstrcpyW(dll,base);lstrcatW(dll,L"\\arena-webview2.dll");
  lstrcpyW(page,base);lstrcatW(page,L"\\default\\themes\\01\\a30.html");
  if(GetFileAttributesW(page)==INVALID_FILE_ATTRIBUTES){Arena30Log("a30.html missing",GetLastError());return;}
  CPathExpander exp(curr_desktop_theme);
  const char* theme=exp.GetPath();
  // The original Delphi host accepts either a directory with a trailing
  // slash or a direct HTML filename. Resolve both to the installed theme.
  WCHAR configured[MAX_PATH]={0},resolved[MAX_PATH]={0},expected[MAX_PATH]={0};
  if(IsStrEmpty(theme)||!MultiByteToWideChar(CP_ACP,0,theme,-1,configured,MAX_PATH)){Arena30Log("theme path unavailable");return;}
  for(WCHAR *p=configured;*p;++p)if(*p==L'/')*p=L'\\';
  DWORD attr=GetFileAttributesW(configured);
  if((attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY))||configured[lstrlenW(configured)-1]==L'\\'){
    if(lstrlenW(configured)>MAX_PATH-16){Arena30Log("theme path too long");return;}
    if(configured[lstrlenW(configured)-1]!=L'\\')lstrcatW(configured,L"\\");
    lstrcatW(configured,L"index.html");
  }
  lstrcpyW(expected,base);lstrcatW(expected,L"\\default\\themes\\01\\index.html");
  DWORD length=GetFullPathNameW(configured,MAX_PATH,resolved,NULL);
  if(!length||length>=MAX_PATH||lstrcmpiW(resolved,expected)){Arena30Log("configured theme differs from installed ARENA theme");return;}
  if(!arena30module)arena30module=LoadLibraryW(dll);
  if(!arena30module){Arena30Log("LoadLibrary failed",GetLastError());return;}
  Arena30StartFn start=(Arena30StartFn)GetProcAddress(arena30module,"Arena31Start");
  arena30stop=(Arena30StopFn)GetProcAddress(arena30module,"Arena31Stop");
  if(start&&arena30stop){Arena30Log("DLL loaded");BOOL ok=start(parent,page,&arena30host);Arena30Log(ok?"async init requested":"DLL start failed");}
  else Arena30Log("DLL exports missing",GetLastError());
  // Keep DLL resident for outstanding asynchronous COM callbacks.
}

CDesk::CDesk(HWND main_window)
{
  w_main = main_window;
  w_desk = Desk_Create((void*)&g_desk_conn_table,CPathExpander(curr_desktop_theme));
  Arena30Start(w_desk);
}


CDesk::~CDesk()
{
  Arena30Stop();
  Desk_Destroy();
}


HWND CDesk::GetWindow()
{
  return w_desk;
}


BOOL CDesk::IsVisible(void)
{
  return Desk_IsVisible();
}


void CDesk::Hide(void)
{
  Desk_Hide();
}


void CDesk::Show(void)
{
  Desk_Show();
}


void CDesk::Repaint(void)
{
  Desk_Repaint();
}


void CDesk::Refresh(void)
{
  Desk_Refresh();
}


void CDesk::BringToBottom(void)
{
  Desk_BringToBottom();
}


void CDesk::OnConfigChange(void)
{
  Arena30Stop();
  Desk_Navigate(CPathExpander(curr_desktop_theme));
  Arena30Start(w_desk);
}


void CDesk::OnDisplayChange(int sw,int sh)
{
  Desk_OnDisplayChange();
}


void CDesk::OnTimer(void)
{
}


void CDesk::OnEndSession()
{
  Arena30Stop();
  Desk_OnEndSession();
}


void CDesk::OnStatusStringChanged()
{
  Desk_OnStatusStringChanged();
}


void CDesk::OnActiveSheetChanged()
{
  Desk_OnActiveSheetChanged();
}


void CDesk::OnPageShaded()
{
  Desk_OnPageShaded();
}

