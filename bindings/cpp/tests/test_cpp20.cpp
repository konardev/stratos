// End-to-end C++20 verification suite for `bindings/cpp/stratos.hpp` (all 21 C11 ABI v1.3 exports).
#include "stratos.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {

std::vector<std::uint8_t> make_json_payload(std::size_t n_rows) {
    std::string s;
    s.reserve(n_rows * 96);
    for (std::size_t i = 0; i < n_rows; ++i) {
        s += "{\"ts\":";
        s += std::to_string(1798600000000ULL + i * 17ULL);
        s += ",\"svc\":\"api-gw\",\"lvl\":\"INFO\",\"lat_ms\":";
        s += std::to_string(12 + (i % 40));
        s += ",\"bytes\":";
        s += std::to_string(512 + (i * 73) % 8192);
        s += "}\n";
    }
    return std::vector<std::uint8_t>(s.begin(), s.end());
}

void test_01_abi_and_bounds() {
    assert(stratos::abi_version() == stratos::EXPECTED_ABI_VERSION);
    assert(stratos::abi_version_major() == 1);
    assert(stratos::abi_version_minor() == 3);
    const auto tier = stratos::build_tier();
    assert(tier == stratos::BuildTier::Core || tier == stratos::BuildTier::Full);
    assert(stratos::status_name(static_cast<std::int32_t>(stratos::Status::UnsupportedTransform)) == "UNSUPPORTED_TRANSFORM");
    const auto b1 = stratos::compress_bound(65536);
    assert(b1 > 65536);
    stratos::CompressOptions fec;
    fec.profile = stratos::Profile::Rpc;
    fec.tx_mode = stratos::TxMode::FecGroup;
    fec.block_size = 8192;
    fec.fec_k = 4;
    fec.fec_m = 2;
    const auto b2 = stratos::compress_bound(65536, fec);
    assert(b2 > b1);
}

void test_02_profiles_inspect_and_seek() {
    const auto src = make_json_payload(1200);
    const stratos::Profile profs[] = {
        stratos::Profile::Turbo,
        stratos::Profile::Fast,
        stratos::Profile::Balanced,
        stratos::Profile::High,
        stratos::Profile::ArchivalFast,
        stratos::Profile::ArchivalMax,
    };
    for (auto p : profs) {
        stratos::CompressOptions opts;
        opts.profile = p;
        opts.flags = stratos::Flags::DefaultStorage;
        const auto wire = stratos::compress(src, opts);
        assert(wire.size() < src.size() / 4);
        const auto info = stratos::inspect_frame(wire);
        assert(info.format == stratos::Format::Str5);
        assert(info.profile == p);
        assert(info.has_known_size() && info.content_size == src.size());
        const auto dec = stratos::decompress(wire);
        assert(dec == src);
        // Zero-alloc decompress_into
        std::vector<std::uint8_t> dst(src.size());
        const auto dn = stratos::decompress_into(wire, dst);
        assert(dn == src.size() && dst == src);
        // O(1) STSK seek read
        const auto slice = stratos::seek_read(wire, 12345, 777);
        assert(slice.size() == 777);
        assert(std::equal(slice.begin(), slice.end(), src.begin() + 12345));
    }
}

void test_03_dict_train_rpc_and_fail_closed() {
    const auto src = make_json_payload(1600);
    std::vector<std::span<const std::uint8_t>> samples;
    for (std::size_t off = 0; off + 2048 <= src.size() && samples.size() < 24; off += 2048) {
        samples.emplace_back(src.data() + off, 2048);
    }
    const auto dict = stratos::train_dict(samples, 16384);
    assert(dict.size() >= 256 && dict.size() <= 16384);

    // Compact RPC with dictionary
    const std::span<const std::uint8_t> msg(src.data(), 4096);
    stratos::CompressOptions ropts;
    ropts.profile = stratos::Profile::RpcRatio;
    ropts.tx_mode = stratos::TxMode::RpcCompact;
    ropts.flags = stratos::Flags::FrameCheck32;
    ropts.dict = dict;
    const auto rwire = stratos::compress(msg, ropts);
    const auto rinfo = stratos::inspect_frame(rwire);
    assert(rinfo.format == stratos::Format::S5rp);
    assert(rinfo.dict_id != 0);
    assert(rinfo.content_size == msg.size());

    // Fail-closed: missing dictionary must throw MissingDict
    bool threw_missing = false;
    try {
        (void)stratos::decompress(rwire);
    } catch (const stratos::StratosError& e) {
        threw_missing = (e.status() == stratos::Status::MissingDict);
    }
    assert(threw_missing);

    // Fail-closed: wrong dictionary must throw DictMismatch
    auto bad_dict = dict;
    bad_dict[0] ^= 0xFFu;
    bool threw_mismatch = false;
    try {
        (void)stratos::decompress(rwire, 0, bad_dict);
    } catch (const stratos::StratosError& e) {
        threw_mismatch = (e.status() == stratos::Status::DictMismatch);
    }
    assert(threw_mismatch);

    // Valid decode with matching dict
    const auto rdec = stratos::decompress(rwire, 0, dict);
    assert(rdec.size() == msg.size() && std::equal(rdec.begin(), rdec.end(), msg.begin()));

    // Dictionary-accelerated STR5 + O(1) seek
    stratos::CompressOptions sopts;
    sopts.profile = stratos::Profile::Fast;
    sopts.flags = stratos::Flags::DefaultStorage;
    sopts.block_size = 16384;
    sopts.dict = dict;
    const auto swire = stratos::compress(src, sopts);
    const auto sdec = stratos::decompress(swire, 0, dict);
    assert(sdec == src);
    const auto sslice = stratos::seek_read(swire, 20000, 512, dict);
    assert(std::equal(sslice.begin(), sslice.end(), src.begin() + 20000));
}

