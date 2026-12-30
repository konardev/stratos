//! Standard `std::io::Write` and `std::io::Read` streaming adapters over STRATOS `STR5`.

use std::io::{self, Read, Write};

use crate::{Flags, FrameStep, Profile, StratosError, StreamDecoder, StreamEncoder, STR5_HDR_BYTES};

fn to_io_err(e: StratosError) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// Streaming `std::io::Write` compressor emitting a standard `STR5` stream in bounded RAM.
///
/// Call [`finish`](Self::finish) after writing all data to emit the `STR5` EOS marker and stream
/// digest and surface any final I/O errors.
pub struct StratosWriter<W: Write> {
    inner: Option<W>,
    enc: StreamEncoder,
    buf: Vec<u8>,
    block_size: usize,
    dict: Option<Vec<u8>>,
    num_threads: u32,
    finished: bool,
}

impl<W: Write> StratosWriter<W> {
    /// Create a new streaming `STR5` writer and immediately emit the 32-byte `STR5` header.
    pub fn new(
        mut inner: W,
        profile: Profile,
        flags: Flags,
        block_size: u32,
        dict: Option<&[u8]>,
    ) -> io::Result<Self> {
        let (enc, hdr) =
            StreamEncoder::new(profile, flags, block_size, None, dict).map_err(to_io_err)?;
        inner.write_all(&hdr)?;
        let eff_blk = (enc.block_size() as usize).max(4096);
        Ok(Self {
            inner: Some(inner),
            enc,
            buf: Vec::with_capacity(eff_blk.min(262_144)),
            block_size: eff_blk,
            dict: dict.map(|d| d.to_vec()),
            num_threads: 0,
            finished: false,
        })
    }

    /// Set the worker thread count (`0` = auto).
    pub fn with_threads(mut self, num_threads: u32) -> Self {
        self.num_threads = num_threads;
        self
    }

    fn flush_buffered(&mut self) -> io::Result<()> {
        if self.buf.is_empty() {
            return Ok(());
        }
        let frame = self
            .enc
            .encode_block(&self.buf, self.dict.as_deref(), self.num_threads)
            .map_err(to_io_err)?;
        self.buf.clear();
        if let Some(w) = self.inner.as_mut() {
            w.write_all(&frame)?;
        }
        Ok(())
    }

    /// Flush remaining buffered bytes, emit the `STR5` EOS + digest trailer, and return the inner writer.
    pub fn finish(mut self) -> io::Result<W> {
        self.finish_in_place()?;
        Ok(self.inner.take().expect("StratosWriter inner already taken"))
    }

    fn finish_in_place(&mut self) -> io::Result<()> {
        if self.finished {
            return Ok(());
        }
        self.flush_buffered()?;
        let tail = self.enc.finish().map_err(to_io_err)?;
        if let Some(w) = self.inner.as_mut() {
            w.write_all(&tail)?;
            w.flush()?;
        }
        self.finished = true;
        Ok(())
    }
}

impl<W: Write> Write for StratosWriter<W> {
    fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        if self.finished {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "write after StratosWriter::finish",
            ));
        }
        let mut off = 0usize;
        while off < data.len() {
            if self.buf.is_empty() && data.len() - off >= self.block_size {
                let frame = self
                    .enc
                    .encode_block(
                        &data[off..off + self.block_size],
                        self.dict.as_deref(),
                        self.num_threads,
                    )
                    .map_err(to_io_err)?;
                if let Some(w) = self.inner.as_mut() {
                    w.write_all(&frame)?;
                }
                off += self.block_size;
            } else {
                let take = (self.block_size - self.buf.len()).min(data.len() - off);
                self.buf.extend_from_slice(&data[off..off + take]);
                off += take;
                if self.buf.len() >= self.block_size {
                    self.flush_buffered()?;
                }
            }
        }
        Ok(data.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        self.flush_buffered()?;
        if let Some(w) = self.inner.as_mut() {
            w.flush()?;
        }
        Ok(())
    }
}

