#include "eval.h"

// ---------------------------------------------------------------------------
// Piece-square tables (PSTs): a bonus, in centipawns, for a piece standing on
// a square, on top of its material value. Values are Tomasz Michniewski's
// "Simplified Evaluation Function", a well-known public starting point; we can
// tune them later.
//
// LAYOUT: each table is written the way you SEE the board from White's side:
//   the first row is rank 8 (a8..h8), the last row is rank 1 (a1..h1).
// Our squares are numbered the other way round: a1 = 0, h1 = 7, ..., h8 = 63.
// So PST[pt][sq] is NOT the right lookup for a square sq. Working out the
// right index for a White piece and for a Black piece is part of your task.
// ---------------------------------------------------------------------------
// clang-format off
static constexpr int PST[6][64] = {
    // PAWN: push centre pawns, keep f2/g2/h2 home in front of a castled king
    {  0,  0,  0,  0,  0,  0,  0,  0,
      50, 50, 50, 50, 50, 50, 50, 50,
      10, 10, 20, 30, 30, 20, 10, 10,
       5,  5, 10, 25, 25, 10,  5,  5,
       0,  0,  0, 20, 20,  0,  0,  0,
       5, -5,-10,  0,  0,-10, -5,  5,
       5, 10, 10,-20,-20, 10, 10,  5,
       0,  0,  0,  0,  0,  0,  0,  0 },
    // KNIGHT: "a knight on the rim is dim"
    {-50,-40,-30,-30,-30,-30,-40,-50,
     -40,-20,  0,  0,  0,  0,-20,-40,
     -30,  0, 10, 15, 15, 10,  0,-30,
     -30,  5, 15, 20, 20, 15,  5,-30,
     -30,  0, 15, 20, 20, 15,  0,-30,
     -30,  5, 10, 15, 15, 10,  5,-30,
     -40,-20,  0,  5,  5,  0,-20,-40,
     -50,-40,-30,-30,-30,-30,-40,-50 },
    // BISHOP: avoid corners and edges, like long diagonals
    {-20,-10,-10,-10,-10,-10,-10,-20,
     -10,  0,  0,  0,  0,  0,  0,-10,
     -10,  0,  5, 10, 10,  5,  0,-10,
     -10,  5,  5, 10, 10,  5,  5,-10,
     -10,  0, 10, 10, 10, 10,  0,-10,
     -10, 10, 10, 10, 10, 10, 10,-10,
     -10,  5,  0,  0,  0,  0,  5,-10,
     -20,-10,-10,-10,-10,-10,-10,-20 },
    // ROOK: 7th rank, centralise after castling
    {  0,  0,  0,  0,  0,  0,  0,  0,
       5, 10, 10, 10, 10, 10, 10,  5,
      -5,  0,  0,  0,  0,  0,  0, -5,
      -5,  0,  0,  0,  0,  0,  0, -5,
      -5,  0,  0,  0,  0,  0,  0, -5,
      -5,  0,  0,  0,  0,  0,  0, -5,
      -5,  0,  0,  0,  0,  0,  0, -5,
       0,  0,  0,  5,  5,  0,  0,  0 },
    // QUEEN: mild centralisation
    {-20,-10,-10, -5, -5,-10,-10,-20,
     -10,  0,  0,  0,  0,  0,  0,-10,
     -10,  0,  5,  5,  5,  5,  0,-10,
      -5,  0,  5,  5,  5,  5,  0, -5,
       0,  0,  5,  5,  5,  5,  0, -5,
     -10,  5,  5,  5,  5,  5,  0,-10,
     -10,  0,  5,  0,  0,  0,  0,-10,
     -20,-10,-10, -5, -5,-10,-10,-20 },
    // KING (middlegame): stay castled behind the pawns
    {-30,-40,-40,-50,-50,-40,-40,-30,
     -30,-40,-40,-50,-50,-40,-40,-30,
     -30,-40,-40,-50,-50,-40,-40,-30,
     -30,-40,-40,-50,-50,-40,-40,-30,
     -20,-30,-30,-40,-40,-30,-30,-20,
     -10,-20,-20,-20,-20,-20,-20,-10,
      20, 20,  0,  0,  0,  0, 20, 20,
      20, 30, 10,  0,  0, 10, 30, 20 },
};

int evaluate(const Position& pos) {
    int score = 0;

    for (PieceType pt : {PAWN, KNIGHT, BISHOP, KING, QUEEN, ROOK}) {
        for (Color color : {WHITE, BLACK}) {
            Bitboard pieces = pos.pieces_of(color, pt);
            while (pieces) {
                int sq = pop_lsb(pieces);
                int idx = color == WHITE ? sq ^ 56 : sq;// Tables are written rank 8 first. White: flip the rank (^56). Black sees the board
// from the other side, so its table is already oriented: index = sq.
                int pst = PST[pt][idx];
                int value = PieceValue[pt] + pst;
                score += color == WHITE ? value : -value;
            }
        }
    }

    return pos.side == WHITE ? score : -score;
}
