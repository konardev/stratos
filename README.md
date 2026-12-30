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

**STRATOS replaces all three with one unified, memory-safe compressor.** It covers everything from 10-microsecond RPC packets with zero-header adaptive coding & FASTCOVER dictionaries (**81.0% / 5.27×** on 4 KiB JSON) and built-in Reed–Solomon burst recovery (`RS(K, M)`) under 256 KiB of RAM to **24.6–47.0 GB/s** multi-core decompression (`high` through `turbo`) and dense long-term archives — automatically adapting to text, logs, source code, structured binary telemetry, 16-bit medical scans (**80.5% MRI / 58.0% X-Ray** via parallel `MED16_V3`), executables, and already-compressed files without requiring any manual schema or tuning.

---

## Benchmarks at a Glance

> **How to read the charts:** **Red** is **STRATOS** (this project). **Blue, teal, purple, and amber** are native C competitors (`Zstd`, `LZ4`, `libbsc`, `C-Blosc2`). All results are the median of 5 runs on an AMD Ryzen 9 9950X3D (32 threads), with every output verified byte-for-byte identical to the original input.

### 1. The Speed vs. Size Pareto Frontier (Silesia 212 MB Standard Corpus)

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.25 GB/s C**, **28.75 GB/s D**, **`4.81 GB/s` 1T D**), **`fast` sweeps native C `Zstd -3` across ALL FIVE AXES** (**68.53% vs. 68.22%**, **7.63 GB/s C**, **1T D `2,343` vs. `2,157`**, **16T D `22.02` vs. `19.71 GB/s`**, and **32T D `28.26 GB/s` CHECKED / `28.37 GB/s` raw — 73.9% of physical DDR5 `memcpy`** vs. `Zstd -3`'s `28.23 GB/s` raw, plus **29.58 / 31.63 / 41.82–44.59 GB/s** on Wiki/Source/NDJSON, **`0.90 ms`** sub-millisecond 16 MiB decode, and **`0.278 ms`** 4 KiB seek!), **`balanced` leaps +28.7% to 26.80 GB/s D** (**71.42% @ 2.47 GB/s C**), **`high` leaps +47.0% to 24.56 GB/s D** while sweeping `Zstd -19` on **all 4 ratios AND 3 of 4 compress speeds** (`silesia` **74.36% [+1.35 pp!] @ 142 C / 24.56 GB/s D**, `enwik8` **69.79%**, `source` **83.89%**, `ndjson` **88.28% @ 33.18 GB/s D**), `arch-fast` hits **76.04%** at **4.86×** `libbsc BWT` decode (**2.06 GB/s**), and `arch-max` hits **77.71%** (**+0.62 pp** over `libbsc BWT`, **+0.60 pp** over `libbsc ST6`) at **530 MB/s** decode (**1.25×** faster than `libbsc BWT`).

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types — 100% Sweep Over `libbsc` (`arch-max`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on ALL 18 of 18 real-world compressible workloads** (`1.02×` to `13.3×` faster to decompress, while staying strictly under `128 MiB` of decoder RAM) — including **16-bit medical/scientific imaging (`MED16_V3`)** reaching **80.49% MRI (`1.560 bpb` @ 706–761 MB/s, 9.8–10.6× `libbsc` D)**, **58.02% X-Ray (`3.359 bpb` @ 363 MB/s, 10.1× `libbsc` D)**, and **68.21% scientific raster (`878 MB/s`, 10.0× `libbsc` D)** with zero schema (beating dedicated JPEG-LS and rivaling lossless JPEG-XL modular!), plus legacy DEC Alpha executables (`mozilla` **68.61%** vs. `68.50%` at **2.22×** faster decode) and **17.5–22.4 GB/s** pre-compressed ZIP bypass. *(Comparison scope: single-pass BWT/general archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max 100% sweep over libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** blazing multi-GB/s decompression (**18.1–33.2 GB/s**, **24.6 GB/s** on Silesia — `+47%` faster in `v1.9.0`!), `STRATOS high` (8 MiB L3-friendly `BT4` + half-block split 4-way `hash6` + 16 KiB L1D-hot split DP + zero-ejection `12/12/32` FSE decode) **beats `Zstd -19` in ratio across all four standard benchmarks (`+0.01` to `+1.35 pp`) AND compresses faster on 3 of 4** (`silesia` **+12% C**, `source` **+6% C**, `ndjson` **+38% C** @ **33.18 GB/s D**) while keeping streaming memory strictly under 4 MiB (**3.94 MiB** peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.68% at 36.10 GB/s compress / 42.64 GB/s decompress** (vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.07% at 27.81 C / 36.60–39.21 GB/s D** (**`1T D = 7.35 GB/s`!**, **+22.1 pp** smaller than `Zstd -19` — even `fast` beats `C-Blosc2` decode!), and `1 GiB` telemetry hits **25.01 C / 29.28 GB/s D** (`turbo`) and **24.98 C / 27.87 GB/s D** (`fast`)! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **43.3 GB/s** (`39.9 GB/s` D) instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC + Adaptive Small-Block + FASTCOVER Dict + FEC** (4K–64K, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | **52.1% / 65.4%** (`4.11 / 1.66 GB/s` D) · 4K `rpc-ratio` **58.39%** Silesia / **69.95%** JSON · 64K JSON **6.51 GB/s** (`10 µs`) / **82.53% @ 2.67 GB/s** · 4K JSON Dict: **T0 72.74%** / **T1 81.04% (`5.27×`!)** · `RS(8,2)` **2 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Zero-header adaptive coding (`smode=3`) + cached dict prior hit **5.27×** on 4K JSON & **+1.64–1.88 pp** on 4K RPC; **6.51 GB/s** 1T JSON decode & 2-drop burst recovery inside `<256 KiB` RAM |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.25 / 28.75 GB/s`, **`4.81 GB/s` 1T D**) · **46.5–47.0 GB/s** Code/JSON D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`32.5–47.0 GB/s` on Wiki, code & JSON) |
| **Everyday fast files** (Silesia / Wiki / Code / JSON) | `fast` | **68.53%** · **7.63 C / 28.26 GB/s CHECKED** (`28.37` raw, 73.9% DDR5!) · `1T 2.34`, `16T 22.02` · **29.6 / 31.6 / 41.8–44.6 GB/s** Wiki/Code/JSON | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`, `32T 28.23` raw) | **5-axis sweep over native C `Zstd -3`** (beats raw `Zstd -3` even checked!) + **`0.90 ms`** sub-ms 16 MiB decode & **`0.278 ms`** 4 KiB seek! |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.42%** (`2.47 / 26.80 GB/s`) · **25.3 / 24.9 / 34.9 GB/s** Wiki/Code/JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.9×** compress speed & **26.8 GB/s** Silesia D (`+28.7%` in `v1.9.0`!) |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.36%** (`142 C / 24.56 D`) · **69.79%** (`18.3 D`) · **83.89%** (`90 C`) · **88.28%** (`123 C / 33.2 D`) | `Zstd -19`: 73.01% (`126 C / 26.0 D`) · 69.07% · 83.70% (`85 C`) · 88.27% (`89 C / 33.3 D`) | Beats `Zstd -19` in **ratio on all 4 (+0.01 to +1.35 pp)** AND **compress speed on 3 of 4** at **24.6 GB/s** Silesia D (`+47%`!) (`3.94 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.68%** (`36.10 / 42.64 GB/s`) · **81.07%** (`27.81 / 36.60–39.21`, **`1T 7.35 D`**) · 1 GiB **25.0 / 29.3 GB/s** | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.02 pp`, `+15% C`, `+20% D`; even `fast` beats Blosc2 D!) |
| **16-bit medical & scientific images** (MRI / X-Ray / SciImg) | `arch-max` / `fast` | MRI **80.49%** (`612 C / 706 D`) · X-Ray **58.02%** (`336 C / 363 D`) · SciImg **68.21%** (`777 C / 878 D`) · `fast` **18.7–24.7 GB/s** D | `libbsc BWT`: 77.42% (`72 D`) · 55.18% (`36 D`) · 50.85% (`88 D`) | Parallel zero-schema `MED16_V3` beats `libbsc` by **+2.8–17.4 pp at 9.8–10.1× D** (beats JPEG-LS!); decoupled 8-strip AVX2 `fast` hits **18.7–24.7 GB/s D**! |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` / `arch-fast` | **0.00%** · **43.34 GB/s C / 39.89 GB/s D** · ZIPs **22.41 C / 24.23 GB/s D** | `LZ4`: `12.04 / 17.67 GB/s` | **3.6×** faster C than `LZ4`; **22.4 GB/s** archival ZIP bypass; zero expansion (`8.000 bpb`) |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **76.04%** · `380 MB/s` C · **2.06 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **4.86×** faster decompression than `libbsc BWT` (`6.9×` faster than `ST6`) |
| **Smallest archives** (all 18 real-world types) | `arch-max` | **77.71%** (`263 C / 530 D`) · `enwik8` **76.03%** · `mozilla` **68.61%** (`275 D`) | `libbsc BWT`: 77.09% (`424 D`) · `75.51%` · `68.50%` | **100% (18/18) sweep over `libbsc`** in BOTH file size and decode speed! |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images (`MED16_V3` — **80.50% MRI / 58.02% X-Ray**, beating dedicated JPEG-LS and matching lossless JPEG-XL modular with zero schema!), x86/x86-64/ARM64/Alpha executables (`+3.5` to `+6.0 pp` over `libbsc`), cross-modality archive boundaries, and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes FASTCOVER-class trained dictionaries with pre-digested tables + cached adaptive priors (**+17.53 pp** on `rpc` / **81.04% / 5.27×** on 4 KiB JSON with `rpc-ratio`!), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `2 µs` parity / `23 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.278 ms** to read any 4 KiB slice out of a 212 MB archive).
- **Predictable, capped memory usage** — `<256 KiB` for RPC (`0.20 MiB` even with FEC), `<4 MiB` for streaming datacenter modes (`3.94 MiB` even in `high`), and strictly `<128 MiB` for archival decompression (`<=104 MiB` measured, even on million-frame archives).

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
| `rpc` | Tiny API messages, caches (`<=256 KiB`) | `<256 KiB` | Sub-millisecond single-thread speed (`10 µs` on 64 KiB JSON); beats `LZ4` ratio |
| `rpc-ratio` | Bandwidth-constrained APIs / WebSockets | `<256 KiB` | Zero-header adaptive 4K coding (**58.4% / 70.0%**, **5.27×** dict JSON) & beats `Zstd -1` ratio at `1.7–2.7 GB/s` 64K decode |
| `turbo` | Read-bound caches, ultra-fast LAN & telemetry | `<3 MiB` | **3-way sweep over `LZ4` & `C-Blosc2`** (**14.2 / 28.8 GB/s** Silesia; **47.0 GB/s** JSON; **36.1 / 42.6 GB/s** telemetry) |
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | **5-axis sweep over `Zstd -3`** (**28.3 GB/s** checked / `73.9%` DDR5 bus Silesia; **29.6–44.6 GB/s** Wiki/Code/JSON; **0.90 ms** 16 MiB D) |
| `balanced` | High-throughput storage & ETL pipelines | `<4 MiB` | Beats `Zstd -12` ratio at `2.9×` compress speed (**26.8 GB/s** Silesia D; **34.9 GB/s** JSON D) |
| `high` | Smaller than `Zstd -19`, still fast to read | `<4 MiB` stream | Beats `Zstd -19` on all 4 ratios AND 3 of 4 compress speeds (**24.6 GB/s** Silesia D; **33.2 GB/s** JSON D) |
| `arch-fast` | Cold storage & WAN transfers you read often | `<128 MiB` | High archival compression (**76.04%** Silesia) with **2.1–5.8 GB/s** decompression |
| `arch-max` | Smallest possible long-term archives | `<128 MiB` | **100% (18/18) sweep over `libbsc`** in both size and decode speed! |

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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/19_blood_v1_9_all.txt`](docs/results_blood/19_blood_v1_9_all.txt), [`docs/results_blood/20_blood_v1_9_roofline.txt`](docs/results_blood/20_blood_v1_9_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages, FASTCOVER Dictionaries & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc` / `rpc-ratio`) | 42.25% / **58.39%** | 564 / 115 C · **3,282 / 95** D | `0.001 / 0.040 ms` |
| `silesia.bin` 16 KiB (`rpc` / `rpc-ratio`) | 47.19% / **61.56%** | 535 / 211 C · **3,694 / 1,264** D | `0.004 / 0.013 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.10%** | 614.7 / **4,105.6** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 728.4 / **4,621.7** | `0.058 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **65.40%** | 214.7 / **1,655.7** | `0.042 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **66.77%** | 220.3 / **1,770.9** | `0.165 ms` |
| `ndjson_logs` 4 KiB (`rpc` / `rpc-ratio`) | 55.34% / **69.95%** | 832 / 165 C · **5,358 / 152** D | `0.001 / 0.027 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 82.53%** | 893 / 388 C · **6,508 / 2,675** D | `0.010 / 0.024 ms` |
| `real_source_code` 64 KiB (`rpc` / `rpc-ratio`) | 65.60% / **77.28%** | 755 / 292 C · **4,282 / 1,921** D | `0.015 / 0.032 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **79.11%** | 753.9 / **4,202.1** | `0.016 ms` |

- **FASTCOVER 30 KiB trained dictionary (`Dict.train`) on 4 KiB NDJSON:** `rpc` T0 **55.21% → 72.74% (+17.53 pp)** @ **373.4 C / 2,223.4 D MB/s**; `rpc-ratio` T1 (cached dict prior `smode=3`) **69.85% → 81.04% (`5.27×`!)** @ **130.5 C / 202.9 D MB/s**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.002 ms** parity encode (`M=2`), **0.023 ms** 2-packet burst recovery + decode, **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.25 / 28.75 GB/s** (`1T 4.81 D`) | **68.53%** · **7.63 / 28.26 GB/s** chk (`28.37` raw roofline; `1T 2.34`, `16T 22.02`, `16M 0.90 ms`) | **74.36%** · **142 / 24.56 GB/s** | **76.04%** · 380 / **2,060 MB/s** | **77.71%** · 263 / **530 MB/s** |
| `enwik8` (100 MB) | **45.35%** · **10.77 / 32.48 GB/s** | **61.88%** · **5.64 / 29.58 GB/s** | **69.79%** · **97 / 18.34 GB/s** | **73.32%** · 265 / 2,047 MB/s | **76.03%** · 109 / 439 MB/s |
| `real_source_code` (41 MB) | **66.76%** · **15.58 / 46.55 GB/s** | **78.06%** · **7.53 / 31.63 GB/s** | **83.89%** · **90 / 18.11 GB/s** | **84.18%** · 168 / **2,187 MB/s** | **85.73%** · 92 / 694 MB/s |
| `ndjson_logs` (68 MB) | **73.52%** · **20.99 / 47.02 GB/s** | **83.58%** · **11.55 / 41.82–44.59 GB/s** | **88.28%** · **123 / 33.18 GB/s** | **90.64%** · 197 / **2,659 MB/s** | **91.33%** · 108 / 632 MB/s |
| `binary_telemetry` (64 MB) | **79.68%** · **36.10 / 42.64 GB/s** *(Oracle32: **37.76 / 40.44 GB/s**)* | **81.07%** · **27.81 / 36.60–39.21 GB/s** (**`1T 7.35 D`**) | — | **82.35%** · 1,923 / **5,592 MB/s** | **82.52%** · 1,022 / 2,318 MB/s |
| `telemetry_1gib` (1 GiB) | **80.90%** · **25.01 / 29.28 GB/s** | **81.95%** · **24.98 / 27.87 GB/s** (`-3.40%` oh) | — | — | — |
| `mozilla` (51.2 MB Alpha EXE) | — | **60.26%** · 6.14 / **28.25 GB/s** | — | **65.92%** · 175 / 1,854 MB/s | **68.61%** · 101 / **275 MB/s** |
| `dickens` (10.2 MB Text) | — | **61.21%** · 3.34 / 12.09 GB/s | — | **74.77%** · 74 / 1,421 MB/s | **77.08%** · 37 / 186 MB/s |
| `webster` (41.5 MB Dict) | — | **68.63%** · 5.19 / **24.57 GB/s** | — | **81.01%** · 152 / 2,095 MB/s | **82.91%** · 77 / 572 MB/s |
| `osdb` (10.1 MB MySQL) | — | **64.15%** · 4.71 / 18.32 GB/s | — | **74.05%** · 70 / 1,464 MB/s | **76.99%** · 34 / 207 MB/s |
| `nci` (33.6 MB ChemDB) | — | **89.84%** · 12.32 / **41.08 GB/s** | — | **95.30%** · 204 / 2,228 MB/s | **95.98%** · 113 / 816 MB/s |
| `xml` (5.3 MB XML) | — | **85.74%** · 3.08 / 15.32 GB/s | — | **92.15%** · 61 / 1,729 MB/s | **93.00%** · 46 / 453 MB/s |
| `ood1` (34.5 MB WinDLL) | — | **62.28%** · 5.42 / **23.60 GB/s** | — | **69.19%** · 150 / 1,778 MB/s | **72.77%** · 82 / 405 MB/s |
| `ooffice` (6.2 MB DLL) | — | **50.83%** · 2.04 / 10.47 GB/s | — | **61.57%** · 49 / 1,008 MB/s | **64.45%** · 34 / 125 MB/s |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 6.79 / **18.73 GB/s** | — | **80.49%** · **663 / 761 MB/s** | **80.49%** · **612 / 706 MB/s** (`1.560 bpb`!) |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.06%** · 2.85 / **9.45 GB/s** | — | **57.99%** · **347 / 367 MB/s** | **58.02%** · **336 / 363 MB/s** (`3.359 bpb`!) |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.30%** · 9.58 / **24.65 GB/s** | — | **68.17%** · **846 / 871 MB/s** | **68.21%** · **777 / 878 MB/s** |
| `sao` (7.3 MB StarCat) | — | **36.03%** · 2.26 / 9.39 GB/s | — | **36.28%** · 149 / 1,868 MB/s | **37.12%** · 105 / 202 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.25 GB/s` stream (`50.49 GB/s` R+W bus) — full Silesia `fast` decompression saturates **73.9%** of the physical DDR5 copy bus (**28.37 GB/s** raw / **27.98 GB/s** checked in roofline; **28.26 GB/s** checked in `bench all`!), `1 GiB` telemetry reaches **29.28 GB/s** (`turbo`), `ndjson` reaches **44.59 GB/s** raw (`47.02 GB/s` `turbo`), and incompressible bypass hits **43.34 GB/s C / 39.89 GB/s D**.
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.783 bpb** (`-2.918 bpb` below $H_1$; `high` **2.051 bpb**)
  - `enwik8`: `5.080 / 3.886` → **1.917 bpb** (`-1.969 bpb` below $H_1$)
  - `real_source_code`: `4.775 / 3.469` → **1.142 bpb** (`-2.328 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.693 bpb** (`-2.418 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.398 bpb** (`-3.007 bpb` below $H_1$)
  - `mr (16b MRI)`: `3.684 / 3.217` → **1.560 bpb** (`-1.657 bpb` below $H_1$ — beats JPEG-LS!)
  - `x-ray (16b XR)`: `6.605 / 5.579` → **3.359 bpb** (`-2.221 bpb` below $H_1$ — beats JPEG-LS!)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)

</details>

<details>
<summary><strong>Code Architecture (10 Pure-Blood Modules)</strong></summary>

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types (`Profile.Turbo`, `fec_group_m`), `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 decode + zero-run compact headers & `u16` stream sizes), 3-stream FSE/tANS (KL-optimal quantization + remaining-budget bit-packed `FSE_MODE_PACKED`), 4-stream 10-bit FSE10 |
| [`src/lz.blood`](src/lz.blood) | `STR5-TURBO` (lock-free stack LZ), `RPC` T0/T1 (pre-digested 2-way `dict_htab`, lazy matching, dual-stream zero-header AVX2 `i16x16` escape-adaptive `smode=3` + cached dict prior), `DC5` (`fast`, `balanced`, `high` 8 MiB `BT4` + `12/12/32` zero-ejection inline 2-refill decode leaf) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK` + lock-free decode, decoupled 8-strip AVX2 `i32x8` `MED16_V2`/`MED16_FAST`, zero-stall SWAR `BijE8E9` + `ARM64 BL`/`Alpha BSR` RISC BCJ, 5-of-6 midpoint bypass |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + zero-trap parallel tiled inverse BWT |
| [`src/archival.blood`](src/archival.blood) | `MED16_V3` (`ARCH_TF_MED16_V3 = 8`, 8/16-strip parallel WP4 + 365-ctx bias + KT6 range coder), `arch-fast` (32-tile 16-region KL-optimal rANS) & `arch-max` (JS/L1 `ARCH_TF_SPLIT` + 256K LZP + x86/ARM64/Alpha BCJ + 16-tile `QLFC-v7+`) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`, lock-free `CODEC_TURBO`), FASTCOVER-class `Dict.train`, `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`) FEC, `STSK` seek index, bounded pools, C11 ABI exports |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, `STR5-TURBO`, `RS(8,2)` FEC, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | 20 release unit tests, zero-alloc budget checks, adversarial corruption/FEC/RS/split/BCJ/FSE/MED16_V3/FASTCOVER/smode3/decoupled-MED16/memory regressions & shrinking fuzz suite |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
