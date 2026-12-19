//go:build windows

package main
import (
 "syscall"
 "unsafe"
)
func currentGame()(string,error){
 h,e:=syscall.CreateToolhelp32Snapshot(syscall.TH32CS_SNAPPROCESS,0);if e!=nil{return "",e};defer syscall.CloseHandle(h)
 var entry syscall.ProcessEntry32;entry.Size=uint32(unsafe.Sizeof(entry));if e=syscall.Process32First(h,&entry);e!=nil{return "",e}
 var names []string
 for {names=append(names,syscall.UTF16ToString(entry.ExeFile[:]));if e=syscall.Process32Next(h,&entry);e!=nil{if e==syscall.ERROR_NO_MORE_FILES{break};return "",e}}
 return gameFromNames(names),nil
}
