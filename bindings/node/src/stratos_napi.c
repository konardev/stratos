/* STRATOS — Zero-Dependency Native Node-API v8 C11 Addon (Pure-Blood C11 ABI v1.3)
 *
 * Compiles cleanly with `clang -std=c11 -O2 -Wall -Wextra -Werror` on Linux, macOS,
 * and Windows with ZERO `node-gyp`, ZERO downloaded Node headers, and ZERO `npm` deps:
 * Node.js invokes `napi_register_module_v1` directly and exports all Node-API symbols
 * from the host process (`GetModuleHandleA(NULL)` on Windows, `RTLD_DEFAULT` on Unix).
 *
 * MIT License — https://github.com/konardev/stratos
 */
#if !defined(_WIN32)
#  define _GNU_SOURCE
#  include <dlfcn.h>
#else
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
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
#    error "stratos_napi.c requires stratos.h, stratos_blood.h, or stratos_core.h in the include path"
#  endif
#else
#  include "stratos.h"
#endif

#if defined(_WIN32)
#  define STRATOS_NAPI_EXPORT __declspec(dllexport)
#else
#  define STRATOS_NAPI_EXPORT __attribute__((visibility("default")))
#endif

/* ============================================================================
 * Minimal Frozen Node-API v8 ABI Surface (Stable Across Node 14–24+, Bun, Deno)
 * ============================================================================ */

typedef struct napi_env__* napi_env;
typedef struct napi_value__* napi_value;
typedef struct napi_callback_info__* napi_callback_info;
typedef int32_t napi_status;
typedef napi_value (*napi_callback)(napi_env env, napi_callback_info info);

enum {
    NAPI_OK = 0,
    NAPI_TYPE_UNDEFINED = 0,
    NAPI_TYPE_NULL = 1,
    NAPI_TYPE_BOOLEAN = 2,
    NAPI_TYPE_NUMBER = 3,
    NAPI_TYPE_STRING = 4,
    NAPI_TYPE_BIGINT = 9,
    NAPI_TA_UINT8 = 1,
    NAPI_TA_UINT8_CLAMPED = 2,
    NAPI_TA_BIGUINT64 = 10
};

#define NAPI_AUTO_LENGTH ((size_t)-1)

typedef napi_status (*fn_napi_get_cb_info)(napi_env, napi_callback_info, size_t*, napi_value*, napi_value*, void**);
typedef napi_status (*fn_napi_create_function)(napi_env, const char*, size_t, napi_callback, void*, napi_value*);
typedef napi_status (*fn_napi_set_named_property)(napi_env, napi_value, const char*, napi_value);
typedef napi_status (*fn_napi_create_object)(napi_env, napi_value*);
typedef napi_status (*fn_napi_create_uint32)(napi_env, uint32_t, napi_value*);
typedef napi_status (*fn_napi_create_int32)(napi_env, int32_t, napi_value*);
typedef napi_status (*fn_napi_create_int64)(napi_env, int64_t, napi_value*);
typedef napi_status (*fn_napi_create_bigint_uint64)(napi_env, uint64_t, napi_value*);
typedef napi_status (*fn_napi_create_string_utf8)(napi_env, const char*, size_t, napi_value*);
typedef napi_status (*fn_napi_get_value_uint32)(napi_env, napi_value, uint32_t*);
typedef napi_status (*fn_napi_get_value_int64)(napi_env, napi_value, int64_t*);
typedef napi_status (*fn_napi_get_value_bigint_uint64)(napi_env, napi_value, uint64_t*, bool*);
typedef napi_status (*fn_napi_get_value_bool)(napi_env, napi_value, bool*);
typedef napi_status (*fn_napi_get_value_string_utf8)(napi_env, napi_value, char*, size_t, size_t*);
typedef napi_status (*fn_napi_typeof)(napi_env, napi_value, int32_t*);
typedef napi_status (*fn_napi_is_buffer)(napi_env, napi_value, bool*);
typedef napi_status (*fn_napi_get_buffer_info)(napi_env, napi_value, void**, size_t*);
typedef napi_status (*fn_napi_is_typedarray)(napi_env, napi_value, bool*);
typedef napi_status (*fn_napi_get_typedarray_info)(napi_env, napi_value, int32_t*, size_t*, void**, napi_value*, size_t*);
typedef napi_status (*fn_napi_throw_type_error)(napi_env, const char*, const char*);
typedef napi_status (*fn_napi_throw_error)(napi_env, const char*, const char*);

