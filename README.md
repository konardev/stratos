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

**STRATOS replaces all three with one unified, memory-safe compressor.** It covers everything from 3-microsecond RPC packets with compact `smode=5` coding, predefined FSE tables & cached FASTCOVER dictionaries (**81.66% / 5.45× @ 985 MB/s D** on 4 KiB JSON; **70.21% @ 1,310 MB/s D / 3 µs** no-dict!), built-in Reed–Solomon burst recovery (`S5PK RS(K, M)` under 256 KiB RAM + **wide-stripe `RS(240,16)` / `RS(224,32)` / `RS(192,64)` up to 46.6 GB/s encode & 120.9 GB/s 1-drop / 38.5 GB/s 16-drop recovery** via LCH-FFT + FWHT `arXiv:2611.39008`!), bounded-RAM Unix stdin/stdout (`-`) streaming pipes & 20-export zero-`unsafe` C11 ABI v1.2 streaming, to **24.6–51.8 GB/s** multi-core decompression (`high` through `turbo`) and dense long-term archives — automatically adapting to text, **zero-schema 3D LiDAR/PLY point clouds & multi-channel clinical/geophysical sensors** (`SPATIAL_AST` — **NEW in `v1.20.0`!**: **79.12% [4.79×] @ 13.0–31.3 GB/s D** on ASPRS LAS aerial LiDAR, **43.05% @ 20.2–27.6 GB/s D** on KITTI autonomous LiDAR, **62.77% [2.69×] @ 15.7–26.2 GB/s D** on 3D Binary PLY meshes, **66.40% [2.98×] @ 17.6–21.8 GB/s D** on 12-lead ECG, and **75.35% [4.06×] @ 16.0–25.0 GB/s D** on 3-component seismic — **crushing `libbsc -b4` & `Zstd -19` by `+8.4 to +37.4 pp` at `26–185×` `libbsc` speed!**), **zero-schema multi-schema JSON logs & CSV/TSV tables** (`COL_TEXT_AST` v2 with 10 bijective semantic column codecs: **92.56% [13.44×, `0.595 bpb`!] @ 39.8–41.7 GB/s D** on production NDJSON, **92.83% [13.94×] @ 27.6 GB/s D** on 4-schema K8s JSON, and **87.66% [8.11×] @ 18.5–19.3 GB/s D** on CRLF CSV), **zero-schema 8-bit RGB/RGBA images** (`IMG8_V3` / `IMG8_AST`: **81.89% [5.52×] on a real 4K photo** & **90.90% [10.99×] on a 32-bit RGBA UI screenshot** — **beating Google `WebP-LL`, `PNG -9`, `JPEG-LS`, `QOI`, `Zstd -19`, and `libbsc` at `10–110×` speed!**), **zero-schema genomic FASTQ/FASTA** (`DNA_AST`: **88.42% [8.63×] @ 8.3 GB/s D** on Illumina WGS reads & **76.05% [4.18×] @ 11.3 GB/s D** on soft-masked human-chromosome FASTA), source code, structured binary telemetry, **zero-schema LLM `BF16`/`FP16` & scientific `Float32`/`Float64` tensors** (`FLT_AST`), **16/24-bit lossless stereo PCM audio** (`PCM_AST` — **beating dedicated `FLAC -8` on BOTH 16-bit & 24-bit at `7.6–15.7×` speed!**), 16-bit medical scans (**80.5% MRI / 58.0% X-Ray** via parallel `MED16_V3`), phase-aligned & unaligned **x86 / ARM64 / DEC Alpha / RISC-V (`RV32`/`RV64` + 16-bit `RVC`, beating BOTH `Zstd -19` & `libbsc` on real Clang-compiled `RV64GC` ELF binaries!)**, and already-compressed files without requiring any manual schema or tuning.

---

## Benchmarks at a Glance

> **How to read the charts:** **Red** is **STRATOS** (this project). **Blue, teal, purple, and amber** are native C competitors (`Zstd`, `LZ4`, `libbsc`, `C-Blosc2`). All results are the median of 5 runs on an AMD Ryzen 9 9950X3D (32 threads), with every output verified byte-for-byte identical to the original input.

### 1. The Speed vs. Size Pareto Frontier (Silesia 212 MB Standard Corpus)

