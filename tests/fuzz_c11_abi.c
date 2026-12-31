/*
 * Native C11 ABI v1.3 Fuzz Harness for STRATOS (`libstratos` & `libstratos_core`).
 *
 * Build modes:
 *   1. Coverage-guided Clang libFuzzer (Linux / OSS-Fuzz):
 *      clang -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=fuzzer,address \
 *            -I. tests/fuzz_c11_abi.c ./libstratos.so -Wl,-rpath,'$ORIGIN' -o fuzz_c11
 *      ./fuzz_c11 tests/golden_vectors -max_total_time=15 -max_len=65536
 *
 *   2. Standalone corpus + deterministic mutation runner (all OSes incl. Windows/macOS):
 *      clang -std=c11 -O2 -Wall -Wextra -Werror -DSTRATOS_FUZZ_STANDALONE \
 *            -I. tests/fuzz_c11_abi.c ./libstratos.so -Wl,-rpath,'$ORIGIN' -o fuzz_c11_standalone
 *      ./fuzz_c11_standalone 25000 tests/golden_vectors/vec_fast_seek.s5 ...
 *
 * Asserts ZERO traps (`blood_last_trap_code() == 0`), ZERO crashes, and exact round-trip
 * invariance on every single input across both `stratos-full` and `stratos-core`.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__has_include)
#  if __has_include("stratos.h")
#    include "stratos.h"
#  elif __has_include("stratos_blood.h")
#    include "stratos_blood.h"
#  elif __has_include("stratos_core.h")
#    include "stratos_core.h"
#  else
#    error "Missing generated stratos.h / stratos_blood.h / stratos_core.h"
#  endif
#else
#  include "stratos_blood.h"
#endif

static void check_no_trap(const char *where) {
    uint32_t code = blood_last_trap_code();
    if (code != 0u) {
        const char *msg = blood_last_trap_msg();
        fprintf(stderr, "FATAL BLOOD TRAP in %s: code=%u msg=%s\n", where, code, msg ? msg : "(null)");
        abort();
    }
}

static uint8_t g_dec_buf[262144];
static uint8_t g_comp_buf[65536];
static uint8_t g_rt_buf[16384];
static const uint8_t g_fake_dict[64] = {
    'S','T','R','A','T','O','S','_','F','U','Z','Z','_','D','I','C',
    'T','_','P','R','E','F','I','X','_','0','1','2','3','4','5','6',
    '7','8','9','a','b','c','d','e','f','{','"','k','e','y','"',':',
    '"','v','a','l','u','e','"','}',',','\n','[',']',' ','\t','\r','0'
};

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size > 131072u) return 0;

    /* 1. Frame inspection (must never trap or crash on arbitrary bytes) */
    stratos_FrameInfoC info;
    memset(&info, 0, sizeof(info));
    (void)stratos_inspect_frame(data, size, &info);
    check_no_trap("stratos_inspect_frame");

    /* 2. One-shot 1T decompression (no dict) */
    (void)stratos_decompress_buf(data, size, g_dec_buf, sizeof(g_dec_buf), 1u);
    check_no_trap("stratos_decompress_buf(1T)");

    /* 3. One-shot decompression with dictionary */
    (void)stratos_decompress_ex(data, size, g_dec_buf, sizeof(g_dec_buf), g_fake_dict, sizeof(g_fake_dict), 1u);
    check_no_trap("stratos_decompress_ex(dict)");

    /* 4. O(1) STSK random-access seek (even on malformed or non-seek streams) */
    uint64_t seek_off = (size > 0u) ? ((uint64_t)data[0] * 17u) : 0u;
    (void)stratos_seek_read_buf(data, size, seek_off, g_dec_buf, 4096u, NULL, 0u);
    check_no_trap("stratos_seek_read_buf");

    /* 5. Incremental stack-owned 64B StreamStateC decoder */
    if (size >= 32u) {
        stratos_StreamStateC st;
        memset(&st, 0, sizeof(st));
        int32_t rc = stratos_stream_dec_init(&st, data, 32u, NULL, 0u);
        check_no_trap("stratos_stream_dec_init");
        if (rc == 0) {
            size_t pos = 32u;
            for (int frames = 0; frames < 16 && pos < size; frames++) {
                uint64_t consumed = 0u;
                int64_t got = stratos_stream_dec_frame(
                    &st, data + pos, size - pos, g_dec_buf, sizeof(g_dec_buf),
                    NULL, 0u, &consumed, 1u
                );
                check_no_trap("stratos_stream_dec_frame");
                if (got <= 0 || consumed == 0u || pos + consumed > size) break;
                pos += (size_t)consumed;
            }
        }
    }

    /* 6. Wide-stripe RS(K, M) reconstruction fuzzing on tagged inputs */
    if (size >= 32u && (data[0] & 0x0Fu) == 0x0Fu) {
        uint32_t k = 1u + (uint32_t)(data[1] & 7u);
        uint32_t m = 1u + (uint32_t)(data[2] & 3u);
        uint64_t sl = 16u + (uint64_t)(data[3] & 63u);
        uint64_t tot = (uint64_t)(k + m) * sl;
        if (tot <= sizeof(g_dec_buf)) {
            uint8_t mask[16];
            memset(mask, 1, sizeof(mask));
            for (uint32_t i = 0; i < k + m; i++) {
                mask[i] = (uint8_t)((data[4u + (i % 16u)] & 3u) != 0u ? 1u : 0u);
            }
            memset(g_dec_buf, 0, (size_t)tot);
            size_t cp = (size < (size_t)tot) ? size : (size_t)tot;
            memcpy(g_dec_buf, data, cp);
            (void)stratos_rs_wide_reconstruct(g_dec_buf, (size_t)tot, mask, (size_t)(k + m), k, m, sl, 1u);
            check_no_trap("stratos_rs_wide_reconstruct");
        }
    }

    /* 7. Differential round-trip fuzzing on tagged inputs (all profiles incl. FLAG_LONG_RANGE) */
    if (size >= 2u && size <= 8192u && (data[0] & 0x1Fu) == 0x1Eu) {
        static const uint8_t profs[6] = { 1u, 2u, 3u, 5u, 7u, 9u }; /* Rpc, RpcRatio, Fast, High, ArchFast, Turbo */
        uint8_t prof = profs[data[1] % 6u];
        uint8_t tx = (prof <= 2u) ? 2u : 0u;
        uint32_t flags = (prof <= 2u) ? 2u : ((data[1] & 64u) ? (7u | 64u) : 7u);
        const uint8_t *payload = data + 2;
        size_t plen = size - 2u;
        uint64_t bnd = stratos_compress_bound((uint64_t)plen, prof, tx, flags);
        check_no_trap("stratos_compress_bound");
        if (bnd <= sizeof(g_comp_buf)) {
            int64_t csz = stratos_compress_buf(payload, plen, g_comp_buf, sizeof(g_comp_buf), prof, tx, flags, 1u);
            check_no_trap("stratos_compress_buf");
            if (csz > 0) {
                int64_t dsz = stratos_decompress_buf(g_comp_buf, (size_t)csz, g_rt_buf, sizeof(g_rt_buf), 1u);
                check_no_trap("stratos_decompress_buf(roundtrip)");
                if (dsz != (int64_t)plen || (plen > 0u && memcmp(payload, g_rt_buf, plen) != 0)) {
                    fprintf(stderr, "FATAL ROUND-TRIP MISMATCH: prof=%u flags=%u plen=%zu dsz=%lld\n",
                            prof, flags, plen, (long long)dsz);
                    abort();
                }
            }
        }
    }

    return 0;
}

