#include "uci.h"

#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

#include "eval.h"
#include "perft.h"
#include "search.h"

// Pick your engine's name here -- it shows up in GUIs and match results.
static const char* ENGINE_NAME = "ChessEngine 0.1";
static const char* ENGINE_AUTHOR = "your name";

static std::mutex io_mutex;

void uci_send(const std::string& line) {
    std::lock_guard<std::mutex> lock(io_mutex);
    std::cout << line << std::endl;  // endl flushes -- GUIs read us through a pipe
}

// position startpos [moves e2e4 e7e5 ...]
// position fen <6 fields> [moves ...]
static void handle_position(Position& pos, std::istringstream& ss) {
    std::string tok, fen;
    ss >> tok;
    if (tok == "startpos") {
        fen = START_FEN;
        ss >> tok;  // "moves" or nothing
    } else if (tok == "fen") {
        while (ss >> tok && tok != "moves") fen += tok + " ";
    } else {
        return;
    }
    pos.set_fen(fen);
    while (ss >> tok) {  // everything after "moves"
        Move m = pos.parse_uci_move(tok);
        if (m == MOVE_NONE) {
            uci_send("info string illegal move " + tok);
            return;
        }
        pos.make_move(m);
    }
}

static SearchLimits parse_go(std::istringstream& ss) {
    SearchLimits lim;
    std::string tok;
    while (ss >> tok) {
        if (tok == "depth") ss >> lim.depth;
        else if (tok == "movetime") ss >> lim.movetime;
        else if (tok == "wtime") ss >> lim.wtime;
        else if (tok == "btime") ss >> lim.btime;
        else if (tok == "winc") ss >> lim.winc;
        else if (tok == "binc") ss >> lim.binc;
        else if (tok == "movestogo") ss >> lim.movestogo;
        else if (tok == "infinite") lim.infinite = true;
    }
    return lim;
}

void uci_loop() {
    Position pos;
    Searcher searcher;
    std::thread worker;  // the search runs here so we can still read "stop"
    auto wait_search = [&] {
        if (worker.joinable()) worker.join();
    };

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);  // UTF-8 BOM (PowerShell pipes add one)
        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "uci") {
            uci_send(std::string("id name ") + ENGINE_NAME);
            uci_send(std::string("id author ") + ENGINE_AUTHOR);
            uci_send("uciok");
        } else if (cmd == "isready") {
            uci_send("readyok");
        } else if (cmd == "ucinewgame") {
            wait_search();
            pos.set_fen(START_FEN);
        } else if (cmd == "position") {
            wait_search();
            handle_position(pos, ss);
        } else if (cmd == "go") {
            wait_search();
            SearchLimits lim = parse_go(ss);
            worker = std::thread([&searcher, lim, root = pos] {
                SearchResult r = searcher.think(root, lim);
                uci_send("bestmove " + move_to_uci(r.best));
            });
        } else if (cmd == "stop") {
            searcher.stop();
            wait_search();
        } else if (cmd == "quit") {
            break;
        }
        // ---- non-standard debugging commands ----
        else if (cmd == "d") {
            pos.print();
            std::cout << "eval (side to move): " << evaluate(pos) << std::endl;
        } else if (cmd == "perft") {
            int depth = 1;
            ss >> depth;
            perft_divide(pos, depth);
        }
    }
    searcher.stop();
    wait_search();
}
