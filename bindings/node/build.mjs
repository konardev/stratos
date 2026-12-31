#!/usr/bin/env node
// Zero-dependency Node-API v8 C11 addon builder for STRATOS.
// Compiles `src/stratos_napi.c` -> `stratos_napi.node` in ~0.2s using `clang` (no node-gyp, no npm deps).

import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, "..", "..");
const srcPath = path.join(here, "src", "stratos_napi.c");
const outPath = process.env.STRATOS_NODE_ADDON || path.join(here, "stratos_napi.node");

function findBestLib(dirs, names) {
  for (const d of dirs) {
    const found = names.map((n) => path.join(d, n)).filter((p) => fs.existsSync(p));
    if (found.length === 1) return found[0];
    if (found.length > 1) {
      found.sort((a, b) => fs.statSync(b).mtimeMs - fs.statSync(a).mtimeMs);
      return found[0];
    }
  }
  return null;
}

const libDirCandidates = [
  process.env.STRATOS_LIB_DIR,
  path.resolve(here, ".."),
  path.join(repoRoot, "build"),
  repoRoot,
].filter(Boolean);

const incDirCandidates = [
  process.env.STRATOS_INCLUDE_DIR,
  process.env.STRATOS_LIB_DIR,
  path.resolve(here, ".."),
  path.join(repoRoot, "include"),
  repoRoot,
].filter(Boolean);

const incDir = incDirCandidates.find(
  (d) =>
    fs.existsSync(path.join(d, "stratos.h")) ||
    fs.existsSync(path.join(d, "stratos_blood.h")) ||
    fs.existsSync(path.join(d, "stratos_core.h"))
);
if (!incDir) {
  console.error("ERROR: Could not find stratos.h, stratos_blood.h, or stratos_core.h. Set STRATOS_INCLUDE_DIR.");
  process.exit(1);
}

const useCore =
  process.env.STRATOS_CORE === "1" ||
  (process.env.STRATOS_TIER || "").toLowerCase() === "core";
const platform = process.platform;
let libPath = null;
let args = ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", `-I${incDir}`];

if (platform === "win32") {
  libPath = findBestLib(libDirCandidates, useCore ? ["stratos_core.lib"] : ["stratos.lib", "stratos_blood.lib"]);
  if (!libPath) {
    console.error(`ERROR: Could not find ${useCore ? "stratos_core.lib" : "stratos.lib"}. Set STRATOS_LIB_DIR.`);
    process.exit(1);
  }
  args.push("-shared", srcPath, libPath, "-o", outPath);
} else if (platform === "darwin") {
  libPath = findBestLib(libDirCandidates, useCore ? ["libstratos_core.dylib"] : ["libstratos.dylib", "libstratos_blood.dylib"]);
  if (!libPath) {
    console.error(`ERROR: Could not find ${useCore ? "libstratos_core.dylib" : "libstratos.dylib"}. Set STRATOS_LIB_DIR.`);
    process.exit(1);
  }
  const libDir = path.dirname(libPath);
  args.push(
    "-shared", "-fPIC", srcPath, libPath,
    `-Wl,-rpath,${libDir}`, "-Wl,-rpath,@loader_path", "-Wl,-rpath,@loader_path/..",
    "-o", outPath
  );
} else {
  libPath = findBestLib(libDirCandidates, useCore ? ["libstratos_core.so"] : ["libstratos.so", "libstratos_blood.so"]);
  if (!libPath) {
    console.error(`ERROR: Could not find ${useCore ? "libstratos_core.so" : "libstratos.so"}. Set STRATOS_LIB_DIR.`);
    process.exit(1);
  }
  const libDir = path.dirname(libPath);
  args.push(
    "-shared", "-fPIC", srcPath, libPath, "-ldl",
    `-Wl,-rpath,${libDir}`, "-Wl,-rpath,$ORIGIN", "-Wl,-rpath,$ORIGIN/..",
    "-o", outPath
  );
}

const cc = process.env.CC || "clang";
execFileSync(cc, args, { stdio: "inherit" });
if (platform === "win32") {
  const base = outPath.replace(/\.node$/i, "");
  for (const ext of [".exp", ".lib"]) {
    try { fs.unlinkSync(base + ext); } catch {}
  }
}
console.log(`Built STRATOS Node-API addon -> ${outPath} (linked ${path.basename(libPath)})`);
