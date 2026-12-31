// Package stratos provides zero-dependency Go bindings for STRATOS (Pure-Blood C11 ABI v1.3).
//
// Exposes all 21 zero-unsafe C11 exports from libstratos.so / libstratos_core.so / libstratos.dylib / stratos.dll:
//   - One-shot buffers (Compress, CompressEx, Decompress, DecompressEx, CompressBound, CompressBoundEx)
//   - Frame metadata inspection (InspectFrame) and O(1) STSK random-access reads (SeekRead)
//   - FASTCOVER prefix dictionary training (TrainDict) and link-adaptive selection (SelectParams)
//   - 64-byte stack-owned incremental STR5 streaming (StreamEncoder, StreamDecoder)
//   - Bounded-RAM multi-GB file streaming (CompressFile, DecompressFile)
//   - Wide-stripe LCH-FFT + FWHT Reed-Solomon erasure coding (RSWideEncode, RSWideReconstruct)
//
// By default this package links against `-lstratos`. Set CGO_LDFLAGS (e.g. `-L/path/to/stratos`)
// to point at the directory containing libstratos.so / libstratos.dylib / stratos.dll, or pass
// `-tags stratos_custom_ldflags` to supply a custom library name via CGO_LDFLAGS.
package stratos

/*
#cgo !stratos_custom_ldflags,!stratos_core LDFLAGS: -lstratos
#cgo !stratos_custom_ldflags,stratos_core LDFLAGS: -lstratos_core

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct stratos_FrameInfoC {
    uint8_t format;
    uint8_t version;
    uint8_t profile;
    uint8_t tx_mode;
    uint32_t block_size;
    uint32_t dict_id;
    uint32_t header_bytes;
    uint32_t flags;
    uint32_t reserved;
    uint64_t content_size;
    uint64_t stream_id;
} stratos_FrameInfoC;
_Static_assert(sizeof(stratos_FrameInfoC) == 40, "stratos_FrameInfoC size mismatch");

typedef struct stratos_LinkHintC {
    uint32_t link_mbps;
    uint32_t latency_budget_us;
    uint32_t loss_rate_ppm;
    uint32_t payload_bytes;
    uint8_t prefer_ratio;
    uint8_t pad0;
    uint8_t pad1;
    uint8_t pad2;
} stratos_LinkHintC;
_Static_assert(sizeof(stratos_LinkHintC) == 20, "stratos_LinkHintC size mismatch");

typedef struct stratos_SelectedParamsC {
    uint8_t profile;
    uint8_t tx_mode;
    uint8_t fec_group_k;
    uint8_t fec_group_m;
    uint32_t block_size;
    uint32_t flags;
} stratos_SelectedParamsC;
_Static_assert(sizeof(stratos_SelectedParamsC) == 12, "stratos_SelectedParamsC size mismatch");

typedef struct stratos_StreamStateC {
    uint64_t stream_hash;
    uint64_t total_in;
    uint64_t total_out;
    uint64_t pledged_size;
    uint32_t flags;
    uint32_t block_size;
    uint32_t dict_id;
    uint32_t frame_seq;
    uint32_t img_w;
    uint32_t img_row_bytes;
    uint32_t img_hdr_len;
    uint8_t profile;
    uint8_t tx_mode;
    uint8_t img_ch;
    uint8_t phase;
} stratos_StreamStateC;
_Static_assert(sizeof(stratos_StreamStateC) == 64, "stratos_StreamStateC size mismatch");

extern uint32_t stratos_abi_version(void);
extern uint32_t stratos_build_tier(void);
extern uint64_t stratos_compress_bound(uint64_t src_len, uint8_t profile_id, uint8_t tx_mode_id, uint32_t flags);
extern uint64_t stratos_compress_bound_ex(uint64_t src_len, uint8_t profile_id, uint8_t tx_mode_id, uint32_t flags, uint32_t block_size, uint8_t fec_k, uint8_t fec_m);
extern int64_t stratos_compress_buf(const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, uint8_t profile_id, uint8_t tx_mode_id, uint32_t flags, uint32_t num_threads);
extern int64_t stratos_compress_ex(const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint8_t profile_id, uint8_t tx_mode_id, uint32_t flags, uint32_t block_size, uint8_t fec_k, uint8_t fec_m, uint32_t num_threads);
extern int64_t stratos_compress_file(const char *in_path, const char *out_path, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint8_t profile_id, uint8_t tx_mode_id, uint32_t flags, uint32_t block_size, uint8_t fec_k, uint8_t fec_m, uint64_t *out_peak_mem);
extern int64_t stratos_decompress_buf(const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, uint32_t num_threads);
extern int64_t stratos_decompress_ex(const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint32_t num_threads);
extern int64_t stratos_decompress_file(const char *in_path, const char *out_path, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint64_t *out_peak_mem);
extern int64_t stratos_dict_train(const uint8_t *samples_concat_ptr, size_t samples_concat_len, const uint64_t *sample_lens_ptr, size_t sample_lens_len, uint64_t max_dict_bytes, uint8_t *dst_dict_ptr, size_t dst_dict_len);
extern int32_t stratos_inspect_frame(const uint8_t *src_ptr, size_t src_len, stratos_FrameInfoC *out_info);
extern int32_t stratos_rs_wide_encode(const uint8_t *data_shards_ptr, size_t data_shards_len, uint8_t *parity_shards_ptr, size_t parity_shards_len, uint32_t k, uint32_t m, uint64_t shard_len, uint32_t num_threads);
extern int32_t stratos_rs_wide_reconstruct(uint8_t *all_shards_ptr, size_t all_shards_len, const uint8_t *present_mask_ptr, size_t present_mask_len, uint32_t k, uint32_t m, uint64_t shard_len, uint32_t num_threads);
extern int64_t stratos_seek_read_buf(const uint8_t *archive_ptr, size_t archive_len, uint64_t offset, uint8_t *dst_ptr, size_t dst_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len);
extern int32_t stratos_select_params(const stratos_LinkHintC *hint, const uint8_t *sample_ptr, size_t sample_len, stratos_SelectedParamsC *out_params);
extern int64_t stratos_stream_dec_frame(stratos_StreamStateC *st, const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint64_t *consumed_out, uint32_t num_threads);
extern int32_t stratos_stream_dec_init(stratos_StreamStateC *st, const uint8_t *hdr32_ptr, size_t hdr32_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len);
extern int64_t stratos_stream_enc_block(stratos_StreamStateC *st, const uint8_t *src_ptr, size_t src_len, uint8_t *dst_ptr, size_t dst_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint32_t num_threads);
extern int64_t stratos_stream_enc_finish(stratos_StreamStateC *st, uint8_t *dst_tail_ptr, size_t dst_tail_len);
extern int64_t stratos_stream_enc_init(stratos_StreamStateC *st, uint8_t *dst_hdr_ptr, size_t dst_hdr_len, const uint8_t *dict_bytes_ptr, size_t dict_bytes_len, uint8_t profile_id, uint32_t flags, uint32_t block_size, uint64_t pledged_size);

extern int32_t blood_last_trap_code(void);
extern const char *blood_last_trap_msg(void);
*/
import "C"

