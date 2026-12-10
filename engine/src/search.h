#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>

#include "position.h"

constexpr int INF = 32000;
constexpr int MATE = 31000;              // being mated at ply p scores  -MATE + p
constexpr int MATE_BOUND = MATE - 1000;  // |score| > MATE_BOUND  ==> a forced mate was found
constexpr int MAX_DEPTH = 64;

// What the GUI asked for in a "go" command. -1 = not given.
struct SearchLimits {
    int depth = MAX_DEPTH;
    int64_t movetime = -1;  // think exactly this many ms
    int64_t wtime = -1, btime = -1, winc = 0, binc = 0;
    int movestogo = 0;
    bool infinite = false;
};

struct SearchResult {
    Move best = MOVE_NONE;
    int score = 0;
    int depth = 0;
    uint64_t nodes = 0;
};

class Searcher {
public:
    // Iterative deepening: search depth 1, 2, 3, ... until time/depth runs out.
    // Prints UCI "info" lines when verbose.
    SearchResult think(const Position& root, const SearchLimits& limits, bool verbose = true);
    void stop() { stopped = true; }

private:
    // ---- written by you, in search.cpp ----
    int negamax(Position& pos, int depth, int ply, int alpha, int beta);
    int quiescence(Position& pos, int ply, int alpha, int beta);

    // ---- infrastructure ----
    int search_root(Position& pos, int depth, Move prev_best, Move& best_out);
    bool out_of_time();  // call once per node; true => abandon the search, return 0
    int64_t elapsed_ms() const;

    std::atomic<bool> stopped{false};
    uint64_t nodes = 0;
    std::chrono::steady_clock::time_point start;
    int64_t soft_limit_ms = -1;  // don't START a new iteration after this
    int64_t hard_limit_ms = -1;  // abort the search mid-iteration after this
};