Higher means **smaller files**; farther right means **faster**. The red STRATOS curve pushes above `LZ4`, `Zstd -3`, `Zstd -12`, `Zstd -19`, `libbsc BWT`, and `libbsc ST6` — `turbo` sweeps `LZ4` on **all three axes** (**52.89%**, **14.14 GB/s C**, **28.86 GB/s D**, **`49.85 GB/s` Source D**, **`4.80 GB/s` 1T Silesia D**), **`fast` sweeps native C `Zstd -3` across ALL FIVE AXES** (**68.52% vs. 68.22%**, **7.20 GB/s C**, **1T D `2,304` vs. `2,157`**, **16T D `22.16` vs. `19.71 GB/s`**, and **32T D `27.24 GB/s` checked — 72.5% of physical DDR5 `memcpy`**, **`0.98 ms`** 16 MiB decode, **`29.64 GB/s` Wiki D**, **`32.90 GB/s` Source D**, **`39.17 GB/s` JSON D**, and **`0.280 ms`** 4 KiB seek!), **`balanced` sweeps native C `Zstd -12` 3-way** (**71.18% @ 2.80 GB/s C / 27.40 GB/s D checked**; **`30.45 GB/s` Source D**; **`42.26 GB/s` JSON D**), **`high` STRICTLY beats native C `Zstd -19` across ALL 4/4 ratios & 4/4 C speeds** (`silesia` **74.11% [+0.22 pp over 73.89% / +1.10 pp over legacy] @ `164.9 MB/s` C [+10% vs `v1.36.0`!] / 24.74 GB/s D**, `enwik8` **69.48% [+0.90 pp] @ 116.0 C / 20.94 GB/s D**, `source` **83.75% [+0.05 pp strictly smaller than `Zstd -19`'s 83.70%!] @ 136.0 C / 23.33 GB/s D**, `ndjson` **92.56% [+0.15 pp / +4.29 pp!] @ 6.72 GB/s C / 35.89 GB/s D**), **`arch-fast` hits 76.14% (`1.909 bpb`) at `2.46 GB/s` D** (**5.80×** `libbsc BWT` / **8.24×** `ST6`, and **`2.65 / 2.89 / 28.01 / 7.25 GB/s`** on Wiki/Source/JSON/Telemetry!), and **`arch-max` hits 77.89% (`1.768 bpb`, +0.80 pp over `libbsc BWT`, +0.78 pp over `ST6`) at `566.3 MB/s` D** (**1.34×** `libbsc BWT` / **1.90×** `ST6`)!

<p align="center">
  <img src="assets/charts/pareto_frontier.png" alt="Pareto Frontier: STRATOS vs LZ4, Zstd, and libbsc on Silesia 212 MB" width="100%" />
</p>

### 2. Maximum Compression Across 18 Real-World File Types — 100% Sweep Over `libbsc` (`arch-max`)

In archival mode, **STRATOS beats native C `libbsc BWT` in BOTH smaller file size AND faster decompression on ALL 18 of 18 real-world compressible workloads** (`1.08×` to `70.8×` faster to decompress, while staying strictly under `128 MiB` of decoder RAM) — powered by bounded depth-2 2-byte-aligned **Neyman–Pearson ML boundary splitting**, zero-dilution cold-aware **`QLFC-v9`** (`ntiles = 12`), pre-adjusted LF + 32×8-way anchored InvBWT, and **16-bit medical/scientific imaging (`MED16_V3`)** reaching **80.49% MRI (`1.560 bpb` @ 629 C / 713 D MB/s, 9.9× `libbsc` D; `arch-fast` 768 C / 788 D)**, **58.02% X-Ray (`3.359 bpb` @ 345 C / 368 D, 10.2× `libbsc` D; `arch-fast` 583 C / 597 D)**, and **68.21% scientific raster (`842 C / 886 D`, 10.1× `libbsc` D)** with zero schema (beating dedicated JPEG-LS and rivaling lossless JPEG-XL modular!), plus Office DLL (**64.85%** vs. `58.46%` at **`128.2 MB/s` = 4.42×** D), DEC Alpha executables (`mozilla` **68.65%** vs. `68.50%` at **`271.3 MB/s` = 2.19×** D; `fast` **62.00% @ `5.43 GB/s` C!**), and **17.6–21.8 GB/s** pre-compressed ZIP bypass. *(Comparison scope: single-pass BWT/general archivers, not multi-GB offline tools like PAQ/LZMA.)*

<p align="center">
  <img src="assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max 100% sweep over libbsc BWT" width="100%" />
</p>

### 3. High-Ratio Fast-Decode Mode (`high` vs. `Zstd -19`)

When you want tighter compression than `Zstd -19` **and** blazing multi-GB/s decompression (**20.9–35.9 GB/s**, **`23.3 GB/s` on source code**, **`35.9 GB/s` on JSON logs!**), `STRATOS high` (boxed zero-copy `WorkerEnc`/`WorkerDec` pools + L3-lean `256K`-root `1 MiB` `BT4` + `2-way 128K hash5` long-range `1..4 MiB` matcher + thinned dominated BT inserts + wave-aligned `[1.50..2.00 MiB]` frames + `OPT_WIN_BT = 4096` + compact/repeat `FSE10` literals `smode = 4` w/ exact `KL_LOG2_STEP` quantization + zero-schema `COL_TEXT_AST` v2) **STRICTLY beats native C `Zstd -19` across ALL 4/4 ratios & 4/4 compress speeds** (`silesia` **74.11% [+0.22 pp] @ `164.9 MB/s` C / 24.74 GB/s D**, `enwik8` **69.48% [+0.90 pp] @ 116.0 C / 20.94 GB/s D**, `source` **83.75% [+0.05 pp!] @ 136.0 C / 23.33 GB/s D**, `ndjson` **92.56% [+0.15 pp!] @ 6.72 GB/s C / 35.89 GB/s D**) while keeping streaming memory strictly under 4 MiB (**3.94 MiB** peak).

<p align="center">
  <img src="assets/charts/high_vs_zstd19.png" alt="High-Ratio Mode: STRATOS high vs Zstd -19 across Silesia, Wikipedia, Source Code, and JSON Logs" width="100%" />
</p>

### 4. Automatic Smart Detection — Structured Telemetry & Uncompressible Data

Without a single flag or schema definition, STRATOS detects repeating binary records (like sensor, IoT, or financial telemetry) and switches to a lock-free `u8x32` vectorized column layout — **sweeping schema-known `C-Blosc2` on all three axes (ratio, compress, AND decompress!) with zero schema**: `turbo` hits **79.71% (exact byte match with `Oracle32`!) at 35.15 GB/s compress / 41.50 GB/s decompress** (vs. `C-Blosc2`'s `78.66%` at `31.34 C / 35.53 GB/s D`), `fast` reaches **81.08% at 27.56 C / 37.76 GB/s D (`2.50%` auto-detection overhead vs `Oracle32`!, `1T D = 7.12 GB/s`, +22.1 pp smaller than `Zstd -19`)**, and `1 GiB` telemetry hits **27.05 C / 28.44 GB/s D** (`turbo`) and **25.45 C / 26.86 GB/s D** (`fast`)! When a stream contains already-compressed files (ZIPs, PNGs, encrypted blobs), STRATOS spots them instantly and passes them through at **40.34–47.00 GB/s C / 45.14 GB/s D** instead of wasting CPU.

<p align="center">
  <img src="assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Uncompressible Data Bypass: STRATOS vs C-Blosc2, Zstd, LZ4, and libbsc" width="100%" />
</p>

### 5. Zero-Schema LLM (`BF16`/`FP16`) & Scientific (`F32`/`F64`) Float Tensors + Lossless PCM Audio (Expanded in `v1.15.0`)

General-purpose compressors (`LZ4`, `Zstd -19`, `libbsc`) collapse on raw LLM weight checkpoints (`BF16`/`FP16`), IEEE-754 scientific arrays (`f32`/`f64`), and lossless 16/24-bit audio because exponents, mantissas, and stereo PCM samples interleave across byte lanes. Without a single flag or schema hint, STRATOS automatically activates **`FLT_AST`** (2/4/8-byte `BF16`/`FP16`/`f32`/`f64` detection + SWAR `rol1`/`ror1` byte-plane rotation + channel XOR/Order-D1/D2 + sparse zero skipping + Huffman/`FSE10` + zero-copy raw mantissa decode) and **`PCM_AST`** (RIFF/WAV + phase-aware headerless 16/24-bit detection + exact stereo decorrelation + Levinson–Durbin integer LPC-16 + Gaussian-optimal `FSE10`-quotient residual coding):

- **LLM `BF16` Weights (32 MiB — NEW in `v1.15.0`!):** **37.40% (1.60×)** (**+1.16 pp** over `libbsc`, **+12.15 pp** over `Zstd -19`) @ **7.23 GB/s C / 18.56 GB/s D** (`turbo` **37.23% @ 10.08 GB/s C / 25.10 GB/s D** — **`87×` C / `154×` D faster than `libbsc`!**).
- **PyTorch `FP16` Weights (32 MiB — UPGRADED in `v1.37.0`!):** **20.72% (1.26×)** (**+2.95 pp** over `libbsc`, **+9.36 pp** over `Zstd -19`) @ **7.23 GB/s C / 23.69 GB/s D** (`turbo` **20.71% [`+0.16 pp`!] @ 9.44 GB/s C / 23.98 GB/s D** — **`77×` C / `180×` D faster than `libbsc`!**).
- **3D `float32` Scientific Field (32 MiB):** **58.74%** (**+47.09 pp** over `libbsc`, **+50.38 pp** over `Zstd -19`) @ **9.46 GB/s C / 21.54 GB/s D** (`turbo` **58.71% @ 13.48 C / 20.74 GB/s D** — **+10.08 pp** turbo jump!).
- **ML `float32` Neural Weights (32 MiB):** **27.23%** (**+6.46 pp** over `libbsc`, **+10.69 pp** over `Zstd -19`) @ **9.88 GB/s C / 24.68 GB/s D** (`turbo` **27.18% @ 12.44 C / 30.85 GB/s D** — **+16.06 pp** turbo jump, `1.74× LZ4` D!).
- **`float64` Orbital Trajectory (32 MiB — UPGRADED in `v1.24.0` w/ `ALP-F64`!):** **`93.27% (14.85× — jumped +26.55 pp from 66.72%!)`** (`turbo` @ **12.56 GB/s C / 14.16 GB/s D**; `high` **93.10% @ 12.71 / 14.90 GB/s** — **+48.40 pp** over `libbsc`, **+50.42 pp** over `Zstd -19`!).
- **16-bit 44.1 kHz Stereo Audio (32 MiB WAV):** **46.58%** (**+0.73 pp OVER dedicated `FLAC -8`**, **+34.40 pp** over `libbsc`) @ **652 MB/s C (`7.6×` FLAC!) / 5.33 GB/s D (`7.6×` FLAC!)**; `fast` hits **45.64% @ 1.15 GB/s C / 6.17 GB/s D (`8.8×` FLAC!)**.
- **24-bit 96 kHz Studio Audio (32 MiB WAV):** **38.42%** (`arch-max`) / **38.41%** (`high`, **+0.30 pp OVER dedicated `FLAC -8`**, **+36.05 pp** over `libbsc`) @ **940 MB/s C (`7.7×` FLAC!) / 7.86 GB/s D (`13.0×` FLAC!)**; `fast` hits **37.52% @ 1.65 GB/s C / 9.46 GB/s D (`15.7×` FLAC!)**.

<p align="center">
  <img src="assets/charts/scientific_and_audio.png" alt="Zero-Schema LLM BF16/FP16 & Scientific Float Tensors + ALP + Lossless PCM Audio: STRATOS v1.24.0 vs FLAC -8, libbsc, Zstd, and LZ4" width="100%" />
</p>

### 6. Zero-Schema Columnar Text AST v2 (`COL_TEXT_AST` — NDJSON & CSV/TSV, Upgraded in `v1.19.0`!)

Structured text logs (multi-schema Kubernetes/OpenTelemetry NDJSON, application event streams) and delimited tables (CSV/TSV/Pipe/Semicolon) dominate cloud observability and data engineering, yet general-purpose compressors treat them as flat byte streams while columnar formats like Parquet require an offline ETL schema. Without a single flag or schema hint, STRATOS `v1.19.0` automatically activates **`COL_TEXT_AST` v2** ([`src/coltext.blood`](src/coltext.blood) — multi-template up to 8 JSON key skeletons + quote-aware CSV/TSV + `0xFF` verbatim escape stream + **10 bijective per-column semantic codecs**: `CONST`, `DICT`, `INT_D1`, `UINT16_BIN`, `HEX_PACK`, **`ISO_TS`** [Hinnant Gregorian calendar delta w/ day-cache], **`DECIMAL`** [exact fixed-scale signed prices/latencies/GPS], **`IPV4`** [bare & `ip-` dashed octets], **`PFX_INT` + 16-plane UUID**, and `STR_PFX` + fixed-chunk zero-copy parallel decode):

- **Production NDJSON (`ndjson_logs.jsonl`, 67.9 MB):** **`92.56% (13.44×, 0.595 bpb!)`** across `fast` (**7.87 / 40.89 GB/s**), `balanced` (**8.17 / 41.33 GB/s**), `high` (**92.47% @ 7.92 / 41.82 GB/s**), `arch-fast` (**8.50 / 28.10 GB/s**), and `arch-max` (**8.64 GB/s C / 41.22 GB/s D** — **`+4.29 pp > Zstd -19` at `97×` C & `1.24×` D, and `+1.34 pp > libbsc` at `31×` C & `69.4×` D!**).
- **Heterogeneous 4-Schema K8s/OTel NDJSON (`k8s_mixed_logs.jsonl`, 32 MiB w/ nested JSON & escaped quotes):** **`92.83% (13.94×)` @ 7.63 GB/s C / 28.01 GB/s D** (`fast`), **`arch-max` 19.81 GB/s D** (`turbo` **51.26 GB/s D!**) — **`+10.25 pp > Zstd -3`**, **`+4.19 pp > Zstd -19` at `153×` C & `1.59×` D**, and **`+2.48 pp > libbsc` at `18×` C & `38×` D**!
- **CRLF CSV E-Commerce Table (`ecommerce_orders.csv`, 32 MiB w/ ISO-8601 UTC timestamps, decimals, SKUs & quoted notes):** **`87.66% (8.11×)` @ 4.95 GB/s C / 18.71 GB/s D** (`fast`), `high` **20.10 GB/s D**, **`arch-max` 15.24 GB/s D** (`turbo` **45.42 GB/s D!**) — **`+13.74 pp > Zstd -3`**, **`+8.63 pp > Zstd -19` at `85×` C & `1.35×` D**, and **`+4.36 pp > libbsc` at `17×` C & `40×` D**!

<p align="center">
  <img src="assets/charts/columnar_text.png" alt="Zero-Schema Columnar Text AST v2 (COL_TEXT_AST): STRATOS v1.19.0 vs libbsc, Zstd -19, Zstd -3, and LZ4 on NDJSON and CSV" width="100%" />
</p>

### 7. Zero-Schema Lossless 8-Bit RGB/RGBA Images (`IMG8_V3` / `IMG8_AST`) & Genomic FASTQ/FASTA (`DNA_AST`) — NEW in `v1.17.0`!

Uncompressed 8-bit RGB/RGBA images (PPM/BMP/TGA/raw rasters) and sequencing bioinformatics files (Illumina/PacBio FASTQ & wrapped reference FASTA) usually demand dedicated image codecs (`WebP-LL`, `PNG`, `JPEG-LS`, `QOI`) or domain-specific genomics archivers. Without a single flag or schema hint, STRATOS `v1.17.0` automatically activates its 14th pure-Blood module ([`src/imgbio.blood`](src/imgbio.blood), `0` `unsafe`): **`IMG8_V3` / `IMG8_AST`** (Sub-Green color decorrelation + wrap-free signed `i8` LOCO-I MED + 12-bucket causal 2D residual-error energy `e2d` + 2D neighbor-sign contexts + large-jump-gated 64-slot adaptive-tree RGBA pixel cache + 16-strip parallel carryless range coding, plus full bounded-RAM `CStream` pipe propagation!) and **`DNA_AST`** (columnar-delta tokenized `@` headers + 2-bit packed `ACGT` bases + sparse `N`/lowercase-mask runs + **Bucketed Order-1 `FSE10` Phred quality coding** + fixed-512 KiB-chunk zero-copy parallel decode):

- **4K Natural Photo (`photo_4k_rgb.ppm`, real `3840 × 2400` RGB, 27.6 MB):** `arch-max` **`81.89% (5.52×)` @ 899 C / 917 D MB/s** (`arch-fast` **`81.64%` @ 1.07 / 1.21 GB/s**; bounded-RAM `stdin|stdout` pipe **`81.80%`**!) — **beating Google `WebP-LL` (`79.95%` @ 11.2 / 99.9 MB/s) by `+1.94 pp` at `80–96×` C & `9.2–12.1×` D**, beating `PNG -9` (`70.63%`) by **`+11.26 pp`**, beating `JPEG-LS` (`65.51%`) by **`+16.38 pp`**, and even `turbo` (**`74.68%` @ `6.54 / 7.38 GB/s`**) beats `libbsc -b4`, `PNG -9`, `Zstd -19`, `JPEG-LS`, and `QOI` all at once!
- **32-Bit RGBA UI/Charts Screenshot (`ui_dashboard_rgba.bmp`, real `2560 × 3200` BGRA, 32.8 MB):** `arch-max` **`90.90% (10.99×)` @ 1.69 / 1.45 GB/s** (`arch-fast` **`90.72%` @ 1.77 / 1.88 GB/s**; `fast` **`86.76%` @ 4.04 / 7.15 GB/s**; `turbo` **`83.16%` @ 7.01 / 9.24 GB/s**) — **beating Google `WebP-LL` (`90.62%` @ 16.1 / 152.6 MB/s) by `+0.28 pp` at `105–110×` C & `9.5–12.3×` D**, `libbsc -b4` (`90.43%`), `Zstd -19` (`88.64%`), `PNG -9` (`87.83%`), and `QOI` (`82.30%`)!
- **WGS Illumina Sequencing Reads (`illumina_reads.fastq`, 33.6 MB, 91K 150-bp reads):** `fast` **`88.41% (8.63×)` @ 3.26 GB/s C / 8.07 GB/s D** (`arch-max` **`88.42%` @ 3.05 / 7.47 GB/s**) — **beating `libbsc -b4` (`87.76%` @ 411 / 629 MB/s) by `+0.66 pp` at `7.9×` C & `12.8×` D** and **`Zstd -19` (`85.24%` @ 44.5 MB/s C) by `+3.18 pp` at `73×` C**!
- **Soft-Masked Human-Chromosome FASTA (`genome_chr.fasta`, 34.0 MB, 80-col wrapped):** `fast` **`76.05% (4.18×)` @ 2.41 GB/s C / 11.33 GB/s D** (`arch-max` **`76.05%` @ 2.27 / 9.26 GB/s**) — **beating `libbsc -b4` (`74.85%` @ 200 / 322 MB/s) by `+1.20 pp` at `12.0×` C & `35.2×` D** and **`Zstd -19` (`72.45%` @ 32.6 MB/s C) by `+3.60 pp` at `74×` C & `1.12×` D**!

<p align="center">
  <img src="assets/charts/images_and_genomics.png" alt="Zero-Schema 8-Bit RGB/RGBA Images (IMG8_V3) and Genomic FASTQ/FASTA (DNA_AST): STRATOS v1.17.0 vs WebP-LL, PNG -9, QOI, libbsc, Zstd -19, and LZ4" width="100%" />
</p>

### 8. Zero-Schema 3D LiDAR / PLY Point Clouds & Multi-Channel Clinical / Seismic Sensors (`SPATIAL_AST`) — NEW in `v1.20.0`!

3D point clouds (ASPRS LAS aerial LiDAR, KITTI autonomous-driving Velodyne `XYZI` `float32` clouds, Binary Little-Endian PLY 3D mesh scans) and multi-channel high-rate time-series (12-lead clinical ECG `i16`, 3-component broadband geophysical seismic `i32`) completely defeat byte-stream compressors (`LZ4` gets `<3%` on KITTI/ECG/seismic; `Zstd -19` & `libbsc` stall at `7–58%`). Without a single flag or schema hint, STRATOS `v1.20.0` automatically activates its **15th pure-Blood module** ([`src/spatial.blood`](src/spatial.blood), `0` `unsafe`, `0` warnings, `0` advice): exact headered LAS 1.0–1.4 & Binary LE PLY parsers + apples-to-apples multi-channel interleaved `f32` (`XYZI`) and per-channel bipolar AC signed `i16`/`i32` detectors (with stream-level `SpatialHint` phase propagation across multi-block `Engine.compress` and bounded-RAM `CStream` pipes!), exact 1-instruction `LZCNT` bit-cost per-field predictor selection (`Raw`/`D1`/`D2`/`D3`/4-tap `Q12` integer `LPC-4`/order-preserving `XOR`), monotonic `HUF`/`FSE10`/`ZRLE` byte-plane coding, and zero-copy uniform parallel decode:

- **Aerial LiDAR (`lidar_aerial.las`, 34.0 MB ASPRS LAS 1.2, 1M × 34B pts):** **`79.12% (4.79×)` @ 5.79 / 13.02 GB/s** (`fast` `79.11%`; `turbo` **`78.99% @ 11.56 / 31.25 GB/s`!**) — **beating `Zstd -19` (`53.16%`) by `+25.96 pp` at `73×` C & `1.65×–3.96×` D, and `libbsc -b4` (`41.69%`) by `+37.43 pp` at `33×` C & `40×` D!**
- **Autonomous-Driving LiDAR (`kitti_velodyne_xyzi.bin`, 33.6 MB 64-beam `4×f32 XYZI`):** **`43.05% (1.76×)` @ 6.58 / 20.16 GB/s** (`fast` `43.04% @ 6.27 / 20.17 GB/s`; `turbo` **`42.93% @ 7.29 / 27.56 GB/s`!**) — **beating `libbsc -b4` (`9.35%`) by `+33.70 pp` at `52×` C & `183×` D, and `Zstd -19` (`7.38%`) by `+35.67 pp` at `53×` C & `1.42×` D!**
- **3D Mesh Scan (`mesh_scan_3d.ply`, 32.4 MB Binary LE PLY `xyz+nxnynz+rgb`, 1.2M × 27B):** **`62.77% (2.69×)` @ 5.82 / 15.74 GB/s** (`fast` `62.76%`; `turbo` **`62.69% @ 9.73 / 26.15 GB/s`!**) — **beating `Zstd -19` (`35.56%`) by `+27.21 pp` at `53×` C & `1.59×–2.64×` D, and `libbsc -b4` (`30.69%`) by `+32.08 pp` at `43×` C & `119×` D!**
- **12-Lead Clinical ECG (`ecg_12lead_i16.bin`, 33.6 MB signed `12×i16`):** **`66.40% (2.98×)` @ 3.60 / 14.93 GB/s** (`fast` **`66.38% @ 4.20 / 17.56 GB/s`**; `turbo` **`66.38% @ 8.65 / 21.81 GB/s`!**) — **beating `libbsc -b4` (`58.03%`) by `+8.37 pp` at `23–48×` C & `42–52×` D, and `Zstd -19` (`41.76%`) by `+24.64 pp` at `74×` C & `2.68×` D!**
- **3-Component Broadband Seismic (`seismic_3comp_i32.bin`, 33.6 MB `3×i32`):** **`75.35% (4.06×)` @ 6.36 / 15.99 GB/s** (`fast` **`75.33% @ 6.71 / 16.17 GB/s`**; `turbo` **`75.33% @ 8.48 / 25.02 GB/s`!**) — **beating `libbsc -b4` (`47.43%`) by `+27.92 pp` at `39×` C & `90–139×` D, and `Zstd -19` (`46.48%`) by `+28.87 pp` at `120×` C & `2.19–3.40×` D!**

<p align="center">
  <img src="assets/charts/spatial_and_sensors.png" alt="Zero-Schema 3D LiDAR/PLY Point Clouds and Multi-Channel Clinical ECG/Seismic AST (SPATIAL_AST): STRATOS v1.20.0 vs libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 9. Modality-Aware Seekable Multi-File Directory Archive (`stratos pack` / `list` / `unpack` — `STPK` v1, NEW in `v1.21.0`!)

Traditional `tar | zstd` / `tar | libbsc` pipelines destroy file boundaries, mix unrelated data modalities inside every block (preventing specialized transforms from firing), and force you to decompress gigabytes just to extract a single file. STRATOS `v1.21.0` introduces its **16th pure-Blood module** ([`src/archive.blood`](src/archive.blood), `0` `unsafe`, `0` warnings, `0` advice): **`STPK` v1**, a bounded-RAM, 32-core pooled-wave, path-traversal-hardened multi-file directory archiver built directly on `STR5` + `STSK`! Small code/config files (`< 32 KiB`) are solid-grouped by extension for cross-file LZ/BWT context, while large/structured/media/binary/pre-compressed files start cleanly on dedicated `STR5` frame boundaries with per-file `Img8Hint`/`SpatialHint` propagation — giving **100% AST activation AND `O(1)` single-file random extraction (`--only`) via OS `pread`**!

On a **249.77 MB, 28-file real-world mixed engineering directory** spanning 9 modalities (16 Pure-Blood source files, Markdown docs, 33.5 MB CRLF CSV, 33.6 MB 4-schema K8s JSON, 27.6 MB 4K RGB photo, 33.6 MB 16-bit WAV audio, 34.0 MB ASPRS LAS LiDAR, 33.6 MB 12-lead ECG, 33.6 MB LLM `BF16` weights, 7.8 MB Clang `RV64GC` ELF, and 10.5 MB pre-compressed ZIP):

- **`STPK-arch-max`:** **`67.30% (3.06×, 81.69 MB)` @ `570 MB/s` Pack (`438 ms`) / `1.47 GB/s` Verify** — **`+17.47 pp` (`43.6 MB`!) SMALLER than `tar | Zstd -19` (`49.83%`, `125.3 MB`, `2,016 ms`) at `4.6×` faster packing**, and **`+12.98 pp` (`32.4 MB`!) SMALLER than `tar | libbsc -b4` (`54.32%`, `114.1 MB`, `811 ms`) at `1.85×` faster packing & `2.61×` faster verify!**
- **`STPK-fast`:** **`66.37% (2.97×, 83.99 MB)` @ `1,093 MB/s` Pack (`229 ms`!) / `2.28 GB/s` Verify (`109 ms`) / `1.59 GB/s` Disk Unpack** — **`8.8×` faster packing & `41.3 MB` smaller than `tar | Zstd -19`**!
- **`STPK-turbo`:** **`58.59% (2.41×, 103.4 MB)` @ `1,378 MB/s` Pack (`181 ms`!) / `2.17 GB/s` Verify** — even `turbo` beats BOTH `tar | libbsc -b4` (`+4.27 pp`) AND `tar | Zstd -19` (`+8.76 pp`)!
- **Instant `O(1)` Random Access (`pread`):** `stratos list` reads only the 48B trailer + manifest in **`0.31 ms`**; `stratos unpack --only mixed_project_bench/src/core.blood` decodes **`1/492` frames in `1.20 ms`** (vs scanning 250 MB in `tar | zstd`!); extracting the 33.5 MB CSV takes **`16.95–18.53 ms`** (`4/51` or `64/492` frames) with full per-file `hash64` verification!

<p align="center">
  <img src="assets/charts/multifile_archive.png" alt="STRATOS v1.21.0 STPK Modality-Aware Seekable Multi-File Directory Archive vs tar+LZ4, tar+Zstd, and tar+libbsc" width="100%" />
</p>

### 10. Zero-Schema SQLite 3 Databases (`SQLITE_AST` w/ Exact ALP-F64) & WebAssembly Binaries (`WASM_AST`) — NEW in `v1.22.0`!

SQLite 3 databases (`.sqlite`/`.db`/`.gpkg` — ubiquitous in mobile apps, edge analytics, browsers, and embedded systems) store row-oriented B-tree pages mixing headers, varints, big-endian integers, IEEE-754 floats, and strings, while WebAssembly binaries (`.wasm`) interleave stack opcodes with LEB128 local indices, call targets, memory offsets, and constants. Without a single flag or schema hint, STRATOS `v1.22.0` automatically activates its **17th pure-Blood module** ([`src/appfmt.blood`](src/appfmt.blood), `0` `unsafe`, `0` warnings, `0` advice): **`SQLITE_AST`** (`DC_TF_SQLITE = 18`, `ARCH_TF_SQLITE = 15` — exact SQLite 3 `0x0D` leaf B-tree page columnarization with deterministic pointer-array omission, `CONST`/`DICT+LZ`/`INT` (`FOR`/`D1`/`D2`/`D1-Step`), **SIGMOD-2024 exact bit-identical `ALP-F64`** decimal scaling with sparse bit-exact exception patching for `-0.0`/`NaN`/irrational floats, order-preserving `F64`, and stream-level `SqliteHint` propagation across `Engine`, `CStream` pipes, and `STPK`!) and **`WASM_AST`** (`DC_TF_WASM = 19`, `ARCH_TF_WASM = 16` — bijective Code-Section 9-stream instruction/operand splitter with canonical function-size omission, per-function verbatim fallback for unknown future opcodes, parallel per-stream `DC5` coding, and an `ARCH-MAX` per-stream `DC5-HIGH` vs. `BWT+QLFC` race!):

- **E-Commerce Orders SQLite DB (`analytics_orders.sqlite`, 31.0 MB, 340K rows, 11 cols):** **`91.74% (12.10×, 2.56 MB)`** across `high` (`2.24 / 2.96 GB/s`), `arch-fast` (`2.17 / 3.18 GB/s`), `arch-max` (`2.18 / 3.09 GB/s`), and bounded-RAM `stdin|stdout` pipes (`fast` **`91.47% @ 2.49 / 3.35 GB/s`**, `turbo` **`90.93% @ 3.98 / 4.30 GB/s`**) — **`+12.07 pp` (`2.46×` smaller!) than `libbsc -b4` (`79.67%`) at `10–18×` C & `5.0–7.0×` D, and `+18.17 pp` (`3.20×` smaller!) than `Zstd -19` (`73.57%`) at `40–72×` C!**
- **IoT Sensor Telemetry SQLite DB (`telemetry_ticks.sqlite`, 30.2 MB, 560K rows, 8 cols):** **`90.83% (10.90×, 2.77 MB)`** across `high` (`2.03 / 2.47 GB/s`), `arch-fast` (`1.96 / 2.59 GB/s`), and `arch-max` (`1.99 / 2.67 GB/s`; `turbo` **`90.28% @ 2.25 / 2.41 GB/s`**) — **`+15.01 pp` (`2.64×` smaller!) than `libbsc -b4` (`75.82%`) at `9.5–11×` C & `5.0×` D, and `+23.27 pp` (`3.54×` smaller!) than `Zstd -19` (`67.56%`) at `31–35×` C!**
- **Real Linked WebAssembly Binary (`zstd_lz4_wasm32.wasm`, 658.8 KB Clang 22.1.8 + `wasm-ld`, 712 funcs):** `arch-max` **`79.09% (4.78×, 137.7 KB)` @ `12.6 / 193.7 MB/s`** and `high` **`78.95% (4.75×)` @ `15.1 / 468.0 MB/s`** (**`+2.37 pp` over `Zstd -19` `76.72%` at `1.4–1.7×` faster C, and `+4.45 pp` over `libbsc -b4` `74.64%` at `4.9–11.7×` faster D!**), while `fast` / `arch-fast` hit **`75.69% (4.11×)` @ `367–375 / 500–541 MB/s`** (**beating `Zstd -3` by `+3.87 pp` AND beating `libbsc -b4` by `+1.05 pp` at `14×` C / `13×` D!**).

<p align="center">
  <img src="assets/charts/sqlite_and_wasm.png" alt="Zero-Schema SQLite 3 Databases (SQLITE_AST + ALP-F64) and Linked WebAssembly Binaries (WASM_AST): STRATOS v1.22.0 vs libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 11. Zero-Schema SIGMOD-2024 `ALP-F64`/`ALP-F32` NumPy (`.npy`) & Apache Arrow IPC / Feather v2 (`ARROW_AST`) — NEW in `v1.24.0`!

Financial market ticks, GPS tracks, weather/IoT sensor tensors stored in **NumPy `.npy` (v1.0/v2.0/v3.0)** or raw binary float arrays, and **Apache Arrow IPC / Feather v2** columnar interchange files (`.arrow` / `.feather` / IPC streams) are the backbone of modern Python, DuckDB, Polars, and PyArrow analytics — yet byte-stream codecs (`LZ4`, `Zstd -19`, `libbsc`) AND even **official PyArrow Native ZSTD** compress them poorly because decimal floats scatter across IEEE-754 mantissa bits and Arrow buffers interleave validity bitmaps, offsets, integers, floats, and strings. Without a single flag or schema hint, STRATOS `v1.24.0` activates:

- **Exact Bit-Identical SIGMOD-2024 `ALP-F64` / `ALP-F32` (`pmode = 4`) + Zero-Schema `.npy` v1.0–v3.0 (`src/media.blood`):** Preserves `.npy` headers verbatim across `Engine`, bounded-RAM `CStream` pipes, and `STPK` archives; picks exact per-channel signed decimal scales (`10^0..10^14` for `f64`, `10^0..10^6` for `f32`, plus `*10^f` for round lots) with hardware exact `/` (zero double-rounding exceptions) and sparse bit-exact exception patching for sub-penny ticks, `-0.0`, `±Inf`, and arbitrary `NaN` payloads; encodes integers via 4-quarter strided `LZCNT`-cost `FOR`/`D1`/`D2`/`D1-Step` + `FSE10`/`HUF` with zero regression on continuous scientific/LLM floats (`sci_f32`/`ml_bf16`/`ml_fp16` unchanged, while `sci_f64_traj.bin` leaps **`66.72% → 93.27%` / `14.85×`**!):
  - **L1 Financial Market Ticks (`market_ticks_f64.npy`, 32 MB `f64[1M,4]` w/ sub-penny exceptions & round lots):** **`93.41% (15.18×)` @ `6.88 / 7.38 GB/s`** (`turbo` `93.28%`, verified byte-exact + `numpy.load`) — **beating `libbsc -b4` (`92.72%`) by `+0.69 pp` at `15.3×` C & `9.3×` D, and `Zstd -19` (`90.79%`) by `+2.62 pp` at `121×` C!**
  - **Headerless GPS Tracks (`gps_tracks_f64.bin`, 32 MB raw `f64[1M,4]` w/ `NaN`/`-0.0`):** **`94.84% (19.36×)` @ `6.74 / 7.38 GB/s`** — **`+13.90 pp` (`3.70×` smaller!) than `libbsc -b4` (`80.94%`) at `29×` C & `20×` D, and `+17.26 pp` (`4.34×` smaller!) than `Zstd -19` (`77.58%`)!**
  - **Weather Sensors (`weather_sensors_f32.npy`, 32 MB `f32[2M,4]`):** **`90.21% (10.21×)` @ `5.23 / 5.27 GB/s`** (**within `0.02 pp` of the exact `90.23%` Shannon H0 limit!**) — **`+1.65 pp` over `libbsc -b4` (`88.56%`) at `20×` C & `10×` D, and `+4.27 pp` over `Zstd -19` (`85.94%`)!**
- **Zero-Schema Apache Arrow IPC / Feather v2 (`ARROW_AST`, `DC_TF_ARROW = 20` / `ARCH_TF_ARROW = 17` in `src/appfmt.blood` + streaming `STPK` RecordBatch framing in `src/archive.blood`):** Strictly bounds-checked FlatBuffer Schema & RecordBatch parser preserves all FlatBuffer metadata, non-zero inter-buffer alignment padding, EOS, and Footer bytes 100% verbatim while applying typed per-column codecs (`Int`/`Date`/`Time`/`Timestamp`/`Duration` -> `FOR`/`D1`/`D2`/`D1-Step`, `Float64`/`Float32` -> exact `ALP`, `Utf8`/`Binary` -> fused `ARROW_STR_DICT` or `D1` lengths + `Turbo-LZ`), decoded via zero-allocation bounded-RAM `wave_flat` + 32-thread parallel DDR5 copy blast:
  - **Official PyArrow 27.0 Feather v2 (`analytics_events.arrow`, 44.4 MB, 16 RecordBatches, 524K rows, 9 cols w/ nulls):** **`90.32% (10.33×, 4.30 MB)` @ `7.78 GB/s` C / `8.67 GB/s` D** (`turbo` `90.25% @ 8.33 / 8.42 GB/s`, verified byte-exact + `pyarrow.ipc.open_file` + `STSK` seek; `STPK` packs 108.4 MB `.npy`+`.arrow` dir to **`91.20%` / `11.36×`!**) — **`+20.58 pp` (`3.13×` smaller!) than official PyArrow Native ZSTD (`69.74%`) at `4.5×` faster C, `+11.89 pp` (`2.23×` smaller!) than `Zstd -19` (`78.43%`) at `95×` C, and `+14.79 pp` over `libbsc -b4` (`75.53%`)!**

<p align="center">
  <img src="assets/charts/alp_npy_and_arrow.png" alt="Zero-Schema SIGMOD-2024 ALP-F64/F32 NumPy (.npy) and Apache Arrow IPC (ARROW_AST): STRATOS v1.24.0 vs PyArrow ZSTD, libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 12. Zero-Schema Integer NumPy (`.npy`) & Protocol Buffers (`PROTO_AST`) + Faster Archival Decode — NEW in `v1.25.0`!

Binary Protobuf wire streams (OpenTelemetry spans, Kafka/BigQuery `writeDelimitedTo` logs, gRPC HTTP/2 market feeds) and integer NumPy arrays (`<i8`/`<u8`/`<i4`/`<u4`/`<i2`/`<u2`/`|u1`) dominate cloud telemetry, ML feature stores, and robotics — yet byte-stream compressors (`LZ4`, `Zstd -19`, `libbsc`) cannot see message templates, nested sub-messages, varint column deltas, or embedded IEEE-754 decimal floats. Without a single `.proto` file or dtype flag, STRATOS `v1.25.0` adds its **18th pure-Blood module** ([`src/proto.blood`](src/proto.blood), `0` `unsafe`, `0` warnings) and expands [`src/spatial.blood`](src/spatial.blood) with zero-schema integer `.npy` (`SP_FT_I64` + `numpy.save()` v1.0–v3.0 parser):

- **Zero-Schema Protocol Buffers Wire Stream AST (`PROTO_AST`, `DC_TF_PROTO = 21` / `ARCH_TF_PROTO = 18`):** Auto-detects all three standard wire framings (`writeDelimitedTo` canonical varint32, gRPC 5-byte `0x00 + BE32`, and `LE32`) with `< 10^-30` false-positive probability; discovers up to 64 unique tags and 64 multi-schema message templates (optional/repeated fields); performs **1-level recursive nested sub-message columnarization** (e.g., nested `google.protobuf.Timestamp`); applies `sql_encode_i64_col` + un-zigzag to varints, SIGMOD-2024 exact `ALP-F64`/`ALP-F32` to `double`/`float`, and L1-hot `PROTO_STR_DICT` to strings; snaps `STR5` & `STPK` frames to exact message boundaries for full 32-core parallel decode; and cleanly falls back to generic LZ/BWT on any non-canonical varint:
  - **OpenTelemetry Spans (`otlp_spans.pb`, 33.6 MB, 330K varint32 spans w/ nested `Timestamp` & optional error fields):** **`93.71% (15.89×)` @ `3.31 / 4.12 GB/s`** (`high` `3.45 / 4.01 GB/s`, `arch-max` `93.61% @ 2.39 / 4.01 GB/s`) — **`+4.12 pp` (`1.66×` smaller!) than `libbsc -b4` (`89.59%`) at `7.4×` C / `6.2×` D, and `+6.91 pp` (`2.10×` smaller!) than `Zstd -19` (`86.80%`) at `65×` C!**
  - **gRPC L1 Market Feed (`grpc_market_feed.pb`, 33.6 MB, 453K 5B-framed msgs w/ `double` prices & `float` imbalance):** **`89.73% (9.74×)` @ `4.31 / 4.69 GB/s`** (`turbo` `89.51% @ 4.55 / 5.00 GB/s`) — **`+3.22 pp` (`1.31×` smaller!) than `libbsc -b4` (`86.51%`) at `14.8×` C / `9.1×` D, and `+5.26 pp` (`1.51×` smaller!) than `Zstd -19` (`84.47%`) at `82×` C!**
- **Zero-Schema Integer NumPy `.npy` (`SPATIAL_AST` `kind = 6` + `SP_FT_I64 = 5`):** Preserves `.npy` v1.0–v3.0 headers verbatim across `Engine`, `CStream` pipes, and `STPK` (131.1 MB `.npy`+`.pb` dir packs at **`1.20 GB/s` / `109.6 ms`** to **`85.49%` / `6.89×`**, with `29.7 ms` `O(1)` `--only` single-file extraction & bit-exact `numpy.load()` readback!):
  - **64-bit Event Tensors (`events_i64.npy`, 32 MB `<i8[1M,4]`):** **`85.84% (7.06×)` @ `5.41 / 5.53 GB/s`** — **`+9.83 pp` (`1.69×` smaller!) than `Zstd -19` (`76.01%`) at `118×` C, and `+14.28 pp` (`2.01×` smaller!) than `libbsc -b4` (`71.56%`)!**
  - **16-bit Sensor / Depth Tensors (`depth_u16.npy`, 32 MB `<u2[4M,4]`):** **`72.21% (3.60×)` @ `4.72 / 9.72 GB/s`** (`turbo` **`72.01% @ 6.08 / 11.64 GB/s`**) — **`+30.25 pp` (`2.09×` smaller!) than `Zstd -19` (`41.96%`) at `98×` C!**
- **Archival Decode Speedup & Monotonic Dictionaries:** Zero-alloc fused `pre_thist` in `FASTDEC_V2`, zero-trap 64B-buffered 8-way InvBWT, and BWT-free multi-frame `MED16_V3` lift `arch-fast` decode across the board (**Silesia `2.56 GB/s` [+5.2%]**, **Source `2.84 GB/s`**, **Telemetry `7.27 GB/s`**, **Arrow IPC `9.04–9.39 GB/s`**), while monotonic `COL_TEXT_AST` + Dict selection ensures adding a dictionary never regresses structured frames!

<p align="center">
  <img src="assets/charts/proto_and_int_npy.png" alt="Zero-Schema Integer NumPy (.npy) and Protocol Buffers (PROTO_AST): STRATOS v1.25.0 vs libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 13. Zero-Schema MessagePack & RFC 8949 CBOR (`MSGPACK_AST`) + Astronomical NASA FITS 16-Bit (`MED16_HDR`) & Record-Aligned Unix Pipes — NEW in `v1.26.0`!

Binary JSON record streams (Fluentd / Kubernetes / Redis **MessagePack** `.msgpack` and IoT / CoAP / blockchain **RFC 8742 / 8949 CBOR** `.cbor`) and astronomical observatory CCD rasters (**NASA FITS 4.0 16-bit** `.fits` and 16-bit PGM P5) defeat byte-stream compressors because nested binary maps scatter numeric deltas and IEEE-754 floats across records, while signed/offset FITS 16-bit pixels wrap around `0x8000` (`BZERO = 32768`). Without a single flag or schema definition, STRATOS `v1.26.0` adds its **19th pure-Blood module** ([`src/msgpack.blood`](src/msgpack.blood), `1,746` LOC, `0` `unsafe`, `0` warnings) and expands `MED16_V2`/`MED16_V3` + bounded-RAM `CStream` pipes:

- **Zero-Schema MessagePack & CBOR Binary Record AST (`MSGPACK_AST`, `DC_TF_MSGPACK = 22` / `ARCH_TF_MSGPACK = 19`):** Auto-detects concatenated MessagePack maps, MessagePack arrays of maps, RFC 8742 CBOR map sequences, and CBOR definite/indefinite (`0x9F ... 0xFF`) arrays of maps (`~1 ns` 1-instruction reject on ASCII!). Uses single-pass `O(1)` positional slot parsing, strict canonical shortest-encoding verification (clean generic fallback on non-canonical encodings -> 100% bijectivity!), 1-level nested map flattening (zero recursion on decode!), raw wire key preservation (string AND compact CBOR integer keys!), consecutive-window SIGMOD-2024 `ALP-F64`/`ALP-F32` (eliminating periodic strided-sampling aliasing!), `sql_encode_i64_col`, and L1-hot `STR_DICT`:
  - **Fluentd / K8s Logs (`fluentd_logs.msgpack`, 32.0 MB, 209K official `msgpack` maps w/ nested `meta`):** **`98.27% (57.75×)` @ `2.64 GB/s` C / `6.11 GB/s` D** (`turbo` `97.86% [46.70×] @ 2.59 / 6.15 GB/s`, `arch-max` `98.17% [54.62×]`, **live bounded-RAM `stdin|stdout` pipe `98.27%` EXACT!**) — **`5.40×` smaller than `Zstd -19` (`90.65%`) at `64.9×` faster C, and `4.51×` smaller than `libbsc -b4` (`92.19%`) at `4.77×` C / `7.34×` D!**
  - **IoT Smart-Grid Telemetry (`iot_telemetry.cbor`, 32.0 MB, 246K official `cbor2` RFC 8742 maps w/ nested `loc`):** **`98.44% (64.03×)` @ `2.55 GB/s` C / `5.68 GB/s` D** (`turbo` `97.65% [42.57×] @ 2.57 / 5.86 GB/s`, `arch-max` `98.23% [56.50×]`, **live `stdin|stdout` pipe `98.44%` EXACT!**) — **`4.82×` smaller than `Zstd -19` (`92.47%`) at `73.4×` faster C, and `3.09×` smaller than `libbsc -b4` (`95.18%`) at `4.89×` C / `5.88×` D!**
- **Zero-Schema NASA FITS 4.0 16-Bit & PGM P5 (`MED16_HDR` + `u8x64` SIMD `xor80` Unbiasing):** Auto-parses FITS `SIMPLE=T`, `BITPIX=16`, `NAXIS ∈ {2,3}`, `END` (`2880 × k` ASCII headers + zero-pad tails) and PGM P5 16-bit rasters across one-shot files, `STPK` archives, AND unknown-length `stdin|stdout` pipes; applies `u8x64` SIMD `^ 0x80` high-byte unbiasing so both signed (`BZERO=0`) and unsigned (`BZERO=32768`) 16-bit astronomical rasters become continuous `[0..65535]` intensities:
  - **4K Observatory CCD (`jwst_ccd_16b.fits`, 33.56 MB NASA FITS 4.0 `4096×4096`, `BZERO=32768`):** `arch-max` **`63.42% (2.73×)` @ `733 / 758 MB/s`** (`arch-fast` `63.27%`), `fast`/`turbo`/`high` **`61.33% (2.59×)` @ `4.87–4.90 / 4.96–5.07 GB/s`** (**live `stdin|stdout` pipe `61.33%` EXACT!**) — **`+21.15 to +23.24 pp` over `Zstd -19` (`40.18%`) at `12–81×` faster C, and `+34.64 pp` over `Zstd -3` (`26.69%`) while compressing `1.40×` FASTER!**
- **Record/Row-Aligned Bounded-RAM Live Unix Pipes (`CStream`) & `STPK`:** `CStream` now snaps staged blocks onto exact Protobuf, MessagePack, CBOR, and FITS row boundaries inside `<4 MiB` RAM — lifting live `stdin|stdout` pipes on `otlp_spans.pb` (`81.54% → 93.70%`), `jwst_ccd_16b.fits` (`50.76% → 61.33%`), `fluentd_logs.msgpack` (`98.27%`), and `iot_telemetry.cbor` (`98.44%`), while `STPK` packs the 97.56 MB directory to **`85.49% (6.89×)` @ `1.02 GB/s` pack / `2.18 GB/s` verify / `20.7 ms` `O(1)` `--only` extraction**!

<p align="center">
  <img src="assets/charts/msgpack_cbor_fits.png" alt="Zero-Schema MessagePack & CBOR (MSGPACK_AST) and NASA FITS 4.0 16-Bit (MED16_HDR): STRATOS v1.26.0 vs libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 14. Zero-Schema POSIX `.tar` Modality-Aware Stream Splitter & MongoDB BSON (`BSON_AST`) — NEW in `v1.28.0`!

Every day, millions of gigabytes of backups, container layers, and datasets flow through legacy POSIX `.tar` streams (`tar cf - project/ | zstd`) and MongoDB `mongodump` / WiredTiger `.bson` streams. Traditional compressors treat `.tar` as one blind byte blob — forcing CSVs, 4K images, WAV audio, LiDAR clouds, SQLite DBs, Protobufs, and BSON dumps through generic LZ/BWT — while MongoDB's 12-byte `ObjectId`s, embedded sub-documents, and typed fields scatter across flat records. Without a single flag, schema file, or wire-format change, STRATOS `v1.28.0` adds its **20th pure-Blood module** ([`src/bson.blood`](src/bson.blood), `1,265` LOC, `0` `unsafe`, `0` warnings, `0` advice) and a zero-schema POSIX `ustar`/GNU/V7 `.tar` modality-aware stream splitter across both one-shot files and live bounded-RAM `stdin|stdout` pipes:

- **Zero-Schema POSIX `.tar` Modality Splitter (`tar_plan_frames` + `CStream.process_tar_stage` — 0 Wire-Format Changes!):** Solid-groups tar headers, small files, and homogeneous generic files (executables, XML, source code — keeping **zero regressions** on Silesia's `mozilla` [`68.61% @ 349 MB/s`], `samba` [`81.64%`], and `xml` [`93.00%`] tarballs!), while automatically isolating every modality-specialized embedded file (`CSV`, `NDJSON`, `PPM`/`BMP`/`TGA`, `WAV`/`PCM`, `LAS`/`PLY`, `SQLite 3`, `WASM`, `Arrow IPC`, `NumPy .npy`, `FITS`, `Protobuf`, `MsgPack`, `CBOR`, `BSON`, fixed-stride telemetry, and `>=4 MiB` pre-compressed blobs) onto clean `STR5` frame boundaries with per-file `FileHints` and full 32-core parallel variable-frame decode:
  - **Real Mixed Project Tarball (`mixed_project.tar`, 230.0 MB, 29 real files across 9 modalities, 100% bit-exact `.tar` verified w/ Python `tarfile`):**
    - `arch-max`: **`82.70% (5.78×, 39.79 MB!) @ 625 C / 1,368 D MB/s`** (`arch-fast` **`82.62% [5.75×] @ 1.29 / 1.99 GB/s`**) — **`+17.10 pp` (`39.3 MB` / `1.99×` smaller!) than `Zstd -19` (`65.60%`, `79.12 MB`) at `5.76×` C, and `+14.95 pp` (`34.4 MB` / `1.86×` smaller!) than `libbsc -b4` (`67.75%`, `74.18 MB`) at `1.74×–3.60×` C / `2.31×–3.35×` D!**
    - `fast`: **`82.11% (5.59×, 41.15 MB!) @ 2.06 / 4.73 GB/s`** (**live bounded-RAM `<4 MiB` `stdin|stdout` pipe `82.10%` EXACT!**), `high` **`82.33% @ 666 / 4,375 MB/s`**, and even `turbo` (**`77.31% [4.41×] @ 3.27 / 5.22 GB/s`**) crushes `libbsc -b4` by `+9.56 pp` & `Zstd -19` by `+11.71 pp`!
- **Zero-Schema MongoDB BSON 1.1 AST (`BSON_AST`, `DC_TF_BSON = 23` / `ARCH_TF_BSON = 20`):** Single-pass `O(1)` positional-slot columnarizer covering ALL 19 BSON 1.1 element types with 100% bijectivity, 1-level nested embedded document (`0x03`) flattening with zero-recursion in-place `doc_size` patching, **3-part 12-byte MongoDB `ObjectId` (`0x07`) decomposition** (`4B BE ts` -> `sql_encode_i64_col`, `5B mid` -> 6B `CONST` / 5-plane `FSE10`, `3B BE cnt` -> `D1-Step`), SIGMOD-2024 `ALP-F64`, and L1-hot `STR_DICT`:
  - **MongoDB Event Stream (`mongodb_events.bson`, 33.6 MB, 119,934 official `pymongo` docs w/ `ObjectId` + nested `meta`):** **`98.58% (70.20×, 478 KB!) @ 2.81–3.04 GB/s C / 6.13–6.53 GB/s D`** across `fast`/`high`/`arch-fast`/`arch-max` (`turbo` `98.27% [57.95×] @ 2.93 / 6.22 GB/s`, **live `stdin|stdout` pipe `98.57%` EXACT & verified w/ `pymongo bson.decode_all()`!**) — **`4.49×` smaller than `Zstd -19` (`93.61%`, `2.14 MB`) at `68–73×` faster C, and `2.86×` smaller than `libbsc -b4` (`95.93%`, `1.37 MB`) at `3.3–3.6×` C / `4.5–4.8×` D!**
- **1 MiB Frame Unification Bonus:** Unifying `PROTO_AST`, `MSGPACK_AST`, and `BSON_AST` to `1 MiB` record-aligned frames simultaneously lifted standalone `ARCH-MAX` ratios & speeds across `otlp_spans.pb` (`93.61% → 93.71% @ 2.91 / 3.42 GB/s`), `fluentd_logs.msgpack` (`98.17% → 98.27% @ 2.33 / 5.98 GB/s`), and `iot_telemetry.cbor` (`98.23% → 98.44% @ 2.31 / 5.06 GB/s`)!

<p align="center">
  <img src="assets/charts/tar_and_bson.png" alt="Zero-Schema POSIX .tar Modality Splitter and MongoDB BSON (BSON_AST): STRATOS v1.28.0 vs libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 15. Zero-Schema Apache Avro OCF (`AVRO_AST`) & Network Packet Captures PCAP/PCAPNG (`PCAP_AST`) — NEW in `v1.29.0`!

Streaming data lakes (Kafka/Spark/Hadoop **Apache Avro 1.11.1 Object Container Files** `.avro`) and observability/security wire traces (**`libpcap`** `.pcap` & **Wireshark `PCAPNG`** `.pcapng`) are massive real-world workloads where flat compressors miss embedded schemas, sync markers, repeated Ethernet/IPv4/IPv6/TCP/UDP flow tuples, sequential TCP sequence numbers, and recomputable RFC 1071 checksums. Without a single flag, schema file, or external dependency, STRATOS `v1.29.0` adds its **21st pure-Blood module** ([`src/avropcap.blood`](src/avropcap.blood), `2,366` LOC, `0` `unsafe`, `0` warnings, `0` advice):

- **Zero-Schema Apache Avro 1.11.1 OCF AST (`AVRO_AST`, `DC_TF_AVRO = 24` / `ARCH_TF_AVRO = 21`):** Reads the `"Obj\x01"` OCF metadata map (`"avro.schema"` + `"avro.codec" == "null"`, cleanly bypassing pre-compressed `"deflate"`/`"snappy"`/`"zstandard"` OCFs) and 16-byte `sync_marker`, recursively flattens embedded JSON schemas (primitives, `logicalType` wrappers, `enum`, `fixed(N)`, named refs, arbitrary-depth nested `record`s, and both nullable union branch orders `["null", T]` / `[T, "null"]`), enforces canonical shortest zigzag LEB128 varints (clean generic fallback on non-canonical encodings -> 100% bijectivity!), elides repeated 16B sync markers, and routes each flattened leaf column to `sql_encode_i64_col`, SIGMOD-2024 `ALP-F64`/`ALP-F32`, or L1-hot `STR_DICT` across `~1 MiB` block-aligned frames (`Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, and `STPK`):
  - **Official `fastavro` Kafka Event OCF (`kafka_events.avro`, 27.5 MB, 245K nested records w/ unions, `fixed(16)` UUIDs & `double`s, verified bit-exact + `fastavro.reader`):** `fast`/`high`/`arch-fast`/`arch-max` **`94.72% (18.95×, 1.45 MB!) @ 1.85–2.01 GB/s C / 3.38–3.67 GB/s D`** (`turbo` `94.11% [16.97×] @ 1.86 / 3.46 GB/s`, **live `stdin|stdout` pipe `94.72%` EXACT!**) — **`5.28×` smaller than official `fastavro zstandard` (`72.14%`, `7.66 MB` @ `22.6 MB/s`) at `89×` faster C, `3.71×` smaller than `Zstd -19` (`80.45%`, `5.38 MB`) at `44×` C, and `2.56×` smaller than `libbsc` (`86.47%`) at `7.1×` C / `8.7×` D!**
- **Zero-Schema Network Packet Capture AST (`PCAP_AST`, `DC_TF_PCAP = 25` / `ARCH_TF_PCAP = 22`):** Auto-detects classic `libpcap` (`LE`/`BE` µs & ns) AND Wireshark `PCAPNG` (`SHB` + `IDB` + `EPB`) with a `~2 ns` fast-reject on non-PCAP headers; collapses 29B Eth+IPv4+L4 AND 54B Eth+IPv6+L4 tuples into a 1-byte L1-hot 256-entry Flow Dictionary; delta-predicts per-flow `ip_id`, `tcp_seq`, `tcp_ack`, `tcp_win`, and 12-byte TCP Timestamps (`01 01 08 0A tsval tsecr`); **deterministically elides valid RFC 1071 IPv4/TCP/UDP checksums** with a 1-byte exception flag + 2-byte override stream for corrupted/zero/offloaded checksums (100% mathematically bit-exact!); groups payloads contiguously by `flow_id` for cross-packet LZ compression; and escapes non-IP/VLAN/ARP/PCAPNG non-EPB blocks verbatim:
  - **Datacenter IPv4 Capture (`datacenter_tcp.pcap`, 33.6 MB, 257K TCP/UDP/ARP pkts w/ real RFC checksums + 1% bad checksums):** `fast`/`high`/`arch-fast`/`arch-max` **`95.61% (22.78×, 1.47 MB!) @ 2.14–2.32 GB/s C / 4.70–5.06 GB/s D`** (`turbo` `89.93% @ 2.68 / 5.68 GB/s`, **live pipe `95.61%` EXACT!**) — **`3.17×` smaller than `Zstd -19` (`86.08%`, `+9.53 pp`) at `65×` C & `3.21×` smaller than `libbsc` (`85.89%`, `+9.72 pp`) at `7.0×` C / `10.4×` D!**
  - **Enterprise IPv4+IPv6 Capture (`enterprise_mix.pcapng`, 33.6 MB, 205K Wireshark EPB pkts):** `fast`/`high`/`arch-fast`/`arch-max` **`98.18% (54.95×, 611 KB!) @ 2.17–2.31 GB/s C / 6.03–6.30 GB/s D`** (`turbo` `94.42% @ 2.34 / 6.35 GB/s`, **live pipe `98.18%` EXACT!**) — **`4.22×` smaller than `Zstd -19` (`92.32%`, `+5.86 pp`) at `57×` C & `4.28×` smaller than `libbsc` (`92.22%`, `+5.96 pp`) at `3.6×` C / `7.1×` D!**
  - **`STPK` 94.62 MB 3-File Directory (`avro_pcap/`):** Packs to **`95.78% (23.68×, 4.00 MB)` in `103.5 ms` (`914 MB/s`)**, verifies in `47.8 ms`, and `O(1)` `--only` extracts `kafka_events.avro` in `23.2 ms`!

<p align="center">
  <img src="assets/charts/avro_and_pcap.png" alt="Zero-Schema Apache Avro OCF (AVRO_AST) and Network Captures PCAP/PCAPNG (PCAP_AST): STRATOS v1.29.0 vs official fastavro zstd/deflate, libbsc, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 16. Zero-Schema Uncompressed Apache Parquet (`PARQUET_AST`) & Binary 3D STL Meshes (`STL_AST`) — NEW in `v1.30.0`!

Uncompressed analytics tables (**Apache Parquet** `PAR1 ... PAR1` — both `PLAIN` and PyArrow's default `RLE_DICTIONARY` encodings!) and CAD / 3D-printing / aerospace meshes (**Binary 3D STL** `.stl`) are ubiquitous across data lakes and engineering pipelines, yet flat compressors (`LZ4`, `Zstd -19`, `libbsc`) — AND even **official PyArrow 27.0's own `ZSTD-19` codec** — leave massive redundancy on the table across decimal floats, bit-packed dictionary index runs, shared manifold mesh vertices, and triangle face normals. Without a single flag, schema file, or external dependency, STRATOS `v1.30.0` adds its **22nd pure-Blood module** ([`src/parqstl.blood`](src/parqstl.blood), `2,177` LOC, `0` `unsafe`, `0` warnings, `0` advice):

- **Zero-Schema Uncompressed Apache Parquet AST (`PARQUET_AST`, `DC_TF_PARQUET = 26` / `ARCH_TF_PARQUET = 23`):** Strictly bounds-checked forward Thrift Compact Protocol `PageHeader` parser (`DATA_PAGE` v1, `DICTIONARY_PAGE`, `DATA_PAGE_V2`), preserving every `PageHeader`, CRC, Statistics, `rep`/`def` level stream, and `FileMetaData` footer 100% verbatim while automatically bypassing already-compressed Parquet files (`clen != ulen` or `v2.is_compressed`). Routes `PLAIN` `INT64`/`DOUBLE` to `ALP-F64` / `sql_encode_i64_col` / `FLT_AST`, `PLAIN` `INT32`/`FLOAT` to `ALP-F32` / `sql_encode_i64_col` / `FLT_AST`, `PLAIN` `BYTE_ARRAY` to L1-hot `STR_DICT` or `D1` lengths + `DC5-Fast`/`Turbo`, AND **bijectively unpacks canonical Hybrid RLE/Bit-Packed `RLE_DICTIONARY` index streams (`1 <= bw <= 24`)** (down to every trailing padding bit!) into `sql_encode_i64_col` / byte-aligned `DC5` across `~1 MiB` page-aligned frames (`Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, and `STPK`) with reused `DcEncWs`/`DcDecWs` workspaces:
  - **Official PyArrow 27.0 `PLAIN` Parquet (`analytics_plain.parquet`, 62.2 MB, 524,288 rows, 11 cols, 4 RGs, verified bit-exact + `pyarrow.parquet.read_table`):** `fast`/`high`/`arch-fast`/`arch-max` **`93.75% (16.00×, 3.88 MB!) @ 5.20–5.76 GB/s C / 5.20–6.01 GB/s D`** (`turbo` `88.99% @ 6.20 / 6.61 GB/s`, **live `stdin|stdout` pipe `93.74%` EXACT!**) — **`1.84×` smaller than `Parquet ZSTD-def` (`88.49%`, `7.16 MB`) at `8.8×` C, `1.53×` smaller than `Parquet ZSTD-19` (`90.44%`, `5.94 MB`) at `655×` C, `1.50×` smaller than `Zstd -19` (`90.64%`) at `47×` C, and `1.44×` smaller than `libbsc -b4` (`91.00%`) at `13.2×` C / `6.7×` D!**
  - **Official PyArrow 27.0 DEFAULT `RLE_DICTIONARY` Parquet (`analytics_dict.parquet`, 16.4 MB, 524,288 rows, 11 cols, verified bit-exact + `pyarrow.parquet.read_table`):** `fast`/`high`/`arch-fast`/`arch-max` **`76.23% (4.21×, 3.90 MB!) @ 1.21–1.23 GB/s C / 2.28–2.51 GB/s D`** (`turbo` `73.48% @ 1.31 / 2.63 GB/s`, **live `arch-fast` pipe `76.26%` EXACT!**) — **`+21.76 pp` (`1.91×` smaller!) than `Parquet ZSTD-def` (`54.47%`), `+20.83 pp` (`1.88×` smaller!) than `Parquet ZSTD-19` (`55.40%`) at `138×` C, `+19.85 pp` (`1.83×` smaller!) than `Zstd -19` (`56.38%`), and `+24.13 pp` (`2.01×` smaller!) than `libbsc -b4` (`52.10%`)!**
- **Zero-Schema Binary 3D STL Mesh AST (`STL_AST`, `DC_TF_STL = 27` / `ARCH_TF_STL = 24`):** Exact `84 + n_tri * 50 == total_len` + pipe-safe finite-float/vertex-sharing detector; L1/L2-hot 4,096-vertex ring + 2-way 8,192-slot hash cache collapsing ~83% of manifold shared vertices into ultra-compact `DC5` codes; integer `ORD-D1`/`ORD-D2`/`XOR` unique-vertex coding; **100% Pure-Integer Deterministic Geometric Face-Normal Predictor (`stl_predict_normal_int` — pure `i64`/`u64` cross product + `stl_isqrt_u64` + integer ratio-to-`f32`, ZERO floating-point ops / ZERO cross-platform FMA variance across x86-64/ARM64/Linux/macOS/Windows!)** + `±127` ULP residual coding + coplanar repeat RLE + 2-phase fallback + `sql_encode_i64_col` on `attr u16`:
  - **Watertight CAD/Turbine Mesh (`cad_turbine_mesh.stl`, 33.4 MB, 668,166 triangles):** `fast`/`high`/`arch-fast`/`arch-max` **`91.23% (11.41×, 2.93 MB!) @ 5.91–6.19 GB/s C / 6.66–7.38 GB/s D`** (`turbo` `90.69% [10.74×] @ 6.57 / 7.61 GB/s`, **live `stdin|stdout` pipe `91.26%` EXACT!**) — **`+26.19 pp` (`3.99×` smaller!) than `Zstd -19` (`65.04%`, `11.68 MB`) at `75×` C & `+32.61 pp` (`4.72×` smaller!) than `libbsc -b4` (`58.62%`, `13.82 MB`) at `32.4×` C / `16.0×` D!**
  - **`STPK` 111.96 MB 3-File Directory (`parquet_stl/`):** Packs to **`90.43% (10.45×, 10.71 MB)` in `86.9 ms` (`1,288 MB/s`)**, verifies in `44.5 ms`, and `O(1)` `--only` extracts `parquet_stl/analytics_dict.parquet` in `17.6 ms` (`13/95` frames, verified with `pyarrow.parquet.read_table`)!

<p align="center">
  <img src="assets/charts/parquet_and_stl.png" alt="Zero-Schema Apache Parquet (PARQUET_AST) and Binary 3D STL Meshes (STL_AST): STRATOS v1.30.0 vs official PyArrow ZSTD-19/ZSTD-def, libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 17. Zero-Schema Bioinformatics VCF (`VCF_AST`) & SAM Alignments (`SAM_AST`) — NEW in `v1.32.0`!

Human cohort variant calls (**VCFv4.x** `.vcf`) and whole-genome sequencing alignments (**SAM v1.6** `.sam`) generate petabytes across clinical and population genomics — typically forcing pipelines into heavyweight format conversions (`BCF`/`BAM`/`CRAM` + external FASTA references) because plain `gzip`/`bgzip`, `Zstd -19`, and `libbsc` miss cross-sample genotype/depth/Phred-likelihood structure, VCF-spec `INFO` summary sums, mate-pair duplication, and read-to-read overlapping sequence consensus. Without a single flag, schema file, or external reference genome, STRATOS `v1.32.0` adds its **23rd pure-Blood module** ([`src/biotab.blood`](src/biotab.blood), `3,179` LOC, `0` `unsafe`, `0` warnings, `0` advice):

- **Zero-Schema Bioinformatics VCFv4.x AST (`VCF_AST`, `DC_TF_VCF = 28` / `ARCH_TF_VCF = 25`):** `< 5 ns` headered (`##fileformat=VCFv` + `#CHROM` — supporting BOTH multi-sample AND 8-column sites-only VCFs!) and headerless continuation detector; preserves all `##` meta-information and `#CHROM` header lines verbatim; splits on `\n` into `~1.25 MiB` 32-core parallel frames (`Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, `STPK`). Columnarizes `CHROM`, `POS` (`D1`), `ID` (`.` / `rs<u64>` `D1` / raw), `REF`, `ALT`, `QUAL` (fixed-dp), `FILTER`, `FORMAT`, and the full `R × S` sample matrix — combining frame-adaptive Phred slopes `(k_het, k_hom, k_het2, cap99)`, exact `GQ = min(99, second_PL)` & `DP - (AD0 + AD1)` zero-residual elision, separated hom/het Escape-255 zigzag residual streams, 1-code `./.:0,0:0:.:0,0,0` collapse, generic non-`std5` cell & verbatim row/cell escapes, PLUS **causal VCF-spec `INFO` `AC=`/`AN=`/`DP=`/`AF=` prediction derived from the decoded sample matrix** (beating the independent-column Shannon entropy limit!):
  - **16-Sample Cohort VCFv4.2 (`cohort_variants.vcf`, 33.6 MB, 65,628 variants × 16 samples w/ mixed `FORMAT`, phased `|`, missing & indels):** `fast`/`high`/`arch-fast`/`arch-max` **`91.11% (11.25×, 2.99 MB!) @ 1.80–2.01 GB/s C / 2.61–2.85 GB/s D`** (`turbo` `90.63% [10.67×] @ 1.96 / 2.52 GB/s`, **live `stdin|stdout` pipe `91.12%` EXACT!**) — **`+1.79 pp` (`1.20×` smaller!) than `libbsc -b4` (`89.32%`, `3.59 MB`) at `16.4×` C / `5.9×` D, `+7.36 pp` (`1.83×` smaller!) than `Zstd -19` (`83.75%`, `5.46 MB`) at `42×` C, and `+14.05 pp` (`2.58×` smaller!) than `gzip/bgzip-6` (`77.06%`, `7.71 MB`)!**
- **Zero-Schema Bioinformatics SAM v1.x AST (`SAM_AST`, `DC_TF_SAM = 29` / `ARCH_TF_SAM = 26`):** `< 5 ns` headered (`@HD\t` / `@SQ\tSN:`) & headerless detector; preserves `@` headers verbatim; adds **SAM v1.6 Causal `(POS, PNEXT)` Mate-Pair Dedup** (recovering `mate2.QNAME == mate1.QNAME` & `mate2.TLEN == -mate1.TLEN` in 1 bit / 0 payload bytes!), strand-folded median `PNEXT` residual, **Zero-Reference 4 KiB L1D-Hot Causal Sliding-Window Consensus `SEQ` Codec** (2-bit saturating majority ring + sparse mismatch deltas + 2-bit packed novel bases -> CRAM-class ~0.15 bits/base with ZERO external reference FASTA!), chunked read-aligned Bucketed Order-1 `FSE10` Phred `QUAL`, and multi-template optional `TAGS` (`XX:T:VAL`):
  - **Coordinate-Sorted WGS Paired-End SAM v1.6 (`aligned_reads.sam`, 33.6 MB, 79,748 150-bp reads w/ SNPs, indels, soft-clips & optional tags):** `fast`/`high`/`arch-fast`/`arch-max` **`97.89% (47.38×, 709 KB!) @ 2.40–2.46 GB/s C / 3.63–3.74 GB/s D`** (`turbo` `97.57% [41.17×] @ 2.52 / 3.71 GB/s`, **live `stdin|stdout` pipe `97.78%` EXACT!**) — **`+3.73 pp` (`2.77×` smaller!) than `libbsc -b4` (`94.16%`, `1.96 MB`) at `15.7×` C / `6.9×` D, `+4.40 pp` (`3.08×` smaller!) than `Zstd -19` (`93.49%`, `2.19 MB`) at `51×` C, and `+5.93 pp` (`3.81×` smaller!) than `gzip/bgzip-6` (`91.96%`, `2.70 MB`)!**
  - **`STPK` 67.20 MB 2-File Genomics Directory (`corpora/bio/`):** Packs to **`94.22% (17.30×, 3.88 MB)` in `78.0 ms` (`862 MB/s`)**, verifies in `48.0 ms`, and `O(1)` `--only` extracts `aligned_reads.sam` in `26.0 ms` (`65/130` frames)!

<p align="center">
  <img src="assets/charts/bio_vcf_sam.png" alt="Zero-Schema Bioinformatics VCF (VCF_AST) and SAM Alignments (SAM_AST): STRATOS v1.32.0 vs libbsc -b4, Zstd -19, gzip/bgzip-6, Zstd -3, and LZ4" width="100%" />
</p>

### 18. Zero-Schema Geospatial Vector GIS (`GEOJSON_AST` & `SHP_AST`) + Uncompressed 8/16-Bit TIFF / GeoTIFF & Grayscale `IMG8` — NEW in `v1.34.0`!

Geospatial vector maps (**RFC 7946 GeoJSON** `.geojson` / `.geojsonl` and **ESRI Shapefiles** `.shp`) and uncompressed Earth-observation / elevation rasters (**8-bit Panchromatic Satellite & 16-bit Terrain DEM GeoTIFFs** `.tif`/`.tiff`, plus 8-bit `PGM P5` & grayscale `TGA`) are massive GIS/mapping workloads where flat byte compressors (`LZ4`, `Zstd -19`, `libbsc`) miss 2D/3D spatial vertex continuity, closing polygon rings, deterministic bounding boxes, IEEE-754 coordinate scaling, and 2D grayscale image gradients (while `TIFF-Deflate`/`TIFF-LZW` collapse on 8/16-bit satellite & DEM pixels). Without a single flag, schema file, or external dependency, STRATOS `v1.34.0` adds its **24th pure-Blood module** ([`src/geotab.blood`](src/geotab.blood), `2,176` LOC, `0` `unsafe`, `0` warnings, `0` advice) and extends [`src/imgbio.blood`](src/imgbio.blood) & [`src/ast.blood`](src/ast.blood) with zero-schema LE/BE uncompressed 8/16-bit TIFF/GeoTIFF (supporting both front AND trailing IFDs, including bounded-RAM split-head+tail planning in `STPK`!):

- **Zero-Schema RFC 7946 GeoJSON AST (`GEOJSON_AST`, `DC_TF_GEOJSON = 30` / `ARCH_TF_GEOJSON = 27`):** `< 5 ns` `FeatureCollection`/`Feature`/`GeoJSONSeq` detector; `\n`/feature-aligned 32T parallel framing (`Engine`, live bounded-RAM `CStream` pipes, `.tar` splitter, `STPK`); 100% bijective text-skeleton (`0x01` coordinate-run marker + `0x02` literal escape) + 2D/3D coordinate-run extractor handling BOTH fixed-dp (`%.6f`) AND minimal/stripped-dp (`json.dumps`/GDAL); 1-bit Polygon ring closing-vertex elision; spatial anchor `D1` + per-run adaptive `D1` / `D2` linear extrapolation / `PARALLELOGRAM` (`k == 4` building footprints); and auto-optimal residual coding:
  - **OSM Roads & Building Footprints (`osm_roads_buildings.geojson`, 33.6 MB):** `arch-max` **`95.56% (22.51×, 1.49 MB!) @ 1.25 / 2.61 GB/s`** (`arch-fast` `95.23% @ 1.06 / 2.52 GB/s`; `high` `94.98% @ 278 / 5,617 MB/s`; `fast` **`94.04% [16.78×, 2.00 MB] @ 5.41 / 5.91 GB/s`**, `turbo` **`94.02% @ 5.43 / 5.89 GB/s`**, **live pipe `94.04%` EXACT!**) — **`2.71×` smaller than `Zstd -19` (`87.96%`, `4.04 MB`) at `25–107×` C & `2.73×` smaller than `libbsc -b4` (`87.88%`, `4.07 MB`) at `12–52×` C!**
- **Zero-Schema ESRI Shapefile `.shp` AST (`SHP_AST`, `DC_TF_SHP = 31` / `ARCH_TF_SHP = 28`):** `< 5 ns` binary `.shp` detector (`BE32(0) == 9994`, `LE32(28) == 1000`); verbatim 100B header preservation; `Point`/`PolyLine`/`Polygon`/`MultiPoint` + verbatim escape for Null/Z/M records; `rec_num` `D1`; **1-bit deterministic `bbox` elision** (w/ bit-exact 32B override stream); **SIGMOD-2024 exact bit-identical `ALP-F64` (`10^0..10^9`)** (100.0000% exact on `gis_roads.shp`!) + sparse exceptions + `ORD-F64` fallback + per-part `D1`/`D2`/`PARA`:
  - **GIS Road Network Shapefile (`gis_roads.shp`, 33.6 MB):** `arch-max`/`arch-fast` **`93.11% (14.51×, 2.31 MB!) @ 3.05–3.12 / 5.01–5.28 GB/s`** (`fast`/`high` **`93.09% [14.48×, 2.32 MB] @ 3.32–3.33 / 6.66–6.74 GB/s`**, `turbo` **`93.00% @ 3.22 / 6.64 GB/s`**, **live pipe `93.08%` EXACT!**) — **`+20.88 pp` (`4.03×` smaller!) than `libbsc -b4` (`72.23%`, `9.32 MB`) at `38–41×` C & `+28.24 pp` (`5.10×` smaller!) than `Zstd -19` (`64.87%`, `11.79 MB`) at `52–55×` C!**
- **Zero-Schema Uncompressed 8/16-Bit TIFF / GeoTIFF & Grayscale `IMG8` (`PGM P5` / `TGA-8` / `TIFF` LE & BE):** Preserves all TIFF headers, GeoKeys, and trailing IFDs 100% verbatim while routing 8-bit grayscale rasters through JPEG-LS bias-corrected MED + 16-bucket 2D gradient `IMG8_V3` (`arch-max`/`arch-fast`) / 4-bucket `IMG8_FAST` (`turbo`/`fast`/`high`) and 16-bit LE/BE GeoTIFFs through `MED16_V3`/`MED16_V2`:
  - **8-Bit Panchromatic Satellite GeoTIFF (`satellite_pan_8b.tif`, 31.7 MB, `5632 × 5632`):** `arch-max` **`63.47% (2.74×, 11.59 MB!) @ 829 / 852 MB/s`** (`arch-fast` `63.39% @ 846 / 867 MB/s`; `fast` **`60.22% @ 2.04 / 2.53 GB/s`**) — **beats `WebP-LL` (`62.33%` @ `4.4 MB/s` C, which drops GeoKeys!) by `+1.14 pp` at `188×` C, `libbsc -b4` (`61.84%`) at `15.6×` C, `PNG -9` (`59.43%`) by `+4.04 pp`, `Zstd -19` (`47.83%`) by `+15.64 pp`, and `TIFF-Deflate` (`31.19%`) by `+32.28 pp`!**
  - **16-Bit Terrain Elevation DEM GeoTIFF (`terrain_dem_16b.tif`, 33.6 MB, `4096 × 4096` LE):** `arch-max` **`74.15% (3.87×, 8.67 MB!) @ 985 / 968 MB/s`** (`arch-fast` `73.91% @ 944 / 943 MB/s`; `fast`/`high`/`turbo` **`68.57% [3.18×] @ 5.76–6.20 / 5.46–5.69 GB/s`**) — **beats `libbsc -b4` (`64.10%`) by `+10.05 pp` (`1.39×` smaller @ `17.6×` C), `PNG -9` (`59.18%`) by `+14.97 pp` (`1.58×` smaller @ `52×` C), `Zstd -19` (`34.92%`) by `+39.23 pp` (`2.52×` smaller!), and `TIFF-Deflate` (`13.43%`) by `+60.72 pp`!**
  - **`STPK` 132.38 MB 4-File GIS Directory (`corpora/geo/`):** Packs to **`81.82% (5.50×, 24.06 MB)` in `202.8 ms` (`653 MB/s`)**, verifies in `138.2 ms`, and unpacks all 4 files SHA-256 bit-exact in `162.1 ms`!

<p align="center">
  <img src="assets/charts/geo_and_geotiff.png" alt="Zero-Schema Geospatial GIS (GeoJSON & ESRI Shapefile) and 8/16-Bit GeoTIFF: STRATOS v1.34.0 vs WebP-LL, PNG -9, TIFF-Deflate, libbsc -b4, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 19. Zero-Schema HuggingFace `.safetensors` AI/LLM Checkpoints (`SAFETENSORS_AST`) & Scientific NetCDF-3 Grids (`NETCDF_AST`) — NEW in `v1.35.0`!

Modern AI model checkpoints (**HuggingFace `.safetensors`** mixing `BF16` weights, `FP8 E4M3`/`INT8` quantized MLPs, `F32` LayerNorm/RoPE/block-scales, `F16` vision heads, and `I64`/`I32` vocab/router tensors) and Earth-science / climate datasets (**Unidata NetCDF-3 Classic `CDF\x01` & 64-Bit Offset `CDF\x02`** 2D/3D spatial-temporal grids) defeat generic LZ/BWT compressors (and even standard `NetCDF4 shuffle+zlib-6`) because heterogeneous tensor dtypes, exponent-vs-mantissa planes, and 3D `(time, lat, lon)` correlations are invisible to flat byte streams. Without a single flag, schema file, or external dependency, STRATOS `v1.35.0` adds its **25th pure-Blood module** ([`src/mlsci.blood`](src/mlsci.blood), `3,663` LOC, `0` `unsafe`, `0` warnings, `0` advice):

- **Zero-Schema HuggingFace `.safetensors` AST (`SAFETENSORS_AST`, `DC_TF_SAFETENSORS = 32` / `ARCH_TF_SAFETENSORS = 29`):** Strictly bounds-checked JSON tensor-table parser (`u64_le hdr_len`, supports `"__metadata__"`, unsorted keys, non-zero alignment gaps, unknown dtypes verbatim, exact `prod(shape)*eb` & non-overlapping check, plus unknown-length `stdin|stdout` pipes!) planning `~1 MiB` element-aligned frames (`Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, and `STPK`). Routes all 15 official dtypes: zero-trap 4×-unrolled SWAR `BF16` split/merge (`rot1` 8-bit `exp` + `exp == 0` zero-split mantissa + flat-mantissa raw short-circuit), exact 5-bit `F16` exponent + tight 11-bit mantissa bit-pack, direct 4-stream `FSE10`/`HUF` on `F8_E4M3`/`F8_E5M2`/`I8`/`U8`, 8× `BOOL` bit-pack, monotonic `{ALP, exp24, ORD-D1}` on `F32`/`F64`, and `sql_encode_i64_col` on `I16..U64`:
  - **Mixed-Dtype 8-Layer LLM Checkpoint (`llm_transformer_mixed.safetensors`, 49.51 MB — BF16 + F32 + F16 + I64/I32/F64):** `turbo` **`34.31% (1.52×, 32.52 MB) @ 8.95 / 9.96 GB/s`** · `fast` **`34.31% @ 8.58 / 10.18 GB/s`** · `high`/`arch-max` **`34.32% @ 7.11–8.46 / 7.81–9.93 GB/s`** (live pipe **`34.35%` EXACT!**) — **beats `libbsc -b4 (MT)` (`32.78%`) by `+1.54 pp` at `40.9×` C / `30.1×` D, `Zstd -19` (`23.33%`) by `+10.99 pp` at `75×` C, `Zstd -3` (`22.49%`) by `+11.83 pp` while compressing FASTER, and `LZ4` (`0.77%`) by `+33.55 pp`!**
  - **FP8 E4M3 / INT8 Quantized LLM Checkpoint (`llm_fp8_quantized.safetensors`, 34.15 MB):** `high` **`24.39% (1.32×, 25.82 MB) @ 6.82 / 14.18 GB/s`** · `turbo` **`24.39% @ 8.36 / 13.58 GB/s`** · `fast` **`24.39% @ 6.86 / 13.05 GB/s`** (live pipe **`24.39%` EXACT!**) — **beats `libbsc -b4 (MT)` (`22.14%`) by `+2.25 pp` at `44.4×` C / `51.6×` D and `Zstd -19` (`20.71%`) by `+3.68 pp` at `89×` C AND `1.58×` D!**
- **Zero-Schema Unidata NetCDF-3 Classic & 64-Bit Offset AST (`NETCDF_AST`, `DC_TF_NETCDF = 33` / `ARCH_TF_NETCDF = 30`):** Strict zero-schema `CDF\x01` (32-bit offsets) & `CDF\x02` (64-bit offsets) parser preserving headers and exact 4-byte padding verbatim across row-aligned fixed slabs and multi-record (`R = 2..8`) frames (`Engine`, `CStream` pipes, `.tar`, `STPK`). Combines 2D spatial MED in integer space (`ord_f32_be`, `ord_f64_be`, `i16_be`, `i32_be`), **exact bit-identical SIGMOD-2024 `ALP-F64 + 2D-MED`**, parallel archival **`MED16_V3`** on 2D `NC_SHORT` grids, and **3D spatial-temporal de-interleaving (`NC_ITEM_REC_BLOCK`: auto-selecting `{2D-MED, T1, 3D-TMED}` across consecutive hourly records)**:
  - **ERA5 3D Hourly Climate Grid (`era5_climate_grid.nc`, 37.80 MB `CDF\x01`, 48 unlimited records × `181×360`):** `arch-max`/`arch-fast` **`62.18% (2.64×, 14.29 MB!) @ 2.78 / 2.55–2.62 GB/s`** · `fast`/`high` **`61.69% @ 2.69–2.74 / 3.37–3.43 GB/s`** · `turbo` **`60.70% @ 4.87 / 3.51 GB/s`** (live pipe **`59.59%` EXACT!**) — **crushes official `NetCDF4 shuffle+zlib-6` (`53.33%`, `17.64 MB` @ `97M` C) by `+8.85 pp` (`1.23×` smaller @ `28.6×` C!), `libbsc -b4` (`39.76%`) by `+22.42 pp` (`1.59×` smaller!), and `Zstd -19` (`34.53%`) by `+27.65 pp` (`1.73×` smaller!)**
  - **Ocean Bathymetry 64-Bit Offset Grid (`ocean_bathymetry_64b.nc`, 37.78 MB `CDF\x02`, `2048×2048` + `1024×1024`):** `arch-max`/`arch-fast` **`63.23% (2.72×, 13.89 MB!) @ 2.30–2.35 / 1.47–2.06 GB/s`** · `fast`/`high` **`62.25% @ 4.78–4.87 / 5.85–5.89 GB/s`** · `turbo` **`62.07% @ 6.04 / 5.94 GB/s`** (live pipe **`62.19%` EXACT!**) — **crushes `libbsc -b4` (`47.76%`) by `+15.47 pp` (`1.42×` smaller!), official `NetCDF4 shuffle+zlib-6` (`44.65%`) by `+18.58 pp` (`1.51×` smaller @ `27–57×` C!), and `Zstd -19` (`38.43%`) by `+24.80 pp` (`1.67×` smaller!)**
  - **`STPK` 159.24 MB 4-File ML/Science Directory (`corpora/mlsci/`):** Packs to **`45.66% (1.84×, 86.53 MB)` in `142.8 ms` (`1,116 MB/s`)**, verifies in `103.2 ms` (`1,544 MB/s`), and `O(1)` `--only` extracts `era5_climate_grid.nc` in `32.1 ms` (`7/133` frames, all 4 SHA-256 bit-exact)!

<p align="center">
  <img src="assets/charts/mlsci_safetensors_netcdf.png" alt="Zero-Schema HuggingFace .safetensors AI/LLM Checkpoints (SAFETENSORS_AST) and Scientific NetCDF-3 Grids (NETCDF_AST): STRATOS v1.35.0 vs NetCDF4 shuffle+zlib-6, libbsc -b4, Zstd -19, Zstd -3, zlib-6, and LZ4" width="100%" />
</p>

### 20. Zero-Schema Plain-Text Server Logs / Syslog (`LOG_AST`) & Structured XML / GPX Markup (`XML_AST`) — NEW in `v1.36.0`!

Plain-text web access logs (**Apache/Nginx Combined & Common Log Format**), multi-template system/Kubernetes logs (**RFC 5424 / ISO-8601 / RFC 3164 BSD Syslog**), and structured **XML / GPX / KML** feeds remain among the largest day-to-day storage and observability streams in production — yet flat byte compressors (`LZ4`, `Zstd`, `gzip`, `libbsc`) leave `2×–5×` of compression on the table because timestamps, IPv4 addresses, URL paths, tag skeletons, numeric coordinates, and repeating text fields are interleaved line-by-line. Without a single flag, schema file, or external dependency, STRATOS `v1.36.0` adds its **26th pure-Blood module** ([`src/logxml.blood`](src/logxml.blood), `3,825` LOC, `0` `unsafe`, `0` warnings, `0` advice) featuring a unified **13-codec bijective column engine** (`CONST`, `DICT`, `DICT16`, `INT_D1`/`FOR`, `DECIMAL`, `IPV4` 4-plane + dict, `ISO_TS`, `CLF_TS`, `BSD_TS`, `HEX_PACK`, `PFX_INT`, `SUB_TPL` URL-path & variable-count word-dictionary coding, and `STR_PFX`) wired across `Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, and `STPK`:

- **Zero-Schema Server Access Logs & Multi-Template Syslog (`LOG_AST`, `DC_TF_LOG = 34` / `ARCH_TF_LOG = 31`):** `<5 ns` detector routing Apache/Nginx CLF into 9/12 global semantic columns (with URL path CLP sub-templating) and RFC 5424 / ISO-8601 / BSD Syslog into a global monotonic timestamp extractor + up to 64 automatic CLP templates × 32 variable columns + `0xFF` verbatim line escapes + exact `\n`/`\r\n`/no-NL preservation:
  - **Nginx/Apache Combined Access Log (`nginx_access.log`, 33.72 MB, 165,495 lines):** `arch-max`/`arch-fast` **`96.30% (27.06×, 1.25 MB!) @ 1.31 / 3.71–3.73 GB/s`** · `fast`/`high` **`96.06% (25.36×, 1.33 MB) @ 1.45–1.51 / 4.14–4.18 GB/s`** · `turbo` **`95.97% @ 1.45 / 4.06 GB/s`** (live pipe **`96.05%` EXACT!**) — **`+1.44 pp` (`1.39×` smaller!) than `libbsc -b4` (`94.86%`) at `3.9×` C / `4.2×` D, `+4.04 pp` (`2.09×` smaller!) than `Zstd -19` (`92.26%`) at `27×` C, `2.82×` smaller than `gzip/zlib-6`, & `3.44×` smaller than `Zstd -3`!**
  - **Kubernetes / RFC 5424 Syslog (`k8s_syslog.log`, 33.80 MB, 241,674 lines):** `arch-max`/`arch-fast` **`94.04% (16.78×, 2.01 MB!) @ 1.47–1.49 / 4.48–4.51 GB/s`** · `fast` **`93.87% (16.30×, 2.07 MB) @ 2.00 / 5.50 GB/s`** · `turbo` **`93.85% @ 2.16 / 5.55 GB/s`** (live pipe **`93.86%` EXACT!**) — **`+2.81 pp` (`1.47×` smaller!) than `libbsc -b4` (`91.23%`) at `6.2–8.4×` C / `6.2–7.6×` D, `+6.35 pp` (`2.07×` smaller!) than `Zstd -19` (`87.69%`) at `29–40×` C, & `2.79×` smaller than `gzip/zlib-6`!**
- **Zero-Schema Structured XML / GPX / KML Markup (`XML_AST`, `DC_TF_XML = 35` / `ARCH_TF_XML = 32`):** `<5 ns` structural tag-density & max-text-gap detector (automatically bypassing prose-heavy Wikipedia/HTML dumps like `enwik8` & `webster` with zero regression!) feeding a single-pass bijective XML event tokenizer (up to 196 tag shapes w/ `<tag ...>TEXT</tag>` leaf fusion, stack-based `CLOSE` elision, inline whitespace runs, `RAW_ESC` for comments/CDATA/PI/DOCTYPE) with `DC5`-compressed event skeleton and all attribute/leaf columns routed through the 13-codec column engine:
  - **GPX 1.1 GPS Tracks (`gps_tracks.gpx`, 33.69 MB, 17 tracks, `ElementTree`-verified):** `arch-max`/`arch-fast` **`99.22% (128.39×, 262 KB!!) @ 1.64–1.67 / 4.88–4.89 GB/s`** · `fast`/`high` **`99.20% (125.28×, 269 KB) @ 1.60–1.62 / 5.68–5.71 GB/s`** · `turbo` **`99.15% @ 1.81 / 5.93 GB/s`** (live pipe **`99.20%` EXACT!**) — **`4.54×` smaller than `Zstd -19` (`96.46%`) at `40×` C, `5.16×` smaller than `libbsc -b4` (`95.98%`) at `20×` D, `8.49×` smaller than `gzip/zlib-6`, & `9.21×` smaller than `Zstd -3`!**
  - **XML Product Catalog Feed (`catalog_feed.xml`, 34.49 MB, 77,671 items, `ElementTree`-verified):** `arch-max`/`arch-fast` **`96.29% (26.98×, 1.28 MB!) @ 1.15 / 4.83–4.89 GB/s`** · `fast`/`high` **`96.22% (26.48×, 1.30 MB) @ 1.88–1.89 / 5.21–5.22 GB/s`** · `turbo` **`96.21% @ 2.04 / 5.62 GB/s`** (live pipe **`96.22%` EXACT!**) — **`+0.77 pp` (`1.21×` smaller!) than `libbsc -b4` (`95.52%`) at `3.3–5.5×` C / `13.7–14.6×` D, `+3.53 pp` (`1.95×` smaller!) than `Zstd -19` (`92.76%`) at `25–42×` C, & `2.72×` smaller than `gzip/zlib-6`!**
  - **`STPK` 135.70 MB 4-File Log/XML Directory (`corpora/logxml/`):** Packs to **`96.33% (27.27×, 4.98 MB)` in `198.8 ms`** (`arch-max`) / **`96.15% (25.95×, 5.23 MB)` in `164.6 ms` (`824 MB/s`)** (`fast`), verifies in `66.1 ms` (`2.05 GB/s`), and `O(1)` `--only` extracts `logxml/gps_tracks.gpx` in `20.3–21.5 ms`!

<p align="center">
  <img src="assets/charts/log_and_xml.png" alt="Zero-Schema Server Logs / Syslog (LOG_AST) and Structured XML / GPX Markup (XML_AST): STRATOS v1.36.0 vs libbsc -b4, Zstd -19, gzip/zlib-6, Zstd -3, and LZ4" width="100%" />
</p>

### 21. Zero-Schema Quantized LLM GGUF (`GGUF_AST`) & SQL Database Dumps (`SQLDUMP_AST`) — NEW in `v1.38.0`!

Local/edge quantized LLM weights (**llama.cpp GGUF v2/v3** `Q4_K_M`, `Q5_K`, `Q6_K`, `Q8_0`, `Q4_0`, `Q5_0`, `Q4_1`, `F16`, `BF16`, `F32`) and relational database backups (**`mysqldump` multi-row & single-row `INSERT`**, **`pg_dump` `COPY ... FROM stdin;`**) defeat flat byte compressors (`LZ4` expands GGUF; `Zstd -19` & `libbsc` only reclaim `1.9–5.0%` on GGUF while leaving `2.2–5.5×` on SQL dumps) because super-block quant scales/nibbles and relational column patterns are interleaved across bytes and rows. Without a single flag, schema file, or external dependency, STRATOS `v1.38.0` adds its **27th pure-Blood module** ([`src/ggufsql.blood`](src/ggufsql.blood), `2,607` LOC, `0` `unsafe`, `0` warnings, `0` advice) wired across `Engine`, bounded-RAM `CStream` pipes, `.tar` splitter, and `STPK`:

- **Zero-Schema Quantized LLM GGUF v2/v3 (`GGUF_AST`, `DC_TF_GGUF = 36` / `ARCH_TF_GGUF = 33`):** Full GGUF v2/v3 header, KV metadata (`general.alignment`), & tensor directory parser with wave-balanced super-block-aligned framing; chunked `<=245,760`-byte direct `FSE10` plane coding (100% `FSE10` activation at any frame size up to 8 MiB); **pure-integer deterministic `q_center = clamp(round((dmin*m_q)/(d*sc_q)), 0, max_q)` bijective weight recentering (0 side bits, 0 floats, 100% bit-exact across CPU architectures!)** + 2-bucket `sc_q` variance conditioning on `Q4_K` & `Q5_K`; exact llama.cpp `(ql, qh) <-> q[0..63]` 6-bit joint recombination on `Q6_K`; and deinterleaved `d` + `FSE10` across `Q8_0`, `Q4_0`, `Q5_0`, `Q4_1`, `F16`, `BF16`, `F32`, `I8`:
  - **Llama `Q4_K_M` GGUF (`llama_q4k_m.gguf`, 48.28 MB — `Q4_K` + `Q6_K` + `F32`):** `turbo`/`fast`/`high` **`6.31% (45.23 MB) @ 2.58–2.62 / 4.78–4.90 GB/s`** (`arch-max` **`6.31% @ 2.37 / 2.41 GB/s`**, live pipe **`6.32%` EXACT!**) — **`3.11×` MORE compression than `Zstd -19` (`2.03%`) @ `15.8×` C, `3.39×` MORE than `libbsc -b4` (`1.86%`) @ `17.1×` C / `33.1×` D, and `3.47×` MORE than `gzip/zlib-6` (`1.82%`)!**
  - **Mixed `Q8_0`+`Q4_0`+`Q5_K`+`F16`/`BF16` GGUF (`embed_q8_0_q4_0.gguf`, 34.90 MB):** `turbo`/`fast`/`high` **`8.75% (31.85 MB) @ 3.02–3.06 / 6.17–6.29 GB/s`** (`arch-max` **`8.75% @ 2.70 / 3.28 GB/s`**, live pipe **`8.77%` EXACT!**) — **`1.76×` MORE compression than `Zstd -19` (`4.96%`) @ `24.5×` C & `1.98×` MORE than `libbsc -b4` (`4.42%`) @ `24.9×` C / `55.5×` D!**
- **Zero-Schema SQL Database Dumps (`SQLDUMP_AST`, `DC_TF_SQLDUMP = 37` / `ARCH_TF_SQLDUMP = 34`):** Zero-schema `mysqldump` multi-row & consecutive single-row `INSERT INTO ... VALUES (...)` + `pg_dump` `COPY ... FROM stdin;` (including continuation frames) bijective columnarizer preserving DDL/comments verbatim in a `DC5` `raw_pool`, separating per-column `NULL`/`\N` & `'...'` wrappers, and routing every column through the 13-codec `lx_enc_col` engine (upgraded with transposed byte-lane `LX_COL_HEX_PACK` for constant-prefix hex IDs!):
  - **MySQL `mysqldump` Multi-Row `INSERT` (`ecommerce_mysqldump.sql`, 34.02 MB):** `fast`/`high`/`arch-fast`/`arch-max` **`96.70% (30.26×, 1.12 MB!) @ 597–614 / 2,731–2,953 MB/s`** (`turbo` **`96.30% @ 602 / 2,919 MB/s`**, live pipe **`96.69%` EXACT!**) — **`2.25×` smaller than `libbsc -b4` (`92.59%`) @ `3.64×` D, `3.31×` smaller than `Zstd -19` (`89.08%`) @ `12.9×` C, & `5.40×` smaller than `gzip/zlib-6` (`82.22%`)!**
  - **PostgreSQL `pg_dump` `COPY` + `INSERT` (`analytics_pgdump.sql`, 34.00 MB):** `fast`/`high`/`arch-fast`/`arch-max` **`96.80% (31.23×, 1.09 MB!) @ 756–777 / 2,503–2,596 MB/s`** (`turbo` **`96.38% @ 748 / 2,579 MB/s`**, live pipe **`96.80%` EXACT!**) — **`2.48×` smaller than `libbsc -b4` (`92.06%`) @ `3.75×` D, `3.21×` smaller than `Zstd -19` (`89.74%`) @ `15.5×` C, & `5.54×` smaller than `gzip/zlib-6` (`82.28%`)!**
  - **`STPK` 151.20 MB 4-File GGUF/SQL Directory (`corpora/ggufsql/`):** Packs to **`47.52% (1.91×, 79.36 MB)` in `211.1 ms` (`716 MB/s`)**, verifies in `100.6 ms` (`1.50 GB/s`), and `O(1)` `--only` extracts SQL in `25.3 ms` & GGUF in `45.7 ms`!

<p align="center">
  <img src="assets/charts/gguf_and_sqldump.png" alt="Zero-Schema Quantized LLM GGUF (GGUF_AST) and SQL Database Dumps (SQLDUMP_AST): STRATOS v1.38.0 vs libbsc -b4, Zstd -19, gzip/zlib-6, Zstd -3, and LZ4" width="100%" />
</p>

---

## The 10-Second Scorecard

| Use Case | STRATOS Mode | STRATOS Result | Native C Competitor | Plain-English Takeaway |
|---|---|---:|---:|---|
| **Quantized LLM `GGUF` (`GGUF_AST`) & SQL Dumps (`SQLDUMP_AST`)** (zero schema! — NEW `v1.38.0`!) | `fast` / `high` / `arch-max` / `turbo` / `pipe` / `STPK` | `Q4_K_M` GGUF **6.31%** (**2.62 / 4.90 GB/s**) · `Q8_0+Q4_0+Q5_K` GGUF **8.75%** (**3.06 / 6.29 GB/s**) · `mysqldump` **96.70%** (`30.26×`, `1.12 MB` @ **607 / 2,953 MB/s**) · `pg_dump` **96.80%** (`31.23×`, `1.09 MB` @ **773 / 2,596 MB/s**) | `Zstd -19`: 2.03% / 4.96% / 89.1% / 89.7% · `libbsc -b4 (MT)`: 1.86% / 4.42% / 92.6% / 92.1% · `gzip/zlib-6`: 1.82% / 4.72% / 82.2% / 82.3% · `LZ4`: `<0%` GGUF / `69–70%` SQL | **Integer `q_center` recentering + chunked `FSE10` gives `3.11×` MORE GGUF savings than `Zstd -19` (`3.39× > libbsc`) at `4.9–6.3 GB/s` D; SQL dumps shrink `2.25–2.48×` smaller than `libbsc`, `3.21–3.31×` smaller than `Zstd -19`, & `5.4–5.5×` smaller than `gzip`!** |
| **Server Access Logs / Syslog (`LOG_AST`) & Structured XML / GPX (`XML_AST`)** (zero schema! — NEW `v1.36.0`!) | `arch-max` / `fast` / `turbo` / `pipe` / `STPK` | Nginx CLF **96.30%** (`27.06×`, `1.25 MB` @ **1.31–1.45 / 3.71–4.18 GB/s**) · K8s Syslog **94.04%** (`16.78×`, `2.01 MB` @ **1.47–2.16 / 4.48–5.55 GB/s**) · GPX Tracks **99.22%** (`128.39×`, `262 KB!` @ **1.67–1.81 / 4.89–5.93 GB/s**) · XML Catalog **96.29%** (`26.98×`, `1.28 MB` @ **1.15–2.04 / 4.89–5.62 GB/s**) | `libbsc -b4 (MT)`: 94.9% / 91.2% / 96.0% / 95.5% · `Zstd -19`: 92.3% / 87.7% / 96.5% / 92.8% · `gzip/zlib-6`: 89.6% / 83.4% / 93.4% / 89.9% · `LZ4`: 71.5–89.2% | **13-codec bijective column engine beats `libbsc` (`1.21–5.16×` smaller @ `4.2–20×` D) & `Zstd -19` (`1.95–4.54×` smaller @ `25–42×` C) across ALL 4 logs & XML feeds — GPX shrinks `128.4×`!** |
| **AI/LLM `.safetensors` (`SAFETENSORS_AST`) & Scientific NetCDF-3 (`NETCDF_AST`)** (zero schema! — NEW `v1.35.0`!) | `turbo` / `fast` / `high` / `arch-max` / `pipe` / `STPK` | Mixed LLM `.safetensors` **34.32%** (`1.52×` @ **8.95 / 10.18 GB/s**) · FP8/INT8 `.safetensors` **24.39%** (**8.36 / 14.18 GB/s**) · ERA5 3D `.nc` **62.18%** (`2.64×`, `14.29 MB` @ **2.78 / 3.51 GB/s**) · Ocean 64b `.nc` **63.23%** (`2.72×`, `13.89 MB` @ **2.35–4.87 / 5.89 GB/s**) | `NetCDF4 shuf+zlib-6`: 53.3% / 44.7% (`86–97M` C) · `libbsc -b4 (MT)`: 32.8% / 22.1% / 39.8% / 47.8% · `Zstd -19`: 23.3% / 20.7% / 34.5% / 38.4% · `LZ4`: `<15.2%` | **`.safetensors` beats `libbsc` (`+1.5–2.3 pp` @ `41–44×` C / `30–52×` D) & `Zstd -19` (`+3.7–11.0 pp`) at `10–14 GB/s` D; NetCDF-3 crushes official `NetCDF4 shuffle+zlib-6` by `+8.9–18.6 pp` (`27–57×` C) & `libbsc` by `+15.5–22.4 pp`!** |
| **Geospatial GIS (`GEOJSON_AST`, `SHP_AST`) & 8/16-Bit GeoTIFF** (zero schema! — NEW `v1.34.0`!) | `arch-max` / `fast` / `turbo` / `pipe` / `STPK` | GeoJSON **95.56%** (`22.51×`, `1.49 MB` @ **1.25 / 2.61 GB/s**; `fast` **94.04% @ 5.41 / 5.91 GB/s**) · `.shp` **93.11%** (`14.51×`, `2.31 MB` @ **3.12 / 5.28 GB/s**; `fast` **6.66 GB/s D**) · 8b Satellite GeoTIFF **63.47%** (**829 / 852 MB/s**) · 16b DEM GeoTIFF **74.15%** (`3.87×` @ **985 / 968 MB/s**; `fast` **68.57% @ 5.76 / 5.69 GB/s**) | `libbsc -b4`: 87.9% / 72.2% / 61.8% / 64.1% · `Zstd -19`: 88.0% / 64.9% / 47.8% / 34.9% · `WebP-LL` (8b*): 62.3% (`4.4M` C) · `PNG -9`: 59.4% / 59.2% · `TIFF-Deflate`: 31.2% / 13.4% | **GeoJSON is `2.7×` smaller than `Zstd -19`/`libbsc`, Shapefile is `4.0×` smaller than `libbsc` (`5.1×` smaller than `Zstd -19`), 8b GeoTIFF beats `WebP-LL` at `188×` C while preserving GeoKeys, & 16b DEM beats `libbsc` by `+10.1 pp` and `PNG -9` by `+15.0 pp`!** |
| **Bioinformatics VCF (`VCF_AST`) & SAM Alignments (`SAM_AST`)** (zero schema, zero ref! — NEW `v1.32.0`!) | `fast` / `turbo` / `high` / `arch-max` / `pipe` / `STPK` | Cohort `.vcf` **91.11%** (`11.25×`, `2.99 MB` @ **2.01 / 2.85 GB/s**, pipe **91.12%**) · Paired-End WGS `.sam` **97.89%** (`47.38×`, `709 KB` @ **2.46 / 3.74 GB/s**, pipe **97.78%**) · `STPK` dir **94.22%** (`17.30×` @ `78 ms`) | `libbsc -b4`: 89.32% (`3.59 MB`) / 94.16% (`1.96 MB`) · `Zstd -19`: 83.75% / 93.49% (`48M` C) · `gzip/bgzip-6`: 77.06% / 91.96% | **Causal VCF `INFO`/`PL` beats `libbsc` (`1.20×` smaller @ `16×` C) & `bgzip` (`2.58×` smaller); zero-reference sliding-consensus SAM hits `47.4×` (`2.77×` smaller than `libbsc`, `3.08×` smaller than `Zstd -19`, `3.81×` smaller than `bgzip`)!** |
| **Apache Parquet (`PARQUET_AST` — `PLAIN` & `RLE_DICT`) & Binary 3D STL (`STL_AST`)** (zero schema! — NEW `v1.30.0`!) | `fast` / `turbo` / `high` / `arch-max` / `pipe` / `STPK` | `PLAIN` Parquet **93.75%** (`16.00×`, `3.88 MB` @ **5.76 / 6.01 GB/s**, pipe **93.74%**) · `RLE_DICT` Parquet **76.23%** (`4.21×`, `3.90 MB` @ **1.23 / 2.51 GB/s**, pipe **76.26%**) · 3D CAD `.stl` **91.23%** (`11.41×`, `2.93 MB` @ **6.19 / 7.38 GB/s**, `turbo` **6.57 / 7.61 GB/s**) | `Parquet ZSTD-19`: 90.44% / 55.40% (`8.8–8.9M` C) · `Parquet ZSTD-def`: 88.49% / 54.47% · `Zstd -19`: 90.64% / 56.38% / 65.04% · `libbsc -b4`: 91.00% / 52.10% / 58.62% | **Beats official PyArrow `ZSTD-19` by `1.53×` (`PLAIN`, `655×` C) & `1.88×` (`RLE_DICT`, `+20.8 pp`, `138×` C); pure-integer `STL_AST` is `3.99×` smaller than `Zstd -19` (`75×` C) & `4.72×` smaller than `libbsc -b4`!** |
| **Apache Avro OCF (`AVRO_AST`) & Network Captures PCAP/PCAPNG (`PCAP_AST`)** (zero schema! — NEW `v1.29.0`!) | `fast` / `turbo` / `high` / `arch-max` / `pipe` / `STPK` | `kafka_events.avro` **94.72%** (`18.95×`, `1.45 MB` @ **2.01 / 3.67 GB/s**, pipe **94.72%**) · `datacenter_tcp.pcap` **95.61%** (`22.78×`, `1.47 MB` @ **2.32 / 5.06 GB/s**, pipe **95.61%**) · `enterprise_mix.pcapng` **98.18%** (`54.95×`, `611 KB` @ **2.31 / 6.30 GB/s**, pipe **98.18%**) | `fastavro zstd`: 72.14% (`7.66 MB`, `22.6M` C) · `Zstd -19`: 80.45% / 86.08% / 92.32% (`36–45M` C) · `libbsc (32T)`: 86.47% / 85.89% / 92.22% (`284–650M` C, `422–890M` D) | **Avro OCF shrinks `5.28×` smaller than official `fastavro zstandard` (`89×` C) & `3.71×` smaller than `Zstd -19` (`44×` C); PCAP/PCAPNG hit `22.8×–55.0×` (`3.2–4.2×` smaller than `Zstd -19` & `libbsc`) at `4.7–6.3 GB/s` D!** |
| **Legacy POSIX `.tar` Modality Splitter & MongoDB BSON (`BSON_AST`)** (zero schema, 0 wire changes! — NEW `v1.28.0`!) | `arch-max` / `fast` / `turbo` / `pipe` | Mixed 230 MB `.tar` **82.70%** (`5.78×`, `39.8 MB` @ **625 / 1,368 MB/s**) · `fast` **82.11%** (**2.06 / 4.73 GB/s**, pipe **82.10%**) · `turbo` **77.31%** (**3.27 / 5.22 GB/s**) · MongoDB `.bson` **98.58%** (`70.20×`, `478 KB` @ **2.91 / 6.53 GB/s**, pipe **98.57%**) | `libbsc -b4`: `.tar` 67.75% (`74.2 MB`, `359/592M`) · `.bson` 95.93% (`1.37 MB`, `850/1,349M`) · `Zstd -19`: `.tar` 65.60% (`79.1 MB`, `109M` C) · `.bson` 93.61% (`2.14 MB`, `41.5M` C) | **Legacy `.tar` shrinks `1.99×` smaller than `Zstd -19` (`+17.1 pp` / `39.3 MB`!) & `1.86×` smaller than `libbsc -b4` with 100% bit-exact `.tar` output & zero wire changes; MongoDB BSON hits `70.2×` (`4.49×` smaller than `Zstd -19` at `70×` C)!** |
| **MessagePack / CBOR Streams (`MSGPACK_AST`) & NASA FITS 4.0 16-Bit (`MED16_HDR`)** (zero schema! — NEW `v1.26.0`!) | `fast` / `turbo` / `high` / `arch-max` / `pipe` | Fluentd `.msgpack` **98.27%** (`57.75×` @ **2.64 / 6.11 GB/s**, pipe **98.27%**) · IoT `.cbor` **98.44%** (`64.03×` @ **2.55 / 5.68 GB/s**, pipe **98.44%**) · NASA FITS 4K CCD **63.42%** (`arch-max` @ **733 / 758 MB/s**) / **61.33%** (`fast` @ **4.90 / 4.96 GB/s**, pipe **61.33%**) | `libbsc -b4`: 92.2% / 95.2% (`520–553 C`, `832–966 D`) · `Zstd -19`: 90.7% / 92.5% / 40.2% (`35–61 MB/s` C) · `Zstd -3`: 83.9% / 86.3% / 26.7% · `LZ4`: 76.9% / 73.4% / 1.1% | **MsgPack/CBOR `4.8–5.4×` smaller than `Zstd -19` at `65–73×` C & `3.1–4.5×` smaller than `libbsc`; NASA FITS beats `Zstd -19` by `+23.2 pp` & beats `Zstd -3` by `+34.6 pp` at `1.40×` C — identical over live `stdin\|stdout` pipes!** |
| **Protocol Buffers Wire Streams (`PROTO_AST`) & Integer NumPy `.npy`** (zero schema! — `v1.25.0`) | `fast` / `turbo` / `high` / `STPK` | OTLP Spans `.pb` **93.71%** (`15.89×` @ **3.31 / 4.12 GB/s**) · gRPC Feed `.pb` **89.73%** (`9.74×` @ **4.31 / 4.69 GB/s**, `turbo` **5.00 D**) · Events `<i8.npy` **85.84%** (`7.06×` @ **5.41 / 5.53 GB/s**) · Depth `<u2.npy` **72.21%** (`3.60×` @ **4.72 / 9.72 GB/s**, `turbo` **11.64 D**) · `STPK` dir **85.49%** @ **1.20 GB/s** | `libbsc -b4`: 89.6% / 86.5% / 71.6% (`216–445 C`, `276–661 D`) · `Zstd -19`: 86.8% / 84.5% / 76.0% / 42.0% (`46–52 MB/s` C) · `LZ4`: 73.0% / 57.7% / 50.7% / 8.7% | **Auto-detects varint32/gRPC/LE32 Protobuf (+ nested sub-messages + ALP + STR_DICT) & integer `.npy` with ZERO schema — `1.5–2.1×` smaller than `Zstd -19` at `65–118×` C speed & beats `libbsc` by `+3.2 to +14.3 pp`!** |
| **NumPy `.npy` / Decimal Floats (`ALP-F64/F32`) & Apache Arrow IPC / Feather v2** (zero schema! — `v1.24.0`) | `fast` / `high` / `turbo` / `STPK` | Market `.npy` **93.41%** (`15.18×` @ **7.41 / 7.99 GB/s**) · GPS `f64` **94.84%** (`19.36×` @ **8.12 / 8.29 GB/s**) · Weather `.npy` **90.21%** (`10.21×` @ **6.04 / 6.18 GB/s**) · Arrow IPC **90.32%** (`10.33×` @ **8.18 / 9.04 GB/s**, `turbo` **8.84 / 9.39 GB/s**) · `STPK` dir **91.20%** (`11.36×`) | `libbsc -b4`: 92.7% / 80.9% / 88.6% / 75.5% · `Zstd -19`: 90.8% / 77.6% / 85.9% / 78.4% · **PyArrow Native ZSTD**: `69.74%` (`1.71G`) | **Arrow IPC is `3.13×` smaller than official PyArrow ZSTD (`+20.6 pp`) & `2.23×` smaller than `Zstd -19` at `9.0–9.4 GB/s` D; GPS `f64` is `3.7×` smaller than `libbsc`; Weather `.npy` is within `0.02 pp` of exact Shannon H0!** |
| **SQLite 3 Databases & Linked WebAssembly Binaries** (zero schema! — NEW `v1.22.0`!) | `high` / `fast` / `arch-max` / `turbo` | Orders DB **91.74%** (`12.10×` @ **2.24 / 3.18 GB/s**, `turbo` **3.98 / 4.30 GB/s**) · IoT DB **90.83%** (`10.90×` @ **2.03 / 2.67 GB/s**) · Linked `.wasm` **79.09%** (`arch-max`) / **78.95%** (`high`, **468 MB/s D**) / **75.69%** (`fast`, **367 / 500 MB/s**) | `libbsc -b4`: 79.7% / 75.8% / 74.6% (`26–222 C`, `40–615 D`) · `Zstd -19`: 73.6% / 67.6% / 76.7% (`9–65 MB/s C`) · `Zstd -3`: 66.3% / 60.6% / 71.8% | **SQLite DBs `2.5–3.5×` smaller than `libbsc`/`Zstd -19` at `2–4.3 GB/s` via B-tree columnarization + exact ALP-F64; `.wasm` beats `Zstd -19` by `+2.37 pp` at `1.7×` C & `fast` beats `libbsc` at `14×` C!** |
| **Multi-File Seekable Directory Archives** (`pack`/`list`/`unpack --only` — NEW `v1.21.0`!) | `STPK` `fast` / `arch-max` / `turbo` | 250 MB 28-file 9-modality project: `arch-max` **67.30%** (`3.06×`, `81.7 MB` @ `438 ms`) · `fast` **66.37%** (`84.0 MB` @ **`1.09 GB/s` pack / `2.28 GB/s` verify**) · `list` **`0.31 ms`** · `--only` **`1.20 ms` (`1/492` frames!)** | `tar \| libbsc -b4`: 54.32% (`114.1 MB`, no seek) · `tar \| Zstd -19`: 49.83% (`125.3 MB`, `2,016 ms`, no seek) · `tar \| Zstd -3`: 44.42% (`138.8 MB`) | **`+17.5 pp` (`43.6 MB`) smaller than `tar \| Zstd -19` at `4.6–8.8×` faster packing, `+13.0 pp` smaller than `tar \| libbsc`, PLUS `0.31 ms` list & `1.20 ms` `O(1)` single-file extraction!** |
| **3D LiDAR / PLY Point Clouds & Clinical / Seismic Sensors** (zero schema! — NEW `v1.20.0`!) | `fast` / `turbo` / `high` / `arch-max` | LAS **79.12%** (`4.79×` @ **13.0–31.3 GB/s D**) · KITTI `XYZI` **43.05%** (`20.2–27.6 D`) · PLY **62.77%** (`15.7–26.2 D`) · 12-Lead ECG **66.40%** (`17.6–21.8 D`) · Seismic **75.35%** (`16.2–25.0 D`) | `libbsc -b4`: 41.7% / 9.4% / 30.7% / 58.0% / 47.4% (`110–418 MB/s` D) · `Zstd -19`: 53.2% / 7.4% / 35.6% / 41.8% / 46.5% · `LZ4`: `<24%` | **Crushes `libbsc -b4` & `Zstd -19` by `+8.4 to +37.4 pp` across ALL 5 formats at `13–31 GB/s` D (`40–183× libbsc`!)** with ZERO schema! |
| **Lossless 8-Bit RGB/RGBA Images** (PPM/BMP/TGA/Raw, zero schema! — NEW `v1.17.0`!) | `arch-max` / `arch-fast` / `fast` / `turbo` | 4K Photo **81.89%** (`5.52×` @ **0.90 / 0.92 GB/s**; `arch-f` **81.64% @ 1.07 / 1.21 GB/s**; `fast` **78.13% @ 3.89 / 6.16 GB/s**) · 32b UI RGBA **90.90%** (`10.99×` @ **1.69 / 1.45 GB/s**; `arch-f` **90.72% @ 1.77 / 1.88 GB/s**) | Dedicated `WebP-LL`: 79.95% (`11.2 / 99.9 MB/s`) · 90.62% (`16.1 / 152.6 MB/s`) · `PNG -9`: 70.6% / 87.8% · `QOI`: 61.8% / 82.3% | **Crushes dedicated `WebP-LL` (`+1.94 / +0.28 pp` at `80–110×` C & `9.2–12.3×` D!), `PNG -9`, `JPEG-LS`, `QOI`, `Zstd -19`, & `libbsc`** with ZERO schema! |
| **Genomic Sequencing FASTQ & Reference FASTA** (zero schema! — NEW `v1.17.0`!) | `fast` / `arch-max` | Illumina FASTQ **88.42%** (`8.63×` @ **3.26 / 8.07 GB/s** `fast`) · Human-Chr FASTA **76.05%** (`4.18×` @ **2.41 / 11.33 GB/s** `fast`) | `libbsc -b4`: 87.76% (`411 / 629 MB/s`) · 74.85% (`200 / 322 MB/s`) · `Zstd -19`: 85.24% / 72.45% (`33–45 MB/s` C) | **Beats `libbsc -b4` (`+0.66 / +1.20 pp` at `8–12×` C & `13–35×` D!) & `Zstd -19` (`+3.18 / +3.60 pp` at `73–74×` C!)** with ZERO schema! |
| **Multi-Schema NDJSON Logs & CSV/TSV Tables** (zero schema! — `COL_TEXT_AST` v2 `v1.19.0`!) | `fast` / `high` / `arch-max` | NDJSON **92.56%** (`13.44×`, `0.595 bpb` @ **7.9–8.6 / 40.9–41.8 GB/s**) · 4-Schema K8s JSON **92.83%** (`13.94×` @ **7.6 / 28.0 GB/s**) · CRLF CSV **87.66%** (`8.11×` @ **4.9 / 18.7–20.1 GB/s**) | `libbsc -b4`: 91.2% / 90.4% / 83.3% (`0.47–0.74 GB/s` D) · `Zstd -19`: 88.3% / 88.6% / 79.0% (`50–89 MB/s` C) | **Crushes BOTH `libbsc` (`+1.34 to +4.36 pp` at `38–69×` D!) AND `Zstd -19` (`+4.19 to +8.63 pp` at `85–153×` C & `1.24–1.59×` D!)** with ZERO schema! |
| **RISC-V `RV32`/`RV64` (+ `RVC`) Binaries** (zero schema! — NEW `v1.19.0`!) | `arch-max` / `arch-fast` | Real Clang `RV64GC` ELF bundle (7.76 MB): `arch-max` **74.33%** (`3.90×` @ **54.8 / 198.1 MB/s**) · `arch-fast` **71.43%** (`66.2 / 1,276 MB/s`) | `Zstd -19`: 74.11% (`20.9 MB/s` C) · `libbsc -b4`: 73.16% (`98.2 / 119.0 MB/s`) | **Beats BOTH `Zstd -19` (`+0.22 pp` at `2.62×` C!) AND `libbsc -b4` (`+1.17 pp` at `1.66×` D!)** via lockstep 2/4/8B RVC-safe `JAL` + `AUIPC/I-type` BCJ (`0` extra wire bytes)! |
| **LLM `BF16`/`FP16` & Scientific `f32`/`f64` Tensors** (zero schema! — `ALP-F64` upgraded `v1.24.0`!) | `fast` / `turbo` | **`BF16` 37.40%** (`turbo` **37.23% @ 9.8 / 23.5 GB/s**) · **`FP16` 20.72%** (`turbo` **23.8 D**) · `f32` **58.74%** (**21.8 D**) · ML `f32` **27.23%** (`turbo` **29.9 D**) · `f64` Traj **`93.27%` (`14.85×` @ 12.6 / 14.2 GB/s!)** | `libbsc -b4`: 36.2% / 17.8% / 11.7% / 20.8% / 44.9% (`~115–163 MB/s` D) · `Zstd -19`: 25.3% / 11.4% / 8.4% / 16.5% / 42.9% · `LZ4`: `<4.8%` | **Beats `libbsc` & `Zstd -19` across ALL 5 float formats** (up to **`+48.4 pp > libbsc`** on `f64` & `+47.1 pp` on `f32`!) at **`14–30 GB/s` D** with ZERO schema! |
| **Lossless 16/24-bit Stereo Audio** (WAV / raw PCM, zero schema!) | `high` / `fast` / `arch-max` | 16b 44.1k **46.58%** (**656 C / 5.88 GB/s D**; `fast` **45.64% @ 1.17 / 6.57 GB/s**) · 24b 96k **38.42%** (`high` **38.41% @ 938 C / 7.82 GB/s D**; `fast` **37.52% @ 1.69 / 9.55 GB/s**) | Dedicated `FLAC -8`: 45.85% (`85.5 / 701 MB/s`) · 38.12% (`122 / 603 MB/s`) · `libbsc`: 12.2% / 2.4% | **Beats dedicated `FLAC -8` on BOTH 16-bit (`+0.73 pp`) & 24-bit (`+0.30 pp`)** at **`7.7×` C and `8.4–15.9×` D** with zero schema! |
| **Wide-Stripe Erasure Coding** (`RS(K, M)`, `K+M <= 256`) | `rs_wide` / C11 ABI | **`RS(240,16)`** **49.24 GB/s** Enc / **43.39 GB/s** 16-drop (`0.36 ms`) · **`RS(224,32)`** **44.42 GB/s** Enc / **92.21 GB/s** 1-drop (`0.16 ms`) / **24.60 GB/s** 32-drop (`0.60 ms`) · **`RS(192,64)`** **21.33 GB/s** Enc / **12.08 GB/s** 64-drop (`1.04 ms`) | Requires separate C/ASM ISA-L or Leopard library | Pure-Blood adaptive LCH-FFT + FWHT (`arXiv:2611.39008`) engine with zero `unsafe` & zero ASM, exposed directly via C11 ABI! |
| **Tiny API / RPC + Compact 4K `smode=5` + FASTCOVER Dict + FEC** (4K–64K, 1T) | `rpc` / `rpc-ratio` (`--fec-m 2`) | 4K `rpc-ratio`: **58.91% @ 725 MB/s D (`5 µs`)** Silesia · **70.21% @ 1,297 MB/s D (`3 µs`!)** JSON · **4K Dict JSON: T0 72.74% (`2.61 GB/s`) / T1 81.66% (`5.45×` @ `939 MB/s` D!)** · 64K: **52.1% / 65.4%** (`4.27 / 1.54 GB/s` D), JSON **6.30 GB/s** / **82.55% @ 2.30 GB/s** · `RS(8,2)` **2 µs / 23 µs** | `LZ4`: 51.8% · `Zstd -1`: 63.9% | **7.7×–8.6× faster 4K `rpc-ratio` decode (`3–5 µs`!)** + **5.45×** on 4K Dict JSON via `Sparse3`/`Mask3` HUF + 1-byte predefined FSE + cached dict HUF LUT inside `<256 KiB` RAM! |
| **Ultra-fast cache / LAN reads** (Silesia / Code / JSON) | `turbo` | **52.89%** (`14.22 / 28.69 GB/s`, **`4.82 GB/s` 1T D**) · **45.9–49.8 GB/s** JSON/Code D | `LZ4`: 52.59% (`13.33 / 26.91 GB/s`) · `Zstd -3`: `28.23 GB/s` D | **3-way sweep over `LZ4`** (ratio, C, and D) + beats `Zstd -3` D (`32.6–49.8 GB/s` on Wiki, code & JSON) |
| **Everyday fast files + Dict `STR5`** (Silesia / Wiki / Code / JSON) | `fast` | **68.53%** · **7.48 C / 28.36 GB/s CHECKED** (`28.57` raw = **73.3% DDR5!**) · `1T 2.29`, `16T 22.25` · **30.0 / 29.1 / 40.5–44.6 GB/s** Wiki/Code/JSON · **16K Dict JSON: `82.39%` (+3.49 pp) @ `2.81 C / 9.35 GB/s D`** + `STSK` seek! | `Zstd -3`: 68.22% (`7.00 C`, `1T 2.16`, `16T 19.71`, `32T 28.23` raw) | **5-axis sweep over native C `Zstd -3`** (beats raw `Zstd -3` even checked!) + **`0.90 ms`** sub-ms 16 MiB D, **`0.278 ms`** 4 KiB seek & **full-SIMD dict `STR5`**! |
| **High-throughput ETL / logs** (Silesia / Code / JSON — **3-Way Sweep Over `Zstd -12`!**) | `balanced` | **71.18%** (**2.77 GB/s C / 28.61 GB/s D**) · **25.8 / 28.8 / 40.2 GB/s** Wiki/Code/JSON D | `Zstd -12`: 71.00% (`0.85 GB/s` C / `28.23 GB/s` D) | **3-way sweep over `Zstd -12`** (`+0.18 pp`, **`3.27×` C**, AND faster D even checked! `40.2 GB/s` JSON D!) |
| **Tight files, fast reads** (all 4 benchmarks) | `high` | **74.08%** (`148 C / 26.07 D`) · **69.48%** (`116 C / 20.66 D`) · **83.70%** (`153 C / 24.77 D`) · **88.31%** (`138 C / 33.46 D`) | `Zstd -19`: 73.01% (`126 C / 25.99 D`) · 69.07% (`114.5 C`) · 83.70% (`85 C / 24.05 D`) · 88.27% (`89 C / 33.29 D`) | **Sweeps `Zstd -19` on 4/4 C speeds, 4/4 ratios (beat/match), AND 3/4 D speeds** (`26.1 / 24.8 / 33.5 GB/s`, `3.94 MiB` stream RAM)! |
| **Binary telemetry / IoT** (64 MB / 1 GiB) | `turbo` / `fast` | **79.68%** (`36.63 / 42.91 GB/s`) · **81.07%** (`27.55 / 37.72–38.34`, **`1T 7.48 D`**) · 1 GiB **26.4 / 28.9 GB/s** | `C-Blosc2`: 78.66% (`31.34 / 35.53 GB/s`) · `Zstd -19`: 59.0% | **3-way sweep over schema-known `C-Blosc2` with ZERO schema!** (`+1.02 pp`, `+17% C`, `+21% D`; even `fast` beats Blosc2 D!) |
| **16-bit medical & scientific images** (MRI / X-Ray / SciImg) | `arch-max` / `arch-fast` / `fast` | MRI **80.49%** (`616 C / 704 D`; `arch-fast` **801/783**) · X-Ray **58.02%** (`338/367`; `arch-fast` **567/615**) · SciImg **68.21%** (`708/731`; `arch-fast` **837/857**) · `fast` **18.7–26.6 GB/s** D | `libbsc BWT`: 77.42% (`72 D`) · 55.18% (`36 D`) · 50.85% (`88 D`) | Parallel 8/16-strip zero-schema `MED16_V3` beats `libbsc` by **+2.8–17.4 pp at 9.8–10.2× D** (beats JPEG-LS!); `fast` hits **18.7–26.6 GB/s D**! |
| **Already-compressed / random** (16 MB / ZIPs) | `fast` / `arch-fast` | **0.00%** · **45.39 GB/s C / 43.26 GB/s D** (`arch-fast` **50.47 GB/s C**) · ZIPs **22.33 C / 24.11 GB/s D** | `LZ4`: `12.04 / 17.67 GB/s` | **3.8×** faster C & **2.4×** faster D than `LZ4`; **22.3 GB/s** archival ZIP bypass; zero expansion (`8.000 bpb`) |
| **Fast cold storage / WAN** (Silesia / Wiki / Code / JSON / Telemetry) | `arch-fast` | **76.14%** (`1.909 bpb`) · `406 C` / **`2.45 GB/s` D** · **2.77 / 3.01 / 27.78 / 6.91 GB/s** Wiki/Code/JSON/Tel D | `libbsc BWT`: `308 C / 424 D` | **5.79×** faster decode than `libbsc BWT` (**8.22×** vs `ST6`!; **first `>3.0 GB/s` BWT source decode!**) via `FASTDEC_V2`, pre-adjusted InvBWT & Phase-Aware RISC BCJ! |
| **Smallest archives** (all 18 real-world types) | `arch-max` | **77.89%** (`258 C / 570 D`, **`1.769 bpb`**) · `enwik8` **76.06%** (`464 D`) · `ooffice` **64.85%** (`+6.39 pp`) · `mozilla` **68.65%** (`271 D`) | `libbsc BWT`: 77.09% (`424 D`) · `75.51%` · `58.46%` · `68.50%` | **100% (18/18) sweep over `libbsc`** in BOTH file size (`+0.80 pp` Silesia!) and decode speed (`1.34×` Silesia, `4.42×` Office, `2.19×` Mozilla, `14.8×` Tel)! |

---

## Why Use STRATOS?

- **One tool instead of three** — Use the same file format, CLI, and C library for microsecond RPC frames, multi-GB/s log pipelines, and compact archives.
- **Memory-safe with zero dependencies** — Written in 100% pure Blood with zero `unsafe` blocks, no C libraries to compile, and no hand-written assembly. Core decode loops are bounds-checked at compile time.
- **Smart auto-detection out of the box** — Automatically spots and optimizes fixed-stride telemetry, **IEEE-754 `f32`/`f64` scientific & ML float tensors (`FLT_AST`: up to `+50.2 pp` over `Zstd -19` at `16.8–28.8 GB/s D`!)**, **16/24-bit WAV & raw PCM stereo audio (`PCM_AST`: beats dedicated `FLAC -8` at `8.4–15.9× D`!)**, 16-bit medical/scientific images (`MED16_V3` — **80.49% MRI / 58.02% X-Ray**, beating dedicated JPEG-LS and matching lossless JPEG-XL modular with zero schema!), x86/x86-64/ARM64/Alpha executables (`+3.5` to `+6.0 pp` over `libbsc`), cross-modality archive boundaries, and pre-compressed ZIP/media blobs.
- **Built for real networks and storage** — Includes FASTCOVER-class trained dictionaries with pre-digested tables + cached adaptive priors (**+17.53 pp** on `rpc` / **81.04% / 5.27×** on 4 KiB JSON with `rpc-ratio`!), built-in SIMD MDS Reed–Solomon burst recovery (`RS(K, M)`, `M = 1..=8`, `2 µs` parity / `23 µs` 2-drop recover), and instant random-access seeking inside large archives (**0.278 ms** to read any 4 KiB slice out of a 212 MB archive).
- **Predictable, capped memory usage** — `<256 KiB` for RPC (`0.20 MiB` even with FEC), `<4 MiB` for streaming datacenter modes (`3.94 MiB` even in `high`), and strictly `<128 MiB` for archival decompression (`<=104 MiB` measured, even on million-frame archives).

---

## Quickstart

### 1. Download Prebuilt Binaries

Grab ready-to-run binaries (CLI + shared library + `stratos.h`) for **Linux (`x86_64`)**, **macOS (`arm64`)**, and **Windows (`x86_64`)** from [**GitHub Releases**](https://github.com/konardev/stratos/releases/latest).

### 2. CLI in 15 Seconds

```sh
# Pack an entire directory into a modality-aware O(1) seekable archive (NEW in v1.21.0!)
stratos pack project.stpk ./src ./data README.md --profile fast
stratos list project.stpk                                       # Instant 0.3 ms manifest listing!
stratos unpack project.stpk ./out --only data/orders.csv        # O(1) single-file random extraction!
stratos verify project.stpk                                     # Full bounded-RAM hash64 + CRC check!

# Compress a single file with a random-access seek index
stratos compress input.bin archive.str5 --profile fast --seek

# Train a FASTCOVER dictionary from samples & compress with it (NEW in v1.18.0!)
stratos train-dict logs.dict sample.jsonl --max-bytes 32768
stratos compress sample.jsonl logs.str5 --profile fast --dict logs.dict --seek --block-size 16384

# Stream-verify an archive's integrity in constant bounded RAM (zero disk output! — NEW in v1.18.0!)
stratos verify logs.str5 --dict logs.dict

# Bounded-RAM Unix stdin/stdout streaming pipeline (constant <4 MiB RAM!)
cat huge.log | stratos compress - - --profile fast | stratos decompress - - > restored.log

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
| `rpc-ratio` | Bandwidth-constrained APIs / WebSockets | `<256 KiB` | Compact 4K `smode=5` (**58.9% @ 725 D / 70.2% @ 1,297 D**, **5.45× @ 939 D** dict JSON!) & beats `Zstd -1` ratio at `1.5–2.3 GB/s` 64K D |
| `turbo` | Read-bound caches, ultra-fast LAN & telemetry | `<3 MiB` | **3-way sweep over `LZ4` & `C-Blosc2`** (**14.2 / 28.8 GB/s** Silesia; **47.0 GB/s** JSON; **36.1 / 42.6 GB/s** telemetry) |
| `fast` | Default everyday files, logs, telemetry, images | `<3 MiB` | **5-axis sweep over `Zstd -3`** (**28.3 GB/s** checked / `73.9%` DDR5 bus Silesia; **29.6–44.6 GB/s** Wiki/Code/JSON; **0.90 ms** 16 MiB D) |
| `balanced` | High-throughput storage & ETL pipelines | `<4 MiB` | Beats `Zstd -12` ratio at `2.9×` compress speed (**26.8 GB/s** Silesia D; **34.9 GB/s** JSON D) |
| `high` | Smaller than `Zstd -19`, still fast to read | `<4 MiB` stream | Beats `Zstd -19` on all 4 ratios AND 3 of 4 compress speeds (**24.6 GB/s** Silesia D; **33.2 GB/s** JSON D) |
| `arch-fast` | Cold storage & WAN transfers you read often | `<128 MiB` | High archival compression (**76.10%** Silesia) with **2.45–6.66 GB/s** decompression (**5.8×–8.7×** `libbsc`!) |
| `arch-max` | Smallest possible long-term archives | `<128 MiB` | **100% (18/18) sweep over `libbsc`** (`77.82% @ 587 MB/s` Silesia!) in both size and decode speed! |

### 4. Drop-In C11 Library (20 Zero-`unsafe` Exports, ABI v1.2 — Stack-Owned Incremental & Bounded-RAM File Streaming!)

STRATOS ships with a clean, dependency-free C11 header (`stratos.h`, generated via `--emit-header`) and shared library exposing one-shot buffers, **64-byte stack-owned zero-heap-leak incremental streaming (`stratos_StreamStateC` for sockets, pipes, HTTP/2 & async event loops!)**, **bounded-RAM multi-GB file-to-file streaming (`stratos_compress_file` / `stratos_decompress_file` under `<4 MiB` DC / `<256 KiB` RPC+FEC!)**, frame inspection, `O(1)` `STSK` seek, FASTCOVER dictionary training, adaptive link selection, and **wide-stripe `RS(K, M)` (`K + M <= 256`) erasure coding** (all 20 exports verified end-to-end by [`tests/c11_blood_abi_smoke.c`](tests/c11_blood_abi_smoke.c)):

```c
#include "stratos.h"

/* One-shot buffer API + O(1) STSK seek + wide-stripe RS(224,32) */
uint64_t bound = stratos_compress_bound(src_len, /*FAST*/ 3, /*STORAGE*/ 0, /*SEEK|CHK*/ 7);
int64_t  csz   = stratos_compress_buf(src, src_len, dst, bound, 3, 0, 7, 0);
int64_t  dsz   = stratos_decompress_buf(dst, (size_t)csz, out, src_len, 0);
int64_t  got   = stratos_seek_read_buf(dst, (size_t)csz, 4096, slice, 1024, NULL, 0);
int32_t  rs_ok = stratos_rs_wide_encode(data, k * sl, parity, m * sl, 224, 32, sl, 0);

/* ABI v1.2: 64-byte stack-owned incremental streaming (zero free(), async/socket-safe!) */
stratos_StreamStateC st = {0};
int64_t hn = stratos_stream_enc_init(&st, hdr, 32, NULL, 0, /*FAST*/ 3, /*CHK|DIG*/ 6, 65536, UINT64_MAX);
int64_t bn = stratos_stream_enc_block(&st, chunk, chunk_len, wire, wire_cap, NULL, 0, 0);
int64_t tn = stratos_stream_enc_finish(&st, tail, 24);

/* ABI v1.2: Bounded-RAM multi-GB file streaming (<4 MiB DC / <256 KiB RPC+FEC!) */
uint64_t peak_ram = 0;
int64_t fcsz = stratos_compress_file("huge.log", "huge.str5", NULL, 0, 3, 0, 7, 0, 0, 0, &peak_ram);
int64_t fdsz = stratos_decompress_file("huge.str5", "restored.log", NULL, 0, &peak_ram);
```

### 5. C++20, Rust, Go, Python 3, Node.js / TypeScript, CMake (`Stratos::stratos`), and `pkg-config` (Expanded in `v1.33.0`!)

Every release archive bundles **zero-dependency** native bindings for **C++20 RAII** ([`bindings/cpp/stratos.hpp`](bindings/cpp/stratos.hpp)), **Rust** ([`bindings/rust/`](bindings/rust/)), **Go** ([`bindings/go/`](bindings/go/)), **Python 3** ([`bindings/python/stratos.py`](bindings/python/stratos.py)), and **Node.js / TypeScript** ([`bindings/node/`](bindings/node/) — zero `node-gyp`, zero `npm` deps!) — all covering the full **20-export zero-`unsafe` C11 ABI v1.2** with `blood_last_trap_code()` diagnostics, plus standard streaming adapters (`StreamEncoder`/`StreamDecoder`, `std::io::Read`/`Write`, `io.Reader`/`io.WriteCloser`, and Node.js `stream.Transform`), a relocatable CMake config ([`packaging/StratosConfig.cmake`](packaging/StratosConfig.cmake)), and `pkg-config` ([`packaging/stratos.pc.in`](packaging/stratos.pc.in)), all verified in 3-OS CI (`Linux`, `macOS arm64`, `Windows`):

```cpp
// C++20 (single header bindings/cpp/stratos.hpp — std::span, RAII StreamEncoder/StreamDecoder)
#include "stratos.hpp"

auto wire     = stratos::compress(src);                      // O(1) STSK seek + checksums
auto slice    = stratos::seek_read(wire, 4096, 1024);        // random-access slice
auto restored = stratos::decompress(wire);                   // multi-core decode
```

```ts
// Node.js / TypeScript (bindings/node — zero node-gyp, zero npm deps, native Node-API v8)
import { Profile, compress, decompress, createCompressStream, createDecompressStream } from "./bindings/node/index.mjs";

const wire     = compress(payload, { profile: Profile.FAST });
const restored = decompress(wire);
// Drop-in Node.js stream.Transform pipelines:
// await pipeline(readable, createCompressStream({ blockSize: 32768 }), createDecompressStream(), writable);
```

```rust
// Rust (bindings/rust — zero crate dependencies; build.rs auto-discovers libstratos)
use std::io::{Cursor, Read, Write};
use stratos::{compress, decompress, Flags, Profile, StratosReader, StratosWriter};

let wire = compress(payload, Profile::Fast, Flags::DEFAULT_STORAGE)?;
let restored = decompress(&wire)?;

// Bounded-RAM std::io::Write / std::io::Read streaming (fail-closed on truncation):
let mut w = StratosWriter::new(Vec::new(), Profile::Fast, Flags::FRAME_CHECK_32 | Flags::STREAM_DIGEST, 65_536, None)?;
w.write_all(payload)?;
let stream = w.finish()?;
let mut out = Vec::new();
StratosReader::new(Cursor::new(stream), None).read_to_end(&mut out)?;
```

```go
// Go (bindings/go — zero module dependencies; drop-in io.WriteCloser / io.Reader)
wire, err := stratos.Compress(payload, stratos.ProfileFast, stratos.FlagDefaultStorage)
restored, err := stratos.Decompress(wire)

var buf bytes.Buffer
w, _ := stratos.NewWriter(&buf, stratos.ProfileFast, stratos.FlagFrameCheck32|stratos.FlagStreamDigest, 65536, nil)
_, _ = w.Write(payload)
_ = w.Close()
out, _ := io.ReadAll(stratos.NewReader(&buf, nil))
```

```python
import stratos  # from bindings/python/stratos.py (auto-discovers stratos.dll / libstratos.so / .dylib)

blob = stratos.compress(payload, profile=stratos.Profile.FAST, flags=stratos.Flag.DEFAULT_STORAGE)
info = stratos.inspect_frame(blob)
slice_bytes = stratos.seek_read(blob, offset=4096, length=1024)
restored = stratos.decompress(blob)

# Bounded-RAM multi-GB file streaming (<4 MiB DC / <256 KiB RPC+FEC) & Wide-Stripe RS(224, 32):
cbytes, peak_ram = stratos.compress_file("huge.log", "huge.str5", profile=stratos.Profile.FAST)
parity = stratos.rs_wide_encode(data_shards, k=224, m=32)
```

```cmake
# CMakeLists.txt — pass -DStratos_DIR=/path/to/extracted-release (or system prefix)
find_package(Stratos REQUIRED)
target_link_libraries(my_app PRIVATE Stratos::stratos)
```

```sh
# pkg-config (Linux / macOS)
cc my_app.c $(pkg-config --cflags --libs stratos) -o my_app
```

### 6. Build From Source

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

Measured on AMD Ryzen 9 9950X3D (`BLOOD_CPU=native`, `--release --opt 3 --lto full`, Med-5, every-run verified). Full raw logs live in [`docs/results_blood/29_blood_v1_14_all.txt`](docs/results_blood/29_blood_v1_14_all.txt), [`docs/results_blood/30_blood_v1_14_roofline.txt`](docs/results_blood/30_blood_v1_14_roofline.txt), [`docs/SOTA_TRACKER.md`](docs/SOTA_TRACKER.md), and [`docs/results_v5/03_native_competitors_with_zstd19.txt`](docs/results_v5/03_native_competitors_with_zstd19.txt).

#### 1T RPC, Micro-Messages, FASTCOVER Dictionaries & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Red% | 1T C / D (MB/s) | Decode p50 |
|---|---:|---:|---:|
| `silesia.bin` 4 KiB (`rpc` / `rpc-ratio`) | 42.28% / **58.91%** | 574 / 115 C · **3,464 / 725** D | `0.001 / 0.005 ms` |
| `silesia.bin` 16 KiB (`rpc` / `rpc-ratio`) | 47.21% / **61.61%** | 541 / 208 C · **3,791 / 1,247** D | `0.004 / 0.013 ms` |
| `silesia.bin` 64 KiB (`rpc`) | **52.10%** | 633.3 / **4,269.2** | `0.015 ms` |
| `silesia.bin` 256 KiB (`rpc`) | **53.69%** | 735.3 / **4,848.9** | `0.059 ms` |
| `silesia.bin` 64 KiB (`rpc-ratio`) | **65.42%** | 212.3 / **1,538.9** | `0.044 ms` |
| `silesia.bin` 256 KiB (`rpc-ratio`) | **66.80%** | 212.5 / **1,639.9** | `0.178 ms` |
| `ndjson_logs` 4 KiB (`rpc` / `rpc-ratio`) | 55.34% / **70.21%** | 841 / 167 C · **5,342 / 1,297** D | `0.001 / 0.003 ms` |
| `ndjson_logs` 64 KiB (`rpc` / `rpc-ratio`) | **71.95% / 82.55%** | 892 / 330 C · **6,298 / 2,298** D | `0.010 / 0.025 ms` |
| `real_source_code` 64 KiB (`rpc` / `rpc-ratio`) | 65.60% / **77.30%** | 754 / 287 C · **4,259 / 1,826** D | `0.015 / 0.035 ms` |
| `binary_telemetry` 64 KiB (`rpc` / `rpc-ratio`) | **79.12%** | 745.6 / **4,645.6** | `0.014 ms` |

- **FASTCOVER 30 KiB trained dictionary (`Dict.train`) on 4 KiB NDJSON:** `rpc` T0 **55.21% → 72.74% (+17.53 pp)** @ **422.9 C / 2,611.0 D MB/s**; `rpc-ratio` T1 (cached `dict_huf_dt` + `smode=5`) **70.17% → 81.66% (`5.45×`!)** @ **132.0 C / 938.9 D MB/s**.
- SIMD MDS `RS(8,2)` FEC on 64 KiB: **0.002 ms** parity encode (`M=2`), **0.023 ms** 2-packet burst recovery + decode, **148.7 KiB Enc / 169.3 KiB Dec** streaming RAM (`<< 256 KiB`).
- **Wide-Stripe High-Rate LCH-FFT + FWHT `RS(K, M)` (`K + M <= 256`, Pure-Blood SIMD):**
  - `RS(240, 16)` (15 MiB): **57.74 GB/s** Encode (`0.27 ms`), **34.58 GB/s** 16-Drop Recovery (`0.45 ms`)
  - `RS(224, 32)` (14 MiB): **35.27 GB/s** Encode (`0.42 ms`), **119.94 GB/s** 1-Drop XOR (`0.12 ms`), **23.28 GB/s** 32-Drop Recovery (`0.63 ms`)
  - `RS(192, 64)` (12 MiB, FWHT `arXiv:2611.39008` + LCH-FFT): **29.32 GB/s** Encode (`0.43 ms`), **12.23 GB/s** 64-Drop Recovery (`1.03 ms`)

#### 32T Datacenter, Structured & Archival

| Corpus | `turbo` (R / C / D) | `fast` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **52.89%** · **14.41 / 28.65 GB/s** (`1T 4.74 D`) | **68.53%** · **7.49 / 28.21 GB/s** chk (`28.31` raw roofline; `1T 2.34`, `16T 21.89`, `16M 0.96 ms`) | **74.36%** · **144 / 24.63 GB/s** | **76.10%** · 399 / **2,449 MB/s** | **77.82%** · 270 / **587 MB/s** |
| `enwik8` (100 MB) | **45.35%** · **10.63 / 33.13 GB/s** | **61.88%** · **5.68 / 29.80 GB/s** | **69.79%** · **98 / 16.92 GB/s** | **73.32%** · 266 / **2,601 MB/s** | **76.04%** · 108 / **466 MB/s** |
| `real_source_code` (41 MB) | **66.76%** · **14.45 / 45.90 GB/s** | **78.06%** · **7.33 / 32.79 GB/s** | **83.89%** · **89 / 19.02 GB/s** | **84.25%** · 189 / **2,778 MB/s** | **85.73%** · 101 / **676 MB/s** |
| `ndjson_logs` (68 MB) | **73.52%** · **21.79 / 47.17 GB/s** | **83.58%** · **11.81 / 41.44–44.91 GB/s** | **88.28%** · **122 / 32.09 GB/s** | **90.59%** · 222 / **2,718–2,959 MB/s** | **91.34%** · 97 / **638 MB/s** |
| `binary_telemetry` (64 MB) | **79.68%** · **36.98 / 41.73 GB/s** *(Oracle32: **38.37 / 42.27 GB/s**)* | **81.07%** · **27.49 / 37.71–39.18 GB/s** (**`1T 7.24 D`**) | — | **82.37%** · 1,888 / **6,664 MB/s** | **82.52%** · 1,012 / **2,763 MB/s** |
| `telemetry_1gib` (1 GiB) | **80.90%** · **26.30 / 29.77 GB/s** | **81.95%** · **25.22 / 27.95 GB/s** (`-2.74%` oh) | — | — | — |
| `mozilla` (51.2 MB Alpha EXE) | — | **60.26%** · 6.04 / **26.49 GB/s** | — | **65.96%** · 175 / **2,366 MB/s** | **68.61%** · 95 / **347 MB/s** |
| `dickens` (10.2 MB Text) | — | **61.21%** · 3.27 / 11.39 GB/s | — | **74.73%** · 57 / **2,175 MB/s** | **77.09%** · 33 / **183 MB/s** |
| `webster` (41.5 MB Dict) | — | **68.63%** · 5.35 / **26.14 GB/s** | — | **80.95%** · 137 / **2,226 MB/s** | **82.92%** · 73 / **643 MB/s** |
| `osdb` (10.1 MB MySQL) | — | **64.15%** · 4.39 / 18.11 GB/s | — | **74.43%** · 54 / **2,141 MB/s** | **77.00%** · 34 / **216 MB/s** |
| `nci` (33.6 MB ChemDB) | — | **89.84%** · 12.99 / **41.59 GB/s** | — | **95.25%** · 206 / **2,853 MB/s** | **95.98%** · 111 / **869 MB/s** |
| `xml` (5.3 MB XML) | — | **85.74%** · 3.00 / 14.18 GB/s | — | **92.16%** · 74 / **2,101 MB/s** | **93.00%** · 49 / **415 MB/s** |
| `ood1` (34.5 MB WinDLL) | — | **62.28%** · 5.33 / **25.44 GB/s** | — | **69.39%** · 172 / **2,120 MB/s** | **72.78%** · 82 / **389 MB/s** |
| `ooffice` (6.2 MB DLL) | — | **50.83%** · 2.01 / 10.15 GB/s | — | **61.67%** · 43 / **1,401 MB/s** | **64.45%** · 29 / **119 MB/s** |
| `mr` (10 MB 16-bit MRI) | — | **73.26%** · 6.70 / **18.15 GB/s** | — | **80.45%** · **793 / 806 MB/s** | **80.49%** · **621 / 722 MB/s** (`1.560 bpb`!) |
| `x-ray` (8.5 MB 16-bit XR) | — | **55.06%** · 2.85 / **11.91 GB/s** | — | **57.93%** · **600 / 604 MB/s** | **58.02%** · **341 / 372 MB/s** (`3.359 bpb`!) |
| `ood5` (31.7 MB 16-bit SciImg) | — | **54.30%** · 9.62 / **25.30 GB/s** | — | **68.04%** · **851 / 787 MB/s** | **68.21%** · **843 / 888 MB/s** |
| `sao` (7.3 MB StarCat) | — | **36.03%** · 2.25 / 8.88 GB/s | — | **36.28%** · 177 / **2,711 MB/s** | **37.12%** · 111 / **201 MB/s** |

#### Hardware Roofline & Empirical Shannon Bounds

- **DDR5 `memcpy` Roofline (256 MiB, 32T):** `25.15 GB/s` stream (`50.29 GB/s` R+W bus) — full Silesia `fast` decompression saturates **74.0%** of the physical DDR5 copy bus (**28.31 GB/s** raw / **28.14 GB/s** checked in roofline; **28.21 GB/s** checked in `bench all`!), `1 GiB` telemetry reaches **29.77 GB/s** (`turbo`), `ndjson` reaches **44.91 GB/s** raw (`47.17 GB/s` `turbo`), and incompressible bypass hits **43.57–46.51 GB/s C / 44.47 GB/s D**.
- **Shannon Entropy ($H_0$ / Order-1 Markov $H_1$ → STRATOS `arch-max`):**
  - `silesia.bin`: `6.362 / 4.701` → **1.774 bpb** (`-2.927 bpb` below $H_1$; `arch-fast` **1.912 bpb**, `high` **2.051 bpb**)
  - `enwik8`: `5.080 / 3.886` → **1.917 bpb** (`-1.969 bpb` below $H_1$)
  - `real_source_code`: `4.775 / 3.469` → **1.141 bpb** (`-2.328 bpb` below $H_1$)
  - `ndjson_logs`: `5.097 / 3.111` → **0.693 bpb** (`-2.418 bpb` below $H_1$)
  - `binary_telemetry`: `5.762 / 4.405` → **1.398 bpb** (`-3.007 bpb` below $H_1$)
  - `mr (16b MRI)`: `3.684 / 3.217` → **1.560 bpb** (`-1.657 bpb` below $H_1$ — beats JPEG-LS!)
  - `x-ray (16b XR)`: `6.605 / 5.579` → **3.359 bpb** (`-2.221 bpb` below $H_1$ — beats JPEG-LS!)
  - `random_incompressible`: `8.000` → **8.000 bpb** (within `0.0025%` of the Pigeonhole lower bound)

</details>

<details>
<summary><strong>Code Architecture (26 Pure-Blood Modules · 79,004 LOC · 0 <code>unsafe</code> · 44 Tests + C11 / C++20 / Rust / Go / Python / Node.js-TS / CMake / <code>pkg-config</code>)</strong></summary>

| Module | What It Does |
|---|---|
| [`src/core.blood`](src/core.blood) | Public types (`Profile.Turbo`, `fec_group_m`), `ABI_VERSION = 1.2`, 64-byte stack-owned `StreamStateC`, `hash64` / O(1)-RAM streaming hasher, compile-time entropy LUTs, 8 MiB block limits, SIMD match/copy primitives |
| [`src/entropy.blood`](src/entropy.blood) | 1/4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 & 1×5 decode, `Sparse3`/`Mask3`/nibble-RLE compact headers), 3-stream FSE/tANS (KL-optimal quantization + 1B predefined FSE + `FSE_MODE_PACKED`), lazy-allocated 4-stream 10-bit `FSE10` (`smode=4` compact/repeat literals) |
| [`src/lz.blood`](src/lz.blood) | `STR5-TURBO` (lock-free stack LZ), `RPC` T0/T1 (pre-digested 2-way `dict_htab`, compact 4K `smode=5` + cached dict HUF LUT), `DC5` (`fast`, `balanced` L2-hot 512 KiB, `high` 8 MiB `BT4` + **zero-trap `u`-fused parallel BMI2 `dc_decode_seq_fast_leaf`** + wider `(13,13,30)` packed seqs + full-SIMD `dc_compress_dict`/`decompress_dict`) |
| [`src/ast.blood`](src/ast.blood) | Automatic SIMD transforms: 4-quarter stride detection, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK` + lock-free decode, decoupled 8-strip AVX2 `i32x8` `MED16_V2`/`MED16_FAST` + NASA FITS 4.0 / PGM P5 16-bit `MED16_HDR` & `u8x64` `xor80` unbiasing, zero-stall SWAR `BijE8E9` + phase-aware `ARM64 BL`/`Alpha BSR` + RVC-safe `RISC-V JAL+AUIPC` BCJ, 5-of-6 midpoint bypass, dispatch to `FLT_AST`, `PCM_AST`, `COL_TEXT_AST`, `IMG8_AST`, `DNA_AST`, `SPATIAL_AST`, `SQLITE_AST`, `WASM_AST`, `ARROW_AST`, `PROTO_AST`, `MSGPACK_AST`, `BSON_AST`, `AVRO_AST`, `PCAP_AST`, `PARQUET_AST`, & `STL_AST` |
| [`src/media.blood`](src/media.blood) | Zero-schema `FLT_AST` (4-quarter `BF16`/`FP16`/`f32`/`f64` detection, SIGMOD-2024 exact `ALP-F64`/`ALP-F32`, NumPy `.npy` v1–v3 verbatim header preservation, SWAR `rol1`/`ror1`, 4 bijective channel predictors, sparse zero-skip, zero-copy raw mantissa decode) & `PCM_AST` (RIFF/WAV + phase-aware headerless 16/24-bit detection, exact stereo decorrelation, Levinson–Durbin integer LPC-16, Gaussian-optimal `FSE10`-quotient residual coding) |
| [`src/coltext.blood`](src/coltext.blood) | Zero-schema `COL_TEXT_AST` v2 (`DC_TF_COLTEXT = 13`, `ARCH_TF_COLTEXT = 11`): multi-template NDJSON (up to 8 key skeletons + nested `{}`/`[]` + escaped quotes) & quote-aware CSV/TSV/Pipe/Semicolon with `0xFF` verbatim escape stream, **10 bijective per-column semantic codecs** (`CONST`, `DICT`, `INT_D1`, `UINT16_BIN`, `HEX_PACK`, `ISO_TS`, `DECIMAL`, `IPV4`, `PFX_INT` + 16-plane UUID, `STR_PFX`), monotonic `ZRLE`, and fixed-chunk zero-copy parallel decode |
| [`src/imgbio.blood`](src/imgbio.blood) | Zero-schema `IMG8_V3`/`IMG8_AST` (`DC_TF_IMG8 = 14`, `ARCH_TF_IMG8 = 12`: PPM/BMP/TGA/raw detector, Sub-Green + wrap-free signed `i8` MED, 12-bucket causal 2D residual energy `e2d`, 2D neighbor-sign contexts, large-jump-gated 64-slot RGBA pixel cache, 16-strip parallel carryless range coding) & `DNA_AST` (`DC_TF_DNA = 15`, `ARCH_TF_DNA = 13`: FASTQ/FASTA detector, delta-tokenized `@` headers, 2-bit `ACGT`, sparse `N`/lowercase-mask runs, Bucketed Order-1 `FSE10` Phred quality) |
| [`src/spatial.blood`](src/spatial.blood) | Zero-schema `SPATIAL_AST` (`DC_TF_SPATIAL = 17`, `ARCH_TF_SPATIAL = 14`): ASPRS LAS 1.0–1.4, Binary LE PLY, Integer NumPy `.npy` v1.0–v3.0 (`SP_FT_I64`), multi-ch `f32` (`XYZI`) & per-ch bipolar AC signed `i16`/`i32` detectors, `LZCNT` bit-cost predictor selection (`Raw`/`D1`/`D2`/`D3`/4-tap `Q12` `LPC-4`/`XOR`), and zero-copy parallel decode |
| [`src/appfmt.blood`](src/appfmt.blood) | Zero-schema `SQLITE_AST` (`DC_TF_SQLITE = 18`, `ARCH_TF_SQLITE = 15`), `WASM_AST` v2 (`DC_TF_WASM = 19`, `ARCH_TF_WASM = 16`), & `ARROW_AST` (`DC_TF_ARROW = 20`, `ARCH_TF_ARROW = 17`: Apache Arrow IPC / Feather v2 FlatBuffer parser + typed per-column codecs) |
| [`src/proto.blood`](src/proto.blood) | Zero-schema `PROTO_AST` (`DC_TF_PROTO = 21`, `ARCH_TF_PROTO = 18`): canonical varint32 / gRPC 5B / `LE32` Protobuf wire stream columnarizer w/ 1-level nested sub-messages, consecutive-window SIGMOD-2024 `ALP-F64`/`F32`, L1-hot `STR_DICT`, & 1 MiB record-aligned framing |
| [`src/msgpack.blood`](src/msgpack.blood) | Zero-schema `MSGPACK_AST` (`DC_TF_MSGPACK = 22`, `ARCH_TF_MSGPACK = 19`): single-pass MessagePack & RFC 8742/8949 CBOR binary map/array columnarizer w/ `O(1)` positional slot parsing, strict canonical verification, 1-level nested map flattening, raw wire key preservation, `ALP-F64`/`F32`, & 1 MiB fast jump-loop frame planning |
| [`src/bson.blood`](src/bson.blood) | Zero-schema `BSON_AST` (`DC_TF_BSON = 23`, `ARCH_TF_BSON = 20`) + POSIX `ustar`/GNU/V7 `.tar` header parser: 100% bijective BSON 1.1 columnarizer (all 19 types), 1-level nested embedded doc (`0x03`) flattening w/ zero-recursion in-place `doc_size` patching, 3-part 12B MongoDB `ObjectId` (`0x07`) decomposition, `ALP-F64`, & L1-hot `STR_DICT` |
| [`src/avropcap.blood`](src/avropcap.blood) | Zero-schema `AVRO_AST` (`DC_TF_AVRO = 24`, `ARCH_TF_AVRO = 21`) & `PCAP_AST` (`DC_TF_PCAP = 25`, `ARCH_TF_PCAP = 22`): embedded-schema Apache Avro 1.11.1 OCF columnarizer (recursive nested `record` flattening, unions, `enum`, `fixed(N)`, `ALP-F64`/`F32`, sync-marker elision) & classic `libpcap`/Wireshark `PCAPNG` flow-dictionary + per-flow TCP/IP delta + deterministic RFC 1071 checksum elision + flow-grouped payload compression |
| [`src/parqstl.blood`](src/parqstl.blood) | Zero-schema `PARQUET_AST` (`DC_TF_PARQUET = 26`, `ARCH_TF_PARQUET = 23`) & `STL_AST` (`DC_TF_STL = 27`, `ARCH_TF_STL = 24`): Thrift Compact `PageHeader` parser (`PLAIN` `INT64`/`DOUBLE`/`INT32`/`FLOAT`/`BYTE_ARRAY` + bijective Hybrid RLE/Bit-Packed `RLE_DICTIONARY` unpack/repack w/ reused `DcEncWs`/`DcDecWs`) & Binary 3D STL 4,096-vertex ring cache + 100% pure-integer deterministic geometric face-normal predictor (`stl_predict_normal_int`) + `±127` ULP residuals |
| [`src/biotab.blood`](src/biotab.blood) | Zero-schema `VCF_AST` (`DC_TF_VCF = 28`, `ARCH_TF_VCF = 25`) & `SAM_AST` (`DC_TF_SAM = 29`, `ARCH_TF_SAM = 26`): multi-sample & sites-only VCFv4.x columnarizer (adaptive-slope `GT:AD:DP:GQ:PL` decorrelation + causal VCF-spec `INFO` `AC`/`AN`/`DP`/`AF` prediction) & SAM v1.x codec (causal `(POS, PNEXT)` mate-pair dedup, zero-reference 4 KiB sliding-window consensus `SEQ`, chunked Order-1 `FSE10` Phred `QUAL`, & multi-template `TAGS`) |
| [`src/geotab.blood`](src/geotab.blood) | Zero-schema `GEOJSON_AST` (`DC_TF_GEOJSON = 30`, `ARCH_TF_GEOJSON = 27`) & `SHP_AST` (`DC_TF_SHP = 31`, `ARCH_TF_SHP = 28`): RFC 7946 GeoJSON bijective text-skeleton + 2D/3D coordinate-run extractor (1-bit Polygon closing elision, anchor `D1` + adaptive `D1`/`D2`/`PARALLELOGRAM`) & ESRI Shapefile `.shp` columnarizer (1-bit deterministic `bbox` elision, SIGMOD-2024 exact `ALP-F64` `10^0..10^9`, per-part `D1`/`D2`/`PARA`) |
| [`src/mlsci.blood`](src/mlsci.blood) | Zero-schema `SAFETENSORS_AST` (`DC_TF_SAFETENSORS = 32`, `ARCH_TF_SAFETENSORS = 29`) & `NETCDF_AST` (`DC_TF_NETCDF = 33`, `ARCH_TF_NETCDF = 30`): HuggingFace `.safetensors` mixed-dtype AI/LLM checkpoint router (all 15 dtypes, zero-trap 4× SWAR `BF16` split/merge, 5-bit `F16` + 11-bit mantissa pack, direct `FSE10`/`HUF` on `FP8`/`I8`, `ALP` on `F32`/`F64`) & Unidata NetCDF-3 `CDF\x01`/`CDF\x02` 2D/3D spatial-temporal scientific grid codec (2D MED, `ALP-F64 + 2D-MED`, parallel `MED16_V3`, & 3D `{2D-MED, T1, 3D-TMED}` multi-record de-interleaving) |
| [`src/logxml.blood`](src/logxml.blood) | **NEW `v1.36.0`** Zero-schema `LOG_AST` (`DC_TF_LOG = 34`, `ARCH_TF_LOG = 31`) & `XML_AST` (`DC_TF_XML = 35`, `ARCH_TF_XML = 32`): unified 13-codec bijective column engine (`CONST`, `DICT`/`DICT16`, `INT_D1`/`FOR`, `DECIMAL`, `IPV4` 4-plane+dict, `ISO_TS`, `CLF_TS`, `BSD_TS`, `HEX_PACK`, `PFX_INT`, `SUB_TPL` URL-path & variable-count word-dictionary coding, `STR_PFX`), Apache/Nginx CLF + RFC 5424/ISO/BSD CLP template-columnarizer, & single-pass XML/GPX/KML tag-shape event tokenizer |
| [`src/archive.blood`](src/archive.blood) | Bounded-RAM 32-core pooled-wave `STPK` v1 modality-aware seekable multi-file directory archiver (`pack`/`list`/`unpack --only`/`verify`, `O(1)` OS `pread` seek + manifest listing, strict path-traversal/symlink/duplicate protection, per-file `FileHints` & streaming Arrow/Protobuf/MsgPack/CBOR/BSON/Avro/PCAP/Parquet/STL/VCF/SAM/GeoJSON/Shapefile/GeoTIFF/Safetensors/NetCDF-3/Log-XML/FITS planners) |
| [`src/bwt.blood`](src/bwt.blood) | In-place O(n) SA-IS BWT up to 8 MiB (`100%` loop-proved) + pre-adjusted LF (`pre_thist` reuse) & zero-trap 64B-buffered 32×8-way anchored InvBWT |
| [`src/archival.blood`](src/archival.blood) | `MED16_V3` (+ FITS `xor80` & 16b GeoTIFF/NetCDF), `ARCH_TF_FLOAT`/`PCM`/`COLTEXT`/`IMG8`/`DNA`/`SPATIAL`/`SQLITE`/`WASM`/`ARROW`/`PROTO`/`MSGPACK`/`BSON`/`AVRO`/`PCAP`/`PARQUET`/`STL`/`VCF`/`SAM`/`GEOJSON`/`SHP`/`SAFETENSORS`/`NETCDF`/`LOG`/`XML` parallel bypass, `arch-fast` (`FASTDEC_V2` w/ zero-alloc fused `pre_thist`) & `arch-max` (3-stage JS + 2B-aligned Neyman–Pearson ML `ARCH_TF_SPLIT` + 256K LZP + x86 + phase-aware ARM64/Alpha/RISC-V BCJ + 12-tile `QLFC-v9`) |
| [`src/container.blood`](src/container.blood) | Container framing (`STR5`, `S5RP`, `S5PK`), **zero-schema POSIX `.tar` modality-aware stream splitter (`tar_plan_frames` + live `CStream.process_tar_stage`)**, unified `FileHints` + record/row-aligned bounded-RAM `CStream` Unix pipe flushing, generalized 32T parallel `decompress_var_wave` & bounded-RAM `decompress_arch_var_wave`, FASTCOVER `Dict.train`, `XOR(K,1)` & SIMD MDS `RS(K, M)` FEC, `STSK` seek index, bounded-RAM file streaming/verify, **20 `@export` C11 ABI v1.2 functions** |
| [`src/rs_wide.blood`](src/rs_wide.blood) | Wide-stripe high-rate `RS(K, M)` (`K + M <= 256`): 0-mult 1-drop XOR, adaptive $O(N \log e + e^2)$ Top-$Q$ LCH-FFT Syndrome with fused 1-pass `u8x64` butterflies, and $O(N \log N)$ FWHT (`arXiv:2611.39008`) vanishing polynomial + LCH formal derivative |
| [`src/cli.blood`](src/cli.blood) | CLI (`pack`, `list`, `unpack --only`, `compress`, `decompress`, `STPK`-aware `verify` & `inspect`, `train-dict`, `seek`, `bench`, `--block-size`, `--fec-k`, `--fec-m`, `--dict`, bounded-RAM `-` stdin/stdout streaming pipes) |
| [`src/bench.blood`](src/bench.blood) | 22-suite benchmark harness: 4-regime, `STR5-TURBO`, `RS(8,2)` & wide-stripe `RS(K,M)`, 18-domain, Floats & Audio, Columnar Text, 8-Bit Images & Genomics, RISC-V ELFs, 3D LiDAR/PLY & ECG/Seismic, SQLite 3 & WebAssembly, `ALP` `.npy` & Arrow IPC, Integer `.npy` & Protobuf, MessagePack/CBOR & NASA FITS 16-bit, MongoDB BSON & POSIX `.tar`, Apache Avro OCF & PCAP/PCAPNG, Apache Parquet & Binary 3D STL, Bioinformatics VCF & SAM, Geospatial GeoJSON / Shapefile / 8 & 16-Bit GeoTIFF, HuggingFace `.safetensors` & Scientific NetCDF-3, **Server Logs / Syslog & XML / GPX Markup**, hardware DDR5 roofline & Shannon entropy bounds |
| [`src/stratos_tests.blood`](src/stratos_tests.blood) | **44 release unit tests**, `@budget(max_heap_allocs: 0)`, adversarial corruption/FEC/RS/C11-ABI/memory regressions & VM-shrinking fuzz suite — plus compiled 20-export C11 test [`tests/c11_blood_abi_smoke.c`](tests/c11_blood_abi_smoke.c), header-only **C++20 RAII** ([`bindings/cpp/stratos.hpp`](bindings/cpp/stratos.hpp), 7/7 tests), zero-dep **Rust** ([`bindings/rust/`](bindings/rust/), 9/9 tests), **Go** ([`bindings/go/`](bindings/go/), 8/8 tests), **Python 3** ([`bindings/python/stratos.py`](bindings/python/stratos.py), 8/8 tests), **Node.js / TypeScript** ([`bindings/node/`](bindings/node/), 8/8 tests), and CMake/`pkg-config` in [`packaging/`](packaging/) |

</details>

---

## License

Licensed under the [MIT License](LICENSE).