void test_04_s5pk_fec_and_select_params() {
    const auto src = make_json_payload(400);
    stratos::LinkHint hint;
    hint.link_mbps = 50;
    hint.latency_budget_us = 2000;
    hint.loss_rate_ppm = 10000;
    hint.payload_bytes = 32768;
    const auto sp = stratos::select_params(hint, std::span<const std::uint8_t>(src.data(), 4096));
    assert(sp.tx_mode == stratos::TxMode::FecGroup);
    assert(sp.fec_group_k >= 2);

    stratos::CompressOptions fopts;
    fopts.profile = stratos::Profile::Rpc;
    fopts.tx_mode = stratos::TxMode::FecGroup;
    fopts.flags = stratos::Flags::FrameCheck32;
    fopts.block_size = 8192;
    fopts.fec_k = 4;
    fopts.fec_m = 2;
    const auto fwire = stratos::compress(src, fopts);
    const auto fdec = stratos::decompress(fwire, src.size() + 1024);
    assert(fdec == src);
}

void test_05_incremental_raii_streaming() {
    const auto src = make_json_payload(2000);
    stratos::StreamEncoder enc(
        stratos::Profile::Fast,
        stratos::Flags::FrameCheck32 | stratos::Flags::StreamDigest,
        32768,
        src.size());
    std::vector<std::uint8_t> wire;
    const auto hdr = enc.init();
    wire.insert(wire.end(), hdr.begin(), hdr.end());

    const std::size_t step = 30000;
    for (std::size_t off = 0; off < src.size(); off += step) {
        const std::size_t len = (std::min)(step, src.size() - off);
        const auto blk = enc.write_block(std::span<const std::uint8_t>(src.data() + off, len));
        wire.insert(wire.end(), blk.begin(), blk.end());
    }
    const auto tail = enc.finish();
    wire.insert(wire.end(), tail.begin(), tail.end());
    assert(enc.is_finished() && enc.total_in() == src.size());

    // Wire-compatible with one-shot decompress
    assert(stratos::decompress(wire) == src);

    // Incremental StreamDecoder with partial NeedMoreInput backpressure
    stratos::StreamDecoder dec;
    dec.init(std::span<const std::uint8_t>(wire.data(), stratos::STR5_HDR_BYTES));
    assert(dec.pledged_size() == src.size());

    // Probe partial buffer -> must throw NeedMoreInputError
    std::vector<std::uint8_t> fbuf(dec.block_size() + 4096);
    bool threw_need_more = false;
    try {
        (void)dec.read_frame_into(
            std::span<const std::uint8_t>(wire.data() + stratos::STR5_HDR_BYTES, 10), fbuf);
    } catch (const stratos::NeedMoreInputError&) {
        threw_need_more = true;
    }
    assert(threw_need_more);

    std::size_t pos = stratos::STR5_HDR_BYTES;
    std::vector<std::uint8_t> out;
    out.reserve(src.size());
    while (true) {
        const auto r = dec.read_frame_into(
            std::span<const std::uint8_t>(wire.data() + pos, wire.size() - pos), fbuf);
        pos += r.bytes_consumed;
        if (r.stream_end) {
            break;
        }
        out.insert(out.end(), fbuf.begin(), fbuf.begin() + static_cast<std::ptrdiff_t>(r.bytes_written));
    }
    assert(dec.is_finished() && pos == wire.size() && out == src);

    // Tampered stream digest must fail closed with ChecksumMismatch
    auto bad = wire;
    bad.back() ^= 0x01u;
    stratos::StreamDecoder bdec;
    bdec.init(std::span<const std::uint8_t>(bad.data(), stratos::STR5_HDR_BYTES));
    std::size_t bpos = stratos::STR5_HDR_BYTES;
    bool threw_chk = false;
    try {
        while (true) {
            const auto r = bdec.read_frame_into(
                std::span<const std::uint8_t>(bad.data() + bpos, bad.size() - bpos), fbuf);
            bpos += r.bytes_consumed;
            if (r.stream_end) break;
        }
    } catch (const stratos::StratosError& e) {
        threw_chk = (e.status() == stratos::Status::ChecksumMismatch);
    }
    assert(threw_chk);
}

