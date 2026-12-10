// `chess search-test`: small positions that each check one search/eval behaviour.
#include <chrono>
#include <cstdio>
#include <string>

#include "ordering.h"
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
    // ---- move ordering (MVV-LVA) ----
    {
        Position p("4k3/8/8/3q1p2/4P3/8/8/3QK3 w - - 0 1");
        int pxq = score_move(p, p.parse_uci_move("e4d5"));
        int qxq = score_move(p, p.parse_uci_move("d1d5"));
        int pxp = score_move(p, p.parse_uci_move("e4f5"));
        int quiet = score_move(p, p.parse_uci_move("e1e2"));
        bool ok = pxq > qxq && qxq > pxp && pxp > quiet;
        total++;
        passed += ok;
        std::printf("%-28s PxQ %d > QxQ %d > PxP %d > quiet %d  %s\n", "ordering: MVV-LVA", pxq, qxq, pxp, quiet,
                    ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: victim value must dominate; attacker value only breaks ties\n");
    }
    {
        Position p("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
        int ep = score_move(p, p.parse_uci_move("e5d6"));
        int quiet = score_move(p, p.parse_uci_move("e1e2"));
        bool ok = ep > quiet;
        total++;
        passed += ok;
        std::printf("%-28s ep %d > quiet %d  %s\n", "ordering: en passant", ep, quiet, ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: an en-passant capture lands on an empty square; the victim is a pawn\n");
    }

    std::printf("\n%d/%d passed\n", passed, total);
    return passed == total;
}

// `chess bench`: fixed-depth searches on fixed positions. The node count is
// deterministic, so it tells you exactly how much an improvement prunes;
// the time tells you whether it paid for itself.
void bench() {
    struct BenchCase {
        const char* name;
        const char* fen;
        int depth;
    };
    static const BenchCase Cases[] = {
        {"startpos", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 6},
        {"italian", "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4", 4},
        {"kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3},
        {"endgame", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 7},
    };
    Searcher searcher;
    uint64_t total_nodes = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (const auto& c : Cases) {
        SearchLimits lim;
        lim.depth = c.depth;
        auto t = std::chrono::steady_clock::now();
        SearchResult r = searcher.think(Position(c.fen), lim, false);
        double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
        total_nodes += r.nodes;
        std::printf("%-10s depth %d  nodes %12llu  %8.2fs  best %s\n", c.name, c.depth, (unsigned long long)r.nodes, s,
                    move_to_uci(r.best).c_str());
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("\nTOTAL nodes %llu  time %.2fs  nps %.0f\n", (unsigned long long)total_nodes, secs,
                total_nodes / secs);
}
