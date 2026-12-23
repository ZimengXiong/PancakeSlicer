package main

import (
	"bufio"
	"context"
	"crypto/aes"
	"crypto/cipher"
	"crypto/md5"
	"crypto/rand"
	"crypto/tls"
	"encoding/base64"
	"encoding/binary"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"math"
	"net"
	"net/http"
	"net/url"
	"os"
	"path"
	"strconv"
	"strings"
	"sync"
	"time"
)

const (
	anycubicInfoPort     = "18910"
	anycubicBrokerPort   = "9883"
	anycubicTopicRoot    = "anycubic/anycubicCloud/v1"
	anycubicPingInterval = 25 * time.Second
)

type anycubicInfo struct {
	DeviceType    string `json:"deviceType"`
	ModelID       any    `json:"modelId"`
	ModelName     string `json:"modelName"`
	Serial        string `json:"cn"`
	CtrlType      string `json:"ctrlType"`
	CtrlInfoURL   string `json:"ctrlInfoUrl"`
	DeviceName    string `json:"deviceName"`
	USN           string `json:"usn"`
	FileUploadURL string `json:"fileUploadurl"`
	RTSPURL       string `json:"rtspUrl"`
	Token         string `json:"token"`
}

type anycubicDevice struct {
	info    *anycubicInfo
	modelID string
	client  *http.Client
	base    string
}

type anycubicSession struct {
	device     *anycubicDevice
	brokerHost string
	brokerPort string
	useTLS     bool
	username   string
	password   string
	deviceID   string
}

type anycubicTemps struct {
	CurrHotbed    *float64 `json:"curr_hotbed_temp"`
	CurrNozzle    *float64 `json:"curr_nozzle_temp"`
	CurrChamber   *float64 `json:"curr_chamber_temp"`
	TargetHotbed  *float64 `json:"target_hotbed_temp"`
	TargetNozzle  *float64 `json:"target_nozzle_temp"`
	TargetChamber *float64 `json:"target_chamber_temp"`
}

type anycubicProject struct {
	RemainTime    *float64        `json:"remain_time"`
	CurrLayer     *int            `json:"curr_layer"`
	TotalLayers   *int            `json:"total_layers"`
	SuppliesUsage *float64        `json:"supplies_usage"`
	PrintTime     *float64        `json:"print_time"`
	Progress      *float64        `json:"progress"`
	State         string          `json:"state"`
	PrintStatus   *int            `json:"print_status"`
	Filename      string          `json:"filename"`
	Pause         *int            `json:"pause"`
	TaskID        json.RawMessage `json:"task_id"`
}

type anycubicInfoReport struct {
	Model          string           `json:"model"`
	Version        string           `json:"version"`
	State          string           `json:"state"`
	Temp           *anycubicTemps   `json:"temp"`
	PrintSpeedMode *int             `json:"print_speed_mode"`
	FanSpeed       *float64         `json:"fan_speed_pct"`
	AuxFanSpeed    *float64         `json:"aux_fan_speed_pct"`
	BoxFanLevel    *float64         `json:"box_fan_level"`
	Project        *anycubicProject `json:"project"`
	LastProject    *anycubicProject `json:"last_project"`
}

type anycubicFanReport struct {
	FanSpeed    *float64 `json:"fan_speed_pct"`
	AuxFanSpeed *float64 `json:"aux_fan_speed_pct"`
	BoxFanLevel *float64 `json:"box_fan_level"`
}

type anycubicLight struct {
	Type       int `json:"type"`
	Status     int `json:"status"`
	Brightness int `json:"brightness"`
}

type anycubicPeripherie struct {
	Camera        int `json:"camera"`
	MultiColorBox int `json:"multiColorBox"`
	UDisk         int `json:"udisk"`
}

type anycubicACESlot struct {
	Index  int    `json:"index"`
	Type   string `json:"type"`
	Color  []int  `json:"color"`
	Status int    `json:"status"`
}

type anycubicACEBox struct {
	ID         int `json:"id"`
	LoadedSlot int `json:"loaded_slot"`
	FeedStatus *struct {
		SlotIndex int `json:"slot_index"`
	} `json:"feed_status"`
	Slots []anycubicACESlot `json:"slots"`
}

type anycubicEnvelope struct {
	Type   string          `json:"type"`
	Action string          `json:"action"`
	State  string          `json:"state"`
	Code   any             `json:"code"`
	Msg    string          `json:"msg"`
	MsgID  string          `json:"msgid"`
	Data   json.RawMessage `json:"data"`
}

type anycubicState struct {
	model         string
	firmware      string
	printerState  string
	nozzle        float64
	targetNozzle  float64
	hasNozzle     bool
	bed           float64
	targetBed     float64
	hasBed        bool
	chamber       float64
	targetChamber float64
	hasChamber    bool
	fans          map[string]float64
	light         *bool
	project       *anycubicProject
	lastProject   *anycubicProject
	hasInfo       bool
	errCode       int
	errMsg        string
}

type anycubicMQTT struct {
	conn net.Conn
	br   *bufio.Reader
	mu   sync.Mutex
	stop func() bool
	pid  uint16
}

type anycubicIncoming struct {
	topic string
	raw   []byte
	err   error
}

type anycubicFilament struct {
	index    int
	material string
	color    [3]int
	hasColor bool
}

func anycubicMD5(text string) string {
	sum := md5.Sum([]byte(text))
	return hex.EncodeToString(sum[:])
}

func anycubicRandomString(n int, alphabet string) string {
	out := make([]byte, n)
	raw := make([]byte, n)
	if _, err := rand.Read(raw); err != nil {
		now := time.Now().UnixNano()
		for i := range raw {
			raw[i] = byte(now >> (uint(i%8) * 8))
		}
	}
	for i := range out {
		out[i] = alphabet[int(raw[i])%len(alphabet)]
	}
	return string(out)
}

func anycubicUUID() string {
	var b [16]byte
	rand.Read(b[:])
	b[6] = b[6]&0x0f | 0x40
	b[8] = b[8]&0x3f | 0x80
	return fmt.Sprintf("%x-%x-%x-%x-%x", b[0:4], b[4:6], b[6:8], b[8:10], b[10:16])
}

func anycubicParseModelID(v any) (string, bool) {
	switch t := v.(type) {
	case string:
		t = strings.TrimSpace(t)
		if t == "" {
			return "", false
		}
		for _, r := range t {
			if r < '0' || r > '9' {
				return "", false
			}
		}
		return t, true
	case float64:
		if t <= 0 || t != math.Trunc(t) || t > 1e12 {
			return "", false
		}
		return strconv.FormatInt(int64(t), 10), true
	case json.Number:
		if n, err := t.Int64(); err == nil && n > 0 {
			return strconv.FormatInt(n, 10), true
		}
	}
	return "", false
}

func anycubicCode(v any) (int, bool) {
	switch t := v.(type) {
	case nil:
		return 0, true
	case float64:
		if t != math.Trunc(t) {
			return 0, false
		}
		return int(t), true
	case string:
		n, err := strconv.Atoi(strings.TrimSpace(t))
		return n, err == nil
	case json.Number:
		n, err := t.Int64()
		return int(n), err == nil
	}
	return 0, false
}

func anycubicModelName(id string) string {
	if name, ok := map[string]string{
		"20021": "Kobra 2 Pro",
		"20022": "Kobra 2 Plus",
		"20023": "Kobra 2 Max",
		"20024": "Kobra 3",
		"20025": "Kobra S1",
		"20026": "Kobra 3 Max",
		"20027": "Kobra 3 V2",
		"20028": "Kobra 4",
		"20029": "Kobra S1 Max",
		"20030": "Kobra X",
	}[id]; ok {
		return "Anycubic " + name
	}
	return "Anycubic printer (model " + id + ")"
}

