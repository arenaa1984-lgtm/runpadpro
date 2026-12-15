#include "../client/rshell/arena_art_id.h"
#include <stdio.h>
int main(){
  struct Case {const wchar_t* name;const char* args;const char* exe;int expected;};
  const Case cases[]={
    {L"Left 4 Dead",0,0,5},{L"Left 4 Dead 2",0,0,4},{L"Left4Dead-2",0,0,4},
    {L"Left 4 Dead II",0,0,4},{L"L4D2",0,0,4},{L"Left 4 Dead","-applaunch 550",0,4},
    {L"Counter-Strike 2",0,0,0},{L"CS2 PRIME",0,0,0},{L"PUBG BATTLEGROUNDS",0,0,1},
    {L"CS2 PRIME","-applaunch 730",0,0},{L"PUBG","-applaunch 578080",0,1},
    {L"Steam","-applaunch 550 -novid",0,4},{L"Steam",0,"steam://rungameid/500",5},
    {L"GTA V","-applaunch 271590",0,2},{L"Rust",0,0,3},{L"Dota 2",0,0,6},
    {L"Rainbow Six Siege",0,0,7},{L"Counter-Strike 1.6",0,0,8},
    {L"Back 4 Blood",0,0,9},{L"Dying Light 2",0,0,10},{L"Mafia",0,0,11},
    {L"Warface",0,0,12},{L"Unknown",0,0,-1},{L"Trust",0,0,-1},
    {L"CS2","-applaunch 1234567",0,-1},{L"Steam","-applaunch \"730\" ",0,0}
  };
  for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i){
    int got=ArenaArtResolve(cases[i].name,cases[i].args,cases[i].exe);
    if(got!=cases[i].expected){printf("case %u: expected %d, got %d\n",i,cases[i].expected,got);return 1;}
  }
  printf("All %u identity tests passed.\n",(unsigned)(sizeof(cases)/sizeof(cases[0])));return 0;
}
