#include "perft.h"
#include <chrono>
#include <cstdio>
#include "movegen.h"
uint64_t perft(Position& pos, int depth) {
    if(depth==0) return 1ULL;
    uint64_t nodes = 0;
    MoveList list;
    generate_legal(pos, list);
    if (depth == 1) return list.count;
    for(Move move: list){
        pos.make_move(move);
        nodes+= perft(pos, depth-1);
        pos.unmake_move();    
    }
    return nodes;
}

// ============================================================================

void perft_divide(Position& pos, int depth) {
    MoveList list;
    generate_legal(pos, list);
    uint64_t total = 0;
    for (Move m : list) {
        pos.make_move(m);
        uint64_t n = depth > 1 ? perft(pos, depth - 1) : 1;
        pos.unmake_move();
        std::printf("%s: %llu\n", move_to_uci(m).c_str(), (unsigned long long)n);
        total += n;
    }
    std::printf("\nNodes: %llu\n", (unsigned long long)total);
}

// Reference counts: https://www.chessprogramming.org/Perft_Results
struct PerftCase {
    const char* name;
    const char* fen;
    int depth;
    uint64_t nodes;
};

static const PerftCase Suite[] = {
    {"startpos", START_FEN, 5, 4865609},
    {"kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603},
    {"pos3 (ep/pins)", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624},
    {"pos4 (promos)", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333},
    {"pos5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487},
    {"pos6", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 4, 3894594},
};

bool perft_test() {
    bool all_ok = true;
    uint64_t total_nodes = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (const auto& c : Suite) {
        Position pos(c.fen);
        uint64_t n = perft(pos, c.depth);
        total_nodes += n;
        bool ok = n == c.nodes;
        all_ok &= ok;
        std::printf("%-16s depth %d  expected %10llu  got %10llu  %s\n", c.name, c.depth,
                    (unsigned long long)c.nodes, (unsigned long long)n, ok ? "OK" : "FAIL");
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("\n%s  (%.2fs, %.1f M nodes/s)\n", all_ok ? "ALL PASSED" : "SOME FAILED", secs,
                total_nodes / secs / 1e6);
    return all_ok;
}
