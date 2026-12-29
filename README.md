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

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.53 GB/s C**, **28.67 GB/s D**, **`4.66 GB/s` 1T D**, beating `Zstd -3`'s `28.23 GB/s` D too), `fast` beats native C `Zstd -3` on **ratio (68.67% vs. 68.22%)**, **compress speed (7.02 GB/s)**, **1T decode (2,308 vs. 2,157 MB/s, +7.0%)**, and **16T decode (19.93 vs. 19.71 GB/s)** while reaching **24.97 GB/s** on 32T, `high` beats `Zstd -19` on **both ratio (74.31% vs. 73.01%) AND compress speed (155.9 vs. 126.4 MB/s)** at **16.80 GB/s** decode, `arch-fast` crosses **76.04%** at **4.7× faster** decode than `libbsc BWT` (**2.01 GB/s**), and `arch-max` hits **77.71%** (**+0.62 pp** over `libbsc BWT`, **+0.60 pp** over `libbsc ST6`) at **524 MB/s** decode (**1.24×** faster than `libbsc BWT`). *(Honest tradeoff: `Zstd -3` retains an ~11% raw 32T decompression edge specifically on mixed 212 MB Silesia at `28.23` vs. `fast`'s `24.97 GB/s`, while `STRATOS fast` leads `Zstd -3` at 1T, 16T, source code, and telemetry.)*

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types — 100% Sweep Over `libbsc` (`arch-max`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on ALL 18 of 18 real-world compressible workloads** (`1.04×` to `14.1×` faster to decompress, while staying strictly under `128 MiB` of decoder RAM) — including **16-bit medical/scientific imaging (`MED16_V3`)** reaching **80.50% MRI (`1.560 bpb` @ 716 MB/s, 9.95× `libbsc` D)**, **58.02% X-Ray (`3.359 bpb` @ 372 MB/s, 10.34× `libbsc` D)**, and **68.21% scientific raster (`842 MB/s`, 9.56× `libbsc` D)** with zero schema (beating dedicated JPEG-LS and rivaling lossless JPEG-XL modular!), plus legacy DEC Alpha executables (`mozilla` **68.62%** vs. `68.50%` at **2.14×** faster decode). *(Comparison scope: single-pass BWT/general archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max 100% sweep over libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** multi-GB/s decompression (**16.8–30.3 GB/s**), `STRATOS high` (2 MiB 512K-root `BT4` + bit-packed FSE + compact Huffman) **beats `Zstd -19` in ratio across all four standard benchmarks AND compresses faster on 3 of 4** (`silesia` **+23% C**, `source` **+9% C**, `ndjson` **+46% C**) while keeping streaming memory strictly under 4 MiB (**3.94 MiB** peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.68% at 34.54 GB/s compress / 42.02 GB/s decompress** (`Oracle32`: **38.17 C / 41.63 GB/s D**, vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.07% at 26.67 C / 32.08 GB/s D** (`1T D = 6.75 GB/s`, **+22.1 pp** smaller than `Zstd -19`), and `1 GiB` telemetry hits **22.97 C / 27.18 GB/s D** (`turbo`) and **22.86 C / 26.45 GB/s D** (`fast`, `0.65%` auto overhead)! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **38.7–44.8 GB/s** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC + FASTCOVER Dict + FEC** (4K–64K, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | **52.1%** (`4.06 GB/s` D, `4.81` at 256K) · 64K JSON **6.53 GB/s** (`10 µs`) · 4K JSON Dict: **T0 72.74%** (`+17.5 pp`, `2.69 GB/s` D) / **T1 80.21%** (`5.05×`!) · `RS(8,2)` **3 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Smaller than both `LZ4` & `Zstd -1`, **5.05×** on 4K JSON with FASTCOVER dict + pre-digested table, **6.53 GB/s** 1T JSON decode, & 2-drop burst recovery inside `<256 KiB` RAM |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.53 / 28.67 GB/s`, **`4.66 GB/s` 1T D**) · **48.7 GB/s** Code D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`33.2–48.7 GB/s` on Wiki, code & JSON) |
| **Everyday fast files** (Silesia 212 MB) | `fast` | **68.67%** · `7.02 / 24.97 GB/s` (`1T 2.31`, `16T 19.93`) | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`) | Smaller **and** faster to compress + beats `Zstd -3` on **1T D (+7.0%), 16T D, Code D & Telemetry** (`3.95 / 1.10 ms` on 16 MiB) |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.46%** (`2.43 / 19.88 GB/s`) · **34.9 GB/s** JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.9×** the compression speed; **34.9 GB/s** JSON decode |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.31%** (`156 C`) · **69.64%** · **83.75%** (`93 C`) · **88.28%** (`130 C`) | `Zstd -19`: 73.01% (`126 C`) · 69.07% · 83.70% (`85 C`) · 88.27% (`89 C`) | Beats `Zstd -19` in **ratio on all 4** AND **compress speed on 3 of 4** at **16.8–30.3 GB/s** decode (`3.94 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.68%** (`34.54 / 42.02 GB/s`) · **81.07%** (`26.67 / 32.08`) · 1 GiB **23.0 / 27.2 GB/s** | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.02 pp`, `+10% C`, `+18% D`) |
| **16-bit medical & scientific images** (MRI / X-Ray / SciImg) | `arch-max` / `fast` | MRI **80.50%** (`632 C / 716 D`) · X-Ray **58.02%** (`342 C / 372 D`) · SciImg **68.21%** (`830 C / 842 D`) · `fast` **10–16 GB/s** D | `libbsc BWT`: 77.42% (`72 D`) · 55.18% (`36 D`) · 50.85% (`88 D`) | Parallel zero-schema `MED16_V3` beats `libbsc` by **+2.8–17.4 pp at 9.6–10.3× D** (and beats dedicated JPEG-LS!) |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` | **0.00%** · **38.66 / 44.83 GB/s** · ZIPs **18.1 / 24.7 GB/s** | `LZ4`: `12.04 / 17.67 GB/s` | **3.2×** faster C & **2.5×** faster D than `LZ4`; zero expansion (`8.000 bpb`) |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **76.04%** · `382 MB/s` C · **2.01 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **4.7×** faster decompression than `libbsc BWT` (`6.7×` faster than `ST6`) |
| **Smallest archives** (all 18 real-world types) | `arch-max` | **77.71%** (`272 C / 524 D`) · `enwik8` **76.03%** · `mozilla` **68.62%** | `libbsc BWT`: 77.09% (`424 D`) · `75.51%` · `68.50%` | **100% (18/18) sweep over `libbsc`** in BOTH file size and decode speed! |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images (`MED16_V3` — **80.50% MRI / 58.02% X-Ray**, beating dedicated JPEG-LS and matching lossless JPEG-XL modular with zero schema!), x86/x86-64/ARM64/Alpha executables (`+3.5` to `+6.0 pp` over `libbsc`), cross-modality archive boundaries, and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes FASTCOVER-class trained dictionaries with pre-digested tables (**+17.53 pp** on `rpc` / **80.21% / 5.05×** on 4 KiB JSON with `rpc-ratio`!), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `3 µs` parity / `25 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.68 ms** to read any 4 KiB slice out of a 212 MB archive).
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
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | Best all-rounder: beats `Zstd -3` in ratio, C, 1T D & 16T D (**25.3 GB/s** 32T Silesia); **12–16 GB/s** 16-bit medical decode |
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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/15_blood_v1_7_all.txt`](docs/results_blood/15_blood_v1_7_all.txt), [`docs/results_blood/16_blood_v1_7_roofline.txt`](docs/results_blood/16_blood_v1_7_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages, FASTCOVER Dictionaries & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc` / `rpc-ratio`) | 42.25% / **56.51%** | 578 / 202 C · **3,303 / 709** D | `0.001 / 0.006 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.10%** | 587.0 / **4,060.3** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 718.0 / **4,805.8** | `0.059 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.74%** | 214.0 / **1,283.0** | `0.052 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **66.06%** | 250.6 / **1,612.3** | `0.174 ms` |
| `ndjson_logs` 4 KiB (`rpc` / `rpc-ratio`) | 55.34% / **68.31%** | 803 / 285 C · **5,238 / 944** D | `0.001 / 0.004 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.75%** | 881 / 427 C · **6,531 / 2,460** D | `0.010 / 0.026 ms` |
| `real_source_code` 64 KiB (`rpc` / `rpc-ratio`) | 65.60% / **76.30%** | 739 / 340 C · **4,223 / 1,797** D | `0.015 / 0.035 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **79.11%** | 749.4 / **4,172.0** | `0.016 ms` |

- **FASTCOVER 30 KiB trained dictionary (`Dict.train`) on 4 KiB NDJSON:** `rpc` T0 **55.21% → 72.74% (+17.53 pp)** @ **445.5 C / 2,688.7 D MB/s**; `rpc-ratio` T1 **68.18% → 80.21% (+12.03 pp, 5.05×!)** @ **194.6 C / 647.7 D MB/s**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.003 ms** parity encode (`M=2`), **0.025 ms** 2-packet burst recovery + decode, **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.53 / 28.67 GB/s** (`1T 4.66 D`) | **68.67%** · **7.02 / 24.97 GB/s** (`1T 2.31`, `16T 19.93`) | **74.31%** · **156 / 16.80 GB/s** | **76.04%** · 382 / 2,007 MB/s | **77.71%** · 272 / **524 MB/s** |
| `enwik8` (100 MB) | **45.35%** · **10.51 / 33.23 GB/s** | **62.30%** · **5.26 / 26.08 GB/s** | **69.64%** · **99 / 20.22 GB/s** | **73.32%** · 276 / 1,886 MB/s | **76.03%** · 105 / 448 MB/s |
| `real_source_code` (41 MB) | **66.76%** · **17.02 / 48.71 GB/s** | **78.34%** · **5.83 / 24.51 GB/s** | **83.75%** · **93 / 18.94 GB/s** | **84.18%** · 175 / 2,130 MB/s | **85.73%** · 93 / 629 MB/s |
| `ndjson_logs` (68 MB) | **73.52%** · **21.23 / 44.86 GB/s** | **83.63%** · 10.54 / 35.42 GB/s | **88.28%** · **130 / 30.30 GB/s** | **90.64%** · 201 / 2,480 MB/s | **91.33%** · 101 / 665 MB/s |
| `binary_telemetry` (64 MB) | **79.68%** · **34.54 / 42.02 GB/s** *(Oracle32: **38.17 / 41.63 GB/s**)* | **81.07%** · **26.67 / 32.08 GB/s** (`1T 6.75 D`) | — | **82.35%** · 1,865 / **5,820 MB/s** | **82.52%** · 1,020 / 2,566 MB/s |
| `telemetry_1gib` (1 GiB) | **80.90%** · **22.97 / 27.18 GB/s** | **81.95%** · **22.86 / 26.45 GB/s** (`0.65%` oh) | — | — | — |
| `mozilla` (51.2 MB Alpha EXE) | — | **62.03%** · 5.32 / 21.82 GB/s | — | **65.93%** · 187 / 1,805 MB/s | **68.62%** · 102 / 265 MB/s |
| `dickens` (10.2 MB Text) | — | **61.21%** · 3.14 / 10.13 GB/s | — | **74.77%** · 54 / 1,463 MB/s | **77.08%** · 30 / 180 MB/s |
| `webster` (41.5 MB Dict) | — | **69.03%** · 4.17 / 19.06 GB/s | — | **81.01%** · 141 / 2,011 MB/s | **82.91%** · 70 / 682 MB/s |
| `osdb` (10.1 MB MySQL) | — | **64.15%** · 4.74 / 15.44 GB/s | — | **74.05%** · 52 / 1,480 MB/s | **76.99%** · 32 / 222 MB/s |
| `nci` (33.6 MB ChemDB) | — | **89.90%** · 12.36 / 29.99 GB/s | — | **95.30%** · 204 / 2,084 MB/s | **95.98%** · 112 / 889 MB/s |
| `xml` (5.3 MB XML) | — | **85.74%** · 3.57 / 13.65 GB/s | — | **92.15%** · 59 / 1,389 MB/s | **93.00%** · 47 / 507 MB/s |
| `ood1` (34.5 MB WinDLL) | — | **63.26%** · 4.76 / 19.60 GB/s | — | **69.21%** · 151 / 1,690 MB/s | **72.77%** · 74 / 400 MB/s |
| `ooffice` (6.2 MB DLL) | — | **50.83%** · 2.04 / 7.95 GB/s | — | **61.57%** · 40 / 973 MB/s | **64.45%** · 30 / 125 MB/s |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 6.75 / **12.86 GB/s** | — | **80.49%** · **667 / 738 MB/s** | **80.50%** · **632 / 716 MB/s** (`1.560 bpb`!) |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.06%** · 2.82 / **10.11 GB/s** | — | **57.99%** · **346 / 376 MB/s** | **58.02%** · **342 / 372 MB/s** (`3.359 bpb`!) |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.26%** · 9.39 / **16.32 GB/s** | — | **68.17%** · **863 / 867 MB/s** | **68.21%** · **830 / 842 MB/s** |
| `sao` (7.3 MB StarCat) | — | **36.45%** · 3.64 / 12.95 GB/s | — | **36.28%** · 150 / 2,017 MB/s | **37.12%** · 90 / 204 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.26 GB/s` stream (`50.51 GB/s` R+W bus) — full Silesia `fast` decompression saturates **64.8%** of the physical DDR5 copy bus (`24.94 GB/s` raw / `23.51 GB/s` checked), `1 GiB` telemetry reaches **27.18 GB/s** (`turbo`), `ndjson` reaches **35.96 GB/s** raw (`44.86 GB/s` `turbo`), and incompressible bypass hits **38.66 C / 44.83 GB/s D**.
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
