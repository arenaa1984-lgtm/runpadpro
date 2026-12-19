//go:build windows

package main

import (
 "errors"
 "syscall"
 "unicode/utf16"
 "unsafe"
)

var (
 statsKernel32=syscall.NewLazyDLL("kernel32.dll")
 statsQueryPath=statsKernel32.NewProc("QueryFullProcessImageNameW")
 statsNtdll=syscall.NewLazyDLL("ntdll.dll")
 statsQueryCommand=statsNtdll.NewProc("NtQueryInformationProcess")
)

const statsProcessQueryLimitedInfo=0x1000
const statsProcessCommandLineInfo=60

func processPath(h syscall.Handle)string {
 if statsQueryPath.Find()!=nil{return ""}
 b:=make([]uint16,32768);n:=uint32(len(b))
 ok,_,_:=statsQueryPath.Call(uintptr(h),0,uintptr(unsafe.Pointer(&b[0])),uintptr(unsafe.Pointer(&n)))
 if ok==0||n==0||n>uint32(len(b)){return ""}
 return string(utf16.Decode(b[:n]))
}
type statsUnicodeString struct{Length,MaximumLength uint16;Buffer uintptr}
func processArguments(h syscall.Handle)string {
 // Windows 10/11: query only the known ambiguous game/emulator process, no
 // debug privilege, memory scanning, injection, subprocess or network access.
 if statsQueryCommand.Find()!=nil{return ""}
 var size uint32
 statsQueryCommand.Call(uintptr(h),statsProcessCommandLineInfo,0,0,uintptr(unsafe.Pointer(&size)))
 if size<uint32(unsafe.Sizeof(statsUnicodeString{}))||size>131072{return ""}
 b:=make([]byte,size);var used uint32
 status,_,_:=statsQueryCommand.Call(uintptr(h),statsProcessCommandLineInfo,uintptr(unsafe.Pointer(&b[0])),uintptr(size),uintptr(unsafe.Pointer(&used)))
 if status!=0{return ""}
 u:=(*statsUnicodeString)(unsafe.Pointer(&b[0]));base:=uintptr(unsafe.Pointer(&b[0]));end:=base+uintptr(len(b))
 // Never follow an unvalidated returned pointer.
 if u.Length%2!=0||u.Length>u.MaximumLength||u.Buffer<base||u.Buffer>end||uintptr(u.Length)>end-u.Buffer||u.Buffer%2!=0{return ""}
 offset:=int(u.Buffer-base)
 chars:=make([]uint16,int(u.Length)/2)
 for i:=range chars{chars[i]=uint16(b[offset+i*2])|uint16(b[offset+i*2+1])<<8}
 return string(utf16.Decode(chars))
}
func currentGame()(string,error){
 h,e:=syscall.CreateToolhelp32Snapshot(syscall.TH32CS_SNAPPROCESS,0);if e!=nil{return "",e};defer syscall.CloseHandle(h)
 var entry syscall.ProcessEntry32;entry.Size=uint32(unsafe.Sizeof(entry));if e=syscall.Process32First(h,&entry);e!=nil{return "",e}
 game:=""
 for {
  name:=syscall.UTF16ToString(entry.ExeFile[:]);var path,args string
  if ambiguousProcess(name){
   ph,err:=syscall.OpenProcess(statsProcessQueryLimitedInfo,false,entry.ProcessID)
   if err==nil {path=processPath(ph);if requiresArguments(name){args=processArguments(ph)};syscall.CloseHandle(ph)}
  }
  k:=resolveGameProcess(name,path,args)
  if k!=""{if game!=""&&game!=k{return "",nil};game=k}
  if e=syscall.Process32Next(h,&entry);e!=nil{if errors.Is(e,syscall.ERROR_NO_MORE_FILES){break};return "",e}
 }
 return game,nil
}
