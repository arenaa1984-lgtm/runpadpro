#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "arena-nvidia.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace arena_nvidia;
 assert(is_command(L"arena2:nvidia"));
 assert(!is_command(L"arena2:nvidia.exe"));
 assert(!is_command(L"arena2:nvidia:cmd.exe"));
 assert(!is_command(L"arena2:nvidia C:\\Windows\\System32\\cmd.exe"));
 assert(!is_command(L"arena2:nvidia "));
 assert(!is_command(L"arena2:NVIDIA"));
 assert(std::wstring(app_id())==L"NVIDIACorp.NVIDIAControlPanel_56jybvy8sckqj!NVIDIACorp.NVIDIAControlPanel");
 std::vector<std::wstring> roots;
 add_root(roots,L"C:\\Program Files");
 add_root(roots,L"c:\\Program Files");
 add_root(roots,L"relative");
 add_root(roots,L"\\\\remote\\share");
 assert(roots.size()==1);
 const auto list=legacy_candidates();
 assert(!list.empty());
 const std::wstring suffix=L"\\NVIDIA Corporation\\Control Panel Client\\nvcplui.exe";
 for(const auto& f:list){assert(f.size()>suffix.size());assert(f.substr(f.size()-suffix.size())==suffix);}
 // The CI VM does not need an NVIDIA GPU or NVIDIA app. No actual launch.
 std::cout<<"NVIDIA fixed application identity, exact command, trusted roots and local executable candidates PASS\n";
 return 0;
}
