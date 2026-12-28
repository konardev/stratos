<p align="center">
  <img src="assets/banner.png" alt="STRATOS — Multi-Regime Lossless Compression & Transmission Architecture" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/konardev/stratos/actions/workflows/ci.yml"><img src="https://github.com/konardev/stratos/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <a href="https://github.com/konardev/stratos/releases/latest"><img src="https://img.shields.io/github/v/release/konardev/stratos?color=dc2626&label=release" alt="Latest Release" /></a>
  <img src="https://img.shields.io/badge/written%20in-Pure%20Blood-dc2626" alt="Pure Blood" />
  <img src="https://img.shields.io/badge/unsafe-0%20lines-16a34a" alt="Zero unsafe" />
  <img src="https://img.shields.io/badge/C%20dependencies-0-16a34a" alt="Zero C Dependencies" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT License" /></a>
</p>

<h3 align="center">
  One fast, memory-safe compression tool and C library that replaces LZ4, Zstd, and libbsc.
</h3>

<p align="center">
  Written in 100% pure <a href="https://github.com/anomalyco/blood">Blood</a> with zero <code>unsafe</code> code and zero C dependencies — packaged as a single ~1.1 MB executable and drop-in C library.
</p>

---

## About STRATOS

Normally, engineers have to maintain **three separate compression libraries**: a fast one for tiny network messages (`LZ4`), a general-purpose one for everyday storage and logs (`Zstd`), and a heavy archiver when every byte of disk or bandwidth counts (`libbsc`).

**STRATOS replaces all three with one unified, memory-safe compressor.** It covers everything from 12-microsecond RPC packets under 256 KiB of RAM to 34.8 GB/s multi-core decompression and dense long-term archives — automatically adapting to text, logs, source code, structured binary telemetry, 16-bit medical scans, executables, and already-compressed files without requiring any manual schema or tuning.

---

## Benchmarks at a Glance

> **How to read the charts:** **Red** is **STRATOS** (this project). **Blue, teal, purple, and amber** are native C competitors (`Zstd`, `LZ4`, `libbsc`, `C-Blosc2`). All results are the median of 5 runs on an AMD Ryzen 9 9950X3D (32 threads), with every output verified byte-for-byte identical to the original input.

