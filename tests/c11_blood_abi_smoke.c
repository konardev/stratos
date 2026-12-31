/* Strict C11 end-to-end integration test for the Pure-Blood STRATOS cdylib ABI (v1.3). */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stratos_blood.h"

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if (!(cond)) {                                                         \
            int32_t _tc = blood_last_trap_code();                              \
            const char *_tm = _tc ? blood_last_trap_msg() : NULL;              \
            fprintf(stderr, "FAIL [%s:%d]: %s (trap=%d msg=%s)\n",             \
                    __FILE__, __LINE__, (msg), _tc, _tm ? _tm : "");           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static void fill_text(uint8_t *buf, size_t n) {
    static const char pat[] =
        "{\"ts\":1735520000,\"svc\":\"stratos-edge\",\"lvl\":\"INFO\","
        "\"msg\":\"wide-stripe LCH-FFT + FWHT Reed-Solomon verified\",\"ok\":true}\n";
    size_t plen = sizeof(pat) - 1;
    for (size_t i = 0; i < n; i++) {
        buf[i] = (uint8_t)(pat[i % plen] ^ ((i >> 11) & 7));
    }
}

int main(void) {
    /* 1. ABI version & build tier (v1.3: 1=CORE, 2=FULL) */
    uint32_t ver = stratos_abi_version();
    CHECK(ver == ((1u << 16) | 3u), "ABI version must be 1.3");
    uint32_t tier = stratos_build_tier();
    CHECK(tier == 1u || tier == 2u, "build tier must be CORE(1) or FULL(2)");
#ifdef STRATOS_EXPECT_TIER
    CHECK(tier == (uint32_t)(STRATOS_EXPECT_TIER), "build tier matches expected target");
#endif

    /* 2. Compress + inspect + O(1) STSK seek + decompress */
    const size_t n = 200000;
    uint8_t *src = (uint8_t *)malloc(n);
    uint8_t *out = (uint8_t *)malloc(n);
    CHECK(src != NULL && out != NULL, "malloc src/out");
    fill_text(src, n);

    const uint32_t flags = 7u; /* SEEK | FRAME_CHECK_32 | STREAM_DIGEST */
    uint64_t bnd = stratos_compress_bound_ex(n, 3 /*FAST*/, 0 /*STORAGE*/, flags, 65536u, 0u, 0u);
    uint8_t *cbuf = (uint8_t *)malloc((size_t)bnd);
    CHECK(cbuf != NULL, "malloc cbuf");

    int64_t csz = stratos_compress_ex(
        src, n, cbuf, (size_t)bnd, NULL, 0, 3 /*FAST*/, 0 /*STORAGE*/, flags, 65536u, 0u, 0u, 0u);
    CHECK(csz > 0 && (size_t)csz < n, "STR5-FAST compress succeeded and shrank");

    stratos_FrameInfoC info;
    memset(&info, 0, sizeof(info));
    CHECK(stratos_inspect_frame(cbuf, (size_t)csz, &info) == 0, "inspect_frame ok");
    CHECK(info.format == 1 && info.version == 1 && info.content_size == n, "inspect_frame metadata exact");

    uint8_t seek_buf[4096];
    int64_t sread = stratos_seek_read_buf(cbuf, (size_t)csz, 70000u, seek_buf, sizeof(seek_buf), NULL, 0);
    CHECK(sread == (int64_t)sizeof(seek_buf), "seek_read_buf returned 4096 bytes");
    CHECK(memcmp(seek_buf, src + 70000u, sizeof(seek_buf)) == 0, "seek_read_buf bit-exact");

    int64_t dsz = stratos_decompress_buf(cbuf, (size_t)csz, out, n, 0u);
    CHECK(dsz == (int64_t)n && memcmp(out, src, n) == 0, "decompress_buf bit-exact");

    /* 3. FASTCOVER Dict train + dict-enabled RPC + fail-closed missing-dict check */
    const uint64_t slens[4] = {4096u, 4096u, 4096u, 4096u};
    uint8_t dict_buf[8192];
    int64_t dlen = stratos_dict_train(src, 16384u, slens, 4u, 4096u, dict_buf, sizeof(dict_buf));
    CHECK(dlen > 0 && (size_t)dlen <= 4096u, "dict_train succeeded");

    uint8_t rbuf[8192];
    int64_t rsz = stratos_compress_ex(
        src, 4096u, rbuf, sizeof(rbuf), dict_buf, (size_t)dlen, 2 /*RPC_RATIO*/, 2 /*RPC_COMPACT*/, 2u, 0u, 0u, 0u, 1u);
    CHECK(rsz > 0 && rsz < 4096, "dict RPC-T1 compress succeeded");

    uint8_t rout[4096];
    CHECK(stratos_decompress_ex(rbuf, (size_t)rsz, rout, sizeof(rout), NULL, 0, 1u) < 0,
          "missing dict must fail closed");
    int64_t rdsz = stratos_decompress_ex(rbuf, (size_t)rsz, rout, sizeof(rout), dict_buf, (size_t)dlen, 1u);
    CHECK(rdsz == 4096 && memcmp(rout, src, 4096u) == 0, "dict RPC-T1 decompress bit-exact");

    /* 3b. Dictionary-accelerated STR5-FAST (16 KiB frames + STSK seek + fail-closed missing/wrong dict) */
    {
        uint8_t *dcbuf = (uint8_t *)malloc((size_t)bnd);
        CHECK(dcbuf != NULL, "malloc dcbuf");
        int64_t dcsz = stratos_compress_ex(
            src, n, dcbuf, (size_t)bnd, dict_buf, (size_t)dlen, 3 /*FAST*/, 0 /*STORAGE*/, flags, 16384u, 0u, 0u, 0u);
        CHECK(dcsz > 0 && (size_t)dcsz < n, "dict STR5-FAST compress ok");
        stratos_FrameInfoC dinfo;
        memset(&dinfo, 0, sizeof(dinfo));
        CHECK(stratos_inspect_frame(dcbuf, (size_t)dcsz, &dinfo) == 0 && dinfo.dict_id != 0u,
              "dict STR5-FAST inspect_frame dict_id != 0");
        CHECK(stratos_decompress_ex(dcbuf, (size_t)dcsz, out, n, NULL, 0, 0u) < 0,
              "dict STR5-FAST missing dict fails closed");
        uint8_t wrong_dict[64];
        memset(wrong_dict, 0x5Au, sizeof(wrong_dict));
        CHECK(stratos_decompress_ex(dcbuf, (size_t)dcsz, out, n, wrong_dict, sizeof(wrong_dict), 0u) < 0,
              "dict STR5-FAST wrong dict fails closed");
        int64_t ddsz = stratos_decompress_ex(dcbuf, (size_t)dcsz, out, n, dict_buf, (size_t)dlen, 0u);
        CHECK(ddsz == (int64_t)n && memcmp(out, src, n) == 0, "dict STR5-FAST decompress bit-exact");
        int64_t dsread = stratos_seek_read_buf(dcbuf, (size_t)dcsz, 70000u, seek_buf, sizeof(seek_buf), dict_buf, (size_t)dlen);
        CHECK(dsread == (int64_t)sizeof(seek_buf) && memcmp(seek_buf, src + 70000u, sizeof(seek_buf)) == 0,
              "dict STR5-FAST STSK seek_read_buf bit-exact");
        free(dcbuf);
    }

    /* 4. Adaptive link selector */
    stratos_LinkHintC lh = {1000u, 200u, 30000u, 16384u, 0u, 0u, 0u, 0u};
    stratos_SelectedParamsC sp;
    memset(&sp, 0, sizeof(sp));
    CHECK(stratos_select_params(&lh, src, 4096u, &sp) == 0, "select_params ok");
    CHECK(sp.tx_mode == 4 && sp.fec_group_m == 2, "select_params chose FecGroup RS M=2");

    /* 5. Wide-Stripe High-Rate LCH-FFT RS(224, 32) dropping all 32 shards */
    {
        const uint32_t k = 224u, m = 32u;
        const uint64_t sl = 2048u;
        uint8_t *data = (uint8_t *)malloc((size_t)k * (size_t)sl);
        uint8_t *par = (uint8_t *)malloc((size_t)m * (size_t)sl);
        uint8_t *all = (uint8_t *)malloc((size_t)(k + m) * (size_t)sl);
        uint8_t mask[256];
        CHECK(data != NULL && par != NULL && all != NULL, "malloc RS(224,32)");
        for (size_t i = 0; i < (size_t)k * (size_t)sl; i++) {
            data[i] = (uint8_t)((i * 131u + (i >> 6) * 23u + 0x3Cu) & 0xFFu);
        }
        CHECK(stratos_rs_wide_encode(data, (size_t)k * (size_t)sl, par, (size_t)m * (size_t)sl, k, m, sl, 0u) == 0
              && blood_last_trap_code() == 0,
              "RS(224,32) encode ok");
        memcpy(all, par, (size_t)m * (size_t)sl);
        memcpy(all + (size_t)m * (size_t)sl, data, (size_t)k * (size_t)sl);
        memset(mask, 1, sizeof(mask));
        for (uint32_t d = 0; d < m; d++) {
            uint32_t idx = m + d * 3u;
            mask[idx] = 0u;
            memset(all + (size_t)idx * (size_t)sl, 0xAA, (size_t)sl);
        }
        CHECK(stratos_rs_wide_reconstruct(all, (size_t)(k + m) * (size_t)sl, mask, k + m, k, m, sl, 0u) == 0
              && blood_last_trap_code() == 0,
              "RS(224,32) 32-drop LCH-FFT reconstruct ok");
        if (memcmp(all + (size_t)m * (size_t)sl, data, (size_t)k * (size_t)sl) != 0) {
            fprintf(stderr, "RS(224,32) got[0..4]=%02x %02x %02x %02x exp[0..4]=%02x %02x %02x %02x\n",
                all[(size_t)m * (size_t)sl], all[(size_t)m * (size_t)sl + 1],
                all[(size_t)m * (size_t)sl + 2], all[(size_t)m * (size_t)sl + 3],
                data[0], data[1], data[2], data[3]);
        }
        CHECK(memcmp(all + (size_t)m * (size_t)sl, data, (size_t)k * (size_t)sl) == 0,
              "RS(224,32) 32-drop bit-exact");
        free(data);
        free(par);
        free(all);
    }

    /* 6. Wide-Stripe Heavy-Burst FWHT + LCH-FFT RS(192, 64) dropping all 64 shards */
    {
        const uint32_t k = 192u, m = 64u;
        const uint64_t sl = 1024u;
        uint8_t *data = (uint8_t *)malloc((size_t)k * (size_t)sl);
        uint8_t *par = (uint8_t *)malloc((size_t)m * (size_t)sl);
        uint8_t *all = (uint8_t *)malloc((size_t)(k + m) * (size_t)sl);
        uint8_t mask[256];
        CHECK(data != NULL && par != NULL && all != NULL, "malloc RS(192,64)");
        for (size_t i = 0; i < (size_t)k * (size_t)sl; i++) {
            data[i] = (uint8_t)((i * 97u + (i >> 5) * 41u + 0x71u) & 0xFFu);
        }
        CHECK(stratos_rs_wide_encode(data, (size_t)k * (size_t)sl, par, (size_t)m * (size_t)sl, k, m, sl, 0u) == 0,
              "RS(192,64) encode ok");
        memcpy(all, par, (size_t)m * (size_t)sl);
        memcpy(all + (size_t)m * (size_t)sl, data, (size_t)k * (size_t)sl);
        memset(mask, 1, sizeof(mask));
        for (uint32_t d = 0; d < m; d++) {
            uint32_t idx = m + d * 2u;
            mask[idx] = 0u;
            memset(all + (size_t)idx * (size_t)sl, 0x55, (size_t)sl);
        }
        CHECK(stratos_rs_wide_reconstruct(all, (size_t)(k + m) * (size_t)sl, mask, k + m, k, m, sl, 0u) == 0,
              "RS(192,64) 64-drop FWHT+LCH-FFT reconstruct ok");
        CHECK(memcmp(all + (size_t)m * (size_t)sl, data, (size_t)k * (size_t)sl) == 0,
              "RS(192,64) 64-drop bit-exact");
        free(data);
        free(par);
        free(all);
    }

    /* 7. Stack-owned 64-byte StreamStateC incremental streaming (sockets / pipes / async, 0 heap handles!) */
    {
        stratos_StreamStateC enc_st;
        memset(&enc_st, 0, sizeof(enc_st));
        uint8_t *stream_wire = (uint8_t *)malloc((size_t)bnd + 4096u);
        CHECK(stream_wire != NULL, "malloc stream_wire");
        size_t wpos = 0;

        int64_t hn = stratos_stream_enc_init(
            &enc_st, stream_wire, 64u, dict_buf, (size_t)dlen, 3 /*FAST*/, 6u /*CHK32|DIGEST*/, 32768u, (uint64_t)n);
        CHECK(hn == 32 && enc_st.phase == 1 && enc_st.dict_id != 0u, "stream_enc_init ok");
        wpos += (size_t)hn;

        /* Feed input in 3 irregular chunks */
        const size_t chunks[3] = {70000u, 65000u, n - 135000u};
        size_t soff = 0;
        for (int ci = 0; ci < 3; ci++) {
            int64_t bn = stratos_stream_enc_block(
                &enc_st, src + soff, chunks[ci], stream_wire + wpos, (size_t)bnd + 4096u - wpos,
                dict_buf, (size_t)dlen, 0u);
            CHECK(bn > 0, "stream_enc_block ok");
            wpos += (size_t)bn;
            soff += chunks[ci];
        }
        int64_t tn = stratos_stream_enc_finish(&enc_st, stream_wire + wpos, 64u);
        CHECK(tn == 24 && enc_st.phase == 2 && enc_st.total_in == (uint64_t)n, "stream_enc_finish ok");
        wpos += (size_t)tn;

        /* Wire-compatible with one-shot decompress */
        int64_t ods = stratos_decompress_ex(stream_wire, wpos, out, n, dict_buf, (size_t)dlen, 0u);
        CHECK(ods == (int64_t)n && memcmp(out, src, n) == 0, "stream wire decodes one-shot bit-exact");

        /* Incremental frame-by-frame decode + NeedMoreInput check */
        stratos_StreamStateC dec_st;
        memset(&dec_st, 0, sizeof(dec_st));
        CHECK(stratos_stream_dec_init(&dec_st, stream_wire, 32u, NULL, 0) < 0,
              "stream_dec_init missing dict must fail closed");
        CHECK(stratos_stream_dec_init(&dec_st, stream_wire, 32u, dict_buf, (size_t)dlen) == 0,
              "stream_dec_init ok");

        size_t rpos = 32u, opos = 0u;
        uint64_t consumed = 0u;
        CHECK(stratos_stream_dec_frame(&dec_st, stream_wire + rpos, 10u, out, n, dict_buf, (size_t)dlen, &consumed, 0u) < 0
              && consumed == 0u, "partial frame returns NeedMoreInput");
        for (;;) {
            int64_t got = stratos_stream_dec_frame(
                &dec_st, stream_wire + rpos, wpos - rpos, out + opos, n - opos,
                dict_buf, (size_t)dlen, &consumed, 0u);
            CHECK(got >= 0 && consumed > 0u, "stream_dec_frame ok");
            rpos += (size_t)consumed;
            if (got == 0) break;
            opos += (size_t)got;
        }
        CHECK(dec_st.phase == 4 && rpos == wpos && opos == n && memcmp(out, src, n) == 0,
              "stream_dec_frame bit-exact");
        free(stream_wire);
    }

    /* 8. Zero-unsafe bounded-RAM file-to-file streaming (STR5+STSK+Dict <4 MiB & S5PK RS(4,2) <256 KiB!) */
    {
        const char *f_in = "_c11_v12_in.bin";
        const char *f_s5 = "_c11_v12_out.s5";
        const char *f_re = "_c11_v12_rest.bin";
        const char *f_fc = "_c11_v12_fec.s5pk";
        const char *f_rf = "_c11_v12_rest_fec.bin";
        FILE *fp = fopen(f_in, "wb");
        CHECK(fp != NULL && fwrite(src, 1, n, fp) == n && fclose(fp) == 0, "write temp input file");

        uint64_t pk_enc = 0u, pk_dec = 0u;
        int64_t fc = stratos_compress_file(
            f_in, f_s5, dict_buf, (size_t)dlen, 3 /*FAST*/, 0 /*STORAGE*/, flags, 32768u, 0u, 0u, &pk_enc);
        CHECK(fc > 0 && (size_t)fc < n && pk_enc > 0u && pk_enc < 4194304u,
              "stratos_compress_file STR5+STSK+Dict bounded <4 MiB");
        CHECK(stratos_decompress_file(f_s5, f_re, NULL, 0, &pk_dec) < 0,
              "stratos_decompress_file missing dict fails closed");
        int64_t fd = stratos_decompress_file(f_s5, f_re, dict_buf, (size_t)dlen, &pk_dec);
        CHECK(fd == (int64_t)n && pk_dec > 0u && pk_dec < 2097152u,
              "stratos_decompress_file STR5+STSK+Dict bounded");
        fp = fopen(f_re, "rb");
        CHECK(fp != NULL && fread(out, 1, n, fp) == n && fclose(fp) == 0 && memcmp(out, src, n) == 0,
              "stratos_decompress_file bit-exact");

        int64_t ffec = stratos_compress_file(
            f_in, f_fc, NULL, 0, 1 /*RPC*/, 4 /*FEC_GROUP*/, 2u, 8192u, 4u, 2u, &pk_enc);
        CHECK(ffec > 0 && pk_enc > 0u && pk_enc < 262144u,
              "stratos_compress_file S5PK RS(4,2) bounded <256 KiB");
        int64_t dfec = stratos_decompress_file(f_fc, f_rf, NULL, 0, &pk_dec);
        CHECK(dfec == (int64_t)n && pk_dec > 0u && pk_dec < 262144u,
              "stratos_decompress_file S5PK RS(4,2) bounded <256 KiB");
        fp = fopen(f_rf, "rb");
        CHECK(fp != NULL && fread(out, 1, n, fp) == n && fclose(fp) == 0 && memcmp(out, src, n) == 0,
              "stratos_decompress_file S5PK RS(4,2) bit-exact");

        remove(f_in);
        remove(f_s5);
        remove(f_re);
        remove(f_fc);
        remove(f_rf);
    }

    CHECK(blood_last_trap_code() == 0, "zero traps recorded");
    free(cbuf);
    free(out);
    free(src);
    printf("C11 Blood ABI v1.3 smoke test PASSED (tier=%s(%u), all 21 exports + StreamStateC + File Streaming + RS(224,32) + RS(192,64) verified)!\n",
           tier == 1u ? "CORE" : "FULL", tier);
    return 0;
}
