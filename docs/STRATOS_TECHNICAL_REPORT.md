# STRATOS Technical Report (v1.8.0 — Pure Blood Architecture)

**Status:** Release `v1.8.0` (MIT License)  
**Implementation:** 100% Pure [Blood](https://github.com/anomalyco/blood) (`v0.0.25`, 10 modules, 23,232 LOC, **0 `unsafe` blocks**, **0 external C dependencies**)  
**Reference Benchmark Platform:** AMD Ryzen 9 9950X3D (16C/32T), DDR5, Blood `--release --opt 3 --lto full`, Med-5 every-run byte-exact verified  
**Primary Raw Logs:** [`docs/results_blood/17_blood_v1_8_all.txt`](results_blood/17_blood_v1_8_all.txt), [`docs/results_blood/18_blood_v1_8_roofline.txt`](results_blood/18_blood_v1_8_roofline.txt), [`docs/results_v5/03_native_competitors_with_zstd19.txt`](results_v5/03_native_competitors_with_zstd19.txt), [`docs/results_v5/08_domain_sota_matrix_v51.txt`](results_v5/08_domain_sota_matrix_v51.txt), [`docs/results_v4/12_blosc2_native.txt`](results_v4/12_blosc2_native.txt)

---

## 1. Executive Summary

**STRATOS** is a unified, memory-safe lossless compression and transmission architecture designed to eliminate the traditional three-library stack (`LZ4` for micro-latency packets, `Zstd` for general datacenter streams, and `libbsc` for high-density BWT archives) — plus external Reed–Solomon FEC libraries — inside a single ~1.1 MB executable and zero-dependency C11 shared library.

Following its full clean-room rewrite from C++/CUDA into pure **Blood** and eight subsequent optimization cycles (`v1.1.0` → `v1.8.0`), STRATOS achieves **zero `unsafe` code** and **zero external C libraries** (including a complete clean-room, bounds-proved $O(n)$ SA-IS BWT replacing `libsais`, a parallel `MED16_V3` 16-bit medical/scientific imaging codec, a FASTCOVER-class dictionary trainer, and a pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` codec) while establishing a Pareto-leading frontier across all four operational regimes:

1. **Regime 1 — Single-Threaded RPC, Micro-Messages, FASTCOVER Dictionaries & MDS Burst FEC (`S5RP` / `S5PK`, `<256 KiB` RAM):**
   - Call-free zero-trap `rpc_t0_decode_fast_leaf` lifts 1T decode across every workload: `rpc` beats `LZ4` (**52.10%** vs. `51.82%` on 64 KiB Silesia, **4.39 GB/s** D / **4.83 GB/s** at 256 KiB), hits **6.57 GB/s** (`10 µs` p50) on 64 KiB NDJSON, **5.23 GB/s** on 4 KiB NDJSON, and **4.24 GB/s** on 64 KiB source code; `rpc-ratio` beats `Zstd -1` (**64.74%** vs. `63.87%`, **1.57 GB/s** D) and reaches **56.51%** (4K Silesia) / **68.31%** (4K NDJSON).
   - Clean-room FASTCOVER (`d=6, k=64`) `Dict.train` + lazy read-only 2-way 32 KiB pre-digested `dict_htab` (`2 ns` cache hit!) + dict-enabled `RPC-T1` with lazy match push 4 KiB NDJSON dictionary compression to **72.74% (+17.53 pp)** @ **447.3 C / 2,535.2 D MB/s** (`rpc` T0) and **80.21% (+12.03 pp, 5.05×!)** (`rpc-ratio` T1, **+25.00 pp** over T0 NoDict!).
   - Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M = 1..=8`) over $\mathbb{F}_{2^8}$ using a column-normalized Cauchy matrix and 64-byte `VPSHUFB` nibble-table SIMD: **0.002 ms** parity encode (`M=2`), **0.024 ms** 2-packet burst recovery + decode on 64 KiB, strictly inside **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).
