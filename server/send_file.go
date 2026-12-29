package main

import (
	"archive/zip"
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"io"
	"log"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"time"
	"unicode"
)

var gcodeMove = regexp.MustCompile(`^(?i:N\d+\s+)?[Gg]0*[0-3](\D|$)`)

type sendFileWriter struct {
	http.ResponseWriter
	status int
}

func (w *sendFileWriter) WriteHeader(code int) {
	if w.status == 0 {
		w.status = code
	}
	w.ResponseWriter.WriteHeader(code)
}

func (w *sendFileWriter) Write(b []byte) (int, error) {
	if w.status == 0 {
		w.status = 200
	}
	return w.ResponseWriter.Write(b)
}

func (w *sendFileWriter) Unwrap() http.ResponseWriter { return w.ResponseWriter }

func (s *Server) sendFile(w http.ResponseWriter, r *http.Request) {
	if !s.sends.enabled() {
		fail(w, 403, "printer_network_connections_disabled")
		return
	}
	p := s.sends.printer(r.PathValue("printer"))
	if p == nil || p.capabilities().external {
		s.noPrinter(w, r.PathValue("printer"), "printer_isnt_connected_add")
		return
	}
	name := r.URL.Query().Get("name")
	lower := strings.ToLower(name)
	output := ""
	switch {
	case strings.HasSuffix(lower, ".gcode.3mf"):
		output = "gcode.3mf"
	case strings.HasSuffix(lower, ".gcode"):
		output = "gcode"
	}
	if output == "" || strings.ContainsAny(name, "/\\") || len(name) > 240 || strings.HasPrefix(name, ".") || strings.IndexFunc(name, unicode.IsControl) >= 0 {
		fail(w, 400, "send_file_name_invalid")
		return
	}
	start := r.URL.Query().Get("start") == "1" || r.URL.Query().Get("start") == "true"
	j, err := s.jobs.NewJob(s.clientIP(r), false)
	if err != nil {
		admissionFailure(w, err)
		return
	}
	drop := func() { s.dropFinished(j) }
	if t := requestToken(r); t != nil {
		j.Owner = t.ID
	}
	j.Request = JobRequest{Output: output, Filename: name}
	out, err := os.OpenFile(j.OutputPath(output), os.O_CREATE|os.O_WRONLY|os.O_EXCL, 0600)
	if err != nil {
		drop()
		fail(w, 500, "couldnt_read_exported_print")
		return
	}
	n, err := io.Copy(out, http.MaxBytesReader(w, r.Body, s.cfg.live().MaxUploadSize))
	if cerr := out.Close(); err == nil {
		err = cerr
	}
	if err != nil || n == 0 {
		drop()
		fail(w, 400, "send_file_empty")
		return
	}
	if fault := s.brokenMove(r.Context(), j.OutputPath(output)); fault != "" {
		drop()
		fail(w, 409, "print_incompatible", fault)
		return
	}
	if output == "gcode" {
		if err := packFile(j.OutputPath(output)); err != nil {
			log.Printf("job %s G-code left uncompressed: %v", j.ID, err)
		}
	}
	s.jobs.addFinished(j)
	body, _ := json.Marshal(map[string]any{"printer": p.Printer, "start": start, "filename": name})
	forward, err := http.NewRequestWithContext(r.Context(), "POST", "/api/jobs/"+j.ID+"/send?wait="+url.QueryEscape(r.URL.Query().Get("wait")), bytes.NewReader(body))
	if err != nil {
		drop()
		fail(w, 500, "http_internal", err.Error())
		return
	}
	forward.RemoteAddr, forward.Host, forward.TLS = r.RemoteAddr, r.Host, r.TLS
	forward.Header = r.Header.Clone()
	forward.Header.Set("Content-Type", "application/json")
	forward.SetPathValue("id", j.ID)
	rec := &sendFileWriter{ResponseWriter: w}
	s.sendJob(rec, forward)
	if rec.status != 202 && rec.status != 200 {
		drop()
	}
}

func (s *Server) brokenMove(ctx context.Context, path string) string {
	if !engineOffers(s.cfg.Tool, "--preflight-gcode") {
		return ""
	}
	dir, err := os.MkdirTemp(s.cfg.JobRoot, "check-")
	if err != nil {
		log.Printf("opened G-code not checked: %v", err)
		return ""
	}
	defer os.RemoveAll(dir)
	ctx, cancel := context.WithTimeout(ctx, 2*time.Minute)
	defer cancel()
	files := []string{path}
	if strings.HasSuffix(path, ".3mf") {
		if files, err = unpackPlates(path, dir); err != nil {
			log.Printf("opened G-code not checked: %v", err)
			return ""
		}
	}
	for _, file := range files {
		out := filepath.Join(dir, "preflight.json")
		if err := s.cfg.runToolIn(ctx, dir, "--preflight-gcode", file, "--preflight-json", out); err != nil {
			log.Printf("opened G-code not checked: %v", err)
			return ""
		}
		var report slicePreflight
		if b, err := os.ReadFile(out); err != nil || json.Unmarshal(b, &report) != nil {
			log.Printf("opened G-code not checked: no report")
			return ""
		}
		for _, f := range report.Findings {
			if f.Code == "malformed_move" && gcodeMove.MatchString(f.Message) && !strings.ContainsAny(f.Message, "(*{") {
				fault, _ := (&slicePreflight{Errors: 1, Findings: []preflightFinding{f}}).fault()
				return fault
			}
		}
	}
	return ""
}

func unpackPlates(path, dir string) ([]string, error) {
	z, err := zip.OpenReader(path)
	if err != nil {
		return nil, err
	}
	defer z.Close()
	var files []string
	left := int64(4 << 30)
	for _, entry := range z.File {
		if ok, _ := filepath.Match("Metadata/plate_*.gcode", entry.Name); !ok {
			continue
		}
		in, err := entry.Open()
		if err != nil {
			return nil, err
		}
		out, err := os.CreateTemp(dir, "plate-*.gcode")
		if err != nil {
			in.Close()
			return nil, err
		}
		n, err := io.Copy(out, io.LimitReader(in, left+1))
		in.Close()
		if err = errors.Join(err, out.Close()); err != nil {
			return nil, err
		}
		if left -= n; left < 0 {
			return nil, errors.New("the plates are too large")
		}
		files = append(files, out.Name())
	}
	return files, nil
}
