package main

import (
 "regexp"
 "strings"
)

// The extra identifiers below are used only on the client. The classifier
// receives OS data locally; it returns a canonical game ID, never a path/argument.
// An ambiguous executable without corroborating evidence is not a game report.
var argumentGame = regexp.MustCompile(`(?i)(?:^|\s)-game\s+(?:"([^"]+)"|([^\s"]+))`)
var pubgPackage = regexp.MustCompile(`(?i)(?:^|[^a-z0-9_.])(?:com\.tencent\.ig|com\.pubg\.krmobile|com\.vng\.pubgmobile|com\.rekoo\.pubgm|com\.pubg\.imobile)(?:$|[^a-z0-9_.])`)
func ambiguousProcess(name string) bool {
 switch strings.ToLower(name) {
 case "hl.exe","hl2.exe","cs.exe","cstrike.exe","generals.exe","game.dat","game.exe","worldoftanks.exe","worldoftanks64.exe","aces.exe","java.exe","javaw.exe","androidemulator.exe","androidemulatoren.exe","androidemulatorex.exe","aow_exe.exe","pathofexile.exe","pathofexile_x64.exe","pathofexile_steam.exe","pathofexile_x64steam.exe":
  return true
 }
 return false
}
func requiresArguments(name string)bool{
 switch strings.ToLower(name){case "hl.exe","hl2.exe","cs.exe","cstrike.exe","java.exe","javaw.exe","androidemulator.exe","androidemulatoren.exe","androidemulatorex.exe","aow_exe.exe":return true};return false
}
func gameArgument(args string)string {
 m:=argumentGame.FindStringSubmatch(args);if len(m)==0{return ""}
 v:=m[1];if v==""{v=m[2]};v=strings.ToLower(strings.ReplaceAll(v,"\\","/"))
 v=strings.TrimSuffix(v,"/");if i:=strings.LastIndexByte(v,'/');i>=0{v=v[i+1:]};return v
}
func pathHas(path string, markers ...string)bool {
 // Match whole path segments or a product-qualified folder, not unrelated files.
 for _,seg:=range strings.Split(strings.ToLower(strings.ReplaceAll(path,"\\","/")),"/") {
  seg=strings.TrimSpace(strings.NewReplacer("_"," ","-"," ","."," ").Replace(seg))
  seg=strings.Join(strings.Fields(seg)," ")
  for _,m:=range markers {if seg==m||strings.HasPrefix(seg,m+" "){return true}}
 }
 return false
}
func resolveGameProcess(name,path,args string)string {
 name=strings.ToLower(name);argsLower:=strings.ToLower(args)
 switch name {
 case "hl.exe","cs.exe","cstrike.exe":
  g:=gameArgument(args);if g=="cstrike"{return "cs16"};if g=="valve"{return "halflife"};if g!=""{return ""}
  if pathHas(path,"counter strike 1 6","counter strike 16","cs 1 6","cs16","cs 16","кс 1 6"){return "cs16"}
  if name=="cstrike.exe"&&pathHas(path,"counter strike source","cs source"){return "cssource"}
  return "" // Half-Life/CS share hl.exe; generic directories alone are insufficient.
 case "hl2.exe":
  g:=gameArgument(args);switch g{case "cstrike":return "cssource";case "hl2":return "halflife2";case "tf":return "tf2";case "":default:return ""}
  if pathHas(path,"counter strike source","cs source"){return "cssource"}
  if pathHas(path,"half life 2"){return "halflife2"}
  return ""
 case "generals.exe","game.dat":
  if pathHas(path,"zero hour","generals zero hour","command and conquer generals zero hour","command & conquer generals zero hour","c&c generals zero hour","cnc generals zero hour"){return "zero-hour"}
  if pathHas(path,"generals","command and conquer generals","command & conquer generals","c&c generals","cnc generals"){return "generals"}
  return ""
 case "game.exe":
  if pathHas(path,"warface","warface clutch","варфейс"){return "warface"};return ""
 case "worldoftanks.exe","worldoftanks64.exe":
  ru:=pathHas(path,"мир танков","mir tankov","lesta","world of tanks ru","wot ru","world of tanks lesta","wot lesta","tanki")
  eu:=pathHas(path,"world of tanks eu","wot eu","wargaming","world of tanks europe","wot europe")
  if ru&&!eu{return "lesta"};if eu&&!ru{return "wot"};return "tanks"
 case "aces.exe":
  if pathHas(path,"war thunder","warthunder"){return "warthunder"};return ""
 case "java.exe","javaw.exe":
  for _,term:=range []string{"net.minecraft.client.main.main","net.fabricmc.loader.impl.launch.knot.knotclient","net.fabricmc.loader.launch.knot.knotclient","org.quiltmc.loader.impl.launch.knot.knotclient","--launchtarget forgeclient","--launchtarget neoforgeclient"}{
   if strings.Contains(argsLower,term){return "minecraft"}
  }
  return ""
 case "androidemulator.exe","androidemulatoren.exe","androidemulatorex.exe","aow_exe.exe":
  if pubgPackage.MatchString(args){return "pubgmobile"};return ""
 case "pathofexile.exe","pathofexile_x64.exe","pathofexile_steam.exe","pathofexile_x64steam.exe":
  if pathHas(path,"path of exile 2","pathofexile2"){return "poe2"};if pathHas(path,"path of exile","pathofexile"){return "poe"};return ""
 }
 return gameProcesses[name]
}