2. **Regime 2 — Multi-Core Datacenter LZ (`STR5-TURBO` / `FAST` / `BALANCED` / `HIGH`):**
   - **`turbo` (3-way sweep over `LZ4`):** Lock-free `turbo_lz_compress_stack` + `!need_pool` zero-mutex decode + call-free zero-trap T0 decode reaches **52.89% at 14.08 GB/s C / 28.77 GB/s D** on 212 MB Silesia (`1T D = 4.82 GB/s`!) — **sweeping `LZ4` (`52.59%`, `13.33 C / 26.91 D`) on all three axes AND beating `Zstd -3` D (`28.23 GB/s`)**, and reaching **33.24 GB/s** (`enwik8`), **48.82 GB/s** (`source`), and **47.82 GB/s** (`ndjson`).
   - **`fast` (NEW `v1.8.0` 5-Axis Sweep Over Native C `Zstd -3`!):** Zero-memcpy `Box<WorkerDec/Enc>` Knuth-hashed 32-shard pools (`1,373 µs → 1 µs` setup!), L2-hot `512 KiB` unstructured default + `max_dc_w=256`, batched 8-strip `MED16_V2`, fused single-pass `fse_read_table_seq`, and 2-point ASCII AST fast-reject push `fast` to **68.53% (+0.31 pp over `Zstd -3`) at 7.17 GB/s C / 28.52 GB/s D raw (`28.23 GB/s` checked = 74.0% of physical DDR5 `memcpy`!; `26.69 GB/s` checked in full multi-suite run)**, **beating native C `Zstd -3` on ALL 5 axes: Ratio, Compress, 1T D (`2,298 vs 2,157 MB/s`), 16T D (`21.93 vs 19.71 GB/s`, `+11.3%`!), and 32T D**, while rocketing Wiki/Source/NDJSON D to **29.41 / 30.48 / 41.34 GB/s**, 16 MiB latency to **3.28 / 1.07 ms**, and **`STSK` 4 KiB seek to `0.278 ms p50` (`2.46×` faster!)**.
   - **`balanced`** beats `Zstd -12` by **+0.46 pp** at **2.89× compression speed** (`71.46%` @ **2.45 / 20.82 GB/s** on Silesia; **37.47 GB/s** D on NDJSON).
   - **`high` (`v1.8.0`):** 8 MiB L3-friendly `BT4` (`bt_find_and_insert`/`bt_insert_only` register-tightened!) + half-block split read-only 4-way `hash6` + 16 KiB L1D-hot split DP + telescoping `ll_price_q8` **sweeps `Zstd -19` in ratio across all 4 Suite 2 corpora AND beats `Zstd -19` compress speed on 3 of 4** (`silesia 74.29% @ 146 C / 16.70 GB/s D`, `source 83.71% @ 97 C / 18.99 GB/s D`, `ndjson 88.28% @ 138 C / 33.27 GB/s D`, `enwik8 69.55% @ 94 C / 15.91 GB/s D`) while capping streaming `CStream HIGH` RAM at **3.94 MiB** (`<4.00 MiB`).
3. **Regime 3 — Zero-Schema Structured, 16-Bit Imaging & Bypass Transforms (`STRD_V2`, `MED16_V3`/`MED16_V2`, `BijE8E9`, `ARM64 BL` / `Alpha BSR`, S2):**
   - **Zero-schema `turbo`** reaches **79.68% at 35.21 GB/s C / 42.21 GB/s D** (`Oracle32`: **79.71% @ 39.01 C / 42.72 GB/s D**) — **sweeping schema-known `C-Blosc2` (`78.66% @ 31.34 C / 35.53 GB/s D`) across ratio (+1.02 pp), compression (+12.3%), AND decompression (+18.8%) with zero schema!**
   - Zero-schema `fast` reaches **81.07% @ 28.07 C / 36.37–38.97 GB/s D** (`1T D = 6.86 GB/s` — even `fast` beats `C-Blosc2` D!); `1 GiB` telemetry reaches **80.90% @ 27.17 C / 29.98 GB/s D** (`turbo`) and **81.95% @ 24.85 C / 28.25 GB/s D** (`fast`)!
   - Automatic incompressible bypass reaches **40.82–48.06 GB/s C** (`8.000 bpb` zero expansion), with `ood6` ZIP archives at **20.05 C / 24.61 GB/s D** (`fast`), **21.58 C / 19.04 GB/s D** (`arch-fast`), and **18.79 C / 16.78 GB/s D** (`arch-max`).
   - **`MED16_V3` (`ARCH_TF_MED16_V3 = 8`) + Batched `MED16_V2` (`v1.8.0`):** Division-free `MED16_RECIP1024` LUT in `MED16_V3` hits **80.49% MRI (`1.560 bpb` @ 611 C / 745 D MB/s, 10.34× `libbsc` D)**, **58.02% X-Ray (`3.359 bpb` @ 337 C / 370 D MB/s, 10.29× `libbsc` D)**, and **68.21% SciImg (`778 C / 877 D MB/s`, 9.96× `libbsc` D)** — beating dedicated JPEG-LS with zero schema, while batched 8-strip `MED16_V2` launches `fast` imaging decode to **19.49 GB/s MRI (`+54%`) / 24.66 GB/s SciImg (`+51%`)**!
