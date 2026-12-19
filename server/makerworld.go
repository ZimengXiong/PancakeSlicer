package main

import (
	"archive/zip"
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"mime"
	"net/http"
	"net/http/cookiejar"
	"net/url"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"time"
)

const (
	makerWorldAPIBase      = "https://api.bambulab.com"
	makerWorldAccountOrigin = "https://bambulab.com"
	makerWorldUserAgent    = "PancakeSlicer/0.5 (+https://github.com/ZimengXiong/PancakeSlicer)"
	makerWorldDownloadMax  = int64(200) << 20
)

type makerWorldSession struct {
	AccessToken  string    `json:"accessToken"`
	RefreshToken string    `json:"refreshToken,omitempty"`
	Account      string    `json:"account,omitempty"`
	Name         string    `json:"name,omitempty"`
	Handle       string    `json:"handle,omitempty"`
	Avatar       string    `json:"avatar,omitempty"`
	UID          int64     `json:"uid,omitempty"`
	SavedAt      time.Time `json:"savedAt,omitempty"`
}

type makerWorldStore struct {
	mu sync.Mutex
}

func (s *Server) makerWorldSessionPath() string {
	return filepath.Join(s.cfg.DataDir, "makerworld.json")
}

var makerWorldStoreMu sync.Mutex

func (s *Server) loadMakerWorldSession() (*makerWorldSession, error) {
	makerWorldStoreMu.Lock()
	defer makerWorldStoreMu.Unlock()
	return s.readMakerWorldSessionLocked()
}

func (s *Server) readMakerWorldSessionLocked() (*makerWorldSession, error) {
	b, err := os.ReadFile(s.makerWorldSessionPath())
	if errors.Is(err, os.ErrNotExist) {
		return nil, nil
	}
	if err != nil {
		return nil, err
	}
	var session makerWorldSession
	if err := json.Unmarshal(b, &session); err != nil {
		return nil, err
	}
	if strings.TrimSpace(session.AccessToken) == "" {
		return nil, nil
	}
	return &session, nil
}

func (s *Server) saveMakerWorldSession(session *makerWorldSession) error {
	makerWorldStoreMu.Lock()
	defer makerWorldStoreMu.Unlock()
	return s.writeMakerWorldSessionLocked(session)
}