import (
	"fmt"
	"math"
	"unsafe"
)

const (
	Str5HdrBytes       = 32
	Str5MaxBlk         = 8_388_608
	S5rpMaxLen         = 262_144
	UnknownContentSize = math.MaxUint64
)

type Profile uint8

const (
	ProfileAuto         Profile = 0
	ProfileRPC          Profile = 1
	ProfileRPCRatio     Profile = 2
	ProfileFast         Profile = 3
	ProfileBalanced     Profile = 4
	ProfileHigh         Profile = 5
	ProfileStructured   Profile = 6
	ProfileArchivalFast Profile = 7
	ProfileArchivalMax  Profile = 8
	ProfileTurbo        Profile = 9
)

type TxMode uint8

const (
	TxStorage      TxMode = 0
	TxStream       TxMode = 1
	TxRPCCompact   TxMode = 2
	TxPacketResync TxMode = 3
	TxFECGroup     TxMode = 4
)

type Format uint8

const (
	FormatUnknown Format = 0
	FormatSTR5    Format = 1
	FormatS5RP    Format = 2
	FormatS5PK    Format = 3
)

type Flags uint32

const (
	FlagNone           Flags = 0
	FlagWriteSeekTbl   Flags = 1 << 0
	FlagFrameCheck32   Flags = 1 << 1
	FlagStreamDigest   Flags = 1 << 2
	FlagForceStride    Flags = 1 << 5
	FlagLongRange      Flags = 1 << 6
	FlagDefaultStorage Flags = FlagWriteSeekTbl | FlagFrameCheck32 | FlagStreamDigest
)

