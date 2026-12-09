#pragma once
// Core types shared by the whole engine.
#include <cstdint>
#include <string>

using Bitboard = uint64_t;  // one bit per square, bit 0 = a1, bit 63 = h8

enum Color : int { WHITE = 0, BLACK = 1, BOTH = 2 };
inline Color operator~(Color c) { return Color(c ^ 1); }

enum PieceType : int { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, NO_PIECE_TYPE };

// Piece index = color * 6 + type  ->  WP..WK = 0..5, BP..BK = 6..11
enum Piece : int { WP, WN, WB, WR, WQ, WK, BP, BN, BB, BR, BQ, BK, NO_PIECE };

inline Piece make_piece(Color c, PieceType pt) { return Piece(c * 6 + pt); }
inline PieceType type_of(Piece p) { return PieceType(p % 6); }
inline Color color_of(Piece p) { return Color(p / 6); }

// clang-format off
enum Square : int {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    NO_SQ
};
// clang-format on

inline int rank_of(int sq) { return sq >> 3; }
inline int file_of(int sq) { return sq & 7; }

// Castling rights, stored as 4 bits
enum CastlingRight : int { WK_CASTLE = 1, WQ_CASTLE = 2, BK_CASTLE = 4, BQ_CASTLE = 8 };

// ---------------------------------------------------------------- bit tricks
inline Bitboard bb(int sq) { return 1ULL << sq; }
inline int popcount(Bitboard b) { return __builtin_popcountll(b); }
inline int lsb(Bitboard b) { return __builtin_ctzll(b); }  // index of lowest set bit (b != 0)
inline int pop_lsb(Bitboard& b) {                          // return lowest bit index AND clear it
    int s = lsb(b);
    b &= b - 1;
    return s;
}

// ---------------------------------------------------------------- moves
// A move is packed into 16 bits:  [flags:4][to:6][from:6]
using Move = uint16_t;
constexpr Move MOVE_NONE = 0;

enum MoveFlag : int {
    QUIET = 0,
    DOUBLE_PUSH = 1,
    KING_CASTLE = 2,
    QUEEN_CASTLE = 3,
    CAPTURE = 4,
    EP_CAPTURE = 5,
    PROMO_N = 8, PROMO_B = 9, PROMO_R = 10, PROMO_Q = 11,          // quiet promotions
    PROMO_CAP_N = 12, PROMO_CAP_B = 13, PROMO_CAP_R = 14, PROMO_CAP_Q = 15,  // capture promotions
};

inline Move encode_move(int from, int to, int flags) { return Move(from | (to << 6) | (flags << 12)); }
inline int from_sq(Move m) { return m & 63; }
inline int to_sq(Move m) { return (m >> 6) & 63; }
inline int flags_of(Move m) { return m >> 12; }
inline bool is_capture(Move m) { return flags_of(m) & 4; }
inline bool is_promo(Move m) { return flags_of(m) & 8; }
inline PieceType promo_type(Move m) { return PieceType(KNIGHT + (flags_of(m) & 3)); }

struct MoveList {
    Move moves[256];
    int count = 0;
    void add(Move m) { moves[count++] = m; }
    Move* begin() { return moves; }
    Move* end() { return moves + count; }
};

std::string square_to_string(int sq);
std::string move_to_uci(Move m);  // e.g. "e2e4", "e7e8q"