func (s *Server) writeMakerWorldSessionLocked(session *makerWorldSession) error {
	if err := os.MkdirAll(s.cfg.DataDir, 0o755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(session, "", "  ")
	if err != nil {
		return err
	}
	path := s.makerWorldSessionPath()
	tmp := path + ".tmp"
	if err := os.WriteFile(tmp, b, 0o600); err != nil {
		return err
	}
	return os.Rename(tmp, path)
}

func (s *Server) clearMakerWorldSession() error {
	makerWorldStoreMu.Lock()
	defer makerWorldStoreMu.Unlock()
	err := os.Remove(s.makerWorldSessionPath())
	if errors.Is(err, os.ErrNotExist) {
		return nil
	}
	return err
}

func makerWorldHTTPClient() *http.Client {
	return &http.Client{Timeout: 45 * time.Second}
}

func makerWorldDownloadClient() *http.Client {
	return &http.Client{
		Timeout: 8 * time.Minute,
		CheckRedirect: func(*http.Request, []*http.Request) error {
			return http.ErrUseLastResponse
		},
	}
}

func makerWorldRequest(method, target string, body io.Reader, token string, contentType string) (*http.Request, error) {
	req, err := http.NewRequest(method, target, body)
	if err != nil {
		return nil, err
	}
	req.Header.Set("User-Agent", makerWorldUserAgent)
	req.Header.Set("Accept", "application/json, text/plain, */*")
	req.Header.Set("Accept-Language", "en-US,en;q=0.9")
	req.Header.Set("Referer", "https://makerworld.com/")
	if contentType != "" {
		req.Header.Set("Content-Type", contentType)
	}
	if token != "" {
		req.Header.Set("Authorization", "Bearer "+token)
	}
	return req, nil
}

func makerWorldJSONError(w http.ResponseWriter, status int, message string) {
	w.Header().Set("Content-Type", "application/json")
	w.Header().Set("Cache-Control", "no-store")
	w.WriteHeader(status)
	json.NewEncoder(w).Encode(map[string]string{"error": message})
}

func makerWorldUpstreamError(body []byte, fallback string) string {
	var payload struct {
		Error   string `json:"error"`
		Message string `json:"message"`
		Detail  string `json:"detail"`
	}
	if json.Unmarshal(body, &payload) == nil {
		for _, value := range []string{payload.Error, payload.Message, payload.Detail} {
			if strings.TrimSpace(value) != "" {
				return strings.TrimSpace(value)
			}
		}
	}
	return fallback
}

func makerWorldIsCaptcha(status int, body []byte) bool {
	if status == 418 {
		return true
	}
	var payload map[string]any
	if json.Unmarshal(body, &payload) == nil {
		if _, ok := payload["captchaId"]; ok {
			return true
		}
	}
	return false
}

func makerWorldAuthExpired(status int, body []byte) bool {
	if status == 401 {
		return true
	}
	var payload struct {
		Code int `json:"code"`
	}
	return json.Unmarshal(body, &payload) == nil && payload.Code == 4
}

func (s *Server) makerWorldProfile(client *http.Client, token string) (name, handle, avatar string, uid int64) {
	req, err := makerWorldRequest(http.MethodGet, makerWorldAPIBase+"/v1/design-user-service/my/preference", nil, token, "")
	if err != nil {
		return
	}
	resp, err := client.Do(req)
	if err != nil {
		return
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return
	}
	var payload struct {
		UID    json.Number `json:"uid"`
		Name   string      `json:"name"`
		Handle string      `json:"handle"`
		Avatar string      `json:"avatar"`
	}
	if json.NewDecoder(io.LimitReader(resp.Body, 2<<20)).Decode(&payload) != nil {
		return
	}
	if n, err := payload.UID.Int64(); err == nil {
		uid = n
	}
	return payload.Name, payload.Handle, payload.Avatar, uid
}

func (s *Server) makerWorldSessionStatus(session *makerWorldSession) map[string]any {
	if session == nil {
		return map[string]any{"authenticated": false}
	}
	return map[string]any{
		"authenticated": true,
		"account":       session.Account,
		"name":          session.Name,
		"handle":        session.Handle,
		"avatar":        session.Avatar,
		"uid":           session.UID,
	}
}

func (s *Server) makerWorldStatus(w http.ResponseWriter, r *http.Request) {
	session, err := s.loadMakerWorldSession()
	if err != nil {
		makerWorldJSONError(w, 500, "Couldn't read the saved MakerWorld session.")
		return
	}
	w.Header().Set("Cache-Control", "no-store")
	writeJSON(w, 200, s.makerWorldSessionStatus(session))
}

func (s *Server) saveMakerWorldTokenPayload(w http.ResponseWriter, client *http.Client, account string, payload map[string]any) bool {
	access, _ := payload["accessToken"].(string)
	if access == "" {
		if token, _ := payload["token"].(string); token != "" {
			access = token
		}
	}
	if access == "" {
		makerWorldJSONError(w, 400, "Bambu Lab didn't return a sign-in token.")
		return false
	}
	refresh, _ := payload["refreshToken"].(string)
	session := &makerWorldSession{AccessToken: access, RefreshToken: refresh, Account: account, SavedAt: time.Now().UTC()}
	name, handle, avatar, uid := s.makerWorldProfile(client, access)
	session.Name, session.Handle, session.Avatar, session.UID = name, handle, avatar, uid
	if session.Name == "" {
		session.Name = account
	}
	if err := s.saveMakerWorldSession(session); err != nil {
		makerWorldJSONError(w, 500, "Couldn't save the Bambu Lab sign-in.")
		return false
	}
	w.Header().Set("Cache-Control", "no-store")
	writeJSON(w, 200, map[string]any{"status": "ok", "authenticated": true, "account": session.Account, "name": session.Name, "handle": session.Handle, "avatar": session.Avatar, "uid": session.UID})
	return true
}

func (s *Server) makerWorldLogin(w http.ResponseWriter, r *http.Request) {
	var in struct {
		Account  string `json:"account"`
		Password string `json:"password"`
		Code     string `json:"code"`
		TFAKey   string `json:"tfaKey"`
	}
	if json.NewDecoder(http.MaxBytesReader(w, r.Body, 16<<10)).Decode(&in) != nil {
		makerWorldJSONError(w, 400, "Enter your Bambu Lab account details.")
		return
	}
	in.Account = strings.TrimSpace(in.Account)
	in.Code = strings.TrimSpace(in.Code)
	in.TFAKey = strings.TrimSpace(in.TFAKey)
	if in.Account == "" {
		makerWorldJSONError(w, 400, "Enter your Bambu Lab account email.")
		return
	}
	client := makerWorldHTTPClient()

	if in.TFAKey != "" && in.Code != "" {
		jar, _ := cookiejar.New(nil)
		jarClient := &http.Client{Timeout: 45 * time.Second, Jar: jar}
		csrfReq, _ := http.NewRequest(http.MethodGet, makerWorldAccountOrigin+"/api/csrf", nil)
		csrfReq.Header.Set("User-Agent", makerWorldUserAgent)
		csrfReq.Header.Set("Accept", "application/json")
		csrfResp, err := jarClient.Do(csrfReq)
		if err != nil {
			makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab to verify that code.")
			return
		}
		csrfResp.Body.Close()
		csrf := ""
		if u, _ := url.Parse(makerWorldAccountOrigin + "/api/csrf"); u != nil {
			for _, c := range jarClient.Jar.Cookies(u) {
				if c.Name == "bbl_csrf_token" {
					csrf = c.Value
				}
			}
		}
		body, _ := json.Marshal(map[string]string{"tfaKey": in.TFAKey, "tfaCode": in.Code})
		tfaReq, _ := http.NewRequest(http.MethodPost, makerWorldAccountOrigin+"/api/sign-in/tfa", bytes.NewReader(body))
		tfaReq.Header.Set("User-Agent", makerWorldUserAgent)
		tfaReq.Header.Set("Accept", "application/json")
		tfaReq.Header.Set("Content-Type", "application/json")
		if csrf != "" {
			tfaReq.Header.Set("x-bbl-csrf-token", csrf)
		}
		tfaResp, err := jarClient.Do(tfaReq)
		if err != nil {
			makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab to verify that code.")
			return
		}
		defer tfaResp.Body.Close()
		respBody, _ := io.ReadAll(io.LimitReader(tfaResp.Body, 1<<20))
		var payload map[string]any
		if json.Unmarshal(respBody, &payload) != nil {
			makerWorldJSONError(w, 502, "Bambu Lab sent an invalid verification response.")
			return
		}
		if tfaResp.StatusCode == 200 && (payload["accessToken"] != nil || payload["token"] != nil) {
			s.saveMakerWorldTokenPayload(w, client, in.Account, payload)
			return
		}
		makerWorldJSONError(w, 400, makerWorldUpstreamError(respBody, "That authentication code wasn't accepted."))
		return
	}

	payloadIn := map[string]string{"account": in.Account}
	if in.Code != "" {
		payloadIn["code"] = in.Code
	} else if in.Password != "" {
		payloadIn["password"] = in.Password
	} else {
		makerWorldJSONError(w, 400, "Enter your Bambu Lab password or verification code.")
		return
	}
	body, _ := json.Marshal(payloadIn)
	req, _ := makerWorldRequest(http.MethodPost, makerWorldAPIBase+"/v1/user-service/user/login", bytes.NewReader(body), "", "application/json")
	resp, err := client.Do(req)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab. Check the server's internet connection and try again.")
		return
	}
	defer resp.Body.Close()
	respBody, _ := io.ReadAll(io.LimitReader(resp.Body, 2<<20))
	var payload map[string]any
	if json.Unmarshal(respBody, &payload) != nil {
		makerWorldJSONError(w, 502, "Bambu Lab sent an unexpected sign-in response.")
		return
	}
	if makerWorldIsCaptcha(resp.StatusCode, respBody) {
		makerWorldJSONError(w, 429, "Bambu Lab is asking for a browser CAPTCHA check right now. Wait a few minutes and try again.")
		return
	}
	loginType, _ := payload["loginType"].(string)
	tfaKey, _ := payload["tfaKey"].(string)
	if resp.StatusCode == 200 && (loginType == "tfa" || (tfaKey != "" && loginType != "verifyCode")) {
		writeJSON(w, 200, map[string]any{"status": "verify_totp", "tfaKey": tfaKey, "message": "Enter the code from your authenticator app."})
		return
	}
	if resp.StatusCode == 200 && loginType == "verifyCode" {
		writeJSON(w, 200, map[string]any{"status": "verify_email", "message": "We sent a verification code to your email."})
		return
	}
	if resp.StatusCode == 200 && payload["accessToken"] != nil {
		s.saveMakerWorldTokenPayload(w, client, in.Account, payload)
		return
	}
	makerWorldJSONError(w, 400, makerWorldUpstreamError(respBody, "Bambu Lab sign-in failed."))
}

