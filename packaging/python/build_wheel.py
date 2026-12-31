#!/usr/bin/env python3
"""
Zero-dependency PEP 427 platform wheel builder for STRATOS (`stratos` Python package).

Bundles `bindings/python/stratos.py` together with prebuilt `libstratos` (Tier 2 Full)
and `libstratos_core` (Tier 1 Core) shared libraries into a self-contained `.whl` archive
installable with `pip install stratos-<ver>-py3-none-<plat>.whl` (zero compile, zero env vars).
"""
import argparse
import base64
import hashlib
import os
import zipfile


def b64_sha256(data: bytes) -> str:
    digest = hashlib.sha256(data).digest()
    return "sha256=" + base64.urlsafe_b64encode(digest).rstrip(b"=").decode("ascii")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", required=True, help="PEP 440 version (e.g. 1.49.0)")
    ap.add_argument("--plat-tag", required=True, help="Wheel platform tag (e.g. manylinux_2_28_x86_64, manylinux_2_28_aarch64, macosx_14_0_arm64, win_amd64)")
    ap.add_argument("--full-lib", required=True, help="Path to libstratos.so / .dylib / stratos.dll")
    ap.add_argument("--core-lib", required=True, help="Path to libstratos_core.so / .dylib / stratos_core.dll")
    ap.add_argument("--out-dir", required=True, help="Output directory for .whl")
    args = ap.parse_args()

    repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    src_py = os.path.join(repo, "bindings", "python", "stratos.py")
    lic_path = os.path.join(repo, "LICENSE")
    readme_path = os.path.join(repo, "README.md")

    os.makedirs(args.out_dir, exist_ok=True)
    ver = args.version.lstrip("v")
    whl_name = f"stratos-{ver}-py3-none-{args.plat_tag}.whl"
    whl_path = os.path.join(args.out_dir, whl_name)
    dist_info = f"stratos-{ver}.dist-info"

    full_name = os.path.basename(args.full_lib)
    core_name = os.path.basename(args.core_lib)

    init_py = f'''"""STRATOS — Pure-Blood zero-unsafe lossless compression & Reed-Solomon FEC (C11 ABI v1.3)."""
import os as _os

_PKG_DIR = _os.path.dirname(_os.path.abspath(__file__))
_BUNDLED_FULL = _os.path.join(_PKG_DIR, {full_name!r})
_BUNDLED_CORE = _os.path.join(_PKG_DIR, {core_name!r})

if not _os.environ.get("STRATOS_LIB") and _os.path.isfile(_BUNDLED_FULL):
    _os.environ["STRATOS_LIB"] = _BUNDLED_FULL

from ._stratos import *  # noqa: F401,F403
from ._stratos import StratosLibrary


def core_library() -> StratosLibrary:
    """Return a StratosLibrary bound to the bundled lean stratos-core (Tier 1) library."""
    return StratosLibrary(_BUNDLED_CORE)


__version__ = {ver!r}
'''.encode("utf-8")

    metadata = (
        "Metadata-Version: 2.1\n"
        "Name: stratos\n"
        f"Version: {ver}\n"
        "Summary: Pure-Blood zero-unsafe unified lossless compression & Reed-Solomon FEC (Full + Core tiers)\n"
        "Home-page: https://github.com/konardev/stratos\n"
        "License: MIT\n"
        "Requires-Python: >=3.9\n"
        "Description-Content-Type: text/markdown\n\n"
        "STRATOS unified lossless compression library (bundling both `libstratos` Full and `libstratos_core` Lean Core tiers).\n"
    ).encode("utf-8")

    wheel_meta = (
        "Wheel-Version: 1.0\n"
        "Generator: stratos-build-wheel\n"
        "Root-Is-Purelib: false\n"
        f"Tag: py3-none-{args.plat_tag}\n"
    ).encode("utf-8")

    entries = [
        ("stratos/__init__.py", init_py),
        ("stratos/_stratos.py", open(src_py, "rb").read()),
        (f"stratos/{full_name}", open(args.full_lib, "rb").read()),
        (f"stratos/{core_name}", open(args.core_lib, "rb").read()),
        (f"{dist_info}/METADATA", metadata),
        (f"{dist_info}/WHEEL", wheel_meta),
        (f"{dist_info}/LICENSE", open(lic_path, "rb").read()),
    ]
    if os.path.isfile(readme_path):
        pass

    records = []
    with zipfile.ZipFile(whl_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for arcname, data in entries:
            zi = zipfile.ZipInfo(arcname)
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o755 << 16 if arcname.endswith((".so", ".dylib", ".dll")) else 0o644 << 16
            zf.writestr(zi, data)
            records.append(f"{arcname},{b64_sha256(data)},{len(data)}")
        rec_name = f"{dist_info}/RECORD"
        records.append(f"{rec_name},,")
        zf.writestr(rec_name, ("\n".join(records) + "\n").encode("utf-8"))

    print(f"Built wheel: {whl_path} ({os.path.getsize(whl_path):,} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