typedef struct {
    fn_napi_get_cb_info get_cb_info;
    fn_napi_create_function create_function;
    fn_napi_set_named_property set_named_property;
    fn_napi_create_object create_object;
    fn_napi_create_uint32 create_uint32;
    fn_napi_create_int32 create_int32;
    fn_napi_create_int64 create_int64;
    fn_napi_create_bigint_uint64 create_bigint_uint64;
    fn_napi_create_string_utf8 create_string_utf8;
    fn_napi_get_value_uint32 get_value_uint32;
    fn_napi_get_value_int64 get_value_int64;
    fn_napi_get_value_bigint_uint64 get_value_bigint_uint64;
    fn_napi_get_value_bool get_value_bool;
    fn_napi_get_value_string_utf8 get_value_string_utf8;
    fn_napi_typeof type_of;
    fn_napi_is_buffer is_buffer;
    fn_napi_get_buffer_info get_buffer_info;
    fn_napi_is_typedarray is_typedarray;
    fn_napi_get_typedarray_info get_typedarray_info;
    fn_napi_throw_type_error throw_type_error;
    fn_napi_throw_error throw_error;
} NapiTable;

static NapiTable g_napi;

static bool resolve_napi_sym(const char* name, void** out_fn) {
#if defined(_WIN32)
    FARPROC p = GetProcAddress(GetModuleHandleA(NULL), name);
    if (!p) return false;
    memcpy(out_fn, &p, sizeof(p));
    return true;
#else
    void* p = dlsym(RTLD_DEFAULT, name);
    if (!p) return false;
    *out_fn = p;
    return true;
#endif
}

