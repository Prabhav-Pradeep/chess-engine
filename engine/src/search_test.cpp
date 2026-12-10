// `chess search-test`: small positions that each check one search/eval behaviour.
#include <cstdio>
#include <string>

#include "search.h"

namespace {

enum class Check { BestMoveIs, BestMoveIsNot, ScoreIs };

struct SearchCase {
    const char* name;
    const char* fen;
    int depth;
    Check check;
    const char* move;  // for BestMoveIs / BestMoveIsNot
    int score;         // for ScoreIs
    const char* hint;  // what's probably wrong if it fails
};

const SearchCase Cases[] = {
    {"free queen", "4k3/8/8/3q4/8/8/8/3QK3 w - - 0 1", 3, Check::BestMoveIs, "d1d5", 0,
     "evaluate() material or its sign, or negamax isn't negating child scores"},
    {"back-rank mate in 1", "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", 3, Check::BestMoveIs, "a1a8", 0,
     "checkmate detection: no legal moves + in check => -MATE + ply"},
    {"scholar's mate", "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR w KQkq - 0 1", 3,
     Check::BestMoveIs, "f3f7", 0, "checkmate detection"},
    {"mate in 2 (score)", "7k/8/8/8/8/8/R7/1R4K1 w - - 0 1", 4, Check::ScoreIs, nullptr, MATE - 3,
     "mate score must be -MATE + ply, so a mate 3 plies away scores MATE - 3"},
    {"don't stalemate", "k7/2Q5/1p6/8/8/8/8/7K w - - 0 1", 3, Check::BestMoveIsNot, "c7b6", 0,
     "stalemate (no legal moves, NOT in check) must score 0"},
    {"quiescence: defended pawn", "4k3/8/2p5/3p4/8/8/8/3QK3 w - - 0 1", 1, Check::BestMoveIsNot, "d1d5", 0,
     "needs quiescence search: at depth 1, Qxd5 looks like +1 pawn until you see ...cxd5"},
};

}  // namespace

bool search_test() {
    Searcher searcher;
    int passed = 0, total = 0;
    for (const auto& c : Cases) {
        SearchLimits lim;
        lim.depth = c.depth;
        SearchResult r = searcher.think(Position(c.fen), lim, false);
        std::string got = move_to_uci(r.best);

        bool ok = false;
        switch (c.check) {
            case Check::BestMoveIs: ok = got == c.move; break;
            case Check::BestMoveIsNot: ok = got != c.move && r.best != MOVE_NONE; break;
            case Check::ScoreIs: ok = r.score == c.score; break;
        }
        total++;
        passed += ok;
        std::printf("%-28s depth %d  best %-6s score %6d  %s\n", c.name, c.depth, got.c_str(), r.score,
                    ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: %s\n", c.hint);
    }
    std::printf("\n%d/%d passed\n", passed, total);
    return passed == total;
}
