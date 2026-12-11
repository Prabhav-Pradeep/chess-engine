#pragma once
// Zobrist hashing: a 64-bit fingerprint of a position.
//
// Every "feature" a position can have gets its own random 64-bit number:
//   - piece p standing on square sq     -> Zobrist::piece[p][sq]   (12 x 64)
//   - black to move                     -> Zobrist::side
//   - castling-rights combination c     -> Zobrist::castling[c]    (c = 0..15)
//   - en-passant target on file f       -> Zobrist::ep_file[f]     (f = 0..7)
// A position's key is the XOR of the numbers for every feature it has.
#include "types.h"

namespace Zobrist {
extern uint64_t piece[12][64];
extern uint64_t side;
extern uint64_t castling[16];
extern uint64_t ep_file[8];

void init();  // fills the tables; called once at startup
}  // namespace Zobrist
