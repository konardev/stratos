# STRATOS v5.1: Multi-Regime Lossless Compression & Transmission Architecture

**Date:** December 28, 2026  
**Revision:** v5.1 (Post-v5.0 Sign-Off Practical SOTA Expansion — adds `MED16_V2` gradient-context 16-bit imaging, ZigZag `ARCH5_TF_MED16`, quartile/interior classifier precision fixes, Miller-Madow stride harmonic fix, AVX-512/AVX2 arbitrary-stride `STRD_V2`, 8-slice archival ZIP bypass, and L2-hot 32K `DC5-FAST` hash; verified with **0 MSVC `/fsanitize=address` errors** and **0 NVIDIA `compute-sanitizer --tool memcheck` errors**)  
**Hardware Platform:** AMD Ryzen 9 9950X3D (16 Zen 5 cores / 32 threads, AVX-512F/BW/VL/VBMI/VBMI2, 128 MiB asymmetric L3, 64 GiB DDR5-6000) + NVIDIA GeForce RTX 4090 (128 SMs, 24 GiB GDDR6X, `sm_89`, PCIe Gen 4 x16).  
**Toolchains:** MinGW-w64 `g++`/`gcc` 16.2.0 (`-O3 -march=znver5 -fopenmp`; `-std=c11 -Wall -Wextra -Werror` for C11 ABI compliance), MSVC `cl.exe` (VS 18 Build Tools, `/fsanitize=address`), NVIDIA `nvcc` 12.8 (`-O3 -arch=sm_89 -std=c++17`).  
**Dependency Disclosure:** `stratos_c_api.o` links only `libsais` (Apache-2.0 WITH LLVM-exception, plus its `platform.cpp` allocator shim) for CPU BWT construction; symbol inspection confirms zero `zstd`, `lz4`, or `libbsc` QLFC imports in the production C ABI library. Optional RTX 4090 4 MiB BWT acceleration is registered at runtime via the pure C11 `stratos_set_gpu_bwt_callback()` hook.  
**Units & Methodology Convention:** Binary sizes use IEC units (`KiB` = $2^{10}$, `MiB` = $2^{20}$, `GiB` = $2^{30}$); decimal totals and throughput use SI units (`MB` = $10^6$ B, `MB/s` = $\text{bytes}/\text{s}/10^6$, `GB/s` = $10^9$ B/s). Reduction is $(1 - \text{comp\_bytes}/\text{orig\_bytes}) \times 100\%$. Suites 2, 3, 4, 16 MiB latency, 1 GiB telemetry, Hybrid, and Standalone STR4 report **5-run medians (`Med-5`)** with every-run `memcmp == 0` verification; Suite 1 (RPC) reports **pooled throughput and p50/p99 per-message latency** across sampled messages (512 messages at `4K`/`16K`, 128 messages at `64K`/`256K`), every message independently decompressed and verified; Suite 5B reports single-operation timing for seek and standalone FEC helper calls.

---

## 1. Executive Summary & Honest Competitive Positioning

STRATOS v4.5 established a credible systems baseline (`STRC v1` / `STR4 v1`) but left four structural engineering gaps: (1) slow 1T throughput and a 32 MiB saturation floor, (2) severe `STR4` decode asymmetry, (3) ~25% auto-classifier overhead on structured telemetry and weak unstructured LZ performance, and (4) no C11 streaming ABI, random-access seek table, or packet-level loss resilience.

**STRATOS v5.1** closes all four architectural gaps under a unified, versioned **C11 ABI ([`include/stratos/stratos.h`](../include/stratos/stratos.h))** spanning four transmission and storage regimes while preserving full backward compatibility with frozen `STRC v1`, `STR4 v1`, and `STR5 v1` (v5.0) archives.

### Honest Competitive Verdict: Where STRATOS v5.1 Leads vs. Where Incumbents Lead

| Regime / Workload | STRATOS v5.1 Profile | Verified Result (`01`, `02`, `03`, `08`) | Honest Competitive Assessment |
|---|---|---|---|
| **16-Bit Medical & Scientific Raster Imaging** (`mr`, `x-ray`, `ood5`, real & OOD) | `STR5-FAST` (`MED16_V2` `tf=7`) & `STR5-ARCH-MAX` (`MED16` ZigZag) | **`mr` (MRI):** `FAST 78.36% @ 2,899/4,367`; `ARCH-M 79.37% @ 89/118`<br>**`x-ray`:** `FAST 55.34% @ 2,099/3,396`; `ARCH-M 54.66%`<br>**`ood5`:** `FAST 56.12% @ 5,374/8,287`; `ARCH-M 65.24% @ 153/207` | **Clear Real-World SOTA among general-purpose, zero-schema codecs.** `STR5-FAST` beats `libbsc BWT` on **all three** (`+0.16` to `+5.27 pp`) at **51×–78× compress / 61×–94× decompress** speed, and crushes `Zstd -19` by **+10.88 to +35.84 pp**. `ARCH-MAX` leads `libbsc` by `+1.95 pp` (`mr`) and `+14.39 pp` (`ood5`). *Caveat:* Dedicated schema-aware lossless 16-bit image codecs (e.g., JPEG-LS/CharLS or lossless JPEG-XL, which require explicit width/bit-depth metadata) are not benchmarked here. |
| **Zero-Schema Fixed-Struct Binary Records** (`sao` real StarCat, `telemetry`*, `ood3`*, `ood4`*) | `STR5-FAST` (`STRD_V2` SIMD, 0 schema) | **`sao` (real 28B):** `36.28% @ 3,905/10,955`<br>**64 MB / 1 GiB tel*:** `81.23% @ 12,822/25,061` (`+5.47%` auto); `82.09% @ 16,301/27,880` (`+2.35%` auto)<br>**`ood4` (44B)*:** `91.71% @ 11,092/21,767` | **Clear Real-World & Synthetic SOTA among general-purpose, zero-schema codecs.** On real NASA `sao`, `STR5-FAST` beats `Zstd -1` (`13.70%`), `Zstd -19` (`30.70%`), and `libbsc` (`35.51% @ 29/24`) on **ratio, compress, and decompress simultaneously**. On 64 MB/1 GiB telemetry, +23.2 pp over `Zstd -1`/`libbsc`. *Caveats:* `LZ4`/`Zstd -1` slightly edge decode on 64 MB telemetry; oracle-schema `Blosc2` is faster when caller knows `typesize`. |
| **Executable / Shared Library Archival** (`ooffice`, `ood1` real DLLs) & **Incompressible ZIPs** (`ood6`) | `STR5-ARCH-MAX` / `ARCH-FAST` | **`ooffice`:** `ARCH-M 62.25%` (+3.79 pp vs `libbsc`, +6.01 pp vs `Zstd -19`)<br>**`ood1` (WinDLL):** `ARCH-M 70.64%` (+1.39 pp vs `libbsc`, +2.47 pp vs `Zstd -19`)<br>**`ood6` (ZIPs):** `ARCH-F/M 17,092 / 16,618 C` | **Strong Real-World SOTA among general-purpose, zero-schema codecs.** Adaptive 256 KiB sub-chunk BCJ + `QLFC-v5` beats both `libbsc` and `Zstd -19` on real x86 DLL binaries; 8-slice archival bypass runs **79×–108× faster** than `Zstd -19`/`libbsc` on already-compressed ZIP archives. |
| **Regime 1: Structured Binary RPCs** (`64 KiB` telemetry*, 1T, `<256 KiB` RAM) | `S5RP` (`RPC-T0/T1`) | `78.88%` @ `541 C / 3,389 D` (`T0`)<br>p99 C `0.140 ms` / D `0.027 ms`<br>Stream arena: `0.21 MiB` (`RPC`), `0.18 MiB` (`RPC+FEC`) | **Strong Structured RPC Win.** Beats `Zstd -1` by **+24.00 pp** and **1.83× faster decode** (`54.88% @ 1,853 D`), and `LZ4` by **+52.78 pp** (`26.10%`, though `LZ4` is faster). Dictionary-trained 4 KiB `S5RP` NDJSON gains **+11.80 pp** (`53.82% -> 65.62%`). |
| **Regime 4: General WAN / Archival** (`Silesia`, `Enwik8`, `Source`, `NDJSON`*, `<=128 MiB` receiver RAM) | `STR5-ARCH-FAST` & `STR5-ARCH-MAX` (Pure-CPU & RTX 4090 BWT) | **Silesia CPU:** `74.98%` (`431 C / 1,538 D`), `76.53%` (`354 C / 601 D`)<br>**Silesia GPU:** `74.87%` (`708 C / 1,585 D`), `76.44%` (`529 C / 579 D`)<br>**XML / C++ (`ood2`):** `92.83%` / `91.48%` (beat `libbsc`) | **Credible Archival Pareto Frontier.** Beats `Zstd -19` on BOTH ratio and compress speed (`2.4×–10.3×` CPU, `3.7×–9.6×` GPU). `ARCH-FAST` leads modeled 100 Mbps Silesia transfer (`4,873 ms`) and decodes `2.9×–4.6×` faster than `libbsc` on CPU (`14.2×` telemetry). *Gaps:* `Zstd -19` retains `17–33 GB/s` LZ decode; `libbsc` keeps `+0.34–0.52 pp` edge on pure English prose (`dickens`/`webster`) and `+0.56 pp` on aggregate Silesia. |
| **Regime 2: General Datacenter / LAN** (`Silesia`, `Enwik8`, `NDJSON`*, `Source`, 32T) | `STR5-FAST` / `BALANCED` / `HIGH` | **Silesia `FAST`:** `67.93%` @ `6,578 C / 17,715 D`<br>**Silesia `BAL`:** `70.48%` @ `3,252 C / 17,068 D`<br>**Silesia `HIGH`:** `71.54%` @ `1,081 C / 18,200 D`<br>**16 MiB Latency:** `3.85 ms C / 1.50 ms D` (`<5 ms`)<br>**Stream arena:** `2.72 / 2.59 MiB` (`<4 MiB`, `<3.8 MiB` w/ `tf_buf`) | **Strong Mixed-Binary Ratio + Speed, Trails Native `Zstd` on Pure Unstructured Text/JSON.** v5.1 lifts Silesia ratio **+1.99 to +2.25 pp** across all 3 levels (`STR5-FAST` beats `Zstd -1` by `+2.66 pp`; `STR5-BAL` beats `Zstd -3` by `+2.26 pp` and matches 1 Gbps transfer at `578 ms`; `STR5-HIGH` beats `Zstd -12` on both ratio and compress speed). Native `Zstd -1/-3` still lead pure unstructured text/JSON/code throughput (`20–40 GB/s D`). |
| **Regime 1: Unstructured RPCs** (`4K–256K` Silesia / NDJSON* / Source, 1T) | `S5RP` (`RPC-T0/T1`) | **Silesia 64K:** `49.80%` @ `762 C / 4,234 D` (`T0`); `62.18%` @ `402 C / 1,282 D` (`T1`)<br>**NDJSON 64K:** `70.99%` @ `846 C / 4,273 D` (`T0`) | **Trails Native `LZ4` & `Zstd -1` on Unstructured Small Messages.** Native `LZ4` (`51.82% @ 881 C / 5,869 D` Silesia 64K) and `Zstd -1` (`63.87% @ 732 C / 2,245 D`) remain faster on unstructured RPCs. |

