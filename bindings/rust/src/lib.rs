//! Safe, zero-dependency Rust bindings for **STRATOS** (Pure-Blood C11 ABI v1.3).
//!
//! Exposes all 21 zero-`unsafe` C11 exports from `stratos.dll` / `stratos_core.dll` / `libstratos.so` / `libstratos.dylib`:
//! - One-shot buffer compression/decompression (`compress`, `compress_ex`, `decompress`, `decompress_ex`)
//! - Frame inspection (`inspect_frame`) and O(1) `STSK` random-access range reads (`seek_read`)
//! - FASTCOVER prefix dictionary training (`train_dict`) & link-adaptive parameter selection (`select_params`)
//! - 64-byte stack-owned incremental `STR5` streaming (`StreamEncoder`, `StreamDecoder`)
//! - Bounded-RAM multi-GB file streaming (`compress_file`, `decompress_file`)
//! - Wide-stripe LCH-FFT + FWHT Reed–Solomon erasure coding (`rs_wide_encode`, `rs_wide_reconstruct`)

pub mod io;
pub mod sys;

pub use io::{StratosReader, StratosWriter};

use std::ffi::{CStr, CString};
use std::fmt;
use std::ops::{BitOr, BitOrAssign};
use std::path::Path;
use std::ptr;

pub const STR5_HDR_BYTES: usize = 32;
pub const STR5_MAX_BLK: usize = 8_388_608;
pub const S5RP_MAX_LEN: usize = 262_144;
pub const UNKNOWN_CONTENT_SIZE: u64 = u64::MAX;

#[repr(u8)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Profile {
    Auto = 0,
    Rpc = 1,
    RpcRatio = 2,
    Fast = 3,
    Balanced = 4,
    High = 5,
    Structured = 6,
    ArchivalFast = 7,
    ArchivalMax = 8,
    Turbo = 9,
}

impl Profile {
    pub fn from_raw(v: u8) -> Self {
        match v {
            0 => Self::Auto,
            1 => Self::Rpc,
            2 => Self::RpcRatio,
            3 => Self::Fast,
            4 => Self::Balanced,
            5 => Self::High,
            6 => Self::Structured,
            7 => Self::ArchivalFast,
            8 => Self::ArchivalMax,
            9 => Self::Turbo,
            _ => Self::Auto,
        }
    }
}

#[repr(u8)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum TxMode {
    Storage = 0,
    Stream = 1,
    RpcCompact = 2,
    PacketResync = 3,
    FecGroup = 4,
}

impl TxMode {
    pub fn from_raw(v: u8) -> Self {
        match v {
            0 => Self::Storage,
            1 => Self::Stream,
            2 => Self::RpcCompact,
            3 => Self::PacketResync,
            4 => Self::FecGroup,
            _ => Self::Storage,
        }
    }
}

#[repr(u8)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Format {
    Unknown = 0,
    Str5 = 1,
    S5rp = 2,
    S5pk = 3,
}

impl Format {
    pub fn from_raw(v: u8) -> Self {
        match v {
            1 => Self::Str5,
            2 => Self::S5rp,
            3 => Self::S5pk,
            _ => Self::Unknown,
        }
    }
}

/// Container and codec flags bitmask.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, Default)]
pub struct Flags(pub u32);

impl Flags {
    pub const NONE: Self = Self(0);
    pub const WRITE_SEEK_TBL: Self = Self(1 << 0);
    pub const FRAME_CHECK_32: Self = Self(1 << 1);
    pub const STREAM_DIGEST: Self = Self(1 << 2);
    pub const FORCE_STRIDE: Self = Self(1 << 5);
    pub const LONG_RANGE: Self = Self(1 << 6);
    pub const DEFAULT_STORAGE: Self = Self((1 << 0) | (1 << 1) | (1 << 2));

    pub const fn bits(self) -> u32 {
        self.0
    }

    pub const fn contains(self, other: Self) -> bool {
        (self.0 & other.0) == other.0
    }
}

impl BitOr for Flags {
    type Output = Self;
    fn bitor(self, rhs: Self) -> Self::Output {
        Self(self.0 | rhs.0)
    }
}

