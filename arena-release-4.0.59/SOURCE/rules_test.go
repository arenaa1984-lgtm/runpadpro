package main

import (
 "encoding/json"
 "strings"
 "testing"
)
func TestClubRules(t *testing.T) {
 s:=defaults(); if err:=validate(s);err!=nil { t.Fatal(err) }
 s.Rules="Правила клуба\n1. Тест <script>"
 if err:=validate(s);err!=nil {t.Fatal(err)}
 b,err:=json.Marshal(Snapshot{ServerMS:123,Settings:s}); if err!=nil {t.Fatal(err)}
 var v Snapshot; if err=json.Unmarshal(b,&v);err!=nil||v.Settings.Rules!=s.Rules {t.Fatal("rules round trip")}
 s.Rules=strings.Repeat("Я",8001);if validate(s)==nil {t.Fatal("too long accepted")}
 s.Rules="bad\x00";if validate(s)==nil {t.Fatal("control char accepted")}
}