4. **Regime 4 — Bounded-RAM BWT+QLFC Archival (`ARCH-FAST` / `ARCH-MAX`, `<128 MiB` Receiver RAM — 100% 18/18 Sweep Strengthened in `v1.8.0`!):**
   - `arch-fast` (branchless `u8x32` MTF `MTF_MASK32` + zero-alloc `ArchBwtWs` + KL-optimal 16-region rANS + `MED16_V3`) hits **76.04%** on Silesia (**388 C / 2,098 D**, **4.95×** `libbsc BWT` D), Enwik8 **73.32%** (`1,963 D`), Source **84.18%** (`2,338 D`), NDJSON **90.64%** (`2,729 D`), Telemetry **82.35%** (**1,928 C / 5,926 D**).
   - `arch-max` **sweeps native C `libbsc BWT+QLFC` in BOTH ratio AND decode speed across ALL 18 of 18 real-world compressible workloads** — Silesia **77.71% @ 269 C / 516 D (`+0.62 pp` vs `libbsc BWT`, `1.783 bpb`)** and DEC Alpha `mozilla` **68.61% @ 113 C / 301 D** (`+0.11 pp` at `2.43×` D)!

**Candid Scope & Tradeoffs:** Native `Zstd -12/-19` retain a 32T decompression edge over `STR5-BALANCED` / `STR5-HIGH` specifically on mixed Silesia (`28.23 / 25.99` vs. `20.82 / 16.70 GB/s`, while `STR5-HIGH` matches `Zstd -19` on NDJSON at `33.27 GB/s` and `STR5-FAST` beats `Zstd -3` across all 5 axes!) and `Zstd -19` retains a slight Enwik8 compress speed edge (`114.5 vs 94–101 MB/s`); and specialized domain codecs (JPEG-LS/JXL, Parquet/ALP, multi-GB LZMA2/PAQ/CMIX) target distinct problem classes outside general-purpose single-pass compression.

<p align="center">
  <img src="../assets/charts/pareto_frontier.png" alt="STRATOS v1.8.0 Pareto Frontier on Silesia 212 MB" width="100%" />
</p>

---

## 2. Codebase Architecture, Safety & Build Topology

STRATOS is structured as a single self-contained Blood package (`package.blood`) with `src/` as its sole compilation root. Legacy third-party reference repositories in `third_party/` are **never** linked, compiled, or imported by the production build.

### 2.1 Module Inventory (`src/*.blood`)