impl BitOrAssign for Flags {
    fn bitor_assign(&mut self, rhs: Self) {
        self.0 |= rhs.0;
    }
}

#[repr(u32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum BuildTier {
    Core = 1,
    Full = 2,
}

impl BuildTier {
    pub fn from_raw(v: u32) -> Option<Self> {
        match v {
            1 => Some(Self::Core),
            2 => Some(Self::Full),
            _ => None,
        }
    }
}

#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Status {
    Ok = 0,
    NeedMoreInput = 1,
    NeedMoreOutput = 2,
    StreamEnd = 3,
    InvalidArg = -1,
    DstTooSmall = -2,
    Truncated = -3,
    CorruptHeader = -4,
    UnsupportedVersion = -5,
    CorruptPayload = -6,
    ChecksumMismatch = -7,
    FrameTooLarge = -8,
    OutLimitExceeded = -9,
    MissingDict = -10,
    DictMismatch = -11,
    NoSeekTable = -12,
    SeekOutOfRange = -13,
    FecUnrecoverable = -16,
    IoError = -17,
    UnsupportedTransform = -18,
    Internal = -99,
}

impl Status {
    pub fn from_raw(code: i32) -> Option<Self> {
        Some(match code {
            0 => Self::Ok,
            1 => Self::NeedMoreInput,
            2 => Self::NeedMoreOutput,
            3 => Self::StreamEnd,
            -1 => Self::InvalidArg,
            -2 => Self::DstTooSmall,
            -3 => Self::Truncated,
            -4 => Self::CorruptHeader,
            -5 => Self::UnsupportedVersion,
            -6 => Self::CorruptPayload,
            -7 => Self::ChecksumMismatch,
            -8 => Self::FrameTooLarge,
            -9 => Self::OutLimitExceeded,
            -10 => Self::MissingDict,
            -11 => Self::DictMismatch,
            -12 => Self::NoSeekTable,
            -13 => Self::SeekOutOfRange,
            -16 => Self::FecUnrecoverable,
            -17 => Self::IoError,
            -18 => Self::UnsupportedTransform,
            -99 => Self::Internal,
            _ => return None,
        })
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum StratosError {
    Api {
        status: Option<Status>,
        code: i64,
        op: &'static str,
    },
    Trap {
        code: i32,
        message: String,
        op: &'static str,
    },
    InvalidInput(String),
}

impl StratosError {
    pub fn status(&self) -> Option<Status> {
        match self {
            Self::Api { status, .. } => *status,
            _ => None,
        }
    }
}

impl fmt::Display for StratosError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Api { status, code, op } => match status {
                Some(s) => write!(f, "{op} failed with {s:?} ({code})"),
                None => write!(f, "{op} failed with status code {code}"),
            },
            Self::Trap { code, message, op } => {
                write!(f, "{op} trapped in Blood cdylib (code={code}): {message}")
            }
            Self::InvalidInput(msg) => write!(f, "invalid input: {msg}"),
        }
    }
}

impl std::error::Error for StratosError {}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FrameInfo {
    pub format: Format,
    pub version: u8,
    pub profile: Profile,
    pub tx_mode: TxMode,
    pub block_size: u32,
    pub dict_id: u32,
    pub header_bytes: u32,
    pub flags: Flags,
    pub content_size: Option<u64>,
    pub stream_id: u64,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LinkHint {
    pub link_mbps: u32,
    pub latency_budget_us: u32,
    pub loss_rate_ppm: u32,
    pub payload_bytes: u32,
    pub prefer_ratio: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectedParams {
    pub profile: Profile,
    pub tx_mode: TxMode,
    pub fec_group_k: u8,
    pub fec_group_m: u8,
    pub block_size: u32,
    pub flags: Flags,
}

#[derive(Debug, Clone, Copy)]
pub struct CompressOptions<'a> {
    pub profile: Profile,
    pub tx_mode: TxMode,
    pub flags: Flags,
    pub block_size: u32,
    pub fec_k: u8,
    pub fec_m: u8,
    pub num_threads: u32,
    pub dict: Option<&'a [u8]>,
}

impl Default for CompressOptions<'_> {
    fn default() -> Self {
        Self {
            profile: Profile::Fast,
            tx_mode: TxMode::Storage,
            flags: Flags::DEFAULT_STORAGE,
            block_size: 0,
            fec_k: 0,
            fec_m: 0,
            num_threads: 0,
            dict: None,
        }
    }
}