impl<W: Write> Drop for StratosWriter<W> {
    fn drop(&mut self) {
        let _ = self.finish_in_place();
    }
}

/// Streaming `std::io::Read` decompressor decoding a standard `STR5` stream in bounded RAM.
///
/// Fails closed with `UnexpectedEof` if the underlying reader terminates before the verified `EOS`.
pub struct StratosReader<R: Read> {
    inner: R,
    dec: Option<StreamDecoder>,
    dict: Option<Vec<u8>>,
    num_threads: u32,
    in_buf: Vec<u8>,
    in_pos: usize,
    out_buf: Vec<u8>,
    out_pos: usize,
    eof: bool,
}

impl<R: Read> StratosReader<R> {
    /// Wrap a reader yielding a `STR5` stream with optional prefix dictionary.
    pub fn new(inner: R, dict: Option<&[u8]>) -> Self {
        Self {
            inner,
            dec: None,
            dict: dict.map(|d| d.to_vec()),
            num_threads: 0,
            in_buf: Vec::with_capacity(65_536),
            in_pos: 0,
            out_buf: Vec::new(),
            out_pos: 0,
            eof: false,
        }
    }

    /// Set the worker thread count (`0` = auto).
    pub fn with_threads(mut self, num_threads: u32) -> Self {
        self.num_threads = num_threads;
        self
    }

    /// Consume the reader and return the underlying `R`.
    pub fn into_inner(self) -> R {
        self.inner
    }

    fn compact_in(&mut self) {
        if self.in_pos > 0 {
            let rem = self.in_buf.len() - self.in_pos;
            self.in_buf.copy_within(self.in_pos.., 0);
            self.in_buf.truncate(rem);
            self.in_pos = 0;
        }
    }

    fn read_more(&mut self) -> io::Result<usize> {
        self.compact_in();
        let old_len = self.in_buf.len();
        self.in_buf.resize(old_len + 65_536, 0);
        let n = self.inner.read(&mut self.in_buf[old_len..])?;
        self.in_buf.truncate(old_len + n);
        Ok(n)
    }

    fn ensure_decoder(&mut self) -> io::Result<()> {
        if self.dec.is_some() {
            return Ok(());
        }
        while self.in_buf.len() - self.in_pos < STR5_HDR_BYTES {
            let n = self.read_more()?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "truncated STR5 stream header",
                ));
            }
        }
        let dec = StreamDecoder::new(
            &self.in_buf[self.in_pos..self.in_pos + STR5_HDR_BYTES],
            self.dict.as_deref(),
        )
        .map_err(to_io_err)?;
        self.in_pos += STR5_HDR_BYTES;
        self.dec = Some(dec);
        Ok(())
    }
}

impl<R: Read> Read for StratosReader<R> {
    fn read(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        if dst.is_empty() {
            return Ok(0);
        }
        loop {
            if self.out_pos < self.out_buf.len() {
                let avail = self.out_buf.len() - self.out_pos;
                let take = avail.min(dst.len());
                dst[..take].copy_from_slice(&self.out_buf[self.out_pos..self.out_pos + take]);
                self.out_pos += take;
                return Ok(take);
            }
            if self.eof {
                return Ok(0);
            }
            self.ensure_decoder()?;
            let step = self
                .dec
                .as_mut()
                .expect("decoder initialized")
                .decompress_frame(
                    &self.in_buf[self.in_pos..],
                    self.dict.as_deref(),
                    self.num_threads,
                )
                .map_err(to_io_err)?;
            match step {
                FrameStep::Frame { data, consumed } => {
                    self.in_pos += consumed;
                    self.out_buf = data;
                    self.out_pos = 0;
                }
                FrameStep::StreamEnd { consumed } => {
                    self.in_pos += consumed;
                    self.eof = true;
                    return Ok(0);
                }
                FrameStep::NeedMoreInput => {
                    let n = self.read_more()?;
                    if n == 0 {
                        return Err(io::Error::new(
                            io::ErrorKind::UnexpectedEof,
                            "truncated STR5 stream before EOS",
                        ));
                    }
                }
            }
        }
    }
}
