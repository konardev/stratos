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
  Sub-millisecond <code>&lt;256 KiB</code> RPC packets &nbsp;·&nbsp; <strong>31+ GB/s</strong> datacenter decompression &nbsp;·&nbsp; <strong>+22 pp</strong> over Zstd -19 on zero-schema telemetry &nbsp;·&nbsp; <strong>BWT+QLFC</strong> archival capped at <code>&le;112 MiB</code> RAM &nbsp;·&nbsp; Single ~1 MB binary + C11 shared library.
</p>

---

## The 10-Second Scorecard

Every number below is **Med-5, every-run byte-exact verified** on the same AMD Ryzen 9 9950X3D (32T, `--release --opt 3 --lto full` + PGO) against native C `LZ4`, `Zstd`, and `libbsc`.

| Regime | Workload | STRATOS | Native C Baseline | The Headline |
|---|---|---:|---:|---|
| **1T RPC Fast** | Silesia 64 KiB | **52.11%** · `4.07 GB/s` D | `LZ4`: 51.82% | Beats native C **LZ4** in ratio inside `<256 KiB` RAM |
| **1T RPC Ratio** | Silesia 64 KiB | **64.41%** · `1.26 GB/s` D | `Zstd -1`: 63.87% | Beats native C **Zstd -1** by **+0.54 pp** |
| **32T Fast** | Silesia 212 MB | **68.43%** · `6.55 / 17.14 GB/s` | `Zstd -3`: 68.22% | Beats **Zstd -3** (`3.18 ms` 16 MiB latency) |
| **32T Balanced** | Silesia 212 MB | **71.24%** · `2.34 / 17.01 GB/s` | `Zstd -12`: 71.00% (`848 MB/s`) | Beats **Zstd -12** at **2.76×** compression speed |
| **32T High (DP)** | Silesia 212 MB | **73.18%** · `161.5 MB/s` C | `Zstd -19`: 73.01% (`126.4 MB/s`) | Beats **Zstd -19** in **both ratio (+0.17 pp) & speed (+28%)** |
| **Zero-Schema Telemetry** | 64 MB 32B Structs | **81.23%** · `13.52 / 25.31 GB/s` | `Zstd -19`: 59.00% (`121 MB/s`) | **+22.23 pp** higher reduction at **112×** compression speed |
| **Incompressible Bypass** | 16 MB Random | **0.00%** · `47.88 / 31.09 GB/s` | `LZ4`: `12.04 GB/s` C | **3.98× faster** than LZ4 on already-compressed/random data |
| **Archival Fast** | Silesia 212 MB | **74.98%** · `1.55 GB/s` D | `libbsc`: `424 MB/s` D | **3.66× faster decode** than `libbsc` |
| **Archival Max** | NDJSON / Telemetry | **91.09% / 82.23%** | `libbsc`: 91.22% / 57.38% | **1.27×–5.0× faster decode** & **+24.85 pp** on telemetry |

---

## Why STRATOS?

- **Zero `unsafe`, Zero External Dependencies** — Just 10 portable `.blood` files. No C libraries, no `libsais`, no hand-written assembly, no `#ifdef` jungles. Six core decode and SA-IS BWT inner loops are **100% formally bounds-proved** by the Blood compiler (`0` loop traps).
- **One Codec Across Every Latency Tier** — From `12 µs` p50 RPC frames (`S5RP`) to `31.7 GB/s` NDJSON decompression (`STR5`) to 4 MiB BWT+QLFC archival (`ARCH-MAX`), all speaking one unified framing & C11 ABI.
- **Automatic Zero-Schema Intelligence** — Without a single flag or schema definition, STRATOS detects and unlocks specialized SIMD transforms for:
  - Fixed-stride binary telemetry & scientific catalogs (`STRD_V2`, strides `2..64`, `0.06%` auto-detection overhead on 1 GiB telemetry).
  - 16-bit medical & scientific rasters (`MED16_V2` — standout compression and multi-GB/s throughput among general-purpose, zero-schema codecs on `mr` **78.36%** / **79.45%**, `x-ray` **55.33%**, and `ood5` **65.37%**).
  - x86 executables (`u8x64` SIMD `BCJ`) and ZIP/random streams (instant S2 bypass up to **47.9 GB/s**).