#[inline]
fn slice_ptr(s: &[u8]) -> (*const u8, usize) {
    if s.is_empty() {
        (ptr::null(), 0)
    } else {
        (s.as_ptr(), s.len())
    }
}

#[inline]
fn opt_slice_ptr(s: Option<&[u8]>) -> (*const u8, usize) {
    match s {
        Some(b) if !b.is_empty() => (b.as_ptr(), b.len()),
        _ => (ptr::null(), 0),
    }
}

#[inline]
fn check_trap(op: &'static str) -> Result<(), StratosError> {
    let code = unsafe { sys::blood_last_trap_code() };
    if code != 0 {
        let msg_ptr = unsafe { sys::blood_last_trap_msg() };
        let message = if msg_ptr.is_null() {
            String::new()
        } else {
            unsafe { CStr::from_ptr(msg_ptr) }
                .to_string_lossy()
                .into_owned()
        };
        return Err(StratosError::Trap { code, message, op });
    }
    Ok(())
}

#[inline]
fn check_i64(rc: i64, op: &'static str) -> Result<usize, StratosError> {
    check_trap(op)?;
    if rc < 0 {
        return Err(StratosError::Api {
            status: Status::from_raw(rc as i32),
            code: rc,
            op,
        });
    }
    Ok(rc as usize)
}

#[inline]
fn check_i32(rc: i32, op: &'static str) -> Result<(), StratosError> {
    check_trap(op)?;
    if rc < 0 {
        return Err(StratosError::Api {
            status: Status::from_raw(rc),
            code: rc as i64,
            op,
        });
    }
    Ok(())
}

fn path_to_cstring(p: &Path) -> Result<CString, StratosError> {
    let s = p
        .to_str()
        .ok_or_else(|| StratosError::InvalidInput("path is not valid UTF-8".to_string()))?;
    CString::new(s)
        .map_err(|_| StratosError::InvalidInput("path contains interior NUL byte".to_string()))
}

/// Returns `(major, minor)` of the loaded STRATOS C11 ABI (e.g. `(1, 3)`).
pub fn abi_version() -> Result<(u16, u16), StratosError> {
    let packed = unsafe { sys::stratos_abi_version() };
    check_trap("stratos_abi_version")?;
    Ok(((packed >> 16) as u16, (packed & 0xFFFF) as u16))
}

/// Returns the linked STRATOS build tier (`BuildTier::Core` or `BuildTier::Full`).
pub fn build_tier() -> Result<BuildTier, StratosError> {
    let raw = unsafe { sys::stratos_build_tier() };
    check_trap("stratos_build_tier")?;
    BuildTier::from_raw(raw).ok_or_else(|| StratosError::InvalidInput(format!("unknown build tier {raw}")))
}

/// Exact worst-case compressed buffer size for standard one-shot compression.
pub fn compress_bound(src_len: u64, profile: Profile, tx_mode: TxMode, flags: Flags) -> Result<u64, StratosError> {
    let n = unsafe { sys::stratos_compress_bound(src_len, profile as u8, tx_mode as u8, flags.bits()) };
    check_trap("stratos_compress_bound")?;
    Ok(n)
}

/// Exact worst-case compressed buffer size with custom `block_size` and `RS(fec_k, fec_m)` FEC.
pub fn compress_bound_ex(
    src_len: u64,
    profile: Profile,
    tx_mode: TxMode,
    flags: Flags,
    block_size: u32,
    fec_k: u8,
    fec_m: u8,
) -> Result<u64, StratosError> {
    let n = unsafe {
        sys::stratos_compress_bound_ex(
            src_len,
            profile as u8,
            tx_mode as u8,
            flags.bits(),
            block_size,
            fec_k,
            fec_m,
        )
    };
    check_trap("stratos_compress_bound_ex")?;
    Ok(n)
}

