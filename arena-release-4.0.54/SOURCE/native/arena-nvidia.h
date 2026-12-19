#pragma once
// Fixed, administrator-approved NVIDIA Control Panel launch only.
// Never accept a path, executable, package name, arguments or verb from WebView.
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <knownfolders.h>
#include <string>
#include <vector>

namespace arena_nvidia {
inline const wchar_t* app_id() {
 return L"NVIDIACorp.NVIDIAControlPanel_56jybvy8sckqj!NVIDIACorp.NVIDIAControlPanel";
}
inline const wchar_t* command() { return L"arena2:nvidia"; }
inline bool is_command(const std::wstring& s) { return s == command(); }

// DCH drivers: activate the registered package in the current Windows session.
// No WindowsApps directory traversal, ACL modification, installer or elevation.
inline bool activate_store() {
 IApplicationActivationManager* manager=nullptr;
 HRESULT hr=CoCreateInstance(CLSID_ApplicationActivationManager,nullptr,CLSCTX_LOCAL_SERVER,
                             IID_PPV_ARGS(&manager));
 if(FAILED(hr)||!manager)return false;
 CoAllowSetForegroundWindow(manager,nullptr);
 DWORD pid=0;
 hr=manager->ActivateApplication(app_id(),nullptr,AO_NOERRORUI,&pid);
 manager->Release();
 return SUCCEEDED(hr);
}
inline bool activate_shell_item() {
 // Shell fallback targets the exact same package identity, not Explorer itself.
 std::wstring item=L"shell:AppsFolder\\";
 item+=app_id();
 PIDLIST_ABSOLUTE pidl=nullptr;
 HRESULT hr=SHParseDisplayName(item.c_str(),nullptr,&pidl,0,nullptr);
 if(FAILED(hr)||!pidl)return false;
 SHELLEXECUTEINFOW info{};
 info.cbSize=sizeof(info);
 info.fMask=SEE_MASK_IDLIST|SEE_MASK_FLAG_NO_UI;
 info.lpVerb=L"open";
 info.lpIDList=pidl;
 info.nShow=SW_SHOWNORMAL;
 const BOOL ok=ShellExecuteExW(&info);
 CoTaskMemFree(pidl);
 return ok!=FALSE;
}
inline void add_root(std::vector<std::wstring>& roots,const std::wstring& path) {
 if(path.size()<3||path[1]!=L':'||path[2]!=L'\\')return; // local, absolute roots only
 for(const auto& root:roots)if(_wcsicmp(root.c_str(),path.c_str())==0)return;
 roots.push_back(path);
}
inline void add_known(std::vector<std::wstring>& roots,REFKNOWNFOLDERID id) {
 PWSTR path=nullptr;
 if(SUCCEEDED(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&path))&&path)
  add_root(roots,path);
 CoTaskMemFree(path);
}
inline void add_registry_root(std::vector<std::wstring>& roots,REGSAM view) {
 // Read the machine's Program Files directory in the proper registry view,
 // rather than relying on environment variables controlled by a user process.
 HKEY key=nullptr;
 if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion",0,
                  KEY_QUERY_VALUE|view,&key)!=ERROR_SUCCESS)return;
 wchar_t buf[32768]={}; DWORD bytes=sizeof(buf),type=0;
 if(RegQueryValueExW(key,L"ProgramFilesDir",nullptr,&type,reinterpret_cast<BYTE*>(buf),&bytes)==ERROR_SUCCESS &&
    type==REG_SZ && bytes>=sizeof(wchar_t) && bytes<=sizeof(buf) &&
    buf[bytes/sizeof(wchar_t)-1]==L'\0')add_root(roots,buf);
 RegCloseKey(key);
}
inline std::vector<std::wstring> legacy_candidates() {
 std::vector<std::wstring> roots;
 add_registry_root(roots,KEY_WOW64_64KEY);
 add_known(roots,FOLDERID_ProgramFilesX64);
 add_known(roots,FOLDERID_ProgramFiles);
 add_known(roots,FOLDERID_ProgramFilesX86);
 std::vector<std::wstring> candidates;
 for(auto root:roots) {
  if(root.back()==L'\\')root.pop_back();
  candidates.push_back(root+L"\\NVIDIA Corporation\\Control Panel Client\\nvcplui.exe");
 }
 return candidates;
}
inline bool activate_legacy() {
 for(const auto& exe:legacy_candidates()) {
  const DWORD attrs=GetFileAttributesW(exe.c_str());
  if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))continue;
  const auto sep=exe.find_last_of(L'\\');
  const std::wstring dir=exe.substr(0,sep);
  std::wstring args=L"\""+exe+L"\"";
  STARTUPINFOW startup{};startup.cb=sizeof(startup);
  PROCESS_INFORMATION child{};
  // CreateProcess uses the current token, exact executable and no extra command.
  // It does not invoke an arbitrary shell or request UAC elevation.
  if(CreateProcessW(exe.c_str(),&args[0],nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&startup,&child)){
   CloseHandle(child.hThread);CloseHandle(child.hProcess);return true;
  }
 }
 return false;
}
inline bool launch() {
 return activate_store()||activate_shell_item()||activate_legacy();
}
}
