package main

import (
	"encoding/json"
	"strings"
	"testing"
)

func TestCrealitySpeedPercentStatus(t *testing.T) {
	for _, input := range []string{`{"curFeedratePct":110}`, `{"curFeedratePct":"110"}`} {
		var packet crealityPacket
		if err := json.Unmarshal([]byte(input), &packet); err != nil {
			t.Fatalf("unmarshal %s: %v", input, err)
		}
		var state crealityState
		if !state.apply(packet) {
			t.Fatalf("apply %s did not report a change", input)
		}
		status := state.status()
		if status.SpeedPercent == nil || *status.SpeedPercent != 110 {
			t.Errorf("status for %s has speed_percent %v, want 110", input, status.SpeedPercent)
		}

		var partial crealityPacket
		if err := json.Unmarshal([]byte(`{"printProgress":42}`), &partial); err != nil {
			t.Fatal(err)
		}
		state.apply(partial)
		status = state.status()
		if status.SpeedPercent == nil || *status.SpeedPercent != 110 {
			t.Errorf("partial packet cleared speed_percent: %v", status.SpeedPercent)
		}
	}

	var state crealityState
	if got := state.status().SpeedPercent; got != nil {
		t.Errorf("status without curFeedratePct has speed_percent %v, want nil", *got)
	}
}

func TestPrinterSpeedCommand(t *testing.T) {
	for _, value := range []int{1, 2, 3, 4} {
		command, err := printerSpeedCommand("bambu-lan", value)
		if err != nil || command["command"] != "print_speed" {
			t.Errorf("bambu speed %d: command %v, err %v", value, command, err)
		}
	}
	if _, err := printerSpeedCommand("bambu-lan", 5); err == nil {
		t.Error("bambu speed 5 was accepted")
	}

	for _, value := range []int{crealityMinSpeedPercent, crealityMaxSpeedPercent} {
		if command, err := printerSpeedCommand("creality", value); err != nil || command != nil {
			t.Errorf("Creality speed %d: command %v, err %v", value, command, err)
		}
	}
	for _, value := range []int{crealityMinSpeedPercent - 1, crealityMaxSpeedPercent + 1} {
		if _, err := printerSpeedCommand("creality", value); err == nil {
			t.Errorf("Creality speed %d was accepted", value)
		}
	}

	if _, err := printerSpeedCommand("elegoolink", 100); err == nil || !strings.Contains(err.Error(), "doesn't support changing print speed") {
		t.Errorf("unsupported printer error = %v", err)
	}
}