type BuildTier uint32

const (
	BuildTierCore BuildTier = 1
	BuildTierFull BuildTier = 2
)

type Status int32

const (
	StatusOK                   Status = 0
	StatusNeedMoreInput        Status = 1
	StatusNeedMoreOutput       Status = 2
	StatusStreamEnd            Status = 3
	StatusInvalidArg           Status = -1
	StatusDstTooSmall          Status = -2
	StatusTruncated            Status = -3
	StatusCorruptHeader        Status = -4
	StatusUnsupportedVersion   Status = -5
	StatusCorruptPayload       Status = -6
	StatusChecksumMismatch     Status = -7
	StatusFrameTooLarge        Status = -8
	StatusOutLimitExceeded     Status = -9
	StatusMissingDict          Status = -10
	StatusDictMismatch         Status = -11
	StatusNoSeekTable          Status = -12
	StatusSeekOutOfRange       Status = -13
	StatusFECUnrecoverable     Status = -16
	StatusIOError              Status = -17
	StatusUnsupportedTransform Status = -18
	StatusInternal             Status = -99
)

// APIError is returned when a STRATOS C11 ABI function returns a negative status code.
type APIError struct {
	Code Status
	Op   string
}

func (e *APIError) Error() string {
	return fmt.Sprintf("%s failed with status %d", e.Op, int32(e.Code))
}

// TrapError is returned when the Blood cdylib runtime records a trap.
type TrapError struct {
	Code    int32
	Message string
	Op      string
}

func (e *TrapError) Error() string {
	return fmt.Sprintf("%s trapped in Blood cdylib (code=%d): %s", e.Op, e.Code, e.Message)
}

type FrameInfo struct {
	Format          Format
	Version         uint8
	Profile         Profile
	TxMode          TxMode
	BlockSize       uint32
	DictID          uint32
	HeaderBytes     uint32
	Flags           Flags
	ContentSize     uint64
	HasContentSize  bool
	StreamID        uint64
}

type LinkHint struct {
	LinkMbps        uint32
	LatencyBudgetUs uint32
	LossRatePPM     uint32
	PayloadBytes    uint32
	PreferRatio     bool
}

type SelectedParams struct {
	Profile   Profile
	TxMode    TxMode
	FecGroupK uint8
	FecGroupM uint8
	BlockSize uint32
	Flags     Flags
}

type CompressOptions struct {
	Profile    Profile
	TxMode     TxMode
	Flags      Flags
	BlockSize  uint32
	FecK       uint8
	FecM       uint8
	NumThreads uint32
	Dict       []byte
}

func DefaultCompressOptions() CompressOptions {
	return CompressOptions{
		Profile: ProfileFast,
		TxMode:  TxStorage,
		Flags:   FlagDefaultStorage,
	}
}

