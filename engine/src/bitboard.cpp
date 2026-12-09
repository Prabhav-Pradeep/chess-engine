#include "bitboard.h"

#include <cstdio>

Bitboard PawnAttacks[2][64];
Bitboard KnightAttacks[64];
Bitboard KingAttacks[64];

static bool on_board(int r, int f) { return r >= 0 && r < 8 && f >= 0 && f < 8; }

// Attacks of a "leaper" (knight/king/pawn): fixed jumps, no blocking.
static Bitboard leaper(int sq, const int (*deltas)[2], int n) {
    Bitboard a = 0;
    for (int i = 0; i < n; i++) {
        int r = rank_of(sq) + deltas[i][0], f = file_of(sq) + deltas[i][1];
        if (on_board(r, f)) a |= bb(r * 8 + f);
    }
    return a;
}

// Walk each direction until the edge or the first occupied square.
static Bitboard slider(int sq, Bitboard occ, const int (*dirs)[2]) {
    Bitboard a = 0;
    for (int i = 0; i < 4; i++) {
        int r = rank_of(sq) + dirs[i][0], f = file_of(sq) + dirs[i][1];
        while (on_board(r, f)) {
            int s = r * 8 + f;
            a |= bb(s);
            if (occ & bb(s)) break;
            r += dirs[i][0];
            f += dirs[i][1];
        }
    }
    return a;
}

static const int BishopDirs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
static const int RookDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

Bitboard bishop_attacks(int sq, Bitboard occ) { return slider(sq, occ, BishopDirs); }
Bitboard rook_attacks(int sq, Bitboard occ) { return slider(sq, occ, RookDirs); }

void init_attacks() {
    static const int knight[8][2] = {{2, 1}, {2, -1}, {-2, 1}, {-2, -1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}};
    static const int king[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    static const int wpawn[2][2] = {{1, -1}, {1, 1}};
    static const int bpawn[2][2] = {{-1, -1}, {-1, 1}};
    for (int sq = 0; sq < 64; sq++) {
        KnightAttacks[sq] = leaper(sq, knight, 8);
        KingAttacks[sq] = leaper(sq, king, 8);
        PawnAttacks[WHITE][sq] = leaper(sq, wpawn, 2);
        PawnAttacks[BLACK][sq] = leaper(sq, bpawn, 2);
    }
}

void print_bitboard(Bitboard b) {
    for (int r = 7; r >= 0; r--) {
        std::printf("%d  ", r + 1);
        for (int f = 0; f < 8; f++) std::printf("%c ", (b & bb(r * 8 + f)) ? 'X' : '.');
        std::printf("\n");
    }
    std::printf("\n   a b c d e f g h\n\n");
}
