# Search benchmarks

`chess bench` runs fixed-depth searches on four fixed positions. Node counts are
deterministic, so they measure exactly how much a change prunes; time shows whether
it paid for itself. Record one row per search change.

| Change | startpos d6 | italian d4 | kiwipete d3 | endgame d7 | Total nodes | Time |
|---|---:|---:|---:|---:|---:|---:|
| Alpha-beta + quiescence, no move ordering | 123,314 | 454,500 | 102,668,603 | 951,767 | 104,198,184 | 66.99 s |
| + MVV-LVA capture ordering | 101,285 | 28,281 | 17,375 | 299,843 | 446,784 | 0.05 s |
| + piece-square tables | 1,650,215 | 45,926 | 21,011 | 437,943 | 2,155,095 | 0.24 s |
