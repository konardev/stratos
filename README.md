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

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.55 GB/s C**, **28.40 GB/s D**, beating `Zstd -3`'s `28.23 GB/s` D too), `fast` beats native C `Zstd -3` on **ratio (68.67% vs. 68.22%)**, **compress speed (7.12 GB/s)**, **1T decode (2,229 vs. 2,157 MB/s)**, and **16T decode (19.91 vs. 19.71 GB/s)** while reaching **24.97 GB/s** on 32T, `high` beats `Zstd -19` on **both ratio (74.31% vs. 73.01%) AND compress speed (159.5 vs. 126.4 MB/s)** at **16.26 GB/s** decode, `arch-fast` decompresses **4.9× faster** than `libbsc BWT` at **75.79%**, and `arch-max` hits **77.59%** (**+0.50 pp** over `libbsc BWT`, **+0.48 pp** over `libbsc ST6`) at **445 MB/s** decode. *(Honest tradeoff: `Zstd -3` retains a ~11% raw 32T decompression edge specifically on mixed 212 MB Silesia at `28.23` vs. `fast`'s `24.97 GB/s`, while `STRATOS fast` leads `Zstd -3` at 1T, 16T, source code, and telemetry.)*

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types — 100% Sweep Over `libbsc` (`arch-max`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on ALL 18 of 18 real-world compressible workloads** (`1.1×` to `14.0×` faster to decompress, while staying strictly under `128 MiB` of decoder RAM) — including legacy 1990s DEC Alpha executables (`mozilla` **68.62%** vs. `68.50%` at **2.1×** faster decode via automatic Jensen–Shannon cross-modality block splitting, bijective Alpha `BSR` / ARM64 `BL` RISC call BCJ, and 256K LZP). *(Comparison scope: single-pass BWT archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max 100% sweep over libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** multi-GB/s decompression (**16.3–30.3 GB/s**), `STRATOS high` (2 MiB 512K-root `BT4` + bit-packed FSE + compact Huffman) **beats `Zstd -19` in ratio across all four standard benchmarks AND compresses faster on 3 of 4** (`silesia` **+26% C**, `source` **+12% C**, `ndjson` **+48% C**) while keeping streaming memory strictly under 4 MiB (**3.94 MiB** peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.68% at 33.60 GB/s compress / 41.44 GB/s decompress** (`Oracle32`: **37.09 C / 41.65 GB/s D**, vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.07% at 26.53 C / 32.84 GB/s D** (`1T D = 6.73 GB/s`, **+22.1 pp** smaller than `Zstd -19`), and `1 GiB` telemetry hits **23.02 C / 27.87 GB/s D** (`turbo`) and **22.98 C / 26.86 GB/s D** (`fast`, `0.30%` auto overhead)! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **38.3–41.0 GB/s** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Tiny API / RPC + burst FEC** (4K–64K, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | **52.1%** (`4.01 GB/s` D) · **64.7%** (`1.53 GB/s` D) · 4K JSON **68.3%** · `RS(8,2)` **2 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | Smaller than both `LZ4` & `Zstd -1` + 2-packet burst recovery inside `<256 KiB` RAM; **5.89 GB/s** (`11 µs`) on 64K JSON |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.55 / 28.40 GB/s`) · **48.1 GB/s** JSON D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`33.3–48.1 GB/s` on Wiki, code & JSON) |
| **Everyday fast files** (Silesia 212 MB) | `fast` | **68.67%** · `7.12 / 24.97 GB/s` (`1T 2.23`, `16T 19.91`) | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`) | Smaller **and** faster to compress + beats `Zstd -3` on **1T D, 16T D, Code D & Telemetry** (`3.59 / 1.15 ms` on 16 MiB) |
| **High-throughput ETL / logs** (Silesia / JSON) | `balanced` | **71.46%** (`2.44 / 19.44 GB/s`) · **33.4 GB/s** JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C) | Smaller than `Zstd -12` at **2.9×** the compression speed; **33.4 GB/s** JSON decode |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.31%** (`160 C`) · **69.64%** · **83.75%** (`95 C`) · **88.28%** (`131 C`) | `Zstd -19`: 73.01% (`126 C`) · 69.07% · 83.70% (`85 C`) · 88.27% (`89 C`) | Beats `Zstd -19` in **ratio on all 4** AND **compress speed on 3 of 4** at **16.3–30.3 GB/s** decode (`3.94 MiB` stream RAM) |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.68%** (`33.60 / 41.44 GB/s`) · **81.07%** (`26.53 / 32.84`) · 1 GiB **23.0 / 27.9 GB/s** | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.02 pp`, `+7% C`, `+17% D`) |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` | **0.00%** · **41.00 / 38.26 GB/s** · ZIPs **17.4 / 23.9 GB/s** | `LZ4`: `12.04 / 17.67 GB/s` | **3.4×** faster C & **2.2×** faster D than `LZ4`; zero expansion (`8.000 bpb`) |
| **Fast cold storage / WAN** (Silesia 212 MB) | `arch-fast` | **75.79%** · `369 MB/s` C · **2.07 GB/s** D | `libbsc BWT`: `308 C / 424 D` | **4.9×** faster decompression than `libbsc BWT` (`7.0×` faster than `ST6`) |
| **Smallest archives** (all 18 real-world types) | `arch-max` | **77.59%** (`266 C / 445 D`) · `enwik8` **76.03%** · `mozilla` **68.62%** | `libbsc BWT`: 77.09% (`424 D`) · `75.51%` · `68.50%` | **100% (18/18) sweep over `libbsc`** in BOTH file size and decode speed! |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, 16-bit medical/scientific images *(best-in-class among general-purpose, zero-schema codecs)*, x86/x86-64/ARM64/Alpha executables (`+3.5` to `+6.0 pp` over `libbsc`), cross-modality archive boundaries, and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes trained dictionaries for tiny messages (`+10.4 pp` smaller on 4 KiB JSON), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `2 µs` parity / `24 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.70 ms** to read any 4 KiB slice out of a 212 MB archive).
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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/13_blood_v1_6_all.txt`](docs/results_blood/13_blood_v1_6_all.txt), [`docs/results_blood/14_blood_v1_6_roofline.txt`](docs/results_blood/14_blood_v1_6_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc` / `rpc-ratio`) | 42.25% / **56.51%** | 595 / 217 C · **3,053 / 708** D | `0.001 / 0.006 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.10%** | 635.8 / **4,007.7** | `0.016 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 726.0 / **4,373.6** | `0.064 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.74%** | 265.9 / **1,527.1** | `0.045 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **66.06%** | 265.7 / **1,604.6** | `0.180 ms` |
| `ndjson_logs` 4 KiB (`rpc` / `rpc-ratio`) | 55.34% / **68.31%** | 824 / 301 C · **4,730 / 939** D | `0.001 / 0.004 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.75%** | 890 / 448 C · **5,889 / 2,404** D | `0.011 / 0.027 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **76.30%** | 349.5 / **1,760.3** | `0.035 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **79.11%** | 749.3 / **4,164.9** | `0.016 ms` |

- Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.002 ms** parity encode (`M=2`), **0.024 ms** 2-packet burst recovery + decode, **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`).

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.55 / 28.40 GB/s** | **68.67%** · **7.12 / 24.97 GB/s** (`1T 2.23`, `16T 19.91`) | **74.31%** · **160 / 16.26 GB/s** | **75.79%** · 369 / 2,074 MB/s | **77.59%** · 266 / 445 MB/s |
| `enwik8` (100 MB) | **45.35%** · **10.17 / 33.26 GB/s** | **62.30%** · **4.94 / 24.15 GB/s** | **69.64%** · **100 / 18.56 GB/s** | **73.32%** · 267 / 1,879 MB/s | **76.03%** · 107 / 469 MB/s |
| `real_source_code` (41 MB) | **66.76%** · **16.80 / 46.30 GB/s** | **78.34%** · **5.84 / 23.70 GB/s** | **83.75%** · **95 / 18.57 GB/s** | **84.18%** · 184 / 2,155 MB/s | **85.73%** · 95 / 677 MB/s |
| `ndjson_logs` (68 MB) | **73.52%** · **21.84 / 48.11 GB/s** | **83.63%** · 10.13 / 35.17 GB/s | **88.28%** · **131 / 30.28 GB/s** | **90.64%** · 200 / 2,423 MB/s | **91.33%** · 107 / 667 MB/s |
| `binary_telemetry` (64 MB) | **79.68%** · **33.60 / 41.44 GB/s** *(Oracle32: **37.09 / 41.65 GB/s**)* | **81.07%** · **26.53 / 32.84 GB/s** (`1T 6.73 D`) | — | **82.35%** · 1,879 / **5,915 MB/s** | **82.52%** · 1,020 / 2,512 MB/s |
| `telemetry_1gib` (1 GiB) | **80.90%** · **23.02 / 27.87 GB/s** | **81.95%** · **22.98 / 26.86 GB/s** (`0.30%` oh) | — | — | — |
| `mozilla` (51.2 MB Alpha EXE) | — | **62.03%** · 5.31 / 21.69 GB/s | — | **65.93%** · 188 / 1,810 MB/s | **68.62%** · 102 / 260 MB/s |
| `dickens` (10.2 MB Text) | — | **61.21%** · 3.20 / 10.65 GB/s | — | **74.77%** · 64 / 1,459 MB/s | **77.08%** · 27 / 200 MB/s |
| `webster` (41.5 MB Dict) | — | **69.03%** · 4.21 / 17.82 GB/s | — | **81.01%** · 147 / 1,975 MB/s | **82.91%** · 71 / 656 MB/s |
| `osdb` (10.1 MB MySQL) | — | **64.15%** · 4.65 / 13.65 GB/s | — | **74.05%** · 65 / 1,656 MB/s | **76.99%** · 37 / 219 MB/s |
| `nci` (33.6 MB ChemDB) | — | **89.90%** · 11.54 / 31.51 GB/s | — | **95.30%** · 203 / 2,197 MB/s | **95.98%** · 105 / 882 MB/s |
| `xml` (5.3 MB XML) | — | **85.74%** · 2.90 / 13.55 GB/s | — | **92.15%** · 74 / 1,468 MB/s | **93.00%** · 51 / 487 MB/s |
| `ood1` (34.5 MB WinDLL) | — | **63.26%** · 4.81 / 18.56 GB/s | — | **69.21%** · 162 / 1,557 MB/s | **72.77%** · 73 / 415 MB/s |
| `ooffice` (6.2 MB DLL) | — | **50.83%** · 1.96 / 8.58 GB/s | — | **61.57%** · 51 / 957 MB/s | **64.45%** · 35 / 123 MB/s |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 5.85 / **13.20 GB/s** | — | **78.36%** · 136 / 959 MB/s | **79.72%** · 48 / 130 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.06%** · 2.89 / **12.18 GB/s** | — | **54.10%** · 83 / 812 MB/s | **55.50%** · 35 / 82 MB/s |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.26%** · 9.00 / **15.47 GB/s** | — | **65.06%** · 257 / 1,176 MB/s | **65.92%** · 103 / 292 MB/s |
| `sao` (7.3 MB StarCat) | — | **36.45%** · 3.69 / 13.27 GB/s | — | **36.28%** · 149 / 1,911 MB/s | **37.12%** · 102 / 223 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.62 GB/s` stream (`51.24 GB/s` R+W bus) — full Silesia `fast` decompression saturates **64.9%** of the physical DDR5 copy bus (`25.31 GB/s` raw / `23.52 GB/s` checked), `1 GiB` telemetry reaches **27.87 GB/s** (`turbo`), `ndjson` reaches **36.24 GB/s** raw (`48.11 GB/s` `turbo`), and incompressible bypass hits **41.00 C / 38.26 GB/s D**.
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.793 bpb** (`-2.909 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **1.917 bpb** (`-1.969 bpb` below $H_1$)
  - `real_source_code`: `4.775 / 3.469` → **1.142 bpb** (`-2.328 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.693 bpb** (`-2.418 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.398 bpb** (`-3.007 bpb` below $H_1$)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)

</details>

<details>
<summary><strong>Code Architecture (10 Pure-Blood Modules)</strong></summary>

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types (`Profile.Turbo`, `fec_group_m`), `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 decode + zero-run compact headers & `u16` stream sizes), 3-stream FSE/tANS (KL-optimal quantization + remaining-budget bit-packed `FSE_MODE_PACKED`), 4-stream 10-bit FSE10 |
| [`src/lz.blood`](src/lz.blood) | `STR5-TURBO` (lock-free stack LZ), `RPC` T0/T1, `DC5` (`fast` 64K `hash6` + lazy-1, `balanced` 4-way lazy, `high` 2 MiB 512K-root `BT4` + `OPT_WIN=1024` L1D-hot DP; zero-trap decode leaves) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK` + lock-free decode, `MED16_V2`/`MED16_FAST`, `BijE8E9` + bijective `ARM64 BL`/`Alpha BSR` RISC BCJ, incompressible bypass |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + zero-trap parallel tiled inverse BWT |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile 16-region KL-optimal rANS) & `arch-max` (JS/L1 cross-modality `ARCH_TF_SPLIT` + 256K LZP + x86/ARM64/Alpha BCJ + 16-tile `QLFC-v7+`) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`, lock-free `CODEC_TURBO`), `XOR(K,1)` & SIMD MDS `RS(K, M)` (`M=1..=8`) FEC, `STSK` seek index, bounded pools, C11 ABI exports |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress` incl. `--profile turbo`, `--fec-k`, `--fec-m`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, `STR5-TURBO`, `RS(8,2)` FEC, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | 18 release unit tests, zero-alloc budget checks, adversarial corruption/FEC/RS/split/BCJ/FSE/memory regressions & shrinking fuzz suite |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
