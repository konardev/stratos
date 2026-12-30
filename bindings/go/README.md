# `stratos` — Go Bindings for STRATOS

Zero-dependency Go (`cgo`) bindings for **STRATOS** (Pure-Blood C11 ABI v1.2, 20 zero-`unsafe` C exports).

## Features

- **One-shot buffers:** `Compress`, `CompressEx`, `Decompress`, `DecompressEx`, `CompressBound`, `CompressBoundEx`.
- **Standard `io` streaming:** `NewWriter` (`io.WriteCloser`) and `NewReader` (`io.Reader`) compatible with `io.Copy`, fail-closed (`io.ErrUnexpectedEOF`) on truncated streams.
- **Incremental stack-owned streaming:** `NewStreamEncoder` / `NewStreamDecoder` over 64-byte `stratos_StreamStateC`.
- **Bounded-RAM file streaming:** `CompressFile` / `DecompressFile` (`<4 MiB` DC, `<256 KiB` RPC+FEC).
- **Random access & dictionaries:** `InspectFrame`, O(1) `STSK` `SeekRead`, FASTCOVER `TrainDict`, `SelectParams`.
- **Wide-stripe Reed–Solomon FEC:** `RSWideEncode` / `RSWideReconstruct` (`K + M <= 256`).

## Usage & Test

Point `CGO_LDFLAGS` at the directory containing `libstratos.so`, `libstratos.dylib`, or `stratos.dll`:

```sh
# Linux / macOS
CGO_LDFLAGS="-L/path/to/stratos -Wl,-rpath,/path/to/stratos" go test -v ./...

# Windows (PowerShell, with stratos.dll on PATH)
$env:CGO_LDFLAGS = "-LC:/path/to/stratos"
go test -v ./...
```
