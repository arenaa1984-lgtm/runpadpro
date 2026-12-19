//go:build !windows

package main
import "errors"
func currentGame()(string,error){return "",errors.New("Windows process snapshot unavailable")}
