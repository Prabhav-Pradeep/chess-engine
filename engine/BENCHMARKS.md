# Search benchmarks

`chess bench` runs fixed-depth searches on four fixed positions. Node counts are
deterministic, so they measure exactly how much a change prunes; time shows whether
it paid for itself. Record one row per search change.

| Change | startpos d6 | italian d4 | kiwipete d3 | endgame d7 | Total nodes | Time |
|---|---:|---:|---:|---:|---:|---:|
| Alpha-beta + quiescence, no move ordering | 123,314 | 454,500 | 102,668,603 | 951,767 | 104,198,184 | 66.99 s |
