package main

import (
	"bytes"
	"crypto/hmac"
	"crypto/rand"
	"crypto/sha256"
	_ "embed"
	"encoding/hex"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"image"
	"image/gif"
	"image/jpeg"
	_ "image/png"
	"io"
	"log"
	"net"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"sync"
	"time"
)

//go:embed control.html
var control []byte

const maxImage = 8 << 20

var validHash = regexp.MustCompile(`^[a-f0-9]{64}$`)
var builtins = map[string]bool{"a37-green.jpg": true, "a37-red.jpg": true, "a37-blue.jpg": true, "a40-room-green.jpg": true, "a40-room-red.jpg": true, "a40-room-blue.jpg": true, "a22-logo.jpg": true}
var neutral = Banner{Title: "ARENA 5×5", Subtitle: "ИГРАЙ В СВОЁМ РИТМЕ", Color: "blue", Art: "a22-logo.jpg", Room: "all", Mode: "text"}

type Banner struct {
	Title    string `json:"title"`
	Subtitle string `json:"subtitle"`
	Price    string `json:"price"`
	Hours    string `json:"hours"`
	Color    string `json:"color"`
	Art      string `json:"art"`
	Room     string `json:"room"`
	Mode     string `json:"mode"`
}
type Period struct {
	Start   string   `json:"start"`
	Banners []Banner `json:"banners"`
}
type Settings struct {
	Revision int64    `json:"revision"`
	Seconds  int      `json:"seconds"`
	Periods  []Period `json:"periods"`
	Rules    string   `json:"rules"`
}
type Connection struct {
	URL string `json:"url"`
	Key string `json:"key"`
}
type Snapshot struct {
	ServerMS int64    `json:"serverMs"`
	Settings Settings `json:"settings"`
	Stats *GameStats `json:"stats,omitempty"`
}
type Live struct {
	ISP      string   `json:"isp"`
	Tick     string   `json:"tick"`
	NowMS    int64    `json:"nowMs"`
	Synced   bool     `json:"synced"`
	Online   bool     `json:"online"`
	Settings Settings `json:"settings"`
	Stats *GameStats `json:"stats,omitempty"`
}

func defaults() Settings {
	return Settings{1, 12, []Period{{"08:00", []Banner{{"GREEN ROOM", "ДНЕВНОЙ ПАКЕТ", "1300", "11:00–18:00", "green", "a40-room-green.jpg", "all", "text"}, {"RED ROOM", "ДНЕВНОЙ ПАКЕТ", "2600", "11:00–18:00", "red", "a40-room-red.jpg", "all", "text"}, {"BLUE ROOM", "ДНЕВНОЙ ПАКЕТ", "1800", "11:00–18:00", "blue", "a40-room-blue.jpg", "all", "text"}}}, {"18:00", []Banner{{"ARENA NIGHT", "ВЕЧЕР В ARENA", "", "", "red", "a22-logo.jpg", "all", "text"}}}, {"00:00", []Banner{{"ARENA NIGHT", "ИГРАЙ ДО УТРА", "", "", "blue", "a22-logo.jpg", "all", "text"}}}}, ""}
}
func minute(s string) int {
	var h, m int
	if len(s) != 5 || s[2] != ':' {
		return -1
	}
	if _, e := fmt.Sscanf(s, "%02d:%02d", &h, &m); e != nil || h < 0 || h > 23 || m < 0 || m > 59 || fmt.Sprintf("%02d:%02d", h, m) != s {
		return -1
	}
	return h*60 + m
}
func allowedArt(s string) bool {
	return builtins[s] || len(s) == 72 && strings.HasPrefix(s, "a40-") && (strings.HasSuffix(s, ".jpg") || strings.HasSuffix(s, ".gif")) && validHash.MatchString(s[4:68])
}

