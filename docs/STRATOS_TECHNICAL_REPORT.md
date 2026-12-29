# STRATOS Technical Report (v1.4.0 — Pure Blood Architecture)

**Status:** Development Snapshot `v1.4.0` (MIT License)  
**Implementation:** 100% Pure [Blood](https://github.com/anomalyco/blood) (`v0.0.25`, 10 modules, 19,179 LOC, **0 `unsafe` blocks**, **0 external C dependencies**)  
**Reference Benchmark Platform:** AMD Ryzen 9 9950X3D (16C/32T), DDR5, Blood `--release --opt 3 --lto full`, Med-5 every-run byte-exact verified  
**Primary Raw Logs:** [`docs/results_blood/09_blood_v1_4_full_frontier.txt`](results_blood/09_blood_v1_4_full_frontier.txt), [`docs/results_blood/10_blood_v1_4_roofline.txt`](results_blood/10_blood_v1_4_roofline.txt), [`docs/results_v5/03_native_competitors_with_zstd19.txt`](results_v5/03_native_competitors_with_zstd19.txt), [`docs/results_v5/08_domain_sota_matrix_v51.txt`](results_v5/08_domain_sota_matrix_v51.txt), [`docs/results_v4/12_blosc2_native.txt`](results_v4/12_blosc2_native.txt)

---

## 1. Executive Summary

**STRATOS** is a unified, memory-safe lossless compression and transmission architecture designed to eliminate the traditional three-library stack (`LZ4` for micro-latency packets, `Zstd` for general datacenter streams, and `libbsc` for high-density BWT archives) — plus external Reed–Solomon FEC libraries — inside a single ~1.1 MB executable and zero-dependency C11 shared library.

Following its full clean-room rewrite from C++/CUDA into pure **Blood** and four subsequent optimization cycles (`v1.1.0` → `v1.2.0` → `v1.3.0` → `v1.4.0`), STRATOS achieves **zero `unsafe` code** and **zero external C libraries** (including a complete clean-room, bounds-proved $O(n)$ SA-IS BWT replacing `libsais` and a pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` codec) while establishing a Pareto-leading frontier across all four operational regimes:

1. **Regime 1 — Single-Threaded RPC, Micro-Messages & MDS Burst FEC (`S5RP` / `S5PK`, `<256 KiB` RAM):**
   - Beats native C `LZ4` (`rpc`: **52.09%** vs. `51.82%` on 64 KiB Silesia, `3.84 GB/s` D) and `Zstd -1` (`rpc-ratio`: **64.40%** vs. `63.87%`, `1.55 GB/s` D) inside `<256 KiB` RAM, reaching **5.48 GB/s** (`12 µs` p50) on 64 KiB NDJSON, **3.83 GB/s** (`17 µs`) on 64 KiB telemetry, and **+10.42 pp** with trained prefix dictionaries on 4 KiB JSON.
   - `v1.4.0` upgrades `S5PK` `FEC_GROUP` from `XOR(K,1)` to **Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M = 1..=8`)** over $\mathbb{F}_{2^8}$ using a column-normalized Cauchy matrix ($C'_{0,j} = 1$ pure XOR for parity 0) and 64-byte `VPSHUFB` nibble-table SIMD: **0.002 ms** parity encode (`M=2`), **0.024 ms** 2-packet burst recovery + decode on 64 KiB, strictly inside **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`), while remaining 100% wire-compatible with `M=1` (`0.20 MiB`).
2. **Regime 2 — Multi-Core Datacenter LZ (`STR5-TURBO` / `FAST` / `BALANCED` / `HIGH`):**
   - **`turbo` (new in `v1.4.0`):** Lock-free `CODEC_TURBO` (`16K × u16` 32 KiB zero-epoch hash + call-free SIMD decode leaf) reaches **28.43 GB/s** raw decompression on 212 MB Silesia (`1T = 4.15 GB/s`) at **52.89%** (`12.31 GB/s` C) — **beating BOTH `LZ4` (`52.59%`, `26.91 GB/s` D) AND `Zstd -3` (`28.23 GB/s` D)** on unstructured Silesia decompression, and hitting **31.69 GB/s** (`enwik8`), **44.19 GB/s** (`source`), and **45.19 GB/s** (`ndjson`).
   - **`fast`** (now with 8-byte `u64` 4-stream Huffman decode) beats `Zstd -3` in **both ratio (+0.33 pp) and compression speed (+3.0%)** on Silesia (`68.55%` @ **7.20 GB/s C / 20.44 GB/s D**, `1T D = 1,701 MB/s`, `16T D = 17.54 GB/s`; `3.27 ms C / 1.09 ms D` on 16 MiB).
   - **`balanced`** beats `Zstd -12` by **+0.36 pp** at **3.11× compression speed** (`71.36%` @ **2.64 / 20.94 GB/s** on Silesia; **33.99 GB/s** D on NDJSON).
   - **`high`** (4 MiB Binary Search Tree optimal DP + 2-pass literal-Huffman pricing) **sweeps `Zstd -19` across all 4 Suite 2 corpora** (`silesia 74.06%`, `enwik8 70.59%`, `source 84.14%`, `ndjson 88.34%`) at **12.9–24.8 GB/s** decode while capping streaming `CStream HIGH` RAM at **3.98 MiB** (`<4.00 MiB`).
3. **Regime 3 — Zero-Schema Structured & Bypass Transforms (`STRD_V2`, `MED16_V2`, `BijE8E9`, S2):**
   - `v1.4.0` adds zero-const-write 48-ZMM `strd_fused_encode_s32` (with free in-register unsigned/signed min/max tracking), **1/2/4-bit SIMD column bit-packing (`STRD_ENC_PACK`)**, and **STLF-free 32-row batched zero-fill sparse decode**:
     - `turbo-Oracle32` reaches **78.82%** at **33.89 GB/s C / 30.63 GB/s D** — **beating schema-known `C-Blosc2` (`78.66% @ 31.34 GB/s C`) in both compression throughput (+8.1%) and ratio**!
     - `turbo` (zero schema) reaches **78.79%** at **28.67 GB/s C / 31.02 GB/s D**; `fast` (zero schema) reaches **81.21%** at **25.92 GB/s C / 30.51 GB/s D** (`-2.60%` auto overhead; **1T = 2.82 C / 5.01 GB/s D**, `+33.2%` 1T decode vs. `v1.3.0`); `1 GiB` telemetry reaches **82.11%** at **20.58 C / 21.79 GB/s D** (`0.95%` overhead, **88%** of raw DDR5 `memcpy`).
   - Automatic incompressible bypass reaches **42.77 GB/s C / 39.89 GB/s D** (**42.73 GB/s** raw = **88.0%** of the 16 MiB L3 copy bus), **3.55×** faster than `LZ4` with `0.000%` expansion (`8.000 bpb`).
   - Among general-purpose, zero-schema codecs, 4-strip ILP `MED16_V2` reaches **78.29%–79.72%** on 16-bit MRI (`5.54 GB/s` fast D) and **55.29%–55.50%** on 16-bit X-Ray.
4. **Regime 4 — Bounded-RAM BWT+QLFC Archival (`ARCH-FAST` / `ARCH-MAX`, `<=99.5 MiB` Receiver RAM):**
   - `arch-fast` (upgraded in `v1.4.0` with **globally optimal KL-divergence frequency quantization** + zero-frequency absent-symbol support inspired by `arXiv:2612.05965` and 16-region local adaptation) improves ratio on **every single corpus**: Silesia **75.56%** (`365 C / 2,299 D`, **5.42×** `libbsc BWT` D), Enwik8 **73.31%**, Source **84.18%**, NDJSON **90.63%** (`10.68×` @ `2,824 D`), Telemetry **82.35%** (`2,384 C / 6,614 D`).
   - `arch-max` (8 MiB SA-IS BWT + 16-tile `QLFC-v7+` with 2-input logit mixing & 32-bin SSE + adaptive `BijE8E9`+LZP) **sweeps native C `libbsc BWT+QLFC` in BOTH ratio AND decode speed across all 5 Suite 4 corpora (`silesia 77.35%`, `enwik8 76.03%`, `source 85.73%`, `ndjson 91.34%`, `telemetry 82.52%`) and 17 of 18 distinct compressible workloads** (`1.11×–14.3×` faster decode), leaving only legacy 1990s DEC Alpha `mozilla` trailing by `0.21 pp` (at `3.30×` faster decode).

**Candid Scope & Tradeoffs:** While `STR5-TURBO` now leads raw Silesia decompression at **28.43 GB/s** (`52.89%`), native `Zstd -3` (`28.23 GB/s` at `68.22%`) retains higher decode speed specifically at the 68% entropy-coded tier (vs. STRATOS `fast` `20.44 GB/s`); `C-Blosc2` (`typesize=32`) retains a raw 64 MB L3-warm decode edge (`35.53` vs. `31.52 GB/s`) while now trailing STRATOS in both compression throughput (`31.34` vs. `33.89 GB/s`) and ratio (`78.66%` vs. `78.82%–81.21%`); and specialized domain codecs (JPEG-LS/JXL, Parquet/ALP, multi-GB LZMA2/PAQ/CMIX, Brotli) target distinct problem classes outside general-purpose single-pass compression.

<p align="center">
  <img src="../assets/charts/pareto_frontier.png" alt="STRATOS v1.3.0 Pareto Frontier on Silesia 212 MB" width="100%" />
</p>

---

## 2. Codebase Architecture, Safety & Build Topology

STRATOS is structured as a single self-contained Blood package (`package.blood`) with `src/` as its sole compilation root. Legacy third-party reference repositories in `third_party/` are **never** linked, compiled, or imported by the production build.

### 2.1 Module Inventory (`src/*.blood`)

| Module | Lines | Bytes | Core Responsibilities |
|---|---:|---:|---|
| [`src/core.blood`](../src/core.blood) | 939 | 25,897 | Public types/enums (`Status`, `Format`, `Profile` incl. `Turbo`, `TxMode`, `Params` incl. `fec_group_m`, `LinkHint`, `FrameInfo`, `SeekEntry`, `MemStats`, `Dict`), `hash64` & $O(1)$-RAM `Hash64Stream`, Q8.8 entropy LUT, varints, call-free SIMD match/copy primitives, block-size & slack constants (`DECODE_SLACK = 96`) |
| [`src/entropy.blood`](../src/entropy.blood) | 1,651 | 57,660 | 4-stream 11-bit Huffman (2× unrolled 8-byte `u64` decode fast loop, packed `u32` LUT + 4B unaligned encode), 3-stream FSE/tANS (`LL`/`ML`/`OF`), 4-stream 10-bit FSE10 with exact compile-time `KL_LOG2_STEP` globally optimal frequency quantization (`100%` loop-proved) |
| [`src/lz.blood`](../src/lz.blood) | 2,946 | 124,026 | Unified LZ engine: `STR5-TURBO` (`16K × u16` 32 KiB zero-epoch hash + call-free SIMD decode leaf), `RPC` T0/T1, `DC5` (`Fast` 64K `hash6`, `Balanced` 4-way lazy, `High` 4 MiB Binary Search Tree `bt_find_and_insert` 2-pass DP optimal parser) + call-free 0-trap `dc_decode_seq_fast_leaf` & `wide_leaf` |
| [`src/ast.blood`](../src/ast.blood) | 3,589 | 155,627 | Zero-schema portable SIMD transforms: `u8x64.usdot` 4-quarter SAD autocorrelation, S2 & 8-slice ZIP bypass, zero-const-write 48-ZMM `STRD_V2` + SIMD 1/2/4-bit `STRD_ENC_PACK` + STLF-free 32-row batched zero-fill sparse decode, 4-strip ILP `MED16_V2`, bijective 25-bit `u8x64` `BijE8E9` |
| [`src/bwt.blood`](../src/bwt.blood) | 1,552 | 54,614 | Clean-room in-place $O(n)$ SA-IS BWT up to **8 MiB** (8-bit packed-`prev_c` for `<=4 MiB`, 1-bit-tag `SA_POS_MASK_23` for `4..8 MiB`), parallel 3-pass tiled LF scatter, zero-tail interleaved anchored InvBWT (`ARCH_ANCHOR_R = 32_768`) |
| [`src/archival.blood`](../src/archival.blood) | 2,880 | 119,768 | Regime 4 codecs: `ARCH-FAST` (32-tile parallel Sticky-M1FF + 16-region KL-optimal 10-bit rANS allowing zero-frequency absent symbols) & `ARCH-MAX` (16-tile `QLFC-v7+` with 2-input logit mixing & 32-bin SSE + `ARCH_TF_STRIDE` + adaptive `arch_lzp_select` + rolling-hash `arch_lzp_decode_leaf`) |
| [`src/container.blood`](../src/container.blood) | 3,521 | 162,780 | `STR5` (incl. lock-free `CODEC_TURBO = 5`), `S5RP`, `S5PK` + `XOR(K,1)` & Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M=1..=8`, column-normalized Cauchy + 64-byte `VPSHUFB` GF(2⁸)), `STSK` `O(1)` seek index, reusable `Engine` & bounded wave pools, `CStream`/`DStream`, `Dict.train`, `select_params`, and `@export` C11 ABI |
| [`src/cli.blood`](../src/cli.blood) | 218 | 8,998 | CLI front-end (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](../src/bench.blood) | 750 | 39,063 | Reproducible 4-regime, `STR5-TURBO`, `RS(8,2)` FEC, 18-domain, hardware DDR5 `memcpy` roofline & empirical Shannon ($H_0$, $H_1$) benchmark harness |
| [`src/stratos_tests.blood`](../src/stratos_tests.blood) | 1,133 | 54,334 | 17 unit/adversarial regression tests (incl. `v14_turbo_strd_pack_and_rs_fec_mds_regression`), `@budget(max_heap_allocs: 0)` verification, and VM-shrinking fuzz test |
| **Total** | **19,179** | **802,767** | **0 `unsafe` lines · 0 C dependencies · 0 lint warnings** |

### 2.2 Memory Safety & Compiler Guarantees

- **Zero `unsafe`:** Full-tree audit confirms zero `unsafe` keywords in executable code across all 10 `.blood` files (the word appears solely in two comments).
- **Compile-Time Bounds Elimination:** Hot sequence decode (`dc_decode_seq_fast_leaf`, `dc_decode_seq_wide_leaf`), Huffman/FSE loops, and SA-IS induction passes are structured as call-free `@inline(never)` leaves with explicit slice clamping (`src[0..n]`) and `DECODE_SLACK = 96` / `EMIT_SLACK = 96` buffer headroom so Blood's LLVM backend proves `0` bounds-check traps inside inner loops without `unsafe`.
- **Static Allocation Budgets:** Steady-state RPC compression/decompression is statically enforced via `@budget(max_heap_allocs: 0)` (`zero_alloc_rpc_steady` in `src/stratos_tests.blood:119`).
- **Explicit Arithmetic Semantics:** Wrapping hash, bit-packing, and pointer-index arithmetic is explicitly annotated with `@overflow(wrap)`, leaving non-annotated bounds and allocation arithmetic overflow-checked.
- **Portable SIMD Without `#ifdef`:** All vectorized paths use Blood's portable `std.simd` types (`u8x16`, `u8x32`, `u8x64`, `i8x64`, `i32x16`), lowering cleanly to AVX-512 / Zen 5 (`vpdpbusd` via `u8x64.usdot`), AVX2, or Apple Silicon NEON without architecture-specific source forks.

---

## 3. Wire Formats, Transport Primitives & C11 ABI

STRATOS exposes four tightly coupled wire structures sharing one versioned specification (`STR5_VERSION = 1`, `ABI_VERSION = 1.0`):

### 3.1 `STR5` Container (Storage & Streaming)

- **32-Byte Stream Header:** Magic `"STR5"` (`0..4`), version (`4`), profile (`5`), `TxMode` (`6`), `b_log` (`7`, valid `12..=23` representing `4 KiB` to `8 MiB`), 16-bit flags (`8..10`, upper 12 bits strictly zero-checked), 16-bit header integrity hash (`10..12`, `HDR_HASH_SEED`), 32-bit `dict_id` (`12..16`), 64-bit `content_size` (`16..24`, `u64::MAX` when streaming), 64-bit `stream_id` (`24..32`).
- **16-Byte Per-Frame Header:** Compressed payload length (`u32`), uncompressed block length (`u32`), codec tag (`u8`: `0=RAW`, `1=RPC`, `2=DC_AST`, `3=ARCH_FAST`, `4=ARCH_MAX`, `5=TURBO`, `0xFF=EOS`), frame flags (`u8`), 16-bit sequence check (`seq & 0xFFFF`), optional 32-bit per-frame `frame_hash32` (`FLAG_FRAME_CHECK_32`).
- **Order-Independent Stream Digest (`FLAG_STREAM_DIGEST`):** 8-byte trailer storing $\bigoplus_{b} \text{hash64}(\text{block}_b, \text{seed} \oplus b)$, allowing lock-free atomic CAS accumulation during parallel decompression without sequential hashing bottlenecks.

### 3.2 `S5RP` Compact RPC Frame (`<=256 KiB`)

- **8-Byte Base Header:** Magic `"S5RP"` (`0..4`), flags byte (`4`: bit 0 = 32-bit payload checksum, bit 1 = 4-byte `dict_id` present, bit 2 = `RpcRatio` T1 mode; bits 3..7 strictly zero-checked), 24-bit uncompressed length (`5..8`, max `262,144` bytes).
- Executes inside a reusable ~156 KiB `RpcCtx` with zero steady-state heap allocations. Messages `>64 KiB` with a dictionary chunk cleanly into `64 KiB` dictionary-prefixed blocks.

### 3.3 `S5PK` Self-Resyncing Packets & Integrated `XOR(K,1)` / MDS `RS(K, M)` FEC

- **28-Byte Packet Header + 4-Byte Trailer Checksum:** 4-byte sync pattern (`0x53 0x35 0xA7 0x5A`), version (`4`), packet type/flags (`5`: `S5PK_FLAG_RS_MODE = 0x10`, `S5PK_FLAG_LAST = 0x20`, `S5PK_FLAG_DICT = 0x40`, `S5PK_FLAG_PARITY = 0x80` for `XOR(K,1)`, `S5PK_FLAG_RS_PARITY = 0x81` for `RS(K,M)`), 16-bit header hash (`6..8`), 32-bit `stream_id`, 32-bit `seq`, 16-bit FEC `group_id`, `fec_k` (`2..32`), `fec_idx`, `ulen`, `plen`, optional 4-byte `dict_id`, payload, and 32-bit packet hash.
- **Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M = 1..=8`, `v1.4.0`):**
  - Uses a compile-time **column-normalized Cauchy matrix** over $\mathbb{F}_{2^8}$ ($p(x)=x^8+x^4+x^3+x^2+1$, `0x11D`): $C'_{p, j} = (32 + j) \cdot (p \oplus (32 + j))^{-1}$, guaranteeing every square $e \times e$ submatrix ($e \le 8$) is invertible (full MDS optimality) while **$C'_{0, j} = 1$** so parity 0 executes as pure 32-byte SIMD XOR.
  - Payload linear combinations use a 2×-unrolled 128-byte/iter portable `u8x64.swizzle` (`VPSHUFB`) nibble-table kernel (`gf256_mul_add_simd`) over `[len_le32 || raw_packet]`, recovering both exact lengths and exact packet bytes for **any `1..=M` missing packets** (including burst drops, trailing singletons, and even all-data-dropped `RS(4,4)`).
  - Measured on 64 KiB (`8 × 8 KiB`, `RS(8,2)`): **0.002 ms** parity generation (`M=2`), **0.024 ms** 2-packet burst recovery + full decode, inside **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`). `M=1` preserves legacy `S5PK_FLAG_PARITY` wire compatibility verbatim.
- **Zero Silent Loss & Duplicate-Free Streaming:**
  - `S5PK_FLAG_LAST` commits the final packet of a message so terminal truncation is always rejected (`Truncated` one-shot / `NeedMoreInput` streaming).
  - Trailing partial groups—including single-packet tails—emit trailing parity packets (`XOR(1,1)` or `RS(1,M)`), enabling recovery of any terminal loss.
  - Streaming `DStream` drains all trailing parity packets after an intact or recovered final packet before returning `StreamEnd`, preventing duplicate message delivery on stream reuse while never stalling when a redundant trailing parity itself was dropped.
  - `DStream.resync()` scans byte-by-byte for valid `S5PK` sync + version + 16-bit header hash to recover mid-stream after burst corruption.

### 3.4 `STSK` `O(1)` Random-Access Seek Index

- Appended after the `STR5` stream digest when `FLAG_WRITE_SEEK_TBL` is set: 8-byte header (`"STSK"` + `n_frames: u32`), `n_frames × 12`-byte entries (`comp_size: u32`, `uncomp_size: u32`, `flags: u32`), and a **32-byte `"S5SK"` locator footer** containing total table size, total uncompressed bytes, frame count, uniform block size (`ublk`), frames start offset, and a 32-bit footer checksum.
- **Complete Frame-Boundary Integrity:** Both one-shot and streaming validators maintain a running `Hash64Stream` over every actual `(STR5_FRAME_HDR + clen, ulen)` pair (`actual_dir_h`) and verify exact equality against `stsk_dir_h` hashed from the `STSK` entries, plus uniform-block consistency and footer checksum — preventing forged or shifted-boundary seek tables even when checksums are recomputed. Supports `>65,536` frames cleanly.
- **Measured Latency:** On the 212 MB Silesia archive (`203` frames), index load takes **0.007 ms** and a 4 KiB random-access seek + decode takes **0.718 ms p50** (byte-exact verified).

### 3.5 Persistent Raw-Prefix Dictionaries & Adaptive Link Selector

- **`Dict.train(samples, max_bytes)`:** Extracts and frequency-ranks 32-byte substrings across sample payloads (up to `64 KiB`), placing the **hottest chunks at the tail** of the prefix dictionary so LZ matches against them emit minimal offsets. Identified by a non-zero 32-bit `dict_id` enforced fail-closed (`MissingDict` / `DictMismatch`). Improves 4 KiB NDJSON compression from `55.21%` → **`65.63%` (+10.42 pp)**.
- **`select_params(LinkHint, sample)`:** Automatically selects `Profile`, `TxMode`, block size, and `fec_group_k` from link bandwidth (`link_mbps`), latency budget (`latency_budget_us`), packet loss (`loss_rate_ppm`), payload size, and a quick sample probe (`is_block_incompressible` + stride detection).

### 3.6 C11 `@export` Shared Library ABI

Blood generates a strict `-std=c11 -Wall -Wextra -Werror` compliant `stratos.h` directly from `@export` declarations in `src/container.blood`:

| Exported Symbol | Signature | Semantics |
|---|---|---|
| `stratos_abi_version` | `uint32_t (void)` | Packed `(1 << 16) | 0` (`ABI_VERSION`) |
| `stratos_compress_bound` | `uint64_t (uint64_t src_len, uint8_t profile, uint8_t tx_mode, uint32_t flags)` | Exact worst-case destination buffer size |
| `stratos_compress_buf` | `int64_t (const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len, uint8_t profile, uint8_t tx_mode, uint32_t flags, uint32_t num_threads)` | Returns `>= 0` compressed bytes or negative `Status` code (`-1..-99`) |
| `stratos_decompress_buf` | `int64_t (const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len, uint32_t num_threads)` | Auto-detects `STR5`/`S5RP`/`S5PK`; returns `>= 0` decoded bytes or negative `Status` code |

---

## 4. Core Algorithmic Engines

### 4.1 Entropy Coding (`src/entropy.blood`)

- **4-Stream 11-Bit Huffman:** Canonical length-limited codes (`<=11` bits) with 4 interleaved bitstreams for ILP. `v1.3.0` packs code/length pairs into a single `u32` LUT entry with 4-byte unaligned loads in `huf_encode_1stream` and removes the `+16`-byte repeat-table bias in `huf_encode_with_counts`.
- **3-Stream FSE / tANS:** Separate normalized state tables for literal lengths (`LL_MAXSYM = 35`), match lengths (`ML_MAXSYM = 52`), and offset codes (`OF_MAXSYM = 25`, supporting offsets up to `4 MiB - 1`). Uses exact `log2_q8` table selection (`choose_fse_table`) and `fse_of_log = 9` in `HIGH` mode.
- **4-Stream 10-Bit FSE10:** General byte-alphabet 10-bit tANS coder used where 11-bit Huffman loses to fractional-bit symbol probabilities (e.g., low-entropy `STRD_V2` residual columns and `MED16_V2` streams).

### 4.2 Unified LZ Engine (`src/lz.blood`)

- **Register-Level Hash Collision Rejection:** Every `u32` hash slot packs a 24-bit epoch-shifted position (`POS_MASK_24`, `TAG_EPOCH_MAX = 0x00FC_0000`) plus an **8-bit hash fingerprint tag** in bits `24..31`, rejecting ~99.6% of false candidates in registers before touching L2/L3 cache.
- **64-Bit Packed Sequence & 1-Refill Fast Path:** `pack_seq` packs `(ll:18 | ml:18 | of_val:22 | of_code:5)` into a single `u64`. Decode table entries pack `(base:32 | add_bits:8 | nb_bits:8 | new_state:15 | long_flag:1)` so `(e_ll | e_ml | e_of) as i64 >= 0` guarantees a single 64-bit bit-buffer refill covers all 3 FSE updates + extra bits on >99.9% of sequences.
- **Call-Free Zero-Trap Decode Leaves (`v1.3.0`):** `dc_decode_seq_fast_leaf` (`<=2 MiB`, preserving peak throughput for `FAST`/`BALANCED`/`RPC`) and `dc_decode_seq_wide_leaf` (`>2 MiB` up to `4 MiB` for `HIGH`) eliminate nested calls and prove `0` loop bounds traps via `DECODE_SLACK = 96` and `u8x16.swizzle` overlap match copies, boosting 1T Silesia `fast` decode by **+12.9%** (`1,344 → 1,518 MB/s`).
- **`STR5-HIGH` 4 MiB Binary Search Tree Optimal DP (`v1.3.0`):**
  - One-shot `HIGH` blocks (`span > 700_000`, default `4 MiB`) run a clean-room 4 MiB **Binary Search Tree (`bt_find_and_insert`)** alongside `h3`/`hash4` match finding. Comparisons run against the full block `src_full[0..full_n]` while emitted match lengths clamp to `sb_end - p`, splicing subtrees only at `l >= 256 || p + l >= full_n` so cross-subblock LCP invariants remain exact.
  - Sub-block 0 executes a **2-pass exact cost refinement** via an $O(1)$ reserved epoch bump, feeding true literal-Huffman bit costs (`prev_huf.len[b] * 256`) and exact FSE sequence costs into the backward/forward DP with `step_cap = 36` plus long-match checkpoints `[40, 44, 48, 56, 64, 80, 96, 128]`.
  - Streaming `CStream HIGH` uses `512 KiB` blocks on the compact hash-chain path to remain strictly under the `4.00 MiB` RAM cap (**3.98 MiB** measured).

### 4.3 Zero-Schema Portable SIMD AST (`src/ast.blood`)

Without schemas or user flags, every datacenter and archival block passes through an ultra-lightweight classifier:

1. **Incompressible / ZIP Bypass:** Computes second-order collision sum $S_2 = \sum_c n_c (n_c - 1)$ across 4 sample slices (`is_block_incompressible`) or 8 slices (`is_block_incompressible_arch` for archival blocks) plus fast 4-byte repeat & lag-SAD checks (`sad_lag_bytes` using `u8x64.usdot`). Flat blocks short-circuit to `CODEC_RAW` with zero expansion (`40.69 GB/s C / 38.26 GB/s D` on random data; `15.37 GB/s C / 22.19 GB/s D` on ZIP archives).
2. **`STRD_V2` Fixed-Stride Telemetry Transform (Strides `2..64`):**
   - Uses 4-quarter `u8x64.usdot` SAD autocorrelation + constant-row validation to identify fixed-width binary structs automatically.
   - `v1.3.0` introduces an in-register **48-ZMM `strd_fused_encode_s32`** kernel (computing `const_mask` for free during transpose and specializing `!has_d2`), a zero-copy L2-hot **`strd_fused_decode_s32_direct`** inverse kernel, adaptive row sampling (`s_rows = 2048` for `rows <= 2048 || rows > 32768`, `512` for 1 MiB blocks), an `h1 <= 32` second-order delta gate, and sample-first zero-histogram sparse detection.
   - Delivers **22.43 GB/s C / 29.78 GB/s D** on 64 MB 32-byte telemetry (**+16.4% C / +12.1% D** vs. `v1.2.0`; **1T +34.0% C** to `2,638 MB/s`) with **7.03%** auto-detection overhead vs. a hardcoded oracle (`-1.52%` on 1 GiB telemetry).
3. **`MED16_V2` 16-Bit Raster Transform:** Dual-slice coarse-to-fine width detection with sub-harmonic verification, 4-strip lockstep ILP MED predictor/reconstructor (`med16_v2_reconstruct_4strip_leaf`), and 8-bucket ZigZag entropy coding (`mr`: **78.29%** @ `5.19 GB/s D` fast, **79.72%** archival; `x-ray`: **55.28%** fast, **55.50%** archival; `ood5`: **65.92%** archival).
4. **`BijE8E9` Bijective x86/x86-64 Filter:** Portable `u8x64` SIMD scan for `0xE8`/`0xE9` CALL/JMP opcodes with 25-bit bijective target conversion (zero escape overhead, zero out-of-range corruption) gated by a target-concentration detector so non-executable data is never touched. Chains cleanly with adaptive LZP (`ARCH_TF_BCJ_LZP`) to hit **72.66%** on Windows DLLs (`ood1`, `+3.41 pp` over `libbsc`) and **64.43%** on `ooffice` (`+5.97 pp` over `libbsc`).

### 4.4 Pure-Blood 8 MiB SA-IS BWT & `QLFC-v7+` Archival Engine (`src/bwt.blood`, `src/archival.blood`)

- **In-Place $O(n)$ SA-IS BWT (`<=8 MiB`):**
  - Eliminates `libsais` completely. Uses a single `histogram256` per block and an L2-hot 512 KiB `t_bits` array instead of multi-MB auxiliary tables.
  - For `n <= 4 MiB`, packs `prev_c = src[j - 1]` into bits `22..29` of every `sa[i]` slot (`SA_POS_MASK = 0x003F_FFFF`), breaking the serial `src[j] → bkt[c] → sa[pos]` cache-miss chain and removing 4M random `src[su - 1]` loads in final BWT output.
  - For `4 MiB < n <= 8 MiB` (`v1.3.0`), `sais_seed_lms_u8_big` / `sais_induce_u8_lms_big` / `sais_induce_u8_final_bwt_big` use 23-bit positions (`SA_POS_MASK_23 = 0x007F_FFFF`) with 1-bit tags (`SA_TAG_S`) while keeping `<=4 MiB` untouched.
  - Default one-shot `ARCH-MAX` selects `4 MiB` blocks for inputs `<=8 MiB` (preserving multi-core parallelism and optimal `xml 93.00%`) and **`8 MiB` blocks for inputs `>8 MiB`**.
- **Parallel 3-Pass Tiled LF & Zero-Tail Anchored InvBWT:** Emits one anchor every `ARCH_ANCHOR_R = 32_768` bytes (`256` anchors per `8 MiB` block), enabling parallel 3-pass tiled LF scatter and 8-way interleaved inverse BWT with zero sequential tail.
- **`ARCH-FAST`:** 32-tile parallel Sticky-M1FF + 10-bit L1D-hot LUT rANS (`2.30 GB/s` Silesia D, `2.65 GB/s` NDJSON D, `5.59 GB/s` telemetry D).
- **`ARCH-MAX` (`QLFC-v7+`):**
  - Clean-room quantized local frequency coding (`QLFC`) split into **16 parallel tiles** for `>4 MiB` blocks (`8` tiles `>=2.5 MiB`, `4` tiles `>=256 KiB`) with L1D-hot per-tile models (~290 KiB each, 0 extra heap overhead for `v7+` upgrades).
  - Binary carryless 32-bit range coder using compile-time fixed-point integer `STRETCH`/`SQUASH` logit tables (zero `libm`), **2-input logit mixing**, **32-bin interpolated single-cache-line `sse_eval_fast`**, `KT_SH_FP` (`sh=5`), and refined exponent/mantissa contexts (`FP_R_EXP2_P4`, `FP_R_MANT2_P4`, `FP_R_MANT_LO_SYM`).
  - **Adaptive LZP (`arch_lzp_select`):** Runs `min_len=64` first; if shrinkage `>=10%`, probes `min_len=128`; disables LZP when `saved128 >= 25% && avg < 512 B` (preventing short-tag BWT fragmentation on XML, yielding `xml 93.00%`), keeps `min_len=128` when `saved128 >= 5%` (`nci 95.98%`, `samba 81.61%`), otherwise retains `min_len=64`. Decoding uses the 6× faster rolling-hash `arch_lzp_decode_leaf`.
  - **Archival Stride Path (`ARCH_TF_STRIDE`):** Detects structured columns before BWT and encodes per-column deltas with Order-0 Huffman (`telemetry 82.52% @ 2.27 GB/s D`, `sao 37.11% @ 256 MB/s D`).

---

## 5. Memory Architecture & Verified Ceilings

STRATOS enforces strict, explicitly accounted memory ceilings across both streaming (`CStream`/`DStream`) and parallel one-shot execution:

| Mode / Path | Block Size | Measured / Proven Peak RAM | Public Ceiling | Architectural Mechanism |
|---|---:|---:|---:|---|
| `CStream` / `DStream` `RPC` (+ `XOR(8,1)` FEC) | `<=64 KiB` (`8 KiB` FEC) | **0.20 MiB** Enc / **0.17 MiB** Dec | **`< 0.25 MiB` (256 KiB)** | Compact `RpcCtx` + bounded in-place FEC parity accumulator |
| `CStream` / `DStream` `FAST` | `1 MiB` | **2.84 MiB** Enc / **0.90 MiB** Dec | `< 4.00 MiB` | Single reusable `WorkerEnc` / `WorkerDec` |
| `CStream` / `DStream` `HIGH` | `512 KiB` (stream) | **3.98 MiB** Enc / **0.90 MiB** Dec | **`< 4.00 MiB`** | `effective_block_size` caps `CStream HIGH` at `512 KiB` (hash-chain DP); one-shot `HIGH` uses `4 MiB` BT4 |
| `CStream` / `DStream` `ARCHIVAL_MAX` | `4 MiB` (stream) | **10.53 MiB** Enc / **3.54 MiB** Dec | `< 16.00 MiB` | Single archival workspace; `4 MiB` cap in streaming mode |
| One-Shot `ARCH-MAX` (`8 MiB` blocks, 32T) | `8 MiB` | **<= 98.8 MiB** receiver | **`<= 128 MiB`** | `6 × 8.25 MiB` ent (`49.5`) + `32 × 0.29 MiB` `QlfcModel` (`9.3`) + `1 × 40.0 MiB` BWT (`40.0`) = **`98.8 MiB`**; dynamic `wave_cap <= max_ent_w + req_t/2` |
| One-Shot `ARCH-MAX` (`4 MiB` blocks, 32T) | `4 MiB` | **<= 100.3 MiB** receiver | **`<= 128 MiB`** | `12 × 4.25 MiB` ent + `32 × 0.29 MiB` `QlfcModel` + `2 × 20.0 MiB` BWT = **`100.3 MiB`** |
| One-Shot `ARCH-FAST` (`4 MiB` blocks, 32T) | `4 MiB` | **<= 97.6 MiB** receiver | **`<= 128 MiB`** | `4` disjoint lanes: `4 × 4.4 MiB` ent + `4 × 20.0 MiB` BWT = **`97.6 MiB`** |
| 1,000,000-Frame Archive Directory | Any | **$O(1)$ (`64 × FrameRef` stack array)** | **`<= 128 MiB`** | Wave-bounded 64-entry fixed stack directory prevents unbounded `Vec<FrameRef>` growth |

In addition, uniform non-archival multi-frame `STR5` inputs (`total_frames <= 4096`) take a **zero-copy `par_for_chunks_mut`** path directly into the caller's destination buffer, with a mutex-free `CODEC_RAW` fast path for incompressible blocks.

---

## 6. Empirical Evaluation (`v1.4.0`)

**Methodology:** All STRATOS `v1.4.0` figures were captured on an idle AMD Ryzen 9 9950X3D (32T) using `stratos.exe` built with Blood `v0.0.25` (`BLOOD_CPU=native`, `--release --opt 3 --lto full`). Every measurement is the **median of 5 iterations (Med-5)** with **every-run byte-exact verification (`YES`)** against the original input. Native C competitors (`LZ4`, `Zstd -1..-19`, `libbsc BWT/ST6+QLFC`, `C-Blosc2 3.10.1`) were measured on the same machine under identical Med-5 byte-exact verification.

### 6.1 Regime 1 — 1T RPC, Micro-Messages & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Profile | Size | Red% | 1T Compress (MB/s) | Comp p50 / p99 | 1T Decompress (MB/s) | Dec p50 / p99 |
|---|---|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | `rpc` (T0) | 4 KiB | 42.18% | 627.6 | `0.007 / 0.032 ms` | 2,891.0 | `0.001 / 0.020 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 4 KiB | 54.23% | 230.7 | `0.018 / 0.028 ms` | 767.0 | `0.005 / 0.009 ms` |
| `silesia.bin` | `rpc` (T0) | 64 KiB | **52.09%** *(vs `LZ4` 51.82%)* | 659.4 | `0.115 / 0.179 ms` | **3,837.8** | `0.017 / 0.083 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 64 KiB | **64.40%** *(vs `Zstd -1` 63.87%)* | 271.3 | `0.258 / 0.504 ms` | **1,545.3** | `0.045 / 0.082 ms` |
| `silesia.bin` | `rpc` (T0) | 256 KiB | 53.69% | 733.5 | `0.392 / 0.572 ms` | 4,159.0 | `0.068 / 0.107 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 256 KiB | 65.78% | 271.9 | `1.029 / 2.085 ms` | **1,635.5** | `0.179 / 0.240 ms` |
| `ndjson_logs` | `rpc` (T0) | 64 KiB | 71.95% | 913.2 | `0.071 / 0.079 ms` | **5,482.8** | **`0.012 / 0.014 ms`** |
| `ndjson_logs` | `rpc-ratio` (T1) | 64 KiB | **81.44%** | 456.6 | `0.143 / 0.171 ms` | **2,517.7** | `0.026 / 0.031 ms` |
| `real_source_code` | `rpc-ratio` (T1) | 64 KiB | 75.94% | 353.9 | `0.177 / 0.257 ms` | **1,781.0** | `0.035 / 0.048 ms` |
| `binary_telemetry` | `rpc` / `rpc-ratio` | 64 KiB | **78.88%** | **831.0** | `0.079 / 0.086 ms` | **3,834.8** | `0.017 / 0.020 ms` |

- **Trained Prefix Dictionary (`S5RP`, 4 KiB NDJSON, `dict_id=1026233423`):** `55.21% → 65.63%` (**+10.42 pp**, `EXACT=YES`).
- **SIMD MDS `RS(8,2)` FEC (`S5PK`, 64 KiB = `8 × 8 KiB` + 2 parities):** Parity encode **0.002 ms** (`M=2`), 2-packet burst recovery + full decode **0.024 ms**, streaming peak RAM **148.0 KiB Enc / 168.6 KiB Dec** (`<< 256 KiB`, `EXACT=YES`).

### 6.2 Regime 2 & 3 — Datacenter (`STR5`) & Structured Telemetry (32T)

| Corpus | Codec / Profile | Red% (Ratio) | Compress (MB/s) | Decompress (MB/s) | Key Comparison |
|---|---|---:|---:|---:|---|
| `silesia.bin` (212 MB) | **STRATOS `turbo`** *(new)* | **52.89%** (2.12×) | **12,310.3** | **28,434.8** | Beats **both `LZ4` (`52.59%`, `26.91 GB/s` D) AND `Zstd -3` (`28.23 GB/s` D)** on unstructured D (`1T D = 4,151.4 MB/s`) |
| `silesia.bin` (212 MB) | **STRATOS `fast`** | **68.55%** (3.18×) | **7,203.9** | **20,444.4** | Beats `Zstd -3` (`68.22%`, `6,995 C`) in **both ratio & C speed** (`+1.47 GB/s` D vs `v1.3.0`; `1T D = 1,700.8 MB/s`; `16T D = 17,535.4 MB/s`; 16 MiB `3.27 / 1.09 ms`) |
| `silesia.bin` (212 MB) | **STRATOS `balanced`** | **71.36%** (3.49×) | **2,635.8** | **20,937.0** | Beats `Zstd -12` (`71.00%`, `848 C`) by **+0.36 pp** at **3.11× C speed** (`+2.42 GB/s` D vs `v1.3.0`) |
| `silesia.bin` (212 MB) | **STRATOS `high`** | **74.06%** (3.86×) | 89.0 | **13,143.7** | Beats `Zstd -19` (`73.01%`, `126 C`) by **+1.05 pp** (`+3.05 GB/s` D vs `v1.3.0`) |
| `enwik8` (100 MB) | **STRATOS `turbo` / `fast` / `high`** | **45.35% / 61.61% / 70.59%** | 9,466 / 5,846 / 73.8 | **31,688** / 23,433 / 12,898 | `turbo` `+2.43 pp` over `LZ4` at `31.7 GB/s` D; `high` `+1.52 pp` over `Zstd -19` |
| `real_source_code` (41 MB) | **STRATOS `turbo` / `fast` / `high`** | **66.76% / 77.75% / 84.14%** | 13,424 / 5,641 / 58.5 | **44,188** / 23,274 / 15,538 | `turbo` hits **44.19 GB/s D**; `high` `+0.44 pp` over `Zstd -19` at `15.5 GB/s` D |
| `ndjson_logs` (68 MB) | **STRATOS `turbo` / `fast` / `high`** | **73.52% / 83.23% / 88.34%** | 17,719 / 10,170 / 74.9 | **45,187** / 33,188 / **24,767** | `turbo` hits **45.19 GB/s D**; `balanced` `33.99 GB/s` D; `high` `+0.07 pp` over `Zstd -19` at **24.77 GB/s D** |
| `binary_telemetry` (64 MB) | **STRATOS `turbo-Oracle32`** | **78.82%** (4.72×) | **33,891.1** | 30,630.8 | Beats schema-known `C-Blosc2` (`78.66% @ 31.34 GB/s C`) in **both C speed (+8.1%) & ratio**! |
| `binary_telemetry` (64 MB) | **STRATOS `turbo` / `fast`** *(zero schema)* | **78.79% / 81.21%** | **28,671 / 25,924** | **31,017 / 30,510** | `fast` **+22.21 pp** over `Zstd -19` at **214× C**; **+2.55 pp** over `Blosc2`; `1T = 2,823 / 5,010 MB/s` (`+33.2%` D); auto overhead **`-2.60%`** |
| `telemetry_1gib` (1 GiB) | **STRATOS `turbo` / `fast`** *(zero schema)* | **79.70% / 82.11%** | **21,925 / 20,585** | **20,712 / 21,785** | `fast` saturates **88%** of raw DDR5 `memcpy` (`24.83 GB/s`), auto overhead **`0.95%`** |
| `ood3_struct24` / `ood4_struct44` | **STRATOS `fast`** | **85.57% / 91.85%** | 10,660 / 15,758 | 23,916 / 28,645 | Unseen strides (`24B`, `44B`) auto-detected with zero configuration |
| `random_incompressible` (16 MB) | **STRATOS `fast`** | **0.00%** (1.00×) | **42,766.3** | **39,888.8** | **3.55× C / 2.26× D** faster than `LZ4` (`12.04 / 17.67 GB/s`); **5.40× C** vs `Zstd -1` |
| `ood6_zip_archives` (104.6 MB) | **STRATOS `fast`** | 0.06% | **14,576.6** | **23,216.1** | Instant high-entropy passthrough |

<p align="center">
  <img src="../assets/charts/high_vs_zstd19.png" alt="STRATOS high vs Zstd -19 across all 4 standard benchmarks" width="100%" />
</p>

<p align="center">
  <img src="../assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Incompressible Data Bypass" width="100%" />
</p>

### 6.3 Regime 4 — Archival Suite & 18-Domain SOTA Matrix (32T, `<=99.5 MiB` Receiver RAM)

#### Suite 4 Core Corpora (`STRATOS` vs. Native C `libbsc BWT+QLFC` & `ST6+QLFC`, 4 MiB)

| Corpus | `ARCH-FAST` (R / C / D) | `ARCH-MAX` (R / C / D) | `libbsc BWT` (R / C / D) | `libbsc ST6` (R / C / D) | `ARCH-MAX` vs. `libbsc BWT` |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **75.56%** · 365 / **2,299** | **77.35%** · 232 / **511** | 77.09% · 308 / 424 | 77.11% · 307 / 299 | **+0.26 pp** · **1.21× D** (`1.71×` vs `ST6`) |
| `enwik8` (100 MB) | **73.31%** · 311 / **2,003** | **76.03%** · 185 / **478** | 75.51% · 292 / 431 | 75.27% · 319 / 207 | **+0.52 pp** · **1.11× D** (`2.31×` vs `ST6`) |
| `real_source_code` (41 MB) | **84.18%** · 272 / **2,415** | **85.73%** · 132 / **732** | 85.67% · 225 / 318 | 85.54% · 248 / 182 | **+0.06 pp** · **2.30× D** (`4.02×` vs `ST6`) |
| `ndjson_logs` (68 MB) | **90.63%** · 345 / **2,824** | **91.34%** · 147 / **766** | 91.22% · 276 / 592 | 91.19% · 483 / 383 | **+0.12 pp** · **1.29× D** (`2.00×` vs `ST6`) |
| `binary_telemetry` (64 MB) | **82.35%** · 2,384 / **6,614** | **82.52%** · 1,372 / **2,716** | 57.38% · 147 / 184 | 62.54% · 136 / 121 | **+25.14 pp** · **14.76× D** (`22.4×` vs `ST6`) |

#### 18-Domain Real-World SOTA Matrix (`STRATOS arch-max` vs. `libbsc BWT` & `Zstd -19`)

| Domain (Size) | `STRATOS fast` (R / C / D) | `STRATOS arch-max` (R / C / D) | `libbsc BWT` (R / C / D) | `Zstd -19` (R%) | `arch-max` vs. `libbsc` |
|---|---|---|---|---:|---|
| `sao` StarCat (7.3 MB) | 36.39% · 5,078 / 13,792 | **37.11%** · 121 / **253** | 35.51% · 29 / 24 | 30.70% | **+1.60 pp · 10.52× D** |
| `mr` 16b MRI (10.0 MB) | 78.29% · 3,359 / 5,536 | **79.72%** · 65 / **161** | 77.42% · 57 / 72 | 67.48% | **+2.30 pp · 2.24× D** |
| `x-ray` 16b XR (8.5 MB) | 55.29% · 2,844 / 4,436 | **55.50%** · 45 / **112** | 55.18% · 27 / 36 | 37.24% | **+0.32 pp · 3.11× D** |
| `ood5` 16b SciImg (31.7 MB) | 56.05% · 5,870 / 9,293 | **65.92%** · 137 / **295** | 50.85% · 81 / 88 | 20.28% | **+15.07 pp · 3.35× D** |
| `ood1` WinDLL (34.5 MB) | 63.13% · 4,663 / 15,906 | **72.66%** · 107 / **416** | 69.25% · 126 / 139 | 68.17% | **+3.41 pp · 2.99× D** |
| `mozilla` Alpha EXE (51.2 MB) | 62.00% · 5,788 / 18,973 | 68.29% · 134 / **409** | **68.50%** · 122 / 124 | 68.82% | `-0.21 pp` · **3.30× D** |
| `ooffice` DLL (6.2 MB) | 50.76% · 2,394 / 7,791 | **64.43%** · 45 / **165** | 58.46% · 27 / 29 | 56.24% | **+5.97 pp · 5.69× D** |
| `osdb` MySQL (10.1 MB) | 64.04% · 3,737 / 18,265 | **76.99%** · 44 / **262** | 76.71% · 62 / 70 | 67.21% | **+0.28 pp · 3.75× D** |
| `nci` ChemDB (33.6 MB) | 89.41% · 10,681 / 29,266 | **95.98%** · 166 / **1,051** | 95.72% · 321 / 623 | 94.00% | **+0.26 pp · 1.69× D** |
| `xml` XML (5.3 MB) | 85.20% · 3,902 / 10,224 | **93.00%** · 67 / **525** | 92.77% · 94 / 144 | 90.92% | **+0.23 pp · 3.65× D** |
| `samba` C Src (21.6 MB) | 74.53% · 5,463 / 18,780 | **81.61%** · 86 / **326** | 81.43% · 103 / 114 | 79.80% | **+0.18 pp · 2.86× D** |
| `ood2` C++ Src (16.9 MB) | 86.19% · 5,328 / 16,212 | **91.47%** · 83 / **604** | 91.39% · 159 / 213 | 90.29% | **+0.08 pp · 2.83× D** |
| `dickens` Novel (10.2 MB) | 60.48% · 3,525 / 10,683 | **77.08%** · 42 / **214** | 76.91% · 54 / 77 | 69.01% | **+0.17 pp · 2.78× D** |
| `webster` Dict (41.5 MB) | 68.23% · 4,816 / 16,413 | **82.91%** · 102 / **667** | 82.50% · 183 / 275 | 75.87% | **+0.41 pp · 2.43× D** |
| `telemetry` 32B (64.0 MB) | 81.21% · 17,509 / 28,179 | **82.52%** · 1,434 / **2,642** | 57.38% · 146 / 185 | 59.00% | **+25.14 pp · 14.28× D** |
| `ood4` 44B (33.6 MB) | 91.85% · 12,332 / 23,526 | **92.98%** · 422 / **1,019** | 84.23% · 163 / 214 | 82.75% | **+8.75 pp · 4.76× D** |
| `ndjson` Logs (67.9 MB) | 83.23% · 9,550 / 30,026 | **91.34%** · 149 / **749** | 91.22% · 280 / 594 | 88.27% | **+0.12 pp · 1.26× D** |
| `ood6` ZIPs (104.6 MB) | 0.06% · 12,174 / 22,467 | -0.00% · **11,552 / 20,101** | 0.14% · 158 / 157 | 0.21% | **73× C / 128× D** (bypass) |

<p align="center">
  <img src="../assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max vs libbsc BWT" width="100%" />
</p>

### 6.4 Hardware Memory-Bandwidth Roofline & Empirical Shannon Bounds

Measured directly via `stratos bench roofline` ([`10_blood_v1_4_roofline.txt`](results_blood/10_blood_v1_4_roofline.txt)):

| Physical `copy_bytes` Roofline | Stream Rate | Aggregate R+W Bus |
|---|---:|---:|
| `Memcpy 16 MiB` (in-L3, 1T / 32T) | 39.85 / **48.56 GB/s** | 79.70 / **97.12 GB/s** |
| `Memcpy 64 MiB` (L3/RAM, 32T) | **48.96 GB/s** | **97.91 GB/s** |
| `Memcpy 256 MiB` (DDR5, 1T / 32T) | 21.94 / **24.83 GB/s** | 43.89 / **49.67 GB/s** |

- **Bus Saturation During Full Decompression (`Bus BW = (N + C) / t_decode`):**
  - `random_incompressible.bin`: `D(raw) = 42.73 GB/s` (**88.0%** of 16 MiB L3 bus), `D(chk) = 40.57 GB/s` (`83.6%`).
  - `silesia.bin`: `D(raw) = 19.50 GB/s` (**51.6%** of 256 MiB DDR5 bus), `D(chk) = 18.37 GB/s` (`48.6%`).
  - `ndjson_logs.jsonl`: `D(raw) = 35.64 GB/s` (**42.5%** of 64 MiB L3/RAM bus), `D(chk) = 31.36 GB/s` (`37.4%`).
  - `binary_telemetry.bin`: `D(raw) = 30.15 GB/s` (**36.6%** of 64 MiB L3/RAM bus), `D(chk) = 25.20 GB/s` (`30.6%`).

#### Empirical Shannon Entropy ($H_0$, Order-1 Markov $H_1$) vs. STRATOS Bits/Byte (bpb)

| Corpus | $H_0$ bpb | $H_1$ bpb | `FAST` | `BAL` | `HIGH` | `ARCH-F` | `ARCH-M` | `ARCH-M` vs. $H_1$ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | 6.362 | 4.701 | 2.516 | 2.291 | 2.075 | **1.955** | **1.812** | **-2.889 bpb** |
| `enwik8` | 5.080 | 3.886 | 3.071 | 2.771 | 2.352 | **2.135** | **1.918** | **-1.968 bpb** |
| `real_source_code.bin` | 4.775 | 3.469 | 1.780 | 1.543 | 1.269 | **1.266** | **1.142** | **-2.327 bpb** |
| `ndjson_logs.jsonl` | 5.097 | 3.111 | 1.341 | 1.185 | 0.933 | **0.749** | **0.693** | **-2.418 bpb** |
| `binary_telemetry.bin` | 5.762 | 4.405 | 1.503 | 1.485 | 1.448 | **1.412** | **1.398** | **-3.007 bpb** |
| `sao` (StarCat) | 7.525 | 5.835 | 5.089 | 5.069 | 5.104 | **5.098** | **5.031** | **-0.804 bpb** |
| `mr` (16b MRI) | 3.684 | 3.217 | 1.737 | 1.737 | 1.914 | **1.731** | **1.623** | **-1.595 bpb** |
| `x-ray` (16b XR) | 6.605 | 5.579 | 3.577 | 3.572 | 3.489 | **3.672** | **3.560** | **-2.090 bpb** |
| `random_incompressible` | 8.000 | 7.997 | **8.000** | **8.000** | **8.000** | **8.000** | **8.000** | `+0.003 bpb` |

### 6.5 Pure-Blood Release Progression (`v1.0` → `v1.4.0`)

| Metric | Initial Blood (`01`) | `v1.2.0` (`05`) | `v1.3.0` (`07`) | **`v1.4.0` (`09`)** | Total Gain (`01 → v1.4.0`) |
|---|---:|---:|---:|---:|---|
| Silesia Unstructured Max D (`turbo` / `fast`) | 18.60 GB/s | 18.92 GB/s | 18.97 GB/s | **28.43 / 20.44 GB/s** | **+52.9% peak D** (beats `LZ4` & `Zstd -3`) |
| Silesia `HIGH` Red% / D | 71.32% | 73.67% | 74.06% (`10.1 D`) | **74.06% (`13.14 GB/s` D)** | **+2.74 pp** · **`+30%` D** |
| Enwik8 `HIGH` Red% | 65.52% | 68.65% | 70.59% | **70.59%** | **+5.07 pp** (`+1.52 pp` over `Zstd -19`) |
| Silesia `ARCH-FAST` Red% / D | 75.34% (`1,633 D`) | 75.49% (`2,236 D`) | 75.49% (`2,301 D`) | **75.56% (`2,299 D`)** | **+0.22 pp** · **+40.8% D** |
| Silesia `ARCH-MAX` Red% / D | 76.53% | 77.18% | 77.35% (`489 D`) | **77.35% (`511 D`)** | **+0.82 pp** (beats `libbsc BWT` & `ST6`) |
| Telemetry 64 MB `FAST` C / D (`1T` D) | 13.72 / 28.10 GB/s | 19.27 / 26.57 GB/s | 22.43 / 29.78 (`3.76`) | **25.92 / 30.51 (`5.01` 1T)** | **+88.9% C** (`turbo-Oracle32` **33.89 GB/s C > Blosc2**!) |
| Packet Loss FEC | `XOR(K,1)` (`M=1`) | `XOR(K,1)` | `XOR(K,1)` | **MDS `RS(K, M)` (`M=1..=8`)** | **0.002 ms** parity / **0.024 ms** 2-drop recover (`<169 KiB` RAM) |
| `STSK` 212 MB 4 KiB Seek p50 | 1.083 ms | 0.919 ms | 0.824 ms | **0.718 ms** | **-33.7% latency** |
| Compressible Domains Sweeping `libbsc` | 7 / 18 | 9 / 18 | 17 / 18 | **17 / 18** | **+10 domains unlocked** |

---

## 7. Verification, Security Testing & Release Engineering

### 7.1 Test & Adversarial Regression Suite (`src/stratos_tests.blood`)

All **17 deterministic release tests** plus a VM-shrinking fuzz test run in CI on every push and release:

- **Primitives & Codecs:** `hash64_streaming_matches_oneshot`, `entropy_huf_fse_fse10_roundtrip`, `lz_rpc_and_dc5_all_levels`, `strd2_all_strides_and_med16_and_bcj`, `sais_bwt_and_archival_fast_max_roundtrip`, `c_abi_exports_roundtrip`.
- **Static Allocation Gate:** `rpc_steady_state_zero_heap_allocs` enforcing `@budget(max_heap_allocs: 0)`.
- **Adversarial & Security Regressions (derived from prior independent security audits):**
  - `astra_b1_dict_enforcement_and_packet_inspection` — fail-closed missing/mismatched dictionary rejection & `dict_id` inspection across `S5RP`/`S5PK`/`STR5`.
  - `astra_b2_m1_all_fec_terminal_singleton_and_streaming_nodup` — interior loss, trailing singleton loss, non-FEC terminal truncation rejection, and streaming trailing-parity drain (zero duplicate delivery).
  - `astra_b3_archival_bounded_memory` — archival wave-bounded receiver invariants.
  - `astra_b4_m3_stsk_boundary_shift_and_over_65536_frames` — shifted-boundary seek-table rejection even with recomputed footer hash, plus `>65,536`-frame index roundtrip.
  - `astra_b5_rpc_fec_streaming_under_256kib` — verifies RPC + `XOR(K,1)` FEC stays `<256 KiB`.
  - `streaming_1byte_backpressure_and_resync` — 1-byte incremental feeding/output backpressure & `DStream.resync()` recovery after injected garbage.
- **Version Regressions:** `v11_multitile_qlfc_bcj_lzp_stride_huf_med16v2_roundtrip`, `v12_bije8e9_strd2_bwt_qlfc_high_regression`, `v13_bt4_high_8m_arch_zmm_s32_wide_seq_regression` (covering 4 MiB BT4 cross-subblock splices, 8 MiB SA-IS BWT, 16-tile `QLFC-v7+`, 48-ZMM `STRD_V2`, and `wide_leaf`), and `v14_turbo_strd_pack_and_rs_fec_mds_regression` (covering `Profile.Turbo` + `STSK` seek, 1/2/4-bit `STRD_ENC_PACK` wrapping & sparse tail edges, one-shot & streaming `RS(8,2)`/`RS(4,4)` burst/all-data-dropped/singleton-tail recovery, excess-drop & corrupt-parity rejection, zero-duplicate trailing parity drain, and `<256 KiB` `RPC + RS(8,2)` peak RAM).
- **Shrinking Fuzz Suite:** `fuzz_roundtrip_and_corrupt_rejection` — randomized roundtrip + bit-flip/truncation corruption rejection across all formats and profiles.

### 7.2 Continuous Integration & Prebuilt Releases

- **3-OS CI ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)):** Runs on **Linux (`x86_64`)**, **macOS (`arm64`)**, and **Windows (`x86_64`)** using Blood `0.0.25`: `blood check`, `blood lint` (0 warnings), `blood test --release --skip-tag fuzz`, 5-second shrinking fuzz, CLI + `cdylib` build, strict `clang -x c -std=c11 -Wall -Wextra -Werror -fsyntax-only stratos.h` verification, and end-to-end CLI `compress`/`inspect`/`seek`/`decompress` bit-exact smoke tests in both `fast` and `arch-max`.
- **Official Release Pipeline ([`.github/workflows/release.yml`](../.github/workflows/release.yml)):** Tagging `v*` builds Full-LTO artifacts across all 3 platforms, verifies roundtrip integrity, bundles `README.md` + `LICENSE` + CLI + shared library + `stratos.h`, generates `SHA256SUMS.txt`, and publishes to GitHub Releases. Published **`v1.3.0`** archive sizes: `linux-x86_64.tar.gz` **1.05 MB** (`1,047,848 B`), `macos-arm64.tar.gz` **896 KB** (`896,038 B`), `windows-x86_64.zip` **1.05 MB** (`1,051,753 B`).

---

## 8. Current SOTA Standing, Limitations & Engineering Roadmap

A live scorecard is maintained in [`docs/SOTA_TRACKER.md`](SOTA_TRACKER.md). Summary of STRATOS's current competitive boundary:

### 8.1 Confirmed SOTA Areas (15 Categories)

1. Ultra-fast unstructured LZ decompression (`STR5-TURBO`: **28.43 GB/s D** on Silesia beating both `LZ4` & `Zstd -3`, **31.7–45.2 GB/s** on enwik8/source/NDJSON).
2. Schema-known & zero-schema columnar telemetry (`turbo-Oracle32` **33.89 GB/s C** @ `78.82%` beating `C-Blosc2`; zero-schema `fast` **81.21%** @ **25.92 / 30.51 GB/s**, `1T 5.01 GB/s D`; `1 GiB` **21.79 GB/s** = 88% of raw DDR5).
3. Burst-resilient low-latency packet compression with SIMD MDS `RS(K, M)` FEC (`M=1..=8`, **0.002 ms** parity, **0.024 ms** 2-drop recover+decode, `<169 KiB` streaming RAM).
4. Pure natural-language, database, ChemDB, source code & XML BWT archival (sweeping `libbsc BWT` in ratio & `1.11×–3.75×` decode speed inside `<=99.5 MiB` RAM; KL-optimal 16-region `arch-fast` ratio upgraded across every corpus).
5. Full-suite high-ratio datacenter LZ (`STR5-HIGH` sweeping `Zstd -19` across all 4 Suite 2 corpora at `12.9–24.8 GB/s` D under `4 MiB` streaming RAM).
6. General mixed-corpus BWT archival (`silesia` `77.35% @ 511 D` & `arch-fast 75.56% @ 2.30 GB/s D`).
7. Archival structured JSON/logs (`91.34% @ 766 D`; `arch-fast 90.63% @ 2.82 GB/s D`).
8. Fast & balanced datacenter compression (`fast` beating `Zstd -3` in ratio & C speed at `20.44 GB/s` D; `balanced` beating `Zstd -12` at `3.11× C` & `20.94 / 33.99 GB/s` D).
9. Archival x86/x86-64 executables & DLLs (`ood1 72.66%`, `ooffice 64.43%`, `+3.41 to +5.97 pp` & `3.0–5.7× D` over `libbsc`).
10. General-purpose, zero-schema 16-bit medical & scientific rasters (`mr 79.72%`, `x-ray 55.50%`, `ood5 65.92%`).
11. Archival scientific binary catalogs (`sao 37.11% @ 10.5× libbsc D`, `fast 13.79 GB/s D`).
12. Archival C++ source code (`ood2 91.47%`, `real_source_code 85.73%`).
13. Ultra-fast incompressible / pre-compressed stream bypass (`42.77 / 39.89 GB/s`, `3.55× C` vs `LZ4`, `88.0%` of L3 copy bus).
14. Memory-bounded 1T RPC & micro-messages (`<256 KiB` RAM) with trained dictionaries (`+10.42 pp`) & `XOR`/`RS` FEC (`3.84–5.48 GB/s` D).
15. Unified single-binary multi-regime architecture with `O(1)` seekable archives (`0.718 ms` p50) and zero-`unsafe` C11 library.

### 8.2 Remaining Gaps & Next Engineering Frontier

1. **Mid-Ratio (68% FSE Tier) Unstructured Decode Speed (`20.44 GB/s` vs. `Zstd -3` `28.23 GB/s` on Silesia):**
   - `v1.4.0` closed raw unstructured decode with `STR5-TURBO` (**28.43 GB/s**) and lifted `fast`/`balanced`/`high` by `+1.5` to `+3.0 GB/s`. Closing the remaining gap specifically at the 68% FSE tier would require dual-interleaved FSE sequence decoding.
2. **Schema-Known 64 MB L3-Warm Telemetry Decode (`31.52 GB/s` vs. `C-Blosc2` `35.53 GB/s`):**
   - `v1.4.0` surpassed `C-Blosc2` in compression speed (`33.89 vs 31.34 GB/s`) at higher ratio (`78.82%–81.21%` vs. `78.66%`) and narrowed 64 MB L3-warm decode to `1.13×`.
3. **Legacy Non-x86 RISC Executable Archival (`mozilla` 51.2 MB DEC Alpha ECOFF):**
   - `68.29% @ 409 MB/s D` vs. `libbsc` `68.50% @ 124 MB/s D` (`-0.21 pp`, `3.30×` faster D) — the sole compressible domain out of 18 where `libbsc` keeps a ratio lead.
4. **Wide-Stripe High-Rate RS (`K > 64, M >= 8`) & Expanded C11 ABI Surface:**
   - For `S5PK` (`K <= 32, M <= 8`), column-normalized Cauchy + `VPSHUFB` SIMD completes in `2–24 µs`; if extended to wide storage stripes (`K = 128..240, M = 16..32`), FWHT vanishing polynomials + LCH-FFT (`arXiv:2611.39008`) would reduce complexity from $O(KM)$ to $O(n \log M)$.
   - Streaming (`CStream`/`DStream`), dictionary (`Dict`), `RS(K, M)` FEC, and `STSK` seek are tested in Blood and can be exposed via additional `@export` C11 handles.
5. **Out-of-Scope Specialized Codecs:**
   - Dedicated 16-bit lossless image codecs (JPEG-LS / lossless JPEG-XL), typed columnar database encodings (Parquet / ALP / Vortex), static web dictionaries (Brotli), and multi-GB offline archivers (LZMA2 / PAQ / CMIX) remain distinct specialized categories outside STRATOS's bounded-RAM general-purpose scope.
