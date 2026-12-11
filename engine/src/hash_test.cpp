// `chess hash-test`: checks Zobrist keys.
//   1. compute_key() tells apart positions that differ only in side to move,
//      castling rights or en-passant square.
//   2. Two move orders reaching the same position give the same key.
//   3. Walking the move tree of the perft positions, the incremental key
//      equals compute_key() after every make_move AND every unmake_move.
#include <cstdio>
#include <string>

#include "movegen.h"
#include "position.h"

namespace {

int failures = 0;

void check(bool ok, const char* name, const char* hint) {
    std::printf("%-50s %s\n", name, ok ? "OK" : "FAIL");
    if (!ok) {
        std::printf("    hint: %s\n", hint);
        failures++;
    }
}

uint64_t key_after(const char* fen, const char* moves) {
    Position pos(fen);
    std::string s = moves, tok;
    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == ' ') {
            if (!tok.empty()) pos.make_move(pos.parse_uci_move(tok));
            tok.clear();
        } else {
            tok += s[i];
        }
    }
    return pos.key;
}

// Depth-first walk; stops at the first mismatch and explains it.
bool walk(Position& pos, int depth, long& positions) {
    MoveList list;
    generate_pseudo_legal(pos, list);
    for (Move m : list) {
        const std::string before = pos.fen();
        if (!pos.make_move(m)) {
            if (pos.key != pos.compute_key()) {
                std::printf("    after an ILLEGAL move %s was rejected, the key wasn't restored\n    position: %s\n",
                            move_to_uci(m).c_str(), before.c_str());
                return false;
            }
            continue;
        }
        positions++;
        if (pos.key != pos.compute_key()) {
            std::printf("    wrong key after make_move %s (flags %d)\n    position before: %s\n",
                        move_to_uci(m).c_str(), flags_of(m), before.c_str());
            return false;
        }
        if (depth > 1 && !walk(pos, depth - 1, positions)) return false;
        pos.unmake_move();
        if (pos.key != pos.compute_key()) {
            std::printf("    wrong key after unmake_move %s\n    position: %s\n", move_to_uci(m).c_str(),
                        before.c_str());
            return false;
        }
    }
    return true;
}

}  // namespace

bool hash_test() {
    const char* start = START_FEN;
    const uint64_t k = Position(start).key;
    check(k != 0, "compute_key: start position is not 0", "compute_key() still returns 0?");
    check(k != Position("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1").key,
          "compute_key: side to move", "XOR Zobrist::side when Black is to move");
    check(k != Position("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kkq - 0 1").key,
          "compute_key: castling rights", "XOR Zobrist::castling[castling]");
    check(Position("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1").key != Position("4k3/8/8/3pP3/8/8/8/4K3 w - - 0 1").key,
          "compute_key: en-passant square", "XOR Zobrist::ep_file[file of ep] when ep != NO_SQ");

    check(key_after(start, "g1f3 g8f6 b1c3 b8c6") == key_after(start, "b1c3 b8c6 g1f3 g8f6"),
          "transposition: Nf3 Nf6 Nc3 Nc6 == Nc3 Nc6 Nf3 Nf6",
          "same position, different move order: incremental updates disagree");
    check(key_after(start, "g1f3 g8f6 f3g1 f6g8") == k, "knights out and back == start position",
          "a piece moving away and back must XOR its key in and out again");

    struct Case {
        const char* name;
        const char* fen;
        int depth;
    };
    static const Case Cases[] = {
        {"startpos", START_FEN, 4},
        {"kiwipete (castling)", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3},
        {"pos3 (en passant)", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4},
        {"pos4 (promotions)", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3},
        {"pos5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3},
    };
    for (const auto& c : Cases) {
        Position pos(c.fen);
        long positions = 0;
        bool ok = walk(pos, c.depth, positions);
        char name[64];
        std::snprintf(name, sizeof name, "incremental == compute_key: %s", c.name);
        std::printf("%-50s %s  (%ld positions)\n", name, ok ? "OK" : "FAIL", positions);
        if (!ok) failures++;
    }

    std::printf("\n%s\n", failures ? "FAILED" : "ALL PASSED");
    return failures == 0;
}
