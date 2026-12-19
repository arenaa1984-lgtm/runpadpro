package main
import("testing";"encoding/json";"os";"regexp";"path/filepath";"strings";"time")
func TestExpandedGames(t *testing.T){
 tests:=[]struct{name,path,args,want string}{
 {"HL.EXE",`D:\Steam\steamapps\common\Half-Life\hl.exe`,`"D:\Steam\Half-Life\hl.exe" -steam -game cstrike`,"cs16"},
 {"hl.exe",`D:\Games\CS 1.6\hl.exe`,"","cs16"},
 {"hl.exe",`D:\Steam\Half-Life\hl.exe`,`-game valve`,"halflife"},
 {"hl.exe",`D:\Steam\Half-Life\hl.exe`,"",""},
 {"hl.exe",`D:\Games\CS 1.6\hl.exe`,`-game dod`,""},
 {"hl2.exe",`D:\Steam\Counter-Strike Source\hl2.exe`,`-game cstrike`,"cssource"},
 {"cstrike_win64.exe","","","cssource"},
 {"hl2.exe",`D:\Steam\Half-Life 2\hl2.exe`,`-game hl2`,"halflife2"},
 {"game.exe",`D:\Games\Warface\Bin64Release\Game.exe`,"","warface"},
 {"game.exe",`D:\Games\SomeOtherGame\Game.exe`,"",""},
 {"game.dat",`D:\Games\Generals Zero Hour\game.dat`,"","zero-hour"},
 {"generals.exe",`D:\Games\Command and Conquer Generals\generals.exe`,"","generals"},
 {"worldoftanks.exe",`D:\Lesta\World_of_Tanks\win64\WorldOfTanks.exe`,"","lesta"},
 {"worldoftanks.exe",`D:\Games\World_of_Tanks_EU\win64\WorldOfTanks.exe`,"","wot"},
 {"worldoftanks.exe",`D:\Games\World_of_Tanks\win64\WorldOfTanks.exe`,"","tanks"},
 {"javaw.exe","",`net.minecraft.client.main.Main --accessToken SECRET`,"minecraft"},
 {"javaw.exe","",`net.minecraft.server.Main`,""},
 {"MinecraftLauncher.exe","","",""},
 {"AndroidEmulatorEx.exe","",`--package com.tencent.ig`,"pubgmobile"},
 {"AndroidEmulatorEx.exe","","",""},
 {"AndroidEmulatorEx.exe","",`--package com.tencent.ig.fake`,""},
 {"bf6.exe","","","bf6"},{"Overwatch.exe","","","overwatch"},{"SC2_x64.exe","","","starcraft2"},
 {"Warcraft III.exe","","","warcraft3"},{"Diablo IV.exe","","","diablo4"},{"WowClassic.exe","","","wowclassic"},
 {"Battle.net.exe","","",""},{"RiotClientServices.exe","","",""},{"EAAntiCheat.GameServiceLauncher.exe","","",""},
 {"PathOfExile.exe",`D:\Steam\Path of Exile 2\PathOfExile.exe`,"","poe2"},
 {"left4dead.exe","","","l4d"},{"left4dead2.exe","","","l4d2"},{"GTA5.exe","","","gta"},
 }
 for _,v:=range tests{if got:=resolveGameProcess(v.name,v.path,v.args);got!=v.want{t.Errorf("%s: got %q want %q",v.name,got,v.want)}}
 for n,k:=range gameProcesses{if gameTitles[k]==""{t.Errorf("process %s has no title",n)}}
 if len(gameTitles)!=96{t.Errorf("expected 96 game IDs, got %d",len(gameTitles))}
}
func TestExpandedGameMigration(t *testing.T){
 dir:=t.TempDir();now:=time.Date(2026,12,19,12,0,0,0,statsZone)
 if e:=os.WriteFile(filepath.Join(dir,"game-stats.json"),[]byte(`{"2026-12-19":{"cs2":330,"l4d":60}}`),0600);e!=nil{t.Fatal(e)}
 s:=openStats(dir);if e:=s.observe("p","1","cs16",now);e!=nil{t.Fatal(e)}
 if e:=s.observe("p","2","cs16",now.Add(30*time.Second));e!=nil{t.Fatal(e)}
 vals:=map[string]int64{};for _,g:=range s.snapshot(now.Add(30*time.Second)).Games{vals[g.ID]=g.Seconds}
 if vals["cs2"]!=330||vals["l4d"]!=60||vals["cs16"]!=30{t.Fatal(vals)}
}
func TestFrontendAndAgentIDsAgree(t *testing.T){
 b,e:=os.ReadFile("../payload/default/themes/01/a55-popular.js");if e!=nil{t.Fatal(e)}
 m:=regexp.MustCompile(`const games=(\{[^\n]+\});`).FindSubmatch(b);if len(m)!=2{t.Fatal("missing UI registry")}
 var ui map[string][]string;if e=json.Unmarshal(m[1],&ui);e!=nil{t.Fatal(e)}
 if len(ui)!=len(gameTitles){t.Fatalf("UI %d server %d",len(ui),len(gameTitles))}
 for k,game:=range ui{if gameTitles[k]==""||len(game)!=2||strings.TrimSpace(game[0])==""{t.Fatal(k,game)}}
}