*\*Corpus Provenance Disclosure: `silesia.bin` (211.94 MB), `enwik8` (100.00 MB), `real_source_code.bin` (41.32 MB Python 3.14 Lib), and `ood6_zip_archives.bin` (104.63 MB) are real-world datasets; `binary_telemetry.bin` (64.00 MB), `telemetry_1gib.bin` (1.07 GB), `ndjson_logs.jsonl` (67.86 MB), `ood3_struct24.bin` (33.55 MB), and `ood4_struct44.bin` (33.55 MB) are synthetically generated structured benchmarks matching the SHA-256 manifest in [`docs/stratos_research_report_v4.md`](stratos_research_report_v4.md) Section 2.*

---

## 2. Scorecard vs. Original 4-Regime Targets & v4.5 Baseline

| Engineering Gap / Target | v4.5 Baseline (Retained `docs/results_v4/`) | STRATOS v5.1 Verified (`docs/results_v5/`) | Status |
|---|---|---|---|
| **Gap 1 — 1T Speed & `<1 MiB` Floor** (`<256 KiB` RPC RAM) | `259 C / 611 D` (1T), 32 MiB floor, 8.1 MiB/thr | `RPC-T0 64K` Silesia: `762 C / 4,234 D`; `STR5-FAST 1T`: `438 C / 1,363 D`; Stream Arena: `0.21 MiB` (`RPC`), `0.18 MiB` (`RPC+FEC`) | **RAM Cap (`<256 KiB` incl. FEC) & 1T Decode: MET**; unstructured `LZ4`/`Zstd -1` still faster |
| **Gap 2 — Decode Speed & Legacy `STR4` Asymmetry** | `STRC FAST`: `13.6 GB/s`; Standalone `STR4` BWT (`04_standalone_str4_cpu.txt`): **`585.2 MB/s`**; Hybrid GPU `ST6` (`02_hybrid_st6.txt`): `1,316.2 MB/s` | `STR5-FAST`: `17.7 GB/s` Silesia (`67.93%`, +1.80 pp vs v4.5) / `27.9 GB/s` 1 GiB; Standalone `STR4` BWT: **`1,622.4 MB/s` (`2.77×`)**; `ARCH-FAST`: `1,467–2,611 MB/s` | **Major CPU Leap** (`1.31×–2.77×`); archival text CPU D (`1.47–1.72 GB/s`) remains below aspirational `2.0 GB/s` |
| **Gap 3 — Auto-Classifier Overhead `<10%` & 1 GiB Telemetry** | 1 GiB Warm: `6,138.7 C / 10,610.3 D` (Cold: `6,026.1 / 10,904.6`, `80.49%`), `~25%` auto overhead | 1 GiB Warm: **`16,301.3 C / 27,879.7 D`** (`82.09%`, **`2.66× C / 2.63× D`** warm-to-warm), **`+2.35%`** auto overhead (64 MB: **`+5.47%`**) | **FULLY MET** (`<10%` auto overhead, `>=15 GB/s C`, `>=25 GB/s D`, `>=80%`) |
| **Gap 4 — C11 Streaming ABI, `<5 ms` 16 MiB Latency, `<4 MiB` Arena, `O(1)` Seek, Loss-Resilient FEC** | One-shot C++ only, $O(nb)$ scan, no FEC, no dict | Pure C11 ABI (`-std=c11 -Werror`), **`3.85 ms`** 16 MiB C (`1.50 ms` D), `FAST/HIGH` Arena `2.72/2.59 MiB` (`<3.76 MiB` w/ active `1 MiB` `tf_buf`), `STSK` seek `0.921 ms` p50, full one-shot & streaming `S5PK`/`XOR(K,1)` FEC | **FULLY MET** (all streaming, seek, resync, dict, & FEC contracts ASan-verified) |
| **Archival Receiver RAM `<=128 MiB`** | ~1.6 GiB host + 1.1 GiB VRAM (`STR4`) | Stream Arena `29.77 MiB`; O(1) frame directory (`FrameRef wave[64]` = `2,560 B`) + wave-bounded 4T receiver **`<=106 MiB`** (measured `101.4 MiB` at 32T / `25.5 MiB` at 4T on 1M frames) | **FULLY MET** |

---

## 3. Architecture of STRATOS v5.1

All v5.x modules live under `include/stratos/` wrapped by the production C11 library [`src/stratos_c_api.cpp`](../src/stratos_c_api.cpp) and pure C11 header [`include/stratos/stratos.h`](../include/stratos/stratos.h):

