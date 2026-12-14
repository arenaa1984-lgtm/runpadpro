
#include "include.h"
//#import "msxml3.dll"
#include "msxml3.tlh"

#include "floatlic_http.inc"



///////////////////////////////////////


static const unsigned STD_LIC_BUSY_TIMEOUT_SEC = 60;
static const unsigned LIC_POLL_SEC = 28;


///////////////////////////////////////


class CFloatLicTools
{
  public:
          static BOOL GetLicListFromXML(MSXML2::IXMLDOMDocumentPtr xml,std::vector<int>& _list);
          static int GetIntLicName(const std::string& licname);
          static std::string GetUrlForLicStatUpdate(const std::string& server,const std::string& licname,int licidx,unsigned timeout_sec);
          static std::string GetUrlForBusyLicsReq(const std::string& server,const std::string& licname);
          static BOOL IsProcessOrAnyChildPresent(int pid);
          static BOOL IsAnyOneProcessFromListIsRunning(const std::string& exes);
          static BOOL IsLicKeeped(const std::string& licname,int& _licidx);
          static void SetLicKeep(const std::string& licname,int licidx,unsigned keeptime_sec);
          static void ShutdownSteam(DWORD wait_timeout_ms=0);

  private:
          static std::string GetUrlInternal(const char *server,const char *parms=NULL);
};



BOOL CFloatLicTools::GetLicListFromXML(MSXML2::IXMLDOMDocumentPtr xml,std::vector<int>& _list)
{
  BOOL rc = FALSE;

  _list.clear();

  try
  {
    if ( xml )
       {
         MSXML2::IXMLDOMElementPtr el = xml->documentElement;
         if ( el )
            {
              if ( !lstrcmpi(el->tagName,"response") )
                 {
                   rc = TRUE;

                   MSXML2::IXMLDOMNodeListPtr list = el->getElementsByTagName("lic");
                   if ( list )
                      {
                        for ( int n = 0; n < list->length; n++ )
                            {
                              MSXML2::IXMLDOMNodePtr node = list->Getitem(n);
                              if ( node )
                                 {
                                   if ( node->childNodes && node->childNodes->length > 0 )
                                      {
                                        _variant_t v = node->childNodes->Getitem(0)->nodeValue;
                                        _list.push_back((int)v);
                                      }
                                 }
                            }
                      }
                 }
            }
       }
  }
  catch(_com_error &e)
  {
  }

  return rc;
}


int CFloatLicTools::GetIntLicName(const std::string& licname)
{
  std::string s = licname;

  for ( int n = 0; n < s.size(); n++ )
      {
        s[n] = (char)CharUpper((LPSTR)(unsigned char)s[n]);
      }

  return CalculateHashBobJankins((const unsigned char*)s.c_str(),s.size(),0) & 0x7FFFFFFF;
}


std::string CFloatLicTools::GetUrlInternal(const char *server,const char *parms)
{
  std::string s;

  s += "http://";
  s += NNS(server);
  s += "/licman";

  if ( !IsStrEmpty(parms) )
     {
       s += "?";
       s += NNS(parms);
     }

  return s;
}


std::string CFloatLicTools::GetUrlForLicStatUpdate(const std::string& server,const std::string& licname,int licidx,unsigned timeout_sec)
{
  char s[MAX_PATH];
  sprintf(s,"action=%s&licname=%d&licidx=%d&delta=%d","update",GetIntLicName(licname),licidx,timeout_sec);
  return GetUrlInternal(server.c_str(),s);
}


std::string CFloatLicTools::GetUrlForBusyLicsReq(const std::string& server,const std::string& licname)
{
  char s[MAX_PATH];
  sprintf(s,"action=%s&licname=%d","getlist",GetIntLicName(licname));
  return GetUrlInternal(server.c_str(),s);
}


BOOL CFloatLicTools::IsProcessOrAnyChildPresent(int pid)
{
  BOOL rc = FALSE;
  
  if ( pid != -1 )
     {
       rc = (IsProcessExists(pid) || FindLastProcessChild(pid) != -1);
     }

  return rc;
}


BOOL CFloatLicTools::IsAnyOneProcessFromListIsRunning(const std::string& exes)
{
  BOOL rc = FALSE;

  TStringList *sl = CreateStringListFromMultiLineStringIgnoreEmptys(exes.c_str()," ",',');
  if ( sl )
     {
       if ( sl->size() > 0 )
          {
            CSessionProcessList pl;

            do {

              char filename[MAX_PATH] = "";
              int pid = -1;
              
              if ( !pl.GetNext(&pid,filename) )
                 break;

              if ( filename == PathFindFileName(filename) )
                 {
                   char s[MAX_PATH] = "";
                   GetExePathByPid(pid,s);
                   if ( !IsStrEmpty(s) )
                      {
                        lstrcpy(filename,s);
                      }
                 }

              BOOL find = FALSE;

              for ( int n = 0; n < sl->size(); n++ )
                  {
                    const char *s = (*sl)[n];
                    if ( !IsStrEmpty(s) )
                       {
                         char t[MAX_PATH];
                         lstrcpy(t,s);
                         DoEnvironmentSubst(t,sizeof(t));
                         
                         const char *cmp1;
                         const char *cmp2;
                         
                         if ( filename == PathFindFileName(filename) || 
                              t == PathFindFileName(t) )
                            {
                              cmp1 = PathFindFileName(t);
                              cmp2 = PathFindFileName(filename);
                            }
                         else
                            {
                              cmp1 = t;
                              cmp2 = filename;
                            }

                         if ( PathMatchSpec(cmp2,cmp1) )
                            {
                              find = TRUE;
                              break;
                            }
                       }
                  }

              if ( find )
                 {
                   rc = TRUE;
                   break;
                 }

            } while (1);

          }

       FreeStringList(sl);
     }

  return rc;
}


