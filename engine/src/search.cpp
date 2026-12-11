#include "search.h"
#include "ordering.h"
#include <algorithm>
#include <string>
#include "position.h"
#include "eval.h"
#include "movegen.h"
#include "uci.h"
int Searcher::negamax(Position& pos, int depth, int ply, int alpha, int beta) {
    if (out_of_time()) return 0;
    if (ply > 0 && (pos.halfmove >= 100 || pos.is_repetition())) return 0;
    if (depth == 0) return quiescence(pos, ply, alpha, beta);
    int legal_moves = 0;
    MoveList list;
    generate_pseudo_legal(pos, list);
    order_moves(pos, list);
    for(Move move: list){
        if(!pos.make_move(move)){
            continue;
        }
        legal_moves++;
        int score = -negamax(pos, depth-1, ply+1, -beta, -alpha);
        pos.unmake_move();
        if(score>=beta) return beta;
        if(score>alpha) alpha = score;
    }
    if (legal_moves==0){
        return pos.in_check() ? (-MATE+ply) : 0;
    }
    return alpha;
}

int Searcher::quiescence(Position& pos, int ply, int alpha, int beta) {
    if(out_of_time()) return 0;
    int stand_pat = evaluate(pos);
    if(stand_pat>=beta) return beta;
    if(stand_pat>alpha) alpha = stand_pat;
    MoveList list;
    generate_pseudo_legal(pos, list);
    order_moves(pos, list);
    for(Move move: list){
        if(!is_capture(move)){
            continue;
        }
        if(!pos.make_move(move)){
            continue;
        }
        int score = -quiescence(pos, ply+1, -beta, -alpha);
        pos.unmake_move();
        if (score>=beta) return beta;
        if (score>alpha) alpha = score;
    }
    return alpha;
}

// ============================================================================
//  Infrastructure below: root search, iterative deepening, time management.
// ============================================================================

int64_t Searcher::elapsed_ms() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start)
        .count();
}

bool Searcher::out_of_time() {
    // Reading the clock is slow-ish, so only check every 2048 nodes.
    if ((++nodes & 2047) == 0 && hard_limit_ms >= 0 && elapsed_ms() >= hard_limit_ms) stopped = true;
    return stopped;
}

// The root is special: we need the best MOVE, not just a score.
// We also search the previous iteration's best move first -- with alpha-beta,
// trying the best move first produces the most cutoffs.
int Searcher::search_root(Position& pos, int depth, Move prev_best, Move& best_out) {
    MoveList list;
    generate_legal(pos, list);
    for (int i = 0; i < list.count; i++)
        if (list.moves[i] == prev_best) std::swap(list.moves[0], list.moves[i]);

    int alpha = -INF;
    best_out = MOVE_NONE;
    for (Move m : list) {
        pos.make_move(m);
        int score = -negamax(pos, depth - 1, 1, -INF, -alpha);
        pos.unmake_move();
        if (stopped) break;
        if (score > alpha || best_out == MOVE_NONE) {
            alpha = score;
            best_out = m;
        }
    }
    return alpha;
}

static std::string score_to_uci(int score) {
    if (score > MATE_BOUND) return "mate " + std::to_string((MATE - score + 1) / 2);
    if (score < -MATE_BOUND) return "mate -" + std::to_string((MATE + score) / 2);
    return "cp " + std::to_string(score);
}

SearchResult Searcher::think(const Position& root, const SearchLimits& lim, bool verbose) {
    Position pos = root;  // search on our own copy
    stopped = false;
    nodes = 0;
    start = std::chrono::steady_clock::now();

    // ---- time management ----
    soft_limit_ms = hard_limit_ms = -1;
    const int64_t time_left = pos.side == WHITE ? lim.wtime : lim.btime;
    const int64_t inc = pos.side == WHITE ? lim.winc : lim.binc;
    if (lim.movetime > 0) {
        soft_limit_ms = hard_limit_ms = lim.movetime;
    } else if (time_left >= 0 && !lim.infinite) {
        const int moves_left = lim.movestogo > 0 ? lim.movestogo : 40;
        const int64_t alloc = time_left / moves_left + inc * 3 / 4;
        hard_limit_ms = std::max<int64_t>(5, std::min(alloc * 2, time_left / 2) - 30);
        soft_limit_ms = alloc / 2;  // the next iteration usually costs more than all previous ones
    }

    SearchResult result;
    MoveList legal;
    generate_legal(pos, legal);
    if (legal.count == 0) {
        result.score = pos.in_check() ? -MATE : 0;
        return result;
    }
    result.best = legal.moves[0];  // fallback if we get stopped absurdly early

    for (int depth = 1; depth <= lim.depth; depth++) {
        Move best;
        int score = search_root(pos, depth, result.best, best);
        if (stopped) break;  // an unfinished iteration can't be trusted: keep the last one

        result = {best, score, depth, nodes};
        if (verbose) {
            int64_t ms = elapsed_ms();
            uci_send("info depth " + std::to_string(depth) + " score " + score_to_uci(score) + " nodes " +
                     std::to_string(nodes) + " nps " + std::to_string(nodes * 1000 / std::max<int64_t>(ms, 1)) +
                     " time " + std::to_string(ms) + " pv " + move_to_uci(best));
        }
        if (std::abs(score) > MATE_BOUND && MATE - std::abs(score) <= depth) break;  // mate found, deeper won't help
        if (soft_limit_ms >= 0 && elapsed_ms() >= soft_limit_ms) break;
    }
    result.nodes = nodes;
    return result;
}