#ifdef STRATOS_FUZZ_STANDALONE
static uint64_t g_rng = 0x9E3779B97F4A7C15ULL;
static uint64_t xorshift64(void) {
    uint64_t x = g_rng;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    g_rng = x;
    return x;
}

typedef struct {
    uint8_t *buf;
    size_t len;
} Seed;

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <num_mutations> <seed_file> [more_seeds ...]\n", argv[0]);
        return 2;
    }
    uint64_t num_muts = strtoull(argv[1], NULL, 10);
    int n_seeds = argc - 2;
    Seed *seeds = (Seed *)calloc((size_t)n_seeds, sizeof(Seed));
    if (!seeds) return 1;

    int loaded = 0;
    for (int i = 0; i < n_seeds; i++) {
        FILE *f = fopen(argv[i + 2], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0 && sz <= 131072L) {
            uint8_t *b = (uint8_t *)malloc((size_t)sz);
            if (b && fread(b, 1, (size_t)sz, f) == (size_t)sz) {
                seeds[loaded].buf = b;
                seeds[loaded].len = (size_t)sz;
                loaded++;
                LLVMFuzzerTestOneInput(b, (size_t)sz);
            } else {
                free(b);
            }
        }
        fclose(f);
    }
    if (loaded == 0) {
        fprintf(stderr, "ERROR: no valid seed files loaded\n");
        free(seeds);
        return 1;
    }

    uint8_t *work = (uint8_t *)malloc(131072u);
    if (!work) { free(seeds); return 1; }

    for (uint64_t it = 0; it < num_muts; it++) {
        Seed s = seeds[xorshift64() % (uint64_t)loaded];
        size_t len = s.len;
        memcpy(work, s.buf, len);
        uint64_t mode = xorshift64() & 7u;
        if (mode == 0u && len > 1u) {
            /* Truncate at random boundary */
            len = (size_t)(xorshift64() % len);
        } else if (mode <= 3u && len > 0u) {
            /* 1..4 random bit/byte flips (preserving or breaking headers) */
            uint64_t nf = 1u + (xorshift64() & 3u);
            for (uint64_t f = 0; f < nf; f++) {
                size_t p = (size_t)(xorshift64() % len);
                work[p] ^= (uint8_t)(1u << (xorshift64() & 7u));
            }
        } else if (mode == 4u && len >= 8u) {
            /* Overwrite u32 length/count field with extreme values */
            static const uint32_t nasty[6] = { 0u, 1u, 0x7FFFFFFFu, 0xFFFFFFFFu, 0x00800001u, 0x00010000u };
            size_t p = (size_t)(xorshift64() % (len - 4u));
            uint32_t v = nasty[xorshift64() % 6u];
            memcpy(work + p, &v, 4u);
        } else if (mode == 5u && loaded > 1) {
            /* Cross-seed polyglot splice */
            Seed s2 = seeds[xorshift64() % (uint64_t)loaded];
            size_t c1 = (len > 4u) ? (4u + (size_t)(xorshift64() % (len - 4u))) : len;
            size_t c2 = (s2.len > 0u) ? (size_t)(xorshift64() % s2.len) : 0u;
            if (c1 + c2 <= 131072u) {
                memcpy(work + c1, s2.buf, c2);
                len = c1 + c2;
            }
        } else if (mode == 6u) {
            /* Pure random round-trip / RS fuzz trigger */
            len = 4u + (size_t)(xorshift64() % 4096u);
            for (size_t j = 0; j < len; j++) work[j] = (uint8_t)(xorshift64() & 0xFFu);
            work[0] = (uint8_t)((it & 1u) ? 0x1Eu : 0x0Fu);
        } else if (len > 36u) {
            /* Payload-only corruption after 32B STR5 header */
            size_t p = 32u + (size_t)(xorshift64() % (len - 32u));
            work[p] = (uint8_t)(xorshift64() & 0xFFu);
        }
        LLVMFuzzerTestOneInput(work, len);
    }

    uint32_t tier = stratos_build_tier();
    printf("Native C11 ABI fuzz PASSED (tier=%s(%u), seeds=%d, mutations=%llu, traps=0)!\n",
           tier == 1u ? "CORE" : "FULL", tier, loaded, (unsigned long long)num_muts);
    free(work);
    for (int i = 0; i < loaded; i++) free(seeds[i].buf);
    free(seeds);
    return 0;
}
#endif