BOOL CFloatLicTools::IsLicKeeped(const std::string& licname,int& _licidx)
{
  BOOL rc = FALSE;
  
  char key[MAX_PATH];
  sprintf(key,"%s\\%s\\%d",REGPATH,"licman",GetIntLicName(licname));

  char s[MAX_PATH];
  ReadRegStr(HKCU,key,"time",s,"0");
  double t = 0.0;
  sscanf(s,"%lf",&t);

  if ( t > GetNowOurTime() )
     {
       _licidx = ReadRegDword(HKCU,key,"idx",-1);
       rc = TRUE;
     }

  return rc;
}


void CFloatLicTools::SetLicKeep(const std::string& licname,int licidx,unsigned keeptime_sec)
{
  char key[MAX_PATH];
  sprintf(key,"%s\\%s\\%d",REGPATH,"licman",GetIntLicName(licname));

  char s[MAX_PATH];
  sprintf(s,"%0.15f",GetNowOurTime()+(double)keeptime_sec/86400.0);
  WriteRegStr(HKCU,key,"time",s);

  WriteRegDword(HKCU,key,"idx",licidx);
}


void CFloatLicTools::ShutdownSteam(DWORD wait_timeout_ms)
{
  int pid = ReadRegDword(HKCU,"Software\\Valve\\Steam\\ActiveProcess","pid",0);
  if ( pid != 0 && pid != -1 )
     {
       if ( IsProcessExists(pid) )
          {
            CSessionProcessList pl;

            BOOL find = FALSE;

            do {

              char filename[MAX_PATH] = "";
              int f_pid = -1;
              
              if ( !pl.GetNext(&f_pid,filename) )
                 break;

              if ( !lstrcmpi(PathFindFileName(filename),"steam.exe") && f_pid == pid )
                 {
                   find = TRUE;
                   break;
                 }

            } while (1);

            if ( find )
               {
                 char s[MAX_PATH];
                 ReadRegStr(HKLM,"SOFTWARE\\Valve\\Steam","InstallPath",s,"");
                 if ( IsStrEmpty(s) )
                    {
                      ReadRegStr64(HKLM,"SOFTWARE\\Valve\\Steam","InstallPath",s,"");  // paranoja
                    }
                 if ( IsStrEmpty(s) )
                    {
                      lstrcpy(s,"%ProgramFiles%\\Steam"); // steam.exe is x86
                    }

                 DoEnvironmentSubst(s,MAX_PATH);

                 char dir[MAX_PATH];
                 lstrcpy(dir,s);

                 PathAppend(s,"steam.exe");

                 if ( IsFileExist(s) )
                    {
                      char cmdline[MAX_PATH];
                      sprintf(cmdline,"\"%s\" -shutdown",s);

                      STARTUPINFO si;
                      PROCESS_INFORMATION pi;

                      ZeroMemory(&si,sizeof(si));
                      si.cb = sizeof(si);
                      if ( CreateProcess(NULL,cmdline,NULL,NULL,FALSE,0,NULL,dir,&si,&pi) )
                         {
                           HANDLE h = OpenProcess(SYNCHRONIZE,FALSE,pid);
                           if ( h )
                              {
                                WaitForSingleObject(h,wait_timeout_ms);
                                CloseHandle(h);
                              }
                           else
                              {
                                WaitForSingleObject(pi.hProcess,wait_timeout_ms);
                                Sleep(wait_timeout_ms?3000:0);
                              }
                           
                           CloseHandle(pi.hProcess);
                           CloseHandle(pi.hThread);
                         }
                    }
               }
          }
     }
}



///////////////////////////////////////


CFloatLicSingle::CFloatLicSingle(const char *envname,const char *envvalue,const char *licname,int licidx,const char *exes,BOOL steam,const char *server,unsigned exedelayload)
  : m_envname(NNS(envname)), m_envvalue(NNS(envvalue)), m_licname(NNS(licname)), m_licidx(licidx), m_pid(-1), m_exelist(NNS(exes)), b_is_steam(steam), m_server(NNS(server)), m_exedelayload(exedelayload)
{
  m_last_poll_time = GetTickCount();
  m_starttime = GetNowOurTime();
}


CFloatLicSingle::~CFloatLicSingle()
{
}


void CFloatLicSingle::SetEnvForThisProcess() const
{
  if ( !m_envname.empty() )
     {
       SetEnvironmentVariable(m_envname.c_str(),m_envvalue.c_str());
     }
}


void CFloatLicSingle::ClearEnvForThisProcess() const
{
  if ( !m_envname.empty() )
     {
       SetEnvironmentVariable(m_envname.c_str(),NULL);
     }
}


BOOL CFloatLicSingle::IsLicNameEqu(const char *licname) const
{
  return (lstrcmpi(m_licname.c_str(),NNS(licname)) == 0);
}


void CFloatLicSingle::SendServerBusyRequest(unsigned timeout_sec) const
{
  if ( !m_server.empty() )
     {
       std::string url = CFloatLicTools::GetUrlForLicStatUpdate(m_server,m_licname,m_licidx,timeout_sec);
       CHttpRequestAsyncNoAnswer::Execute(url.c_str());
     }
}


BOOL CFloatLicSingle::Poll(BOOL &_is_dead)
{
  BOOL rc = FALSE;

  if ( GetTickCount() - m_last_poll_time > LIC_POLL_SEC*1000 )
     {
       rc = TRUE;

       _is_dead = IsDead();

       if ( !_is_dead )
          {
            SendServerBusyRequest(STD_LIC_BUSY_TIMEOUT_SEC);
          }

       m_last_poll_time = GetTickCount();
     }

  return rc;
}


