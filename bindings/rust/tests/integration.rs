use stratos::{
    abi_version, build_tier, compress, compress_bound, compress_bound_ex, compress_ex, compress_file,
    decompress, decompress_ex, decompress_file, inspect_frame, rs_wide_encode, rs_wide_reconstruct,
    seek_read, select_params, train_dict, BuildTier, CompressOptions, Flags, Format, FrameStep, LinkHint,
    Profile, Status, StreamDecoder, StreamEncoder, TxMode,
};

fn make_ndjson(rows: usize) -> Vec<u8> {
    let mut out = Vec::with_capacity(rows * 96);
    for i in 0..rows {
        let line = format!(
            "{{\"ts\":{},\"svc\":\"edge-{}\",\"lat_ms\":{}.{},\"ok\":true,\"host\":\"10.0.{}.{}\"}}\n",
            1_700_000_000 + i * 10,
            i % 4,
            12 + (i % 7),
            i % 10,
            (i / 256) % 256,
            i % 256
        );
        out.extend_from_slice(line.as_bytes());
    }
    out
}

#[test]
fn test_01_abi_version_and_bounds() {
    let (maj, min) = abi_version().expect("abi_version");
    assert_eq!((maj, min), (1, 3));
    let tier = build_tier().expect("build_tier");
    assert!(tier == BuildTier::Core || tier == BuildTier::Full);
    if let Ok(exp) = std::env::var("STRATOS_EXPECT_TIER") {
        if exp == "1" {
            assert_eq!(tier, BuildTier::Core);
        } else if exp == "2" {
            assert_eq!(tier, BuildTier::Full);
        }
    }
    let lrm_src = make_ndjson(256);
    let lrm_wire = compress(&lrm_src, Profile::Fast, Flags::DEFAULT_STORAGE | Flags::LONG_RANGE).expect("lrm compress");
    assert_eq!(decompress(&lrm_wire).expect("lrm decompress"), lrm_src);
    let b1 = compress_bound(65_536, Profile::Fast, TxMode::Storage, Flags::DEFAULT_STORAGE).unwrap();
    let b2 = compress_bound_ex(
        65_536,
        Profile::Rpc,
        TxMode::FecGroup,
        Flags::NONE,
        4096,
        4,
        2,
    )
    .unwrap();
    assert!(b1 >= 65_536);
    assert!(b2 >= 65_536);
}

#[test]
fn test_02_oneshot_profiles_inspect_and_seek() {
    let src = make_ndjson(2500);
    for profile in [
        Profile::Turbo,
        Profile::Fast,
        Profile::Balanced,
        Profile::High,
        Profile::ArchivalFast,
        Profile::ArchivalMax,
    ] {
        let wire = compress(&src, profile, Flags::DEFAULT_STORAGE).expect("compress");
        assert!(wire.len() < src.len() / 4, "profile {profile:?} should compress well");

        let info = inspect_frame(&wire).expect("inspect_frame");
        assert_eq!(info.format, Format::Str5);
        assert_eq!(info.profile, profile);
        assert_eq!(info.content_size, Some(src.len() as u64));

        let restored = decompress(&wire).expect("decompress");
        assert_eq!(restored, src);

        let off = 12_345u64;
        let len = 4_096usize;
        let slice = seek_read(&wire, off, len, None).expect("seek_read");
        assert_eq!(slice.as_slice(), &src[off as usize..off as usize + len]);
    }
}

#[test]
fn test_03_dict_train_rpc_and_fail_closed_enforcement() {
    let samples_owned: Vec<Vec<u8>> = (0..24)
        .map(|k| make_ndjson(18 + (k % 5)))
        .collect();
    let sample_refs: Vec<&[u8]> = samples_owned.iter().map(|v| v.as_slice()).collect();
    let dict = train_dict(&sample_refs, 8192).expect("train_dict");
    assert!(!dict.is_empty());

    let msg = make_ndjson(40);
    let opts = CompressOptions {
        profile: Profile::RpcRatio,
        tx_mode: TxMode::RpcCompact,
        flags: Flags::FRAME_CHECK_32,
        dict: Some(&dict),
        ..Default::default()
    };
    let wire = compress_ex(&msg, &opts).expect("compress_ex rpc dict");
    let info = inspect_frame(&wire).expect("inspect rpc");
    assert_eq!(info.format, Format::S5rp);
    assert_ne!(info.dict_id, 0);

    // Missing dict must fail closed
    let err_missing = decompress(&wire).unwrap_err();
    assert_eq!(err_missing.status(), Some(Status::MissingDict));

    // Wrong dict must fail closed
    let wrong_dict = vec![0x5Au8; dict.len()];
    let err_mismatch = decompress_ex(&wire, Some(&wrong_dict), None, 0).unwrap_err();
    assert_eq!(err_mismatch.status(), Some(Status::DictMismatch));

    // Right dict succeeds byte-exact
    let restored = decompress_ex(&wire, Some(&dict), None, 0).expect("decompress_ex dict");
    assert_eq!(restored, msg);
}