func (s *Server) makerWorldLogout(w http.ResponseWriter, r *http.Request) {
	if err := s.clearMakerWorldSession(); err != nil {
		makerWorldJSONError(w, 500, "Couldn't clear the saved MakerWorld session.")
		return
	}
	writeJSON(w, 200, map[string]any{"authenticated": false})
}

func (s *Server) makerWorldSearch(w http.ResponseWriter, r *http.Request) {
	keyword := strings.TrimSpace(r.URL.Query().Get("keyword"))
	limit, _ := strconv.Atoi(r.URL.Query().Get("limit"))
	if limit <= 0 || limit > 40 {
		limit = 24
	}
	offset, _ := strconv.Atoi(r.URL.Query().Get("offset"))
	if offset < 0 || offset > 10000 {
		offset = 0
	}
	query := url.Values{}
	query.Set("keyword", keyword)
	query.Set("limit", strconv.Itoa(limit))
	query.Set("offset", strconv.Itoa(offset))
	orderBy := strings.TrimSpace(r.URL.Query().Get("orderBy"))
	if orderBy == "" {
		if keyword == "" {
			orderBy = "hotScore"
		} else {
			orderBy = "score"
		}
	}
	switch orderBy {
	case "hotScore", "score", "downloadCount", "likeCount", "printCount":
		query.Set("orderBy", orderBy)
	default:
		makerWorldJSONError(w, 400, "Unknown MakerWorld search order.")
		return
	}
	req, err := makerWorldRequest(http.MethodGet, makerWorldAPIBase+"/v1/search-service/search/design?"+query.Encode(), nil, "", "")
	if err != nil {
		makerWorldJSONError(w, 400, "Couldn't build the MakerWorld search request.")
		return
	}
	resp, err := makerWorldHTTPClient().Do(req)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't reach MakerWorld. Check the server's internet connection and try again.")
		return
	}
	defer resp.Body.Close()
	body, err := io.ReadAll(io.LimitReader(resp.Body, 8<<20))
	if err != nil {
		makerWorldJSONError(w, 502, "MakerWorld didn't finish sending the results.")
		return
	}
	if resp.StatusCode != 200 {
		msg := makerWorldUpstreamError(body, fmt.Sprintf("MakerWorld search returned HTTP %d.", resp.StatusCode))
		makerWorldJSONError(w, resp.StatusCode, msg)
		return
	}
	w.Header().Set("Content-Type", "application/json")
	w.Header().Set("Cache-Control", "private, max-age=60")
	w.WriteHeader(200)
	w.Write(body)
}

