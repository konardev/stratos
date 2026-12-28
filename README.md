<p align="center">
  <img src="assets/banner.png" alt="STRATOS — Multi-Regime Lossless Compression & Transmission Architecture" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/konardev/stratos/actions/workflows/ci.yml"><img src="https://github.com/konardev/stratos/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <a href="https://github.com/konardev/stratos/releases/latest"><img src="https://img.shields.io/github/v/release/konardev/stratos?color=dc2626&label=release" alt="Latest Release" /></a>
  <img src="https://img.shields.io/badge/written%20in-Pure%20Blood-dc2626" alt="Pure Blood" />
  <img src="https://img.shields.io/badge/unsafe-0%20lines-16a34a" alt="Zero unsafe" />
  <img src="https://img.shields.io/badge/C%20dependencies-0-16a34a" alt="Zero C Dependencies" />
</p>

<h3 align="center">
  One lossless codec that replaces LZ4, Zstd, and libbsc — written in 100% pure <a href="https://github.com/anomalyco/blood">Blood</a> with zero <code>unsafe</code> and zero C dependencies.
</h3>

<p align="center">
  Sub-millisecond <code>&lt;256 KiB</code> RPC packets &nbsp;·&nbsp; <strong>30.7+ GB/s</strong> datacenter decompression &nbsp;·&nbsp; <strong>+22.2 pp</strong> over Zstd -19 on zero-schema telemetry &nbsp;·&nbsp; <strong>BWT+QLFC</strong> archival beating native C <code>libbsc</code> in both ratio &amp; decode speed &nbsp;·&nbsp; Single ~1 MB binary + C11 shared library.
</p>

---

## The 10-Second Scorecard

Every number below is **Med-5, every-run byte-exact verified** on the same AMD Ryzen 9 9950X3D (32T, `--release --opt 3 --lto full` + PGO) against native C `LZ4`, `Zstd`, and `libbsc`.

| Regime | Workload | STRATOS | Native C Baseline | The Headline |
|---|---|---:|---:|---|
| **1T RPC Fast** | Silesia / NDJSON 64 KiB | **52.11%** (`4.29 GB/s`) · **71.95%** (`5.50 GB/s`) | `LZ4`: 51.82% (Silesia) | Beats native C **LZ4** in ratio inside `<256 KiB` RAM; **5.50 GB/s** 1T NDJSON decode |
| **1T RPC Ratio** | Silesia 64 KiB | **64.41%** · `1.25 GB/s` D | `Zstd -1`: 63.87% | Beats native C **Zstd -1** by **+0.54 pp** |
| **32T Fast** | Silesia 212 MB | **68.43%** · `6.83 / 18.42 GB/s` | `Zstd -3`: 68.22% (`7.00 GB/s` C) | Beats **Zstd -3** ratio (`3.17 ms` C / `1.19 ms` D on 16 MiB) |
| **32T Balanced** | Silesia 212 MB | **71.24%** · `2.36 / 18.37 GB/s` | `Zstd -12`: 71.00% (`848 MB/s`) | Beats **Zstd -12** at **2.78×** compression speed |
| **32T High (DP)** | Silesia 212 MB | **73.28%** · `138 MB/s` C · `14.14 GB/s` D | `Zstd -19`: 73.01% (`126 MB/s`) | Beats **Zstd -19** in **both ratio (+0.27 pp) & speed (+9%)** |
| **Zero-Schema Telemetry** | 64 MB 32B Structs | **81.23%** · `14.17 / 25.60 GB/s` | `Zstd -19`: 59.00% (`121 MB/s`) | **+22.23 pp** higher reduction at **117×** compression speed |
| **Incompressible Bypass** | 16 MB Random | **0.00%** · `40.97 / 30.59 GB/s` | `LZ4`: `12.04 GB/s` C | **3.40× faster** than LZ4 on already-compressed/random data |
| **Archival Fast** | Silesia 212 MB | **75.36%** · `345 MB/s` C · `1.98 GB/s` D | `libbsc`: `308 C / 424 MB/s` D | **+12% faster compress** & **4.68× faster decode** than `libbsc` |
| **Archival Max** | Silesia 212 MB | **77.10%** · `268 MB/s` C · `460 MB/s` D | `libbsc`: 77.09% (`424 MB/s` D) | Beats native C **`libbsc` in both ratio & decode speed (+8.6%)** |