| Module | Lines | Bytes | Core Responsibilities |
|---|---:|---:|---|
| [`src/core.blood`](../src/core.blood) | 941 | 25,980 | Public types/enums (`Status`, `Format`, `Profile` incl. `Turbo`, `TxMode`, `Params` incl. `fec_group_m`, `LinkHint`, `FrameInfo`, `SeekEntry`, `MemStats`, `Dict`), `hash64` & $O(1)$-RAM `Hash64Stream`, Q8.8 entropy LUT, varints, call-free SIMD match/copy primitives, block-size (`512 KiB` L2-hot `Fast` unstructured default) & slack constants (`DECODE_SLACK = 96`) |
| [`src/entropy.blood`](../src/entropy.blood) | 2,037 | 69,657 | 4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 decode + zero-run `HUF_MODE_COMPACT`/`REPEAT_COMPACT`), 3-stream FSE/tANS (KL-optimal greedy `fse_normalize` + remaining-budget bit-packed `FSE_MODE_PACKED` + `fse_read_table_norm`), 4-stream 10-bit FSE10 |
| [`src/lz.blood`](../src/lz.blood) | 3,756 | 161,606 | Unified LZ engine: lock-free `turbo_lz_compress_stack`, `RPC` T0/T1 (pre-digested 2-way `dict_htab` + lazy dict matching + call-free zero-trap T0 decode), `DC5` (`Fast` 64K `hash6`, `Balanced` 4-way lazy, `High` 8 MiB L3-friendly `BT4` + half-block split 4-way `hash6` + 16 KiB split DP + telescoping `ll_price_q8`), fused `fse_read_table_seq`, zero-diamond `dc_decode_seq_fast_leaf` & `wide_leaf` |
| [`src/ast.blood`](../src/ast.blood) | 4,685 | 206,730 | Zero-schema portable SIMD transforms: 2-point ASCII fast-reject, `u8x64.usdot` 4-quarter SAD, 5-of-6 midpoint S2/ZIP bypass, native zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK`, batched 8-strip `MED16_V2` / `MED16_FAST`, bijective `BijE8E9` + `ARM64 BL` & `Alpha BSR` RISC CALL BCJ |
| [`src/bwt.blood`](../src/bwt.blood) | 1,565 | 55,371 | Clean-room in-place $O(n)$ SA-IS BWT up to **8 MiB**, parallel 3-pass tiled LF scatter, zero-alloc zero-trap interleaved anchored InvBWT (`bwt_decode_anchored_ws`, `ARCH_ANCHOR_R = 32_768`) |
| [`src/archival.blood`](../src/archival.blood) | 4,048 | 163,768 | Regime 4 codecs: parallel 8/16-strip `MED16_V3` (division-free `MED16_RECIP1024` LUT + WP4 + 365-ctx bias + KT6 range coder), JS/L1 `ARCH_TF_SPLIT = 7`, 256K 18-bit LZP, x86/ARM64/Alpha BCJ, `ARCH-FAST` (32-tile branchless `u8x32` MTF `MTF_MASK32` + 16-region KL-optimal rANS) & `ARCH-MAX` (16-tile `QLFC-v7+`) |
| [`src/container.blood`](../src/container.blood) | 3,803 | 174,367 | `STR5` (`!need_pool` zero-mutex decode + zero-memcpy `Box<WorkerDec/Enc>` Knuth-hashed 32-shard pools + outer archival ZIP bypass & parallel wave blast), `S5RP`, `S5PK` + `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`), `STSK` `O(1)` seek index (`0.278 ms`), bounded wave pools, `CStream`/`DStream`, FASTCOVER `Dict.train`, `select_params`, and `@export` C11 ABI |
| [`src/cli.blood`](../src/cli.blood) | 218 | 8,998 | CLI front-end (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](../src/bench.blood) | 783 | 42,395 | Reproducible 4-regime, `STR5-TURBO`, FASTCOVER Dict T0/T1, `RS(8,2)` FEC, 18-domain, hardware DDR5 `memcpy` roofline & empirical Shannon ($H_0$, $H_1$) benchmark harness |
| [`src/stratos_tests.blood`](../src/stratos_tests.blood) | 1,396 | 70,456 | 19 unit/adversarial regression tests (incl. `MED16_V3`, FASTCOVER `Dict.train`, dict-enabled `RPC-T1` `S5RP`/`S5PK`, `ARCH_TF_SPLIT`, `ARM64`/`Alpha` RISC BCJ, `FSE_MODE_PACKED`, `HUF_MODE_COMPACT`, `RS(K,M)` MDS), `@budget(max_heap_allocs: 0)`, and VM-shrinking fuzz test |
| **Total** | **23,232** | **979,328** | **0 `unsafe` lines · 0 C dependencies · 0 lint warnings** |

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

## 6. Empirical Evaluation (`v1.5.0`)

**Methodology:** All STRATOS `v1.5.0` figures were captured on an idle AMD Ryzen 9 9950X3D (32T) using `stratos.exe` built with Blood `v0.0.25` (`BLOOD_CPU=native`, `--release --opt 3 --lto full`). Every measurement is the **median of 5 iterations (Med-5)** with **every-run byte-exact verification (`YES`)** against the original input. Native C competitors (`LZ4`, `Zstd -1..-19`, `libbsc BWT/ST6+QLFC`, `C-Blosc2 3.10.1`) were measured on the same machine under identical Med-5 byte-exact verification.

### 6.1 Regime 1 — 1T RPC, Micro-Messages & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Profile | Size | Red% | 1T Compress (MB/s) | Comp p50 / p99 | 1T Decompress (MB/s) | Dec p50 / p99 |
|---|---|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | `rpc` (T0) | 4 KiB | 42.18% | 603.2 | `0.007 / 0.034 ms` | 2,920.8 | `0.001 / 0.011 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 4 KiB | 54.23% | 225.2 | `0.018 / 0.038 ms` | 744.8 | `0.006 / 0.009 ms` |
| `silesia.bin` | `rpc` (T0) | 64 KiB | **52.09%** *(vs `LZ4` 51.82%)* | 621.8 | `0.119 / 0.217 ms` | **3,647.1** | `0.017 / 0.079 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 64 KiB | **64.40%** *(vs `Zstd -1` 63.87%)* | 262.1 | `0.257 / 0.513 ms` | **1,489.3** | `0.046 / 0.102 ms` |
| `silesia.bin` | `rpc` (T0) | 256 KiB | 53.69% | 703.1 | `0.414 / 0.684 ms` | 4,017.0 | `0.066 / 0.121 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 256 KiB | 65.78% | 269.1 | `1.051 / 2.177 ms` | **1,609.8** | `0.179 / 0.328 ms` |
| `ndjson_logs` | `rpc` (T0) | 64 KiB | 71.95% | 896.7 | `0.072 / 0.087 ms` | **5,481.7** | **`0.012 / 0.016 ms`** |
| `ndjson_logs` | `rpc-ratio` (T1) | 64 KiB | **81.44%** | 455.1 | `0.141 / 0.183 ms` | **2,439.4** | `0.027 / 0.033 ms` |
| `real_source_code` | `rpc-ratio` (T1) | 64 KiB | 75.94% | 355.4 | `0.178 / 0.257 ms` | **1,765.8** | `0.035 / 0.051 ms` |
| `binary_telemetry` | `rpc` / `rpc-ratio` | 64 KiB | **78.88%** | **752.7** | `0.085 / 0.112 ms` | **3,995.9** | `0.016 / 0.024 ms` |

