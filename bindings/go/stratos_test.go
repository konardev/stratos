package stratos

import (
	"bytes"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"testing"
)

func makeNDJSON(rows int) []byte {
	var buf bytes.Buffer
	buf.Grow(rows * 96)
	for i := 0; i < rows; i++ {
		fmt.Fprintf(&buf, `{"ts":%d,"svc":"edge-%d","lat_ms":%d.%d,"ok":true,"host":"10.0.%d.%d"}`+"\n",
			1700000000+i*10, i%4, 12+(i%7), i%10, (i/256)%256, i%256)
	}
	return buf.Bytes()
}

func Test01ABIVersionAndBounds(t *testing.T) {
	maj, min, err := ABIVersion()
	if err != nil {
		t.Fatalf("ABIVersion: %v", err)
	}
	if maj != 1 || min != 3 {
		t.Fatalf("expected ABI 1.3, got %d.%d", maj, min)
	}
	tier, err := GetBuildTier()
	if err != nil || (tier != BuildTierCore && tier != BuildTierFull) {
		t.Fatalf("GetBuildTier: %d, %v", tier, err)
	}
	if exp := os.Getenv("STRATOS_EXPECT_TIER"); exp == "1" && tier != BuildTierCore {
		t.Fatalf("expected CORE tier (1), got %d", tier)
	} else if exp == "2" && tier != BuildTierFull {
		t.Fatalf("expected FULL tier (2), got %d", tier)
	}
	lrmSrc := makeNDJSON(256)
	lrmWire, err := Compress(lrmSrc, ProfileFast, FlagDefaultStorage|FlagLongRange)
	if err != nil {
		t.Fatalf("LRM Compress: %v", err)
	}
	lrmDec, err := Decompress(lrmWire)
	if err != nil || !bytes.Equal(lrmDec, lrmSrc) {
		t.Fatalf("LRM Decompress mismatch: %v", err)
	}
	b1, err := CompressBound(65536, ProfileFast, TxStorage, FlagDefaultStorage)
	if err != nil || b1 < 65536 {
		t.Fatalf("CompressBound: %d, %v", b1, err)
	}
	b2, err := CompressBoundEx(65536, ProfileRPC, TxFECGroup, FlagNone, 4096, 4, 2)
	if err != nil || b2 < 65536 {
		t.Fatalf("CompressBoundEx: %d, %v", b2, err)
	}
}

func Test02OneshotProfilesInspectAndSeek(t *testing.T) {
	src := makeNDJSON(2500)
	profiles := []Profile{
		ProfileTurbo, ProfileFast, ProfileBalanced, ProfileHigh,
		ProfileArchivalFast, ProfileArchivalMax,
	}
	for _, prof := range profiles {
		wire, err := Compress(src, prof, FlagDefaultStorage)
		if err != nil {
			t.Fatalf("Compress(%d): %v", prof, err)
		}
		if len(wire) >= len(src)/4 {
			t.Fatalf("profile %d poor compression: %d vs %d", prof, len(wire), len(src))
		}
		info, err := InspectFrame(wire)
		if err != nil {
			t.Fatalf("InspectFrame(%d): %v", prof, err)
		}
		if info.Format != FormatSTR5 || info.Profile != prof || !info.HasContentSize || info.ContentSize != uint64(len(src)) {
			t.Fatalf("unexpected FrameInfo: %+v", info)
		}
		restored, err := Decompress(wire)
		if err != nil {
			t.Fatalf("Decompress(%d): %v", prof, err)
		}
		if !bytes.Equal(restored, src) {
			t.Fatalf("roundtrip mismatch for profile %d", prof)
		}
		slice, err := SeekRead(wire, 12345, 4096, nil)
		if err != nil {
			t.Fatalf("SeekRead(%d): %v", prof, err)
		}
		if !bytes.Equal(slice, src[12345:12345+4096]) {
			t.Fatalf("seek slice mismatch for profile %d", prof)
		}
	}
}

