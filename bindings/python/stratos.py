"""Zero-dependency Python 3 ctypes bindings for STRATOS (Pure-Blood C11 ABI v1.3).

Exposes all 21 zero-``unsafe`` C11 exports from ``stratos.dll`` / ``stratos_core.dll`` / ``libstratos.so`` /
``libstratos.dylib``:

- One-shot buffers (``compress``, ``decompress``, ``compress_bound``, ``inspect_frame``)
- O(1) ``STSK`` random-access range reads (``seek_read``)
- FASTCOVER prefix dictionary training (``train_dict``)
- Network / latency adaptive parameter selection (``select_params``)
- 64-byte stack-owned incremental ``STR5`` streaming (``StreamEncoder``, ``StreamDecoder``)
- Bounded-RAM multi-GB file-to-file streaming (``compress_file``, ``decompress_file``)
- Wide-stripe LCH-FFT + FWHT Reed-Solomon erasure coding (``rs_wide_encode``, ``rs_wide_reconstruct``)

Library discovery order:
1. Explicit ``lib_path`` passed to :class:`StratosLibrary` or :func:`load_library`.
2. ``STRATOS_LIB`` environment variable.
3. Sibling / repository ``build/`` directory (``stratos.dll``, ``stratos_blood.dll``,
   ``libstratos.so``, ``libstratos_blood.so``, ``libstratos.dylib``, ``libstratos_blood.dylib``).
4. System dynamic linker search path.
"""

from __future__ import annotations

import ctypes
import os
import platform
from dataclasses import dataclass
from enum import IntEnum, IntFlag
from pathlib import Path
from typing import Iterable, Optional, Sequence, Tuple, Union

BytesLike = Union[bytes, bytearray, memoryview]
PathLike = Union[str, os.PathLike]

STR5_HDR_BYTES = 32
STR5_MAX_BLK = 8_388_608
S5RP_MAX_LEN = 262_144
UNKNOWN_CONTENT_SIZE = (1 << 64) - 1


class Profile(IntEnum):
    AUTO = 0
    RPC = 1
    RPC_RATIO = 2
    FAST = 3
    BALANCED = 4
    HIGH = 5
    STRUCTURED = 6
    ARCHIVAL_FAST = 7
    ARCHIVAL_MAX = 8
    TURBO = 9


class TxMode(IntEnum):
    STORAGE = 0
    STREAM = 1
    RPC_COMPACT = 2
    PACKET_RESYNC = 3
    FEC_GROUP = 4


class Format(IntEnum):
    UNKNOWN = 0
    STR5 = 1
    S5RP = 2
    S5PK = 3


class Flag(IntFlag):
    NONE = 0
    WRITE_SEEK_TBL = 1 << 0
    FRAME_CHECK_32 = 1 << 1
    STREAM_DIGEST = 1 << 2
    FORCE_STRIDE = 1 << 5
    LONG_RANGE = 1 << 6
    DEFAULT_STORAGE = WRITE_SEEK_TBL | FRAME_CHECK_32 | STREAM_DIGEST


class BuildTier(IntEnum):
    CORE = 1
    FULL = 2


class Status(IntEnum):
    OK = 0
    NEED_MORE_INPUT = 1
    NEED_MORE_OUTPUT = 2
    STREAM_END = 3
    INVALID_ARG = -1
    DST_TOO_SMALL = -2
    TRUNCATED = -3
    CORRUPT_HEADER = -4
    UNSUPPORTED_VERSION = -5
    CORRUPT_PAYLOAD = -6
    CHECKSUM_MISMATCH = -7
    FRAME_TOO_LARGE = -8
    OUT_LIMIT_EXCEEDED = -9
    MISSING_DICT = -10
    DICT_MISMATCH = -11
    NO_SEEK_TABLE = -12
    SEEK_OUT_OF_RANGE = -13
    FEC_UNRECOVERABLE = -16
    IO_ERROR = -17
    UNSUPPORTED_TRANSFORM = -18
    INTERNAL = -99


_STATUS_NAMES = {s.value: s.name for s in Status}


class StratosError(RuntimeError):
    """Raised when a STRATOS C11 ABI call returns a negative status code."""

    def __init__(self, code: int, operation: str = "stratos"):
        self.code = int(code)
        self.status = Status(self.code) if self.code in _STATUS_NAMES else None
        name = _STATUS_NAMES.get(self.code, f"UNKNOWN({self.code})")
        super().__init__(f"{operation} failed with {name} ({self.code})")


class NeedMoreInputError(StratosError):
    """Raised by StreamDecoder.decompress_frame when more compressed input bytes are required."""


