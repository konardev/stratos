# `stratos` — Rust Bindings for STRATOS

Safe, zero-dependency Rust bindings for **STRATOS** (Pure-Blood C11 ABI v1.2, 20 zero-`unsafe` C exports).

## Features

- **One-shot buffers:** `compress`, `compress_ex`, `decompress`, `decompress_ex`, plus zero-allocation `compress_into` / `decompress_into`.
- **Standard `std::io` streaming:** `StratosWriter<W: Write>` & `StratosReader<R: Read>` (bounded RAM, fail-closed on truncation).
- **Incremental stack-owned streaming:** `StreamEncoder` / `StreamDecoder` over 64-byte `StreamStateC` (zero heap handles, async/socket-safe).
- **Bounded-RAM file streaming:** `compress_file` / `decompress_file` (`<4 MiB` DC, `<256 KiB` RPC+FEC).
- **Random access & dictionaries:** `inspect_frame`, O(1) `STSK` `seek_read`, FASTCOVER `train_dict`, `select_params`.
- **Wide-stripe Reed–Solomon FEC:** `rs_wide_encode` / `rs_wide_reconstruct` (`K + M <= 256`).

## Usage

`build.rs` automatically discovers `libstratos.so` / `libstratos.dylib` / `stratos.lib` in `$STRATOS_LIB_DIR`, the parent release directory, or `../../build`.

```rust
use std::io::{Cursor, Read, Write};
use stratos::{compress, decompress, Flags, Profile, StratosReader, StratosWriter};

let wire = compress(b"hello stratos", Profile::Fast, Flags::DEFAULT_STORAGE)?;
let orig = decompress(&wire)?;

// Standard std::io::Write / std::io::Read streaming:
let mut w = StratosWriter::new(Vec::new(), Profile::Fast, Flags::FRAME_CHECK_32 | Flags::STREAM_DIGEST, 65_536, None)?;
w.write_all(b"streaming payload")?;
let stream = w.finish()?;
let mut out = Vec::new();
StratosReader::new(Cursor::new(stream), None).read_to_end(&mut out)?;
```

## Test

```sh
STRATOS_LIB_DIR=/path/to/stratos cargo test
```
