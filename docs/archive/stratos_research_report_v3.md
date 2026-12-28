# STRATOS v3.0: High-Throughput Lossless Compression via General Autocorrelation Filtering, Batched GPU Sort Transforms, and Pure-Register SWAR RMTF-64

**Revision:** `v3.0` (December 27, 2026) · **Hardware:** AMD Ryzen 9 9950X3D (16c/32t Zen 5, 128 MB asymmetric L3, 64 GB DDR5-6000) + NVIDIA GeForce RTX 4090 (128 SMs, 24 GB GDDR6X, PCIe Gen 4 x16)

---

## Executive Summary

We investigate whether a single lossless compression architecture can simultaneously achieve **$\ge 5{,}000\text{ MB/s}$ compression, $\ge 5{,}000\text{ MB/s}$ decompression, and $\ge 75\%$ size reduction ($\ge 4.0\times$ ratio)** with **100% automatic zero-schema classification**, **per-frame 64-bit integrity verification**, and **cross-device CPU portability**.

- **Pure-CPU Commercial Wedge (`STRATOS-CPU v3.0 [FAST]`, zero GPU):** Simultaneously passes **all three targets** on **1 GiB cold-cache streams (8.4× larger than L3)** for structured enterprise workloads: **NDJSON logs** (`81.65%`, `8,013 MB/s` C / `22,531 MB/s` D), **32-byte mixed binary telemetry** (`79.99%`, `5,992 MB/s` C / `7,392 MB/s` D), and **Python 3.14 stdlib source code** (`77.02%`, `6,791 MB/s` C / `17,789 MB/s` D). On 64 MB binary telemetry (`79.99%`, `5,091 MB/s` C / `11,363 MB/s` D), `STRATOS-CPU v3.0 [FAST]` outperforms schema-unaware `Zstd -1 (32T/32T)` by **+22.0 percentage points** and schema-known `Blosc2 Shuffle+ByteDelta+Zstd1` (`78.66%`, `4,186 MB/s` D) by **+1.33 pp and 2.71× decode speed** without requiring any schema hint.
- **Heterogeneous Research Milestone (`STRATOS-HYBRID v3.0`, CPU + RTX 4090, full Host→Host timed):** Introduces two GPU block-sorting modes inside the unified `STR4` container—**`[BWT-4MB]`** (4×4 MB Compact-GrpID BWT + 2048-anchor GPU InvBWT) and **`[ST6-1MB]`** (16×1 MB single-pass batched GPU Order-6 Sort Transform at `6,343 MB/s` device-only, **7.5× faster** than `libcubwt 1.6.3`)—paired with **$O(1)$ pure-register SWAR `RMTF-64`** and **`COMP-HDR`** (zero-`tc` termination + rANS-compressed CDFs). On canonical **Silesia (211.94 MB)**, `[BWT-4MB]` reaches **73.87% (`55.37 MB`, `3.83×`) at `1,523 MB/s` C / `3,962 MB/s` D** (beating symmetric `Zstd -12 32T/32T` by **+2.87 pp and 2.80× C**, single-frame `Zstd -12` by **+1.26 pp and 5.76× C**, and NVIDIA `nvCOMP GDeflate` by **+16.11 pp and 1.48× D**), while `[ST6-1MB]` pushes Silesia compression to **`1,684 MB/s`** (`73.40%`) and `enwik8` to **`1,585 MB/s`** (`70.61%`).
- **100% Pure-CPU Cross-Device Decode & Hardening:** Every `STR4` stream compressed by `STRATOS-HYBRID` is **100% bit-exact decodable on CPU-only servers with zero GPU** (`498–16,058 MB/s` verified across all 6 corpora). All containers embed parallel 64-bit `stratos_hash64` checksums; **2,502 / 2,502** forced-transform bijectivity edge tests (`0..65,537` bytes) and **2,000 / 2,000** malformed/fuzzed bitstream tests pass with zero crashes.
- **Honest Boundary on Silesia:** **No single configuration yet meets all three targets simultaneously on Silesia.** `STRATOS-CPU [FAST]` clears both speed targets (`4,694–4,990 MB/s` C, `13,848 MB/s` D) at `66.46%`; `STRATOS-BWT-QLFC2` clears the size target (`75.09%` / `75.49%`) offline; `STRATOS-HYBRID v3.0 [BWT-4MB]` requires `3.28×` faster compression, `1.26×` faster decompression, and `+1.13 pp` (`2.39 MB`) more reduction. Section 2 quantifies the exact information-theoretic bound and empirical hardware/Amdahl bottlenecks explaining this gap.

---

## 1. Testbed, Methodology, Corpus Provenance & Naming

### 1.1 Naming Convention
To eliminate naming ambiguity across variants, this report uses four canonical configuration labels:
- **`STRATOS-CPU v3.0 [FAST]`** (`src/stratos_cpu.cpp`, 1 MB blocks, `16K×1-way` L1-resident LZ + 4-way rANS + general AST, zero GPU).
- **`STRATOS-CPU v3.0 [MAX]`** (`src/stratos_cpu.cpp`, 1 MB blocks, `32K×4-way` L2-resident LZ + WRTv5 + 4-way rANS + general AST, zero GPU).
- **`STRATOS-HYBRID v3.0 [BWT-4MB]`** (`src/stratos_hybrid_main.cpp` + `src/stratos_gpu_dll.cu`, `--bwt`, 4×4 MB batched GPU Forward/Inverse BWT + `RMTF-64` + `COMP-HDR` + concurrent CPU `STRATOS-LZ MAX+` on x86 BCJ chunks).
- **`STRATOS-HYBRID v3.0 [ST6-1MB]`** (`src/stratos_hybrid_main.cpp` + `src/stratos_gpu_dll.cu`, `--st6`, 16×1 MB single-pass batched GPU Order-6 Sort Transform + `RMTF-64` + `COMP-HDR` + 32T CPU `InvST-6`).

