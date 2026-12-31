// STRATOS — Zero-Dependency Node.js / TypeScript Bindings (Pure-Blood C11 ABI v1.3)
// Exposes all 21 zero-`unsafe` C11 exports + Node.js `stream.Transform` pipelines.

import { createRequire } from "node:module";
import path from "node:path";
import { Transform } from "node:stream";
import { fileURLToPath } from "node:url";

const require = createRequire(import.meta.url);
const here = path.dirname(fileURLToPath(import.meta.url));
const addonPath = process.env.STRATOS_NODE_ADDON || path.join(here, "stratos_napi.node");
const native = require(addonPath);

export const STR5_HDR_BYTES = 32;
export const STR5_TAIL_BYTES = 24;
export const STR5_MAX_BLK = 8_388_608;
export const S5RP_MAX_LEN = 262_144;
export const UNKNOWN_CONTENT_SIZE = 0xffff_ffff_ffff_ffffn;
export const EXPECTED_ABI_VERSION = 0x0001_0003;

export const BuildTier = Object.freeze({
  CORE: 1,
  FULL: 2,
});

export const Profile = Object.freeze({
  AUTO: 0,
  RPC: 1,
  RPC_RATIO: 2,
  FAST: 3,
  BALANCED: 4,
  HIGH: 5,
  STRUCTURED: 6,
  ARCHIVAL_FAST: 7,
  ARCHIVAL_MAX: 8,
  TURBO: 9,
});

export const TxMode = Object.freeze({
  STORAGE: 0,
  STREAM: 1,
  RPC_COMPACT: 2,
  PACKET_RESYNC: 3,
  FEC_GROUP: 4,
});

export const Format = Object.freeze({
  UNKNOWN: 0,
  STR5: 1,
  S5RP: 2,
  S5PK: 3,
});

export const Flag = Object.freeze({
  NONE: 0,
  WRITE_SEEK_TBL: 1 << 0,
  FRAME_CHECK_32: 1 << 1,
  STREAM_DIGEST: 1 << 2,
  FORCE_STRIDE: 1 << 5,
  LONG_RANGE: 1 << 6,
  DEFAULT_STORAGE: (1 << 0) | (1 << 1) | (1 << 2),
});

export const Status = Object.freeze({
  OK: 0,
  NEED_MORE_INPUT: 1,
  NEED_MORE_OUTPUT: 2,
  STREAM_END: 3,
  INVALID_ARG: -1,
  DST_TOO_SMALL: -2,
  TRUNCATED: -3,
  CORRUPT_HEADER: -4,
  UNSUPPORTED_VERSION: -5,
  CORRUPT_PAYLOAD: -6,
  CHECKSUM_MISMATCH: -7,
  FRAME_TOO_LARGE: -8,
  OUT_LIMIT_EXCEEDED: -9,
  MISSING_DICT: -10,
  DICT_MISMATCH: -11,
  NO_SEEK_TABLE: -12,
  SEEK_OUT_OF_RANGE: -13,
  FEC_UNRECOVERABLE: -16,
  IO_ERROR: -17,
  UNSUPPORTED_TRANSFORM: -18,
  INTERNAL: -99,
});

const STATUS_NAMES = Object.fromEntries(Object.entries(Status).map(([k, v]) => [v, k]));

export class StratosError extends Error {
  constructor(code, op = "stratos") {
    const name = STATUS_NAMES[code] ?? `UNKNOWN(${code})`;
    super(`${op} failed with ${name} (${code})`);
    this.name = "StratosError";
    this.code = code;
    this.statusName = name;
  }
}

export class NeedMoreInputError extends StratosError {
  constructor(op = "stratos_stream_dec_frame") {
    super(Status.TRUNCATED, op);
    this.name = "NeedMoreInputError";
  }
}

export class StratosTrapError extends Error {
  constructor(trapCode, trapMessage, op = "stratos") {
    super(`${op} trapped (code=${trapCode}${trapMessage ? `: ${trapMessage}` : ""})`);
    this.name = "StratosTrapError";
    this.trapCode = trapCode;
    this.trapMessage = trapMessage;
  }
}

