
#include "include.h"
//#import "msxml3.dll"
#include "msxml3.tlh"

#include "floatlic_http.inc"
#include "arena_licwait.inc"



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


CFloatLicSingle* CFloatLic::_Execute(const char *serverpath,const char *envname,BOOL arena_prime,const char *shortcutname,const char *launchargs,const char *exe)
{
  CFloatLicSingle *item = NULL;
  const BOOL quick=arena_prime==2||arena_prime==4||arena_prime==6||arena_prime==8;

  if ( !IsStrEmpty(serverpath) && !IsStrEmpty(envname) )
     {
       if ( !b_executed )
          {
            b_executed = TRUE;
            WCHAR selected[512]=L"";
            if(shortcutname)MultiByteToWideChar(CP_ACP,0,shortcutname,-1,selected,512);
            m_artTitle=selected;
            m_artId=ArenaArtResolve(m_artTitle.c_str(),launchargs,exe);

            arena_refresh_list:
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
                                // ARENA 4.0.26: explicit manual selection must never be intercepted
                                // by a previously saved local license. ARENA quick actions also
                                // select from the current free list instead of trusting the cache.
                                // Preserve original retention and legacy unattended behavior.
                                if ( !arena_prime && b_do_not_promt && CFloatLicTools::IsLicKeeped(m_licname,idx) )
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

                                const BOOL manual = !quick && (arena_prime || !b_do_not_promt);
                                if ( freelics.size() > 0 || manual )
                                   {
                                     srand(GetTickCount());

                                     TLICSELINFO i;
                                     i.obj = this;
                                     i.list = &freelics;
                                     i.def_idx = freelics.empty() ? -1 : rand() % freelics.size();
                                     i.timeout_sec = -1;
                                     i.arena_game = arena_prime>=4?(arena_prime-2)/2:0;
                                     if (!arena_prime) i.arena_game=-1;

                                     int sel_idx = !manual ? i.def_idx :
                                       DialogBoxParam(our_instance,MAKEINTRESOURCE(IDD_ARENA_LICSELECT),GetMainWnd(),DlgSelProcWrapper,(LPARAM)&i);
                                     if ( sel_idx == -2 ) goto arena_refresh_list;

                                     if ( sel_idx >= 0 && sel_idx < (int)freelics.size() && !m_lics[freelics[sel_idx]].first )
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
  if ( ArenaWaitMessage(hwnd,message,wParam) ) return TRUE;
  if ( message == WM_INITDIALOG )
     {
       m_wnd = hwnd;
       SetDlgItemTextW(hwnd,IDC_LABEL3,m_artTitle.c_str());
       SetPropA(hwnd,"ARENA_ART_ID",(HANDLE)(INT_PTR)(m_artId+2));
       SetWindowText(hwnd,LS(3016));
       ArenaBorderless(hwnd);
       PostMessage(hwnd,ARENA_FRAME_RECHECK,0,0);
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

// ARENA 3.4: a native paged grid over the original license snapshot.
static const int ARENA_GRID_FIRST=4500;
static const int ARENA_GRID_COUNT=10;
static const int ARENA_PREV=4510, ARENA_NEXT=4511, ARENA_REFRESH=4512;
static int ArenaGridPage(HWND w) { return (int)(INT_PTR)GetPropA(w,"ARENA_GRID_PAGE"); }
static void ArenaGridShape(HDC dc,RECT r,COLORREF fill,COLORREF edge)
{
  const int cut=8;
  POINT p[8]={{r.left+cut,r.top},{r.right-cut,r.top},{r.right,r.top+cut},
    {r.right,r.bottom-cut},{r.right-cut,r.bottom},{r.left+cut,r.bottom},
    {r.left,r.bottom-cut},{r.left,r.top+cut}};
  HBRUSH b=CreateSolidBrush(fill); HPEN pen=CreatePen(PS_SOLID,2,edge);
  if(!b||!pen){if(b)DeleteObject(b);if(pen)DeleteObject(pen);ArenaFill(dc,r,fill);return;}
  HGDIOBJ ob=SelectObject(dc,b),op=SelectObject(dc,pen);
  Polygon(dc,p,8);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(pen);
}

// Native motion: only enabled tiles repaint, never move or recreate controls.
static const UINT ARENA_GRID_MOTION=0xA352;
static BOOL ArenaMotionEnabled()
{
  BOOL enabled=TRUE;
  SystemParametersInfo(0x1042,0,&enabled,0); // SPI_GETCLIENTAREAANIMATION
  return enabled;
}
static BOOL ArenaGridHover(HWND tile)
{
  POINT p;
  return GetCursorPos(&p)&&WindowFromPoint(p)==tile&&IsWindowEnabled(tile);
}
static int ArenaGridPulse(int idx)
{
  if(!ArenaMotionEnabled())return 0;
  DWORD phase=(GetTickCount()+((DWORD)idx*127))%2400;
  return (int)(phase<1200?phase:2400-phase)*100/1200;
}
class ArenaGridBuffer
{
  HDC target,mem;
  HBITMAP bmp;
  HGDIOBJ previous;
  RECT r;
public:
  HDC dc;
  ArenaGridBuffer(HDC dest,RECT rect):target(dest),mem(NULL),bmp(NULL),previous(NULL),r(rect),dc(dest)
  {
    int width=r.right-r.left,height=r.bottom-r.top;
    if(width<=0||height<=0)return;
    mem=CreateCompatibleDC(dest);
    if(mem)bmp=CreateCompatibleBitmap(dest,width,height);
    if(mem&&bmp)
    {
      previous=SelectObject(mem,bmp);
      if(previous&&previous!=HGDI_ERROR)
      {
        SetViewportOrgEx(mem,-r.left,-r.top,NULL);
        dc=mem;
      }
    }
  }
  ~ArenaGridBuffer()
  {
    if(dc==mem&&mem)
    {
      BitBlt(target,r.left,r.top,r.right-r.left,r.bottom-r.top,mem,r.left,r.top,SRCCOPY);
      SelectObject(mem,previous);
    }
    if(bmp)DeleteObject(bmp);
    if(mem)DeleteDC(mem);
  }
};

BOOL CFloatLic::DlgSelArenaProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
{
  TLICSELINFO *i=(TLICSELINFO*)GetPropA(hwnd,"_info");
  if(message==WM_INITDIALOG)
  {
    i=(TLICSELINFO*)lParam;
    if(!i || !SetPropA(hwnd,"_info",(HANDLE)i)){EndDialog(hwnd,-1);return TRUE;}
    SetWindowTextW(hwnd,L"Runpad Pro - ARENA 5x5");
    ArenaBorderless(hwnd);
    PostMessage(hwnd,ARENA_FRAME_RECHECK,0,0);
    for(int n=0;n<ARENA_GRID_COUNT;++n)
    {
      int x=12+(n%5)*92,y=130+(n/5)*58;
      RECT r=ArenaRect(hwnd,x,y,x+86,y+52);
      HWND tile=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,
        r.left,r.top,r.right-r.left,r.bottom-r.top,hwnd,(HMENU)(INT_PTR)(ARENA_GRID_FIRST+n),our_instance,NULL);
      if(!tile){EndDialog(hwnd,-1);return TRUE;}
    }
    RECT r=ArenaRect(hwnd,12,256,56,273);
    if(!CreateWindowExW(0,L"BUTTON",L"<",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r.left,r.top,r.right-r.left,r.bottom-r.top,hwnd,(HMENU)(INT_PTR)ARENA_PREV,our_instance,NULL)){EndDialog(hwnd,-1);return TRUE;}
    r=ArenaRect(hwnd,66,256,110,273);
    if(!CreateWindowExW(0,L"BUTTON",L">",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r.left,r.top,r.right-r.left,r.bottom-r.top,hwnd,(HMENU)(INT_PTR)ARENA_NEXT,our_instance,NULL)){EndDialog(hwnd,-1);return TRUE;}
    r=ArenaRect(hwnd,264,256,366,277);
    if(!CreateWindowExW(0,L"BUTTON",L"\u041e\u0431\u043d\u043e\u0432\u0438\u0442\u044c",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r.left,r.top,r.right-r.left,r.bottom-r.top,hwnd,(HMENU)(INT_PTR)ARENA_REFRESH,our_instance,NULL)){EndDialog(hwnd,-1);return TRUE;}
    SetWindowTextW(GetDlgItem(hwnd,IDOK),L"\u0411\u044b\u0441\u0442\u0440\u0430\u044f \u0438\u0433\u0440\u0430");
    SetWindowTextW(GetDlgItem(hwnd,IDCANCEL),L"\u0417\u0430\u043a\u0440\u044b\u0442\u044c");
    SetTimer(hwnd,ARENA_GRID_MOTION,75,NULL);
    PostMessage(hwnd,WM_APP+91,0,0);
    return TRUE;
  }

  if(!i) return FALSE;
  if(message==ARENA_FRAME_RECHECK){ArenaBorderless(hwnd);ArenaFrameLog(hwnd);return TRUE;}
  int total=(int)m_lics.size(),page=ArenaGridPage(hwnd),pages=(total+9)/10;
  int freeCount=0;
  for(int n=0;n<total;++n)if(!m_lics[n].first)++freeCount;

  if(message==WM_TIMER&&wParam==ARENA_GRID_MOTION)
  {
    if(IsWindowVisible(hwnd)&&GetForegroundWindow()==hwnd)
    {
      BOOL motion=ArenaMotionEnabled();
      HWND old=(HWND)GetPropA(hwnd,"ARENA_GRID_HOVER");
      HWND hover=NULL;
      for(int n=0;n<ARENA_GRID_COUNT;++n)
      {
        int idx=page*10+n;
        if(idx>=total||m_lics[idx].first)continue;
        HWND tile=GetDlgItem(hwnd,ARENA_GRID_FIRST+n);
        if(!tile||!IsWindowVisible(tile)||!IsWindowEnabled(tile))continue;
        if(ArenaGridHover(tile))hover=tile;
        if(motion||tile==old||tile==hover)InvalidateRect(tile,NULL,FALSE);
      }
      if(hover)SetPropA(hwnd,"ARENA_GRID_HOVER",hover);else RemovePropA(hwnd,"ARENA_GRID_HOVER");
    }
    return TRUE;
  }
  if(message==WM_APP+91)
  {
    for(int n=0;n<ARENA_GRID_COUNT;++n)
    {
      HWND tile=GetDlgItem(hwnd,ARENA_GRID_FIRST+n);
      int idx=page*10+n;
      if(idx<total)
      {
        WCHAR name[80];
        wsprintfW(name,L"\u0410\u043a\u043a\u0430\u0443\u043d\u0442 %02d - %s",idx,m_lics[idx].first?L"\u0417\u0430\u043d\u044f\u0442":L"\u0421\u0432\u043e\u0431\u043e\u0434\u0435\u043d");
        SetWindowTextW(tile,name);
        EnableWindow(tile,!m_lics[idx].first);
        ShowWindow(tile,SW_SHOW);
        InvalidateRect(tile,NULL,FALSE);
      }
      else ShowWindow(tile,SW_HIDE);
    }
    EnableWindow(GetDlgItem(hwnd,IDOK),freeCount>0);
    EnableWindow(GetDlgItem(hwnd,ARENA_PREV),page>0);
    EnableWindow(GetDlgItem(hwnd,ARENA_NEXT),page+1<pages);
    if(!GetFocus()||!IsWindowEnabled(GetFocus())||!IsWindowVisible(GetFocus()))SetFocus(GetDlgItem(hwnd,ARENA_REFRESH));
    InvalidateRect(hwnd,NULL,FALSE);
    return TRUE;
  }
  if(message==WM_CTLCOLORDLG||message==WM_CTLCOLORSTATIC)
  {
    static HBRUSH bg=CreateSolidBrush(RGB(15,20,25));
    SetBkColor((HDC)wParam,RGB(15,20,25));return (BOOL)bg;
  }
  if(message==WM_PAINT)
  {
    PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
    RECT client;GetClientRect(hwnd,&client);ArenaFill(dc,client,RGB(15,20,25));
    WCHAR game[260]=L"";
    if(!m_artTitle.empty())lstrcpynW(game,m_artTitle.c_str(),260);
    else MultiByteToWideChar(CP_ACP,0,m_licname.c_str(),-1,game,260);
    if(!game[0])lstrcpyW(game,L"\u041a\u043b\u0443\u0431\u043d\u044b\u0435 \u0430\u043a\u043a\u0430\u0443\u043d\u0442\u044b");
    ArenaArtHeader(hwnd,dc,ArenaRect(hwnd,1,1,479,86),game,m_artId);
    ArenaFill(dc,ArenaRect(hwnd,0,84,480,86),ARENA_ORANGE);
    ArenaText(dc,ArenaRect(hwnd,12,5,230,29),L"ARENA 5x5",ARENA_ORANGE,FW_BOLD,ArenaPixels(hwnd,17),DT_SINGLELINE|DT_VCENTER);
    ArenaText(dc,ArenaRect(hwnd,12,30,230,43),L"CYBERSPORT ARENA",RGB(208,216,226),FW_NORMAL,ArenaPixels(hwnd,7),DT_SINGLELINE|DT_VCENTER);
    ArenaText(dc,ArenaRect(hwnd,12,44,230,68),game,RGB(246,247,249),FW_BOLD,ArenaPixels(hwnd,15),DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    ArenaText(dc,ArenaRect(hwnd,12,69,230,81),L"CLUB ACCOUNTS",RGB(170,180,190),FW_NORMAL,ArenaPixels(hwnd,8),DT_SINGLELINE|DT_VCENTER);
    WCHAR status[120];wsprintfW(status,L"\u0421\u0432\u043e\u0431\u043e\u0434\u043d\u043e: %d \u0438\u0437 %d",freeCount,total);
    ArenaText(dc,ArenaRect(hwnd,12,90,246,119),status,RGB(146,239,99),FW_BOLD,ArenaPixels(hwnd,14),DT_SINGLELINE|DT_VCENTER);
    WCHAR pg[80];wsprintfW(pg,L"\u0421\u0442\u0440\u0430\u043d\u0438\u0446\u0430 %d / %d",page+1,pages?pages:1);
    ArenaText(dc,ArenaRect(hwnd,118,256,252,276),pg,RGB(196,205,215),FW_NORMAL,ArenaPixels(hwnd,9),DT_SINGLELINE|DT_VCENTER);
    ArenaText(dc,ArenaRect(hwnd,12,284,468,299),L"\u0417\u0435\u043b\u0451\u043d\u044b\u0439 - \u0441\u0432\u043e\u0431\u043e\u0434\u0435\u043d   |   \u041a\u0440\u0430\u0441\u043d\u044b\u0439 - \u0437\u0430\u043d\u044f\u0442   |   \u041e\u0431\u043d\u043e\u0432\u0438\u0442\u0435 \u043f\u0435\u0440\u0435\u0434 \u0432\u044b\u0431\u043e\u0440\u043e\u043c",RGB(173,183,193),FW_NORMAL,ArenaPixels(hwnd,8),DT_SINGLELINE|DT_VCENTER);
    HBRUSH border=CreateSolidBrush(ARENA_ORANGE);
    if(border){FrameRect(dc,&client,border);DeleteObject(border);}
    EndPaint(hwnd,&ps);return TRUE;
  }
  if(message==WM_DRAWITEM)
  {
    DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lParam;if(!d)return FALSE;
    int id=(int)d->CtlID;
    if(!((id>=ARENA_GRID_FIRST&&id<ARENA_GRID_FIRST+10)||id==IDOK||id==IDCANCEL||id==ARENA_PREV||id==ARENA_NEXT||id==ARENA_REFRESH))return FALSE;
    ArenaGridBuffer buffer(d->hDC,d->rcItem);
    DRAWITEMSTRUCT local=*d;local.hDC=buffer.dc;d=&local;
    RECT r=d->rcItem;ArenaFill(d->hDC,r,RGB(15,20,25));InflateRect(&r,-2,-2);
    if(id>=ARENA_GRID_FIRST&&id<ARENA_GRID_FIRST+10)
    {
      int idx=page*10+id-ARENA_GRID_FIRST;if(idx>=total)return TRUE;
      BOOL busy=m_lics[idx].first;
      int pulse=busy?0:ArenaGridPulse(idx);
      BOOL hover=!busy&&ArenaGridHover(d->hwndItem);
      BOOL pressed=!busy&&(d->itemState&ODS_SELECTED);
      COLORREF edge=busy?RGB(223,65,66):RGB(104+pulse*45/100,192+pulse*48/100,45+pulse*20/100);
      COLORREF fill=busy?RGB(67,26,29):RGB(21+pulse*8/100,51+pulse*16/100,27+pulse*6/100);
      if(hover){edge=RGB(190,255,113);fill=RGB(35,87,35);}
      if(pressed){edge=RGB(224,255,174);fill=RGB(59,116,41);}
      ArenaGridShape(d->hDC,r,fill,edge);
      if(!busy)
      {
        RECT glow=r;glow.left+=10;glow.right-=10;glow.top+=4;glow.bottom=glow.top+2;
        ArenaFill(d->hDC,glow,hover?RGB(165,250,93):RGB(65+pulse*52/100,121+pulse*72/100,37+pulse*12/100));
      }
      RECT num=r;num.bottom=r.top+(r.bottom-r.top)*60/100;
      WCHAR number[24];wsprintfW(number,L"%02d",idx);
      ArenaText(d->hDC,num,number,RGB(249,251,248),FW_BOLD,ArenaPixels(hwnd,21),DT_SINGLELINE|DT_CENTER|DT_VCENTER);
      RECT badge=r;badge.top=num.bottom;InflateRect(&badge,-4,-3);
      ArenaFill(d->hDC,badge,busy?RGB(109,38,40):RGB(44,108,35));
      ArenaText(d->hDC,badge,busy?L"\u0417\u0430\u043d\u044f\u0442":L"\u0421\u0432\u043e\u0431\u043e\u0434\u0435\u043d",busy?RGB(255,174,174):RGB(210,255,176),FW_BOLD,ArenaPixels(hwnd,9),DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    }
    else if(id==IDOK||id==IDCANCEL||id==ARENA_PREV||id==ARENA_NEXT||id==ARENA_REFRESH)
    {
      BOOL primary=id==IDOK,disabled=(d->itemState&ODS_DISABLED)!=0;
      COLORREF fill=disabled?RGB(39,43,49):primary?RGB(83,153,28):RGB(38,45,53);
      COLORREF edge=disabled?RGB(75,81,90):primary?RGB(164,255,71):ARENA_ORANGE;
      if(!disabled&&(d->itemState&ODS_SELECTED))fill=RGB(71,80,90);
      ArenaGridShape(d->hDC,r,fill,edge);
      WCHAR label[100];GetWindowTextW(d->hwndItem,label,100);
      ArenaText(d->hDC,r,label,disabled?RGB(140,146,154):RGB(244,247,249),FW_BOLD,ArenaPixels(hwnd,10),DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    }
    else return FALSE;
    if(d->itemState&ODS_FOCUS){InflateRect(&r,-4,-4);DrawFocusRect(d->hDC,&r);}
    return TRUE;
  }
  if(message==WM_COMMAND)
  {
    int id=LOWORD(wParam);
    if(id==ARENA_PREV||id==ARENA_NEXT)
    {
      int p=page+(id==ARENA_PREV?-1:1);
      if(p>=0&&p<pages)
      {
        if(p)SetPropA(hwnd,"ARENA_GRID_PAGE",(HANDLE)(INT_PTR)p);else RemovePropA(hwnd,"ARENA_GRID_PAGE");
        SendMessage(hwnd,WM_APP+91,0,0);
      }
      return TRUE;
    }
    if(id==ARENA_REFRESH){EndDialog(hwnd,-2);return TRUE;}
    if(id==IDCANCEL){EndDialog(hwnd,-1);return TRUE;}
    if(id==IDOK)
    {
      std::vector<int> available;
      for(int n=0;n<(int)i->list->size();++n)
      {
        int idx=(*i->list)[n];
        if(idx>=0&&idx<total&&!m_lics[idx].first)available.push_back(n);
      }
      if(!available.empty())EndDialog(hwnd,available[rand()%available.size()]);
      return TRUE;
    }
    if(id>=ARENA_GRID_FIRST&&id<ARENA_GRID_FIRST+10)
    {
      int idx=page*10+id-ARENA_GRID_FIRST;
      if(idx>=0&&idx<total&&!m_lics[idx].first)
        for(int n=0;n<(int)i->list->size();++n)
          if((*i->list)[n]==idx){EndDialog(hwnd,n);break;}
      return TRUE;
    }
  }
  if(message==WM_CLOSE){EndDialog(hwnd,-1);return TRUE;}
  if(message==WM_DESTROY){KillTimer(hwnd,ARENA_GRID_MOTION);RemovePropA(hwnd,"ARENA_GRID_HOVER");ArenaArtRelease(hwnd);RemovePropA(hwnd,"ARENA_GRID_PAGE");RemovePropA(hwnd,"_info");}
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
                           InvalidateRect(m_wnd,NULL,FALSE);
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


CFloatLicSingle* CFloatLic::Execute(const char *serverpath,const char *envname,BOOL arena_prime,const char *shortcutname,const char *launchargs,const char *exe)
{
  return GetObj()._Execute(serverpath,envname,arena_prime,shortcutname,launchargs,exe);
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