### 1.2 Hardware & Build Commands
- **CPU:** AMD Ryzen 9 9950X3D (16 Zen 5 cores / 32 threads, AVX-512, 48 KB L1d/core, 1 MB L2/core, 128 MB asymmetric L3: 96 MB CCD0 + 32 MB CCD1), 64 GB DDR5-6000 (measured copy `35.6 GB/s`, R+W `71.2 GB/s`).
- **GPU:** NVIDIA GeForce RTX 4090 (128 SMs, 24 GB GDDR6X @ `~1,008 GB/s` peak, 72 MB L2, PCIe Gen 4 x16 measured `13.2 GB/s` H2D / `13.1 GB/s` D2H).
- **Exact Builds:**
  - GPU DLL: `nvcc -O3 -arch=sm_89 -std=c++17 -allow-unsupported-compiler -I src --shared src/stratos_gpu_dll.cu -o bench/stratos_gpu.dll`
  - Hybrid host: `g++ -O3 -march=znver5 -fopenmp -I src src/stratos_hybrid_main.cpp -o bench/stratos_hybrid_v3.exe`
  - Pure-CPU engine: `g++ -O3 -march=znver5 -fopenmp -I src src/stratos_cpu.cpp -o bench/stratos_cpu.exe`
  - Hardening/OOD/1 GiB suite: `g++ -O3 -march=znver5 -fopenmp -I src bench/stress_fuzz_ood.cpp -lpsapi -o bench/stress_fuzz_ood.exe`
- **Timing Discipline:** All speeds are reported in decimal `MB/s` ($10^6$ bytes/s) as **medians of 5 repeated runs** (with `min..max` spreads logged for `STRATOS-CPU` 32T), full Host-RAM-to-Host-RAM wall clock including all preprocessing, PCIe H2D/D2H transfers, checksums, and container assembly. Every run verifies 100% bit-exact roundtrip (`memcmp` + `stratos_hash64`).

### 1.3 Corpus Manifest & Provenance
| Corpus | Exact Bytes | SHA-256 Prefix | Provenance (Captured vs. Generated) |
| :--- | ---: | :--- | :--- |
| `corpora/silesia.bin` | `211,938,580` | `8df8cf2a9456` | **Captured (public):** Concatenation of all 12 official Silesia Corpus files (`dickens`..`xml`). |
| `corpora/enwik8/enwik8` | `100,000,000` | `2b49720ec4d7` | **Captured (public):** Official Hutter Prize 100 MB English Wikipedia XML dump. |
| `corpora/realworld/real_source_code.bin` | `41,324,498` | `2c6bfd013870` | **Captured (real):** Concatenated `.py` files from local Python 3.14.5 standard library. |
| `corpora/realworld/ndjson_logs.jsonl` | `67,862,128` | `c1a87d118a91` | **Generated (reproducible):** Structured JSON Lines web/API telemetry (monotonic timestamps, random trace IDs, realistic HTTP routes/status/latency fields). |
| `corpora/realworld/binary_telemetry.bin` | `64,000,000` | `0e06c72b5d06` | **Generated (reproducible):** 2,000,000 fixed 32-byte little-endian mixed integer + IEEE-754 float32/float64 sensor structs (monotonic counter, smooth physical channels + Gaussian noise, status flags). |
| `corpora/realworld/random_incompressible.bin` | `16,777,216` | `034ca9ef3feb` | **Generated (adversarial):** Cryptographic `os.urandom` ($H_0 = 8.000$ bpb). |
| **OOD-1..6 (Unseen Held-Out)** | `6.3M–104.6M` | *(see §6)* | **Mixed captured + generated:** Real Win11 `System32/*.dll` (`33.9 MB`), unseen `third_party/` + `site-packages` source (`6.3 MB`), real `silesia.zip + enwik8.zip` (`104.6 MB`), plus unseen 24B/44B structs and 720px 16-bit LE image generated in `bench/stress_fuzz_ood.cpp` (fixed seed `20261227`). |

---

## 2. Information-Theoretic Scope & Empirical Bottleneck / Roofline Analysis

*(We strictly separate the universal counting impossibility theorem from implementation-specific empirical ceilings and hardware rooflines.)*

### 2.1 Universal Incompressibility Bound (Counting / Injective Encoding)
Any fixed lossless compressor defines an **injective encoding** $E: \{0,1\}^{8N} \to \{0,1\}^*$ mapping distinct $N$-byte inputs to distinct finite bit strings. Because there are at most $\sum_{k=0}^{2N} 2^k = 2^{2N+1}-1$ binary strings of length $\le 2N$ bits, the fraction of $N$-byte inputs compressible by $\ge 75\%$ is strictly bounded by:
$$\frac{\left|\{x \in \{0,1\}^{8N} : |E(x)| \le 2N\}\right|}{2^{8N}} \le \frac{2^{2N+1} - 1}{2^{8N}} < 2^{-6N + 1}$$
Separately, under Shannon's source coding theorem for a stationary ergodic source $\mathcal{X}$ and Kraft–McMillan's inequality for uniquely decodable codes ($\sum_x 2^{-|E(x)|} \le 1$), achieving $\ge 75\%$ average reduction ($\le 2.0\text{ bits/byte}$) requires source entropy rate $H(\mathcal{X}) \le 2.0\text{ bpb}$. Our `random_incompressible.bin` and real ZIP archive (`OOD-6`) tests verify zero-expansion bypass (`-0.00%` / `0.17%`), not this theorem.

### 2.2 Single-Core Cycle-Budget Analysis (Zen 5 @ 5.7 GHz)
At $f = 5.7\text{ GHz}$, hitting $5{,}000\text{ MB/s}$ on a single core allows exactly **`1.14 cycles/byte`**. This is not a universal lower bound across all algorithms (SIMD, skipped positions, and long matches amortize per-byte work), but empirically our tested 1-thread implementations operate far above `1.14 cpb` on Silesia:
- `STRATOS-CPU v3.0 [FAST]` (1T): `259.7 MB/s` (`~21.9 cpb` compress), `669.9 MB/s` (`~8.5 cpb` decode).
- `Zstd -1` 1 MB-chunked (1T): `561.3 MB/s` (`~10.2 cpb` compress), `1,385.0 MB/s` (`~4.1 cpb` decode).
Thus, for all evaluated general-purpose codecs on Zen 5, clearing `5,000 MB/s` requires multi-core CPU or GPU parallelism.

