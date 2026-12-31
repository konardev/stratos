# STRATOS Wire Format Specification (`STR5` / `S5RP` / `S5PK` / `STSK` / `STPK` v1)

- **Specification Version:** `1.0` (frozen as of STRATOS `v1.49.0`, C11 ABI `v1.3`)
- **Endianness:** Little-endian (`u16_le`, `u32_le`, `u64_le`) for all container fields unless explicitly noted.
- **Compatibility Guarantee:** All conformant STRATOS v1.x decoders (`stratos-full`) MUST decode every valid `STR5`, `S5RP`, `S5PK`, `STSK`, and `STPK` v1 archive bit-exactly forever. Lean `stratos-core` decoders MUST decode every valid `stratos-core` stream bit-exactly and MUST fail closed with `Status.UnsupportedTransform (-18)` when encountering a domain-only transform ID (`tf`) emitted by `stratos-full`.
- **Golden Compatibility Vectors:** Immutable test vectors covering every container, codec, seek table, dictionary, FEC mode, `CODEC_LRM`, and cross-tier rejection live in [`tests/golden_vectors/`](../tests/golden_vectors/) and are verified in CI on every commit.

---

## 1. Common Primitives & Integrity Hashes

- **Primary 64-bit Hash (`hash64(data, seed)`):** XXH64-style 4-lane accumulator (`HP1 = 0x9E37_79B1_85EB_CA87`, `HP2 = 0xC2B2_AE3D_27D4_EB4F`, `HP3 = 0x1656_67B1_9E37_79F9`, `HP4 = 0x85EB_CA77_C2B2_AE63`, `HP5 = 0x27D4_EB2F_1656_67C5`), implemented in [`core/src/core.blood`](../core/src/core.blood).
- **Fixed Seeds:**
  - `HDR_HASH_SEED  = 0x5752_3548_4452_3131` (`STR5` 32B header 16-bit checksum)
  - `PKT_HDR_SEED   = 0x5335_504B_4844_5231` (`S5PK` 28B header 16-bit checksum)
  - `FRAME_HASH_SEED= 0x9E37_79B1_85EB_CA87` (`frame_hash64(blk, seq) = hash64(blk, FRAME_HASH_SEED ^ seq)`)
  - `STSK_FOOT_SEED = 0x5354_534B_464F_4F54` (`STSK` footer 32-bit integrity checksum)
  - `STSK_DIR_SEED  = 0x5354_534B_4449_5231` (`STSK` frame-boundary directory hash)
  - `S5PK_DATA_SEED = 0x5335_504B`, `XOR_PAR_SEED = 0xFEC0_0001`, `RS_PAR_SEED = 0xFEC0_0002`
  - `STPK_FILE_HASH_SEED = 0x5354_504B_4649_4C45`, `STPK_TRAILER_SEED = 0x5354_504B`, `STPK_MANIFEST_SEED = 0x5354_504D`
- **Hard Protocol Limits:**
  - `STR5_VERSION = 1`
  - `STR5_MIN_BLK = 4,096` (`b_log = 12`), `STR5_MAX_BLK = 8,388,608` (`b_log = 23`, 8 MiB)
  - `DC_MAX_BLK = 4,194,304` (4 MiB), `ARCH_MAX_BLK = 8,388,608` (8 MiB)
  - `STR5_MAX_OUT = 8,589,934,592` (8 GiB default cap), `S5RP_MAX_LEN = 262,144` (256 KiB)
  - `LRM_MIN_WIN_LOG = 18` (256 KiB), `LRM_DEF_WIN_LOG = 25` (32 MiB), `LRM_MAX_WIN_LOG = 26` (64 MiB hard cap)

### Profile IDs (`profile_u8`) & TxMode IDs (`tx_mode_u8`)

