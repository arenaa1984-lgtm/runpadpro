package main
import("testing";"time";"net/http/httptest";"bytes";"strings")
func TestGameStats(t *testing.T){
 if gameFromNames([]string{"Steam.exe","TSLGAME.exe","TslGame.exe"})!="pubg"{t.Fatal("game name or dedup")};if gameFromNames([]string{"cs2.exe","tslgame.exe"})!=""{t.Fatal("ambiguous concurrent games counted")};if gameFromNames([]string{"steam.exe","explorer.exe","hl.exe"})!=""{t.Fatal("non-game or ambiguous process counted")}
 dir:=t.TempDir();s:=openStats(dir);n:=time.Date(2026,12,19,10,0,0,0,statsZone)
 if e:=s.observe("pc1","1","pubg",n);e!=nil{t.Fatal(e)};if e:=s.observe("pc1","2","pubg",n.Add(30*time.Second));e!=nil{t.Fatal(e)}
 if e:=s.observe("pc1","2","pubg",n.Add(60*time.Second));e==nil{t.Fatal("duplicate accepted")}
 if e:=s.observe("pc2","3","cs2",n);e!=nil{t.Fatal(e)};if e:=s.observe("pc2","4","cs2",n.Add(60*time.Second));e!=nil{t.Fatal(e)}
 if e:=s.observe("pc1","5","pubg",n.Add(4*time.Minute));e!=nil{t.Fatal(e)}
 a:=s.snapshot(n.Add(4*time.Minute));if len(a.Games)!=2||a.Games[0].ID!="cs2"||a.Games[0].Seconds!=60||a.Games[1].Seconds!=30{t.Fatalf("bad ranking %#v",a.Games)}
 r:=openStats(dir).snapshot(n.Add(4*time.Minute));if len(r.Games)!=2||r.Games[0].Seconds!=60{t.Fatal("persistence")};if len(s.snapshot(n.AddDate(0,0,7)).Games)!=0{t.Fatal("retention")}
}
func TestMidnightAndAuth(t *testing.T){
 s:=openStats(t.TempDir());n:=time.Date(2026,12,19,23,59,45,0,statsZone);s.observe("pc1","1","rust",n);s.observe("pc1","2","rust",n.Add(30*time.Second));if s.Days["2026-12-19"]["rust"]!=15||s.Days["2026-12-20"]["rust"]!=15{t.Fatal(s.Days)}
 b:=[]byte(`{"game":"rust"}`);key:=strings.Repeat("a",64);nonce:=strings.Repeat("b",64);h:=s.handler(key)
 req:=httptest.NewRequest("POST","http://localhost/game-report",bytes.NewReader(b));req.RemoteAddr="192.168.2.20:1234";req.Header.Set("X-Arena-Nonce",nonce);w:=httptest.NewRecorder();h(w,req);if w.Code!=403{t.Fatal(w.Code)}
 req=httptest.NewRequest("POST","http://localhost/game-report",bytes.NewReader(b));req.RemoteAddr="192.168.2.20:1234";req.Header.Set("X-Arena-Nonce",nonce);req.Header.Set("X-Arena-Auth",reportMAC(key,nonce,b));w=httptest.NewRecorder();h(w,req);if w.Code!=204{t.Fatal(w.Code)}
}
