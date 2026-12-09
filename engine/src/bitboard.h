#pragma once
// Precomputed attack tables. Call init_attacks() once at startup.
#include "types.h"

extern Bitboard PawnAttacks[2][64];  // [color][square] squares a pawn on `square` attacks
extern Bitboard KnightAttacks[64];
extern Bitboard KingAttacks[64];

void init_attacks();

// Sliding pieces: attacked squares given the board occupancy.
// A ray stops at the first blocker, and the blocker's square IS included
// (it may be an enemy piece we can capture; the caller masks out own pieces).
//
// MVP version walks the rays with loops. A later milestone swaps this for
// magic bitboards (a single multiply + table lookup) -- same interface.
Bitboard bishop_attacks(int sq, Bitboard occ);
Bitboard rook_attacks(int sq, Bitboard occ);
inline Bitboard queen_attacks(int sq, Bitboard occ) { return bishop_attacks(sq, occ) | rook_attacks(sq, occ); }

void print_bitboard(Bitboard b);