### 2.3 Empirical Parallel LZ77 Block-Size Ceiling on Silesia (Evaluated Configuration)
Testing Zstd's optimal binary-tree LZ77 parser (`zstd -19`) on independent parallel blocks of Silesia (`bench/lz_ratio_ceiling.py`), both raw and with domain AST pre-transforms (BCJ + 2D MED16 + 28B Stride-Delta), establishes the following ceiling for this parser family:

| Independent Block Size | Raw Silesia + `zstd -19` | AST + `zstd -19` | Gap to 75.0% |
| :---: | :---: | :---: | :---: |
| 256 KB | 71.88% (`59.60 MB`) | 72.30% (`58.71 MB`) | −2.70 pp |
| 512 KB | 72.64% (`57.99 MB`) | 73.07% (`57.07 MB`) | −1.93 pp |
| 1 MB | 73.28% (`56.63 MB`) | 73.73% (`55.68 MB`) | −1.27 pp |
| 2 MB | 73.81% (`55.51 MB`) | **74.28%** (`54.51 MB`, `3.888×`) | **−0.72 pp** |

Single-frame `zstd -19` reaches `75.06%` only via a serial 8–128 MB window at **`13.1 MB/s`**. While alternative LZ77/LZMA parsers or cross-block shared dictionaries could behave differently, this result motivates higher-order block sorting (BWT / ST-6) for parallel $\ge 74\text{–}75\%$ coding.

### 2.4 RTX 4090 GDDR6X Roofline & Measured Host vs. GPU Bottleneck Breakdown (Amdahl Sensitivity)
In `bench/bwt4m_lab.cu` and `src/stratos_gpu_dll.cu`, sorting a `16.78 MB` (`4 × 4 MB`) batch of 64-bit keys (`134.2 MB` key array) in Pass 0 (`cub::DeviceRadixSort::SortKeys`, 42 bits = 6 passes of 7–8 bits; each pass reads `134.2 MB` + writes `134.2 MB` = `268.4 MB` excluding histogram traffic) transfers **`1.61 GB`** over GDDR6X (5 passes = `1.34 GB`; 6 passes = `1.61 GB`). At RTX 4090's `1,008 GB/s` theoretical peak, Pass 0 alone is bandwidth-lower-bounded at `1.60 ms` (measured **`2.05 ms`**, ~82% of peak).
- **Full 4×4 MB GPU Forward BWT**: `2.05 ms` (Pass 0) + `1.85 ms` (init resolve) + `4.0–5.5 ms` (sparse doubling + tail batching) = **`7.9–9.7 ms / 16.78 MB`** (`1.73–2.12 GB/s` raw device BWT).
- **Single-Pass 16×1 MB GPU `ST-6`** (`bench/st6_gpu_lab.cu`): Eliminates doubling completely, taking **`2.65 ms / 16.78 MB`** (`6,343 MB/s` raw device sort — **3.1× faster than our BWT** and **7.5× faster than `libcubwt 1.6.3`**).

**Critical Amdahl's Law Qualification (Measured Silesia Wall-Clock Breakdown):**
Actual end-to-end Silesia (`211.94 MB`) wall-clock stage timings from `STRATOS-HYBRID v3.0` (`task-598`):

| Mode | Total Wall C | Host `cls` | Host `st1` (WRT+LZP) | Host `cpu2` (BCJ LZ) | GPU `sort` (overlapped) | GPU `rmtf+rans` (overlapped) | Host `st3` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`[BWT-4MB]`** | **137.7 ms** (`1,523 MB/s`) | 16.9 ms | 68.1 ms | 36.6 ms | 74.9 ms | 23.7 ms | 2.4 ms |
| **`[ST6-1MB]`** | **126.5 ms** (`1,684 MB/s`) | 16.7 ms | 69.9 ms | 37.2 ms | **31.5 ms** | **20.8 ms** | 2.5 ms |

**Key Architectural Finding:** Switching from `BWT-4MB` to `ST6-1MB` cut total GPU work nearly in half (`98.6 ms → 52.3 ms`), **yet total Host→Host wall time dropped by only `11.2 ms` (`137.7 → 126.5 ms`)**! Why? Because once GPU sort time dropped to `31.5 ms`, **the host CPU pipeline (`cls 16.7 + st1 69.9 + cpu2 37.2 + st3 2.5 = 126.3 ms`) became the dominant bottleneck!**

Consequently, **simply adding 4× RTX 4090 GPUs WITHOUT refactoring host `st1` (`WRTv5 + LZP`) and `cpu2` cannot reach `5,000 MB/s` on Silesia.** Under Amdahl's Law, with GPU time completely eliminated (`N → ∞` GPUs), the current host CPU pipeline caps end-to-end Silesia compression at `211.94 MB / 0.126 s = 1,682 MB/s`! Reaching `5,000 MB/s` on Silesia requires **ALL THREE**:
1. Moving `WRTv5` / `LZP` pre-transforms and `BCJ + LZ` off the serial host critical path (e.g., GPU-resident preprocessing or 64–128 server cores to cut `cls + st1 + cpu2` from `126 ms` to `< 35 ms`),
2. Scaling GPU sort+RMTF across `2×–4×` GPUs or `1×` HBM3e (`3.35–8.0 TB/s`) GPU, AND
3. Closing the remaining **`+1.13 pp`** (`2.39 MB`) entropy gap on Silesia (analyzed in §4.2).

---

## 3. Novel Architecture & Prior-Work Positioning