BOOL CFloatLicSingle::IsDead() const
{
  BOOL rc = FALSE;
  
  if ( !m_exelist.empty() )
     {
       // check exe-list, ignore pid
       if ( m_exedelayload && GetNowOurTime() - m_starttime < 0.00001157407407407*m_exedelayload )
          {
          }
       else
          {
            if ( !CFloatLicTools::IsAnyOneProcessFromListIsRunning(m_exelist) )  // todo: for steam check parent
               {
                 rc = TRUE;
               }
          }
     }
  else
     {
       // use pid only
       if ( !CFloatLicTools::IsProcessOrAnyChildPresent(m_pid) )
          {
            rc = TRUE;
          }
     }

  return rc;
}



///////////////////////////////////////


CFloatLic CFloatLic::g_floatlicman;


CFloatLic::CFloatLic()
{
  m_uid = 0;
  b_executed = FALSE;

  b_is_steam = FALSE;
  m_keeptime = 0;
  m_exedelayload = 0;
  b_do_not_promt = FALSE;
  b_lics_recvd = FALSE;
  m_wnd = NULL;
}


CFloatLic::~CFloatLic()
{
  for ( int n = 0; n < m_list.size(); n++ )
      {
        SAFEDELETE(m_list[n]);
      }
  m_list.clear();
}


void CFloatLic::_Add(CFloatLicSingle *i)
{
  if ( i )
     {
       m_list.push_back(i);
     }
}


CFloatLicSingle* CFloatLic::_Execute(const char *serverpath,const char *envname,BOOL arena_prime)
{
  CFloatLicSingle *item = NULL;
  const BOOL quick=arena_prime==2||arena_prime==4||arena_prime==6||arena_prime==8;

  if ( !IsStrEmpty(serverpath) && !IsStrEmpty(envname) )
     {
       if ( !b_executed )
          {
            b_executed = TRUE;

            m_uid++;  // go next UID
            m_licname = "";
            m_server = "";
            m_exelist = "";
            b_is_steam = FALSE;
            m_keeptime = 0;
            m_exedelayload = 0;
            b_do_not_promt = FALSE;
            m_lics.clear();
            b_lics_recvd = FALSE;
            m_wnd = NULL;

            if ( !NetIsConnected() )
               {
                 ErrBox(LS(3230));
               }
            else
               {
                 CNetCmd cmd(NETCMD_FLOATLIC2SERVER_REQ);
                 cmd.AddIntParm(NETPARM_I_ID,m_uid);
                 cmd.AddStringParm(NETPARM_S_PATH,serverpath);
                 NetSend(cmd);

                 if ( DialogBoxParam(our_instance,MAKEINTRESOURCE(IDD_LICMAN),GetMainWnd(),DlgProcWrapper,(LPARAM)this) == 1 )
                    {
                      if ( !b_lics_recvd )
                         {
                           ErrBox(LS(3091));
                         }
                      else
                      if ( m_licname.empty() || m_lics.size() == 0 )
                         {
                           ErrBox(LS(3240));  // invalid file format or not found
                         }
                      else
                         {
                           if ( m_keeptime > 0 )
                              {
                                // try to get keeped license
                                m_keeptime = MAX(m_keeptime,STD_LIC_BUSY_TIMEOUT_SEC);
                                
                                int idx = -1;
                                if ( CFloatLicTools::IsLicKeeped(m_licname,idx) )
                                   {
                                     if ( idx >= 0 && idx < m_lics.size() )
                                        {
                                          char s[MAX_PATH];
                                          sprintf(s,LS(3242),idx);
                                          if ( quick || b_do_not_promt || ConfirmYESNO(s) )
                                             {
                                               item = new CFloatLicSingle(envname,m_lics[idx].second.c_str(),m_licname.c_str(),idx,m_exelist.c_str(),b_is_steam,m_server.c_str(),m_exedelayload);
                                               item->SendServerBusyRequest(STD_LIC_BUSY_TIMEOUT_SEC);
                                             }
                                        }
                                   }
                              }
                           
                           if ( !item )
                              {
                                // try to get free license from list
                                std::vector<int> freelics;
                                for ( int n = 0; n < m_lics.size(); n++ )
                                    {
                                      if ( !m_lics[n].first )
                                         {
                                           freelics.push_back(n);
                                         }
                                    }

                                if ( freelics.size() > 0 )
                                   {
                                     srand(GetTickCount());

                                     TLICSELINFO i;
                                     i.obj = this;
                                     i.list = &freelics;
                                     i.def_idx = rand() % freelics.size();  // select random by default
                                     i.timeout_sec = arena_prime ? -1 : 6;
                                     i.arena_game = arena_prime>=4?(arena_prime-2)/2:0;

                                     int sel_idx =  (quick || (!arena_prime && b_do_not_promt)) ? i.def_idx :
                                                        DialogBoxParam(our_instance,MAKEINTRESOURCE(arena_prime?IDD_ARENA_LICSELECT:IDD_LICSELECT),GetMainWnd(),DlgSelProcWrapper,(LPARAM)&i);

                                     if ( sel_idx >= 0 && sel_idx < freelics.size() )
                                        {
                                          int licnum = freelics[sel_idx];
                                          item = new CFloatLicSingle(envname,m_lics[licnum].second.c_str(),m_licname.c_str(),licnum,m_exelist.c_str(),b_is_steam,m_server.c_str(),m_exedelayload);
                                          item->SendServerBusyRequest(m_keeptime?m_keeptime:STD_LIC_BUSY_TIMEOUT_SEC);

                                          if ( m_keeptime )
                                             {
                                               CFloatLicTools::SetLicKeep(m_licname,licnum,m_keeptime);
                                             }
                                        }
                                   }
                                else
                                   {
                                     MsgBox(LS(3020));  // all licensed occupied
                                   }
                              }
                         }
                    }
               }

            b_executed = FALSE;
          }
     }

  return item;
}


BOOL CALLBACK CFloatLic::DlgProcWrapper(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  if ( message == WM_INITDIALOG )
     {
       assert( (CFloatLic*)lParam == &GetObj() );
     }

  return GetObj().DlgProc(hwnd,message,wParam,lParam);
}


