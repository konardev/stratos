// STRATOS — Zero-Dependency Header-Only C++20 RAII Wrapper (Pure-Blood C11 ABI v1.3)
//
// Exposes all 21 zero-`unsafe` C11 exports from `stratos.dll` / `stratos_core.dll` / `libstratos.so` / `libstratos.dylib`:
//   - One-shot buffer APIs (`compress`, `compress_into`, `decompress`, `decompress_into`, `compress_bound`)
//   - Frame inspection (`inspect_frame`) and O(1) `STSK` random-access range reads (`seek_read`, `seek_read_into`)
//   - FASTCOVER prefix dictionary training (`train_dict`) and link-adaptive selection (`select_params`)
//   - 64-byte stack-owned RAII incremental `STR5` streaming (`StreamEncoder`, `StreamDecoder`)
//   - Bounded-RAM multi-GB file-to-file streaming (`compress_file`, `decompress_file`)
//   - Wide-stripe LCH-FFT + FWHT Reed-Solomon erasure coding (`rs_wide_encode`, `rs_wide_reconstruct`)
//   - Runtime trap diagnostics via `blood_last_trap_code()` / `blood_last_trap_msg()`
//
// MIT License — https://github.com/konardev/stratos

#ifndef STRATOS_CPP20_HPP
#define STRATOS_CPP20_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(__has_include)
#  if __has_include("stratos.h")
#    include "stratos.h"
#  elif __has_include("stratos_blood.h")
#    include "stratos_blood.h"
#  else
#    error "stratos.hpp requires stratos.h or stratos_blood.h in the include path"
#  endif
#else
#  include "stratos.h"
#endif

namespace stratos {

inline constexpr std::size_t STR5_HDR_BYTES = 32;
inline constexpr std::size_t STR5_TAIL_BYTES = 24;
inline constexpr std::size_t STR5_MAX_BLK = 8'388'608;
inline constexpr std::size_t S5RP_MAX_LEN = 262'144;
inline constexpr std::uint64_t UNKNOWN_CONTENT_SIZE = (std::numeric_limits<std::uint64_t>::max)();
inline constexpr std::uint32_t EXPECTED_ABI_VERSION = 0x00010003u;

enum class BuildTier : std::uint32_t {
    Core = 1u,
    Full = 2u,
};

enum class Profile : std::uint8_t {
    Auto = 0,
    Rpc = 1,
    RpcRatio = 2,
    Fast = 3,
    Balanced = 4,
    High = 5,
    Structured = 6,
    ArchivalFast = 7,
    ArchivalMax = 8,
    Turbo = 9,
};

enum class TxMode : std::uint8_t {
    Storage = 0,
    Stream = 1,
    RpcCompact = 2,
    PacketResync = 3,
    FecGroup = 4,
};

enum class Format : std::uint8_t {
    Unknown = 0,
    Str5 = 1,
    S5rp = 2,
    S5pk = 3,
};

enum class Flags : std::uint32_t {
    None = 0u,
    WriteSeekTbl = 1u << 0,
    FrameCheck32 = 1u << 1,
    StreamDigest = 1u << 2,
    ForceStride = 1u << 5,
    LongRange = 1u << 6,
    DefaultStorage = (1u << 0) | (1u << 1) | (1u << 2),
};

[[nodiscard]] constexpr Flags operator|(Flags a, Flags b) noexcept {
    return static_cast<Flags>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}
[[nodiscard]] constexpr Flags operator&(Flags a, Flags b) noexcept {
    return static_cast<Flags>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
}
constexpr Flags& operator|=(Flags& a, Flags b) noexcept {
    a = a | b;
    return a;
}
[[nodiscard]] constexpr bool has_flag(Flags mask, Flags bit) noexcept {
    return (static_cast<std::uint32_t>(mask) & static_cast<std::uint32_t>(bit)) == static_cast<std::uint32_t>(bit);
}

enum class Status : std::int32_t {
    Ok = 0,
    NeedMoreInput = 1,
    NeedMoreOutput = 2,
    StreamEnd = 3,
    InvalidArg = -1,
    DstTooSmall = -2,
    Truncated = -3,
    CorruptHeader = -4,
    UnsupportedVersion = -5,
    CorruptPayload = -6,
    ChecksumMismatch = -7,
    FrameTooLarge = -8,
    OutLimitExceeded = -9,
    MissingDict = -10,
    DictMismatch = -11,
    NoSeekTable = -12,
    SeekOutOfRange = -13,
    FecUnrecoverable = -16,
    IoError = -17,
    UnsupportedTransform = -18,
    Internal = -99,
};

[[nodiscard]] inline std::string_view status_name(std::int32_t code) noexcept {
    switch (static_cast<Status>(code)) {
        case Status::Ok: return "OK";
        case Status::NeedMoreInput: return "NEED_MORE_INPUT";
        case Status::NeedMoreOutput: return "NEED_MORE_OUTPUT";
        case Status::StreamEnd: return "STREAM_END";
        case Status::InvalidArg: return "INVALID_ARG";
        case Status::DstTooSmall: return "DST_TOO_SMALL";
        case Status::Truncated: return "TRUNCATED";
        case Status::CorruptHeader: return "CORRUPT_HEADER";
        case Status::UnsupportedVersion: return "UNSUPPORTED_VERSION";
        case Status::CorruptPayload: return "CORRUPT_PAYLOAD";
        case Status::ChecksumMismatch: return "CHECKSUM_MISMATCH";
        case Status::FrameTooLarge: return "FRAME_TOO_LARGE";
        case Status::OutLimitExceeded: return "OUT_LIMIT_EXCEEDED";
        case Status::MissingDict: return "MISSING_DICT";
        case Status::DictMismatch: return "DICT_MISMATCH";
        case Status::NoSeekTable: return "NO_SEEK_TABLE";
        case Status::SeekOutOfRange: return "SEEK_OUT_OF_RANGE";
        case Status::FecUnrecoverable: return "FEC_UNRECOVERABLE";
        case Status::IoError: return "IO_ERROR";
        case Status::UnsupportedTransform: return "UNSUPPORTED_TRANSFORM";
        case Status::Internal: return "INTERNAL";
    }
    return "UNKNOWN";
}

class StratosError : public std::runtime_error {
public:
    StratosError(std::int32_t code, std::string_view op)
        : std::runtime_error(format_msg(code, op)), code_(code) {}