/// One-shot buffer compression into a caller-provided slice (zero heap allocation).
pub fn compress_into(
    src: &[u8],
    dst: &mut [u8],
    profile: Profile,
    flags: Flags,
) -> Result<usize, StratosError> {
    let (sp, sl) = slice_ptr(src);
    let (dp, dl) = if dst.is_empty() {
        (ptr::null_mut(), 0)
    } else {
        (dst.as_mut_ptr(), dst.len())
    };
    let rc = unsafe {
        sys::stratos_compress_buf(
            sp,
            sl,
            dp,
            dl,
            profile as u8,
            TxMode::Storage as u8,
            flags.bits(),
            0,
        )
    };
    check_i64(rc, "stratos_compress_buf")
}

/// One-shot decompression into a caller-provided slice (zero heap allocation).
pub fn decompress_into(
    src: &[u8],
    dst: &mut [u8],
    dict: Option<&[u8]>,
    num_threads: u32,
) -> Result<usize, StratosError> {
    let (sp, sl) = slice_ptr(src);
    let (dp, dl) = if dst.is_empty() {
        (ptr::null_mut(), 0)
    } else {
        (dst.as_mut_ptr(), dst.len())
    };
    let (dict_p, dict_l) = opt_slice_ptr(dict);
    let rc = if dict.is_none() {
        unsafe { sys::stratos_decompress_buf(sp, sl, dp, dl, num_threads) }
    } else {
        unsafe { sys::stratos_decompress_ex(sp, sl, dp, dl, dict_p, dict_l, num_threads) }
    };
    check_i64(rc, "stratos_decompress_ex")
}

/// One-shot buffer compression with default storage options.
pub fn compress(src: &[u8], profile: Profile, flags: Flags) -> Result<Vec<u8>, StratosError> {
    let bound = compress_bound(src.len() as u64, profile, TxMode::Storage, flags)? as usize;
    let mut dst = vec![0u8; bound.max(64)];
    let (sp, sl) = slice_ptr(src);
    let rc = unsafe {
        sys::stratos_compress_buf(
            sp,
            sl,
            dst.as_mut_ptr(),
            dst.len(),
            profile as u8,
            TxMode::Storage as u8,
            flags.bits(),
            0,
        )
    };
    let written = check_i64(rc, "stratos_compress_buf")?;
    dst.truncate(written);
    Ok(dst)
}

/// Full-featured one-shot compression supporting dictionaries, custom block sizes, `S5RP`, and `S5PK` `RS(K, M)` FEC.
pub fn compress_ex(src: &[u8], opts: &CompressOptions<'_>) -> Result<Vec<u8>, StratosError> {
    let bound = compress_bound_ex(
        src.len() as u64,
        opts.profile,
        opts.tx_mode,
        opts.flags,
        opts.block_size,
        opts.fec_k,
        opts.fec_m,
    )? as usize;
    let mut dst = vec![0u8; bound.max(64)];
    let (sp, sl) = slice_ptr(src);
    let (dp, dl) = opt_slice_ptr(opts.dict);
    let rc = unsafe {
        sys::stratos_compress_ex(
            sp,
            sl,
            dst.as_mut_ptr(),
            dst.len(),
            dp,
            dl,
            opts.profile as u8,
            opts.tx_mode as u8,
            opts.flags.bits(),
            opts.block_size,
            opts.fec_k,
            opts.fec_m,
            opts.num_threads,
        )
    };
    let written = check_i64(rc, "stratos_compress_ex")?;
    dst.truncate(written);
    Ok(dst)
}