function checkTrapIfZero(isZero, op) {
  if (!isZero) return;
  const t = native.lastTrap();
  if (t.code !== 0) {
    throw new StratosTrapError(t.code, t.message, op);
  }
}

function asBytes(v) {
  if (v == null) return null;
  if (typeof v === "string") return Buffer.from(v, "utf8");
  if (Buffer.isBuffer(v) || v instanceof Uint8Array) return v;
  throw new TypeError("Expected Buffer, Uint8Array, or string");
}

// ============================================================================
// ABI Version & Bounds
// ============================================================================

export function abiVersion() {
  const v = native.abiVersion();
  checkTrapIfZero(v === 0, "stratos_abi_version");
  return v;
}

export function buildTier() {
  const t = native.buildTier();
  checkTrapIfZero(t === 0, "stratos_build_tier");
  return t;
}

export function compressBound(srcLen, opts = {}) {
  const {
    profile = Profile.FAST,
    txMode = TxMode.STORAGE,
    flags = Flag.DEFAULT_STORAGE,
    blockSize = 0,
    fecK = 0,
    fecM = 0,
  } = opts;
  const b =
    blockSize === 0 && fecK === 0 && fecM === 0
      ? native.compressBound(srcLen, profile, txMode, flags)
      : native.compressBoundEx(srcLen, profile, txMode, flags, blockSize, fecK, fecM);
  checkTrapIfZero(b === 0, "stratos_compress_bound");
  return b;
}

// ============================================================================
// One-Shot Buffer Compression, Inspection & Decompression
// ============================================================================

export function compressInto(src, dst, opts = {}) {
  const s = asBytes(src);
  const {
    profile = Profile.FAST,
    txMode = TxMode.STORAGE,
    flags = Flag.DEFAULT_STORAGE,
    blockSize = 0,
    fecK = 0,
    fecM = 0,
    numThreads = 0,
    dict = null,
  } = opts;
  const d = asBytes(dict);
  const simple = !d && blockSize === 0 && fecK === 0 && fecM === 0;
  const n = simple
    ? native.compressBuf(s, dst, profile, txMode, flags, numThreads)
    : native.compressEx(s, dst, d, profile, txMode, flags, blockSize, fecK, fecM, numThreads);
  checkTrapIfZero(n === 0, simple ? "stratos_compress_buf" : "stratos_compress_ex");
  if (n < 0) throw new StratosError(n, simple ? "stratos_compress_buf" : "stratos_compress_ex");
  return n;
}

export function compress(src, opts = {}) {
  const s = asBytes(src);
  const bound = compressBound(s.byteLength, opts);
  const dst = Buffer.allocUnsafe(bound);
  const n = compressInto(s, dst, opts);
  return dst.subarray(0, n);
}

export function inspectFrame(src) {
  const s = asBytes(src);
  const info = native.inspectFrame(s);
  checkTrapIfZero(info.rc === 0, "stratos_inspect_frame");
  if (info.rc < 0) throw new StratosError(info.rc, "stratos_inspect_frame");
  return {
    format: info.format,
    version: info.version,
    profile: info.profile,
    txMode: info.txMode,
    blockSize: info.blockSize,
    dictId: info.dictId,
    headerBytes: info.headerBytes,
    flags: info.flags,
    contentSize: info.contentSize,
    hasKnownSize: info.contentSize !== UNKNOWN_CONTENT_SIZE,
    streamId: info.streamId,
  };
}

export function decompressInto(src, dst, opts = {}) {
  const s = asBytes(src);
  const { dict = null, numThreads = 0 } = opts;
  const d = asBytes(dict);
  const n = d
    ? native.decompressEx(s, dst, d, numThreads)
    : native.decompressBuf(s, dst, numThreads);
  checkTrapIfZero(n === 0, d ? "stratos_decompress_ex" : "stratos_decompress_buf");
  if (n < 0) throw new StratosError(n, d ? "stratos_decompress_ex" : "stratos_decompress_buf");
  return n;
}