func (s *Server) makerWorldDesign(w http.ResponseWriter, r *http.Request) {
	id, err := strconv.ParseInt(r.PathValue("id"), 10, 64)
	if err != nil || id <= 0 {
		makerWorldJSONError(w, 400, "Enter a valid MakerWorld model id.")
		return
	}
	client := makerWorldHTTPClient()
	designReq, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/design-service/design/%d", makerWorldAPIBase, id), nil, "", "")
	designResp, err := client.Do(designReq)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't reach MakerWorld. Check the server's internet connection and try again.")
		return
	}
	defer designResp.Body.Close()
	designBody, _ := io.ReadAll(io.LimitReader(designResp.Body, 16<<20))
	if designResp.StatusCode != 200 {
		makerWorldJSONError(w, designResp.StatusCode, makerWorldUpstreamError(designBody, fmt.Sprintf("MakerWorld returned HTTP %d for that model.", designResp.StatusCode)))
		return
	}
	instancesReq, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/design-service/design/%d/instances", makerWorldAPIBase, id), nil, "", "")
	instancesResp, err := client.Do(instancesReq)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't reach MakerWorld for the model's print profiles.")
		return
	}
	defer instancesResp.Body.Close()
	instancesBody, _ := io.ReadAll(io.LimitReader(instancesResp.Body, 16<<20))
	if instancesResp.StatusCode != 200 {
		makerWorldJSONError(w, instancesResp.StatusCode, makerWorldUpstreamError(instancesBody, fmt.Sprintf("MakerWorld returned HTTP %d for the print profiles.", instancesResp.StatusCode)))
		return
	}
	var design map[string]any
	if err := json.Unmarshal(designBody, &design); err != nil {
		makerWorldJSONError(w, 502, "MakerWorld returned invalid model details.")
		return
	}
	var instances struct {
		Total int               `json:"total"`
		Hits  []json.RawMessage `json:"hits"`
	}
	if err := json.Unmarshal(instancesBody, &instances); err != nil {
		makerWorldJSONError(w, 502, "MakerWorld returned invalid print profiles.")
		return
	}
	if instances.Hits == nil {
		instances.Hits = []json.RawMessage{}
	}
	writeJSON(w, 200, map[string]any{"design": design, "instances": instances.Hits, "totalInstances": instances.Total})
}