func cBytes(b []byte) (*C.uint8_t, C.size_t) {
	if len(b) == 0 {
		return nil, 0
	}
	return (*C.uint8_t)(unsafe.Pointer(&b[0])), C.size_t(len(b))
}

func checkTrap(op string) error {
	code := int32(C.blood_last_trap_code())
	if code != 0 {
		msgPtr := C.blood_last_trap_msg()
		msg := ""
		if msgPtr != nil {
			msg = C.GoString(msgPtr)
		}
		return &TrapError{Code: code, Message: msg, Op: op}
	}
	return nil
}

func checkI64(rc C.int64_t, op string) (int, error) {
	if err := checkTrap(op); err != nil {
		return 0, err
	}
	if rc < 0 {
		return 0, &APIError{Code: Status(rc), Op: op}
	}
	return int(rc), nil
}

func checkI32(rc C.int32_t, op string) error {
	if err := checkTrap(op); err != nil {
		return err
	}
	if rc < 0 {
		return &APIError{Code: Status(rc), Op: op}
	}
	return nil
}

// ABIVersion returns (major, minor) of the loaded STRATOS C11 library (e.g. 1, 3).
func ABIVersion() (uint16, uint16, error) {
	v := uint32(C.stratos_abi_version())
	if err := checkTrap("stratos_abi_version"); err != nil {
		return 0, 0, err
	}
	return uint16(v >> 16), uint16(v & 0xFFFF), nil
}

// GetBuildTier returns BuildTierCore (1) or BuildTierFull (2) for the linked STRATOS library.
func GetBuildTier() (BuildTier, error) {
	t := uint32(C.stratos_build_tier())
	if err := checkTrap("stratos_build_tier"); err != nil {
		return 0, err
	}
	return BuildTier(t), nil
}

// CompressBound returns the exact worst-case compressed size for standard storage calls.
func CompressBound(srcLen uint64, profile Profile, txMode TxMode, flags Flags) (uint64, error) {
	n := uint64(C.stratos_compress_bound(C.uint64_t(srcLen), C.uint8_t(profile), C.uint8_t(txMode), C.uint32_t(flags)))
	if err := checkTrap("stratos_compress_bound"); err != nil {
		return 0, err
	}
	return n, nil
}

// CompressBoundEx returns the exact worst-case compressed size for custom block size & RS FEC.
func CompressBoundEx(srcLen uint64, profile Profile, txMode TxMode, flags Flags, blockSize uint32, fecK, fecM uint8) (uint64, error) {
	n := uint64(C.stratos_compress_bound_ex(
		C.uint64_t(srcLen), C.uint8_t(profile), C.uint8_t(txMode), C.uint32_t(flags),
		C.uint32_t(blockSize), C.uint8_t(fecK), C.uint8_t(fecM),
	))
	if err := checkTrap("stratos_compress_bound_ex"); err != nil {
		return 0, err
	}
	return n, nil
}

// Compress performs one-shot buffer compression with default storage transport.
func Compress(src []byte, profile Profile, flags Flags) ([]byte, error) {
	bound, err := CompressBound(uint64(len(src)), profile, TxStorage, flags)
	if err != nil {
		return nil, err
	}
	if bound < 64 {
		bound = 64
	}
	dst := make([]byte, bound)
	sp, sl := cBytes(src)
	dp, dl := cBytes(dst)
	rc := C.stratos_compress_buf(sp, sl, dp, dl, C.uint8_t(profile), C.uint8_t(TxStorage), C.uint32_t(flags), 0)
	n, err := checkI64(rc, "stratos_compress_buf")
	if err != nil {
		return nil, err
	}
	return dst[:n], nil
}