static bool init_napi_table(void) {
#define LOAD_SYM(field, sym) do { \
    void* _p = NULL; \
    if (!resolve_napi_sym(#sym, &_p)) return false; \
    memcpy(&g_napi.field, &_p, sizeof(_p)); \
} while (0)
    LOAD_SYM(get_cb_info, napi_get_cb_info);
    LOAD_SYM(create_function, napi_create_function);
    LOAD_SYM(set_named_property, napi_set_named_property);
    LOAD_SYM(create_object, napi_create_object);
    LOAD_SYM(create_uint32, napi_create_uint32);
    LOAD_SYM(create_int32, napi_create_int32);
    LOAD_SYM(create_int64, napi_create_int64);
    LOAD_SYM(create_bigint_uint64, napi_create_bigint_uint64);
    LOAD_SYM(create_string_utf8, napi_create_string_utf8);
    LOAD_SYM(get_value_uint32, napi_get_value_uint32);
    LOAD_SYM(get_value_int64, napi_get_value_int64);
    LOAD_SYM(get_value_bigint_uint64, napi_get_value_bigint_uint64);
    LOAD_SYM(get_value_bool, napi_get_value_bool);
    LOAD_SYM(get_value_string_utf8, napi_get_value_string_utf8);
    LOAD_SYM(type_of, napi_typeof);
    LOAD_SYM(is_buffer, napi_is_buffer);
    LOAD_SYM(get_buffer_info, napi_get_buffer_info);
    LOAD_SYM(is_typedarray, napi_is_typedarray);
    LOAD_SYM(get_typedarray_info, napi_get_typedarray_info);
    LOAD_SYM(throw_type_error, napi_throw_type_error);
    LOAD_SYM(throw_error, napi_throw_error);
#undef LOAD_SYM
    return true;
}

/* ============================================================================
 * Argument Helpers
 * ============================================================================ */

static const uint8_t g_empty_byte = 0;
static uint8_t g_empty_mut_byte = 0;

static bool get_bytes_ro(napi_env env, napi_value v, bool allow_null, const uint8_t** out_ptr, size_t* out_len) {
    int32_t vt = 0;
    if (g_napi.type_of(env, v, &vt) != NAPI_OK) return false;
    if (allow_null && (vt == NAPI_TYPE_NULL || vt == NAPI_TYPE_UNDEFINED)) {
        *out_ptr = &g_empty_byte;
        *out_len = 0;
        return true;
    }
    bool is_buf = false;
    if (g_napi.is_buffer(env, v, &is_buf) == NAPI_OK && is_buf) {
        void* data = NULL;
        size_t len = 0;
        if (g_napi.get_buffer_info(env, v, &data, &len) != NAPI_OK) return false;
        *out_ptr = (len == 0 || !data) ? &g_empty_byte : (const uint8_t*)data;
        *out_len = len;
        return true;
    }
    bool is_ta = false;
    if (g_napi.is_typedarray(env, v, &is_ta) == NAPI_OK && is_ta) {
        int32_t ta_type = 0;
        size_t len = 0;
        void* data = NULL;
        if (g_napi.get_typedarray_info(env, v, &ta_type, &len, &data, NULL, NULL) != NAPI_OK) return false;
        if (ta_type != NAPI_TA_UINT8 && ta_type != NAPI_TA_UINT8_CLAMPED) {
            g_napi.throw_type_error(env, NULL, "Expected Buffer or Uint8Array");
            return false;
        }
        *out_ptr = (len == 0 || !data) ? &g_empty_byte : (const uint8_t*)data;
        *out_len = len;
        return true;
    }
    g_napi.throw_type_error(env, NULL, "Expected Buffer or Uint8Array");
    return false;
}

static bool get_bytes_rw(napi_env env, napi_value v, uint8_t** out_ptr, size_t* out_len) {
    bool is_buf = false;
    if (g_napi.is_buffer(env, v, &is_buf) == NAPI_OK && is_buf) {
        void* data = NULL;
        size_t len = 0;
        if (g_napi.get_buffer_info(env, v, &data, &len) != NAPI_OK) return false;
        *out_ptr = (len == 0 || !data) ? &g_empty_mut_byte : (uint8_t*)data;
        *out_len = len;
        return true;
    }
    bool is_ta = false;
    if (g_napi.is_typedarray(env, v, &is_ta) == NAPI_OK && is_ta) {
        int32_t ta_type = 0;
        size_t len = 0;
        void* data = NULL;
        if (g_napi.get_typedarray_info(env, v, &ta_type, &len, &data, NULL, NULL) != NAPI_OK) return false;
        if (ta_type != NAPI_TA_UINT8 && ta_type != NAPI_TA_UINT8_CLAMPED) {
            g_napi.throw_type_error(env, NULL, "Expected writable Buffer or Uint8Array");
            return false;
        }
        *out_ptr = (len == 0 || !data) ? &g_empty_mut_byte : (uint8_t*)data;
        *out_len = len;
        return true;
    }
    g_napi.throw_type_error(env, NULL, "Expected writable Buffer or Uint8Array");
    return false;
}

static bool get_u32(napi_env env, napi_value v, uint32_t* out) {
    if (g_napi.get_value_uint32(env, v, out) != NAPI_OK) {
        g_napi.throw_type_error(env, NULL, "Expected uint32 number");
        return false;
    }
    return true;
}

static bool get_u64(napi_env env, napi_value v, uint64_t* out) {
    int32_t vt = 0;
    if (g_napi.type_of(env, v, &vt) != NAPI_OK) return false;
    if (vt == NAPI_TYPE_BIGINT) {
        bool lossless = false;
        if (g_napi.get_value_bigint_uint64(env, v, out, &lossless) != NAPI_OK) {
            g_napi.throw_type_error(env, NULL, "Invalid BigInt uint64");
            return false;
        }
        return true;
    }
    int64_t iv = 0;
    if (g_napi.get_value_int64(env, v, &iv) != NAPI_OK || iv < 0) {
        g_napi.throw_type_error(env, NULL, "Expected non-negative integer or BigInt");
        return false;
    }
    *out = (uint64_t)iv;
    return true;
}

static bool get_utf8_alloc(napi_env env, napi_value v, char** out_str) {
    size_t len = 0;
    if (g_napi.get_value_string_utf8(env, v, NULL, 0, &len) != NAPI_OK) {
        g_napi.throw_type_error(env, NULL, "Expected UTF-8 string");
        return false;
    }
    char* buf = (char*)malloc(len + 1);
    if (!buf) {
        g_napi.throw_error(env, NULL, "Out of memory");
        return false;
    }
    size_t copied = 0;
    if (g_napi.get_value_string_utf8(env, v, buf, len + 1, &copied) != NAPI_OK) {
        free(buf);
        return false;
    }
    buf[copied] = '\0';
    *out_str = buf;
    return true;
}

static void set_prop_u32(napi_env env, napi_value obj, const char* k, uint32_t v) {
    napi_value nv = NULL;
    g_napi.create_uint32(env, v, &nv);
    g_napi.set_named_property(env, obj, k, nv);
}

static void set_prop_i32(napi_env env, napi_value obj, const char* k, int32_t v) {
    napi_value nv = NULL;
    g_napi.create_int32(env, v, &nv);
    g_napi.set_named_property(env, obj, k, nv);
}

static void set_prop_i64(napi_env env, napi_value obj, const char* k, int64_t v) {
    napi_value nv = NULL;
    g_napi.create_int64(env, v, &nv);
    g_napi.set_named_property(env, obj, k, nv);
}

static void set_prop_u64_big(napi_env env, napi_value obj, const char* k, uint64_t v) {
    napi_value nv = NULL;
    g_napi.create_bigint_uint64(env, v, &nv);
    g_napi.set_named_property(env, obj, k, nv);
}

/* ============================================================================
 * Wrapped C11 ABI v1.2 Exports (All 20 Exports + Trap Diagnostics)
 * ============================================================================ */

static napi_value js_abi_version(napi_env env, napi_callback_info info) {
    (void)info;
    napi_value res = NULL;
    g_napi.create_uint32(env, stratos_abi_version(), &res);
    return res;
}

static napi_value js_build_tier(napi_env env, napi_callback_info info) {
    (void)info;
    napi_value res = NULL;
    g_napi.create_uint32(env, stratos_build_tier(), &res);
    return res;
}

static napi_value js_last_trap(napi_env env, napi_callback_info info) {
    (void)info;
    int32_t code = blood_last_trap_code();
    const char* msg = blood_last_trap_msg();
    napi_value obj = NULL, mv = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i32(env, obj, "code", code);
    g_napi.create_string_utf8(env, msg ? msg : "", NAPI_AUTO_LENGTH, &mv);
    g_napi.set_named_property(env, obj, "message", mv);
    return obj;
}

static napi_value js_compress_bound(napi_env env, napi_callback_info info) {
    size_t argc = 4;
    napi_value argv[4];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 4) { g_napi.throw_type_error(env, NULL, "compressBound expects 4 args"); return NULL; }
    uint64_t src_len = 0;
    uint32_t profile = 0, tx_mode = 0, flags = 0;
    if (!get_u64(env, argv[0], &src_len) || !get_u32(env, argv[1], &profile) ||
        !get_u32(env, argv[2], &tx_mode) || !get_u32(env, argv[3], &flags)) return NULL;
    uint64_t b = stratos_compress_bound(src_len, (uint8_t)profile, (uint8_t)tx_mode, flags);
    napi_value res = NULL;
    g_napi.create_int64(env, (int64_t)b, &res);
    return res;
}