func makerWorldAllowedDownloadHost(host string) bool {
	host = strings.ToLower(host)
	return host == "makerworld.bblmw.com" || host == "public-cdn.bblmw.com" ||
		strings.HasSuffix(host, ".bblmw.com") || strings.HasSuffix(host, ".amazonaws.com")
}

func makerWorldSafeFilename(raw, fallback string) string {
	name := strings.TrimSpace(raw)
	if name == "" {
		name = fallback
	}
	name = filepath.Base(strings.ReplaceAll(name, "\\", "/"))
	if name == "." || name == "/" || name == "" {
		name = fallback
	}
	if !strings.HasSuffix(strings.ToLower(name), ".3mf") {
		name += ".3mf"
	}
	return name
}

func (s *Server) makerWorldDownload(w http.ResponseWriter, r *http.Request) {
	session, err := s.loadMakerWorldSession()
	if err != nil {
		makerWorldJSONError(w, 500, "Couldn't read the saved MakerWorld session.")
		return
	}
	if session == nil {
		makerWorldJSONError(w, 401, "Sign in with your Bambu Lab account to download MakerWorld models.")
		return
	}
	q := r.URL.Query()
	instanceID, _ := strconv.ParseInt(q.Get("instance"), 10, 64)
	profileID, _ := strconv.ParseInt(q.Get("profile"), 10, 64)
	modelID := strings.TrimSpace(q.Get("model"))
	designID, _ := strconv.ParseInt(q.Get("design"), 10, 64)
	if instanceID <= 0 && profileID <= 0 {
		makerWorldJSONError(w, 400, "Pick a print profile to download.")
		return
	}
	client := makerWorldHTTPClient()
	if instanceID <= 0 && designID > 0 {
		dReq, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/design-service/design/%d/instances", makerWorldAPIBase, designID), nil, "", "")
		dResp, err := client.Do(dReq)
		if err == nil {
			defer dResp.Body.Close()
			body, _ := io.ReadAll(io.LimitReader(dResp.Body, 8<<20))
			var envelope struct {
				Hits []struct {
					ID        int64 `json:"id"`
					ProfileID int64 `json:"profileId"`
				} `json:"hits"`
			}
			if dResp.StatusCode == 200 && json.Unmarshal(body, &envelope) == nil {
				for _, hit := range envelope.Hits {
					if profileID <= 0 || hit.ProfileID == profileID {
						instanceID, profileID = hit.ID, hit.ProfileID
						break
					}
				}
			}
		}
	}
	var manifest struct {
		URL  string `json:"url"`
		Name string `json:"name"`
	}
	if instanceID > 0 {
		req, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/design-service/instance/%d/f3mf?type=download", makerWorldAPIBase, instanceID), nil, session.AccessToken, "")
		resp, err := client.Do(req)
		if err != nil {
			makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab's download service.")
			return
		}
		body, _ := io.ReadAll(io.LimitReader(resp.Body, 1<<20))
		resp.Body.Close()
		if makerWorldAuthExpired(resp.StatusCode, body) {
			_ = s.clearMakerWorldSession()
			makerWorldJSONError(w, 401, "Your Bambu Lab sign-in has expired. Sign in again to download models.")
			return
		}
		if resp.StatusCode == 200 {
			_ = json.Unmarshal(body, &manifest)
		} else if resp.StatusCode == 403 {
			makerWorldJSONError(w, 403, makerWorldUpstreamError(body, "MakerWorld refused this download for your account."))
			return
		} else if resp.StatusCode != 200 && resp.StatusCode != 404 {
			makerWorldJSONError(w, resp.StatusCode, makerWorldUpstreamError(body, fmt.Sprintf("Bambu Lab returned HTTP %d for this print profile.", resp.StatusCode)))
			return
		}
	}
	if manifest.URL == "" && profileID > 0 && modelID != "" {
		vals := url.Values{}
		vals.Set("model_id", modelID)
		req, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/iot-service/api/user/profile/%d?%s", makerWorldAPIBase, profileID, vals.Encode()), nil, session.AccessToken, "")
		resp, err := client.Do(req)
		if err != nil {
			makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab's download service.")
			return
		}
		body, _ := io.ReadAll(io.LimitReader(resp.Body, 1<<20))
		resp.Body.Close()
		if makerWorldAuthExpired(resp.StatusCode, body) {
			_ = s.clearMakerWorldSession()
			makerWorldJSONError(w, 401, "Your Bambu Lab sign-in has expired. Sign in again to download models.")
			return
		}
		if resp.StatusCode == 200 {
			_ = json.Unmarshal(body, &manifest)
		} else {
			makerWorldJSONError(w, resp.StatusCode, makerWorldUpstreamError(body, fmt.Sprintf("Bambu Lab returned HTTP %d for this profile.", resp.StatusCode)))
			return
		}
	}
	if manifest.URL == "" {
		makerWorldJSONError(w, 502, "MakerWorld didn't return a download link for that print profile.")
		return
	}
	signed, err := url.Parse(manifest.URL)
	if err != nil || signed.Scheme != "https" || !makerWorldAllowedDownloadHost(signed.Hostname()) {
		makerWorldJSONError(w, 502, "MakerWorld returned an unexpected download link.")
		return
	}
	dlReq, err := http.NewRequest(http.MethodGet, manifest.URL, nil)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't request the model file from MakerWorld.")
		return
	}
	dlReq.Header.Set("User-Agent", makerWorldUserAgent)
	dlResp, err := makerWorldDownloadClient().Do(dlReq)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't download the model file from MakerWorld.")
		return
	}
	defer dlResp.Body.Close()
	if dlResp.StatusCode != 200 {
		makerWorldJSONError(w, 502, fmt.Sprintf("MakerWorld's file download returned HTTP %d.", dlResp.StatusCode))
		return
	}
	data, err := io.ReadAll(io.LimitReader(dlResp.Body, makerWorldDownloadMax+1))
	if err != nil {
		makerWorldJSONError(w, 502, "MakerWorld's file download was interrupted.")
		return
	}
	if int64(len(data)) > makerWorldDownloadMax {
		makerWorldJSONError(w, 413, "That model file is larger than the 200 MB limit.")
		return
	}
	archive, err := zip.NewReader(bytes.NewReader(data), int64(len(data)))
	if err != nil {
		makerWorldJSONError(w, 502, "MakerWorld sent a file that isn't a valid 3MF archive.")
		return
	}
	for _, entry := range archive.File {
		name := strings.ToLower(strings.ReplaceAll(entry.Name, "\\", "/"))
		if name == "2d/entry.json" || strings.HasSuffix(name, ".lac.3mf") {
			makerWorldJSONError(w, 422, "This is a 2D laser-cutting (LAC) project, not a 3D print model. PancakeSlicer can only open 3D models in Prepare.")
			return
		}
	}
	filename := makerWorldSafeFilename(manifest.Name, fmt.Sprintf("makerworld-%d.3mf", designID))
	w.Header().Set("Content-Type", "application/octet-stream")
	w.Header().Set("Content-Disposition", mime.FormatMediaType("attachment", map[string]string{"filename": filename}))
	w.Header().Set("Content-Length", strconv.Itoa(len(data)))
	w.Header().Set("Cache-Control", "no-store")
	w.WriteHeader(200)
	w.Write(data)
}