| Profile ID | Name | TxMode ID | Name |
|---:|---|---:|---|
| `0` | `Auto` | `0` | `Storage` (`STR5`) |
| `1` | `Rpc` (T0) | `1` | `Stream` (`STR5`) |
| `2` | `RpcRatio` (T1) | `2` | `RpcCompact` (`S5RP`) |
| `3` | `Fast` | `3` | `PacketResync` (`S5PK`) |
| `4` | `Balanced` | `4` | `FecGroup` (`S5PK` + XOR/RS) |
| `5` | `High` | | |
| `6` | `Structured` | | |
| `7` | `ArchivalFast` | | |
| `8` | `ArchivalMax` | | |
| `9` | `Turbo` | | |

---

## 2. `STR5` Container Format (Storage, Streaming & Long-Range)

A `STR5` stream consists of:
```
[32B STR5 Header] [Frame 0] ... [Frame N-1] [16B EOS Frame] [optional 8B Stream Digest] [optional STSK Seek Footer]
```

### 2.1 32-Byte Stream Header

| Offset | Size | Type | Field & Validation |
|---:|---:|---|---|
| `0..4` | 4 | `[u8; 4]` | Magic `"STR5"` (`53 54 52 35`) |
| `4` | 1 | `u8` | `version` — MUST equal `1` (else `UnsupportedVersion`) |
| `5` | 1 | `u8` | `profile_id` (`0..=9`) |
| `6` | 1 | `u8` | `tx_mode_id` (`0..=4`) |
| `7` | 1 | `u8` | `b_log` — MUST be in `12..=23`; `block_size = 1 << b_log` |
| `8..10` | 2 | `u16_le` | `hfl` header flags (`(hfl >> 5) != 0` MUST reject with `CorruptHeader`):<br>• bit 0 (`0x01`): `write_seek` (`STSK` footer follows)<br>• bit 1 (`0x02`): `frame_chk` (32-bit per-frame hash enabled)<br>• bit 2 (`0x04`): `stream_dig` (64-bit XOR stream digest follows EOS)<br>• bit 3 (`0x08`): `has_dict` (non-zero `dict_id` required)<br>• bit 4 (`0x10`): `long_range` (`STR5_HFL_LONG_RANGE`; stream may use `CODEC_LRM`) |
| `10..12` | 2 | `u16_le` | `hdr_hash16 = hash64(hdr[0..10] \|\| hdr[12..32], HDR_HASH_SEED) & 0xFFFF` |
| `12..16` | 4 | `u32_le` | `dict_id` (`0` if no dictionary; non-zero requires matching raw-prefix dictionary) |
| `16..24` | 8 | `u64_le` | `content_size` (`0xFFFF_FFFF_FFFF_FFFF` if unknown/streaming; else exact byte count) |
| `24..32` | 8 | `u64_le` | `stream_id` (caller-assigned opaque 64-bit identifier) |

### 2.2 16-Byte Frame Header & Frame Codec IDs (`ctf`)

| Offset | Size | Type | Field & Validation |
|---:|---:|---|---|
| `0..4` | 4 | `u32_le` | `clen` — compressed payload byte length immediately following this 16B header |
| `4..8` | 4 | `u32_le` | `ulen` — uncompressed frame length (`<= block_size`, `<= STR5_MAX_BLK`) |
| `8` | 1 | `u8` | `ctf` — frame codec ID (table below) |
| `9` | 1 | `u8` | `ffl` — frame flags (`(ffl >> 2) != 0` rejected): bit 0 = `keyframe/sync` (resets LRM history), bit 1 = `has_fh32` |
| `10..12` | 2 | `u16_le` | `seq16` — MUST equal `(frame_index & 0xFFFF)` |
| `12..16` | 4 | `u32_le` | `fh32` — `frame_hash64(uncomp, frame_index) as u32` if `ffl & 2 != 0`, else `0` |

