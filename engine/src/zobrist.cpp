#include "zobrist.h"

namespace Zobrist {
uint64_t piece[12][64];
uint64_t side;
uint64_t castling[16];
uint64_t ep_file[8];

// SplitMix64: a small, fast, well-mixed pseudo-random generator. A fixed seed
// keeps keys identical on every run, so node counts and bugs are reproducible.
static uint64_t next(uint64_t& state) {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void init() {
    uint64_t state = 0x1234ABCDULL;
    for (auto& row : piece)
        for (auto& k : row) k = next(state);
    side = next(state);
    for (auto& k : castling) k = next(state);
    for (auto& k : ep_file) k = next(state);
}

}  // namespace Zobrist
