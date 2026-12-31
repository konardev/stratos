//! Raw C11 ABI v1.3 FFI declarations generated to match `include/stratos_blood.h`.

use std::os::raw::c_char;

#[repr(C)]
#[derive(Debug, Clone, Copy, Default)]
pub struct FrameInfoC {
    pub format: u8,
    pub version: u8,
    pub profile: u8,
    pub tx_mode: u8,
    pub block_size: u32,
    pub dict_id: u32,
    pub header_bytes: u32,
    pub flags: u32,
    pub reserved: u32,
    pub content_size: u64,
    pub stream_id: u64,
}

#[repr(C)]
#[derive(Debug, Clone, Copy, Default)]
pub struct LinkHintC {
    pub link_mbps: u32,
    pub latency_budget_us: u32,
    pub loss_rate_ppm: u32,
    pub payload_bytes: u32,
    pub prefer_ratio: u8,
    pub pad0: u8,
    pub pad1: u8,
    pub pad2: u8,
}

#[repr(C)]
#[derive(Debug, Clone, Copy, Default)]
pub struct SelectedParamsC {
    pub profile: u8,
    pub tx_mode: u8,
    pub fec_group_k: u8,
    pub fec_group_m: u8,
    pub block_size: u32,
    pub flags: u32,
}

#[repr(C)]
#[derive(Debug, Clone, Copy, Default)]
pub struct StreamStateC {
    pub stream_hash: u64,
    pub total_in: u64,
    pub total_out: u64,
    pub pledged_size: u64,
    pub flags: u32,
    pub block_size: u32,
    pub dict_id: u32,
    pub frame_seq: u32,
    pub img_w: u32,
    pub img_row_bytes: u32,
    pub img_hdr_len: u32,
    pub profile: u8,
    pub tx_mode: u8,
    pub img_ch: u8,
    pub phase: u8,
}

const _: () = assert!(std::mem::size_of::<FrameInfoC>() == 40);
const _: () = assert!(std::mem::align_of::<FrameInfoC>() == 8);
const _: () = assert!(std::mem::size_of::<LinkHintC>() == 20);
const _: () = assert!(std::mem::align_of::<LinkHintC>() == 4);
const _: () = assert!(std::mem::size_of::<SelectedParamsC>() == 12);
const _: () = assert!(std::mem::align_of::<SelectedParamsC>() == 4);
const _: () = assert!(std::mem::size_of::<StreamStateC>() == 64);
const _: () = assert!(std::mem::align_of::<StreamStateC>() == 8);

extern "C" {
    pub fn stratos_abi_version() -> u32;
    pub fn stratos_build_tier() -> u32;
    pub fn stratos_compress_bound(
        src_len: u64,
        profile_id: u8,
        tx_mode_id: u8,
        flags: u32,
    ) -> u64;
    pub fn stratos_compress_bound_ex(
        src_len: u64,
        profile_id: u8,
        tx_mode_id: u8,
        flags: u32,
        block_size: u32,
        fec_k: u8,
        fec_m: u8,
    ) -> u64;
    pub fn stratos_compress_buf(
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        profile_id: u8,
        tx_mode_id: u8,
        flags: u32,
        num_threads: u32,
    ) -> i64;
    pub fn stratos_compress_ex(
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        profile_id: u8,
        tx_mode_id: u8,
        flags: u32,
        block_size: u32,
        fec_k: u8,
        fec_m: u8,
        num_threads: u32,
    ) -> i64;
    pub fn stratos_compress_file(
        in_path: *const c_char,
        out_path: *const c_char,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        profile_id: u8,
        tx_mode_id: u8,
        flags: u32,
        block_size: u32,
        fec_k: u8,
        fec_m: u8,
        out_peak_mem: *mut u64,
    ) -> i64;
    pub fn stratos_decompress_buf(
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        num_threads: u32,
    ) -> i64;
    pub fn stratos_decompress_ex(
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        num_threads: u32,
    ) -> i64;
    pub fn stratos_decompress_file(
        in_path: *const c_char,
        out_path: *const c_char,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        out_peak_mem: *mut u64,
    ) -> i64;
    pub fn stratos_dict_train(
        samples_concat_ptr: *const u8,
        samples_concat_len: usize,
        sample_lens_ptr: *const u64,
        sample_lens_len: usize,
        max_dict_bytes: u64,
        dst_dict_ptr: *mut u8,
        dst_dict_len: usize,
    ) -> i64;
    pub fn stratos_inspect_frame(
        src_ptr: *const u8,
        src_len: usize,
        out_info: *mut FrameInfoC,
    ) -> i32;
    pub fn stratos_rs_wide_encode(
        data_shards_ptr: *const u8,
        data_shards_len: usize,
        parity_shards_ptr: *mut u8,
        parity_shards_len: usize,
        k: u32,
        m: u32,
        shard_len: u64,
        num_threads: u32,
    ) -> i32;
    pub fn stratos_rs_wide_reconstruct(
        all_shards_ptr: *mut u8,
        all_shards_len: usize,
        present_mask_ptr: *const u8,
        present_mask_len: usize,
        k: u32,
        m: u32,
        shard_len: u64,
        num_threads: u32,
    ) -> i32;
    pub fn stratos_seek_read_buf(
        archive_ptr: *const u8,
        archive_len: usize,
        offset: u64,
        dst_ptr: *mut u8,
        dst_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
    ) -> i64;
    pub fn stratos_select_params(
        hint: *const LinkHintC,
        sample_ptr: *const u8,
        sample_len: usize,
        out_params: *mut SelectedParamsC,
    ) -> i32;
    pub fn stratos_stream_enc_init(
        st: *mut StreamStateC,
        dst_hdr_ptr: *mut u8,
        dst_hdr_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        profile_id: u8,
        flags: u32,
        block_size: u32,
        pledged_size: u64,
    ) -> i64;
    pub fn stratos_stream_enc_block(
        st: *mut StreamStateC,
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        num_threads: u32,
    ) -> i64;
    pub fn stratos_stream_enc_finish(
        st: *mut StreamStateC,
        dst_tail_ptr: *mut u8,
        dst_tail_len: usize,
    ) -> i64;
    pub fn stratos_stream_dec_init(
        st: *mut StreamStateC,
        hdr32_ptr: *const u8,
        hdr32_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
    ) -> i32;
    pub fn stratos_stream_dec_frame(
        st: *mut StreamStateC,
        src_ptr: *const u8,
        src_len: usize,
        dst_ptr: *mut u8,
        dst_len: usize,
        dict_bytes_ptr: *const u8,
        dict_bytes_len: usize,
        consumed_out: *mut u64,
        num_threads: u32,
    ) -> i64;

    pub fn blood_thread_enter() -> i32;
    pub fn blood_thread_leave();
    pub fn blood_last_trap_code() -> i32;
    pub fn blood_last_trap_msg() -> *const c_char;
}