func anycubicAddress(ctx context.Context, p *PrinterConfig, host, port string) (string, error) {
	if host == "" {
		host = p.Host
	}
	target, err := p.hosts.resolve(ctx, &url.URL{Scheme: "tcp", Host: net.JoinHostPort(host, port)})
	if err != nil {
		var refused *hostRefusal
		if errors.As(err, &refused) {
			audit(map[string]any{"event": "printer_host_refused", "printer": p.Printer, "reason": refused.reason})
		}
		return "", err
	}
	return target.String(), nil
}

func anycubicHTTPClient(ctx context.Context, p *PrinterConfig) (*http.Client, string, error) {
	target, err := anycubicAddress(ctx, p, p.Host, anycubicInfoPort)
	if err != nil {
		return nil, "", err
	}
	dial := func(ctx context.Context, network, _ string) (net.Conn, error) {
		conn, err := (&net.Dialer{Timeout: 5 * time.Second}).DialContext(ctx, "tcp", target)
		if err == nil {
			limitSendBuffer(conn)
		}
		return conn, err
	}
	client := &http.Client{
		Transport:     &http.Transport{Proxy: nil, DialContext: dial, ResponseHeaderTimeout: 5 * time.Minute, DisableKeepAlives: true},
		CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse },
	}
	return client, "http://" + net.JoinHostPort(p.Host, anycubicInfoPort), nil
}

func anycubicFetchInfo(ctx context.Context, p *PrinterConfig) (*anycubicDevice, error) {
	client, base, err := anycubicHTTPClient(ctx, p)
	if err != nil {
		return nil, err
	}
	rctx, cancel := context.WithTimeout(ctx, 10*time.Second)
	defer cancel()
	req, err := http.NewRequestWithContext(rctx, "GET", base+"/info", nil)
	if err != nil {
		return nil, err
	}
	req.Header.Set("User-Agent", "AnycubicSlicerNext/1.3.7.3")
	resp, err := client.Do(req)
	if err != nil {
		return nil, netError(err, "the printer")
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("The printer returned HTTP %d%s", resp.StatusCode, printerMessage(resp))
	}
	raw, err := io.ReadAll(io.LimitReader(resp.Body, 64<<10))
	if err != nil {
		return nil, netError(err, "the printer")
	}
	var info anycubicInfo
	if json.Unmarshal(raw, &info) != nil {
		return nil, errors.New("That address answered, but it isn't an Anycubic LAN printer.")
	}
	if strings.EqualFold(info.CtrlType, "cloud") {
		return nil, errors.New("LAN Mode is switched off on the printer. Turn it on under Settings > Network > LAN Mode.")
	}
	modelID, ok := anycubicParseModelID(info.ModelID)
	if !ok || len(info.Token) != 32 || info.CtrlInfoURL == "" {
		return nil, errors.New("That address answered, but this Anycubic printer doesn't support LAN Mode.")
	}
	if info.CtrlType != "" && !strings.EqualFold(info.CtrlType, "lan") {
		return nil, errors.New("That address answered, but this Anycubic printer isn't in LAN Mode.")
	}
	ctrl, err := url.Parse(info.CtrlInfoURL)
	if err != nil || (ctrl.Scheme != "http" && ctrl.Scheme != "https") || ctrl.Host == "" {
		return nil, errors.New("The printer returned an unexpected LAN control address.")
	}
	return &anycubicDevice{info: &info, modelID: modelID, client: client, base: base}, nil
}

func anycubicUnpad(data []byte) ([]byte, error) {
	if len(data) == 0 {
		return nil, errors.New("The printer returned empty broker credentials.")
	}
	pad := int(data[len(data)-1])
	if pad < 1 || pad > aes.BlockSize || pad > len(data) {
		return nil, errors.New("The printer returned invalid broker credentials.")
	}
	for _, b := range data[len(data)-pad:] {
		if int(b) != pad {
			return nil, errors.New("The printer returned invalid broker credentials.")
		}
	}
	return data[:len(data)-pad], nil
}