---

## Why STRATOS?

- **Zero `unsafe`, Zero External Dependencies** — Just 10 portable `.blood` files. No C libraries, no `libsais`, no hand-written assembly, no `#ifdef` jungles. Five core decode and SA-IS BWT inner loops are **100% formally bounds-proved** by the Blood compiler (`0` loop traps).
- **One Codec Across Every Latency Tier** — From `12 µs` p50 RPC frames (`S5RP`) to `30.7 GB/s` NDJSON decompression (`STR5`) to 4 MiB BWT + 4-tile parallel QLFC archival (`ARCH-MAX`), all speaking one unified framing & C11 ABI.
- **Automatic Zero-Schema Intelligence** — Without a single flag or schema definition, STRATOS detects and unlocks specialized SIMD transforms for:
  - Fixed-stride binary telemetry & scientific catalogs (`STRD_V2`, strides `2..64`, `3.72%` auto-detection overhead on 64 MB and `-0.42%` on 1 GiB telemetry; plus `ARCH_TF_STRIDE` with per-column Order-0 Huffman for `sao` **37.07%** and telemetry **82.50%**).
  - 16-bit medical & scientific rasters (4-strip lockstep ILP `MED16_V2` — standout compression and multi-GB/s throughput among general-purpose, zero-schema codecs on `mr` **78.29%** at **5.01 GB/s D** / **79.57%** archival, `x-ray` **55.28%** at **3.75 GB/s D**, and `ood5` **65.58%**).
  - x86 executables (block-global `u8x64` SIMD `BCJ` + chained `BCJ+LZP` reaching **63.44%** on `ooffice`) and ZIP/random streams (instant S2 bypass up to **41.0 GB/s**).
- **Built-In Transport & Storage Primitives** — Trained raw-prefix dictionaries (`+10.42 pp` on 4 KiB NDJSON), self-resyncing `S5PK` packets with integrated **`XOR(K,1)` forward error correction**, and `STSK` **`O(1)` seekable random access** (`0.997 ms` 4 KiB range read inside a 212 MB archive).
- **Strict, Verified Memory Ceilings** — `<256 KiB` for RPC & RPC+FEC (`0.20 MiB`), `<4 MiB` for streaming datacenter (`3.98 MiB` even in `HIGH`), and `<=100 MiB` one-shot archival receiver RAM (strictly `<128 MiB` even on 1,000,000-frame archives).
- **Proven Against Hardware & Shannon Limits** — Run `stratos bench roofline` on your own CPU to verify physical DDR5 `memcpy` bus saturation (**48.3%** of raw DDR5 `memcpy` bus during full Silesia decompression) and empirical $H_0$/$H_1$ Shannon bounds (**-2.87 bpb** below Order-1 Markov entropy).

---

## Quickstart

### Download Prebuilt Binaries