- **Trained Prefix Dictionary (`S5RP`, 4 KiB NDJSON, `dict_id=1026233423`):** `55.21% → 65.63%` (**+10.42 pp**, `EXACT=YES`).
- **SIMD MDS `RS(8,2)` FEC (`S5PK`, 64 KiB = `8 × 8 KiB` + 2 parities):** Parity encode **0.003 ms** (`M=2`), 2-packet burst recovery + full decode **0.024 ms**, streaming peak RAM **148.0 KiB Enc / 168.6 KiB Dec** (`<< 256 KiB`, `EXACT=YES`).

### 6.2 Regime 2 & 3 — Datacenter (`STR5`) & Structured Telemetry (32T)

| Corpus | Codec / Profile | Red% (Ratio) | Compress (MB/s) | Decompress (MB/s) | Key Comparison |
|---|---|---:|---:|---:|---|
| `silesia.bin` (212 MB) | **STRATOS `turbo`** | **52.89%** (2.12×) | **14,438.3** | **28,505.9** | **3-way sweep over `LZ4`** (`52.59%`, `13.33 C / 26.91 D`) + beats `Zstd -3` D (`28.23 GB/s`; `1T D = 4,063.1 MB/s`) |
| `silesia.bin` (212 MB) | **STRATOS `fast`** | **68.59%** (3.18×) | **7,127.3** | **25,304.3** | Beats `Zstd -3` on **ratio (+0.37 pp), 16T/32T C, 1T D (`2,227 vs 2,157`), and 16T D (`19,769 vs 19,712`)** (`+23.8%` 32T D vs `v1.4.0`; 16 MiB `3.40 / 1.06 ms`) |
| `silesia.bin` (212 MB) | **STRATOS `balanced`** | **71.36%** (3.49×) | **2,422.8** | **20,013.3** | Beats `Zstd -12` (`71.00%`, `848 C`) by **+0.36 pp** at **2.86× C speed** |
| `silesia.bin` (212 MB) | **STRATOS `high`** | **74.06%** (3.86×) | 77.9 | **11,184.9** | Beats `Zstd -19` (`73.01%`, `126 C`) by **+1.05 pp** |
| `enwik8` (100 MB) | **STRATOS `turbo` / `fast` / `high`** | **45.35% / 62.22% / 70.59%** | **10,612** / **5,395** / 70.0 | **33,270** / **26,091** / 13,238 | `turbo` sweeps `LZ4` 3-way (`+2.43 pp`); `fast` beats `Zstd -3` C & D (`+6.8%` D); `high` `+1.52 pp` over `Zstd -19` |
| `real_source_code` (41 MB) | **STRATOS `turbo` / `fast` / `high`** | **66.76% / 78.26% / 84.14%** | **14,919** / **5,895** / 43.7 | **47,024** / **24,095** / 10,690 | `turbo` hits **47.02 GB/s D**; `fast` beats `Zstd -3` C & D (`+4.6%` D); `high` `+0.44 pp` over `Zstd -19` |
| `ndjson_logs` (68 MB) | **STRATOS `turbo` / `fast` / `high`** | **73.52% / 83.58% / 88.34%** | **20,770** / 9,341 / 59.5 | **46,737** / 33,801 / **20,243** | `turbo` hits **46.74 GB/s D**; `high` `+0.07 pp` over `Zstd -19` |
| `binary_telemetry` (64 MB) | **STRATOS `turbo`** *(zero schema!)* | **79.67%** (4.92×) | **35,425.7** | **41,080.9** | **3-way sweep over schema-known `C-Blosc2`** (`78.66% @ 31.34 C / 35.53 D`) with ZERO schema! (`Oracle32`: **36.43 / 42.03 GB/s**) |
| `binary_telemetry` (64 MB) | **STRATOS `fast`** *(zero schema)* | **81.05%** (5.28×) | **23,106.4** | **31,201.2** | **+22.05 pp** over `Zstd -19`, **+2.39 pp** over `Blosc2`; `1T = 3,159 / 6,773 MB/s` (`+35.2%` 1T D vs `v1.4.0`) |
| `telemetry_1gib` (1 GiB) | **STRATOS `turbo` / `fast`** *(zero schema)* | **80.89% / 81.93%** | **21,157 / 19,982** | **29,238 / 26,580** | `turbo` **+41.2% D** vs `v1.4.0` (`29.24 GB/s`!); `fast` auto overhead **`3.84%`** |
| `ood3_struct24` / `ood4_struct44` | **STRATOS `fast`** | **85.66% / 91.85%** | 9,302 / 14,462 | 24,178 / 24,159 | Unseen strides (`24B`, `44B`) auto-detected with zero configuration |
| `random_incompressible` (16 MB) | **STRATOS `fast`** | **0.00%** (1.00×) | **42,474.0** | **44,046.2** | **3.53× C / 2.49× D** faster than `LZ4` (`12.04 / 17.67 GB/s`); **5.36× C** vs `Zstd -1` |
| `ood6_zip_archives` (104.6 MB) | **STRATOS `fast`** | 0.06% | **18,382.3** | **24,055.8** | Instant high-entropy passthrough (`+26%` C vs `v1.4.0`) |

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

