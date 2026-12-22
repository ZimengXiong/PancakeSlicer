package main

import (
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"math"
	"net/http"
	"path"
	"sort"
	"strconv"
	"strings"
	"time"
)

type crealityPrinterHistoryJob struct {
	ID        string `json:"id"`
	Filename  string `json:"filename"`
	StartedAt string `json:"started_at,omitempty"`
	DurationS int64  `json:"duration_s,omitempty"`
	SizeBytes int64  `json:"size_bytes,omitempty"`
}

type crealityPrinterHistoryRecord struct {
	ID        json.RawMessage `json:"id"`
	Filename  string          `json:"filename"`
	Name      string          `json:"name"`
	StartTime json.RawMessage `json:"starttime"`
	UsageTime json.RawMessage `json:"usagetime"`
	Size      json.RawMessage `json:"size"`
}

func crealityHistoryValue(raw json.RawMessage) string {
	raw = bytes.TrimSpace(raw)
	if len(raw) == 0 || string(raw) == "null" {
		return ""
	}
	var value string
	if raw[0] == '"' && json.Unmarshal(raw, &value) == nil {
		return strings.TrimSpace(value)
	}
	return strings.TrimSpace(string(raw))
}

func crealityHistoryInteger(raw json.RawMessage) int64 {
	value := crealityHistoryValue(raw)
	if value == "" {
		return 0
	}
	if n, err := strconv.ParseInt(value, 10, 64); err == nil {
		return n
	}
	if n, err := strconv.ParseFloat(value, 64); err == nil {
		return int64(n)
	}
	return 0
}

func crealityHistoryStartedAt(raw json.RawMessage) string {
	value := crealityHistoryValue(raw)
	if value == "" {
		return ""
	}
	if n, err := strconv.ParseInt(value, 10, 64); err == nil && n > 0 {
		if n > 1e12 {
			return time.UnixMilli(n).UTC().Format(time.RFC3339)
		}
		return time.Unix(n, 0).UTC().Format(time.RFC3339)
	}
	if n, err := strconv.ParseFloat(value, 64); err == nil && n > 0 {
		if n > 1e12 {
			n /= 1000
		}
		seconds, fraction := math.Modf(n)
		return time.Unix(int64(seconds), int64(fraction*float64(time.Second))).UTC().Format(time.RFC3339)
	}
	for _, layout := range []string{time.RFC3339Nano, time.RFC3339, "2006-01-02 15:04:05"} {
		if parsed, err := time.Parse(layout, value); err == nil {
			return parsed.UTC().Format(time.RFC3339)
		}
	}
	return ""
}

func normalizeCrealityPrinterHistory(records []crealityPrinterHistoryRecord) []crealityPrinterHistoryJob {
	jobs := make([]crealityPrinterHistoryJob, 0, len(records))
	seenIDs := make(map[string]bool, len(records))
	for i, record := range records {
		filename := strings.TrimSpace(record.Filename)
		if filename == "" {
			filename = strings.TrimSpace(record.Name)
		}
		if filename == "" {
			continue
		}
		id := crealityHistoryValue(record.ID)
		if id == "" {
			id = strconv.Itoa(i)
		}
		if seenIDs[id] {
			baseID := id
			id = fmt.Sprintf("%s-%d", baseID, i)
			for seenIDs[id] {
				id += "-"
			}
		}
		seenIDs[id] = true
		jobs = append(jobs, crealityPrinterHistoryJob{
			ID: id, Filename: path.Base(filename), StartedAt: crealityHistoryStartedAt(record.StartTime),
			DurationS: crealityHistoryInteger(record.UsageTime), SizeBytes: crealityHistoryInteger(record.Size),
		})
	}
	sort.SliceStable(jobs, func(i, j int) bool {
		left, leftErr := time.Parse(time.RFC3339, jobs[i].StartedAt)
		right, rightErr := time.Parse(time.RFC3339, jobs[j].StartedAt)
		if leftErr != nil {
			return false
		}
		if rightErr != nil {
			return true
		}
		return left.After(right)
	})
	if len(jobs) > 200 {
		jobs = jobs[:200]
	}
	return jobs
}

func readCrealityPrinterHistoryMessages(ctx context.Context, ws *crealityWS) ([]crealityPrinterHistoryJob, error) {
	if err := ws.sendJSON(map[string]any{"method": "get", "params": map[string]int{"reqHistory": 1}}); err != nil {
		if ctx.Err() != nil {
			err = ctx.Err()
		}
		return nil, netError(err, "the printer")
	}
	for {
		raw, err := ws.readMessage()
		if err != nil {
			if ctx.Err() != nil {
				err = ctx.Err()
			}
			return nil, netError(err, "the printer")
		}
		var report struct {
			History json.RawMessage `json:"historyList"`
		}
		if json.Unmarshal(raw, &report) != nil || len(report.History) == 0 {
			continue
		}
		var records []crealityPrinterHistoryRecord
		if err := json.Unmarshal(report.History, &records); err != nil {
			return nil, errors.New("The printer returned print history in an unexpected format.")
		}
		return normalizeCrealityPrinterHistory(records), nil
	}
}

func readCrealityPrinterHistory(ctx context.Context, p *PrinterConfig) ([]crealityPrinterHistoryJob, error) {
	ws, err := dialCrealityWS(ctx, p)
	if err != nil {
		if ctx.Err() != nil {
			return nil, netError(ctx.Err(), "the printer")
		}
		return nil, err
	}
	defer ws.close()
	return readCrealityPrinterHistoryMessages(ctx, ws)
}

func (s *Server) crealityPrinterHistory(w http.ResponseWriter, r *http.Request) {
	p := s.sends.printer(r.PathValue("printer"))
	if p == nil {
		fail(w, 404, "printer_doesnt_have_network")
		return
	}
	if p.Kind != "creality" {
		fail(w, 404, "printer_history_unsupported")
		return
	}
	if ok, retry := s.sends.allowBurst("printer-history "+p.Printer+" "+s.clientIP(r), 10, sendRate); !ok {
		w.Header().Set("Retry-After", strconv.Itoa(min(retry, 86400)))
		fail(w, 429, "slow_down_too_many")
		return
	}
	ctx, cancel := context.WithTimeout(r.Context(), 10*time.Second)
	defer cancel()
	history, err := readCrealityPrinterHistory(ctx, p)
	if err != nil {
		fail(w, 502, "printer_store_upstream", err.Error())
		return
	}
	writeJSON(w, http.StatusOK, map[string]any{"history": history})
}