func makerWorldContentType(name string) string {
	switch strings.ToLower(filepath.Ext(name)) {
	case ".stl":
		return "model/stl"
	case ".obj":
		return "text/plain; charset=utf-8"
	case ".3mf":
		return "application/octet-stream"
	case ".step", ".stp":
		return "model/step"
	case ".zip":
		return "application/zip"
	default:
		return "application/octet-stream"
	}
}

func makerWorldRawFilename(raw, fallback string) string {
	name := strings.TrimSpace(raw)
	if name == "" {
		name = fallback
	}
	name = filepath.Base(strings.ReplaceAll(name, "\\", "/"))
	if name == "." || name == "/" || name == "" {
		name = fallback
	}
	return name
}

func (s *Server) makerWorldRaw(w http.ResponseWriter, r *http.Request) {
	session, err := s.loadMakerWorldSession()
	if err != nil {
		makerWorldJSONError(w, 500, "Couldn't read the saved MakerWorld session.")
		return
	}
	if session == nil {
		makerWorldJSONError(w, 401, "Sign in with your Bambu Lab account to download MakerWorld models.")
		return
	}
	q := r.URL.Query()
	designID, _ := strconv.ParseInt(q.Get("design"), 10, 64)
	key := strings.TrimSpace(q.Get("key"))
	if designID <= 0 || key == "" {
		makerWorldJSONError(w, 400, "Pick a model file to download.")
		return
	}
	params := url.Values{}
	params.Set("type", "download")
	params.Set("key", key)
	if value := strings.TrimSpace(q.Get("modelFileName")); value != "" {
		params.Set("modelFileName", value)
	}
	if value := strings.TrimSpace(q.Get("modelType")); value != "" {
		params.Set("modelType", value)
	}
	if value := strings.TrimSpace(q.Get("modelName")); value != "" {
		params.Set("modelName", value)
	}
	if value := strings.TrimSpace(q.Get("dirName")); value != "" {
		params.Set("dirName", value)
	}
	client := makerWorldHTTPClient()
	req, _ := makerWorldRequest(http.MethodGet, fmt.Sprintf("%s/v1/design-service/design/%d/model?%s", makerWorldAPIBase, designID, params.Encode()), nil, session.AccessToken, "")
	resp, err := client.Do(req)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't reach Bambu Lab's download service.")
		return
	}
	body, _ := io.ReadAll(io.LimitReader(resp.Body, 1<<20))
	resp.Body.Close()
	if makerWorldAuthExpired(resp.StatusCode, body) {
		_ = s.clearMakerWorldSession()
		makerWorldJSONError(w, 401, "Your Bambu Lab sign-in has expired. Sign in again to download models.")
		return
	}
	if resp.StatusCode != 200 {
		makerWorldJSONError(w, resp.StatusCode, makerWorldUpstreamError(body, fmt.Sprintf("Bambu Lab returned HTTP %d for this model file.", resp.StatusCode)))
		return
	}
	var manifest struct {
		URL  string `json:"url"`
		Name string `json:"name"`
	}
	if json.Unmarshal(body, &manifest) != nil || manifest.URL == "" {
		makerWorldJSONError(w, 502, "MakerWorld didn't return a download link for that file.")
		return
	}
	signed, err := url.Parse(manifest.URL)
	if err != nil || signed.Scheme != "https" || !makerWorldAllowedDownloadHost(signed.Hostname()) {
		makerWorldJSONError(w, 502, "MakerWorld returned an unexpected download link.")
		return
	}
	dlReq, err := http.NewRequest(http.MethodGet, manifest.URL, nil)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't request the model file from MakerWorld.")
		return
	}
	dlReq.Header.Set("User-Agent", makerWorldUserAgent)
	dlResp, err := makerWorldDownloadClient().Do(dlReq)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't download the model file from MakerWorld.")
		return
	}
	defer dlResp.Body.Close()
	if dlResp.StatusCode != 200 {
		makerWorldJSONError(w, 502, fmt.Sprintf("MakerWorld's file download returned HTTP %d.", dlResp.StatusCode))
		return
	}
	data, err := io.ReadAll(io.LimitReader(dlResp.Body, makerWorldDownloadMax+1))
	if err != nil {
		makerWorldJSONError(w, 502, "MakerWorld's file download was interrupted.")
		return
	}
	if int64(len(data)) > makerWorldDownloadMax {
		makerWorldJSONError(w, 413, "That model file is larger than the 200 MB limit.")
		return
	}
	fallback := q.Get("modelName")
	if fallback == "" {
		fallback = fmt.Sprintf("makerworld-%d.%s", designID, strings.TrimPrefix(strings.ToLower(q.Get("modelType")), "."))
	}
	if fallback == fmt.Sprintf("makerworld-%d.", designID) {
		fallback = fmt.Sprintf("makerworld-%d.bin", designID)
	}
	filename := makerWorldRawFilename(manifest.Name, makerWorldRawFilename(q.Get("modelFileName"), makerWorldRawFilename(fallback, fmt.Sprintf("makerworld-%d.bin", designID))))
	w.Header().Set("Content-Type", makerWorldContentType(filename))
	w.Header().Set("Content-Disposition", mime.FormatMediaType("attachment", map[string]string{"filename": filename}))
	w.Header().Set("Content-Length", strconv.Itoa(len(data)))
	w.Header().Set("Cache-Control", "no-store")
	w.WriteHeader(200)
	w.Write(data)
}