1. **Entropy Backends ([`include/stratos/stratos_entropy5.hpp`](../include/stratos/stratos_entropy5.hpp)):**
   - **`FSE5`:** 3-stream interleaved tANS (`tableLog` 5–9) for `DC5` sequence commands (`ll`, `ml`, `off`) with fast refill and exact end-of-stream verification.
   - **`FSE10`:** 4-way interleaved 10-bit (`1024`-state) table-driven tANS coder used on skewed `STRD_V2` and `MED16_V2` byte planes, with fail-closed validation including non-zero trailing upper nibble rejection.
   - **`Huff11`:** 4-way canonical 11-bit (`2048`-entry) Huffman coder with strict Kraft-sum and zero-padding verification for literal streams and non-skewed `STRD_V2`/`MED16_V2` planes.
2. **Dual-Engine LZ Core ([`include/stratos/stratos_lz5.hpp`](../include/stratos/stratos_lz5.hpp)):**
   - **Regime 1 (`S5RP` / `S5PK` RPC):** Reusable unionized `LZ5RpcCtx` (`htab[4096]`, `RPC5_T1_SUB = 16 KiB`, `sizeof(LZ5RpcCtx) = 148.5 KiB`) keeping all default RPC streaming arenas (`STREAM` 32 KiB, `PACKET_RESYNC` 16 KiB, and `FEC_GROUP` 8 KiB) strictly `< 256 KiB`. Supports 9 modes:
     - `Mode 0`: RAW bypass
     - `Modes 1–2`: T0 Rep-LZ (`u16` / `u24` offsets, 2-slot `rep0`/`rep1`, prefix dictionary support)
     - `Modes 3–4`: T1 Huffman-literal Rep-LZ (`u16` / `u24` offsets, 2-slot `rep0`/`rep1`, prefix dictionary support)
     - `Mode 5`: T0-Fast (`[ll:4|ml:3|is_rep0:1]`, zero-dict fast path)
     - `Mode 6`: Lightweight `STRD_V2` structured binary RPC transform (in `stratos_ast5.hpp`)
     - `Mode 7`: T0-Ultra branchless `[ll:4|ml_m4:4]` + 16-bit window (zero-dict)
     - `Mode 8`: T1-DC5-Compact (4-stream Huffman + 3-stream FSE + 3-slot `rep[3]`, 16 KiB sub-blocks)
   - **Regime 2 (`DC5` `FAST` / `BALANCED` / `HIGH`):** 3-slot repeat-offset LZ with 8-byte packed `DC5Seq` (`static_assert(sizeof(DC5Seq) == 8)`), L2-hot 32K (`128 KiB`) lazy `h_long` in `FAST` (`HL_FAST_BITS = 15`), `CHAIN_W = 128 KiB` (`512 KiB` chain table in `HIGH`), lazy matching (`BALANCED`) and multi-probe chain search (`HIGH`), encoded via 3-stream `FSE5` (with small-length LUTs) + 4-stream `Huff11`. Default `FAST` / `HIGH` streaming arenas measure `2.72 MiB` / `2.59 MiB` (`< 3.76 MiB` even with active `1 MiB` `tf_buf`; `BALANCED` streams at `512 KiB` `< 4 MiB`).
3. **Sub-10% Overhead SIMD AST, `STRD_V2` & `MED16_V2` ([`include/stratos/stratos_ast5.hpp`](../include/stratos/stratos_ast5.hpp)):**
   - **Fast Stride, BCJ & 2D Raster Probing:** `detect_best_stride_v5()` scans candidate strides via `ac_len = 1024` SIMD `vpsadbw` with constant `rows = 128` evaluation (eliminating Miller-Madow `2×`-harmonic bias) plus `is_uniform_stride_dc()` 3-point quartile verification and validated per-block stride hints; `detect_x86_bcj_v5()` probes up to four `16 KiB` slices; `detect_med16_v5()` probes dual interior slices (`n/4`, `3n/4`) via step-8→step-1 width scan with sub-harmonic reduction (`W/2..4`) and ZigZag entropy verification (`>= 1.00 bpb`).
   - **AVX-512 / AVX2 Arbitrary-Stride `STRD_V2` Selective-Column Transpose:** Vectorizes row-delta encode and prefix-sum decode across all strides $S \in [2..64]$, selects per-column mode `0=raw / 1=d1 / 2=d2` stored in `desc[S]`, and dispatches `CONST`, `SPARSE_VAL`, `RAW`, `FSE10`, `HUFF`, or batched `LZ`. Lifts `binary_telemetry.bin` from `79.99%` $\to$ `81.23%`, `1 GiB` telemetry from `80.49%` $\to$ `82.09%`, and real NASA `sao` to `36.28%`.
   - **Zero-Extra-RAM `MED16_V2` (`tf == 7`):** 2-pass 8-bucket gradient-context ZigZag 16-bit predictor reusing `ws.tf_buf` with per-bucket `CONST`/`RAW`/`FSE10`/`HUFF5` encoding (preserving `tf == 4` decode for v5.0 backward compatibility).
   - **Direct Zero-Copy Incompressible Bypass:** `is_block_incompressible_v5()` (DC) and 8-slice majority `is_block_incompressible_arch5()` (Archival) bypass already-compressed/random blocks directly into raw frames (`16.6–22.5 GB/s`).
4. **WAN / Archival Engine ([`include/stratos/stratos_archival5.hpp`](../include/stratos/stratos_archival5.hpp)):**
   - **Parallel AST + BWT (4 MiB blocks):** Parallelized `STRD_V2` / `BCJ` / ZigZag `MED16` (`bit 5 = 0x20`, backward-compatible with v5.0 `bit 5 = 0`) / `LZP` front-end (no `WRTv5`) feeding either CPU `libsais` (Apache-2.0 WITH LLVM-exception, 512 anchors @ `r = 8192`) or RTX 4090 GPU 4 MiB prefix-doubling BWT via `stratos_set_gpu_bwt_callback()` (2,048 cyclic anchors @ `r = 2048`).
   - **`QLFC-v5` (`ARCHIVAL_MAX`):** 2-stage Quantized Local Frequency Coding + **32-bit** carryless adaptive binary range coder with 12-bit logit-mixed context probabilities and strict stream-end consumption validation (`end - src <= 5`).
   - **`fastdec5` (`ARCHIVAL_FAST`):** **32-tile** (`ARCH5_FAST_TILES = 32`) parallel 256-entry Sticky-M1FF MTF (with AVX-512 `vpermb` fast path for ranks `< 64`) + **10-bit** (`1024`-entry) L1D-hot LUT rANS (1 rANS state per tile across 8 spatial CDF regimes × 4 tiles/regime) with shared-atomic fail-closed CDF validation and tiled 8-way inverse BWT (`1.47–2.61 GB/s` Pure-CPU decode).
   - **O(1)-Directory Wave-Bounded Receiver (`ARCH_WAVE_MAX = 64`):** Pass 1 validates all frame headers, `EOS`, and `STSK` in `O(1)` memory (eliminating unbounded `std::vector<FrameRef>`); Pass 2 decodes in bounded waves via a fixed `2,560 B` (`2.5 KiB`) stack array `FrameRef wave[64]`, holding peak live allocations `<= 106 MiB` (`<= 128 MiB` ceiling; independently measured `101.4 MiB` at 32T / `25.5 MiB` at 4T on 1,000,000 frames).