Measured directly via `stratos bench roofline` ([`12_blood_v1_5_roofline.txt`](results_blood/12_blood_v1_5_roofline.txt)):

| Physical `copy_bytes` Roofline | Stream Rate | Aggregate R+W Bus |
|---|---:|---:|
| `Memcpy 16 MiB` (in-L3, 1T / 32T) | 34.29 / **54.21 GB/s** | 68.58 / **108.41 GB/s** |
| `Memcpy 64 MiB` (L3/RAM, 32T) | **41.16 GB/s** | **82.31 GB/s** |
| `Memcpy 256 MiB` (DDR5, 1T / 32T) | 22.58 / **24.88 GB/s** | 45.15 / **49.75 GB/s** |

- **Bus Saturation During Full Decompression (`Bus BW = (N + C) / t_decode`):**
  - `random_incompressible.bin`: `D(raw) = 43.46 GB/s` (**80.2%** of 16 MiB L3 bus), `D(chk) = 37.63 GB/s` (`69.4%`).
  - `silesia.bin`: `D(raw) = 24.75 GB/s` (**65.4%** of 256 MiB DDR5 bus — up from `51.6%` in `v1.4.0`!), `D(chk) = 23.30 GB/s` (`61.5%`).
  - `ndjson_logs.jsonl`: `D(raw) = 36.06 GB/s` (**51.0%** of 64 MiB L3/RAM bus), `D(chk) = 33.37 GB/s` (`47.2%`).
  - `binary_telemetry.bin`: `D(raw) = 33.30 GB/s` (**48.1%** of 64 MiB L3/RAM bus), `D(chk) = 25.54 GB/s` (`36.9%`).