type makerWorldRecommendResponse struct {
	Hits []struct {
		Design json.RawMessage `json:"design"`
	} `json:"hits"`
	Seed      json.RawMessage `json:"seed"`
	Surplus   int             `json:"surplus"`
	RefreshID json.RawMessage `json:"refreshId"`
}

func (s *Server) makerWorldRecommendForYou(offset int, seed string, token string) ([]byte, int, error) {
	params := url.Values{}
	params.Set("limit", "20")
	params.Set("offset", strconv.Itoa(offset))
	params.Set("seed", seed)
	params.Set("acceptTypes", "0,1,2,3,4,5,7")
	target := makerWorldAPIBase + "/v1/design-recommend-service/my/for-you?" + params.Encode()
	req, err := makerWorldRequest(http.MethodGet, target, nil, token, "")
	if err != nil {
		return nil, 0, err
	}
	req.Header.Set("X-BBL-Client-Type", "web")
	req.Header.Set("X-BBL-Client-Version", "00.00.00.01")
	req.Header.Set("X-BBL-App-Source", "makerworld")
	req.Header.Set("X-BBL-Client-Name", "MakerWorld")
	resp, err := makerWorldHTTPClient().Do(req)
	if err != nil {
		return nil, 0, err
	}
	defer resp.Body.Close()
	body, readErr := io.ReadAll(io.LimitReader(resp.Body, 8<<20))
	if readErr != nil {
		return nil, 0, readErr
	}
	return body, resp.StatusCode, nil
}

