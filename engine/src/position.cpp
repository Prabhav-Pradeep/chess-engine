#include "position.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <sstream>

#include "bitboard.h"
#include "movegen.h"
#include "zobrist.h"

static const char* PieceChars = "PNBRQKpnbrqk";

// castling &= CastlingMask[from] & CastlingMask[to]
// Moving the king or a rook (or capturing a rook on its home square) drops the right.
static int CastlingMask[64];
static struct CastlingMaskInit {
    CastlingMaskInit() {
        for (int& m : CastlingMask) m = 15;
        CastlingMask[E1] = 15 & ~(WK_CASTLE | WQ_CASTLE);
        CastlingMask[H1] = 15 & ~WK_CASTLE;
        CastlingMask[A1] = 15 & ~WQ_CASTLE;
        CastlingMask[E8] = 15 & ~(BK_CASTLE | BQ_CASTLE);
        CastlingMask[H8] = 15 & ~BK_CASTLE;
        CastlingMask[A8] = 15 & ~BQ_CASTLE;
    }
} castlingMaskInit;

std::string square_to_string(int sq) {
    if (sq == NO_SQ) return "-";
    return {char('a' + file_of(sq)), char('1' + rank_of(sq))};
}

std::string move_to_uci(Move m) {
    if (m == MOVE_NONE) return "0000";
    std::string s = square_to_string(from_sq(m)) + square_to_string(to_sq(m));
    if (is_promo(m)) s += "nbrq"[promo_type(m) - KNIGHT];
    return s;
}

// ------------------------------------------------------------ piece helpers
void Position::clear() {
    for (auto& b : pieces) b = 0;
    for (auto& b : occ) b = 0;
    for (auto& p : board) p = NO_PIECE;
    side = WHITE;
    castling = 0;
    ep = NO_SQ;
    halfmove = 0;
    fullmove = 1;
    key = 0;
    history.clear();
}

void Position::put_piece(int sq, Piece p) {
    pieces[p] |= bb(sq);
    occ[color_of(p)] |= bb(sq);
    occ[BOTH] |= bb(sq);
    board[sq] = p;
    key^=Zobrist::piece[p][sq];
}

void Position::remove_piece(int sq) {
    Piece p = board[sq];
    key^=Zobrist::piece[p][sq];
    pieces[p] &= ~bb(sq);
    occ[color_of(p)] &= ~bb(sq);
    occ[BOTH] &= ~bb(sq);
    board[sq] = NO_PIECE;
}

void Position::move_piece(int from, int to) {
    Piece p = board[from];
    remove_piece(from);
    put_piece(to, p);
}

// ------------------------------------------------------------ FEN
void Position::set_fen(const std::string& fen) {
    clear();
    std::istringstream ss(fen);
    std::string placement, stm, castle, eps;
    ss >> placement >> stm >> castle >> eps >> halfmove >> fullmove;

    int r = 7, f = 0;
    for (char c : placement) {
        if (c == '/') { r--; f = 0; }
        else if (std::isdigit(c)) f += c - '0';
        else {
            const char* p = std::strchr(PieceChars, c);
            if (p) put_piece(r * 8 + f, Piece(p - PieceChars));
            f++;
        }
    }
    side = (stm == "b") ? BLACK : WHITE;
    for (char c : castle) {
        if (c == 'K') castling |= WK_CASTLE;
        if (c == 'Q') castling |= WQ_CASTLE;
        if (c == 'k') castling |= BK_CASTLE;
        if (c == 'q') castling |= BQ_CASTLE;
    }
    ep = (eps.size() == 2) ? (eps[1] - '1') * 8 + (eps[0] - 'a') : NO_SQ;
    key = compute_key();
}

std::string Position::fen() const {
    std::string s;
    for (int r = 7; r >= 0; r--) {
        int empty = 0;
        for (int f = 0; f < 8; f++) {
            Piece p = board[r * 8 + f];
            if (p == NO_PIECE) { empty++; continue; }
            if (empty) { s += char('0' + empty); empty = 0; }
            s += PieceChars[p];
        }
        if (empty) s += char('0' + empty);
        if (r) s += '/';
    }
    s += side == WHITE ? " w " : " b ";
    std::string c;
    if (castling & WK_CASTLE) c += 'K';
    if (castling & WQ_CASTLE) c += 'Q';
    if (castling & BK_CASTLE) c += 'k';
    if (castling & BQ_CASTLE) c += 'q';
    s += c.empty() ? "-" : c;
    s += " " + square_to_string(ep) + " " + std::to_string(halfmove) + " " + std::to_string(fullmove);
    return s;
}