static napi_value js_compress_bound_ex(napi_env env, napi_callback_info info) {
    size_t argc = 7;
    napi_value argv[7];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 7) { g_napi.throw_type_error(env, NULL, "compressBoundEx expects 7 args"); return NULL; }
    uint64_t src_len = 0;
    uint32_t profile = 0, tx_mode = 0, flags = 0, blk = 0, fk = 0, fm = 0;
    if (!get_u64(env, argv[0], &src_len) || !get_u32(env, argv[1], &profile) ||
        !get_u32(env, argv[2], &tx_mode) || !get_u32(env, argv[3], &flags) ||
        !get_u32(env, argv[4], &blk) || !get_u32(env, argv[5], &fk) || !get_u32(env, argv[6], &fm)) return NULL;
    uint64_t b = stratos_compress_bound_ex(src_len, (uint8_t)profile, (uint8_t)tx_mode, flags, blk, (uint8_t)fk, (uint8_t)fm);
    napi_value res = NULL;
    g_napi.create_int64(env, (int64_t)b, &res);
    return res;
}

static napi_value js_compress_buf(napi_env env, napi_callback_info info) {
    size_t argc = 6;
    napi_value argv[6];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 6) { g_napi.throw_type_error(env, NULL, "compressBuf expects 6 args"); return NULL; }
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    uint32_t profile = 0, tx_mode = 0, flags = 0, threads = 0;
    if (!get_bytes_ro(env, argv[0], false, &src, &src_len) || !get_bytes_rw(env, argv[1], &dst, &dst_len) ||
        !get_u32(env, argv[2], &profile) || !get_u32(env, argv[3], &tx_mode) ||
        !get_u32(env, argv[4], &flags) || !get_u32(env, argv[5], &threads)) return NULL;
    int64_t n = stratos_compress_buf(src, src_len, dst, dst_len, (uint8_t)profile, (uint8_t)tx_mode, flags, threads);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_compress_ex(napi_env env, napi_callback_info info) {
    size_t argc = 10;
    napi_value argv[10];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 10) { g_napi.throw_type_error(env, NULL, "compressEx expects 10 args"); return NULL; }
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t profile = 0, tx_mode = 0, flags = 0, blk = 0, fk = 0, fm = 0, threads = 0;
    if (!get_bytes_ro(env, argv[0], false, &src, &src_len) || !get_bytes_rw(env, argv[1], &dst, &dst_len) ||
        !get_bytes_ro(env, argv[2], true, &dict, &dict_len) ||
        !get_u32(env, argv[3], &profile) || !get_u32(env, argv[4], &tx_mode) ||
        !get_u32(env, argv[5], &flags) || !get_u32(env, argv[6], &blk) ||
        !get_u32(env, argv[7], &fk) || !get_u32(env, argv[8], &fm) || !get_u32(env, argv[9], &threads)) return NULL;
    int64_t n = stratos_compress_ex(src, src_len, dst, dst_len, dict, dict_len,
                                    (uint8_t)profile, (uint8_t)tx_mode, flags, blk, (uint8_t)fk, (uint8_t)fm, threads);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_decompress_buf(napi_env env, napi_callback_info info) {
    size_t argc = 3;
    napi_value argv[3];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 3) { g_napi.throw_type_error(env, NULL, "decompressBuf expects 3 args"); return NULL; }
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    uint32_t threads = 0;
    if (!get_bytes_ro(env, argv[0], false, &src, &src_len) || !get_bytes_rw(env, argv[1], &dst, &dst_len) ||
        !get_u32(env, argv[2], &threads)) return NULL;
    int64_t n = stratos_decompress_buf(src, src_len, dst, dst_len, threads);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_decompress_ex(napi_env env, napi_callback_info info) {
    size_t argc = 4;
    napi_value argv[4];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 4) { g_napi.throw_type_error(env, NULL, "decompressEx expects 4 args"); return NULL; }
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t threads = 0;
    if (!get_bytes_ro(env, argv[0], false, &src, &src_len) || !get_bytes_rw(env, argv[1], &dst, &dst_len) ||
        !get_bytes_ro(env, argv[2], true, &dict, &dict_len) || !get_u32(env, argv[3], &threads)) return NULL;
    int64_t n = stratos_decompress_ex(src, src_len, dst, dst_len, dict, dict_len, threads);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_inspect_frame(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 1) { g_napi.throw_type_error(env, NULL, "inspectFrame expects 1 arg"); return NULL; }
    const uint8_t* src = NULL; size_t src_len = 0;
    if (!get_bytes_ro(env, argv[0], false, &src, &src_len)) return NULL;
    stratos_FrameInfoC fi;
    memset(&fi, 0, sizeof(fi));
    int32_t rc = stratos_inspect_frame(src, src_len, &fi);
    napi_value obj = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i32(env, obj, "rc", rc);
    set_prop_u32(env, obj, "format", fi.format);
    set_prop_u32(env, obj, "version", fi.version);
    set_prop_u32(env, obj, "profile", fi.profile);
    set_prop_u32(env, obj, "txMode", fi.tx_mode);
    set_prop_u32(env, obj, "blockSize", fi.block_size);
    set_prop_u32(env, obj, "dictId", fi.dict_id);
    set_prop_u32(env, obj, "headerBytes", fi.header_bytes);
    set_prop_u32(env, obj, "flags", fi.flags);
    set_prop_u64_big(env, obj, "contentSize", fi.content_size);
    set_prop_u64_big(env, obj, "streamId", fi.stream_id);
    return obj;
}