    [[nodiscard]] std::int32_t code() const noexcept { return code_; }
    [[nodiscard]] Status status() const noexcept { return static_cast<Status>(code_); }

private:
    static std::string format_msg(std::int32_t code, std::string_view op) {
        std::string s(op);
        s += " failed with ";
        s += status_name(code);
        s += " (";
        s += std::to_string(code);
        s += ")";
        return s;
    }

    std::int32_t code_;
};

class NeedMoreInputError : public StratosError {
public:
    explicit NeedMoreInputError(std::string_view op = "stratos_stream_dec_frame")
        : StratosError(static_cast<std::int32_t>(Status::Truncated), op) {}
};

class StratosTrapError : public std::runtime_error {
public:
    StratosTrapError(std::int32_t trap_code, std::string trap_msg, std::string_view op)
        : std::runtime_error(format_msg(trap_code, trap_msg, op)),
          trap_code_(trap_code),
          trap_msg_(std::move(trap_msg)) {}

    [[nodiscard]] std::int32_t trap_code() const noexcept { return trap_code_; }
    [[nodiscard]] std::string_view trap_message() const noexcept { return trap_msg_; }

private:
    static std::string format_msg(std::int32_t code, const std::string& msg, std::string_view op) {
        std::string s(op);
        s += " trapped (code=";
        s += std::to_string(code);
        if (!msg.empty()) {
            s += ": ";
            s += msg;
        }
        s += ")";
        return s;
    }

