# Raw TCP HTTP Server

A bounded pthread HTTP/1.1 server with a handwritten byte-stream parser and gzip/DEFLATE encoder.

## Website copy

TCP stream framing, persistent connections, pthread synchronization, backpressure, binary-safe bodies, LZ77, canonical fixed Huffman codes, bit ordering and CRC32. The project exposes operating-system and wire-format behavior directly rather than delegating it to a framework.

## Implementation contributions

- Fixed pthread pool: Bound CPU concurrency and accepted work
- Strict framing subset: Avoid ambiguous body boundaries on persistent streams
- Own fixed-Huffman DEFLATE plus LZ77: Produce real gzip compression without zlib or another compressor

## Resume evidence

- Built a standalone C infrastructure tool with 5 real-OS integration checks, bounded inputs and explicit failure handling.
- Implemented and tested 8 pthread workers and routing and handwritten gzip with documented limits.

[Captured run](demo.txt) · [Verification](VERIFICATION.md) · [Generated result figure](assets/verification.svg). This figure summarizes test evidence; it is not a browser screenshot or performance benchmark.

## Live browser lab

[Try it](https://tcp-http-server.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C request handler, keep-alive loop and handwritten gzip encoder. Socket reads/writes are in-memory byte streams with selectable fragmentation; it does not start native TCP listeners or pthreads.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
