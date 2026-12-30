# STRATOS Technical Report (v1.9.0 — Pure Blood Architecture)

**Status:** Release `v1.9.0` (MIT License)  
**Implementation:** 100% Pure [Blood](https://github.com/anomalyco/blood) (`v0.0.25`, 10 modules, 24,506 LOC, **0 `unsafe` blocks**, **0 external C dependencies**)  
**Reference Benchmark Platform:** AMD Ryzen 9 9950X3D (16C/32T), DDR5, Blood `--release --opt 3 --lto full`, Med-5 every-run byte-exact verified  
**Primary Raw Logs:** [`docs/results_blood/19_blood_v1_9_all.txt`](results_blood/19_blood_v1_9_all.txt), [`docs/results_blood/20_blood_v1_9_roofline.txt`](results_blood/20_blood_v1_9_roofline.txt), [`docs/results_v5/03_native_competitors_with_zstd19.txt`](results_v5/03_native_competitors_with_zstd19.txt), [`docs/results_v5/08_domain_sota_matrix_v51.txt`](results_v5/08_domain_sota_matrix_v51.txt), [`docs/results_v4/12_blosc2_native.txt`](results_v4/12_blosc2_native.txt)

---

## 1. Executive Summary

**STRATOS** is a unified, memory-safe lossless compression and transmission architecture designed to eliminate the traditional three-library stack (`LZ4` for micro-latency packets, `Zstd` for general datacenter streams, and `libbsc` for high-density BWT archives) — plus external Reed–Solomon FEC libraries — inside a single ~1.1 MB executable and zero-dependency C11 shared library.

Following its full clean-room rewrite from C++/CUDA into pure **Blood** and nine subsequent optimization cycles (`v1.1.0` → `v1.9.0`), STRATOS achieves **zero `unsafe` code** and **zero external C libraries** (including a complete clean-room, bounds-proved $O(n)$ SA-IS BWT replacing `libsais`, a parallel `MED16_V3` 16-bit medical/scientific imaging codec, a FASTCOVER-class dictionary trainer + cached adaptive prior, and a pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` codec) while establishing a Pareto-leading frontier across all four operational regimes:

1. **Regime 1 — Single-Threaded RPC, Zero-Header Small-Block Adaptive Coding, FASTCOVER Dictionaries & MDS Burst FEC (`S5RP` / `S5PK`, `<256 KiB` RAM):**
   - Call-free zero-trap `rpc_t0_decode_fast_leaf` delivers **52.10%** on 64 KiB Silesia (`> LZ4 51.82%`, **4.11 GB/s** D / **4.62 GB/s** at 256 KiB), **6.51 GB/s** (`10 µs` p50) on 64 KiB NDJSON, **5.36 GB/s** on 4 KiB NDJSON, and **4.28 GB/s** on 64 KiB source code.
   - **NEW `v1.9.0` Dual-Stream Pipelined Zero-Header AVX2 `i16x16` Escape-Adaptive Coding (`smode = 3`) + Cached Dict Prior + Non-Dict `RPC-T1` Lazy Lookahead:** Eliminates ~90–140 B of Huffman + 3×FSE headers on `<= 8 KiB` blocks, jumping 4 KiB `rpc-ratio` by **`+1.64 to +1.88 pp`** (**58.39%** Silesia, **69.95%** NDJSON) and lifting **FASTCOVER Dict 4 KiB NDJSON `rpc-ratio` to `81.04%` (`5.27×`!)** (with `T0` at `72.74%`, `+17.53 pp`), while 16K–256K `rpc-ratio` gains **`+0.66 to +0.98 pp`** AND **`+100 to +236 MB/s` decode** (`64K` NDJSON **82.53% @ 2,675 D**, `64K` Source **77.28% @ 1,921 D**, `64K/256K` Silesia **65.40% / 66.77% @ 1,656 / 1,771 D**)!
   - Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M = 1..=8`) over $\mathbb{F}_{2^8}$ using a column-normalized Cauchy matrix and 64-byte `VPSHUFB` nibble-table SIMD: **0.002 ms** parity encode (`M=2`), **0.023 ms** 2-packet burst recovery + decode on 64 KiB, strictly inside **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).
2. **Regime 2 — Multi-Core Datacenter LZ (`STR5-TURBO` / `FAST` / `BALANCED` / `HIGH`):**
   - **`turbo` (3-way sweep over `LZ4`):** Lock-free `turbo_lz_compress_stack` + `!need_pool` zero-mutex decode reaches **52.89% at 14.25 GB/s C / 28.75 GB/s D** on 212 MB Silesia (`1T D = 4.81 GB/s`!) — **sweeping `LZ4` on all three axes AND beating `Zstd -3` D**, and reaching **32.48 GB/s** (`enwik8`), **46.55 GB/s** (`source`), and **47.02 GB/s** (`ndjson`).
   - **`fast` (5-Axis Sweep Over Native C `Zstd -3` + Sub-Millisecond 16 MiB Decode!):** Zero-ejection `12/12/32` FSE sequence decode leaf + inline 2-refill + decoupled 8-strip AVX2 `i32x8` `MED16_V2` + zero-stall SWAR `bcj_decode_inplace_at` push `fast` to **68.53% (+0.31 pp over `Zstd -3`) at 7.63 GB/s C / 28.26 GB/s D CHECKED** (`28.37 GB/s` raw roofline = **73.9% of physical DDR5 `memcpy`**!), **beating native C `Zstd -3` (`28.23 GB/s` raw) across ALL 5 axes even with checksums on (`1T 2,343`, `16T 22,025`)**, with Wiki/Source/NDJSON D at **29.58 / 31.63 / 41.82–44.59 GB/s**, **16 MiB decode latency at `0.90 ms`**, and **`STSK` 4 KiB seek at `0.278 ms p50`**.
   - **`balanced` (`v1.9.0` +28.7% D!):** Beats `Zstd -12` by **+0.42 pp** at **2.92× compression speed** and **`26.80 GB/s` D** on Silesia (`71.42% @ 2.47 / 26.80 GB/s`; `25.25 GB/s` Wiki; `34.87 GB/s` NDJSON).
   - **`high` (`v1.9.0` +47.0% D & Higher Ratio Across 3 Corpora!):** Deeper `BT4` (`88/48/24/20`, 4-way `h3`, always-insert `BT4`) + zero-ejection `12/12/32` FSE decode **sweeps `Zstd -19` in ratio across all 4 Suite 2 corpora AND beats `Zstd -19` compress speed on 3 of 4** while rocketing Silesia decode **`+47.0%` to `24.56 GB/s`** (`silesia 74.36% [+1.35 pp!] @ 141.9 C / 24.56 GB/s D`, `enwik8 69.79% [+0.72 pp!] @ 96.6 C / 18.34 GB/s D`, `source 83.89% [+0.19 pp!] @ 89.8 C / 18.11 GB/s D`, `ndjson 88.28% @ 123.0 C / 33.18 GB/s D`) inside **3.94 MiB** streaming RAM (`<4.00 MiB`).