static napi_value js_seek_read_buf(napi_env env, napi_callback_info info) {
    size_t argc = 4;
    napi_value argv[4];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 4) { g_napi.throw_type_error(env, NULL, "seekReadBuf expects 4 args"); return NULL; }
    const uint8_t* arc = NULL; size_t arc_len = 0;
    uint64_t offset = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    if (!get_bytes_ro(env, argv[0], false, &arc, &arc_len) || !get_u64(env, argv[1], &offset) ||
        !get_bytes_rw(env, argv[2], &dst, &dst_len) || !get_bytes_ro(env, argv[3], true, &dict, &dict_len)) return NULL;
    int64_t n = stratos_seek_read_buf(arc, arc_len, offset, dst, dst_len, dict, dict_len);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_dict_train(napi_env env, napi_callback_info info) {
    size_t argc = 4;
    napi_value argv[4];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 4) { g_napi.throw_type_error(env, NULL, "dictTrain expects 4 args"); return NULL; }
    const uint8_t* concat = NULL; size_t concat_len = 0;
    if (!get_bytes_ro(env, argv[0], false, &concat, &concat_len)) return NULL;
    bool is_ta = false;
    if (g_napi.is_typedarray(env, argv[1], &is_ta) != NAPI_OK || !is_ta) {
        g_napi.throw_type_error(env, NULL, "Expected BigUint64Array for sampleLens");
        return NULL;
    }
    int32_t ta_type = 0; size_t lens_cnt = 0; void* lens_data = NULL;
    if (g_napi.get_typedarray_info(env, argv[1], &ta_type, &lens_cnt, &lens_data, NULL, NULL) != NAPI_OK ||
        ta_type != NAPI_TA_BIGUINT64) {
        g_napi.throw_type_error(env, NULL, "Expected BigUint64Array for sampleLens");
        return NULL;
    }
    uint64_t max_bytes = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    if (!get_u64(env, argv[2], &max_bytes) || !get_bytes_rw(env, argv[3], &dst, &dst_len)) return NULL;
    static const uint64_t kZeroLens = 0;
    const uint64_t* lens_ptr = (lens_cnt == 0 || !lens_data) ? &kZeroLens : (const uint64_t*)lens_data;
    int64_t n = stratos_dict_train(concat, concat_len, lens_ptr, lens_cnt, max_bytes, dst, dst_len);
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_select_params(napi_env env, napi_callback_info info) {
    size_t argc = 6;
    napi_value argv[6];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 6) { g_napi.throw_type_error(env, NULL, "selectParams expects 6 args"); return NULL; }
    uint32_t mbps = 0, lat = 0, loss = 0, plen = 0;
    bool pref = false;
    const uint8_t* sample = NULL; size_t sample_len = 0;
    if (!get_u32(env, argv[0], &mbps) || !get_u32(env, argv[1], &lat) ||
        !get_u32(env, argv[2], &loss) || !get_u32(env, argv[3], &plen)) return NULL;
    if (g_napi.get_value_bool(env, argv[4], &pref) != NAPI_OK) {
        g_napi.throw_type_error(env, NULL, "Expected boolean preferRatio");
        return NULL;
    }
    if (!get_bytes_ro(env, argv[5], true, &sample, &sample_len)) return NULL;
    stratos_LinkHintC h;
    memset(&h, 0, sizeof(h));
    h.link_mbps = mbps;
    h.latency_budget_us = lat;
    h.loss_rate_ppm = loss;
    h.payload_bytes = plen;
    h.prefer_ratio = pref ? 1u : 0u;
    stratos_SelectedParamsC sp;
    memset(&sp, 0, sizeof(sp));
    int32_t rc = stratos_select_params(&h, sample, sample_len, &sp);
    napi_value obj = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i32(env, obj, "rc", rc);
    set_prop_u32(env, obj, "profile", sp.profile);
    set_prop_u32(env, obj, "txMode", sp.tx_mode);
    set_prop_u32(env, obj, "fecGroupK", sp.fec_group_k);
    set_prop_u32(env, obj, "fecGroupM", sp.fec_group_m);
    set_prop_u32(env, obj, "blockSize", sp.block_size);
    set_prop_u32(env, obj, "flags", sp.flags);
    return obj;
}

