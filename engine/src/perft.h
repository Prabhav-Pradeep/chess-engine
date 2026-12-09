#pragma once
#include <cstdint>

#include "position.h"

// Count leaf nodes of the legal move tree to `depth`. Used to prove move
// generation is bug-free by comparing against published reference counts.
uint64_t perft(Position& pos, int depth);

void perft_divide(Position& pos, int depth);  // per-root-move counts, for debugging
bool perft_test();                            // runs the standard suite; true if all pass
