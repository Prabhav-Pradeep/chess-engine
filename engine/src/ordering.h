#pragma once
// Move ordering: alpha-beta prunes the most when the best move is tried first.
#include "position.h"

// How promising a move looks BEFORE searching it. Higher = try earlier.
int score_move(const Position& pos, Move m);

// Sorts `list` so the highest-scoring moves come first.
void order_moves(const Position& pos, MoveList& list);