/// Inspect frame/stream header metadata without decompressing payload bytes.
pub fn inspect_frame(src: &[u8]) -> Result<FrameInfo, StratosError> {
    let mut raw = sys::FrameInfoC::default();
    let (sp, sl) = slice_ptr(src);
    let rc = unsafe { sys::stratos_inspect_frame(sp, sl, &mut raw) };
    check_i32(rc, "stratos_inspect_frame")?;
    Ok(FrameInfo {
        format: Format::from_raw(raw.format),
        version: raw.version,
        profile: Profile::from_raw(raw.profile),
        tx_mode: TxMode::from_raw(raw.tx_mode),
        block_size: raw.block_size,
        dict_id: raw.dict_id,
        header_bytes: raw.header_bytes,
        flags: Flags(raw.flags),
        content_size: if raw.content_size == UNKNOWN_CONTENT_SIZE {
            None
        } else {
            Some(raw.content_size)
        },
        stream_id: raw.stream_id,
    })
}

/// One-shot decompression (auto-detects `STR5`, `S5RP`, and `S5PK` + FEC).
pub fn decompress(src: &[u8]) -> Result<Vec<u8>, StratosError> {
    decompress_ex(src, None, None, 0)
}

/// Full-featured one-shot decompression with optional prefix dictionary and output limit.
pub fn decompress_ex(
    src: &[u8],
    dict: Option<&[u8]>,
    max_output: Option<usize>,
    num_threads: u32,
) -> Result<Vec<u8>, StratosError> {
    let info = inspect_frame(src).ok();
    let mut cap = match (info.and_then(|i| i.content_size), max_output) {
        (Some(sz), Some(lim)) => {
            if sz as usize > lim {
                return Err(StratosError::Api {
                    status: Some(Status::OutLimitExceeded),
                    code: Status::OutLimitExceeded as i64,
                    op: "stratos_decompress_ex",
                });
            }
            sz as usize
        }
        (Some(sz), None) => sz as usize,
        (None, Some(lim)) => lim.min(src.len().saturating_mul(8).max(4096)),
        (None, None) => src.len().saturating_mul(8).max(4096),
    };

    let (sp, sl) = slice_ptr(src);
    let (dp, dl) = opt_slice_ptr(dict);

    loop {
        let alloc_len = cap.max(1);
        let mut dst = vec![0u8; alloc_len];
        let dst_len = if cap == 0 { 0 } else { dst.len() };
        let dst_ptr = if dst_len == 0 {
            ptr::null_mut()
        } else {
            dst.as_mut_ptr()
        };
        let rc = if dict.is_none() {
            unsafe { sys::stratos_decompress_buf(sp, sl, dst_ptr, dst_len, num_threads) }
        } else {
            unsafe { sys::stratos_decompress_ex(sp, sl, dst_ptr, dst_len, dp, dl, num_threads) }
        };
        check_trap("stratos_decompress_ex")?;
        if rc == Status::DstTooSmall as i64 {
            let next = cap.saturating_mul(2).max(4096);
            if let Some(lim) = max_output {
                if cap >= lim {
                    return Err(StratosError::Api {
                        status: Some(Status::DstTooSmall),
                        code: rc,
                        op: "stratos_decompress_ex",
                    });
                }
                cap = next.min(lim);
            } else {
                cap = next;
            }
            continue;
        }
        let written = check_i64(rc, "stratos_decompress_ex")?;
        dst.truncate(written);
        return Ok(dst);
    }
}

/// O(1) `STSK` seek-table random-access range read without decompressing the full archive.
pub fn seek_read(
    archive: &[u8],
    offset: u64,
    length: usize,
    dict: Option<&[u8]>,
) -> Result<Vec<u8>, StratosError> {
    if length == 0 {
        return Ok(Vec::new());
    }
    let mut dst = vec![0u8; length];
    let (ap, al) = slice_ptr(archive);
    let (dp, dl) = opt_slice_ptr(dict);
    let rc = unsafe {
        sys::stratos_seek_read_buf(ap, al, offset, dst.as_mut_ptr(), dst.len(), dp, dl)
    };
    let written = check_i64(rc, "stratos_seek_read_buf")?;
    dst.truncate(written);
    Ok(dst)
}

