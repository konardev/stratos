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
  One lossless codec that replaces LZ4, Zstd, and libbsc — written in 100% pure <a href="https://github.com/anomalyco/blood">Blood</a> with zero <code>unsafe</code> and zero C dependencies.
</h3>

<p align="center">
  Sub-millisecond <code>&lt;256 KiB</code> RPC packets &nbsp;·&nbsp; <strong>34.8 GB/s</strong> datacenter decompression &nbsp;·&nbsp; <strong>22.4 / 29.8 GB/s</strong> zero-schema telemetry (<strong>+22.2 pp</strong> over Zstd -19) &nbsp;·&nbsp; <code>STR5-HIGH</code> sweeping <strong>Zstd -19</strong> across all 4 corpora &nbsp;·&nbsp; <strong>8 MiB BWT + QLFC-v7+</strong> sweeping native C <code>libbsc</code> across <strong>16/17</strong> compressible domains in both ratio &amp; decode speed &nbsp;·&nbsp; Single ~1.1 MB binary + C11 shared library.
</p>

---

## The 10-Second Scorecard

Every number below is **Med-5, every-run byte-exact verified** on the same AMD Ryzen 9 9950X3D (32T, `--release --opt 3 --lto full` + PGO) against native C `LZ4`, `Zstd`, and `libbsc`.

| Regime | Workload | STRATOS | Native C Baseline | The Headline |
|---|---|---:|---:|---|
| **1T RPC Fast** | Silesia / NDJSON 64 KiB | **52.09%** (`3.59 GB/s`) · **71.95%** (`5.51 GB/s`) | `LZ4`: 51.82% (Silesia) | Beats native C **LZ4** in ratio inside `<256 KiB` RAM; **5.51 GB/s** (`12 µs` p50) 1T NDJSON decode |
| **1T RPC Ratio** | Silesia / NDJSON 64 KiB | **64.40%** (`1.40 GB/s`) · **81.44%** (`2.28 GB/s`) | `Zstd -1`: 63.87% (Silesia) | Beats native C **Zstd -1** by **+0.53 pp** at **1.40–2.28 GB/s** 1T decode |
| **32T Fast** | Silesia 212 MB | **68.55%** · `7.08 / 18.97 GB/s` | `Zstd -3`: 68.22% (`7.00 GB/s` C) | Beats **Zstd -3** in **both ratio (+0.33 pp) & compress speed** (`3.14 / 1.26 ms` on 16 MiB) |
| **32T Balanced** | Silesia / NDJSON | **71.36%** (`2.30 / 18.51 GB/s`) · **85.19%** (`34.80 GB/s` D) | `Zstd -12`: 71.00% (`848 MB/s` C) | Beats **Zstd -12** by **+0.36 pp** at **2.72×** C speed; **34.80 GB/s** NDJSON decode |
| **32T High (BT4 DP)** | Silesia / Enwik8 / Src / NDJSON | **74.06%** · **70.59%** · **84.14%** · **88.34%** | `Zstd -19`: 73.01% · 69.07% · 83.70% · 88.27% | **Sweeps Zstd -19 across all 4 corpora** (+0.07 to +1.52 pp) at `10–20 GB/s` D (`3.98 MiB` stream RAM) |
| **Zero-Schema Telemetry** | 64 MB 32B Structs | **81.23%** · **22.43 / 29.78 GB/s** | `Zstd -19`: 59.00% (`121 MB/s`) | **+22.23 pp** higher reduction at **186×** compression speed (`+2.57 pp` over schema-known Blosc2) |
| **Incompressible Bypass** | 16 MB Random | **0.00%** · **40.69 / 38.26 GB/s** | `LZ4`: `12.04 / 17.67 GB/s` | **3.38× faster C & 2.17× faster D** than LZ4 (`44.00 GB/s` raw = `74.6%` of L3 bus) |
| **Archival Fast** | Silesia 212 MB | **75.49%** · `342 MB/s` C · **2.30 GB/s** D | `libbsc BWT`: `308 C / 424 MB/s` D | **+11% faster compress** & **5.43× faster decode** than `libbsc BWT` (`7.71×` vs `ST6`) |
| **Archival Max** | Silesia / Enwik8 / NDJSON | **77.35%** (`489 D`) · **76.03%** (`466 D`) · **91.34%** (`694 D`) | `libbsc BWT`: 77.09% (`424`) · 75.51% (`431`) · 91.22% (`592`) | **Sweeps `libbsc` in BOTH ratio & decode speed** across all 5 corpora & **16/17** compressible domains |