func (s *Server) makerWorldForYou(w http.ResponseWriter, r *http.Request) {
	offset, _ := strconv.Atoi(r.URL.Query().Get("offset"))
	if offset < 0 || offset > 10000 {
		offset = 0
	}
	seed := strings.TrimSpace(r.URL.Query().Get("seed"))
	if seed == "" {
		seed = "0"
	}
	token := ""
	if session, err := s.loadMakerWorldSession(); err == nil && session != nil {
		token = session.AccessToken
	}
	body, status, err := s.makerWorldRecommendForYou(offset, seed, token)
	if err != nil {
		makerWorldJSONError(w, 502, "Couldn't load more MakerWorld For You picks. Try again shortly.")
		return
	}
	if status == 401 && token != "" {
		body, status, err = s.makerWorldRecommendForYou(offset, seed, "")
		if err != nil {
			makerWorldJSONError(w, 502, "Couldn't load more MakerWorld For You picks. Try again shortly.")
			return
		}
	}
	if status != 200 {
		makerWorldJSONError(w, status, makerWorldUpstreamError(body, fmt.Sprintf("MakerWorld For You returned HTTP %d.", status)))
		return
	}
	var parsed makerWorldRecommendResponse
	if json.Unmarshal(body, &parsed) != nil {
		makerWorldJSONError(w, 502, "MakerWorld sent an unexpected For You feed.")
		return
	}
	designs := make([]json.RawMessage, 0, len(parsed.Hits))
	for _, hit := range parsed.Hits {
		trimmed := bytes.TrimSpace(hit.Design)
		if len(trimmed) > 4 && trimmed[0] == '{' {
			designs = append(designs, hit.Design)
		}
	}
	seedOut := parsed.Seed
	if len(seedOut) == 0 {
		seedOut = json.RawMessage(`"` + seed + `"`)
	}
	refreshOut := parsed.RefreshID
	if len(refreshOut) == 0 {
		refreshOut = json.RawMessage(`""`)
	}
	w.Header().Set("Content-Type", "application/json")
	if r.URL.Query().Get("refresh") == "1" && offset == 0 {
		w.Header().Set("Cache-Control", "no-store")
	} else {
		w.Header().Set("Cache-Control", "private, max-age=60")
	}
	w.WriteHeader(200)
	json.NewEncoder(w).Encode(map[string]any{
		"hits":       designs,
		"seed":       seedOut,
		"surplus":    parsed.Surplus,
		"refreshId":  refreshOut,
		"nextOffset": offset + len(parsed.Hits),
	})
}

func (s *Server) makerWorldRoutes(mux *http.ServeMux) {
	mux.HandleFunc("GET /api/makerworld/status", s.makerWorldStatus)
	mux.HandleFunc("POST /api/makerworld/login", s.makerWorldLogin)
	mux.HandleFunc("POST /api/makerworld/logout", s.makerWorldLogout)
	mux.HandleFunc("GET /api/makerworld/search", s.makerWorldSearch)
	mux.HandleFunc("GET /api/makerworld/for-you", s.makerWorldForYou)
	mux.HandleFunc("GET /api/makerworld/design/{id}", s.makerWorldDesign)
	mux.HandleFunc("GET /api/makerworld/download", s.makerWorldDownload)
	mux.HandleFunc("GET /api/makerworld/raw", s.makerWorldRaw)
}
