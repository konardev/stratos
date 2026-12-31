# STRATOS Technical Report — Bounded Long-Range Matching, Wire Spec, Native Fuzzing & 4-Platform Ecosystem (`v1.4.0` → `v1.49.0`)

- **Report Timestamp:** `2026-12-31 15:45 EST` (`v1.49.0`: Bounded LRM `--long`, Frozen STR5 Spec & Golden Vectors, Native `libFuzzer`, 4-Platform Packaging & Dual-Tier Binding Parity)
- **Current Release:** **`v1.49.0`** (Release #46 since `v1.4.0`; `v1.45.0` adversarial hardening `5b220cc` -> `v1.46.0` wild-file audit `90edef6` -> `v1.47.0` core-engine freeze `1900122` -> `v1.48.0` two-tier split `2341824` -> `v1.49.0` LRM + spec + fuzzing + 4-platform ecosystem)
- **Implementation:** **100% Pure [Blood](https://github.com/anomalyco/blood) (`v0.0.25`)** — Native `Workspace` with two zero-`unsafe` build tiers:
  - **Tier A (`stratos-core`, `core/package.blood`):** **12 production modules (`34,520` LOC)** + `core_tests.blood` (`501` LOC) = **13 files (`35,021` LOC)** — lean, auditable general-purpose engine (including bounded **`CODEC_LRM` `--long`**), framing, transport, FEC, and universal structural primitives (`−62.7%` production LOC, `2.7–3.35×` faster cold compile, `−62% to −67%` smaller binaries).
  - **Tier B (`stratos-full`, root `package.blood`):** **36 production modules (`92,602` LOC)** + tests/bench = **40 files (`104,485` LOC)** — `stratos-core` + all 21 hardened zero-schema domain AST modules, `STPK` multi-file archiver, `.tar` modality splitter, and flagship CLI/library.
  - **Strict Hygiene (Both Tiers):** **0 lines of executable `unsafe`**, **0 external C dependencies**, **0 `blood lint` warnings** (verified both at workspace root and in a hermetic standalone copy of `core/` with zero `src/` files).
- **Reference Hardware:** AMD Ryzen 9 9950X3D (32 hardware threads, DDR5), compiled with `blood build --release --opt 3 --lto full` (default `x86-64-v3`)
- **Verification Standard:** All benchmark figures are **Med-5** with **every run verified byte-for-byte exact** against original inputs (`docs/results_blood/91_blood_v1_49_lrm_and_ecosystem.txt`, `docs/results_blood/90_blood_v1_48_tier_split.txt`, `docs/results_blood/88_blood_v1_47_all.txt`: **`485/485` `EXACT=YES`, `EXACT_NO=0`**, `docs/results_blood/89_blood_v1_47_roofline.txt`, and 33 real-world unmodified files in `docs/results_blood/wild_files_audit.txt`: `ALL_EXACT=True`, `STPK SHA=33/33`).

---

## 1. Executive Summary: What Changed in the Last 27 Hours

At campaign start (`2026-12-29 13:45 EST`, **`v1.4.0`**), STRATOS was a clean 10-module pure-Blood general-purpose compressor (`19,179` LOC, `17` unit tests, `4` C11 exports, `0` other language bindings) with several concrete competitive gaps: `STR5-FAST` trailed native C `Zstd -3` by ~8 GB/s on 32T Silesia decode, `STR5-TURBO` trailed `LZ4` on Silesia compress and `C-Blosc2` on 64 MB telemetry decode, `STR5-HIGH` compressed at only `78 MB/s` (`11.2 GB/s` D), `ARCH-MAX` lost to `libbsc` on `mozilla` (`17/18`), `4 KiB RPC-T1` decoded at `95–151 MB/s`, and STRATOS had no zero-schema awareness for modern scientific, AI/ML, imaging, audio, database, serialization, networking, geospatial, CAD/3D, font, or observability formats.

Over the campaign, **45 incremental verified GitHub releases (`v1.4.0` → `v1.48.0`)** closed every core general-purpose gap, expanded STRATOS into a **6-language drop-in ecosystem** with a **seekable multi-file archiver (`STPK`)** and **zero-schema POSIX `.tar` modality splitter**, built and adversarially hardened **21 zero-schema domain AST modules**, and factored the codebase into two clean **100% wire-compatible build tiers (`stratos-core` vs. `stratos-full`)** — all without adding a single `unsafe` block, C dependency, or memory-budget violation:

| Dimension | Start (`v1.4.0`, T+0h) | Current (`v1.48.0`, Two-Tier Split) | Full-Campaign Delta |
|---|---:|---:|---|
| **Pure-Blood Tiers / LOC** | `10` modules / `19,179` LOC | **`stratos-core`: `11` prod (`33,275` LOC)**<br>**`stratos-full`: `35` prod (`91,317` LOC; `39` files / `103,075` LOC total)** | **Two zero-`unsafe` tiers (`0` C deps, `0` lint warnings)** |
| **GitHub Releases Shipped** | `v1.4.0` | **`v1.48.0`** (3-OS Linux/macOS/Win, both `stratos` & `stratos-core`) | **45 verified releases** |
| **Automated Test & Fuzz Coverage** | `17` tests, `6` bench suites | **`65` workspace + `5` hermetic standalone core tests** (`--release`, `--guard`, `--guard=underflow`), 21-AST VM shrinking fuzz (`19,716` edges), **`29` bench suites (`485/485` `EXACT=YES`)** + 33 wild files | **+48 tests, +23 suites, 28 hardening/misfire fixes, cross-tier fail-closed contract, `EXACT_NO=0`** |
| **C11 ABI & Language Ecosystem** | `4` one-shot C11 exports | **`21` zero-`unsafe` C11 ABI v1.3 exports** (`stratos_build_tier()`, `Status.UnsupportedTransform=-18`) + **C++20, Rust, Go, Python 3, Node.js/TS N-API v8**, CMake (`Stratos::stratos` + `Stratos::core`), `pkg-config` | **6 verified zero-dep language bindings across both tiers** |
| **Visual Documentation** | `4` charts | **`27` retina benchmark charts** | **+23 verified charts** |
| **`STR5-TURBO` vs. `LZ4` (Silesia 212 MB)** | `52.89% @ 12.31 C / 28.43 D` | **`52.89% @ 14.43 C / 28.52 GB/s D`** (`1T 4.75 D`, `Source 48.18 D`) | **3-way sweep over native C `LZ4`** |
| **`STR5-FAST` vs. `Zstd -3` (Silesia 212 MB)** | `68.52% @ 6.5 C / 20.44 D` (`1T 1.70`) | **`68.52% @ 6.79 C / 27.03 D`** (`27.47` raw = `72.3%` DDR5, `1T 2.30`, `16T 22.46`, `1.84 MiB` stream RAM) | **5-axis sweep over native C `Zstd -3`** |
| **`STR5-BALANCED` vs. `Zstd -12` (Silesia)** | `71.36% @ 2.2 C / 20.94 D` | **`71.20% @ 2.72 C / 27.33 D`** | **Beats `Zstd -12` ratio at `3.2×` C** |
| **`STR5-HIGH` vs. `Zstd -19` (4 Core Corpora)** | `74.06% @ 78 C / 11.18 D` | **`74.33% @ 159.9 C / 24.49 D`**, `enwik8 69.48%`, `source 83.75%`, `ndjson 92.56%` (`3.44 MiB` RAM) | **Strict 4/4 ratio & 4/4 C sweep** (`FSE12` + `FAM-KT`, `+0.44 pp > Zstd -19 73.89%`) |
| **`ARCH-FAST` (Silesia 212 MB)** | `75.78% @ 310 C / 2.02 GB/s D` | **`76.26% (1.899 bpb) @ 389 C / 2.47 GB/s D`** (`Wiki 2.71`, `Source 2.81`, `JSON 27.7`, `Tel 7.50`) | **`+0.48 pp` & `5.83×` `libbsc BWT` D** |
| **`ARCH-MAX` vs. `libbsc BWT` (18 Domains)** | `17/18` (`mozilla` lost; Silesia `77.35%`) | **`18/18` (100% sweep!) — Silesia `78.03% (1.757 bpb) @ 260 C / 544 D`**, `enwik8 76.07% @ 447 D`, **`mr 83.10%`**, **`ood5 70.41%`** | **`> 78.00%` (`< 1.76 bpb`), 18/18 smaller & faster D, strictly `<= 128 MiB` RAM** |
| **Telemetry 64 MB vs. `C-Blosc2` (Zero Schema)** | `33.89 C / 31.02 D` (lost D) | **`79.71% @ 39.15 C / 41.77 GB/s D`** (`fast 81.08% @ 29.98 / 39.05 D`, **`Auto vs Oracle32 = 0.33%`!**) | **3-way sweep over `C-Blosc2` w/ zero schema & `<1%` auto overhead** |
| **Real-World Wild Files (33 Files, 431.99 MB)** | Untested | **`ARCH-MAX 303.01 MB (29.86%)`**, **`FAST 311.25 MB (27.95%)`**, `STPK 302.99 MB` (`SHA=33/33`, `ALL_EXACT=True`) | **`-15.99 MB < Zstd -19` & `-13.64 MB < libbsc -b4`** |
| **1T 4 KiB `RPC-T1` + Dict (`<256 KiB` RAM)** | `54.2% / 65.5% @ 95–151 D` | **`58.91% @ 756 D (5 µs)` / `70.21% @ 1,351 D (3 µs)` / Dict JSON `81.66% (5.45×) @ 1,001 D`** | **`7.7–8.6×` faster 4K D, `+4.7 pp`, `5.45×` dict JSON** |
| **Wide-Stripe Erasure Coding (`RS(K, M)`)** | `K<=32, M<=8` only | **`RS(240,16)` `32–58 GB/s`, `RS(224,32)` `139 GB/s` 1-drop, `RS(192,64)` FWHT+LCH** | **Full `K+M <= 256` Pure-Blood SIMD LCH-FFT/FWHT** |
| **`STSK` 212 MB 4 KiB Random Seek (`p50`)** | `0.684 ms` | **`0.274–0.331 ms`** (`0.019 ms` index load) | **`2.1–2.5×` lower seek latency** |
| **Multi-File Archives & Live Unix Pipes** | Single-file buffer CLI only | **`STPK` (`pack`/`list`/`unpack --only`/`verify`)**, bounded-RAM `-` pipes, **zero-schema `.tar` splitter (`82.70%`)** | **`+17.1 to +17.5 pp` smaller than `tar \| Zstd -19`** |
| **Zero-Schema Domain Codecs** | `STRD_V2`, `MED16_V2`, x86 BCJ | **35+ zero-schema domain codecs** across 23 new modules | **Beats `FLAC -8`, `WebP-LL`, `JPEG-LS`, `PyArrow ZSTD`, `NetCDF4`, `fastavro`, `libbsc`, `Zstd -19`** |

---

## 2. Two-Tier Architecture (`v1.48.0`: `stratos-core` vs. `stratos-full`)

STRATOS is structured as a native Blood `v0.0.25` [`workspace.blood`](../workspace.blood) with two zero-`unsafe`, 100% wire-compatible packages separated by the compile-time/runtime [`DomainDispatch`](../core/src/domain_dispatch_core.blood) service (`CoreDomainDispatch` vs. `FullDomainDispatch`):

| Metric (`v1.48.0` Verified) | Tier A: `stratos-core` (`core/package.blood`) | Tier B: `stratos-full` (root `package.blood`) | Delta (`core` vs. `full`) |
|---|---:|---:|---|
| **Production Modules / LOC** | **`11` modules / `33,275` LOC** (`12` / `33,651` w/ tests) | **`35` modules / `91,317` LOC** (`39` / `103,075` total) | **`−24` modules / `−63.6%` prod LOC** |
| **Cold Full-LTO CLI Compile (fresh `--db`)** | **`10.24 s`** (standalone) | **`34.26 s`** (workspace) | **`3.35×` faster (`−70.1%`)** |
| **Cold Full-LTO `cdylib` Compile (fresh `--db`)** | **`10.12 s`** (standalone) | **`27.46 s`** (workspace) | **`2.71×` faster (`−63.1%`)** |
| **Linux `x86_64` Stripped CLI / `cdylib`** | **`1.57 MiB` (`1,649,672 B`) / `1.63 MiB` (`1,710,632 B`)** | **`4.75 MiB` (`4,985,064 B`) / `4.29 MiB` (`4,502,632 B`)** | **`−66.9%` CLI / `−62.0%` `.so`** |
| **macOS `arm64` Stripped CLI / `cdylib`** | **`1.33 MiB` (`1,395,120 B`) / `1.35 MiB` (`1,412,528 B`)** | **`3.98 MiB` (`4,170,848 B`) / `3.60 MiB` (`3,774,960 B`)** | **`−66.6%` CLI / `−62.6%` `.dylib`** |
| **Windows `x86_64` Full-LTO CLI / `cdylib`** | **`1.65 MiB` (`1,734,144 B`) / `1.66 MiB` (`1,744,384 B`)** | **`5.04 MiB` (`5,285,376 B`) / `4.46 MiB` (`4,676,608 B`)** | **`−67.2%` CLI / `−62.7%` `.dll`** |
| **C11 ABI v1.3 `stratos_build_tier()`** | **`1` (`STRATOS_BUILD_TIER_CORE`)** · 21 exports | **`2` (`STRATOS_BUILD_TIER_FULL`)** · 21 exports | Identical ABI & wire format |
| **Cross-Tier Wire Contract** | Decodes all core streams; returns **`Status.UnsupportedTransform` (`-18`)** on domain-only frames (zero traps) | Decodes **100%** of `stratos-core` & `stratos-full` streams bit-exactly | Fail-closed, zero silent misdecode |
| **Silesia `FAST` / `ARCH-MAX` (Med-5)** | `68.52% @ 7.62 / 28.50 GB/s` · `78.03% @ 267 / 509 M` | `68.52% @ 6.86 / 27.17 GB/s` · `78.03% @ 256 / 536 M` | **Zero regression** |
| **Telemetry 64 MB `TURBO` / `FAST` (Med-5)** | `79.71% @ 31.9 / 44.05 GB/s` · `81.07% @ 24.7 / 40.27 GB/s` | `79.71% @ 40.5 / 42.13 GB/s` · `81.08% @ 29.0 / 39.14 GB/s` | **Zero regression (`Auto vs Oracle32 = -0.43%`)** |
| **Wide `RS(240,16)` 15 MiB LCH-FFT** | `38.39 GB/s` Enc / `39.81 GB/s` 16-Drop | `54.59 GB/s` Enc / `47.82 GB/s` 16-Drop | Identical `core/src/rs_wide.blood` |

### 2.1 Tier A — `stratos-core`: Core Engine, Universal Primitives & Transport (`core/src/` · 13 Files · 35,021 LOC)

| Module | LOC | Responsibility |
|---|---:|---|
| [`core/src/core.blood`](../core/src/core.blood) | 1,037 | Public profiles (`Rpc`, `RpcRatio`, `Turbo`, `Fast`, `Balanced`, `High`, `ArchivalFast`, `ArchivalMax`), **`FLAG_LONG_RANGE = 1 << 6`**, **`ABI_VERSION = 1.3`**, `BUILD_TIER_CORE/FULL`, **`Status.UnsupportedTransform` (`-18`)**, `is_domain_dc_tf`/`is_domain_arch_tf`, 64B `StreamStateC`, `hash64` + streaming hasher, compile-time LUTs, SIMD primitives |
| [`core/src/entropy.blood`](../core/src/entropy.blood) | 3,263 | 1/4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 & 1×5 decode, `Sparse3`/`Mask3`/nibble-RLE), 3-stream FSE/tANS (`KL_LOG2_STEP`, 1-byte predefined FSE, `FSE_MODE_PACKED`), 4-stream `FSE10`, analytical **`FSE12`** (`arXiv:2612.05965`), & zero-header **`FAM-KT`** (`arXiv:2605.20826`) |
| [`core/src/lz.blood`](../core/src/lz.blood) | 4,978 | `STR5-TURBO` lock-free LZ, `RPC-T0/T1` (call-free fast leaf, pre-digested 2-way `dict_htab`, compact 4K `smode=5` + cached dict HUF LUT), `DC5` (`fast`, `balanced` L2-hot 512 KiB, `high` L3-lean `256K`-root `1 MiB` `BT4` + `2-way 128K hash5` + `OPT_WIN_BT = 4096` + zero-trap `u`-fused BMI2 sequence leaf + full-SIMD `dc_compress_dict`) |
| [`core/src/lrm.blood`](../core/src/lrm.blood) | 674 | **NEW `v1.49.0`** Bounded Long-Range Matching (`CODEC_LRM = 6`, `--long`): shift-invariant content-defined 12-byte anchor 2-way `8 MiB` hash table, `32 MiB` default / `64 MiB` hard-capped ring, repeat-distance varint + `DC5-Fast` payload, strict OOM/fuzz validation, zero-copy `lrm_stitch_oneshot` & streaming `lrm_stitch_ring` (`<= 128 MiB` receiver RAM) |
| [`core/src/flt.blood`](../core/src/flt.blood) | 3,011 | Extracted universal **`FLT_AST`** (`BF16`/`FP16`/`F32`/`F64`, `.npy` float v1–v3, SIGMOD-2024 exact `ALP-F64`/`F32`, SWAR `rol1`) + shared columnar integer/plane primitives |
| [`core/src/ast.blood`](../core/src/ast.blood) | 5,810 | Universal structural primitives only: 4-quarter stride detector w/ deepest-trough shortcut, `u8x32` `STRD_V2` + `STRD_ENC_PACK`, decoupled 8-strip AVX2 `MED16_V2`/`MED16_HDR` (FITS + PGM16), zero-stall SWAR x86 `BijE8E9` + `ARM64 BL`/`Alpha BSR`/`RISC-V JAL+AUIPC` BCJ, 5-of-6 midpoint bypass, & `DomainDispatch` hook |
| [`core/src/bwt.blood`](../core/src/bwt.blood) | 1,731 | In-place $O(n)$ SA-IS BWT up to 8 MiB (100% loop-proved, zero `unsafe`) + pre-adjusted LF (`pre_thist` reuse) & zero-trap 64B-buffered `32×8-way` anchored InvBWT |
| [`core/src/archival.blood`](../core/src/archival.blood) | 6,386 | `MED16_V3` (unbiased 16-tap integer NLMS + 32-bucket KT6 carryless range coding), `arch-fast` (`FASTDEC_V2` 4-way split rANS w/ fused `pre_thist`), & `arch-max` (3-stage JS + depth-2 2B-aligned Neyman–Pearson ML `ARCH_TF_SPLIT` + 256K LZP + BCJ + 16-tile zero-dilution **`QLFC-v10`**) |
| [`core/src/rs_wide.blood`](../core/src/rs_wide.blood) | 1,107 | Wide-stripe high-rate `RS(K, M)` (`K + M <= 256`): 0-mult 1-drop XOR, adaptive $O(N \log e + e^2)$ Top-$Q$ LCH-FFT Syndrome w/ fused `u8x64` butterflies, and $O(N \log N)$ FWHT (`arXiv:2611.39008`) vanishing polynomial + LCH formal derivative |
| [`core/src/container.blood`](../core/src/container.blood) | 5,387 | `STR5`, `S5RP`, `S5PK` containers, `STSK` seek index w/ full boundary+checksum validation, boxed zero-copy `WorkerEnc`/`WorkerDec` 32-shard pools, generalized 32T variable-frame & archival wave decoders, bounded-RAM `CStream`/`DStream`, FASTCOVER `Dict.train`, `XOR(K,1)` & MDS `RS(K,M)` FEC, & shared `abi_*` implementations |
| [`core/src/domain_dispatch_core.blood`](../core/src/domain_dispatch_core.blood), [`core/src/core_cli_entry.blood`](../core/src/core_cli_entry.blood), [`core/src/core_tests.blood`](../core/src/core_tests.blood) | 945 | `DomainDispatch` service, fail-closed `CoreDomainDispatch` (`Status.UnsupportedTransform` on domain TFs), **21 Core C11 ABI v1.3 `@export` entrypoints**, lean `stratos-core` CLI (`compress`, `decompress`, `verify`, `inspect`, `seek`, `tier`, `bench-core`), & 5 standalone core/fail-closed unit tests |

### 2.2 Tier B Extras — `stratos-full`: Full Dispatch, `STPK`, `.tar` Splitter, CLI, Tests & 21 Domain AST Modules (`src/` · 27 Files · 69,424 LOC)

- **Full Dispatch, Archiver & Harnesses (6 files · 14,193 LOC):** [`src/domain_dispatch_full.blood`](../src/domain_dispatch_full.blood) (`FullDomainDispatch`, `.tar` modality splitter, 21 Full C11 ABI v1.3 `@export` entrypoints), [`src/archive.blood`](../src/archive.blood) (`STPK` v1 seekable multi-file directory archiver), [`src/cli.blood`](../src/cli.blood) (flagship `stratos` CLI), [`src/bench.blood`](../src/bench.blood) (29-suite benchmark harness), [`src/stratos_tests.blood`](../src/stratos_tests.blood) & [`src/stratos_adv_tests.blood`](../src/stratos_adv_tests.blood) (60 full/adversarial/cross-tier tests + 2 VM shrinking fuzzers).
- **21 Hardened Zero-Schema Domain AST Modules (`55,231` LOC):** Every module below is **100% pure Blood, zero `unsafe`, zero lint warnings, zero external schema required, 100% bit-exact**, and wired end-to-end across one-shot `Engine`, bounded-RAM `CStream` pipes, the `.tar` splitter, and `STPK`:

| Module | Release | LOC | Transform IDs (`DC`/`ARCH`) | Target Formats & Core Algorithmic Breakthrough |
|---|---:|---:|---|---|
| [`src/media.blood`](../src/media.blood) | `v1.13` / `v1.48` | 1,158 | `12/10` | **`PCM_AST`** (16/24-bit WAV/raw stereo, Levinson–Durbin integer LPC-16 + `FSE10`-quotient residuals; universal `FLT_AST` extracted to `core/src/flt.blood`) |
| [`src/coltext.blood`](../src/coltext.blood) | `v1.16` / `v1.19` | 3,235 | `13/11` | **`COL_TEXT_AST` v2**: multi-template NDJSON (<=8 schemas) & CSV/TSV/Pipe/Semicolon + 10 bijective semantic codecs (`CONST`, `DICT`, `INT_D1`, `UINT16_BIN`, `HEX_PACK`, Hinnant `ISO_TS`, `DECIMAL`, `IPV4`, `PFX_INT`+UUID, `STR_PFX`) |
| [`src/imgbio.blood`](../src/imgbio.blood) | `v1.17` / `v1.34` | 3,756 | `14/12`, `15/13` | **`IMG8_V3`** (PPM/BMP/TGA/8-bit TIFF & GeoTIFF/grayscale: Sub-Green + MED + 12-bucket 2D `e2d` + large-jump-gated 64-slot RGBA cache + 16-strip KT6) & **`DNA_AST`** (FASTQ/FASTA: 2-bit `ACGT` + Bucketed Order-1 `FSE10` Phred) |
| [`src/spatial.blood`](../src/spatial.blood) | `v1.20` / `v1.25` | 1,827 | `17/14` | **`SPATIAL_AST`**: ASPRS LAS 1.0–1.4, Binary LE PLY, Integer `.npy` (`<i8`..`|u1`), KITTI `4×f32 XYZI`, multi-ch `i16`/`i32` ECG/seismic (`LZCNT` bit-cost `{Raw, D1, D2, D3, Q12 LPC-4, XOR}`) |
| [`src/appfmt.blood`](../src/appfmt.blood) | `v1.22` / `v1.24` | 3,391 | `18/15`, `19/16`, `20/17` | **`SQLITE_AST`** (`0x0D` B-tree leaf columnarization + `ALP-F64`), **`WASM_AST`** (9-stream Code-Section disassembler), & **`ARROW_AST`** (Apache Arrow IPC / Feather v2 FlatBuffer parser + typed columns) |
| [`src/proto.blood`](../src/proto.blood) | `v1.25` | 1,770 | `21/18` | **`PROTO_AST`**: canonical varint32 / gRPC 5B / `LE32` Protobuf streams w/ 1-level nested sub-message flattening, `ALP`, & `STR_DICT` |
| [`src/msgpack.blood`](../src/msgpack.blood) | `v1.26` | 1,814 | `22/19` | **`MSGPACK_AST`**: single-pass MessagePack & RFC 8742/8949 CBOR maps/arrays w/ canonical checks, 1-level nested maps, & `ALP` |
| [`src/bson.blood`](../src/bson.blood) | `v1.28` | 1,265 | `23/20` | **`BSON_AST`**: MongoDB BSON 1.1 (all 19 types, 1-level nested docs, 3-part 12B `ObjectId` decomposition) + POSIX `ustar`/GNU/V7 `.tar` header parser |
| [`src/avropcap.blood`](../src/avropcap.blood) | `v1.29` | 2,366 | `24/21`, `25/22` | **`AVRO_AST`** (Apache Avro 1.11.1 OCF embedded-schema recursive flattening & sync elision) & **`PCAP_AST`** (`libpcap`/`PCAPNG` 256-slot flow dict, per-flow TCP/IP deltas, deterministic RFC 1071 checksum elision) |
| [`src/parqstl.blood`](../src/parqstl.blood) | `v1.30` | 2,177 | `26/23`, `27/24` | **`PARQUET_AST`** (Thrift Compact `PageHeader` `PLAIN` + bijective Hybrid RLE/Bit-Packed `RLE_DICTIONARY`) & **`STL_AST`** (4,096-vertex ring cache + 100% pure-integer deterministic face-normal predictor + `±127` ULP residuals) |
| [`src/biotab.blood`](../src/biotab.blood) | `v1.32` | 3,308 | `28/25`, `29/26` | **`VCF_AST`** (VCFv4.x `GT:AD:DP:GQ:PL` + causal `INFO` `AC`/`AN`/`DP`/`AF` sample-sum prediction) & **`SAM_AST`** (SAM v1.x mate-pair dedup + zero-reference 4 KiB sliding-window consensus `SEQ` + Order-1 Phred `QUAL`) |
| [`src/geotab.blood`](../src/geotab.blood) | `v1.34` | 2,302 | `30/27`, `31/28` | **`GEOJSON_AST`** (RFC 7946 text-skeleton + 2D/3D coordinate-run `D1`/`D2`/`PARA` + closing-vertex elision) & **`SHP_AST`** (ESRI Shapefile 1-bit `bbox` elision + exact `ALP-F64`) |
| [`src/mlsci.blood`](../src/mlsci.blood) | `v1.35` | 3,663 | `32/29`, `33/30` | **`SAFETENSORS_AST`** (HuggingFace `.safetensors` all 15 dtypes: 4× SWAR `BF16`, 5+11b `F16`, direct `FSE10` `FP8`/`I8`) & **`NETCDF_AST`** (NetCDF-3 `CDF\x01`/`CDF\x02` 2D MED + 3D `{2D-MED, T1, 3D-TMED}`) |
| [`src/logxml.blood`](../src/logxml.blood) | `v1.36` | 3,864 | `34/31`, `35/32` | **`LOG_AST`** (Apache/Nginx CLF + RFC 5424/ISO/BSD Syslog CLP templates + 13-codec column engine w/ `SUB_TPL`) & **`XML_AST`** (single-pass XML/GPX/KML tag-shape tokenizer w/ prose guard) |
| [`src/ggufsql.blood`](../src/ggufsql.blood) | `v1.38` | 2,606 | `36/33`, `37/34` | **`GGUF_AST`** (quantized LLM GGUF v2/v3 super-block deinterleaving + pure-integer `q_center` recentering + chunked `FSE10`) & **`SQLDUMP_AST`** (`mysqldump`/`pg_dump` `INSERT`/`COPY` + transposed byte-lane hex) |
| [`src/dicomjvm.blood`](../src/dicomjvm.blood) | `v1.39` | 3,449 | `38/35`, `39/36` | **`DICOM_AST`** (DICOM Part 10 + 3D `Med3(W,N,PrevSlice)` KT6 slice coding) & **`DEXCLASS_AST`** (Android Dalvik `.dex` 6-table + 256-op disassembler; Java `.class` global UTF-8 dedup + 202-op JVM disassembler) |
| [`src/yamltoml.blood`](../src/yamltoml.blood) | `v1.40` | 2,024 | `40/37`, `41/38` | **`YAML_AST`** (K8s/CI/OpenAPI multi-slot line-skeleton + `raw_pool` block scalars) & **`TOML_AST`** (`Cargo.lock`/`uv.lock` inline-table splitting, lex-`D1`/`DC5` dicts, UUID/SHA-256 hex packing) |
| [`src/hdf5sst.blood`](../src/hdf5sst.blood) | `v1.41` | 3,160 | `42/39`, `43/40` | **`HDF5_AST`** (HDF5 v0–v3 3D spatio-temporal `ALP`/`ORD`/`MED16`) & **`SST_AST`** (RocksDB v1–v5 / LevelDB / Pebble footer + forward masked-CRC32c pipe sync, `InternalKey` `D1`, `JSON_AST`, Cross-Col Diff `ALP-F64`) |
| [`src/vecfont.blood`](../src/vecfont.blood) | `v1.42` | 2,070 | `44/41`, `45/42` | **`FONT_AST`** (TrueType SFNT bit-exact WOFF2-class triplet split + parallel `fastdec_v2`/`multi-QLFC`) & **`SVG_AST`** (bijective SVG `d`/`points` grammar engine + 45° diagonal coupling + `D1`/`D2`/`D3`/`PARA`) |
| [`src/gltfgcode.blood`](../src/gltfgcode.blood) | `v1.43` | 1,614 | `46/43`, `47/44` | **`GLB_AST`** (Khronos glTF 2.0 `.glb` planar+interleaved buffers, 4-mode indices, `ALP-F32`/`ORD-D3`, verbatim image bypass) & **`GCODE_AST`** (12-axis `D3` trajectory + pure-integer `isqrt` physics-informed FDM extrusion `E`) |
| [`src/tsdbhttp.blood`](../src/tsdbhttp.blood) | `v1.44` | 1,679 | `48/45`, `49/46` | **`METRICS_AST`** (InfluxDB ILP & Prometheus series table + causal per-series Gorilla/TSM + conservation-law cross-column prediction) & **`MBOX_AST`** (`mbox`/MIME & W3C HAR 1.2 w/ 100% bit-exact canonical Base64 decoding & random attachment bypass) |

---

## 3. Core Engine & Transmission Benchmarks (`v1.47.0` Verbatim Full-LTO)

All numbers below are verbatim from [`docs/results_blood/88_blood_v1_47_all.txt`](results_blood/88_blood_v1_47_all.txt) and [`docs/results_blood/89_blood_v1_47_roofline.txt`](results_blood/89_blood_v1_47_roofline.txt) (AMD Ryzen 9 9950X3D, Med-5, every run byte-exact).

### 3.1 Regime 1 — 1T RPC, Micro-Messages, Dictionaries & FEC (`<256 KiB` RAM)

- **`silesia.bin` 4 KiB / 16 KiB / 64 KiB / 256 KiB:**
  - `RPC-T0`: `42.28%` (`3,616 D`, `1 µs`) · `47.21%` (`3,932 D`, `4 µs`) · `52.10%` (`4,391 D`, `15 µs`) · `53.69%` (`4,796 D`, `59 µs`)
  - `RPC-T1` (`smode=5` + predefined FSE): **`58.91%` (`731 D`, `6 µs`)** · `61.61%` (`1,300 D`) · **`65.42%` (`1,654 D`)** · `66.80%` (`1,734 D`)
- **`ndjson_logs` 4 KiB / 64 KiB:** `RPC-T0` `55.34%` (`5,456 D`, `1 µs`) / `71.95%` (`6,578 D`, `10 µs`); `RPC-T1` **`70.21%` (`1,359 D`, `3 µs`)** / **`82.55%` (`2,472 D`, `24 µs`)**
- **FASTCOVER 30 KiB Trained Dictionary on 4 KiB NDJSON:** `RPC-T0` `55.21% → 72.74%` (`+17.53 pp` @ `442.7 C / 2,742.1 D MB/s`); `RPC-T1` **`70.17% → 81.66%` (`5.45×`!) @ `136.8 C / 977.8 D MB/s`**
- **MDS `RS(8,2)` SIMD FEC (64 KiB):** `0.002 ms` parity, `0.023 ms` 2-drop recovery+decode, **`148.7 KiB` Enc / `169.3 KiB` Dec** (`<256 KiB`)
- **Wide-Stripe LCH-FFT + FWHT `RS(K, M)` (`K + M <= 256`):**
  - `RS(240, 16)` (15 MiB): **`48.28 GB/s` Enc (`0.33 ms`) / `37.48 GB/s` 16-Drop (`0.42 ms`)**
  - `RS(224, 32)` (14 MiB): **`30.70 GB/s` Enc (`0.48 ms`) / `96.45 GB/s` 1-Drop (`0.15 ms`) / `23.69 GB/s` 32-Drop (`0.62 ms`)**
  - `RS(192, 64)` (12 MiB, FWHT `arXiv:2611.39008`): **`20.37 GB/s` Enc (`0.62 ms`) / `12.49 GB/s` 64-Drop (`1.01 ms`)**

### 3.2 Regimes 2, 3 & 4 — Datacenter, Structured Telemetry, Bypass & Archival (32T)

| Workload | `turbo` (R / C / D) | `fast` (R / C / D) | `balanced` (R / C / D) | `high` (R / C / D) | `arch-fast` (R / C / D) | `arch-max` (R / C / D) |
|---|---|---|---|---|---|---|
| **`silesia.bin`** (212 MB) | **52.89%** · `14.43 / 28.52 G` (`1T 4.75 G`) | **68.52%** · `6.79 / 27.03 G` (`1T 2.30 G`, `16T 22.46 G`, `16M 1.01 ms`) | **71.20%** · `2.72 / 27.33 G` | **74.33%** · `159.9 M / 24.49 G` | **76.26%** · `389 M / 2.47 G` | **78.03%** (`1.757 bpb`) · `260 M / 544 M` |
| **`enwik8`** (100 MB) | **45.35%** · `10.42 / 33.70 G` | **61.88%** · `5.37 / 30.50 G` | **64.94%** · `1.95 / 27.56 G` | **69.48%** · `115.6 M / 20.82 G` | **73.32%** · `267 M / 2.71 G` | **76.07%** (`1.915 bpb`) · `112 M / 447 M` |
| **`real_source_code`** (41 MB) | **66.76%** · `15.50 / 48.18 G` | **78.06%** · `6.71 / 33.32 G` | **80.48%** · `2.65 / 28.88 G` | **83.75%** · `131.4 M / 22.04 G` | **84.25%** · `184 M / 2.81 G` | **85.75%** (`1.140 bpb`) · `98 M / 648 M` |
| **`ndjson_logs`** (68 MB) | **73.52%** · `20.35 / 46.60 G` | **92.56%** · `7.23 / 39.30 G` | **92.56%** · `7.66 / 41.32 G` | **92.56%** · `6.53 G / 34.76 G` | **92.56%** · `8.76 G / 27.67 G` | **92.56%** (`0.595 bpb`) · `8.36 G / 41.74 G` |
| **`binary_telemetry`** (64 MB) | **79.71%** · `39.15 / 41.77 G` | **81.08%** · `29.98 / 39.05 G` (`0.33%` oh, `1T 7.19 G`) | — | — | **82.37%** · `1.98 G / 7.50 G` | **82.60%** · `951 M / 2.21 G` |
| **`telemetry_1gib`** (1 GiB) | **80.90%** · `26.59 / 28.38 G` | **81.95%** · `24.89 / 26.69 G` (`2.27%` vs Oracle32) | — | — | — | — |
| **`random_incomp`** (16 MB) | — | **0.00%** · `45.89 / 44.08 G` (`45.17 G` raw) | — | — | **0.00%** · `40.14 / 44.92 G` | **0.00%** · `43.11 / 41.83 G` |

- **18/18 Archival Domain Sweep Over Native C `libbsc BWT`:** Preserved 100% (BOTH smaller AND faster decode!) — including `mr` **83.10%** (`1.352 bpb`, `+2.61 pp`, `670.3 D`, `9.31× libbsc`), `ood5` **70.41%** (`+2.20 pp`, `819.4 D`, `9.31×`), `x-ray` **58.20%** (`3.344 bpb`, `348.9 D`, `9.69×`), `sao` **37.38%** (`5.010 bpb`, `185.6 D`), `ooffice` **64.90%** (`+6.44 pp`, `4.04×`), `mozilla` **68.65%** (`255.3 D`, `2.06×`), `ood1` **72.91%** (`356.8 D`), `enwik8` **76.07%** (`446.6 D`, `1.04×`), `webster` **82.94%** (`590.6 D`), `nci` **95.99%** (`859.5 D`), and `ood6` ZIPs (`17.3–18.8 GB/s` bypass).
- **`STSK` Random Seek (212 MB Archive, 405 entries):** Index load **`0.012 ms`**, 4 KiB range read **`0.327 ms p50`**.
- **Verified Streaming & Fresh-Process Archival Receiver Memory Ceilings (`v1.47.0`):**
  - `RPC / FEC`: **`0.17 MiB` Enc / `0.17 MiB` Dec** (`< 256 KiB` ceiling)
  - `FAST`: **`1.84 MiB` Enc / `0.90 MiB` Dec**
  - `HIGH`: **`3.44 MiB` Enc / `0.90 MiB` Dec** (`< 4.00 MiB` ceiling)
  - `ARCHIVAL_MAX` Streaming: **`14.28 MiB` Enc / `3.88 MiB` Dec**
  - **Fresh-Process One-Shot Archival Receiver (`<= 128 MiB` Ceiling):** `1,000,000`-frame `ARCH-FAST` (`32T`) **`62.30 MiB` WS / `99.30 MiB` Priv** (`4T` `62.02 / 99.07`); `1,000,000`-frame `ARCH-MAX` (`32T`) **`80.63 MiB` WS / `115.91 MiB` Priv** (`4T` `75.33 / 110.50`); `8 MiB` uniform `enwik8` `ARCH-MAX` (`32T`) **`116.14 MiB` WS / `112.66 MiB` live heap**.

### 3.3 Hardware Roofline & Shannon Entropy Bounds (`89_blood_v1_47_roofline.txt`)

- **Physical DDR5 `memcpy` (256 MiB, 32T):** `24.98 GB/s` stream (`49.96 GB/s` R+W bus). Full Silesia `STR5-FAST` decompression achieves **`27.47 GB/s` raw (`27.06 GB/s` checked) = `72.3%` of the physical DDR5 copy bus**!
- **Shannon Entropy ($H_0$ / Order-1 $H_1$ → `ARCH-MAX` actual bpb):**
  - `silesia.bin`: `6.362 / 4.701` → **`1.757 bpb`** (`-2.944 bpb` below $H_1$)
  - `enwik8`: `5.080 / 3.886` → **`1.915 bpb`** (`-1.971 bpb`)
  - `real_source_code.bin`: `4.775 / 3.469` → **`1.140 bpb`** (`-2.329 bpb`)
  - `ndjson_logs.jsonl`: `5.097 / 3.111` → **`0.595 bpb`** (`-2.516 bpb`)
  - `binary_telemetry.bin`: `5.762 / 4.405` → **`1.392 bpb`** (`-3.013 bpb`)
  - `sao` (StarCat): `7.525 / 5.835` → **`5.010 bpb`** (`-0.826 bpb`)
  - `mr` (16b MRI): `3.684 / 3.217` → **`1.352 bpb`** (`-1.865 bpb`)
  - `x-ray` (16b XR): `6.605 / 5.579` → **`3.344 bpb`** (`-2.236 bpb`)
  - `random_incompressible.bin`: `8.000 / 7.997` → **`8.000 bpb`** (`+0.003 bpb` from Pigeonhole floor)

---

## 4. Zero-Schema Domain SOTA Matrix (`stratos-full` Suites 7–29, Verbatim `v1.47.0`–`v1.48.0`)

Every result below requires **zero schema, zero flags, and restores the exact original input byte-for-byte** (verified across one-shot, live bounded-RAM `stdin|stdout` pipes, and `STPK`):

| Domain Category | Benchmarks (Suite) | STRATOS `stratos-full` Best Ratio & Speed | Best Native C / Dedicated Competitor | Verified Advantage |
|---|---|---|---|---|
| **AI/LLM Checkpoints & Float Tensors** | `BF16`, `FP16`, `F32`, `F64`, `.npy` (S7, S13, S14), `.safetensors` (S21), `GGUF` (S23) | `BF16` **37.40%** (`24.6G` D) · `FP16` **20.72%** (`22.9G` D) · `F32` **58.74%** (`20.3G` D) · `F64` **93.27%** (`14.85×`) · `GPS f64` **94.84%** (`19.4×`) · `Safetensors` **34.32% / 24.39%** (`10–14.8G` D) · `GGUF Q4_K_M` **6.31%** (`4.9G` D) / `Q8_0+Q4_0` **8.75%** (`6.5G` D) | `libbsc -b4`: `36.2 / 17.8 / 11.7 / 44.9 / 80.9 / 32.8 / 22.1 / 1.86 / 4.42%`<br>`Zstd -19`: `25.3 / 11.4 / 8.4 / 42.9 / 77.6 / 23.3 / 20.7 / 2.03 / 4.96%` | **`+1.2 to +50.4 pp`** over `Zstd -19`/`libbsc`; **`3.11×` MORE GGUF savings** than `Zstd -19`; `10–27 GB/s` D |
| **Lossless Audio, Images & Medical** | 16/24b WAV (S7), 4K RGB/RGBA (S9), FITS 16b (S15), 8/16b GeoTIFF (S20), 3D CT & 12b X-Ray DICOM (S24) | 16b WAV **46.58%** (`5.3G` D) · 24b WAV **38.42%** (`7.7G` D) · 4K Photo **81.89%** (`924M` D) · RGBA UI **90.90%** (`1.45G` D) · FITS **63.42%** · 8b/16b GeoTIFF **63.47% / 74.15%** · 3D CT DICOM **73.81%** (`714M`) · 12b Mammo **67.42%** (`832M`) | `FLAC -8`: `45.85% / 38.12%`<br>`WebP-LL`: `79.95% / 90.62% / 62.33%`<br>`JPEG-LS*`: `72.38% / 66.38%` (drops DICOM hdr!) | **Beats dedicated `FLAC -8` (`8–16×` D), `WebP-LL` (`80–188×` C), & `JPEG-LS*` (`6–9×` C, preserving 100% DICOM/GeoKeys!)** |
| **Databases, Analytics & Scientific Grids** | SQLite 3 (S12), Arrow IPC (S13), Avro OCF (S17), Parquet `PLAIN`/`DICT` (S18), NetCDF-3 (S21), SQL Dumps (S23), HDF5 (S26), RocksDB/LevelDB SST (S26) | SQLite **91.75% / 90.84%** · Arrow **90.32%** (`9.5–10G` D) · Avro **94.72%** (`19×`) · Parquet **93.75% / 76.23%** · NetCDF-3 **62.18% / 63.23%** · SQL Dump **96.70% / 96.80%** (`31×`) · HDF5 **48.63% / 78.62%** · RocksDB/LevelDB **94.76% / 89.35%** | `PyArrow ZSTD`: `69.74%` (Arrow), `90.44% / 55.40%` (`ZSTD-19` Parquet)<br>`fastavro zstd`: `72.14%`<br>`NetCDF4 shuf+zlib`: `53.33% / 44.65%`<br>`libbsc`: `30.7–92.6%` | **`3.13×` < PyArrow ZSTD** on Arrow, **`5.28×` < fastavro zstd**, **`1.53–1.88×` < PyArrow Parquet ZSTD-19**, **`+8.9–18.6 pp` > NetCDF4**, **`+18–20 pp` > `libbsc`** on HDF5! |
| **3D, CAD, Vector, Fonts & Geospatial** | LAS/KITTI/PLY/ECG/Seismic (S11), STL (S18), GeoJSON/Shapefile (S20), TrueType `.ttf` & SVG (S27), glTF `.glb` & G-Code (S28) | LAS **79.12%** · KITTI **43.05%** · PLY **62.77%** · ECG **66.40%** · Seismic **75.34%** · STL **91.23%** (`11.4×`) · GeoJSON **95.56%** (`22.5×`) · `.shp` **93.11%** (`14.5×`) · `.ttf` **57.17% / 57.38%** · SVG **85.24% / 90.16%** (`10.2×`) · `.glb` **90.74% / 91.83%** (`12.2×`) · G-Code **96.39% / 97.10%** (`34.5×`) | `libbsc -b4`: `9.4–87.9%`<br>`Zstd -19`: `7.4–88.1%`<br>`WOFF1/SVGZ`: `44.5–69.5%` | **`4.0–5.7×` smaller** than `Zstd -19`/`libbsc` on `.glb` & `.gcode`; **`4.0–5.1×` smaller** on `.shp`/STL; **sweeps `libbsc` & WOFF1/SVGZ** on real Windows `.ttf` & SVG! |
| **Logs, Markup, DevOps, TSDB & Mail** | NDJSON/CSV (S8), Nginx/Syslog/GPX/XML (S22), YAML/TOML Lockfiles (S25), InfluxDB/Prom & `mbox`/HAR (S29) | K8s JSON **92.83%** · CSV **87.66%** · Nginx **96.30%** · Syslog **94.04%** · GPX **99.22%** (`128.4×`!) · XML **96.29%** · K8s YAML **97.88%** (`47×`) · CI YAML **98.93%** (`93.6×`) · `Cargo.lock`/`uv.lock` **87.63% / 79.25%** · ILP/Prom **97.79% / 98.90%** (`90.8×`, pipe `99.5×`!) · `mbox`/HAR **75.28% / 73.22%** | `libbsc -b4`: `72.6–98.65%`<br>`Zstd -19`: `72.4–98.34%`<br>`zlib-6`: `70.8–96.5%` | **100% BWT-free sweep** at `3.5–41 GB/s` D; `2.4–5.2×` smaller than `libbsc`/`Zstd -19` on GPX, ILP, Prom, YAML, & logs; `mbox`/HAR within `275–631 KB` of random-attachment Shannon floor! |
| **Serialization, Wire, Archives & Bytecode** | RISC-V ELF (S10), WASM (S12), Protobuf (S14), MsgPack/CBOR (S15), BSON & `.tar` (S16), PCAP/PCAPNG (S17), Dalvik `.dex` & JDK 17 `.class` (S24), `STPK` | RV64GC **74.34%** · WASM **79.10%** · Protobuf **93.71% / 89.73%** · MsgPack **98.27%** (`57.8×`) · CBOR **98.44%** (`64×`) · BSON **98.58%** (`70.2×`) · `.tar` **82.70%** (`5.78×`) · PCAP/PCAPNG **95.61% / 98.18%** (`55×`) · `.dex` **63.78%** · JDK17 `.class` **80.79%** | `libbsc -b4`: `47.4–95.9%` (`.tar` `67.75%`)<br>`Zstd -19`: `44.0–93.6%` (`.tar` `65.60%`) | **`3.1–5.4×` smaller** on MsgPack/CBOR/BSON/PCAP; **`+16.3 pp`** on Android `.dex`; **`+17.1 pp` (`39.3 MB`) smaller** than `Zstd -19` on legacy `.tar` with `0` wire changes! |
| **Genomics & Bioinformatics** | FASTQ / FASTA (S9), VCFv4.x / SAM v1.x (S19) | FASTQ **88.42%** (`7.9G` D) · FASTA **76.05%** (`11.1G` D) · VCF **91.11%** (`11.3×`) · SAM **97.89%** (`47.4×`, 0 ref!) | `libbsc -b4`: `74.9–94.2%`<br>`gzip/bgzip-6`: `77.1% / 92.0%` | **`2.6–3.8×` smaller than `bgzip`** & **`2.77×` smaller than `libbsc`** on SAM with ZERO reference genome! |

---

## 5. Multi-Language Ecosystem, Packaging, Wire Spec & CI/Release Engineering

Every release published to GitHub Releases covers **4 native platforms** (**Linux `x86_64`**, **Linux `arm64`**, **macOS `arm64`**, and **Windows `x86_64`**), bundling and CI-verifying **BOTH build tiers (`stratos` / `libstratos` AND `stratos-core` / `libstratos_core`)** across **all 6 zero-dependency language bindings** against the **21-export zero-`unsafe` C11 ABI v1.3**:

1. **C11 (`stratos.h` / `stratos_core.h`, 21 exports):** Exposes `stratos_build_tier()` (`1` = Core, `2` = Full), `FLAG_LONG_RANGE`, fail-closed `STRATOS_ERR_UNSUPPORTED_TRANSFORM (-18)`, one-shot buffers, 64-byte stack-owned zero-heap-leak incremental streaming (`stratos_StreamStateC`), bounded-RAM file streaming (`stratos_compress_file` / `stratos_decompress_file`), frame inspection, `O(1)` `STSK` seek, FASTCOVER dictionary training, link selector, and wide-stripe `RS(K, M)` — verified on BOTH tiers under `-std=c11 -Wall -Wextra -Werror` ([`tests/c11_blood_abi_smoke.c`](../tests/c11_blood_abi_smoke.c)).
2. **C++20 RAII ([`bindings/cpp/stratos.hpp`](../bindings/cpp/stratos.hpp)):** Single header, `std::span`, `BuildTier`, `Flags::LongRange`, `StreamEncoder`/`StreamDecoder`, `7/7` tests on BOTH `libstratos` and `libstratos_core` under `-std=c++20 -Wall -Wextra -Werror -Wpedantic`.
3. **Rust ([`bindings/rust/`](../bindings/rust/)):** Zero crate dependencies, `[features] core = []` (`STRATOS_TIER=core`), `Flags::LONG_RANGE`, `std::io::Read`/`Write` (`StratosReader`/`StratosWriter`), `9/9` tests on BOTH FULL and CORE (`--features core`) + `cargo clippy --all-targets -- -D warnings`.
4. **Go ([`bindings/go/`](../bindings/go/)):** Zero module dependencies, `-tags stratos_core` build tag for `libstratos_core`, `FlagLongRange`, `io.Reader`/`io.WriteCloser`, `8/8` tests on BOTH FULL and CORE + `go vet`.
5. **Python 3 ([`bindings/python/stratos.py`](../bindings/python/stratos.py)) & PEP 427 Wheels ([`packaging/python/build_wheel.py`](../packaging/python/build_wheel.py)):** Zero external dependencies (`ctypes`), `Flag.LONG_RANGE`, `stratos.core_library()`, `blood_last_trap_code()` diagnostics, `9/9` tests including live cross-tier `core <-> full` roundtrip & `-18` rejection, packaged into self-contained `.whl` wheels for all 4 platforms bundling BOTH `libstratos` and `libstratos_core`.
6. **Node.js / TypeScript ([`bindings/node/`](../bindings/node/)):** Zero `node-gyp` / zero `npm` deps native **Node-API v8** addon (`STRATOS_CORE=1` for `libstratos_core`), `Flag.LONG_RANGE`, Node `stream.Transform` pipelines, `8/8` tests on BOTH FULL and CORE.
7. **Native Distribution, Frozen Spec, Golden Vectors & Native Fuzzing:** Debian `.deb` packages (`amd64` + `arm64`, multiarch CMake + `ldconfig`), Homebrew `stratos.rb`, Windows Scoop `stratos.json`, CMake (`Stratos::stratos` + `Stratos::core`), `pkg-config`, frozen wire specification ([`docs/SPEC_STR5_v1.md`](SPEC_STR5_v1.md)), **15 immutable golden compatibility vectors** ([`tests/verify_golden_vectors.py`](../tests/verify_golden_vectors.py)), **native Clang `libFuzzer` + ASan harness** ([`tests/fuzz_c11_abi.c`](../tests/fuzz_c11_abi.c)), and one-command reproducible benchmark kit ([`benchmarks/reproduce.py`](../benchmarks/reproduce.py)).

Every release passes **7 mandatory verification gates** prior to tagging: (1) `UNSAFE=0`, `blood check`, `blood lint` (`0` warnings) on BOTH workspace and hermetic standalone `core/`; (2) **66/66** workspace + **6/6** standalone core tests (`--release`, `--guard`, `--guard=underflow`) + VM shrinking fuzzing; (3) Full-LTO `stratos` + `stratos-core` CLIs & `cdylib`s + strict C11 header checks; (4) all **6 dual-tier language binding suites** (`FULL` + `CORE`) + **15 golden vectors** + **native C11 ABI fuzzing** (`libFuzzer` + ASan on Linux, standalone sweeps on all 4 OSes); (5) live bounded-RAM `stdin|stdout` SHA-256 pipes (`--long` included) + `STPK` + cross-tier CLI fail-closed check; (6) Med-5 byte-exact benchmark audit (`EXACT_NO=0`, zero regressions, memory ceilings intact) + ARM64 NEON CI benchmark; (7) verified `.whl`/`.deb`/Homebrew/Scoop artifacts & documentation sync.

---

## 6. Complete Chronological Release Ledger (`v1.4.0` → `v1.48.0`)

| # | Tag | Commit | Time (EST) | Key Breakthroughs Shipped |
|---:|---|---|---|---|
| 1 | `v1.4.0` | `e0569ed` | Dec 29 13:49 | Baseline `STR5-TURBO`, SIMD `STRD_V2` bit-packing, MDS `RS(K,M)` FEC, 16-region `ARCH-FAST` |
| 2 | `v1.5.0` | `5fd9466` | Dec 29 16:14 | **3-way sweeps over `C-Blosc2` (zero schema) & `LZ4`**; `STR5-FAST` beats `Zstd -3` on 1T/16T/Wiki/Code |
| 3 | `v1.6.0` | `27174f5` | Dec 29 17:23 | **18/18 (100%) `ARCH-MAX` sweep over `libbsc`** (`ARCH_TF_SPLIT` + ARM64/Alpha BCJ); `2×` faster `STR5-HIGH`; packed FSE/HUF |
| 4 | `v1.7.0` | `cbf57a1` | Dec 29 18:01 | **`MED16_V3`** parallel 16-bit medical imaging (80.5% MRI / 58.0% X-Ray); **FASTCOVER `Dict.train`** + dict `RPC-T1`; call-free `RPC-T0` |
| 5 | `v1.8.0` | `caf690f` | Dec 29 19:41 | **`STR5-FAST` 5-axis sweep over `Zstd -3`** (28.5 GB/s raw, `0.278 ms` seek); 8 MiB L3-friendly `HIGH` BT4; archival ZIP bypass |
| 6 | `v1.9.0` | `cd54e1f` | Dec 29 20:36 | Zero-ejection `12/12/32` FSE decode (`+47%` `HIGH` / `+29%` `BAL` D); decoupled AVX2 `MED16_V2`; SWAR BCJ; zero-header 4K `RPC-T1` |
| 7 | `v1.10.0` | `3e1c40a` | Dec 29 21:41 | `FASTDEC_V2` 4-way split rANS + pre-adjusted `32×8-way` InvBWT (`2.45 GB/s` `ARCH-FAST` D); 2B Neyman–Pearson split + `QLFC-v9` |
| 8 | `v1.11.0` | `c2879a0` | Dec 29 22:02 | **11th module `src/rs_wide.blood`**: Wide-stripe LCH-FFT + FWHT `RS(K,M)` (`arXiv:2611.39008`); 13-export C11 ABI v1.1 + compiled C11 test |
| 9 | `v1.12.0` | `a532dfa` | Dec 29 23:18 | `STR5-HIGH` 4/4 `Zstd -19` sweep; pure-scalar BMI2 sequence leaf; `FSE10` literals; full-SIMD dictionary `STR5` |
| 10 | `v1.13.0` | `68e6bf7` | Dec 30 00:04 | **12th module `src/media.blood`**: Zero-schema `FLT_AST` (`F32`/`F64`) & `PCM_AST` (16/24-bit stereo WAV beating `FLAC -8`!) |
| 11 | `v1.14.0` | `7e05b81` | Dec 30 00:43 | **`7.7–8.6×` faster 4K `RPC-T1`** (`smode=5` + `Sparse3`/`Mask3` + predefined FSE + cached dict HUF); bounded-RAM `-` CLI pipes |
| 12 | `v1.15.0` | `b6fab9c` | Dec 30 01:24 | Zero-schema LLM `BF16`/`FP16` tensor AST + `+10–17 pp` `TURBO` float boost + phase-aware RISC BCJ |
| 13 | `v1.16.0` | `7b60f57` | Dec 30 01:55 | **13th module `src/coltext.blood`**: Zero-schema Columnar Text AST (`COL_TEXT_AST` for NDJSON & CSV/TSV) |
| 14 | `v1.17.0` | `0e67448` | Dec 30 02:34 | **14th module `src/imgbio.blood`**: `IMG8_V3` 8-bit RGB/RGBA (beating `WebP-LL`!) & `DNA_AST` genomic FASTQ/FASTA |
| 15 | `v1.18.0` | `906f03c` | Dec 30 02:53 | **20-export zero-`unsafe` C11 ABI v1.2** (stack-owned `StreamStateC` + file streaming); `BALANCED` 3-way sweep over `Zstd -12`; CLI `train-dict`/`verify` |
| 16 | `v1.19.0` | `78b56d8` | Dec 30 03:15 | `COL_TEXT_AST` v2 (10 codecs: ISO-8601, Decimal, IPv4, PfxInt+UUID) & zero-schema RISC-V `RV32`/`RV64` (`+RVC`) BCJ |
| 17 | `v1.20.0` | `8690e13` | Dec 30 03:44 | **15th module `src/spatial.blood`**: 3D LiDAR (`LAS`/`KITTI`)/`PLY` & 12-lead ECG / broadband seismic `SPATIAL_AST` |
| 18 | `v1.21.0` | `5616ef9` | Dec 30 04:00 | **16th module `src/archive.blood`**: **`STPK` v1** modality-aware `O(1)` seekable multi-file directory archiver (`pack`/`list`/`unpack --only`) |
| 19 | `v1.22.0` | `c14fef1` | Dec 30 04:29 | **17th module `src/appfmt.blood`**: SQLite 3 B-tree columnarization (`SQLITE_AST` + `ALP-F64`) & WebAssembly 9-stream `WASM_AST` |
| 20 | `v1.23.0` | `95b115e` | Dec 30 05:05 | Zero-trap `u`-fused sequence decode leaf + **Python 3 binding**, CMake (`Stratos::stratos`), & `pkg-config` |
| 21 | `v1.24.0` | `d0e81ab` | Dec 30 05:56 | SIGMOD-2024 exact `ALP-F64`/`F32` NumPy `.npy` & Apache Arrow IPC / Feather v2 (`ARROW_AST`, `3.13×` < PyArrow ZSTD!) |
| 22 | `v1.25.0` | `295deae` | Dec 30 07:03 | **18th module `src/proto.blood`**: Protocol Buffers `PROTO_AST` + Integer `.npy` + faster `ARCH-FAST` decode + Python trap diagnostics |
| 23 | `v1.26.0` | `b14fedb` | Dec 30 07:42 | **19th module `src/msgpack.blood`**: MessagePack & CBOR `MSGPACK_AST` (`58–64×`) + NASA FITS 16-bit + record-aligned pipes |
| 24 | `v1.27.0` | `58eba96` | Dec 30 07:50 | **Zero-dependency Rust & Go bindings** (`std::io::Read`/`Write`, `io.Reader`/`WriteCloser`) verified in 3-OS CI/Release |
| 25 | `v1.28.0` | `17e5efe` | Dec 30 08:23 | **20th module `src/bson.blood`**: MongoDB BSON `BSON_AST` (`70.2×`) & **zero-schema POSIX `.tar` modality splitter** (`82.70%`) |
| 26 | `v1.29.0` | `06c718c` | Dec 30 08:43 | **21st module `src/avropcap.blood`**: Apache Avro OCF `AVRO_AST` (`5.28×` < fastavro) & `libpcap`/`PCAPNG` `PCAP_AST` (`55×`) |
| 27 | `v1.30.0` | `8356ea7` | Dec 30 09:15 | **22nd module `src/parqstl.blood`**: Uncompressed Parquet (`PLAIN` + `RLE_DICTIONARY`) & Binary 3D STL (`stl_predict_normal_int`) |
| 28 | `v1.31.0` | `0bd1c2a` | Dec 30 09:58 | Core Engine Polish: depth-2 `ARCH_TF_SPLIT`, zero-dilution cold-aware `QLFC` (`ntiles=12`), 1T serial `FASTDEC_V2`, 3 regression fixes |
| 29 | `v1.32.0` | `c622640` | Dec 30 10:30 | **23rd module `src/biotab.blood`**: Bioinformatics VCFv4.x (`INFO` causal prediction) & SAM v1.x (`47.4×`, zero-ref consensus!) |
| 30 | `v1.33.0` | `4e9cbfd` | Dec 30 10:37 | **Header-only C++20 RAII wrapper & zero-dep native Node.js/TypeScript N-API v8 bindings** (completing all 6 languages!) |
| 31 | `v1.34.0` | `d18c487` | Dec 30 11:19 | **24th module `src/geotab.blood`**: GeoJSON (`22.5×`), ESRI Shapefile `.shp` (`14.5×`), & 8/16-bit GeoTIFF + grayscale `IMG8` |
| 32 | `v1.35.0` | `2d5a054` | Dec 30 11:48 | **25th module `src/mlsci.blood`**: HuggingFace `.safetensors` (all 15 dtypes) & NetCDF-3 (`CDF\x01`/`CDF\x02`, beating NetCDF4!) |
| 33 | `v1.36.0` | `677ec6f` | Dec 30 12:23 | **26th module `src/logxml.blood`**: Server Logs/Syslog `LOG_AST` (13-codec engine + CLP) & XML/GPX `XML_AST` (`128.4×` GPX!) |
| 34 | `v1.37.0` | `954b71d` | Dec 30 13:24 | **Core Engine Roofline & Density Sprint II**: boxed pools, L3-lean `256K`-root `BT4`+`hash5` strict 4/4 `Zstd -19` sweep (`source 83.75%`), `KL_LOG2_STEP` tANS |
| 35 | `v1.38.0` | `59fffd3` | Dec 30 13:50 | **27th module `src/ggufsql.blood`**: Quantized LLM GGUF (`q_center` recentering, `3.11×` > `Zstd -19`) & `mysqldump`/`pg_dump` (`31×`) |
| 36 | `v1.39.0` | `1afabdf` | Dec 30 14:28 | **28th module `src/dicomjvm.blood`**: 3D Medical DICOM (`Med3` KT6 beating `JPEG-LS*`) & Android `.dex` (`+16.3 pp`) / real JDK 17 `.class` |
| 37 | `v1.40.0` | `248f650` | Dec 30 14:50 | **29th module `src/yamltoml.blood`**: YAML/K8s/CI (`47–94×`) & TOML/Lockfiles (`Cargo.lock`/`uv.lock` inline tables + SHA-256 hex) |
| 38 | `v1.41.0` | `4b1bd02` | Dec 30 15:22 | **30th module `src/hdf5sst.blood`**: HDF5 v0–v3 (`+18–20 pp` > `libbsc`) & RocksDB/LevelDB SSTables (forward CRC32c pipe sync, `JSON_AST`, Cross-Col `ALP`) |
| 39 | `v1.42.0` | `74deea9` | Dec 30 15:54 | **31st module `src/vecfont.blood`**: Bit-exact TrueType `.ttf` (`FONT_AST`, WOFF2-class triplet split) & 100% BWT-free `SVG_AST` (45° coupling, `10.2×`) |
| 40 | `v1.43.0` | `efc6598` | Dec 30 16:18 | **32nd module `src/gltfgcode.blood`**: Khronos glTF 2.0 `.glb` (`10.8–12.2×`, `4×` < `Zstd -19`) & CNC/FDM G-Code (`28–34.5×`, pure-integer `isqrt` `E` predictor) |
| 41 | `v1.44.0` | `33dcee8` | Dec 30 16:41 | **33rd module `src/tsdbhttp.blood`**: InfluxDB/Prometheus `METRICS_AST` (`45–91×`, `99.5×` live pipe!) & `mbox`/MIME/HAR `MBOX_AST` (exact Base64 decode) |
| 42 | `v1.45.0` | `5b220cc` | Dec 30 17:23 | **Priority 1 Adversarial Hardening (`src/stratos_adv_tests.blood`)**: Strict format freeze (reverted `objmidi`); audited all 21 AST modules (`50/50` transforms), fixed **17 parser traps, $O(N^2)$ DoS loops, & OOM bombs** across 12 modules; CI 21-AST VM fuzzer |
| 43 | `v1.46.0` | `90edef6` | Dec 30 18:05 | **Priority 2 Real-World Wild-File Audit (`wild_files_audit.txt`)**: 33 unmodified real files (`431.99 MB`, 13 families), **7 AST misfire fixes** (`-20.07 MB` saved, beating `Zstd -19` & `libbsc -b4` across one-shot, pipes, & `STPK`) |
| 44 | `v1.47.0` | `1900122` | Dec 30 20:20 | **Priority 3 + 4 Core Engine Sprint III & Final Freeze**: `ARCH-MAX` Silesia **`78.03%` (`1.757 bpb`)** + `18/18` `libbsc` sweep (`enwik8 447 D`) + `mr 83.10%` / `ood5 70.41%` (unbiased NLMS-16); **`STR5-HIGH 74.33%`** (`FSE12` + `FAM-KT`, `3.44 MiB`); **`Auto vs Oracle32 0.33%`**; `<= 128 MiB` verified on 1M-frame & 8 MiB uniform; 59/59 tests (`--release`/`--guard`/`--guard=underflow`) + all 6 bindings |
| 45 | `v1.48.0` | `2341824` | Dec 31 01:15 | **Two-Tier Architecture Split (`stratos-core` vs. `stratos-full`)**: Native Blood `workspace.blood` (`core/` `11` prod modules / `33,275` LOC vs full `35` prod modules / `91,317` LOC), extracted `core/src/flt.blood`, `DomainDispatch` service boundary with fail-closed `Status.UnsupportedTransform (-18)`, C11 ABI v1.3 (`21` exports, `stratos_build_tier()`), all 6 bindings updated, `2.7–3.35×` faster cold compile, `−63% to −67%` smaller binaries/cdylibs, `65/65` workspace + `5/5` hermetic standalone core tests, zero Med-5 regression |
| 46 | `v1.49.0` | `HEAD` | Dec 31 15:45 | **Bounded Long-Range Matching (`CODEC_LRM = 6`, `--long`), Frozen Wire Spec, Golden Vectors, Native `libFuzzer`, Dual-Tier Parity & 4-Platform Packaging**: New `core/src/lrm.blood` (`674` LOC, `32 MiB` window inside `stratos-core` & `<= 128 MiB` RAM, closing `> 4 MiB` gap on `parallax_shard0.tar` `33.56%` & `windows_seguiemj.ttf` `54.88%/55.19%` pipe); `docs/SPEC_STR5_v1.md` + 15 golden vectors; Clang `-fsanitize=fuzzer,address` C11 ABI harness; Rust `--features core` / Go `-tags stratos_core` / Node `STRATOS_CORE=1`; Linux `arm64` CI/Release + ARM64 benchmarks; PEP 427 `.whl`, `.deb`, Homebrew `stratos.rb`, Scoop `stratos.json`, & `benchmarks/reproduce.py` |

---

## 7. Post-Hardening & Architecture Split Summary (`v1.45.0` → `v1.48.0`)

STRATOS stays strictly honest about its architectural scope:
- Multi-GB offline neural/context-mixing archivers (PAQ/CMIX/LZMA2 `-9e`) trade gigabytes of RAM and 1–5 MB/s decode for maximum ratio; STRATOS intentionally caps archival receiver memory strictly `<= 128 MiB` (verified on fresh-process 1M-frame & 8 MiB uniform archives) while decoding at `0.45–2.81 GB/s` (general BWT) and `2–42 GB/s` (BWT-free domain ASTs).
- Pre-compressed/encrypted streams (JPEG, H.264, ZIP, Snappy Parquet) cannot shrink further without re-encoding; STRATOS detects and passes them through at `17–46 GB/s` with `0.00%` expansion.

**Completed Deliverables (`v1.45.0` → `v1.48.0`):**
1. **Priority 1 — Adversarial Fuzzing & Trap-Free Audit (`v1.45.0`):** Fixed **17 confirmed parser overflow traps, quadratic $O(N^2)$ DoS loops, and small-`orig_n` OOM amplification bugs** across 12 AST modules, locked into `src/stratos_adv_tests.blood` (`50/50` transforms, `--guard` + `--guard=underflow` + `--asan` + 60s VM shrinking fuzzers reaching `19,716` edges on `fuzz_all_21_ast_modules`).
2. **Priority 2 — Real-World "Wild File" Validation (`v1.46.0`–`v1.47.0`):** Validated 33 unmodified real-world files (`431.99 MB`, 13 families) across one-shot, bounded-RAM pipes, and `STPK`, fixing **7 real-world AST misfires** plus `STPK`/Parquet bypass speed (`303.01 MB [29.86%]` aggregate vs `Zstd -19` `319.00 MB` & `libbsc -b4` `316.65 MB`, `ALL_EXACT=True`, `SHA=33/33`). Full per-file results and honest remaining trade-offs are logged in [`docs/results_blood/wild_files_audit.txt`](results_blood/wild_files_audit.txt).
3. **Priority 3 — Core Engine Roofline & Density Sprint (`v1.47.0`):** Broke `78.00%` on `ARCH-MAX` Silesia (**`78.03%` / `1.757 bpb`**, `mr 83.10%`, `ood5 70.41%`, `18/18` `libbsc` sweep intact, `<= 128 MiB` fresh-process RAM verified across 1M-frame `ARCH-FAST`/`ARCH-MAX` & 8 MiB uniform `enwik8`), slashed `Auto vs Oracle32` telemetry overhead from **`11.53% → 0.33%`** (`-0.43%` in `v1.48.0`), and merged proven Med-5 wins from `arXiv:2612.05965` (`FSE12`) & `arXiv:2605.20826` (`FAM-KT`) lifting `STR5-HIGH` Silesia to **`74.33%`** inside `3.44 MiB` stream RAM.
4. **Architecture Split (`v1.48.0`):** Refactored into two zero-`unsafe`, 100% wire-compatible tiers (**`stratos-core`** `11` prod modules / `33,275` LOC vs **`stratos-full`** `35` prod modules / `91,317` LOC) via Blood's native `Workspace` + `DomainDispatch` service boundary, cutting cold Full-LTO compile time by `63–70%` and Windows binary/DLL size by `63–67%` (`1.65 MiB` vs `4.44–5.01 MiB`) with zero Med-5 regression, fail-closed `Status.UnsupportedTransform (-18)` cross-tier rejection, C11 ABI v1.3 (`stratos_build_tier()`, 21 exports), **65/65** workspace + **5/5** hermetic standalone core tests (`--release`/`--guard`/`--guard=underflow`), and all 6 language bindings verified ([`docs/results_blood/90_blood_v1_48_tier_split.txt`](results_blood/90_blood_v1_48_tier_split.txt)).
5. **Bounded LRM, Frozen Spec, Native Fuzzing & 4-Platform Ecosystem (`v1.49.0`):** Added bounded `32 MiB` long-range matching (`core/src/lrm.blood`, `CODEC_LRM = 6`, `--long`, `<= 128 MiB` RAM) inside `stratos-core` closing the `> 4 MiB` cross-frame gap (`parallax_shard0.tar` `33.56%`, `windows_seguiemj.ttf` `54.88%` / `55.19%` pipe, `32 MiB` shifted repeat `50.29% -> 75.56% @ 5.19 GB/s` D), froze the wire specification (`docs/SPEC_STR5_v1.md`) with 15 immutable golden compatibility vectors (`tests/verify_golden_vectors.py`), wired native Clang `libFuzzer` + ASan C11 ABI fuzzing (`tests/fuzz_c11_abi.c`, `0` Blood traps on BOTH tiers), completed full dual-tier linking parity across all 6 bindings (`--features core`, `-tags stratos_core`, `STRATOS_CORE=1`, `core_library()`), added first-class **Linux `arm64`** (`ubuntu-24.04-arm`) builds + native ARM64 NEON benchmarks, and shipped installable PEP 427 Python wheels, Debian `.deb` packages (`amd64` + `arm64`), Homebrew `stratos.rb`, Scoop `stratos.json`, and zero-dep `benchmarks/reproduce.py` ([`docs/results_blood/91_blood_v1_49_lrm_and_ecosystem.txt`](results_blood/91_blood_v1_49_lrm_and_ecosystem.txt)).
