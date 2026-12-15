// Display-only identity resolver. Never changes the license or launch request.
#ifndef ARENA_ART_ID_H
#define ARENA_ART_ID_H
#include <string>
static std::wstring ArenaArtCompact(const wchar_t* name)
{
  std::wstring s;
  if(name)for(const wchar_t* p=name;*p;++p){
    wchar_t c=*p;
    if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';
    if((c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9'))s+=c;
  }
  return s;
}
static int ArenaArtId(const wchar_t* name)
{
  std::wstring s=ArenaArtCompact(name);
  if(s.find(L"left4dead2")!=s.npos||s.find(L"left4deadii")!=s.npos||s.find(L"l4d2")!=s.npos)return 4;
  if(s.find(L"left4dead")!=s.npos||s.find(L"l4d")!=s.npos)return 5;
  if(s.find(L"counterstrike16")!=s.npos||s.find(L"cs16")!=s.npos)return 8;
  if(s.find(L"counterstrike2")!=s.npos||s.find(L"cs2")!=s.npos||s.find(L"csgo")!=s.npos)return 0;
  if(s.find(L"pubg")!=s.npos||s.find(L"battlegrounds")!=s.npos)return 1;
  if(s.find(L"grandtheftauto")!=s.npos||s.find(L"gta")!=s.npos)return 2;
  if(s==L"rust"||s.find(L"rustonline")==0||s.find(L"rustclub")==0||s.find(L"ruststeam")==0)return 3;
  if(s.find(L"dota2")!=s.npos||s==L"dota")return 6;
  if(s.find(L"rainbowsix")!=s.npos||s.find(L"r6siege")!=s.npos)return 7;
  if(s.find(L"back4blood")!=s.npos)return 9;
  if(s.find(L"dyinglight2")!=s.npos)return 10;
  if(s.find(L"mafia")!=s.npos)return 11;
  if(s.find(L"warface")!=s.npos)return 12;
  return -1;
}
static unsigned long ArenaArtSteamId(const char* value)
{
  if(!value)return 0;
  std::string s(value);
  for(size_t i=0;i<s.size();++i)if(s[i]>='A'&&s[i]<='Z')s[i]+='a'-'A';
  const char* markers[]={"-applaunch ","steam://rungameid/","steam://run/"};
  for(int k=0;k<3;++k){
    size_t pos=s.find(markers[k]);
    if(pos==s.npos)continue;
    pos+=std::string(markers[k]).size();
    while(pos<s.size()&&(s[pos]==' '||s[pos]=='\t'||s[pos]=='"'))++pos;
    unsigned long id=0;size_t n=0;
    while(pos<s.size()&&s[pos]>='0'&&s[pos]<='9'){
      if(n++>=9)return 0;
      id=id*10+(s[pos++]-'0');
    }
    if(n&&(pos==s.size()||s[pos]==' '||s[pos]=='\t'||s[pos]=='"'||s[pos]=='/'||s[pos]=='?'))return id;
  }
  return 0;
}
static int ArenaArtBySteamId(unsigned long id)
{
  switch(id){
    case 730:return 0;case 578080:return 1;case 271590:case 3240220:return 2;
    case 252490:return 3;case 550:return 4;case 500:return 5;
    case 570:return 6;case 359550:return 7;case 10:return 8;
    case 924970:return 9;case 534380:return 10;case 1030840:return 11;case 291480:return 12;
  }
  return -1;
}
static int ArenaArtResolve(const wchar_t* name,const char* args,const char* exe)
{
  unsigned long id=ArenaArtSteamId(args);
  if(!id)id=ArenaArtSteamId(exe);
  return id?ArenaArtBySteamId(id):ArenaArtId(name);
}
#endif