    std::int32_t trap_code_;
    std::string trap_msg_;
};

namespace detail {

inline void check_trap_if_zero(bool is_zero, std::string_view op) {
    if (!is_zero) {
        return;
    }
    const std::int32_t tc = ::blood_last_trap_code();
    if (tc != 0) {
        const char* raw = ::blood_last_trap_msg();
        throw StratosTrapError(tc, raw ? std::string(raw) : std::string(), op);
    }
}

[[nodiscard]] inline const std::uint8_t* ptr_or_empty(std::span<const std::uint8_t> s) noexcept {
    static constexpr std::uint8_t kEmpty = 0;
    return s.empty() ? &kEmpty : s.data();
}

[[nodiscard]] inline std::uint8_t* mut_ptr_or_empty(std::span<std::uint8_t> s) noexcept {
    static std::uint8_t kScratch = 0;
    return s.empty() ? &kScratch : s.data();
}

[[nodiscard]] inline std::uint32_t check_u32(std::size_t v, std::string_view op) {
    if (v > (std::numeric_limits<std::uint32_t>::max)()) {
        throw StratosError(static_cast<std::int32_t>(Status::InvalidArg), op);
    }
    return static_cast<std::uint32_t>(v);
}

} // namespace detail

struct FrameInfo {
    Format format = Format::Unknown;
    std::uint8_t version = 0;
    Profile profile = Profile::Auto;
    TxMode tx_mode = TxMode::Storage;
    std::uint32_t block_size = 0;
    std::uint32_t dict_id = 0;
    std::uint32_t header_bytes = 0;
    Flags flags = Flags::None;
    std::uint64_t content_size = UNKNOWN_CONTENT_SIZE;
    std::uint64_t stream_id = 0;

    [[nodiscard]] bool has_known_size() const noexcept {
        return content_size != UNKNOWN_CONTENT_SIZE;
    }
};

struct LinkHint {
    std::uint32_t link_mbps = 1000;
    std::uint32_t latency_budget_us = 10'000;
    std::uint32_t loss_rate_ppm = 0;
    std::uint32_t payload_bytes = 65'536;
    bool prefer_ratio = false;
};

struct SelectedParams {
    Profile profile = Profile::Fast;
    TxMode tx_mode = TxMode::Storage;
    std::uint8_t fec_group_k = 0;
    std::uint8_t fec_group_m = 0;
    std::uint32_t block_size = 0;
    Flags flags = Flags::DefaultStorage;
};

struct CompressOptions {
    Profile profile = Profile::Fast;
    TxMode tx_mode = TxMode::Storage;
    Flags flags = Flags::DefaultStorage;
    std::uint32_t block_size = 0;
    std::uint8_t fec_k = 0;
    std::uint8_t fec_m = 0;
    std::uint32_t num_threads = 0;
    std::span<const std::uint8_t> dict{};
};

struct FileStreamStats {
    std::uint64_t bytes_written = 0;
    std::uint64_t peak_mem_bytes = 0;
};

struct StreamFrameResult {
    std::size_t bytes_written = 0;
    std::size_t bytes_consumed = 0;
    bool stream_end = false;
};

// ============================================================================
// ABI Version & Bounds
// ============================================================================

[[nodiscard]] inline std::uint32_t abi_version() {
    const std::uint32_t v = ::stratos_abi_version();
    detail::check_trap_if_zero(v == 0, "stratos_abi_version");
    return v;
}

[[nodiscard]] inline std::uint16_t abi_version_major() {
    return static_cast<std::uint16_t>((abi_version() >> 16) & 0xFFFFu);
}

[[nodiscard]] inline std::uint16_t abi_version_minor() {
    return static_cast<std::uint16_t>(abi_version() & 0xFFFFu);
}

[[nodiscard]] inline BuildTier build_tier() {
    const std::uint32_t t = ::stratos_build_tier();
    detail::check_trap_if_zero(t == 0, "stratos_build_tier");
    return static_cast<BuildTier>(t);
}

[[nodiscard]] inline std::uint64_t compress_bound(
    std::uint64_t src_len,
    const CompressOptions& opts = {}) {
    const std::uint64_t b = (opts.block_size == 0 && opts.fec_k == 0 && opts.fec_m == 0)
        ? ::stratos_compress_bound(
              src_len,
              static_cast<std::uint8_t>(opts.profile),
              static_cast<std::uint8_t>(opts.tx_mode),
              static_cast<std::uint32_t>(opts.flags))
        : ::stratos_compress_bound_ex(
              src_len,
              static_cast<std::uint8_t>(opts.profile),
              static_cast<std::uint8_t>(opts.tx_mode),
              static_cast<std::uint32_t>(opts.flags),
              opts.block_size,
              opts.fec_k,
              opts.fec_m);
    detail::check_trap_if_zero(b == 0, "stratos_compress_bound");
    return b;
}

// ============================================================================
// One-Shot Buffer Compression & Decompression
// ============================================================================

[[nodiscard]] inline std::size_t compress_into(
    std::span<const std::uint8_t> src,
    std::span<std::uint8_t> dst,
    const CompressOptions& opts = {}) {
    const bool simple = opts.dict.empty() && opts.block_size == 0 && opts.fec_k == 0 && opts.fec_m == 0;
    const std::int64_t n = simple
        ? ::stratos_compress_buf(
              detail::ptr_or_empty(src), src.size(),
              detail::mut_ptr_or_empty(dst), dst.size(),
              static_cast<std::uint8_t>(opts.profile),
              static_cast<std::uint8_t>(opts.tx_mode),
              static_cast<std::uint32_t>(opts.flags),
              opts.num_threads)
        : ::stratos_compress_ex(
              detail::ptr_or_empty(src), src.size(),
              detail::mut_ptr_or_empty(dst), dst.size(),
              detail::ptr_or_empty(opts.dict), opts.dict.size(),
              static_cast<std::uint8_t>(opts.profile),
              static_cast<std::uint8_t>(opts.tx_mode),
              static_cast<std::uint32_t>(opts.flags),
              opts.block_size,
              opts.fec_k,
              opts.fec_m,
              opts.num_threads);
    detail::check_trap_if_zero(n == 0, simple ? "stratos_compress_buf" : "stratos_compress_ex");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), simple ? "stratos_compress_buf" : "stratos_compress_ex");
    }
    return static_cast<std::size_t>(n);
}