### 1. The Speed vs. Size Pareto Frontier (Silesia 212 MB Standard Corpus)

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` on compression ratio and speed — while `arch-fast` decompresses **5.4× faster** than `libbsc BWT` and `arch-max` beats `libbsc` on both file size and decompression speed. *(Honest tradeoff: `Zstd` and `LZ4` still hold the raw decompression speed lead on unstructured general files at 26–28 GB/s vs. STRATOS's 19 GB/s.)*

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types (`arch-max` vs. `libbsc`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on 17 of 18 real-world compressible workloads** (`1.1×` to `12.5×` faster to decompress, while staying under 100 MiB of decoder RAM). The sole exception on size is a 1990s DEC Alpha executable (`mozilla`), where STRATOS trails by 0.21 percentage points while still decompressing 3.1× faster. *(Comparison scope: single-pass BWT archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max vs libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** multi-GB/s decompression (10–20 GB/s), `STRATOS high` beats `Zstd -19` across all four standard benchmarks while using 4 MiB blocks and under 4 MiB of streaming memory (`3.98 MiB` peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a vectorized column layout — achieving **81.2% smaller files at 22.4 GB/s compress / 29.8 GB/s decompress** (**+22.2 percentage points** smaller than `Zstd -19` at **186×** the speed, and **+2.6 points** smaller than `C-Blosc2` even when Blosc2 is manually told the exact record size). And when a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **40.7 GB/s** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC messages** (64 KiB, 1 thread) | `rpc` / `rpc-ratio` | **52.1%** (`3.6 GB/s` D) · **64.4%** (`1.4 GB/s` D) | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Smaller than both `LZ4` and `Zstd -1` inside `<256 KiB` RAM; **5.5 GB/s** (`12 µs`) on JSON |
| **Everyday fast files** (Silesia 212 MB) | `fast` | **68.55%** · `7.08 / 18.97 GB/s` | `Zstd -3`: 68.22% (`7.00 GB/s` C) | Smaller **and** faster to compress than `Zstd -3` (`3.1 ms` on 16 MiB chunks) |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.36%** (`2.30 / 18.51 GB/s`) · **34.8 GB/s** JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.7×** the compression speed; **34.8 GB/s** JSON decode |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.06%** · **70.59%** · **84.14%** · **88.34%** | `Zstd -19`: 73.01% · 69.07% · 83.70% · 88.27% | Beats `Zstd -19` on every benchmark at **10–20 GB/s** decode (`<4 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB, 32B rows) | `fast` | **81.23%** · **22.43 / 29.78 GB/s** | `Zstd -19`: 59.00% (`0.12 GB/s` C) | **+22.2 pp** smaller at **186×** the speed — with zero manual schema |
| **Already-compressed / random** (16 MB) | `fast` | **0.00%** · **40.69 / 38.26 GB/s** | `LZ4`: `12.04 / 17.67 GB/s` | **3.4×** faster passthrough than `LZ4`; never balloons uncompressible files |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **75.49%** · `342 MB/s` C · **2.30 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **5.4×** faster decompression than `libbsc BWT` (`7.7×` faster than `ST6`) |
| **Smallest archives** (Silesia / Wiki / JSON) | `arch-max` | **77.35%** · **76.03%** · **91.34%** | `libbsc BWT`: 77.09% · 75.51% · 91.22% | Beats `libbsc` in **both size and decode speed** on 17/18 compressible workloads |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images *(best-in-class among general-purpose, zero-schema codecs)*, x86/x86-64 executables (`+3.4` to `+6.0 pp` over `libbsc`), and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes trained dictionaries for tiny messages (`+10.4 pp` smaller on 4 KiB JSON), built-in packet loss recovery (`XOR(K,1)` FEC), and instant random-access seeking inside large archives (`0.82 ms` to read any 4 KiB slice out of a 212 MB archive).
- **Predictable, capped memory usage** — `<256 KiB` for RPC (`0.20 MiB` even with FEC), `<4 MiB` for streaming datacenter modes (`3.98 MiB` even in `high`), and strictly `<128 MiB` for archival decompression (`<=98.8 MiB` measured, even on million-frame archives).

---

## Quickstart

### 1. Download Prebuilt Binaries

