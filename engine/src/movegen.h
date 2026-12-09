#pragma once
#include "position.h"

// Pseudo-legal: obeys how pieces move, but may leave our own king in check.
void generate_pseudo_legal(const Position& pos, MoveList& list);

// Legal: pseudo-legal moves filtered by make_move()/unmake_move().
void generate_legal(Position& pos, MoveList& list);