export function decompress(src, opts = {}) {
  const s = asBytes(src);
  let cap = opts.maxUncompressed ?? 0;
  if (cap === 0) {
    const info = inspectFrame(s);
    if (!info.hasKnownSize) {
      throw new StratosError(Status.INVALID_ARG, "decompress(unknown contentSize: pass maxUncompressed)");
    }
    cap = Number(info.contentSize);
  }
  const dst = Buffer.allocUnsafe(cap);
  const n = decompressInto(s, dst, opts);
  return dst.subarray(0, n);
}

// ============================================================================
// O(1) STSK Seek, FASTCOVER Dict Training & Adaptive Link Selector
// ============================================================================

export function seekReadInto(archive, offset, dst, opts = {}) {
  const a = asBytes(archive);
  const d = asBytes(opts.dict ?? null);
  const n = native.seekReadBuf(a, offset, dst, d);
  checkTrapIfZero(n === 0, "stratos_seek_read_buf");
  if (n < 0) throw new StratosError(n, "stratos_seek_read_buf");
  return n;
}

export function seekRead(archive, offset, length, opts = {}) {
  const dst = Buffer.allocUnsafe(length);
  const n = seekReadInto(archive, offset, dst, opts);
  return dst.subarray(0, n);
}

export function trainDict(samples, maxDictBytes = 32_768) {
  if (!Array.isArray(samples) || samples.length === 0 || maxDictBytes <= 0) {
    throw new StratosError(Status.INVALID_ARG, "stratos_dict_train");
  }
  const bufs = samples.map((s) => Buffer.from(asBytes(s)));
  const concat = Buffer.concat(bufs);
  const lens = new BigUint64Array(bufs.length);
  for (let i = 0; i < bufs.length; i++) lens[i] = BigInt(bufs[i].byteLength);
  const dst = Buffer.allocUnsafe(maxDictBytes);
  const n = native.dictTrain(concat, lens, maxDictBytes, dst);
  checkTrapIfZero(n === 0, "stratos_dict_train");
  if (n < 0) throw new StratosError(n, "stratos_dict_train");
  return dst.subarray(0, n);
}

export function selectParams(hint, sample = null) {
  const {
    linkMbps = 1000,
    latencyBudgetUs = 10_000,
    lossRatePpm = 0,
    payloadBytes = 65_536,
    preferRatio = false,
  } = hint;
  const s = asBytes(sample);
  const r = native.selectParams(linkMbps, latencyBudgetUs, lossRatePpm, payloadBytes, Boolean(preferRatio), s);
  checkTrapIfZero(r.rc === 0, "stratos_select_params");
  if (r.rc < 0) throw new StratosError(r.rc, "stratos_select_params");
  return {
    profile: r.profile,
    txMode: r.txMode,
    fecGroupK: r.fecGroupK,
    fecGroupM: r.fecGroupM,
    blockSize: r.blockSize,
    flags: r.flags,
  };
}

// ============================================================================
// Bounded-RAM Multi-GB File Streaming
// ============================================================================

export function compressFile(inPath, outPath, opts = {}) {
  const {
    profile = Profile.FAST,
    txMode = TxMode.STORAGE,
    flags = Flag.DEFAULT_STORAGE,
    blockSize = 0,
    fecK = 0,
    fecM = 0,
    dict = null,
  } = opts;
  const d = asBytes(dict);
  const r = native.compressFile(String(inPath), String(outPath), d, profile, txMode, flags, blockSize, fecK, fecM);
  checkTrapIfZero(r.written === 0, "stratos_compress_file");
  if (r.written < 0) throw new StratosError(r.written, "stratos_compress_file");
  return { bytesWritten: r.written, peakMemBytes: r.peakMem };
}

export function decompressFile(inPath, outPath, opts = {}) {
  const d = asBytes(opts.dict ?? null);
  const r = native.decompressFile(String(inPath), String(outPath), d);
  checkTrapIfZero(r.written === 0, "stratos_decompress_file");
  if (r.written < 0) throw new StratosError(r.written, "stratos_decompress_file");
  return { bytesWritten: r.written, peakMemBytes: r.peakMem };
}

// ============================================================================
// Wide-Stripe LCH-FFT + FWHT Reed-Solomon Erasure Coding (K + M <= 256)
// ============================================================================

