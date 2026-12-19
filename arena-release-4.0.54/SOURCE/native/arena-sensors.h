// Read-only hardware telemetry. No driver, service, network or privilege changes.
#pragma once
#include <wbemidl.h>
#include <oleauto.h>
#include <cmath>
#include <atomic>
#include <mutex>
#include <thread>
#pragma comment(lib,"wbemuuid.lib")
#pragma comment(lib,"oleaut32.lib")
struct ArenaCpuTimes { ULONGLONG idle=0,total=0; };
struct ArenaReading {
 double value=-1;
 int rank=0;
 std::wstring name;
 void put(double v,int r,const std::wstring& n,double min,double max) {
  if(std::isfinite(v)&&v>=min&&v<=max&&(r>rank||(r==rank&&v>value))) { value=v;rank=r;name=n; }
 }
};
static ULONGLONG arenaTime(FILETIME t){ULARGE_INTEGER x{};x.LowPart=t.dwLowDateTime;x.HighPart=t.dwHighDateTime;return x.QuadPart;}
static double arenaCpuLoad(ArenaCpuTimes& old){
 FILETIME i{},k{},u{};if(!GetSystemTimes(&i,&k,&u))return -1;
 ULONGLONG idle=arenaTime(i),total=arenaTime(k)+arenaTime(u);
 double v=-1;if(old.total&&total>old.total&&idle>=old.idle&&idle-old.idle<=total-old.total)
  v=100.0*(1.0-double(idle-old.idle)/double(total-old.total));
 old.idle=idle;old.total=total;return v;
}
static std::wstring arenaLower(std::wstring s){if(!s.empty())CharLowerBuffW(&s[0],(DWORD)s.size());return s;}
static bool arenaHas(const std::wstring& s,const wchar_t* x){return s.find(x)!=std::wstring::npos;}
static std::wstring arenaWmiText(IWbemClassObject* o,const wchar_t* key){
 VARIANT v;VariantInit(&v);std::wstring s;
 if(SUCCEEDED(o->Get(key,0,&v,nullptr,nullptr))&&v.vt==VT_BSTR&&v.bstrVal)s.assign(v.bstrVal,SysStringLen(v.bstrVal));
 VariantClear(&v);if(s.size()>100)s.resize(100);return s;
}
static double arenaWmiValue(IWbemClassObject* o){
 VARIANT v,w;VariantInit(&v);VariantInit(&w);double value=-1;
 if(SUCCEEDED(o->Get(L"Value",0,&v,nullptr,nullptr))&&v.vt!=VT_NULL&&v.vt!=VT_EMPTY&&SUCCEEDED(VariantChangeType(&w,&v,0,VT_R8)))value=w.dblVal;
 VariantClear(&v);VariantClear(&w);return value;
}
static void arenaWmiSensors(ArenaReading& cpu,ArenaReading& board,ArenaReading& gpu,ArenaReading& gpuLoad,ArenaReading& fan){
 ComPtr<IWbemLocator> loc;if(FAILED(CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&loc))))return;
 ComPtr<IWbemServices> svc;BSTR ns=SysAllocString(L"ROOT\\LibreHardwareMonitor");
 if(!ns)return;HRESULT hr=loc->ConnectServer(ns,nullptr,nullptr,nullptr,WBEM_FLAG_CONNECT_USE_MAX_WAIT,nullptr,nullptr,&svc);SysFreeString(ns);
 if(FAILED(hr)||!svc)return;
 if(FAILED(CoSetProxyBlanket(svc.Get(),RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE)))return;
 BSTR lang=SysAllocString(L"WQL"),query=SysAllocString(L"SELECT Name, Identifier, SensorType, Value FROM Sensor");
 ComPtr<IEnumWbemClassObject> rows;
 hr=lang&&query?svc->ExecQuery(lang,query,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows):E_OUTOFMEMORY;
 SysFreeString(lang);SysFreeString(query);if(FAILED(hr)||!rows)return;
 ULONGLONG start=GetTickCount64();
 for(int n=0;n<512&&GetTickCount64()-start<1800;++n){
  ComPtr<IWbemClassObject> o;ULONG got=0;
  hr=rows->Next(350,1,o.GetAddressOf(),&got);if(FAILED(hr)||!got||!o)break;
  auto name=arenaWmiText(o.Get(),L"Name"),label=arenaLower(name),id=arenaLower(arenaWmiText(o.Get(),L"Identifier")),type=arenaLower(arenaWmiText(o.Get(),L"SensorType"));
  double v=arenaWmiValue(o.Get());
  bool isCpu=arenaHas(id,L"/amdcpu/")||arenaHas(id,L"/intelcpu/");
  bool isBoard=arenaHas(id,L"/lpc/")||arenaHas(id,L"/superio/")||arenaHas(id,L"/motherboard/");
  bool isGpu=arenaHas(id,L"/gpunvidia/")||arenaHas(id,L"/gpuamd/")||arenaHas(id,L"/gpuintel/");
  int gpuRank=arenaHas(id,L"/gpunvidia/")?3:arenaHas(id,L"/gpuamd/")?2:1;
  if(type==L"temperature"){
   if(isCpu){
    int r=arenaHas(label,L"tctl/tdie")||label==L"cpu package"?4:label==L"core (tdie)"||label==L"core (tctl)"?3:label==L"core max"?2:0;
    if(r)cpu.put(v,r,name,0,130);
   }
   if(isBoard&&(label==L"system"||label==L"system 1"||label==L"system 2"||label==L"motherboard"||label==L"mainboard"||label==L"board"))board.put(v,label==L"system"||label==L"motherboard"?2:1,name,0,130);
   if(isGpu&&(label==L"gpu core"||label==L"gpu temperature"))gpu.put(v,gpuRank,name,0,130);
  }
  if(type==L"load"&&isGpu&&label==L"gpu core")gpuLoad.put(v,gpuRank,name,0,100);
  if(type==L"fan"&&isBoard&&(label==L"cpu fan"||label==L"cpu fan 1"||label==L"cpu"))fan.put(v,1,name,0,30000);
 }
}
static void arenaNvidia(ArenaReading& gpu,ArenaReading& load,std::wstring& model){
 wchar_t path[MAX_PATH]={};UINT len=GetSystemDirectoryW(path,MAX_PATH);if(!len||len>=MAX_PATH-12)return;
 wcscat_s(path,L"\\nvml.dll");HMODULE dll=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!dll)return;
 using Init=int(__cdecl*)();using Count=int(__cdecl*)(unsigned*);using Handle=int(__cdecl*)(unsigned,void**);using Temp=int(__cdecl*)(void*,unsigned,unsigned*);
 struct Util{unsigned gpu,memory;};using Usage=int(__cdecl*)(void*,Util*);using Name=int(__cdecl*)(void*,char*,unsigned);
 auto init=(Init)GetProcAddress(dll,"nvmlInit_v2");auto stop=(Init)GetProcAddress(dll,"nvmlShutdown");
 auto count=(Count)GetProcAddress(dll,"nvmlDeviceGetCount_v2");auto handle=(Handle)GetProcAddress(dll,"nvmlDeviceGetHandleByIndex_v2");
 auto temp=(Temp)GetProcAddress(dll,"nvmlDeviceGetTemperature");auto util=(Usage)GetProcAddress(dll,"nvmlDeviceGetUtilizationRates");auto name=(Name)GetProcAddress(dll,"nvmlDeviceGetName");
 if(init&&stop&&count&&handle&&init()==0){
  unsigned n=0;void* dev=nullptr;if(count(&n)==0&&n&&handle(0,&dev)==0&&dev){
   unsigned t=0;Util u{};char label[96]={};
   if(name&&name(dev,label,sizeof(label))==0)model=wide(label);
   if(temp&&temp(dev,0,&t)==0)gpu.put(t,10,L"NVIDIA NVML",0,130);
   if(util&&util(dev,&u)==0)load.put(u.gpu,10,L"NVIDIA NVML",0,100);
  }stop();
 }
 FreeLibrary(dll);
}
static std::wstring arenaNum(double v){return v>=0&&std::isfinite(v)?std::to_wstring((int)std::lround(v)):L"null";}
static std::wstring arenaSample(ArenaCpuTimes& times){
 ArenaReading cpu,board,gpu,load,fan;std::wstring model;
 double cpuLoad=arenaCpuLoad(times),ramLoad=-1;MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);if(GlobalMemoryStatusEx(&mem))ramLoad=mem.dwMemoryLoad;
 arenaNvidia(gpu,load,model);
 HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(SUCCEEDED(hr)){arenaWmiSensors(cpu,board,gpu,load,fan);CoUninitialize();}
 return L"{\"hardwareLive\":true,\"cpuTemp\":"+arenaNum(cpu.value)+L",\"boardTemp\":"+arenaNum(board.value)+L",\"gpuTemp\":"+arenaNum(gpu.value)+L",\"gpuLoad\":"+arenaNum(load.value)+L",\"cpuLoad\":"+arenaNum(cpuLoad)+L",\"ramLoad\":"+arenaNum(ramLoad)+L",\"fanRpm\":"+arenaNum(fan.value)+L",\"cpuSensor\":"+quote(cpu.name)+L",\"boardSensor\":"+quote(board.name)+L",\"gpuSensor\":"+quote(gpu.name)+L",\"gpuModel\":"+quote(model)+L",\"fanSensor\":"+quote(fan.name)+L"}";
}

