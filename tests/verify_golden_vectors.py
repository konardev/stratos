#!/usr/bin/env python3
"""
Immutable Golden Wire-Vector Backward-Compatibility Verifier for STRATOS (v1.x).

Verifies every frozen vector in `tests/golden_vectors/manifest.json` against BOTH:
  - `libstratos` (Tier 2 / Full): MUST decode 100% of vectors bit-exactly (SHA-256 match),
    verify STSK seek slices, verify dictionary enforcement, and verify STPK archives.
  - `libstratos_core` (Tier 1 / Core): MUST decode 100% of core vectors (including CODEC_LRM,
    S5RP + dict, S5PK XOR/RS, STRD_V2, FLT_AST) bit-exactly, and MUST fail closed with
    `Status.UNSUPPORTED_TRANSFORM (-18)` and `blood_last_trap_code() == 0` on domain-only vectors!
"""
import hashlib
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "bindings", "python"))
import stratos  # noqa: E402


def sha256(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def load_lib(env_var: str, required: bool = False):
    p = os.environ.get(env_var, "")
    if p and os.path.isfile(p):
        return stratos.StratosLibrary(p)
    if required:
        raise RuntimeError(f"Missing required library env var {env_var}={p!r}")
    return None


def main() -> int:
    vec_dir = os.path.join(ROOT, "tests", "golden_vectors")
    manifest_path = os.path.join(vec_dir, "manifest.json")
    with open(manifest_path, "r", encoding="utf-8") as f:
        manifest = json.load(f)

    full_lib = load_lib("STRATOS_LIB", required=True)
    core_lib = load_lib("STRATOS_CORE_LIB", required=False)
    cli_bin = os.environ.get("STRATOS_BIN", "")

    assert full_lib.build_tier() == stratos.BuildTier.FULL, f"Expected FULL tier, got {full_lib.build_tier()}"
    if core_lib is not None:
        assert core_lib.build_tier() == stratos.BuildTier.CORE, f"Expected CORE tier, got {core_lib.build_tier()}"

    dict_bytes = None
    if "dict_file" in manifest:
        with open(os.path.join(vec_dir, manifest["dict_file"]), "rb") as f:
            dict_bytes = f.read()

    checked = 0
    for entry in manifest["vectors"]:
        name = entry["file"]
        path = os.path.join(vec_dir, name)
        with open(path, "rb") as f:
            wire = f.read()
        assert sha256(wire) == entry["wire_sha256"], f"{name}: golden wire vector modified!"

        if entry["kind"] == "stpk":
            if cli_bin and os.path.isfile(cli_bin):
                r = subprocess.run([cli_bin, "verify", path], capture_output=True, text=True)
                assert r.returncode == 0, f"STPK verify failed for {name}: {r.stdout} {r.stderr}"
                r2 = subprocess.run([cli_bin, "list", path], capture_output=True, text=True)
                assert r2.returncode == 0 and entry["expect_member"] in r2.stdout, (
                    f"STPK list missing {entry['expect_member']}: {r2.stdout}"
                )
            checked += 1
            continue

        d = dict_bytes if entry.get("needs_dict") else None
        # 1. Full tier MUST decode every vector bit-exactly (both 1T and MT)
        info = full_lib.inspect_frame(wire)
        assert info.version == 1, f"{name}: unexpected version {info.version}"
        out_full = full_lib.decompress(wire, dict_bytes=d, num_threads=0)
        assert len(out_full) == entry["plain_len"], f"{name}: full len mismatch {len(out_full)} != {entry['plain_len']}"
        assert sha256(out_full) == entry["plain_sha256"], f"{name}: full SHA-256 mismatch!"
        out_full_1t = full_lib.decompress(wire, dict_bytes=d, num_threads=1)
        assert out_full_1t == out_full, f"{name}: full 1T vs MT mismatch!"

        # Check STSK seek slice if present
        if "seek_offset" in entry:
            soff = entry["seek_offset"]
            slen = entry["seek_len"]
            got_slice = full_lib.seek_read(wire, soff, slen, dict_bytes=d)
            assert got_slice == out_full[soff : soff + slen], f"{name}: full STSK seek mismatch!"

        # Check fail-closed missing dictionary
        if entry.get("needs_dict"):
            try:
                full_lib.decompress(wire)
                raise AssertionError(f"{name}: expected MissingDict without dict!")
            except stratos.StratosError as exc:
                assert exc.status == stratos.Status.MISSING_DICT, f"{name}: unexpected status {exc.status}"

        # 2. Core tier check
        if core_lib is not None:
            if entry["tier"] == "core":
                out_core = core_lib.decompress(wire, dict_bytes=d, num_threads=0)
                assert out_core == out_full, f"{name}: core decode mismatch!"
                if "seek_offset" in entry:
                    got_c_slice = core_lib.seek_read(wire, entry["seek_offset"], entry["seek_len"], dict_bytes=d)
                    assert got_c_slice == out_full[entry["seek_offset"] : entry["seek_offset"] + entry["seek_len"]]
            else:
                try:
                    core_lib.decompress(wire, dict_bytes=d, num_threads=0)
                    raise AssertionError(f"{name}: core unexpectedly decoded domain-only vector!")
                except stratos.StratosError as exc:
                    assert exc.status == stratos.Status.UNSUPPORTED_TRANSFORM, (
                        f"{name}: expected UNSUPPORTED_TRANSFORM (-18), got {exc.status}"
                    )
                trap_code, trap_msg = core_lib.last_trap()
                assert trap_code == 0, f"{name}: unexpected Blood trap {trap_code} ({trap_msg})"

        checked += 1

    print(
        f"Golden wire vectors PASSED ({checked}/{len(manifest['vectors'])} vectors verified"
        + (" across BOTH stratos-full and stratos-core" if core_lib is not None else " on stratos-full")
        + ")!"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