func Test03DictTrainRPCAndFailClosed(t *testing.T) {
	samples := make([][]byte, 24)
	for i := range samples {
		samples[i] = makeNDJSON(18 + (i % 5))
	}
	dict, err := TrainDict(samples, 8192)
	if err != nil || len(dict) == 0 {
		t.Fatalf("TrainDict: len=%d err=%v", len(dict), err)
	}
	msg := makeNDJSON(40)
	opts := CompressOptions{
		Profile: ProfileRPCRatio,
		TxMode:  TxRPCCompact,
		Flags:   FlagFrameCheck32,
		Dict:    dict,
	}
	wire, err := CompressEx(msg, opts)
	if err != nil {
		t.Fatalf("CompressEx RPC dict: %v", err)
	}
	info, err := InspectFrame(wire)
	if err != nil || info.Format != FormatS5RP || info.DictID == 0 {
		t.Fatalf("InspectFrame RPC dict: %+v err=%v", info, err)
	}

	var apiErr *APIError
	if _, err := Decompress(wire); !errors.As(err, &apiErr) || apiErr.Code != StatusMissingDict {
		t.Fatalf("expected StatusMissingDict, got %v", err)
	}
	wrong := bytes.Repeat([]byte{0x5A}, len(dict))
	if _, err := DecompressEx(wire, wrong, 0, 0); !errors.As(err, &apiErr) || apiErr.Code != StatusDictMismatch {
		t.Fatalf("expected StatusDictMismatch, got %v", err)
	}
	restored, err := DecompressEx(wire, dict, 0, 0)
	if err != nil || !bytes.Equal(restored, msg) {
		t.Fatalf("DecompressEx RPC dict failed: %v", err)
	}
}

func Test04S5PKFecAndSelectParams(t *testing.T) {
	src := makeNDJSON(1600)
	opts := CompressOptions{
		Profile:   ProfileFast,
		TxMode:    TxFECGroup,
		Flags:     FlagFrameCheck32,
		BlockSize: 4096,
		FecK:      4,
		FecM:      2,
	}
	wire, err := CompressEx(src, opts)
	if err != nil {
		t.Fatalf("CompressEx FEC: %v", err)
	}
	info, err := InspectFrame(wire)
	if err != nil || info.Format != FormatS5PK {
		t.Fatalf("InspectFrame S5PK: %+v err=%v", info, err)
	}
	restored, err := Decompress(wire)
	if err != nil || !bytes.Equal(restored, src) {
		t.Fatalf("Decompress S5PK failed: %v", err)
	}

	sel, err := SelectParams(LinkHint{
		LinkMbps:        100,
		LatencyBudgetUs: 20000,
		LossRatePPM:     5000,
		PayloadBytes:    uint32(len(src)),
		PreferRatio:     true,
	}, src[:4096])
	if err != nil || sel.TxMode != TxFECGroup || sel.BlockSize < 4096 {
		t.Fatalf("SelectParams: %+v err=%v", sel, err)
	}
}

func Test05IncrementalStreamingAndBackpressure(t *testing.T) {
	c1 := makeNDJSON(400)
	c2 := makeNDJSON(500)
	c3 := makeNDJSON(300)
	expected := append(append(append([]byte{}, c1...), c2...), c3...)

	enc, wire, err := NewStreamEncoder(ProfileFast, FlagFrameCheck32|FlagStreamDigest, 65536, UnknownContentSize, nil)
	if err != nil {
		t.Fatalf("NewStreamEncoder: %v", err)
	}
	for _, blk := range [][]byte{c1, c2, c3} {
		f, err := enc.EncodeBlock(blk, nil, 0)
		if err != nil {
			t.Fatalf("EncodeBlock: %v", err)
		}
		wire = append(wire, f...)
	}
	tail, err := enc.Finish()
	if err != nil {
		t.Fatalf("Finish: %v", err)
	}
	wire = append(wire, tail...)

	dec, err := NewStreamDecoder(wire[:32], nil)
	if err != nil {
		t.Fatalf("NewStreamDecoder: %v", err)
	}
	_, _, _, needMore, err := dec.DecompressFrame(wire[32:40], nil, 0)
	if err != nil || !needMore {
		t.Fatalf("expected needMore=true on truncated frame, got needMore=%v err=%v", needMore, err)
	}

	pos := 32
	var out []byte
	ended := false
	for pos < len(wire) {
		frame, consumed, eof, more, err := dec.DecompressFrame(wire[pos:], nil, 0)
		if err != nil || more {
			t.Fatalf("DecompressFrame at %d: more=%v err=%v", pos, more, err)
		}
		pos += consumed
		if eof {
			ended = true
			break
		}
		out = append(out, frame...)
	}
	if !ended || pos != len(wire) || !bytes.Equal(out, expected) {
		t.Fatalf("stream roundtrip mismatch: ended=%v pos=%d/%d out=%d/%d", ended, pos, len(wire), len(out), len(expected))
	}
}