// CompressEx performs full-featured one-shot compression (dictionaries, custom blocks, S5RP, S5PK FEC).
func CompressEx(src []byte, opts CompressOptions) ([]byte, error) {
	bound, err := CompressBoundEx(uint64(len(src)), opts.Profile, opts.TxMode, opts.Flags, opts.BlockSize, opts.FecK, opts.FecM)
	if err != nil {
		return nil, err
	}
	if bound < 64 {
		bound = 64
	}
	dst := make([]byte, bound)
	sp, sl := cBytes(src)
	dp, dl := cBytes(dst)
	dictP, dictL := cBytes(opts.Dict)
	rc := C.stratos_compress_ex(
		sp, sl, dp, dl, dictP, dictL,
		C.uint8_t(opts.Profile), C.uint8_t(opts.TxMode), C.uint32_t(opts.Flags),
		C.uint32_t(opts.BlockSize), C.uint8_t(opts.FecK), C.uint8_t(opts.FecM),
		C.uint32_t(opts.NumThreads),
	)
	n, err := checkI64(rc, "stratos_compress_ex")
	if err != nil {
		return nil, err
	}
	return dst[:n], nil
}

// InspectFrame inspects STR5 / S5RP / S5PK header metadata without decompressing.
func InspectFrame(src []byte) (FrameInfo, error) {
	var raw C.stratos_FrameInfoC
	sp, sl := cBytes(src)
	rc := C.stratos_inspect_frame(sp, sl, &raw)
	if err := checkI32(rc, "stratos_inspect_frame"); err != nil {
		return FrameInfo{}, err
	}
	csz := uint64(raw.content_size)
	return FrameInfo{
		Format:         Format(raw.format),
		Version:        uint8(raw.version),
		Profile:        Profile(raw.profile),
		TxMode:         TxMode(raw.tx_mode),
		BlockSize:      uint32(raw.block_size),
		DictID:         uint32(raw.dict_id),
		HeaderBytes:    uint32(raw.header_bytes),
		Flags:          Flags(raw.flags),
		ContentSize:    csz,
		HasContentSize: csz != UnknownContentSize,
		StreamID:       uint64(raw.stream_id),
	}, nil
}

// Decompress performs one-shot decompression (auto-detects STR5, S5RP, and S5PK + FEC).
func Decompress(src []byte) ([]byte, error) {
	return DecompressEx(src, nil, 0, 0)
}

// DecompressEx decompresses with optional prefix dictionary, output cap (0 = unlimited), and thread count.
func DecompressEx(src []byte, dict []byte, maxOutput int, numThreads uint32) ([]byte, error) {
	capSz := len(src) * 8
	if capSz < 4096 {
		capSz = 4096
	}
	if info, err := InspectFrame(src); err == nil && info.HasContentSize {
		if maxOutput > 0 && info.ContentSize > uint64(maxOutput) {
			return nil, &APIError{Code: StatusOutLimitExceeded, Op: "stratos_decompress_ex"}
		}
		capSz = int(info.ContentSize)
	} else if maxOutput > 0 && capSz > maxOutput {
		capSz = maxOutput
	}

	sp, sl := cBytes(src)
	dictP, dictL := cBytes(dict)

	for {
		allocSz := capSz
		if allocSz < 1 {
			allocSz = 1
		}
		dst := make([]byte, allocSz)
		var dp *C.uint8_t
		var dl C.size_t
		if capSz > 0 {
			dp = (*C.uint8_t)(unsafe.Pointer(&dst[0]))
			dl = C.size_t(capSz)
		}
		var rc C.int64_t
		if len(dict) == 0 {
			rc = C.stratos_decompress_buf(sp, sl, dp, dl, C.uint32_t(numThreads))
		} else {
			rc = C.stratos_decompress_ex(sp, sl, dp, dl, dictP, dictL, C.uint32_t(numThreads))
		}
		if err := checkTrap("stratos_decompress_ex"); err != nil {
			return nil, err
		}
		if Status(rc) == StatusDstTooSmall {
			next := capSz * 2
			if next < 4096 {
				next = 4096
			}
			if maxOutput > 0 {
				if capSz >= maxOutput {
					return nil, &APIError{Code: StatusDstTooSmall, Op: "stratos_decompress_ex"}
				}
				if next > maxOutput {
					next = maxOutput
				}
			}
			capSz = next
			continue
		}
		n, err := checkI64(rc, "stratos_decompress_ex")
		if err != nil {
			return nil, err
		}
		return dst[:n], nil
	}
}