| `ctf` | Name | Tier | Payload Format |
|---:|---|---|---|
| `0` | `CODEC_RAW` | Core | Verbatim uncompressed bytes (`clen == ulen`) |
| `1` | `CODEC_RPC` | Core | Single-block RPC payload (`T0` / `T1`) |
| `2` | `CODEC_DC_AST` | Core / Full | `[1B dc_tf] [transform payload]` (see Section 5) |
| `3` | `CODEC_ARCH_FAST` | Core / Full | `[1B arch_tf] [FASTDEC_V2 / domain payload]` (see Section 5) |
| `4` | `CODEC_ARCH_MAX` | Core / Full | `[1B arch_tf] [QLFC-v10 / MED16_V3 / domain payload]` (see Section 5) |
| `5` | `CODEC_TURBO` | Core | Lock-free `STR5-TURBO` LZ payload |
| `6` | `CODEC_LRM` | Core | Bounded Long-Range Match frame (Section 2.3) |
| `0xFF` | `CODEC_EOS` | Core | End-of-stream marker: MUST have `clen = 0, ulen = 0, ffl = 0, seq16 = (total_frames & 0xFFFF)` |

**Stream Digest (`hfl & 4 != 0`):** 8-byte `u64_le` immediately after the 16B `CODEC_EOS` frame, equal to `XOR_{i=0..N-1} frame_hash64(frame_i_uncomp, i)`.

### 2.3 `CODEC_LRM` (`ctf = 6`) Long-Range Match Payload

| Offset | Size | Type | Field & Strict Validation |
|---:|---:|---|---|
| `0` | 1 | `u8` | `ver_win`: low nibble `version` MUST be `0`; high nibble `w_log - 18` (`w_log in 18..=26`, `W = 1 << w_log <= 64 MiB`) |
| `1` | 1 | `u8` | `inner_ctf` — MUST be in `0..=5` (nested `CODEC_LRM = 6` is forbidden!) |
| `2` | 1 | `u8` | `tok_codec` — `0` (raw LEB128 varints) or `1` (`DC5-Fast` compressed) |
| `3` | 1 | `u8` | `lrm_flags` — bit 0 (`0x01`) = `LRM_FLAG_RESET_HIST`; bits `1..7` MUST be `0` |
| `4..8` | 4 | `u32_le` | `lit_ulen` — uncompressed literal byte length (`<= frame_ulen`) |
| `8..12` | 4 | `u32_le` | `tok_clen` — compressed token byte length (`20 + tok_clen <= clen`) |
| `12..16` | 4 | `u32_le` | `tok_ulen` — uncompressed token byte length (`<= n_toks * 16 + 16`; `== tok_clen` when `tok_codec == 0`) |
| `16..20` | 4 | `u32_le` | `n_toks` — number of `(lit_len, dist_code, mlen - 12)` tuples (`<= frame_ulen / 12`) |
| `20..` | `tok_clen` | `[u8]` | Token stream (for each tuple: `uvarint(lit_len)`, `uvarint(dist == last_dist ? 0 : dist)`, `uvarint(mlen - 12)`) |
| `20+tok_clen..` | rem | `[u8]` | Standard `inner_ctf` payload decompressing to `lit_ulen` bytes (MUST be empty iff `lit_ulen == 0`) |

All matches MUST satisfy `1 <= dist <= W`, `dist <= available_history_since_last_reset`, and `mlen >= 12`. Remaining literals after the final token MUST fill `frame_ulen` exactly, and token bytes MUST be consumed to exact `tok_ulen`.

### 2.4 `STSK` Seek Footer (`hfl & 1 != 0`)

```
[4B "STSK"] [u32_le n_frames] [n_frames x 12B Entry: (u32 comp_size, u32 uncomp_size, u32 flags)]
[32B Locator: 4B "S5SK", u32 stsk_total_bytes, u64 total_uncomp, u32 n_frames, u32 uniform_blk_size, u32 first_frame_off (=32), u32 footer_hash32]
```
- `footer_hash32 = hash64(stsk_start .. locator_end - 4, STSK_FOOT_SEED) as u32`.
- Decoders and `seek_index_load` MUST verify exact `comp_size`/`uncomp_size` alignment with every frame header (`STSK_DIR_SEED` hash), uniform block consistency (`uniform_blk_size`), EOS placement, and `footer_hash32`.

