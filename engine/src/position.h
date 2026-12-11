#pragma once
// The board state, plus make/unmake of moves.
#include <string>
#include <vector>

#include "types.h"

constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Everything make_move() destroys and unmake_move() must restore.
struct StateInfo {
    Move move;
    Piece captured;
    int castling;
    int ep;
    int halfmove;
    uint64_t key;  // Zobrist key BEFORE the move
};

class Position {
public:
    // Two views of the same board, kept in sync by put/remove/move_piece:
    Bitboard pieces[12];  // one bitboard per piece (WP..BK)  -> fast set operations
    Bitboard occ[3];      // occupancy: [WHITE], [BLACK], [BOTH]
    Piece board[64];      // "mailbox": what is on square X?  -> fast lookups

    Color side = WHITE;   // side to move
    int castling = 0;     // CastlingRight bits
    int ep = NO_SQ;       // en-passant target square (the square *behind* the double-pushed pawn)
    int halfmove = 0;     // 50-move-rule counter
    int fullmove = 1;
    uint64_t key = 0;     // Zobrist hash of everything above (see zobrist.h)

    std::vector<StateInfo> history;

    Position() { set_fen(START_FEN); }
    explicit Position(const std::string& fen) { set_fen(fen); }

    void set_fen(const std::string& fen);
    std::string fen() const;
    void print() const;

    // Plays a pseudo-legal move. If it leaves our own king in check the move
    // is illegal: it is undone automatically and false is returned.
    bool make_move(Move m);
    void unmake_move();  // undoes the last successful make_move

    Bitboard pieces_of(Color c, PieceType pt) const { return pieces[make_piece(c, pt)]; }
    int king_sq(Color c) const { return lsb(pieces[make_piece(c, KING)]); }
    bool is_square_attacked(int sq, Color by) const;
    bool in_check() const { return is_square_attacked(king_sq(side), ~side); }

    // Builds the Zobrist key from scratch. Slow (visits every piece): used by
    // set_fen and by `chess hash-test` to check the incremental key.
    uint64_t compute_key() const;

    // True if the current position already occurred earlier in the game or
    // the search (same pieces, side to move, castling and ep: same key).
    bool is_repetition() const;

    Move parse_uci_move(const std::string& s);  // "e2e4" -> the matching legal move, or MOVE_NONE

private:
    void clear();
    void put_piece(int sq, Piece p);
    void remove_piece(int sq);
    void move_piece(int from, int to);
};