/// Train a FASTCOVER-class prefix dictionary from sample slices.
pub fn train_dict(samples: &[&[u8]], max_dict_bytes: usize) -> Result<Vec<u8>, StratosError> {
    let total: usize = samples.iter().map(|s| s.len()).sum();
    let mut concat = Vec::with_capacity(total);
    let mut lens = Vec::with_capacity(samples.len());
    for s in samples {
        concat.extend_from_slice(s);
        lens.push(s.len() as u64);
    }
    let mut dst = vec![0u8; max_dict_bytes.max(64)];
    let (cp, cl) = slice_ptr(&concat);
    let (lp, ll) = if lens.is_empty() {
        (ptr::null(), 0)
    } else {
        (lens.as_ptr(), lens.len())
    };
    let rc = unsafe {
        sys::stratos_dict_train(
            cp,
            cl,
            lp,
            ll,
            max_dict_bytes as u64,
            dst.as_mut_ptr(),
            dst.len(),
        )
    };
    let written = check_i64(rc, "stratos_dict_train")?;
    dst.truncate(written);
    Ok(dst)
}

/// Select recommended profile, transport mode, block size, and FEC parameters from link hints and a data sample.
pub fn select_params(hint: &LinkHint, sample: &[u8]) -> Result<SelectedParams, StratosError> {
    let raw_hint = sys::LinkHintC {
        link_mbps: hint.link_mbps,
        latency_budget_us: hint.latency_budget_us,
        loss_rate_ppm: hint.loss_rate_ppm,
        payload_bytes: hint.payload_bytes,
        prefer_ratio: u8::from(hint.prefer_ratio),
        pad0: 0,
        pad1: 0,
        pad2: 0,
    };
    let mut out = sys::SelectedParamsC::default();
    let (sp, sl) = slice_ptr(sample);
    let rc = unsafe { sys::stratos_select_params(&raw_hint, sp, sl, &mut out) };
    check_i32(rc, "stratos_select_params")?;
    Ok(SelectedParams {
        profile: Profile::from_raw(out.profile),
        tx_mode: TxMode::from_raw(out.tx_mode),
        fec_group_k: out.fec_group_k,
        fec_group_m: out.fec_group_m,
        block_size: out.block_size,
        flags: Flags(out.flags),
    })
}

/// Bounded-RAM file-to-file compression (`<4 MiB` DC, `<256 KiB` RPC+FEC). Returns `(compressed_bytes, peak_ram_bytes)`.
pub fn compress_file(
    in_path: impl AsRef<Path>,
    out_path: impl AsRef<Path>,
    opts: &CompressOptions<'_>,
) -> Result<(u64, u64), StratosError> {
    let cin = path_to_cstring(in_path.as_ref())?;
    let cout = path_to_cstring(out_path.as_ref())?;
    let (dp, dl) = opt_slice_ptr(opts.dict);
    let mut peak_ram: u64 = 0;
    let rc = unsafe {
        sys::stratos_compress_file(
            cin.as_ptr(),
            cout.as_ptr(),
            dp,
            dl,
            opts.profile as u8,
            opts.tx_mode as u8,
            opts.flags.bits(),
            opts.block_size,
            opts.fec_k,
            opts.fec_m,
            &mut peak_ram,
        )
    };
    let written = check_i64(rc, "stratos_compress_file")? as u64;
    Ok((written, peak_ram))
}

/// Bounded-RAM file-to-file decompression. Returns `(decompressed_bytes, peak_ram_bytes)`.
pub fn decompress_file(
    in_path: impl AsRef<Path>,
    out_path: impl AsRef<Path>,
    dict: Option<&[u8]>,
) -> Result<(u64, u64), StratosError> {
    let cin = path_to_cstring(in_path.as_ref())?;
    let cout = path_to_cstring(out_path.as_ref())?;
    let (dp, dl) = opt_slice_ptr(dict);
    let mut peak_ram: u64 = 0;
    let rc = unsafe {
        sys::stratos_decompress_file(cin.as_ptr(), cout.as_ptr(), dp, dl, &mut peak_ram)
    };
    let written = check_i64(rc, "stratos_decompress_file")? as u64;
    Ok((written, peak_ram))
}

/// 64-byte stack-owned incremental `STR5` stream encoder (zero heap handles, async/socket-safe).
pub struct StreamEncoder {
    state: sys::StreamStateC,
}

