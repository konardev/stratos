import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { Readable } from "node:stream";
import { pipeline } from "node:stream/promises";
import test from "node:test";

import {
  BuildTier,
  EXPECTED_ABI_VERSION,
  Flag,
  Format,
  NeedMoreInputError,
  Profile,
  STR5_HDR_BYTES,
  Status,
  StratosError,
  StreamDecoder,
  StreamEncoder,
  TxMode,
  abiVersion,
  buildTier,
  compress,
  compressBound,
  compressFile,
  compressInto,
  createCompressStream,
  createDecompressStream,
  decompress,
  decompressFile,
  decompressInto,
  inspectFrame,
  rsWideEncode,
  rsWideReconstruct,
  seekRead,
  selectParams,
  trainDict,
} from "../index.mjs";

function makeJsonPayload(rows) {
  let out = "";
  for (let i = 0; i < rows; i++) {
    out += `{"ts":${1798600000000 + i * 17},"svc":"api-gw","lvl":"INFO","lat_ms":${12 + (i % 40)},"bytes":${512 + ((i * 73) % 8192)}}\n`;
  }
  return Buffer.from(out, "utf8");
}

test("01_abi_version_and_bounds", () => {
  assert.equal(abiVersion(), EXPECTED_ABI_VERSION);
  const tier = buildTier();
  assert.ok(tier === BuildTier.CORE || tier === BuildTier.FULL);
  if (process.env.STRATOS_EXPECT_TIER === "1") assert.equal(tier, BuildTier.CORE);
  if (process.env.STRATOS_EXPECT_TIER === "2") assert.equal(tier, BuildTier.FULL);
  const lrmSrc = makeJsonPayload(256);
  const lrmWire = compress(lrmSrc, { profile: Profile.FAST, flags: Flag.DEFAULT_STORAGE | Flag.LONG_RANGE });
  assert.deepEqual(Buffer.from(decompress(lrmWire)), lrmSrc);
  const b1 = compressBound(65_536);
  assert.ok(b1 > 65_536);
  const b2 = compressBound(65_536, {
    profile: Profile.RPC,
    txMode: TxMode.FEC_GROUP,
    blockSize: 8192,
    fecK: 4,
    fecM: 2,
  });
  assert.ok(b2 > b1);
});

test("02_oneshot_profiles_inspect_seek_and_nonzero_slice", () => {
  const full = makeJsonPayload(1200);
  // Test non-zero byteOffset Uint8Array view!
  const src = new Uint8Array(full.buffer, full.byteOffset + 137, full.byteLength - 274);
  for (const profile of [
    Profile.TURBO,
    Profile.FAST,
    Profile.BALANCED,
    Profile.HIGH,
    Profile.ARCHIVAL_FAST,
    Profile.ARCHIVAL_MAX,
  ]) {
    const wire = compress(src, { profile, flags: Flag.DEFAULT_STORAGE });
    assert.ok(wire.byteLength < src.byteLength / 4);
    const info = inspectFrame(wire);
    assert.equal(info.format, Format.STR5);
    assert.equal(info.profile, profile);
    assert.equal(info.hasKnownSize, true);
    assert.equal(info.contentSize, BigInt(src.byteLength));
    const dec = decompress(wire);
    assert.equal(Buffer.compare(dec, src), 0);
    // Zero-alloc compressInto / decompressInto
    const dst = Buffer.allocUnsafe(src.byteLength);
    const n = decompressInto(wire, dst);
    assert.equal(n, src.byteLength);
    assert.equal(Buffer.compare(dst, src), 0);
    // O(1) STSK seek read
    const slice = seekRead(wire, 12_345, 777);
    assert.equal(Buffer.compare(slice, src.subarray(12_345, 12_345 + 777)), 0);
  }
  const bound = compressBound(src.byteLength);
  const cbuf = Buffer.allocUnsafe(bound);
  const cn = compressInto(src, cbuf, { profile: Profile.FAST });
  assert.ok(cn > 0 && cn < src.byteLength / 4);
});

