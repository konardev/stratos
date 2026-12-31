"""End-to-end test suite for the zero-dependency Python 3 ctypes bindings (all 21 C11 ABI v1.3 exports)."""

import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "bindings" / "python"))

import stratos  # noqa: E402


def _make_ndjson(n_bytes: int) -> bytes:
    pat = (
        b'{"ts":1735520000,"svc":"stratos-py","lvl":"INFO",'
        b'"msg":"pure-blood zero-unsafe ctypes ABI v1.2 verified","ok":true}\n'
    )
    out = bytearray(n_bytes)
    plen = len(pat)
    for i in range(n_bytes):
        out[i] = pat[i % plen] ^ ((i >> 11) & 7)
    return bytes(out)


class TestStratosPythonBindings(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.lib = stratos.load_library()
        cls.sample = _make_ndjson(200_000)

    def test_01_abi_version(self) -> None:
        self.assertEqual(self.lib.abi_version(), (1, 3))
        self.assertEqual(stratos.abi_version(), (1, 3))
        self.assertIn(self.lib.build_tier(), (stratos.BuildTier.CORE, stratos.BuildTier.FULL))
        self.assertEqual(stratos.build_tier(), self.lib.build_tier())

    def test_02_compress_inspect_seek_decompress(self) -> None:
        comp = self.lib.compress(
            self.sample,
            profile=stratos.Profile.FAST,
            tx_mode=stratos.TxMode.STORAGE,
            flags=stratos.Flag.DEFAULT_STORAGE,
            block_size=65_536,
        )
        self.assertLess(len(comp), len(self.sample))
        info = self.lib.inspect_frame(comp)
        self.assertEqual(info.format, stratos.Format.STR5)
        self.assertEqual(info.version, 1)
        self.assertEqual(info.content_size, len(self.sample))
        self.assertEqual(info.dict_id, 0)

        sl = self.lib.seek_read(comp, 70_000, 4_096)
        self.assertEqual(sl, self.sample[70_000:74_096])

        dec = self.lib.decompress(comp)
        self.assertEqual(dec, self.sample)

    def test_03_all_profiles_roundtrip(self) -> None:
        small = self.sample[:32_768]
        for prof in (
            stratos.Profile.TURBO,
            stratos.Profile.FAST,
            stratos.Profile.BALANCED,
            stratos.Profile.HIGH,
            stratos.Profile.ARCHIVAL_FAST,
            stratos.Profile.ARCHIVAL_MAX,
        ):
            c = self.lib.compress(small, profile=prof)
            self.assertEqual(self.lib.decompress(c), small, f"profile {prof.name} mismatch")

    def test_04_dict_train_rpc_and_str5_fail_closed(self) -> None:
        samples = [self.sample[i * 4096:(i + 1) * 4096] for i in range(4)]
        d = self.lib.train_dict(samples, max_dict_bytes=4096)
        self.assertGreater(len(d), 0)
        self.assertLessEqual(len(d), 4096)

        # S5RP dict RPC-T1
        msg = self.sample[:4096]
        rc = self.lib.compress(
            msg,
            profile=stratos.Profile.RPC_RATIO,
            tx_mode=stratos.TxMode.RPC_COMPACT,
            flags=stratos.Flag.FRAME_CHECK_32,
            dict_bytes=d,
            num_threads=1,
        )
        self.assertLess(len(rc), len(msg))
        with self.assertRaises(stratos.StratosError) as ctx:
            self.lib.decompress(rc, num_threads=1)
        self.assertEqual(ctx.exception.status, stratos.Status.MISSING_DICT)
        self.assertEqual(self.lib.decompress(rc, dict_bytes=d, num_threads=1), msg)

        # STR5-FAST dict + STSK seek + wrong dict rejection
        sc = self.lib.compress(
            self.sample,
            profile=stratos.Profile.FAST,
            flags=stratos.Flag.DEFAULT_STORAGE,
            block_size=16_384,
            dict_bytes=d,
        )
        info = self.lib.inspect_frame(sc)
        self.assertNotEqual(info.dict_id, 0)
        with self.assertRaises(stratos.StratosError) as ctx2:
            self.lib.decompress(sc, dict_bytes=b"\x5a" * 64)
        self.assertEqual(ctx2.exception.status, stratos.Status.DICT_MISMATCH)
        self.assertEqual(self.lib.decompress(sc, dict_bytes=d), self.sample)
        self.assertEqual(self.lib.seek_read(sc, 70_000, 4_096, dict_bytes=d), self.sample[70_000:74_096])

    def test_05_select_params(self) -> None:
        sp = self.lib.select_params(
            stratos.LinkHint(link_mbps=1000, latency_budget_us=200, loss_rate_ppm=30_000, payload_bytes=16_384),
            self.sample[:4096],
        )
        self.assertEqual(sp.tx_mode, stratos.TxMode.FEC_GROUP)
        self.assertEqual(sp.fec_group_m, 2)

    def test_06_incremental_stream_state_c(self) -> None:
        samples = [self.sample[i * 4096:(i + 1) * 4096] for i in range(4)]
        d = self.lib.train_dict(samples, max_dict_bytes=4096)

        enc = self.lib.stream_encoder(
            profile=stratos.Profile.FAST,
            flags=stratos.Flag.FRAME_CHECK_32 | stratos.Flag.STREAM_DIGEST,
            block_size=32_768,
            pledged_size=len(self.sample),
            dict_bytes=d,
        )
        wire = bytearray(enc.init_header())
        self.assertEqual(len(wire), stratos.STR5_HDR_BYTES)
        self.assertEqual(enc.phase, 1)

        wire.extend(enc.compress_block(self.sample[:70_000]))
        wire.extend(enc.compress_block(self.sample[70_000:135_000]))
        wire.extend(enc.compress_block(self.sample[135_000:]))
        wire.extend(enc.finish())
        self.assertEqual(enc.phase, 2)
        self.assertEqual(enc.total_in, len(self.sample))

        # Wire-compatible with one-shot decompress
        self.assertEqual(self.lib.decompress(bytes(wire), dict_bytes=d), self.sample)

        # Incremental frame-by-frame decode + NeedMoreInput check
        dec = self.lib.stream_decoder(dict_bytes=d)
        dec.init(bytes(wire[:32]))
        with self.assertRaises(stratos.NeedMoreInputError):
            dec.decompress_frame(bytes(wire[32:42]))

        rpos = 32
        out = bytearray()
        while not dec.finished:
            chunk, consumed = dec.decompress_frame(bytes(wire[rpos:]))
            self.assertGreater(consumed, 0)
            rpos += consumed
            out.extend(chunk)
        self.assertEqual(rpos, len(wire))
        self.assertEqual(bytes(out), self.sample)

    def test_07_bounded_ram_file_streaming(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            f_in = os.path.join(td, "in.bin")
            f_s5 = os.path.join(td, "out.s5")
            f_re = os.path.join(td, "rest.bin")
            f_fc = os.path.join(td, "fec.s5pk")
            f_rf = os.path.join(td, "rest_fec.bin")
            Path(f_in).write_bytes(self.sample)

            c_bytes, pk_enc = self.lib.compress_file(
                f_in, f_s5, profile=stratos.Profile.FAST, block_size=32_768
            )
            self.assertGreater(c_bytes, 0)
            self.assertLess(c_bytes, len(self.sample))
            self.assertLess(pk_enc, 4 * 1024 * 1024)

            d_bytes, pk_dec = self.lib.decompress_file(f_s5, f_re)
            self.assertEqual(d_bytes, len(self.sample))
            self.assertLess(pk_dec, 2 * 1024 * 1024)
            self.assertEqual(Path(f_re).read_bytes(), self.sample)

            _, pk_fec_e = self.lib.compress_file(
                f_in,
                f_fc,
                profile=stratos.Profile.RPC,
                tx_mode=stratos.TxMode.FEC_GROUP,
                flags=stratos.Flag.FRAME_CHECK_32,
                block_size=8_192,
                fec_k=4,
                fec_m=2,
            )
            self.assertLess(pk_fec_e, 256 * 1024)
            d_fec, pk_fec_d = self.lib.decompress_file(f_fc, f_rf)
            self.assertEqual(d_fec, len(self.sample))
            self.assertLess(pk_fec_d, 256 * 1024)
            self.assertEqual(Path(f_rf).read_bytes(), self.sample)

    def test_08_wide_rs_lch_fft_and_fwht(self) -> None:
        for k, m, sl, step in ((224, 32, 1024, 3), (192, 64, 512, 2)):
            data = bytes((i * 131 + (i >> 6) * 23 + 0x3C) & 0xFF for i in range(k * sl))
            par = self.lib.rs_wide_encode(data, k, m, sl)
            all_shards = bytearray(par + data)
            mask = [1] * (k + m)
            for d in range(m):
                idx = m + d * step
                mask[idx] = 0
                all_shards[idx * sl:(idx + 1) * sl] = b"\xaa" * sl
            rec = self.lib.rs_wide_reconstruct(bytes(all_shards), mask, k, m, sl)
            self.assertEqual(rec[m * sl:], data, f"RS({k},{m}) {m}-drop mismatch")

    def test_09_cross_tier_core_and_full(self) -> None:
        core_env = os.environ.get("STRATOS_CORE_LIB")
        core_candidates = [core_env] if core_env else [
            str(ROOT / "build" / "stratos_core.dll"),
            str(ROOT / "build" / "libstratos_core.so"),
            str(ROOT / "build" / "libstratos_core.dylib"),
        ]
        core_path = next((p for p in core_candidates if p and os.path.isfile(p)), None)
        if core_path is None:
            self.skipTest("stratos_core shared library not present")
        core_lib = stratos.StratosLibrary(core_path)
        self.assertEqual(core_lib.abi_version(), (1, 3))
        self.assertEqual(core_lib.build_tier(), stratos.BuildTier.CORE)
        if self.lib.build_tier() != stratos.BuildTier.FULL:
            return
        # 1. Core -> Full roundtrip across all profiles
        for prof in (
            stratos.Profile.TURBO,
            stratos.Profile.FAST,
            stratos.Profile.BALANCED,
            stratos.Profile.HIGH,
            stratos.Profile.ARCHIVAL_FAST,
            stratos.Profile.ARCHIVAL_MAX,
        ):
            c_wire = core_lib.compress(self.sample[:65_536], profile=prof)
            self.assertEqual(self.lib.decompress(c_wire), self.sample[:65_536])
        # 2. Full domain-only NDJSON (COLTEXT_AST) -> Core MUST fail closed with UNSUPPORTED_TRANSFORM (-18)
        ndjson = b"".join(
            f'{{"ts":{1735520000 + i * 10},"svc":"api","lat":{10 + (i % 50)},"ok":true}}\n'.encode()
            for i in range(600)
        )
        for prof in (stratos.Profile.FAST, stratos.Profile.ARCHIVAL_FAST):
            full_wire = self.lib.compress(ndjson, profile=prof)
            self.assertEqual(self.lib.decompress(full_wire), ndjson)
            with self.assertRaises(stratos.StratosError) as ctx:
                core_lib.decompress(full_wire)
            self.assertEqual(ctx.exception.status, stratos.Status.UNSUPPORTED_TRANSFORM)
            self.assertEqual(ctx.exception.code, -18)
            self.assertEqual(core_lib.last_trap()[0], 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