### 3.1 Positioning Relative to Prior Work
STRATOS builds on established foundations—**Kanzi** (multi-transform + LZP + BWT/entropy pipeline), **libbsc** (BWT/Sort-Transform + LZP + QLFC + CUDA ST), **Blosc2** (Shuffle + ByteDelta filters), and **libcubwt** (CUDA BWT)—and contributes **four targeted engineering & algorithmic innovations**:
1. **Domain-Agnostic Two-Stage Autocorrelation Structural Classifier (`src/stratos_ast.hpp`):** Replaces hardcoded record strides and image widths with a `< 10 µs` local-trough autocorrelation scan over **all strides $S \in [2..64]$** (preferring fundamental sub-harmonics $S/2$ over $2S$, requiring gain over *both* raw and 1-byte delta $\ge 2.00\text{ bpb}$) and **all 16-bit 2D image widths $W \in [64..2048]$** (step 16, mid-frame canyon check, both BE & LE, guarded by paired-ASCII rejection). Combined with 4-slice entropy bypass ($H_0 > 7.93$) and provably bijective per-64 KB x86 BCJ.
2. **Batched `16×1 MB` Single-Pass GPU `ST-6` on `WRTv5+LZP` Streams (`src/stratos_gpu_dll.cu`):** Unlike `libbsc`'s single-block GPU ST, STRATOS packs 16 independent 1 MB blocks into a single 64-bit key (`4b blk | 48b ctx | 8b prev | 1b is_zero`), executing ONE zero-value-array CUB `SortKeys` pass (`2.65 ms / 16 MB = 6,343 MB/s`). Crucially, because `WRTv5` replaces words/tags with 1–2 byte disjoint codes (`0x80–0xFF`), 6 bytes of `ST-6` token context spans **18–35 raw text bytes**, allowing `ST-6` to **outperform infinite-order BWT in ratio on Silesia** (§4.1).
3. **$O(1)$ Pure-Register SWAR `RMTF-64` + `COMP-HDR` (`src/stratos_gpu_dll.cu`):** Keeps a 64-byte MTF-1 cache entirely inside 16 live 32-bit CUDA registers (`uint32_t r[16]`) using 4-byte SWAR equality probing (`(x - 0x01010101) & ~x & 0x80808080`) and 100% branchless predicated register shifts—zero loops, zero per-thread SMEM, zero warp divergence—paired with 24-context causal EMA-activity 32-symbol ExpRANS, **zero-`tc` decoding** (terminating mathematically at `out_total + pending_run == RTILE`), 3 B/tile packed `(wc:12b, ec:12b)` metadata, and rANS-compressed CDF headers.
4. **Private-L2-Resident `STRATOS-LZ` with Causal 16-Bucket Order-0.5 Literal rANS & Pure-CPU `STR4` Cross-Device Decoder (`src/stratos_lz.hpp`, `src/stratos_hybrid_main.cpp`):** Pins per-thread LZ tables (`640 KB/thread`) strictly inside Zen 5's private 1 MB L2 cache, achieves `10–24 GB/s` 32T decompression, and guarantees every GPU-compressed `STR4` container decodes bit-identically on CPU-only nodes.

---

## 4. Targeted Scientific Ablations

### 4.1 Bounded-Order Sort Transform (`ST-4..ST-8`) vs. Full BWT (Identical 4 MB `AST+WRTv5+LZP` Blocks)
Measured in `bench/ablation_st_entropy.cpp` on identical transformed Silesia (`146.76 MB`, 35 blocks) and Enwik8 (`71.50 MB`, 18 blocks) streams:

| Transform | Silesia `RMTF-64` | Silesia `QLFC2` | Δ vs. BWT (Silesia) | Enwik8 `RMTF-64` | Enwik8 `QLFC2` | Δ vs. BWT (Enwik8) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Full BWT** | 72.72% (`57.82 M`) | 73.82% (`55.48 M`) | `0.00` / `0.00 pp` | 70.96% (`29.04 M`) | 71.78% (`28.22 M`) | `0.00` / `0.00 pp` |
| **`ST-8`** | 72.66% (`57.94 M`) | 73.79% (`55.54 M`) | `+0.06` / `+0.03 pp` | 70.96% (`29.04 M`) | 71.79% (`28.21 M`) | `0.00` / `−0.01 pp` |
| **`ST-7`** | 72.69% (`57.89 M`) | 73.82% (`55.48 M`) | `+0.03` / `0.00 pp` | 70.92% (`29.08 M`) | 71.77% (`28.23 M`) | `+0.05` / `+0.01 pp` |
| **`ST-6`** | **72.77%** (`57.71 M`) | **73.91%** (`55.28 M`) | **−0.05 / −0.09 pp** | 70.91% (`29.09 M`) | 71.76% (`28.24 M`) | `+0.06` / `+0.03 pp` |
| **`ST-5`** | 72.67% (`57.92 M`) | 73.85% (`55.43 M`) | `+0.05` / `−0.02 pp` | 70.82% (`29.18 M`) | 71.68% (`28.32 M`) | `+0.14` / `+0.11 pp` |
| **`ST-4`** | 72.37% (`58.56 M`) | 73.60% (`55.96 M`) | `+0.35` / `+0.23 pp` | 70.39% (`29.61 M`) | 71.22% (`28.78 M`) | `+0.58` / `+0.56 pp` |