// Bound decoded GIF memory before decoding frames.
func checkGIF(b []byte) error {
	bad := errors.New("GIF: повреждённый файл или слишком много кадров (до 240, суммарно до 80 Мп)")
	if len(b) < 13 || (string(b[:6]) != "GIF87a" && string(b[:6]) != "GIF89a") {
		return bad
	}
	le := func(p int) int { return int(b[p]) | int(b[p+1])<<8 }
	w, h := le(6), le(8)
	if w < 1 || h < 1 || w > 4096 || h > 4096 {
		return bad
	}
	i := 13
	if b[10]&128 != 0 {
		i += 3 * (1 << ((b[10] & 7) + 1))
	}
	skip := func() bool {
		for i < len(b) {
			n := int(b[i])
			i++
			if n == 0 {
				return true
			}
			i += n
			if i > len(b) {
				return false
			}
		}
		return false
	}
	frames := 0
	var pixels int64
	for i < len(b) {
		t := b[i]
		i++
		switch t {
		case 0x3b:
			if frames > 0 && i == len(b) {
				return nil
			}
			return bad
		case 0x21:
			if i >= len(b) {
				return bad
			}
			i++
			if !skip() {
				return bad
			}
		case 0x2c:
			if i+9 > len(b) {
				return bad
			}
			x, y, fw, fh := le(i), le(i+2), le(i+4), le(i+6)
			packed := b[i+8]
			i += 9
			if fw < 1 || fh < 1 || x+fw > w || y+fh > h {
				return bad
			}
			frames++
			pixels += int64(fw) * int64(fh)
			if frames > 240 || pixels > 80000000 {
				return bad
			}
			if packed&128 != 0 {
				i += 3 * (1 << ((packed & 7) + 1))
			}
			if i >= len(b) {
				return bad
			}
			i++
			if !skip() {
				return bad
			}
		default:
			return bad
		}
	}
	return bad
}
func artType(name string) string {
	if strings.HasSuffix(name, ".gif") {
		return "image/gif"
	}
	return "image/jpeg"
}
func validate(s Settings) error {
	if len([]rune(s.Rules)) > 8000 || len(s.Rules) > 32000 {
		return errors.New("Правила: максимум 8000 символов")
	}
	for _, r := range s.Rules {
		if (r < 32 && r != '\n' && r != '\r' && r != '\t') || r == 127 {
			return errors.New("Правила: недопустимые управляющие символы")
		}
	}

	if s.Seconds < 5 || s.Seconds > 120 || len(s.Periods) != 3 {
		return errors.New("Нужны три периода и интервал 5–120 секунд")
	}
	seen := map[int]bool{}
	for _, p := range s.Periods {
		m := minute(p.Start)
		if m < 0 || seen[m] || len(p.Banners) > 12 {
			return errors.New("Неверное расписание или более 12 баннеров")
		}
		seen[m] = true
		for _, b := range p.Banners {
			if len([]rune(b.Title)) > 30 || len([]rune(b.Subtitle)) > 44 || len([]rune(b.Price)) > 12 || len([]rune(b.Hours)) > 32 || !allowedArt(b.Art) || !one(b.Color, "green", "red", "blue") || !one(b.Room, "all", "green", "red", "blue", "main") || !one(b.Mode, "text", "image") {
				return errors.New("Неверные параметры баннера")
			}
		}
	}
	return nil
}
func one(s string, a ...string) bool {
	for _, x := range a {
		if s == x {
			return true
		}
	}
	return false
}
func random(n int) string {
	b := make([]byte, n)
	if _, e := rand.Read(b); e != nil {
		panic(e)
	}
	return hex.EncodeToString(b)
}
func mac(key, nonce string, b []byte) string {
	h := hmac.New(sha256.New, []byte(key))
	h.Write([]byte(nonce + "\n"))
	h.Write(b)
	return hex.EncodeToString(h.Sum(nil))
}
func same(a, b string) bool { return hmac.Equal([]byte(a), []byte(b)) }
func atomic(path string, b []byte) error {
	f, e := os.CreateTemp(filepath.Dir(path), ".a40-*")
	if e != nil {
		return e
	}
	name := f.Name()
	defer os.Remove(name)
	if _, e = f.Write(b); e != nil {
		f.Close()
		return e
	}
	if e = f.Close(); e != nil {
		return e
	}
	return os.Rename(name, path)
}
func writeJSON(path string, v any) error {
	b, e := json.Marshal(v)
	if e != nil {
		return e
	}
	return atomic(path, b)
}
func readJSON(path string, v any) error {
	b, e := os.ReadFile(path)
	if e != nil {
		return e
	}
	return json.Unmarshal(b, v)
}
func reply(w http.ResponseWriter, v any) {
	w.Header().Set("Content-Type", "application/json; charset=utf-8")
	json.NewEncoder(w).Encode(v)
}
func noCache(w http.ResponseWriter) {
	w.Header().Set("Cache-Control", "no-store")
	w.Header().Set("X-Content-Type-Options", "nosniff")
}
func fail(w http.ResponseWriter, e error, code int) { http.Error(w, e.Error(), code) }
func localIPs() []string {
	r := []string{}
	a, _ := net.InterfaceAddrs()
	for _, x := range a {
		ip, _, e := net.ParseCIDR(x.String())
		if e == nil && ip.To4() != nil && !ip.IsLoopback() && ip.IsPrivate() {
			r = append(r, ip.String())
		}
	}
	return r
}
func runServer(dir, lan, admin string) error {
	if e := os.MkdirAll(filepath.Join(dir, "art"), 0700); e != nil {
		return e
	}
	keyPath := filepath.Join(dir, "key.txt")
	raw, e := os.ReadFile(keyPath)
	if os.IsNotExist(e) {
		raw = []byte(random(32))
		if e = atomic(keyPath, raw); e != nil {
			return e
		}
	} else if e != nil {
		return e
	}
	key := strings.TrimSpace(string(raw))
	if !validHash.MatchString(key) {
		return errors.New("invalid server key")
	}
	var mu sync.RWMutex
	s := defaults()
	cfg := filepath.Join(dir, "settings.json")
	if e = readJSON(cfg, &s); os.IsNotExist(e) {
		if e = writeJSON(cfg, s); e != nil {
			return e
		}
	} else if e != nil {
		return e
	}
	if e = validate(s); e != nil {
		return e
	}
	token := random(32)
	asset := func(name string) ([]byte, error) {
		if !allowedArt(name) {
			return nil, errors.New("invalid image")
		}
		return os.ReadFile(filepath.Join(dir, "art", name))
	}
	stats := openStats(dir)
	public := http.NewServeMux()
	public.HandleFunc("/game-report", stats.handler(key))
	public.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		noCache(w)
		if r.Method != "GET" {
			http.Error(w, "read only", 405)
			return
		}
		nonce := r.Header.Get("X-Arena-Nonce")
		if !validHash.MatchString(nonce) || !same(r.Header.Get("X-Arena-Auth"), mac(key, nonce, []byte(r.URL.Path))) {
			http.Error(w, "not authorized", 403)
			return
		}
		var b []byte
		var e error
		if r.URL.Path == "/snapshot" {
			mu.RLock()
			snapshotSettings := s
			if r.Header.Get("X-Arena-GIF") != "1" {
				snapshotSettings.Periods = make([]Period, len(s.Periods))
				for i, p := range s.Periods {
					snapshotSettings.Periods[i] = Period{p.Start, append([]Banner{}, p.Banners...)}
					for j, banner := range snapshotSettings.Periods[i].Banners {
						if strings.HasSuffix(banner.Art, ".gif") {
							raw, err := os.ReadFile(filepath.Join(dir, "art", banner.Art+".fallback"))
							fallback := strings.TrimSpace(string(raw))
							if err != nil || !allowedArt(fallback) || !strings.HasSuffix(fallback, ".jpg") {
								fallback = "a22-logo.jpg"
							}
							if _, err = asset(fallback); err != nil {
								fallback = "a22-logo.jpg"
							}
							snapshotSettings.Periods[i].Banners[j].Art = fallback
						}
					}
				}
			}
			b, e = json.Marshal(Snapshot{ServerMS:time.Now().UnixMilli(), Settings:snapshotSettings, Stats:stats.snapshot(time.Now())})
			mu.RUnlock()
			w.Header().Set("Content-Type", "application/json")
		} else if strings.HasPrefix(r.URL.Path, "/art/") {
			b, e = asset(strings.TrimPrefix(r.URL.Path, "/art/"))
			w.Header().Set("Content-Type", artType(r.URL.Path))
		} else {
			http.NotFound(w, r)
			return
		}
		if e != nil {
			fail(w, e, 404)
			return
		}
		w.Header().Set("X-Arena-Signature", mac(key, nonce, b))
		w.Write(b)
	})
	priv := http.NewServeMux()
	priv.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		noCache(w)
		if r.Host != admin && r.Host != "localhost:"+strings.Split(admin, ":")[1] {
			http.Error(w, "local admin only", 403)
			return
		}
		if r.Method != "GET" && (!same(r.Header.Get("X-Arena-Token"), token) || r.Header.Get("Origin") != "http://"+r.Host) {
			http.Error(w, "not authorized", 403)
			return
		}
		switch r.URL.Path {
		case "/":
			if r.Method != "GET" {
				http.Error(w, "method", 405)
				return
			}
			w.Header().Set("Content-Type", "text/html; charset=utf-8")
			w.Header().Set("Content-Security-Policy", "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src 'self' blob:; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'")
			w.Write(bytes.ReplaceAll(control, []byte("__TOKEN__"), []byte(token)))
		case "/api/settings":
			if r.Method == "GET" {
				mu.RLock()
				reply(w, s)
				mu.RUnlock()
				return
			}
			if r.Method != "POST" {
				http.Error(w, "method", 405)
				return
			}
			var next Settings
			if e := json.NewDecoder(http.MaxBytesReader(w, r.Body, 128<<10)).Decode(&next); e != nil {
				fail(w, e, 400)
				return
			}
			if e := validate(next); e != nil {
				fail(w, e, 400)
				return
			}
			for _, p := range next.Periods {
				for _, b := range p.Banners {
					if _, e := asset(b.Art); e != nil {
						fail(w, errors.New("Не найдено изображение "+b.Art), 400)
						return
					}
				}
			}
			mu.Lock()
			defer mu.Unlock()
			if next.Revision != s.Revision {
				http.Error(w, "Настройки изменились: обновите страницу", 409)
				return
			}
			next.Revision = s.Revision + 1
			if e := writeJSON(cfg, next); e != nil {
				fail(w, e, 500)
				return
			}
			s = next
			reply(w, s)
		case "/api/upload":
			if r.Method != "POST" {
				http.Error(w, "method", 405)
				return
			}
			b, e := io.ReadAll(http.MaxBytesReader(w, r.Body, maxImage))
			if e != nil {
				fail(w, e, 400)
				return
			}
			ic, format, e := image.DecodeConfig(bytes.NewReader(b))
			if e != nil || !one(format, "jpeg", "png", "gif") || ic.Width < 1 || ic.Height < 1 || ic.Width > 4096 || ic.Height > 4096 || int64(ic.Width)*int64(ic.Height) > 12000000 {
				fail(w, errors.New("JPG/PNG/GIF до 8 МБ, до 4096 px и 12 Мп"), 400)
				return
			}
			if format == "gif" {
				if e = checkGIF(b); e != nil {
					fail(w, e, 400)
					return
				}
				if _, e = gif.DecodeAll(bytes.NewReader(b)); e != nil {
					fail(w, e, 400)
					return
				}
			}
			img, _, e := image.Decode(bytes.NewReader(b))
			if e != nil {
				fail(w, e, 400)
				return
			}
			var out bytes.Buffer
			if e = jpeg.Encode(&out, img, &jpeg.Options{Quality: 90}); e != nil {
				fail(w, e, 400)
				return
			}
			if out.Len() > maxImage {
				fail(w, errors.New("Сжатое изображение превышает 8 МБ"), 400)
				return
			}
			sum := sha256.Sum256(out.Bytes())
			name := "a40-" + hex.EncodeToString(sum[:]) + ".jpg"
			if e = atomic(filepath.Join(dir, "art", name), out.Bytes()); e != nil {
				fail(w, e, 500)
				return
			}
			if format == "gif" {
				fallback := name
				sum := sha256.Sum256(b)
				name = "a40-" + hex.EncodeToString(sum[:]) + ".gif"
				if e = atomic(filepath.Join(dir, "art", name), b); e != nil {
					fail(w, e, 500)
					return
				}
				if e = atomic(filepath.Join(dir, "art", name+".fallback"), []byte(fallback)); e != nil {
					fail(w, e, 500)
					return
				}
			}
			reply(w, map[string]string{"art": name})
		case "/api/game-stats":
			if r.Method != "GET" { http.Error(w,"method",405);return };reply(w,stats.snapshot(time.Now()))
		case "/api/info":
			reply(w, map[string]any{"ips": localIPs(), "time": time.Now().UnixMilli(), "port": strings.Split(lan, ":")[1]})
		case "/api/connection":
			if r.Method != "POST" {
				http.Error(w, "method", 405)
				return
			}
			var p struct {
				IP string `json:"ip"`
			}
			if e := json.NewDecoder(http.MaxBytesReader(w, r.Body, 2048)).Decode(&p); e != nil {
				fail(w, e, 400)
				return
			}
			if !one(p.IP, localIPs()...) {
				http.Error(w, "Выберите LAN IP сервера", 400)
				return
			}
			reply(w, Connection{"http://" + net.JoinHostPort(p.IP, strings.Split(lan, ":")[1]), key})
		default:
			if strings.HasPrefix(r.URL.Path, "/art/") && r.Method == "GET" {
				b, e := asset(strings.TrimPrefix(r.URL.Path, "/art/"))
				if e != nil {
					http.NotFound(w, r)
					return
				}
				w.Header().Set("Content-Type", artType(r.URL.Path))
				w.Write(b)
			} else {
				http.NotFound(w, r)
			}
		}
	})
	l1, e := net.Listen("tcp4", lan)
	if e != nil {
		return e
	}
	defer l1.Close()
	l2, e := net.Listen("tcp4", admin)
	if e != nil {
		return e
	}
	defer l2.Close()
	srv := func(h http.Handler) *http.Server {
		return &http.Server{Handler: h, ReadHeaderTimeout: 5 * time.Second, ReadTimeout: 20 * time.Second, WriteTimeout: 20 * time.Second, IdleTimeout: 30 * time.Second, MaxHeaderBytes: 8192}
	}
	errs := make(chan error, 2)
	go func() { errs <- srv(public).Serve(l1) }()
	go func() { errs <- srv(priv).Serve(l2) }()
	log.Printf("LAN %s; Control http://%s", lan, admin)
	return <-errs
}
func runClient(dir, connection string) error {
	var c Connection
	if e := readJSON(connection, &c); e != nil {
		return e
	}
	u, e := url.Parse(c.URL)
	if e != nil || u.Scheme != "http" || u.User != nil || u.Path != "" || u.RawQuery != "" || u.Fragment != "" || !validHash.MatchString(c.Key) {
		return errors.New("invalid connection")
	}
	ip := net.ParseIP(u.Hostname())
	if ip == nil || ip.To4() == nil || !ip.IsPrivate() || u.Port() != "8760" {
		return errors.New("use private IPv4 server:8760")
	}
	if e = os.MkdirAll(dir, 0755); e != nil {
		return e
	}
	client := &http.Client{Timeout: 4 * time.Second, Transport: &http.Transport{Proxy: nil, DisableKeepAlives: false, MaxIdleConnsPerHost: 2}, CheckRedirect: func(*http.Request, []*http.Request) error { return errors.New("redirect denied") }}
	get := func(path string, limit int64) ([]byte, error) {
		nonce := random(32)
		req, e := http.NewRequest("GET", c.URL+path, nil)
		if e != nil {
			return nil, e
		}
		req.Header.Set("X-Arena-GIF", "1")
		req.Header.Set("X-Arena-Nonce", nonce)
		req.Header.Set("X-Arena-Auth", mac(c.Key, nonce, []byte(path)))
		res, e := client.Do(req)
		if e != nil {
			return nil, e
		}
		defer res.Body.Close()
		if res.StatusCode != 200 {
			return nil, fmt.Errorf("HTTP %d", res.StatusCode)
		}
		b, e := io.ReadAll(io.LimitReader(res.Body, limit+1))
		if e != nil || int64(len(b)) > limit || !same(res.Header.Get("X-Arena-Signature"), mac(c.Key, nonce, b)) {
			return nil, errors.New("invalid signed response")
		}
		return b, nil
	}
	go reportGames(c,client)
	// Network I/O is separate from the local clock writer; outage never blocks the counter.
	type update struct {
		snap Snapshot
		at   time.Time
		ok   bool
	}
	updates := make(chan update, 1)
	go func() {
		for {
			start := time.Now()
			b, e := get("/snapshot", 128<<10)
			received := time.Now()
			var snap Snapshot
			ok := e == nil && json.Unmarshal(b, &snap) == nil && validate(snap.Settings) == nil && snap.ServerMS > 1700000000000 && snap.ServerMS < 4102444800000 && received.Sub(start) < 4*time.Second
			if ok {
				snap.ServerMS += received.Sub(start).Milliseconds() / 2
				for _, p := range snap.Settings.Periods {
					for _, banner := range p.Banners {
						if builtins[banner.Art] {
							continue
						}
						path := filepath.Join(dir, banner.Art)
						existing, _ := os.ReadFile(path)
						h := sha256.Sum256(existing)
						if hex.EncodeToString(h[:]) == banner.Art[4:68] {
							continue
						}
						img, e := get("/art/"+banner.Art, maxImage)
						h = sha256.Sum256(img)
						if e != nil || hex.EncodeToString(h[:]) != banner.Art[4:68] || atomic(path, img) != nil {
							ok = false
							break
						}
					}
					if !ok {
						break
					}
				}
			}
			updates <- update{snap, received, ok}
			time.Sleep(10 * time.Second)
		}
	}()
	ispUpdates := make(chan string, 1)
	go watchISP(ispUpdates)
	isp := "checking"
	var ispAt time.Time
	instance := random(8)
	var n uint64
	var snap Snapshot
	var anchor time.Time
	online := false
	for {
		select {
		case u := <-updates:
			online = u.ok
			if u.ok {
				snap = u.snap
				anchor = u.at
			}
		default:
		}
		select {
		case state := <-ispUpdates:
			isp = state
			ispAt = time.Now()
		default:
		}
		if !ispAt.IsZero() && time.Since(ispAt) > 45*time.Second {
			isp = "unverified"
		}
		n++
		valid := !anchor.IsZero() && time.Since(anchor) < 24*time.Hour
		live := Live{ISP: isp, Tick: fmt.Sprintf("%s-%d", instance, n), Synced: valid, Online: online && valid, Settings: snap.Settings, Stats:snap.Stats}
		if valid {
			live.NowMS = snap.ServerMS + time.Since(anchor).Milliseconds()
		}
		if e = writeJSON(filepath.Join(dir, "a40-live.json"), live); e != nil {
			log.Println(e)
		}
		time.Sleep(time.Second)
	}
}
func main() {
	mode := flag.String("mode", "server", "server, client or identify")
	dir := flag.String("dir", ".", "server data or theme folder")
	conn := flag.String("connection", "ARENA-CONNECTION.json", "client connection file")
	lan := flag.String("lan", ":8760", "LAN listen")
	admin := flag.String("admin", "127.0.0.1:8761", "local admin listen")
	flag.Parse()
	var e error
	if *mode == "client" {
		e = runClient(*dir, *conn)
	} else if *mode == "identify" {
		var k string
		k,e=currentGame()
		if e==nil { if k=="" {fmt.Println("No single supported game detected.")} else {fmt.Printf("%s | %s\n",k,gameTitles[k])} }
	} else if *mode == "server" {
		e = runServer(*dir, *lan, *admin)
	} else {
		e = errors.New("invalid mode")
	}
	if e != nil {
		log.Fatal(e)
	}
}