[[nodiscard]] inline std::vector<std::uint8_t> compress(
    std::span<const std::uint8_t> src,
    const CompressOptions& opts = {}) {
    const std::uint64_t bound = compress_bound(static_cast<std::uint64_t>(src.size()), opts);
    std::vector<std::uint8_t> out(static_cast<std::size_t>(bound));
    const std::size_t written = compress_into(src, out, opts);
    out.resize(written);
    return out;
}

[[nodiscard]] inline FrameInfo inspect_frame(std::span<const std::uint8_t> src) {
    ::stratos_FrameInfoC raw{};
    const std::int32_t rc = ::stratos_inspect_frame(detail::ptr_or_empty(src), src.size(), &raw);
    detail::check_trap_if_zero(rc == 0, "stratos_inspect_frame");
    if (rc < 0) {
        throw StratosError(rc, "stratos_inspect_frame");
    }
    FrameInfo info;
    info.format = static_cast<Format>(raw.format);
    info.version = raw.version;
    info.profile = static_cast<Profile>(raw.profile);
    info.tx_mode = static_cast<TxMode>(raw.tx_mode);
    info.block_size = raw.block_size;
    info.dict_id = raw.dict_id;
    info.header_bytes = raw.header_bytes;
    info.flags = static_cast<Flags>(raw.flags);
    info.content_size = raw.content_size;
    info.stream_id = raw.stream_id;
    return info;
}

[[nodiscard]] inline std::size_t decompress_into(
    std::span<const std::uint8_t> src,
    std::span<std::uint8_t> dst,
    std::span<const std::uint8_t> dict = {},
    std::uint32_t num_threads = 0) {
    const std::int64_t n = dict.empty()
        ? ::stratos_decompress_buf(
              detail::ptr_or_empty(src), src.size(),
              detail::mut_ptr_or_empty(dst), dst.size(),
              num_threads)
        : ::stratos_decompress_ex(
              detail::ptr_or_empty(src), src.size(),
              detail::mut_ptr_or_empty(dst), dst.size(),
              detail::ptr_or_empty(dict), dict.size(),
              num_threads);
    detail::check_trap_if_zero(n == 0, dict.empty() ? "stratos_decompress_buf" : "stratos_decompress_ex");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), dict.empty() ? "stratos_decompress_buf" : "stratos_decompress_ex");
    }
    return static_cast<std::size_t>(n);
}

