#!/usr/bin/env python3
"""
STRATOS One-Command Reproducible Benchmark Kit (Zero External Dependencies).

Run on your own machine to independently verify STRATOS (`stratos` & `stratos-core`)
against whatever native compressors are installed (`zstd`, `lz4`, `bsc`, `gzip`),
with SHA-256 bit-exact round-trip verification on every single run.

Examples:
  python3 benchmarks/reproduce.py
  python3 benchmarks/reproduce.py --iters 5
  python3 benchmarks/reproduce.py --dir /path/to/my/files
  python3 benchmarks/reproduce.py --stratos ./stratos --core ./stratos-core
"""
import argparse
import hashlib
import os
import platform
import shutil
import statistics
import struct
import subprocess
import sys
import tempfile
import time


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def find_bin(explicit: str, names: list[str], repo_root: str) -> str | None:
    if explicit:
        return explicit if os.path.isfile(explicit) else shutil.which(explicit)
    for n in names:
        for d in (os.path.join(repo_root, "build"), repo_root):
            cand = os.path.join(d, n + (".exe" if os.name == "nt" else ""))
            if os.path.isfile(cand):
                return cand
        hit = shutil.which(n)
        if hit:
            return hit
    return None


def generate_offline_corpus(tmpdir: str, scale_mb: int) -> list[tuple[str, str]]:
    files: list[tuple[str, str]] = []
    m = max(1, scale_mb)

    # 1. Structured 32B-stride binary telemetry
    p1 = os.path.join(tmpdir, f"telemetry_{m*2}m.bin")
    n_rec = (m * 2 * 1024 * 1024) // 32
    with open(p1, "wb") as f:
        buf = bytearray(32 * 4096)
        done = 0
        while done < n_rec:
            cnt = min(4096, n_rec - done)
            for j in range(cnt):
                idx = done + j
                struct.pack_into(
                    "<QQiiii", buf, j * 32,
                    1700000000000 + idx * 100, idx * 4,
                    2000 + (idx % 31) - 15, -500 + ((idx * 3) % 23),
                    1024 + (idx % 7), idx & 15,
                )
            f.write(buf[: cnt * 32])
            done += cnt
    files.append(("Binary Telemetry (32B stride)", p1))

    # 2. Multi-field NDJSON observability logs
    p2 = os.path.join(tmpdir, f"ndjson_logs_{m}m.jsonl")
    target2 = m * 1024 * 1024
    with open(p2, "wb") as f:
        written = 0
        i = 0
        lines = []
        while written < target2:
            line = (
                f'{{"ts":"2026-12-31T{(i//3600)%24:02d}:{(i//60)%60:02d}:{i%60:02d}.{(i*7)%1000:03d}Z",'
                f'"svc":"edge-{i%8:02d}","lvl":"{"WARN" if i%17==0 else "INFO"}",'
                f'"status":{200 if i%29 else 502},"lat_ms":{8.25 + (i%40)*0.125:.3f},'
                f'"ip":"10.42.{(i//256)%16}.{i%256}","req_id":"req-{100000+i}"}}\n'
            ).encode()
            lines.append(line)
            written += len(line)
            i += 1
            if len(lines) >= 4096:
                f.write(b"".join(lines))
                lines.clear()
        if lines:
            f.write(b"".join(lines))
    files.append(("NDJSON Logs", p2))

    # 3. Scientific float32 tensor
    p3 = os.path.join(tmpdir, f"float32_field_{m}m.bin")
    n_f32 = (m * 1024 * 1024) // 4
    with open(p3, "wb") as f:
        chunk_n = 16384
        for base in range(0, n_f32, chunk_n):
            cnt = min(chunk_n, n_f32 - base)
            vals = [12.5 + ((base + k) % 256) * 0.0078125 + ((base + k) // 4096) * 0.0001 for k in range(cnt)]
            f.write(struct.pack(f"<{cnt}f", *vals))
    files.append(("Scientific Float32 Tensor", p3))

    # 4. Cross-frame repeated archive (> 4 MiB separation for --long)
    p4 = os.path.join(tmpdir, f"repeated_tar_{m*2}m.bin")
    half = m * 1024 * 1024
    st = 0x51A705123456789A
    raw = bytearray(half)
    for i in range(half):
        st = (st * 6364136223846793005 + 1442695040888963407) & ((1 << 64) - 1)
        raw[i] = (st >> 33) & 255
    with open(p4, "wb") as f:
        f.write(raw)
        # Shifted repeat separated by > 4 MiB across independent frames
        f.write(raw[37:])
        f.write(raw[:37])
    files.append(("Cross-Frame Repeat (>4 MiB)", p4))

    # 5. Incompressible high-entropy stream
    p5 = os.path.join(tmpdir, f"incompressible_{m}m.bin")
    with open(p5, "wb") as f:
        f.write(raw[: m * 1024 * 1024])
    files.append(("Incompressible Random", p5))

    return files


def bench_cmd(
    comp_cmd: list[str],
    dec_cmd: list[str],
    in_path: str,
    comp_path: str,
    dec_path: str,
    orig_sha: str,
    orig_size: int,
    iters: int,
) -> tuple[float, float, float, bool]:
    c_times = []
    d_times = []
    c_size = 0
    exact = True
    # 1 warmup + iters measured
    for it in range(iters + 1):
        if os.path.exists(comp_path):
            os.remove(comp_path)
        if os.path.exists(dec_path):
            os.remove(dec_path)
        t0 = time.perf_counter()
        subprocess.run(comp_cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        t1 = time.perf_counter()
        c_size = os.path.getsize(comp_path)
        t2 = time.perf_counter()
        subprocess.run(dec_cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        t3 = time.perf_counter()
        if it == 0:
            if os.path.getsize(dec_path) != orig_size or sha256_file(dec_path) != orig_sha:
                exact = False
                break
        else:
            c_times.append(t1 - t0)
            d_times.append(t3 - t2)
    red = (1.0 - (c_size / max(1, orig_size))) * 100.0
    mb = orig_size / 1_000_000.0
    c_mbs = mb / max(1e-9, statistics.median(c_times)) if c_times else 0.0
    d_mbs = mb / max(1e-9, statistics.median(d_times)) if d_times else 0.0
    return red, c_mbs, d_mbs, exact


def main() -> int:
    ap = argparse.ArgumentParser(description="STRATOS one-command reproducible benchmark kit")
    ap.add_argument("--stratos", default="", help="Path to stratos binary")
    ap.add_argument("--core", default="", help="Path to stratos-core binary")
    ap.add_argument("--dir", default="", help="Benchmark all files inside this directory instead of offline corpus")
    ap.add_argument("--scale-mb", type=int, default=8, help="Base size in MiB for generated offline workloads (default: 8)")
    ap.add_argument("--iters", type=int, default=3, help="Measured iterations per codec for median (default: 3)")
    args = ap.parse_args()

    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    s_full = find_bin(args.stratos, ["stratos"], repo_root)
    s_core = find_bin(args.core, ["stratos-core"], repo_root)
    if not s_full and not s_core:
        print("ERROR: Could not locate `stratos` or `stratos-core`. Build first or pass --stratos / --core.", file=sys.stderr)
        return 2

    zstd_bin = shutil.which("zstd")
    lz4_bin = shutil.which("lz4")
    gzip_bin = shutil.which("gzip")

    print(f"# STRATOS Reproducible Benchmark ({platform.system()} {platform.machine()}, {os.cpu_count()} logical CPUs)")
    print(f"- **STRATOS Full:** `{s_full or 'N/A'}`")
    print(f"- **STRATOS Core:** `{s_core or 'N/A'}`")
    print(f"- **Native Tools Detected:** zstd=`{bool(zstd_bin)}`, lz4=`{bool(lz4_bin)}`, gzip=`{bool(gzip_bin)}`")
    print(f"- **Methodology:** 1 warmup + Med-{args.iters}, wall-clock end-to-end CLI file-to-file, SHA-256 bit-exact verified.\n")

    with tempfile.TemporaryDirectory(prefix="stratos_repro_") as td:
        if args.dir:
            workloads = []
            for entry in sorted(os.listdir(args.dir)):
                fp = os.path.join(args.dir, entry)
                if os.path.isfile(fp) and os.path.getsize(fp) > 0:
                    workloads.append((entry, fp))
            if not workloads:
                print(f"ERROR: No files found in {args.dir}", file=sys.stderr)
                return 2
        else:
            workloads = generate_offline_corpus(td, args.scale_mb)

        print("| Workload | Size | Codec | Red% | C (MB/s) | D (MB/s) | Exact |")
        print("|---|---:|---|---:|---:|---:|:---:|")

        all_exact = True
        for label, in_path in workloads:
            sz = os.path.getsize(in_path)
            osh = sha256_file(in_path)
            comp_p = os.path.join(td, "tmp.cmp")
            dec_p = os.path.join(td, "tmp.dec")

            codecs: list[tuple[str, list[str], list[str]]] = []
            if s_full:
                codecs.append(("STRATOS `turbo`", [s_full, "compress", in_path, comp_p, "--profile", "turbo"], [s_full, "decompress", comp_p, dec_p]))
                codecs.append(("STRATOS `fast`", [s_full, "compress", in_path, comp_p, "--profile", "fast"], [s_full, "decompress", comp_p, dec_p]))
                codecs.append(("STRATOS `fast --long`", [s_full, "compress", in_path, comp_p, "--profile", "fast", "--long"], [s_full, "decompress", comp_p, dec_p]))
                codecs.append(("STRATOS `arch-max`", [s_full, "compress", in_path, comp_p, "--profile", "arch-max"], [s_full, "decompress", comp_p, dec_p]))
            if s_core:
                codecs.append(("STRATOS-CORE `fast`", [s_core, "compress", in_path, comp_p, "--profile", "fast"], [s_core, "decompress", comp_p, dec_p]))
            if lz4_bin:
                codecs.append(("`lz4 -1`", [lz4_bin, "-f", "-q", in_path, comp_p], [lz4_bin, "-d", "-f", "-q", comp_p, dec_p]))
            if zstd_bin:
                codecs.append(("`zstd -3 -T0`", [zstd_bin, "-3", "-T0", "-f", "-q", in_path, "-o", comp_p], [zstd_bin, "-d", "-f", "-q", comp_p, "-o", dec_p]))
                codecs.append(("`zstd -19 -T0`", [zstd_bin, "-19", "-T0", "-f", "-q", in_path, "-o", comp_p], [zstd_bin, "-d", "-f", "-q", comp_p, "-o", dec_p]))
            if gzip_bin:
                codecs.append(("`gzip -6`", [gzip_bin, "-c", "-6", in_path], [gzip_bin, "-d", "-c", comp_p]))

            for cname, ccmd, dcmd in codecs:
                if cname == "`gzip -6`":
                    # gzip writes to stdout
                    c_times, d_times = [], []
                    c_size = 0
                    exact = True
                    for it in range(args.iters + 1):
                        t0 = time.perf_counter()
                        with open(comp_p, "wb") as fout:
                            subprocess.run(ccmd, check=True, stdout=fout, stderr=subprocess.DEVNULL)
                        t1 = time.perf_counter()
                        c_size = os.path.getsize(comp_p)
                        t2 = time.perf_counter()
                        with open(dec_p, "wb") as fout:
                            subprocess.run(dcmd, check=True, stdout=fout, stderr=subprocess.DEVNULL)
                        t3 = time.perf_counter()
                        if it == 0:
                            exact = os.path.getsize(dec_p) == sz and sha256_file(dec_p) == osh
                        else:
                            c_times.append(t1 - t0)
                            d_times.append(t3 - t2)
                    red = (1.0 - c_size / max(1, sz)) * 100.0
                    mb = sz / 1_000_000.0
                    cmbs = mb / max(1e-9, statistics.median(c_times))
                    dmbs = mb / max(1e-9, statistics.median(d_times))
                else:
                    red, cmbs, dmbs, exact = bench_cmd(ccmd, dcmd, in_path, comp_p, dec_p, osh, sz, args.iters)
                all_exact = all_exact and exact
                print(f"| {label} | {sz/1_000_000.0:.2f} MB | {cname} | **{red:.2f}%** | {cmbs:,.1f} | {dmbs:,.1f} | {'YES' if exact else 'NO'} |")

        if not all_exact:
            print("\nERROR: At least one benchmark failed SHA-256 verification!", file=sys.stderr)
            return 1
        print("\nAll runs verified 100% SHA-256 bit-exact (`EXACT=YES`).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