BOOL CFloatLic::DlgProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  if ( message == WM_INITDIALOG )
     {
       m_wnd = hwnd;
       SetWindowText(hwnd,LS(3016));
       SetDlgItemText(hwnd,IDC_LABEL1,LS(3017));
       SetDlgItemText(hwnd,IDC_LABEL2,LS(3018));
       SetFocus(GetDlgItem(hwnd,IDC_LABEL));
       SetTimer(hwnd,1,7000,NULL);
       SetTimer(hwnd,2,100,NULL);
     }
  else
  if ( message == WM_TIMER && wParam == 2 )
     {
       KillTimer(hwnd,2);
       SetCursor(LoadCursor(NULL,IDC_WAIT));
       SetCapture(hwnd);
     }
  else
  if ( message == WM_TIMER && wParam == 1 )
     {
       SetCursor(LoadCursor(NULL,IDC_ARROW));
       ReleaseCapture();
       m_wnd = NULL;
       EndDialog(hwnd,1);
     }
  else
  if ( message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wParam) == IDCANCEL) )
     {
       SetCursor(LoadCursor(NULL,IDC_ARROW));
       ReleaseCapture();
       m_wnd = NULL;
       EndDialog(hwnd,0);
     }

  return FALSE;
}


BOOL CALLBACK CFloatLic::DlgSelProcWrapper(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  if ( message == WM_INITDIALOG )
     {
       assert( ((TLICSELINFO*)lParam)->obj == &GetObj() );
     }

  return GetObj().DlgSelProc(hwnd,message,wParam,lParam);
}



// Native ARENA CS2 selector. No changes to the server reservation or license data.
static const COLORREF ARENA_BG = RGB(22,25,30);
static const COLORREF ARENA_ORANGE = RGB(250,161,55);
static const COLORREF ARENA_GREEN = RGB(122,220,154);

static RECT ArenaRect(HWND w,int x,int y,int r,int b)
{
  RECT rc = {x,y,r,b};
  MapDialogRect(w,&rc);
  return rc;
}

static void ArenaFill(HDC dc,const RECT& r,COLORREF color)
{
  HBRUSH b=CreateSolidBrush(color);
  if ( b ) { FillRect(dc,&r,b); DeleteObject(b); }
}