5. **Unified Framing, Streaming, Seek & Loss Resilience ([`include/stratos/stratos_str5.hpp`](../include/stratos/stratos_str5.hpp), [`src/stratos_c_api.cpp`](../src/stratos_c_api.cpp)):**
   - **`STR5` Container:** 32-byte header with `block_size = 0` auto-sizing (`512 KiB` on `4–16 MiB` one-shot for `< 5 ms` latency; `32 KiB` for `RPC` streaming; `512 KiB` for `BALANCED`/`HIGH` streaming), shared `str5_effective_block_size()` across `stratos_compress_bound()` and encoders, and `STRATOS_FLAG_WRITE_SEEK_TBL` (`STSK` footer + 32-byte `S5SK` locator). Both one-shot and `O(1)`-RAM streaming (`StratosHash64Stream`, 88 B state) validate every 12-byte entry, exact per-frame `(csz, usz)` boundary parity against the encoded frames, exact frame span, `ublk` uniformity, and the footer checksum; the seek index loader performs 3 I/O reads in $O(N)$ time/memory for $N$ frames (validating entry bounds, exact total span, `ublk`, and footer checksum), provides $O(1)$ uniform / $O(\log N)$ variable offset lookup, and verifies each frame header on range read.
   - **`S5PK` Packetized Framing + `XOR(K,1)` FEC:** **28-byte** sync-prefixed packet headers (`hdr_hash16` + trailing `pkt_hash32`), `ptype` flags (`0x80` parity, `0x40` explicit 4-byte `dict_id` verified fail-closed & reported by `stratos_inspect_frame`, `0x20` `S5PK_FLAG_LAST` end-of-message commitment), trailing `XOR(1,1)` singleton parity, and integrated automatic `XOR(K,1)` single-packet loss recovery in **both** one-shot `stratos_decompress()` and streaming `Str5DStream` (consuming terminal group parity cleanly before returning `STRATOS_OK_STREAM_END`, with in-place recovery + one-by-one `ST_FEC_DRAIN` keeping default `RPC+FEC` encoder & worst-case drop-packet-0 decoder `< 256 KiB`).
   - **Legacy `STRC v1` & `STR4 v1` Preservation + Acceleration:** `stratos_decompress()` auto-dispatches `STR5`, `S5RP`, `S5PK`, `STRC v1`, and `STR4 v1`. In [`include/stratos/stratos_codec.hpp`](../include/stratos/stratos_codec.hpp), standalone `STR4 v1` Pure-CPU BWT decode was accelerated **2.77×** (`585.2 -> 1,622.4 MB/s` on `silesia.bin.bwt.str4`) via L1D-hot 8-bit bucket `hint[256] + cdf[33]`, AVX-512 `RMTF-64`, and tiled 8-way inverse BWT. In [`src/stratos_gpu_dll.cu`](../src/stratos_gpu_dll.cu) and [`src/stratos_hybrid_main.cpp`](../src/stratos_hybrid_main.cpp), all CUB workspace/scan calls and all `sgpu_sync_copy` returns are error-checked, 24 MiB batch caps are enforced, and a 20-bit `cgid >= (1u << 20)` guard safely falls back to CPU `libsais` on pathological `[R,R]` repetitive blocks.

---

## 4. Complete Verified Benchmark Results (v5.1, Every-Run Verified)

All raw logs are retained in [`docs/results_v5/`](results_v5/):
- `01_v5_all_regimes_cpu.txt` — Unified v5.1 C11 ABI CPU benchmark (Suites 1–5B)
- `02_v5_archival_gpu.txt` — Unified v5.1 C11 ABI Archival benchmark with RTX 4090 GPU BWT callback
- `03_native_competitors_with_zstd19.txt` (+ `native_competitors_v5.json`) — Symmetric native C++ 32T/16T/1T baselines (`STRATOS v4.5`, `LZ4`, `LZ4-HC9`, `Zstd -1/-3/-6/-12/-19`, `libbsc BWT/ST-6`)
- `04_hybrid_st6_v5.txt` & `05_hybrid_bwt_v5.txt` — Hardened v5.x `STRATOS-HYBRID` (`ST6-1MB` & `BWT-4MB`)
- `06_standalone_str4_cpu_v5.txt` — Zero-CUDA standalone `STR4 v1` Pure-CPU reader
- `07_full_tests_and_sanitizers.txt` — Complete test, CLI guard, MSVC ASan, and NVIDIA `compute-sanitizer` log (v5.1)
- `08_domain_sota_matrix_v51.txt` — 18-domain real-world & OOD practical application SOTA comparison matrix (v5.1)

### 4.1 Regime 1: 1T RPC & Micro-Messages (`4 KiB – 256 KiB`, Pooled Sampled Msgs, `LZ5RpcCtx = 148 KiB`)

| Corpus & Size | `STR5 RPC-T0` (Red / C / D / p99 C) | `STR5 RPC-T1` (Red / C / D / p99 C) | Native `LZ4` (Red / C / D / p99 C) | Native `Zstd -1` (Red / C / D / p99 C) |
|---|---:|---:|---:|---:|
| **Silesia `4K`** (512 msgs) | `41.37%` / `493` / `2,619` / `0.044ms` | `53.77%` / `222` / `659` / `0.034ms` | `42.72%` / `933` / `5,732` / `0.008ms` | `57.23%` / `450` / `1,233` / `0.014ms` |
| **Silesia `16K`** (512 msgs) | `46.66%` / `607` / `3,744` / `0.065ms` | `59.94%` / `338` / `1,174` / `0.084ms` | `48.04%` / `893` / `5,779` / `0.031ms` | `61.98%` / `551` / `1,802` / `0.046ms` |
| **Silesia `64K`** (128 msgs) | `49.80%` / `762` / `4,234` / `0.162ms` | `62.18%` / `402` / `1,282` / `0.264ms` | `51.82%` / `881` / `5,869` / `0.134ms` | `63.87%` / `732` / `2,245` / `0.164ms` |
| **Silesia `256K`** (128 msgs) | `51.86%` / `794` / `4,055` / `0.577ms` | `64.32%` / `415` / `1,276` / `0.925ms` | `54.24%` / `983` / `7,086` / `0.442ms` | `67.26%` / `682` / `2,366` / `0.610ms` |
| **NDJSON* `4K`** (512 msgs) | `53.75%` / `753` / `4,283` / `0.007ms` | `64.72%` / `286` / `715` / `0.020ms` | `55.77%` / `937` / `5,195` / `0.006ms` | `69.81%` / `452` / `1,242` / `0.014ms` |
| **NDJSON* `64K`** (128 msgs) | `70.99%` / `846` / `4,273` / `0.127ms` | `80.86%` / `584` / `1,756` / `0.158ms` | `72.42%` / `1,404` / `6,618` / `0.074ms` | `83.34%` / `1,187` / `3,294` / `0.108ms` |
| **Source `64K`** (128 msgs) | `64.05%` / `779` / `3,476` / `0.126ms` | `74.23%` / `428` / `1,358` / `0.202ms` | `66.23%` / `861` / `5,038` / `0.103ms` | `75.98%` / `613` / `2,173` / `0.176ms` |
| **Telemetry* `64K`** (128 msgs) | **`78.88%`** / `541` / **`3,389`** / `0.140ms` | **`78.88%`** / `519` / **`3,181`** / `0.151ms` | `26.10%` / `1,177` / `7,645` / `0.073ms` | `54.88%` / `832` / `1,853` / `0.122ms` |

*Dictionary-Trained 4 KiB NDJSON (`S5RP`, `dict_id=0x10B42B7E`, both no-dict and trained-dict outputs independently decompressed & verified):* `NoDict = 53.82%` $\to$ **`TrainedDict = 65.62%` (`+11.80 pp`)**.

### 4.2 Regimes 2 & 3: Datacenter, Structured Binary, 1 GiB Telemetry & OOD (Med-5, 32T unless noted)