func anycubicHandshake(ctx context.Context, p *PrinterConfig) (*anycubicSession, error) {
	dev, err := anycubicFetchInfo(ctx, p)
	if err != nil {
		return nil, err
	}
	token := dev.info.Token
	ts := strconv.FormatInt(time.Now().UnixMilli(), 10)
	nonce := anycubicRandomString(6, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
	did := anycubicRandomString(32, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
	sign := anycubicMD5(anycubicMD5(token[:16]) + ts + nonce)
	ctrl, _ := url.Parse(dev.info.CtrlInfoURL)
	ctrlPath := ctrl.Path
	if ctrlPath == "" {
		ctrlPath = "/ctrl"
	}
	if !strings.HasPrefix(ctrlPath, "/") {
		ctrlPath = "/" + ctrlPath
	}
	query := ctrl.RawQuery
	sep := "?"
	if query != "" {
		sep = "&"
	}
	target := dev.base + ctrlPath + sep + "ts=" + ts + "&nonce=" + nonce + "&sign=" + sign + "&did=" + did
	rctx, cancel := context.WithTimeout(ctx, 10*time.Second)
	defer cancel()
	req, err := http.NewRequestWithContext(rctx, "POST", target, nil)
	if err != nil {
		return nil, err
	}
	req.Header.Set("User-Agent", "AnycubicSlicerNext/1.3.7.3")
	resp, err := dev.client.Do(req)
	if err != nil {
		return nil, netError(err, "the printer")
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("The printer returned HTTP %d%s", resp.StatusCode, printerMessage(resp))
	}
	raw, err := io.ReadAll(io.LimitReader(resp.Body, 64<<10))
	if err != nil {
		return nil, netError(err, "the printer")
	}
	var answer struct {
		Code    any    `json:"code"`
		Message string `json:"message"`
		Data    *struct {
			Info  string `json:"info"`
			Token string `json:"token"`
		} `json:"data"`
	}
	if json.Unmarshal(raw, &answer) != nil {
		return nil, errors.New("The printer returned an unexpected LAN response.")
	}
	code, ok := anycubicCode(answer.Code)
	if !ok || code != 200 || answer.Data == nil || answer.Data.Info == "" || answer.Data.Token == "" {
		message := strings.TrimSpace(answer.Message)
		if message == "" {
			message = "The printer rejected the LAN handshake."
		}
		return nil, errors.New(message)
	}
	ciphertext, err := base64.StdEncoding.DecodeString(answer.Data.Info)
	if err != nil {
		if ciphertext, err = base64.RawStdEncoding.DecodeString(answer.Data.Info); err != nil {
			return nil, errors.New("The printer returned invalid LAN credentials.")
		}
	}
	if len(ciphertext) == 0 || len(ciphertext)%aes.BlockSize != 0 {
		return nil, errors.New("The printer returned invalid LAN credentials.")
	}
	block, err := aes.NewCipher([]byte(token[16:32]))
	if err != nil {
		return nil, errors.New("The printer returned invalid LAN credentials.")
	}
	iv := make([]byte, aes.BlockSize)
	copy(iv, []byte(answer.Data.Token))
	plain := make([]byte, len(ciphertext))
	cipher.NewCBCDecrypter(block, iv).CryptBlocks(plain, ciphertext)
	plain, err = anycubicUnpad(plain)
	if err != nil {
		return nil, err
	}
	var creds struct {
		Broker   string `json:"broker"`
		Username string `json:"username"`
		Password string `json:"password"`
		DeviceID string `json:"deviceId"`
	}
	if json.Unmarshal(plain, &creds) != nil || creds.Broker == "" || creds.Username == "" || creds.Password == "" || creds.DeviceID == "" {
		return nil, errors.New("The printer returned incomplete LAN credentials.")
	}
	if strings.ContainsAny(creds.DeviceID, "/+#\x00") {
		return nil, errors.New("The printer returned invalid LAN credentials.")
	}
	broker, err := url.Parse(creds.Broker)
	if err != nil || (broker.Scheme != "mqtt" && broker.Scheme != "mqtts") || broker.Hostname() == "" {
		return nil, errors.New("The printer returned an invalid LAN broker address.")
	}
	port := broker.Port()
	if port == "" {
		port = anycubicBrokerPort
	}
	if n, err := strconv.ParseUint(port, 10, 16); err != nil || n == 0 {
		return nil, errors.New("The printer returned an invalid LAN broker address.")
	}
	return &anycubicSession{
		device:     dev,
		brokerHost: broker.Hostname(),
		brokerPort: port,
		useTLS:     broker.Scheme == "mqtts",
		username:   creds.Username,
		password:   creds.Password,
		deviceID:   creds.DeviceID,
	}, nil
}

func (s *anycubicSession) reportTopic() string {
	return fmt.Sprintf("%s/printer/public/%s/%s/#", anycubicTopicRoot, s.device.modelID, s.deviceID)
}

func anycubicMQTTString(text string) []byte {
	b := []byte(text)
	return append([]byte{byte(len(b) >> 8), byte(len(b))}, b...)
}

func anycubicMQTTLength(n int) []byte {
	var out []byte
	for {
		d := byte(n % 128)
		n /= 128
		if n > 0 {
			d |= 0x80
		}
		out = append(out, d)
		if n == 0 {
			return out
		}
	}
}

func (c *anycubicMQTT) writePacket(header byte, body []byte, timeout time.Duration) error {
	c.mu.Lock()
	defer c.mu.Unlock()
	c.conn.SetWriteDeadline(time.Now().Add(timeout))
	packet := append([]byte{header}, anycubicMQTTLength(len(body))...)
	packet = append(packet, body...)
	_, err := c.conn.Write(packet)
	return err
}

func (c *anycubicMQTT) readPacket(deadline time.Time) (byte, []byte, error) {
	if deadline.IsZero() {
		c.conn.SetReadDeadline(time.Time{})
	} else {
		c.conn.SetReadDeadline(deadline)
	}
	header, err := c.br.ReadByte()
	if err != nil {
		return 0, nil, err
	}
	mult, length := 1, 0
	for i := 0; ; i++ {
		if i >= 4 {
			return 0, nil, errors.New("The printer sent an invalid LAN packet.")
		}
		b, err := c.br.ReadByte()
		if err != nil {
			return 0, nil, err
		}
		length += int(b&0x7f) * mult
		if b&0x80 == 0 {
			break
		}
		mult *= 128
	}
	if length < 0 || length > 4<<20 {
		return 0, nil, errors.New("The printer sent an oversized LAN packet.")
	}
	body := make([]byte, length)
	if length > 0 {
		if _, err := io.ReadFull(c.br, body); err != nil {
			return 0, nil, err
		}
	}
	return header, body, nil
}

func (c *anycubicMQTT) readPublish(deadline time.Time) (string, []byte, error) {
	for {
		header, body, err := c.readPacket(deadline)
		if err != nil {
			return "", nil, err
		}
		if header&0xf0 != 0x30 {
			continue
		}
		if len(body) < 2 {
			continue
		}
		n := int(binary.BigEndian.Uint16(body[:2]))
		if len(body) < 2+n {
			continue
		}
		topic := string(body[2 : 2+n])
		off := 2 + n
		qos := (header >> 1) & 3
		if qos > 0 {
			if len(body) < off+2 {
				continue
			}
			pid := binary.BigEndian.Uint16(body[off : off+2])
			off += 2
			if qos == 1 {
				c.writePacket(0x40, []byte{byte(pid >> 8), byte(pid)}, 2*time.Second)
			}
		}
		return topic, body[off:], nil
	}
}

func (c *anycubicMQTT) connect(sess *anycubicSession) error {
	clientID := "pancake-" + anycubicRandomString(12, "abcdefghijklmnopqrstuvwxyz0123456789")
	body := anycubicMQTTString("MQTT")
	body = append(body, 4, 0xc2, 0, 60)
	body = append(body, anycubicMQTTString(clientID)...)
	body = append(body, anycubicMQTTString(sess.username)...)
	body = append(body, anycubicMQTTString(sess.password)...)
	if err := c.writePacket(0x10, body, 10*time.Second); err != nil {
		return netError(err, "the printer")
	}
	header, resp, err := c.readPacket(time.Now().Add(15 * time.Second))
	if err != nil {
		return netError(err, "the printer")
	}
	if header != 0x20 || len(resp) < 2 {
		return errors.New("The printer's LAN service didn't accept the connection.")
	}
	if resp[1] != 0 {
		return fmt.Errorf("The printer's LAN service refused the connection (code %d).", resp[1])
	}
	return nil
}

func (c *anycubicMQTT) subscribe(topic string) error {
	c.pid++
	id := c.pid
	body := []byte{byte(id >> 8), byte(id)}
	body = append(body, anycubicMQTTString(topic)...)
	body = append(body, 0)
	if err := c.writePacket(0x82, body, 10*time.Second); err != nil {
		return netError(err, "the printer")
	}
	deadline := time.Now().Add(10 * time.Second)
	for {
		header, resp, err := c.readPacket(deadline)
		if err != nil {
			return netError(err, "the printer")
		}
		if header == 0x90 && len(resp) >= 3 && binary.BigEndian.Uint16(resp[:2]) == id {
			if resp[2] == 0x80 {
				return errors.New("The printer's LAN service refused the status subscription.")
			}
			return nil
		}
	}
}

func (c *anycubicMQTT) publish(topic string, payload []byte) error {
	body := append(anycubicMQTTString(topic), payload...)
	if err := c.writePacket(0x30, body, 10*time.Second); err != nil {
		return netError(err, "the printer")
	}
	return nil
}

func (c *anycubicMQTT) ping() error {
	if err := c.writePacket(0xc0, nil, 5*time.Second); err != nil {
		return netError(err, "the printer")
	}
	return nil
}

func (c *anycubicMQTT) close() {
	c.writePacket(0xe0, nil, time.Second)
	if c.stop != nil {
		c.stop()
	}
	c.conn.Close()
}

func anycubicDialMQTT(ctx context.Context, p *PrinterConfig, sess *anycubicSession) (*anycubicMQTT, error) {
	target, err := anycubicAddress(ctx, p, sess.brokerHost, sess.brokerPort)
	if err != nil {
		return nil, err
	}
	dctx, cancel := context.WithTimeout(ctx, 15*time.Second)
	defer cancel()
	raw, err := (&net.Dialer{Timeout: 5 * time.Second}).DialContext(dctx, "tcp", target)
	if err != nil {
		return nil, netError(err, "the printer")
	}
	conn := net.Conn(raw)
	if sess.useTLS {
		tlsConn := tls.Client(raw, &tls.Config{InsecureSkipVerify: true, MinVersion: tls.VersionTLS12})
		if err := tlsConn.HandshakeContext(dctx); err != nil {
			raw.Close()
			return nil, netError(err, "the printer")
		}
		conn = tlsConn
	}
	c := &anycubicMQTT{conn: conn, br: bufio.NewReader(conn)}
	c.stop = context.AfterFunc(ctx, func() { conn.Close() })
	if err := c.connect(sess); err != nil {
		c.close()
		return nil, err
	}
	return c, nil
}

func anycubicPublishEnvelope(c *anycubicMQTT, sess *anycubicSession, kind, action string, data any) (string, error) {
	msgid := anycubicUUID()
	payload := map[string]any{"type": kind, "action": action, "timestamp": time.Now().UnixMilli(), "msgid": msgid, "data": data}
	raw, err := json.Marshal(payload)
	if err != nil {
		return "", err
	}
	topic := fmt.Sprintf("%s/web/printer/%s/%s/%s", anycubicTopicRoot, sess.device.modelID, sess.deviceID, kind)
	if err := c.publish(topic, raw); err != nil {
		return "", err
	}
	return msgid, nil
}

func anycubicEnvelopeFailure(env *anycubicEnvelope) error {
	code, ok := anycubicCode(env.Code)
	if env.State == "failed" || (ok && code != 0 && code != 200) {
		message := strings.TrimSpace(env.Msg)
		if message == "" {
			message = fmt.Sprintf("The printer returned error %d.", code)
		}
		return errors.New(message)
	}
	return nil
}

func anycubicWaitEnvelope(c *anycubicMQTT, timeout time.Duration, match func(*anycubicEnvelope) bool) (*anycubicEnvelope, error) {
	deadline := time.Now().Add(timeout)
	for {
		if !time.Now().Before(deadline) {
			return nil, &connError{"timeout", "The printer didn't answer in time."}
		}
		_, raw, err := c.readPublish(deadline)
		if err != nil {
			var ne net.Error
			if errors.As(err, &ne) && ne.Timeout() {
				return nil, &connError{"timeout", "The printer didn't answer in time."}
			}
			return nil, netError(err, "the printer")
		}
		var env anycubicEnvelope
		if json.Unmarshal(raw, &env) != nil || env.Type == "" {
			continue
		}
		if match(&env) {
			return &env, nil
		}
	}
}

func anycubicRequest(c *anycubicMQTT, sess *anycubicSession, kind, action string, data any, timeout time.Duration) (*anycubicEnvelope, error) {
	if _, err := anycubicPublishEnvelope(c, sess, kind, action, data); err != nil {
		return nil, err
	}
	env, err := anycubicWaitEnvelope(c, timeout, func(env *anycubicEnvelope) bool { return env.Type == kind })
	if err != nil {
		return nil, err
	}
	if err := anycubicEnvelopeFailure(env); err != nil {
		return nil, err
	}
	return env, nil
}

func anycubicWaitCommand(c *anycubicMQTT, kind, action, msgid string, timeout time.Duration) error {
	env, err := anycubicWaitEnvelope(c, timeout, func(env *anycubicEnvelope) bool {
		if env.Type != kind {
			return false
		}
		if env.State == "failed" {
			return true
		}
		if env.MsgID != "" && msgid != "" {
			return env.MsgID == msgid
		}
		return env.Action == action || env.Action == "report"
	})
	if err != nil {
		return err
	}
	return anycubicEnvelopeFailure(env)
}

func anycubicQueryInfo(c *anycubicMQTT, sess *anycubicSession, timeout time.Duration) (*anycubicInfoReport, error) {
	env, err := anycubicRequest(c, sess, "info", "query", map[string]any{}, timeout)
	if err != nil {
		return nil, err
	}
	var report anycubicInfoReport
	if err := json.Unmarshal(env.Data, &report); err != nil {
		return nil, errors.New("The printer returned an unexpected status response.")
	}
	return &report, nil
}

func anycubicQueryPeripherie(c *anycubicMQTT, sess *anycubicSession, timeout time.Duration) (*anycubicPeripherie, error) {
	env, err := anycubicRequest(c, sess, "peripherie", "query", map[string]any{}, timeout)
	if err != nil {
		return nil, err
	}
	var per anycubicPeripherie
	if err := json.Unmarshal(env.Data, &per); err != nil {
		return nil, errors.New("The printer returned an unexpected peripheral response.")
	}
	return &per, nil
}

func anycubicQueryACE(c *anycubicMQTT, sess *anycubicSession, timeout time.Duration) ([]anycubicACEBox, error) {
	env, err := anycubicRequest(c, sess, "multiColorBox", "getInfo", map[string]any{}, timeout)
	if err != nil {
		return nil, err
	}
	var data struct {
		Boxes []anycubicACEBox `json:"multi_color_box"`
	}
	if err := json.Unmarshal(env.Data, &data); err != nil {
		return nil, errors.New("The printer returned an unexpected ACE response.")
	}
	return data.Boxes, nil
}

func (s *anycubicState) applyTemps(t *anycubicTemps) {
	if t == nil {
		return
	}
	if t.CurrNozzle != nil {
		s.nozzle = *t.CurrNozzle
		s.hasNozzle = true
	}
	if t.TargetNozzle != nil {
		s.targetNozzle = *t.TargetNozzle
		s.hasNozzle = true
	}
	if t.CurrHotbed != nil {
		s.bed = *t.CurrHotbed
		s.hasBed = true
	}
	if t.TargetHotbed != nil {
		s.targetBed = *t.TargetHotbed
		s.hasBed = true
	}
	if t.CurrChamber != nil {
		s.chamber = *t.CurrChamber
		if *t.CurrChamber != 0 {
			s.hasChamber = true
		}
	}
	if t.TargetChamber != nil {
		s.targetChamber = *t.TargetChamber
		if *t.TargetChamber != 0 {
			s.hasChamber = true
		}
	}
}

func (s *anycubicState) setFan(name string, v *float64) {
	if v == nil {
		return
	}
	if s.fans == nil {
		s.fans = map[string]float64{}
	}
	s.fans[name] = *v
}

func (s *anycubicState) applyInfo(r *anycubicInfoReport) {
	s.hasInfo = true
	if r.Model != "" {
		s.model = r.Model
	}
	if r.Version != "" {
		s.firmware = r.Version
	}
	s.printerState = r.State
	if r.Temp != nil {
		s.applyTemps(r.Temp)
	}
	s.setFan("part", r.FanSpeed)
	s.setFan("auxiliary", r.AuxFanSpeed)
	s.setFan("chamber", r.BoxFanLevel)
	if r.Project == nil {
		s.project = nil
	} else {
		p := *r.Project
		s.project = &p
	}
	if r.LastProject != nil {
		p := *r.LastProject
		s.lastProject = &p
	}
}

func (s *anycubicState) applyFan(r *anycubicFanReport) {
	s.setFan("part", r.FanSpeed)
	s.setFan("auxiliary", r.AuxFanSpeed)
	s.setFan("chamber", r.BoxFanLevel)
}

func (s *anycubicState) applyLight(lights []anycubicLight) {
	for _, l := range lights {
		if l.Type == 2 {
			on := l.Status == 1
			s.light = &on
			return
		}
	}
}

func (s *anycubicState) applyProgress(data json.RawMessage) bool {
	var probe map[string]json.RawMessage
	if json.Unmarshal(data, &probe) != nil {
		return false
	}
	if _, ok := probe["progress"]; !ok {
		return false
	}
	if s.project == nil {
		return false
	}
	var p anycubicProject
	if json.Unmarshal(data, &p) != nil {
		return false
	}
	if p.Progress != nil {
		s.project.Progress = p.Progress
	}
	if p.CurrLayer != nil {
		s.project.CurrLayer = p.CurrLayer
	}
	if p.TotalLayers != nil {
		s.project.TotalLayers = p.TotalLayers
	}
	if p.PrintTime != nil {
		s.project.PrintTime = p.PrintTime
	}
	if p.RemainTime != nil {
		s.project.RemainTime = p.RemainTime
	}
	if p.SuppliesUsage != nil {
		s.project.SuppliesUsage = p.SuppliesUsage
	}
	if p.Filename != "" {
		s.project.Filename = p.Filename
	}
	return true
}

func anycubicRound(v float64) float64 {
	return math.Round(v*10) / 10
}

func (s *anycubicState) status() PrinterStatus {
	st := PrinterStatus{Online: true, State: "idle"}
	if s.hasNozzle {
		st.Nozzle = &Temp{Actual: anycubicRound(s.nozzle), Target: anycubicRound(s.targetNozzle)}
	}
	if s.hasBed {
		st.Bed = &Temp{Actual: anycubicRound(s.bed), Target: anycubicRound(s.targetBed)}
	}
	if s.hasChamber && (s.chamber != 0 || s.targetChamber != 0) {
		st.Chamber = &Temp{Actual: anycubicRound(s.chamber), Target: anycubicRound(s.targetChamber)}
	}
	if s.light != nil {
		st.Light = ptr(*s.light)
	}
	if len(s.fans) > 0 {
		st.Fans = map[string]float64{}
		for k, v := range s.fans {
			st.Fans[k] = v
		}
	}
	if s.errCode != 0 {
		st.Messages = []PrinterMessage{{Code: strconv.Itoa(s.errCode), Message: s.errMsg}}
	}
	project := s.project
	if project == nil && !strings.EqualFold(s.printerState, "busy") {
		project = s.lastProject
	}
	if p := project; p != nil {
		state := strings.ToLower(strings.TrimSpace(p.State))
		status := 0
		if p.PrintStatus != nil {
			status = *p.PrintStatus
		}
		switch {
		case p.Pause != nil && *p.Pause == 1 || state == "paused":
			st.State = "paused"
		case strings.Contains(state, "stop") || strings.Contains(state, "cancel") || status == 3:
			st.State = "idle"
			st.Detail = "cancelled"
		case status == 2 || state == "finished" || state == "complete" || state == "completed":
			st.State = "finished"
		case state == "failed" || state == "error" || strings.Contains(state, "fail"):
			st.State = "failed"
		case status == 1 || state == "printing" || state == "resume" || state == "resuming":
			st.State = "printing"
		case status == 4 || status == 5 || status == 6 || status == 7 || status == 9 ||
			strings.Contains(state, "level") || strings.Contains(state, "preheat") || strings.Contains(state, "download") ||
			strings.Contains(state, "check") || strings.Contains(state, "slic") || strings.Contains(state, "hom"):
			st.State = "busy"
		case strings.EqualFold(s.printerState, "busy"):
			st.State = "busy"
		default:
			st.State = "printing"
		}
		if p.Filename != "" {
			st.File = path.Base(strings.ReplaceAll(p.Filename, "\\", "/"))
		}
		if st.State == "printing" || st.State == "paused" || st.State == "busy" {
			if p.Progress != nil {
				st.Progress = ptr(min(1, max(0, *p.Progress/100)))
			}
			if p.PrintTime != nil && *p.PrintTime > 0 {
				st.Elapsed = ptr(int(math.Round(*p.PrintTime * 60)))
			}
			if p.RemainTime != nil && *p.RemainTime > 0 {
				st.Remaining = ptr(int(math.Round(*p.RemainTime * 60)))
			}
			if p.CurrLayer != nil && p.TotalLayers != nil && *p.TotalLayers > 0 {
				st.Layer, st.Layers = ptr(*p.CurrLayer), ptr(*p.TotalLayers)
			}
		}
	} else if strings.EqualFold(s.printerState, "busy") {
		st.State = "busy"
	}
	return st
}

func anycubicApplyReport(c *anycubicMQTT, sess *anycubicSession, state *anycubicState, topic string, raw []byte) bool {
	var env anycubicEnvelope
	if json.Unmarshal(raw, &env) != nil {
		return false
	}
	kind := env.Type
	if kind == "" {
		parts := strings.Split(strings.Trim(topic, "/"), "/")
		if len(parts) >= 2 && parts[len(parts)-1] == "report" {
			kind = parts[len(parts)-2]
		}
	}
	if kind == "" {
		return false
	}
	code, ok := anycubicCode(env.Code)
	if ok && code != 0 && code != 200 {
		state.errCode = code
		state.errMsg = env.Msg
		return true
	}
	if env.State == "failed" {
		state.errCode = code
		state.errMsg = env.Msg
		return true
	}
	state.errCode = 0
	state.errMsg = ""
	switch kind {
	case "info":
		var report anycubicInfoReport
		if json.Unmarshal(env.Data, &report) != nil {
			return false
		}
		state.applyInfo(&report)
		return true
	case "tempature":
		var temps anycubicTemps
		if json.Unmarshal(env.Data, &temps) != nil {
			return false
		}
		state.applyTemps(&temps)
		return true
	case "fan":
		var fan anycubicFanReport
		if json.Unmarshal(env.Data, &fan) != nil {
			return false
		}
		state.applyFan(&fan)
		return true
	case "light":
		var data struct {
			Lights     []anycubicLight `json:"lights"`
			Type       *int            `json:"type"`
			Status     *int            `json:"status"`
			Brightness *int            `json:"brightness"`
		}
		if json.Unmarshal(env.Data, &data) != nil {
			return false
		}
		if len(data.Lights) > 0 {
			state.applyLight(data.Lights)
			return true
		}
		if data.Type != nil && data.Status != nil {
			state.applyLight([]anycubicLight{{Type: *data.Type, Status: *data.Status, Brightness: derefInt(data.Brightness)}})
			return true
		}
		return false
	case "print":
		return state.applyProgress(env.Data)
	default:
		return false
	}
}

func derefInt(v *int) int {
	if v == nil {
		return 0
	}
	return *v
}

func anycubicTaskID(raw json.RawMessage) string {
	if len(raw) == 0 || string(raw) == "null" {
		return ""
	}
	var v any
	if json.Unmarshal(raw, &v) != nil {
		return ""
	}
	switch t := v.(type) {
	case string:
		return strings.TrimSpace(t)
	case float64:
		if t == math.Trunc(t) {
			return strconv.FormatInt(int64(t), 10)
		}
	}
	return ""
}

func pollAnycubic(ctx context.Context, p *PrinterConfig, publish func(PrinterStatus), poke chan struct{}) error {
	sess, err := anycubicHandshake(ctx, p)
	if err != nil {
		return err
	}
	mqtt, err := anycubicDialMQTT(ctx, p, sess)
	if err != nil {
		return err
	}
	defer mqtt.close()
	if err := mqtt.subscribe(sess.reportTopic()); err != nil {
		return err
	}
	packets := make(chan anycubicIncoming, 64)
	go func() {
		for {
			topic, raw, err := mqtt.readPublish(time.Time{})
			if err != nil {
				select {
				case packets <- anycubicIncoming{err: err}:
				default:
				}
				return
			}
			select {
			case packets <- anycubicIncoming{topic: topic, raw: raw}:
			case <-ctx.Done():
				return
			}
		}
	}()
	sendQueries := func() error {
		for _, q := range []struct{ kind, action string }{{"info", "query"}, {"tempature", "query"}, {"fan", "query"}, {"light", "query"}} {
			if _, err := anycubicPublishEnvelope(mqtt, sess, q.kind, q.action, map[string]any{}); err != nil {
				return err
			}
		}
		return nil
	}
	querySentAt := time.Now()
	if err := sendQueries(); err != nil {
		return err
	}
	var state anycubicState
	lastHeard := time.Now()
	nextQuery := time.Now().Add(10 * time.Second)
	nextPing := time.Now().Add(anycubicPingInterval)
	ticker := time.NewTicker(500 * time.Millisecond)
	defer ticker.Stop()
	for {
		select {
		case <-ctx.Done():
			return ctx.Err()
		case <-poke:
			if err := sendQueries(); err != nil {
				return err
			}
			querySentAt = time.Now()
			nextQuery = time.Now().Add(10 * time.Second)
		case now := <-ticker.C:
			if now.After(nextQuery) {
				if err := sendQueries(); err != nil {
					return err
				}
				querySentAt = now
				nextQuery = now.Add(10 * time.Second)
			}
			if now.After(nextPing) {
				if err := mqtt.ping(); err != nil {
					return err
				}
				nextPing = now.Add(anycubicPingInterval)
			}
			if now.Sub(lastHeard) > 45*time.Second && now.Sub(querySentAt) > 15*time.Second {
				return errors.New("The printer stopped answering on the LAN.")
			}
		case pkt := <-packets:
			if pkt.err != nil {
				if ctx.Err() != nil {
					return ctx.Err()
				}
				return netError(pkt.err, "the printer")
			}
			lastHeard = time.Now()
			if anycubicApplyReport(mqtt, sess, &state, pkt.topic, pkt.raw) && state.hasInfo {
				publish(state.status())
			}
		}
	}
}

func testAnycubic(ctx context.Context, p *PrinterConfig) PrinterTest {
	sess, err := anycubicHandshake(ctx, p)
	if err != nil {
		var ce *connError
		if errors.As(err, &ce) {
			return PrinterTest{Stage: ce.stage, Message: ce.msg}
		}
		return hostFailure(err)
	}
	mqtt, err := anycubicDialMQTT(ctx, p, sess)
	if err != nil {
		var ce *connError
		if errors.As(err, &ce) {
			return PrinterTest{Stage: ce.stage, Message: ce.msg}
		}
		return hostFailure(err)
	}
	defer mqtt.close()
	if err := mqtt.subscribe(sess.reportTopic()); err != nil {
		return hostFailure(err)
	}
	info, err := anycubicQueryInfo(mqtt, sess, 6*time.Second)
	if err != nil {
		return hostFailure(err)
	}
	model := sess.device.info.ModelName
	if info.Model != "" {
		model = info.Model
	}
	if model == "" {
		model = anycubicModelName(sess.device.modelID)
	}
	if !strings.HasPrefix(strings.ToLower(model), "anycubic") {
		model = "Anycubic " + model
	}
	return PrinterTest{OK: true, Stage: "ok", Message: "Connected to " + model + ".", Model: model}
}

func anycubicSafeFilename(name string) string {
	name = path.Base(strings.ReplaceAll(name, "\\", "/"))
	var b strings.Builder
	for _, r := range name {
		if r >= 'a' && r <= 'z' || r >= 'A' && r <= 'Z' || r >= '0' && r <= '9' || r == '.' || r == '_' || r == '-' {
			b.WriteRune(r)
		} else {
			b.WriteByte('_')
		}
	}
	out := strings.Trim(b.String(), "._")
	if out == "" {
		out = "print"
	}
	lower := strings.ToLower(out)
	if !strings.HasSuffix(lower, ".gcode") && !strings.HasSuffix(lower, ".gcode.3mf") && !strings.HasSuffix(lower, ".3mf") {
		out += ".gcode"
	}
	if len(out) > 96 {
		ext := path.Ext(out)
		if len(ext) > 0 && len(ext) < 16 {
			out = out[:96-len(ext)] + ext
		} else {
			out = out[:96]
		}
	}
	return out
}

func anycubicStoredName(name string) (string, bool) {
	name = strings.TrimSpace(name)
	if name == "" || len(name) > 200 || strings.HasPrefix(name, ".") || name != path.Base(name) || strings.ContainsAny(name, "/\\\x00\r\n\t") {
		return "", false
	}
	for _, r := range name {
		if r < 0x20 || r == 0x7f {
			return "", false
		}
	}
	if !strings.HasSuffix(strings.ToLower(name), ".gcode") {
		return "", false
	}
	return name, true
}

func anycubicUploadFailure(code int, message string) error {
	reason := map[int]string{
		19001: "the printer refused the upload",
		19002: "the printer refused the upload",
		19003: "the printer refused the upload",
		19004: "the printer refused the upload",
		19005: "the printer didn't understand the upload",
		19006: "the printer didn't understand the upload",
		19007: "the printer refused that file name or type",
		19008: "the file couldn't be saved on the printer",
		19009: "the file couldn't be saved on the printer",
		19010: "there isn't enough free space on the printer",
		19011: "the printer refused the 3MF file",
	}[code]
	if reason == "" {
		reason = fmt.Sprintf("the printer returned error %d", code)
	}
	if message = strings.TrimSpace(message); message != "" {
		reason += ": " + message
	}
	return errors.New("Upload failed: " + reason + ".")
}

func anycubicUpload(ctx context.Context, dev *anycubicDevice, safeName string, u *upload) (string, error) {
	uploadURL, err := url.Parse(dev.info.FileUploadURL)
	if err != nil || uploadURL.Path == "" || uploadURL.Path == "/" {
		return "", errors.New("The printer didn't provide an upload address.")
	}
	target := dev.base + uploadURL.EscapedPath()
	if uploadURL.RawQuery != "" {
		target += "?" + uploadURL.RawQuery
	}
	req, err := multipartUpload(ctx, target, "gcode", safeName, u.size, progressReader{u.file, u.progress}, [][2]string{{"filename", safeName}})
	if err != nil {
		return "", err
	}
	req.Header.Set("User-Agent", "AnycubicSlicerNext/1.3.7.3")
	req.Header.Set("X-BBL-Client-Name", "AnycubicSlicerNext")
	req.Header.Set("X-BBL-Client-Type", "slicer")
	req.Header.Set("X-BBL-Client-Version", "01.03.07.03")
	req.Header.Set("X-BBL-Device-ID", strings.ToUpper(anycubicRandomString(32, "0123456789ABCDEF")))
	req.Header.Set("X-BBL-Language", "en-US")
	req.Header.Set("X-BBL-OS-Type", "linux")
	req.Header.Set("X-BBL-OS-Version", "7.1.9")
	req.Header.Set("X-File-Length", strconv.FormatInt(u.size, 10))
	resp, err := dev.client.Do(req)
	if err != nil {
		if ctx.Err() != nil {
			return "", ctx.Err()
		}
		return "", netError(err, "the printer")
	}
	defer resp.Body.Close()
	raw, err := io.ReadAll(io.LimitReader(resp.Body, 64<<10))
	if err != nil {
		return "", netError(err, "the printer")
	}
	if resp.StatusCode < 200 || resp.StatusCode > 299 {
		return "", fmt.Errorf("The printer refused the upload (HTTP %d).", resp.StatusCode)
	}
	var answer struct {
		Code    any    `json:"code"`
		Msg     string `json:"msg"`
		Message string `json:"message"`
		Data    struct {
			Gcode string `json:"gcode"`
		} `json:"data"`
	}
	if json.Unmarshal(raw, &answer) != nil {
		return "", errors.New("The printer returned an unexpected upload response.")
	}
	if code, ok := anycubicCode(answer.Code); ok && code != 0 && code != 200 {
		message := answer.Msg
		if message == "" {
			message = answer.Message
		}
		return "", anycubicUploadFailure(code, message)
	}
	stored, ok := anycubicStoredName(answer.Data.Gcode)
	if !ok {
		return "", errors.New("The printer didn't confirm the uploaded file.")
	}
	u.progress.Store(u.size)
	return stored, nil
}

func anycubicReadFilaments(f *os.File, size int64) []anycubicFilament {
	tailSize := int64(256 << 10)
	start := size - tailSize
	if start < 0 {
		start = 0
	}
	n := int(size - start)
	if n <= 0 {
		return []anycubicFilament{{index: 0}}
	}
	buf := make([]byte, n)
	if read, err := f.ReadAt(buf, start); err == nil || err == io.EOF {
		buf = buf[:read]
	}
	var types, colors, used []string
	for _, line := range strings.Split(string(buf), "\n") {
		line = strings.TrimSpace(line)
		if !strings.HasPrefix(line, ";") {
			continue
		}
		body := strings.TrimSpace(strings.TrimPrefix(line, ";"))
		key, val, ok := strings.Cut(body, "=")
		if !ok {
			continue
		}
		key, val = strings.TrimSpace(key), strings.TrimSpace(val)
		switch key {
		case "filament_type":
			types = strings.Split(val, ";")
		case "filament_colour":
			colors = strings.Split(val, ";")
		case "filament used [mm]":
			used = strings.FieldsFunc(val, func(r rune) bool { return r == ',' || r == ';' })
		}
	}
	count := len(types)
	if len(colors) > count {
		count = len(colors)
	}
	if len(used) > count {
		count = len(used)
	}
	if count == 0 {
		count = 1
	}
	var usedIdx []int
	for i, s := range used {
		v, err := strconv.ParseFloat(strings.TrimSpace(s), 64)
		if err == nil && v > 0 {
			usedIdx = append(usedIdx, i)
		}
	}
	if len(usedIdx) == 0 {
		for i := 0; i < count; i++ {
			usedIdx = append(usedIdx, i)
		}
	}
	out := make([]anycubicFilament, 0, len(usedIdx))
	for _, i := range usedIdx {
		item := anycubicFilament{index: i, color: [3]int{255, 255, 255}}
		if i < len(types) {
			item.material = strings.TrimSpace(types[i])
		}
		if i < len(colors) {
			c := strings.TrimPrefix(strings.TrimSpace(colors[i]), "#")
			if len(c) >= 6 {
				r, e1 := strconv.ParseUint(c[0:2], 16, 8)
				g, e2 := strconv.ParseUint(c[2:4], 16, 8)
				b, e3 := strconv.ParseUint(c[4:6], 16, 8)
				if e1 == nil && e2 == nil && e3 == nil {
					item.color = [3]int{int(r), int(g), int(b)}
					item.hasColor = true
				}
			}
		}
		out = append(out, item)
	}
	return out
}

func anycubicFamily(material string) string {
	m := strings.ToUpper(strings.TrimSpace(material))
	if m == "" {
		return ""
	}
	for _, prefix := range []string{"PETG", "PLA", "ABS", "ASA", "TPU", "PC", "PA", "PVA", "HIPS", "PEBA", "PET"} {
		if strings.HasPrefix(m, prefix) {
			return prefix
		}
	}
	if i := strings.IndexAny(m, " -_"); i > 0 {
		return m[:i]
	}
	return m
}

func anycubicAMS(mqtt *anycubicMQTT, sess *anycubicSession, filaments []anycubicFilament) (map[string]any, error) {
	per, err := anycubicQueryPeripherie(mqtt, sess, 3*time.Second)
	if err != nil {
		return nil, err
	}
	if per.MultiColorBox == 0 {
		if len(filaments) > 1 {
			return nil, errors.New("This print uses more than one filament, but the printer has no ACE unit attached.")
		}
		return map[string]any{"use_ams": false, "ams_box_mapping": []any{}}, nil
	}
	boxes, err := anycubicQueryACE(mqtt, sess, 3*time.Second)
	if err != nil {
		return nil, err
	}
	if len(boxes) == 0 {
		return nil, errors.New("Couldn't read the ACE unit's filament slots.")
	}
	box := boxes[0]
	for _, b := range boxes {
		if b.ID == 0 {
			box = b
			break
		}
	}
	if len(filaments) > len(box.Slots) {
		return nil, errors.New("This print needs more filaments than the ACE unit has slots.")
	}
	feedSlot := -1
	if box.FeedStatus != nil {
		feedSlot = box.FeedStatus.SlotIndex
	}
	mapping := []any{}
	usedSlots := map[int]bool{}
	for _, f := range filaments {
		wantFam := anycubicFamily(f.material)
		var best *anycubicACESlot
		bestScore := math.MaxFloat64
		matchedUsed := false
		for i := range box.Slots {
			slot := &box.Slots[i]
			if wantFam != "" && (slot.Type == "" || anycubicFamily(slot.Type) != wantFam) {
				continue
			}
			if usedSlots[slot.Index] {
				matchedUsed = true
				continue
			}
			score := float64(slot.Index) * 0.001
			if f.hasColor {
				c := [3]int{255, 255, 255}
				if len(slot.Color) >= 3 {
					c = [3]int{slot.Color[0], slot.Color[1], slot.Color[2]}
				}
				dr, dg, db := float64(f.color[0]-c[0]), float64(f.color[1]-c[1]), float64(f.color[2]-c[2])
				score += dr*dr + dg*dg + db*db
			} else if slot.Index == feedSlot || slot.Index == box.LoadedSlot {
				score -= 1
			}
			if best == nil || score < bestScore {
				best, bestScore = slot, score
			}
		}
		if best == nil {
			if matchedUsed {
				return nil, errors.New("Each filament in the print needs its own ACE unit slot.")
			}
			name := strings.TrimSpace(f.material)
			if name == "" {
				name = "matching filament"
			}
			return nil, fmt.Errorf("Load %s in the ACE unit before starting this print.", name)
		}
		usedSlots[best.Index] = true
		slotColor := [3]int{255, 255, 255}
		if len(best.Color) >= 3 {
			slotColor = [3]int{best.Color[0], best.Color[1], best.Color[2]}
		}
		paint := slotColor
		if f.hasColor {
			paint = f.color
		}
		material := best.Type
		if material == "" {
			material = f.material
		}
		if material == "" {
			material = "PLA"
		}
		mapping = append(mapping, map[string]any{
			"paint_index":   f.index,
			"ams_index":     best.Index,
			"paint_color":   []int{paint[0], paint[1], paint[2], 255},
			"ams_color":     []int{slotColor[0], slotColor[1], slotColor[2], 255},
			"material_type": material,
		})
	}
	return map[string]any{"use_ams": true, "ams_box_mapping": mapping}, nil
}

func sendAnycubic(ctx context.Context, u *upload) (string, error) {
	safeName := anycubicSafeFilename(u.filename)
	filaments := anycubicReadFilaments(u.file, u.size)
	var ams map[string]any
	var dev *anycubicDevice
	dryBox := -1
	if u.start {
		sess, err := anycubicHandshake(ctx, u.printer)
		if err != nil {
			return "", err
		}
		dev = sess.device
		mqtt, err := anycubicDialMQTT(ctx, u.printer, sess)
		if err != nil {
			return "", err
		}
		if err := mqtt.subscribe(sess.reportTopic()); err != nil {
			mqtt.close()
			return "", err
		}
		info, err := anycubicQueryInfo(mqtt, sess, 4*time.Second)
		if err == nil {
			st := (&anycubicState{printerState: info.State, project: info.Project}).status()
			if st.State == "printing" || st.State == "paused" || st.State == "busy" {
				err = &connError{"busy", "The printer is busy; wait for its current job to finish."}
			}
		}
		if err == nil {
			ams, err = anycubicAMS(mqtt, sess, filaments)
		}
		if err == nil && u.options.filamentDrying {
			dryBox, err = anycubicDryingBox(mqtt, sess)
		}
		mqtt.close()
		if err != nil {
			return "", err
		}
	} else {
		var err error
		dev, err = anycubicFetchInfo(ctx, u.printer)
		if err != nil {
			return "", err
		}
	}
	stored, err := anycubicUpload(ctx, dev, safeName, u)
	if err != nil {
		return "", err
	}
	if !u.start {
		return "Uploaded " + u.filename + " to " + u.printer.Name + ".", nil
	}
	u.starting()
	sess, err := anycubicHandshake(ctx, u.printer)
	if err != nil {
		return "", err
	}
	mqtt, err := anycubicDialMQTT(ctx, u.printer, sess)
	if err != nil {
		return "", err
	}
	defer mqtt.close()
	if err := mqtt.subscribe(sess.reportTopic()); err != nil {
		return "", err
	}
	taskSettings := map[string]any{
		"ai_detect":              boolInt(u.options.aiDetect),
		"camera_timelapse":       boolInt(u.options.timelapse),
		"auto_leveling":          boolInt(u.options.bedLeveling),
		"vibration_compensation": boolInt(u.options.vibrationCali),
		"flow_calibration":       boolInt(u.options.flowCali),
	}
	data := map[string]any{
		"taskid":        "-1",
		"filename":      stored,
		"filepath":      "/",
		"filetype":      1,
		"file_key":      "",
		"file_name":     "",
		"project_type":  1,
		"task_settings": taskSettings,
		"ams_settings":  ams,
	}
	msgid, err := anycubicPublishEnvelope(mqtt, sess, "print", "start", data)
	if err != nil {
		return "", err
	}
	if err := anycubicWaitCommand(mqtt, "print", "start", msgid, 10*time.Second); err != nil {
		var ce *connError
		if errors.As(err, &ce) && ce.stage == "timeout" {
			u.outcome = "unconfirmed"
			return u.placed() + ", though " + u.printer.Name + " hasn't said it started printing yet—check its screen before sending again.", nil
		}
		return "", err
	}
	message := u.placed() + " and started printing."
	if u.options.filamentDrying && dryBox >= 0 {
		if err := anycubicStartDrying(mqtt, sess, dryBox, u.options.dryingTemperature, u.options.dryingDuration); err != nil {
			message += " Filament drying couldn't start: " + strings.TrimSuffix(err.Error(), ".") + "."
		} else {
			message += " Filament drying started."
		}
	}
	return message, nil
}

func anycubicDryingBox(mqtt *anycubicMQTT, sess *anycubicSession) (int, error) {
	per, err := anycubicQueryPeripherie(mqtt, sess, 4*time.Second)
	if err != nil {
		return -1, err
	}
	if per.MultiColorBox == 0 {
		return -1, errors.New("This printer has no ACE unit to dry filament.")
	}
	boxes, err := anycubicQueryACE(mqtt, sess, 4*time.Second)
	if err != nil {
		return -1, err
	}
	if len(boxes) == 0 {
		return -1, errors.New("Couldn't find the ACE unit to dry filament.")
	}
	for _, box := range boxes {
		if box.ID == 0 {
			return box.ID, nil
		}
	}
	return boxes[0].ID, nil
}

func anycubicStartDrying(mqtt *anycubicMQTT, sess *anycubicSession, box, temperature, duration int) error {
	data := map[string]any{
		"multi_color_box": []any{map[string]any{
			"id": box,
			"drying_status": map[string]any{
				"status":      1,
				"target_temp": temperature,
				"duration":    duration,
				"remain_time": nil,
			},
		}},
	}
	msgid, err := anycubicPublishEnvelope(mqtt, sess, "multiColorBox", "setDry", data)
	if err != nil {
		return err
	}
	return anycubicWaitCommand(mqtt, "multiColorBox", "setDry", msgid, 5*time.Second)
}

func anycubicCommandConnection(ctx context.Context, p *PrinterConfig) (*anycubicSession, *anycubicMQTT, error) {
	sess, err := anycubicHandshake(ctx, p)
	if err != nil {
		return nil, nil, err
	}
	mqtt, err := anycubicDialMQTT(ctx, p, sess)
	if err != nil {
		return nil, nil, err
	}
	if err := mqtt.subscribe(sess.reportTopic()); err != nil {
		mqtt.close()
		return nil, nil, err
	}
	return sess, mqtt, nil
}

func controlAnycubic(ctx context.Context, p *PrinterConfig, action string) error {
	sess, mqtt, err := anycubicCommandConnection(ctx, p)
	if err != nil {
		return err
	}
	defer mqtt.close()
	info, err := anycubicQueryInfo(mqtt, sess, 4*time.Second)
	if err != nil {
		return err
	}
	if info.Project == nil {
		return errors.New("The printer isn't printing.")
	}
	taskID := anycubicTaskID(info.Project.TaskID)
	if taskID == "" {
		taskID = "-1"
	}
	msgid, err := anycubicPublishEnvelope(mqtt, sess, "print", action, map[string]any{"taskid": taskID})
	if err != nil {
		return err
	}
	return anycubicWaitCommand(mqtt, "print", action, msgid, 4*time.Second)
}

func controlAnycubicDevice(ctx context.Context, p *PrinterConfig, in bambuControlRequest) error {
	if in.Value == nil {
		return errors.New("Please provide a valid printer control and a whole-number value.")
	}
	v := *in.Value
	switch {
	case in.Control == "nozzle" && v >= 0 && v <= 320:
	case in.Control == "bed" && v >= 0 && v <= 120:
	case in.Control == "light" && (v == 0 || v == 1):
	case in.Control == "nozzle" || in.Control == "bed":
		return errors.New("That target temperature is outside your printer's supported range.")
	default:
		return errors.New("This printer connection supports nozzle temperature, bed temperature, and light controls.")
	}
	sess, mqtt, err := anycubicCommandConnection(ctx, p)
	if err != nil {
		return err
	}
	defer mqtt.close()
	if in.Control == "light" {
		brightness := 0
		if v == 1 {
			brightness = 100
		}
		msgid, err := anycubicPublishEnvelope(mqtt, sess, "light", "control", map[string]any{"type": 2, "status": v, "brightness": brightness})
		if err != nil {
			return err
		}
		return anycubicWaitCommand(mqtt, "light", "control", msgid, 4*time.Second)
	}
	info, err := anycubicQueryInfo(mqtt, sess, 4*time.Second)
	if err != nil {
		return err
	}
	if info.Temp == nil || info.Temp.TargetNozzle == nil || info.Temp.TargetHotbed == nil {
		return errors.New("Couldn't read the printer's current temperatures.")
	}
	nozzle, bed := *info.Temp.TargetNozzle, *info.Temp.TargetHotbed
	kind := 0
	if in.Control == "bed" {
		kind = 1
		bed = float64(v)
	} else {
		nozzle = float64(v)
	}
	data := map[string]any{"type": kind, "target_nozzle_temp": int(math.Round(nozzle)), "target_hotbed_temp": int(math.Round(bed))}
	msgid, err := anycubicPublishEnvelope(mqtt, sess, "tempature", "set", data)
	if err != nil {
		return err
	}
	return anycubicWaitCommand(mqtt, "tempature", "set", msgid, 4*time.Second)
}

func anycubicProbe(ctx context.Context, ip string) (string, string, bool) {
	client := &http.Client{Timeout: 1500 * time.Millisecond, Transport: &http.Transport{Proxy: nil}, CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse }}
	req, err := http.NewRequestWithContext(ctx, "GET", "http://"+net.JoinHostPort(ip, anycubicInfoPort)+"/info", nil)
	if err != nil {
		return "", "", false
	}
	resp, err := client.Do(req)
	if err != nil {
		return "", "", false
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return "", "", false
	}
	raw, _ := io.ReadAll(io.LimitReader(resp.Body, 64<<10))
	var info anycubicInfo
	if json.Unmarshal(raw, &info) != nil || !strings.EqualFold(info.CtrlType, "lan") || len(info.Token) != 32 {
		return "", "", false
	}
	modelID, ok := anycubicParseModelID(info.ModelID)
	if !ok {
		return "", "", false
	}
	model := info.ModelName
	if model == "" {
		model = anycubicModelName(modelID)
	}
	return info.Serial, model, true
}