void Position::print() const {
    for (int r = 7; r >= 0; r--) {
        std::printf("%d  ", r + 1);
        for (int f = 0; f < 8; f++) {
            Piece p = board[r * 8 + f];
            std::printf("%c ", p == NO_PIECE ? '.' : PieceChars[p]);
        }
        std::printf("\n");
    }
    std::printf("\n   a b c d e f g h\n\nFEN: %s\n", fen().c_str());
}

// ------------------------------------------------------------ attacks
// Trick: "is sq attacked by a knight?" == "does a knight standing on sq
// see an enemy knight?" -- attacks are symmetric. Pawns are the exception:
// use the OTHER colour's pawn pattern looking backwards.
bool Position::is_square_attacked(int sq, Color by) const {
    if (PawnAttacks[~by][sq] & pieces_of(by, PAWN)) return true;
    if (KnightAttacks[sq] & pieces_of(by, KNIGHT)) return true;
    if (KingAttacks[sq] & pieces_of(by, KING)) return true;
    Bitboard diag = pieces_of(by, BISHOP) | pieces_of(by, QUEEN);
    if (bishop_attacks(sq, occ[BOTH]) & diag) return true;
    Bitboard straight = pieces_of(by, ROOK) | pieces_of(by, QUEEN);
    if (rook_attacks(sq, occ[BOTH]) & straight) return true;
    return false;
}

// ------------------------------------------------------------ make / unmake
bool Position::make_move(Move m) {
    const int from = from_sq(m), to = to_sq(m), fl = flags_of(m);
    const Color us = side, them = ~side;
    const Piece moving = board[from];

    StateInfo st{m, NO_PIECE, castling, ep, halfmove, key};
    halfmove++;

    if (fl == EP_CAPTURE) {
        int capsq = to + (us == WHITE ? -8 : 8);  // the pawn sits behind the ep square
        st.captured = board[capsq];
        remove_piece(capsq);
    } else if (is_capture(m)) {
        st.captured = board[to];
        remove_piece(to);
    }

    move_piece(from, to);

    if (is_promo(m)) {
        remove_piece(to);
        put_piece(to, make_piece(us, promo_type(m)));
    }
    if (fl == KING_CASTLE) move_piece(from + 3, from + 1);   // h-rook -> f-file
    if (fl == QUEEN_CASTLE) move_piece(from - 4, from - 1);  // a-rook -> d-file

    if(ep!=NO_SQ) key^= Zobrist::ep_file[file_of(ep)];
    ep = (fl == DOUBLE_PUSH) ? (from + to) / 2 : NO_SQ;
    if(ep!=NO_SQ) key^= Zobrist::ep_file[file_of(ep)];
    if (type_of(moving) == PAWN || st.captured != NO_PIECE) halfmove = 0;
    key^= Zobrist::castling[castling];
    castling &= CastlingMask[from] & CastlingMask[to];
    key^= Zobrist::castling[castling];
    if (us == BLACK) fullmove++;
    side = them;
    key^= Zobrist::side;
    history.push_back(st);

    if (is_square_attacked(king_sq(us), them)) {  // we left our king hanging
        unmake_move();
        return false;
    }
    return true;
}

void Position::unmake_move() {
    const StateInfo st = history.back();
    history.pop_back();
    const Move m = st.move;
    const int from = from_sq(m), to = to_sq(m), fl = flags_of(m);

    side = ~side;
    const Color us = side;
    if (us == BLACK) fullmove--;

    if (is_promo(m)) {
        remove_piece(to);
        put_piece(to, make_piece(us, PAWN));
    }
    move_piece(to, from);
    if (fl == KING_CASTLE) move_piece(from + 1, from + 3);
    if (fl == QUEEN_CASTLE) move_piece(from - 1, from - 4);

    if (fl == EP_CAPTURE) put_piece(to + (us == WHITE ? -8 : 8), st.captured);
    else if (st.captured != NO_PIECE) put_piece(to, st.captured);

    castling = st.castling;
    ep = st.ep;
    halfmove = st.halfmove;
    key = st.key;
}

uint64_t Position::compute_key() const {
    uint64_t k = 0;
    for (int sq=0;sq<64;sq++){
        Piece p = board[sq];
        if (p!=NO_PIECE){
            k^= Zobrist::piece[p][sq];
        }
    }
    if(side==BLACK) k^= Zobrist::side;
    k^=Zobrist::castling[castling];
    if (ep!=NO_SQ) k^= Zobrist::ep_file[file_of(ep)];
    return k;
}


bool Position::is_repetition() const {
    int n = history.size();
    for(int i=n-2; i>=n-halfmove && i>=0; i-=2){
        if(history[i].key==key){
            return true;
        }
    }
    return false;
}

Move Position::parse_uci_move(const std::string& s) {
    MoveList list;
    generate_legal(*this, list);
    for (Move m : list)
        if (move_to_uci(m) == s) return m;
    return MOVE_NONE;
}
