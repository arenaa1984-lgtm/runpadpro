package main

import (
	"context"
	"fmt"
	"io"
	"net"
	"net/http"
	"strings"
	"time"
)

func providerForAS(records []string) string {
	p := "unknown"
	for _, r := range records {
		for _, as := range strings.Fields(strings.SplitN(r, "|", 2)[0]) {
			n := "unknown"
			switch as {
			case "9198", "50482":
				n = "kaz"
			case "58172", "43606":
				n = "fre"
			}
			if n == "unknown" || (p != "unknown" && p != n) {
				return "unknown"
			}
			p = n
		}
	}
	return p
}
func publicIPv4(c *http.Client) net.IP {
	for _, u := range []string{"https://api.ipify.org", "https://ipv4.icanhazip.com/"} {
		r, e := c.Get(u)
		if e != nil {
			continue
		}
		b, e := io.ReadAll(io.LimitReader(r.Body, 129))
		r.Body.Close()
		if e != nil || r.StatusCode != 200 || len(b) > 128 {
			continue
		}
		ip := net.ParseIP(strings.TrimSpace(string(b))).To4()
		if ip != nil && ip.IsGlobalUnicast() && !ip.IsPrivate() {
			return ip
		}
	}
	return nil
}
func watchISP(out chan<- string) {
	c := &http.Client{Timeout: 3 * time.Second, Transport: &http.Transport{Proxy: nil, DisableKeepAlives: true, DialContext: func(ctx context.Context, _ string, a string) (net.Conn, error) {
		return (&net.Dialer{Timeout: 2 * time.Second}).DialContext(ctx, "tcp4", a)
	}}, CheckRedirect: func(*http.Request, []*http.Request) error { return fmt.Errorf("redirect denied") }}
	cachedIP, p := "", "unknown"
	var at time.Time
	for {
		s := "unverified"
		ip := publicIPv4(c)
		if ip != nil {
			s = "unknown"
			if ip.String() != cachedIP || time.Since(at) > 30*time.Minute {
				q := fmt.Sprintf("%d.%d.%d.%d.origin.asn.cymru.com.", ip[3], ip[2], ip[1], ip[0])
				ctx, cancel := context.WithTimeout(context.Background(), 3*time.Second)
				r, e := net.DefaultResolver.LookupTXT(ctx, q)
				cancel()
				if e == nil && len(r) > 0 {
					cachedIP = ip.String()
					p = providerForAS(r)
					at = time.Now()
				} else {
					cachedIP = ""
				}
			}
			if cachedIP == ip.String() {
				s = p
			}
		}
		out <- s
		time.Sleep(20 * time.Second)
	}
}