func Test06BoundedRAMFileStreaming(t *testing.T) {
	dir := t.TempDir()
	inP := filepath.Join(dir, "in.jsonl")
	s5P := filepath.Join(dir, "out.s5")
	decP := filepath.Join(dir, "dec.jsonl")
	src := makeNDJSON(3000)
	if err := os.WriteFile(inP, src, 0644); err != nil {
		t.Fatalf("write input: %v", err)
	}
	cBytes, cPeak, err := CompressFile(inP, s5P, DefaultCompressOptions())
	if err != nil || cBytes <= 0 || int(cBytes) >= len(src)/4 || cPeak >= 4*1024*1024 {
		t.Fatalf("CompressFile: bytes=%d peak=%d err=%v", cBytes, cPeak, err)
	}
	dBytes, dPeak, err := DecompressFile(s5P, decP, nil)
	if err != nil || int(dBytes) != len(src) || dPeak >= 4*1024*1024 {
		t.Fatalf("DecompressFile: bytes=%d peak=%d err=%v", dBytes, dPeak, err)
	}
	restored, err := os.ReadFile(decP)
	if err != nil || !bytes.Equal(restored, src) {
		t.Fatalf("file roundtrip mismatch: %v", err)
	}
}

func Test07RSWideErasureCoding(t *testing.T) {
	const k, m uint32 = 224, 32
	const sl uint64 = 256
	data := make([]byte, uint64(k)*sl)
	for i := range data {
		data[i] = byte((i*131 ^ (i >> 5)) & 0xFF)
	}
	parity, err := RSWideEncode(data, k, m, sl, 0)
	if err != nil {
		t.Fatalf("RSWideEncode: %v", err)
	}
	all := append(append([]byte{}, data...), parity...)
	mask := bytes.Repeat([]byte{1}, int(k+m))
	for j := 0; j < 32; j++ {
		idx := j * 7
		mask[idx] = 0
		off := uint64(idx) * sl
		for p := uint64(0); p < sl; p++ {
			all[off+p] = 0xAA
		}
	}
	if err := RSWideReconstruct(all, mask, k, m, sl, 0); err != nil {
		t.Fatalf("RSWideReconstruct: %v", err)
	}
	if !bytes.Equal(all[:len(data)], data) {
		t.Fatalf("RS(224,32) reconstructed bytes mismatch")
	}
}

func Test08IOReaderWriterAndTruncation(t *testing.T) {
	src := makeNDJSON(3500)
	var wire bytes.Buffer
	w, err := NewWriter(&wire, ProfileFast, FlagFrameCheck32|FlagStreamDigest, 65536, nil)
	if err != nil {
		t.Fatalf("NewWriter: %v", err)
	}
	for off := 0; off < len(src); off += 4099 {
		end := off + 4099
		if end > len(src) {
			end = len(src)
		}
		if _, err := w.Write(src[off:end]); err != nil {
			t.Fatalf("Write: %v", err)
		}
	}
	if err := w.Close(); err != nil {
		t.Fatalf("Close: %v", err)
	}
	if wire.Len() >= len(src)/4 {
		t.Fatalf("unexpectedly large stream: %d vs %d", wire.Len(), len(src))
	}

	var restored bytes.Buffer
	if _, err := io.Copy(&restored, NewReader(bytes.NewReader(wire.Bytes()), nil)); err != nil {
		t.Fatalf("io.Copy(NewReader): %v", err)
	}
	if !bytes.Equal(restored.Bytes(), src) {
		t.Fatalf("io.Reader/Writer roundtrip mismatch")
	}

	// Truncated stream MUST fail closed with io.ErrUnexpectedEOF
	trunc := wire.Bytes()[:wire.Len()-10]
	_, err = io.ReadAll(NewReader(bytes.NewReader(trunc), nil))
	if !errors.Is(err, io.ErrUnexpectedEOF) {
		t.Fatalf("expected io.ErrUnexpectedEOF on truncated stream, got %v", err)
	}
}