- **Built-In Transport & Storage Primitives** — Trained raw-prefix dictionaries (`+10.42 pp` on 4 KiB NDJSON), self-resyncing `S5PK` packets with integrated **`XOR(K,1)` forward error correction**, and `STSK` **`O(1)` seekable random access** (`0.99 ms` 4 KiB range read inside a 212 MB archive).
- **Strict, Verified Memory Ceilings** — `<256 KiB` for RPC & RPC+FEC (`0.20 MiB`), `<4 MiB` for streaming datacenter (`3.98 MiB` even in `HIGH`), and `<=112 MiB` one-shot archival receiver RAM (even on 1,000,000-frame archives).
- **Proven Against Hardware & Shannon Limits** — Run `stratos bench roofline` on your own CPU to verify physical DDR5 `memcpy` bus saturation (**45.7%** of raw DDR5 `memcpy` bus during full Silesia decompression) and empirical $H_0$/$H_1$ Shannon bounds (**-2.84 bpb** below Order-1 Markov entropy).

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
| `rpc` | Micro-messages, APIs, caches (`<=256 KiB`) | `<256 KiB` RAM | Ultra-fast 1T (`12 µs` p50 decode), prefix dict + auto `STRD-Light` |
| `rpc-ratio` | Bandwidth-tight RPC / WebSockets | `<256 KiB` RAM | Beats `Zstd -1` ratio in 1T with 4-stream Huffman + FSE |
| `fast` | Default datacenter, logs, telemetry, imaging | 1 MiB / `<3 MiB` | Beats `Zstd -3`, sub-4 ms 16 MiB latency, up to `31.7 GB/s` decode |
| `balanced` | High-throughput storage & ETL | 1 MiB / `<4 MiB` | Beats `Zstd -12` at 2.8× the speed |
| `high` | Maximum LZ ratio with fast decode | 2 MiB / `<4 MiB` | Exact-price DP optimal parser; beats `Zstd -19` in ratio & speed |
| `arch-fast` | Fast-decode WAN / cold storage | 4 MiB / `<=112 MiB` | BWT + 32-tile parallel rANS (`1.55–3.51 GB/s` decode) |
| `arch-max` | Maximum archival ratio | 4 MiB / `<=112 MiB` | BWT + 194 KiB L2-hot Future-Rank QLFC + parallel Phase-3 LZP |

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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full` + PGO, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/02_blood_v52_frontier_and_roofline.txt`](docs/results_blood/02_blood_v52_frontier_and_roofline.txt) and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC & Micro-Messages (`S5RP`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc`) | 42.18% | 597.1 / **3,095.0** | `0.001 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.11%** | 636.4 / **4,073.3** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 725.3 / **4,629.9** | `0.061 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **64.41%** | 276.0 / **1,258.3** | `0.053 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 81.43%** | 922 / 465 C · **5,394 / 1,830** D | `0.012 / 0.035 ms` |
| `real_source_code` 64 KiB (`rpc-ratio`) | **75.94%** | 364.6 / **1,404.9** | `0.046 ms` |
| `binary_telemetry` 64 KiB (`rpc`) | **78.88%** | 622.1 / **2,886.6** | `0.022 ms` |

Trained 32 KiB prefix dictionary on 4 KiB NDJSON: **55.21% → 65.63% (+10.42 pp)**.

#### 32T Datacenter, Structured & Archival

| Corpus | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|
| `silesia.bin` (212 MB) | **68.43%** · 6.55 / 17.14 GB/s | **73.18%** · 162 / 12,876 MB/s | **74.98%** · 261 / 1,549 MB/s | **76.68%** · 200 / 359 MB/s |
| `enwik8` (100 MB) | **61.60%** · 5.40 / 20.51 GB/s | **68.10%** · 91 / 16,131 MB/s | **73.23%** · 200 / 1,514 MB/s | **75.12%** · 157 / 299 MB/s |
| `real_source_code` (41 MB) | **77.73%** · 5.99 / 17.71 GB/s | **82.85%** · 103 / 17,955 MB/s | **84.12%** · 137 / 1,755 MB/s | **85.47%** · 113 / 323 MB/s |
| `ndjson_logs` (68 MB) | **83.18%** · 10.35 / 31.71 GB/s | **87.18%** · 247 / 27,060 MB/s | **90.53%** · 177 / 1,969 MB/s | **91.09%** · 159 / 753 MB/s |
| `binary_telemetry` (64 MB) | **81.23%** · 13.52 / 25.31 GB/s | — | **81.85%** · 820 / 3,510 MB/s | **82.23%** · 514 / 926 MB/s |
| `mr` (10 MB 16-bit MRI) | **78.36%** · 2.80 / 4.11 GB/s | — | **78.16%** · 75 / 776 MB/s | **79.45%** · 45 / 94 MB/s |
| `x-ray` (8.5 MB 16-bit XR) | **55.33%** · 2.33 / 3.31 GB/s | — | **54.03%** · 43 / 532 MB/s | **54.87%** · 18 / 30 MB/s |
| `sao` (7.3 MB StarCat) | **36.28%** · 4.11 / 9.51 GB/s | — | **33.30%** · 49 / 1,035 MB/s | **35.20%** · 27 / 48 MB/s |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `23.27 GB/s` stream (`46.55 GB/s` R+W bus) — full Silesia decompression saturates **45.7%** of the physical DDR5 copy bus.
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.866 bpb** (`-2.836 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **1.990 bpb** (`-1.896 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.712 bpb** (`-2.399 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.422 bpb** (`-2.983 bpb` below $H_1$)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)
- **Compiler Bounds-Proof Census (`blood profile <fn> --prove`):** `huf_decode_4x4_leaf` (`54/0`), `fse10_decode_4x4_leaf` (`54/0`), `sais_induce_u8` (`30/0`), `sais_induce_u32` (`52/1`), `inv_bwt_8way_chunk` (`43/1`), and `fastdec_decode_tile_leaf` (`31/2`) are **100.0% loop-proved**; `qlfc_decode` (`98.4%`), `strd_fused_encode_planes` (`96.4%`), and `dc_find_high_opt` (`95.4%`).

</details>

---

## Architecture (10 Pure-Blood Modules)

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (`100%` loop-proved), 3-stream FSE/tANS, 4-stream 10-bit FSE10 (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `RPC` T0/T1 + `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 2 MiB exact-price AoS DP optimal parser) |
| [`src/ast.blood`](src/ast.blood) | Zero-schema portable SIMD transforms: `u8x64.usdot` stride detection, `STRD_V2`, branchless `MED16_V2`, `u8x64` BCJ, S2 bypass |
| [`src/bwt.blood`](src/bwt.blood) | Zero-`t_bits` in-place O(n) SA-IS BWT + parallel 3-pass tiled LF & 8-way anchored InvBWT (`100%` loop-proved) |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile parallel rANS + Sticky-M1FF) & `arch-max` (194 KiB L2-hot Future-Rank QLFC + parallel Phase-3 64K LZP) |
| [`src/container.blood`](src/container.blood) | `STR5`, `S5RP`, `S5PK` + `XOR(K,1)` FEC, `STSK` O(1) seek index, reusable `Engine`, bounded `CStream`/`DStream`, `Dict`, `@export` C11 ABI |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Release unit tests, `@budget(max_heap_allocs: 0)` checks, adversarial FEC/STSK/memory regressions & VM shrinking fuzz suite |
