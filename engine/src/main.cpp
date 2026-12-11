#include <cstdio>
#include <cstdlib>
#include <string>

#include "bitboard.h"
#include "perft.h"
#include "position.h"
#include "uci.h"
#include "zobrist.h"

bool search_test();  // search_test.cpp
void bench();        // search_test.cpp
bool hash_test();    // hash_test.cpp

static void usage() {
    std::printf(
        "usage:\n"
        "  chess                            UCI mode (what GUIs and the server use)\n"
        "  chess perft-test                 run the perft suite\n"
        "  chess search-test                run the search/eval suite\n"
        "  chess hash-test                  check Zobrist keys\n"
        "  chess bench                      fixed-depth node/time benchmark\n"
        "  chess perft <depth> [fen...]     per-move node counts (debugging)\n"
        "  chess print [fen...]             print a position\n");
}

int main(int argc, char** argv) {
    init_attacks();
    Zobrist::init();
    if (argc < 2) {
        uci_loop();
        return 0;
    }

    std::string cmd = argv[1];
    auto fen_from = [&](int i) {
        std::string fen;
        for (; i < argc; i++) fen += std::string(argv[i]) + " ";
        return fen.empty() ? std::string(START_FEN) : fen;
    };

    if (cmd == "perft-test") return perft_test() ? 0 : 1;
    if (cmd == "hash-test") return hash_test() ? 0 : 1;
    if (cmd == "search-test") return search_test() ? 0 : 1;
    if (cmd == "bench") {
        bench();
        return 0;
    }
    if (cmd == "perft" && argc >= 3) {
        Position pos(fen_from(3));
        perft_divide(pos, std::atoi(argv[2]));
        return 0;
    }
    if (cmd == "print") {
        Position(fen_from(2)).print();
        return 0;
    }
    usage();
    return 1;
}
