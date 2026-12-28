# STRATOS v4.5: High-Throughput Lossless Compression — Empirical Investigation, Architecture, and Verified Limits

**Date:** December 27, 2026  
**Authors:** Antigravity Research Engine  
**Revision:** v4.5 (Full response to Round 1–6 adversarial peer reviews by Astra 6.3: race-free atomic work queue + mutex-protected circular ring, CUDA-event GPU stage timers with explicit BWT sync disclosure in code and report, per-repetition combined host interval `host_comb`, non-empty 19.7 KB `ptxas_v4.log`, retired legacy DLL exports, strict non-empty CLI/transform/GPU-batch coverage guards in regression harness, all-10-snapshot verified GPU ST-6 lab, hash64-verified STR4 container vs. checksum-free inner-batch fuzz reporting, exact counting bound & raw bypass overheads, non-overstated ablation & engineering hypothesis, pure-timing `.strq` archives, and restored live `nvidia-smi` power sampler)  
**Hardware Platform:** AMD Ryzen 9 9950X3D (16 Zen 5 cores / 32 threads, 48 KiB L1d/core, 1 MiB private L2/core, 128 MiB asymmetric L3: 96 MiB CCD0 + 32 MiB CCD1, 64 GiB DDR5-6000) + NVIDIA GeForce RTX 4090 (128 SMs, 24 GiB GDDR6X @ 1,008 GB/s nominal, PCIe Gen 4 x16).  
**Toolchains:** MinGW-w64 `g++ 16.2.0` (`-O3 -march=znver5 -fopenmp`; `-O2 -fno-strict-aliasing` for third-party `libbsc` objects), MSVC `cl.exe` (VS 18 Build Tools, `/fsanitize=address` and `/MD /O2` for `libblosc2.lib`), NVIDIA `nvcc 12.8` (`-O3 -arch=sm_89 -std=c++17 --ptxas-options=-v`).  
**Units Convention:** Binary sizes use IEC units (`KiB` = $2^{10}$, `MiB` = $2^{20}$, `GiB` = $2^{30}$); decimal byte totals and throughput use SI units (`MB` = $10^6$ B, `MB/s` = $\text{bytes} / \text{s} / 10^6$, `GB/s` = $10^9$ B/s). All compression reductions are $(1 - \text{comp\_bytes} / \text{orig\_bytes}) \times 100\%$ and ratios are $\text{orig\_bytes} / \text{comp\_bytes}$.

---

## 1. Executive Verdict & Goal Assessment

The research target asks for a lossless compression/decompression algorithm achieving **$\ge 5{,}000\text{ MB/s}$ compress**, **$\ge 5{,}000\text{ MB/s}$ decompress**, and **$\ge 75\%$ size reduction ($\ge 4.0\times$)**.