export function rsWideEncodeInto(dataShards, parityShards, k, m, shardLen, numThreads = 0) {
  const rc = native.rsWideEncode(asBytes(dataShards), parityShards, k, m, shardLen, numThreads);
  checkTrapIfZero(rc === 0, "stratos_rs_wide_encode");
  if (rc < 0) throw new StratosError(rc, "stratos_rs_wide_encode");
}

export function rsWideEncode(dataShards, k, m, shardLen, numThreads = 0) {
  const parity = Buffer.allocUnsafe(m * shardLen);
  rsWideEncodeInto(dataShards, parity, k, m, shardLen, numThreads);
  return parity;
}

export function rsWideReconstruct(allShards, presentMask, k, m, shardLen, numThreads = 0) {
  const rc = native.rsWideReconstruct(allShards, asBytes(presentMask), k, m, shardLen, numThreads);
  checkTrapIfZero(rc === 0, "stratos_rs_wide_reconstruct");
  if (rc < 0) throw new StratosError(rc, "stratos_rs_wide_reconstruct");
}

// ============================================================================
// 64-Byte Stack-Owned Incremental STR5 Streaming & Node.js Transform Streams
// ============================================================================

export class StreamEncoder {
  constructor(opts = {}) {
    this._state = new Uint8Array(64);
    this._dv = new DataView(this._state.buffer);
    this._profile = opts.profile ?? Profile.FAST;
    this._flags = opts.flags ?? (Flag.FRAME_CHECK_32 | Flag.STREAM_DIGEST);
    this._blockSize = opts.blockSize ?? 0;
    this._pledgedSize = opts.pledgedSize ?? UNKNOWN_CONTENT_SIZE;
    this._dict = asBytes(opts.dict ?? null);
    this._numThreads = opts.numThreads ?? 0;
  }

  init() {
    const hdr = Buffer.allocUnsafe(STR5_HDR_BYTES);
    const n = native.streamEncInit(
      this._state,
      hdr,
      this._dict,
      this._profile,
      this._flags,
      this._blockSize,
      this._pledgedSize
    );
    checkTrapIfZero(n === 0, "stratos_stream_enc_init");
    if (n < 0) throw new StratosError(n, "stratos_stream_enc_init");
    return hdr.subarray(0, n);
  }

  writeBlockInto(src, dst) {
    const s = asBytes(src);
    const n = native.streamEncBlock(this._state, s, dst, this._dict, this._numThreads);
    checkTrapIfZero(n === 0 && s.byteLength > 0, "stratos_stream_enc_block");
    if (n < 0) throw new StratosError(n, "stratos_stream_enc_block");
    return n;
  }

  writeBlock(src) {
    const s = asBytes(src);
    const bound = compressBound(s.byteLength, {
      profile: this._profile,
      flags: this._flags,
      blockSize: this.blockSize,
    });
    const dst = Buffer.allocUnsafe(bound);
    const n = this.writeBlockInto(s, dst);
    return dst.subarray(0, n);
  }

  finish() {
    const tail = Buffer.allocUnsafe(STR5_TAIL_BYTES);
    const n = native.streamEncFinish(this._state, tail);
    checkTrapIfZero(n === 0, "stratos_stream_enc_finish");
    if (n < 0) throw new StratosError(n, "stratos_stream_enc_finish");
    return tail.subarray(0, n);
  }

  get totalIn() { return this._dv.getBigUint64(8, true); }
  get totalOut() { return this._dv.getBigUint64(16, true); }
  get blockSize() { return this._dv.getUint32(36, true); }
  get dictId() { return this._dv.getUint32(40, true); }
  get frameSeq() { return this._dv.getUint32(44, true); }
  get finished() { return this._state[63] === 2; }
}

export class StreamDecoder {
  constructor(opts = {}) {
    this._state = new Uint8Array(64);
    this._dv = new DataView(this._state.buffer);
    this._dict = asBytes(opts.dict ?? null);
    this._numThreads = opts.numThreads ?? 0;
  }

  init(hdr32) {
    const h = asBytes(hdr32);
    const rc = native.streamDecInit(this._state, h, this._dict);
    checkTrapIfZero(rc === 0, "stratos_stream_dec_init");
    if (rc < 0) throw new StratosError(rc, "stratos_stream_dec_init");
  }

