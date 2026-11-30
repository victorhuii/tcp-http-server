# Raw TCP HTTP Server

A bounded pthread HTTP/1.1 server with a handwritten byte-stream parser and gzip/DEFLATE encoder.

[Architecture](docs/ARCHITECTURE.md) · [Design choices](docs/DECISIONS.md) · [Portfolio](docs/PORTFOLIO.md) · [Captured demo](docs/demo.txt)

[Live browser lab](https://tcp-http-server.pages.dev) · [Proof and screenshots](docs/PROOF.md) · [Deployment](docs/DEPLOYMENT.md)

![Actual Chrome screenshot of the live C/WebAssembly lab](docs/assets/browser-demo.png)

Runs the actual C request handler, keep-alive loop and handwritten gzip encoder. Socket reads/writes are in-memory byte streams with selectable fragmentation; it does not start native TCP listeners or pthreads.

## Build and run

Requires a C11 compiler, Make, POSIX sockets/process APIs, and Python 3 for checks. macOS and Linux are targeted. No third-party runtime packages.

```sh
make
./build/server 8080
make test
```

Servers bind **127.0.0.1**. Port `0` selects a free port and prints `LISTEN <port>`.

## Concepts

TCP stream framing, persistent connections, pthread synchronization, backpressure, binary-safe bodies, LZ77, canonical fixed Huffman codes, bit ordering and CRC32.

## Supported scope and limits

HTTP/1.1 subset: GET/HEAD/POST, fixed Content-Length bodies, origin-form targets, required Host, bare gzip negotiation. Chunked transfer encoding returns 501 and closes; duplicate lengths and malformed framing fail closed. No TLS, HTTP/2, proxying, general routing or production-server claim. Idle reads/writes time out after five seconds; 100 requests per connection. Compression uses a 1,024-byte match-search window and fixed Huffman blocks rather than dynamic Huffman optimization.

## Verification

5 integration tests pass using real sockets/processes. Independent decoding/client behavior and failure cases are described in [verification](docs/VERIFICATION.md). No benchmark or production deployment is claimed.

## References and attribution

Original implementation for this project; protocol and operating-system semantics follow these primary references:

- [HTTP/1.1 syntax](https://www.rfc-editor.org/rfc/rfc9112.html)
- [DEFLATE](https://www.rfc-editor.org/rfc/rfc1951.html)
- [gzip container](https://www.rfc-editor.org/rfc/rfc1952.html)

MIT-licensed code. No upstream server, cache or shell implementation was copied. The native executable requires POSIX APIs; the linked Cloudflare lab runs its C core through WebAssembly with the scope described above.