---

## 3. `S5RP` (Compact RPC) & `S5PK` (Packet Resync / FEC)

### 3.1 `S5RP` Compact RPC Container (`<= 256 KiB`)
- Bytes `0..4`: Magic `"S5RP"` (`53 35 52 50`).
- Byte `4`: `fl` (`(fl >> 3) != 0` rejected): bit 0 = `has_h32` (trailing 4B `frame_hash32(orig, 0)`), bit 1 = `has_dict` (4B `u32_le dict_id` at bytes `8..12`), bit 2 = `is_t1` (`RpcRatio` vs `Rpc`).
- Bytes `5..8`: 24-bit little-endian `orig_len` (`<= 262,144`).
- Bytes `8..12` *(optional, if `fl & 2`)*: `u32_le dict_id`.
- Payload follows immediately, followed by optional 4B `fh32`.

### 3.2 `S5PK` Packet Resync & Integrated `XOR(K,1)` / MDS `RS(K,M)` FEC Container
Each packet has a **28-byte header**, variable payload (`plen`), and trailing **4-byte `frame_hash32`**:
- `0..4`: Sync word `53 35 A7 5A` (`S5PK_SYNC_0..3`)
- `4`: `version = 1`
- `5`: `ptype`:
  - Data packet: low nibble = frame `ctf` (`0..=5`), bit 4 (`0x10`) = `S5PK_FLAG_RS_MODE`, bit 5 (`0x20`) = `S5PK_FLAG_LAST` (terminal commitment — prevents silent truncation!), bit 6 (`0x40`) = `S5PK_FLAG_DICT` (4B `dict_id` prefixes payload).
  - Parity packet: `0x80` (`S5PK_FLAG_PARITY` for `XOR(K,1)`) or `0x81` (`S5PK_FLAG_RS_PARITY` for `RS(K,M)`).
- `6..8`: `u16_le hdr_hash16` (`PKT_HDR_SEED` over bytes `0..6 || 8..28`).
- `8..12`: `u32_le stream_id_lo`; `12..16`: `u32_le seq`; `16..18`: `u16_le fec_gid`; `18`: `u8 fec_k`; `19`: `u8 fec_idx`; `20..24`: `u32_le ulen` (or `max_pkt_len` for parity); `24..28`: `u32_le plen`.
- Trailing `4B`: `frame_hash32(pkt[0..28+plen], seed)` (`0x5335_504B` data, `0xFEC0_0001` XOR parity, `0xFEC0_0002` RS parity).

---

## 4. `STPK` v1 Multi-File Directory Archive (`stratos-full`)

```
[Valid STR5+STSK Archive] [Compressed Manifest (STR5/DC5)] [48B STPK Trailer]
```
- Because the payload prefix is a standard `STR5 + STSK` archive, `O(1)` single-file extraction (`unpack --only`) reads the 48B trailer + manifest + `STSK` via OS `pread` and decodes only the exact frames spanning the requested file's `[logical_offset .. logical_offset + file_size)`.
- **48-Byte Trailer:** `magic "STPK"` (4B), `version = 1` (1B), `flags` (1B), `reserved = 0` (2B), `str5_len` (`u64`), `manifest_clen` (`u64`), `manifest_ulen` (`u64`), `entry_count` (`u64`), `manifest_hash32` (`u32`), `trailer_hash32` (`u32`).
- **Security Rules:** Paths MUST be normalized relative UTF-8 paths (`<= 4,096 B`), forbidding leading `/`, `..` traversal, drive letters, backslashes, NUL bytes, and duplicate paths. Every unpacked file is verified against its 64-bit `file_hash64` (`STPK_FILE_HASH_SEED`).

---

## 5. Frozen Transform ID Registry (`dc_tf` & `arch_tf`) & Tier Contract

### 5.1 Core Universal Transform IDs (Supported by BOTH `stratos-core` & `stratos-full`)