class StratosTrapError(RuntimeError):
    """Raised when the Blood cdylib runtime records a trap (returned 0 sentinel)."""

    def __init__(self, trap_code: int, message: str, operation: str = "stratos"):
        self.trap_code = int(trap_code)
        self.message = message
        super().__init__(f"{operation} trapped in cdylib (code={self.trap_code}): {message}")


class _FrameInfoC(ctypes.Structure):
    _fields_ = [
        ("format", ctypes.c_uint8),
        ("version", ctypes.c_uint8),
        ("profile", ctypes.c_uint8),
        ("tx_mode", ctypes.c_uint8),
        ("block_size", ctypes.c_uint32),
        ("dict_id", ctypes.c_uint32),
        ("header_bytes", ctypes.c_uint32),
        ("flags", ctypes.c_uint32),
        ("reserved", ctypes.c_uint32),
        ("content_size", ctypes.c_uint64),
        ("stream_id", ctypes.c_uint64),
    ]


class _LinkHintC(ctypes.Structure):
    _fields_ = [
        ("link_mbps", ctypes.c_uint32),
        ("latency_budget_us", ctypes.c_uint32),
        ("loss_rate_ppm", ctypes.c_uint32),
        ("payload_bytes", ctypes.c_uint32),
        ("prefer_ratio", ctypes.c_uint8),
        ("pad0", ctypes.c_uint8),
        ("pad1", ctypes.c_uint8),
        ("pad2", ctypes.c_uint8),
    ]


class _SelectedParamsC(ctypes.Structure):
    _fields_ = [
        ("profile", ctypes.c_uint8),
        ("tx_mode", ctypes.c_uint8),
        ("fec_group_k", ctypes.c_uint8),
        ("fec_group_m", ctypes.c_uint8),
        ("block_size", ctypes.c_uint32),
        ("flags", ctypes.c_uint32),
    ]


class _StreamStateC(ctypes.Structure):
    _fields_ = [
        ("stream_hash", ctypes.c_uint64),
        ("total_in", ctypes.c_uint64),
        ("total_out", ctypes.c_uint64),
        ("pledged_size", ctypes.c_uint64),
        ("flags", ctypes.c_uint32),
        ("block_size", ctypes.c_uint32),
        ("dict_id", ctypes.c_uint32),
        ("frame_seq", ctypes.c_uint32),
        ("img_w", ctypes.c_uint32),
        ("img_row_bytes", ctypes.c_uint32),
        ("img_hdr_len", ctypes.c_uint32),
        ("profile", ctypes.c_uint8),
        ("tx_mode", ctypes.c_uint8),
        ("img_ch", ctypes.c_uint8),
        ("phase", ctypes.c_uint8),
    ]


assert ctypes.sizeof(_FrameInfoC) == 40
assert ctypes.sizeof(_LinkHintC) == 20
assert ctypes.sizeof(_SelectedParamsC) == 12
assert ctypes.sizeof(_StreamStateC) == 64


@dataclass(frozen=True)
class FrameInfo:
    format: Format
    version: int
    profile: Profile
    tx_mode: TxMode
    block_size: int
    dict_id: int
    header_bytes: int
    flags: int
    content_size: Optional[int]
    stream_id: int


@dataclass(frozen=True)
class LinkHint:
    link_mbps: int
    latency_budget_us: int = 0
    loss_rate_ppm: int = 0
    payload_bytes: int = 0
    prefer_ratio: bool = False


@dataclass(frozen=True)
class SelectedParams:
    profile: Profile
    tx_mode: TxMode
    fec_group_k: int
    fec_group_m: int
    block_size: int
    flags: int


def _to_c_bytes(data: Optional[BytesLike]) -> Tuple[Optional[ctypes.c_char_p], int, Optional[bytes]]:
    if not data:
        return None, 0, None
    b = bytes(data) if not isinstance(data, bytes) else data
    return ctypes.c_char_p(b), len(b), b


def _default_lib_candidates() -> list[str]:
    sys_name = platform.system()
    if sys_name == "Windows":
        names = ["stratos.dll", "stratos_blood.dll"]
    elif sys_name == "Darwin":
        names = ["libstratos.dylib", "libstratos_blood.dylib"]
    else:
        names = ["libstratos.so", "libstratos_blood.so"]

    candidates: list[str] = []
    env_path = os.environ.get("STRATOS_LIB")
    if env_path:
        candidates.append(env_path)

    here = Path(__file__).resolve().parent
    search_dirs = [
        Path.cwd(),
        Path.cwd() / "build",
        here,
        here.parent,
        here.parent.parent,
        here.parent.parent / "build",
        here.parent.parent / "lib",
    ]
    for d in search_dirs:
        for name in names:
            p = d / name
            if p.is_file():
                candidates.append(str(p))

    candidates.extend(names)
    return candidates


