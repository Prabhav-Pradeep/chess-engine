#include "eval.h"
int evaluate(const Position& pos) {
    int score = 0;
    for (PieceType pt : {PAWN, KNIGHT, BISHOP, KING, QUEEN, ROOK}){
        score += PieceValue[pt] * (popcount(pos.pieces_of(WHITE, pt))
                   - popcount(pos.pieces_of(BLACK, pt)));
    }
    return pos.side == WHITE ? score : -score;
}
