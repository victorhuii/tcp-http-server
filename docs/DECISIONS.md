# Design choices

| Choice | Reason | Tradeoff |
| --- | --- | --- |
| Fixed pthread pool | Bound CPU concurrency and accepted work | Idle clients can occupy workers until timeout. |
| Strict framing subset | Avoid ambiguous body boundaries on persistent streams | Unsupported transfer coding is rejected and disconnected. |
| Own fixed-Huffman DEFLATE plus LZ77 | Produce real gzip compression without zlib or another compressor | Small search window trades compression ratio for bounded implementation cost. |

## Live browser lab

[Try it](https://tcp-http-server.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C request handler, keep-alive loop and handwritten gzip encoder. Socket reads/writes are in-memory byte streams with selectable fragmentation; it does not start native TCP listeners or pthreads.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
