#pragma once
#include "position.h"
constexpr int PieceValue[6] = {100, 320, 330, 500, 900, 0};

// Static evaluation of a position, in centipawns (100 = one pawn).
// Always from the point of view of the SIDE TO MOVE:
//   positive = good for the side to move, negative = bad for it.
// indexed by PieceType
int evaluate(const Position& pos);