| Workload Class | Best STRATOS Configuration | Verified Reduction | Verified Compress (Med-5) | Verified Decompress (Med-5) | Meets All 3 Targets? | Honest Competitive Position (Native C++ 32T) |
|---|---|---:|---:|---:|---|---|
| **Untyped Binary Telemetry (64 MB)** | `STRATOS-CPU v4.0 [FAST]` (32T) | **79.99% (5.00x)** | **5,484–5,562 MB/s** | **13,739–13,912 MB/s** | **YES** (auto, 0 schema) | Beats untyped `Zstd -1` by **+22.00 pp** (57.99% @ 9,821 MB/s); beats oracle-schema `Blosc2 Shuf+BDelta+Zstd1` by **+1.33 pp** (78.66%), while native `Blosc2` is **3.4x–5.4x faster** when caller supplies `typesize=32`. |
| **Untyped Binary Telemetry (1 GiB, Cold)** | `STRATOS-CPU v4.0 [FAST]` (32T) | **80.49% (5.12x)** | **6,026 MB/s** (5,955–6,203) | **10,905 MB/s** | **YES** (cold, 0 schema) | `STRATOS-Oracle-Stride32` hits **8,086 MB/s** cold (proving auto-detection costs ~25% compress time for identical 80.49% ratio); native `Blosc2 (ts=32)` hits **25,268 MB/s** at 79.32%. |
| **Structured NDJSON Logs (67.9 MB / 1 GiB Cold)** | `STRATOS-CPU v4.0 [FAST]` (32T) | **81.75% (5.48x)** | **6,913 / 8,564 MB/s** | **18,111 / 23,030 MB/s** | **YES** (not unique) | **Native C `Zstd -1` already beats STRATOS here** (`84.65%` @ **13,924 MB/s** C / **36,554 MB/s** D on 67.9 MB). |
| **Python Source Code (41.3 MB)** | `STRATOS-CPU v4.0 [FAST]` (32T) | **77.13% (4.37x)** | 4,254–4,334 MB/s | 9,433–9,859 MB/s | **NO** (speed < 5,000) | Native C `Zstd -1` (`77.55%` @ 7,770 MB/s) and `Zstd -3` (`79.28%` @ 5,825 MB/s) already meet all 3 targets on this corpus. |
| **Canonical Silesia (211.94 MB)** | `STRATOS-CPU [FAST]` / `HYBRID [ST6-1MB]` / `AST+BWT+QLFC` | **66.13% / 72.98% / 75.68%** | **4,680 / 2,481 / 151 MB/s** | **13,275 / 1,316 / 422 MB/s** | **NO** (Pareto wall) | No tested lossless codec simultaneously reaches $\ge 5{,}000\text{ MB/s}$ and $\ge 75\%$ on canonical Silesia on this single workstation. `STRATOS-HYBRID v4.4 [ST6-1MB]` hits **2,481 MB/s** (+47.4% over published v3.0's 1,684 MB/s) at 72.98%; end-to-end timed `.strq` archives (`AST + ST6/BWT + Real QLFC-Adaptive`) cross 75% (**75.61% / 75.68%**, 100% auto, saved to disk & decoded from scratch). |
| **Enwik8 (100.00 MB)** | `STRATOS-HYBRID [ST6-1MB]` / `[BWT-4MB]` / `AST+BWT+QLFC` | **70.60% / 72.18% / 75.24%** | **1,875 / 1,317 / 108 MB/s** | **892 / 3,022 / 293 MB/s** | **NO** (Pareto wall) | End-to-end timed `.strq` archives (`AST + ST6/BWT + Real QLFC-Adaptive`) cross 75% (**75.20% / 75.24%**, 100% auto, saved to disk & decoded from scratch). |
| **Adversarial Random (16.78 MB)** | `STRATOS-CPU [FAST]` / `HYBRID` | **-0.00% (1.00x)** | **11,387–15,861 MB/s** | **12,008–17,974 MB/s** | **No universal guarantee** | No lossless compressor can guarantee $\ge 75\%$ reduction across all $N$-bit inputs (at most $(2^{\lfloor N/4 \rfloor + 1} - 1)/2^N$ of $N$-bit inputs can compress by $\ge 75\%$). STRATOS detects $H_0 > 7.93$ bpb and bypasses cleanly with `32 + 5*nb` B overhead in `STRC` (**112 B** on 16 MiB) and `48 + 10*nc` B in raw `STR4` (**208 B** on 16 MiB). |

### What Changed Across STRATOS v4.0–v4.5 (Summary of Round 1–6 Peer-Review Audits)
1. **Fixed Valid-Input Losslessness Bug (BLOCKER 1):** Replaced NUL-terminated dictionary serialization in `src/stratos_ast.hpp` (`wrt5_encode_fast`, `WRT5Dict::build`, `wrt5_decode_fast`) with binary-safe 1-byte length-prefixed entries (`[len:1B][word_bytes:len B]`). Added permanent regression coverage (`bench/asan_regression_fuzz.cpp` and `bench/stratos_hybrid.exe --test-file`) verifying Astra 6.3's embedded-NUL `<...>` tag reproducer across all 6 configurations (CPU MAX, Shared WRTv5, Hybrid BWT-4MB GPU+CPU, Hybrid ST6-1MB GPU+CPU with an actual 4 MiB GPU batch).
2. **Unified, Versioned, Bounded Production Decoders + Symmetric 8 GiB Contract + Retired Legacy DLL Exports + Hardened Harness (BLOCKER 2 + Round 2–6 Audits):** Consolidated production `STRC` v1 (32B header with explicit `version=1`) and `STR4` v1 (48B header with explicit `version=1`) codecs into `src/stratos_codec.hpp`, enforced an identical **8 GiB (`STRC_MAX_OUT_BYTES`) & block/chunk/batch count contract** across BOTH encoders (`stratos_cpu_compress`, `stratos_hybrid_compress`) and ALL decoders, retired obsolete length-unaware `sgpu_decompress_batch` / `sgpu_compress_batch` exports from `bench/stratos_gpu.dll` (`dumpbin /exports` verified), and hardened `bench/asan_regression_fuzz.cpp` so missing or empty (`""`) CLI path values (`exit 18`), missing files (`exit 15`), transform-mode mismatches (`exit 19`), zero-GPU-batch fixtures (`exit 20`), and `--gpu` runs executing zero GPU checks (`exit 21`) all exit non-zero—including empty paths passed alone or alongside a valid fixture. Under MSVC `/fsanitize=address` and NVIDIA `compute-sanitizer --tool memcheck`: **3,571 `STRC` full-container checks** (3,542 rejected, 29 verified bit-exact, **0 corrupted accepts**), **800 `STR4` full-container checks** (798 rejected, 2 verified bit-exact, **0 corrupted accepts**), and **604 `STR4` checksum-free inner-batch CPU+GPU safety checks** (`gpu_batch_checks=304`, 496 rejected, 108 safely decoded without outer checksum, **0 ASan errors, 0 CUDA memcheck errors**).
3. **100% Real Serialized & End-to-End Decoded Ablations + Disk-Saved `.strq` Archives (BLOCKER 3):** Replaced all v3.0 histogram/log-probability estimates and filename-routed offline scripts with `bench/ablation_exact_bitstream.cpp` and `bench/strq_full_archive_verify.cpp`. Every ST-k order (`ST-4..ST-8`, `ST-6 1MiB`, `Full BWT`) and every entropy backend is serialized to real bytes and verified `memcmp == 0` on 100% of blocks; furthermore, complete contiguous `.strq` archives (`silesia.bwt.strq` = **51,536,782 B / 75.68%**, `silesia.st6.strq` = **51,689,756 B / 75.61%**, `enwik8.bwt.strq` = **24,755,119 B / 75.24%**, `enwik8.st6.strq` = **24,804,659 B / 75.20%**) are written to disk and decoded from scratch back to the original 211.94 MB / 100.00 MB files (`memcmp == 0`).
4. **Race-Free Persistent Atomic Work Queue + Mutex-Protected Circular 4x16 MiB Pinned Staging Ring + CUDA-Event Stage Timers (Astra Experiment #1 + Round 2/4/5 Fixes):** Replaced v3.0's synchronous 24-chunk wave barrier and flat 240 MiB staging copy in `src/stratos_hybrid_main.cpp` with dynamic atomic work distribution (`next_gpu`, `next_cpu`) over 1 MiB text chunks, strictly mutex-synchronized contiguous staging (`staging_finished` exclusively under `stage_mtx`, `prod_done` exclusively under `q_mtx`), bounded 4x16 MiB circular pinned ring staging (verified bit-exact on 1.06 GB `silesia_1gib_replay.bin` across 35 ST-6 batches and 1.08 GB `ndjson_1gib.jsonl` across 36 BWT batches), per-repetition combined host interval tracking (`host_comb`), and CUDA-event GPU stage timers (`ev_sort_s..e`, `ev_rans_s..e`) in `src/stratos_gpu_dll.cu`. On canonical Silesia, `STRATOS-HYBRID v4.4 [ST6-1MB]` reaches **`2,481.4 MB/s`** (`85.4 ms`, **+47.4% / 1.47x** over published v3.0's `1,684 MB/s`, `-32.5%` wall time) with a per-repetition median combined host interval `host_comb = 81.8 ms`.
5. **Unified Native C++ Symmetric Baselines + Native C-Blosc2 + All-10-Snapshot Verified GPU ST-6 Lab (MAJOR 4 + Round 4 Fixes):** Eliminated all Python wrapper distortion. Every CPU contender (`STRATOS`, `STRATOS-Oracle-Stride32`, `LZ4`, `LZ4-HC9`, `Zstd -1/-3/-6/-12`, `libbsc BWT/ST-6`, and native MSVC-linked `libblosc2 3.10.1`) ran 5 verified repetitions with identical framing and contiguous assembly, retaining raw JSON (`bench/logs_v4/*.json`). Rebuilt `bench/st6_gpu_lab.cu` to retain and independently invert-verify all 5 H2H and all 5 Device-Only snapshots (10 full snapshots per configuration) outside timing; matched H2H ST-6 (pinned host buffers) vs `libcubwt` (pageable `std::vector` buffers) is **3.77x** on Silesia (`3,091.9` vs `820.2 MB/s`) and **1.83x** on Enwik8 (`3,084.8` vs `1,682.0 MB/s`). Withdrew v3.0's invalid 2.71x Blosc2 decode claim and invalid 7.5x GPU ST-6 claim.
6. **Clean Corpora, Standalone CPU-Only STR4 Reader, Compiler `ptxas` Report, Reproducible Live GPU Power, and 200-Rep Latency (MAJORs 5–7 & MINOR 8):** Rebuilt OOD-2 with **0.0000% overlap** (230 C/C++/CUDA files, 0/4,121 4 KiB chunk matches vs `real_source_code.bin`), fixed OOD-4 44B-struct BCJ misclassifications (`12/32` $\to$ **`0/32`**, lifting reduction `84.61%` $\to$ **`90.61%`**), generated truly valid independent 1 GiB streams (zero tiling, `json.loads` verified), built a standalone zero-CUDA `stratos_str4_cpu_decode.exe` (DLL imports verified via `objdump -p`), collected `nvcc --ptxas-options=-v` register/spill logs, restored the reproducible `nvidia-smi` live board power sampler into `bench/power_and_nvcomp_v4.py` (documenting its actual `~95 ms/sample` effective cadence), and ran 200-rep empirical latency across `4 KiB..61 MiB` (including `16 MiB` and `32 MiB`).

---

## 2. Corpus Integrity, SHA-256 Manifest & Per-Block Routing

All corpora are stored persistently on disk with verified byte sizes and SHA-256 prefixes:

| Corpus | File Path | Size (Bytes) | SHA-256 (16 hex) | Provenance & Structure |
|---|---|---:|---|---|
| **Silesia** | `corpora/silesia.bin` | 211,938,580 | `8df8cf2a9456a376` | Concatenation of all 12 standard Silesia files |
| **Enwik8** | `corpora/enwik8/enwik8` | 100,000,000 | `2b49720ec4d78c3c` | Standard Hutter Prize 100 MB English Wikipedia XML |
| **Source Code** | `corpora/realworld/real_source_code.bin` | 41,324,498 | `2c6bfd0138709a22` | Python 3.14 `Lib` source tree |
| **NDJSON Logs** | `corpora/realworld/ndjson_logs.jsonl` | 67,862,128 | `c1a87d118a915baf` | 220,000 structured observability JSON lines |
| **Telemetry (64 MB)** | `corpora/realworld/binary_telemetry.bin` | 64,000,000 | `0e06c72b5d06ffd7` | 2,000,000 32B `<QifffII` records: `uint64 ts_ns, int32 sensor_id, float32 temp, float32 pressure, float32 voltage, uint32 status, uint32 flags` |
| **Random Control** | `corpora/realworld/random_incompressible.bin` | 16,777,216 | `034ca9ef3feb354d` | 16 MiB OS CSPRNG bytes |
| **1 GiB Telemetry** | `corpora/large_1gib/telemetry_1gib.bin` | 1,073,741,824 | `5bda164bc91950a7` | **Independent** 33,554,432 continuous 32B `<QifffII` records (fresh RNG seed, zero tiling) |
| **1 GiB NDJSON** | `corpora/large_1gib/ndjson_1gib.jsonl` | 1,079,719,933 | `b39c0c457ac6812c` | **Independent** 3,500,000 unique JSON lines (fresh RNG, zero tiling; 999/999 sampled lines pass `json.loads`) |
| **1 GiB Silesia Replay** | `corpora/large_1gib/silesia_1gib_replay.bin` | 1,059,692,900 | `1adc216c420243c6` | **Explicitly labeled 5x sequential replay** of canonical Silesia to exceed 128 MiB L3 cache |
| **OOD-1 (DLLs)** | `corpora/ood/ood1_windows_dlls.bin` | 34,486,920 | `e29188fd0ef1d039` | Unseen Windows 11 `System32` x86-64 `.dll` binaries |
| **OOD-2 (Clean Source)** | `corpora/ood/ood2_unseen_source.bin` | 16,880,050 | `523bbf7b864e2e3d` | **230 C/C++/CUDA files** (`zstd`, `libbsc`, `lz4`, CUDA 12.8 headers); **0 / 4,121 (0.0000%) 4 KiB chunk overlap** vs `real_source_code.bin` |
| **OOD-3 (24B Structs)** | `corpora/ood/ood3_struct24.bin` | 33,554,424 | `504a20cbbdb1d2a4` | Unseen 24B `<QfffI` binary records |
| **OOD-4 (44B Structs)** | `corpora/ood/ood4_struct44.bin` | 33,554,400 | `21be6efca143761a` | Unseen 44B `<QddIiiQ` binary records (regression case for v3.0 BCJ false positives) |
| **OOD-5 (720px Image)** | `corpora/ood/ood5_image_w720.bin` | 31,680,000 | `96e2c6e0a667cbce` | Unseen 720px-wide 16-bit LE 2D scientific image |
| **OOD-6 (ZIPs)** | `corpora/ood/ood6_zip_archives.bin` | 104,628,219 | `991e64308d848c44` | Pre-compressed `silesia.zip` + `enwik8.zip` |

### Classifier Priority Fix & Complete Per-Block Routing Counts
In v3.0, `detect_x86_bcj` ran before `detect_best_stride_fast`, causing 12 of 32 blocks in OOD-4 (44B structs) to misroute to BCJ because incidental byte patterns exceeded the 110-hit `0xE8/0xE9` threshold. In v4.0 (`src/stratos_codec.hpp` and `src/stratos_hybrid_main.cpp`), strong autocorrelation stride detection (`best_s >= 4 && stride_gain >= 2.00` bpb, scanning all strides $S \in [2..64]$ via local autocorrelation troughs + sub-harmonics $S/2$ + $\{2,4,8,16\}$) runs **before** x86 BCJ.

Exact per-1-MiB-block routing counts across all workloads (`bench/logs_v4/01_cpu.txt`, `02_hybrid_st6.txt`, `09_cold_ood_latency.txt`):
- **`silesia.bin` (203 blocks):** CPU FAST = `LZ:154, BCJ:28, STRD:20 (S2=8, S8=1, S16=2, S28=6, S32=1, S48=1, S64=1), MED16:1`; CPU MAX = `LZ:84, BCJ:28, STRD:20, MED16:1, WRT5:70`; Hybrid = `BCJ:28, CPU_STRD:6, CPU_SM:1, GPU_STRD:6, GPU_MED:1, GPU_TXT:84, GPU_BIN:77`.
- **`enwik8` (96 blocks):** CPU FAST = `LZ:96`; CPU MAX = `WRT5:96`; Hybrid = `GPU_TXT:96`.
- **`real_source_code.bin` (40 blocks):** CPU FAST = `LZ:40`; CPU MAX = `WRT5:40`; Hybrid = `GPU_TXT:40`.
- **`ndjson_logs.jsonl` (65 blocks):** CPU FAST = `LZ:65`; CPU MAX = `WRT5:65`; Hybrid = `GPU_TXT:65`.
- **`binary_telemetry.bin` (62 blocks):** CPU FAST/MAX = `STRD:62 (S32=62)`; Hybrid = `CPU_STRD:61, CPU_SM:1` (`gpu_in = 0.0%`).
- **`random_incompressible.bin` (16 blocks):** CPU FAST/MAX & Hybrid = `RAW:16`.
- **OOD-1..6 (CPU FAST):** OOD-1 = `BCJ:31, LZ:1, STRD:1(S8=1)`; OOD-2 = `LZ:17`; OOD-3 = `STRD:32(S24=32)`; **OOD-4 = `STRD:32(S44=32), BCJ:0`** (0% misclassification, reduction rose `84.61%` $\to$ **`90.61%`**); OOD-5 = `MED16:31`; OOD-6 = `RAW:61, LZ:39`.
- **1 GiB Streams (CPU FAST):** `telemetry_1gib` = `STRD:1024(S32=1024)`; `ndjson_1gib` = `LZ:1030`; `silesia_1gib_replay` = `RAW:2, LZ:734, BCJ:152, STRD:93, MED16:30`.

---

## 3. Architecture & Production Hardening (`STRC` v1 and `STR4` v1)

### 3.1 Binary-Safe `WRTv5` & Versioned Containers
- **Embedded-NUL Fix (`src/stratos_ast.hpp`):** Both `wrt5_encode_fast` and `WRT5Dict::build` emit 1-byte length-prefixed vocabulary entries (`[len:1B][word_bytes:len B]`). `wrt5_decode_fast` parses length prefixes with strict bounds checks (`l > 0`, `p + l <= dict_len`, `p == dict_len`, `out_p + l <= orig_len`, `out_p == orig_len`), handling arbitrary binary `<...>` tags containing `0x00` bytes losslessly.
- **Explicit Format Versioning & Framing (`src/stratos_codec.hpp`):**
  - **`STRC` v1 (CPU container):** Fixed 32-byte header (`magic="STRC"`, `version=1`, `flags` [bit0=`fast`], `reserved=0`, `orig_size:u64`, `blk_sz:u32`, `nb:u32`, `hash64:u64`) followed by `blk_sizes[nb]:u32` and concatenated block payloads. **Note:** `STRC` v1 stores block sizes rather than a serialized seek offset table; decoders reconstruct block byte offsets via an $O(\text{nb})$ linear prefix scan at frame open.
  - **`STR4` v1 (Hybrid GPU/CPU container):** Fixed 48-byte header (`magic="STR4"`, `version=1`, `sort_mode` [`0`=BWT-4MiB, `1`=ST6-1MiB], `reserved=0`, `orig_size:u64`, `nc:u32`, `gpu_stream_len:u64`, `num_batches:u32`, `ntail_sub:u32`, `ndicts:u32`, `hash64:u64`), followed by rANS-compressed shared dictionaries, chunk descriptors, GPU batch payloads, and tail sub-blocks.
  - **Integrity Checksum (`stratos_hash64`):** Custom 4-stripe seeded 64-bit hash (inspired by xxHash64's multiply-rotate structure, not wire-compatible with canonical `XXH64`), XOR-reduced across per-block seeds (`0x9E3779B185EBCA87 ^ block_idx`) in parallel during encode and decode.

### 3.2 Production Decoder Bounds, Retired Legacy Exports & Sanitizer Verification
All production decoders (`stratos_cpu_decompress`, `decompress_block_cpu_safe`, `rans4_decode_safe`, `lz_decompress_turbo_safe`, `lz_decompress_maxplus_safe`, `cpu_decode_str4_batch_safe`, `stratos_str4_decompress_cpu_only`, and GPU `sgpu_decompress_batch_ex`) validate explicit `in_len` and `out_cap` contracts, version bytes, exact container end consumption (`cur == in_len`), non-zero CDF frequencies summing to 4096, valid anchors (`< 4 MiB` or `< 1 MiB`), exact tile word/extra-bit sums, and bounded bit/word reads on every iteration. Legacy length-unaware exports (`sgpu_decompress_batch`, `sgpu_compress_batch`) were retired from `src/stratos_gpu_dll.cu`; `dumpbin /exports bench/stratos_gpu.dll` confirms only `sgpu_create`, `sgpu_mem_stats`, `sgpu_pinned_buf`, `sgpu_compress_batch_ex`, `sgpu_decompress_batch_ex`, and `sgpu_sync_copy` remain exported (plus `NvOptimusEnablementCuda`).

Permanent regression and fuzzing verification (`bench/asan_regression_fuzz.cpp` compiled under **MSVC `/O1 /Zi /fsanitize=address`** and **GCC `-O3 -march=znver5`**, plus **NVIDIA `compute-sanitizer --tool memcheck`**; strictly rejects missing or empty `""` option values [`exit 18`], missing files [`exit 15`], sort-mode mismatches [`exit 19`], zero-GPU-batch fixtures [`exit 20`], and `--gpu` invocations with zero GPU batch checks [`exit 21`]; logs in `bench/logs_v4/06_embedded_nul_hybrid.txt`, `06b_hybrid_1gib_ring_test.txt`, `07_asan_and_gpu_memcheck.txt`):

| Test Suite | Target Implementation | Cases / Mutations | Result |
|---|---|---:|---|
| Embedded-NUL `<...>` tag (`180,224 B`, `WRT5` active) | Production `STRATOS-CPU MAX` (`STRC` v1) & Shared `WRT5Dict` | Printable + Embedded-NUL | **PASS** (MSVC ASan + GCC) |
| Embedded-NUL `<...>` tag (`28,325,000 B`, `gpu_in=24.5%`, **`gpu_batches=1`**) | Production `STRATOS-HYBRID` `BWT-4MB` & `ST6-1MB` (GPU + Pure-CPU decode) | 4/4 (Printable + Embedded-NUL) | **PASS** (all 4 exact) |
| **1 GiB+ Circular Ring Capacity Tests** (`silesia_1gib_replay` 35 ST6 batches; `ndjson_1gib` 36 BWT batches) | Production `STRATOS-HYBRID` `ST6-1MB` & `BWT-4MB` (GPU + Pure-CPU decode) | 1.06 GB $\to$ 286.7 MB; 1.08 GB $\to$ 104.7 MB | **PASS** (0 overflow, both paths exact) |
| OOD-4 44-byte struct routing & round-trip (`33.55 MB`) | Production `STRATOS-CPU FAST` | 32 blocks (`STRD:32 S44`, `BCJ:0`) | **PASS** (MSVC ASan + GCC) |
| Edge sizes (`0 B .. 65,537 B`) & `8 GiB + 1` symmetry contract | Production `STRC` v1 & `STR4` v1 encoders + decoders | 34 edge round-trips + `>8 GiB` rejections | **PASS** (MSVC ASan + GCC + Hybrid CLI) |
| Full-container `STRC` v1 fuzzing (hash64-protected; **all 6 transforms `tf={0..5}` asserted active**) | Production `stratos_cpu_decompress` | 3,571 mutations (3,542 rejected, 29 verified bit-exact unchanged) | **PASS — 0 crashes, 0 ASan errors, 0 corrupted accepts** |
| Full-container `STR4` v1 fuzzing (hash64-protected, `BWT` + `ST6` + synthetic headers) | Production `stratos_str4_decompress_cpu_only` | 800 mutations (798 rejected, 2 verified bit-exact unchanged against ground truth) | **PASS — 0 crashes, 0 ASan errors, 0 corrupted accepts** |
| Inner-batch `STR4` memory-safety fuzzing (checksum-free raw batch layer; incl. exact-offset `17` `seeds` & `17 + batch_nb*256` `rtop32` duplicate regressions) | Production `cpu_decode_str4_batch_safe` & GPU `sgpu_decompress_batch_ex` | 604 checks (`gpu_batch_checks=304`; 496 rejected, 108 safely decoded without outer checksum) | **PASS — 0 ASan errors; `compute-sanitizer`: 0 errors** |

*Scope qualification:* Full-container integrity (`0 corrupted accepts`) is enforced by the outer `stratos_hash64` checksum on `STRC` v1 and `STR4` v1 frames; the raw inner batch decoder intentionally carries no per-batch checksum and is fuzzed for memory safety (0 ASan errors, 0 CUDA memcheck errors). These tests do not constitute formal verification, thread-sanitizer race certification, or continuous OSS-Fuzz certification.

### 3.3 Atomic Work-Distribution Queue & Mutex-Protected Circular Staging Ring (Astra Experiment #1)
In v3.0, host preprocessing processed GPU chunks in synchronous waves of 24 (`#pragma omp parallel for`) into a flat 240 MiB pinned buffer, leaving at least 6 of 30 host threads idle per wave, deferring CPU-routed chunks (`BCJ`, `CPU_STRD`) until after all GPU waves finished, and overflowing the 240 MiB pinned buffer if a single frame's GPU stream exceeded 240 MiB.

In v4.4 (`src/stratos_hybrid_main.cpp`), host preprocessing uses **atomic work distribution (`next_gpu`, `next_cpu`)** paired with **mutex-protected contiguous staging (`stage_mtx`)** into a **bounded 4-slot x 16 MiB circular pinned ring** (plus dynamic bounce-buffered GPU decode when `gs64 > pinned_cap`):
1. Text spans share 8 MiB WRTv5 dictionaries as before, but are split into **1 MiB work units** (2x finer load balancing).
2. A single `#pragma omp parallel num_threads(30)` region pulls GPU-routed chunks dynamically via `next_gpu.fetch_add(1)`.
3. Upon completing a chunk, each worker marks `gpu_ready[wi]` (`memory_order_release`) and calls `drain_frontier(false, l_cp)` (`stage_mtx.try_lock()`) to advance the contiguous staging frontier into the active 16 MiB ring slot, dispatching each full 16 MiB batch asynchronously to `gpu_thread` via `job_q` (under `q_mtx`) + `q_cv.notify_one()` and advancing modulo 4 (waiting on `ring_cv` only if all 4 slots = 64 MiB are in flight on the GPU). Synchronization invariants are strictly separated: `staging_finished` is accessed exclusively under `stage_mtx`, and `prod_done` is accessed exclusively under `q_mtx`.
4. The instant `next_gpu` drains, threads immediately fall through—with **zero barrier**—to pull CPU-routed chunks (`next_cpu.fetch_add(1)`) concurrently with the remaining GPU chunks and active GPU batches, calling `drain_frontier(false, l_cp)` after each CPU chunk.

**Verified Impact on Canonical Silesia (211.94 MB, 5-Run Medians, Every-Run Verified, CUDA-Event Stage Timers):**
- **`STRATOS-HYBRID v4.4 [ST6-1MB]`:** End-to-end compression jumped from published v3.0's `1,684 MB/s` (`126.5 ms`) to **`2,481.4 MB/s` (`85.4 ms`) — a +47.4% (1.47x) speedup (-32.5% wall time)** at **72.98% (3.70x)**. Per-repetition median combined host interval is **`host_comb = 81.8 ms`** (`cls=16.7, dict=2.6, pq_wall=59.8, st3=2.5 ms`), median tail wait after host staging completes is **`gpu_wait = 7.3 ms`**, and the separate CUDA-event GPU compute stage medians are **`sort = 19.5 ms`** and **`rans = 17.0 ms`** (sum of separate stage medians = `36.5 ms`, with zero intervening D2H copies or host syncs).
- **`STRATOS-HYBRID v4.4 [BWT-4MB]`:** Reaches **`1,629.6 MB/s`** (`130.1 ms`, `host_comb = 92.2 ms`, `gpu_wait = 37.8 ms`) with **`4,027.8 MB/s` GPU decode** and **73.47% (3.77x)** reduction. Its CUDA-event elapsed sort stage (`sort=66.2 ms`) includes the per-iteration 4-byte active-count D2H copies, `cudaStreamSynchronize` barriers, and host loop control inside the prefix-doubling loop (`rans=16.0 ms` is pure device compute).

---

## 4. Real Serialized, 100% Bit-Exact Decoded Ablations (Eliminating All v3.0 Estimates)

All results below were produced by `bench/ablation_exact_bitstream.cpp` (`bench/logs_v4/10_ablation_exact.txt`) using **100% automatic content-only STRATOS AST** (zero filename routing, real `rans4_encode` dictionary sizes counted, zero assumed compression multipliers). Every transform and every entropy codec serialized actual byte vectors and passed full round-trip decoding (`memcmp == 0`) on **100% of all 4 MiB blocks** (28 blocks / 117.60 MB AST stream on Silesia; 17 blocks / 73.14 MB AST stream on Enwik8).

### 4.1 Experiment A: Exact Serialized ST-$k$ Order Sweep ($k = 4..8$ vs Full BWT)

| Block Sort Transform | Silesia: `RMTF-64+COMP-HDR` (Blk / Full Red%) | Silesia: `Real QLFC-Adapt` (Blk / Full Red%) | Enwik8: `RMTF-64+COMP-HDR` (Blk / Full Red%) | Enwik8: `Real QLFC-Adapt` (Blk / Full Red%) | 100% Verified |
|---|---:|---:|---:|---:|---|
| **ST-4 (4 MiB)** | 44.10 MB (62.45% / 72.99%) | 39.13 MB (66.68% / **75.33%**) | 27.54 MB (61.37% / 71.57%) | 24.45 MB (65.71% / 74.66%) | **YES** |
| **ST-5 (4 MiB)** | 43.48 MB (62.98% / 73.28%) | 38.67 MB (67.07% / **75.55%**) | 27.06 MB (62.05% / 72.05%) | 24.00 MB (66.35% / **75.11%**) | **YES** |
| **ST-6 (4 MiB)** | 43.25 MB (63.17% / 73.38%) | **38.54 MB (67.19% / 75.61%)** | 26.94 MB (62.21% / 72.17%) | **23.92 MB (66.46% / 75.19%)** | **YES** |
| **ST-7 (4 MiB)** | 43.22 MB (63.20% / 73.40%) | 38.58 MB (67.15% / 75.59%) | 26.92 MB (62.25% / 72.19%) | 23.90 MB (66.48% / 75.21%) | **YES** |
| **ST-8 (4 MiB)** | 43.19 MB (63.22% / 73.41%) | 38.57 MB (67.16% / 75.59%) | 26.86 MB (62.33% / 72.25%) | 23.88 MB (66.51% / 75.23%) | **YES** |
| **ST-6 (1 MiB)** | 44.11 MB (62.44% / 72.98%) | 39.37 MB (66.48% / **75.22%**) | 28.52 MB (60.01% / 70.60%) | 25.48 MB (64.27% / 73.63%) | **YES** |
| **Full BWT (4 MiB, 6,144B GPU anchors)** | 43.08 MB (63.32% / 73.47%) | 38.55 MB (67.17% / **75.60%**) | 26.94 MB (62.22% / 72.17%) | 23.97 MB (66.38% / **75.14%**) | **YES** |
| **Full BWT (4 MiB, 4B index matched)** | **42.91 MB (63.47% / 73.55%)** | **38.38 MB (67.32% / 75.68%)** | **26.84 MB (62.36% / 72.27%)** | **23.87 MB (66.53% / 75.24%)** | **YES** |

*Matched-Index Accounting (Round 3 Audit Fix):* In `bench/ablation_exact_bitstream.cpp` (`bench/logs_v4/10_ablation_exact.txt`), the `Full BWT` row charged `2,048 x 3 B = 6,144 B/block` of GPU InvBWT anchor metadata (`172,032 B` across 28 Silesia blocks; `104,448 B` across 17 Enwik8 blocks), whereas every `ST-k (4 MiB)` row charged `4 B/block` (`112 B` Silesia; `68 B` Enwik8) and `ST-6 (1 MiB)` charged `16 B/4 MiB` (`448 B` Silesia; `272 B` Enwik8). That `171,920 B` (`0.08 pp`, Silesia) / `104,380 B` (`0.10 pp`, Enwik8) index-size asymmetry falsely made `ST-6 (4 MiB) + QLFC-Adapt` appear smaller than `Full BWT + QLFC-Adapt` in v4.0/v4.1. Subtracting the `6,140 B/block` GPU anchor delta (and confirmed independently by Table 4.3's disk-saved `.strq` archives) yields the **matched `4 B/block` index** row above.

**Verified Takeaways (At Matched `4 B/block` Primary Index):**
1. **Full BWT beats bounded-order ST-6 across every tested codec and corpus, while ST-6 (4 MiB) stays within 0.05–0.17 pp:** We retract v4.0/v4.1's confounded claim that ST-6 tied or beat Full BWT. At matched `4 B/block` indices, Full BWT beats `ST-6 (4 MiB)` by **`0.07 pp` (`153.0 KB`: `75.68%` vs `75.61%`)** under `QLFC-Adapt` and **`0.17 pp` (`~345 KB`: `73.55%` vs `73.38%`)** under `RMTF-64+CHDR` on Silesia, and by **`0.05 pp` (`49.5 KB`: `75.24%` vs `75.20%`)** under `QLFC-Adapt` and **`0.10 pp` (`~104 KB`: `72.27%` vs `72.17%`)** under `RMTF-64+CHDR` on Enwik8. Even so, `ST-6 (4 MiB)` recovers >99.7% of Full BWT's compression reduction without full suffix sorting, and `ST-6 (1 MiB)` trades an additional `~0.4–1.6 pp` for fast single-pass GPU batching.
2. **Real, 100% auto-classified archives cross 75% on both Silesia and Enwik8:** Without any filename hints or estimated dictionaries, `STRATOS-AST + Full BWT (4 MiB) + Real QLFC-Adaptive` achieves **75.68%** on canonical Silesia and **75.24%** on Enwik8 (`ST-6 4 MiB`: **75.61%** and **75.20%**; even `ST-6 1 MiB` hits **75.22%** on Silesia)—proving the `75%` reduction barrier is governed primarily by the entropy backend rather than the AST front-end or ST-6 transform.

### 4.2 Experiment B: Exact Serialized Entropy Backend Ablation (Identical Full BWT-4MiB Blocks)

| Real Serialized Entropy Backend | Index Metadata | Silesia BWT Blks | Silesia Full Red% (Component Total B) | Enwik8 BWT Blks | Enwik8 Full Red% (Component Total B) | Verified |
|---|---|---:|---:|---:|---:|---|
| 1. `RMTF-16 + ExpRANS (Raw Header)` | 6,144 B/blk GPU anchors | 43.861 MB | 73.10% (57,014,907 B) | 27.585 MB | 71.53% (28,473,941 B) | **YES** |
| 2. `RMTF-32 + ExpRANS (Raw Header)` | 6,144 B/blk GPU anchors | 43.458 MB | 73.29% (56,612,036 B) | 27.236 MB | 71.87% (28,125,107 B) | **YES** |
| 3. `RMTF-64 + ExpRANS (Raw Header)` | 6,144 B/blk GPU anchors | 43.318 MB | 73.35% (56,471,642 B) | 27.082 MB | 72.03% (27,971,475 B) | **YES** |
| 4. `RMTF-64 + ExpRANS + Real COMP-HDR` | 6,144 B/blk GPU anchors | 43.077 MB | 73.47% (56,231,103 B) | 26.941 MB | 72.17% (27,830,123 B) | **YES** |
| 5. `MTF-256 + ExpRANS (32-sym) + COMP-HDR` | 6,144 B/blk GPU anchors | 42.439 MB | 73.77% (55,592,892 B) | 26.766 MB | 72.34% (27,655,533 B) | **YES** |
| 6. `MTF-256 + ExtRank(64) + COMP-HDR` | 6,144 B/blk GPU anchors | 42.531 MB | 73.73% (55,684,877 B) | 26.815 MB | 72.30% (27,704,290 B) | **YES** |
| 7. `Real libbsc QLFC-Static` | 4 B/blk CPU primary idx | 38.773 MB | **75.50%** (51,927,166 B) | 24.057 MB | **75.05%** (24,946,236 B) | **YES** |
| 8. `Real libbsc QLFC-Adapt` | 4 B/blk CPU primary idx | 38.383 MB | **75.68%** (51,537,010 B) | 23.866 MB | **75.24%** (24,755,466 B) | **YES** |

*Component-Total vs. Contiguous-Archive Accounting:* Tables 4.1 and 4.2 report **component totals** (summing verified CPU-routed AST blocks + fixed descriptor accounting + verified tail + verified BWT/ST-k blocks). Because fixed component framing differs slightly from Table 4.3's self-contained contiguous `.strq` container header/descriptors, Row #8's component totals exceed the actual on-disk `.strq` BWT archives by **+228 B on Silesia** (`51,537,010` vs `51,536,782 B`) and **+347 B on Enwik8** (`24,755,466` vs `24,755,119 B`). Contiguous on-disk archive byte counts are reserved exclusively for Table 4.3.

**Measured Backend Configuration Differences (Separating Bitstream Deltas From Index Metadata):**
- **Real `COMP-HDR` difference (#3 $\to$ #4, matched `6,144 B/blk` anchors):** **`+0.11 pp`** (`-240,539 B`, exact `0.1135 pp` on Silesia; **`+0.14 pp`** / `-141,352 B` on Enwik8).
- **Configuration difference: `RMTF-64 + seed-miss coding` $\to$ `MTF-256 + full-list rank coding` (#4 $\to$ #5, matched `6,144 B/blk` anchors):** **`+0.30 pp`** (`-638,211 B` on Silesia; **`+0.17 pp`** / `-174,590 B` on Enwik8). Note that this step reflects both eliminating 64-entry cache evictions and the accompanying change from static-seed miss extra bits (`5/5/6/7` bits) to full-list MTF rank buckets (`5/5/6/6` bits) and context updates.
- **Configuration difference: 32-symbol $\to$ 64-symbol static alphabet (#5 $\to$ #6, matched anchors):** **Regressed by `-0.04 pp`** (`+91,985 B` on Silesia; `-0.05 pp` / `+48,757 B` on Enwik8), consistent with doubling static 12-bit CDF tables across $8 \times 24 = 192$ contexts/block.
- **Configuration difference: `MTF-256 + tile ExpRANS` $\to$ `whole-block libbsc QLFC-Adaptive` (#5 $\to$ #8, matched index after stripping `171,920 B` / `104,380 B` anchor difference):** **`+1.83 pp` (`3,883,962 B`) on Silesia** and **`+2.80 pp` (`2,795,687 B`) on Enwik8** — reflecting a complete change in both probability modeling and entropy coding architecture.
- **Total matched-index backend gap (`RMTF-64 + COMP-HDR` $\to$ `QLFC-Adaptive`):** **`2.13 pp` (`4,522,173 B`) on Silesia** and **`2.97 pp` (`2,970,277 B`) on Enwik8**.
- **GPU InvBWT 2,048-anchor index overhead (`6,144 B` vs `4 B` per 4 MiB block):** **`0.08 pp` (`171,920 B`) on Silesia** and **`0.10 pp` (`104,380 B`) on Enwik8**, summing with the matched-index gap to the full component-total difference between Row #4 and Row #8 (**`2.21 pp` / `4,694,093 B` on Silesia** and **`3.07 pp` / `3,074,657 B` on Enwik8**).

### 4.3 Experiment C: Complete End-to-End Serialized & Timed `.strq` Archives Saved to Disk & Decoded From Scratch
To verify exact contiguous archive sizes without component-sum accounting, `bench/strq_full_archive_verify.cpp` (`bench/logs_v4/13_strq_full_archive.txt`) writes **one complete, self-contained contiguous `.strq` archive file to disk** during warmup (48B header + `stratos_hash64` + rANS dicts + chunk descriptors + CPU-routed blocks + 4 MiB BWT/ST-6 + `libbsc QLFC-Adaptive` blocks + tail), reads it back from disk into a fresh buffer, and verifies full end-to-end decoding (`QLFC -> InvBWT/InvST6 -> InvLZP -> InvWRT5 -> InvMED16 -> InvStride -> InvBCJ -> hash64`, `memcmp == 0`). It then times **5 in-memory compress & decompress repetitions** with `memcmp == 0` verification executed **strictly outside** the timed window:

| End-to-End Configuration (100% Auto AST, Zero Filename Routing) | Original Bytes | Exact On-Disk `.strq` Bytes | Exact Reduction (Ratio) | Med-5 In-Mem C (MB/s) | Med-5 In-Mem D (MB/s) | Saved Archive Path | End-to-End Exact |
|---|---:|---:|---:|---:|---:|---|---|
| **Silesia `AST + Full BWT (4 MiB) + QLFC-Adapt`** | 211,938,580 | **51,536,782** | **75.68% (4.11x)** | **151.2** | **422.1** | `bench/str4_saved/silesia.bwt.strq` | **YES** |
| **Silesia `AST + ST-6 (4 MiB) + QLFC-Adapt`** | 211,938,580 | **51,689,756** | **75.61% (4.10x)** | **151.2** | **328.6** | `bench/str4_saved/silesia.st6.strq` | **YES** |
| **Enwik8 `AST + Full BWT (4 MiB) + QLFC-Adapt`** | 100,000,000 | **24,755,119** | **75.24% (4.04x)** | **108.0** | **293.1** | `bench/str4_saved/enwik8.bwt.strq` | **YES** |
| **Enwik8 `AST + ST-6 (4 MiB) + QLFC-Adapt`** | 100,000,000 | **24,804,659** | **75.20% (4.03x)** | **115.7** | **159.2** | `bench/str4_saved/enwik8.st6.strq` | **YES** |

*Reference-verifier timing boundary:* Disk write/read verification occurs during warmup; the 5 timed repetitions measure pure in-memory `compress_strq` and `decompress_strq` with `memcmp` verification outside timing. Because `bench/strq_full_archive_verify.cpp` runs its AST chunk preprocessing loop single-threaded before executing OpenMP 32T BWT/ST-6 + QLFC blocks (whereas decompression parallelizes both QLFC/InvBWT and AST inverse stages across 32T), `.strq` compress (`108–151 MB/s`) is slower than standalone 32T `libbsc` (`294–340 MB/s`) while `.strq` Silesia BWT decode (`422.1 MB/s`) closely tracks `libbsc` (`438 MB/s`).

---

## 5. Comprehensive Benchmark Results (All 5-Run Medians, Every-Run Verified)

Every measurement in Tables 5.1–5.5 uses **5 timed repetitions** (reporting median and min..max range where relevant) with **byte-for-byte `memcmp == 0` verification outside timed intervals on every single run**. Raw JSON logs are retained in `bench/logs_v4/cpu_v4_raw.json`, `bench/logs_v4/native_competitors_v4.json`, `bench/logs_v4/nvcomp_v4.json`, and `bench/logs_v4/power_v4.json`.

### 5.1 STRATOS-CPU v4.0 (`STRC` v1) Thread Scaling (1T / 16T / 32T, `bench/logs_v4/01_cpu.txt`)

| Corpus & Mode | Size (MB) | Red% | Ratio | 1T C / D (MB/s) | 16T C / D (MB/s) | 32T C / D (MB/s) | 32T C Min..Max |
|---|---:|---:|---:|---:|---:|---:|---|
| `silesia.bin [FAST]` | 211.94 | 66.13% | 2.95x | 259.2 / 611.1 | 2,736.7 / 7,374.5 | 4,679.7 / 13,274.7 | 4,585..4,731 |
| `silesia.bin [MAX]` | 211.94 | 70.00% | 3.33x | 116.1 / 530.2 | 1,183.5 / 6,027.2 | 2,033.3 / 10,124.2 | 1,987..2,067 |
| `enwik8 [FAST]` | 100.00 | 60.37% | 2.52x | 216.4 / 417.0 | 2,348.2 / 5,275.7 | 4,123.3 / 9,315.1 | 3,642..4,188 |
| `enwik8 [MAX]` | 100.00 | 66.02% | 2.94x | 80.4 / 307.2 | 809.3 / 3,635.2 | 1,406.1 / 6,103.3 | 1,366..1,443 |
| `real_source_code.bin [FAST]` | 41.32 | 77.13% | 4.37x | 351.6 / 698.5 | 3,117.4 / 6,773.7 | 4,333.7 / 9,432.9 | 3,962..4,416 |
| `real_source_code.bin [MAX]` | 41.32 | 81.02% | 5.27x | 118.5 / 497.3 | 1,008.3 / 4,663.1 | 1,434.8 / 6,361.3 | 1,334..1,488 |
| `ndjson_logs.jsonl [FAST]` | 67.86 | 81.75% | 5.48x | 457.3 / 1,037.2 | 4,787.1 / 11,482.0 | **6,912.6 / 18,111.1** | 6,584..7,278 |
| `ndjson_logs.jsonl [MAX]` | 67.86 | 84.79% | 6.58x | 150.7 / 723.9 | 1,459.6 / 7,310.6 | 2,290.6 / 11,608.9 | 2,066..2,356 |
| `binary_telemetry.bin [FAST]` | 64.00 | **79.99%** | **5.00x** | 363.4 / 1,255.3 | 3,505.5 / 9,438.8 | **5,562.1 / 13,738.6** | 5,025..5,625 |
| `binary_telemetry.bin [MAX]` | 64.00 | 80.18% | 5.04x | 288.2 / 1,554.9 | 2,712.7 / 11,331.4 | 4,375.6 / 14,153.3 | 4,256..4,567 |
| `random_incompressible.bin [FAST]` | 16.78 | -0.00% | 1.00x | 8,273.6 / 14,031.3 | 13,138.0 / 21,296.3 | 11,769.4 / 17,490.8 | 8,987..11,891 |

### 5.2 STRATOS-HYBRID v4.4 (`STR4` v1, Atomic Work Queue + Mutex Staging: 30 Host + 1 GPU Threads)

All stage timings below are **5-run medians** (never mixing single-run prints with median totals; `host_comb` is the per-repetition median of `cls + dict + pq_wall + st3`; logs in `bench/logs_v4/02_hybrid_st6.txt` and `03_hybrid_bwt.txt`). *CUDA-event stage disclosure:* `ev_rans` (both modes) and `ev_sort` (`ST6-1MB`) bracket pure GPU compute queues with zero intervening D2H transfers or host syncs; `ev_sort` (`BWT-4MB`) measures the full CUDA-event elapsed sort stage including per-iteration 4-byte active-count D2H readbacks, `cudaStreamSynchronize` barriers, and host loop control inside the prefix-doubling loop.

| Corpus | Mode | Red% (Ratio) | Med-5 C (ms) | Med-5 `host_comb` (ms) | Med-5 C (MB/s) | Med-5 GPU D (MB/s) | Med-5 Pure-CPU D (32T) | Stage Medians: `cls / dict / pq_wall / gpu_wait / st3` (ms) | CUDA-Event Stage Medians: `sort / rans` (ms) |
|---|---|---:|---:|---:|---:|---:|---:|---|---|
| `silesia.bin` | **ST6-1MB** | 72.98% (3.70x) | **85.4** | **81.8** | **2,481.4** | 1,316.2 | 740.8 | `16.7 / 2.6 / 59.8 / 7.3 / 2.5` | `19.5 / 17.0` |
| `silesia.bin` | **BWT-4MB** | **73.47% (3.77x)** | 130.1 | 92.2 | 1,629.6 | **4,027.8** | 518.8 | `16.9 / 2.7 / 69.8 / 37.8 / 2.5` | `66.2* / 16.0` |
| `enwik8` | **ST6-1MB** | 70.60% (3.40x) | **53.3** | **49.2** | **1,874.7** | 892.0 | 510.1 | `7.5 / 1.8 / 38.4 / 3.9 / 1.3` | `11.6 / 11.4` |
| `enwik8` | **BWT-4MB** | **72.18% (3.59x)** | 75.9 | 51.6 | 1,317.3 | **3,021.8** | 436.2 | `7.2 / 2.2 / 41.3 / 23.9 / 1.3` | `34.8* / 11.2` |
| `real_source_code.bin` | **ST6-1MB** | 83.22% (5.96x) | 26.9 | 23.3 | 1,533.5 | 988.1 | 592.8 | `3.1 / 1.4 / 18.5 / 3.6 / 0.5` | `4.3 / 6.1` |
| `real_source_code.bin` | **BWT-4MB** | **83.89% (6.21x)** | 35.6 | 23.3 | 1,159.3 | **2,802.3** | 496.0 | `2.9 / 1.6 / 18.3 / 12.4 / 0.4` | `15.3* / 4.5` |
| `ndjson_logs.jsonl` | **ST6-1MB** | 89.55% (9.57x) | 30.8 | 30.6 | 2,202.5 | 1,367.5 | 1,020.8 | `4.8 / 1.4 / 24.0 / 0.0 / 0.5` | `5.6 / 6.2` |
| `ndjson_logs.jsonl` | **BWT-4MB** | **89.75% (9.75x)** | 42.5 | 30.3 | 1,597.7 | **4,618.1** | 722.8 | `4.4 / 1.1 / 24.3 / 12.5 / 0.4` | `22.5* / 3.5` |
| `binary_telemetry.bin` | **ST6 / BWT** | 79.98% (4.99x) | 13.4 / 13.6 | 13.3 / 13.5 | 4,774.6 / 4,703.8 | 7,772.7 / 7,662.1 | 10,329.2 / 11,008.1 | `ST6: 5.9/0.3/6.7/0.0/0.5; BWT: 6.0/0.3/6.8/0.0/0.5` | `0.0 / 0.0` (0% GPU) |
| `random_incompressible.bin` | **ST6 / BWT** | -0.00% (1.00x) | 1.1 / 1.1 | 0.9 / 0.9 | 15,178.9 / 15,860.5 | 12,007.7 / 13,147.3 | 16,269.6 / 17,937.8 | `0.2 / 0.2 / 0.1 / 0.1 / 0.5` | `0.0 / 0.0` (0% GPU) |

*\*BWT-4MB `ev_sort` elapsed stage includes iterative 4-byte active-count D2H copies, `cudaStreamSynchronize`, and host loop control.*

### 5.3 Unified Native C++ Symmetric CPU Competitor Comparison (32T OpenMP, Zero Python!)
All CPU contenders below (`bench/logs_v4/11_native_competitors.txt` & `12_blosc2_native.txt`) ran inside identical 32-thread OpenMP pools with 1 MiB blocks (4 MiB blocks for `libbsc`), reusable thread-local contexts, contiguous framing, `stratos_hash64`, 5 runs, and every-run `memcmp == 0` verification:

| Engine (Native C/C++, 32T) | Silesia Red% (C / D MB/s) | Enwik8 Red% (C / D MB/s) | Source Red% (C / D MB/s) | NDJSON Red% (C / D MB/s) | Telemetry Red% (C / D MB/s) | Random C / D MB/s |
|---|---:|---:|---:|---:|---:|---:|
| **`STRATOS-CPU [FAST]`** (auto) | 66.13% (4,712 / 13,769) | 60.37% (4,075 / 9,649) | 77.13% (4,254 / 9,859) | 81.75% (7,048 / 18,105) | **79.99% (5,484 / 13,912)** | 11,387 / 17,974 |
| **`STRATOS-Oracle-Stride32`** | — | — | — | — | **79.99% (6,832 / 13,616)** | — |
| **`STRATOS-CPU [MAX]`** (auto) | 70.00% (1,955 / 10,540) | 66.02% (1,309 / 5,948) | 81.02% (1,346 / 6,258) | 84.79% (2,118 / 10,311) | **80.18%** (4,201 / 14,307) | 11,718 / 17,427 |
| **`LZ4`** (native C) | 52.59% (13,863 / 27,876) | 42.92% (9,599 / 28,849) | 68.26% (10,153 / 30,048) | 74.65% (19,012 / 36,684) | 22.43% (11,066 / 28,218) | 12,057 / 18,641 |
| **`LZ4-HC9`** (native C) | 63.02% (1,259 / 30,140) | 57.48% (1,181 / 31,549) | 76.44% (909 / 31,118) | 81.79% (1,590 / 40,160) | 43.13% (1,105 / 30,694) | 840 / 21,051 |
| **`Zstd -1`** (native C) | 65.27% (11,401 / 28,939) | 59.21% (8,804 / 28,061) | 77.55% (7,770 / 25,526) | **84.65% (13,924 / 36,554)** | 57.99% (9,821 / 25,233) | 9,877 / 17,969 |
| **`Zstd -3`** (native C) | **68.22% (6,838 / 28,292)** | **63.98% (5,021 / 26,124)** | **79.28% (5,825 / 23,300)** | 84.12% (10,498 / 34,583) | 48.58% (4,797 / 21,316) | 8,144 / 17,911 |
| **`Zstd -6`** (native C) | 70.21% (2,625 / 26,472) | 66.29% (1,907 / 23,245) | 81.58% (2,329 / 25,431) | 85.78% (3,551 / 32,626) | 50.22% (1,750 / 18,824) | 6,313 / 17,312 |
| **`Zstd -12`** (native C) | 71.00% (818 / 27,932) | 67.12% (560 / 26,423) | 82.23% (855 / 26,747) | 87.19% (1,274 / 31,444) | 51.08% (426 / 19,116) | 4,979 / 19,923 |
| **`libbsc BWT+QLFC` (4 MiB)** | **77.09%** (312 / 438) | **75.51%** (294 / 442) | **85.67%** (231 / 321) | **91.22%** (266 / 608) | 57.38% (153 / 185) | 32 / 12,866 |
| **`libbsc ST6+QLFC` (4 MiB)** | **77.11%** (308 / 301) | 75.27% (340 / 210) | 85.54% (252 / 187) | 91.19% (484 / 376) | 62.54% (136 / 121) | 24 / 13,105 |
| **`Blosc2 Shuf+BDelta+LZ4` (`ts=32`)** | — (requires schema) | — (requires schema) | — (requires schema) | — (requires schema) | 77.38% (**29,772 / 40,866**) | — |
| **`Blosc2 Shuf+BDelta+Zstd1` (`ts=32`)** | — (requires schema) | — (requires schema) | — (requires schema) | — (requires schema) | 78.66% (**18,745 / 35,738**) | — |

*Symmetric `Zstd` 1T/16T/32T scaling (native C):* On Silesia, `Zstd -1` scales `734 / 6,947 / 10,926 MB/s` C (`2,324 / 21,854 / 27,014` D); `Zstd -3` scales `486 / 4,199 / 6,534 MB/s` C. On Telemetry, `Zstd -1` scales `804 / 6,420 / 10,266 MB/s` C (at 57.99% reduction).  
*Correction of v3.0 Blosc2 claim:* v3.0's reported `2.71x` decode advantage over Blosc2 was an artifact of Python `blosc2.decompress2` wrapper overhead. In native C++ (`bench/blosc2_native_bench.cpp`), C-Blosc2 3.10.1 (`typesize=32`) runs **3.4x–5.4x faster** than `STRATOS-CPU [FAST]` on 64 MB telemetry (and up to **54,334 / 51,835 MB/s** in Blosc2's internal 32T single-call mode; **25,268 / 27,265 MB/s** on 1 GiB telemetry at `79.32%`). STRATOS's verified advantages over Blosc2 are: (1) **zero-schema automatic stride/2D/BCJ discovery** across raw byte streams, and (2) **+1.17 to +1.33 pp higher compression ratio** via per-plane adaptive `{raw, Δ1, Δ2}` selection (`79.99%` vs `78.66%` on 64 MB; `80.49%` vs `79.32%` on 1 GiB).

### 5.4 Matched GPU Comparisons: Batched ST-6 vs `libcubwt 1.6.3` & `nvCOMP` (RTX 4090, Med-5, Every-Run Verified)
`bench/st6_gpu_lab.cu` (`bench/logs_v4/08_st6_gpu_lab.txt`) uploads **all distinct corpus batches** into 24 GiB VRAM (48 x 4 MiB = 201.33 MB Silesia; 20 x 4 MiB = 83.89 MB Enwik8), poisons output buffers before each repetition, times 5 runs for both Device-Only and Host-to-Host (H2H), retains **all 10 separate output snapshots** (5 H2H + 5 Dev-Only), and independently inverts and verifies **100% of all blocks across all 10 snapshots** (`memcmp == 0`) strictly outside timing:

| GPU Transform / Codec (RTX 4090) | Coverage (Exact Blks) | Transform / Ratio | Device-Only Med-5 (MB/s) | H2H Med-5 C / D (MB/s) | Verified |
|---|---|---|---:|---:|---|
| **STRATOS Batched ST-6 (4 x 4 MiB, pinned H2H)** | Silesia 201.33 MB (48 blks) | Order-6 Sort Transform | **6,100.6** (2.75 ms/16 MiB) | **3,091.9** / — | **100% (all 10)** |
| **STRATOS Batched ST-6 (16 x 1 MiB, pinned H2H)** | Silesia 201.33 MB (192 blks) | Order-6 Sort Transform | **6,086.2** (2.76 ms/16 MiB) | **3,100.5** / — | **100% (all 10)** |
| **`libcubwt 1.6.3` (4 MiB blks, pageable H2H)** | Silesia 201.33 MB (48 blks) | Full Exact BWT | — (API includes H2H) | **820.2** / 2,033.4 | **100% (all 5)** |
| **STRATOS Batched ST-6 (4 x 4 MiB, pinned H2H)** | Enwik8 83.89 MB (20 blks) | Order-6 Sort Transform | **6,069.8** (2.76 ms/16 MiB) | **3,084.8** / — | **100% (all 10)** |
| **STRATOS Batched ST-6 (16 x 1 MiB, pinned H2H)** | Enwik8 83.89 MB (80 blks) | Order-6 Sort Transform | **5,928.7** (2.83 ms/16 MiB) | **3,084.9** / — | **100% (all 10)** |
| **`libcubwt 1.6.3` (4 MiB / 100 MB 1-blk, pageable)** | Enwik8 83.89 / 100.00 MB | Full Exact BWT | — | **1,682.0** / 2,018.5 (`1,134.2` / `2,843.6` 1-blk) | **100% (all 5)** |
| **`nvCOMP` GDeflate** (Silesia / NDJSON / Tel) | Full files (`STRIDED_DEVICE`) | 57.76% / 77.02% / 37.99% | 5,897 / 8,282 / 5,177 C; 20,979 / 24,064 / 14,159 D | 2,628 / 3,629 / 2,189 C; 2,657 / 2,769 / 2,431 D | **100% (all 5)** |
| **`nvCOMP` LZ4** (Silesia / NDJSON / Tel) | Full files (`STRIDED_DEVICE`) | 49.19% / 71.20% / 25.73% | 7,787 / 10,574 / 7,742 C; 18,537 / 21,243 / 18,638 D | 2,659 / 3,656 / 2,225 C; 2,625 / 2,658 / 2,389 D | **100% (all 5)** |
| **`nvCOMP` ANS** (Silesia / NDJSON / Tel) | Full files (`STRIDED_DEVICE`) | 35.58% / 33.41% / 27.51% | 20,888 / 18,718 / 18,040 C; 22,674 / 29,288 / 29,014 D | 2,986 / 2,884 / 2,824 C; 2,586 / 2,530 / 2,492 D | **100% (all 5)** |
| **`nvCOMP` Bitcomp** (Silesia / NDJSON / Tel) | Full files (`STRIDED_DEVICE`) | 17.05% / 17.07% / -0.17% | 26,350 / 23,558 / 23,430 C; 22,008 / 21,030 / 21,215 D | 2,641 / 2,598 / 2,297 C; 2,468 / 2,419 / 2,330 D | **100% (all 5)** |

*Host-memory disclosure & comparison scope:* STRATOS ST-6 H2H timings use CUDA pinned host memory (`cudaMallocHost`), whereas the `libcubwt` benchmark supplies ordinary pageable `std::vector` host buffers matching its standard API. Comparing those matched-coverage H2H runs on 201.33 MB / 83.89 MB, STRATOS's bounded-order ST-6 runs **3.77x faster H2H** than `libcubwt` full BWT on Silesia (`3,091.9` vs `820.2 MB/s`) and **1.83x faster H2H** on Enwik8 (`3,084.8` vs `1,682.0 MB/s`); note these are distinct transforms (bounded order-6 vs full BWT) and distinct host buffer types. For `nvCOMP` Device-Only (`bench/logs_v4/05b_nvcomp.txt`, `nvcomp_v4.json`), input arrays are explicitly staged to `STRIDED_DEVICE` memory via `.cuda()` before timing and bracketed by verified `cudart64_12.dll` `cudaDeviceSynchronize() == 0`. On `silesia.bin`, `STRATOS-HYBRID v4.4 [ST6-1MB]` (`2,481.4 MB/s` H2H, **72.98%**) runs at 94% of `nvCOMP GDeflate` H2H compress (`2,628.4 MB/s`) while delivering **+15.22 pp more compression** (`57.26 MB` vs `89.52 MB`), and `[BWT-4MB]` (`4,027.8 MB/s` H2H D) beats `nvCOMP GDeflate` H2H decode by **1.52x** with **+15.71 pp** more compression.

### 5.5 Clean OOD Generalization & Independent 1 GiB Cache-Cold / Warm Benchmarks (5 Runs Each)
From `bench/logs_v4/09_cold_ood_latency.txt` (`STRATOS-CPU v4.0 [FAST]`, 32T, 1 MiB blocks, 5 runs verified, 256 MiB cache-eviction sweep before every cold compress and every cold decompress):

| Workload | Size (MB) | Red% | Ratio | Cold C / D (MB/s) [Min..Max C] | Warm C / D (MB/s) | Verified Routes |
|---|---:|---:|---:|---|---:|---|
| `OOD-1: Win11 System32 DLLs` | 34.49 | 60.98% | 2.56x | — | 2,696.0 / 7,746.7 | `BCJ:31, LZ:1, STRD:1(S8)` |
| `OOD-2: Clean C/C++/CUDA (0% overlap)` | 16.88 | **85.33%** | **6.82x** | — | 3,686.5 / 7,864.0 | `LZ:17` |
| `OOD-3: Unseen 24B Structs` | 33.55 | **83.01%** | **5.89x** | — | 3,872.1 / 9,322.7 | `STRD:32(S24=32)` |
| `OOD-4: Unseen 44B Structs` | 33.55 | **90.61%** | **10.65x** | — | 4,438.7 / 10,333.7 | **`STRD:32(S44=32), BCJ:0`** |
| `OOD-5: Unseen 720px 16b LE Image` | 31.68 | 50.47% | 2.02x | — | 3,514.9 / 7,188.2 | `MED16:31` |
| `OOD-6: Pre-Compressed ZIPs` | 104.63 | 0.17% | 1.00x | — | 5,309.4 / 19,275.6 | `RAW:61, LZ:39` |
| **`telemetry_1gib` (Independent, Auto)** | 1,073.7 | **80.49%** | **5.12x** | **6,026.1 / 10,904.6** [5,955..6,203] | **6,138.7 / 10,610.3** | `STRD:1024(S32=1024)` |
| **`telemetry_1gib` (Oracle Stride-32)** | 1,073.7 | **80.49%** | **5.12x** | **8,085.6 / 10,862.6** [7,802..8,372] | **8,381.7 / 10,455.7** | `STRD:1024(S32=1024)` |
| **`ndjson_1gib` (Independent, Valid JSON)** | 1,079.7 | **81.75%** | **5.48x** | **8,563.5 / 23,030.2** [8,316..8,760] | **8,713.9 / 23,294.4** | `LZ:1030` |
| **`silesia_1gib` (5x Replay)** | 1,059.7 | 66.19% | 2.96x | 4,842.0 / 13,242.9 [4,628..4,902] | 4,786.9 / 13,361.5 | `RAW:2, LZ:734, BCJ:152, STRD:93, MED16:30` |

*Oracle Isolation Insight:* Comparing `telemetry_1gib (Auto)` (`6,026 MB/s`) vs `Oracle32` (`8,086 MB/s`) shows that full per-block classifier overhead (both the incompressibility probe and 64-stride autocorrelation bypassed by `force_stride` in `src/stratos_codec.hpp`) costs **42.3 us/MB (~25% of compress wall time)** while recovering **100.0% of the oracle compression ratio** across all 1,024 blocks.

---

## 6. Mathematical Bounds, Compiler Resource Evidence & Roofline Analysis

### 6.1 Universal Counting Bound & Single-Core Cycle Budget
- **Exact Counting Bound:** For any injective variable-length compressor mapping $N$-bit inputs into $\{0,1\}^*$, at most $\sum_{j=0}^{\lfloor N/4 \rfloor} 2^j = 2^{\lfloor N/4 \rfloor + 1} - 1$ inputs can map to outputs of length $\le \lfloor N/4 \rfloor$ bits—an exact fraction of $(2^{\lfloor N/4 \rfloor + 1} - 1)/2^N < 2^{1 - 3N/4}$ (and $\le 2^{\lfloor N/4 \rfloor}/2^N = 2^{-3N/4}$ when restricted to prefix-free codes with $4 \mid N$). An individual random string can happen to compress under some injective map, but no lossless compressor can guarantee $\ge 75\%$ reduction across all inputs. Real-world compression succeeds strictly because structured data occupies a tiny low-entropy subset of $\{0,1\}^{N}$.
- **Single-Core Cycle Budget:** At 5.5 GHz, achieving 5,000 MB/s on 1 core requires $\le 1.1\text{ cycles/byte}$; across 16 cores (32 threads), the aggregate budget is $\le 17.6\text{ core-cycles/byte}$ (42.388 ms end-to-end budget for 211.94 MB Silesia, and $\le 52{,}984{,}645$ compressed bytes for $\ge 75\%$ reduction).

### 6.2 Corrected Roofline, Conditional Amdahl & Compiler `ptxas` Evidence
- **Roofline Traffic Model (Stipulated Estimate, Not Nsight Counter):** A 16 MiB ST-6 batch packs $16{,}777{,}216 \times 8\text{ B} = 134.22\text{ MB}$ of 64-bit keys. Under a 6-pass full-key radix traffic model ($6 \times 2 \times 134.22\text{ MB} = 1.6106\text{ GB}$), the RTX 4090's nominal 1,008 GB/s GDDR6X peak implies a **1.598 ms** lower bound (`1.864 ms` under a 7-pass 50-bit model = `1.879 GB`). Our measured all-batch median for `4 x 4 MiB ST-6` (including key pack + CUB onesweep + unpack, all 10 snapshots verified) is **2.75 ms** (`6,100.6 MB/s`), corresponding to **58.1%–67.8%** of nominal peak under those traffic models (actual DRAM bytes transferred require Nsight Compute hardware counters).
- **Exact `nvcc --ptxas-options=-v` (`sm_89`) Resource Report (`bench/ptxas_v4.log`, 19,750 B capturing full compiler stdout+stderr):**
  - `g_rmtf64_tokenize_pack`: **55 registers**, **0 B stack frame**, **0 B spill stores/loads**, 256 B smem.
  - `g_rans_decode_inv_rmtf64`: **56 registers**, **0 B stack frame**, **0 B spill stores/loads**, 3,376 B smem.
  - `g_pack_st6_1m`: **19 registers**, 0 B spill; `g_unpack_st6_1m`: **14 registers**, 0 B spill; `g_rans_encode32`: **37 registers**, 0 B spill; `g_inv_bwt_4m`: **40 registers**, 0 B spill.
  - `g_build_cdfs32`: 128 registers, 128 B stack frame, 0 B spill; `g_resolve_init_4m` / `g_scatter_act_4m`: 36 registers, 64 B stack frame, 0 B spill.
- **Explicit Withdrawals of Unmeasured Microarchitectural Claims:**
  - *Warp Divergence:* Although `ptxas` proves zero register spills for `RMTF-64`, we **withdraw** v3.0's "zero warp divergence" claim—both `g_rmtf64_tokenize_pack` and `g_rans_decode_inv_rmtf64` contain data-dependent branches and loops, and warp execution efficiency was not measured with Nsight Compute.
  - *CPU Cache Residency:* We **withdraw** v3.0's "guaranteed L1/L2 cache residency" claim—`FAST` active hash tables total `64 + 128 = 192 KiB` (> 48 KiB L1d), and two `MAX` SMT threads sharing one core require `1.25 MiB` of hash tables (> 1 MiB private L2).
- **Conditional Host-Time Analysis & Engineering Hypothesis on Silesia (211.94 MB):** To meet 5,000 MB/s requires **$\le 42.388\text{ ms}$** total wall time. Under the current v4.4 `ST6-1MB` pipeline, the directly measured per-repetition median combined host interval (`cls + dict + pq_wall + st3`) is **`host_comb = 81.8 ms`** (`1.93x` over the 42.388 ms budget; `BWT-4MB` measures `host_comb = 92.2 ms`). *Caveat:* Because `pq_wall` runs concurrently with GPU execution and blocks on `ring_cv` whenever all 4 ring slots are full, `host_comb` includes any circular-ring backpressure and PCIe/memory contention (visible in `BWT-4MB`'s +10.4 ms higher `host_comb` on identical input) and therefore serves as a measured conditional host-stage indicator rather than a strict infinite-GPU lower bound. On the ratio axis, `ST6-1MB` (`72.982%`) requires **`+2.018 pp`** to reach `75.00%`, while `BWT-4MB` (`73.470%`) requires **`+1.530 pp`**. **Engineering hypothesis (not a formal necessity proof):** simultaneously reaching 5,000 MB/s and $\ge 75\%$ on canonical Silesia on this single workstation likely requires both ~2x faster host front-end preprocessing (e.g., GPU-offloaded WRT/LZP or faster classification) and an additional `+1.53` to `+2.02 pp` of compression gain (for example, closing a large fraction of the measured `2.13 pp` `RMTF-64` $\to$ `QLFC` backend gap or strengthening front-end transforms) while preserving parallel GPU throughput.

---

## 7. Commercial & Operational Readiness

### 7.1 Standalone Pure-CPU `STR4` Cross-Device Reader (Zero CUDA!)
`src/stratos_str4_cpu_decode.cpp` compiles into `bench/stratos_str4_cpu_decode.exe` with **zero CUDA headers and zero CUDA libraries**. `objdump -p` (`bench/logs_v4/04_standalone_str4_cpu.txt`) confirms its only DLL imports are `libgcc_s_seh-1.dll`, `libgomp-1.dll`, `libstdc++-6.dll`, `KERNEL32.dll`, and Windows UCRT API sets. Reading saved `.str4` files from disk into fresh poisoned buffers across 5 runs (32T):

| Saved `.str4` Archive on Disk | Archive $\to$ Raw Size (Red%) | Standalone 32T CPU Decode Med-5 (Min..Max) | Verified |
|---|---:|---:|---|
| `silesia.bin.st6.str4` | 57.26 MB $\to$ 211.94 MB (72.98%) | **661.9 MB/s** (649.4..673.9) | **EXACT=YES** |
| `silesia.bin.bwt.str4` | 56.23 MB $\to$ 211.94 MB (73.47%) | **585.2 MB/s** (572.4..591.6) | **EXACT=YES** |
| `enwik8.st6.str4` | 29.40 MB $\to$ 100.00 MB (70.60%) | **402.0 MB/s** (394.1..427.9) | **EXACT=YES** |
| `enwik8.bwt.str4` | 27.82 MB $\to$ 100.00 MB (72.18%) | **445.7 MB/s** (416.6..448.5) | **EXACT=YES** |
| `binary_telemetry.bin.st6.str4` | 12.81 MB $\to$ 64.00 MB (79.98%) | **11,469.3 MB/s** (11,157.8..11,694.6) | **EXACT=YES** |

### 7.2 Measured Memory Footprint, Sustained GPU Power & 200-Rep Empirical Latency
- **Actual Measured Memory Allocations (Correcting v3.0 Understatements):**
  - `STRATOS-CPU` (`LZWorkspace::allocated_bytes()`): **8.126 MiB/thread** (8,520,256 B) $\implies$ **260.02 MiB** across 32 threads.
  - `STRATOS-HYBRID` GPU VRAM (`cudaMemGetInfo` delta via `sgpu_mem_stats`): **1,120.00 MiB** (1,174,405,120 B, including all CUB temporary storage and device buffers).
  - `STRATOS-HYBRID` Pinned Host Memory: **304.21 MiB** (318,982,148 B).
  - `STRATOS-HYBRID` Host Worker Scratch (30 workers + InvST-6 buffers): **1,581.30–1,581.88 MiB** (1,658,116,095–1,658,720,143 B).
- **Live Measured RTX 4090 Board Power (`bench/power_and_nvcomp_v4.py --power-only`, `nvidia-smi` polling with 50 ms sleep target $\to$ `94.4–96.2 ms/sample` effective cadence over ~10 s sustained Silesia loop, `bench/logs_v4/05_power_nvcomp.txt`, `bench/logs_v4/power_v4.json`):**
  - Idle board power: **43.97 W** (median of 10 samples).
  - `STRATOS-HYBRID v4.3 [ST6-1MB]` (**2,415.7 MB/s** sustained, 114 iters / 10.00 s): **125.54 W mean** (134.59 W median, 138.76 W peak; 108 samples, `96.2 ms/sample`) $\implies$ **51.97 J/GB total GPU board energy** (**33.77 J/GB** dynamic above idle).
  - `STRATOS-HYBRID v4.3 [BWT-4MB]` (**1,528.0 MB/s** sustained, 73 iters / 10.13 s): **177.29 W mean** (185.21 W median, 186.65 W peak; 111 samples, `94.4 ms/sample`) $\implies$ **116.03 J/GB total GPU board energy** (**87.25 J/GB** dynamic above idle).
  - *Power measurement boundary:* Only NVIDIA GPU board power was directly metered via `nvidia-smi`; host CPU/DRAM/PSU wall power was not directly metered on this Windows workstation and is intentionally excluded from fabricated TCO calculations.
- **200-Repetition Empirical Latency Profile (`binary_telemetry.bin`, `STRATOS-CPU v4.0 [FAST]`, 32T, `bench/logs_v4/09_cold_ood_latency.txt`):**

| Payload Size | Reps | Comp p50 (ms) | Comp p95 (ms) | Comp p99 (ms) | Comp Max (ms) | Dec p50 (ms) | Dec p99 (ms) | Eff. p50 C / D (MB/s) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 KiB | 200 | 0.296 | 0.336 | 0.377 | 0.473 | 0.205 | 0.277 | 13.8 / 19.9 |
| 64 KiB | 200 | 1.557 | 1.705 | 1.937 | 2.118 | 0.215 | 0.383 | 42.1 / 305.4 |
| 256 KiB | 200 | 1.986 | 2.169 | 2.210 | 2.270 | 0.388 | 0.754 | 132.0 / 675.5 |
| 1 MiB | 200 | 3.099 | 3.310 | 3.509 | 3.939 | 1.000 | 1.527 | 338.3 / 1,048.4 |
| 4 MiB | 200 | 4.560 | 4.718 | 4.810 | 4.887 | 1.403 | 1.628 | 919.8 / 2,988.5 |
| 16 MiB | 200 | 5.369 | 5.704 | 5.828 | 5.942 | 2.042 | 2.283 | 3,124.7 / 8,214.9 |
| **32 MiB** | 200 | **6.607** | 7.593 | **8.240** | 9.884 | **2.599** | **3.219** | **5,078.8 / 12,911.0** |
| **61 MiB** (64.0 MB) | 200 | **12.106** | 13.232 | **13.651** | 14.141 | **4.641** | **5.288** | **5,286.8 / 13,789.8** |

**Exact Saturation Finding:** With 1 MiB parallel blocks on 32 threads, `STRATOS-CPU [FAST]` empirically crosses `5,000 MB/s` compress at **`32 MiB`** (`p50 = 6.607 ms = 5,078.8 MB/s`, `p99 = 8.240 ms`). Payloads below 16 MiB do not fill all 32 worker threads and should use smaller block sizes or single-thread execution in latency-sensitive RPC paths.

---

## 8. Reproducibility & File Index

All production code, benchmark harnesses, compiler reports, and retained raw logs are present in the workspace:
- **Production Codec & Containers:** `src/stratos_codec.hpp`, `src/stratos_ast.hpp`, `src/stratos_rans.hpp`, `src/stratos_lz.hpp`, `src/stratos_cpu.cpp`, `src/stratos_hybrid_main.cpp`, `src/stratos_gpu_dll.cu`, `src/stratos_str4_cpu_decode.cpp`
- **Verification & Benchmark Harnesses:** `bench/asan_regression_fuzz.cpp`, `bench/ablation_exact_bitstream.cpp`, `bench/strq_full_archive_verify.cpp`, `bench/native_competitors.cpp`, `bench/blosc2_native_bench.cpp`, `bench/st6_gpu_lab.cu`, `bench/cold_ood_latency_v4.cpp`, `bench/power_and_nvcomp_v4.py`, `bench/make_clean_corpora_v4.py`, `bench/make_ood_files.py`
- **Compiler & Raw Benchmark Artifacts:** `bench/ptxas_v4.log`, `bench/logs_v4/00_ood_hashes.txt` through `13_strq_full_archive.txt`, `bench/logs_v4/cpu_v4_raw.json`, `bench/logs_v4/native_competitors_v4.json`, `bench/logs_v4/nvcomp_v4.json`, `bench/logs_v4/power_v4.json`, and saved `.str4` / `.strq` archives in `bench/str4_saved/`.