def _configure_prototypes(lib: ctypes.CDLL) -> None:
    c_u8_p = ctypes.POINTER(ctypes.c_uint8)
    c_u64_p = ctypes.POINTER(ctypes.c_uint64)
    c_vp = ctypes.c_void_p

    lib.stratos_abi_version.argtypes = []
    lib.stratos_abi_version.restype = ctypes.c_uint32

    lib.stratos_build_tier.argtypes = []
    lib.stratos_build_tier.restype = ctypes.c_uint32

    lib.stratos_compress_bound.argtypes = [ctypes.c_uint64, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32]
    lib.stratos_compress_bound.restype = ctypes.c_uint64

    lib.stratos_compress_bound_ex.argtypes = [
        ctypes.c_uint64, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint8, ctypes.c_uint8,
    ]
    lib.stratos_compress_bound_ex.restype = ctypes.c_uint64

    lib.stratos_compress_buf.argtypes = [
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
        ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32, ctypes.c_uint32,
    ]
    lib.stratos_compress_buf.restype = ctypes.c_int64

    lib.stratos_compress_ex.argtypes = [
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t,
        ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32,
    ]
    lib.stratos_compress_ex.restype = ctypes.c_int64

    lib.stratos_decompress_buf.argtypes = [
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t, ctypes.c_uint32,
    ]
    lib.stratos_decompress_buf.restype = ctypes.c_int64

    lib.stratos_decompress_ex.argtypes = [
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t, ctypes.c_uint32,
    ]
    lib.stratos_decompress_ex.restype = ctypes.c_int64

    lib.stratos_inspect_frame.argtypes = [c_vp, ctypes.c_size_t, ctypes.POINTER(_FrameInfoC)]
    lib.stratos_inspect_frame.restype = ctypes.c_int32

    lib.stratos_seek_read_buf.argtypes = [
        c_vp, ctypes.c_size_t, ctypes.c_uint64, c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t,
    ]
    lib.stratos_seek_read_buf.restype = ctypes.c_int64

    lib.stratos_dict_train.argtypes = [
        c_vp, ctypes.c_size_t, c_u64_p, ctypes.c_size_t,
        ctypes.c_uint64, c_vp, ctypes.c_size_t,
    ]
    lib.stratos_dict_train.restype = ctypes.c_int64

    lib.stratos_select_params.argtypes = [
        ctypes.POINTER(_LinkHintC), c_vp, ctypes.c_size_t, ctypes.POINTER(_SelectedParamsC),
    ]
    lib.stratos_select_params.restype = ctypes.c_int32

    lib.stratos_rs_wide_encode.argtypes = [
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint64, ctypes.c_uint32,
    ]
    lib.stratos_rs_wide_encode.restype = ctypes.c_int32

    lib.stratos_rs_wide_reconstruct.argtypes = [
        c_vp, ctypes.c_size_t, c_u8_p, ctypes.c_size_t,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint64, ctypes.c_uint32,
    ]
    lib.stratos_rs_wide_reconstruct.restype = ctypes.c_int32

    lib.stratos_stream_enc_init.argtypes = [
        ctypes.POINTER(_StreamStateC), c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t,
        ctypes.c_uint8, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint64,
    ]
    lib.stratos_stream_enc_init.restype = ctypes.c_int64

    lib.stratos_stream_enc_block.argtypes = [
        ctypes.POINTER(_StreamStateC), c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t, ctypes.c_uint32,
    ]
    lib.stratos_stream_enc_block.restype = ctypes.c_int64

    lib.stratos_stream_enc_finish.argtypes = [
        ctypes.POINTER(_StreamStateC), c_vp, ctypes.c_size_t,
    ]
    lib.stratos_stream_enc_finish.restype = ctypes.c_int64

    lib.stratos_stream_dec_init.argtypes = [
        ctypes.POINTER(_StreamStateC), c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
    ]
    lib.stratos_stream_dec_init.restype = ctypes.c_int32

    lib.stratos_stream_dec_frame.argtypes = [
        ctypes.POINTER(_StreamStateC), c_vp, ctypes.c_size_t,
        c_vp, ctypes.c_size_t, c_vp, ctypes.c_size_t,
        c_u64_p, ctypes.c_uint32,
    ]
    lib.stratos_stream_dec_frame.restype = ctypes.c_int64

    lib.stratos_compress_file.argtypes = [
        ctypes.c_char_p, ctypes.c_char_p, c_vp, ctypes.c_size_t,
        ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_uint8, ctypes.c_uint8, c_u64_p,
    ]
    lib.stratos_compress_file.restype = ctypes.c_int64

    lib.stratos_decompress_file.argtypes = [
        ctypes.c_char_p, ctypes.c_char_p, c_vp, ctypes.c_size_t, c_u64_p,
    ]
    lib.stratos_decompress_file.restype = ctypes.c_int64

    if hasattr(lib, "blood_last_trap_code"):
        lib.blood_last_trap_code.argtypes = []
        lib.blood_last_trap_code.restype = ctypes.c_int32
    if hasattr(lib, "blood_last_trap_msg"):
        lib.blood_last_trap_msg.argtypes = []
        lib.blood_last_trap_msg.restype = ctypes.c_char_p


