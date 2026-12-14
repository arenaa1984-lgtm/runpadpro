#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <wrl.h>
#include <WebView2.h>
#include <memory>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cwchar>
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;

struct State {
 HWND hwnd=nullptr;
 std::vector<int> ids;
 int total=0, def=0;
 bool ready=false;
 ComPtr<ICoreWebView2Controller> controller;
 ComPtr<ICoreWebView2> web;
 void finish(int code) { if(hwnd) EndDialog(hwnd,code); }
};
static std::wstring Page(const State& s) {
 std::wostringstream o;
 o << LR"ARENA(<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'">
<style>
*{box-sizing:border-box}html,body{margin:0;height:100%;overflow:hidden}body{font:14px 'Segoe UI',sans-serif;color:#edf2f5;background:#11151a;display:flex;flex-direction:column}
header{padding:22px 28px 19px;background:linear-gradient(110deg,#292d35,#1b2026 74%,#6b401c);border-bottom:2px solid #ffae46;position:relative}
.brand{color:#adb7c1;font-size:12px;font-weight:700;letter-spacing:3px}h1{font-size:27px;margin:5px 0 0;letter-spacing:.5px;color:#ffb454}
.close{position:absolute;right:16px;top:13px;color:#fff;background:#292e35;border:1px solid #515962;border-radius:8px;width:36px;height:34px;font-size:21px;cursor:pointer}
.info{padding:16px 25px 10px;display:flex;align-items:center;justify-content:space-between;color:#a9b3bf}.count{color:#6ee7a0;font-weight:700}
main{padding:4px 25px 17px;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;overflow:auto;min-height:0;flex:1;align-content:start;scrollbar-color:#555d65 #15191f;scrollbar-width:thin}
.card{min-height:82px;border:1px solid #39414a;border-radius:11px;background:linear-gradient(125deg,#252b32,#1a1f25);color:white;text-align:left;padding:12px;display:flex;align-items:center;gap:10px;cursor:pointer;transition:background .15s,border-color .15s,transform .15s;font:inherit}
.card:hover,.card:focus-visible{border-color:#ffae46;background:#352b23;transform:translateY(-1px);outline:none}.card:active{transform:scale(.98)}.card:disabled{opacity:.55;cursor:default;transform:none;border-color:#39414a;background:#22262b}
.p{flex:none;display:grid;place-items:center;width:36px;height:36px;background:#62401d;color:#ffc36a;border-radius:8px;font-size:20px;font-weight:900}.name{font-size:13px;font-weight:750;white-space:nowrap}.status{font-size:11px;margin-top:5px;color:#74e2a0}.busy .status{color:#ef8181}.go{margin-left:auto;background:#ffae46;color:#20180e;border-radius:6px;padding:8px;font-size:12px;font-weight:800}.busy .go{background:none;color:#9097a0}footer{padding:12px 25px;background:#171c22;border-top:1px solid #303740;display:flex;align-items:center;justify-content:space-between;color:#9aa5b0;font-size:12px}footer button{background:#272d34;color:#e5e9ef;padding:8px 20px;border:1px solid #414952;border-radius:7px;cursor:pointer}
@media(max-width:570px){main{grid-template-columns:1fr}}
</style></head><body><header><div class="brand">ARENA 5×5 / CLUB ACCOUNTS</div><h1>CS2 PRIME ACCOUNTS</h1><button class="close" id="close" aria-label="Закрыть">×</button></header><div class="info"><span class="count">● Свободно: )ARENA" << s.ids.size() << LR"ARENA(</span><span>Выберите аккаунт</span></div><main>)ARENA";
 for(int id=0;id<s.total;++id) {
   auto it=std::find(s.ids.begin(),s.ids.end(),id);
   bool free=it!=s.ids.end();
   int index=free?static_cast<int>(it-s.ids.begin()):-1;
   o << L"<button class=\"card" << (free?L"":L" busy") << L"\" " 
     << (free?L"data-index=\""+std::to_wstring(index)+L"\"":L"disabled")
     << L"><span class=\"p\">P</span><span><span class=\"name\">PRIME #"
     << (id<10?L"0":L"") << id << L"</span><div class=\"status\">"
     << (free?L"● Доступен":L"● Занят") << L"</div></span><span class=\"go\">"
     << (free?L"Играть":L"—") << L"</span></button>";
 }
 o << LR"ARENA(</main><footer><span>ARENA • 24/7 &nbsp; | &nbsp; Нажмите на свободный аккаунт</span><button id="cancel">Отмена</button></footer>
<script>
let sent=false;function send(value){if(sent)return;sent=true;window.chrome.webview.postMessage(value)}
document.querySelectorAll('[data-index]').forEach(b=>b.addEventListener('click',()=>send(b.dataset.index)));
document.getElementById('close').onclick=document.getElementById('cancel').onclick=()=>send('cancel');
document.addEventListener('keydown',e=>{if(e.key==='Escape'){e.preventDefault();send('cancel')}});
</script></body></html>)ARENA";
 return o.str();
}
static HRESULT Start(const std::shared_ptr<State>& s) {
 WCHAR path[MAX_PATH];
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,nullptr,SHGFP_TYPE_CURRENT,path))) return E_FAIL;
 std::wstring folder=std::wstring(path)+L"\\ARENA-WebView2";
 return CreateCoreWebView2EnvironmentWithOptions(nullptr,folder.c_str(),nullptr,
 Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
 [s](HRESULT hr,ICoreWebView2Environment* env)->HRESULT {
  if(!s->hwnd) return S_OK;
  if(FAILED(hr)||!env){s->finish(-2);return S_OK;}
  HRESULT r=env->CreateCoreWebView2Controller(s->hwnd,
   Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
   [s](HRESULT hr,ICoreWebView2Controller* ctrl)->HRESULT {
    if(!s->hwnd){if(ctrl)ctrl->Close();return S_OK;}
    if(FAILED(hr)||!ctrl){s->finish(-2);return S_OK;}
    s->controller=ctrl;
    if(FAILED(ctrl->get_CoreWebView2(&s->web))||!s->web){s->finish(-2);return S_OK;}
    auto web=s->web;
    ComPtr<ICoreWebView2Settings> settings;
    if(SUCCEEDED(web->get_Settings(&settings))&&settings){
      settings->put_AreDevToolsEnabled(FALSE);
      settings->put_AreDefaultContextMenusEnabled(FALSE);
      settings->put_AreDefaultScriptDialogsEnabled(FALSE);
      settings->put_IsStatusBarEnabled(FALSE);
      settings->put_AreHostObjectsAllowed(FALSE);
    }
    EventRegistrationToken token{};
    if(FAILED(web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
      [](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT {
       LPWSTR uri=nullptr; e->get_Uri(&uri);
       if(!uri||wcscmp(uri,L"about:blank")!=0)e->put_Cancel(TRUE);
       CoTaskMemFree(uri);return S_OK;
      }).Get(),&token)) ||
      FAILED(web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
       [](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT {e->put_Handled(TRUE);return S_OK;}).Get(),&token)) ||
      FAILED(web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
      [s](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* e)->HRESULT {
       if(!s->hwnd||!s->ready)return S_OK;
       LPWSTR src=nullptr,msg=nullptr;
       e->get_Source(&src);
       if(src&&wcscmp(src,L"about:blank")==0&&SUCCEEDED(e->TryGetWebMessageAsString(&msg))&&msg){
         if(wcscmp(msg,L"cancel")==0)s->finish(-1);
         else if(wcslen(msg)>0&&wcslen(msg)<8&&wcsspn(msg,L"0123456789")==wcslen(msg)){
           long i=wcstol(msg,nullptr,10);
           if(i>=0&&i<(long)s->ids.size())s->finish((int)i);
         }
       }
       CoTaskMemFree(src);CoTaskMemFree(msg);return S_OK;
      }).Get(),&token)) ||
      FAILED(web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
      [s](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT {
       if(!s->hwnd)return S_OK;
       BOOL success=FALSE;e->get_IsSuccess(&success);
       if(!success){s->finish(-2);return S_OK;}
       if(!s->ready){s->ready=true;KillTimer(s->hwnd,1);if(!SetTimer(s->hwnd,1,30000,nullptr))s->finish(-1);}
       return S_OK;
      }).Get(),&token)) ||
      FAILED(web->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>(
       [s](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT {
        if(s->hwnd)s->finish(s->ready?-1:-2);return S_OK;
       }).Get(),&token))){s->finish(-2);return S_OK;}
    RECT bounds{};GetClientRect(s->hwnd,&bounds);
    ctrl->put_Bounds(bounds);ctrl->put_IsVisible(TRUE);
    if(FAILED(web->NavigateToString(Page(*s).c_str())))s->finish(-2);
    return S_OK;
   }).Get());
  if(FAILED(r))s->finish(-2);
  return S_OK;
 }).Get());
}
static INT_PTR CALLBACK Proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 if(msg==WM_INITDIALOG){
   auto p=reinterpret_cast<std::shared_ptr<State>*>(lp);
   SetWindowLongPtrW(hwnd,DWLP_USER,reinterpret_cast<LONG_PTR>(p));
   (*p)->hwnd=hwnd;
   if(!SetTimer(hwnd,1,15000,nullptr)||FAILED(Start(*p))) (*p)->finish(-2);
   return TRUE;
 }
 auto p=reinterpret_cast<std::shared_ptr<State>*>(GetWindowLongPtrW(hwnd,DWLP_USER));
 if(!p)return FALSE;
 auto s=*p;
 if(msg==WM_SIZE&&s->controller){RECT r{};GetClientRect(hwnd,&r);s->controller->put_Bounds(r);return TRUE;}
 if(msg==WM_TIMER&&wp==1){s->finish(s->ready?-1:-2);return TRUE;}
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){s->finish(-1);return TRUE;}
 if(msg==WM_NCDESTROY){s->hwnd=nullptr;KillTimer(hwnd,1);if(s->controller)s->controller->Close();s->web.Reset();s->controller.Reset();SetWindowLongPtrW(hwnd,DWLP_USER,0);}
 return FALSE;
}
#pragma comment(linker,"/EXPORT:ArenaSelect=_ArenaSelect@20")
extern "C" int WINAPI ArenaSelect(HWND owner,const int* ids,int count,int total,int def) {
 if(!ids||count<=0||total<count||total>250||def<0||def>=count)return -2;
 HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(FAILED(hr))return -2;
 int result=-2;
 try {
  auto s=std::make_shared<State>();s->ids.assign(ids,ids+count);s->total=total;s->def=def;
  struct alignas(DWORD) Template{DLGTEMPLATE d;WORD menu,cls,title;} t{};
  t.d.style=WS_POPUP|WS_BORDER|DS_MODALFRAME|DS_CENTER;
  t.d.cx=350;t.d.cy=305;
  INT_PTR r=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.d,owner,Proc,reinterpret_cast<LPARAM>(&s));
  result=(int)r;
 } catch(...) {result=-2;}
 CoUninitialize();
 return result;
}
