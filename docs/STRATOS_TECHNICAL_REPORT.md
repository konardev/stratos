# STRATOS Technical Report (v1.31.0 — Pure Blood Architecture)

**Status:** Release `v1.31.0` (MIT License)  
**Implementation:** 100% Pure [Blood](https://github.com/anomalyco/blood) (`v0.0.25`, 22 modules, 62,961 LOC, 2,707,079 bytes, **0 `unsafe` blocks**, **0 external C dependencies**, plus zero-dep **Rust**, **Go**, and **Python 3** bindings w/ `blood_last_trap_code()` diagnostics, CMake `Stratos::stratos`, and `pkg-config`)  
**Reference Benchmark Platform:** AMD Ryzen 9 9950X3D (16C/32T), DDR5, Blood `--release --opt 3 --lto full`, Med-5 every-run byte-exact verified  
**Primary Raw Logs:** [`docs/results_blood/60_blood_v1_31_all.txt`](results_blood/60_blood_v1_31_all.txt), [`docs/results_blood/61_blood_v1_31_roofline.txt`](results_blood/61_blood_v1_31_roofline.txt), [`docs/results_blood/58_blood_v1_30_all.txt`](results_blood/58_blood_v1_30_all.txt), [`docs/results_blood/59_blood_v1_30_roofline.txt`](results_blood/59_blood_v1_30_roofline.txt), [`docs/results_blood/56_blood_v1_29_all.txt`](results_blood/56_blood_v1_29_all.txt), [`docs/results_blood/54_blood_v1_28_all.txt`](results_blood/54_blood_v1_28_all.txt), [`docs/results_blood/52_blood_v1_26_all.txt`](results_blood/52_blood_v1_26_all.txt), [`docs/results_blood/50_blood_v1_25_all.txt`](results_blood/50_blood_v1_25_all.txt), [`docs/results_blood/48_blood_v1_24_all.txt`](results_blood/48_blood_v1_24_all.txt), [`docs/results_blood/46_blood_v1_23_all.txt`](results_blood/46_blood_v1_23_all.txt), [`docs/results_blood/43_blood_v1_21_stpk_bench.txt`](results_blood/43_blood_v1_21_stpk_bench.txt), [`docs/results_v5/03_native_competitors_with_zstd19.txt`](results_v5/03_native_competitors_with_zstd19.txt), [`docs/results_v5/08_domain_sota_matrix_v51.txt`](results_v5/08_domain_sota_matrix_v51.txt), [`docs/results_v4/12_blosc2_native.txt`](results_v4/12_blosc2_native.txt)

---

## 1. Executive Summary

**STRATOS** is a unified, memory-safe lossless compression and transmission architecture designed to eliminate the traditional three-library stack (`LZ4` for micro-latency packets, `Zstd` for general datacenter streams, and `libbsc` for high-density BWT archives) — plus external Reed–Solomon FEC libraries — inside a single ~1.1 MB executable and zero-dependency C11 shared library.

Following its full clean-room rewrite from C++/CUDA into pure **Blood** and ten subsequent optimization cycles (`v1.1.0` → `v1.10.0`), STRATOS achieves **zero `unsafe` code** and **zero external C libraries** (including a complete clean-room, bounds-proved $O(n)$ SA-IS BWT replacing `libsais`, `FASTDEC_V2` 4-way split-stream rANS + pre-adjusted `32 × 8-way` anchored InvBWT, 2B-aligned Neyman–Pearson ML boundary splitting + `QLFC-v9`, a parallel 8/16-strip `MED16_V3` 16-bit medical/scientific imaging codec, a FASTCOVER-class dictionary trainer + cached adaptive prior, and a pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` codec) while establishing a Pareto-leading frontier across all four operational regimes:

1. **Regime 1 — Single-Threaded RPC, Ultra-Fast Compact 4 KiB `smode=5`, FASTCOVER Dictionaries & MDS Burst FEC (`S5RP` / `S5PK`, `<256 KiB` RAM):**
   - Call-free zero-trap `rpc_t0_decode_fast_leaf` delivers **52.10%** on 64 KiB Silesia (`> LZ4 51.82%`, **4.27 GB/s** D / **4.85 GB/s** at 256 KiB), **6.30 GB/s** (`10 µs` p50) on 64 KiB NDJSON, **5.34 GB/s** on 4 KiB NDJSON, and **4.26 GB/s** on 64 KiB source code.
   - **NEW `v1.14.0` Compact 4 KiB `smode = 5` (`Sparse3`/`Mask3`/`1S` Huffman + 1-byte predefined `0xF0`/`0xF1` FSE + zero-copy cached `dict_huf_dt` + deep 12-step chain/`h3` 4K parser + register-resident `dc_decode_seq_dict_leaf`):** rockets 4 KiB `RPC-T1` decode **`7.66×`–`8.58×` faster while raising compression ratios** — **58.91% (+0.52 pp) @ `724.7 MB/s` (`5 µs` p50)** on 4 KiB Silesia, **70.21% (+0.26 pp) @ `1,297.4 MB/s` (`3 µs` p50)** on 4 KiB NDJSON, and **81.66% (`5.45×`, +0.62 pp) @ `938.9 MB/s` (`3.89×` faster!)** on FASTCOVER Dict 4 KiB NDJSON (with `T0` at `72.74%`, `+17.53 pp`), plus **82.55% @ 2,298 D** on 64 KiB NDJSON (`77.30% @ 1,826 D` Source, `65.42% / 66.80%` on 64K/256K Silesia), while retaining 100% `v1.13.0` `smode = 3` decode compatibility!
   - **NEW `v1.14.0` Bounded-RAM CLI Stdin/Stdout (`-`) Streaming Pipeline:** `src/cli.blood` streams unbounded pipes via `CStream`/`DStream` (auto-peeking `S5RP` vs `STR5`/`S5PK`, routing status to `stderr`, failing closed on premature EOF) inside constant bounded RAM (`<4 MiB` DC, `<256 KiB` RPC/FEC).
   - **Wide-Stripe High-Rate LCH-FFT + FWHT (`arXiv:2611.39008`) `RS(K, M)` (`K + M <= 256`):** 100% pure-Blood (`0` `unsafe`, `0` ASM) 3-regime Reed–Solomon engine achieving **`RS(240,16)` 57.74 GB/s Enc (`0.27 ms`) / 34.58 GB/s 16-Drop (`0.45 ms`)**, **`RS(224,32)` 35.27 GB/s Enc / 119.94 GB/s 1-Drop (`0.12 ms`) / 23.28 GB/s 32-Drop (`0.63 ms`)**, and **`RS(192,64)` 29.32 GB/s Enc (`0.43 ms`) / 12.23 GB/s 64-Drop (`1.03 ms`)**, exposed directly via **13-export C11 ABI v1.1**!
2. **Regime 2 — Multi-Core Datacenter LZ (`STR5-TURBO` / `FAST` / `BALANCED` / `HIGH`):**
   - **`turbo` (3-way sweep over `LZ4`):** Lock-free `turbo_lz_compress_stack` + `!need_pool` zero-mutex decode reaches **52.89% at 14.41 GB/s C / 28.65 GB/s D** on 212 MB Silesia (`1T D = 4.74 GB/s`!) — **sweeping `LZ4` on all three axes AND beating `Zstd -3` D**, and reaching **33.13 GB/s** (`enwik8`), **45.90 GB/s** (`source`), and **47.17 GB/s** (`ndjson`).
   - **`fast` (5-Axis Sweep Over Native C `Zstd -3` + Sub-Millisecond 16 MiB Decode + Full-SIMD Dict `STR5`!):** Unified 32-bit pure-scalar parallel BMI2 `dc_decode_seq_fast_leaf` (`0` `callq memcpy`, `0` XMM SLP!) + decoupled 8-strip AVX2 `i32x8` `MED16_V2` + zero-stall SWAR `bcj_decode_inplace_at` push `fast` to **68.53% (+0.31 pp over `Zstd -3`) at 7.48 GB/s C / 28.57 GB/s raw** (**73.3% of physical DDR5 `memcpy`**, **`28.36 GB/s` checked** beating raw `Zstd -3` even checked!; `1T 2,291`, `16T 22,249`), with Wiki/Source/NDJSON D at **29.99 / 29.10 / 40.46–44.63 GB/s**, **16 MiB decode latency at `0.90 ms`**, **`STSK` 4 KiB seek at `0.278 ms p50`**, and **dictionary-accelerated `STR5-FAST` on 16 KiB NDJSON (`78.90% → 82.39%`, `+3.49 pp` @ `2.81 C / 9.35 GB/s` D + `O(1)` `STSK` seek!)**.
   - **`balanced` (`v1.18.0` 3-Way Sweep Over Native C `Zstd -12`!):** L2-hot `512 KiB` default blocks push `balanced` to **71.18% (+0.18 pp over `Zstd -12`) at `2.77 GB/s` C (`3.27×`!) and `28.61 GB/s` D (`+376 MB/s` faster than raw `Zstd -12` `28.23 GB/s` even checked!)** on Silesia (`25.76 GB/s` Wiki; `28.76 GB/s` Source; `40.19 GB/s` NDJSON).
   - **`high` (`v1.12.0` 4/4 C + 4/4 R + 3/4 D Sweep Over Native C `Zstd -19`!):** 128 KiB wave-aligned `[1.00..1.50 MiB]` framing + `OPT_WIN_BT = 4096` + `32K × 2-way h3` + lean 1-way `128K h_long` + `smode = 4` compact/repeat `FSE10` literals (with exact fractional Q8 `lit_cost` + MSB-shifted 4-stream decode) + pure-scalar BMI2 sequence decode **sweeps native C `Zstd -19` across 4/4 compress speeds, 4/4 ratios (beat/match), AND 3/4 decode speeds** (`silesia 74.08% [+1.07 pp] @ 147.9 C [+17%] / 26.07 GB/s D`, `enwik8 69.48% [+0.41 pp] @ 115.5 C [+1%] / 20.66 GB/s D`, `source 83.70% @ 153.1 C [+80%] / 24.77 GB/s D`, `ndjson 88.31% [+0.04 pp] @ 137.6 C [+55%] / 33.46 GB/s D`) inside **3.94 MiB** streaming RAM (`<4.00 MiB`).
3. **Regime 3 — Zero-Schema Structured, 16-Bit Imaging & Bypass Transforms:**
   - **Zero-schema `turbo`** reaches **79.68% at 36.98 GB/s C / 41.73 GB/s D** — **sweeping schema-known `C-Blosc2` (`78.66% @ 31.34 C / 35.53 GB/s D`) across ratio (+1.02 pp), compression (+18.0%), AND decompression (+17.4%) with zero schema!**
   - Zero-schema `fast` reaches **81.07% @ 27.49 C / 37.71–39.18 GB/s D** (**`1T D = 7.24 GB/s`!**); `1 GiB` telemetry reaches **80.90% @ 26.30 C / 29.77 GB/s D** (`turbo`) and **81.95% @ 25.22 C / 27.95 GB/s D** (`fast`, `-2.74%` auto overhead)!
   - Automatic incompressible bypass reaches **43.57–46.51 GB/s C / 44.47 GB/s D** (`8.000 bpb` zero expansion), with `ood6` ZIP archives at **18.59 C / 24.46 GB/s D** (`fast`), **19.19 C / 19.53 GB/s D** (`arch-fast`), and **17.76 C / 16.47 GB/s D** (`arch-max`).
   - **NEW `v1.30.0` Zero-Schema Uncompressed Apache Parquet (`PARQUET_AST`) & Binary 3D STL Meshes (`STL_AST` — 22nd Module [`src/parqstl.blood`](../src/parqstl.blood), `DC_TF_PARQUET = 26` / `DC_TF_STL = 27`, `ARCH_TF_PARQUET = 23` / `ARCH_TF_STL = 24`):**
     - `PARQUET_AST` parses Thrift Compact `PageHeader`s (`DATA_PAGE` v1, `DICTIONARY_PAGE`, `DATA_PAGE_V2`), preserves headers/CRCs/Statistics/`rep`/`def` levels/`FileMetaData` verbatim (cleanly bypassing pre-compressed Parquet files), routes `PLAIN` numeric/byte columns to `ALP-F64`/`ALP-F32`/`sql_encode_i64_col`/`STR_DICT`, AND bijectively unpacks canonical Hybrid RLE/Bit-Packed `RLE_DICTIONARY` indices (`1 <= bw <= 24`, down to trailing padding bits!) into `sql_encode_i64_col` / byte-aligned `DC5` with reused `DcEncWs`/`DcDecWs` workspaces across `~1 MiB` page-aligned frames (`Engine`, `CStream` pipes, `.tar` splitter, & `STPK`): **`analytics_plain.parquet` (62.2 MB Official PyArrow 27.0, 524K rows, 11 cols)** hits **`93.75% (16.00×, 3.88 MB!) @ 5.76 / 6.01 GB/s`** (`1.84×` smaller than `Parquet ZSTD-def`, `1.53×` smaller than `Parquet ZSTD-19` at `655×` C, `1.50×` smaller than `Zstd -19` at `47×` C, `1.44×` smaller than `libbsc -b4`); **`analytics_dict.parquet` (16.4 MB Official PyArrow DEFAULT `RLE_DICTIONARY`)** hits **`76.23% (4.21×, 3.90 MB!) @ 1.23 / 2.51 GB/s`** (`+20.83 pp` / `1.88×` smaller than `Parquet ZSTD-19` at `138×` C, `+24.13 pp` / `2.01×` smaller than `libbsc -b4`), both verified bit-exact with `pyarrow.parquet.read_table()`.
     - `STL_AST` detects Binary 3D STL (`84 + n_tri * 50 == total_len` + pipe-safe finite-float/vertex-sharing guard), collapses ~83% of manifold shared vertices via an L1/L2-hot 4,096-vertex ring + 2-way 8,192-slot hash cache, encodes unique vertices via integer `ORD-D1`/`ORD-D2`/`XOR`, predicts curved normals to 0–1 ULP using a **100% pure-integer deterministic cross-product normal predictor (`stl_predict_normal_int`, zero floating-point ops / zero cross-platform FMA variance!)** + `±127` ULP residuals + coplanar RLE + 2-phase fallback + `sql_encode_i64_col` on `attr u16`: **`cad_turbine_mesh.stl` (33.4 MB, 668K triangles)** hits **`91.23% (11.41×, 2.93 MB!) @ 6.19 / 7.38 GB/s`** (`turbo` `90.69% @ 6.57 / 7.61 GB/s`, **`3.99×` smaller than `Zstd -19` at `75×` C & `4.72×` smaller than `libbsc -b4`**), and `STPK` packs the 111.96 MB `parquet_stl/` dir to **`90.43% (10.45×, 10.71 MB)` in `86.9 ms` (`1,288 MB/s`)**!
   - **NEW `v1.29.0` Zero-Schema Apache Avro 1.11.1 OCF (`AVRO_AST`) & Network Packet Captures `libpcap`/`PCAPNG` (`PCAP_AST` — 21st Module [`src/avropcap.blood`](../src/avropcap.blood), `DC_TF_AVRO = 24` / `DC_TF_PCAP = 25`, `ARCH_TF_AVRO = 21` / `ARCH_TF_PCAP = 22`):**
     - `AVRO_AST` parses the embedded `"avro.schema"` JSON directly from `"Obj\x01"` OCF headers (`"avro.codec" == "null"`, cleanly bypassing pre-compressed OCFs), recursively flattens nested `record`s/unions/`enum`/`fixed(N)` up to 64 leaf fields, enforces canonical shortest zigzag LEB128 varints (clean generic fallback -> 100% bijective!), elides repeated 16B sync markers, and encodes leaf columns via `sql_encode_i64_col` / SIGMOD-2024 `ALP-F64`/`ALP-F32` / L1-hot `STR_DICT` across `~1 MiB` block-aligned frames (`Engine`, `CStream` pipes, `.tar` splitter, & `STPK`): **`kafka_events.avro` (27.5 MB, 245K official `fastavro` recs)** hits **`94.72% (18.95×, 1.45 MB!) @ 2.01 / 3.67 GB/s`** (`5.28×` smaller than `fastavro zstandard` at `89×` C, `3.71×` smaller than `Zstd -19` at `44×` C, `2.56×` smaller than `libbsc (32T)` at `7.1×` C / `8.7×` D; verified bit-exact w/ `fastavro.reader`!).
     - `PCAP_AST` auto-detects classic `libpcap` (`LE`/`BE` µs & ns) and Wireshark `PCAPNG` (`SHB`+`IDB`+`EPB`), collapses 29B Eth+IPv4+L4 & 54B Eth+IPv6+L4 tuples via an L1-hot 256-entry Flow Dictionary, delta-predicts per-flow `ip_id`/`tcp_seq`/`tcp_ack`/`tcp_win`/12B TCP Timestamps, deterministically elides valid RFC 1071 IPv4/TCP/UDP checksums with exact 1B exception flag + 2B override stream for bad/zero/offloaded checksums, compresses payloads grouped by `flow_id`, and escapes non-IP/VLAN/ARP/PCAPNG non-EPB blocks verbatim: **`datacenter_tcp.pcap` (33.6 MB, 257K pkts)** hits **`95.61% (22.78×, 1.47 MB!) @ 2.32 / 5.06 GB/s`** (`3.17×` smaller than `Zstd -19` at `65×` C & `3.21×` smaller than `libbsc`), **`enterprise_mix.pcapng` (33.6 MB, 205K EPB pkts)** hits **`98.18% (54.95×, 611 KB!) @ 2.31 / 6.30 GB/s`** (`4.22×` smaller than `Zstd -19` at `57×` C & `4.28×` smaller than `libbsc`), and `STPK` packs the 94.62 MB directory to **`95.78% (23.68×, 4.00 MB)` in `103.5 ms` (`914 MB/s`)**!
   - **NEW `v1.28.0` Zero-Schema POSIX `.tar` Modality-Aware Stream Splitter (0 Wire-Format Changes!) & MongoDB BSON 1.1 AST (`BSON_AST` — 20th Module [`src/bson.blood`](../src/bson.blood), `DC_TF_BSON = 23` / `ARCH_TF_BSON = 20`) + Generalized Parallel Variable-Frame Decoding:**
     - `BSON_AST` single-pass `O(1)` positional-slot columnarizer covers all 19 BSON 1.1 element types with 100% bijectivity, 1-level nested embedded document (`0x03`) flattening with zero-recursion in-place 4B `doc_size` patching, 3-part 12-byte MongoDB `ObjectId` (`0x07`) decomposition (`4B BE ts` -> `sql_encode_i64_col`, `5B mid` -> 6B `CONST`/5-plane `FSE10`, `3B BE cnt` -> `D1-Step`), SIGMOD-2024 `ALP-F64`, and L1-hot `STR_DICT`: **`mongodb_events.bson` (33.6 MB, 119,934 official `pymongo` docs)** hits **`98.58% (70.20×, 478 KB!) @ 2.81–3.04 / 6.13–6.53 GB/s`** across `fast`/`high`/`arch-fast`/`arch-max` (`turbo` `98.27%`, live pipe `98.57%` EXACT & verified w/ `pymongo`, **`4.49×` smaller than `Zstd -19` at `68–73×` C & `2.86×` smaller than `libbsc -b4`**).
     - POSIX `ustar`/GNU/V7 `.tar` modality splitter (`tar_plan_frames` + live `CStream.process_tar_stage` — 0 wire-format changes!) solid-groups tar headers, small files, and homogeneous generic files (keeping zero regressions on Silesia's `mozilla` `68.61%`, `samba` `81.64%`, and `xml` `93.00%` tarballs), while isolating every specialized AST modality and `>=4 MiB` incompressible blob onto clean `STR5` frames with per-file `FileHints`: **`mixed_project.tar` (230.0 MB, 29 real files / 9 modalities)** hits `arch-max` **`82.70% (5.78×, 39.79 MB!) @ 625 / 1,368 MB/s`**, `arch-fast` **`82.62% @ 1.29 / 1.99 GB/s`**, `fast` **`82.11% @ 2.06 / 4.73 GB/s`** (live `<4 MiB` pipe **`82.10%` EXACT!**), and `turbo` **`77.31% @ 3.27 / 5.22 GB/s`** (**`+17.10 pp` / `39.3 MB` / `1.99×` smaller than `Zstd -19` & `+14.95 pp` / `1.86×` smaller than `libbsc -b4`**).
   - **NEW `v1.26.0` Zero-Schema MessagePack & RFC 8949 CBOR AST (`MSGPACK_AST` — 19th Module [`src/msgpack.blood`](../src/msgpack.blood), `DC_TF_MSGPACK = 22` / `ARCH_TF_MSGPACK = 19`) + Astronomical NASA FITS 4.0 / PGM P5 16-Bit (`MED16_HDR` + `u8x64` `xor80` Unbiasing) & Record-Aligned Bounded-RAM Live Pipes:**
     - `MSGPACK_AST` auto-detects concatenated MessagePack maps, MessagePack arrays of maps, RFC 8742 CBOR map sequences, and CBOR definite/indefinite (`0x9F ... 0xFF`) arrays of maps (`~1 ns` ASCII reject), using single-pass `O(1)` positional-slot parsing, strict canonical shortest-encoding verification, 1-level nested map flattening (zero recursion on decode!), raw wire key preservation, consecutive-window SIGMOD-2024 `ALP-F64`/`F32` (fixing strided periodic aliasing), `sql_encode_i64_col`, and L1-hot `STR_DICT`: **`fluentd_logs.msgpack` (32.0 MB, 209K official `msgpack` maps)** hits **`98.27% (57.75×)` @ `2.64 / 6.11 GB/s`** (`5.40×` smaller than `Zstd -19` at `64.9×` C, `4.51×` smaller than `libbsc -b4` at `4.77×` C / `7.34×` D) and **`iot_telemetry.cbor` (32.0 MB, 246K official `cbor2` maps)** hits **`98.44% (64.03×)` @ `2.55 / 5.68 GB/s`** (`4.82×` smaller than `Zstd -19` at `73.4×` C, `3.09×` smaller than `libbsc -b4` at `4.89×` C / `5.88×` D).
     - `MED16_HDR` detects NASA FITS 4.0 16-bit (`SIMPLE=T`/`BITPIX=16`/`NAXIS∈{2,3}`/`END`, preserving `2880 × k` headers & zero-pad tails) and PGM P5 16-bit rasters across one-shot files, `STPK`, and unknown-length `stdin|stdout` pipes, applying `u8x64` SIMD `^ 0x80` high-byte unbiasing across signed (`BZERO=0`) & unsigned (`BZERO=32768`) rasters: **`jwst_ccd_16b.fits` (33.56 MB 4K CCD)** hits `arch-max` **`63.42% (2.73×)` @ `733 / 758 MB/s`** and `fast`/`turbo`/`high` **`61.33% (2.59×)` @ `4.87–4.90 / 4.96–5.07 GB/s`** (`+21.15 to +23.24 pp > Zstd -19`, `+34.64 pp > Zstd -3` while compressing `1.40×` FASTER!).
     - Unified `FileHints` + record/row-aligned `CStream` staging snap live `stdin|stdout` pipes to exact Protobuf/MsgPack/CBOR/FITS boundaries (`otlp_spans.pb` `93.70%`, `jwst_ccd_16b.fits` `61.33%`, `fluentd_logs.msgpack` `98.27%`, `iot_telemetry.cbor` `98.44%` EXACT!), while `STPK` packs the 97.56 MB directory to **`85.49% (6.89×)` @ `1.02 GB/s` pack / `2.18 GB/s` verify / `20.7 ms` `O(1)` `--only`**!
   - **NEW `v1.25.0` Zero-Schema Protocol Buffers Wire Stream AST (`PROTO_AST` — 18th Module [`src/proto.blood`](../src/proto.blood), `DC_TF_PROTO = 21` / `ARCH_TF_PROTO = 18`) & Zero-Schema Integer NumPy `.npy` (`src/spatial.blood` `kind = 6` + `SP_FT_I64 = 5`) + `ARCH-FAST` Decode Speedup:**
     - `PROTO_AST` auto-detects canonical varint32 (`writeDelimitedTo`), gRPC 5-byte (`0x00+BE32`), and `LE32` Protobuf streams (`<10^-30` false-positive rate), discovers up to 64 tags & 64 multi-schema templates, recursively columnarizes 1-level nested sub-messages (`Timestamp`, etc.), applies `sql_encode_i64_col` + un-zigzag to varints, SIGMOD-2024 `ALP-F64`/`F32` to `double`/`float`, and L1-hot `PROTO_STR_DICT` to strings across message-aligned `STR5`/`STSK`/`STPK` frames: **`otlp_spans.pb` (33.6 MB, 330K spans)** hits **`93.71% (15.89×)` @ `3.31–3.45 / 4.01–4.12 GB/s`** (`+4.12 pp > libbsc -b4`, `+6.91 pp > Zstd -19` @ `65×` C), **`grpc_market_feed.pb` (33.6 MB, 453K msgs)** hits **`89.73% (9.74×)` @ `4.31–4.43 / 4.69–4.83 GB/s`** (`turbo` `5.00 GB/s D`, `+3.22 pp > libbsc -b4`, `+5.26 pp > Zstd -19` @ `82×` C).
     - Integer NumPy `.npy` (`<i8`/`<u8`/`<i4`/`<u4`/`<i2`/`<u2`/`|u1`/`|b1`) preserves headers verbatim across `Engine`/`CStream`/`STPK`: **`events_i64.npy` (32 MB)** hits **`85.84% (7.06×)` @ `5.41 / 5.53 GB/s`** (`+9.83 pp > Zstd -19`, `+14.28 pp > libbsc -b4`), **`depth_u16.npy` (32 MB)** hits **`72.21% (3.60×)` @ `4.72 / 9.72 GB/s`** (`turbo` **`72.01% @ 6.08 / 11.64 GB/s`**, `+30.25 pp > Zstd -19`), and `STPK` packs the 131.1 MB `.npy`+`.pb` directory to **`85.49% (6.89×)` @ `1.20 GB/s` (`109.6 ms`)** with `29.7 ms` `O(1)` `--only` extraction!
     - Zero-alloc fused `pre_thist` in `FASTDEC_V2`, zero-trap 64B-buffered `inv_bwt_8way_chunk`, and BWT-free multi-frame `MED16_V3` lift `ARCH-FAST` decode across the board (**Silesia `2,557.7 MB/s`**, **Source `2,842.4 MB/s`**, **Telemetry `7,267.0 MB/s`**), while monotonic `COL_TEXT_AST`+Dict selection ensures dictionaries never regress structured frames!
   - **NEW `v1.24.0` Zero-Schema SIGMOD-2024 Exact `ALP-F64`/`ALP-F32` NumPy (`.npy`) & Zero-Schema Apache Arrow IPC / Feather v2 (`ARROW_AST`, `DC_TF_ARROW = 20` / `ARCH_TF_ARROW = 17`):**
     - Exact bit-identical decimal `ALP-F64`/`ALP-F32` (`pmode = 4`) inside `FLT_AST` + `.npy` v1.0–v3.0 detector (`FltHint` across `Engine`/`CStream`/`STPK`) + 4-quarter strided unbiased `sql_encode_i64_col` + balanced multi-chunk splitting: **`market_ticks_f64.npy` `93.41% (15.18×)` @ `6.88 / 7.38 GB/s`** (`+0.69 pp > libbsc -b4`, `+2.62 pp > Zstd -19`), **`gps_tracks_f64.bin` `94.84% (19.36×)` @ `6.74 / 7.38 GB/s`** (`+13.90 pp` / `3.70×` smaller than `libbsc -b4`), **`weather_sensors_f32.npy` `90.21% (10.21×)` @ `5.23 / 5.27 GB/s`** (within `0.02 pp` of exact `90.23%` Shannon H0!), and **`sci_f64_traj.bin` leaps `66.72% → 93.27% (14.85×)` @ `12.56 / 14.16 GB/s`** (`high` `93.10% @ 12.71 / 14.90 GB/s`) with ZERO regression on continuous/LLM floats!
     - `ARROW_AST` strictly bounds-checked FlatBuffer Schema & RecordBatch parser preserves all metadata, non-zero inter-buffer alignment padding, EOS, and Footer verbatim while encoding typed columns (`Int`/`Date`/`Time`/`Timestamp`/`Duration`, `Float64`/`Float32` `ALP`, fused `ARROW_STR_DICT` or `D1`+`Turbo-LZ`) in RecordBatch-aligned `STR5`+`STSK` & `STPK` frames decoded via zero-alloc `wave_flat` 32T parallel DDR5 blast: **`analytics_events.arrow` (44.4 MB Official PyArrow 27.0 Feather v2, 524K rows, 9 cols) hits `90.32% (10.33×, 4.30 MB)` @ `7.78 / 8.67 GB/s`** (`+20.58 pp` / `3.13×` smaller than Official PyArrow Native ZSTD `69.74%`, `+11.89 pp` / `2.23×` smaller than `Zstd -19`, `+14.79 pp > libbsc -b4`), verified bit-exact with official `pyarrow.ipc.open_file` & `STPK` (`91.20%` / `11.36×` on 108.4 MB `.npy`+`.arrow` dir)!
   - **NEW `v1.22.0` Zero-Schema SQLite 3 Database AST (`SQLITE_AST` w/ Exact `ALP-F64`) & WebAssembly 9-Stream AST (`WASM_AST` — 17th Module [`src/appfmt.blood`](../src/appfmt.blood), `DC_TF_SQLITE = 18` / `DC_TF_WASM = 19` / `ARCH_TF_SQLITE = 15` / `ARCH_TF_WASM = 16`):**
     - `SQLITE_AST` parses clean `0x0D` leaf B-tree pages (omitting deterministic pointer arrays & zero gaps, isolating `0x05` interior/non-uniform pages verbatim), encodes `rowids` & typed columns via `CONST`, `DICT+LZ`, `INT` (`FOR`/`D1`/`D2`/`D1-Step` w/ 0-plane auto-increment rowids), SIGMOD-2024 exact bit-identical `ALP-F64` with sparse exception patching, `ORD-F64`, and `RAW`, propagating `SqliteHint` across `Engine`, `CStream` pipes, and `STPK`: **`analytics_orders.sqlite` (31.0 MB, 340K rows)** hits **`91.74% (12.10×, 2.56 MB)` @ `2.24 / 3.18 GB/s`** (`turbo` **`90.93% @ 3.98 / 4.30 GB/s`**, **`+12.07 pp > libbsc -b4`, `+18.17 pp > Zstd -19` [`3.2×` smaller!]**); **`telemetry_ticks.sqlite` (30.2 MB, 560K rows)** hits **`90.83% (10.90×, 2.77 MB)` @ `2.03 / 2.67 GB/s`** (**`+15.01 pp > libbsc -b4`, `+23.27 pp > Zstd -19` [`3.5×` smaller!]**).
     - `WASM_AST` v2 bijectively splits WebAssembly Code Section (ID 10) into 9 pure typed streams (`other_secs`, `fn_hdrs` w/ canonical `bsz` omission & varints, `ops`, `loc_i`, `call_i`, `mem_a`, `mem_o`, `imm32`, `rest`) with per-function verbatim rollback for unknown future opcodes, parallel per-stream `DC5` compression, and an `ARCH-MAX` per-stream `DC5-HIGH` vs. `BWT+QLFC` race: **`zstd_lz4_wasm32.wasm` (659 KB real Clang 22.1.8 + `wasm-ld` linked binary, 712 funcs)** hits `arch-max` **`79.09% (4.78×) @ 12.6 / 193.7 MB/s`**, `high` **`78.95% (4.75×) @ 15.1 / 468.0 MB/s`** (**`+2.37 pp > Zstd -19` at `1.4–1.7×` C; `+4.45 pp > libbsc -b4`**), and `fast`/`arch-fast` **`75.69% (4.11×) @ 367–375 / 500–541 MB/s`** (**`+3.87 pp > Zstd -3`, `+1.05 pp > libbsc -b4` at `14×` C / `13×` D!**).
   - **NEW `v1.21.0` Modality-Aware Seekable Multi-File Directory Archive (`STPK` v1 — 16th Module [`src/archive.blood`](../src/archive.blood): `pack`/`list`/`unpack --only`/`verify`):**
     - Packs whole directory trees into a valid `STR5` + `STSK` container with a compressed `STPM` manifest and 48-byte CRC-protected `STPK` trailer using pooled 32-core bounded-RAM waves, zero-copy direct `read_some_max`, batched wave writes, strict fail-closed path-traversal/symlink/duplicate protection, and per-file `hash64` + per-frame CRC + stream-digest verification. Small code/config files (`<32 KiB`) are solid-grouped by extension while large/structured/media/binary/pre-compressed files start cleanly on dedicated `STR5` frame boundaries with per-file `Img8Hint`/`SpatialHint` propagation.
     - On a **249.77 MB, 28-file 9-modality real project** (`43_blood_v1_21_stpk_bench.txt`): **`STPK-arch-max`** hits **`67.30% (3.06×, 81.69 MB) @ 570 MB/s` Pack (`438 ms`) / `1.47 GB/s` Verify** (**`+17.47 pp` / `43.6 MB` smaller than `tar | Zstd -19` at `4.6×` faster packing & `+12.98 pp` smaller than `tar | libbsc -b4`**), **`STPK-fast`** hits **`66.37% (83.99 MB) @ 1,093 MB/s` Pack (`229 ms`) / `2.28 GB/s` Verify (`109 ms`) / `1.59 GB/s` Unpack**, `list` takes **`0.31 ms`**, and `--only src/core.blood` extracts in **`1.20 ms` (`1/492` frames via OS `pread`)**!
   - **NEW `v1.20.0` Zero-Schema 3D LiDAR / PLY Point Clouds & Multi-Channel Clinical / Seismic Sensors (`SPATIAL_AST` — 15th Module [`src/spatial.blood`](../src/spatial.blood), `DC_TF_SPATIAL = 17` / `ARCH_TF_SPATIAL = 14`):**
     - Automatically detects headered ASPRS LAS 1.0–1.4 & Binary Little-Endian PLY point clouds plus headerless interleaved `f32` (`XYZI`) and per-channel bipolar AC signed `i16`/`i32` waveforms (with stream-level `SpatialHint` phase propagation across `Engine.compress` and bounded-RAM `CStream` pipes, coprime-phase sampling, 1-instruction `LZCNT` bit-cost predictor selection across `Raw`/`D1`/`D2`/`D3`/4-tap `Q12` integer `LPC-4`/order-preserving `XOR`, uniform runt-chunk tail folding, and monotonic `HUF`/`FSE10`/`ZRLE` byte-plane coding):
     - **`lidar_aerial.las` (34.0 MB LAS 1.2):** **`79.12% (4.79×)` @ 5.79 / 13.02 GB/s** (`turbo` **`31.25 GB/s` D**, **`+25.96 pp > Zstd -19`, `+37.43 pp > libbsc`**); **`kitti_velodyne_xyzi.bin` (33.6 MB `4×f32`):** **`43.05% (1.76×)` @ 6.58 / 20.16 GB/s** (`turbo` **`27.56 GB/s` D**, **`+33.70 pp > libbsc`, `+35.67 pp > Zstd -19`**); **`mesh_scan_3d.ply` (32.4 MB PLY):** **`62.77% (2.69×)` @ 5.82 / 15.74 GB/s** (`turbo` **`26.15 GB/s` D**, **`+27.21 pp > Zstd -19`, `+32.08 pp > libbsc`**); **`ecg_12lead_i16.bin` (33.6 MB `12×i16`):** **`66.40% (2.98×)`** (`fast` **`66.38% @ 4.20 / 17.56 GB/s`**, `turbo` **`21.81 GB/s` D**, **`+8.37 pp > libbsc`, `+24.64 pp > Zstd -19`**); **`seismic_3comp_i32.bin` (33.6 MB `3×i32`):** **`75.35% (4.06×)` @ 6.36 / 15.99 GB/s** (`turbo` **`25.02 GB/s` D**, **`+27.92 pp > libbsc`, `+28.87 pp > Zstd -19`**) — with **ZERO false positives** (`binary_telemetry` `2.78%` auto overhead, `sci_f32_field 58.74%`)!
   - **NEW `v1.17.0` Zero-Schema Lossless 8-Bit RGB/RGBA Images (`IMG8_V3` / `IMG8_AST`) & Genomic FASTQ/FASTA (`DNA_AST`) in [`src/imgbio.blood`](../src/imgbio.blood):**
     - `IMG8_V3` / `IMG8_AST` (`DC_TF_IMG8 = 14`, `ARCH_TF_IMG8 = 12`): Zero-schema PPM P6, 24/32-bit BMP, 24/32-bit TGA & raw raster detection (with stream-level `Img8Hint` + `blk_off` propagation across BOTH one-shot `Engine.compress` and bounded-RAM `CStream` pipes!), Sub-Green color decorrelation + wrap-free signed `i8` MED + 12-bucket causal 2D residual-error energy `e2d` + 2D neighbor-sign contexts + known-nonzero channel skip + large-jump-gated 64-slot adaptive-tree RGBA pixel cache + 16-strip parallel carryless range coding — **`photo_4k_rgb.ppm` (REAL 4K RGB)** hits **`81.89% (5.52×)` @ `899 / 917 MB/s`** (`arch-fast` **`81.64%` @ `1.07 / 1.21 GB/s`**, `fast` **`78.13%` @ `3.89 / 6.16 GB/s`**, `turbo` **`74.68%` @ `6.54 / 7.38 GB/s`**, `stdin|stdout` pipe **`81.80%`**!), **beating dedicated Google `WebP-LL` (`79.95%` @ `11.2 / 99.9 MB/s`) by `+1.94 pp` at `80–96×` C & `9.2–12.1×` D**, `PNG -9` (`70.63%`) by `+11.26 pp`, and `JPEG-LS` (`65.51%`) by `+16.38 pp`; **`ui_dashboard_rgba.bmp` (REAL 32b BGRA)** hits **`90.90% (10.99×)` @ `1.69 / 1.45 GB/s`** (`arch-fast` **`90.72%` @ `1.77 / 1.88 GB/s`**), **beating `WebP-LL` (`90.62%`) at `105–110×` C & `9.5–12.3×` D**!
     - `DNA_AST` (`DC_TF_DNA = 15`, `ARCH_TF_DNA = 13`): Zero-schema FASTQ/FASTA detection + columnar-delta tokenized `@` headers + 2-bit packed `ACGT` bases + sparse `N`/lowercase-mask run intervals + **Bucketed Order-1 `FSE10` Phred quality scores** + fixed-512 KiB-chunk zero-copy parallel decode — **`illumina_reads.fastq`** hits **`88.42% (8.63×)` @ `3.26 / 8.07 GB/s`** (`fast` `88.41%`, `+0.66 pp > libbsc -b4` at `7.9× C / 12.8× D`, `+3.18 pp > Zstd -19` at `73× C`) and **`genome_chr.fasta`** hits **`76.05% (4.18×)` @ `2.41 / 11.33 GB/s`** (`+1.20 pp > libbsc -b4` at `12.0× C / 35.2× D`, `+3.60 pp > Zstd -19` at `74× C`)!
   - **UPGRADED `v1.19.0` Zero-Schema Columnar Text AST v2 (`COL_TEXT_AST` — [`src/coltext.blood`](../src/coltext.blood), `DC_TF_COLTEXT = 13` / `ARCH_TF_COLTEXT = 11`):**
     - Automatically detects multi-template NDJSON (up to 8 structural JSON key skeletons per chunk + nested `{...}`/`[...]` + escaped quotes + mid-line chunk starts) and quote-aware CSV/TSV/Pipe/Semicolon (header isolation, exact CRLF/LF preservation, trailing-whitespace C-initializer rejection) with a verbatim `0xFF` escape stream, **10 universal bijective per-column semantic codecs** (`CONST`, `DICT`, `INT_D1`, `UINT16_BIN`, `HEX_PACK`, **`ISO_TS`** [Hinnant exact Gregorian date/ms/µs delta w/ per-day decode cache], **`DECIMAL`** [exact fixed-scale signed prices/latencies/GPS], **`IPV4`** [bare & `ip-` dashed octets], **`PFX_INT` + 16-plane UUID**, and `STR_PFX`), and fixed-512 KiB-chunk zero-copy `par_for_chunks_mut` parallel decode:
     - `ndjson_logs.jsonl` (67.9 MB): **`92.56%` (`13.44×`, `0.595 bpb`!)** across `fast` (**7.87 / 40.89 GB/s**), `balanced` (**8.17 / 41.33 GB/s**), `high` (**92.47% [+4.20 pp > Zstd -19!] @ 7.92 GB/s C [`89×`] / 41.82 GB/s D**), and `arch-max` (**`+1.34 pp > libbsc` @ 8.64 GB/s C / 41.22 GB/s D [`69.4× libbsc`!]**).
     - `k8s_mixed_logs.jsonl` (32 MiB 4-Schema K8s JSON): **`92.83%` (`13.94×`, `+4.19 pp > Zstd -19`, `+2.48 pp > libbsc`) @ `7.63 / 28.01 GB/s`** (`fast`) & **`19.81 GB/s` D** (`arch-max`).
     - `ecommerce_orders.csv` (32 MiB CRLF CSV): **`87.66%` (`8.11×`, `+2.84 pp` jump, `+8.63 pp > Zstd -19`, `+4.36 pp > libbsc`!) @ `4.95 / 18.71 GB/s`** (`fast`), **`20.10 GB/s` D** (`high`), & **`15.24 GB/s` D** (`arch-max`).
   - **NEW `v1.19.0` Zero-Schema RISC-V (`RV32`/`RV64` + 16-bit `RVC`) `JAL` + `AUIPC/I-type` BCJ Filter (`bk = 3` in Archival `flags[3:2]` w/ 0 extra bytes, `tf = 16` in DC5):**
     - Lockstep 2/4/8-byte RVC-safe bijective instruction walker (`rd ∈ {0, 1, 5}` contiguous-`abs20` `JAL` + 8-byte `AUIPC` + `JALR`/`ADDI`/`LOAD`/`FLOAD` exact 32-bit `abs32`, phase-aware `0/1`, 18:1 statistical SNR on Clang-compiled `RV64GC` ELFs): **`riscv64_rv64gc.elf` (7.76 MB linked Clang 22.1.8 bundle)** hits **`74.33%` (`3.90×`) @ `54.8 / 198.1 MB/s`** (`arch-max`), **beating BOTH `Zstd -19` (`74.11% @ 20.9 MB/s`, `+0.22 pp` at `2.62×` C!) AND `libbsc -b4` (`73.16% @ 98.2 / 119.0 MB/s`, `+1.17 pp` at `1.66×` D!)**.
   - **EXPANDED `v1.15.0` Zero-Schema LLM (`BF16`/`FP16`) & Scientific (`Float32`/`Float64`) Float Tensors (`FLT_AST`) + Lossless 16/24-bit Stereo PCM Audio (`PCM_AST`) in [`src/media.blood`](../src/media.blood):**
     - `FLT_AST` (`tf=11` / `ARCH_TF_FLOAT=9`): 2/4/8-byte `BF16`/`FP16`/`f32`/`f64` zero-schema detector (w/ `bf16_disambig` guard inside `f32` Step 1 + 4-elem SWAR `rol1`/`ror1` + `256 KiB` L2-hot chunks + exact zero-skip profitability guard + `h_cap` Huffman fix), beating `libbsc -b4` and `Zstd -19` across ALL 5 float workloads at `18.6–30.9 GB/s` D: **`ml_bf16_weights` 37.40% (`+1.16 pp > libbsc`, `+12.15 pp > Zstd -19`) @ 7.23 / 18.56 GB/s** (`turbo` **37.23% @ 10.08 / 25.10 GB/s**), **`ml_fp16_weights` 20.72% (`+2.95 pp > libbsc`, `+9.36 pp > Zstd -19`) @ 7.23 / 23.69 GB/s** (`turbo` **20.55% @ 9.65 / 24.68 GB/s**), **`sci_f32_field` 58.74% (`+47.09 pp > libbsc`, `+50.38 pp > Zstd -19`) @ 9.46 / 21.54 GB/s** (`turbo` **58.71%**, `+10.08 pp`), **`ml_f32_weights` 27.23% @ 9.88 / 24.68 GB/s** (`turbo` **27.18% @ 30.85 GB/s D!**, `+16.06 pp`), and **`sci_f64_traj` 66.72% (`3.00×`, `turbo` @ 13.13 / 22.23 GB/s, `+17.00 pp`!)**.
     - `PCM_AST` (`tf=12` / `ARCH_TF_PCM=10`): RIFF/WAV + phase-aware headerless detection + AC bipolar active-LSB guard, exact stereo decorrelation, Tukey-0.25 15-bit integer Levinson–Durbin LPC-16, and Gaussian-optimal `FSE10`-quotient residual coding **beat dedicated C+ASM `FLAC -8` on BOTH 16-bit (`46.58%` vs `45.85%`, `+0.73 pp` @ `652 C / 5.33 GB/s D`; `fast 6.17 GB/s`) AND 24-bit (`38.42%`/`38.41%` vs `38.12%`, `+0.30 pp` @ `940 C / 7.86 GB/s D`; `fast 9.46 GB/s`)**!
   - **8/16-Strip `MED16_V3` + Decoupled 8-Strip AVX2 `i32x8` `MED16_V2`:** `MED16_V3` hits **80.49% MRI (`1.560 bpb` @ 651 C / 750 D; `arch-fast` 16-strip 790 C / 783 D)**, **58.02% X-Ray (`3.359 bpb` @ 341 C / 367 D; `arch-fast` 16-strip 595 C / 613 D)**, and **68.21% SciImg (`849 C / 878 D`, 10.0× `libbsc` D)** — beating dedicated JPEG-LS with zero schema, while `fast` imaging decode hits **12.4–26.1 GB/s D**!
4. **Regime 4 — Bounded-RAM BWT+QLFC Archival (`FASTDEC_V2` + Pre-Adjusted 32×8-Way InvBWT + Phase-Aware RISC BCJ + Bounded Depth-2 Neyman–Pearson ML Split + Cold-Aware `QLFC-v9`, `<105 MiB` Receiver RAM — 100% 18/18 Sweep Widened in `v1.31.0`!):**
   - **`arch-fast`:** `FASTDEC_V2` 4-quarter lockstep split-stream `rsym`/`zsym` 1-load `u64` rANS + 1T serial zero-pass histogram fusion + 8-byte BWT-run fast-path + pre-adjusted `32 × 8-way` anchored InvBWT + Phase-Aware 32-bit RISC BCJ hit Silesia **76.14% (`4.19×`, `1.909 bpb`) @ 406.3 C / `2,453.7 MB/s` D (`5.79× libbsc BWT` / `8.22× ST6`!)**, Enwik8 **73.32% @ `2,770.7 D`**, Source **84.25% @ `3,012.2 D`** (first `>3.0 GB/s` archival BWT decode!), NDJSON **92.56% @ `27.78 GB/s` D**, and Telemetry **82.37% @ `6,912.0 D`**!
   - **`arch-max` (`77.89%` Silesia @ `569.7 MB/s` D!):** Bounded Depth-2 3-stage JS + 2-byte-aligned 1-byte Neyman–Pearson ML boundary splitting (strictly rejecting depth 3+ with zero extra RAM) + Phase-Aware RISC BCJ + zero-dilution cold-aware `QLFC-v9` (`ntiles = 12` for `>5 MiB`) **sweeps native C `libbsc BWT+QLFC` in BOTH ratio AND decode speed across ALL 18 of 18 real-world compressible workloads** — Silesia **77.89% (`4.52×`, `1.769 bpb`, `+0.80 pp > libbsc BWT`, `+0.78 pp > ST6`!) @ 258.1 C / `569.7 D` (`1.34× libbsc` / `1.91× ST6`)**, Enwik8 **76.06% (`1.915 bpb`) @ `464.4 D` (`1.08× libbsc`)**, Source **85.75% (`1.140 bpb`) @ `636.9 D`**, Office DLL **64.85% (`+6.39 pp > libbsc`) @ `128.2 D`**, Mozilla **68.65% @ `271.3 D` (`2.19× libbsc`!)**, and Telemetry **82.52% @ `2,744.0 D` (`14.8× libbsc`!)**!
   - **`v1.31.0` Core Regression Fixes:** Fixed `alp_probe_f32` continuous-float false hits + exact `pcm_eval_cfg` early-exit (**`sci_f32_field.bin` `STR5-FAST` jumped `58.22% @ 4.42 GB/s → 58.74% @ 10.61 GB/s C [2.40×] / 22.16 GB/s D`**), 2-ns native executable/media fast-skip in `tar_plan_frames` (**`mozilla` `STR5-FAST` jumped `60.26% @ 1.69 GB/s → 62.00% @ 5.43 GB/s C [3.22×] / 22.97 GB/s D`**), and lowered stride-hint threshold `65_536 → 4_096` + L1/L2-hot Engine pre-probe (**`binary_telemetry.bin` `TURBO` matched `Oracle32` byte-exact `79.71% @ 36.08 / 41.04 GB/s` and cut `STR5-FAST` Auto vs Oracle32 overhead from `13.02% → 0.27%`!**).

**Candid Scope & Tradeoffs:** Native `Zstd -12` retains a slight 32T decode edge over `STR5-BALANCED` on mixed Silesia (`28.23` raw vs. `26.71 GB/s` checked — within `5.4%`) and `Zstd -19` retains a decode edge on `enwik8` (`24.94` raw vs. `20.66 GB/s` checked, though `STR5-HIGH` beats `Zstd -19` on Silesia `26.07`, Source `24.77`, and NDJSON `33.46 GB/s` checked AND beats `Zstd -19` compress speed on all 4 corpora!); `STR5-FAST` beats `Zstd -3` across all 5 axes; and specialized domain codecs (JPEG-LS/JXL, Parquet/ALP, multi-GB LZMA2/PAQ/CMIX) target distinct problem classes outside general-purpose single-pass compression.

<p align="center">
  <img src="../assets/charts/pareto_frontier.png" alt="STRATOS v1.12.0 Pareto Frontier on Silesia 212 MB" width="100%" />
</p>

---

## 2. Codebase Architecture, Safety & Build Topology

STRATOS is structured as a single self-contained Blood package (`package.blood`) with `src/` as its sole compilation root. Legacy third-party reference repositories in `third_party/` are **never** linked, compiled, or imported by the production build.

### 2.1 Module Inventory (`src/*.blood`)

| Module | Lines | Bytes | Core Responsibilities |
|---|---:|---:|---|
| [`src/core.blood`](../src/core.blood) | 1,015 | 27,666 | Public types/enums (`Profile.Turbo`, `TxMode`, `Params`), flat `@repr(C)` C11 ABI structs (`FrameInfoC`, `LinkHintC`, `SelectedParamsC`, 64-byte `StreamStateC`), `ABI_VERSION = 1.2`, `hash64` & $O(1)$-RAM `Hash64Stream`, Q8.8 entropy LUT, varints, SIMD match/copy primitives |
| [`src/entropy.blood`](../src/entropy.blood) | 2,724 | 95,295 | 1/4-stream 11-bit Huffman (`LZCNT`-sentinel 4×5 & 1×5 decode, `Sparse3`/`Mask3`/nibble-RLE compact headers, `max_l` SIMD-doubling `huf_build_dec`), 3-stream FSE/tANS (KL-optimal `fse_normalize` + 1-byte predefined `FSE_PREDEF_0/1` + `FSE_MODE_PACKED`), lazy-allocated 4-stream 10-bit `FSE10` (`mode=3/4`) |
| [`src/lz.blood`](../src/lz.blood) | 4,956 | 214,075 | Unified LZ engine: lock-free `turbo_lz_compress_stack`, `RPC` T0/T1 (pre-digested 2-way `dict_htab`, deep 12-step chain/`h3` 4K `smode=5`, cached `dict_huf_dt`, `dc_decode_seq_dict_leaf`, legacy `smode=3` compat), `DC5` (`Fast`, `Balanced`, `High` `OPT_WIN_BT=4096` + bit-exact inline 16B XOR `BT4` + `smode=4` `FSE10` + full-SIMD `dc_compress_dict`/`dc_decompress_dict`), zero-trap `u`-fused BMI2 `dc_decode_seq_fast_leaf` |
| [`src/ast.blood`](../src/ast.blood) | 5,678 | 260,155 | Zero-schema portable SIMD transforms: 2-point ASCII fast-reject, `u8x64.usdot` 4-quarter SAD, 5-of-6 midpoint S2/ZIP bypass, zero-spill `u8x32` `STRD_V2` + `STRD_ENC_PACK`, decoupled 8-strip AVX2 `i32x8` `MED16_V2`/`MED16_FAST` + NASA FITS 4.0 / PGM P5 16-bit `MED16_HDR` & `u8x64` `xor80` unbiasing, zero-stall SWAR `BijE8E9` + phase-aware `ARM64 BL` & `Alpha BSR` + lockstep RVC-safe `RISC-V JAL+AUIPC` BCJ, monotonic Dict+`COL_TEXT_AST`, dispatch to all 16 specialized ASTs |
| [`src/media.blood`](../src/media.blood) | 3,701 | 148,608 | Zero-schema `FLT_AST` (`BF16`/`FP16`/`f32`/`f64`, SIGMOD-2024 exact bit-identical `ALP-F64`/`ALP-F32` `pmode = 4` w/ continuous-`f32` guard, NumPy `.npy` v1.0–v3.0 detector + `FltHint` alignment prefix, SWAR `rol1`/`ror1`, balanced parallel chunks, sparse zero skipping, Huffman/`FSE10`, zero-copy raw mantissa decode) & `PCM_AST` (RIFF/WAV + headerless 16/24-bit w/ quarter early-exit, exact stereo decorrelation, Levinson–Durbin integer LPC-16, Gaussian-optimal `FSE10`-quotient residual coding) |
| [`src/coltext.blood`](../src/coltext.blood) | 3,226 | 127,257 | Zero-schema `COL_TEXT_AST` v2 (`DC_TF_COLTEXT = 13`, `ARCH_TF_COLTEXT = 11`): multi-template NDJSON & quote-aware CSV/TSV with `0xFF` verbatim escapes, **10 bijective per-column semantic codecs** (`CONST`, `DICT`, `INT_D1`, `UINT16_BIN`, `HEX_PACK`, `ISO_TS`, `DECIMAL`, `IPV4`, `PFX_INT` + 16-plane UUID, `STR_PFX`), monotonic `CT_ENC_ZRLE`, and fixed-512 KiB-chunk zero-copy parallel decode |
| [`src/imgbio.blood`](../src/imgbio.blood) | 3,009 | 122,355 | Zero-schema `IMG8_AST`/`IMG8_V3` (`DC_TF_IMG8 = 14`, `ARCH_TF_IMG8 = 12`: PPM/BMP/TGA/raw detector, Sub-Green + wrap-free signed `i8` MED, 12-bucket `e2d`, 2D neighbor-sign contexts, large-jump-gated 64-slot RGBA pixel cache, 16-strip parallel range coding) & `DNA_AST` (`DC_TF_DNA = 15`, `ARCH_TF_DNA = 13`: FASTQ/FASTA, delta `@` headers, 2-bit `ACGT`, sparse `N`/lowercase-mask runs, Bucketed Order-1 `FSE10` Phred) |
| [`src/spatial.blood`](../src/spatial.blood) | 1,827 | 77,785 | Zero-schema `SPATIAL_AST` (`DC_TF_SPATIAL = 17`, `ARCH_TF_SPATIAL = 14`): ASPRS LAS 1.0–1.4, Binary LE PLY, Integer NumPy `.npy` v1.0–v3.0 (`kind=6` + `SP_FT_I64=5`), apples-to-apples multi-ch `f32` (`XYZI`) & 2-quarter fast pre-screened per-channel bipolar AC signed `i16`/`i32` detectors, `LZCNT` bit-cost predictor selection (`Raw`/`D1`/`D2`/`D3`/4-tap `Q12` `LPC-4`/order-preserving `XOR`), uniform runt-chunk folding, and zero-copy `par_for_chunks_mut` parallel decode |
| [`src/proto.blood`](../src/proto.blood) | 1,770 | 70,677 | Zero-schema `PROTO_AST` (`DC_TF_PROTO = 21`, `ARCH_TF_PROTO = 18`): canonical varint32 / gRPC 5B (`0x00+BE32`) / `LE32` Protobuf wire stream detector, `<=64` tags & `<=64` multi-schema templates, 1-level recursive nested sub-message columnarization, `sql_encode_i64_col` + un-zigzag, consecutive-window SIGMOD-2024 `ALP-F64`/`F32`, L1-hot `PROTO_STR_DICT`, 1 MiB message-aligned `proto_plan_frames`, and multi-chunk `0x82` parallel decode |
| [`src/msgpack.blood`](../src/msgpack.blood) | 1,814 | 72,104 | Zero-schema `MSGPACK_AST` (`DC_TF_MSGPACK = 22`, `ARCH_TF_MSGPACK = 19`): single-pass `O(1)` positional-slot MessagePack & RFC 8742/8949 CBOR map/array columnarizer, strict canonical shortest-encoding verification, 1-level nested map flattening (zero recursion on decode), raw wire key preservation, `ALP-F64`/`F32`, `STR_DICT`, & 1 MiB fast jump-loop frame planning |
| [`src/bson.blood`](../src/bson.blood) | 1,265 | 50,948 | Zero-schema `BSON_AST` (`DC_TF_BSON = 23`, `ARCH_TF_BSON = 20`) + POSIX `ustar`/GNU/V7 `.tar` header parser: 100% bijective single-pass BSON 1.1 columnarizer (all 19 types), 1-level nested embedded doc (`0x03`) flattening w/ zero-recursion in-place `doc_size` patching, 3-part 12B MongoDB `ObjectId` (`0x07`) decomposition, `ALP-F64`, & L1-hot `STR_DICT` |
| [`src/avropcap.blood`](../src/avropcap.blood) | 2,366 | 102,001 | Zero-schema `AVRO_AST` (`DC_TF_AVRO = 24`, `ARCH_TF_AVRO = 21`) & `PCAP_AST` (`DC_TF_PCAP = 25`, `ARCH_TF_PCAP = 22`): embedded-schema Apache Avro 1.11.1 OCF columnarizer (recursive nested `record` flattening, unions, `enum`, `fixed(N)`, `ALP-F64`/`F32`, sync-marker elision) & `libpcap`/`PCAPNG` 256-entry Flow Dictionary + per-flow TCP/IP/Timestamp delta + deterministic RFC 1071 checksum elision + flow-grouped payload compression |
| [`src/parqstl.blood`](../src/parqstl.blood) | 2,177 | 92,234 | **NEW `v1.30.0`** Zero-schema `PARQUET_AST` (`DC_TF_PARQUET = 26`, `ARCH_TF_PARQUET = 23`) & `STL_AST` (`DC_TF_STL = 27`, `ARCH_TF_STL = 24`): forward Thrift Compact `PageHeader` parser (`PLAIN` + bijective Hybrid RLE/Bit-Packed `RLE_DICTIONARY` unpack/repack w/ reused `DcEncWs`/`DcDecWs`) & Binary 3D STL 4,096-vertex ring cache + 100% pure-integer deterministic geometric face-normal predictor (`stl_predict_normal_int`) + `±127` ULP residuals |
| [`src/bwt.blood`](../src/bwt.blood) | 1,731 | 63,992 | Clean-room in-place $O(n)$ SA-IS BWT up to **8 MiB**, parallel 3-pass tiled pre-adjusted LF (zero-trap scatter + `pre_thist` reuse), zero-trap 64B-buffered `32 × 8-way` interleaved anchored InvBWT + 1T serial 8-byte BWT-run fast-path |
| [`src/archival.blood`](../src/archival.blood) | 5,796 | 246,539 | Regime 4 codecs: parallel 8/16-strip `MED16_V3` (+ FITS `xor80` & header/tail), `ARCH_TF_FLOAT`/`PCM`/`COLTEXT`/`IMG8`/`DNA`/`SPATIAL`/`SQLITE`/`WASM`/`ARROW`/`PROTO`/`MSGPACK`/`BSON`/`AVRO`/`PCAP`/`PARQUET`/`STL` parallel bypass, bounded depth-2 3-stage JS + 2B-aligned 1B Neyman–Pearson ML `ARCH_TF_SPLIT = 7`, 256K 18-bit LZP, x86 + phase-aware ARM64/Alpha/RISC-V BCJ, `ARCH-FAST` (zero-trap `FASTDEC_V2` w/ zero-alloc fused `pre_thist` + 1T serial fusion) & `ARCH-MAX` (12-tile zero-dilution cold-aware `QLFC-v9`) |
| [`src/appfmt.blood`](../src/appfmt.blood) | 3,391 | 137,266 | Zero-schema `SQLITE_AST` (`DC_TF_SQLITE = 18`, `ARCH_TF_SQLITE = 15`), `WASM_AST` v2 (`DC_TF_WASM = 19`, `ARCH_TF_WASM = 16`), & `ARROW_AST` (`DC_TF_ARROW = 20`, `ARCH_TF_ARROW = 17`) |
| [`src/archive.blood`](../src/archive.blood) | 2,168 | 89,603 | Bounded-RAM 32-core pooled-wave `STPK` v1 modality-aware seekable multi-file archiver (`pack`/`list`/`unpack --only`/`verify`, `O(1)` OS `pread`, unified per-file `FileHints` + streaming `stpk_plan_arrow_fd`, `stpk_plan_proto_fd`, `stpk_plan_msgpack_fd`, `stpk_plan_bson_fd`, `stpk_plan_avro_fd`, `stpk_plan_pcap_fd`, `stpk_plan_parquet_fd`, `stpk_plan_stl_fd`, & `stpk_plan_med16_fd`) |
| [`src/container.blood`](../src/container.blood) | 5,969 | 283,838 | `STR5`, `S5RP`, `S5PK` + `XOR(K,1)` & `RS(K, M)` FEC, `STSK` `O(1)` seek index, zero-schema POSIX `.tar` modality-aware stream splitter (`tar_plan_frames` w/ 2-ns native exe/media fast-skip + live `CStream.process_tar_stage`), unified `FileHints` (`64 KiB` L1/L2-hot Engine pre-probe + `4 KiB` tail stride), generalized 32T parallel `decompress_var_wave` & bounded-RAM `decompress_arch_var_wave`, bounded wave pools, record/row-aligned `CStream`/`DStream` Unix pipes, bounded-RAM file streaming/verify, FASTCOVER `Dict.train`, `select_params`, and **20 `@export` C11 ABI v1.2 functions** |
| [`src/rs_wide.blood`](../src/rs_wide.blood) | 1,107 | 42,861 | Clean-room Wide-Stripe High-Rate `RS(K, M)` (`K + M <= 256`): 0-mult 1-drop XOR, adaptive $O(N \log e + e^2)$ Top-$Q$ LCH-FFT Syndrome, and $O(N \log N)$ FWHT (`arXiv:2611.39008`) vanishing polynomial + LCH formal derivative (w/ `@inline(never)` LTO isolation) |
| [`src/cli.blood`](../src/cli.blood) | 709 | 31,409 | CLI front-end (`pack`, `list`, `unpack --only`, `compress` incl. `--profile turbo`, `--block-size`, `--fec-k`, `--fec-m`, `--dict`, bounded-RAM `-` stdin/stdout pipes, `decompress`, `STPK`-aware `verify` & `inspect`, `train-dict`, `seek`, `bench`) |
| [`src/bench.blood`](../src/bench.blood) | 1,264 | 68,420 | Reproducible 4-regime, `STR5-TURBO`, FASTCOVER Dict, `RS(8,2)` & wide-stripe `RS(K,M)`, 18-domain, Suites 7–18 (Floats/Audio, ColText, Img8/DNA, RISC-V, Spatial/Sensors, SQLite/WASM, `ALP` `.npy` & Arrow IPC, Integer `.npy` & `PROTO_AST`, MessagePack/CBOR & NASA FITS 16-bit, MongoDB BSON & POSIX `.tar`, Apache Avro OCF & PCAP/PCAPNG, Apache Parquet & Binary 3D STL), DDR5 roofline & Shannon ($H_0$, $H_1$) benchmark harness |
| [`src/stratos_tests.blood`](../src/stratos_tests.blood) | 5,298 | 281,991 | **40 unit/adversarial regression tests** (incl. `v131_core_engine_depth2_split_cold_qlfc_regression`, `v130_parquet_and_stl_ast_regression`, `v129_avro_ocf_and_pcap_pcapng_ast_regression`, `v128_tar_modality_and_bson_ast_regression`, `v126_msgpack_cbor_and_fits16_regression`, `v125_int_npy_and_proto_ast_regression`, `v124_alp_npy_and_arrow_ipc_regression`, `v122_sqlite_alp_and_wasm_ast_regression`, `v121_stpk_multifile_seekable_archive_regression`, `v120_spatial_lidar_ply_sensor_regression`, `v119_coltext_v2_and_riscv_bcj_regression`, `v118_c11_streaming_and_file_io_regression`, `v117_img8_and_dna_ast_regression`), `@budget(max_heap_allocs: 0)`, and VM-shrinking fuzz test |
| **Total** | **62,961** | **2,707,079** | **22 modules · 0 `unsafe` lines · 0 C dependencies · 0 lint warnings · 40 release tests + 20-export C11, 9-test Rust, 8-test Go & 8-test Python 3 bindings** |

### 2.2 Memory Safety & Compiler Guarantees

- **Zero `unsafe`:** Full-tree audit confirms zero `unsafe` keywords in executable code across all 11 `.blood` files (the word appears solely in comments).
- **Compile-Time Bounds Elimination:** Hot sequence decode (`dc_decode_seq_fast_leaf`, `dc_decode_seq_wide_leaf`), Huffman/FSE loops, and SA-IS induction passes are structured as call-free `@inline(never)` leaves with explicit slice clamping (`src[0..n]`) and `DECODE_SLACK = 96` / `EMIT_SLACK = 96` buffer headroom so Blood's LLVM backend proves `0` bounds-check traps inside inner loops without `unsafe`.
- **Static Allocation Budgets:** Steady-state RPC compression/decompression is statically enforced via `@budget(max_heap_allocs: 0)` (`zero_alloc_rpc_steady` in `src/stratos_tests.blood:119`).
- **Explicit Arithmetic Semantics:** Wrapping hash, bit-packing, and pointer-index arithmetic is explicitly annotated with `@overflow(wrap)`, leaving non-annotated bounds and allocation arithmetic overflow-checked.
- **Portable SIMD Without `#ifdef`:** All vectorized paths use Blood's portable `std.simd` types (`u8x16`, `u8x32`, `u8x64`, `i8x64`, `i32x16`), lowering cleanly to AVX-512 / Zen 5 (`vpdpbusd` via `u8x64.usdot`), AVX2, or Apple Silicon NEON without architecture-specific source forks.

---

## 3. Wire Formats, Transport Primitives & C11 ABI

STRATOS exposes four tightly coupled wire structures sharing one versioned specification (`STR5_VERSION = 1`, `ABI_VERSION = 1.0`):

### 3.1 `STR5` Container (Storage & Streaming)

- **32-Byte Stream Header:** Magic `"STR5"` (`0..4`), version (`4`), profile (`5`), `TxMode` (`6`), `b_log` (`7`, valid `12..=23` representing `4 KiB` to `8 MiB`), 16-bit flags (`8..10`, upper 12 bits strictly zero-checked), 16-bit header integrity hash (`10..12`, `HDR_HASH_SEED`), 32-bit `dict_id` (`12..16`), 64-bit `content_size` (`16..24`, `u64::MAX` when streaming), 64-bit `stream_id` (`24..32`).
- **16-Byte Per-Frame Header:** Compressed payload length (`u32`), uncompressed block length (`u32`), codec tag (`u8`: `0=RAW`, `1=RPC`, `2=DC_AST`, `3=ARCH_FAST`, `4=ARCH_MAX`, `5=TURBO`, `0xFF=EOS`), frame flags (`u8`), 16-bit sequence check (`seq & 0xFFFF`), optional 32-bit per-frame `frame_hash32` (`FLAG_FRAME_CHECK_32`).
- **Order-Independent Stream Digest (`FLAG_STREAM_DIGEST`):** 8-byte trailer storing $\bigoplus_{b} \text{hash64}(\text{block}_b, \text{seed} \oplus b)$, allowing lock-free atomic CAS accumulation during parallel decompression without sequential hashing bottlenecks.

### 3.2 `S5RP` Compact RPC Frame (`<=256 KiB`)

- **8-Byte Base Header:** Magic `"S5RP"` (`0..4`), flags byte (`4`: bit 0 = 32-bit payload checksum, bit 1 = 4-byte `dict_id` present, bit 2 = `RpcRatio` T1 mode; bits 3..7 strictly zero-checked), 24-bit uncompressed length (`5..8`, max `262,144` bytes).
- Executes inside a reusable ~156 KiB `RpcCtx` with zero steady-state heap allocations. Messages `>64 KiB` with a dictionary chunk cleanly into `64 KiB` dictionary-prefixed blocks.

### 3.3 `S5PK` Self-Resyncing Packets & Integrated `XOR(K,1)` / MDS `RS(K, M)` FEC

- **28-Byte Packet Header + 4-Byte Trailer Checksum:** 4-byte sync pattern (`0x53 0x35 0xA7 0x5A`), version (`4`), packet type/flags (`5`: `S5PK_FLAG_RS_MODE = 0x10`, `S5PK_FLAG_LAST = 0x20`, `S5PK_FLAG_DICT = 0x40`, `S5PK_FLAG_PARITY = 0x80` for `XOR(K,1)`, `S5PK_FLAG_RS_PARITY = 0x81` for `RS(K,M)`), 16-bit header hash (`6..8`), 32-bit `stream_id`, 32-bit `seq`, 16-bit FEC `group_id`, `fec_k` (`2..32`), `fec_idx`, `ulen`, `plen`, optional 4-byte `dict_id`, payload, and 32-bit packet hash.
- **Pure-Blood SIMD MDS Reed–Solomon `RS(K, M)` (`M = 1..=8`, `v1.4.0`):**
  - Uses a compile-time **column-normalized Cauchy matrix** over $\mathbb{F}_{2^8}$ ($p(x)=x^8+x^4+x^3+x^2+1$, `0x11D`): $C'_{p, j} = (32 + j) \cdot (p \oplus (32 + j))^{-1}$, guaranteeing every square $e \times e$ submatrix ($e \le 8$) is invertible (full MDS optimality) while **$C'_{0, j} = 1$** so parity 0 executes as pure 32-byte SIMD XOR.
  - Payload linear combinations use a 2×-unrolled 128-byte/iter portable `u8x64.swizzle` (`VPSHUFB`) nibble-table kernel (`gf256_mul_add_simd`) over `[len_le32 || raw_packet]`, recovering both exact lengths and exact packet bytes for **any `1..=M` missing packets** (including burst drops, trailing singletons, and even all-data-dropped `RS(4,4)`).
  - Measured on 64 KiB (`8 × 8 KiB`, `RS(8,2)`): **0.002 ms** parity generation (`M=2`), **0.024 ms** 2-packet burst recovery + full decode, inside **148.0 KiB Enc / 168.6 KiB Dec** streaming RAM (`<< 256 KiB`). `M=1` preserves legacy `S5PK_FLAG_PARITY` wire compatibility verbatim.
- **Zero Silent Loss & Duplicate-Free Streaming:**
  - `S5PK_FLAG_LAST` commits the final packet of a message so terminal truncation is always rejected (`Truncated` one-shot / `NeedMoreInput` streaming).
  - Trailing partial groups—including single-packet tails—emit trailing parity packets (`XOR(1,1)` or `RS(1,M)`), enabling recovery of any terminal loss.
  - Streaming `DStream` drains all trailing parity packets after an intact or recovered final packet before returning `StreamEnd`, preventing duplicate message delivery on stream reuse while never stalling when a redundant trailing parity itself was dropped.
  - `DStream.resync()` scans byte-by-byte for valid `S5PK` sync + version + 16-bit header hash to recover mid-stream after burst corruption.

### 3.4 `STSK` `O(1)` Random-Access Seek Index

- Appended after the `STR5` stream digest when `FLAG_WRITE_SEEK_TBL` is set: 8-byte header (`"STSK"` + `n_frames: u32`), `n_frames × 12`-byte entries (`comp_size: u32`, `uncomp_size: u32`, `flags: u32`), and a **32-byte `"S5SK"` locator footer** containing total table size, total uncompressed bytes, frame count, uniform block size (`ublk`), frames start offset, and a 32-bit footer checksum.
- **Complete Frame-Boundary Integrity:** Both one-shot and streaming validators maintain a running `Hash64Stream` over every actual `(STR5_FRAME_HDR + clen, ulen)` pair (`actual_dir_h`) and verify exact equality against `stsk_dir_h` hashed from the `STSK` entries, plus uniform-block consistency and footer checksum — preventing forged or shifted-boundary seek tables even when checksums are recomputed. Supports `>65,536` frames cleanly.
- **Measured Latency:** On the 212 MB Silesia archive (`203` frames), index load takes **0.007 ms** and a 4 KiB random-access seek + decode takes **0.718 ms p50** (byte-exact verified).

### 3.5 Persistent Raw-Prefix Dictionaries & Adaptive Link Selector

- **`Dict.train(samples, max_bytes)`:** Extracts and frequency-ranks 32-byte substrings across sample payloads (up to `64 KiB`), placing the **hottest chunks at the tail** of the prefix dictionary so LZ matches against them emit minimal offsets. Identified by a non-zero 32-bit `dict_id` enforced fail-closed (`MissingDict` / `DictMismatch`). Improves 4 KiB NDJSON compression from `55.21%` → **`65.63%` (+10.42 pp)**.
- **`select_params(LinkHint, sample)`:** Automatically selects `Profile`, `TxMode`, block size, and `fec_group_k` from link bandwidth (`link_mbps`), latency budget (`latency_budget_us`), packet loss (`loss_rate_ppm`), payload size, and a quick sample probe (`is_block_incompressible` + stride detection).

### 3.6 C11 `@export` Shared Library ABI (v1.1 — 13 Zero-`unsafe` Exports)

Blood generates a strict `-std=c11 -Wall -Wextra -Werror` compliant `stratos.h` (with compile-time `_Static_assert` layout checks) directly from `@export` declarations in `src/container.blood`, verified end-to-end by [`tests/c11_blood_abi_smoke.c`](../tests/c11_blood_abi_smoke.c):

| Exported Symbol | Semantics |
|---|---|
| `stratos_abi_version` | Packed `(1 << 16) | 1` (`ABI_VERSION = 1.1`, backward-compatible superset of `1.0`) |
| `stratos_compress_bound` / `stratos_compress_bound_ex` | Exact worst-case buffer size (incl. custom `block_size` & `RS(fec_k, fec_m)` FEC) |
| `stratos_compress_buf` / `stratos_compress_ex` | One-shot compression with optional prefix dict `(NULL, 0)` for none, custom block size & `RS(K, M)` FEC |
| `stratos_decompress_buf` / `stratos_decompress_ex` | Auto-detects `STR5`/`S5RP`/`S5PK` with optional fail-closed dictionary verification |
| `stratos_inspect_frame` | Fills `stratos_FrameInfoC` metadata without decompressing |
| `stratos_seek_read_buf` | `O(1)` `STSK` seek-index load + random-access range read from an archive buffer |
| `stratos_dict_train` | FASTCOVER-class prefix dictionary training from concatenated sample buffers |
| `stratos_select_params` | Adaptive link/latency/loss/data-probe parameter selector (`stratos_LinkHintC` → `stratos_SelectedParamsC`) |
| `stratos_rs_wide_encode` / `stratos_rs_wide_reconstruct` | Wide-stripe LCH-FFT + FWHT `RS(K, M)` (`K + M <= 256`) multi-threaded erasure encoder & in-place decoder |

---

## 4. Core Algorithmic Engines

### 4.1 Entropy Coding (`src/entropy.blood`)

- **4-Stream 11-Bit Huffman:** Canonical length-limited codes (`<=11` bits) with 4 interleaved bitstreams for ILP. `v1.3.0` packs code/length pairs into a single `u32` LUT entry with 4-byte unaligned loads in `huf_encode_1stream` and removes the `+16`-byte repeat-table bias in `huf_encode_with_counts`.
- **3-Stream FSE / tANS:** Separate normalized state tables for literal lengths (`LL_MAXSYM = 35`), match lengths (`ML_MAXSYM = 52`), and offset codes (`OF_MAXSYM = 25`, supporting offsets up to `4 MiB - 1`). Uses exact `log2_q8` table selection (`choose_fse_table`) and `fse_of_log = 9` in `HIGH` mode.
- **4-Stream 10-Bit FSE10:** General byte-alphabet 10-bit tANS coder used where 11-bit Huffman loses to fractional-bit symbol probabilities (e.g., low-entropy `STRD_V2` residual columns and `MED16_V2` streams).

### 4.2 Unified LZ Engine (`src/lz.blood`)

- **Register-Level Hash Collision Rejection:** Every `u32` hash slot packs a 24-bit epoch-shifted position (`POS_MASK_24`, `TAG_EPOCH_MAX = 0x00FC_0000`) plus an **8-bit hash fingerprint tag** in bits `24..31`, rejecting ~99.6% of false candidates in registers before touching L2/L3 cache.
- **64-Bit Packed Sequence & 1-Refill Fast Path:** `pack_seq` packs `(ll:18 | ml:18 | of_val:22 | of_code:5)` into a single `u64`. Decode table entries pack `(base:32 | add_bits:8 | nb_bits:8 | new_state:15 | long_flag:1)` so `(e_ll | e_ml | e_of) as i64 >= 0` guarantees a single 64-bit bit-buffer refill covers all 3 FSE updates + extra bits on >99.9% of sequences.
- **Call-Free Zero-Trap Decode Leaves (`v1.3.0`):** `dc_decode_seq_fast_leaf` (`<=2 MiB`, preserving peak throughput for `FAST`/`BALANCED`/`RPC`) and `dc_decode_seq_wide_leaf` (`>2 MiB` up to `4 MiB` for `HIGH`) eliminate nested calls and prove `0` loop bounds traps via `DECODE_SLACK = 96` and `u8x16.swizzle` overlap match copies, boosting 1T Silesia `fast` decode by **+12.9%** (`1,344 → 1,518 MB/s`).
- **`STR5-HIGH` 4 MiB Binary Search Tree Optimal DP (`v1.3.0`):**
  - One-shot `HIGH` blocks (`span > 700_000`, default `4 MiB`) run a clean-room 4 MiB **Binary Search Tree (`bt_find_and_insert`)** alongside `h3`/`hash4` match finding. Comparisons run against the full block `src_full[0..full_n]` while emitted match lengths clamp to `sb_end - p`, splicing subtrees only at `l >= 256 || p + l >= full_n` so cross-subblock LCP invariants remain exact.
  - Sub-block 0 executes a **2-pass exact cost refinement** via an $O(1)$ reserved epoch bump, feeding true literal-Huffman bit costs (`prev_huf.len[b] * 256`) and exact FSE sequence costs into the backward/forward DP with `step_cap = 36` plus long-match checkpoints `[40, 44, 48, 56, 64, 80, 96, 128]`.
  - Streaming `CStream HIGH` uses `512 KiB` blocks on the compact hash-chain path to remain strictly under the `4.00 MiB` RAM cap (**3.98 MiB** measured).

### 4.3 Zero-Schema Portable SIMD AST (`src/ast.blood`)

Without schemas or user flags, every datacenter and archival block passes through an ultra-lightweight classifier:

1. **Incompressible / ZIP Bypass:** Computes second-order collision sum $S_2 = \sum_c n_c (n_c - 1)$ across 4 sample slices (`is_block_incompressible`) or 8 slices (`is_block_incompressible_arch` for archival blocks) plus fast 4-byte repeat & lag-SAD checks (`sad_lag_bytes` using `u8x64.usdot`). Flat blocks short-circuit to `CODEC_RAW` with zero expansion (`40.69 GB/s C / 38.26 GB/s D` on random data; `15.37 GB/s C / 22.19 GB/s D` on ZIP archives).
2. **`STRD_V2` Fixed-Stride Telemetry Transform (Strides `2..64`):**
   - Uses 4-quarter `u8x64.usdot` SAD autocorrelation + constant-row validation to identify fixed-width binary structs automatically.
   - `v1.3.0` introduces an in-register **48-ZMM `strd_fused_encode_s32`** kernel (computing `const_mask` for free during transpose and specializing `!has_d2`), a zero-copy L2-hot **`strd_fused_decode_s32_direct`** inverse kernel, adaptive row sampling (`s_rows = 2048` for `rows <= 2048 || rows > 32768`, `512` for 1 MiB blocks), an `h1 <= 32` second-order delta gate, and sample-first zero-histogram sparse detection.
   - Delivers **22.43 GB/s C / 29.78 GB/s D** on 64 MB 32-byte telemetry (**+16.4% C / +12.1% D** vs. `v1.2.0`; **1T +34.0% C** to `2,638 MB/s`) with **7.03%** auto-detection overhead vs. a hardcoded oracle (`-1.52%` on 1 GiB telemetry).
3. **`MED16_V2` 16-Bit Raster Transform:** Dual-slice coarse-to-fine width detection with sub-harmonic verification, 4-strip lockstep ILP MED predictor/reconstructor (`med16_v2_reconstruct_4strip_leaf`), and 8-bucket ZigZag entropy coding (`mr`: **78.29%** @ `5.19 GB/s D` fast, **79.72%** archival; `x-ray`: **55.28%** fast, **55.50%** archival; `ood5`: **65.92%** archival).
4. **`BijE8E9` Bijective x86/x86-64 Filter:** Portable `u8x64` SIMD scan for `0xE8`/`0xE9` CALL/JMP opcodes with 25-bit bijective target conversion (zero escape overhead, zero out-of-range corruption) gated by a target-concentration detector so non-executable data is never touched. Chains cleanly with adaptive LZP (`ARCH_TF_BCJ_LZP`) to hit **72.66%** on Windows DLLs (`ood1`, `+3.41 pp` over `libbsc`) and **64.43%** on `ooffice` (`+5.97 pp` over `libbsc`).

### 4.4 Pure-Blood 8 MiB SA-IS BWT & `QLFC-v7+` Archival Engine (`src/bwt.blood`, `src/archival.blood`)

- **In-Place $O(n)$ SA-IS BWT (`<=8 MiB`):**
  - Eliminates `libsais` completely. Uses a single `histogram256` per block and an L2-hot 512 KiB `t_bits` array instead of multi-MB auxiliary tables.
  - For `n <= 4 MiB`, packs `prev_c = src[j - 1]` into bits `22..29` of every `sa[i]` slot (`SA_POS_MASK = 0x003F_FFFF`), breaking the serial `src[j] → bkt[c] → sa[pos]` cache-miss chain and removing 4M random `src[su - 1]` loads in final BWT output.
  - For `4 MiB < n <= 8 MiB` (`v1.3.0`), `sais_seed_lms_u8_big` / `sais_induce_u8_lms_big` / `sais_induce_u8_final_bwt_big` use 23-bit positions (`SA_POS_MASK_23 = 0x007F_FFFF`) with 1-bit tags (`SA_TAG_S`) while keeping `<=4 MiB` untouched.
  - Default one-shot `ARCH-MAX` selects `4 MiB` blocks for inputs `<=8 MiB` (preserving multi-core parallelism and optimal `xml 93.00%`) and **`8 MiB` blocks for inputs `>8 MiB`**.
- **Parallel 3-Pass Tiled LF & Zero-Tail Anchored InvBWT:** Emits one anchor every `ARCH_ANCHOR_R = 32_768` bytes (`256` anchors per `8 MiB` block), enabling parallel 3-pass tiled LF scatter and 8-way interleaved inverse BWT with zero sequential tail.
- **`ARCH-FAST`:** 32-tile parallel Sticky-M1FF + 10-bit L1D-hot LUT rANS (`2.30 GB/s` Silesia D, `2.65 GB/s` NDJSON D, `5.59 GB/s` telemetry D).
- **`ARCH-MAX` (`QLFC-v7+`):**
  - Clean-room quantized local frequency coding (`QLFC`) split into **16 parallel tiles** for `>4 MiB` blocks (`8` tiles `>=2.5 MiB`, `4` tiles `>=256 KiB`) with L1D-hot per-tile models (~290 KiB each, 0 extra heap overhead for `v7+` upgrades).
  - Binary carryless 32-bit range coder using compile-time fixed-point integer `STRETCH`/`SQUASH` logit tables (zero `libm`), **2-input logit mixing**, **32-bin interpolated single-cache-line `sse_eval_fast`**, `KT_SH_FP` (`sh=5`), and refined exponent/mantissa contexts (`FP_R_EXP2_P4`, `FP_R_MANT2_P4`, `FP_R_MANT_LO_SYM`).
  - **Adaptive LZP (`arch_lzp_select`):** Runs `min_len=64` first; if shrinkage `>=10%`, probes `min_len=128`; disables LZP when `saved128 >= 25% && avg < 512 B` (preventing short-tag BWT fragmentation on XML, yielding `xml 93.00%`), keeps `min_len=128` when `saved128 >= 5%` (`nci 95.98%`, `samba 81.61%`), otherwise retains `min_len=64`. Decoding uses the 6× faster rolling-hash `arch_lzp_decode_leaf`.
  - **Archival Stride Path (`ARCH_TF_STRIDE`):** Detects structured columns before BWT and encodes per-column deltas with Order-0 Huffman (`telemetry 82.52% @ 2.27 GB/s D`, `sao 37.11% @ 256 MB/s D`).

---

## 5. Memory Architecture & Verified Ceilings

STRATOS enforces strict, explicitly accounted memory ceilings across both streaming (`CStream`/`DStream`) and parallel one-shot execution:

| Mode / Path | Block Size | Measured / Proven Peak RAM | Public Ceiling | Architectural Mechanism |
|---|---:|---:|---:|---|
| `CStream` / `DStream` `RPC` (+ `XOR(8,1)` FEC) | `<=64 KiB` (`8 KiB` FEC) | **0.20 MiB** Enc / **0.17 MiB** Dec | **`< 0.25 MiB` (256 KiB)** | Compact `RpcCtx` + bounded in-place FEC parity accumulator |
| `CStream` / `DStream` `FAST` | `1 MiB` | **2.84 MiB** Enc / **0.90 MiB** Dec | `< 4.00 MiB` | Single reusable `WorkerEnc` / `WorkerDec` |
| `CStream` / `DStream` `HIGH` | `512 KiB` (stream) | **3.98 MiB** Enc / **0.90 MiB** Dec | **`< 4.00 MiB`** | `effective_block_size` caps `CStream HIGH` at `512 KiB` (hash-chain DP); one-shot `HIGH` uses `4 MiB` BT4 |
| `CStream` / `DStream` `ARCHIVAL_MAX` | `4 MiB` (stream) | **10.53 MiB** Enc / **3.54 MiB** Dec | `< 16.00 MiB` | Single archival workspace; `4 MiB` cap in streaming mode |
| One-Shot `ARCH-MAX` (`8 MiB` blocks, 32T) | `8 MiB` | **<= 98.8 MiB** receiver | **`<= 128 MiB`** | `6 × 8.25 MiB` ent (`49.5`) + `32 × 0.29 MiB` `QlfcModel` (`9.3`) + `1 × 40.0 MiB` BWT (`40.0`) = **`98.8 MiB`**; dynamic `wave_cap <= max_ent_w + req_t/2` |
| One-Shot `ARCH-MAX` (`4 MiB` blocks, 32T) | `4 MiB` | **<= 100.3 MiB** receiver | **`<= 128 MiB`** | `12 × 4.25 MiB` ent + `32 × 0.29 MiB` `QlfcModel` + `2 × 20.0 MiB` BWT = **`100.3 MiB`** |
| One-Shot `ARCH-FAST` (`4 MiB` blocks, 32T) | `4 MiB` | **<= 97.6 MiB** receiver | **`<= 128 MiB`** | `4` disjoint lanes: `4 × 4.4 MiB` ent + `4 × 20.0 MiB` BWT = **`97.6 MiB`** |
| 1,000,000-Frame Archive Directory | Any | **$O(1)$ (`64 × FrameRef` stack array)** | **`<= 128 MiB`** | Wave-bounded 64-entry fixed stack directory prevents unbounded `Vec<FrameRef>` growth |

In addition, uniform non-archival multi-frame `STR5` inputs (`total_frames <= 4096`) take a **zero-copy `par_for_chunks_mut`** path directly into the caller's destination buffer, with a mutex-free `CODEC_RAW` fast path for incompressible blocks.

---

## 6. Empirical Evaluation (`v1.10.0`)

**Methodology:** All STRATOS `v1.10.0` figures were captured on an idle AMD Ryzen 9 9950X3D (32T) using `stratos.exe` built with Blood `v0.0.25` (`BLOOD_CPU=native`, `--release --opt 3 --lto full`). Every measurement is the **median of 5 iterations (Med-5)** with **every-run byte-exact verification (`YES`)** against the original input. Native C competitors (`LZ4`, `Zstd -1..-19`, `libbsc BWT/ST6+QLFC`, `C-Blosc2 3.10.1`) were measured on the same machine under identical Med-5 byte-exact verification.

### 6.1 Regime 1 — 1T RPC, Ultra-Fast Compact 4 KiB `smode=5`, FASTCOVER Dicts & MDS `RS(8,2)` FEC (`S5RP` / `S5PK`, `<256 KiB` RAM)

| Workload | Profile | Size | Red% | 1T Compress (MB/s) | Comp p50 / p99 | 1T Decompress (MB/s) | Dec p50 / p99 |
|---|---|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | `rpc` (T0) | 4 KiB | 42.28% | 574.3 | `0.007 / 0.042 ms` | **3,464.1** | `0.001 / 0.012 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 4 KiB | **58.91%** | 115.0 | `0.036 / 0.060 ms` | **724.7** (`7.66×`!) | **`0.005 / 0.013 ms`** |
| `silesia.bin` | `rpc-ratio` (T1) | 16 KiB | **61.61%** | 207.5 | `0.084 / 0.146 ms` | **1,247.1** | `0.013 / 0.068 ms` |
| `silesia.bin` | `rpc` (T0) | 64 KiB | **52.10%** *(vs `LZ4` 51.82%)* | 633.3 | `0.117 / 0.230 ms` | **4,269.2** | `0.015 / 0.075 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 64 KiB | **65.42%** *(vs `Zstd -1` 63.87%)* | 212.3 | `0.322 / 0.618 ms` | **1,538.9** | `0.044 / 0.094 ms` |
| `silesia.bin` | `rpc` (T0) | 256 KiB | 53.69% | 735.3 | `0.389 / 0.575 ms` | **4,848.9** | `0.059 / 0.090 ms` |
| `silesia.bin` | `rpc-ratio` (T1) | 256 KiB | **66.80%** | 212.5 | `1.332 / 2.670 ms` | **1,639.9** | `0.178 / 0.304 ms` |
| `ndjson_logs` | `rpc` (T0) / `rpc-ratio` (T1) | 4 KiB | 55.34% / **70.21%** | 841.2 / 167.4 | `0.005 / 0.023 ms` p50 | **5,341.7** / **1,297.4** (`8.58×`!) | **`0.001 / 0.003 ms`** p50 |
| `ndjson_logs` | `rpc` (T0) | 64 KiB | 71.95% | 891.6 | `0.072 / 0.096 ms` | **6,298.2** | **`0.010 / 0.023 ms`** |
| `ndjson_logs` | `rpc-ratio` (T1) | 64 KiB | **82.55%** | 330.2 | `0.176 / 0.269 ms` | **2,297.7** | `0.025 / 0.046 ms` |
| `real_source_code` | `rpc-ratio` (T1) | 64 KiB | **77.30%** | 286.6 | `0.215 / 0.322 ms` | **1,825.5** | `0.035 / 0.049 ms` |
| `binary_telemetry` | `rpc` / `rpc-ratio` | 64 KiB | **79.12%** | **745.6** | `0.086 / 0.118 ms` | **4,645.6** | `0.014 / 0.020 ms` |

- **FASTCOVER 30 KiB Trained Dictionary (`S5RP`, 4 KiB NDJSON, `dict_id=3361399077`):** `T0` `55.21% → 72.74%` (**+17.53 pp**, `422.9 C / 2,611.0 D MB/s`); `T1` (with zero-copy cached `dict_huf_dt` + `smode = 5`) `70.17% →` **`81.66%` (`5.45×`, `+0.62 pp` over `v1.13`!)** (`132.0 C / 938.9 D MB/s` [`3.89×` faster!], `EXACT=YES`).
- **SIMD MDS `RS(8,2)` FEC (`S5PK`, 64 KiB = `8 × 8 KiB` + 2 parities):** Parity encode **0.002 ms** (`M=2`), 2-packet burst recovery + full decode **0.023 ms**, streaming peak RAM **148.7 KiB Enc / 169.3 KiB Dec** (`<< 256 KiB`, `EXACT=YES`).
- **Wide-Stripe High-Rate LCH-FFT + FWHT `RS(K, M)` (`29_blood_v1_14_all.txt`, Pure-Blood SIMD, `EXACT=YES`):**
  - `RS(240, 16)` (15 MiB, LCH-FFT): **57.74 GB/s** Encode (`0.27 ms`) · **34.58 GB/s** 16-Drop Recovery (`0.45 ms`)
  - `RS(224, 32)` (14 MiB, LCH-FFT): **35.27 GB/s** Encode (`0.42 ms`) · **119.94 GB/s** 1-Drop XOR (`0.12 ms`) · **23.28 GB/s** 32-Drop Recovery (`0.63 ms`)
  - `RS(192, 64)` (12 MiB, FWHT `arXiv:2611.39008` + LCH-FFT): **29.32 GB/s** Encode (`0.43 ms`) · **12.23 GB/s** 64-Drop Recovery (`1.03 ms`)

### 6.2 Regime 2 & 3 — Datacenter (`STR5`) & Structured Telemetry (32T)

| Corpus | Codec / Profile | Red% (Ratio) | Compress (MB/s) | Decompress (MB/s) | Key Comparison |
|---|---|---:|---:|---:|---|
| `silesia.bin` (212 MB) | **STRATOS `turbo`** | **52.89%** (2.12×) | **14,414.6** | **28,646.5** | **3-way sweep over `LZ4`** (`52.59%`, `13.33 C / 26.91 D`) + beats `Zstd -3` D (`1T D = 4,735.9 MB/s`) |
| `silesia.bin` (212 MB) | **STRATOS `fast`** | **68.53%** (3.18×) | **7,490.1** | **28,210.3** | **5-axis sweep over `Zstd -3`** (`28.31` raw roofline = **74.0% DDR5!**; `1T 2,337`, `16T 21,895`; `16M` **`3.14 / 0.96 ms`**!) |
| `silesia.bin` (212 MB) | **STRATOS `balanced`** | **71.42%** (3.50×) | **2,472.6** | **26,652.2** | Beats `Zstd -12` (`71.00%`, `848 C`) by **+0.42 pp** at **2.92× C speed** |
| `silesia.bin` (212 MB) | **STRATOS `high`** | **74.36%** (3.90×) | **144.3** | **24,627.7** | Beats `Zstd -19` (`73.01%`, `126 C`) by **+1.35 pp** & **+14.2% C** at **24.63 GB/s D** |
| `enwik8` (100 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **45.35% / 61.88% / 65.46% / 69.79%** | **10,631** / **5,680** / 1,947 / 98.3 | **33,131** / **29,797** / 24,844 / 16,922 | `turbo` sweeps `LZ4` 3-way; `fast` beats `Zstd -3` D (`+22%`); `high` `+0.72 pp` over `Zstd -19` |
| `real_source_code` (41 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **66.76% / 78.06% / 80.82% / 83.89%** | **14,450** / **7,334** / 2,210 / 88.9 | **45,896** / **32,792** / 27,064 / 19,022 | `turbo` **45.90 GB/s D**; `fast` **32.79 GB/s D** (`+42% > Zstd -3`); `high` `+0.19 pp` & `+5% C` over `Zstd -19` |
| `ndjson_logs` (68 MB) | **STRATOS `turbo` / `fast` / `bal` / `high`** | **73.52% / 83.58% / 85.24% / 88.28%** | **21,795** / **11,815** / 3,853 / 122.3 | **47,172** / **41,443** / 36,587 / **32,092** | `fast` hits **44.91 GB/s raw**; `high` `+37% C` vs `Zstd -19` |
| `binary_telemetry` (64 MB) | **STRATOS `turbo`** *(zero schema!)* | **79.68%** (4.92×) | **36,977.1** | **41,729.2** | **3-way sweep over schema-known `C-Blosc2`** (`78.66% @ 31.34 C / 35.53 D`) with ZERO schema! |
| `binary_telemetry` (64 MB) | **STRATOS `fast`** *(zero schema)* | **81.07%** (5.28×) | **27,490.2** | **37,713.6** | **+22.07 pp** over `Zstd -19`, **+2.41 pp** over `Blosc2`; **`1T = 3,120 / 7,245 MB/s`**! |
| `telemetry_1gib` (1 GiB) | **STRATOS `turbo` / `fast`** *(zero schema)* | **80.90% / 81.95%** | **26,304 / 25,218** | **29,771 / 27,951** | `fast` auto overhead **`-2.74%`** (within noise of oracle) |
| `ood3_struct24` / `ood4_struct44` | **STRATOS `fast`** | **85.70% / 91.88%** | 9,709 / 14,293 | 23,928 / 26,908 | Unseen strides (`24B`, `44B`) auto-detected with zero configuration |
| `random_incompressible` (16 MB) | **STRATOS `fast`** | **0.00%** (1.00×) | **43,565.9** *(roofline **46.51 GB/s**)* | **44,466.5** | **3.62× C / 2.52× D** faster than `LZ4` (`12.04 / 17.67 GB/s`) |
| `ood6_zip_archives` (104.6 MB) | **STRATOS `fast`** | 0.03% | **18,588.7** | **24,461.3** | Instant high-entropy passthrough |

<p align="center">
  <img src="../assets/charts/high_vs_zstd19.png" alt="STRATOS high vs Zstd -19 across all 4 standard benchmarks" width="100%" />
</p>

<p align="center">
  <img src="../assets/charts/telemetry_and_bypass.png" alt="Auto-Detected Binary Telemetry and Incompressible Data Bypass" width="100%" />
</p>

### 6.3 Regime 4 — Archival Suite & 18-Domain SOTA Matrix (32T, `<=105 MiB` Receiver RAM)

#### Suite 4 Core Corpora (`STRATOS v1.10.0` vs. Native C `libbsc BWT+QLFC` & `ST6+QLFC`, 4 MiB)

| Corpus | `ARCH-FAST` (R / C / D) | `ARCH-MAX` (R / C / D) | `libbsc BWT` (R / C / D) | `libbsc ST6` (R / C / D) | `ARCH-MAX` vs. `libbsc BWT` |
|---|---|---|---|---|---|
| `silesia.bin` (212 MB) | **76.10%** · 399 / **2,449** | **77.82%** · 270 / **587** | 77.09% · 308 / 424 | 77.11% · 307 / 299 | **+0.73 pp** · **1.39× D** (`1.97×` vs `ST6`) |
| `enwik8` (100 MB) | **73.32%** · 266 / **2,601** | **76.04%** · 108 / **466** | 75.51% · 292 / 431 | 75.27% · 319 / 207 | **+0.53 pp** · **1.08× D** (`2.25×` vs `ST6`) |
| `real_source_code` (41 MB) | **84.25%** · 189 / **2,778** | **85.73%** · 101 / **676** | 85.67% · 225 / 318 | 85.54% · 248 / 182 | **+0.06 pp** · **2.12× D** (`3.71×` vs `ST6`) |
| `ndjson_logs` (68 MB) | **90.59%** · 222 / **2,718** | **91.34%** · 97 / **638** | 91.22% · 276 / 592 | 91.19% · 483 / 383 | **+0.12 pp** · **1.08× D** (`1.67×` vs `ST6`) |
| `binary_telemetry` (64 MB) | **82.37%** · 1,888 / **6,664** | **82.52%** · 1,012 / **2,763** | 57.38% · 147 / 184 | 62.54% · 136 / 121 | **+25.14 pp** · **15.02× D** (`22.8×` vs `ST6`) |

#### 18-Domain Real-World SOTA Matrix (`STRATOS arch-max` vs. `libbsc BWT` & `Zstd -19` — 18/18 100% Sweep!)

| Domain (Size) | `STRATOS fast` (R / C / D) | `STRATOS arch-max` (R / C / D) | `libbsc BWT` (R / C / D) | `Zstd -19` (R%) | `arch-max` vs. `libbsc` |
|---|---|---|---|---:|---|
| `sao` StarCat (7.3 MB) | 36.03% · 2,246 / 8,881 | **37.12%** · 111 / **201** | 35.51% · 29 / 24 | 30.70% | **+1.61 pp · 8.38× D** |
| `mr` 16b MRI (10.0 MB) | 73.26% · 6,704 / **18,151** | **80.49%** · 621 / **722** | 77.42% · 57 / 72 | 67.48% | **+3.07 pp · 10.02× D** |
| `x-ray` 16b XR (8.5 MB) | 55.06% · 2,848 / **11,912** | **58.02%** · 341 / **372** | 55.18% · 27 / 36 | 37.24% | **+2.84 pp · 10.34× D** |
| `ood5` 16b SciImg (31.7 MB) | 54.30% · 9,620 / **25,304** | **68.21%** · 843 / **888** | 50.85% · 81 / 88 | 20.28% | **+17.36 pp · 10.09× D** |
| `ood1` WinDLL (34.5 MB) | 62.28% · 5,327 / **25,440** | **72.78%** · 82 / **389** | 69.25% · 126 / 139 | 68.17% | **+3.53 pp · 2.80× D** |
| `mozilla` Alpha EXE (51.2 MB) | 60.26% · 6,041 / **26,488** | **68.61%** · 95 / **347** | 68.50% · 122 / 124 | 68.82% | **+0.11 pp · 2.80× D** |
| `ooffice` DLL (6.2 MB) | 50.83% · 2,014 / **10,149** | **64.45%** · 29 / **119** | 58.46% · 27 / 29 | 56.24% | **+5.99 pp · 4.10× D** |
| `osdb` MySQL (10.1 MB) | 64.15% · 4,394 / **18,107** | **77.00%** · 34 / **216** | 76.71% · 62 / 70 | 67.21% | **+0.29 pp · 3.08× D** |
| `nci` ChemDB (33.6 MB) | 89.84% · 12,987 / **41,594** | **95.98%** · 111 / **869** | 95.72% · 321 / 623 | 94.00% | **+0.26 pp · 1.39× D** |
| `xml` XML (5.3 MB) | 85.74% · 2,998 / **14,179** | **93.00%** · 49 / **415** | 92.77% · 94 / 144 | 90.92% | **+0.23 pp · 2.88× D** |
| `samba` C Src (21.6 MB) | 74.70% · 6,788 / **23,772** | **81.64%** · 76 / **278** | 81.43% · 103 / 114 | 79.80% | **+0.21 pp · 2.44× D** |
| `ood2` C++ Src (16.9 MB) | 85.99% · 8,474 / **24,246** | **91.48%** · 64 / **509** | 91.39% · 159 / 213 | 90.29% | **+0.09 pp · 2.39× D** |
| `dickens` Novel (10.2 MB) | 61.21% · 3,271 / 11,390 | **77.09%** · 33 / **183** | 76.91% · 54 / 77 | 69.01% | **+0.18 pp · 2.38× D** |
| `webster` Dict (41.5 MB) | 68.63% · 5,347 / **26,136** | **82.92%** · 73 / **643** | 82.50% · 183 / 275 | 75.87% | **+0.42 pp · 2.34× D** |
| `telemetry` 32B (64.0 MB) | 81.07% · 23,342 / **36,561** | **82.52%** · 1,024 / **2,748** | 57.38% · 146 / 185 | 59.00% | **+25.14 pp · 14.85× D** |
| `ood4` 44B (33.6 MB) | 91.88% · 13,262 / 24,398 | **92.98%** · 329 / **658** | 84.23% · 163 / 214 | 82.75% | **+8.75 pp · 3.07× D** |
| `ndjson` Logs (67.9 MB) | 83.58% · 10,923 / **42,077** | **91.34%** · 99 / **637** | 91.22% · 280 / 594 | 88.27% | **+0.12 pp · 1.07× D** |
| `ood6` ZIPs (104.6 MB) | 0.02% · 14,486 / 23,865 | -0.00% · **17,764 / 16,470** *(arch-fast **19.19 GB/s**)* | 0.14% · 158 / 157 | 0.21% | **112× C / 105× D** (bypass) |

<p align="center">
  <img src="../assets/charts/archival_domains.png" alt="Archival Mode Across 18 Real-World File Types: STRATOS arch-max vs libbsc BWT" width="100%" />
</p>

### 6.3B Suite 7 — Zero-Schema Scientific Float Tensors (`FLT_AST`) & Lossless PCM Audio (`PCM_AST`) (32 MiB, 32T, `v1.13.0`)

| Dataset (32 MiB) | `STRATOS fast` (R / C / D) | `STRATOS high` / `arch-max` | Native `LZ4` (32T) | Native `Zstd -19` (32T) | Official `libbsc -b4` | Dedicated `FLAC -8` |
|---|---|---|---|---|---|---|
| `sci_f32_field.bin` | **58.57%** · **10.28 / 21.52 GB/s** (`turbo` **22.06 D**) | **58.57%** · **10.32 / 20.18 GB/s** | -0.39% (`19.5 / 17.4 GB/s`) | 8.36% (`117M / 11.6G`) | 11.65% (`74M / 104M`) | n/a |
| `ml_f32_weights.bin` | **27.23%** · **9.91 / 24.43 GB/s** (`turbo` **28.82 D**) | **27.23%** · **10.19 / 23.05 GB/s** | 4.78% (`13.1 / 17.8 GB/s`) | 16.54% (`90M / 11.8G`) | 20.77% (`84M / 114M`) | n/a |
| `sci_f64_traj.bin` | **66.33%** · **8.21 / 16.80 GB/s** (`turbo` **23.16 D**) | **66.33%** · **8.32 / 17.17 GB/s** | 1.82% (`15.2 / 17.9 GB/s`) | 42.85% (`62M / 5.9G`) | 44.87% (`87M / 149M`) | n/a |
| `audio_16b_stereo.wav` | **45.64%** · **1,175 / 6,570 MB/s** (`9.4× FLAC D!`) | **46.58%** · **656 / 5,883 MB/s** (`+0.73 pp > FLAC -8!`) | -0.39% (`46.1 / 35.5 GB/s`) | 5.50% (`115M / 15.0G`) | 12.18% (`45M / 102M`) | 45.85% (`85.5 / 701.2 MB/s`) |
| `audio_24b_stereo.wav` | **37.52%** · **1,692 / 9,551 MB/s** (`15.9× FLAC D!`) | **38.42%** (`high` **38.41% @ 938 / 7,816 MB/s**, `+0.30 pp > FLAC -8!`) | -0.39% (`55.4 / 28.8 GB/s`) | 2.22% (`125M / 17.2G`) | 2.37% (`67M / 100M`) | 38.12% (`122.0 / 602.5 MB/s`) |

<p align="center">
  <img src="../assets/charts/scientific_and_audio.png" alt="Zero-Schema Scientific Float Tensors and Lossless PCM Audio: STRATOS v1.15.0 vs FLAC -8, libbsc, Zstd, and LZ4" width="100%" />
</p>

### 6.3C Suite 8 — Zero-Schema Columnar Text (`COL_TEXT_AST` — NDJSON & CSV/TSV, 32T, `v1.16.0`)

| Dataset | `STRATOS fast` (R / C / D) | `STRATOS arch-max` (R / C / D) | Native `LZ4` (32T) | Native `Zstd -3` (32T) | Native `Zstd -19` (32T) | Official `libbsc -b4` |
|---|---|---|---|---|---|---|
| `ndjson_logs.jsonl` (67.9 MB) | **92.16%** (`12.76×`) · **8.37–9.29 / 39.87–40.43 GB/s** | **92.16%** · **9.10 / 25.42–40.53 GB/s** | 72.37% (`17.6 / 23.8 GB/s`) | 84.42% (`10.2 / 35.0 GB/s`) | 88.27% (`89M / 33.3 GB/s`) | 91.22% (`280M / 594M`) |
| `k8s_mixed_logs.jsonl` (32 MiB 4-Schema) | **92.66%** (`13.62×`) · **8.28 / 28.91 GB/s** (`turbo` **55.05 D**) | **92.66%** · **6.33 / 21.36 GB/s** | 72.16% (`14.9 / 23.6 GB/s`) | 82.58% (`7.1 / 20.4 GB/s`) | 88.64% (`50M / 17.6 GB/s`) | 90.35% (`413M / 736M`) |
| `ecommerce_orders.csv` (32 MiB CRLF CSV) | **84.82%** (`6.59×`) · **4.97 / 18.15 GB/s** (`turbo` **46.65 D**) | **84.82%** · **3.25 / 13.89 GB/s** | 57.61% (`14.5 / 20.7 GB/s`) | 73.92% (`5.3 / 18.3 GB/s`) | 79.03% (`58M / 14.9 GB/s`) | 83.30% (`296M / 469M`) |

<p align="center">
  <img src="../assets/charts/columnar_text.png" alt="Zero-Schema Columnar Text AST (COL_TEXT_AST): STRATOS v1.16.0 vs libbsc, Zstd -19, Zstd -3, and LZ4" width="100%" />
</p>

### 6.4 Hardware Memory-Bandwidth Roofline & Empirical Shannon Bounds

Measured directly via `stratos bench roofline` ([`22_blood_v1_10_roofline.txt`](results_blood/22_blood_v1_10_roofline.txt)):

| Physical `copy_bytes` Roofline | Stream Rate | Aggregate R+W Bus |
|---|---:|---:|
| `Memcpy 16 MiB` (in-L3, 1T / 32T) | 44.29 / **88.72 GB/s** | 88.58 / **177.44 GB/s** |
| `Memcpy 64 MiB` (L3/RAM, 32T) | **64.43 GB/s** | **128.87 GB/s** |
| `Memcpy 256 MiB` (DDR5, 1T / 32T) | 23.09 / **25.15 GB/s** | 46.19 / **50.29 GB/s** |

- **Bus Saturation During Full Decompression (`Bus BW = (N + C) / t_decode`):**
  - `silesia.bin`: `D(raw) = 28.31 GB/s` (**74.0%** of 256 MiB DDR5 bus!), `D(chk) = 28.14 GB/s` (`73.6%`).
  - `ndjson_logs.jsonl`: `D(raw) = 44.91 GB/s` (`40.6%` of 64 MiB L3/RAM bus), `D(chk) = 42.75 GB/s` (`38.6%`).
  - `binary_telemetry.bin`: `D(raw) = 38.86 GB/s`, `D(chk) = 39.18 GB/s`.
  - `random_incompressible.bin`: `C = 46.51 GB/s`, `D(raw) = 41.53 GB/s` (`46.8%` of 16 MiB L3 bus).

#### Empirical Shannon Entropy ($H_0$, Order-1 Markov $H_1$) vs. STRATOS Actual Bits/Byte (bpb)

| Corpus | $H_0$ bpb | $H_1$ bpb | `FAST` | `BAL` | `HIGH` | `ARCH-F` | `ARCH-M` | `ARCH-M` vs. $H_1$ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `silesia.bin` | 6.362 | 4.701 | 2.518 | 2.286 | **2.073** | **1.910** | **1.773** | **-2.928 bpb** |
| `enwik8` | 5.080 | 3.886 | 3.050 | 2.764 | **2.442** | **2.134** | **1.917** | **-1.969 bpb** |
| `real_source_code.bin` | 4.775 | 3.469 | 1.755 | 1.534 | **1.304** | **1.260** | **1.141** | **-2.328 bpb** |
| `ndjson_logs.jsonl` | 5.097 | 3.111 | **0.627** | **0.627** | **0.634** | **0.627** | **0.627** | **-2.484 bpb** |
| `binary_telemetry.bin` | 5.762 | 4.405 | 1.514 | 1.506 | **1.485** | **1.410** | **1.398** | **-3.007 bpb** |
| `sao` (StarCat) | 7.525 | 5.835 | 5.118 | 5.063 | **5.075** | **5.097** | **5.030** | **-0.805 bpb** |
| `mr` (16b MRI) | 3.684 | 3.217 | 2.139 | 1.787 | **1.909** | **1.564** | **1.560** | **-1.657 bpb** |
| `x-ray` (16b XR) | 6.605 | 5.579 | 3.595 | 3.591 | **3.524** | **3.365** | **3.359** | **-2.221 bpb** |
| `random_incompressible` | 8.000 | 7.997 | **8.000** | **8.000** | **8.000** | **8.000** | **8.000** | `+0.003 bpb` |

### 6.5 Pure-Blood Release Progression (`v1.0` → `v1.10.0`)

| Metric | Initial Blood (`01`) | `v1.5.0` (`11`) | `v1.9.0` (`19`) | **`v1.10.0` (`21`)** | Total Gain (`01 → v1.10.0`) |
|---|---:|---:|---:|---:|---|
| Silesia `FAST` D (`32T chk` / `1T`) | 18.60 / 1.34 GB/s | 25.30 / 2.23 GB/s | 28.26 / 2.34 GB/s | **28.21 / 2.34 GB/s** | **+51.7% 32T · +74% 1T (`28.31` raw = 74.0% DDR5!)** |
| Silesia `BALANCED` D (`32T`) | 18.52 GB/s | 20.01 GB/s | 26.80 GB/s | **26.65 GB/s** | **+43.9% D** (`71.42% @ 2.47 GB/s C`) |
| Silesia `HIGH` Red% / D (`32T`) | 71.32% / 11.4 GB/s | 74.06% / 11.2 GB/s | 74.36% / 24.56 GB/s | **74.36% / 24.63 GB/s** | **+3.04 pp · +116% D (`+1.35 pp > Zstd -19`!)** |
| Silesia `ARCH-FAST` Red% / D (`32T`) | 75.78% / 2.29 GB/s | 75.71% / 2.02 GB/s | 76.04% / 2.06 GB/s | **76.10% / 2.45 GB/s** | **+0.32 pp · `5.78× libbsc BWT` (`2.60–6.66 GB/s` across corpora!)** |
| Silesia `ARCH-MAX` Red% / D (`32T`) | 76.53% / 0.44 GB/s | 77.35% / 0.47 GB/s | 77.71% / 0.53 GB/s | **77.82% / 0.587 GB/s** | **+1.29 pp (`1.774 bpb`, `+0.73 pp > libbsc`!) · +33% D** |
| 4K `RPC-T1` Silesia / NDJSON / Dict | 54.2% / 65.5% / — | 54.2% / 65.5% / — | 58.39% / 69.95% / 81.04% | **58.39% / 69.95% / 81.04%** | **+4.2–4.5 pp (`5.27×` Dict 4K JSON!)** |
| Telemetry 64 MB `TURBO` (Zero Schema) | — | 35.43 / 41.08 GB/s | 36.10 / 42.64 GB/s | **36.98 / 41.73 GB/s** | **3-way sweep over schema-known `C-Blosc2`!** |
| `STSK` 212 MB 4 KiB Seek p50 | 1.083 ms | 0.694 ms | 0.278 ms | **0.274 ms** | **-74.7% latency (`3.95×` faster!)** |
| Compressible Domains Sweeping `libbsc` | 7 / 18 | 17 / 18 | 18 / 18 | **18 / 18 (100%)** | **100% sweep across all 18 workloads** |

---

## 7. Verification, Security Testing & Release Engineering

### 7.1 Test & Adversarial Regression Suite (`src/stratos_tests.blood`)

All **22 deterministic release tests** plus a VM-shrinking fuzz test and a real compiled C11 `cdylib` integration test (`tests/c11_blood_abi_smoke.c`) run in CI on every push and release:

- **Primitives & Codecs:** `hash64_streaming_matches_oneshot`, `entropy_huf_fse_fse10_roundtrip`, `lz_rpc_and_dc5_all_levels`, `strd2_all_strides_and_med16_and_bcj`, `sais_bwt_and_archival_fast_max_roundtrip`, `c_abi_exports_roundtrip`.
- **Static Allocation Gate:** `rpc_steady_state_zero_heap_allocs` enforcing `@budget(max_heap_allocs: 0)`.
- **Adversarial & Security Regressions (derived from prior independent security audits):**
  - `astra_b1_dict_enforcement_and_packet_inspection` — fail-closed missing/mismatched dictionary rejection & `dict_id` inspection across `S5RP`/`S5PK`/`STR5`.
  - `astra_b2_m1_all_fec_terminal_singleton_and_streaming_nodup` — interior loss, trailing singleton loss, non-FEC terminal truncation rejection, and streaming trailing-parity drain (zero duplicate delivery).
  - `astra_b3_archival_bounded_memory` — archival wave-bounded receiver invariants.
  - `astra_b4_m3_stsk_boundary_shift_and_over_65536_frames` — shifted-boundary seek-table rejection even with recomputed footer hash, plus `>65,536`-frame index roundtrip.
  - `astra_b5_rpc_fec_streaming_under_256kib` — verifies RPC + `XOR(K,1)` FEC stays `<256 KiB`.
  - `streaming_1byte_backpressure_and_resync` — 1-byte incremental feeding/output backpressure & `DStream.resync()` recovery after injected garbage.
- **Version Regressions (`v1.1` → `v1.10`):** `v11_multitile_qlfc_bcj_lzp_stride_huf_med16v2_roundtrip`, `v12_bije8e9_strd2_bwt_qlfc_high_regression`, `v13_bt4_high_8m_arch_zmm_s32_wide_seq_regression`, `v14_turbo_strd_pack_and_rs_fec_mds_regression`, `v16_split_risc_bcj_packed_fse_compact_huf_regression`, `v17_med16_v3_and_fastcover_dict_t1_regression`, `v19_p9_p10_regression`, and `v110_archival_p11_regression` (`FASTDEC_V2` small/medium/identical/long-run/non-mult-32/truncation + v1 backward-compat decode, 5 MiB multi-block `ARCH-FAST`, 3 MiB Neyman–Pearson 2B-aligned split + `QLFC-v9`, and strict `<120 MiB` receiver RAM caps for both `ARCH-FAST` and `ARCH-MAX`).
- **Shrinking Fuzz Suite:** `fuzz_roundtrip_and_corrupt_rejection` — randomized roundtrip + bit-flip/truncation corruption rejection across all formats and profiles.

### 7.2 Continuous Integration & Prebuilt Releases

- **3-OS CI ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)):** Runs on **Linux (`x86_64`)**, **macOS (`arm64`)**, and **Windows (`x86_64`)** using Blood `0.0.25`: `blood check`, `blood lint` (0 warnings), `blood test --release --skip-tag fuzz`, 5-second shrinking fuzz, CLI + `cdylib` build, strict `clang -x c -std=c11 -Wall -Wextra -Werror -fsyntax-only stratos.h` verification, and end-to-end CLI `compress`/`inspect`/`seek`/`decompress` bit-exact smoke tests in both `fast` and `arch-max`.
- **Official Release Pipeline ([`.github/workflows/release.yml`](../.github/workflows/release.yml)):** Tagging `v*` builds Full-LTO artifacts across all 3 platforms, verifies roundtrip integrity, bundles `README.md` + `LICENSE` + CLI + shared library + `stratos.h`, generates `SHA256SUMS.txt`, and publishes to GitHub Releases.

---

## 8. Current SOTA Standing, Limitations & Engineering Roadmap

A live scorecard is maintained in [`docs/SOTA_TRACKER.md`](SOTA_TRACKER.md). Summary of STRATOS's `v1.10.0` competitive boundary:

### 8.1 Confirmed SOTA Areas

1. **Multi-GB/s Archival BWT Decode & `77.82%` Archival Density (`ARCH-FAST` / `ARCH-MAX`, 100% 18/18 Sweep Over `libbsc`):** `arch-fast` (`FASTDEC_V2` + pre-adjusted `32 × 8-way` InvBWT) hits **76.10% @ 399 C / `2,449 MB/s` D** on Silesia (`5.78× libbsc BWT` / `8.20× ST6`), **2.60 / 2.78 / 2.96 / 6.66 GB/s** on Wiki/Source/JSON/Telemetry; `arch-max` (2B-aligned Neyman–Pearson ML split + `QLFC-v9`) hits **77.82% (`1.774 bpb`, `+0.73 pp > libbsc`!) @ `587 MB/s` D (`1.39× libbsc`)** and sweeps `libbsc` across all 18 real-world domains (`mozilla 68.61% @ 347 D`, `ood6` ZIPs `19.2 GB/s`) strictly inside `<=105 MiB` RAM.
2. **5-Axis Sweep Over `Zstd -3` (`STR5-FAST`):** `68.53%` @ **7.49 C / 28.31 GB/s raw** (`74.0%` DDR5 bus, `28.21` checked; `1T 2,337`, `16T 21,895`), **0.96 ms** 16 MiB decode, **29.8 / 32.8 / 41.4–44.9 GB/s** on Wiki/Code/JSON, and **0.274 ms** 4 KiB seek!
3. **High-Ratio & Balanced Multi-Core Datacenter (`STR5-HIGH` / `STR5-BALANCED`):** `high` sweeps `Zstd -19` on **all 4 ratios (`+0.01` to `+1.35 pp`) AND 3 of 4 compress speeds** while hitting **24.63 GB/s** Silesia D & **32.09 GB/s** NDJSON D inside `3.94 MiB` stream RAM; `balanced` beats `Zstd -12` by `+0.42 pp` at `2.92×` C and **26.65 GB/s** Silesia D (`36.59 GB/s` NDJSON D).
4. **3-Way Sweep Over `LZ4` (`STR5-TURBO`):** `52.89%` @ **14.41 C / 28.65 GB/s D** (`1T 4.74 GB/s`) on Silesia; **45.9–47.2 GB/s** on Source/NDJSON.
5. **3-Way Sweep Over Schema-Known `C-Blosc2` With ZERO Schema (`STR5-TURBO` / `FAST`):** `79.68%` @ **36.98 C / 41.73 GB/s D** (`fast` `81.07%` @ `37.7–39.2 GB/s` D, `1T 7.24 GB/s`; `1 GiB` `26.3 / 29.8 GB/s`).
6. **Zero-Schema 16-Bit Medical & Scientific Imaging (8/16-Strip `MED16_V3` + Decoupled AVX2 `MED16_V2`):** `mr` **80.49%** (`1.560 bpb` @ `722 D`, `arch-fast 793/806`), `x-ray` **58.02%** (`3.359 bpb` @ `372 D`, `arch-fast 600/604`), `ood5` **68.21%** (`888 D`) — beating `libbsc` at `10.0–10.3×` D and beating dedicated JPEG-LS with zero schema; `fast` hits **18.2–25.3 GB/s** D.
7. **Zero-Header Adaptive Small-Block & FASTCOVER Dict 1T RPC (`<256 KiB` RAM) + SIMD MDS `RS(K, M)` FEC:** `4K` `RPC-T1` **58.39%** Silesia / **69.95%** NDJSON / **81.04% (`5.27×`!)** Dict 4K NDJSON; `64K` NDJSON **6.61 GB/s** (`10 µs`) / **82.53% @ 2.66 GB/s**; `RS(8,2)` `0.002 ms` parity / `0.023 ms` 2-drop recover inside `148/169 KiB`.
8. **Ultra-Fast Incompressible / Pre-Compressed Auto-Bypass:** **43.57–46.51 GB/s C / 44.47 GB/s D** on random data (`3.6× C / 2.5× D` vs `LZ4`), `8.000 bpb` zero expansion.

### 8.2 Next Engineering Frontier (`v1.14.0+`)

1. **1T `RPC-T1` 4 KiB Decode (`95–151 → 400–700+ MB/s`) & CLI Stdin/Stdout (`-`) Streaming Pipeline (`P15`):** Accelerating zero-header small-block `smode = 3` decode while preserving `58.39% / 69.95% / 81.04%` (dict) 4 KiB ratios, plus wiring bounded-RAM `CStream`/`DStream` Unix pipe streaming (`-`) in `src/cli.blood`.
2. **Archival `ARCH-MAX` Push (`77.82% → 78.0%+`) & `BF16`/`FP16` Modern LLM Tensor Support (`P16`):** Pushing Silesia `arch-max` below `1.76 bpb` strictly inside `<105 MiB` receiver RAM and adding 2-byte `BF16`/`FP16` neural weight detection + rotated byte-plane splitting to `src/media.blood`.
3. **Out-of-Scope Specialized Codecs:** Dedicated typed columnar DB encodings (Parquet/ALP/Vortex), static web dictionaries (Brotli), and multi-GB offline archivers (LZMA2/PAQ/CMIX) remain distinct problem classes outside bounded-RAM general-purpose single-pass compression.