| Corpus | Codec | Thr | Red% (Ratio) | Comp MB/s | Dec MB/s | Notes |
|---|---|---:|---:|---:|---:|---|
| **Silesia (211.94 MB)** | `STRATOS v4.5 [FAST]` | 32T | `66.13%` (2.95×) | `4,628.8` | `13,556.2` | v4.5 baseline (`03_native...`) |
| | **`STR5-FAST` (v5.1)** | **32T** | **`67.93%` (3.12×)** | **`6,577.9`** | **`17,714.7`** | **+1.93 pp vs v5.0**; +2.66 pp vs `Zstd -1` |
| | **`STR5-BALANCED` (v5.1)** | **32T** | **`70.48%` (3.39×)** | **`3,251.7`** | **`17,067.7`** | **+2.32 pp vs v5.0**; +2.26 pp over `Zstd -3` |
| | **`STR5-HIGH` (v5.1)** | **32T** | **`71.54%` (3.51×)** | **`1,080.5`** | **`18,200.4`** | **+2.49 pp vs v5.0**; beats `Zstd -12` on ratio & C! |
| | `STR5-FAST` (1T / 16T) | 1T / 16T | `67.65%` / `67.79%` | `438.0` / `4,200.8` | `1,362.8` / `12,239.4` | 1T D `2.23×` faster than v4.5 (`611 MB/s`) |
| | Native `LZ4` / `Zstd -1` / `-3` / `-12` | 32T | `52.59` / `65.27` / `68.22` / `71.00%` | `13,326` / `11,472` / `6,995` / `848` | `26,905` / `28,604` / `28,227` / `28,231` | Native C++ baselines (`03_native...`) |
| **Enwik8 (100.00 MB)** | **`STR5-FAST` / `BAL` / `HIGH`** | 32T | `60.91` / `64.55` / `65.52%` | `5,144` / `2,456` / `739` | `21,640` / `21,893` / `23,275` | `2.34×–2.52×` faster D vs v4.5 (`9,254 MB/s`) |
| | Native `Zstd -1` / `-3` / `-12` | 32T | `59.21` / `63.98` / `67.12%` | `8,496` / `5,120` / `611` | `27,376` / `24,431` / `27,047` | `STR5-FAST` +1.70 pp over `Zstd -1` |
| **Source Code (41.32 MB)** | **`STR5-FAST` / `BAL` / `HIGH`** | 32T | `77.65` / `80.21` / `81.60%` | `5,840` / `2,812` / `850` | `17,371` / `18,589` / `18,844` | +11% faster `FAST` C vs v5.0 |
| | Native `Zstd -1` / `-3` | 32T | `77.55` / `79.28%` | `7,665` / `5,824` | `23,580` / `23,043` | Native `Zstd` still faster on C & D |
| **NDJSON* (67.86 MB)** | **`STR5-FAST` / `BAL` / `HIGH`** | 32T | `83.24` / `84.60` / `85.72%` | `10,246` / `4,648` / `1,440` | `25,578` / `25,750` / `28,378` | +8.3% faster `FAST` C vs v5.0 |
| | Native `Zstd -1` / `-3` / `-12` | 32T | `84.65` / `84.12` / `87.19%` | `12,832` / `10,186` / `1,266` | `31,545` / `34,968` / `31,064` | Native `Zstd` still faster on JSON |
| **Telemetry* (64.00 MB)** | `STRATOS v4.5 [FAST]` | 32T | `79.99%` (5.00×) | `5,320.7` | `13,458.1` | v4.5 baseline |
| | **`STR5-FAST` Auto (v5.1)** | **32T** | **`81.23%` (5.33×)** | **`12,822.3`** | **`25,060.7`** | **2.41× C, 1.86× D, +1.24 pp vs v4.5** |
| | `STR5-FAST` Oracle-Stride32 | 32T | `81.23%` (5.33×) | `13,524.1` | `25,415.0` | **Auto overhead = `+5.47%` (`<10%`)** |
| | `STR5-FAST` (1T / 16T) | 1T / 16T | `81.23%` / `81.23%` | `1,127.7` / `9,189.7` | `3,414.5` / `20,520.1` | Beats `Zstd -1` 1T (`801 C / 1,991 D`) on BOTH C & D |
| | Native `LZ4` / `Zstd -1` / `libbsc` | 32T | `22.43` / `57.99` / `57.38%` | `11,061` / `10,227` / `147` | `28,561` / `27,151` / `184` | `STR5` leads ratio (+23 pp) & C; `LZ4`/`Zstd` lead D |
| **1 GiB Telemetry* (1.07 GB)** | **`STR5-FAST` Auto (v5.1, Warm)** | **32T** | **`82.09%` (5.58×)** | **`16,301.3`** | **`27,879.7`** | **2.66× C / 2.63× D** vs v4.5 warm (`6,139 / 10,610`); **`+2.35%`** auto overhead (`Oracle32: 16,685 / 27,830`) |
| **Random (16.78 MB)** | **`STR5-FAST`** vs `Zstd -1` / `LZ4` | 32T | `-0.01%` / `0%` / `-0.39%` | **`22,493`** / `7,921` / `12,042` | **`19,736`** / `17,612` / `17,671` | **2.84× faster C than `Zstd -1`, 1.87× vs `LZ4`** |
| **OOD-3 (24B)* / OOD-4 (44B)*** | **`STR5-FAST`** | 32T | **`85.52%`** / **`91.71%`** | **`8,073`** / **`11,092`** | **`17,170`** / **`21,767`** | AVX-512 arbitrary-stride (`+9.0%` D on `ood4` vs v5.0) |
| **OOD-6 (ZIPs, 104.6 MB)** | **`STR5-FAST`** | 32T | `0.06%` (1.00×) | **`13,434.9`** | **`23,082.5`** | Fast incompressible archive bypass |

*16 MiB Latency (`silesia.bin`, 32T, `STR5-FAST` with auto `512 KiB` sub-blocks, Med-5 verified):* **Compress = `3.85 ms` (`< 5 ms` target met)**, **Decompress = `1.50 ms`**.

### 4.3 Regime 4: WAN / Archival (`STR5-ARCH-FAST` & `STR5-ARCH-MAX` vs. `Zstd -19` & `libbsc`, Med-5)

| Corpus | `STR5-ARCH-FAST` (CPU / GPU) | `STR5-ARCH-MAX` (CPU / GPU) | Native `Zstd -19` (32T) | Native `libbsc` BWT (32T, 4 MiB) |
|---|---|---|---|---|
| **Silesia (211.94 MB)** | CPU: `74.98%` (`431 C / 1,538 D`)<br>GPU: `74.87%` (`708 C / 1,585 D`) | CPU: `76.53%` (`354 C / 601 D`)<br>GPU: `76.44%` (`529 C / 579 D`) | `73.01%` (`126 C / 25,990 D`) | `77.09%` (`308 C / 424 D`) |
| **Enwik8 (100.00 MB)** | CPU: `73.23%` (`422 C / 1,467 D`)<br>GPU: `73.12%` (`738 C / 1,564 D`) | CPU: `75.00%` (`300 C / 684 D`)<br>GPU: `74.89%` (`428 C / 695 D`) | `69.07%` (`115 C / 24,940 D`) | `75.51%` (`292 C / 431 D`) |
| **Source Code (41.32 MB)** | CPU: `84.12%` (`296 C / 1,468 D`)<br>GPU: `84.02%` (`534 C / 1,503 D`) | CPU: `85.20%` (`206 C / 437 D`)<br>GPU: `85.11%` (`317 C / 424 D`) | `83.70%` (`85 C / 24,051 D`) | `85.67%` (`225 C / 318 D`) |
| **NDJSON* (67.86 MB)** | CPU: `90.53%` (`300 C / 1,717 D`)<br>GPU: `90.43%` (`725 C / 1,661 D`) | CPU: `91.06%` (`253 C / 1,017 D`)<br>GPU: `90.95%` (`497 C / 1,026 D`) | `88.27%` (`89 C / 33,287 D`) | `91.22%` (`276 C / 592 D`) |
| **Telemetry* (64.00 MB)** | CPU: `81.85%` (`1,254 C / 2,611 D`)<br>GPU: `81.85%` (`1,256 C / 2,408 D`) | CPU: `82.17%` (`809 C / 1,313 D`)<br>GPU: `82.17%` (`813 C / 1,269 D`) | `59.00%` (`121 C / 16,923 D`) | `57.38%` (`147 C / 184 D`) |
| **Random (16.78 MB)** | CPU: `-0.00%` (`19,470 C / 17,988 D`)<br>GPU: `-0.00%` (`20,221 C / 18,151 D`) | CPU: `-0.00%` (`19,834 C / 18,044 D`)<br>GPU: `-0.00%` (`20,105 C / 17,681 D`) | `-0.00%` (`137 C / 18,001 D`) | `-0.00%` (`32 C / 12,836 D`) |

