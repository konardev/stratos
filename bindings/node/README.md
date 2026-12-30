# STRATOS — Zero-Dependency Node.js & TypeScript Bindings (`bindings/node/`)

Native **Node-API v8** C11 bindings for **STRATOS** (Pure-Blood C11 ABI v1.2), with **zero `npm` dependencies**, **zero `node-gyp`**, full **TypeScript declarations (`index.d.ts`)**, **all 20 zero-`unsafe` C11 exports**, `blood_last_trap_code()` diagnostics, and drop-in Node.js `stream.Transform` pipelines (`createCompressStream` / `createDecompressStream`).

## Build & Test (~0.2s with `clang`, Zero `npm install`)

```sh
# Inside a GitHub Release archive (or repository after building stratos_blood.dll/.so/.dylib):
node bindings/node/build.mjs
node --test bindings/node/test/stratos.test.mjs
```

Environment overrides (auto-discovered by default):
- `STRATOS_LIB_DIR`: directory containing `libstratos.so`, `libstratos.dylib`, or `stratos.lib`
- `STRATOS_INCLUDE_DIR`: directory containing `stratos.h` or `stratos_blood.h`
- `STRATOS_NODE_ADDON`: custom output/load path for `stratos_napi.node`

## Quick Example (ESM / TypeScript)

```ts
import { Readable } from "node:stream";
import { pipeline } from "node:stream/promises";
import {
  Profile,
  compress,
  decompress,
  inspectFrame,
  seekRead,
  createCompressStream,
  createDecompressStream,
} from "./bindings/node/index.mjs";

const input = Buffer.from('{"ts":1798600000,"svc":"api","ok":true}\n'.repeat(2000));

// One-shot compression + inspect + O(1) STSK seek + decompress
const wire = compress(input, { profile: Profile.FAST });
const info = inspectFrame(wire);
const slice = seekRead(wire, 1024, 256);
const restored = decompress(wire);

// Streaming Node.js Transform pipeline
const chunks: Buffer[] = [];
await pipeline(
  Readable.from([input]),
  createCompressStream({ profile: Profile.FAST, blockSize: 32768 }),
  createDecompressStream(),
  async function (source) {
    for await (const chunk of source) chunks.push(chunk);
  }
);
```