3. **Regime 3 — Zero-Schema Structured, 16-Bit Imaging & Bypass Transforms:**
   - **Zero-schema `turbo`** reaches **79.68% at 36.10 GB/s C / 42.64 GB/s D** — **sweeping schema-known `C-Blosc2` (`78.66% @ 31.34 C / 35.53 GB/s D`) across ratio (+1.02 pp), compression (+15.2%), AND decompression (+20.0%) with zero schema!**
   - Zero-schema `fast` reaches **81.07% @ 27.81 C / 36.60–39.21 GB/s D** (**`1T D = 7.35 GB/s`!**); `1 GiB` telemetry reaches **80.90% @ 25.01 C / 29.28 GB/s D** (`turbo`) and **81.95% @ 24.98 C / 27.87 GB/s D** (`fast`, `-3.40%` auto overhead)!
   - Automatic incompressible bypass reaches **43.34 GB/s C / 39.89 GB/s D** (`8.000 bpb` zero expansion), with `ood6` ZIP archives at **19.23 C / 24.23 GB/s D** (`fast`), **22.41 C / 19.41 GB/s D** (`arch-fast`), and **17.45 C / 16.21 GB/s D** (`arch-max`).
   - **`MED16_V3` + Decoupled 8-Strip AVX2 `i32x8` `MED16_V2` (`v1.9.0`):** `MED16_V3` hits **80.49% MRI (`1.560 bpb` @ 612 C / 706–761 D MB/s, 9.8–10.6× `libbsc` D)**, **58.02% X-Ray (`3.359 bpb` @ 336 C / 363 D MB/s, 10.1× `libbsc` D)**, and **68.21% SciImg (`777 C / 878 D MB/s`, 10.0× `libbsc` D)** — beating dedicated JPEG-LS with zero schema, while decoupled 8-strip AVX2 `MED16_V2` drives `fast` imaging decode to **18.73 GB/s MRI / 24.65 GB/s SciImg**!
4. **Regime 4 — Bounded-RAM BWT+QLFC Archival (`ARCH-FAST` / `ARCH-MAX`, `<128 MiB` Receiver RAM — 100% 18/18 Sweep!):**
   - `arch-fast` hits **76.04%** on Silesia (**380 C / 2,060 D**, **4.86×** `libbsc BWT` D), Enwik8 **73.32%** (`2,047 D`), Source **84.18%** (`2,187 D`), NDJSON **90.64%** (`2,659 D`), Telemetry **82.35%** (**1,923 C / 5,592 D**).
   - `arch-max` **sweeps native C `libbsc BWT+QLFC` in BOTH ratio AND decode speed across ALL 18 of 18 real-world compressible workloads** — Silesia **77.71% @ 263 C / 530 D (`+0.62 pp` vs `libbsc BWT`, `1.25×` D, `1.783 bpb`)** and DEC Alpha `mozilla` **68.61% @ 101 C / 275 D** (`+0.11 pp` at `2.22×` D)!

**Candid Scope & Tradeoffs:** Native `Zstd -12/-19` retain a slight 32T decode edge over `STR5-BALANCED` / `STR5-HIGH` on mixed Silesia (`28.23 / 25.99` raw vs. `26.80 / 24.56 GB/s` checked — now within `5.1–5.5%`!) and a wave-quantization edge on smaller `enwik8`/`source` corpora at `2 MiB` `STR5-HIGH` blocks (`18.1–18.3 GB/s` D, `97 vs 114.5 MB/s` C on Enwik8); `STR5-FAST` beats `Zstd -3` across all 5 axes; and specialized domain codecs (JPEG-LS/JXL, Parquet/ALP, multi-GB LZMA2/PAQ/CMIX) target distinct problem classes outside general-purpose single-pass compression.

<p align="center">
  <img src="../assets/charts/pareto_frontier.png" alt="STRATOS v1.9.0 Pareto Frontier on Silesia 212 MB" width="100%" />
</p>

---

## 2. Codebase Architecture, Safety & Build Topology

STRATOS is structured as a single self-contained Blood package (`package.blood`) with `src/` as its sole compilation root. Legacy third-party reference repositories in `third_party/` are **never** linked, compiled, or imported by the production build.

### 2.1 Module Inventory (`src/*.blood`)