*GPU BWT Callback Verification (`02_v5_archival_gpu.txt`):* **`gpu_4m_offloads = 1,131 | cpu_fallbacks = 0`** across all Suite 4 GPU runs. The `~0.10 pp` reduction difference on 4 MiB GPU BWT blocks vs. CPU `libsais` BWT is caused by anchor metadata overhead: GPU cyclic BWT emits `2,048` anchors (`r = 2048`, `6 KiB`/frame) vs. CPU `libsais` `512` anchors (`r = 8192`, `1.5 KiB`/frame), a `+4.5 KiB / 4 MiB` ($\approx 0.11$ pp) difference.

### 4.4 Legacy `STR4 v1` Hybrid GPU+CPU & Standalone Zero-CUDA CPU Reader (`04`–`06`, Med-5)

| Mode / Artifact | Reduction | Compress MB/s | GPU Decode MB/s | Standalone Pure-CPU Decode MB/s |
|---|---:|---:|---:|---:|
| `STRATOS-HYBRID [ST6-1MB]` — `silesia.bin` (`04`) | `72.98%` (3.70×) | `2,384.9` | `1,162.2` | `695.7` (`silesia.bin.st6.str4`, `06`) |
| `STRATOS-HYBRID [BWT-4MB]` — `silesia.bin` (`05`) | `73.47%` (3.77×) | `1,584.6` | `3,979.5` | **`1,622.4`** (`silesia.bin.bwt.str4`, **`2.77×` vs v4.5 `585.2 MB/s`**) |
| `STRATOS-HYBRID [BWT-4MB]` — `enwik8` (`05`) | `72.18%` (3.59×) | `1,278.5` | `2,982.8` | **`1,330.9`** (`enwik8.bwt.str4`, `06`) |

### 4.5 Serialized Analytical Transfer-Time Model (Silesia 211.94 MB, Pure-CPU 32T)

*Model:* $T_{\text{eff}} = \text{raw}/C + (\text{wire\_bytes} \times 8)/\text{bandwidth} + \text{raw}/D$ (serialized non-pipelined upper bound combining live `01` STR5 measurements with measured `03` native baselines; represents a modeled win among the selected configurations rather than a live socket benchmark):