def _check_trap(lib: ctypes.CDLL, operation: str) -> None:
    """Raises StratosTrapError immediately if the Blood cdylib runtime recorded a trap on this thread."""
    if hasattr(lib, "blood_last_trap_code"):
        code = int(lib.blood_last_trap_code())
        if code != 0:
            msg = ""
            if hasattr(lib, "blood_last_trap_msg"):
                raw = lib.blood_last_trap_msg()
                if raw:
                    msg = raw.decode("utf-8", errors="replace")
            raise StratosTrapError(code, msg, operation)


class StratosLibrary:
    """Loaded STRATOS C11 ABI v1.2 shared library wrapper."""

    def __init__(self, lib_path: Optional[PathLike] = None):
        last_err: Optional[Exception] = None
        candidates = [os.fspath(lib_path)] if lib_path is not None else _default_lib_candidates()
        self._lib: Optional[ctypes.CDLL] = None
        self.path: str = ""
        for cand in candidates:
            try:
                loaded = ctypes.CDLL(cand)
                _configure_prototypes(loaded)
                self._lib = loaded
                self.path = cand
                break
            except OSError as exc:
                last_err = exc
        if self._lib is None:
            raise OSError(
                f"Could not load STRATOS shared library (tried {candidates!r}; "
                "set STRATOS_LIB or pass lib_path)"
            ) from last_err

    def abi_version(self) -> Tuple[int, int]:
        v = int(self._lib.stratos_abi_version())
        _check_trap(self._lib, "stratos_abi_version")
        return (v >> 16, v & 0xFFFF)

    def build_tier(self) -> BuildTier:
        t = int(self._lib.stratos_build_tier())
        _check_trap(self._lib, "stratos_build_tier")
        return BuildTier(t)

    def last_trap(self) -> Tuple[int, str]:
        if not hasattr(self._lib, "blood_last_trap_code"):
            return (0, "")
        code = int(self._lib.blood_last_trap_code())
        msg = ""
        if code != 0 and hasattr(self._lib, "blood_last_trap_msg"):
            raw = self._lib.blood_last_trap_msg()
            if raw:
                msg = raw.decode("utf-8", errors="replace")
        return (code, msg)

    def compress_bound(
        self,
        src_len: int,
        profile: Profile = Profile.FAST,
        tx_mode: TxMode = TxMode.STORAGE,
        flags: int = Flag.DEFAULT_STORAGE,
        block_size: int = 0,
        fec_k: int = 0,
        fec_m: int = 0,
    ) -> int:
        if block_size == 0 and fec_k == 0 and fec_m == 0:
            return int(self._lib.stratos_compress_bound(src_len, int(profile), int(tx_mode), int(flags)))
        return int(
            self._lib.stratos_compress_bound_ex(
                src_len, int(profile), int(tx_mode), int(flags), int(block_size), int(fec_k), int(fec_m)
            )
        )

    def compress(
        self,
        data: BytesLike,
        *,
        profile: Profile = Profile.FAST,
        tx_mode: Optional[TxMode] = None,
        flags: Optional[int] = None,
        block_size: int = 0,
        dict_bytes: Optional[BytesLike] = None,
        fec_k: int = 0,
        fec_m: int = 0,
        num_threads: int = 0,
    ) -> bytes:
        prof = Profile(profile)
        if tx_mode is None:
            tx = TxMode.RPC_COMPACT if prof in (Profile.RPC, Profile.RPC_RATIO) else TxMode.STORAGE
        else:
            tx = TxMode(tx_mode)
        if flags is None:
            fl = Flag.FRAME_CHECK_32 if tx == TxMode.RPC_COMPACT else Flag.DEFAULT_STORAGE
        else:
            fl = int(flags)

        s_ptr, s_len, _s_keep = _to_c_bytes(data)
        d_ptr, d_len, _d_keep = _to_c_bytes(dict_bytes)
        bnd = self.compress_bound(s_len, prof, tx, fl, block_size, fec_k, fec_m)
        out = ctypes.create_string_buffer(max(bnd, 64))

        if d_len == 0 and block_size == 0 and fec_k == 0 and fec_m == 0:
            rc = int(
                self._lib.stratos_compress_buf(
                    s_ptr, s_len, out, len(out), int(prof), int(tx), int(fl), int(num_threads)
                )
            )
        else:
            rc = int(
                self._lib.stratos_compress_ex(
                    s_ptr, s_len, out, len(out), d_ptr, d_len,
                    int(prof), int(tx), int(fl), int(block_size), int(fec_k), int(fec_m), int(num_threads),
                )
            )
        _check_trap(self._lib, "stratos_compress")
        if rc < 0:
            raise StratosError(rc, "stratos_compress")
        return out.raw[:rc]

    def inspect_frame(self, data: BytesLike) -> FrameInfo:
        s_ptr, s_len, _keep = _to_c_bytes(data)
        info = _FrameInfoC()
        rc = int(self._lib.stratos_inspect_frame(s_ptr, s_len, ctypes.byref(info)))
        _check_trap(self._lib, "stratos_inspect_frame")
        if rc < 0:
            raise StratosError(rc, "stratos_inspect_frame")
        csz = None if info.content_size == UNKNOWN_CONTENT_SIZE else int(info.content_size)
        return FrameInfo(
            format=Format(info.format),
            version=int(info.version),
            profile=Profile(info.profile),
            tx_mode=TxMode(info.tx_mode),
            block_size=int(info.block_size),
            dict_id=int(info.dict_id),
            header_bytes=int(info.header_bytes),
            flags=int(info.flags),
            content_size=csz,
            stream_id=int(info.stream_id),
        )

    def decompress(
        self,
        data: BytesLike,
        *,
        dict_bytes: Optional[BytesLike] = None,
        num_threads: int = 0,
        output_size: Optional[int] = None,
    ) -> bytes:
        s_ptr, s_len, _s_keep = _to_c_bytes(data)
        d_ptr, d_len, _d_keep = _to_c_bytes(dict_bytes)

        if output_size is None:
            info = self.inspect_frame(data)
            if info.content_size is not None:
                cap = info.content_size
            else:
                cap = max(s_len * 4, 65_536)
        else:
            cap = int(output_size)

        while True:
            out = ctypes.create_string_buffer(max(cap, 1))
            if d_len == 0:
                rc = int(self._lib.stratos_decompress_buf(s_ptr, s_len, out, cap, int(num_threads)))
            else:
                rc = int(
                    self._lib.stratos_decompress_ex(
                        s_ptr, s_len, out, cap, d_ptr, d_len, int(num_threads)
                    )
                )
            _check_trap(self._lib, "stratos_decompress")
            if rc >= 0:
                return out.raw[:rc]
            if rc == Status.DST_TOO_SMALL and output_size is None and cap < (1 << 30):
                cap = max(cap * 2, 65_536)
                continue
            raise StratosError(rc, "stratos_decompress")

    def seek_read(
        self,
        archive: BytesLike,
        offset: int,
        length: int,
        *,
        dict_bytes: Optional[BytesLike] = None,
    ) -> bytes:
        a_ptr, a_len, _a_keep = _to_c_bytes(archive)
        d_ptr, d_len, _d_keep = _to_c_bytes(dict_bytes)
        out = ctypes.create_string_buffer(max(int(length), 1))
        rc = int(
            self._lib.stratos_seek_read_buf(
                a_ptr, a_len, int(offset), out, int(length), d_ptr, d_len
            )
        )
        _check_trap(self._lib, "stratos_seek_read_buf")
        if rc < 0:
            raise StratosError(rc, "stratos_seek_read_buf")
        return out.raw[:rc]

    def train_dict(self, samples: Sequence[BytesLike], max_dict_bytes: int = 32_768) -> bytes:
        raw_samples = [bytes(s) for s in samples]
        if not raw_samples:
            raise StratosError(Status.INVALID_ARG, "stratos_dict_train")
        concat = b"".join(raw_samples)
        lens_arr = (ctypes.c_uint64 * len(raw_samples))(*(len(s) for s in raw_samples))
        out = ctypes.create_string_buffer(max(int(max_dict_bytes), 64))
        rc = int(
            self._lib.stratos_dict_train(
                ctypes.c_char_p(concat),
                len(concat),
                lens_arr,
                len(raw_samples),
                int(max_dict_bytes),
                out,
                len(out),
            )
        )
        _check_trap(self._lib, "stratos_dict_train")
        if rc < 0:
            raise StratosError(rc, "stratos_dict_train")
        return out.raw[:rc]

    def select_params(self, hint: LinkHint, sample: BytesLike = b"") -> SelectedParams:
        c_hint = _LinkHintC(
            link_mbps=int(hint.link_mbps),
            latency_budget_us=int(hint.latency_budget_us),
            loss_rate_ppm=int(hint.loss_rate_ppm),
            payload_bytes=int(hint.payload_bytes),
            prefer_ratio=1 if hint.prefer_ratio else 0,
            pad0=0,
            pad1=0,
            pad2=0,
        )
        s_ptr, s_len, _s_keep = _to_c_bytes(sample)
        out = _SelectedParamsC()
        rc = int(self._lib.stratos_select_params(ctypes.byref(c_hint), s_ptr, s_len, ctypes.byref(out)))
        _check_trap(self._lib, "stratos_select_params")
        if rc < 0:
            raise StratosError(rc, "stratos_select_params")
        return SelectedParams(
            profile=Profile(out.profile),
            tx_mode=TxMode(out.tx_mode),
            fec_group_k=int(out.fec_group_k),
            fec_group_m=int(out.fec_group_m),
            block_size=int(out.block_size),
            flags=int(out.flags),
        )

    def compress_file(
        self,
        in_path: PathLike,
        out_path: PathLike,
        *,
        profile: Profile = Profile.FAST,
        tx_mode: TxMode = TxMode.STORAGE,
        flags: int = Flag.DEFAULT_STORAGE,
        block_size: int = 0,
        dict_bytes: Optional[BytesLike] = None,
        fec_k: int = 0,
        fec_m: int = 0,
    ) -> Tuple[int, int]:
        d_ptr, d_len, _d_keep = _to_c_bytes(dict_bytes)
        peak = ctypes.c_uint64(0)
        rc = int(
            self._lib.stratos_compress_file(
                os.fsencode(os.fspath(in_path)),
                os.fsencode(os.fspath(out_path)),
                d_ptr,
                d_len,
                int(profile),
                int(tx_mode),
                int(flags),
                int(block_size),
                int(fec_k),
                int(fec_m),
                ctypes.byref(peak),
            )
        )
        _check_trap(self._lib, "stratos_compress_file")
        if rc < 0:
            raise StratosError(rc, "stratos_compress_file")
        return rc, int(peak.value)

    def decompress_file(
        self,
        in_path: PathLike,
        out_path: PathLike,
        *,
        dict_bytes: Optional[BytesLike] = None,
    ) -> Tuple[int, int]:
        d_ptr, d_len, _d_keep = _to_c_bytes(dict_bytes)
        peak = ctypes.c_uint64(0)
        rc = int(
            self._lib.stratos_decompress_file(
                os.fsencode(os.fspath(in_path)),
                os.fsencode(os.fspath(out_path)),
                d_ptr,
                d_len,
                ctypes.byref(peak),
            )
        )
        _check_trap(self._lib, "stratos_decompress_file")
        if rc < 0:
            raise StratosError(rc, "stratos_decompress_file")
        return rc, int(peak.value)

    def rs_wide_encode(
        self,
        data_shards: BytesLike,
        k: int,
        m: int,
        shard_len: int,
        num_threads: int = 0,
    ) -> bytes:
        s_ptr, s_len, _s_keep = _to_c_bytes(data_shards)
        par_len = int(m) * int(shard_len)
        out = ctypes.create_string_buffer(max(par_len, 1))
        rc = int(
            self._lib.stratos_rs_wide_encode(
                s_ptr, s_len, out, par_len, int(k), int(m), int(shard_len), int(num_threads)
            )
        )
        _check_trap(self._lib, "stratos_rs_wide_encode")
        if rc < 0:
            raise StratosError(rc, "stratos_rs_wide_encode")
        return out.raw[:par_len]

    def rs_wide_reconstruct(
        self,
        all_shards: BytesLike,
        present_mask: Iterable[int],
        k: int,
        m: int,
        shard_len: int,
        num_threads: int = 0,
    ) -> bytes:
        raw = bytes(all_shards)
        buf = ctypes.create_string_buffer(raw, len(raw))
        mask_vals = [1 if v else 0 for v in present_mask]
        mask_arr = (ctypes.c_uint8 * len(mask_vals))(*mask_vals)
        rc = int(
            self._lib.stratos_rs_wide_reconstruct(
                buf, len(raw), mask_arr, len(mask_vals), int(k), int(m), int(shard_len), int(num_threads)
            )
        )
        _check_trap(self._lib, "stratos_rs_wide_reconstruct")
        if rc < 0:
            raise StratosError(rc, "stratos_rs_wide_reconstruct")
        return buf.raw

    def stream_encoder(
        self,
        *,
        profile: Profile = Profile.FAST,
        flags: int = Flag.FRAME_CHECK_32 | Flag.STREAM_DIGEST,
        block_size: int = 0,
        pledged_size: int = UNKNOWN_CONTENT_SIZE,
        dict_bytes: Optional[BytesLike] = None,
        num_threads: int = 0,
    ) -> "StreamEncoder":
        return StreamEncoder(
            self,
            profile=profile,
            flags=flags,
            block_size=block_size,
            pledged_size=pledged_size,
            dict_bytes=dict_bytes,
            num_threads=num_threads,
        )

    def stream_decoder(
        self,
        *,
        dict_bytes: Optional[BytesLike] = None,
        num_threads: int = 0,
    ) -> "StreamDecoder":
        return StreamDecoder(self, dict_bytes=dict_bytes, num_threads=num_threads)


