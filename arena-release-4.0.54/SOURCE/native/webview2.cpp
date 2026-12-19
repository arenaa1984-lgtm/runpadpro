#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <string>
#include <memory>
#include <algorithm>
#include <cwchar>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <mutex>
#include <thread>
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;
struct Host {
 int (__cdecl *count)(); const char* (__cdecl *sheet)(int);
 const char* (__cdecl *machine)(); const char* (__cdecl *location)(); const char* (__cdecl *status)();
 BOOL (__cdecl *blocked)(); void (__cdecl *action)(const char*,const char*);
 void (__cdecl *select)(int,BOOL); void (__cdecl *mouse)();
 const WCHAR* (__cdecl *catalog)(int); BOOL (__cdecl *launch)(unsigned long,int);
};
static const wchar_t* URL=L"https://arena-local.invalid/a30.html";
static const wchar_t* ORIGIN=L"https://arena-local.invalid/";
static const UINT RUN=WM_APP+1, FAIL=WM_APP+2;
static std::wstring wide(const char* p);
static std::wstring quote(const std::wstring& s);
#include "arena-sensors.h"
#include "arena-nvidia.h"
struct State {
 HWND parent{},win{}; Host host{}; bool dead=false,ready=false,busy=false,com=false;
 ULONGLONG start=0,last=0; std::wstring dir,pending,snapshot;
 std::atomic<bool> sampling{false}; std::mutex sampleMutex; std::wstring sampleResult; ArenaCpuTimes cpuTimes; ULONGLONG lastSample=0;
 ComPtr<ICoreWebView2Environment> env;
 ComPtr<ICoreWebView2Controller> controller; ComPtr<ICoreWebView2> web;
};
static std::shared_ptr<State> g;
static HINSTANCE instance;
static void log(const char* stage,HRESULT hr=0){
 wchar_t f[MAX_PATH]={0};DWORD n=GetTempPathW(MAX_PATH,f);
 if(!n||n>MAX_PATH-32)return; lstrcatW(f,L"ARENA30-start.log");
 HANDLE h=CreateFileW(f,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return;
 char line[180];sprintf_s(line,"webview: %s (0x%08lX)\r\n",stage,(unsigned long)hr);
 DWORD written;WriteFile(h,line,(DWORD)strlen(line),&written,nullptr);CloseHandle(h);
}

static std::wstring wide(const char* p){
 if(!p||!*p)return {};
 int n=MultiByteToWideChar(CP_ACP,0,p,-1,nullptr,0);
 if(n<=1)return {};
 std::wstring s(n,L'\0'); MultiByteToWideChar(CP_ACP,0,p,-1,&s[0],n);s.resize(n-1);return s;
}
static std::wstring quote(const std::wstring& s){
 std::wstring o=L"\""; for(auto c:s){
  if(c==L'\\'||c==L'"'){o+=L'\\';o+=c;}
  else if(c<32||c==0x2028||c==0x2029){wchar_t b[8];swprintf_s(b,L"\\u%04x",(unsigned)c);o+=b;}
  else o+=c;
 }return o+L"\"";
}
static bool prefix(const std::wstring&s,const wchar_t*p){return s.rfind(p,0)==0;}
static bool allowed(const std::wstring& s){
 if(arena_nvidia::is_command(s))return true;
 static const wchar_t* actions[]={L"arena2:cs2-quick",L"arena2:cs2-manual",L"arena2:cs2-personal",L"arena2:pubg-quick",L"arena2:pubg-manual",L"arena2:pubg-personal",L"arena2:gta-quick",L"arena2:gta-manual",L"arena2:gta-personal",L"arena2:rust-quick",L"arena2:rust-manual",L"arena2:rust-personal",L"arena2:steam",L"arena2:discord",L"arena2:faceit",L"arena2:telegram",L"arena2:browser",L"arena2:kaz",L"arena2:fre",L"arena2:mouse"};
 for(auto a:actions)if(s==a)return true;
 if(s.size()>2048)return false;
 for(auto c:s)if(c<33||c>126||c==L'\\'||c==L'"')return false;
 return prefix(s,L"https://2gis.kz/")||prefix(s,L"https://www.instagram.com/")||prefix(s,L"https://instagram.com/");
}
static void shutdown(){
 auto s=g;g.reset();if(!s)return;s->dead=true;
 if(s->win)KillTimer(s->win,1);
 if(s->controller)s->controller->Close();
 s->web.Reset();s->controller.Reset();s->env.Reset();
 if(s->win&&IsWindow(s->win))DestroyWindow(s->win);
 s->win=nullptr;
 if(s->com)CoUninitialize();
}
static void fail(const std::shared_ptr<State>&s){if(!s->dead&&s->win)PostMessage(s->win,FAIL,0,0);}
static void state(const std::shared_ptr<State>&s){
 if(s->dead||!s->web)return;
 std::wstring j=L"{\"machine\":"+quote(wide(s->host.machine()))+L",\"location\":"+quote(wide(s->host.location()))+L",\"status\":"+quote(wide(s->host.status()))+L",\"blocked\":"+(s->host.blocked()?L"true":L"false")+L",\"sheets\":[";
 int n=std::clamp(s->host.count(),0,512);for(int i=0;i<n;i++){if(i)j+=L",";j+=quote(wide(s->host.sheet(i)));}
 j+=L"]}";if(j!=s->snapshot){s->snapshot=j;s->web->PostWebMessageAsJson(j.c_str());}
}
static void requestSample(const std::shared_ptr<State>&s){
 if(s->dead||s->host.blocked()||s->sampling.load()||GetTickCount64()-s->lastSample<2500)return;
 s->lastSample=GetTickCount64();s->sampling=true;
 // Worker never accesses WebView or host callbacks. Pin module for its lifetime.
 HMODULE pin=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&requestSample,&pin)){s->sampling=false;return;}
 try{std::thread([s](){
  std::wstring out;
  try{out=arenaSample(s->cpuTimes);}catch(...){out=L"{\"hardwareLive\":true}";}
  {std::lock_guard<std::mutex> lock(s->sampleMutex);s->sampleResult=std::move(out);}
  s->sampling=false;
 }).detach();}catch(...){s->sampling=false;}
}
static void flushSample(const std::shared_ptr<State>&s){
 std::wstring out;{std::lock_guard<std::mutex> lock(s->sampleMutex);out.swap(s->sampleResult);}
 if(!out.empty()&&s->ready&&s->web&&!s->host.blocked()&&IsWindowVisible(s->win))s->web->PostWebMessageAsJson(out.c_str());
}
static void resize(const std::shared_ptr<State>&s){
 if(!IsWindow(s->parent)){fail(s);return;}
 RECT r{};GetClientRect(s->parent,&r);RECT q{};GetClientRect(s->win,&q);
 if(r.right!=q.right||r.bottom!=q.bottom)SetWindowPos(s->win,HWND_TOP,0,0,r.right,r.bottom,SWP_NOACTIVATE);
 if(s->controller){GetClientRect(s->win,&r);s->controller->put_Bounds(r);}
}
static LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){
 auto s=g;
 if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(s&&s->win==w){
  if(m==FAIL){log("fallback");shutdown();return 0;}
  if(m==WM_TIMER){
   if(!s->ready&&GetTickCount64()-s->start>30000){log("page ready timeout");shutdown();return 0;}
   resize(s);if(s->ready){state(s);flushSample(s);}return 0;
  }
  if(m==RUN){
   auto cmd=std::move(s->pending);s->pending.clear();
   if(s->ready&&!s->busy&&IsWindowVisible(w)&&!s->host.blocked()&&!cmd.empty()){
    s->busy=true;s->host.mouse();
    if(arena_nvidia::is_command(cmd)){
     bool ok=false;try{ok=arena_nvidia::launch();}catch(...){ok=false;}
     log(ok?"NVIDIA Control Panel: launch accepted":"NVIDIA Control Panel: launch unavailable",ok?S_OK:E_FAIL);
     if(!s->dead&&s->web)s->web->PostWebMessageAsJson(ok?L"{\"nvidiaLaunch\":true,\"launched\":true}":L"{\"nvidiaLaunch\":true,\"launched\":false}");
    }else if(prefix(cmd,L"catalog:")){
     wchar_t* end=nullptr;long k=wcstol(cmd.c_str()+8,&end,10);
     if(end&&!*end&&k>=0&&k<s->host.count())s->web->PostWebMessageAsJson(s->host.catalog((int)k));
    }else if(prefix(cmd,L"launch:")){
     wchar_t* end=nullptr;unsigned long epoch=wcstoul(cmd.c_str()+7,&end,10);
     if(end&&*end==L':'){wchar_t* tail=nullptr;long idx=wcstol(end+1,&tail,10);
      if(tail&&!*tail&&idx>=0&&idx<1000){
       BOOL ok=s->host.launch(epoch,(int)idx);
       if(!s->dead&&s->web)s->web->PostWebMessageAsJson(ok?L"{\"launched\":true}":L"{\"launched\":false}");
      }
     }
    }else if(prefix(cmd,L"sheet:")){
     wchar_t* end=nullptr;long k=wcstol(cmd.c_str()+6,&end,10);
     if(end&&!*end&&k>=0&&k<s->host.count())s->host.select((int)k,TRUE);
    }else if(allowed(cmd)){
     std::string a; a.reserve(cmd.size()); for(wchar_t ch:cmd)a.push_back(static_cast<char>(ch)); s->host.action(a.c_str(),"");
    }
    s->busy=false;
   }return 0;
  }
 }
 return DefWindowProcW(w,m,wp,lp);
}
static const wchar_t* JS=LR"JS(
(()=>{
 let s={machine:'',location:'',status:'',blocked:true,sheets:[]};
 const send=x=>chrome.webview.postMessage(x);
 window.arenaBridge={
  get getNumSheets(){return s.sheets.length;},
  get getMachineDesc(){return s.machine;},
  get getMachineLoc(){return s.location;},
  get getStatusString(){return s.status;},
  get isPageShaded(){return s.blocked;},
  getSheetName:i=>s.sheets[i]||'',
  setSheetActive:(i,on)=>{if(on&&Number.isInteger(i))send('sheet:'+i);},
  doShellExec:x=>send(String(x)),
  catalog:i=>send('catalog:'+i),
  hardwareSample:()=>send('hardware:sample'),
  nvidiaOpen:()=>send('arena2:nvidia'),
  launch:(epoch,i)=>send('launch:'+epoch+':'+i)
 };
 chrome.webview.addEventListener('message',e=>{
  if(e.data.nvidiaLaunch===true){if(typeof window.ArenaNvidiaResult==='function')window.ArenaNvidiaResult(e.data);return;}
  if(e.data.hardwareLive===true){if(typeof window.ArenaHardwareLive==='function')window.ArenaHardwareLive(e.data);return;}
  if(e.data.catalog===true||typeof e.data.launched==='boolean'){if(typeof window.Arena31Message==='function')window.Arena31Message(e.data);return;}
  s=e.data;
  if(typeof txt==='function'){txt('machine',s.machine+' '+s.location);OnStatusStringChanged();OnPageShaded();}
 });
 window.addEventListener('load',()=>{if(typeof ArenaInit==='function' && typeof OnPageShaded==='function' && typeof action==='function' && typeof socialOpen==='function' && document.getElementById('cards'))send('ready');});
 document.addEventListener('contextmenu',e=>e.preventDefault());
 document.addEventListener('dragstart',e=>e.preventDefault());
 document.addEventListener('keydown',e=>{if(e.ctrlKey||e.altKey||e.metaKey||e.key==='F12')e.preventDefault();});
})();
)JS";
extern "C" BOOL __cdecl Arena31Start(HWND parent,const WCHAR* page,const Host* h){
 shutdown();
 if(!parent||!page||!h)return FALSE;
 HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(FAILED(hr)){log("CoInitializeEx failed",hr);return FALSE;}
 log("COM initialized",hr);
 auto s=std::make_shared<State>();s->com=true;s->parent=parent;s->host=*h;s->start=GetTickCount64();
 s->dir=page;auto p=s->dir.find_last_of(L"\\/");if(p==std::wstring::npos){CoUninitialize();return FALSE;}s->dir.resize(p);
 WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.lpszClassName=L"ARENA30WebHost";
 RegisterClassW(&wc);
 g=s;s->win=CreateWindowExW(WS_EX_NOACTIVATE,L"ARENA30WebHost",L"",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,parent,nullptr,instance,nullptr);
 if(!s->win){shutdown();return FALSE;}
 SetTimer(s->win,1,250,nullptr);
 wchar_t local[32768]={};DWORD len=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
 if(!len||len>=32768){shutdown();return FALSE;}
 std::wstring data=std::wstring(local)+L"\\ARENA-WebView2";
 std::weak_ptr<State> weak=s;
 hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,data.c_str(),nullptr,
 Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([weak](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
  auto s=weak.lock();if(!s||s->dead)return S_OK;
  if(FAILED(hr)||!env){log("environment failed",hr);fail(s);return S_OK;}
  log("environment ready");s->env=env;
  HRESULT h=s->env->CreateCoreWebView2Controller(s->win,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([weak](HRESULT hr,ICoreWebView2Controller* c)->HRESULT{
   auto s=weak.lock();if(!s||s->dead){if(c)c->Close();return S_OK;}
   if(FAILED(hr)||!c){log("controller failed",hr);fail(s);return S_OK;}
   log("controller ready");s->controller=c;s->controller->put_IsVisible(FALSE);
   if(FAILED(c->get_CoreWebView2(&s->web))||!s->web){fail(s);return S_OK;}
   ComPtr<ICoreWebView2Settings> settings; s->web->get_Settings(&settings);
   if(!settings){fail(s);return S_OK;}
   settings->put_AreDevToolsEnabled(FALSE);settings->put_AreDefaultContextMenusEnabled(FALSE);
   settings->put_AreHostObjectsAllowed(FALSE);settings->put_IsZoomControlEnabled(FALSE);
   settings->put_IsStatusBarEnabled(FALSE);settings->put_IsWebMessageEnabled(TRUE);
   ComPtr<ICoreWebView2Settings3> settings3;if(SUCCEEDED(settings.As(&settings3)))settings3->put_AreBrowserAcceleratorKeysEnabled(FALSE);
   ComPtr<ICoreWebView2_3> web3;if(FAILED(s->web.As(&web3))||FAILED(web3->SetVirtualHostNameToFolderMapping(L"arena-local.invalid",s->dir.c_str(),COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY))){fail(s);return S_OK;}
   EventRegistrationToken token{};
   HRESULT a=s->web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>([](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
    LPWSTR u=nullptr;e->get_Uri(&u);bool ok=u&&wcscmp(u,URL)==0;CoTaskMemFree(u);e->put_Cancel(!ok);return S_OK;
   }).Get(),&token);
   HRESULT b=s->web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{e->put_Handled(TRUE);return S_OK;}).Get(),&token);
   HRESULT d=s->web->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);return S_OK;}).Get(),&token);
   HRESULT f=s->web->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>([weak](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto s=weak.lock())fail(s);return S_OK;}).Get(),&token);
   HRESULT n=s->web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>([weak](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{BOOL ok=FALSE;e->get_IsSuccess(&ok);if(!ok)if(auto s=weak.lock())fail(s);return S_OK;}).Get(),&token);
   HRESULT m=s->web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>([weak](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* e)->HRESULT{
    auto s=weak.lock();if(!s||s->dead)return S_OK;
    LPWSTR src=nullptr;e->get_Source(&src);bool valid=src&&wcscmp(src,URL)==0;CoTaskMemFree(src);if(!valid)return S_OK;
    LPWSTR v=nullptr;if(FAILED(e->TryGetWebMessageAsString(&v))||!v)return S_OK;
    std::wstring cmd(v);CoTaskMemFree(v);
    if(cmd==L"ready"){
     if(!s->ready){log("page ready: WebView2 active");s->ready=true;resize(s);state(s);SetWindowPos(s->win,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);s->controller->put_IsVisible(TRUE);}
     return S_OK;
    }
    if(!s->ready||s->busy||!s->pending.empty()||!IsWindowVisible(s->win)||s->host.blocked())return S_OK;
    if(cmd==L"hardware:sample"){requestSample(s);return S_OK;}
    if(!allowed(cmd)&&!prefix(cmd,L"sheet:")&&!prefix(cmd,L"catalog:")&&!prefix(cmd,L"launch:"))return S_OK;
    if(cmd.size()>2048||GetTickCount64()-s->last<500)return S_OK;
    s->last=GetTickCount64();s->pending=cmd;PostMessage(s->win,RUN,0,0);return S_OK;
   }).Get(),&token);
   if(FAILED(a)||FAILED(b)||FAILED(d)||FAILED(f)||FAILED(n)||FAILED(m)){fail(s);return S_OK;}
   resize(s);
   HRESULT inject=s->web->AddScriptToExecuteOnDocumentCreated(JS,Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>([weak](HRESULT hr,LPCWSTR)->HRESULT{
    if(auto s=weak.lock()){if(!s->dead&&(FAILED(hr)||FAILED(s->web->Navigate(URL))))fail(s);}return S_OK;
   }).Get());
   if(FAILED(inject))fail(s);
   return S_OK;
  }).Get());if(FAILED(h))fail(s);return S_OK;
 }).Get());
 if(FAILED(hr)){log("environment request failed",hr);shutdown();return FALSE;}log("environment requested");return TRUE;
}
extern "C" void __cdecl Arena31Stop(){shutdown();}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){instance=h;DisableThreadLibraryCalls(h);}return TRUE;}