static void ArenaText(HDC dc,RECT r,LPCWSTR text,COLORREF color,int weight,int height,UINT flags)
{
  HFONT font=CreateFontW(-height,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
      OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  HGDIOBJ old=font?SelectObject(dc,font):NULL;
  SetBkMode(dc,TRANSPARENT);
  SetTextColor(dc,color);
  DrawTextW(dc,text,-1,&r,flags|DT_NOPREFIX);
  if ( old ) SelectObject(dc,old);
  if ( font ) DeleteObject(font);
}

static int ArenaPixels(HWND w,int dlu)
{
  RECT r=ArenaRect(w,0,0,0,dlu);
  return r.bottom;
}

static RECT ArenaPlayRect(const RECT& item)
{
  RECT r=item;
  int h=item.bottom-item.top;
  r.right-=h/4; r.left=r.right-2*h; r.top+=h/5; r.bottom-=h/5;
  return r;
}

// The real listbox still owns selection, focus, scrolling and keyboard navigation.
static LRESULT CALLBACK ArenaListProc(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{
  WNDPROC prev=(WNDPROC)GetPropA(w,"ARENA_OLD_LISTPROC");
  if ( !prev ) return DefWindowProc(w,msg,wp,lp);
  if ( msg==WM_NCDESTROY )
     {
       RemovePropA(w,"ARENA_OLD_LISTPROC");
       SetWindowLongPtr(w,GWLP_WNDPROC,(LONG_PTR)prev);
       return CallWindowProc(prev,w,msg,wp,lp);
     }
  BOOL play=FALSE;
  int idx=-1;
  if ( msg==WM_LBUTTONUP )
     {
       DWORD hit=(DWORD)SendMessage(w,LB_ITEMFROMPOINT,0,lp);
       if ( !HIWORD(hit) )
          {
            idx=LOWORD(hit);
            RECT r;
            if ( SendMessage(w,LB_GETITEMRECT,idx,(LPARAM)&r)!=LB_ERR )
               {
                 RECT button=ArenaPlayRect(r);
                 POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
                 play=PtInRect(&button,pt);
               }
          }
     }
  LRESULT result=CallWindowProc(prev,w,msg,wp,lp);
  if ( play && IsWindow(w) && idx>=0 &&
       SendMessage(w,LB_GETCURSEL,0,0)==idx )
     PostMessage(GetParent(w),WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);
  return result;
}

// WebView2 is a presentation-only overlay on the existing modal dialog.
// The original license list and reservation path remain authoritative.
static const UINT ARENA33_RESULT=WM_APP+0x233;
static const UINT ARENA33_TIMER=0xA33;
static unsigned long arena33Serial=0;
typedef BOOL (__cdecl *Arena33OpenFn)(HWND,const int*,int,int,int,unsigned long);
typedef void (__cdecl *Arena33CloseFn)(HWND);
static void Arena33Close(HWND w){
  KillTimer(w,ARENA33_TIMER);
  RemovePropA(w,"ARENA33_SERIAL");
  HMODULE mod=GetModuleHandleW(L"arena-webview2.dll");
  Arena33CloseFn fn=mod?(Arena33CloseFn)GetProcAddress(mod,"Arena33AccountsClose"):NULL;
  if(fn)fn(w);
}
static void Arena33Controls(HWND w,BOOL show){
  const int ids[]={IDC_COMBO1,IDOK,IDCANCEL};
  for(int k=0;k<3;++k)ShowWindow(GetDlgItem(w,ids[k]),show?SW_SHOW:SW_HIDE);
  if(show)SetFocus(GetDlgItem(w,IDC_COMBO1));
}
static void Arena33Open(HWND w,const std::vector<int>& list,int selected,int game){
  if(list.empty()||list.size()>5000||game<0||game>3)return;
  HMODULE mod=GetModuleHandleW(L"arena-webview2.dll");
  Arena33OpenFn fn=mod?(Arena33OpenFn)GetProcAddress(mod,"Arena33AccountsOpen"):NULL;
  if(!fn)return;
  if(++arena33Serial==0)++arena33Serial;
  if(!SetPropA(w,"ARENA33_SERIAL",(HANDLE)(ULONG_PTR)arena33Serial))return;
  if(!fn(w,&list[0],(int)list.size(),selected,game,arena33Serial)){
    Arena33Close(w);return;
  }
  SetTimer(w,ARENA33_TIMER,7000,NULL);
}

BOOL CFloatLic::DlgSelArenaProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  if ( message==WM_INITDIALOG )
     {
       TLICSELINFO *i=(TLICSELINFO*)lParam;
       SetPropA(hwnd,"_info",(HANDLE)i);
       static const LPCWSTR titles[]={L"ARENA 5x5 | CS2 PRIME",L"ARENA 5x5 | PUBG",L"ARENA 5x5 | GTA ONLINE",L"ARENA 5x5 | RUST"};
       SetWindowTextW(hwnd,titles[i->arena_game]);
       HWND list=GetDlgItem(hwnd,IDC_COMBO1);
       SendMessage(list,LB_SETITEMHEIGHT,0,ArenaPixels(hwnd,35));
       for ( int n=0;n<(int)i->list->size();++n )
          {
            char text[32]; sprintf(text,"%d",(*i->list)[n]);
            if ( SendMessageA(list,LB_ADDSTRING,0,(LPARAM)text)<0 )
               { EndDialog(hwnd,-1); return TRUE; }
          }
       SendMessage(list,LB_SETCURSEL,i->def_idx,0);
       WNDPROC old=(WNDPROC)GetWindowLongPtr(list,GWLP_WNDPROC);
       if ( old && SetPropA(list,"ARENA_OLD_LISTPROC",(HANDLE)old) )
          SetWindowLongPtr(list,GWLP_WNDPROC,(LONG_PTR)ArenaListProc);
       SetWindowTextW(GetDlgItem(hwnd,IDOK),L"\u0418\u0433\u0440\u0430\u0442\u044c");
       SetWindowTextW(GetDlgItem(hwnd,IDCANCEL),L"\u041e\u0442\u043c\u0435\u043d\u0430");
       SetFocus(list);
       if(i->timeout_sec>=0)SetTimer(hwnd,1,1000,NULL);
       else Arena33Open(hwnd,*i->list,i->def_idx,i->arena_game);
       return FALSE;
     }

  TLICSELINFO *i=(TLICSELINFO*)GetPropA(hwnd,"_info");
  if(message==WM_TIMER&&wParam==ARENA33_TIMER){
    Arena33Close(hwnd);Arena33Controls(hwnd,TRUE);return TRUE;
  }
  if(message==ARENA33_RESULT){
    ULONG_PTR serial=(ULONG_PTR)GetPropA(hwnd,"ARENA33_SERIAL");
    if(!serial||serial!=(ULONG_PTR)lParam||!i)return TRUE;
    int selected=(int)(INT_PTR)wParam;
    if(selected==-3){KillTimer(hwnd,ARENA33_TIMER);Arena33Controls(hwnd,FALSE);return TRUE;}
    if(selected==-2){Arena33Close(hwnd);Arena33Controls(hwnd,TRUE);return TRUE;}
    if(selected==-1){Arena33Close(hwnd);EndDialog(hwnd,-1);return TRUE;}
    if(selected>=0&&selected<(int)i->list->size()){
      Arena33Close(hwnd);
      // Same index returned by the original listbox. No new reservation API.
      EndDialog(hwnd,selected);
    }
    return TRUE;
  }
  int game=i?i->arena_game:0;
  static const COLORREF accents[]={RGB(250,161,55),RGB(242,190,52),RGB(105,205,117),RGB(246,113,91)};
  static const LPCWSTR headers[]={L"CS2 PRIME ACCOUNTS",L"PUBG ACCOUNTS",L"GTA ONLINE ACCOUNTS",L"RUST ACCOUNTS"};
  static const LPCWSTR prefixes[]={L"PRIME",L"PUBG",L"GTA",L"RUST"};
  COLORREF accentColor=accents[game];
  if ( message==WM_MEASUREITEM )
     {
       MEASUREITEMSTRUCT *m=(MEASUREITEMSTRUCT*)lParam;
       if ( m && m->CtlID==IDC_COMBO1 ) { m->itemHeight=ArenaPixels(hwnd,35); return TRUE; }
     }
  if ( message==WM_CTLCOLORDLG || message==WM_CTLCOLORSTATIC || message==WM_CTLCOLORLISTBOX )
     {
       static HBRUSH bg=CreateSolidBrush(ARENA_BG);
       SetBkColor((HDC)wParam,ARENA_BG);
       SetTextColor((HDC)wParam,RGB(216,223,231));
       return (BOOL)bg;
     }
  if ( message==WM_PAINT )
     {
       PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps);
       RECT client; GetClientRect(hwnd,&client);
       ArenaFill(dc,client,ARENA_BG);
       RECT banner=ArenaRect(hwnd,0,0,306,48);
       ArenaFill(dc,banner,RGB(36,41,48));
       RECT accent=ArenaRect(hwnd,0,0,4,48);
       ArenaFill(dc,accent,accentColor);
       RECT slash=ArenaRect(hwnd,253,0,306,48);
       POINT poly[4]={{slash.left+ArenaPixels(hwnd,12),slash.top},{slash.right,slash.top},
                      {slash.right,slash.bottom},{slash.left,slash.bottom}};
       HBRUSH brush=CreateSolidBrush(RGB(91,61,34));
       HPEN pen=CreatePen(PS_SOLID,1,RGB(91,61,34));
       HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
       Polygon(dc,poly,4);
       SelectObject(dc,ob); SelectObject(dc,op); DeleteObject(brush); DeleteObject(pen);
       ArenaText(dc,ArenaRect(hwnd,12,5,248,28),headers[game],accentColor,FW_BOLD,ArenaPixels(hwnd,15),DT_SINGLELINE|DT_VCENTER);
       ArenaText(dc,ArenaRect(hwnd,13,28,246,44),L"ARENA 5x5  /  CLUB ACCOUNTS",RGB(200,206,215),FW_SEMIBOLD,ArenaPixels(hwnd,7),DT_SINGLELINE|DT_VCENTER);
       WCHAR status[96];
       wsprintfW(status,L"\u0421\u0432\u043e\u0431\u043e\u0434\u043d\u043e: %d",i?(int)i->list->size():0);
       ArenaText(dc,ArenaRect(hwnd,12,49,130,64),status,ARENA_GREEN,FW_SEMIBOLD,ArenaPixels(hwnd,9),DT_SINGLELINE|DT_VCENTER);
       ArenaText(dc,ArenaRect(hwnd,130,49,294,64),L"\u0412\u044b\u0431\u0435\u0440\u0438\u0442\u0435 \u0430\u043a\u043a\u0430\u0443\u043d\u0442",RGB(200,206,215),FW_NORMAL,ArenaPixels(hwnd,8),DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
       EndPaint(hwnd,&ps); return TRUE;
     }
  if ( message==WM_DRAWITEM )
     {
       DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lParam;
       if ( !d ) return FALSE;
       if ( d->CtlID==IDC_COMBO1 )
          {
            ArenaFill(d->hDC,d->rcItem,ARENA_BG);
            if ( !i || d->itemID==(UINT)-1 || d->itemID>=i->list->size() ) return TRUE;
            RECT r=d->rcItem; r.bottom-=ArenaPixels(hwnd,3);
            BOOL selected=(d->itemState&ODS_SELECTED)!=0;
            ArenaFill(d->hDC,r,selected?RGB(65,49,33):RGB(39,44,52));
            RECT stripe=r; stripe.right=stripe.left+ArenaPixels(hwnd,2);
            ArenaFill(d->hDC,stripe,selected?accentColor:RGB(55,65,73));
            int pad=ArenaPixels(hwnd,8);
            int h=d->rcItem.bottom-d->rcItem.top;
            RECT icon=r; icon.left+=pad; icon.right=icon.left+h/2;
            icon.top+=h/4; icon.bottom=icon.top+h/2;
            ArenaFill(d->hDC,icon,RGB(91,61,34));
            ArenaText(d->hDC,icon,game==0?L"P":L"A",accentColor,FW_BOLD,ArenaPixels(hwnd,10),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            RECT label=r; label.left=icon.right+pad; label.right=ArenaPlayRect(d->rcItem).left-pad;
            label.top+=h/10; label.bottom=r.top+h/2;
            WCHAR name[64]; wsprintfW(name,L"%s ACCOUNT #%02d",prefixes[game],(*i->list)[d->itemID]);
            ArenaText(d->hDC,label,name,RGB(246,247,249),FW_BOLD,ArenaPixels(hwnd,10),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
            label.top=r.top+h/2; label.bottom=r.bottom;
            ArenaText(d->hDC,label,L"\u0414\u043e\u0441\u0442\u0443\u043f\u0435\u043d \u0434\u043b\u044f \u0438\u0433\u0440\u044b",ARENA_GREEN,FW_NORMAL,ArenaPixels(hwnd,8),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
            RECT play=ArenaPlayRect(d->rcItem);
            ArenaFill(d->hDC,play,accentColor);
            ArenaText(d->hDC,play,L"\u0418\u0433\u0440\u0430\u0442\u044c",RGB(23,23,23),FW_BOLD,ArenaPixels(hwnd,9),DT_CENTER|DT_SINGLELINE|DT_VCENTER);
            if ( d->itemState&ODS_FOCUS ) { RECT focus=r; InflateRect(&focus,-3,-3); DrawFocusRect(d->hDC,&focus); }
            return TRUE;
          }
       if ( d->CtlID==IDOK || d->CtlID==IDCANCEL )
          {
            BOOL primary=d->CtlID==IDOK;
            COLORREF color=primary?accentColor:RGB(47,53,62);
            if ( d->itemState&ODS_SELECTED ) color=primary?RGB(218,126,34):RGB(60,66,76);
            ArenaFill(d->hDC,d->rcItem,color);
            WCHAR label[100];
            if ( primary && i && i->timeout_sec>=0 )
               wsprintfW(label,L"\u0418\u0433\u0440\u0430\u0442\u044c (%d \u0441\u0435\u043a.)",i->timeout_sec);
            else
               lstrcpyW(label,primary?L"\u0418\u0433\u0440\u0430\u0442\u044c":L"\u041e\u0442\u043c\u0435\u043d\u0430");
            ArenaText(d->hDC,d->rcItem,label,primary?RGB(23,23,23):RGB(230,233,238),FW_BOLD,ArenaPixels(hwnd,10),DT_CENTER|DT_SINGLELINE|DT_VCENTER);
            if ( d->itemState&ODS_FOCUS ) { RECT r=d->rcItem; InflateRect(&r,-4,-4); DrawFocusRect(d->hDC,&r); }
            return TRUE;
          }
     }

  if ( message==WM_COMMAND && LOWORD(wParam)==IDC_COMBO1 )
     {
       if ( HIWORD(wParam)==LBN_SELCHANGE )
          {
            KillTimer(hwnd,1); if(i) i->timeout_sec=-1;
            InvalidateRect(GetDlgItem(hwnd,IDOK),NULL,TRUE);
            return TRUE;
          }
       if ( HIWORD(wParam)==LBN_DBLCLK ) { PostMessage(hwnd,WM_COMMAND,IDOK,0); return TRUE; }
     }
  if ( message==WM_TIMER && wParam==1 && i )
     {
       if ( --i->timeout_sec<0 ) { KillTimer(hwnd,1); PostMessage(hwnd,WM_COMMAND,IDOK,0); }
       else InvalidateRect(GetDlgItem(hwnd,IDOK),NULL,TRUE);
       return TRUE;
     }
  if ( message==WM_CLOSE || (message==WM_COMMAND && LOWORD(wParam)==IDCANCEL) )
     {
       Arena33Close(hwnd); KillTimer(hwnd,1); RemovePropA(hwnd,"_info"); EndDialog(hwnd,-1); return TRUE;
     }
  if ( message==WM_COMMAND && LOWORD(wParam)==IDOK )
     {
       int selected=(int)SendDlgItemMessage(hwnd,IDC_COMBO1,LB_GETCURSEL,0,0);
       if ( !i || selected<0 || selected>=(int)i->list->size() ) return TRUE;
       Arena33Close(hwnd); KillTimer(hwnd,1); RemovePropA(hwnd,"_info"); EndDialog(hwnd,selected); return TRUE;
     }
  if ( message==WM_DESTROY ) { Arena33Close(hwnd); KillTimer(hwnd,1); RemovePropA(hwnd,"_info"); }
  return FALSE;
}

BOOL CFloatLic::DlgSelProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  if ( GetDlgItem(hwnd,IDC_LABEL5) ) return DlgSelArenaProc(hwnd,message,wParam,lParam);
  if ( message == WM_INITDIALOG )
     {
       const TLICSELINFO *i = (TLICSELINFO*)lParam;
       SetProp(hwnd,"_info",(HANDLE)lParam);
       
       for ( int n = 0; n < i->list->size(); n++ )
           {
             char s[100];
             sprintf(s," %d",(*i->list)[n]);
             SendDlgItemMessage(hwnd,IDC_COMBO1,LB_ADDSTRING,0,(LPARAM)s);
           }

       SendDlgItemMessage(hwnd,IDC_COMBO1,LB_SETCURSEL,i->def_idx,0);
       
       SetWindowText(hwnd,LS(3241));
       SetDlgItemText(hwnd,IDOK,STR_000);  // international
       
       SetFocus(GetDlgItem(hwnd,IDC_COMBO1));

       SetTimer(hwnd,1,1000,NULL);
     }
  else
  if ( message == WM_COMMAND && LOWORD(wParam) == IDC_COMBO1 && HIWORD(wParam) == LBN_SELCHANGE )
     {
       KillTimer(hwnd,1);
       SetDlgItemText(hwnd,IDOK,STR_000);  // international
     }
  else
  if ( message == WM_TIMER && wParam == 1 )
     {
       TLICSELINFO *i = (TLICSELINFO*)GetProp(hwnd,"_info");
       if ( i )
          {
            i->timeout_sec--;
            if ( i->timeout_sec < 0 )
               {
                 PostMessage(hwnd,WM_COMMAND,IDOK,0);
               }
            else
               {
                 char s[100];
                 sprintf(s,"%s (%d)",STR_000,i->timeout_sec);  // international
                 SetDlgItemText(hwnd,IDOK,s);
                 Beep(500,30);
               }
          }
     }
  else
  if ( message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wParam) == IDCANCEL) )
     {
       RemoveProp(hwnd,"_info");
       EndDialog(hwnd,-1);
     }
  else
  if ( message == WM_COMMAND && LOWORD(wParam) == IDOK )
     {
       RemoveProp(hwnd,"_info");
       EndDialog(hwnd,SendDlgItemMessage(hwnd,IDC_COMBO1,LB_GETCURSEL,0,0));
     }
  
  return FALSE;
}


void CFloatLic::_OnServerAck(const CNetCmd& cmd)
{
  if ( b_executed )
     {
       if ( m_uid == cmd.GetParmAsInt(NETPARM_I_ID) )
          {
            if ( !b_lics_recvd )
               {
                 m_licname = cmd.GetParmAsString("Name");
                 m_server = cmd.GetParmAsString("Server");
                 m_exelist = cmd.GetParmAsString("Exe");
                 b_is_steam = cmd.GetParmAsBool("Steam",FALSE);
                 m_keeptime = cmd.GetParmAsInt("Keep",0);
                 m_exedelayload = cmd.GetParmAsInt("ExeDelayLoad",0);
                 b_do_not_promt = cmd.GetParmAsBool("DoNotAsk",FALSE);

                 m_lics.clear();  // paranoja
                 for ( int n = 0; n < 1000; n++ )
                     {
                       char s[MAX_PATH];
                       sprintf(s,"Lic%d",n);
                       const char *s_lic = cmd.GetParmAsString(s);
                       if ( !IsStrEmpty(s_lic) )
                          {
                            m_lics.push_back(TSingleLicInfo(FALSE,std::string(s_lic)));
                          }
                     }

                 b_lics_recvd = TRUE;  // anyway must be set

                 if ( !m_licname.empty() && m_lics.size() > 0 )
                    {
                      if ( m_wnd && IsWindow(m_wnd) )
                         {
                           char s[MAX_PATH];
                           sprintf(s,LS(3019),m_licname.c_str(),m_lics.size());
                           SetDlgItemText(m_wnd,IDC_LABEL,s);
                           UpdateWindow(m_wnd);

                           BOOL got_from_server = FALSE;

                           if ( !m_server.empty() )
                              {
                                // try get busy lics list from server
                                CHttpRequest rq(CFloatLicTools::GetUrlForBusyLicsReq(m_server,m_licname).c_str(),"GET",false);
                                if ( rq.IsCompleted() && rq.GetHttpStatus() == 200 )
                                   {
                                     std::vector<int> l;
                                     if ( CFloatLicTools::GetLicListFromXML(rq.GetResponseAsXML(),l) )
                                        {
                                          got_from_server = TRUE;

                                          for ( int n = 0; n < l.size(); n++ )
                                              {
                                                int idx = l[n];
                                                if ( idx >= 0 && idx < m_lics.size() )
                                                   {
                                                     m_lics[idx].first = TRUE;
                                                   }
                                              }
                                        }
                                   }
                              
                                KillTimer(m_wnd,1);

                                // remove all previous timer messages from queue:
                                MSG msg;
                                while ( PeekMessage(&msg,m_wnd,WM_TIMER,WM_TIMER,PM_NOREMOVE) )
                                {
                                  GetMessage(&msg,m_wnd,WM_TIMER,WM_TIMER);

                                  if ( msg.wParam != 1 )
                                     {
                                       DispatchMessage(&msg);
                                     }
                                }

                                SetTimer(m_wnd,1,got_from_server?1000:5000,NULL);
                              }
                           
                           if ( !got_from_server )
                              {
                                CNetCmd req(NETCMD_FLOATLIC2CLIENT_REQ);
                                req.AddIntParm(NETPARM_I_ID,m_uid);
                                req.AddStringParm(NETPARM_S_NAME,m_licname.c_str());
                                NetSend(req,NETGUID_ALL_USERS_WITHME);
                              }
                         }
                    }
               }
          }
     }
}


void CFloatLic::_OnClientReq(const CNetCmd& cmd,unsigned src_guid)
{
  const char *name = cmd.GetParmAsString(NETPARM_S_NAME);
  if ( !IsStrEmpty(name) )
     {
       // find requested items
       std::string out;

       for ( int n = 0; n < m_list.size(); n++ )
           {
             const CFloatLicSingle *i = m_list[n];
             if ( i )
                {
                  if ( i->IsLicNameEqu(name) )
                     {
                       char s[16];
                       sprintf(s,"%d",i->GetLicIdx());

                       if ( !out.empty() )
                          {
                            out += ',';
                          }

                       out += s;
                     }
                }
           }

       // send back
       if ( !out.empty() )
          {
            CNetCmd ack(NETCMD_FLOATLIC2CLIENT_ACK);
            ack.AddIntParm(NETPARM_I_ID,cmd.GetParmAsInt(NETPARM_I_ID));
            ack.AddStringParm(NETPARM_S_LIST,out.c_str());
            NetSend(ack,src_guid);
          }
     }
}


void CFloatLic::_OnClientAck(const CNetCmd& cmd)
{
  if ( b_executed )
     {
       if ( m_uid == cmd.GetParmAsInt(NETPARM_I_ID) )
          {
            if ( b_lics_recvd )
               {
                 const char *s_list = cmd.GetParmAsString(NETPARM_S_LIST);
                 if ( !IsStrEmpty(s_list) )
                    {
                      TStringList *sl = CreateStringListFromMultiLineStringIgnoreEmptys(s_list," ",',');
                      if ( sl )
                         {
                           for ( int n = 0; n < sl->size(); n++ )
                               {
                                 const char *s = (*sl)[n];
                                 if ( !IsStrEmpty(s) )
                                    {
                                      int idx = StrToInt(s);
                                      if ( idx >= 0 && idx < m_lics.size() )
                                         {
                                           m_lics[idx].first = TRUE;
                                         }
                                    }
                               }

                           FreeStringList(sl);
                         }
                    }
               }
          }
     }
}


void CFloatLic::_Poll()
{
  BOOL is_steam_game_exited = FALSE;

  for ( int n = 0; n < m_list.size(); n++ )
      {
        CFloatLicSingle *i = m_list[n];
        if ( i )
           {
             BOOL b_need_del = FALSE;

             if ( i->Poll(b_need_del) )
                {
                  if ( b_need_del && i->IsSteam() )
                     {
                       is_steam_game_exited = TRUE;
                     }
                     
                  if ( b_need_del )
                     {
                       SAFEDELETE(m_list[n]);
                     }
                }
           }
      }

  if ( is_steam_game_exited )
     {
       // shutdown steam to release account
       CFloatLicTools::ShutdownSteam();
     }
}


void CFloatLic::_ShutdownSteamAndSteamLicsWait()
{
  BOOL is_steam_game_exited = FALSE;

  for ( int n = 0; n < m_list.size(); n++ )
      {
        CFloatLicSingle *i = m_list[n];
        if ( i )
           {
             if ( i->IsSteam() )
                {
                  is_steam_game_exited = TRUE;
                  SAFEDELETE(m_list[n]);
                }
           }
      }

//  if ( is_steam_game_exited )
     {
       // shutdown steam to release account
       CFloatLicTools::ShutdownSteam(10000);
     }
}


BOOL CFloatLic::HasActiveLicenses()
{
  CFloatLic& obj=GetObj();
  if(obj.b_executed)return TRUE;
  for(int n=0;n<(int)obj.m_list.size();++n)
    if(obj.m_list[n])return TRUE;
  return FALSE;
}

void CFloatLic::Poll()
{
  GetObj()._Poll();
}


void CFloatLic::ShutdownSteamAndSteamLicsWait()
{
  GetObj()._ShutdownSteamAndSteamLicsWait();
}


void CFloatLic::Add(CFloatLicSingle *i)
{
  GetObj()._Add(i);
}


CFloatLicSingle* CFloatLic::Execute(const char *serverpath,const char *envname,BOOL arena_prime)
{
  return GetObj()._Execute(serverpath,envname,arena_prime);
}


void CFloatLic::OnServerAck(const CNetCmd& cmd)
{
  GetObj()._OnServerAck(cmd);
}


void CFloatLic::OnClientReq(const CNetCmd& cmd,unsigned src_guid)
{
  GetObj()._OnClientReq(cmd,src_guid);
}


void CFloatLic::OnClientAck(const CNetCmd& cmd)
{
  GetObj()._OnClientAck(cmd);
}