| Module | Lines | Bytes | Core Responsibilities |
|---|---:|---:|---|
| [`src/core.blood`](../src/core.blood) | 941 | 25,980 | Public types/enums (`Status`, `Format`, `Profile` incl. `Turbo`, `TxMode`, `Params` incl. `fec_group_m`, `LinkHint`, `FrameInfo`, `SeekEntry`, `MemStats`, `Dict`), `hash64` & $O(1)$-RAM `Hash64Stream`, Q8.8 entropy LUT, varints, call-free SIMD match/copy primitives, block-size (`512 KiB` L2-hot `Fast` unstructured default) & slack constants (`DECODE_SLACK = 96`) |
| [`src/entropy.blood`](../src/entropy.blood) | 2,037 | 69,657 | 4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 decode + zero-run `HUF_MODE_COMPACT`/`REPEAT_COMPACT`), 3-stream FSE/tANS (KL-optimal greedy `fse_normalize` + remaining-budget bit-packed `FSE_MODE_PACKED` + `fse_read_table_norm`), 4-stream 10-bit FSE10 |
| [`src/lz.blood`](../src/lz.blood) | 4,619 | 196,871 | Unified LZ engine: lock-free `turbo_lz_compress_stack`, `RPC` T0/T1 (pre-digested 2-way `dict_htab`, lazy matching, dual-stream zero-header AVX2 `i16x16` escape-adaptive `smode=3` + 544 B cached `dict_prior`), `DC5` (`Fast`, `Balanced`, `High` deeper `BT4` + 4-way `h3` + split `hash6` + 16 KiB split DP), zero-ejection `12/12/32` `dc_decode_seq_fast_leaf` + inline 2-refill |
| [`src/ast.blood`](../src/ast.blood) | 4,967 | 226,589 | Zero-schema portable SIMD transforms: 2-point ASCII fast-reject, `u8x64.usdot` 4-quarter SAD, 5-of-6 midpoint S2/ZIP bypass, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK`, decoupled 8-strip AVX2 `i32x8` row-context `MED16_V2` / auto-fast `MED16_FAST`, zero-stall SWAR `BijE8E9` + `ARM64 BL` & `Alpha BSR` RISC BCJ |
| [`src/bwt.blood`](../src/bwt.blood) | 1,565 | 55,371 | Clean-room in-place $O(n)$ SA-IS BWT up to **8 MiB**, parallel 3-pass tiled LF scatter, zero-alloc zero-trap interleaved anchored InvBWT (`bwt_decode_anchored_ws`, `ARCH_ANCHOR_R = 32_768`) |
| [`src/archival.blood`](../src/archival.blood) | 4,048 | 163,768 | Regime 4 codecs: parallel 8/16-strip `MED16_V3` (division-free `MED16_RECIP1024` LUT + WP4 + 365-ctx bias + KT6 range coder), JS/L1 `ARCH_TF_SPLIT = 7`, 256K 18-bit LZP, x86/ARM64/Alpha BCJ, `ARCH-FAST` (32-tile branchless `u8x32` MTF `MTF_MASK32` + 16-region KL-optimal rANS) & `ARCH-MAX` (16-tile `QLFC-v7+`) |
| [`src/container.blood`](../src/container.blood) | 3,807 | 174,556 | `STR5` (`!need_pool` zero-mutex decode + zero-memcpy `Box<WorkerDec/Enc>` Knuth-hashed 32-shard pools + outer archival ZIP bypass & parallel wave blast), `S5RP` (`dict_id_hint` prior cache), `S5PK` + `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`), `STSK` `O(1)` seek index (`0.278 ms`), bounded wave pools, `CStream`/`DStream`, FASTCOVER `Dict.train`, `select_params`, and `@export` C11 ABI |
| [`src/cli.blood`](../src/cli.blood) | 218 | 8,998 | CLI front-end (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](../src/bench.blood) | 783 | 42,395 | Reproducible 4-regime, `STR5-TURBO`, FASTCOVER Dict T0/T1, `RS(8,2)` FEC, 18-domain, hardware DDR5 `memcpy` roofline & empirical Shannon ($H_0$, $H_1$) benchmark harness |
| [`src/stratos_tests.blood`](../src/stratos_tests.blood) | 1,521 | 77,499 | 20 unit/adversarial regression tests (incl. `v19_p9_p10_regression` for SWAR BCJ, decoupled 8-strip `MED16_V2`, `12/12/32` inline 2-refill, and dual-stream `smode=3` + dict prior), `@budget(max_heap_allocs: 0)`, and VM-shrinking fuzz test |
| **Total** | **24,506** | **1,041,784** | **0 `unsafe` lines · 0 C dependencies · 0 lint warnings** |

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

## 6. Empirical Evaluation (`v1.9.0`)

**Methodology:** All STRATOS `v1.9.0` figures were captured on an idle AMD Ryzen 9 9950X3D (32T) using `stratos.exe` built with Blood `v0.0.25` (`BLOOD_CPU=native`, `--release --opt 3 --lto full`). Every measurement is the **median of 5 iterations (Med-5)** with **every-run byte-exact verification (`YES`)** against the original input. Native C competitors (`LZ4`, `Zstd -1..-19`, `libbsc BWT/ST6+QLFC`, `C-Blosc2 3.10.1`) were measured on the same machine under identical Med-5 byte-exact verification.

### 6.1 Regime 1 — 1T RPC, Zero-Header Small-Block Adaptive Coding, FASTCOVER Dicts & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Profile | Size | Red% | 1T Compress (MB/s) | Comp p50 / p99 | 1T Decompress (MB/s) | Dec p50 / p99 |
|---|---|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | `rpc` (T0) | 4 KiB | 42.25% | 564.2 | `0.007 / 0.039 ms` | **3,281.9** | `0.001 / 0.018 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 4 KiB | **58.39%** | 115.1 | `0.036 / 0.071 ms` | 95.4 | `0.040 / 0.103 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 16 KiB | **61.56%** | 210.5 | `0.083 / 0.150 ms` | **1,263.6** | `0.013 / 0.048 ms` |
| `silesia.bin` | `rpc` (T0) | 64 KiB | **52.10%** *(vs `LZ4` 51.82%)* | 614.7 | `0.119 / 0.218 ms` | **4,105.6** | `0.015 / 0.078 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 64 KiB | **65.40%** *(vs `Zstd -1` 63.87%)* | 214.7 | `0.315 / 0.652 ms` | **1,655.7** | `0.042 / 0.110 ms` |
| `silesia.bin` | `rpc` (T0) | 256 KiB | 53.69% | 728.4 | `0.396 / 0.629 ms` | **4,621.7** | `0.058 / 0.152 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 256 KiB | **66.77%** | 220.3 | `1.273 / 2.530 ms` | **1,770.9** | `0.165 / 0.228 ms` |
| `ndjson_logs` | `rpc` (T0) / `rpc-ratio` (T1) | 4 KiB | 55.34% / **69.95%** | 832.1 / 164.7 | `0.005 / 0.025 ms` p50 | **5,358.1** / 152.4 | `0.001 / 0.027 ms` p50 |
| `ndjson_logs` | `rpc` (T0) | 64 KiB | 71.95% | 893.3 | `0.072 / 0.087 ms` | **6,508.3** | **`0.010 / 0.012 ms`** |
| `ndjson_logs` | `rpc-ratio` (T1) | 64 KiB | **82.53%** | 387.8 | `0.166 / 0.208 ms` | **2,674.9** | `0.024 / 0.035 ms` |
| `real_source_code` | `rpc-ratio` (T1) | 64 KiB | **77.28%** | 292.1 | `0.221 / 0.327 ms` | **1,920.5** | `0.032 / 0.046 ms` |
| `binary_telemetry` | `rpc` / `rpc-ratio` | 64 KiB | **79.11%** | **753.9** | `0.085 / 0.107 ms` | **4,202.1** | `0.016 / 0.022 ms` |

- **FASTCOVER 30 KiB Trained Dictionary (`S5RP`, 4 KiB NDJSON, `dict_id=3361399077`):** `T0` `55.21% → 72.74%` (**+17.53 pp**, `373.4 C / 2,223.4 D MB/s`); `T1` (with 544 B cached `dict_prior` `smode = 3`) `69.85% →` **`81.04%` (`5.27×`!)** (`130.5 C / 202.9 D MB/s`, `EXACT=YES`).
- **SIMD MDS `RS(8,2)` FEC (`S5PK`, 64 KiB = `8 × 8 KiB` + 2 parities):** Parity encode **0.002 ms** (`M=2`), 2-packet burst recovery + full decode **0.023 ms**, streaming peak RAM **148.0 KiB Enc / 168.6 KiB Dec** (`<< 256 KiB`, `EXACT=YES`).

### 6.2 Regime 2 & 3 — Datacenter (`STR5`) & Structured Telemetry (32T)

| Corpus | Codec / Profile | Red% (Ratio) | Compress (MB/s) | Decompress (MB/s) | Key Comparison |
|---|---|---:|---:|---:|---|
| `silesia.bin` (212 MB) | **STRATOS `turbo`** | **52.89%** (2.12×) | **14,247.6** | **28,753.8** | **3-way sweep over `LZ4`** (`52.59%`, `13.33 C / 26.91 D`) + beats `Zstd -3` D (`1T D = 4,805.0 MB/s`) |
| `silesia.bin` (212 MB) | **STRATOS `fast`** | **68.53%** (3.18×) | **7,626.9** | **28,258.5** | **5-axis sweep over `Zstd -3`** even checked! (`28.37` raw roofline = **73.9% DDR5!**; `1T 2,343`, `16T 22,025`; `16M` **`3.30 / 0.90 ms`**!) |
| `silesia.bin` (212 MB) | **STRATOS `balanced`** | **71.42%** (3.50×) | **2,473.7** | **26,802.2** | Beats `Zstd -12` (`71.00%`, `848 C`) by **+0.42 pp** at **2.92× C speed** (`+28.7%` D vs `v1.8.0`!) |
| `silesia.bin` (212 MB) | **STRATOS `high`** | **74.36%** (3.90×) | **141.9** | **24,558.6** | Beats `Zstd -19` (`73.01%`, `126 C`) by **+1.35 pp** & **+12.3% C** at **24.56 GB/s D (`+47.0%` vs `v1.8.0`!)** |
| `enwik8` (100 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **45.35% / 61.88% / 65.46% / 69.79%** | **10,771** / **5,638** / 1,944 / 96.6 | **32,477** / **29,579** / 25,254 / 18,344 | `turbo` sweeps `LZ4` 3-way; `fast` beats `Zstd -3` D (`+21%`); `high` `+0.72 pp` over `Zstd -19` |
| `real_source_code` (41 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **66.76% / 78.06% / 80.82% / 83.89%** | **15,583** / **7,526** / 2,400 / 89.8 | **46,547** / **31,630** / 24,927 / 18,114 | `turbo` **46.55 GB/s D**; `fast` **31.63 GB/s D** (`+37% > Zstd -3`); `high` `+0.19 pp` & `+6% C` over `Zstd -19` |
| `ndjson_logs` (68 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **73.52% / 83.58% / 85.24% / 88.28%** | **20,994** / **11,548** / 3,882 / 123.0 | **47,016** / **41,823** / 34,869 / **33,183** | `fast` hits **44.59 GB/s raw**; `high` `+38% C` & matching D vs `Zstd -19` |
| `binary_telemetry` (64 MB) | **STRATOS `turbo`** *(zero schema!)* | **79.68%** (4.92×) | **36,101.1** | **42,638.2** | **3-way sweep over schema-known `C-Blosc2`** (`78.66% @ 31.34 C / 35.53 D`) with ZERO schema! |
| `binary_telemetry` (64 MB) | **STRATOS `fast`** *(zero schema)* | **81.07%** (5.28×) | **27,811.6** | **36,602.8** | **+22.07 pp** over `Zstd -19`, **+2.41 pp** over `Blosc2`; **`1T = 3,162 / 7,353 MB/s`**! |
| `telemetry_1gib` (1 GiB) | **STRATOS `turbo` / `fast`** *(zero schema)* | **80.90% / 81.95%** | **25,012 / 24,978** | **29,277 / 27,867** | `fast` auto overhead **`-3.40%`** (within noise of oracle) |
| `ood3_struct24` / `ood4_struct44` | **STRATOS `fast`** | **85.70% / 91.88%** | 10,058 / 14,101 | 23,660 / 26,805 | Unseen strides (`24B`, `44B`) auto-detected with zero configuration |
| `random_incompressible` (16 MB) | **STRATOS `fast`** | **0.00%** (1.00×) | **39,457.2** *(roofline **43.34 GB/s**)* | **39,888.8** | **3.60× C / 2.26× D** faster than `LZ4` (`12.04 / 17.67 GB/s`) |
| `ood6_zip_archives` (104.6 MB) | **STRATOS `fast`** | 0.03% | **19,226.4** | **24,231.3** | Instant high-entropy passthrough |

<p align="center">
  <img src="../assets/charts/high_vs_zstd19.png" alt="STRATOS high vs Zstd -19 across all 4 standard benchmarks" width="100%" />
</p>

<p align="center">
  <img src="../assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Incompressible Data Bypass" width="100%" />
</p>

### 6.3 Regime 4 — Archival Suite & 18-Domain SOTA Matrix (32T, `<=100 MiB` Receiver RAM)

#### Suite 4 Core Corpora (`STRATOS` vs. Native C `libbsc BWT+QLFC` & `ST6+QLFC`, 4 MiB)

| Corpus | `ARCH-FAST` (R / C / D) | `ARCH-MAX` (R / C / D) | `libbsc BWT` (R / C / D) | `libbsc ST6` (R / C / D) | `ARCH-MAX` vs. `libbsc BWT` |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **76.04%** · 380 / **2,060** | **77.71%** · 263 / **530** | 77.09% · 308 / 424 | 77.11% · 307 / 299 | **+0.62 pp** · **1.25× D** (`1.77×` vs `ST6`) |
| `enwik8` (100 MB) | **73.32%** · 265 / **2,047** | **76.03%** · 109 / **439** | 75.51% · 292 / 431 | 75.27% · 319 / 207 | **+0.52 pp** · **1.02× D** (`2.12×` vs `ST6`) |
| `real_source_code` (41 MB) | **84.18%** · 168 / **2,187** | **85.73%** · 92 / **694** | 85.67% · 225 / 318 | 85.54% · 248 / 182 | **+0.06 pp** · **2.18× D** (`3.81×` vs `ST6`) |
| `ndjson_logs` (68 MB) | **90.64%** · 197 / **2,659** | **91.33%** · 108 / **632** | 91.22% · 276 / 592 | 91.19% · 483 / 383 | **+0.11 pp** · **1.07× D** (`1.65×` vs `ST6`) |
| `binary_telemetry` (64 MB) | **82.35%** · 1,923 / **5,592** | **82.52%** · 1,022 / **2,318** | 57.38% · 147 / 184 | 62.54% · 136 / 121 | **+25.14 pp** · **12.60× D** (`19.2×` vs `ST6`) |

#### 18-Domain Real-World SOTA Matrix (`STRATOS arch-max` vs. `libbsc BWT` & `Zstd -19` — 18/18 100% Sweep!)

| Domain (Size) | `STRATOS fast` (R / C / D) | `STRATOS arch-max` (R / C / D) | `libbsc BWT` (R / C / D) | `Zstd -19` (R%) | `arch-max` vs. `libbsc` |
|---|---|---|---|---:|---|
| `sao` StarCat (7.3 MB) | 36.03% · 2,259 / 9,389 | **37.12%** · 105 / **202** | 35.51% · 29 / 24 | 30.70% | **+1.61 pp · 8.41× D** |
| `mr` 16b MRI (10.0 MB) | 73.26% · 6,788 / **18,728** | **80.49%** · 612 / **706** | 77.42% · 57 / 72 | 67.48% | **+3.07 pp · 9.80× D** |
| `x-ray` 16b XR (8.5 MB) | 55.06% · 2,847 / **9,447** | **58.02%** · 336 / **363** | 55.18% · 27 / 36 | 37.24% | **+2.84 pp · 10.07× D** |
| `ood5` 16b SciImg (31.7 MB) | 54.30% · 9,583 / **24,654** | **68.21%** · 777 / **878** | 50.85% · 81 / 88 | 20.28% | **+17.36 pp · 9.97× D** |
| `ood1` WinDLL (34.5 MB) | 62.28% · 5,417 / **23,603** | **72.77%** · 82 / **405** | 69.25% · 126 / 139 | 68.17% | **+3.52 pp · 2.91× D** |
| `mozilla` Alpha EXE (51.2 MB) | 60.26% · 6,137 / **28,247** | **68.61%** · 101 / **275** | 68.50% · 122 / 124 | 68.82% | **+0.11 pp · 2.22× D** |
| `ooffice` DLL (6.2 MB) | 50.83% · 2,039 / **10,467** | **64.45%** · 34 / **125** | 58.46% · 27 / 29 | 56.24% | **+5.99 pp · 4.31× D** |
| `osdb` MySQL (10.1 MB) | 64.15% · 4,708 / **18,324** | **76.99%** · 34 / **207** | 76.71% · 62 / 70 | 67.21% | **+0.28 pp · 2.96× D** |
| `nci` ChemDB (33.6 MB) | 89.84% · 12,321 / **41,079** | **95.98%** · 113 / **816** | 95.72% · 321 / 623 | 94.00% | **+0.26 pp · 1.31× D** |
| `xml` XML (5.3 MB) | 85.74% · 3,077 / **15,320** | **93.00%** · 46 / **453** | 92.77% · 94 / 144 | 90.92% | **+0.23 pp · 3.15× D** |
| `samba` C Src (21.6 MB) | 74.70% · 6,770 / **26,048** | **81.62%** · 61 / **266** | 81.43% · 103 / 114 | 79.80% | **+0.19 pp · 2.33× D** |
| `ood2` C++ Src (16.9 MB) | 85.99% · 7,898 / **30,354** | **91.47%** · 75 / **533** | 91.39% · 159 / 213 | 90.29% | **+0.08 pp · 2.50× D** |
| `dickens` Novel (10.2 MB) | 61.21% · 3,343 / 12,089 | **77.08%** · 37 / **186** | 76.91% · 54 / 77 | 69.01% | **+0.17 pp · 2.41× D** |
| `webster` Dict (41.5 MB) | 68.63% · 5,187 / **24,568** | **82.91%** · 77 / **572** | 82.50% · 183 / 275 | 75.87% | **+0.41 pp · 2.08× D** |
| `telemetry` 32B (64.0 MB) | 81.07% · 24,005 / **39,209** | **82.52%** · 973 / **2,466** | 57.38% · 146 / 185 | 59.00% | **+25.14 pp · 13.33× D** |
| `ood4` 44B (33.6 MB) | 91.88% · 12,459 / 21,519 | **92.98%** · 306 / **670** | 84.23% · 163 / 214 | 82.75% | **+8.75 pp · 3.13× D** |
| `ndjson` Logs (67.9 MB) | 83.58% · 10,848 / **40,621** | **91.33%** · 100 / **681** | 91.22% · 280 / 594 | 88.27% | **+0.11 pp · 1.15× D** |
| `ood6` ZIPs (104.6 MB) | 0.02% · 14,965 / 23,020 | -0.00% · **17,452 / 16,208** *(arch-fast **22.41 GB/s**)* | 0.14% · 158 / 157 | 0.21% | **110× C / 103× D** (bypass) |

<p align="center">
  <img src="../assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max vs libbsc BWT" width="100%" />
</p>

### 6.4 Hardware Memory-Bandwidth Roofline & Empirical Shannon Bounds

Measured directly via `stratos bench roofline` ([`20_blood_v1_9_roofline.txt`](results_blood/20_blood_v1_9_roofline.txt)):

| Physical `copy_bytes` Roofline | Stream Rate | Aggregate R+W Bus |
|---|---:|---:|
| `Memcpy 16 MiB` (in-L3, 1T / 32T) | 52.22 / **58.66 GB/s** | 104.43 / **117.32 GB/s** |
| `Memcpy 64 MiB` (L3/RAM, 32T) | **61.36 GB/s** | **122.72 GB/s** |
| `Memcpy 256 MiB` (DDR5, 1T / 32T) | 23.14 / **25.25 GB/s** | 46.28 / **50.49 GB/s** |

- **Bus Saturation During Full Decompression (`Bus BW = (N + C) / t_decode`):**
  - `silesia.bin`: `D(raw) = 28.37 GB/s` (**73.9%** of 256 MiB DDR5 bus!), `D(chk) = 27.98 GB/s` (`72.9%`).
  - `ndjson_logs.jsonl`: `D(raw) = 44.59 GB/s` (`42.3%` of 64 MiB L3/RAM bus), `D(chk) = 41.41 GB/s` (`39.3%`).
  - `binary_telemetry.bin`: `D(raw) = 38.24 GB/s`, `D(chk) = 37.78 GB/s`.
  - `random_incompressible.bin`: `C = 43.34 GB/s`, `D(chk) = 35.58 GB/s` (`60.7%` of 16 MiB L3 bus).

#### Empirical Shannon Entropy ($H_0$, Order-1 Markov $H_1$) vs. STRATOS Actual Bits/Byte (bpb)

| Corpus | $H_0$ bpb | $H_1$ bpb | `FAST` | `BAL` | `HIGH` | `ARCH-F` | `ARCH-M` | `ARCH-M` vs. $H_1$ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | 6.362 | 4.701 | 2.518 | 2.286 | **2.051** | **1.917** | **1.783** | **-2.918 bpb** |
| `enwik8` | 5.080 | 3.886 | 3.050 | 2.764 | **2.417** | **2.135** | **1.917** | **-1.969 bpb** |
| `real_source_code.bin` | 4.775 | 3.469 | 1.755 | 1.534 | **1.289** | **1.266** | **1.142** | **-2.328 bpb** |
| `ndjson_logs.jsonl` | 5.097 | 3.111 | 1.314 | 1.181 | **0.938** | **0.749** | **0.693** | **-2.418 bpb** |
| `binary_telemetry.bin` | 5.762 | 4.405 | 1.514 | 1.506 | **1.485** | **1.412** | **1.398** | **-3.007 bpb** |
| `sao` (StarCat) | 7.525 | 5.835 | 5.118 | 5.063 | **5.075** | **5.098** | **5.031** | **-0.805 bpb** |
| `mr` (16b MRI) | 3.684 | 3.217 | 2.139 | 1.787 | **1.909** | **1.561** | **1.560** | **-1.657 bpb** |
| `x-ray` (16b XR) | 6.605 | 5.579 | 3.595 | 3.591 | **3.524** | **3.361** | **3.359** | **-2.221 bpb** |
| `random_incompressible` | 8.000 | 7.997 | **8.000** | **8.000** | **8.000** | **8.000** | **8.000** | `+0.003 bpb` |

### 6.5 Pure-Blood Release Progression (`v1.0` → `v1.9.0`)

| Metric | Initial Blood (`01`) | `v1.5.0` (`11`) | `v1.8.0` (`17`) | **`v1.9.0` (`19`)** | Total Gain (`01 → v1.9.0`) |
|---|---:|---:|---:|---:|---|
| Silesia `FAST` D (`32T chk` / `1T`) | 18.60 / 1.34 GB/s | 25.30 / 2.23 GB/s | 26.69 / 2.30 GB/s | **28.26 / 2.34 GB/s** | **+51.9% 32T · +75% 1T (5-axis sweep over `Zstd -3`!)** |
| Silesia `BALANCED` D (`32T`) | 18.52 GB/s | 20.01 GB/s | 20.82 GB/s | **26.80 GB/s** | **+44.7% D** (`71.42% @ 2.47 GB/s C`) |
| Silesia `HIGH` Red% / D (`32T`) | 71.32% / 11.4 GB/s | 74.06% / 11.2 GB/s | 74.29% / 16.7 GB/s | **74.36% / 24.56 GB/s** | **+3.04 pp · +115% D (`+1.35 pp > Zstd -19`!)** |
| 4K `RPC-T1` Silesia / NDJSON / Dict | 54.2% / 65.5% / — | 54.2% / 65.5% / — | 56.5% / 68.3% / 80.2% | **58.39% / 69.95% / 81.04%** | **+4.2–4.5 pp (`5.27×` Dict 4K JSON!)** |
| Silesia `ARCH-MAX` Red% / `mr` 16b | 76.53% / 77.6% | 77.35% / 79.7% | 77.71% / 80.49% | **77.71% / 80.49%** | **+1.18 pp Silesia · +2.9 pp MRI (18/18 vs `libbsc`!)** |
| Telemetry 64 MB `TURBO` (Zero Schema) | — | 35.43 / 41.08 GB/s | 35.21 / 42.21 GB/s | **36.10 / 42.64 GB/s** | **3-way sweep over schema-known `C-Blosc2`!** |
| `STSK` 212 MB 4 KiB Seek p50 | 1.083 ms | 0.694 ms | 0.278 ms | **0.278 ms** | **-74.3% latency (`3.9×` faster!)** |
| Compressible Domains Sweeping `libbsc` | 7 / 18 | 17 / 18 | 18 / 18 | **18 / 18 (100%)** | **100% sweep across all 18 workloads** |

---

## 7. Verification, Security Testing & Release Engineering

### 7.1 Test & Adversarial Regression Suite (`src/stratos_tests.blood`)

All **20 deterministic release tests** plus a VM-shrinking fuzz test run in CI on every push and release:

- **Primitives & Codecs:** `hash64_streaming_matches_oneshot`, `entropy_huf_fse_fse10_roundtrip`, `lz_rpc_and_dc5_all_levels`, `strd2_all_strides_and_med16_and_bcj`, `sais_bwt_and_archival_fast_max_roundtrip`, `c_abi_exports_roundtrip`.
- **Static Allocation Gate:** `rpc_steady_state_zero_heap_allocs` enforcing `@budget(max_heap_allocs: 0)`.
- **Adversarial & Security Regressions (derived from prior independent security audits):**
  - `astra_b1_dict_enforcement_and_packet_inspection` — fail-closed missing/mismatched dictionary rejection & `dict_id` inspection across `S5RP`/`S5PK`/`STR5`.
  - `astra_b2_m1_all_fec_terminal_singleton_and_streaming_nodup` — interior loss, trailing singleton loss, non-FEC terminal truncation rejection, and streaming trailing-parity drain (zero duplicate delivery).
  - `astra_b3_archival_bounded_memory` — archival wave-bounded receiver invariants.
  - `astra_b4_m3_stsk_boundary_shift_and_over_65536_frames` — shifted-boundary seek-table rejection even with recomputed footer hash, plus `>65,536`-frame index roundtrip.
  - `astra_b5_rpc_fec_streaming_under_256kib` — verifies RPC + `XOR(K,1)` FEC stays `<256 KiB`.
  - `streaming_1byte_backpressure_and_resync` — 1-byte incremental feeding/output backpressure & `DStream.resync()` recovery after injected garbage.
- **Version Regressions (`v1.1` → `v1.9`):** `v11_multitile_qlfc_bcj_lzp_stride_huf_med16v2_roundtrip`, `v12_bije8e9_strd2_bwt_qlfc_high_regression`, `v13_bt4_high_8m_arch_zmm_s32_wide_seq_regression`, `v14_turbo_strd_pack_and_rs_fec_mds_regression`, `v16_split_risc_bcj_packed_fse_compact_huf_regression`, `v17_med16_v3_and_fastcover_dict_t1_regression`, and `v19_p9_p10_regression` (dense overlapping SWAR `bcj_decode_inplace_at`, LE & BE decoupled 8-strip AVX2 `MED16_V2` with remainder rows + uniform-noise auto-fast fallback + truncation rejection, 1.5 MiB `STR5-HIGH` `12/12/32` inline 2-refill, and dual-stream `smode = 3` + 544 B cached dict prior + `<256 KiB` RAM + corruption rejection).
- **Shrinking Fuzz Suite:** `fuzz_roundtrip_and_corrupt_rejection` — randomized roundtrip + bit-flip/truncation corruption rejection across all formats and profiles.

### 7.2 Continuous Integration & Prebuilt Releases

- **3-OS CI ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)):** Runs on **Linux (`x86_64`)**, **macOS (`arm64`)**, and **Windows (`x86_64`)** using Blood `0.0.25`: `blood check`, `blood lint` (0 warnings), `blood test --release --skip-tag fuzz`, 5-second shrinking fuzz, CLI + `cdylib` build, strict `clang -x c -std=c11 -Wall -Wextra -Werror -fsyntax-only stratos.h` verification, and end-to-end CLI `compress`/`inspect`/`seek`/`decompress` bit-exact smoke tests in both `fast` and `arch-max`.
- **Official Release Pipeline ([`.github/workflows/release.yml`](../.github/workflows/release.yml)):** Tagging `v*` builds Full-LTO artifacts across all 3 platforms, verifies roundtrip integrity, bundles `README.md` + `LICENSE` + CLI + shared library + `stratos.h`, generates `SHA256SUMS.txt`, and publishes to GitHub Releases.

---

## 8. Current SOTA Standing, Limitations & Engineering Roadmap

A live scorecard is maintained in [`docs/SOTA_TRACKER.md`](SOTA_TRACKER.md). Summary of STRATOS's `v1.9.0` competitive boundary:

### 8.1 Confirmed SOTA Areas

1. **5-Axis Sweep Over `Zstd -3` (`STR5-FAST`):** `68.53%` @ **7.63 C / 28.26 GB/s D CHECKED** (`28.37` raw roofline = `73.9%` DDR5 bus; `1T 2,343`, `16T 22,025`), **0.90 ms** 16 MiB decode, **29.6 / 31.6 / 41.8–44.6 GB/s** on Wiki/Code/JSON, and **0.278 ms** 4 KiB seek!
2. **High-Ratio & Balanced Multi-Core Datacenter (`STR5-HIGH` / `STR5-BALANCED`):** `high` sweeps `Zstd -19` on **all 4 ratios (`+0.01` to `+1.35 pp`) AND 3 of 4 compress speeds** while hitting **24.56 GB/s** Silesia D (`+47%`!) & **33.18 GB/s** NDJSON D inside `3.94 MiB` stream RAM; `balanced` beats `Zstd -12` by `+0.42 pp` at `2.92×` C and **26.80 GB/s** Silesia D (`+28.7%`!).
3. **3-Way Sweep Over `LZ4` (`STR5-TURBO`):** `52.89%` @ **14.25 C / 28.75 GB/s D** (`1T 4.81 GB/s`) on Silesia; **46.5–47.0 GB/s** on Source/NDJSON.
4. **3-Way Sweep Over Schema-Known `C-Blosc2` With ZERO Schema (`STR5-TURBO` / `FAST`):** `79.68%` @ **36.10 C / 42.64 GB/s D** (`fast` `81.07%` @ `36.6–39.2 GB/s` D, `1T 7.35 GB/s`; `1 GiB` `25.0 / 29.3 GB/s`).
5. **100% (18/18) Single-Pass Archival Sweep Over `libbsc` (`ARCH-MAX` / `ARCH-FAST`):** Sweeps `libbsc BWT` in BOTH smaller size and faster decode across all 18 real-world compressible workloads (`silesia 77.71% @ 530 D`, `mozilla 68.61% @ 275 D`, `arch-fast 76.04% @ 2.06 GB/s`, `ood6` ZIP bypass **22.41 GB/s**) inside `<=100 MiB` RAM.
6. **Zero-Schema 16-Bit Medical & Scientific Imaging (`MED16_V3` + Decoupled AVX2 `MED16_V2`):** `mr` **80.49%** (`1.560 bpb` @ `706–761 D`), `x-ray` **58.02%** (`3.359 bpb`), `ood5` **68.21%** (`878 D`) — beating `libbsc` at `10×` D and beating dedicated JPEG-LS with zero schema; `fast` hits **18.7–24.7 GB/s** D.
7. **Zero-Header Adaptive Small-Block & FASTCOVER Dict 1T RPC (`<256 KiB` RAM) + SIMD MDS `RS(K, M)` FEC:** `4K` `RPC-T1` **58.39%** Silesia / **69.95%** NDJSON / **81.04% (`5.27×`!)** Dict 4K NDJSON; `64K` NDJSON **6.51 GB/s** (`10 µs`) / **82.53% @ 2.67 GB/s**; `RS(8,2)` `0.002 ms` parity / `0.023 ms` 2-drop recover inside `148/169 KiB`.
8. **Ultra-Fast Incompressible / Pre-Compressed Auto-Bypass:** **43.34 GB/s C / 39.89 GB/s D** on random data (`3.6×` `LZ4`), `8.000 bpb` zero expansion.

### 8.2 Next Engineering Frontier (`v1.10.0+`)

1. **`ARCH-FAST` Decode (`2.06 → 2.8–3.2+ GB/s`) & `ARCH-MAX` Ratio (`77.71% → 78.0%+`):** Pre-adjusted / wider InvBWT + rANS acceleration, higher-order QLFC modeling, and `ARCH-FAST` LZP/modeling upgrades.
2. **Wide-Stripe High-Rate `RS(K, M)` (`arXiv:2611.39008`) & Expanded C11 ABI:** FWHT / LCH-FFT wide-stripe RS (`K <= 224, M <= 32`) plus streaming, dictionary, RS FEC, and `STSK` seek opaque C11 handle exports.
3. **`STR5-HIGH` Enwik8/Source 32T Decode (`18.1–18.3 → 25+ GB/s`) & Enwik8 C (`97 → 115+ MB/s`):** Eliminating 2 MiB block wave quantization on medium-sized corpora without sacrificing `STR5-HIGH`'s 4/4 ratio sweep over `Zstd -19`.
4. **Out-of-Scope Specialized Codecs:** Dedicated typed columnar DB encodings (Parquet/ALP/Vortex), static web dictionaries (Brotli), and multi-GB offline archivers (LZMA2/PAQ/CMIX) remain distinct problem classes outside bounded-RAM general-purpose single-pass compression.
