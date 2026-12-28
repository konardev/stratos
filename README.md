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
  Sub-millisecond <code>&lt;256 KiB</code> RPC packets &nbsp;·&nbsp; <strong>32.8 GB/s</strong> datacenter decompression &nbsp;·&nbsp; <strong>+22.2 pp</strong> over Zstd -19 on zero-schema telemetry at <strong>19.3 GB/s</strong> &nbsp;·&nbsp; <strong>BWT+QLFC</strong> archival beating both native C <code>libbsc BWT</code> &amp; <code>ST6</code> at <strong>1.45×–2.05×</strong> decode speed &nbsp;·&nbsp; Single ~1.1 MB binary + C11 shared library.
</p>

---

## The 10-Second Scorecard

Every number below is **Med-5, every-run byte-exact verified** on the same AMD Ryzen 9 9950X3D (32T, `--release --opt 3 --lto full` + PGO) against native C `LZ4`, `Zstd`, and `libbsc`.

| Regime | Workload | STRATOS | Native C Baseline | The Headline |
|---|---|---:|---:|---|
| **1T RPC Fast** | Silesia / NDJSON 64 KiB | **52.14%** (`4.39 GB/s`) · **71.95%** (`5.45 GB/s`) | `LZ4`: 51.82% (Silesia) | Beats native C **LZ4** in ratio inside `<256 KiB` RAM; **5.45 GB/s** 1T NDJSON decode |
| **1T RPC Ratio** | Silesia / NDJSON 64 KiB | **64.44%** (`1.37 GB/s`) · **81.43%** (`2.24 GB/s`) | `Zstd -1`: 63.87% (Silesia) | Beats native C **Zstd -1** by **+0.57 pp** at **1.37–2.24 GB/s** 1T decode |
| **32T Fast** | Silesia 212 MB | **68.52%** · `7.48 / 19.15 GB/s` | `Zstd -3`: 68.22% (`7.00 GB/s` C) | Beats **Zstd -3** in **both ratio (+0.30 pp) & compress speed (+6.8%)** (`2.91 ms` on 16 MiB) |
| **32T Balanced** | Silesia 212 MB | **71.33%** · `2.48 / 18.75 GB/s` | `Zstd -12`: 71.00% (`848 MB/s`) | Beats **Zstd -12** by **+0.33 pp** at **2.92×** compression speed |
| **32T High (DP)** | Silesia 212 MB | **73.67%** · `93 MB/s` C · `15.14 GB/s` D | `Zstd -19`: 73.01% (`126 MB/s`) | Beats **Zstd -19** by **+0.66 pp** inside `<4 MiB` streaming RAM (`3.98 MiB`) |
| **Zero-Schema Telemetry** | 64 MB 32B Structs | **81.23%** · `19.27 / 26.57 GB/s` | `Zstd -19`: 59.00% (`121 MB/s`) | **+22.23 pp** higher reduction at **159×** compression speed |
| **Incompressible Bypass** | 16 MB Random | **0.00%** · `42.84 / 28.93 GB/s` | `LZ4`: `12.04 GB/s` C | **3.56× faster** than LZ4 on already-compressed/random data |
| **Archival Fast** | Silesia 212 MB | **75.49%** · `351 MB/s` C · `2.24 GB/s` D | `libbsc`: `308 C / 424 MB/s` D | **+14% faster compress** & **5.27× faster decode** than `libbsc BWT` |
| **Archival Max** | Silesia 212 MB | **77.18%** · `281 MB/s` C · `614 MB/s` D | `libbsc BWT/ST6`: 77.09% / 77.11% (`424 / 299 D`) | Beats **both `libbsc BWT` & `ST6` in ratio** at **1.45×–2.05×** decode speed |

---

## Why STRATOS?