Grab the latest CLI + C11 shared library + `stratos.h` header for **Linux (`x86_64`)**, **macOS (`arm64`)**, or **Windows (`x86_64`)** from [**GitHub Releases**](https://github.com/konardev/stratos/releases/latest).

### CLI in 15 Seconds

```sh
# Compress with seekable O(1) random-access index
stratos compress input.bin archive.str5 --profile fast --seek

# Inspect frame headers, block size, profile, and dictionary ID
stratos inspect archive.str5

# Read any byte range directly without decompressing the archive
stratos seek archive.str5 4096 1024 slice.bin

# Decompress across all CPU cores
stratos decompress archive.str5 restored.bin

# Benchmark your hardware roofline & Shannon entropy bounds
stratos bench roofline
```

### Pick Your Profile

| `--profile` | Best For | Block / RAM Budget | Characteristics |
|---|---|---|---|
| `rpc` | Micro-messages, APIs, caches (`<=256 KiB`) | `<256 KiB` RAM | Ultra-fast 1T (`12 µs` p50, `5.50 GB/s` NDJSON D), prefix dict + auto `STRD-Light` |
| `rpc-ratio` | Bandwidth-tight RPC / WebSockets | `<256 KiB` RAM | Beats `Zstd -1` ratio in 1T with 4-stream Huffman + FSE |
| `fast` | Default datacenter, logs, telemetry, imaging | 1 MiB / `<3 MiB` | Beats `Zstd -3` ratio, `3.17 ms` 16 MiB latency, up to `30.4 GB/s` decode |
| `balanced` | High-throughput storage & ETL | 1 MiB / `<4 MiB` | Beats `Zstd -12` at `2.78×` the speed (`18.4 GB/s` Silesia decode) |
| `high` | Maximum LZ ratio with fast decode | 2 MiB / `<4 MiB` | 4-way `hash6` exact-price DP parser; beats `Zstd -19` in ratio & speed (`30.7 GB/s` NDJSON D) |
| `arch-fast` | Fast-decode WAN / cold storage | 4 MiB / `<=100 MiB` | Pure-Blood SA-IS BWT + 32-tile parallel rANS (`1.98–4.82 GB/s` decode) |
| `arch-max` | Maximum archival ratio | 4 MiB / `<=100 MiB` | Pure-Blood SA-IS BWT + 4-tile parallel L1D-hot QLFC + block-global BCJ+LZP |

### Drop-In C11 Shared Library

STRATOS exports a zero-dependency C11 ABI (`stratos.h` generated directly by Blood):

```c
#include "stratos.h"

uint64_t bound = stratos_compress_bound(src_len, /*FAST*/ 3, /*STORAGE*/ 0, /*SEEK|CHK*/ 7);
int64_t  csz   = stratos_compress_buf(src, src_len, dst, bound, 3, 0, 7, 0);
int64_t  dsz   = stratos_decompress_buf(dst, (size_t)csz, out, src_len, 0);
```

### Build From Source

Requires the [Blood toolchain](https://github.com/anomalyco/blood) (`v0.0.25+`) and Clang 16+ / `lld`:

```sh
# Check, lint, test, and fuzz
blood check
blood lint
blood test --release --skip-tag fuzz
blood test stratos.fuzz_roundtrip_and_corrupt_rejection --fuzz 15s

# Build native CLI (set BLOOD_CPU=native for AVX-512 / Zen 5 / NEON)
BLOOD_CPU=native blood build stratos.main --release --opt 3 --lto full -o stratos

# Build C11 shared library + header
BLOOD_CPU=native blood build stratos --release --opt 3 --lto full --emit cdylib --emit-header stratos.h -o libstratos.so
```

---

## Deeper Numbers & Proofs

<details>
<summary><strong>Full Benchmark Highlights (All 4 Regimes, Roofline &amp; Shannon Bounds)</strong></summary>

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full` + PGO, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/03_blood_v1_1_full_frontier.txt`](docs/results_blood/03_blood_v1_1_full_frontier.txt), [`docs/results_blood/04_blood_v1_1_roofline.txt`](docs/results_blood/04_blood_v1_1_roofline.txt), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC & Micro-Messages (`S5RP`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc`) | 42.18% | 619.1 / **3,314.1** | `0.001 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.11%** | 661.9 / **4,286.9** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 744.0 / **4,796.5** | `0.058 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.41%** | 274.6 / **1,247.2** | `0.054 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.43%** | 936 / 460 C · **5,498 / 1,798** D | `0.012 / 0.036 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **75.94%** | 358.5 / **1,401.9** | `0.045 ms` |
| `binary_telemetry` 64 KiB (`rpc`) | **78.88%** | 606.2 / **2,870.2** | `0.022 ms` |

Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.

#### 32T Datacenter, Structured & Archival

| Corpus | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|
| `silesia.bin` (212 MB) | **68.43%** · 6.83 / 18.42 GB/s | **73.28%** · 138 / 14,135 MB/s | **75.36%** · 345 / 1,983 MB/s | **77.10%** · 268 / 460 MB/s |
| `enwik8` (100 MB) | **61.60%** · 5.95 / 21.06 GB/s | **68.13%** · 83 / 15,462 MB/s | **73.23%** · 274 / 1,745 MB/s | **75.13%** · 233 / 444 MB/s |
| `real_source_code` (41 MB) | **77.73%** · 5.77 / 18.23 GB/s | **82.95%** · 91 / 17,186 MB/s | **84.12%** · 176 / 2,123 MB/s | **85.48%** · 167 / 364 MB/s |
| `ndjson_logs` (68 MB) | **83.18%** · 10.84 / 30.37 GB/s | **87.51%** · 128 / 30,733 MB/s | **90.53%** · 192 / 2,217 MB/s | **91.10%** · 176 / 682 MB/s |
| `binary_telemetry` (64 MB) | **81.23%** · 14.17 / 25.60 GB/s | — | **82.30%** · 1,809 / 4,816 MB/s | **82.50%** · 1,682 / 2,813 MB/s |
| `mr` (10 MB 16-bit MRI) | **78.29%** · 3.27 / 5.01 GB/s | — | **78.16%** · 117 / 911 MB/s | **79.57%** · 63 / 101 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | **55.28%** · 2.60 / 3.75 GB/s | — | **54.03%** · 79 / 691 MB/s | **55.18%** · 41 / 64 MB/s |
| `sao` (7.3 MB StarCat) | **36.28%** · 3.66 / 9.81 GB/s | — | **36.22%** · 155 / 1,661 MB/s | **37.07%** · 99 / 284 MB/s |
| `ooffice` (6.2 MB DLL) | **50.11%** · 2.07 / 6.01 GB/s | — | **60.54%** · 46 / 1,069 MB/s | **63.44%** · 30 / 95 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `24.27 GB/s` stream (`48.54 GB/s` R+W bus) — full Silesia decompression saturates **48.3%** of the physical DDR5 copy bus (`17.83 GB/s` raw / `17.25 GB/s` checked).
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.832 bpb** (`-2.869 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **1.989 bpb** (`-1.897 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.712 bpb** (`-2.399 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.400 bpb** (`-3.005 bpb` below $H_1$)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)
- **Compiler Bounds-Proof Census (`blood profile <fn> --prove`):** `fse10_decode_4x4_leaf` (`55/0`), `sais_induce_u8_lms` (`29/0`), `sais_induce_u8_final_bwt` (`37/0`), `inv_bwt_8way_chunk` (`43/1`), and `fastdec_decode_tile_leaf` (`31/2`) are **100.0% loop-proved**; `qlfc_decode_leaf` (`97.4%`), `huf_decode_4x4_leaf` (`93.2%`).

</details>

---

## Architecture (10 Pure-Blood Modules)

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman, 3-stream FSE/tANS, 4-stream 10-bit FSE10 (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `RPC` T0/T1 + `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 2 MiB 4-way `hash6` AoS DP optimal parser) |
| [`src/ast.blood`](src/ast.blood) | Zero-schema portable SIMD transforms: `u8x64.usdot` 4-quarter stride detection, `STRD_V2`, 4-strip ILP `MED16_V2`, block-global `u8x64` BCJ, S2 bypass |
| [`src/bwt.blood`](src/bwt.blood) | L2-hot packed-`prev_byte` in-place O(n) SA-IS BWT (`100%` loop-proved) + parallel 3-pass tiled LF & 8-way anchored InvBWT |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile parallel rANS + SIMD MTF) & `arch-max` (4-tile parallel L1D-hot `32 KiB` QLFC + `ARCH_TF_STRIDE` Huffman + chained `BCJ+LZP`) |
| [`src/container.blood`](src/container.blood) | `STR5`, `S5RP`, `S5PK` + `XOR(K,1)` FEC, `STSK` O(1) seek index, reusable `Engine` + pooled QLFC workers, bounded `CStream`/`DStream`, `Dict`, `@export` C11 ABI |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Release unit tests, `@budget(max_heap_allocs: 0)` checks, adversarial FEC/STSK/memory regressions & VM shrinking fuzz suite |
