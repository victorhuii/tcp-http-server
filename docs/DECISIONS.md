# Design choices

| Choice | Reason | Tradeoff |
| --- | --- | --- |
| Fixed pthread pool | Bound CPU concurrency and accepted work | Idle clients can occupy workers until timeout. |
| Strict framing subset | Avoid ambiguous body boundaries on persistent streams | Unsupported transfer coding is rejected and disconnected. |
| Own fixed-Huffman DEFLATE plus LZ77 | Produce real gzip compression without zlib or another compressor | Small search window trades compression ratio for bounded implementation cost. |