static napi_value js_stream_enc_init(napi_env env, napi_callback_info info) {
    size_t argc = 7;
    napi_value argv[7];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 7) { g_napi.throw_type_error(env, NULL, "streamEncInit expects 7 args"); return NULL; }
    uint8_t* st_buf = NULL; size_t st_len = 0;
    uint8_t* hdr = NULL; size_t hdr_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t profile = 0, flags = 0, blk = 0;
    uint64_t pledged = 0;
    if (!get_bytes_rw(env, argv[0], &st_buf, &st_len) || st_len != sizeof(stratos_StreamStateC)) {
        g_napi.throw_type_error(env, NULL, "state must be a 64-byte Uint8Array");
        return NULL;
    }
    if (!get_bytes_rw(env, argv[1], &hdr, &hdr_len) || !get_bytes_ro(env, argv[2], true, &dict, &dict_len) ||
        !get_u32(env, argv[3], &profile) || !get_u32(env, argv[4], &flags) ||
        !get_u32(env, argv[5], &blk) || !get_u64(env, argv[6], &pledged)) return NULL;
    stratos_StreamStateC st;
    memset(&st, 0, sizeof(st));
    int64_t n = stratos_stream_enc_init(&st, hdr, hdr_len, dict, dict_len, (uint8_t)profile, flags, blk, pledged);
    memcpy(st_buf, &st, sizeof(st));
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_stream_enc_block(napi_env env, napi_callback_info info) {
    size_t argc = 5;
    napi_value argv[5];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 5) { g_napi.throw_type_error(env, NULL, "streamEncBlock expects 5 args"); return NULL; }
    uint8_t* st_buf = NULL; size_t st_len = 0;
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t threads = 0;
    if (!get_bytes_rw(env, argv[0], &st_buf, &st_len) || st_len != sizeof(stratos_StreamStateC)) {
        g_napi.throw_type_error(env, NULL, "state must be a 64-byte Uint8Array");
        return NULL;
    }
    if (!get_bytes_ro(env, argv[1], false, &src, &src_len) || !get_bytes_rw(env, argv[2], &dst, &dst_len) ||
        !get_bytes_ro(env, argv[3], true, &dict, &dict_len) || !get_u32(env, argv[4], &threads)) return NULL;
    stratos_StreamStateC st;
    memcpy(&st, st_buf, sizeof(st));
    int64_t n = stratos_stream_enc_block(&st, src, src_len, dst, dst_len, dict, dict_len, threads);
    memcpy(st_buf, &st, sizeof(st));
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_stream_enc_finish(napi_env env, napi_callback_info info) {
    size_t argc = 2;
    napi_value argv[2];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 2) { g_napi.throw_type_error(env, NULL, "streamEncFinish expects 2 args"); return NULL; }
    uint8_t* st_buf = NULL; size_t st_len = 0;
    uint8_t* tail = NULL; size_t tail_len = 0;
    if (!get_bytes_rw(env, argv[0], &st_buf, &st_len) || st_len != sizeof(stratos_StreamStateC)) {
        g_napi.throw_type_error(env, NULL, "state must be a 64-byte Uint8Array");
        return NULL;
    }
    if (!get_bytes_rw(env, argv[1], &tail, &tail_len)) return NULL;
    stratos_StreamStateC st;
    memcpy(&st, st_buf, sizeof(st));
    int64_t n = stratos_stream_enc_finish(&st, tail, tail_len);
    memcpy(st_buf, &st, sizeof(st));
    napi_value res = NULL;
    g_napi.create_int64(env, n, &res);
    return res;
}