[[nodiscard]] inline std::vector<std::uint8_t> decompress(
    std::span<const std::uint8_t> src,
    std::size_t max_uncompressed = 0,
    std::span<const std::uint8_t> dict = {},
    std::uint32_t num_threads = 0) {
    std::size_t cap = max_uncompressed;
    if (cap == 0) {
        const FrameInfo info = inspect_frame(src);
        if (!info.has_known_size()) {
            throw StratosError(static_cast<std::int32_t>(Status::InvalidArg),
                               "stratos::decompress(unknown content_size: pass max_uncompressed)");
        }
        cap = static_cast<std::size_t>(info.content_size);
    }
    std::vector<std::uint8_t> out(cap);
    const std::size_t written = decompress_into(src, out, dict, num_threads);
    out.resize(written);
    return out;
}

// ============================================================================
// O(1) STSK Random-Access Seek, Dictionary Training & Adaptive Link Selector
// ============================================================================

[[nodiscard]] inline std::size_t seek_read_into(
    std::span<const std::uint8_t> archive,
    std::uint64_t offset,
    std::span<std::uint8_t> dst,
    std::span<const std::uint8_t> dict = {}) {
    const std::int64_t n = ::stratos_seek_read_buf(
        detail::ptr_or_empty(archive), archive.size(),
        offset,
        detail::mut_ptr_or_empty(dst), dst.size(),
        detail::ptr_or_empty(dict), dict.size());
    detail::check_trap_if_zero(n == 0, "stratos_seek_read_buf");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), "stratos_seek_read_buf");
    }
    return static_cast<std::size_t>(n);
}

[[nodiscard]] inline std::vector<std::uint8_t> seek_read(
    std::span<const std::uint8_t> archive,
    std::uint64_t offset,
    std::size_t length,
    std::span<const std::uint8_t> dict = {}) {
    std::vector<std::uint8_t> out(length);
    const std::size_t got = seek_read_into(archive, offset, out, dict);
    out.resize(got);
    return out;
}

[[nodiscard]] inline std::vector<std::uint8_t> train_dict(
    std::span<const std::span<const std::uint8_t>> samples,
    std::size_t max_dict_bytes = 32'768) {
    if (samples.empty() || max_dict_bytes == 0) {
        throw StratosError(static_cast<std::int32_t>(Status::InvalidArg), "stratos_dict_train");
    }
    std::size_t total_len = 0;
    std::vector<std::uint64_t> lens;
    lens.reserve(samples.size());
    for (const auto& s : samples) {
        total_len += s.size();
        lens.push_back(static_cast<std::uint64_t>(s.size()));
    }
    std::vector<std::uint8_t> concat;
    concat.reserve(total_len);
    for (const auto& s : samples) {
        concat.insert(concat.end(), s.begin(), s.end());
    }
    std::vector<std::uint8_t> out(max_dict_bytes);
    const std::int64_t n = ::stratos_dict_train(
        detail::ptr_or_empty(concat), concat.size(),
        lens.data(), lens.size(),
        static_cast<std::uint64_t>(max_dict_bytes),
        out.data(), out.size());
    detail::check_trap_if_zero(n == 0, "stratos_dict_train");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), "stratos_dict_train");
    }
    out.resize(static_cast<std::size_t>(n));
    return out;
}