- **Zero `unsafe`, Zero External Dependencies** — Just 10 portable `.blood` files. No C libraries, no `libsais`, no hand-written assembly, no `#ifdef` jungles. Core decode and SA-IS BWT inner loops are **formally bounds-proved** by the Blood compiler (`0` loop traps).
- **One Codec Across Every Latency Tier** — From `12 µs` p50 RPC frames (`S5RP`) to `32.8 GB/s` NDJSON decompression (`STR5`) to 4 MiB BWT + 4-tile parallel QLFC archival (`ARCH-MAX`), all speaking one unified framing & C11 ABI.
- **Automatic Zero-Schema Intelligence** — Without a single flag or schema definition, STRATOS detects and unlocks specialized SIMD transforms for:
  - Fixed-stride binary telemetry & scientific catalogs (`STRD_V2`, strides `2..64`, **19.27 GB/s C / 26.57 GB/s D** on 64 MB and **17.94 GB/s C** with **0.43% auto overhead** on 1 GiB telemetry; plus `ARCH_TF_STRIDE` with per-column Order-0 Huffman for `sao` **37.03%** and telemetry **82.51%** at **3.19 GB/s D**).
  - 16-bit medical & scientific rasters (4-strip lockstep ILP `MED16_V2` — standout compression and multi-GB/s throughput among general-purpose, zero-schema codecs on `mr` **78.29%** at **5.25 GB/s D** / **79.57%** archival, `x-ray` **55.28%** at **4.15 GB/s D** / **55.24%** archival beating `libbsc`, and `ood5` **65.61%**).
  - x86 / x86-64 executables (bijective 25-bit `u8x64` SIMD `BijE8E9` with target-concentration verification + chained `BCJ+LZP`, hitting **71.83%** on Windows DLLs `ood1` at **526 MB/s D** and **64.46%** on `ooffice` — **+2.58 to +6.00 pp** over `libbsc`) and ZIP/random streams (instant S2 bypass up to **43.0 GB/s**).
