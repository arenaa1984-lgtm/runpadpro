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
struct State {
 HWND parent{},win{}; Host host{}; bool dead=false,ready=false,busy=false,com=false;
 ULONGLONG start=0,last=0; std::wstring dir,pending,snapshot;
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
 static const wchar_t* actions[]={L"arena2:cs2-quick",L"arena2:cs2-manual",L"arena2:cs2-personal",L"arena2:pubg-quick",L"arena2:pubg-manual",L"arena2:pubg-personal",L"arena2:gta-quick",L"arena2:gta-manual",L"arena2:gta-personal",L"arena2:rust-quick",L"arena2:rust-manual",L"arena2:rust-personal",L"arena2:steam",L"arena2:discord",L"arena2:faceit",L"arena2:telegram",L"arena2:browser",L"arena2:kaz",L"arena2:fre"};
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
   resize(s);if(s->ready)state(s);return 0;
  }
  if(m==RUN){
   auto cmd=std::move(s->pending);s->pending.clear();
   if(s->ready&&!s->busy&&IsWindowVisible(w)&&!s->host.blocked()&&!cmd.empty()){
    s->busy=true;s->host.mouse();
    if(prefix(cmd,L"catalog:")){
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
  launch:(epoch,i)=>send('launch:'+epoch+':'+i)
 };
 chrome.webview.addEventListener('message',e=>{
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

// Dedicated, local-only WebView2 child of the ORIGINAL Runpad modal.
// Only free numeric account IDs and the selected list index cross the UI boundary.
static const UINT AC_RESULT=WM_APP+0x233;
struct AccountsState{
 HWND dialog{},child{};unsigned long serial=0;int count=0;
 bool dead=false,ready=false,sent=false,nav=false;
 std::wstring html;
 ComPtr<ICoreWebView2Controller> controller;
 ComPtr<ICoreWebView2> web;
};
static std::shared_ptr<AccountsState> accounts;
static void acpost(const std::shared_ptr<AccountsState>& a,int code){
 if(!a->dead&&IsWindow(a->dialog))PostMessageW(a->dialog,AC_RESULT,(WPARAM)(INT_PTR)code,(LPARAM)a->serial);
}
static void acclose(){
 auto a=accounts;accounts.reset();if(!a)return;a->dead=true;
 if(a->controller)a->controller->Close();
 a->web.Reset();a->controller.Reset();
 if(a->child&&IsWindow(a->child))DestroyWindow(a->child);
}
static std::wstring accountHtml(const int* ids,int count,int selected,int game){
 static const wchar_t* title[]={L"CS2 PRIME",L"PUBG",L"GTA ONLINE",L"RUST"};
 static const wchar_t* color[]={L"#ffb347",L"#f6cf57",L"#78e38d",L"#ff7968"};
 std::wstring h=LR"AC(<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; base-uri 'none'; form-action 'none'"><style>
*{box-sizing:border-box}html,body{margin:0;height:100%;overflow:hidden;background:#11151e;color:#eef4fa;font-family:'Segoe UI',sans-serif}
:root{--accent:)AC";
 h+=color[game];
 h+=LR"AC(;--muted:#a5b4c6}
body{background:radial-gradient(ellipse at 90% 0%,#323039 0,transparent 52%),linear-gradient(145deg,#151d29,#0d1119)}
main{height:100%;display:flex;flex-direction:column;padding:clamp(10px,3vw,18px);gap:10px;border-top:3px solid var(--accent);animation:appear .28s cubic-bezier(.2,.8,.2,1)}
@keyframes appear{from{opacity:.2;transform:translateY(12px) scale(.98)}to{opacity:1;transform:none}}
header{display:flex;justify-content:space-between;gap:8px;align-items:flex-start}
.eyebrow{color:var(--muted);font-size:10px;letter-spacing:2px;font-weight:700}
h1{font-size:clamp(19px,5vw,29px);line-height:1.1;margin:5px 0;color:var(--accent);letter-spacing:-.5px}
.online{padding:7px 9px;border:1px solid #285c44;border-radius:20px;color:#92efad;background:#153329;white-space:nowrap;font-size:11px;font-weight:700}
.info{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);gap:5px}
#list{flex:1;min-height:0;overflow:auto;padding:3px;scrollbar-width:thin;scrollbar-color:#485567 #151c25}
.row{display:flex;align-items:center;gap:9px;margin-bottom:6px;padding:8px;border:1px solid #333e4d;border-radius:9px;background:linear-gradient(105deg,#252e3a,#1b222d);transition:background .18s,border-color .18s,transform .18s;cursor:pointer}
.row:nth-child(-n+8){animation:rowin .28s both;animation-delay:calc(var(--i)*26ms)}
@keyframes rowin{from{opacity:0;transform:translateX(-12px)}to{opacity:1;transform:none}}
.row:hover{border-color:var(--accent);transform:translateX(2px)}.row.selected{border-color:var(--accent);background:linear-gradient(105deg,#3c312a,#222a33)}
.mark{display:grid;place-items:center;border-radius:7px;flex:0 0 32px;height:32px;background:#393133;color:var(--accent);font-size:14px;font-weight:900}
.label{min-width:0;flex:1}.label strong{font-size:clamp(11px,3vw,15px);display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.label small{color:#8cdda5;font-size:10px;display:block;margin-top:2px}
button{font:700 12px 'Segoe UI',sans-serif;border:1px solid transparent;border-radius:7px;cursor:pointer;transition:transform .15s,filter .15s,box-shadow .15s}
button:active{transform:scale(.96)}button:focus-visible,.row:focus-visible{outline:2px solid #fff;outline-offset:2px}button:hover{filter:brightness(1.12)}
.play{background:var(--accent);color:#181c22;padding:9px 14px;box-shadow:0 2px 10px #0005}
footer{display:flex;gap:8px}.primary{flex:1;background:var(--accent);color:#171c24;padding:12px 8px;font-size:13px}.cancel{background:#293441;color:#d9e3ee;border-color:#435060;padding:10px 15px}
#hint{font-size:10px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style></head><body><main><header><div><div class="eyebrow">ARENA 5×5 · CLUB ACCOUNTS</div><h1 id="title">)AC";
 h+=title[game];
 h+=LR"AC(</h1></div><div class="online">● Свободно: )AC";
 h+=std::to_wstring(count);
 h+=LR"AC(</div></header><div class="info"><span>ВЫБЕРИТЕ АККАУНТ</span><span>WEBVIEW2 · 3.3</span></div><div id="list" role="list"></div><div id="hint"></div><footer><button class="primary" id="go">▶ Играть</button><button class="cancel" id="cancel">Отмена</button></footer></main><script>
'use strict';const ids=[)AC";
 for(int i=0;i<count;++i){if(i)h+=L",";h+=std::to_wstring(ids[i]);}
 h+=L"];let selected="+std::to_wstring(selected)+L";const game="+std::to_wstring(game)+L";";
 h+=LR"AC(
const names=['PRIME','PUBG','GTA','RUST'], list=document.getElementById('list'), go=document.getElementById('go'), hint=document.getElementById('hint');let sent=false;
function send(s){if(sent)return;sent=true;document.querySelectorAll('button').forEach(b=>b.disabled=true);chrome.webview.postMessage(s);}
function name(i){return names[game]+' ACCOUNT #'+String(ids[i]).padStart(2,'0');}
function choose(i){if(sent||i<0||i>=ids.length)return;selected=i;list.querySelectorAll('.row').forEach((r,k)=>{r.classList.toggle('selected',k===i);r.setAttribute('aria-selected',String(k===i));});hint.textContent='Выбран: '+name(i);go.textContent='▶ Играть · #'+String(ids[i]).padStart(2,'0');}
function play(i){if(i>=0&&i<ids.length)send('pick:'+i);}
ids.forEach((id,i)=>{const r=document.createElement('div');r.className='row';r.setAttribute('role','listitem');r.tabIndex=0;r.style.setProperty('--i',i);
const mark=document.createElement('span');mark.className='mark';mark.textContent=game===0?'P':'A';
const label=document.createElement('div');label.className='label';const n=document.createElement('strong');n.textContent=name(i);const status=document.createElement('small');status.textContent='● Доступен для игры';label.append(n,status);
const b=document.createElement('button');b.className='play';b.textContent='Играть';b.onclick=e=>{e.stopPropagation();play(i);};
r.append(mark,label,b);r.onclick=()=>choose(i);r.ondblclick=()=>play(i);r.onkeydown=e=>{if(e.target===r&&(e.key==='Enter'||e.key===' ')){e.preventDefault();choose(i);}};list.append(r);});
choose(Math.max(0,Math.min(selected,ids.length-1)));go.onclick=()=>play(selected);document.getElementById('cancel').onclick=()=>send('cancel');
document.addEventListener('keydown',e=>{if(e.key==='Escape'){e.preventDefault();send('cancel');}if(e.ctrlKey||e.altKey||e.metaKey||e.key==='F12')e.preventDefault();});
document.addEventListener('contextmenu',e=>e.preventDefault());document.addEventListener('dragstart',e=>e.preventDefault());
window.addEventListener('load',()=>{chrome.webview.postMessage('ready');});
</script></body></html>)AC";
 return h;
}
extern "C" void __cdecl Arena33AccountsClose(HWND dialog){
 if(accounts&&accounts->dialog==dialog)acclose();
}
extern "C" BOOL __cdecl Arena33AccountsOpen(HWND dialog,const int* ids,int count,int selected,int game,unsigned long serial){
 if(accounts||!g||g->dead||!g->ready||!g->env||!IsWindow(dialog)||!ids||count<1||count>5000||game<0||game>3)return FALSE;
 auto a=std::make_shared<AccountsState>();a->dialog=dialog;a->count=count;a->serial=serial;a->html=accountHtml(ids,count,selected,game);
 RECT r{};GetClientRect(dialog,&r);
 a->child=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,r.right,r.bottom,dialog,nullptr,instance,nullptr);
 if(!a->child)return FALSE;
 accounts=a;std::weak_ptr<AccountsState> weak=a;
 HRESULT hr=g->env->CreateCoreWebView2Controller(a->child,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([weak](HRESULT hr,ICoreWebView2Controller* c)->HRESULT{
  auto a=weak.lock();if(!a||a->dead){if(c)c->Close();return S_OK;}
  if(FAILED(hr)||!c){log("accounts controller failed",hr);acpost(a,-2);return S_OK;}
  a->controller=c;c->put_IsVisible(FALSE);
  if(FAILED(c->get_CoreWebView2(&a->web))||!a->web){acpost(a,-2);return S_OK;}
  ComPtr<ICoreWebView2Settings> st;if(FAILED(a->web->get_Settings(&st))||!st){acpost(a,-2);return S_OK;}
  st->put_AreDevToolsEnabled(FALSE);st->put_AreDefaultContextMenusEnabled(FALSE);st->put_AreHostObjectsAllowed(FALSE);
  st->put_IsZoomControlEnabled(FALSE);st->put_IsStatusBarEnabled(FALSE);st->put_AreDefaultScriptDialogsEnabled(FALSE);st->put_IsWebMessageEnabled(TRUE);
  ComPtr<ICoreWebView2Settings3> st3;if(SUCCEEDED(st.As(&st3)))st3->put_AreBrowserAcceleratorKeysEnabled(FALSE);
  EventRegistrationToken t{};
  HRESULT n=a->web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>([weak](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
   auto a=weak.lock();LPWSTR uri=nullptr;e->get_Uri(&uri);
   bool ok=a&&!a->dead&&!a->nav&&uri&&wcscmp(uri,L"about:blank")==0;CoTaskMemFree(uri);
   if(ok)a->nav=true;e->put_Cancel(!ok);return S_OK;
  }).Get(),&t);
  HRESULT w=a->web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{e->put_Handled(TRUE);return S_OK;}).Get(),&t);
  HRESULT p=a->web->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);return S_OK;}).Get(),&t);
  HRESULT f=a->web->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>([weak](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto a=weak.lock())acpost(a,-2);return S_OK;}).Get(),&t);
  HRESULT v=a->web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>([weak](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{BOOL ok=FALSE;e->get_IsSuccess(&ok);if(!ok)if(auto a=weak.lock())acpost(a,-2);return S_OK;}).Get(),&t);
  HRESULT m=a->web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>([weak](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* e)->HRESULT{
   auto a=weak.lock();if(!a||a->dead||a->sent)return S_OK;
   LPWSTR src=nullptr;e->get_Source(&src);bool valid=src&&wcscmp(src,L"about:blank")==0;CoTaskMemFree(src);if(!valid)return S_OK;
   LPWSTR raw=nullptr;if(FAILED(e->TryGetWebMessageAsString(&raw))||!raw)return S_OK;
   std::wstring cmd(raw);CoTaskMemFree(raw);
   if(cmd==L"ready"&&!a->ready){
    RECT r{};GetClientRect(a->child,&r);
    if(FAILED(a->controller->put_Bounds(r))||FAILED(a->controller->put_IsVisible(TRUE))){acpost(a,-2);return S_OK;}
    a->ready=true;SetWindowPos(a->child,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
    a->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    log("animated accounts ready");acpost(a,-3);return S_OK;
   }
   if(!a->ready)return S_OK;
   if(cmd==L"cancel"){a->sent=true;acpost(a,-1);}
   else if(prefix(cmd,L"pick:")&&cmd.size()>5&&cmd.size()<15){
    wchar_t* end=nullptr;long i=wcstol(cmd.c_str()+5,&end,10);
    if(end&&!*end&&i>=0&&i<a->count){a->sent=true;acpost(a,(int)i);}
   }
   return S_OK;
  }).Get(),&t);
  if(FAILED(n)||FAILED(w)||FAILED(p)||FAILED(f)||FAILED(v)||FAILED(m)||FAILED(a->web->NavigateToString(a->html.c_str()))){log("accounts initialization failed");acpost(a,-2);}
  return S_OK;
 }).Get());
 if(FAILED(hr)){acclose();return FALSE;}
 return TRUE;
}

BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){instance=h;DisableThreadLibraryCalls(h);}return TRUE;}