// SeekRead performs an O(1) STSK random-access read from an archive buffer.
func SeekRead(archive []byte, offset uint64, length int, dict []byte) ([]byte, error) {
	if length <= 0 {
		return []byte{}, nil
	}
	dst := make([]byte, length)
	ap, al := cBytes(archive)
	dp, dl := cBytes(dst)
	dictP, dictL := cBytes(dict)
	rc := C.stratos_seek_read_buf(ap, al, C.uint64_t(offset), dp, dl, dictP, dictL)
	n, err := checkI64(rc, "stratos_seek_read_buf")
	if err != nil {
		return nil, err
	}
	return dst[:n], nil
}

// TrainDict trains a FASTCOVER-class prefix dictionary from sample slices.
func TrainDict(samples [][]byte, maxDictBytes int) ([]byte, error) {
	total := 0
	for _, s := range samples {
		total += len(s)
	}
	concat := make([]byte, 0, total)
	lens := make([]C.uint64_t, len(samples))
	for i, s := range samples {
		concat = append(concat, s...)
		lens[i] = C.uint64_t(len(s))
	}
	dstCap := maxDictBytes
	if dstCap < 64 {
		dstCap = 64
	}
	dst := make([]byte, dstCap)
	cp, cl := cBytes(concat)
	var lp *C.uint64_t
	var ll C.size_t
	if len(lens) > 0 {
		lp = &lens[0]
		ll = C.size_t(len(lens))
	}
	dp, dl := cBytes(dst)
	rc := C.stratos_dict_train(cp, cl, lp, ll, C.uint64_t(maxDictBytes), dp, dl)
	n, err := checkI64(rc, "stratos_dict_train")
	if err != nil {
		return nil, err
	}
	return dst[:n], nil
}

// SelectParams recommends profile, transport mode, block size, and FEC from link hints and a sample.
func SelectParams(hint LinkHint, sample []byte) (SelectedParams, error) {
	pref := C.uint8_t(0)
	if hint.PreferRatio {
		pref = 1
	}
	rawHint := C.stratos_LinkHintC{
		link_mbps:         C.uint32_t(hint.LinkMbps),
		latency_budget_us: C.uint32_t(hint.LatencyBudgetUs),
		loss_rate_ppm:     C.uint32_t(hint.LossRatePPM),
		payload_bytes:     C.uint32_t(hint.PayloadBytes),
		prefer_ratio:      pref,
	}
	var out C.stratos_SelectedParamsC
	sp, sl := cBytes(sample)
	rc := C.stratos_select_params(&rawHint, sp, sl, &out)
	if err := checkI32(rc, "stratos_select_params"); err != nil {
		return SelectedParams{}, err
	}
	return SelectedParams{
		Profile:   Profile(out.profile),
		TxMode:    TxMode(out.tx_mode),
		FecGroupK: uint8(out.fec_group_k),
		FecGroupM: uint8(out.fec_group_m),
		BlockSize: uint32(out.block_size),
		Flags:     Flags(out.flags),
	}, nil
}

// CompressFile streams inPath -> outPath in bounded RAM (<4 MiB DC / <256 KiB RPC+FEC).
// Returns (compressedBytes, peakRamBytes, error).
func CompressFile(inPath, outPath string, opts CompressOptions) (int64, uint64, error) {
	cin := C.CString(inPath)
	defer C.free(unsafe.Pointer(cin))
	cout := C.CString(outPath)
	defer C.free(unsafe.Pointer(cout))
	dictP, dictL := cBytes(opts.Dict)
	var peak C.uint64_t
	rc := C.stratos_compress_file(
		cin, cout, dictP, dictL,
		C.uint8_t(opts.Profile), C.uint8_t(opts.TxMode), C.uint32_t(opts.Flags),
		C.uint32_t(opts.BlockSize), C.uint8_t(opts.FecK), C.uint8_t(opts.FecM),
		&peak,
	)
	n, err := checkI64(rc, "stratos_compress_file")
	if err != nil {
		return 0, uint64(peak), err
	}
	return int64(n), uint64(peak), nil
}