- **Built-In Transport & Storage Primitives** — Trained raw-prefix dictionaries (`+10.42 pp` on 4 KiB NDJSON), self-resyncing `S5PK` packets with integrated **`XOR(K,1)` forward error correction**, and `STSK` **`O(1)` seekable random access** (`0.919 ms` 4 KiB range read inside a 212 MB archive).
- **Strict, Verified Memory Ceilings** — `<256 KiB` for RPC & RPC+FEC (`0.20 MiB`), `<4 MiB` for streaming datacenter (`3.98 MiB` even in `HIGH`), and bounded one-shot archival receiver RAM (strictly `<128 MiB` even on 1,000,000-frame archives).
- **Proven Against Hardware & Shannon Limits** — Run `stratos bench roofline` on your own CPU to verify physical DDR5 `memcpy` bus saturation (**49.6%** of raw DDR5 `memcpy` bus during full Silesia decompression) and empirical $H_0$/$H_1$ Shannon bounds (**-2.88 bpb** below Order-1 Markov entropy).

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
| `rpc` | Micro-messages, APIs, caches (`<=256 KiB`) | `<256 KiB` RAM | Ultra-fast 1T (`12 µs` p50, `5.45 GB/s` NDJSON D), prefix dict + auto `STRD-Light` |
| `rpc-ratio` | Bandwidth-tight RPC / WebSockets | `<256 KiB` RAM | Beats `Zstd -1` ratio in 1T (`1.37–2.24 GB/s` D) with 4-stream Huffman + FSE |
| `fast` | Default datacenter, logs, telemetry, imaging | 1 MiB / `<3 MiB` | Beats `Zstd -3` in both ratio & C speed, `2.91 ms` 16 MiB latency, up to `32.8 GB/s` D |
| `balanced` | High-throughput storage & ETL | 1 MiB / `<4 MiB` | Beats `Zstd -12` by `+0.33 pp` at `2.92×` C speed (`18.75 GB/s` Silesia D) |
| `high` | Maximum LZ ratio with fast decode | 2 MiB / `<4 MiB` | Pareto-ordered 2-way `h3` + tagged `hash4` + 4-way `hash6` AoS DP; beats `Zstd -19` by `+0.66 pp` |
| `arch-fast` | Fast-decode WAN / cold storage | 4 MiB / `<128 MiB` | Pure-Blood SA-IS BWT + 32-tile rANS + zero-tail parallel InvBWT (`2.24–5.62 GB/s` D) |
| `arch-max` | Maximum archival ratio | 4 MiB / `<128 MiB` | Pure-Blood SA-IS BWT + 4-tile parallel L1D-hot QLFC + `BijE8E9`+LZP (`519–1,090 MB/s` D) |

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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full` + PGO, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/05_blood_v1_2_full_frontier.txt`](docs/results_blood/05_blood_v1_2_full_frontier.txt), [`docs/results_blood/06_blood_v1_2_roofline.txt`](docs/results_blood/06_blood_v1_2_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC & Micro-Messages (`S5RP`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc`) | 42.18% | 604.6 / **3,332.0** | `0.001 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.14%** | 673.2 / **4,388.3** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 730.2 / **4,665.9** | `0.058 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.44%** | 271.2 / **1,373.4** | `0.051 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.43%** | 944 / 455 C · **5,446 / 2,240** D | `0.012 / 0.028 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **75.94%** | 355.0 / **1,507.9** | `0.041 ms` |
| `binary_telemetry` 64 KiB (`rpc`) | **78.83%** | 830.0 / **3,208.1** | `0.020 ms` |

Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.

#### 32T Datacenter, Structured & Archival

| Corpus | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|
| `silesia.bin` (212 MB) | **68.52%** · 7.48 / 19.15 GB/s | **73.67%** · 93 / 15,142 MB/s | **75.49%** · 351 / 2,236 MB/s | **77.18%** · 281 / 614 MB/s |
| `enwik8` (100 MB) | **61.60%** · 6.52 / 21.38 GB/s | **68.65%** · 59 / 14,523 MB/s | **73.26%** · 284 / 2,079 MB/s | **75.13%** · 234 / 519 MB/s |
| `real_source_code` (41 MB) | **77.73%** · 6.58 / 18.82 GB/s | **83.21%** · 58 / 18,301 MB/s | **84.15%** · 193 / 2,384 MB/s | **85.51%** · 181 / 733 MB/s |
| `ndjson_logs` (68 MB) | **83.18%** · 11.55 / 32.78 GB/s | **87.57%** · 94 / 31,489 MB/s | **90.56%** · 204 / 2,727 MB/s | **91.22%** · 223 / 743 MB/s |
| `binary_telemetry` (64 MB) | **81.23%** · 19.27 / 26.57 GB/s | — | **82.31%** · 1,999 / 5,621 MB/s | **82.51%** · 1,789 / 3,192 MB/s |
| `ood1` (34.5 MB WinDLL) | **63.11%** · 5.35 / 16.79 GB/s | — | **69.14%** · 184 / 1,697 MB/s | **71.83%** · 150 / 526 MB/s |
| `mr` (10 MB 16-bit MRI) | **78.29%** · 3.27 / 5.25 GB/s | — | **78.18%** · 144 / 997 MB/s | **79.57%** · 65 / 91 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | **55.28%** · 2.46 / 4.15 GB/s | — | **54.06%** · 111 / 778 MB/s | **55.24%** · 41 / 63 MB/s |
| `sao` (7.3 MB StarCat) | **36.28%** · 4.27 / 10.45 GB/s | — | **36.20%** · 172 / 2,011 MB/s | **37.03%** · 112 / 225 MB/s |
| `ooffice` (6.2 MB DLL) | **50.75%** · 2.28 / 5.42 GB/s | — | **61.55%** · 53 / 946 MB/s | **64.46%** · 35 / 100 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.06 GB/s` stream (`50.12 GB/s` R+W bus) — full Silesia decompression saturates **49.6%** of the physical DDR5 copy bus (`18.91 GB/s` raw / `18.10 GB/s` checked), and `ndjson` reaches **33.23 GB/s** raw (`32.78 GB/s` checked).
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.826 bpb** (`-2.876 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **1.989 bpb** (`-1.897 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.702 bpb** (`-2.409 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.399 bpb** (`-3.006 bpb` below $H_1$)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)

</details>

---

## Architecture (10 Pure-Blood Modules)

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman, 3-stream FSE/tANS, 4-stream 10-bit FSE10 (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `RPC` T0/T1 + `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 2 MiB Pareto-ordered 2-way `h3` + tagged `hash4` + 4-way `hash6` AoS DP optimal parser) |
| [`src/ast.blood`](src/ast.blood) | Zero-schema portable SIMD transforms: `u8x64.usdot` 4-quarter stride detection, `STRD_V2`, 4-strip ILP `MED16_V2`, bijective 25-bit `u8x64` `BijE8E9` with target-concentration check, S2 bypass |
| [`src/bwt.blood`](src/bwt.blood) | L2-hot packed-`prev_byte` in-place O(n) SA-IS BWT (`100%` loop-proved) + parallel 3-pass tiled LF & zero-tail interleaved anchored InvBWT (`ARCH_ANCHOR_R = 32_768`) |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile parallel rANS + SIMD MTF) & `arch-max` (4-tile parallel L1D-hot `32 KiB` QLFC + `ARCH_TF_STRIDE` Huffman + rolling-hash `arch_lzp_decode_leaf` + chained `BijE8E9`+LZP) |
| [`src/container.blood`](src/container.blood) | `STR5`, `S5RP`, `S5PK` + `XOR(K,1)` FEC, `STSK` O(1) seek index, reusable `Engine` + pooled QLFC/InvBWT workers, bounded `CStream`/`DStream`, `Dict`, `@export` C11 ABI |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Release unit tests, `@budget(max_heap_allocs: 0)` checks, adversarial FEC/STSK/memory/BijE8E9/BWT/QLFC/HIGH regressions & VM shrinking fuzz suite |
