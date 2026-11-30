# Scope and acceptance

A bounded pthread HTTP/1.1 server with a handwritten byte-stream parser and gzip/DEFLATE encoder.

- Implement the core with POSIX C and the standard library; no framework/parser/compression dependency.
- Check real OS/network behavior, malformed inputs and resource boundaries.
- Run regular and address/undefined-behavior sanitizer builds.
- Document supported behavior and exclusions; independently runnable repo with CI and portfolio evidence.

HTTP/1.1 subset: GET/HEAD/POST, fixed Content-Length bodies, origin-form targets, required Host, bare gzip negotiation. Chunked transfer encoding returns 501 and closes; duplicate lengths and malformed framing fail closed. No TLS, HTTP/2, proxying, general routing or production-server claim. Idle reads/writes time out after five seconds; 100 requests per connection. Compression uses a 1,024-byte match-search window and fixed Huffman blocks rather than dynamic Huffman optimization.