impl StreamEncoder {
    /// Initialize a new incremental `STR5` encoder and return `(encoder, header_32_bytes)`.
    pub fn new(
        profile: Profile,
        flags: Flags,
        block_size: u32,
        pledged_size: Option<u64>,
        dict: Option<&[u8]>,
    ) -> Result<(Self, Vec<u8>), StratosError> {
        let mut state = sys::StreamStateC::default();
        let mut hdr = vec![0u8; STR5_HDR_BYTES];
        let (dp, dl) = opt_slice_ptr(dict);
        let rc = unsafe {
            sys::stratos_stream_enc_init(
                &mut state,
                hdr.as_mut_ptr(),
                hdr.len(),
                dp,
                dl,
                profile as u8,
                flags.bits(),
                block_size,
                pledged_size.unwrap_or(UNKNOWN_CONTENT_SIZE),
            )
        };
        let n = check_i64(rc, "stratos_stream_enc_init")?;
        hdr.truncate(n);
        Ok((Self { state }, hdr))
    }

    /// Encode one uncompressed block into a `STR5` wire frame.
    pub fn encode_block(
        &mut self,
        block: &[u8],
        dict: Option<&[u8]>,
        num_threads: u32,
    ) -> Result<Vec<u8>, StratosError> {
        let bsize = (self.state.block_size as usize).max(4096);
        let n_frames = (block.len() / bsize).saturating_add(1);
        let cap = block.len().saturating_add(n_frames.saturating_mul(64)).saturating_add(65_536);
        let mut dst = vec![0u8; cap];
        let (sp, sl) = slice_ptr(block);
        let (dp, dl) = opt_slice_ptr(dict);
        let rc = unsafe {
            sys::stratos_stream_enc_block(
                &mut self.state,
                sp,
                sl,
                dst.as_mut_ptr(),
                dst.len(),
                dp,
                dl,
                num_threads,
            )
        };
        let n = check_i64(rc, "stratos_stream_enc_block")?;
        dst.truncate(n);
        Ok(dst)
    }

    /// Emit the `STR5` EOS marker and optional 8-byte order-independent stream digest.
    pub fn finish(&mut self) -> Result<Vec<u8>, StratosError> {
        let mut tail = vec![0u8; 32];
        let rc = unsafe {
            sys::stratos_stream_enc_finish(&mut self.state, tail.as_mut_ptr(), tail.len())
        };
        let n = check_i64(rc, "stratos_stream_enc_finish")?;
        tail.truncate(n);
        Ok(tail)
    }

    pub fn block_size(&self) -> u32 {
        self.state.block_size
    }

    pub fn total_in(&self) -> u64 {
        self.state.total_in
    }

    pub fn total_out(&self) -> u64 {
        self.state.total_out
    }
}

/// Outcome of one incremental `StreamDecoder::decompress_frame` step.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum FrameStep {
    Frame { data: Vec<u8>, consumed: usize },
    NeedMoreInput,
    StreamEnd { consumed: usize },
}

/// 64-byte stack-owned incremental `STR5` stream decoder.
pub struct StreamDecoder {
    state: sys::StreamStateC,
}

impl StreamDecoder {
    /// Initialize from the leading 32-byte `STR5` stream header.
    pub fn new(hdr32: &[u8], dict: Option<&[u8]>) -> Result<Self, StratosError> {
        let mut state = sys::StreamStateC::default();
        let (hp, hl) = slice_ptr(hdr32);
        let (dp, dl) = opt_slice_ptr(dict);
        let rc = unsafe { sys::stratos_stream_dec_init(&mut state, hp, hl, dp, dl) };
        check_i32(rc, "stratos_stream_dec_init")?;
        Ok(Self { state })
    }