| `dc_tf` (`CODEC_DC_AST`) | Meaning | `arch_tf` (`CODEC_ARCH_FAST` / `CODEC_ARCH_MAX`) | Meaning |
|---:|---|---:|---|
| `0` | Raw uncompressed | `0` | `ARCH_TF_RAW` (verbatim uncompressed) |
| `1` | Plain `DC5` (`FAST`/`BAL`/`HIGH`) | `1` | `ARCH_TF_NONE` (BWT + `FASTDEC_V2`/`QLFC-v10`) |
| `2` | x86 `BijE8E9` BCJ + `DC5` | `2` | `ARCH_TF_BCJ` (x86/ARM64/Alpha/RISC-V BCJ + BWT) |
| `6` | `STRD_V2` fixed-stride telemetry | `3` | `ARCH_TF_STRIDE` (`STRD_V2` + BWT) |
| `7` | `MED16_V2` / `MED16_HDR` (16b raster, FITS, PGM16) | `4` | `ARCH_TF_MED16` (16b MED + BWT) |
| `8` | `STR5-TURBO` LZ fallback | `5` | `ARCH_TF_LZP` (256K 18-bit LZP + BWT) |
| `9` | ARM64 `BL` BCJ + `DC5` | `6` | `ARCH_TF_BCJ_LZP` (BCJ + LZP + BWT) |
| `10` | DEC Alpha `BSR` BCJ + `DC5` | `7` | `ARCH_TF_SPLIT` (Neyman–Pearson depth-2 split) |
| `11` | `FLT_AST` (`BF16`/`FP16`/`F32`/`F64`, `ALP`, `.npy`) | `8` | `ARCH_TF_MED16_V3` (unbiased 16-tap NLMS + KT6) |
| `16` | RISC-V `RV32`/`RV64` (`+RVC`) BCJ + `DC5` | `9` | `ARCH_TF_FLOAT` (`FLT_AST` BWT-free bypass) |

*(Unassigned IDs `dc_tf in {3, 4, 5, >= 50}` and `arch_tf >= 47` MUST return `Status.CorruptPayload` on BOTH tiers.)*

### 5.2 Domain-Only Transform IDs (`stratos-full`; MUST return `Status.UnsupportedTransform (-18)` on `stratos-core`)