// DecompressFile streams inPath -> outPath in bounded RAM.
// Returns (decompressedBytes, peakRamBytes, error).
func DecompressFile(inPath, outPath string, dict []byte) (int64, uint64, error) {
	cin := C.CString(inPath)
	defer C.free(unsafe.Pointer(cin))
	cout := C.CString(outPath)
	defer C.free(unsafe.Pointer(cout))
	dictP, dictL := cBytes(dict)
	var peak C.uint64_t
	rc := C.stratos_decompress_file(cin, cout, dictP, dictL, &peak)
	n, err := checkI64(rc, "stratos_decompress_file")
	if err != nil {
		return 0, uint64(peak), err
	}
	return int64(n), uint64(peak), nil
}

// StreamEncoder wraps the 64-byte stack-owned stratos_StreamStateC incremental encoder.
type StreamEncoder struct {
	state C.stratos_StreamStateC
}

// NewStreamEncoder initializes an incremental STR5 encoder and returns (encoder, 32-byte header, err).
func NewStreamEncoder(profile Profile, flags Flags, blockSize uint32, pledgedSize uint64, dict []byte) (*StreamEncoder, []byte, error) {
	enc := &StreamEncoder{}
	hdr := make([]byte, Str5HdrBytes)
	hp, hl := cBytes(hdr)
	dictP, dictL := cBytes(dict)
	rc := C.stratos_stream_enc_init(
		&enc.state, hp, hl, dictP, dictL,
		C.uint8_t(profile), C.uint32_t(flags), C.uint32_t(blockSize), C.uint64_t(pledgedSize),
	)
	n, err := checkI64(rc, "stratos_stream_enc_init")
	if err != nil {
		return nil, nil, err
	}
	return enc, hdr[:n], nil
}

// EncodeBlock encodes one uncompressed block into a STR5 wire frame.
func (e *StreamEncoder) EncodeBlock(block []byte, dict []byte, numThreads uint32) ([]byte, error) {
	bsize := int(e.state.block_size)
	if bsize < 4096 {
		bsize = 4096
	}
	nFrames := len(block)/bsize + 1
	dst := make([]byte, len(block)+nFrames*64+65536)
	sp, sl := cBytes(block)
	dp, dl := cBytes(dst)
	dictP, dictL := cBytes(dict)
	rc := C.stratos_stream_enc_block(&e.state, sp, sl, dp, dl, dictP, dictL, C.uint32_t(numThreads))
	n, err := checkI64(rc, "stratos_stream_enc_block")
	if err != nil {
		return nil, err
	}
	return dst[:n], nil
}

// Finish emits the STR5 EOS frame and optional 8-byte stream digest.
func (e *StreamEncoder) Finish() ([]byte, error) {
	tail := make([]byte, 32)
	tp, tl := cBytes(tail)
	rc := C.stratos_stream_enc_finish(&e.state, tp, tl)
	n, err := checkI64(rc, "stratos_stream_enc_finish")
	if err != nil {
		return nil, err
	}
	return tail[:n], nil
}

func (e *StreamEncoder) TotalIn() uint64  { return uint64(e.state.total_in) }
func (e *StreamEncoder) TotalOut() uint64 { return uint64(e.state.total_out) }

// StreamDecoder wraps the 64-byte stack-owned stratos_StreamStateC incremental decoder.
type StreamDecoder struct {
	state C.stratos_StreamStateC
}