---

## Why STRATOS?

- **Zero `unsafe`, Zero External Dependencies** — Just 10 portable `.blood` files. No C libraries, no `libsais`, no hand-written assembly, no `#ifdef` jungles. Core decode and SA-IS BWT inner loops are **formally bounds-proved** by the Blood compiler (`0` loop traps).
- **One Codec Across Every Latency Tier** — From `12 µs` p50 RPC frames (`S5RP`) to `34.8 GB/s` NDJSON decompression (`STR5`) to 4 MiB Binary-Tree optimal DP (`high`) to 8 MiB SA-IS BWT + 16-tile `QLFC-v7+` archival (`arch-max`), all speaking one unified framing & C11 ABI.
- **Sweeps Both `Zstd -19` and `libbsc` Cleanly** — `high` beats `Zstd -19` across all 4 Suite 2 corpora (`silesia +1.05 pp`, `enwik8 +1.52 pp`, `real_source_code +0.44 pp`, `ndjson +0.07 pp`), while `arch-max` beats native C `libbsc BWT+QLFC` in **both ratio and decode speed** on **16 of 17 compressible domains** — including pure natural language (`enwik8 76.03%`, `dickens 77.08%`, `webster 82.91%`), databases (`osdb 76.99%`, `nci 95.98%`), XML (`93.00%`), source code (`samba 81.61%`, `ood2 91.47%`), and Windows DLLs (`ood1 72.66%`, `ooffice 64.43%`). *(Scoped to BWT-class single-pass archivers, not multi-GB LZMA/PAQ/CMIX.)*
- **Automatic Zero-Schema Intelligence** — Without a single flag or schema definition, STRATOS detects and unlocks specialized SIMD transforms for:
  - Fixed-stride binary telemetry & scientific catalogs (48-ZMM in-register `STRD_V2` + zero-copy direct decode, strides `2..64`, **22.43 GB/s C / 29.78 GB/s D** on 64 MB and **18.32 / 21.95 GB/s** with **-1.52% auto overhead** on 1 GiB telemetry; plus `ARCH_TF_STRIDE` for `sao` **37.11%** at **10.7× `libbsc` D** and telemetry **82.52%** at **2.27 GB/s D**).
  - 16-bit medical & scientific rasters (4-strip lockstep ILP `MED16_V2` — standout compression and multi-GB/s throughput among general-purpose, zero-schema codecs on `mr` **78.29%** at **5.19 GB/s D** / **79.72%** archival, `x-ray` **55.28%** at **3.81 GB/s D** / **55.50%** archival, and `ood5` **65.92%** at **+15.07 pp** over `libbsc`).
  - x86 / x86-64 executables (bijective 25-bit `u8x64` SIMD `BijE8E9` with target-concentration verification + adaptive `BCJ+LZP`, hitting **72.66%** on Windows DLLs `ood1` at **435 MB/s D** and **64.43%** on `ooffice` at **132 MB/s D** — **+3.41 to +5.97 pp** and **3.1–4.5× D** over `libbsc`) and ZIP/random streams (lock-free S2 bypass up to **40.7 / 38.3 GB/s**, **44.0 GB/s** raw).
