// `chess search-test`: small positions that each check one search/eval behaviour.
#include <cctype>
#include <chrono>
#include <cstdio>
#include <string>

#include "eval.h"
#include "ordering.h"
#include "search.h"

namespace {

// Play space-separated UCI moves on pos.
void play(Position& pos, const std::string& moves) {
    std::string tok;
    for (size_t i = 0; i <= moves.size(); i++) {
        if (i == moves.size() || moves[i] == ' ') {
            if (!tok.empty()) pos.make_move(pos.parse_uci_move(tok));
            tok.clear();
        } else {
            tok += moves[i];
        }
    }
}

// Colour-flip a FEN: mirror the board top to bottom, swap piece colours,
// side to move, castling rights and the en-passant rank. A correct evaluation
// gives the flipped position exactly the same (side-to-move) score.
std::string mirror_fen(const std::string& fen) {
    std::string fields[6];
    size_t start = 0;
    for (int i = 0; i < 6; i++) {
        size_t sp = fen.find(' ', start);
        fields[i] = fen.substr(start, sp == std::string::npos ? std::string::npos : sp - start);
        if (sp == std::string::npos) break;
        start = sp + 1;
    }
    auto swap_case = [](char c) { return char(std::isupper(c) ? std::tolower(c) : std::toupper(c)); };

    std::string ranks[8], board;
    int r = 0;
    for (char c : fields[0]) {
        if (c == '/') r++;
        else ranks[r] += swap_case(c);
    }
    for (int i = 7; i >= 0; i--) board += ranks[i] + (i ? "/" : "");

    std::string castle = fields[2] == "-" ? "-" : "";
    if (castle.empty())
        for (char c : fields[2]) castle += swap_case(c);
    std::string ep = fields[3];
    if (ep != "-") ep[1] = ep[1] == '3' ? '6' : '3';
    return board + " " + (fields[1] == "w" ? "b" : "w") + " " + castle + " " + ep + " " + fields[4] + " " +
           fields[5];
}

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

    // ---- evaluation (piece-square tables) ----
    auto eval_of = [](const char* fen) { return evaluate(Position(fen)); };
    {
        int e7 = eval_of("4k3/4P3/8/8/8/8/8/4K3 w - - 0 1");
        int e2 = eval_of("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
        bool ok = e7 > e2;
        total++;
        passed += ok;
        std::printf("%-28s e7 %d > e2 %d  %s\n", "eval: advanced pawn", e7, e2, ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: the tables are written rank 8 first; a1 = 0 in our numbering\n");
    }
    {
        int centre = eval_of("4k3/8/8/8/4N3/8/8/4K3 w - - 0 1");
        int corner = eval_of("4k3/8/8/8/8/8/8/N3K3 w - - 0 1");
        bool ok = centre > corner;
        total++;
        passed += ok;
        std::printf("%-28s Ne4 %d > Na1 %d  %s\n", "eval: centralised knight", centre, corner, ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: is the PST bonus being added at all?\n");
    }
    {
        static const char* Fens[] = {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            "4k3/8/8/8/4N3/8/8/4K3 w - - 0 1",
            "4k3/8/8/8/Q7/8/8/4K3 w - - 0 1",  // queen table is not left-right symmetric
        };
        bool ok = true;
        for (const char* f : Fens) {
            int a = eval_of(f), b = evaluate(Position(mirror_fen(f)));
            if (a != b) {
                ok = false;
                std::printf("    %d vs mirrored %d: %s\n", a, b, f);
            }
        }
        total++;
        passed += ok;
        std::printf("%-28s %s\n", "eval: colour symmetry", ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: Black's index must be White's mirrored top to bottom (same file, flipped rank)\n");
    }


    // ---- draws: repetition and the 50-move rule ----
    {
        struct RepCase {
            const char* name;
            const char* fen;
            const char* moves;
            bool expected;
        };
        static const RepCase Reps[] = {
            {"knights out and back", START_FEN, "g1f3 g8f6 f3g1 f6g8", true},
            {"one move short", START_FEN, "g1f3 g8f6 f3g1", false},
            {"repeat after pawn moves", START_FEN, "e2e4 e7e5 g1f3 g8f6 f3g1 f6g8 g1f3 g8f6", true},
            {"castling right lost", "4k3/8/8/8/8/8/8/4K2R w K - 0 1", "h1h2 e8d8 h2h1 d8e8", false},
            {"FEN halfmove 50, no history", "4k3/8/8/8/8/8/8/4K2R w K - 50 40", "", false},
        };
        bool ok = true;
        for (const auto& c : Reps) {
            Position p(c.fen);
            play(p, c.moves);
            if (p.is_repetition() != c.expected) {
                ok = false;
                std::printf("    %s: got %s, expected %s\n", c.name, p.is_repetition() ? "true" : "false",
                            c.expected ? "true" : "false");
            }
        }
        total++;
        passed += ok;
        std::printf("%-28s %s\n", "draw: is_repetition", ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: compare key with earlier history[].key, back to the last irreversible move\n");
    }
    {
        // White is lost (two queens down) but Ng1-f3 repeats an earlier position.
        Position p("4k3/8/8/8/8/8/qq6/6NK w - - 0 1");
        play(p, "g1f3 e8d8 f3g1 d8e8");
        SearchLimits lim;
        lim.depth = 3;
        SearchResult r = searcher.think(p, lim, false);
        std::string got = move_to_uci(r.best);
        bool ok = got == "g1f3" && r.score == 0;
        total++;
        passed += ok;
        std::printf("%-28s depth 3  best %-6s score %6d  %s\n", "draw: take the repetition", got.c_str(), r.score,
                    ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: negamax must score a repeated position as a draw (0)\n");
    }
    {
        // Same lost position, but every move reaches the 50-move limit.
        Position p("4k3/8/8/8/8/8/qq6/6NK w - - 99 80");
        SearchLimits lim;
        lim.depth = 3;
        SearchResult r = searcher.think(p, lim, false);
        bool ok = r.score == 0;
        total++;
        passed += ok;
        std::printf("%-28s depth 3  best %-6s score %6d  %s\n", "draw: 50-move rule", move_to_uci(r.best).c_str(),
                    r.score, ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: halfmove counts plies; the rule is 50 moves by EACH side\n");
    }
    {
        // Same position at halfmove 60: only 30 moves each, so NOT a draw yet.
        Position p("4k3/8/8/8/8/8/qq6/6NK w - - 60 80");
        SearchLimits lim;
        lim.depth = 3;
        SearchResult r = searcher.think(p, lim, false);
        bool ok = r.score < -1000;
        total++;
        passed += ok;
        std::printf("%-28s depth 3  best %-6s score %6d  %s\n", "draw: not yet at 30 moves", move_to_uci(r.best).c_str(),
                    r.score, ok ? "OK" : "FAIL");
        if (!ok) std::printf("    hint: halfmove 60 is 30 moves each; the 50-move rule must not fire yet\n");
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