test("03_dict_train_rpc_and_fail_closed", () => {
  const src = makeJsonPayload(1600);
  const samples = [];
  for (let off = 0; off + 2048 <= src.length && samples.length < 24; off += 2048) {
    samples.push(src.subarray(off, off + 2048));
  }
  const dict = trainDict(samples, 16_384);
  assert.ok(dict.length >= 256 && dict.length <= 16_384);

  const msg = src.subarray(0, 4096);
  const rwire = compress(msg, {
    profile: Profile.RPC_RATIO,
    txMode: TxMode.RPC_COMPACT,
    flags: Flag.FRAME_CHECK_32,
    dict,
  });
  const rinfo = inspectFrame(rwire);
  assert.equal(rinfo.format, Format.S5RP);
  assert.notEqual(rinfo.dictId, 0);
  assert.equal(rinfo.contentSize, BigInt(msg.length));

  assert.throws(
    () => decompress(rwire),
    (err) => err instanceof StratosError && err.code === Status.MISSING_DICT
  );
  const badDict = Buffer.from(dict);
  badDict[0] ^= 0xff;
  assert.throws(
    () => decompress(rwire, { dict: badDict }),
    (err) => err instanceof StratosError && err.code === Status.DICT_MISMATCH
  );
  const rdec = decompress(rwire, { dict });
  assert.equal(Buffer.compare(rdec, msg), 0);

  // Dictionary STR5 + O(1) seek
  const swire = compress(src, { profile: Profile.FAST, blockSize: 16_384, dict });
  assert.equal(Buffer.compare(decompress(swire, { dict }), src), 0);
  assert.equal(Buffer.compare(seekRead(swire, 20_000, 512, { dict }), src.subarray(20_000, 20_512)), 0);
});

test("04_s5pk_fec_and_select_params", () => {
  const src = makeJsonPayload(400);
  const sp = selectParams(
    { linkMbps: 50, latencyBudgetUs: 2000, lossRatePpm: 10_000, payloadBytes: 32_768 },
    src.subarray(0, 4096)
  );
  assert.equal(sp.txMode, TxMode.FEC_GROUP);
  assert.ok(sp.fecGroupK >= 2);

  const fwire = compress(src, {
    profile: Profile.RPC,
    txMode: TxMode.FEC_GROUP,
    flags: Flag.FRAME_CHECK_32,
    blockSize: 8192,
    fecK: 4,
    fecM: 2,
  });
  const fdec = decompress(fwire, { maxUncompressed: src.length + 1024 });
  assert.equal(Buffer.compare(fdec, src), 0);
});

test("05_incremental_streaming_backpressure_and_tamper", () => {
  const src = makeJsonPayload(2000);
  const enc = new StreamEncoder({
    profile: Profile.FAST,
    flags: Flag.FRAME_CHECK_32 | Flag.STREAM_DIGEST,
    blockSize: 32_768,
    pledgedSize: BigInt(src.length),
  });
  const parts = [enc.init()];
  for (let off = 0; off < src.length; off += 30_000) {
    parts.push(enc.writeBlock(src.subarray(off, Math.min(src.length, off + 30_000))));
  }
  parts.push(enc.finish());
  assert.equal(enc.finished, true);
  assert.equal(enc.totalIn, BigInt(src.length));

  const wire = Buffer.concat(parts);
  assert.equal(Buffer.compare(decompress(wire), src), 0);

  const dec = new StreamDecoder();
  dec.init(wire.subarray(0, STR5_HDR_BYTES));
  assert.equal(dec.pledgedSize, BigInt(src.length));
  const fbuf = Buffer.allocUnsafe(dec.blockSize + 4096);

  assert.throws(
    () => dec.readFrameInto(wire.subarray(STR5_HDR_BYTES, STR5_HDR_BYTES + 10), fbuf),
    NeedMoreInputError
  );

  let pos = STR5_HDR_BYTES;
  const out = [];
  while (true) {
    const r = dec.readFrameInto(wire.subarray(pos), fbuf);
    pos += r.bytesConsumed;
    if (r.streamEnd) break;
    out.push(Buffer.from(fbuf.subarray(0, r.bytesWritten)));
  }
  assert.equal(dec.finished, true);
  assert.equal(pos, wire.length);
  assert.equal(Buffer.compare(Buffer.concat(out), src), 0);

  // Tamper final digest byte -> ChecksumMismatch
  const bad = Buffer.from(wire);
  bad[bad.length - 1] ^= 0x01;
  const bdec = new StreamDecoder();
  bdec.init(bad.subarray(0, STR5_HDR_BYTES));
  let bpos = STR5_HDR_BYTES;
  assert.throws(
    () => {
      while (true) {
        const r = bdec.readFrameInto(bad.subarray(bpos), fbuf);
        bpos += r.bytesConsumed;
        if (r.streamEnd) break;
      }
    },
    (err) => err instanceof StratosError && err.code === Status.CHECKSUM_MISMATCH
  );
});

