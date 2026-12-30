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

**STRATOS replaces all three with one unified, memory-safe compressor.** It covers everything from 10-microsecond RPC packets with FASTCOVER dictionaries (**80.2% / 5.05×** on 4 KiB JSON) and built-in Reed–Solomon burst recovery (`RS(K, M)`) under 256 KiB of RAM to **28.7–48.7 GB/s** multi-core decompression and dense long-term archives — automatically adapting to text, logs, source code, structured binary telemetry, 16-bit medical scans (**80.5% MRI / 58.0% X-Ray** via parallel `MED16_V3`), executables, and already-compressed files without requiring any manual schema or tuning.

---

## Benchmarks at a Glance

> **How to read the charts:** **Red** is **STRATOS** (this project). **Blue, teal, purple, and amber** are native C competitors (`Zstd`, `LZ4`, `libbsc`, `C-Blosc2`). All results are the median of 5 runs on an AMD Ryzen 9 9950X3D (32 threads), with every output verified byte-for-byte identical to the original input.

### 1. The Speed vs. Size Pareto Frontier (Silesia 212 MB Standard Corpus)

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.08 GB/s C**, **28.77 GB/s D**, **`4.82 GB/s` 1T D**), **`fast` now sweeps native C `Zstd -3` across ALL FIVE AXES** (**68.53% vs. 68.22%**, **7.17 GB/s C**, **1T D `2,298` vs. `2,157`**, **16T D `21.93` vs. `19.71 GB/s`**, and **32T D `28.52 GB/s` raw / `28.23 GB/s` checked — 74.0% of physical DDR5 `memcpy`** vs. `Zstd -3`'s `28.23 GB/s` raw; `26.69 GB/s` checked in full multi-suite run, plus **29.41 / 30.48 / 41.34 GB/s** on Wiki/Source/NDJSON and **`0.278 ms`** 4 KiB seek!), `high` beats `Zstd -19` on **all 4 ratios AND 3 of 4 compress speeds** (`silesia` **74.29% @ 146 C / 16.70 GB/s D**), `arch-fast` hits **76.04%** at **4.95×** `libbsc BWT` decode (**2.10 GB/s**), and `arch-max` hits **77.71%** (**+0.62 pp** over `libbsc BWT`, **+0.60 pp** over `libbsc ST6`) at **516 MB/s** decode (**1.22×** faster than `libbsc BWT`).

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types — 100% Sweep Over `libbsc` (`arch-max`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on ALL 18 of 18 real-world compressible workloads** (`1.05×` to `13.1×` faster to decompress, while staying strictly under `128 MiB` of decoder RAM) — including **16-bit medical/scientific imaging (`MED16_V3`)** reaching **80.49% MRI (`1.560 bpb` @ 745 MB/s, 10.34× `libbsc` D)**, **58.02% X-Ray (`3.359 bpb` @ 370 MB/s, 10.29× `libbsc` D)**, and **68.21% scientific raster (`877 MB/s`, 9.96× `libbsc` D)** with zero schema (beating dedicated JPEG-LS and rivaling lossless JPEG-XL modular!), plus legacy DEC Alpha executables (`mozilla` **68.61%** vs. `68.50%` at **2.43×** faster decode) and **18.8–21.6 GB/s** pre-compressed ZIP bypass. *(Comparison scope: single-pass BWT/general archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max 100% sweep over libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** multi-GB/s decompression (**15.9–33.3 GB/s**), `STRATOS high` (8 MiB L3-friendly `BT4` + half-block split 4-way `hash6` + 16 KiB L1D-hot split DP) **beats `Zstd -19` in ratio across all four standard benchmarks AND compresses faster on 3 of 4** (`silesia` **+15% C**, `source` **+14% C**, `ndjson` **+55% C** @ **33.27 GB/s D**) while keeping streaming memory strictly under 4 MiB (**3.94 MiB** peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.68% at 35.21 GB/s compress / 42.21 GB/s decompress** (`Oracle32`: **39.01 C / 42.72 GB/s D**, vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.07% at 28.07 C / 36.37–38.97 GB/s D** (`1T D = 6.86 GB/s`, **+22.1 pp** smaller than `Zstd -19` — even `fast` now beats `C-Blosc2` decode!), and `1 GiB` telemetry hits **27.17 C / 29.98 GB/s D** (`turbo`) and **24.85 C / 28.25 GB/s D** (`fast`)! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **40.8–48.1 GB/s** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC + FASTCOVER Dict + FEC** (4K–64K, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | **52.1%** (`4.39 GB/s` D, `4.83` at 256K) · 64K JSON **6.57 GB/s** (`10 µs`) · 4K JSON Dict: **T0 72.74%** (`+17.5 pp`, `2.54 GB/s` D) / **T1 80.21%** (`5.05×`!) · `RS(8,2)` **2 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Smaller than both `LZ4` & `Zstd -1`, **5.05×** on 4K JSON with FASTCOVER dict + pre-digested table, **6.57 GB/s** 1T JSON decode, & 2-drop burst recovery inside `<256 KiB` RAM |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.08 / 28.77 GB/s`, **`4.82 GB/s` 1T D**) · **48.8 GB/s** Code D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`33.2–48.8 GB/s` on Wiki, code & JSON) |
| **Everyday fast files** (Silesia / Wiki / Code / JSON) | `fast` | **68.53%** · **7.17 C / 28.52 GB/s raw (`28.23` chk, 74% DDR5!)** · `1T 2.30`, `16T 21.93` · **29.4 / 30.5 / 41.3 GB/s** Wiki/Code/JSON | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`, `32T 28.23`) | **5-axis sweep over native C `Zstd -3`** (ratio, C, 1T/16T/32T D) + **`3.28 / 1.07 ms`** 16 MiB latency & **`0.278 ms`** 4 KiB seek! |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.46%** (`2.45 / 20.82 GB/s`) · **37.5 GB/s** JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.9×** the compression speed; **37.5 GB/s** JSON decode |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.29%** (`146 C`) · **69.55%** · **83.71%** (`97 C`) · **88.28%** (`138 C / 33.3 D`) | `Zstd -19`: 73.01% (`126 C`) · 69.07% · 83.70% (`85 C`) · 88.27% (`89 C / 33.3 D`) | Beats `Zstd -19` in **ratio on all 4** AND **compress speed on 3 of 4** at **15.9–33.3 GB/s** decode (`3.94 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.68%** (`35.21 / 42.21 GB/s`) · **81.07%** (`28.07 / 36.37–38.97`) · 1 GiB **27.2 / 30.0 GB/s** | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.02 pp`, `+12% C`, `+19% D`; even `fast` beats Blosc2 D!) |
| **16-bit medical & scientific images** (MRI / X-Ray / SciImg) | `arch-max` / `fast` | MRI **80.49%** (`611 C / 745 D`) · X-Ray **58.02%** (`337 C / 370 D`) · SciImg **68.21%** (`778 C / 877 D`) · `fast` **19.5–24.7 GB/s** D | `libbsc BWT`: 77.42% (`72 D`) · 55.18% (`36 D`) · 50.85% (`88 D`) | Parallel zero-schema `MED16_V3` beats `libbsc` by **+2.8–17.4 pp at 10.0–10.3× D** (beats JPEG-LS!); batched `fast` hits **19.5–24.7 GB/s D**! |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` / `arch-fast` | **0.00%** · **40.82–48.06 GB/s C** · ZIPs **20.1–21.6 C / 24.6 GB/s D** | `LZ4`: `12.04 / 17.67 GB/s` | **3.4×–4.0×** faster C than `LZ4`; **21.6 GB/s** archival ZIP bypass; zero expansion (`8.000 bpb`) |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **76.04%** · `388 MB/s` C · **2.10 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **4.95×** faster decompression than `libbsc BWT` (`7.0×` faster than `ST6`) |
| **Smallest archives** (all 18 real-world types) | `arch-max` | **77.71%** (`269 C / 516 D`) · `enwik8` **76.03%** · `mozilla` **68.61%** (`301 D`) | `libbsc BWT`: 77.09% (`424 D`) · `75.51%` · `68.50%` | **100% (18/18) sweep over `libbsc`** in BOTH file size and decode speed! |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images (`MED16_V3` — **80.50% MRI / 58.02% X-Ray**, beating dedicated JPEG-LS and matching lossless JPEG-XL modular with zero schema!), x86/x86-64/ARM64/Alpha executables (`+3.5` to `+6.0 pp` over `libbsc`), cross-modality archive boundaries, and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes FASTCOVER-class trained dictionaries with pre-digested tables (**+17.53 pp** on `rpc` / **80.21% / 5.05×** on 4 KiB JSON with `rpc-ratio`!), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `2 µs` parity / `24 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.278 ms** to read any 4 KiB slice out of a 212 MB archive).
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
| `rpc` | Tiny API messages, caches (`<=256 KiB`) | `<256 KiB` | Sub-millisecond single-thread speed (`12 µs` on 64 KiB JSON); beats `LZ4` ratio |
| `rpc-ratio` | Bandwidth-constrained APIs / WebSockets | `<256 KiB` | Beats `Zstd -1` ratio in single-threaded RPC at `1.5–2.5 GB/s` decode |
| `turbo` | Read-bound caches, ultra-fast LAN & telemetry | `<3 MiB` | **3-way sweep over `LZ4` & `C-Blosc2`** (**14.4 / 28.5 GB/s** Silesia; **47.0 GB/s** code; **35.4 / 41.1 GB/s** telemetry) |
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | **5-axis sweep over `Zstd -3`** (**28.5 GB/s** raw / `74%` DDR5 bus Silesia; **29.4–41.3 GB/s** Wiki/Code/JSON; **19.5–24.7 GB/s** 16-bit medical) |
| `balanced` | High-throughput storage & ETL pipelines | `<4 MiB` | Beats `Zstd -12` ratio at `2.9×` compress speed (`20.0 GB/s` Silesia D; `32.6 GB/s` JSON D) |
| `high` | Smaller than `Zstd -19`, still fast to read | `<4 MiB` stream | Beats `Zstd -19` on all 4 ratios AND 3 of 4 compress speeds (`16.3–30.3 GB/s` decode) |
| `arch-fast` | Cold storage & WAN transfers you read often | `<128 MiB` | High archival compression (`75.8%` Silesia) with `2.1–5.9 GB/s` decompression |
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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/17_blood_v1_8_all.txt`](docs/results_blood/17_blood_v1_8_all.txt), [`docs/results_blood/18_blood_v1_8_roofline.txt`](docs/results_blood/18_blood_v1_8_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages, FASTCOVER Dictionaries & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc` / `rpc-ratio`) | 42.25% / **56.51%** | 623 / 205 C · **3,465 / 747** D | `0.001 / 0.005 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.10%** | 652.5 / **4,385.3** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 745.8 / **4,830.2** | `0.059 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.74%** | 246.1 / **1,569.3** | `0.044 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **66.06%** | 250.5 / **1,649.4** | `0.175 ms` |
| `ndjson_logs` 4 KiB (`rpc` / `rpc-ratio`) | 55.34% / **68.31%** | 849 / 275 C · **5,227 / 991** D | `0.001 / 0.004 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.75%** | 926 / 409 C · **6,572 / 2,439** D | `0.010 / 0.026 ms` |
| `real_source_code` 64 KiB (`rpc` / `rpc-ratio`) | 65.60% / **76.30%** | 761 / 318 C · **4,237 / 1,724** D | `0.016 / 0.038 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **79.11%** | 772.7 / **4,237.1** | `0.015 ms` |

- **FASTCOVER 30 KiB trained dictionary (`Dict.train`) on 4 KiB NDJSON:** `rpc` T0 **55.21% → 72.74% (+17.53 pp)** @ **447.3 C / 2,535.2 D MB/s**; `rpc-ratio` T1 **68.18% → 80.21% (+12.03 pp, 5.05×!)** @ **194.1 C / 675.3 D MB/s**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.002 ms** parity encode (`M=2`), **0.024 ms** 2-packet burst recovery + decode, **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.08 / 28.77 GB/s** (`1T 4.82 D`) | **68.53%** · **7.17 / 28.52 GB/s** raw (`28.23` chk roofline; `26.69` suite; `1T 2.30`, `16T 21.93`) | **74.29%** · **146 / 16.70 GB/s** | **76.04%** · 388 / **2,098 MB/s** | **77.71%** · 269 / **516 MB/s** |
| `enwik8` (100 MB) | **45.35%** · **10.14 / 33.24 GB/s** | **61.88%** · **5.48 / 29.41 GB/s** | **69.55%** · **94 / 15.91 GB/s** | **73.32%** · 276 / 1,963 MB/s | **76.03%** · 105 / 467 MB/s |
| `real_source_code` (41 MB) | **66.76%** · **16.15 / 48.82 GB/s** | **78.06%** · **7.06 / 30.48 GB/s** | **83.71%** · **97 / 18.99 GB/s** | **84.18%** · 190 / **2,338 MB/s** | **85.73%** · 100 / 697 MB/s |
| `ndjson_logs` (68 MB) | **73.52%** · **20.89 / 47.82 GB/s** | **83.58%** · **11.48 / 41.34 GB/s** | **88.28%** · **138 / 33.27 GB/s** | **90.64%** · 190 / **2,729 MB/s** | **91.33%** · 113 / 638 MB/s |
| `binary_telemetry` (64 MB) | **79.68%** · **35.21 / 42.21 GB/s** *(Oracle32: **39.01 / 42.72 GB/s**)* | **81.07%** · **28.07 / 36.37–38.97 GB/s** (`1T 6.86 D`) | — | **82.35%** · 1,928 / **5,926 MB/s** | **82.52%** · 1,047 / 2,611 MB/s |
| `telemetry_1gib` (1 GiB) | **80.90%** · **27.17 / 29.98 GB/s** | **81.95%** · **24.85 / 28.25 GB/s** (`4.93%` oh) | — | — | — |
| `mozilla` (51.2 MB Alpha EXE) | — | **60.26%** · 6.06 / **27.01 GB/s** | — | **65.92%** · 191 / 1,968 MB/s | **68.61%** · 113 / **301 MB/s** |
| `dickens` (10.2 MB Text) | — | **61.21%** · 3.30 / 10.38 GB/s | — | **74.77%** · 70 / 1,555 MB/s | **77.08%** · 34 / 195 MB/s |
| `webster` (41.5 MB Dict) | — | **68.63%** · 5.25 / **23.60 GB/s** | — | **81.01%** · 152 / 2,145 MB/s | **82.91%** · 72 / 624 MB/s |
| `osdb` (10.1 MB MySQL) | — | **64.15%** · 4.53 / 13.25 GB/s | — | **74.05%** · 64 / 1,456 MB/s | **76.99%** · 30 / 215 MB/s |
| `nci` (33.6 MB ChemDB) | — | **89.84%** · 11.12 / **42.51 GB/s** | — | **95.30%** · 220 / 2,306 MB/s | **95.98%** · 123 / 759 MB/s |
| `xml` (5.3 MB XML) | — | **85.74%** · 2.90 / 13.81 GB/s | — | **92.15%** · 59 / 1,561 MB/s | **93.00%** · 46 / 425 MB/s |
| `ood1` (34.5 MB WinDLL) | — | **62.28%** · 5.48 / **24.18 GB/s** | — | **69.19%** · 174 / 1,772 MB/s | **72.77%** · 73 / 408 MB/s |
| `ooffice` (6.2 MB DLL) | — | **50.83%** · 1.98 / 9.35 GB/s | — | **61.57%** · 54 / 1,027 MB/s | **64.45%** · 37 / 126 MB/s |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 6.63 / **19.49 GB/s** | — | **80.49%** · **668 / 735 MB/s** | **80.49%** · **611 / 745 MB/s** (`1.560 bpb`!) |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.06%** · 2.83 / **10.22 GB/s** | — | **57.99%** · **350 / 372 MB/s** | **58.02%** · **337 / 370 MB/s** (`3.359 bpb`!) |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.30%** · 10.19 / **24.66 GB/s** | — | **68.17%** · **837 / 883 MB/s** | **68.21%** · **778 / 877 MB/s** |
| `sao` (7.3 MB StarCat) | — | **36.03%** · 2.24 / 8.93 GB/s | — | **36.28%** · 153 / 2,162 MB/s | **37.12%** · 95 / 216 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.35 GB/s` stream (`50.70 GB/s` R+W bus) — full Silesia `fast` decompression saturates **74.0%** of the physical DDR5 copy bus (**28.52 GB/s** raw / **28.23 GB/s** checked!), `1 GiB` telemetry reaches **29.98 GB/s** (`turbo`), `ndjson` reaches **41.60 GB/s** raw (`47.82 GB/s` `turbo`), and incompressible bypass hits **40.82–48.06 GB/s C**.
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.783 bpb** (`-2.918 bpb` below $H_1$)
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
| [`src/lz.blood`](src/lz.blood) | `STR5-TURBO` (lock-free stack LZ), `RPC` T0/T1 (pre-digested 2-way `dict_htab` + lazy dict matching + call-free zero-trap T0 decode), `DC5` (`fast` 64K `hash6` + lazy-1, `balanced` 4-way lazy, `high` 2 MiB 512K-root `BT4` + `OPT_WIN=1024` L1D-hot DP) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK` + lock-free decode, `MED16_V2`/`MED16_FAST`, `BijE8E9` + bijective `ARM64 BL`/`Alpha BSR` RISC BCJ, 5-of-6 midpoint incompressible bypass |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + zero-trap parallel tiled inverse BWT |
| [`src/archival.blood`](src/archival.blood) | `MED16_V3` (`ARCH_TF_MED16_V3 = 8`, 8/16-strip parallel WP4 + 365-ctx bias + KT6 range coder), `arch-fast` (32-tile 16-region KL-optimal rANS) & `arch-max` (JS/L1 `ARCH_TF_SPLIT` + 256K LZP + x86/ARM64/Alpha BCJ + 16-tile `QLFC-v7+`) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`, lock-free `CODEC_TURBO`), FASTCOVER-class `Dict.train`, `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`) FEC, `STSK` seek index, bounded pools, C11 ABI exports |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, `STR5-TURBO`, `RS(8,2)` FEC, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | 19 release unit tests, zero-alloc budget checks, adversarial corruption/FEC/RS/split/BCJ/FSE/MED16_V3/FASTCOVER/memory regressions & shrinking fuzz suite |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
