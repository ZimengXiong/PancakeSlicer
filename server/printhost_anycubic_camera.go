package main

import (
	"context"
	"errors"
	"fmt"
	"io"
	"net"
	"net/url"
	"os"
	"os/exec"
	"strings"
	"time"
)

func anycubicValidateCameraURL(ctx context.Context, p *PrinterConfig, u *url.URL) error {
	if u == nil || u.Hostname() == "" || u.User != nil || u.Fragment != "" {
		return errors.New("The printer returned an unexpected camera stream address.")
	}
	switch strings.ToLower(u.Scheme) {
	case "http", "https", "rtsp", "rtsps":
	default:
		return errors.New("The printer returned an unexpected camera stream address.")
	}
	if p.hosts == nil {
		return errors.New("This printer's network settings don't allow connecting to its camera.")
	}
	printerAddr, err := p.hosts.resolve(ctx, &url.URL{Scheme: "http", Host: net.JoinHostPort(p.Host, anycubicInfoPort)})
	if err != nil {
		return err
	}
	cameraAddr, err := p.hosts.resolve(ctx, u)
	if err != nil {
		return err
	}
	if printerAddr.Addr().Unmap() != cameraAddr.Addr().Unmap() {
		return errors.New("The printer's camera stream address isn't on the printer.")
	}
	return nil
}

func anycubicCameraStreamURL(ctx context.Context, p *PrinterConfig) (*url.URL, error) {
	dev, err := anycubicFetchInfo(ctx, p)
	if err != nil {
		return nil, err
	}
	raw := strings.TrimSpace(dev.info.RTSPURL)
	if raw == "" {
		return nil, nil
	}
	u, err := url.Parse(raw)
	if err != nil {
		return nil, errors.New("The printer returned an unexpected camera stream address.")
	}
	if err := anycubicValidateCameraURL(ctx, p, u); err != nil {
		return nil, err
	}
	return u, nil
}

func anycubicCamera(ctx context.Context, p *PrinterConfig, camera cameraSource, emit func([]byte, bool)) error {
	target, err := url.Parse(camera.upstream)
	if err != nil {
		return err
	}
	if err := anycubicValidateCameraURL(ctx, p, target); err != nil {
		return err
	}
	executable, err := exec.LookPath("ffmpeg")
	if err != nil {
		return errors.New("Streaming the printer camera requires ffmpeg to be installed on the server.")
	}
	mqttCtx, mqttCancel := context.WithCancel(context.Background())
	sess, mqtt, connErr := anycubicCommandConnection(mqttCtx, p)
	if connErr == nil {
		started := false
		if msgid, err := anycubicPublishEnvelope(mqtt, sess, "video", "startCapture", nil); err == nil {
			started = true
			_, _ = anycubicWaitEnvelope(mqtt, 4*time.Second, func(env *anycubicEnvelope) bool {
				if env.Type != "video" {
					return false
				}
				if env.MsgID != "" && env.MsgID == msgid {
					return true
				}
				return env.Action == "startCapture" || env.State == "initSuccess" || env.State == "failed"
			})
		}
		go func() {
			for {
				if _, _, err := mqtt.readPublish(time.Time{}); err != nil {
					return
				}
			}
		}()
		pingDone := make(chan struct{})
		go func() {
			ticker := time.NewTicker(anycubicPingInterval)
			defer ticker.Stop()
			for {
				select {
				case <-pingDone:
					return
				case <-ticker.C:
					if err := mqtt.ping(); err != nil {
						return
					}
				}
			}
		}()
		defer func() {
			close(pingDone)
			if started {
				_, _ = anycubicPublishEnvelope(mqtt, sess, "video", "stopCapture", nil)
			}
			mqtt.close()
			mqttCancel()
		}()
	} else {
		mqttCancel()
	}
	cmd := anycubicCameraCommand(ctx, executable, target)
	pipe, err := cmd.StdoutPipe()
	if err != nil {
		return err
	}
	stderr := &tailBuffer{}
	cmd.Stderr = stderr
	if err := cmd.Start(); err != nil {
		return err
	}
	err = readCameraMP4(pipe, emit)
	cmd.Process.Kill()
	waitErr := cmd.Wait()
	if ctx.Err() == nil && (errors.Is(err, io.EOF) || errors.Is(err, io.ErrUnexpectedEOF)) {
		if msg := strings.TrimSpace(stderr.String()); msg != "" {
			return anycubicCameraFFmpegError(msg, target)
		}
		if waitErr != nil {
			return fmt.Errorf("ffmpeg: %v", waitErr)
		}
	}
	return err
}

func anycubicCameraCommand(ctx context.Context, executable string, target *url.URL) *exec.Cmd {
	args := []string{"-hide_banner", "-loglevel", "error", "-fflags", "nobuffer", "-flags", "low_delay",
		"-analyzeduration", "1000000", "-probesize", "50000"}
	switch strings.ToLower(target.Scheme) {
	case "rtsp", "rtsps":
		args = append(args, "-rtsp_transport", "tcp")
	}
	args = append(args, "-i", target.String(), "-map", "0:v:0", "-an", "-c:v", "copy",
		"-movflags", "frag_keyframe+empty_moov+default_base_moof", "-flush_packets", "1", "-f", "mp4", "pipe:1")
	cmd := exec.CommandContext(ctx, executable, args...)
	cmd.WaitDelay = 5 * time.Second
	cmd.Env = systemLibraryPath(os.Environ())
	return cmd
}

func anycubicCameraFFmpegError(stderr string, target *url.URL) error {
	redacted := *target
	redacted.User = nil
	redacted.RawQuery = ""
	stderr = strings.ReplaceAll(stderr, target.String(), redacted.String())
	if target.RawQuery != "" {
		stderr = strings.ReplaceAll(stderr, target.RawQuery, "[redacted]")
	}
	return fmt.Errorf("ffmpeg: %s", stderr)
}
