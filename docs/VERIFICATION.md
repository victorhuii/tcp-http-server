# Verification

`make test`: 5 integration tests passed. AddressSanitizer and UndefinedBehaviorSanitizer checks run the same real-OS suite. CI repeats regular builds on Linux/macOS and sanitizer checks on Linux.

Python gzip independently decodes empty, binary, repetitive and random encoded payloads. A repetitive body must compress below one tenth of its original size. Socket checks cover fragmented headers/body, pipelining, HEAD, malformed framing and 64 requests across concurrent clients.

These are functional checks, not exhaustive conformance, fault-injection, throughput or Internet-hardening evidence.