#[test]
fn test_04_s5pk_rs_fec_and_corrupt_rejection() {
    let src = make_ndjson(1600);
    let opts = CompressOptions {
        profile: Profile::Fast,
        tx_mode: TxMode::FecGroup,
        flags: Flags::FRAME_CHECK_32,
        block_size: 4096,
        fec_k: 4,
        fec_m: 2,
        ..Default::default()
    };
    let wire = compress_ex(&src, &opts).expect("compress_ex fec");
    let info = inspect_frame(&wire).expect("inspect s5pk");
    assert_eq!(info.format, Format::S5pk);

    let restored = decompress(&wire).expect("decompress s5pk");
    assert_eq!(restored, src);

    // Corrupt a byte in a standard checked STR5 archive -> must fail closed
    let mut checked = compress(&src, Profile::Fast, Flags::DEFAULT_STORAGE).unwrap();
    let mid = checked.len() / 2;
    checked[mid] ^= 0xFF;
    assert!(decompress(&checked).is_err());
}

#[test]
fn test_05_select_params() {
    let sample = make_ndjson(256);
    let hint = LinkHint {
        link_mbps: 100,
        latency_budget_us: 20_000,
        loss_rate_ppm: 5_000,
        payload_bytes: sample.len() as u32,
        prefer_ratio: true,
    };
    let sel = select_params(&hint, &sample).expect("select_params");
    assert!(sel.block_size >= 4096);
    assert_eq!(sel.tx_mode, TxMode::FecGroup);
}

#[test]
fn test_06_incremental_stream_enc_dec_and_backpressure() {
    let c1 = make_ndjson(400);
    let c2 = make_ndjson(500);
    let c3 = make_ndjson(300);
    let mut expected = Vec::new();
    expected.extend_from_slice(&c1);
    expected.extend_from_slice(&c2);
    expected.extend_from_slice(&c3);

    let (mut enc, mut wire) = StreamEncoder::new(
        Profile::Fast,
        Flags::FRAME_CHECK_32 | Flags::STREAM_DIGEST,
        65_536,
        None,
        None,
    )
    .expect("enc init");
    wire.extend_from_slice(&enc.encode_block(&c1, None, 0).expect("enc b1"));
    wire.extend_from_slice(&enc.encode_block(&c2, None, 0).expect("enc b2"));
    wire.extend_from_slice(&enc.encode_block(&c3, None, 0).expect("enc b3"));
    wire.extend_from_slice(&enc.finish().expect("enc finish"));
    assert_eq!(enc.total_in(), expected.len() as u64);

    let mut dec = StreamDecoder::new(&wire[..32], None).expect("dec init");
    // Feed truncated partial slice first to verify NeedMoreInput
    let partial = dec.decompress_frame(&wire[32..40], None, 0).expect("partial");
    assert_eq!(partial, FrameStep::NeedMoreInput);

    let mut pos = 32usize;
    let mut out = Vec::new();
    let mut ended = false;
    while pos < wire.len() {
        match dec.decompress_frame(&wire[pos..], None, 0).expect("dec frame") {
            FrameStep::Frame { data, consumed } => {
                assert!(consumed > 0);
                out.extend_from_slice(&data);
                pos += consumed;
            }
            FrameStep::StreamEnd { consumed } => {
                pos += consumed;
                ended = true;
                break;
            }
            FrameStep::NeedMoreInput => panic!("unexpected NeedMoreInput on complete buffer"),
        }
    }
    assert!(ended);
    assert_eq!(pos, wire.len());
    assert_eq!(out, expected);
}