// NewStreamDecoder initializes an incremental STR5 decoder from the leading 32-byte header.
func NewStreamDecoder(hdr32 []byte, dict []byte) (*StreamDecoder, error) {
	dec := &StreamDecoder{}
	hp, hl := cBytes(hdr32)
	dictP, dictL := cBytes(dict)
	rc := C.stratos_stream_dec_init(&dec.state, hp, hl, dictP, dictL)
	if err := checkI32(rc, "stratos_stream_dec_init"); err != nil {
		return nil, err
	}
	return dec, nil
}

// DecompressFrame decodes the next STR5 frame.
// Returns (frameBytes, consumedBytes, isStreamEnd, needMoreInput, err).
func (d *StreamDecoder) DecompressFrame(src []byte, dict []byte, numThreads uint32) ([]byte, int, bool, bool, error) {
	capSz := int(d.state.block_size)
	if capSz < 65536 {
		capSz = 65536
	}
	if capSz > Str5MaxBlk {
		capSz = Str5MaxBlk
	}
	dst := make([]byte, capSz)
	var consumed C.uint64_t
	sp, sl := cBytes(src)
	dp, dl := cBytes(dst)
	dictP, dictL := cBytes(dict)
	rc := C.stratos_stream_dec_frame(&d.state, sp, sl, dp, dl, dictP, dictL, &consumed, C.uint32_t(numThreads))
	if err := checkTrap("stratos_stream_dec_frame"); err != nil {
		return nil, 0, false, false, err
	}
	if Status(rc) == StatusTruncated && consumed == 0 {
		needEOS := 16
		if (Flags(d.state.flags) & FlagStreamDigest) != 0 {
			needEOS = 24
		}
		isCompleteEOS := len(src) >= needEOS && src[8] == 0xFF
		if !isCompleteEOS {
			return nil, 0, false, true, nil
		}
	}
	if rc == 0 {
		return nil, int(consumed), true, false, nil
	}
	n, err := checkI64(rc, "stratos_stream_dec_frame")
	if err != nil {
		return nil, 0, false, false, err
	}
	return dst[:n], int(consumed), false, false, nil
}

// RSWideEncode computes M parity shards from K data shards (K + M <= 256).
func RSWideEncode(dataShards []byte, k, m uint32, shardLen uint64, numThreads uint32) ([]byte, error) {
	expected := uint64(k) * shardLen
	if uint64(len(dataShards)) != expected {
		return nil, fmt.Errorf("dataShards len %d != k*shardLen (%d)", len(dataShards), expected)
	}
	parity := make([]byte, uint64(m)*shardLen)
	dp, dl := cBytes(dataShards)
	pp, pl := cBytes(parity)
	rc := C.stratos_rs_wide_encode(dp, dl, pp, pl, C.uint32_t(k), C.uint32_t(m), C.uint64_t(shardLen), C.uint32_t(numThreads))
	if err := checkI32(rc, "stratos_rs_wide_encode"); err != nil {
		return nil, err
	}
	return parity, nil
}

// RSWideReconstruct recovers all erased shards in-place (K + M <= 256).
func RSWideReconstruct(allShards []byte, presentMask []byte, k, m uint32, shardLen uint64, numThreads uint32) error {
	total := uint64(k + m)
	if uint64(len(presentMask)) != total {
		return fmt.Errorf("presentMask len %d != k+m (%d)", len(presentMask), total)
	}
	if uint64(len(allShards)) != total*shardLen {
		return fmt.Errorf("allShards len %d != (k+m)*shardLen (%d)", len(allShards), total*shardLen)
	}
	ap, al := cBytes(allShards)
	mp, ml := cBytes(presentMask)
	rc := C.stratos_rs_wide_reconstruct(ap, al, mp, ml, C.uint32_t(k), C.uint32_t(m), C.uint64_t(shardLen), C.uint32_t(numThreads))
	return checkI32(rc, "stratos_rs_wide_reconstruct")
}
