package main

import (
	"bufio"
	"context"
	"encoding/json"
	"fmt"
	"io"
	"net"
	"strconv"
	"strings"
	"testing"
	"time"
)

func TestCrealityHistoryStartedAt(t *testing.T) {
	tests := []struct {
		name string
		raw  json.RawMessage
		want string
	}{
		{"seconds", json.RawMessage(`1700000000`), "2023-11-14T22:13:20Z"},
		{"milliseconds", json.RawMessage(`1700000000000`), "2023-11-14T22:13:20Z"},
		{"millisecond string", json.RawMessage(`"1700000000000"`), "2023-11-14T22:13:20Z"},
		{"formatted string", json.RawMessage(`"2026-03-08 10:11:12"`), "2026-03-08T10:11:12Z"},
		{"invalid", json.RawMessage(`"not a date"`), ""},
	}
	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			if got := crealityHistoryStartedAt(test.raw); got != test.want {
				t.Errorf("crealityHistoryStartedAt(%s) = %q, want %q", test.raw, got, test.want)
			}
		})
	}
}

func TestCrealityHistoryInteger(t *testing.T) {
	for _, raw := range []json.RawMessage{json.RawMessage(`42`), json.RawMessage(`"42"`)} {
		if got := crealityHistoryInteger(raw); got != 42 {
			t.Errorf("crealityHistoryInteger(%s) = %d, want 42", raw, got)
		}
	}
}

func TestNormalizeCrealityPrinterHistory(t *testing.T) {
	records := []crealityPrinterHistoryRecord{
		{ID: json.RawMessage(`"same"`), Name: "folder/newest.gcode", StartTime: json.RawMessage(`1700000100`), UsageTime: json.RawMessage(`"31"`)},
		{ID: json.RawMessage(`"same"`), Filename: "older.gcode", StartTime: json.RawMessage(`1700000000`)},
		{ID: json.RawMessage(`"bad-date"`), Filename: "undated.gcode", StartTime: json.RawMessage(`"invalid"`)},
		{Filename: "   ", Name: "  "},
	}
	jobs := normalizeCrealityPrinterHistory(records)
	if len(jobs) != 3 {
		t.Fatalf("got %d jobs, want 3 after skipping empty record", len(jobs))
	}
	if jobs[0].Filename != "newest.gcode" || jobs[0].StartedAt != "2023-11-14T22:15:00Z" {
		t.Errorf("first job = %#v, want newest first", jobs[0])
	}
	if jobs[1].Filename != "older.gcode" {
		t.Errorf("second job = %#v, want older.gcode", jobs[1])
	}
	if jobs[2].Filename != "undated.gcode" {
		t.Errorf("undated job should sort last, got %#v", jobs[2])
	}
	if jobs[0].DurationS != 31 {
		t.Errorf("duration_s = %d, want 31", jobs[0].DurationS)
	}
	if jobs[0].ID == jobs[1].ID {
		t.Errorf("duplicate printer IDs were not made unique: %q", jobs[0].ID)
	}
}

func TestNormalizeCrealityPrinterHistoryCapsAfterSorting(t *testing.T) {
	records := make([]crealityPrinterHistoryRecord, 201)
	for i := range records {
		records[i] = crealityPrinterHistoryRecord{
			Filename:  fmt.Sprintf("job-%03d.gcode", i),
			StartTime: json.RawMessage(strconv.Itoa(1700000000 + i)),
		}
	}
	jobs := normalizeCrealityPrinterHistory(records)
	if len(jobs) != 200 {
		t.Fatalf("got %d jobs, want the 200 newest", len(jobs))
	}
	if jobs[0].Filename != "job-200.gcode" || jobs[len(jobs)-1].Filename != "job-001.gcode" {
		t.Errorf("capped history spans %q through %q, want job-200 through job-001", jobs[0].Filename, jobs[len(jobs)-1].Filename)
	}
}

func TestCrealityPrinterHistoryTimeout(t *testing.T) {
	client, server := net.Pipe()
	ctx, cancel := context.WithTimeout(context.Background(), 100*time.Millisecond)
	defer cancel()
	ws := &crealityWS{conn: client, br: bufio.NewReader(client)}
	ws.stop = context.AfterFunc(ctx, func() { _ = client.Close() })
	defer func() {
		ws.stop()
		_ = client.Close()
		_ = server.Close()
	}()

	go func() {
		defer server.Close()
		var header [2]byte
		if _, err := io.ReadFull(server, header[:]); err != nil {
			return
		}
		length := int(header[1] & 0x7f)
		if length == 126 {
			var extended [2]byte
			if _, err := io.ReadFull(server, extended[:]); err != nil {
				return
			}
			length = int(extended[0])<<8 | int(extended[1])
		}
		masked := header[1]&0x80 != 0
		maskSize := 0
		if masked {
			maskSize = 4
		}
		if _, err := io.CopyN(io.Discard, server, int64(maskSize+length)); err != nil {
			return
		}
		_, _ = server.Write([]byte{0x81, 2, '{', '}'})
		var wait [1]byte
		_, _ = server.Read(wait[:])
	}()

	_, err := readCrealityPrinterHistoryMessages(ctx, ws)
	if err == nil || !strings.Contains(err.Error(), "didn't respond in time") {
		t.Fatalf("timeout error = %v, want a friendly printer timeout", err)
	}
}
