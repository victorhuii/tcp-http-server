# Architecture

```mermaid
flowchart TD
  n0["TCP accept"]
  n1["64-slot admission queue"]
  n2["8 pthread workers"]
  n3["Bounded incremental HTTP framing"]
  n4["Routing and handwritten gzip"]
  n5["Partial-write response loop"]
  n0 --> n1
  n1 --> n2
  n2 --> n3
  n3 --> n4
  n4 --> n5
```

TCP stream framing, persistent connections, pthread synchronization, backpressure, binary-safe bodies, LZ77, canonical fixed Huffman codes, bit ordering and CRC32.

The implementation lives in `src/`; integration checks are in `tests/`. The HTTP gzip bitstream is separated into `src/gzip.c`; the cache and shell keep their small state machines in one source module each. See the README for bounds and unsupported behavior.

## Live browser lab

[Try it](https://tcp-http-server.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C request handler, keep-alive loop and handwritten gzip encoder. Socket reads/writes are in-memory byte streams with selectable fragmentation; it does not start native TCP listeners or pthreads.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