static napi_value js_stream_dec_init(napi_env env, napi_callback_info info) {
    size_t argc = 3;
    napi_value argv[3];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 3) { g_napi.throw_type_error(env, NULL, "streamDecInit expects 3 args"); return NULL; }
    uint8_t* st_buf = NULL; size_t st_len = 0;
    const uint8_t* hdr = NULL; size_t hdr_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    if (!get_bytes_rw(env, argv[0], &st_buf, &st_len) || st_len != sizeof(stratos_StreamStateC)) {
        g_napi.throw_type_error(env, NULL, "state must be a 64-byte Uint8Array");
        return NULL;
    }
    if (!get_bytes_ro(env, argv[1], false, &hdr, &hdr_len) || !get_bytes_ro(env, argv[2], true, &dict, &dict_len)) return NULL;
    stratos_StreamStateC st;
    memset(&st, 0, sizeof(st));
    int32_t rc = stratos_stream_dec_init(&st, hdr, hdr_len, dict, dict_len);
    memcpy(st_buf, &st, sizeof(st));
    napi_value res = NULL;
    g_napi.create_int32(env, rc, &res);
    return res;
}

static napi_value js_stream_dec_frame(napi_env env, napi_callback_info info) {
    size_t argc = 5;
    napi_value argv[5];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 5) { g_napi.throw_type_error(env, NULL, "streamDecFrame expects 5 args"); return NULL; }
    uint8_t* st_buf = NULL; size_t st_len = 0;
    const uint8_t* src = NULL; size_t src_len = 0;
    uint8_t* dst = NULL; size_t dst_len = 0;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t threads = 0;
    if (!get_bytes_rw(env, argv[0], &st_buf, &st_len) || st_len != sizeof(stratos_StreamStateC)) {
        g_napi.throw_type_error(env, NULL, "state must be a 64-byte Uint8Array");
        return NULL;
    }
    if (!get_bytes_ro(env, argv[1], false, &src, &src_len) || !get_bytes_rw(env, argv[2], &dst, &dst_len) ||
        !get_bytes_ro(env, argv[3], true, &dict, &dict_len) || !get_u32(env, argv[4], &threads)) return NULL;
    stratos_StreamStateC st;
    memcpy(&st, st_buf, sizeof(st));
    uint64_t consumed = 0;
    int64_t written = stratos_stream_dec_frame(&st, src, src_len, dst, dst_len, dict, dict_len, &consumed, threads);
    memcpy(st_buf, &st, sizeof(st));
    napi_value obj = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i64(env, obj, "written", written);
    set_prop_i64(env, obj, "consumed", (int64_t)consumed);
    return obj;
}

static napi_value js_compress_file(napi_env env, napi_callback_info info) {
    size_t argc = 9;
    napi_value argv[9];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 9) { g_napi.throw_type_error(env, NULL, "compressFile expects 9 args"); return NULL; }
    char* in_p = NULL; char* out_p = NULL;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    uint32_t profile = 0, tx_mode = 0, flags = 0, blk = 0, fk = 0, fm = 0;
    if (!get_utf8_alloc(env, argv[0], &in_p)) return NULL;
    if (!get_utf8_alloc(env, argv[1], &out_p)) { free(in_p); return NULL; }
    if (!get_bytes_ro(env, argv[2], true, &dict, &dict_len) ||
        !get_u32(env, argv[3], &profile) || !get_u32(env, argv[4], &tx_mode) ||
        !get_u32(env, argv[5], &flags) || !get_u32(env, argv[6], &blk) ||
        !get_u32(env, argv[7], &fk) || !get_u32(env, argv[8], &fm)) {
        free(in_p); free(out_p); return NULL;
    }
    uint64_t peak = 0;
    int64_t written = stratos_compress_file(in_p, out_p, dict, dict_len,
                                            (uint8_t)profile, (uint8_t)tx_mode, flags, blk, (uint8_t)fk, (uint8_t)fm, &peak);
    free(in_p); free(out_p);
    napi_value obj = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i64(env, obj, "written", written);
    set_prop_i64(env, obj, "peakMem", (int64_t)peak);
    return obj;
}

static napi_value js_decompress_file(napi_env env, napi_callback_info info) {
    size_t argc = 3;
    napi_value argv[3];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 3) { g_napi.throw_type_error(env, NULL, "decompressFile expects 3 args"); return NULL; }
    char* in_p = NULL; char* out_p = NULL;
    const uint8_t* dict = NULL; size_t dict_len = 0;
    if (!get_utf8_alloc(env, argv[0], &in_p)) return NULL;
    if (!get_utf8_alloc(env, argv[1], &out_p)) { free(in_p); return NULL; }
    if (!get_bytes_ro(env, argv[2], true, &dict, &dict_len)) { free(in_p); free(out_p); return NULL; }
    uint64_t peak = 0;
    int64_t written = stratos_decompress_file(in_p, out_p, dict, dict_len, &peak);
    free(in_p); free(out_p);
    napi_value obj = NULL;
    g_napi.create_object(env, &obj);
    set_prop_i64(env, obj, "written", written);
    set_prop_i64(env, obj, "peakMem", (int64_t)peak);
    return obj;
}