  readFrameInto(src, dst) {
    const s = asBytes(src);
    const r = native.streamDecFrame(this._state, s, dst, this._dict, this._numThreads);
    if (r.written === 0) {
      checkTrapIfZero(true, "stratos_stream_dec_frame");
      return { bytesWritten: 0, bytesConsumed: r.consumed, streamEnd: true };
    }
    if (r.written === Status.TRUNCATED) {
      if (r.consumed === 0 && !(s.byteLength >= 16 && s[8] === 0xff)) {
        throw new NeedMoreInputError("stratos_stream_dec_frame");
      }
      throw new StratosError(r.written, "stratos_stream_dec_frame");
    }
    if (r.written < 0) throw new StratosError(r.written, "stratos_stream_dec_frame");
    return { bytesWritten: r.written, bytesConsumed: r.consumed, streamEnd: false };
  }

  get totalIn() { return this._dv.getBigUint64(8, true); }
  get totalOut() { return this._dv.getBigUint64(16, true); }
  get pledgedSize() { return this._dv.getBigUint64(24, true); }
  get blockSize() { return this._dv.getUint32(36, true); }
  get dictId() { return this._dv.getUint32(40, true); }
  get frameSeq() { return this._dv.getUint32(44, true); }
  get finished() { return this._state[63] === 4; }
}

export function createCompressStream(opts = {}) {
  const enc = new StreamEncoder(opts);
  let initialized = false;
  let pending = Buffer.alloc(0);

  return new Transform({
    transform(chunk, _encoding, cb) {
      try {
        if (!initialized) {
          this.push(enc.init());
          initialized = true;
        }
        const buf = Buffer.isBuffer(chunk) ? chunk : Buffer.from(chunk);
        pending = pending.length > 0 ? Buffer.concat([pending, buf]) : buf;
        const bs = enc.blockSize || 65_536;
        while (pending.length >= bs) {
          const blk = pending.subarray(0, bs);
          this.push(enc.writeBlock(blk));
          pending = pending.subarray(bs);
        }
        cb();
      } catch (err) {
        cb(err);
      }
    },
    flush(cb) {
      try {
        if (!initialized) {
          this.push(enc.init());
          initialized = true;
        }
        if (pending.length > 0) {
          this.push(enc.writeBlock(pending));
          pending = Buffer.alloc(0);
        }
        this.push(enc.finish());
        cb();
      } catch (err) {
        cb(err);
      }
    },
  });
}

export function createDecompressStream(opts = {}) {
  const dec = new StreamDecoder(opts);
  let initialized = false;
  let finished = false;
  let pending = Buffer.alloc(0);
  let frameBuf = null;

  return new Transform({
    transform(chunk, _encoding, cb) {
      try {
        const buf = Buffer.isBuffer(chunk) ? chunk : Buffer.from(chunk);
        pending = pending.length > 0 ? Buffer.concat([pending, buf]) : buf;

        if (!initialized) {
          if (pending.length < STR5_HDR_BYTES) return cb();
          dec.init(pending.subarray(0, STR5_HDR_BYTES));
          pending = pending.subarray(STR5_HDR_BYTES);
          frameBuf = Buffer.allocUnsafe(Math.max(dec.blockSize, 65_536) + 4096);
          initialized = true;
        }

        while (!finished && pending.length > 0) {
          try {
            const r = dec.readFrameInto(pending, frameBuf);
            pending = pending.subarray(r.bytesConsumed);
            if (r.streamEnd) {
              finished = true;
              break;
            }
            if (r.bytesWritten > 0) {
              this.push(Buffer.from(frameBuf.subarray(0, r.bytesWritten)));
            }
          } catch (err) {
            if (err instanceof NeedMoreInputError) break;
            throw err;
          }
        }
        cb();
      } catch (err) {
        cb(err);
      }
    },
    flush(cb) {
      if (!finished) {
        return cb(new StratosError(Status.TRUNCATED, "createDecompressStream(premature EOF)"));
      }
      cb();
    },
  });
}
