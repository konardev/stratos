<p align="center">
  <img src="assets/icon.svg" alt="STRATOS" width="96" />
</p>

# STRATOS v5.2 — Pure-Blood Unified Lossless Codec

**STRATOS** is a single, zero-unsafe, zero-C-dependency **pure-Blood** lossless compression library, CLI, and C11 shared-library codec spanning all four performance regimes — from sub-millisecond `<256 KiB` RPC micro-messages to multi-GB/s datacenter & zero-schema structured/scientific workloads and WAN/archival BWT compression.

Rewritten from the ground up in [Blood](https://github.com/anomalyco/blood), STRATOS v5.2 replaces 33,797 lines of C++/CUDA/experiments plus external `libsais` and CUDA DLLs with **10 clean, portable `.blood` files** (zero `unsafe`, zero C/CUDA dependencies) while matching compression ratios and outperforming the hand-tuned C++ v5.1 implementation across RPC, datacenter, structured, and archival decode workloads.

---

## Architecture (10 Pure-Blood Modules)

| Module | Role |
|---|---|
| [`package.blood`](package.blood) | Root package manifest (`stratos.main` CLI entry + `@export("stratos_*")` C11 FFI) |
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM `Hash64Stream`, compile-time Q8.8 entropy LUT, SIMD `u8x32`/`u8x16.swizzle` match & copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Canonical Huffman (`0`-trap leaf), 3-stream FSE/tANS, 4-stream 10-bit FSE10 |
| [`src/lz.blood`](src/lz.blood) | Unified Regime 1 (`RPC` T0-Ultra + prefix dict, `RPC_RATIO` T1-Compact) & Regime 2 (`DC5` FAST 1-way 64K `hash6`, BALANCED 4-way `hash5`+`hash7` lazy, HIGH 2 MiB exact-price AoS DP optimal parser) with 8-bit tagged hashes and 64-bit packed FSE sequences |
| [`src/ast.blood`](src/ast.blood) | Portable SIMD zero-schema transforms: AVX-512 VNNI `u8x64.usdot` stride detection, `STRD_V2` (`S=2..64`), branchless `MED16_V2` 16-bit raster predictor, `u8x64` x86 BCJ, S2/8-slice ZIP bypass |
| [`src/bwt.blood`](src/bwt.blood) | Pure-Blood zero-allocation in-place O(n) SA-IS BWT (zero-`t_bits` induced sorting, 100.0% loop-proved) + parallel 3-pass tiled LF & 8-way interleaved anchored InvBWT (100.0% loop-proved) |
| [`src/archival.blood`](src/archival.blood) | Regime 4 (`ARCHIVAL_FAST` 32-tile L1D LUT rANS + Sticky-M1FF, 100.0% loop-proved; `ARCHIVAL_MAX` 194 KiB L2-hot Future-Rank `QLFC-v5.8` with 1st-order Markov rank context, direct 64-bin L1D SSE, compile-time logit tables, and parallel Phase-3 64K LZP) |
| [`src/container.blood`](src/container.blood) | `STR5`, `S5RP`, `S5PK` (28B packet-resync + integrated `XOR(K,1)` FEC with terminal `S5PK_FLAG_LAST`), `STSK` O(1)/O(log N) seekable index, reusable zero-alloc `Engine` (`<=112 MiB` archival receiver cap), bounded streaming `CStream`/`DStream`, `Dict`, `select_params`, and `@export` C11 ABI |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | Unified 4-regime, 18-domain, and hardware roofline / empirical Shannon entropy ($H_0$, $H_1$) Med-5 every-run-verified benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Native release unit tests, `@budget(max_heap_allocs: 0)` steady-state checks, adversarial FEC/STSK/dict/memory regressions, and VM shrinking fuzz suite |

---

## Verified Benchmarks (Pure-Blood v5.2 Pareto Frontier vs Native C Codecs)

Measured on AMD Ryzen 9 9950X3D (32 threads, `BLOOD_CPU=native`, `--release --opt 3 --lto full` + matched PGO), Med-5 with every-run byte-exact verification. Full raw logs:
- Pure-Blood v5.2 Frontier & Roofline: [`docs/results_blood/02_blood_v52_frontier_and_roofline.txt`](docs/results_blood/02_blood_v52_frontier_and_roofline.txt)
- Native C competitor baselines (`LZ4`, `Zstd -1..-19`, `libbsc`): [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt)

### Regime 1 — 1T RPC & Micro-Messages (`S5RP`, `<256 KiB` RAM, zero steady-state heap allocs)

| Workload | Pure-Blood v5.2 Red% | Pure-Blood 1T C / D (MB/s) | Decode p50 | Native C Reference |
|---|---:|---:|---:|---|
| `silesia.bin` 4 KiB (`RPC-T0`) | **42.18%** | 597.1 / **3,095.0** | `0.001 ms` | — |
| `silesia.bin` 64 KiB (`RPC-T0`) | **52.11%** | 636.4 / **4,073.3** | `0.015 ms` | Beats native C `LZ4` (`51.82%`) |
| `silesia.bin` 256 KiB (`RPC-T0`) | **53.69%** | 725.3 / **4,629.9** | `0.061 ms` | — |
| `silesia.bin` 64 KiB (`RPC-T1`) | **64.41%** | 276.0 / **1,258.3** | `0.053 ms` | Beats native C `Zstd -1` (`63.87%`) by +0.54 pp |
| `ndjson_logs` 64 KiB (`RPC-T0`) | **71.95%** | 922.1 / **5,393.6** | `0.012 ms` | — |
| `ndjson_logs` 64 KiB (`RPC-T1`) | **81.43%** | 464.9 / **1,830.3** | `0.035 ms` | — |
| `real_source_code` 64 KiB (`RPC-T1`) | **75.94%** | 364.6 / **1,404.9** | `0.046 ms` | — |
| `binary_telemetry` 64 KiB (`RPC-T0`) | **78.88%** | 622.1 / **2,886.6** | `0.022 ms` | Auto `STRD-Light` inside `<256 KiB` |

Trained 32 KiB prefix dictionary on 4 KiB NDJSON (`S5RP`): **55.21% -> 65.63% (+10.42 pp)**, exact.

### Regime 2 & 3 — Datacenter, Zero-Schema Structured & 16-bit Scientific Imaging (`STR5`, 32T)

| Workload | Profile | Pure-Blood v5.2 Red% | Pure-Blood C / D (MB/s) | Native C Comparison (32T) |
|---|---|---:|---:|---|
| `silesia.bin` (212 MB) | `FAST` | **68.43%** | **6,550.3 / 17,142.0** | Beats `Zstd -3` (`68.22%`, `6,995 MB/s` C); 100% deterministic 1T/16T/32T |
| `silesia.bin` (212 MB) | `BALANCED` | **71.24%** | **2,335.9 / 17,011.8** | Beats `Zstd -12` (`71.00%`, `847.7 MB/s` C) at **2.76x C speed** |
| `silesia.bin` (212 MB) | `HIGH` | **73.18%** | **161.5 / 12,876.0** | Beats `Zstd -19` (`73.01%`, `126.4 MB/s` C) in **both ratio (+0.17 pp) & C speed (+28%)** |
| `silesia.bin` 16 MiB Latency | `FAST` | **68.4%** | **3.18 ms / 1.23 ms** | Sub-5 ms target cleared cleanly |
| `enwik8` (100 MB) | `FAST` / `BAL` / `HIGH` | **61.60% / 65.32% / 68.10%** | **5,397 / 1,772 / 91.1** C; up to **20,514** D | — |
| `real_source_code` (41 MB) | `FAST` / `BAL` / `HIGH` | **77.73% / 80.70% / 82.85%** | **5,991 / 2,179 / 102.5** C; up to **19,820** D | — |
| `ndjson_logs` (68 MB) | `FAST` | **83.18%** | **10,345.8 / 31,709.8** | `HIGH` reaches **87.18%** at `247.1 / 27,060.4 MB/s` |
| `binary_telemetry` (64 MB) | `FAST` Auto | **81.23%** | **13,520.7 / 25,312.5** | **+22.23 pp over `Zstd -19`** (`59.00%`) at **112x C speed** |
| `telemetry_1gib` (1 GiB) | `FAST` Auto | **82.09%** | **13,679.9 / 19,721.2** | Auto vs Oracle32 overhead **0.06%** |
| `ood3_struct24` / `ood4_struct44` | `FAST` | **85.52% / 91.72%** | **10,528 / 12,738** C; **22,901 / 25,742** D | Zero-schema auto-stride |
| `ood6_zip_archives` (105 MB) | `FAST` | 0.06% | **17,736.0 / 20,435.6** | S2 bypass |
| `random_incompressible` (16 MB) | `FAST` | 0.00% | **47,880.2 / 31,091.9** | **3.98x faster C** than native C `LZ4` (`12,042 MB/s`) |

Among general-purpose, zero-schema codecs (`Zstd`, `LZ4`, `libbsc`), `STRD_V2` and `MED16_V2` deliver standout real-world compression and speed on binary structured catalogs (`sao`: 36.28% at 4.11/9.51 GB/s) and 16-bit medical/scientific imagery (`mr`: 78.36% FAST / 79.45% ARCH-MAX; `x-ray`: 55.33% at 2.33/3.31 GB/s; `ood5`: 56.12% FAST / 65.37% ARCH-MAX).

### Regime 4 — WAN / Archival (Pure-Blood Zero-`t_bits` SA-IS BWT, `<=112 MiB` Receiver RAM, 32T)

| Workload | Profile | Pure-Blood v5.2 Red% | Pure-Blood C / D (MB/s) | Native C `libbsc` BWT+QLFC (4 MiB) |
|---|---|---:|---:|---|
| `silesia.bin` | `ARCH-FAST` | **74.98%** | 260.7 / **1,549.2** | **3.66x faster decode** than `libbsc` (`423.7 MB/s`) |
| `silesia.bin` | `ARCH-MAX` | **76.68%** | 199.9 / **358.8** | Within 0.41 pp of `libbsc` (`77.09%`), strictly `<=112 MiB` RAM |
| `enwik8` | `ARCH-MAX` | **75.12%** (`1.990 bpb`) | 157.1 / **298.8** | Within 0.39 pp of `libbsc` (`75.51%`) |
| `real_source_code` | `ARCH-MAX` | **85.47%** | 113.4 / **322.6** | Within 0.20 pp of `libbsc` (`85.67%`) & **faster decode** (`317.6 MB/s`) |
| `ndjson_logs` | `ARCH-MAX` | **91.09%** | 158.7 / **752.5** | Within 0.13 pp of `libbsc` (`91.22%`) at **1.27x decode speed** |
| `binary_telemetry` | `ARCH-MAX` | **82.23%** | **514.0 / 925.5** | **+24.85 pp over `libbsc`** (`57.38%`) at **3.5x C / 5.0x D speed** |
| `random_incompressible` | `ARCH-MAX` | 0.00% | **27,472.1 / 29,361.6** | **853x faster compress** than `libbsc` (`32.2 MB/s`) |

### Hardware Roofline, Empirical Shannon Bounds & Formal BIR Loop Proofs (`stratos bench roofline`)

- **Physical Memory-Bandwidth Roofline (Ryzen 9 9950X3D DDR5, SIMD `copy_bytes` Med-5):**
  - `16 MiB` (in-L3, 32T): `54.54 GB/s` stream (`109.08 GB/s` R+W bus) — STRATOS random bypass hits `38.68–47.88 GB/s` C and `24.97 GB/s` raw D (`45.8%` of L3 copy bus).
  - `64 MiB` (L3/RAM, 32T): `41.11 GB/s` stream (`82.23 GB/s` R+W bus) — `ndjson` decode hits `28.33–31.71 GB/s` (`40.3%` of copy bus); `telemetry` hits `24.50–25.31 GB/s` (`35.4%`).
  - `256 MiB` (pure DDR5, 32T): `23.27 GB/s` stream (`46.55 GB/s` R+W bus) — full-decode `silesia.bin` (Huffman + FSE + LZ + 16-bit MED16/STRD_V2) hits `16.17–17.14 GB/s` (**`45.7%` of physical DDR5 `memcpy` bus**).
- **Empirical Information-Theoretic Shannon Bounds ($H_0$, Order-1 Markov $H_1$):**
  - `silesia.bin`: $H_0 = 6.362$, $H_1 = 4.701$ -> STRATOS `ARCH-MAX` = **`1.866 bpb`** (**`-2.836 bpb` below $H_1$**).
  - `enwik8`: $H_0 = 5.080$, $H_1 = 3.886$ -> STRATOS `ARCH-MAX` = **`1.990 bpb`** (**`-1.896 bpb` below $H_1$**).
  - `binary_telemetry`: $H_0 = 5.762$, $H_1 = 4.405$ -> STRATOS `ARCH-MAX` = **`1.422 bpb`** (**`-2.983 bpb` below $H_1$**).
  - `ndjson_logs`: $H_0 = 5.097$, $H_1 = 3.111$ -> STRATOS `ARCH-MAX` = **`0.712 bpb`** (**`-2.399 bpb` below $H_1$**).
  - `mr` (16-bit MRI): $H_0 = 3.684$, $H_1 = 3.217$ -> STRATOS `ARCH-MAX` = **`1.644 bpb`** (**`-1.574 bpb` below $H_1$**).
  - `random_incompressible`: $H_0 = 8.000$ -> STRATOS = **`8.000 bpb`** (within `0.0025%` of the Pigeonhole Principle lower bound).
- **Formal Blood BIR Bounds-Elimination Proof Census (`blood profile <fn> --prove`):**
  - **100.0% loop-proved:** `huf_decode_4x4_leaf` (`54/0`), `fse10_decode_4x4_leaf` (`54/0`), `sais_induce_u8` (`30/0`), `sais_induce_u32` (`52/1`), `inv_bwt_8way_chunk` (`43/1`), `fastdec_decode_tile_leaf` (`31/2`).
  - **93–98.4% loop-proved:** `qlfc_decode` (`98.4%`), `strd_fused_encode_planes` (`96.4%`), `dc_find_high_opt` (`95.4%`), `rpc_t0_decode_fast_leaf` (`93.5%`), `strd_fused_decode_planes` (`93.0%`).
- **Architectural Frontier Boundaries:** Further ratio gains beyond `ARCH-MAX` (`1.866 bpb` Silesia / `1.990 bpb` Enwik8) are bounded by the `4 MiB` independent block cap (required for 32T parallelism and `<= 128 MiB` receiver RAM) and the $O(50\text{--}1000\times)$ compute wall of neural/PAQ context mixers (`< 5 MB/s`).

### Seek, FEC & Streaming Memory Caps

- **`STSK` Random Access (212 MB Silesia, 203 frames):** `index_load = 0.029 ms`, 4 KiB random range read `p50 = 0.997 ms` (exact). Full frame-boundary, `ublk`, and checksum validation enforced in one-shot, streaming, and index loader.
- **`S5PK` + `XOR(K,1)` FEC:** End-of-message `S5PK_FLAG_LAST`, trailing singleton `XOR(1,1)` parity, and trailing parity consumption in streaming `DStream` (preventing silent truncation or duplicate delivery).
- **Streaming Memory Caps:** `RPC` / `RPC+FEC` `< 256 KiB` (`0.20 / 0.17 MiB`), `FAST` `2.84 / 0.90 MiB`, `HIGH` `3.98 / 0.90 MiB` (`< 4 MiB`), `ARCHIVAL_MAX` one-shot receiver strictly `<= 112 MiB < 128 MiB`.

---

## Quickstart

### Prerequisites
- [Blood toolchain](https://github.com/anomalyco/blood) (`v0.0.25+`) and Clang 16+ / `lld-link`
- Optional: set `BLOOD_CPU=native` for native AVX-512 / Zen 5 / NEON codegen

### Check, Test & Fuzz
```sh
BLOOD_CPU=native blood check
BLOOD_CPU=native blood lint
BLOOD_CPU=native blood test --release --skip-tag fuzz
BLOOD_CPU=native blood test stratos.fuzz_roundtrip_and_corrupt_rejection --fuzz 15s
```

### Build Native CLI & Run Benchmarks
```sh
BLOOD_CPU=native blood build stratos.main --release --opt 3 --lto full -o stratos
./stratos compress input.bin archive.str5 --profile fast --seek
./stratos inspect archive.str5
./stratos seek archive.str5 4096 1024 slice.bin
./stratos decompress archive.str5 restored.bin
./stratos bench quick   # or: all | rpc | dc | arch | domains | roofline
```

### Build C11 Shared Library (`cdylib`) + Header
```sh
BLOOD_CPU=native blood build stratos --release --opt 3 --lto full --emit cdylib --emit-header stratos_blood.h -o stratos_blood.dll
```
Exports `stratos_abi_version`, `stratos_compress_bound`, `stratos_compress_buf`, and `stratos_decompress_buf` directly from pure Blood with zero C glue.