static napi_value js_rs_wide_encode(napi_env env, napi_callback_info info) {
    size_t argc = 6;
    napi_value argv[6];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 6) { g_napi.throw_type_error(env, NULL, "rsWideEncode expects 6 args"); return NULL; }
    const uint8_t* data = NULL; size_t data_len = 0;
    uint8_t* parity = NULL; size_t parity_len = 0;
    uint32_t k = 0, m = 0, threads = 0;
    uint64_t slen = 0;
    if (!get_bytes_ro(env, argv[0], false, &data, &data_len) || !get_bytes_rw(env, argv[1], &parity, &parity_len) ||
        !get_u32(env, argv[2], &k) || !get_u32(env, argv[3], &m) ||
        !get_u64(env, argv[4], &slen) || !get_u32(env, argv[5], &threads)) return NULL;
    int32_t rc = stratos_rs_wide_encode(data, data_len, parity, parity_len, k, m, slen, threads);
    napi_value res = NULL;
    g_napi.create_int32(env, rc, &res);
    return res;
}

static napi_value js_rs_wide_reconstruct(napi_env env, napi_callback_info info) {
    size_t argc = 6;
    napi_value argv[6];
    g_napi.get_cb_info(env, info, &argc, argv, NULL, NULL);
    if (argc < 6) { g_napi.throw_type_error(env, NULL, "rsWideReconstruct expects 6 args"); return NULL; }
    uint8_t* all = NULL; size_t all_len = 0;
    const uint8_t* mask = NULL; size_t mask_len = 0;
    uint32_t k = 0, m = 0, threads = 0;
    uint64_t slen = 0;
    if (!get_bytes_rw(env, argv[0], &all, &all_len) || !get_bytes_ro(env, argv[1], false, &mask, &mask_len) ||
        !get_u32(env, argv[2], &k) || !get_u32(env, argv[3], &m) ||
        !get_u64(env, argv[4], &slen) || !get_u32(env, argv[5], &threads)) return NULL;
    int32_t rc = stratos_rs_wide_reconstruct(all, all_len, mask, mask_len, k, m, slen, threads);
    napi_value res = NULL;
    g_napi.create_int32(env, rc, &res);
    return res;
}

/* ============================================================================
 * Module Registration (Direct N-API Entry Point — Zero node.lib Dependency!)
 * ============================================================================ */

static void export_fn(napi_env env, napi_value exports, const char* name, napi_callback cb) {
    napi_value fn = NULL;
    if (g_napi.create_function(env, name, NAPI_AUTO_LENGTH, cb, NULL, &fn) == NAPI_OK) {
        g_napi.set_named_property(env, exports, name, fn);
    }
}

STRATOS_NAPI_EXPORT int32_t node_api_module_get_api_version_v1(void) {
    return 8;
}

STRATOS_NAPI_EXPORT napi_value napi_register_module_v1(napi_env env, napi_value exports) {
    if (!init_napi_table()) {
        return NULL;
    }
    export_fn(env, exports, "abiVersion", js_abi_version);
    export_fn(env, exports, "buildTier", js_build_tier);
    export_fn(env, exports, "lastTrap", js_last_trap);
    export_fn(env, exports, "compressBound", js_compress_bound);
    export_fn(env, exports, "compressBoundEx", js_compress_bound_ex);
    export_fn(env, exports, "compressBuf", js_compress_buf);
    export_fn(env, exports, "compressEx", js_compress_ex);
    export_fn(env, exports, "decompressBuf", js_decompress_buf);
    export_fn(env, exports, "decompressEx", js_decompress_ex);
    export_fn(env, exports, "inspectFrame", js_inspect_frame);
    export_fn(env, exports, "seekReadBuf", js_seek_read_buf);
    export_fn(env, exports, "dictTrain", js_dict_train);
    export_fn(env, exports, "selectParams", js_select_params);
    export_fn(env, exports, "streamEncInit", js_stream_enc_init);
    export_fn(env, exports, "streamEncBlock", js_stream_enc_block);
    export_fn(env, exports, "streamEncFinish", js_stream_enc_finish);
    export_fn(env, exports, "streamDecInit", js_stream_dec_init);
    export_fn(env, exports, "streamDecFrame", js_stream_dec_frame);
    export_fn(env, exports, "compressFile", js_compress_file);
    export_fn(env, exports, "decompressFile", js_decompress_file);
    export_fn(env, exports, "rsWideEncode", js_rs_wide_encode);
    export_fn(env, exports, "rsWideReconstruct", js_rs_wide_reconstruct);
    return exports;
}