[[nodiscard]] inline SelectedParams select_params(
    const LinkHint& hint,
    std::span<const std::uint8_t> sample = {}) {
    ::stratos_LinkHintC h{};
    h.link_mbps = hint.link_mbps;
    h.latency_budget_us = hint.latency_budget_us;
    h.loss_rate_ppm = hint.loss_rate_ppm;
    h.payload_bytes = hint.payload_bytes;
    h.prefer_ratio = hint.prefer_ratio ? 1u : 0u;
    ::stratos_SelectedParamsC raw{};
    const std::int32_t rc = ::stratos_select_params(
        &h, detail::ptr_or_empty(sample), sample.size(), &raw);
    detail::check_trap_if_zero(rc == 0, "stratos_select_params");
    if (rc < 0) {
        throw StratosError(rc, "stratos_select_params");
    }
    SelectedParams sp;
    sp.profile = static_cast<Profile>(raw.profile);
    sp.tx_mode = static_cast<TxMode>(raw.tx_mode);
    sp.fec_group_k = raw.fec_group_k;
    sp.fec_group_m = raw.fec_group_m;
    sp.block_size = raw.block_size;
    sp.flags = static_cast<Flags>(raw.flags);
    return sp;
}

// ============================================================================
// Bounded-RAM Multi-GB File Streaming
// ============================================================================

[[nodiscard]] inline FileStreamStats compress_file(
    const std::filesystem::path& in_path,
    const std::filesystem::path& out_path,
    const CompressOptions& opts = {}) {
    const std::string in_s = in_path.string();
    const std::string out_s = out_path.string();
    std::uint64_t peak = 0;
    const std::int64_t n = ::stratos_compress_file(
        in_s.c_str(), out_s.c_str(),
        detail::ptr_or_empty(opts.dict), opts.dict.size(),
        static_cast<std::uint8_t>(opts.profile),
        static_cast<std::uint8_t>(opts.tx_mode),
        static_cast<std::uint32_t>(opts.flags),
        opts.block_size,
        opts.fec_k,
        opts.fec_m,
        &peak);
    detail::check_trap_if_zero(n == 0, "stratos_compress_file");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), "stratos_compress_file");
    }
    return FileStreamStats{static_cast<std::uint64_t>(n), peak};
}

[[nodiscard]] inline FileStreamStats decompress_file(
    const std::filesystem::path& in_path,
    const std::filesystem::path& out_path,
    std::span<const std::uint8_t> dict = {}) {
    const std::string in_s = in_path.string();
    const std::string out_s = out_path.string();
    std::uint64_t peak = 0;
    const std::int64_t n = ::stratos_decompress_file(
        in_s.c_str(), out_s.c_str(),
        detail::ptr_or_empty(dict), dict.size(),
        &peak);
    detail::check_trap_if_zero(n == 0, "stratos_decompress_file");
    if (n < 0) {
        throw StratosError(static_cast<std::int32_t>(n), "stratos_decompress_file");
    }
    return FileStreamStats{static_cast<std::uint64_t>(n), peak};
}

// ============================================================================
// Wide-Stripe High-Rate LCH-FFT + FWHT Reed-Solomon Erasure Coding (K+M <= 256)
// ============================================================================

inline void rs_wide_encode_into(
    std::span<const std::uint8_t> data_shards,
    std::span<std::uint8_t> parity_shards,
    std::uint32_t k,
    std::uint32_t m,
    std::uint64_t shard_len,
    std::uint32_t num_threads = 0) {
    const std::int32_t rc = ::stratos_rs_wide_encode(
        detail::ptr_or_empty(data_shards), data_shards.size(),
        detail::mut_ptr_or_empty(parity_shards), parity_shards.size(),
        k, m, shard_len, num_threads);
    detail::check_trap_if_zero(rc == 0, "stratos_rs_wide_encode");
    if (rc < 0) {
        throw StratosError(rc, "stratos_rs_wide_encode");
    }
}

[[nodiscard]] inline std::vector<std::uint8_t> rs_wide_encode(
    std::span<const std::uint8_t> data_shards,
    std::uint32_t k,
    std::uint32_t m,
    std::uint64_t shard_len,
    std::uint32_t num_threads = 0) {
    std::vector<std::uint8_t> parity(static_cast<std::size_t>(m) * static_cast<std::size_t>(shard_len));
    rs_wide_encode_into(data_shards, parity, k, m, shard_len, num_threads);
    return parity;
}