    /// Decode the next frame (or EOS + digest) from `src`.
    pub fn decompress_frame(
        &mut self,
        src: &[u8],
        dict: Option<&[u8]>,
        num_threads: u32,
    ) -> Result<FrameStep, StratosError> {
        let cap = (self.state.block_size as usize).clamp(65_536, STR5_MAX_BLK);
        let mut dst = vec![0u8; cap];
        let mut consumed: u64 = 0;
        let (sp, sl) = slice_ptr(src);
        let (dp, dl) = opt_slice_ptr(dict);
        let rc = unsafe {
            sys::stratos_stream_dec_frame(
                &mut self.state,
                sp,
                sl,
                dst.as_mut_ptr(),
                dst.len(),
                dp,
                dl,
                &mut consumed,
                num_threads,
            )
        };
        check_trap("stratos_stream_dec_frame")?;
        if rc == Status::Truncated as i64 && consumed == 0 {
            let need_eos = if (self.state.flags & Flags::STREAM_DIGEST.bits()) != 0 {
                24
            } else {
                16
            };
            let is_complete_eos = src.len() >= need_eos && src[8] == 0xFF;
            if !is_complete_eos {
                return Ok(FrameStep::NeedMoreInput);
            }
        }
        if rc == 0 {
            return Ok(FrameStep::StreamEnd {
                consumed: consumed as usize,
            });
        }
        let written = check_i64(rc, "stratos_stream_dec_frame")?;
        dst.truncate(written);
        Ok(FrameStep::Frame {
            data: dst,
            consumed: consumed as usize,
        })
    }

    pub fn block_size(&self) -> u32 {
        self.state.block_size
    }

    pub fn total_out(&self) -> u64 {
        self.state.total_out
    }
}

/// Wide-stripe LCH-FFT + FWHT Reed–Solomon erasure encode (`K + M <= 256`).
pub fn rs_wide_encode(
    data_shards: &[u8],
    k: u32,
    m: u32,
    shard_len: u64,
    num_threads: u32,
) -> Result<Vec<u8>, StratosError> {
    let expected = (k as u64)
        .checked_mul(shard_len)
        .ok_or_else(|| StratosError::InvalidInput("k * shard_len overflow".to_string()))?
        as usize;
    if data_shards.len() != expected {
        return Err(StratosError::InvalidInput(format!(
            "data_shards length {} != k * shard_len ({expected})",
            data_shards.len()
        )));
    }
    let parity_len = (m as u64)
        .checked_mul(shard_len)
        .ok_or_else(|| StratosError::InvalidInput("m * shard_len overflow".to_string()))?
        as usize;
    let mut parity = vec![0u8; parity_len];
    let (dp, dl) = slice_ptr(data_shards);
    let (pp, pl) = if parity.is_empty() {
        (ptr::null_mut(), 0)
    } else {
        (parity.as_mut_ptr(), parity.len())
    };
    let rc = unsafe { sys::stratos_rs_wide_encode(dp, dl, pp, pl, k, m, shard_len, num_threads) };
    check_i32(rc, "stratos_rs_wide_encode")?;
    Ok(parity)
}

/// Wide-stripe LCH-FFT + FWHT Reed–Solomon in-place erasure reconstruction (`K + M <= 256`).
pub fn rs_wide_reconstruct(
    all_shards: &mut [u8],
    present_mask: &[u8],
    k: u32,
    m: u32,
    shard_len: u64,
    num_threads: u32,
) -> Result<(), StratosError> {
    let total_shards = (k + m) as usize;
    if present_mask.len() != total_shards {
        return Err(StratosError::InvalidInput(format!(
            "present_mask length {} != k + m ({total_shards})",
            present_mask.len()
        )));
    }
    let expected = (total_shards as u64)
        .checked_mul(shard_len)
        .ok_or_else(|| StratosError::InvalidInput("(k+m) * shard_len overflow".to_string()))?
        as usize;
    if all_shards.len() != expected {
        return Err(StratosError::InvalidInput(format!(
            "all_shards length {} != (k + m) * shard_len ({expected})",
            all_shards.len()
        )));
    }
    let (ap, al) = if all_shards.is_empty() {
        (ptr::null_mut(), 0)
    } else {
        (all_shards.as_mut_ptr(), all_shards.len())
    };
    let (mp, ml) = slice_ptr(present_mask);
    let rc =
        unsafe { sys::stratos_rs_wide_reconstruct(ap, al, mp, ml, k, m, shard_len, num_threads) };
    check_i32(rc, "stratos_rs_wide_reconstruct")
}