class StreamEncoder:
    """Stack-owned 64-byte incremental STR5 encoder (zero heap handles)."""

    def __init__(
        self,
        lib: StratosLibrary,
        *,
        profile: Profile = Profile.FAST,
        flags: int = Flag.FRAME_CHECK_32 | Flag.STREAM_DIGEST,
        block_size: int = 0,
        pledged_size: int = UNKNOWN_CONTENT_SIZE,
        dict_bytes: Optional[BytesLike] = None,
        num_threads: int = 0,
    ):
        self._lib = lib._lib
        self._state = _StreamStateC()
        self._dict = bytes(dict_bytes) if dict_bytes else b""
        self._num_threads = int(num_threads)
        self._profile = Profile(profile)
        self._flags = int(flags)
        self._block_size = int(block_size)
        self._pledged_size = int(pledged_size)
        self._initialized = False

    def init_header(self) -> bytes:
        d_ptr, d_len, _d_keep = _to_c_bytes(self._dict)
        hdr = ctypes.create_string_buffer(64)
        rc = int(
            self._lib.stratos_stream_enc_init(
                ctypes.byref(self._state),
                hdr,
                len(hdr),
                d_ptr,
                d_len,
                int(self._profile),
                self._flags,
                self._block_size,
                self._pledged_size,
            )
        )
        _check_trap(self._lib, "stratos_stream_enc_init")
        if rc < 0:
            raise StratosError(rc, "stratos_stream_enc_init")
        self._initialized = True
        return hdr.raw[:rc]

    def compress_block(self, chunk: BytesLike) -> bytes:
        if not self._initialized:
            raise StratosError(Status.INVALID_ARG, "stratos_stream_enc_block")
        s_ptr, s_len, _s_keep = _to_c_bytes(chunk)
        d_ptr, d_len, _d_keep = _to_c_bytes(self._dict)
        bsize = max(int(self._state.block_size), 4096)
        n_frames = max(1, (s_len + bsize - 1) // bsize)
        cap = s_len + n_frames * 32 + 1024
        out = ctypes.create_string_buffer(cap)
        rc = int(
            self._lib.stratos_stream_enc_block(
                ctypes.byref(self._state),
                s_ptr,
                s_len,
                out,
                cap,
                d_ptr,
                d_len,
                self._num_threads,
            )
        )
        _check_trap(self._lib, "stratos_stream_enc_block")
        if rc < 0:
            raise StratosError(rc, "stratos_stream_enc_block")
        return out.raw[:rc]

    def finish(self) -> bytes:
        tail = ctypes.create_string_buffer(64)
        rc = int(self._lib.stratos_stream_enc_finish(ctypes.byref(self._state), tail, len(tail)))
        _check_trap(self._lib, "stratos_stream_enc_finish")
        if rc < 0:
            raise StratosError(rc, "stratos_stream_enc_finish")
        return tail.raw[:rc]

    @property
    def total_in(self) -> int:
        return int(self._state.total_in)

    @property
    def total_out(self) -> int:
        return int(self._state.total_out)

    @property
    def phase(self) -> int:
        return int(self._state.phase)


class StreamDecoder:
    """Stack-owned 64-byte incremental STR5 frame-by-frame decoder."""

    def __init__(
        self,
        lib: StratosLibrary,
        *,
        dict_bytes: Optional[BytesLike] = None,
        num_threads: int = 0,
    ):
        self._lib = lib._lib
        self._state = _StreamStateC()
        self._dict = bytes(dict_bytes) if dict_bytes else b""
        self._num_threads = int(num_threads)

    def init(self, hdr32: BytesLike) -> None:
        h_ptr, h_len, _h_keep = _to_c_bytes(hdr32)
        d_ptr, d_len, _d_keep = _to_c_bytes(self._dict)
        rc = int(
            self._lib.stratos_stream_dec_init(
                ctypes.byref(self._state), h_ptr, h_len, d_ptr, d_len
            )
        )
        _check_trap(self._lib, "stratos_stream_dec_init")
        if rc < 0:
            raise StratosError(rc, "stratos_stream_dec_init")

    def decompress_frame(self, src: BytesLike, max_frame_out: Optional[int] = None) -> Tuple[bytes, int]:
        s_ptr, s_len, _s_keep = _to_c_bytes(src)
        d_ptr, d_len, _d_keep = _to_c_bytes(self._dict)
        cap = int(max_frame_out) if max_frame_out is not None else max(int(self._state.block_size), 4096)
        out = ctypes.create_string_buffer(cap)
        consumed = ctypes.c_uint64(0)
        rc = int(
            self._lib.stratos_stream_dec_frame(
                ctypes.byref(self._state),
                s_ptr,
                s_len,
                out,
                cap,
                d_ptr,
                d_len,
                ctypes.byref(consumed),
                self._num_threads,
            )
        )
        _check_trap(self._lib, "stratos_stream_dec_frame")
        if rc == Status.TRUNCATED and consumed.value == 0:
            need_eos = 24 if (int(self._state.flags) & int(Flag.STREAM_DIGEST)) else 16
            raw_in = bytes(src) if not isinstance(src, (bytes, bytearray)) else src
            is_complete_eos = len(raw_in) >= need_eos and raw_in[8] == 0xFF
            if not is_complete_eos:
                raise NeedMoreInputError(rc, "stratos_stream_dec_frame")
        if rc < 0:
            raise StratosError(rc, "stratos_stream_dec_frame")
        return out.raw[:rc], int(consumed.value)

    @property
    def total_in(self) -> int:
        return int(self._state.total_in)

    @property
    def phase(self) -> int:
        return int(self._state.phase)

    @property
    def finished(self) -> bool:
        return int(self._state.phase) == 4


_DEFAULT_LIB: Optional[StratosLibrary] = None


def load_library(lib_path: Optional[PathLike] = None) -> StratosLibrary:
    """Load (or return cached default) STRATOS C11 shared library."""
    global _DEFAULT_LIB
    if lib_path is not None:
        return StratosLibrary(lib_path)
    if _DEFAULT_LIB is None:
        _DEFAULT_LIB = StratosLibrary()
    return _DEFAULT_LIB


def abi_version() -> Tuple[int, int]:
    return load_library().abi_version()


def build_tier() -> BuildTier:
    return load_library().build_tier()


def compress_bound(*args, **kwargs) -> int:
    return load_library().compress_bound(*args, **kwargs)


def compress(*args, **kwargs) -> bytes:
    return load_library().compress(*args, **kwargs)


def decompress(*args, **kwargs) -> bytes:
    return load_library().decompress(*args, **kwargs)


def inspect_frame(*args, **kwargs) -> FrameInfo:
    return load_library().inspect_frame(*args, **kwargs)


def seek_read(*args, **kwargs) -> bytes:
    return load_library().seek_read(*args, **kwargs)


def train_dict(*args, **kwargs) -> bytes:
    return load_library().train_dict(*args, **kwargs)


def select_params(*args, **kwargs) -> SelectedParams:
    return load_library().select_params(*args, **kwargs)


def compress_file(*args, **kwargs) -> Tuple[int, int]:
    return load_library().compress_file(*args, **kwargs)


def decompress_file(*args, **kwargs) -> Tuple[int, int]:
    return load_library().decompress_file(*args, **kwargs)


def rs_wide_encode(*args, **kwargs) -> bytes:
    return load_library().rs_wide_encode(*args, **kwargs)


def rs_wide_reconstruct(*args, **kwargs) -> bytes:
    return load_library().rs_wide_reconstruct(*args, **kwargs)


def stream_encoder(*args, **kwargs) -> StreamEncoder:
    return load_library().stream_encoder(*args, **kwargs)


def stream_decoder(*args, **kwargs) -> StreamDecoder:
    return load_library().stream_decoder(*args, **kwargs)