inline void rs_wide_reconstruct(
    std::span<std::uint8_t> all_shards,
    std::span<const std::uint8_t> present_mask,
    std::uint32_t k,
    std::uint32_t m,
    std::uint64_t shard_len,
    std::uint32_t num_threads = 0) {
    const std::int32_t rc = ::stratos_rs_wide_reconstruct(
        detail::mut_ptr_or_empty(all_shards), all_shards.size(),
        detail::ptr_or_empty(present_mask), present_mask.size(),
        k, m, shard_len, num_threads);
    detail::check_trap_if_zero(rc == 0, "stratos_rs_wide_reconstruct");
    if (rc < 0) {
        throw StratosError(rc, "stratos_rs_wide_reconstruct");
    }
}

// ============================================================================
// 64-Byte Stack-Owned RAII Incremental STR5 Streaming (Sockets / Pipes / Async)
// ============================================================================

class StreamEncoder {
public:
    explicit StreamEncoder(
        Profile profile = Profile::Fast,
        Flags flags = Flags::FrameCheck32 | Flags::StreamDigest,
        std::uint32_t block_size = 0,
        std::uint64_t pledged_size = UNKNOWN_CONTENT_SIZE,
        std::span<const std::uint8_t> dict = {},
        std::uint32_t num_threads = 0)
        : profile_(profile),
          flags_(flags),
          block_size_(block_size),
          pledged_size_(pledged_size),
          dict_(dict.begin(), dict.end()),
          num_threads_(num_threads) {}

    StreamEncoder(const StreamEncoder&) = delete;
    StreamEncoder& operator=(const StreamEncoder&) = delete;
    StreamEncoder(StreamEncoder&&) noexcept = default;
    StreamEncoder& operator=(StreamEncoder&&) noexcept = default;

    [[nodiscard]] std::array<std::uint8_t, STR5_HDR_BYTES> init() {
        std::array<std::uint8_t, STR5_HDR_BYTES> hdr{};
        const std::int64_t n = ::stratos_stream_enc_init(
            &st_, hdr.data(), hdr.size(),
            detail::ptr_or_empty(dict_), dict_.size(),
            static_cast<std::uint8_t>(profile_),
            static_cast<std::uint32_t>(flags_),
            block_size_,
            pledged_size_);
        detail::check_trap_if_zero(n == 0, "stratos_stream_enc_init");
        if (n < 0) {
            throw StratosError(static_cast<std::int32_t>(n), "stratos_stream_enc_init");
        }
        return hdr;
    }

    [[nodiscard]] std::size_t write_block_into(
        std::span<const std::uint8_t> src,
        std::span<std::uint8_t> dst) {
        const std::int64_t n = ::stratos_stream_enc_block(
            &st_,
            detail::ptr_or_empty(src), src.size(),
            detail::mut_ptr_or_empty(dst), dst.size(),
            detail::ptr_or_empty(dict_), dict_.size(),
            num_threads_);
        detail::check_trap_if_zero(n == 0 && !src.empty(), "stratos_stream_enc_block");
        if (n < 0) {
            throw StratosError(static_cast<std::int32_t>(n), "stratos_stream_enc_block");
        }
        return static_cast<std::size_t>(n);
    }

    [[nodiscard]] std::vector<std::uint8_t> write_block(std::span<const std::uint8_t> src) {
        CompressOptions copts;
        copts.profile = profile_;
        copts.flags = flags_;
        copts.block_size = st_.block_size;
        const std::uint64_t bound = compress_bound(static_cast<std::uint64_t>(src.size()), copts);
        std::vector<std::uint8_t> out(static_cast<std::size_t>(bound));
        const std::size_t written = write_block_into(src, out);
        out.resize(written);
        return out;
    }

    [[nodiscard]] std::size_t finish_into(std::span<std::uint8_t> dst_tail) {
        const std::int64_t n = ::stratos_stream_enc_finish(
            &st_, detail::mut_ptr_or_empty(dst_tail), dst_tail.size());
        detail::check_trap_if_zero(n == 0, "stratos_stream_enc_finish");
        if (n < 0) {
            throw StratosError(static_cast<std::int32_t>(n), "stratos_stream_enc_finish");
        }
        return static_cast<std::size_t>(n);
    }

