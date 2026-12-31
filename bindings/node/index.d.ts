// TypeScript declarations for STRATOS Node.js bindings (Pure-Blood C11 ABI v1.3).
import type { Transform } from "node:stream";

export type BytesLike = Buffer | Uint8Array | string;

export declare const STR5_HDR_BYTES: 32;
export declare const STR5_TAIL_BYTES: 24;
export declare const STR5_MAX_BLK: 8388608;
export declare const S5RP_MAX_LEN: 262144;
export declare const UNKNOWN_CONTENT_SIZE: bigint;
export declare const EXPECTED_ABI_VERSION: 0x00010003;

export declare const BuildTier: Readonly<{
  CORE: 1;
  FULL: 2;
}>;
export type BuildTierValue = (typeof BuildTier)[keyof typeof BuildTier];

export declare const Profile: Readonly<{
  AUTO: 0;
  RPC: 1;
  RPC_RATIO: 2;
  FAST: 3;
  BALANCED: 4;
  HIGH: 5;
  STRUCTURED: 6;
  ARCHIVAL_FAST: 7;
  ARCHIVAL_MAX: 8;
  TURBO: 9;
}>;
export type ProfileValue = (typeof Profile)[keyof typeof Profile];

export declare const TxMode: Readonly<{
  STORAGE: 0;
  STREAM: 1;
  RPC_COMPACT: 2;
  PACKET_RESYNC: 3;
  FEC_GROUP: 4;
}>;
export type TxModeValue = (typeof TxMode)[keyof typeof TxMode];

export declare const Format: Readonly<{
  UNKNOWN: 0;
  STR5: 1;
  S5RP: 2;
  S5PK: 3;
}>;
export type FormatValue = (typeof Format)[keyof typeof Format];

export declare const Flag: Readonly<{
  NONE: 0;
  WRITE_SEEK_TBL: 1;
  FRAME_CHECK_32: 2;
  STREAM_DIGEST: 4;
  FORCE_STRIDE: 32;
  LONG_RANGE: 64;
  DEFAULT_STORAGE: 7;
}>;

export declare const Status: Readonly<{
  OK: 0;
  NEED_MORE_INPUT: 1;
  NEED_MORE_OUTPUT: 2;
  STREAM_END: 3;
  INVALID_ARG: -1;
  DST_TOO_SMALL: -2;
  TRUNCATED: -3;
  CORRUPT_HEADER: -4;
  UNSUPPORTED_VERSION: -5;
  CORRUPT_PAYLOAD: -6;
  CHECKSUM_MISMATCH: -7;
  FRAME_TOO_LARGE: -8;
  OUT_LIMIT_EXCEEDED: -9;
  MISSING_DICT: -10;
  DICT_MISMATCH: -11;
  NO_SEEK_TABLE: -12;
  SEEK_OUT_OF_RANGE: -13;
  FEC_UNRECOVERABLE: -16;
  IO_ERROR: -17;
  UNSUPPORTED_TRANSFORM: -18;
  INTERNAL: -99;
}>;

export declare class StratosError extends Error {
  readonly code: number;
  readonly statusName: string;
  constructor(code: number, op?: string);
}

export declare class NeedMoreInputError extends StratosError {
  constructor(op?: string);
}

export declare class StratosTrapError extends Error {
  readonly trapCode: number;
  readonly trapMessage: string;
  constructor(trapCode: number, trapMessage: string, op?: string);
}

export interface CompressOptions {
  profile?: ProfileValue;
  txMode?: TxModeValue;
  flags?: number;
  blockSize?: number;
  fecK?: number;
  fecM?: number;
  numThreads?: number;
  dict?: BytesLike | null;
}

export interface DecompressOptions {
  maxUncompressed?: number;
  dict?: BytesLike | null;
  numThreads?: number;
}