| Codec | Red% | 10 Mbps | 100 Mbps | 1 Gbps | 10 Gbps | 100 Gbps |
|---|---:|---:|---:|---:|---:|---:|
| **`STR5-ARCH-MAX`** | `76.53%` | `40,738.6 ms` | `4,930.3 ms` | `1,349.5 ms` | `991.4 ms` | `955.6 ms` |
| **`STR5-ARCH-FAST`** | `74.98%` | `43,055.5 ms` | **`4,872.6 ms` (#1)** | `1,054.3 ms` | `672.5 ms` | `634.3 ms` |
| **`STR5-HIGH`** | `71.54%` | `48,458.9 ms` | `5,032.9 ms` | `690.3 ms` | `256.0 ms` | `212.6 ms` |
| **`STR5-BALANCED`** | `70.48%` | `50,136.0 ms` | `5,083.4 ms` | `578.2 ms` | `127.7 ms` | `82.6 ms` |
| **`STR5-FAST`** | `67.93%` | `54,420.8 ms` | `5,481.8 ms` | `588.0 ms` | `98.6 ms` | `49.6 ms` |
| Native `libbsc BWT` (4 MiB) | `77.09%` | **`40,032.9 ms` (#1)** | `5,073.2 ms` | `1,577.2 ms` | `1,227.6 ms` | `1,192.7 ms` |
| Native `Zstd -19` | `73.01%` | `47,446.7 ms` | `6,261.1 ms` | `2,142.5 ms` | `1,730.6 ms` | `1,689.5 ms` |
| Native `Zstd -12` | `71.00%` | `49,427.3 ms` | `5,174.5 ms` | `749.2 ms` | `306.7 ms` | `262.4 ms` |
| Native `Zstd -3` | `68.22%` | `53,921.1 ms` | `5,426.1 ms` | **`576.6 ms` (#1)** | `91.7 ms` | `43.2 ms` |
| Native `Zstd -1` | `65.27%` | `58,910.9 ms` | `5,914.4 ms` | `614.7 ms` | **`84.8 ms` (#1)** | **`31.8 ms` (#1)** |
| Native `LZ4` | `52.59%` | `80,407.8 ms` | `8,062.2 ms` | `827.6 ms` | `104.2 ms` | **`31.8 ms` (#1)** |

### 4.6 Seek, Standalone FEC Helper Timing & Verified Streaming Memory Footprints (`Suite 5B`)

- **`STSK` Random-Access Seek (`211.94 MB` Silesia, 203 frames):** Index load = **`0.005 ms`**, 4 KiB random range-read p50 = **`0.921 ms`** (`EXACT=YES`).
- **Standalone `XOR(8,1)` FEC Helper (`stratos_fec_xor_parity` + `stratos_fec_xor_recover`, decompression verified outside timer):** Dropping packet `#3` (`11,693 B`) recovered in **`0.005 ms`** (`EXACT=YES`). Integrated one-shot and streaming `S5PK` `XOR(K,1)` recovery (including terminal singleton recovery & multi-drop rejection) is verified in `tests/asan_regression_fuzz.cpp [5.2]` and `[5.4]`.
- **Verified Live Streaming Memory Footprints (Worker + Total Stream Arena including I/O, scratch & FEC buffers):**
  - `RPC` (`STREAM`, 32 KiB blk): `EncWorker = 0.14 MiB` (**`Arena = 0.21 MiB < 0.25 MiB`**) | `DecWorker = 0.14 MiB` (**`Arena = 0.20 MiB < 0.25 MiB`**)
  - `RPC+FEC` (`FEC_GROUP`, default 8 KiB blk, `K=8`, 128 KiB incompressible): `EncWorker = 0.14 MiB` (**`Arena = 0.18 MiB < 0.25 MiB`**) | Intact `DecArena = 0.02 MiB` (worst-case drop-packet-0 `DecArena < 0.25 MiB` asserted live in `[5.4]`)
  - `FAST` (`STREAM`): `EncWorker = 0.72 MiB` (**`Arena = 2.72 MiB < 4.00 MiB`**; stays **`< 3.76 MiB < 4.00 MiB`** even when `1 MiB` `tf_buf` activates for `MED16_V2`/`STRD_V2`, asserted live in `[5.6a]`) | `DecWorker = 0.15 MiB` (**`Arena = 1.55 MiB < 4.00 MiB`**)
  - `HIGH` (`STREAM`): `EncWorker = 1.59 MiB` (**`Arena = 2.59 MiB < 4.00 MiB`**) | `DecWorker = 0.15 MiB` (**`Arena = 0.84 MiB < 4.00 MiB`**)
  - `ARCHIVAL_MAX` (`STREAM`): `EncWorker = 26.82 MiB` (**`Arena = 34.82 MiB`**) | `DecWorker = 24.82 MiB` (**`Arena = 29.77 MiB`**); 4T O(1)-directory wave-bounded one-shot receiver `<= 106 MiB <= 128 MiB`.

---

## 5. Adversarial Peer Review Audit Trail & Sanitizer Verification

STRATOS v5.0 underwent **three rounds of independent adversarial review** by **Neon** and **Astra** (Architecture Review, Implementation & Benchmark Review, and Final Re-Check, where Astra compiled live exploit and 1,000,000-frame reproducers against `stratos_c_api.o`). Every Blocker and Major across all rounds was resolved and locked down in [`tests/asan_regression_fuzz.cpp`](../tests/asan_regression_fuzz.cpp) Section `[5/5]` and [`tests/c11_abi_smoke.c`](../tests/c11_abi_smoke.c):

| Source / ID | Defect Identified | Production Fix & Permanent Regression Proof |
|---|---|---|
| **Astra B1 / Neon M2** | `S5PK` lacked wire `dict_id` and `stratos_inspect_frame` omitted `dict_id`. | Added `S5PK_FLAG_DICT` (`0x40`) + 4B `dict_id` (covered by `pkt_hash32`), fail-closed `MISSING_DICT`/`DICT_MISMATCH`, and `dict_id` reporting in `str5_inspect_frame`. Tested in `[5.2]`. |
| **Astra B2 & M1 / Neon M2, M3** | Silent interior/terminal `S5PK` packet drops; streaming FEC skipped parity & continuity. | Added `S5PK_FLAG_LAST` (`0x20`) EOM commitment, trailing `XOR(1,1)` singleton parity, and full one-shot + streaming `Str5DStream` `XOR(K,1)` recovery (`ST_FEC_DRAIN`) & continuity enforcement. All 5 Astra loss scenarios verified in `[5.2]` & `[5.4]`. |
| **Astra B3 / Neon B6** | Unbounded `Arch5ParsedFrame` and `std::vector<FrameRef>` exceeded `128 MiB` on 1M-frame archival streams. | Replaced Pass 1 with zero-allocation `O(1)` scan and Pass 2 with fixed `2,560 B` stack `FrameRef wave[64]`, keeping receiver `<= 106 MiB` (`101.4 MiB` at 32T / `25.5 MiB` at 4T measured on 1M frames). 40,001-frame archival test in `[5.5]`. |
| **Astra B4 / Neon B3, B10** | `STSK` failed past 65,535 frames and trusted unvalidated `ublk`. | 32-bit `fi` hash + `fseq == (fi & 0xFFFF)` + strict per-entry `ublk` validation. 65,537-frame & forged-`ublk` tests in `[5.3]`. |
| **Astra B5** | `LZ5RpcCtx`, `HIGH`, and default `RPC+FEC` exceeded `<256 KiB` / `<4 MiB` total stream arenas. | Unionized `LZ5RpcCtx` (`148.5 KiB`), packed 8B `DC5Seq` + `128K` chain, O(1)-packet `fec_xor_acc` + 8 KiB default `RPC+FEC` + one-by-one `ST_FEC_DRAIN`. All caps (incl. `RPC+FEC` drop-0) asserted live in `[5.4]`. |
| **Astra M3 / Neon B6** | Incomplete `STSK` validation & shifted frame boundaries accepted by one-shot/streaming decoders. | Added 88-byte `StratosHash64Stream` (`O(1)` RAM) verifying every 12B entry, exact per-frame `(csz, usz)` boundary digest, `ublk` uniformity, exact total span, and footer checksum in both streaming and one-shot decoders. Tested (incl. 1-byte shifted boundary) in `[5.3]`. |
| **Neon B1, B2, B4, B5, B7–B9 / Astra M2, M4–M8** | `rpc5_put_ext` bounds, `fastdec5` OpenMP barrier deadlock, Mode 6 `lsz==0`, `pos>size`, `STR4` 4 MiB guard, GPU 20-bit `cgid` overflow, unchecked CUB & `sgpu_sync_copy`, `compress_bound` wrap, private GPU hook, unread streaming FEC parity, and doc/quickstart errors. | All fixed across `stratos_lz5.hpp`, `stratos_ast5.hpp`, `stratos_archival5.hpp`, `stratos_str5.hpp`, `stratos_codec.hpp`, `stratos_c_api.cpp`, `stratos_gpu_dll.cu`, `stratos_hybrid_main.cpp`, `stratos_v5_bench.cpp`, and `README.md`. |

### Complete Sanitizer & Regression Proof (`docs/results_v5/07_full_tests_and_sanitizers.txt`)

- **`[0/5]` Pure C11 ABI Smoke Test (`gcc -std=c11 -Wall -Wextra -Werror`):** **PASS** (4 profiles + standalone C11 Quickstart API pattern round-tripped cleanly; literal `README.md` Quickstart program also compile-tested standalone under `-std=c11 -Wall -Wextra -Werror`).
- **`[1/5]` 8 GiB Encoder/Decoder Symmetry Cutoff:** **PASS** (`BWT_ret=0`, `ST6_ret=0`).
- **`[2/5]` 20 Cross-Compiler Negative CLI & Empty-Arg Guards (10 GCC + 10 MSVC ASan):** **PASS**.
- **`[3/5]` & `[EXTRA 1/2]` Full Regression & 9,975-Check Fuzz Suite (GCC + GPU AND MSVC `/fsanitize=address`):**
  - Embedded-NUL `WRTv5` & OOD-4 44B struct routing (`90.61%`, `BCJ=0`): **PASS**.
  - `STRC v1` full-container fuzzing (3,571 checks, all 6 transforms active): `rejected=3542`, `benign_unchanged=29`, **0 corrupted accepts, 0 ASan errors**.
  - `STR4 v1` full-container (800 checks) + inner-batch CPU+GPU (604 checks, `gpu_batch_checks=304`): **0 corrupted accepts, 0 ASan errors**.
  - `STRATOS v5.1` `[5.1]..[5.6a]` adversarial + v5.1 (`MED16_V2`, `ARCH5_TF_MED16` ZigZag, arbitrary-stride SIMD `STRD_V2`, `FAST<4MiB` active `tf_buf`) repros + `[5.6b]` 5,000-check fuzzing (`STR5`, `S5RP`, `S5PK`, `STSK`): `rejected=4988`, `benign_exact=12`, **0 crashes, 0 ASan errors**.
- **`[4/5]` Standalone Zero-CUDA `STR4` Pure-CPU Reader:** **PASS** (`EXACT=YES`).
- **`[EXTRA 2/2]` NVIDIA `compute-sanitizer --tool memcheck`:** **`ERROR SUMMARY: 0 errors`**.

---

## 6. Practical Real-World Application SOTA Evaluation & v5.1 Improvements

Following the v5.0 sign-off, we benchmarked STRATOS across **18 real-world and OOD application domains** (`08_domain_sota_matrix_v51.txt`, 32T, Med-3, bit-exact verified) against `Zstd -1`, `Zstd -19`, and `libbsc BWT` (4 MiB) to identify where STRATOS is genuinely SOTA in practice versus where fixable bottlenecks or structural tradeoffs existed.

### 6.1 Key v5.1 Engineering Fixes Driven by Domain Profiling

1. **`MED16_V2` Zero-Extra-RAM Gradient-Context 16-Bit Raster Codec (`tf == 7`) + `ARCH5_TF_MED16` ZigZag (`bit 5 = 0x20`):** Replaced raw LZ77-on-MED16 residuals (`tf == 4`, retained for backward-compatible decode) with a 2-pass 8-bucket gradient-context ZigZag coder reusing `ws.tf_buf` (0 extra RAM) with per-bucket `CONST`/`RAW`/`FSE10`/`HUFF5` dispatch. Upgraded `detect_med16_v5` to probe two interior slices (`n/4`, `3n/4`, avoiding dark medical borders), perform coarse-to-fine exact width scan with harmonic divisor reduction (`W/2..4`), and verify actual 2D ZigZag entropy gain (`>= 1.00 bpb`). Lifted `mr` (`+15.32 pp` in `FAST`, `+2.41 pp` in `ARCH-M`), `x-ray` (`+5.14 pp` in `FAST`), and `ood5` (`+10.29 pp` in `FAST`, `+1.76 pp` in `ARCH-M`).
2. **Classifier Precision & Miller-Madow Stride Fix:** Added 3-point quartile uniformity check (`is_uniform_stride_dc`) eliminating heterogeneous binary false positives (`mozilla` `STR5-FAST` jumped **`53.57% -> 61.33%` (+7.76 pp)**, now beating `Zstd -1`; `ood1` `ARCH-MAX` jumped **`68.54% -> 70.64%` (+2.10 pp)**, now beating `libbsc` and `Zstd -19`). Fixed Miller-Madow finite-sample bias in `detect_best_stride_v5` via constant `rows = 128` across candidates so real NASA `sao` detects true `S=28` instead of `2×` harmonic `S=56` (`35.95% -> 36.28%`).
3. **AVX-512 / AVX2 Arbitrary-Stride `STRD_V2` (`S in [2..64]`):** Vectorized general-stride row-delta and prefix-sum decode for all `S in [2..64]` (previously scalar outside `S=32/64`), lifting `ood4` (`S=44`) decode throughput by `+9–13%` (`19.6 -> 21.8–22.3 GB/s`).
4. **8-Slice Majority Archival Incompressible Bypass (`is_block_incompressible_arch5`):** Skips already-compressed ZIP/DEFLATE 4 MiB blocks even when 1–2 slices land on headers or slight DEFLATE skew, accelerating `ood6` real ZIP archives by **31× (`ARCH-FAST`: `545 -> 17,092 MB/s`)** and **66× (`ARCH-MAX`: `250 -> 16,618 MB/s`)**.
5. **L2-Hot 32K `DC5-FAST` Hash & Active `tf_buf` `< 4 MiB` Guarantee:** Lazily allocates only `128 KiB` (`32K` u32) `h_long` in `LZ5_FAST` (deferring `h_short`/`chain` to `BALANCED`/`HIGH`), shrinking `FAST` `EncWorker` from `1.09 MiB` to `0.72 MiB` so `STRATOS_PROFILE_FAST` streaming stays strictly `< 4 MiB` even when `1 MiB` `tf_buf` activates for `MED16_V2` or `STRD_V2`.

### 6.2 Verified 18-Domain Real-World & OOD Matrix (`docs/results_v5/08_domain_sota_matrix_v51.txt`, 32T)

| Domain (MB) | `STR5-FAST` (R% / C / D) | `STR5-ARCH-F` (R% / C / D) | `STR5-ARCH-M` (R% / C / D) | `Zstd -1` (R% / C / D) | `Zstd -19` (R% / C / D) | `libbsc` 4M (R% / C / D) | Practical Winner |
|---|---:|---:|---:|---:|---:|---:|---|
| **`sao`** Real NASA StarCat (7.3) | **`36.28` / `3905`/`10955`** | `33.31` / `98`/`596` | `35.09` / `50`/`72` | `13.70` / `2605`/`7368` | `30.70` / `43`/`4727` | `35.51` / `29`/`24` | **STRATOS (`FAST` beats ALL 3 axes!)** |
| **`mr`** Real 16-bit MRI (10.0) | **`78.36` / `2899`/`4367`** | `78.16` / `153`/`359` | **`79.37` / `89`/`118`** | `61.71` / `3740`/`9969` | `67.48` / `58`/`6657` | `77.42` / `57`/`72` | **STRATOS (`FAST` & `ARCH-M` beat `libbsc`!)** |
| **`x-ray`** Real 16-bit XR (8.5) | **`55.34` / `2099`/`3396`** | `54.03` / `99`/`329` | `54.66` / `43`/`47` | `20.08` / `5215`/`7397` | `37.24` / `43`/`3925` | `55.18` / `27`/`36` | **STRATOS (`FAST` beats `libbsc` @ 78× C!)** |
| **`ood5`** 16-bit SciImg (31.7) | **`56.12` / `5374`/`8287`** | `65.01` / `327`/`988` | **`65.24` / `153`/`207`** | `5.76` / `12467`/`24830` | `20.28` / `158`/`12965` | `50.85` / `81`/`88` | **STRATOS (+14.4 pp over `libbsc`!)** |
| **`ood1`** Real WinDLLs (34.5) | `61.87` / `5346`/`15356` | `68.40` / `232`/`1302` | **`70.64` / `138`/`233`** | `57.49` / `7530`/`20270` | `68.17` / `107`/`20103` | `69.25` / `126`/`139` | **STRATOS (`ARCH-M` #1 ratio & faster than `libbsc`)** |
| **`ooffice`** Real DLL (6.2) | `49.30` / `1990`/`6478` | `59.65` / `55`/`453` | **`62.25` / `31`/`47`** | `41.48` / `2363`/`5738` | `56.24` / `35`/`4272` | `58.46` / `27`/`29` | **STRATOS (+3.8 pp over `libbsc`, +6.0 vs `-19`)** |
| **`xml`** Real XML (5.3) | `85.08` / `3084`/`9682` | `92.13` / `111`/`517` | **`92.83` / `81`/`113`** | `86.88` / `3120`/`8961` | `90.92` / `19`/`8142` | `92.77` / `94`/`144` | **STRATOS (`ARCH-M` #1 ratio) / `Zstd -1` speed** |
| **`ood2`** Real C++ Src (16.9) | `86.13` / `5122`/`17583` | `90.02` / `200`/`1731` | **`91.48` / `159`/`266`** | `86.45` / `7844`/`21209` | `90.29` / `60`/`20560` | `91.39` / `159`/`213` | **STRATOS (`ARCH-M` #1 ratio & faster D) / `Zstd -1`** |
| **`telemetry`** Gen 32B (64.0) | **`81.23` / `10505`/`24349`** | `81.85` / `1264`/`2531` | **`82.17` / `790`/`1325`** | `57.99` / `12557`/`34431` | `59.00` / `121`/`16751` | `57.38` / `146`/`185` | **STRATOS (+23–25 pp over all)** |
| **`ood4`** Gen 44B (33.6) | **`91.72` / `9402`/`22282`** | `92.79` / `783`/`2774` | **`93.13` / `506`/`866`** | `73.00` / `7268`/`17622` | `82.75` / `118`/`17924` | `84.23` / `163`/`214` | **STRATOS (`FAST` beats `Zstd -1` on ALL 3 axes!)** |
| **`ood6`** Real ZIPs (104.6) | `0.06` / `11838`/`21414` | **`-0.00` / `17092`/`22075`** | **`-0.00` / `16618`/`20891`** | `0.04` / `20341`/`23230` | `0.21` / `211`/`20689` | `0.14` / `158`/`157` | **STRATOS Archival (79×–108× faster bypass)** |
| **`mozilla`** Real EXE (51.2) | `61.33` / `5399`/`17244` | `65.43` / `209`/`1447` | `67.48` / `116`/`185` | `60.85` / `9959`/`27200` | **`68.82` / `127`/`18132`** | `68.50` / `122`/`124` | `Zstd -1/-19` (`STR5-FAST` now beats `Zstd -1` ratio) |
| **`osdb`** Real MySQL (10.1) | `63.71` / `4799`/`12389` | `73.93` / `115`/`512` | `76.30` / `63`/`118` | `62.64` / `4552`/`13005` | `67.21` / `46`/`9360` | **`76.71` / `62`/`70`** | `STR5-FAST` vs `Zstd -1`; `libbsc`/`ARCH-M` archival |
| **`nci`** Real ChemDB (33.6) | `89.41` / `11736`/`25892` | `95.24` / `361`/`1717` | `95.66` / `293`/`703` | **`91.42` / `15611`/`39161`** | `94.00` / `79`/`23134` | **`95.72` / `321`/`623`** | `Zstd -1` (LAN) / `libbsc` (`+0.06 pp`) |
| **`samba`** Real C Src (21.6) | `74.36` / `5931`/`19302` | `79.40` / `173`/`1425` | `81.14` / `95`/`138` | `74.34` / `8267`/`15624` | `79.80` / `59`/`20499` | **`81.43` / `103`/`114`** | `Zstd -1` (C speed) / `libbsc` (`+0.29 pp`) |
| **`dickens`** Real Prose (10.2) | `59.77` / `3352`/`12826` | `74.69` / `113`/`552` | `76.39` / `58`/`109` | `58.01` / `3268`/`11033` | `69.01` / `37`/`7225` | **`76.91` / `54`/`77`** | `STR5-FAST` beats `Zstd -1`; `libbsc` (`+0.52 pp`) |
| **`webster`** Real Dict (41.5) | `67.73` / `4535`/`17603` | `80.94` / `266`/`1529` | `82.16` / `187`/`449` | `66.90` / `7112`/`25698` | `75.87` / `83`/`21805` | **`82.50` / `183`/`275`** | `Zstd -1` (speed) / `libbsc` (`+0.34 pp`) |
| **`ndjson`** Gen JSON (67.9) | `83.24` / `9565`/`26531` | `90.53` / `327`/`1630` | `91.06` / `247`/`976` | **`84.65` / `15237`/`40406`** | `88.27` / `85`/`28515` | **`91.22` / `280`/`594`** | `Zstd -1` (LAN) / `libbsc` (`+0.16 pp`; `ARCH-M` 1.6× D) |