| `dc_tf` | `arch_tf` | Codec | Module |
|---:|---:|---|---|
| `12` | `10` | `PCM_AST` (16/24-bit WAV/raw stereo) | `src/media.blood` |
| `13` | `11` | `COL_TEXT_AST` v2 (NDJSON, CSV/TSV) | `src/coltext.blood` |
| `14` | `12` | `IMG8_V3` (PPM/BMP/TGA/8b TIFF/GeoTIFF) | `src/imgbio.blood` |
| `15` | `13` | `DNA_AST` (FASTQ/FASTA) | `src/imgbio.blood` |
| `17` | `14` | `SPATIAL_AST` (LAS, PLY, KITTI, int `.npy`, ECG, seismic) | `src/spatial.blood` |
| `18` | `15` | `SQLITE_AST` (SQLite 3 B-tree) | `src/appfmt.blood` |
| `19` | `16` | `WASM_AST` (WebAssembly 9-stream) | `src/appfmt.blood` |
| `20` | `17` | `ARROW_AST` (Apache Arrow IPC / Feather v2) | `src/appfmt.blood` |
| `21` | `18` | `PROTO_AST` (Protocol Buffers wire streams) | `src/proto.blood` |
| `22` | `19` | `MSGPACK_AST` (MessagePack & RFC 8949 CBOR) | `src/msgpack.blood` |
| `23` | `20` | `BSON_AST` (MongoDB BSON 1.1) | `src/bson.blood` |
| `24` | `21` | `AVRO_AST` (Apache Avro OCF) | `src/avropcap.blood` |
| `25` | `22` | `PCAP_AST` (`libpcap` & `PCAPNG`) | `src/avropcap.blood` |
| `26` | `23` | `PARQUET_AST` (Uncompressed Parquet `PLAIN`/`RLE_DICT`) | `src/parqstl.blood` |
| `27` | `24` | `STL_AST` (Binary 3D STL meshes) | `src/parqstl.blood` |
| `28` | `25` | `VCF_AST` (Bioinformatics VCFv4.x) | `src/biotab.blood` |
| `29` | `26` | `SAM_AST` (Bioinformatics SAM v1.x) | `src/biotab.blood` |
| `30` | `27` | `GEOJSON_AST` (RFC 7946 GeoJSON) | `src/geotab.blood` |
| `31` | `28` | `SHP_AST` (ESRI Shapefile `.shp`) | `src/geotab.blood` |
| `32` | `29` | `SAFETENSORS_AST` (HuggingFace `.safetensors`) | `src/mlsci.blood` |
| `33` | `30` | `NETCDF_AST` (Unidata NetCDF-3 `CDF\x01`/`CDF\x02`) | `src/mlsci.blood` |
| `34` | `31` | `LOG_AST` (CLF & RFC 5424/ISO/BSD Syslog) | `src/logxml.blood` |
| `35` | `32` | `XML_AST` (Structured XML/GPX/KML) | `src/logxml.blood` |
| `36` | `33` | `GGUF_AST` (Quantized LLM GGUF v2/v3) | `src/ggufsql.blood` |
| `37` | `34` | `SQLDUMP_AST` (`mysqldump`/`pg_dump`) | `src/ggufsql.blood` |
| `38` | `35` | `DICOM_AST` (Medical DICOM Part 10 3D) | `src/dicomjvm.blood` |
| `39` | `36` | `DEXCLASS_AST` (Android `.dex` & Java `.class`) | `src/dicomjvm.blood` |
| `40` | `37` | `YAML_AST` (YAML / K8s / CI) | `src/yamltoml.blood` |
| `41` | `38` | `TOML_AST` (TOML / `Cargo.lock` / `uv.lock`) | `src/yamltoml.blood` |
| `42` | `39` | `HDF5_AST` (HDF5 v0–v3 scientific cubes) | `src/hdf5sst.blood` |
| `43` | `40` | `SST_AST` (RocksDB / LevelDB / Pebble SSTables) | `src/hdf5sst.blood` |
| `44` | `41` | `FONT_AST` (TrueType SFNT `.ttf`) | `src/vecfont.blood` |
| `45` | `42` | `SVG_AST` (Scalable Vector Graphics) | `src/vecfont.blood` |
| `46` | `43` | `GLB_AST` (Khronos glTF 2.0 `.glb`) | `src/gltfgcode.blood` |
| `47` | `44` | `GCODE_AST` (CNC / 3D-print G-code) | `src/gltfgcode.blood` |
| `48` | `45` | `METRICS_AST` (InfluxDB ILP & Prometheus) | `src/tsdbhttp.blood` |
| `49` | `46` | `MBOX_AST` (RFC 4155 `mbox`/MIME & W3C HAR 1.2) | `src/tsdbhttp.blood` |

---

## 6. C11 ABI `v1.3` Status Codes

`0` = `Ok`, `1` = `NeedMoreInput`, `2` = `NeedMoreOutput`, `3` = `StreamEnd`, `-1` = `InvalidArg`, `-2` = `DstTooSmall`, `-3` = `Truncated`, `-4` = `CorruptHeader`, `-5` = `UnsupportedVersion`, `-6` = `CorruptPayload`, `-7` = `ChecksumMismatch`, `-8` = `FrameTooLarge`, `-9` = `OutLimitExceeded`, `-10` = `MissingDict`, `-11` = `DictMismatch`, `-12` = `NoSeekTable`, `-13` = `SeekOutOfRange`, `-14` = `FecUnrecoverable`, `-15` = `IoError`, `-18` = `UnsupportedTransform`, `-99` = `Internal`.