Grab ready-to-run binaries (CLI + shared library + `stratos.h`) for **Linux (`x86_64`)**, **macOS (`arm64`)**, and **Windows (`x86_64`)** from [**GitHub Releases**](https://github.com/konardev/stratos/releases/latest).

### 2. CLI in 15 Seconds

```sh
# Compress a file with a random-access seek index
stratos compress input.bin archive.str5 --profile fast --seek

# Inspect an archive's metadata without decompressing it
stratos inspect archive.str5

# Read 1,024 bytes starting at offset 4,096 directly from the compressed file
stratos seek archive.str5 4096 1024 slice.bin

# Decompress across all CPU cores
stratos decompress archive.str5 restored.bin

# Benchmark your own CPU against hardware memory bandwidth & Shannon entropy limits
stratos bench roofline
```

### 3. Which Mode Should I Pick?

| `--profile` | Best For | Memory Budget | Plain-English Summary |
|---|---|---|---|
| `rpc` | Tiny API messages, caches (`<=256 KiB`) | `<256 KiB` | Sub-millisecond single-thread speed (`12 µs` on 64 KiB JSON); beats `LZ4` ratio |
| `rpc-ratio` | Bandwidth-constrained APIs / WebSockets | `<256 KiB` | Beats `Zstd -1` ratio in single-threaded RPC at `1.4–2.3 GB/s` decode |
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | Best all-rounder: beats `Zstd -3` in ratio & compress speed; `22–30 GB/s` telemetry |
| `balanced` | High-throughput storage & ETL pipelines | `<4 MiB` | Beats `Zstd -12` ratio at `2.7×` compress speed; `34.8 GB/s` JSON decode |
| `high` | Smaller than `Zstd -19`, still fast to read | `<4 MiB` stream | Sweeps `Zstd -19` across all 4 standard benchmarks with `10–20 GB/s` decode |
| `arch-fast` | Cold storage & WAN transfers you read often | `<128 MiB` | High archival compression (`75.5%` Silesia) with `2.3–5.6 GB/s` decompression |
| `arch-max` | Smallest possible long-term archives | `<=99 MiB` | Sweeps `libbsc` in size & decode speed across 17/18 real-world compressible file types |

### 4. Drop-In C Library

STRATOS ships with a clean, dependency-free C11 header (`stratos.h`) and shared library:

```c
#include "stratos.h"

uint64_t bound = stratos_compress_bound(src_len, /*FAST*/ 3, /*STORAGE*/ 0, /*SEEK|CHK*/ 7);
int64_t  csz   = stratos_compress_buf(src, src_len, dst, bound, 3, 0, 7, 0);
int64_t  dsz   = stratos_decompress_buf(dst, (size_t)csz, out, src_len, 0);
```

### 5. Build From Source

Requires the [Blood toolchain](https://github.com/anomalyco/blood) (`v0.0.25+`) and Clang 16+ / `lld`:

```sh
# Type-check, lint, test, and fuzz
blood check
blood lint
blood test --release --skip-tag fuzz
blood test stratos.fuzz_roundtrip_and_corrupt_rejection --fuzz 15s

# Build native CLI (BLOOD_CPU=native enables AVX-512 / Zen 5 / NEON)
BLOOD_CPU=native blood build stratos.main --release --opt 3 --lto full -o stratos

# Build C11 shared library + header
BLOOD_CPU=native blood build stratos --release --opt 3 --lto full --emit cdylib --emit-header stratos.h -o libstratos.so
```

---

## Full Benchmarks, Proofs & Architecture

<details>
<summary><strong>Complete Benchmark Tables, DDR5 Memory Roofline &amp; Shannon Entropy Bounds</strong></summary>

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full` + PGO, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/07_blood_v1_3_full_frontier.txt`](docs/results_blood/07_blood_v1_3_full_frontier.txt), [`docs/results_blood/08_blood_v1_3_roofline.txt`](docs/results_blood/08_blood_v1_3_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC & Micro-Messages (`S5RP`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc`) | 42.18% | 582.5 / **3,073.2** | `0.001 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.09%** | 568.6 / **3,593.0** | `0.017 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 706.7 / **4,648.7** | `0.059 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.40%** | 261.8 / **1,401.9** | `0.049 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **65.78%** | 261.9 / **1,488.7** | `0.195 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.44%** | 884 / 441 C · **5,512 / 2,278** D | `0.012 / 0.028 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **75.94%** | 339.4 / **1,565.8** | `0.041 ms` |
| `binary_telemetry` 64 KiB (`rpc`) | **78.88%** | 658.9 / **3,302.2** | `0.019 ms` |

Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.

#### 32T Datacenter, Structured & Archival

| Corpus | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|
| `silesia.bin` (212 MB) | **68.55%** · 7.08 / 18.97 GB/s | **74.06%** · 78 / 10,096 MB/s | **75.49%** · 342 / 2,301 MB/s | **77.35%** · 233 / 489 MB/s |
| `enwik8` (100 MB) | **61.61%** · 6.00 / 21.35 GB/s | **70.59%** · 68 / 13,884 MB/s | **73.26%** · 280 / 1,911 MB/s | **76.03%** · 110 / 466 MB/s |
| `real_source_code` (41 MB) | **77.75%** · 6.31 / 21.60 GB/s | **84.14%** · 58 / 14,122 MB/s | **84.15%** · 194 / 2,410 MB/s | **85.73%** · 103 / 693 MB/s |
| `ndjson_logs` (68 MB) | **83.23%** · 10.01 / 31.55 GB/s | **88.34%** · 60 / 19,997 MB/s | **90.56%** · 208 / 2,653 MB/s | **91.34%** · 103 / 694 MB/s |
| `binary_telemetry` (64 MB) | **81.23%** · 22.43 / 29.78 GB/s | — | **82.31%** · 1,990 / 5,586 MB/s | **82.52%** · 1,085 / 2,275 MB/s |
| `dickens` (10.2 MB Text) | **60.48%** · 3.61 / 8.45 GB/s | — | **74.71%** · 69 / 1,681 MB/s | **77.08%** · 36 / 199 MB/s |
| `webster` (41.5 MB Dict) | **68.23%** · 4.77 / 15.21 GB/s | — | **80.97%** · 146 / 1,976 MB/s | **82.91%** · 76 / 656 MB/s |
| `osdb` (10.1 MB MySQL) | **64.04%** · 4.97 / 11.74 GB/s | — | **73.95%** · 76 / 1,634 MB/s | **76.99%** · 40 / 222 MB/s |
| `nci` (33.6 MB ChemDB) | **89.41%** · 9.85 / 26.75 GB/s | — | **95.27%** · 248 / 2,389 MB/s | **95.98%** · 126 / 969 MB/s |
| `xml` (5.3 MB XML) | **85.20%** · 3.51 / 11.14 GB/s | — | **92.16%** · 75 / 1,672 MB/s | **93.00%** · 56 / 459 MB/s |
| `ood1` (34.5 MB WinDLL) | **63.13%** · 4.22 / 13.28 GB/s | — | **69.14%** · 162 / 1,683 MB/s | **72.66%** · 79 / 435 MB/s |
| `ooffice` (6.2 MB DLL) | **50.76%** · 2.08 / 6.77 GB/s | — | **61.55%** · 52 / 927 MB/s | **64.43%** · 35 / 132 MB/s |
| `mr` (10 MB 16-bit MRI) | **78.29%** · 3.33 / 5.19 GB/s | — | **78.18%** · 117 / 950 MB/s | **79.72%** · 48 / 134 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | **55.28%** · 2.76 / 3.81 GB/s | — | **54.06%** · 109 / 810 MB/s | **55.50%** · 39 / 87 MB/s |
| `ood5` (31.7 MB 16-bit SciImg) | **56.05%** · 5.96 / 8.28 GB/s | — | **65.04%** · 246 / 1,239 MB/s | **65.92%** · 107 / 276 MB/s |
| `sao` (7.3 MB StarCat) | **36.39%** · 4.21 / 10.99 GB/s | — | **36.23%** · 169 / 1,622 MB/s | **37.11%** · 100 / 256 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `24.58 GB/s` stream (`49.17 GB/s` R+W bus) — full Silesia decompression saturates **49.4%** of the physical DDR5 copy bus (`18.49 GB/s` raw / `17.25 GB/s` checked), `ndjson` reaches **33.63 GB/s** raw (`34.80 GB/s` `balanced` checked), and incompressible bypass hits **44.00 GB/s** raw (**74.6%** of the 16 MiB L3 bus).
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.812 bpb** (`-2.889 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **1.918 bpb** (`-1.968 bpb` below $H_1$)
  - `real_source_code`: `4.775 / 3.469` → **1.142 bpb** (`-2.327 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.693 bpb** (`-2.418 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.398 bpb** (`-3.007 bpb` below $H_1$)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)

</details>

<details>
<summary><strong>Code Architecture (10 Pure-Blood Modules)</strong></summary>

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (packed `u32` LUT + 4B loads), 3-stream FSE/tANS, 4-stream 10-bit FSE10 (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `RPC` T0/T1 + `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 4 MiB Binary Search Tree optimal parser; call-free 0-trap sequence decoders) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, 48-ZMM `STRD_V2`, 4-strip `MED16_V2` imaging, bijective 25-bit `BijE8E9` x86 filter, incompressible bypass |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + parallel tiled inverse BWT |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile parallel rANS) & `arch-max` (16-tile `QLFC-v7+` with 2-input logit mixing & 32-bin SSE + adaptive `BijE8E9`+LZP) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`), `XOR(K,1)` packet recovery, `STSK` seek index, bounded streaming & archival pools, C11 ABI exports |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Release unit tests, zero-alloc budget checks, adversarial corruption/FEC/memory regressions & shrinking fuzz suite |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