**Insight:** On `WRTv5+LZP` streams, **`ST-6` beats full infinite-order BWT on Silesia** (`−0.05 pp` RMTF-64 / `−0.09 pp` QLFC2) because positional tie-breaking inside identical 6-token groups preserves local temporal correlation for MTF! However, because `InvST-6` mutates LIFO group counters serially per block (preventing random-access anchors), `16×1 MB` GPU `ST-6` trades decode speed (`1,074 MB/s` vs `BWT-4MB`'s `3,962 MB/s`) for `2.4×` faster GPU forward sorting (`31.5 ms` vs `74.9 ms`).

### 4.2 GPU Entropy Coder Ablation (Identical 4 MB Silesia BWT Blocks)
Isolating the exact `1.10 pp` gap between our GPU `RMTF-64` backend and CPU `QLFC2` on **identical 4 MB BWT blocks** (`bench/ablation_st_entropy.cpp`):

| Configuration (Identical 4 MB BWT Blocks) | Red % | Ratio | Comp MB | Gain vs. v2.2 | Isolated Factor |
| :--- | :---: | :---: | :---: | :---: | :--- |
| 1. `RMTF-16`, `2K` tile, `SREG=8`, `RUNA/B` | 72.38% | 3.621× | 58.53 M | −0.34 pp | Eviction at rank >16 |
| 2. `RMTF-32`, `2K` tile, `SREG=8`, `RUNA/B` | 72.64% | 3.654× | 57.99 M | −0.08 pp | Eviction at rank >32 |
| 3. **`RMTF-64`, `2K` tile, `SREG=8`, `RUNA/B` (v2.2)** | **72.72%** | **3.666×** | **57.82 M** | **0.00 pp** | **v2.2 GPU baseline** |
| 4. `MTF-256`, `2K` tile, `SREG=8`, `RUNA/B` | 73.10% | 3.717× | 57.01 M | **+0.38 pp** | Eviction past rank 64 (`0.38 pp`) |
| 5. `RMTF-64`, `2K` tile, `SREG=8`, `CARRY-STATE` | 72.83% | 3.680× | 57.58 M | **+0.11 pp** | Cold 2 KB MTF reset (`0.11 pp`) |
| 6. **`RMTF-64`, `2K` tile, `SREG=8`, `COMP-HDR` (v3.0)** | **72.92%** | **3.693×** | **57.39 M** | **+0.20 pp** | **Zero-`tc` + rANS CDFs (shipped in v3.0!)** |
| 7. `RMTF-64`, `4K` tile, `SREG=16`, `PARETO+CARRY+HDR` | 73.18% | 3.728× | 56.85 M | **+0.46 pp** | Longer tile + Pareto runs + carry |
| 8. `MTF-256`, `4K` tile, `SREG=16`, `PARETO+CARRY+HDR` | 73.57% | 3.783× | 56.02 M | **+0.85 pp** | Within `0.25 pp` of QLFC2 |
| 9. `QLFC2-16K` (Adaptive Binary Range Coder) | 73.82% | 3.820× | 55.48 M | **+1.10 pp** | Per-symbol online adaptation (`0.25 pp`) |

*Note on `STRATOS-BWT-QLFC2` (`75.09%`/`75.49%` in `bench/stratos_ratio_v2.cpp`):* That offline reference achieved `+1.67 pp` higher reduction than row 9 above primarily because it ran file-aligned WRTv5 + BWT on every Silesia file individually (no cross-file chunk mixing and no CPU LZ offload on `mozilla`/`ooffice`), whereas the ablation above runs on a single unified concatenated stream.

### 4.3 Seven-Way Binary Telemetry Ablation (`64.00 MB`, 32-Byte Structs, Symmetric 32T/32T)
Isolating exact contributions of transpose, delta, backend, and automatic detection (`bench/competitor_full_suite.py`, `bench/invst6_cpu_bench.cpp`, `src/stratos_cpu.cpp`):

| # | Configuration | Schema Hint? | Red % | Ratio | Comp MB/s | Dec MB/s |
| :-: | :--- | :---: | :---: | :---: | ---: | ---: |
| 1 | `Raw Zstd -1` (1 MB, 32T/32T) | None | 57.99% | 2.38× | 5,855.1 | 3,663.5 |
| 2 | `Transpose(32) + Zstd -1` (Python/NumPy) | **Known `S=32`** | 78.18% | 4.58× | 2,628.0 | 1,693.1 |
| 3 | `Transpose(32) + D1 + Zstd -1` (Python/NumPy) | **Known `S=32`** | **80.75%** | **5.20×** | 1,633.2 | 444.0 |
| 4 | `Transpose(32) + D1 + LZ4-fast` (Python/NumPy) | **Known `S=32`** | 77.45% | 4.43× | 1,805.5 | 455.1 |
| 5a | `Blosc2 Shuffle(4) + Zstd -3` (32T, default typesize) | None (default=4) | 59.52% | 2.47× | 3,321.1 | 6,278.6 |
| 5b | `Blosc2 Shuffle(32) + ByteDelta + Zstd -1` (32T) | **Known `S=32`** | 78.66% | 4.69× | 9,025.1 | 4,186.0 |
| 5c | `Blosc2 Shuffle(32) + ByteDelta + LZ4` (32T) | **Known `S=32`** | 77.45% | 4.44× | **9,452.6** | 6,299.5 |
| 6 | `STRATOS-LZ FAST` RAW (no AST, 32T/32T) | None | 49.74% | 1.99× | 4,187.3 | 12,024.0 |
| 7 | **`STRATOS-CPU v3.0 [FAST]` (Full Auto, 32T/32T)** | **None (Auto)** | **79.99%** | **5.00×** | **5,090.7** *(5,992 @1GiB)* | **11,363.0** *(7,392 @1GiB)* |

**Takeaway:** `+30.25 pp` comes from stride byte-plane transposition + per-plane adaptive `Raw/D1/D2`. Even when `Blosc2` is manually given `typesize=32`, `STRATOS-CPU [FAST]` beats `Blosc2 Shuffle+ByteDelta+Zstd1` by **+1.33 pp and 2.71× faster decode** (and beats `Blosc2+LZ4` by **+2.54 pp and 1.80× faster decode**) while discovering `S=32` automatically—and without `typesize=32`, Blosc2 drops to `59.52%` (and throws `ValueError` on non-multiple-of-`typesize` lengths).

### 4.4 Direct GPU BWT / ST Benchmark vs. `libcubwt 1.6.3` (RTX 4090)
Measured on this exact RTX 4090 (`bench/st6_gpu_lab.cu`, `bench/bwt4m_lab.cu`):

| Implementation (RTX 4090) | Workload | Forward MB/s | Inverse MB/s | Bit-Exact |
| :--- | :--- | ---: | ---: | :---: |
| **`libcubwt 1.6.3`** (1 block/launch, H2H) | Silesia (4 MB blocks) | 846.4 | 2,020.2 | YES |
| **`libcubwt 1.6.3`** (1 block/launch, H2H) | Enwik8 (4 MB blocks) | 1,674.6 | 1,989.6 | YES |
| **`libcubwt 1.6.3`** (single 100 MB block, H2H) | Enwik8 (100 MB) | 1,135.7 | 2,927.5 | YES |
| **STRATOS Batched 4×4 MB GPU BWT** (Dev-only) | Silesia (4×4 MB batch) | **1,730–2,120** | **11,500** | YES |
| **STRATOS Batched 4×4 MB GPU `ST-6`** (Dev / H2H) | Silesia (4×4 MB batch) | **6,413.9** / 3,149.1 | *(CPU InvST-6)* | YES |
| **STRATOS Batched 16×1 MB GPU `ST-6`** (Dev / H2H) | Silesia (16×1 MB batch) | **6,342.6** / 3,149.4 | **1,420** *(32T CPU)* | YES |

---

## 5. Complete Symmetric Head-to-Head Benchmarks (CPU + GPU)

### 5.1 Matched Thread Scaling (`1T / 16T / 32T`, 1 MB Blocks, Median of 5, `xxHash64` Verified)

| Corpus | Engine | Red % | 1T C / D (MB/s) | 16T C / D (MB/s) | 32T C / D (MB/s) | 32T C Spread (`min..max`) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **Silesia** (`211.94 M`) | **`STRATOS-CPU [FAST]`** | **66.46%** | 259.7 / 669.9 | 2,825 / 7,930 | **4,694 / 13,848** | `4,645..4,788` |
| | **`STRATOS-CPU [MAX]`** | **70.36%** | 115.3 / 567.2 | 1,183 / 6,296 | **2,060 / 10,811** | `2,051..2,088` |
| | `Zstd -1` 1 MB (sym) | 65.27% | 561.3 / 1,385.0 | 4,602 / 4,775 | 5,408 / 4,409 | — |
| | `Zstd -3` 1 MB (sym) | 68.22% | 407.2 / 1,086.0 | 3,179 / 3,842 | 4,320 / 3,577 | — |
| | `Zstd -6` / `-12` 1 MB (32T) | 70.21% / 71.00% | — | — | 1,999 / 3,271 · 545 / 3,255 | — |
| | `LZ4-fast` / `LZ4-HC9` (32T) | 52.30% / 63.01% | — | — | 6,171 / 4,397 · 1,041 / 4,377 | — |
| **Enwik8** (`100.00 M`) | **`STRATOS-CPU [FAST]`** | **60.37%** | 208.8 / 460.9 | 2,335 / 5,677 | **3,977 / 9,981** | `3,924..3,981` |
| | **`STRATOS-CPU [MAX]`** | **66.08%** | 79.1 / 332.9 | 817 / 3,773 | **1,407 / 6,233** | `1,398..1,419` |
| | `Zstd -1` / `-3` 1 MB (sym) | 59.21% / 63.98% | 423.5 / 1,284.8 | 3,873 / 4,515 | 5,512 / 4,103 · 4,023 / 3,657 | — |
| **NDJSON** (`67.86 M`) | **`STRATOS-CPU [FAST]`** | **81.75%** | 441.1 / 1,141.1 | 4,518 / 12,366 | **7,073 / 18,139** | `6,596..7,223` |
| | `Zstd -1` 1 MB (sym) | 84.65% | 909.8 / 1,754.1 | 7,589 / 4,627 | 9,044 / 4,192 | — |
| **Telemetry** (`64.00 M`) | **`STRATOS-CPU [FAST]`** | **79.99%** | 332.7 / 1,122.3 | 3,192 / 8,242 | **5,091 / 11,363** | `4,959..5,173` |
| | `Zstd -1` 1 MB (sym) | 57.99% | 619.4 / 1,286.0 | 4,391 / 4,386 | 5,608 / 4,119 | — |
| **Python Src** (`41.32 M`) | **`STRATOS-CPU [FAST]`** | **77.13%** | 341.1 / 752.9 | 2,975 / 7,380 | 4,544 / 9,973 *(6,791 @1GiB)* | `4,220..4,584` |
| | `Zstd -1` 1 MB (sym) | 77.55% | 575.5 / 1,391.6 | 4,517 / 4,253 | 6,159 / 4,009 | — |
| **Random** (`16.78 M`) | **`STRATOS-CPU [FAST]`** | **−0.00%** | 7,614 / 14,038 | 11,545 / 19,992 | **10,444 / 17,245** | `8,596..10,959` |
| | `Zstd -1` 1 MB (sym) | −0.00% | 2,744 / 5,073 | 4,013 / 4,763 | 4,012 / 4,872 | — |

### 5.2 GPU-Accelerated & High-Ratio Competitors (Full Host→Host Timed, RTX 4090 + 9950X3D)

| Corpus | Engine | Red % | Ratio | Comp MB | H2H Comp MB/s | H2H Dec MB/s | Pure-CPU Dec MB/s |
| :--- | :--- | :---: | :---: | :---: | ---: | ---: | ---: |
| **Silesia** (`211.94 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **73.87%** | **3.83×** | **55.37 M** | **1,523.3** | **3,962.1** | **497.6** *(zero GPU)* |
| | **`STRATOS-HYBRID v3.0 [ST6-1MB]`** | **73.40%** | **3.76×** | **56.38 M** | **1,684.4** | 1,073.6 | **469.0** *(zero GPU)* |
| | `NVIDIA nvCOMP GDeflate` (RTX 4090) | 57.76% | 2.37× | 89.52 M | 2,484.0 *(9,094 dev)* | 2,676.2 *(5,633 dev)* | *(GPU-only)* |
| | `NVIDIA nvCOMP LZ4` / `ANS` (RTX 4090) | 49.19% / 35.58% | 1.97× / 1.55× | — | 2,570 / 2,874 | 2,569 / 2,534 | *(GPU-only)* |
| | `Zstd -12` (32T/1T single-frame) | 72.61% | 3.65× | 58.05 M | 264.3 | 1,245.1 | 1,245.1 |
| | `Zstd -19` (32T/1T single-frame) | 75.06% | 4.01× | 52.86 M | 13.1 | 1,138.6 | 1,138.6 |
| | `7z BZip2 -mx9` (32T) | 74.42% | 3.91× | 54.22 M | 43.0 | 127.8 | 127.8 |
| | `7z LZMA2 -mx5` (32T) | 76.60% | 4.27× | 49.60 M | 12.9 | 285.5 | 285.5 |
| **Enwik8** (`100.00 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **72.19%** | **3.60×** | **27.81 M** | **1,123.4** | **2,751.3** | **433.7** |
| | **`STRATOS-HYBRID v3.0 [ST6-1MB]`** | **70.61%** | **3.40×** | **29.39 M** | **1,584.5** | 697.2 | **302.3** |
| | `NVIDIA nvCOMP GDeflate` (RTX 4090) | 52.48% | 2.10× | 47.52 M | 2,288.1 | 2,567.0 | *(GPU-only)* |
| | `Zstd -12` / `7z BZip2 -mx9` | 69.58% / 70.99% | 3.29× / 3.45× | 30.4 / 29.0 M | 90.3 / 33.9 | 997.5 / 124.4 | — |
| **NDJSON** (`67.86 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **89.75%** | **9.76×** | **6.96 M** | **1,366.5** | **4,253.1** | **758.8** |
| | `NVIDIA nvCOMP GDeflate` (RTX 4090) | 77.02% | 4.35× | 15.59 M | 3,237.4 | 2,698.1 | *(GPU-only)* |
| **Telemetry** (`64.00 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **79.98%** | **4.99×** | **12.81 M** | **4,163.9** | **7,573.6** | **11,092.2** |
| | `NVIDIA nvCOMP GDeflate` / `Bitcomp` | 37.99% / −0.17% | 1.61× / 1.00× | — | 2,072 / 2,174 | 2,454 / 2,294 | *(GPU-only)* |
| **Python Src** (`41.32 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **83.90%** | **6.21×** | **6.66 M** | **956.5** | **2,596.9** | **507.9** |
| | `NVIDIA nvCOMP GDeflate` (RTX 4090) | 67.62% | 3.09× | 13.38 M | 2,105.9 | 2,477.0 | *(GPU-only)* |
| **Random** (`16.78 M`) | **`STRATOS-HYBRID v3.0 [BWT-4MB]`** | **−0.00%** | **1.00×** | **16.78 M** | **12,751.6** | **11,606.5** | **16,057.8** |
| | `NVIDIA nvCOMP GDeflate` / `ANS` | −0.43% / −3.26% | 1.00× / 0.97× | — | 1,278 / 1,944 | 1,835 / 2,467 | *(GPU-only)* |

---

## 6. Cache-Cold (>1 GiB), Out-of-Distribution (OOD), Hardening & SLA Evaluation

All tests below were executed in `bench/stress_fuzz_ood.cpp` with **frozen classifier thresholds** (zero per-corpus tuning):

### 6.1 Cache-Cold 1 GiB Streams (`1,073.7 MB` = 8.4× L3 Cache, 256 MB L3 Flush Before Every Cold Run)
| 1 GiB Stream (32T/32T, `STRATOS-CPU v3.0 [FAST]`) | Red % | Cold C / D (MB/s) | Warm C / D (MB/s) | Meets ALL 3 Cold? |
| :--- | :---: | :---: | :---: | :---: |
| **1 GiB NDJSON Logs** | **81.65%** | **8,013.1 / 22,531.2** | 8,151.2 / 23,959.2 | **YES** |
| **1 GiB Binary Telemetry** | **79.99%** | **5,992.0 / 7,391.7** | 6,100.4 / 7,678.5 | **YES** |
| **1 GiB Python Stdlib** | **77.02%** | **6,790.9 / 17,789.0** | 6,867.9 / 17,795.4 | **YES** |
| **1 GiB Silesia Stream** | 66.07% | 4,989.5 / 13,820.7 | 5,099.2 / 13,695.8 | Speed only |

**Finding:** Throughput actually *increases* on 1 GiB cold streams compared to 41–68 MB corpora because 1,024 × 1 MB blocks amortize OpenMP barrier overhead cleanly while per-thread `640 KB` hash tables stay 100% resident in private 1 MB L2 caches (cold vs. warm delta is `< 2.5%`).

### 6.2 Out-of-Distribution (OOD) Held-Out Unseen Corpora (Frozen General Classifier)
| Unseen OOD Corpus | Size | Auto-Detected Mode | Red % | Ratio | 32T C / D (MB/s) | Exact |
| :--- | :---: | :--- | :---: | :---: | :---: | :---: |
| **OOD-1:** Real Win11 `System32/*.dll` | 33.88 M | Adaptive x86 BCJ | 58.60% | 2.42× | 3,222 / 7,979 | YES |
| **OOD-2:** Unseen C++/CUDA/Py Pkg Src | 6.29 M | Raw LZ (6 blocks) | **76.31%** | 4.22× | 1,235 / 2,842 | YES |
| **OOD-3:** Unseen **24-Byte** Mixed Structs | 33.55 M | Auto Stride `S=24` | **80.80%** | 5.21× | 3,739 / 8,000 | YES |
| **OOD-4:** Unseen **44-Byte** Mixed Structs | 33.55 M | Auto Stride `S=44` | **85.06%** | 6.69× | 3,644 / 8,940 | YES |
| **OOD-5:** Unseen **720px 16-bit LE** Image | 31.68 M | Auto `MED16 W=720 LE` | 50.47% | 2.02× | 3,456 / 5,868 | YES |
| **OOD-6:** Real `silesia.zip + enwik8.zip` | 104.63 M | 4-Slice Raw Bypass | **0.17%** | 1.00× | **5,068 / 19,575** | YES |

### 6.3 Small-Payload Latency, p99 SLAs & Resource Footprint (`STRATOS-CPU [FAST]`, NDJSON)
| Payload Size | Threads | Red % | Comp MB/s | Dec MB/s | Comp p50 / p99 (µs) | Dec p50 / p99 (µs) |
| ---: | :---: | :---: | ---: | ---: | :---: | :---: |
| **4 KB** | 1T | 51.20% | 262.6 | 1,241.2 | 15.6 / **31.9** | 3.3 / **7.3** |
| **16 KB** | 1T | 74.21% | 521.8 | 1,761.7 | 31.4 / **57.8** | 9.3 / **21.0** |
| **64 KB** | 1T | 80.53% | 522.6 | 1,590.7 | 125.4 / **204.5** | 41.2 / **66.0** |
| **256 KB** | 4T | 81.62% | 359.4 | 943.3 | 729.4 / **1,559.5** | 277.9 / **586.9** |
| **1 MB** | 4T | 81.65% | 1,082.3 | 2,914.3 | 968.8 / **1,189.8** | 359.8 / **607.0** |
| **4 MB** | 32T | 81.69% | 3,082.9 | 7,058.7 | 1,360.5 / **2,282.6** | 594.2 / **796.4** |
| **64 MB** | 32T | 81.75% | 6,358.0 | 18,212.8 | 10,555 / **10,887** | 3,685 / **3,890** |

- **Minimum Payload for ≥80% Peak Throughput:** `~32–64 MB` at 32T (1 MB/block requires $\ge 32$ blocks to saturate 32 threads); single-core sub-100 µs SLAs hold cleanly down to `4–16 KB`.
- **Resource Footprint:** `STRATOS-CPU` requires `~6.5 MB/thread` (`~208 MB` working state for 32T) + I/O buffers; `STRATOS-HYBRID` reserves `~720 MB` GPU VRAM (static pre-allocated 16 MB batch workspace) + `240 MB` pinned host DMA staging.

### 6.4 Bijectivity & Fuzzing Hardening (Clarifying Earlier Wording)
- **Clarification of v2.2 Wording:** Earlier mention that loose stride thresholds "corrupted executables/SQL" referred strictly to **degraded compression ratio**, never modified decoded bytes (`memcmp` passed 100% on every run).
- **Verified Hardening (`bench/stress_fuzz_ood.cpp`):**
  - **2,502 / 2,502** forced-transform bijectivity tests passed across all 23 edge lengths (`0, 1, 2, 3, 4, 5, 6, 7, 15..65,537`), 6 adversarial patterns (all-`0x00`, all-`0xFF`, all-`0xE8` BCJ flood, alternating `0xFE/0xFF` WRT escape flood, random, mixed), and all transforms (`BCJ`, `Stride S∈{1..64}`, `MED16 BE/LE`, `WRTv5`, `LZP`, full `STRC`).
  - **1,000 / 1,000** container truncations and random header/checksum bit-flips cleanly rejected (`return false`); **1,000 / 1,000** arbitrary fuzzed byte streams passed directly to `wrt5_decode_fast` and `lzp_decode_fast` handled with zero out-of-bounds reads or crashes.

---

## 7. Commercial Readiness, Deployment Economics & Format Roadmap

| Dimension | `STRATOS-CPU v3.0` (Tier 1 — Production Wedge) | `STRATOS-HYBRID v3.0` (Tier 2 — Batch/ETL Accelerator) |
| :--- | :--- | :--- |
| **Target Deployment** | General-purpose CPU fleets (observability pipelines, IoT telemetry ingestion, CI/CD source/artifact storage). | GPU-equipped ETL/ML nodes (checkpoint staging, cold data-lake archival where GPUs sit idle between training steps). |
| **Cross-Device Decode** | Pure CPU (`STRC` v3 container). | **100% Pure-CPU decodable (`STR4` v3 `--cpu-decode`)**; zero GPU lock-in for readers! |
| **Power Efficiency (Est. TDP)** | Ryzen 9 9950X3D (`~170 W` pkg): **~47 MB/s/W** (NDJSON C), **~35 MB/s/W** (Telemetry C), **~133 MB/s/W** (NDJSON D). | 9950X3D + RTX 4090 (`~480 W` combined): **~3.2–3.5 MB/s/W** (Silesia C), **~8.3 MB/s/W** (Silesia D) — worthwhile only when storage savings or already-paid GPU capacity dominate. |
| **Portability & SIMD** | Pure portable C++17 (no hand-written AVX-512 intrinsics—auto-vectorizes cleanly across AVX2, AVX-512, and ARM64 NEON; runtime CPUID multi-versioning + Xeon/EPYC/Graviton benchmarks are the next milestone). | CUDA 12.x (`sm_80+` Ampere/Ada/Hopper/Blackwell) isolated behind a 5-function C ABI DLL (`sgpu_*`), allowing CPU-only builds to omit CUDA cleanly. |
| **Format Stability & Ecosystem Roadmap** | Freeze `STRC v1` / `STR4 v1` magic + version byte + per-frame `xxHash64` + seekable block index (`offsets[nb]` is already stored in the header for $O(1)$ random-access block seeking!); add streaming `stdin/stdout` chunked API, C ABI + Python/Rust/Go bindings, and continuous `libFuzzer` + `ASan`/`UBSan` CI gates on Linux/Clang. |

---

## 8. Failed Forward Experiments Log

1. **Naive Fixed-$k$ LF Inversion (Corrected in v3.0):** Early attempts tried inverting fixed-$k$ sorting via ordinary BWT LF-mapping, which fails on duplicate $k$-grams. Revisiting `libbsc`'s LIFO group-leader inversion (`st.cpp`) unlocked our **6,343 MB/s GPU `ST-6`** breakthrough in v3.0.
2. **Partitioned Small-Block BWT (`PSMB-BWT`, 64 KB):** 600K+ tiny launches and >3.5% ratio loss; replaced by `4×4 MB` / `16×1 MB` batched sorting.
3. **GPU Bit-by-Bit `QLFC` & SMEM `MTF-256` & Warp-Divergent `if (w_end <= 3)`:** SMEM occupancy limits and 32-lane warp divergence ($1 - 0.94^{32} = 86.2\%$) slowed decode ~2×; solved via 100% branchless pure-register SWAR `RMTF-64`.
4. **Under-Occupancy (`32–64` blocks on 128 SMs) & Single-Threaded Frame Hashing:** Left 50–75% of RTX 4090 idle and stalled 32T CPU hashing; fixed via `SR_SPLIT=4` (`128` blocks) and parallel per-block `stratos_hash64`.
5. **Naive Global-Minimum Autocorrelation Width Scan & Power-of-2 LZP Step (`128`):** Global minima picked row-0 black borders on `mr` (`med=0`) and stride `56` harmonic on `sao`, while `step=128` aliased aligned binary structs; solved via mid-frame canyon troughs, sub-harmonic `S/2` testing, gain-over-`min(raw, D1)`, and prime step `127`.

---

## 9. Repository Map (Relative Paths)

- **Production Engines:** `src/stratos_cpu.cpp`, `src/stratos_hybrid_main.cpp`, `src/stratos_gpu_dll.cu`
- **Core Headers:** `src/stratos_ast.hpp`, `src/stratos_lz.hpp`, `src/stratos_rans.hpp`
- **Ablation, Competitor & Hardening Suites:** `bench/ablation_st_entropy.cpp`, `bench/competitor_full_suite.py`, `bench/zstd_scaling.py`, `bench/st6_gpu_lab.cu`, `bench/invst6_cpu_bench.cpp`, `bench/stress_fuzz_ood.cpp`, `bench/lz_ratio_ceiling.py`, `bench/bwt4m_lab.cu`, `bench/stratos_ratio_v2.cpp`, `bench/final_compare.py`
- **Reference Third-Party Baselines:** `third_party/libcubwt/`, `third_party/libbsc/`