void test_06_bounded_ram_file_streaming() {
    const auto src = make_json_payload(1800);
    const auto tmp = std::filesystem::temp_directory_path();
    const auto p_in = tmp / "stratos_cpp20_in.bin";
    const auto p_s5 = tmp / "stratos_cpp20_out.s5";
    const auto p_out = tmp / "stratos_cpp20_restored.bin";

    {
        std::ofstream f(p_in, std::ios::binary);
        f.write(reinterpret_cast<const char*>(src.data()), static_cast<std::streamsize>(src.size()));
    }
    stratos::CompressOptions opts;
    opts.profile = stratos::Profile::Fast;
    opts.flags = stratos::Flags::DefaultStorage;
    opts.block_size = 32768;
    const auto cst = stratos::compress_file(p_in, p_s5, opts);
    assert(cst.bytes_written > 0 && cst.bytes_written < src.size() / 4);
    assert(cst.peak_mem_bytes < 4'194'304ULL);

    const auto dst = stratos::decompress_file(p_s5, p_out);
    assert(dst.bytes_written == src.size());
    assert(dst.peak_mem_bytes < 2'097'152ULL);

    std::ifstream rf(p_out, std::ios::binary);
    const std::vector<std::uint8_t> restored(
        (std::istreambuf_iterator<char>(rf)), std::istreambuf_iterator<char>());
    assert(restored == src);

    std::error_code ec;
    std::filesystem::remove(p_in, ec);
    std::filesystem::remove(p_s5, ec);
    std::filesystem::remove(p_out, ec);
}

void test_07_rs_wide_erasure_coding() {
    const std::uint32_t k = 224, m = 32;
    const std::uint64_t shard_len = 1024;
    std::vector<std::uint8_t> data(static_cast<std::size_t>(k) * shard_len);
    for (std::size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<std::uint8_t>((i * 131u + 17u) & 0xFFu);
    }
    const auto parity = stratos::rs_wide_encode(data, k, m, shard_len);
    assert(parity.size() == static_cast<std::size_t>(m) * shard_len);

    std::vector<std::uint8_t> stripe;
    stripe.reserve(data.size() + parity.size());
    stripe.insert(stripe.end(), data.begin(), data.end());
    stripe.insert(stripe.end(), parity.begin(), parity.end());
    std::vector<std::uint8_t> present(k + m, 1u);

    // Drop 32 shards (mix of data & parity) -> exact reconstruction
    for (std::uint32_t d = 0; d < 24; ++d) {
        const std::uint32_t idx = d * 9;
        present[idx] = 0u;
        std::memset(stripe.data() + static_cast<std::size_t>(idx) * shard_len, 0, shard_len);
    }
    for (std::uint32_t d = 0; d < 8; ++d) {
        const std::uint32_t idx = k + d * 3;
        present[idx] = 0u;
        std::memset(stripe.data() + static_cast<std::size_t>(idx) * shard_len, 0, shard_len);
    }
    stratos::rs_wide_reconstruct(stripe, present, k, m, shard_len);
    assert(std::equal(data.begin(), data.end(), stripe.begin()));

    // Drop 33 shards -> must fail closed with FecUnrecoverable
    present[0] = 0u;
    for (std::uint32_t i = 0; i < 33; ++i) present[i] = 0u;
    bool threw_unrec = false;
    try {
        stratos::rs_wide_reconstruct(stripe, present, k, m, shard_len);
    } catch (const stratos::StratosError& e) {
        threw_unrec = (e.status() == stratos::Status::FecUnrecoverable);
    }
    assert(threw_unrec);
}

} // namespace

int main() {
    test_01_abi_and_bounds();
    test_02_profiles_inspect_and_seek();
    test_03_dict_train_rpc_and_fail_closed();
    test_04_s5pk_fec_and_select_params();
    test_05_incremental_raii_streaming();
    test_06_bounded_ram_file_streaming();
    test_07_rs_wide_erasure_coding();
    std::cout << "C++20 RAII binding test suite PASSED (7/7 tests, all 21 ABI v1.3 exports verified)!\n";
    return 0;
}