test("06_node_transform_stream_pipeline_and_truncation", async () => {
  const src = makeJsonPayload(2400);
  // Feed in prime-sized irregular chunks through Node Transform streams!
  const chunks = [];
  for (let off = 0; off < src.length; off += 3331) {
    chunks.push(src.subarray(off, Math.min(src.length, off + 3331)));
  }
  const compressed = [];
  await pipeline(
    Readable.from(chunks),
    createCompressStream({ profile: Profile.FAST, blockSize: 32_768 }),
    async function (source) {
      for await (const c of source) compressed.push(c);
    }
  );
  const wire = Buffer.concat(compressed);
  assert.ok(wire.length < src.length / 4);

  const wireChunks = [];
  for (let off = 0; off < wire.length; off += 197) {
    wireChunks.push(wire.subarray(off, Math.min(wire.length, off + 197)));
  }
  const out = [];
  await pipeline(
    Readable.from(wireChunks),
    createDecompressStream(),
    async function (source) {
      for await (const c of source) out.push(c);
    }
  );
  assert.equal(Buffer.compare(Buffer.concat(out), src), 0);

  // Truncated stream MUST reject in flush()
  await assert.rejects(
    pipeline(
      Readable.from([wire.subarray(0, wire.length - 12)]),
      createDecompressStream(),
      async function (source) {
        for await (const _c of source) {
          /* drain */
        }
      }
    ),
    (err) => err instanceof StratosError && err.code === Status.TRUNCATED
  );
});

test("07_bounded_ram_file_streaming", () => {
  const src = makeJsonPayload(1800);
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "stratos_node_"));
  try {
    const pIn = path.join(dir, "in.bin");
    const pS5 = path.join(dir, "out.s5");
    const pOut = path.join(dir, "restored.bin");
    fs.writeFileSync(pIn, src);

    const cst = compressFile(pIn, pS5, { profile: Profile.FAST, blockSize: 32_768 });
    assert.ok(cst.bytesWritten > 0 && cst.bytesWritten < src.length / 4);
    assert.ok(cst.peakMemBytes < 4_194_304);

    const dst = decompressFile(pS5, pOut);
    assert.equal(dst.bytesWritten, src.length);
    assert.ok(dst.peakMemBytes < 2_097_152);
    assert.equal(Buffer.compare(fs.readFileSync(pOut), src), 0);
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});

test("08_rs_wide_erasure_coding", () => {
  const k = 224;
  const m = 32;
  const shardLen = 1024;
  const data = Buffer.allocUnsafe(k * shardLen);
  for (let i = 0; i < data.length; i++) data[i] = (i * 131 + 17) & 0xff;
  const parity = rsWideEncode(data, k, m, shardLen);
  assert.equal(parity.length, m * shardLen);

  const stripe = Buffer.concat([data, parity]);
  const present = new Uint8Array(k + m).fill(1);
  for (let d = 0; d < 24; d++) {
    const idx = d * 9;
    present[idx] = 0;
    stripe.fill(0, idx * shardLen, (idx + 1) * shardLen);
  }
  for (let d = 0; d < 8; d++) {
    const idx = k + d * 3;
    present[idx] = 0;
    stripe.fill(0, idx * shardLen, (idx + 1) * shardLen);
  }
  rsWideReconstruct(stripe, present, k, m, shardLen);
  assert.equal(Buffer.compare(stripe.subarray(0, data.length), data), 0);

  // Drop 33 shards -> FEC_UNRECOVERABLE
  for (let i = 0; i < 33; i++) present[i] = 0;
  assert.throws(
    () => rsWideReconstruct(stripe, present, k, m, shardLen),
    (err) => err instanceof StratosError && err.code === Status.FEC_UNRECOVERABLE
  );
});