#### Empirical Shannon Entropy ($H_0$, Order-1 Markov $H_1$) vs. STRATOS Bits/Byte (bpb)

| Corpus | $H_0$ bpb | $H_1$ bpb | `FAST` | `BAL` | `HIGH` | `ARCH-F` | `ARCH-M` | `ARCH-M` vs. $H_1$ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | 6.362 | 4.701 | 2.513 | 2.291 | 2.075 | **1.955** | **1.812** | **-2.889 bpb** |
| `enwik8` | 5.080 | 3.886 | 3.022 | 2.771 | 2.352 | **2.135** | **1.918** | **-1.968 bpb** |
| `real_source_code.bin` | 4.775 | 3.469 | 1.739 | 1.543 | 1.269 | **1.266** | **1.142** | **-2.327 bpb** |
| `ndjson_logs.jsonl` | 5.097 | 3.111 | 1.314 | 1.185 | 0.933 | **0.749** | **0.693** | **-2.418 bpb** |
| `binary_telemetry.bin` | 5.762 | 4.405 | 1.516 | 1.508 | 1.488 | **1.412** | **1.398** | **-3.007 bpb** |
| `sao` (StarCat) | 7.525 | 5.835 | 5.089 | 5.069 | 5.104 | **5.098** | **5.031** | **-0.804 bpb** |
| `mr` (16b MRI) | 3.684 | 3.217 | 2.139 | 1.737 | 1.914 | **1.731** | **1.623** | **-1.595 bpb** |
| `x-ray` (16b XR) | 6.605 | 5.579 | 3.596 | 3.572 | 3.489 | **3.672** | **3.560** | **-2.090 bpb** |
| `random_incompressible` | 8.000 | 7.997 | **8.000** | **8.000** | **8.000** | **8.000** | **8.000** | `+0.003 bpb` |

### 6.5 Pure-Blood Release Progression (`v1.0` → `v1.5.0`)

| Metric | Initial Blood (`01`) | `v1.3.0` (`07`) | `v1.4.0` (`09`) | **`v1.5.0` (`11`)** | Total Gain (`01 → v1.5.0`) |
|---|---:|---:|---:|---:|---|
| Silesia `TURBO` C / D (`52.89%`) | — | — | 12.31 / 28.43 GB/s | **14.44 / 28.51 GB/s** | **3-way sweep over `LZ4` + beats `Zstd -3` D** |
| Silesia `FAST` D (`32T` / `1T`) | 18.60 / 1.34 GB/s | 18.97 / 1.52 GB/s | 20.44 / 1.70 GB/s | **25.30 / 2.23 GB/s** | **+36.0% 32T · +66% 1T (beats `Zstd -3` 1T & 16T!)** |
| Silesia `HIGH` Red% | 71.32% | 74.06% | 74.06% | **74.06%** | **+2.74 pp** (`+1.05 pp` over `Zstd -19`) |
| Silesia `ARCH-MAX` Red% | 76.53% | 77.35% | 77.35% | **77.35%** | **+0.82 pp** (beats `libbsc BWT` & `ST6`) |
| Telemetry 64 MB `TURBO` (Zero Schema) | — | — | 28.67 / 31.02 GB/s | **35.43 / 41.08 GB/s** | **3-way sweep over schema-known `C-Blosc2`!** |
| Telemetry `1 GiB` `TURBO` D | — | — | 20.71 GB/s | **29.24 GB/s** | **+41.2% DRAM-bound decode!** |
| Telemetry `1T` `FAST` D | — | 3.76 GB/s | 5.01 GB/s | **6.77 GB/s** | **+80.1% 1T decode!** |
| `STSK` 212 MB 4 KiB Seek p50 | 1.083 ms | 0.824 ms | 0.718 ms | **0.694 ms** | **-35.9% latency** |
| Compressible Domains Sweeping `libbsc` | 7 / 18 | 17 / 18 | 17 / 18 | **17 / 18** | **+10 domains unlocked** |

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
