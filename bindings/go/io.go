package stratos

import (
	"errors"
	"io"
)

// Writer implements io.WriteCloser, emitting a bounded-RAM STR5 stream to an underlying io.Writer.
type Writer struct {
	w          io.Writer
	enc        *StreamEncoder
	buf        []byte
	blockSize  int
	dict       []byte
	numThreads uint32
	closed     bool
}

// NewWriter initializes a streaming STR5 writer and writes the 32-byte STR5 header immediately.
func NewWriter(w io.Writer, profile Profile, flags Flags, blockSize uint32, dict []byte) (*Writer, error) {
	enc, hdr, err := NewStreamEncoder(profile, flags, blockSize, UnknownContentSize, dict)
	if err != nil {
		return nil, err
	}
	if _, err := w.Write(hdr); err != nil {
		return nil, err
	}
	effBlk := int(enc.state.block_size)
	if effBlk < 4096 {
		effBlk = 4096
	}
	var dictCopy []byte
	if len(dict) > 0 {
		dictCopy = append([]byte(nil), dict...)
	}
	return &Writer{
		w:         w,
		enc:       enc,
		buf:       make([]byte, 0, minInt(effBlk, 262144)),
		blockSize: effBlk,
		dict:      dictCopy,
	}, nil
}

// SetThreads configures the worker thread count (0 = auto).
func (w *Writer) SetThreads(numThreads uint32) {
	w.numThreads = numThreads
}

func (w *Writer) flushBuffered() error {
	if len(w.buf) == 0 {
		return nil
	}
	frame, err := w.enc.EncodeBlock(w.buf, w.dict, w.numThreads)
	if err != nil {
		return err
	}
	w.buf = w.buf[:0]
	_, err = w.w.Write(frame)
	return err
}

func (w *Writer) Write(p []byte) (int, error) {
	if w.closed {
		return 0, errors.New("stratos: write to closed Writer")
	}
	off := 0
	for off < len(p) {
		if len(w.buf) == 0 && len(p)-off >= w.blockSize {
			frame, err := w.enc.EncodeBlock(p[off:off+w.blockSize], w.dict, w.numThreads)
			if err != nil {
				return off, err
			}
			if _, err := w.w.Write(frame); err != nil {
				return off, err
			}
			off += w.blockSize
		} else {
			take := w.blockSize - len(w.buf)
			if rem := len(p) - off; rem < take {
				take = rem
			}
			w.buf = append(w.buf, p[off:off+take]...)
			off += take
			if len(w.buf) >= w.blockSize {
				if err := w.flushBuffered(); err != nil {
					return off, err
				}
			}
		}
	}
	return len(p), nil
}

// Flush emits any buffered plaintext as a STR5 frame.
func (w *Writer) Flush() error {
	if w.closed {
		return errors.New("stratos: flush on closed Writer")
	}
	return w.flushBuffered()
}

// Close flushes remaining data and writes the STR5 EOS + stream digest trailer.
func (w *Writer) Close() error {
	if w.closed {
		return nil
	}
	w.closed = true
	if err := w.flushBuffered(); err != nil {
		return err
	}
	tail, err := w.enc.Finish()
	if err != nil {
		return err
	}
	_, err = w.w.Write(tail)
	return err
}

// Reader implements io.Reader, decoding a bounded-RAM STR5 stream and failing closed on premature EOF.
type Reader struct {
	r          io.Reader
	dec        *StreamDecoder
	dict       []byte
	numThreads uint32
	inBuf      []byte
	inPos      int
	outBuf     []byte
	outPos     int
	eof        bool
}

// NewReader wraps an io.Reader producing a STR5 stream with optional prefix dictionary.
func NewReader(r io.Reader, dict []byte) *Reader {
	var dictCopy []byte
	if len(dict) > 0 {
		dictCopy = append([]byte(nil), dict...)
	}
	return &Reader{
		r:     r,
		dict:  dictCopy,
		inBuf: make([]byte, 0, 65536),
	}
}

// SetThreads configures the worker thread count (0 = auto).
func (r *Reader) SetThreads(numThreads uint32) {
	r.numThreads = numThreads
}

func (r *Reader) readMore() (int, error) {
	if r.inPos > 0 {
		rem := len(r.inBuf) - r.inPos
		copy(r.inBuf, r.inBuf[r.inPos:])
		r.inBuf = r.inBuf[:rem]
		r.inPos = 0
	}
	oldLen := len(r.inBuf)
	if cap(r.inBuf)-oldLen < 65536 {
		next := make([]byte, oldLen+65536)
		copy(next, r.inBuf)
		r.inBuf = next
	} else {
		r.inBuf = r.inBuf[:oldLen+65536]
	}
	n, err := r.r.Read(r.inBuf[oldLen:])
	r.inBuf = r.inBuf[:oldLen+n]
	return n, err
}

func (r *Reader) ensureDecoder() error {
	if r.dec != nil {
		return nil
	}
	for len(r.inBuf)-r.inPos < Str5HdrBytes {
		n, err := r.readMore()
		if n == 0 {
			if err != nil && !errors.Is(err, io.EOF) {
				return err
			}
			return io.ErrUnexpectedEOF
		}
	}
	dec, err := NewStreamDecoder(r.inBuf[r.inPos:r.inPos+Str5HdrBytes], r.dict)
	if err != nil {
		return err
	}
	r.inPos += Str5HdrBytes
	r.dec = dec
	return nil
}

func (r *Reader) Read(p []byte) (int, error) {
	if len(p) == 0 {
		return 0, nil
	}
	for {
		if r.outPos < len(r.outBuf) {
			n := copy(p, r.outBuf[r.outPos:])
			r.outPos += n
			return n, nil
		}
		if r.eof {
			return 0, io.EOF
		}
		if err := r.ensureDecoder(); err != nil {
			return 0, err
		}
		frame, consumed, eof, needMore, err := r.dec.DecompressFrame(r.inBuf[r.inPos:], r.dict, r.numThreads)
		if err != nil {
			return 0, err
		}
		if eof {
			r.inPos += consumed
			r.eof = true
			return 0, io.EOF
		}
		if needMore {
			n, rerr := r.readMore()
			if n == 0 {
				if rerr != nil && !errors.Is(rerr, io.EOF) {
					return 0, rerr
				}
				return 0, io.ErrUnexpectedEOF
			}
			continue
		}
		r.inPos += consumed
		r.outBuf = frame
		r.outPos = 0
	}
}

func minInt(a, b int) int {
	if a < b {
		return a
	}
	return b
}
