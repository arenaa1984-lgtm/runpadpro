package main

import (
 "bytes"
 "encoding/json"
 "errors"
 "io"
 "net"
 "net/http"
 "os"
 "path/filepath"
 "sort"
 "sync"
 "time"
)

// Known game executables plus locally resolved ambiguous processes. Only the canonical ID
// leaves the PC; paths, arguments, window titles, usernames and account data never leave it.
var gameProcesses = map[string]string{
 "cs2.exe":"cs2", "tslgame.exe":"pubg", "gta5.exe":"gta", "gta5_enhanced.exe":"gta-enhanced", "rustclient.exe":"rust",
 "dota2.exe":"dota2", "valorant-win64-shipping.exe":"valorant", "robloxplayerbeta.exe":"roblox", "left4dead.exe":"l4d", "left4dead2.exe":"l4d2",
 "rdr2.exe":"rdr2", "mafia.exe":"mafia", "mafiadefinitiveedition.exe":"mafia-de", "back4blood.exe":"back4blood", "back4blood-win64-shipping.exe":"back4blood", "blur.exe":"blur",
 "r5apex.exe":"apex", "r5apex_dx12.exe":"apex", "dayz_x64.exe":"dayz", "dayz.exe":"dayz", "league of legends.exe":"league", "rainbowsix.exe":"r6", "rainbowsix_vulkan.exe":"r6", "rainbowsix_dx11.exe":"r6",
 "deadbydaylight-win64-shipping.exe":"deceased", "payday2_win32_release.exe":"payday2", "dyinglightgame.exe":"dyinglight", "dyinglightgame_x64_rwdi.exe":"dyinglight2", "tekken7-win64-shipping.exe":"tekken7", "tekken8-win64-shipping.exe":"tekken8",
 "mk11.exe":"mk11", "mk12.exe":"mk1", "efootball.exe":"efootball", "needforspeedheat.exe":"nfsh", "needforspeedunbound.exe":"nfsu", "discovery.exe":"thefinals", "portal2.exe":"portal2", "gmod.exe":"garrysmod", "gmod64.exe":"garrysmod", "tf_win64.exe":"tf2", "crossfire.exe":"crossfire", "worldofwarships.exe":"wows", "worldofwarships64.exe":"wows",
 "cstrike_win64.exe":"cssource", "cstrike_win32.exe":"cssource",
 "hl2_win64.exe":"halflife2",
 "mirtankov.exe":"lesta", "mir_tankov.exe":"lesta",
 "warface.exe":"warface", "warface.x64.exe":"warface",
 "rdr.exe":"rdr", "rdr1.exe":"rdr",
 "minecraft.windows.exe":"minecraft",
 "war3.exe":"warcraft3", "warcraft iii.exe":"warcraft3", "warcraft iii x86_64.exe":"warcraft3",
 "starcraft.exe":"starcraft",
 "sc2.exe":"starcraft2", "sc2_x64.exe":"starcraft2",
 "wow.exe":"wow", "wow-64.exe":"wow",
 "wowclassic.exe":"wowclassic", "wowclassict.exe":"wowclassic",
 "overwatch.exe":"overwatch",
 "diablo iv.exe":"diablo4",
 "diablo iii.exe":"diablo3", "diablo iii64.exe":"diablo3",
 "d2r.exe":"diablo2r",
 "diabloimmortal.exe":"diabloimmortal",
 "hearthstone.exe":"hearthstone",
 "heroesofthestorm_x64.exe":"hots", "heroesofthestorm.exe":"hots",
 "bf6.exe":"bf6",
 "bf2042.exe":"bf2042",
 "bfv.exe":"bf5",
 "bf1.exe":"bf1",
 "bf4.exe":"bf4", "bf4_x86.exe":"bf4",
 "cod.exe":"cod", "cod22.exe":"cod", "modernwarfare.exe":"cod", "modernwarfareii.exe":"cod",
 "fortniteclient-win64-shipping.exe":"fortnite",
 "fc24.exe":"fc24",
 "fc25.exe":"fc25",
 "fc26.exe":"fc26",
 "fifa23.exe":"fifa23",
 "marvel-win64-shipping.exe":"marvelrivals", "marvelrivals.exe":"marvelrivals",
 "deltaforceclient-win64-shipping.exe":"deltaforce", "deltaforce-win64-shipping.exe":"deltaforce",
 "escapefromtarkov.exe":"tarkov",
 "rocketleague.exe":"rocketleague",
 "genshinimpact.exe":"genshin", "yuanshen.exe":"genshin",
 "starrail.exe":"starrail",
 "pathofexile.exe":"poe", "pathofexile_x64.exe":"poe", "pathofexile_steam.exe":"poe", "pathofexile_x64steam.exe":"poe",
 "pathofexile2.exe":"poe2", "pathofexile2_steam.exe":"poe2",
 "eldenring.exe":"eldenring",
 "cyberpunk2077.exe":"cyberpunk",
 "among us.exe":"amongus",
 "brawlhalla.exe":"brawlhalla",
 "forzahorizon5.exe":"forza5",
 "forzahorizon4.exe":"forza4",
 "hogwartslegacy.exe":"hogwarts",
 "narakabladepoint.exe":"naraka",
 "deadlock.exe":"deadlock",
 "sotgame.exe":"seaofthieves",
 "geometrydash.exe":"geometrydash",
 "eurotrucks2.exe":"ets2",
 "gta_sa.exe":"gta-sa", "gta-sa.exe":"gta-sa",
 "csgo.exe":"csgo",
 "battlebit.exe":"battlebit",
 "gta5_legacy.exe":"gta","gta5enhanced.exe":"gta-enhanced","r6siege.exe":"r6","rainbowsix_dx12.exe":"r6","tf.exe":"tf2","warships.exe":"wows",
}
var gameTitles=map[string]string{
 "cs2":"Counter-Strike 2", "pubg":"PUBG: Battlegrounds", "gta":"GTA Online", "gta-enhanced":"GTA V Enhanced", "rust":"Rust", "dota2":"Dota 2", "valorant":"VALORANT", "roblox":"Roblox", "l4d":"Left 4 Dead", "l4d2":"Left 4 Dead 2", "rdr2":"Red Dead Redemption 2", "mafia":"Mafia", "mafia-de":"Mafia: Definitive Edition", "back4blood":"Back 4 Blood", "blur":"Blur", "apex":"Apex Legends", "dayz":"DayZ", "league":"League of Legends", "r6":"Rainbow Six Siege", "deceased":"Dead by Daylight", "payday2":"PAYDAY 2", "dyinglight":"Dying Light", "dyinglight2":"Dying Light 2", "tekken7":"Tekken 7", "tekken8":"Tekken 8", "mk11":"Mortal Kombat 11", "mk1":"Mortal Kombat 1", "efootball":"eFootball", "nfsh":"Need for Speed Heat", "nfsu":"Need for Speed Unbound", "thefinals":"THE FINALS", "portal2":"Portal 2", "garrysmod":"Garry's Mod", "tf2":"Team Fortress 2", "crossfire":"CrossFire", "wows":"World of Warships",
 "cs16":"Counter-Strike 1.6",
 "cssource":"Counter-Strike: Source",
 "halflife":"Half-Life",
 "halflife2":"Half-Life 2",
 "generals":"C&C Generals",
 "zero-hour":"Generals: Zero Hour",
 "wot":"World of Tanks EU",
 "lesta":"Мир танков",
 "tanks":"World of Tanks / Мир танков",
 "warface":"Warface",
 "warthunder":"War Thunder",
 "rdr":"Red Dead Redemption",
 "minecraft":"Minecraft",
 "pubgmobile":"PUBG Mobile",
 "warcraft3":"Warcraft III",
 "starcraft":"StarCraft",
 "starcraft2":"StarCraft II",
 "wow":"World of Warcraft",
 "wowclassic":"World of Warcraft Classic",
 "overwatch":"Overwatch 2",
 "diablo4":"Diablo IV",
 "diablo3":"Diablo III",
 "diablo2r":"Diablo II: Resurrected",
 "diabloimmortal":"Diablo Immortal",
 "hearthstone":"Hearthstone",
 "hots":"Heroes of the Storm",
 "bf6":"Battlefield 6",
 "bf2042":"Battlefield 2042",
 "bf5":"Battlefield V",
 "bf1":"Battlefield 1",
 "bf4":"Battlefield 4",
 "cod":"Call of Duty / Warzone",
 "fortnite":"Fortnite",
 "fc24":"EA Sports FC 24",
 "fc25":"EA Sports FC 25",
 "fc26":"EA Sports FC 26",
 "fifa23":"FIFA 23",
 "marvelrivals":"Marvel Rivals",
 "deltaforce":"Delta Force",
 "tarkov":"Escape from Tarkov",
 "rocketleague":"Rocket League",
 "genshin":"Genshin Impact",
 "starrail":"Honkai: Star Rail",
 "poe":"Path of Exile",
 "poe2":"Path of Exile 2",
 "eldenring":"Elden Ring",
 "cyberpunk":"Cyberpunk 2077",
 "amongus":"Among Us",
 "brawlhalla":"Brawlhalla",
 "forza5":"Forza Horizon 5",
 "forza4":"Forza Horizon 4",
 "hogwarts":"Hogwarts Legacy",
 "naraka":"NARAKA: BLADEPOINT",
 "deadlock":"Deadlock",
 "seaofthieves":"Sea of Thieves",
 "geometrydash":"Geometry Dash",
 "ets2":"Euro Truck Simulator 2",
 "gta-sa":"GTA San Andreas / SA-MP",
 "csgo":"Counter-Strike: Global Offensive",
 "battlebit":"BattleBit Remastered",
}
const statsMaxPeers=256
var statsZone=time.FixedZone("ARENA",5*60*60)
func gameFromNames(names []string) string {
 game:=""
 for _,n:=range names { if k:=resolveGameProcess(n,"",""); k!="" {if game!=""&&game!=k{return ""};game=k} }
 return game
}
type GameStat struct { ID string `json:"id"`; Title string `json:"title"`; Seconds int64 `json:"seconds"`; Running int `json:"running"` }
type GameStats struct { Days int `json:"days"`; Games []GameStat `json:"games"`; Reporting int `json:"reporting"`; UpdatedMS int64 `json:"updatedMs"` }
type observation struct { Game string; At time.Time }
type statsStore struct { mu sync.Mutex; path string; Days map[string]map[string]int64; peers map[string]observation; nonces map[string]time.Time }
func openStats(dir string)*statsStore {
 s:=&statsStore{path:filepath.Join(dir,"game-stats.json"),Days:map[string]map[string]int64{},peers:map[string]observation{},nonces:map[string]time.Time{}}
 var saved map[string]map[string]int64
 if e:=readJSON(s.path,&saved);e==nil&&saved!=nil {s.Days=saved} else if e!=nil&&!os.IsNotExist(e) { // preserve an unreadable file; do not silently overwrite it
  s.path=filepath.Join(dir,"game-stats-recovered.json")
  if readJSON(s.path,&saved)==nil && saved!=nil {s.Days=saved}
 }
 return s
}
func statsDay(t time.Time)string{return t.In(statsZone).Format("2006-01-02")}
func (s *statsStore) prune(now time.Time) {
 cutoff:=statsDay(now.AddDate(0,0,-6));today:=statsDay(now)
 for d:=range s.Days {if d<cutoff||d>today{delete(s.Days,d)}}
 for k,p:=range s.peers{if now.Sub(p.At)>2*time.Minute||now.Before(p.At){delete(s.peers,k)}}
 for k,t:=range s.nonces{if now.Sub(t)>3*time.Minute||now.Before(t){delete(s.nonces,k)}}
}
func (s *statsStore) observe(peer,nonce,game string,now time.Time) error {
 if game!=""&&gameTitles[game]=="" {return errors.New("unknown game")}
 s.mu.Lock();defer s.mu.Unlock();s.prune(now)
 if _,ok:=s.nonces[nonce];ok{return errors.New("duplicate report")}
 p,ok:=s.peers[peer]; elapsed:=now.Sub(p.At)
 if ok&&elapsed<15*time.Second{return errors.New("report too frequent")}
 if !ok&&len(s.peers)>=statsMaxPeers{return errors.New("too many reporting stations")}
 if len(s.nonces)>=statsMaxPeers*16{return errors.New("report limit")}
 s.nonces[nonce]=now;s.peers[peer]=observation{game,now}
 if !ok||game==""||p.Game!=game||elapsed>65*time.Second{return nil}
 // Count only consecutive observations of the same process. A disconnection
 // is never treated as a long gaming session. Split intervals at club midnight.
 from:=p.At;for from.Before(now){local:=from.In(statsZone);mid:=time.Date(local.Year(),local.Month(),local.Day()+1,0,0,0,0,statsZone);end:=now;if mid.Before(end){end=mid};d:=statsDay(from);if s.Days[d]==nil{s.Days[d]=map[string]int64{}};s.Days[d][game]+=int64(end.Sub(from)/time.Second);from=end}
 return writeJSON(s.path,s.Days)
}
func (s *statsStore) snapshot(now time.Time)*GameStats {
 s.mu.Lock();defer s.mu.Unlock();s.prune(now)
 totals:=map[string]int64{};active:=map[string]int{};reporting:=0
 for _,day:=range s.Days{for k,n:=range day{if gameTitles[k]!=""&&n>0&&n<300000000{totals[k]+=n}}}
 for _,p:=range s.peers{if now.Sub(p.At)<=75*time.Second{reporting++;if p.Game!=""{active[p.Game]++}}}
 games:=[]GameStat{};for k,title:=range gameTitles{if totals[k]>0||active[k]>0{games=append(games,GameStat{k,title,totals[k],active[k]})}}
 sort.Slice(games,func(i,j int)bool{if games[i].Seconds!=games[j].Seconds{return games[i].Seconds>games[j].Seconds};return games[i].ID<games[j].ID})
 return &GameStats{7,games,reporting,now.UnixMilli()}
}
type gameReport struct {Game string `json:"game"`}
func reportMAC(key,nonce string,body []byte)string{return mac(key,nonce,append([]byte("/game-report\n"),body...))}
func (s *statsStore) handler(key string) http.HandlerFunc {return func(w http.ResponseWriter,r *http.Request){
 noCache(w);if r.Method!="POST"{http.Error(w,"method",405);return}
 peer,_,e:=net.SplitHostPort(r.RemoteAddr);ip:=net.ParseIP(peer);if e!=nil||ip==nil||(!ip.IsPrivate()&&!ip.IsLoopback()){http.Error(w,"LAN only",403);return}
 body,e:=io.ReadAll(http.MaxBytesReader(w,r.Body,512));nonce:=r.Header.Get("X-Arena-Nonce")
 if e!=nil||!validHash.MatchString(nonce)||!same(r.Header.Get("X-Arena-Auth"),reportMAC(key,nonce,body)){http.Error(w,"not authorized",403);return}
 var p gameReport;if json.Unmarshal(body,&p)!=nil{http.Error(w,"invalid report",400);return}
 if e=s.observe(peer,nonce,p.Game,time.Now());e!=nil{http.Error(w,"report rejected",400);return};w.WriteHeader(204)
}}
func reportGames(c Connection,client *http.Client){
 for {game,e:=currentGame();if e==nil {b,_:=json.Marshal(gameReport{game});nonce:=random(32);req,e:=http.NewRequest("POST",c.URL+"/game-report",bytes.NewReader(b));if e==nil{req.Header.Set("Content-Type","application/json");req.Header.Set("X-Arena-Nonce",nonce);req.Header.Set("X-Arena-Auth",reportMAC(c.Key,nonce,b));if res,e:=client.Do(req);e==nil{res.Body.Close()}}};time.Sleep(30*time.Second)}
}