export interface FrameInfo {
  format: FormatValue;
  version: number;
  profile: ProfileValue;
  txMode: TxModeValue;
  blockSize: number;
  dictId: number;
  headerBytes: number;
  flags: number;
  contentSize: bigint;
  hasKnownSize: boolean;
  streamId: bigint;
}

export interface LinkHint {
  linkMbps?: number;
  latencyBudgetUs?: number;
  lossRatePpm?: number;
  payloadBytes?: number;
  preferRatio?: boolean;
}

export interface SelectedParams {
  profile: ProfileValue;
  txMode: TxModeValue;
  fecGroupK: number;
  fecGroupM: number;
  blockSize: number;
  flags: number;
}

export interface FileStreamStats {
  bytesWritten: number;
  peakMemBytes: number;
}

export interface StreamFrameResult {
  bytesWritten: number;
  bytesConsumed: number;
  streamEnd: boolean;
}

export interface StreamEncoderOptions {
  profile?: ProfileValue;
  flags?: number;
  blockSize?: number;
  pledgedSize?: number | bigint;
  dict?: BytesLike | null;
  numThreads?: number;
}

export interface StreamDecoderOptions {
  dict?: BytesLike | null;
  numThreads?: number;
}

export declare function abiVersion(): number;
export declare function buildTier(): BuildTierValue;
export declare function compressBound(srcLen: number | bigint, opts?: CompressOptions): number;
export declare function compressInto(src: BytesLike, dst: Uint8Array, opts?: CompressOptions): number;
export declare function compress(src: BytesLike, opts?: CompressOptions): Buffer;
export declare function inspectFrame(src: BytesLike): FrameInfo;
export declare function decompressInto(src: BytesLike, dst: Uint8Array, opts?: DecompressOptions): number;
export declare function decompress(src: BytesLike, opts?: DecompressOptions): Buffer;
export declare function seekReadInto(archive: BytesLike, offset: number | bigint, dst: Uint8Array, opts?: { dict?: BytesLike | null }): number;
export declare function seekRead(archive: BytesLike, offset: number | bigint, length: number, opts?: { dict?: BytesLike | null }): Buffer;
export declare function trainDict(samples: readonly BytesLike[], maxDictBytes?: number): Buffer;
export declare function selectParams(hint: LinkHint, sample?: BytesLike | null): SelectedParams;
export declare function compressFile(inPath: string, outPath: string, opts?: CompressOptions): FileStreamStats;
export declare function decompressFile(inPath: string, outPath: string, opts?: { dict?: BytesLike | null }): FileStreamStats;
export declare function rsWideEncodeInto(dataShards: BytesLike, parityShards: Uint8Array, k: number, m: number, shardLen: number, numThreads?: number): void;
export declare function rsWideEncode(dataShards: BytesLike, k: number, m: number, shardLen: number, numThreads?: number): Buffer;
export declare function rsWideReconstruct(allShards: Uint8Array, presentMask: BytesLike, k: number, m: number, shardLen: number, numThreads?: number): void;

export declare class StreamEncoder {
  constructor(opts?: StreamEncoderOptions);
  init(): Buffer;
  writeBlockInto(src: BytesLike, dst: Uint8Array): number;
  writeBlock(src: BytesLike): Buffer;
  finish(): Buffer;
  readonly totalIn: bigint;
  readonly totalOut: bigint;
  readonly blockSize: number;
  readonly dictId: number;
  readonly frameSeq: number;
  readonly finished: boolean;
}

export declare class StreamDecoder {
  constructor(opts?: StreamDecoderOptions);
  init(hdr32: BytesLike): void;
  readFrameInto(src: BytesLike, dst: Uint8Array): StreamFrameResult;
  readonly totalIn: bigint;
  readonly totalOut: bigint;
  readonly pledgedSize: bigint;
  readonly blockSize: number;
  readonly dictId: number;
  readonly frameSeq: number;
  readonly finished: boolean;
}

export declare function createCompressStream(opts?: StreamEncoderOptions): Transform;
export declare function createDecompressStream(opts?: StreamDecoderOptions): Transform;