- **Built-In Transport & Storage Primitives** — Trained raw-prefix dictionaries (`+10.42 pp` on 4 KiB NDJSON), self-resyncing `S5PK` packets with integrated **`XOR(K,1)` forward error correction**, and `STSK` **`O(1)` seekable random access** (`0.824 ms` p50 4 KiB range read inside a 212 MB archive; `0.015 ms` index load).
- **Strict, Verified Memory Ceilings** — `<256 KiB` for RPC & RPC+FEC (`0.20 MiB`), `<4 MiB` for streaming datacenter (`3.98 MiB` even in `high`), and bounded one-shot archival receiver RAM (`<=98.8 MiB`, strictly `<128 MiB` even on 1,000,000-frame archives).
- **Proven Against Hardware & Shannon Limits** — Run `stratos bench roofline` on your own CPU to verify physical DDR5 `memcpy` bus saturation (**49.4%** of raw DDR5 `memcpy` bus during full Silesia decompression; **74.6%** of L3 bus on incompressible bypass) and empirical $H_0$/$H_1$ Shannon bounds (**-2.889 bpb** below Order-1 Markov entropy).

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
| `rpc` | Micro-messages, APIs, caches (`<=256 KiB`) | `<256 KiB` RAM | Ultra-fast 1T (`12 µs` p50, `5.51 GB/s` NDJSON D), prefix dict + auto `STRD-Light` |
| `rpc-ratio` | Bandwidth-tight RPC / WebSockets | `<256 KiB` RAM | Beats `Zstd -1` ratio in 1T (`1.40–2.28 GB/s` D) with 4-stream Huffman + FSE |
| `fast` | Default datacenter, logs, telemetry, imaging | 1 MiB / `<3 MiB` | Beats `Zstd -3` in both ratio & C speed, `3.14 / 1.26 ms` 16 MiB latency, `22.4 / 29.8 GB/s` telemetry |
| `balanced` | High-throughput storage & ETL | 1 MiB / `<4 MiB` | Beats `Zstd -12` by `+0.36 pp` at `2.72×` C speed (`34.80 GB/s` NDJSON D) |
| `high` | Maximum LZ ratio with fast decode | 4 MiB (`<4 MiB` stream) | Pure-Blood 4 MiB Binary Search Tree DP + 2-pass exact pricing; sweeps `Zstd -19` across all 4 corpora |
| `arch-fast` | Fast-decode WAN / cold storage | 4 MiB / `<128 MiB` | Pure-Blood SA-IS BWT + 32-tile rANS + zero-tail parallel InvBWT (`2.30–5.59 GB/s` D) |
| `arch-max` | Maximum archival ratio | 8 MiB / `<=99 MiB` | Pure-Blood 8 MiB SA-IS BWT + 16-tile `QLFC-v7+` + adaptive LZP (`466–969 MB/s` D) |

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
<summary><strong>Full Benchmark Highlights (All 4 Regimes, 18 Domains, Roofline &amp; Shannon Bounds)</strong></summary>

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

---

## Architecture (10 Pure-Blood Modules)

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 4-stream 11-bit Huffman (packed `u32` LUT + 4B loads), 3-stream FSE/tANS, 4-stream 10-bit FSE10 (`100%` loop-proved) |
| [`src/lz.blood`](src/lz.blood) | `RPC` T0/T1 + `DC5` (`fast` 64K `hash6`, `balanced` 4-way lazy, `high` 4 MiB Binary Search Tree `bt_find_and_insert` 2-pass DP optimal parser; call-free 0-trap `dc_decode_seq_fast_leaf` & `wide_leaf`) |
| [`src/ast.blood`](src/ast.blood) | Zero-schema portable SIMD transforms: `u8x64.usdot` 4-quarter stride detection, 48-ZMM in-register `STRD_V2` + zero-copy direct decode, 4-strip ILP `MED16_V2`, bijective 25-bit `u8x64` `BijE8E9`, S2 bypass |
| [`src/bwt.blood`](src/bwt.blood) | L2-hot packed-`prev_byte` in-place O(n) SA-IS BWT up to **8 MiB** (`100%` loop-proved) + parallel 3-pass tiled LF & zero-tail interleaved anchored InvBWT (`ARCH_ANCHOR_R = 32_768`) |
| [`src/archival.blood`](src/archival.blood) | `arch-fast` (32-tile parallel rANS + SIMD MTF) & `arch-max` (16-tile parallel L1D-hot `QLFC-v7+` with 2-input logit mixing & 32-bin interpolated SSE + `ARCH_TF_STRIDE` Huffman + adaptive `BijE8E9`+LZP) |
| [`src/container.blood`](src/container.blood) | `STR5`, `S5RP`, `S5PK` + `XOR(K,1)` FEC, `STSK` O(1) seek index, reusable `Engine` + lock-free `CODEC_RAW` & bounded-RAM pooled workers, `CStream`/`DStream`, `Dict`, `@export` C11 ABI |
| [`src/cli.blood`](src/cli.blood) | CLI (`compress`, `decompress`, `inspect`, `seek`, `bench`) |
| [`src/bench.blood`](src/bench.blood) | 4-regime, 18-domain, hardware DDR5 roofline & Shannon entropy benchmark suite |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | Release unit tests, `@budget(max_heap_allocs: 0)` checks, adversarial FEC/STSK/memory/BT4/8M-BWT/QLFC-v7+/ZMM regressions & VM shrinking fuzz suite |

---

## License

Licensed under the [MIT License](LICENSE).
