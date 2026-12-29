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

**STRATOS replaces all three with one unified, memory-safe compressor.** It covers everything from 12-microsecond RPC packets with built-in Reed–Solomon burst recovery (`RS(K, M)`) under 256 KiB of RAM to **28.5–47.0 GB/s** multi-core decompression and dense long-term archives — automatically adapting to text, logs, source code, structured binary telemetry, 16-bit medical scans, executables, and already-compressed files without requiring any manual schema or tuning.

---

## Benchmarks at a Glance

> **How to read the charts:** **Red** is **STRATOS** (this project). **Blue, teal, purple, and amber** are native C competitors (`Zstd`, `LZ4`, `libbsc`, `C-Blosc2`). All results are the median of 5 runs on an AMD Ryzen 9 9950X3D (32 threads), with every output verified byte-for-byte identical to the original input.

### 1. The Speed vs. Size Pareto Frontier (Silesia 212 MB Standard Corpus)

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.44 GB/s C**, **28.51 GB/s D**, beating `Zstd -3`'s `28.23 GB/s` D too), `fast` beats native C `Zstd -3` on **ratio (68.59% vs. 68.22%)**, **compress speed (7.13 GB/s)**, **1T decode (2,227 vs. 2,157 MB/s)**, and **16T decode (19.77 vs. 19.71 GB/s)** while reaching **25.30 GB/s** on 32T (and beating `Zstd -3` 32T D on Enwik8, source code, and telemetry), `arch-fast` decompresses **5.1× faster** than `libbsc BWT`, and `arch-max` beats `libbsc` on both file size and decompression speed. *(Honest tradeoff: `Zstd -3` retains a ~10% raw 32T decompression edge specifically on mixed 212 MB Silesia at `28.23` vs. `fast`'s `25.30 GB/s`, while `STRATOS fast` leads `Zstd -3` at 1T, 16T, Enwik8, source code, and telemetry.)*

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types (`arch-max` vs. `libbsc`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on 17 of 18 real-world compressible workloads** (`1.1×` to `14.3×` faster to decompress, while staying under 100 MiB of decoder RAM). The sole exception on size is a 1990s DEC Alpha executable (`mozilla`), where STRATOS trails by 0.21 percentage points while still decompressing 3.3× faster. *(Comparison scope: single-pass BWT archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max vs libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** multi-GB/s decompression (10.7–20.2 GB/s), `STRATOS high` beats `Zstd -19` across all four standard benchmarks while using 4 MiB blocks and under 4 MiB of streaming memory (`3.98 MiB` peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.67% at 35.43 GB/s compress / 41.08 GB/s decompress** (`Oracle32`: **36.43 C / 42.03 GB/s D**, vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.05% at 23.11 C / 31.20 GB/s D** (`1T D = 6.77 GB/s`, **+22.1 pp** smaller than `Zstd -19`), and `1 GiB` telemetry hits **29.24 GB/s** decode! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **42.5–44.0 GB/s** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC + burst FEC** (64 KiB, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | **52.1%** (`3.65 GB/s` D) · **64.4%** (`1.49 GB/s` D) · `RS(8,2)` **3 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Smaller than both `LZ4` & `Zstd -1` + 2-packet burst recovery inside `<256 KiB` RAM; **5.48 GB/s** (`12 µs`) on JSON |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.44 / 28.51 GB/s`) · **47.0 GB/s** Code D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`33.3–47.0 GB/s` on Wiki, code & JSON) |
| **Everyday fast files** (Silesia 212 MB) | `fast` | **68.59%** · `7.13 / 25.30 GB/s` (`1T 2.23`, `16T 19.77`) | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`) | Smaller **and** faster to compress + beats `Zstd -3` on **1T D, 16T D, Wiki D & Code D** (`3.40 / 1.06 ms` on 16 MiB) |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.36%** (`2.42 / 20.01 GB/s`) · **32.6 GB/s** JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.9×** the compression speed; **32.6 GB/s** JSON decode |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.06%** · **70.59%** · **84.14%** · **88.34%** | `Zstd -19`: 73.01% · 69.07% · 83.70% · 88.27% | Beats `Zstd -19` on every benchmark at **10.7–20.2 GB/s** decode (`<4 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.67%** (`35.43 / 41.08 GB/s`) · **81.05%** (`1T 6.77 D`) · 1 GiB **29.2 GB/s** D | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.01 pp`, `+13% C`, `+16% D`) |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` | **0.00%** · **42.47 / 44.05 GB/s** · ZIPs **18.4 / 24.1 GB/s** | `LZ4`: `12.04 / 17.67 GB/s` | **3.5×** faster C & **2.5×** faster D than `LZ4`; saturates **80%** of L3 copy bus |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **75.56%** · `345 MB/s` C · **2.15 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **5.1×** faster decompression than `libbsc BWT` (`7.2×` faster than `ST6`) |
| **Smallest archives** (Silesia / Wiki / JSON) | `arch-max` | **77.35%** · **76.03%** · **91.34%** | `libbsc BWT`: 77.09% · 75.51% · 91.22% | Beats `libbsc` in **both size and decode speed** on 17/18 compressible workloads |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images *(best-in-class among general-purpose, zero-schema codecs)*, x86/x86-64 executables (`+3.4` to `+6.0 pp` over `libbsc`), and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes trained dictionaries for tiny messages (`+10.4 pp` smaller on 4 KiB JSON), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `3 µs` parity / `24 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.69 ms** to read any 4 KiB slice out of a 212 MB archive).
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
| `rpc-ratio` | Bandwidth-constrained APIs / WebSockets | `<256 KiB` | Beats `Zstd -1` ratio in single-threaded RPC at `1.5–2.5 GB/s` decode |
| `turbo` | Read-bound caches, ultra-fast LAN & telemetry | `<3 MiB` | **3-way sweep over `LZ4` & `C-Blosc2`** (**14.4 / 28.5 GB/s** Silesia; **47.0 GB/s** code; **35.4 / 41.1 GB/s** telemetry) |
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | Best all-rounder: beats `Zstd -3` in ratio, C, 1T D & 16T D (**25.3 GB/s** 32T Silesia); **12–16 GB/s** 16-bit medical decode |
| `balanced` | High-throughput storage & ETL pipelines | `<4 MiB` | Beats `Zstd -12` ratio at `2.9×` compress speed (`20.0 GB/s` Silesia D; `32.6 GB/s` JSON D) |
| `high` | Smaller than `Zstd -19`, still fast to read | `<4 MiB` stream | Sweeps `Zstd -19` across all 4 standard benchmarks with `10.7–20.2 GB/s` decode |
| `arch-fast` | Cold storage & WAN transfers you read often | `<128 MiB` | High archival compression (`75.6%` Silesia) with `2.2–5.6 GB/s` decompression |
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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/11_blood_v1_5_all.txt`](docs/results_blood/11_blood_v1_5_all.txt), [`docs/results_blood/12_blood_v1_5_roofline.txt`](docs/results_blood/12_blood_v1_5_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc`) | 42.18% | 603.2 / **2,920.8** | `0.001 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.09%** | 621.8 / **3,647.1** | `0.017 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 703.1 / **4,017.0** | `0.066 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.40%** | 262.1 / **1,489.3** | `0.046 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **65.78%** | 269.1 / **1,609.8** | `0.179 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.44%** | 897 / 455 C · **5,482 / 2,439** D | `0.012 / 0.027 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **75.94%** | 355.4 / **1,765.8** | `0.035 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **78.88%** | 752.7 / **3,995.9** | `0.016 ms` |

- Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.003 ms** parity encode (`M=2`), **0.024 ms** 2-packet burst recovery + decode, **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.44 / 28.51 GB/s** | **68.59%** · **7.13 / 25.30 GB/s** (`1T 2.23`, `16T 19.77`) | **74.06%** · 78 / 11.18 GB/s | **75.56%** · 345 / 2,153 MB/s | **77.35%** · 233 / 481 MB/s |
| `enwik8` (100 MB) | **45.35%** · **10.61 / 33.27 GB/s** | **62.22%** · **5.40 / 26.09 GB/s** | **70.59%** · 70 / 13.24 GB/s | **73.31%** · 275 / 1,865 MB/s | **76.03%** · 110 / 461 MB/s |
| `real_source_code` (41 MB) | **66.76%** · **14.92 / 47.02 GB/s** | **78.26%** · **5.89 / 24.09 GB/s** | **84.14%** · 44 / 10.69 GB/s | **84.18%** · 186 / 2,179 MB/s | **85.73%** · 99 / 672 MB/s |
| `ndjson_logs` (68 MB) | **73.52%** · **20.77 / 46.74 GB/s** | **83.58%** · 9.34 / 33.80 GB/s | **88.34%** · 60 / **20.24 GB/s** | **90.63%** · 202 / 2,691 MB/s | **91.34%** · 112 / 666 MB/s |
| `binary_telemetry` (64 MB) | **79.67%** · **35.43 / 41.08 GB/s** *(Oracle32: **36.43 / 42.03 GB/s**)* | **81.05%** · **23.11 / 31.20 GB/s** (`1T 6.77 D`) | — | **82.35%** · 1,892 / **5,647 MB/s** | **82.52%** · 1,053 / 2,654 MB/s |
| `telemetry_1gib` (1 GiB) | **80.89%** · **21.16 / 29.24 GB/s** | **81.93%** · **19.98 / 26.58 GB/s** (`3.84%` oh) | — | — | — |
| `dickens` (10.2 MB Text) | — | **61.09%** · 3.05 / 9.45 GB/s | — | **74.77%** · 68 / 1,580 MB/s | **77.08%** · 37 / 176 MB/s |
| `webster` (41.5 MB Dict) | — | **68.96%** · 4.15 / 17.84 GB/s | — | **81.01%** · 155 / 2,097 MB/s | **82.91%** · 81 / 639 MB/s |
| `osdb` (10.1 MB MySQL) | — | **64.09%** · 4.14 / 13.65 GB/s | — | **74.05%** · 75 / 1,524 MB/s | **76.99%** · 41 / 212 MB/s |
| `nci` (33.6 MB ChemDB) | — | **89.81%** · 8.62 / 28.67 GB/s | — | **95.30%** · 222 / 2,354 MB/s | **95.98%** · 108 / 827 MB/s |
| `xml` (5.3 MB XML) | — | **85.65%** · 3.18 / 8.56 GB/s | — | **92.15%** · 67 / 1,438 MB/s | **93.00%** · 55 / 444 MB/s |
| `ood1` (34.5 MB WinDLL) | — | **63.15%** · 4.31 / 18.58 GB/s | — | **69.21%** · 177 / 1,692 MB/s | **72.66%** · 82 / 435 MB/s |
| `ooffice` (6.2 MB DLL) | — | **50.74%** · 2.07 / 7.41 GB/s | — | **61.56%** · 54 / 971 MB/s | **64.43%** · 32 / 128 MB/s |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 6.47 / **12.05 GB/s** | — | **78.36%** · 150 / 1,120 MB/s | **79.72%** · 51 / 127 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.05%** · 2.63 / **13.34 GB/s** | — | **54.10%** · 109 / 800 MB/s | **55.50%** · 38 / 84 MB/s |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.26%** · 9.15 / **15.95 GB/s** | — | **65.06%** · 253 / 1,284 MB/s | **65.92%** · 108 / 285 MB/s |
| `sao` (7.3 MB StarCat) | — | **36.39%** · 3.64 / 13.27 GB/s | — | **36.27%** · 166 / 1,921 MB/s | **37.11%** · 98 / 247 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `24.88 GB/s` stream (`49.75 GB/s` R+W bus) — full Silesia `fast` decompression saturates **65.4%** of the physical DDR5 copy bus (`24.75 GB/s` raw / `23.30 GB/s` checked), `1 GiB` telemetry reaches **29.24 GB/s** (`turbo`), `ndjson` reaches **36.06 GB/s** raw (`46.74 GB/s` `turbo`), and incompressible bypass hits **43.46 GB/s** raw (**80.2%** of the 16 MiB L3 bus).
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
| [`src/core.blood`](src/core.blood) | Public types (`Profile.Turbo`, `fec_group_m`), `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (8-byte `u64` decode fast loop, packed `u32` encode LUT), 3-stream FSE/tANS, 4-stream 10-bit FSE10 with KL-optimal quantization (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `STR5-TURBO` (`16K × u16` zero-epoch SIMD LZ), `RPC` T0/T1, `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 4 MiB Binary Search Tree optimal parser; call-free 0-trap decoders) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, zero-const-write 48-ZMM `STRD_V2` + 1/2/4-bit SIMD `STRD_ENC_PACK` + zero-fill sparse decode, `MED16_V2`, `BijE8E9`, incompressible bypass |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + parallel tiled inverse BWT |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile 16-region KL-optimal rANS) & `arch-max` (16-tile `QLFC-v7+` with 2-input logit mixing & 32-bin SSE + adaptive `BijE8E9`+LZP) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`, lock-free `CODEC_TURBO`), `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`) FEC, `STSK` seek index, bounded pools, C11 ABI exports |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, `STR5-TURBO`, `RS(8,2)` FEC, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | 17 release unit tests, zero-alloc budget checks, adversarial corruption/FEC/RS/memory regressions & shrinking fuzz suite |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