    [[nodiscard]] std::vector<std::uint8_t> finish() {
        std::vector<std::uint8_t> tail(STR5_TAIL_BYTES);
        const std::size_t n = finish_into(tail);
        tail.resize(n);
        return tail;
    }

    [[nodiscard]] std::uint64_t total_in() const noexcept { return st_.total_in; }
    [[nodiscard]] std::uint64_t total_out() const noexcept { return st_.total_out; }
    [[nodiscard]] std::uint32_t frame_seq() const noexcept { return st_.frame_seq; }
    [[nodiscard]] std::uint32_t block_size() const noexcept { return st_.block_size; }
    [[nodiscard]] std::uint32_t dict_id() const noexcept { return st_.dict_id; }
    [[nodiscard]] bool is_finished() const noexcept { return st_.phase == 2u; }

private:
    ::stratos_StreamStateC st_{};
    Profile profile_;
    Flags flags_;
    std::uint32_t block_size_;
    std::uint64_t pledged_size_;
    std::vector<std::uint8_t> dict_;
    std::uint32_t num_threads_;
};

class StreamDecoder {
public:
    explicit StreamDecoder(
        std::span<const std::uint8_t> dict = {},
        std::uint32_t num_threads = 0)
        : dict_(dict.begin(), dict.end()), num_threads_(num_threads) {}

    StreamDecoder(const StreamDecoder&) = delete;
    StreamDecoder& operator=(const StreamDecoder&) = delete;
    StreamDecoder(StreamDecoder&&) noexcept = default;
    StreamDecoder& operator=(StreamDecoder&&) noexcept = default;

    void init(std::span<const std::uint8_t> hdr32) {
        const std::int32_t rc = ::stratos_stream_dec_init(
            &st_,
            detail::ptr_or_empty(hdr32), hdr32.size(),
            detail::ptr_or_empty(dict_), dict_.size());
        detail::check_trap_if_zero(rc == 0, "stratos_stream_dec_init");
        if (rc < 0) {
            throw StratosError(rc, "stratos_stream_dec_init");
        }
    }

    [[nodiscard]] StreamFrameResult read_frame_into(
        std::span<const std::uint8_t> src,
        std::span<std::uint8_t> dst) {
        std::uint64_t consumed = 0;
        const std::int64_t n = ::stratos_stream_dec_frame(
            &st_,
            detail::ptr_or_empty(src), src.size(),
            detail::mut_ptr_or_empty(dst), dst.size(),
            detail::ptr_or_empty(dict_), dict_.size(),
            &consumed,
            num_threads_);
        if (n == 0) {
            detail::check_trap_if_zero(true, "stratos_stream_dec_frame");
            return StreamFrameResult{0, static_cast<std::size_t>(consumed), true};
        }
        if (n == static_cast<std::int64_t>(Status::Truncated)) {
            if (consumed == 0 && !(src.size() >= 16 && src[8] == 0xFFu)) {
                throw NeedMoreInputError("stratos_stream_dec_frame");
            }
            throw StratosError(static_cast<std::int32_t>(n), "stratos_stream_dec_frame");
        }
        if (n < 0) {
            throw StratosError(static_cast<std::int32_t>(n), "stratos_stream_dec_frame");
        }
        return StreamFrameResult{static_cast<std::size_t>(n), static_cast<std::size_t>(consumed), false};
    }

    [[nodiscard]] std::uint64_t total_in() const noexcept { return st_.total_in; }
    [[nodiscard]] std::uint64_t total_out() const noexcept { return st_.total_out; }
    [[nodiscard]] std::uint32_t frame_seq() const noexcept { return st_.frame_seq; }
    [[nodiscard]] std::uint32_t block_size() const noexcept { return st_.block_size; }
    [[nodiscard]] std::uint64_t pledged_size() const noexcept { return st_.pledged_size; }
    [[nodiscard]] std::uint32_t dict_id() const noexcept { return st_.dict_id; }
    [[nodiscard]] bool is_finished() const noexcept { return st_.phase == 4u; }

private:
    ::stratos_StreamStateC st_{};
    std::vector<std::uint8_t> dict_;
    std::uint32_t num_threads_;
};

} // namespace stratos

#endif // STRATOS_CPP20_HPP