#[test]
fn test_07_bounded_ram_file_streaming() {
    let src = make_ndjson(3000);
    let tmp = std::env::temp_dir();
    let pid = std::process::id();
    let in_p = tmp.join(format!("stratos_rs_in_{pid}.jsonl"));
    let s5_p = tmp.join(format!("stratos_rs_out_{pid}.s5"));
    let out_p = tmp.join(format!("stratos_rs_dec_{pid}.jsonl"));

    std::fs::write(&in_p, &src).expect("write input");
    let opts = CompressOptions {
        profile: Profile::Fast,
        flags: Flags::DEFAULT_STORAGE,
        ..Default::default()
    };
    let (c_bytes, c_peak) = compress_file(&in_p, &s5_p, &opts).expect("compress_file");
    assert!(c_bytes > 0 && (c_bytes as usize) < src.len() / 4);
    assert!(c_peak < 4 * 1024 * 1024, "peak_ram {c_peak} >= 4 MiB");

    let (d_bytes, d_peak) = decompress_file(&s5_p, &out_p, None).expect("decompress_file");
    assert_eq!(d_bytes as usize, src.len());
    assert!(d_peak < 4 * 1024 * 1024, "dec peak_ram {d_peak} >= 4 MiB");

    let restored = std::fs::read(&out_p).expect("read restored");
    assert_eq!(restored, src);

    let _ = std::fs::remove_file(&in_p);
    let _ = std::fs::remove_file(&s5_p);
    let _ = std::fs::remove_file(&out_p);
}

#[test]
fn test_08_rs_wide_erasure_coding() {
    let k = 224u32;
    let m = 32u32;
    let sl = 256u64;
    let mut data = vec![0u8; (k as usize) * (sl as usize)];
    for (i, b) in data.iter_mut().enumerate() {
        *b = ((i.wrapping_mul(131) ^ (i >> 5)) & 0xFF) as u8;
    }

    let parity = rs_wide_encode(&data, k, m, sl, 0).expect("rs_wide_encode");
    assert_eq!(parity.len(), (m as usize) * (sl as usize));

    let mut all = Vec::with_capacity(data.len() + parity.len());
    all.extend_from_slice(&data);
    all.extend_from_slice(&parity);

    let mut mask = vec![1u8; (k + m) as usize];
    // Drop 32 shards (maximum recoverable burst)
    for drop_idx in (0..32usize).map(|j| j * 7) {
        mask[drop_idx] = 0;
        let off = drop_idx * (sl as usize);
        for b in &mut all[off..off + (sl as usize)] {
            *b = 0xAA;
        }
    }

    rs_wide_reconstruct(&mut all, &mask, k, m, sl, 0).expect("rs_wide_reconstruct");
    assert_eq!(&all[..data.len()], data.as_slice());
}

#[test]
fn test_09_std_io_reader_writer_and_zero_alloc_slice_api() {
    use std::io::{Cursor, Read, Write};
    use stratos::{compress_into, decompress_into, StratosReader, StratosWriter};

    let src = make_ndjson(3500);
    // Zero-alloc slice API
    let mut cbuf = vec![0u8; src.len() + 65_536];
    let clen = compress_into(&src, &mut cbuf, Profile::Fast, Flags::DEFAULT_STORAGE).unwrap();
    let mut dbuf = vec![0u8; src.len()];
    let dlen = decompress_into(&cbuf[..clen], &mut dbuf, None, 0).unwrap();
    assert_eq!(&dbuf[..dlen], src.as_slice());

    // std::io::Write -> std::io::Read streaming in 4 KiB chunks with 64 KiB blocks
    let mut writer = StratosWriter::new(
        Vec::new(),
        Profile::Fast,
        Flags::FRAME_CHECK_32 | Flags::STREAM_DIGEST,
        65_536,
        None,
    )
    .expect("StratosWriter::new");
    for chunk in src.chunks(4099) {
        writer.write_all(chunk).expect("write_all");
    }
    let wire = writer.finish().expect("finish");
    assert!(wire.len() < src.len() / 4);

    let mut reader = StratosReader::new(Cursor::new(&wire), None);
    let mut restored = Vec::new();
    let mut small = [0u8; 1021];
    loop {
        let n = reader.read(&mut small).expect("read");
        if n == 0 {
            break;
        }
        restored.extend_from_slice(&small[..n]);
    }
    assert_eq!(restored, src);

    // Truncated stream MUST fail closed with UnexpectedEof
    let trunc = &wire[..wire.len() - 10];
    let mut bad_reader = StratosReader::new(Cursor::new(trunc), None);
    let mut sink = Vec::new();
    let err = bad_reader.read_to_end(&mut sink).unwrap_err();
    assert_eq!(err.kind(), std::io::ErrorKind::UnexpectedEof);
}
