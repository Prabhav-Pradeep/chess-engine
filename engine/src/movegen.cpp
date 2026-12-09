#include "movegen.h"
#include "bitboard.h"
static Bitboard attacks_of(PieceType pt, int from, Bitboard occ) {
    switch (pt) {
        case KNIGHT: return KnightAttacks[from];
        case BISHOP: return bishop_attacks(from, occ);
        case KING: return KingAttacks[from];
        case QUEEN: return queen_attacks(from, occ);
        case ROOK: return rook_attacks(from, occ);
        default:     return 0;
    }
}

static void generate_piece_moves(const Position& pos, MoveList& list) {
    const Color us = pos.side;
    const Bitboard enemies = pos.occ[~us];
    for(PieceType pt: {KNIGHT, BISHOP, KING, QUEEN, ROOK}){
        Bitboard pieces = pos.pieces_of(us, pt);
        while(pieces){
            const int from = pop_lsb(pieces);
            Bitboard targets = attacks_of(pt, from, pos.occ[BOTH]) & ~pos.occ[us];
            while(targets){
                const int to = pop_lsb(targets);
                if(enemies & bb(to)){
                    list.add(encode_move(from, to, CAPTURE));
                }
                else{
                    list.add(encode_move(from, to, QUIET));
                }
            }
        }
    }
}

// ============================================================================

static void add_promotions(MoveList& list, int from, int to, bool capture) {
    int base = capture ? PROMO_CAP_N : PROMO_N;
    for (int i = 3; i >= 0; i--) list.add(encode_move(from, to, base + i));  // queen first
}

static void generate_pawn_moves(const Position& pos, MoveList& list) {
    const Color us = pos.side;
    const Bitboard empty = ~pos.occ[BOTH];
    const Bitboard enemies = pos.occ[~us];
    const int push = (us == WHITE) ? 8 : -8;
    const int start_rank = (us == WHITE) ? 1 : 6;
    const int promo_rank = (us == WHITE) ? 7 : 0;

    Bitboard pawns = pos.pieces_of(us, PAWN);
    while (pawns) {
        const int from = pop_lsb(pawns);

        // pushes
        const int to = from + push;
        if (empty & bb(to)) {
            if (rank_of(to) == promo_rank) add_promotions(list, from, to, false);
            else {
                list.add(encode_move(from, to, QUIET));
                if (rank_of(from) == start_rank && (empty & bb(to + push)))
                    list.add(encode_move(from, to + push, DOUBLE_PUSH));
            }
        }

        // captures
        Bitboard caps = PawnAttacks[us][from] & enemies;
        while (caps) {
            const int t = pop_lsb(caps);
            if (rank_of(t) == promo_rank) add_promotions(list, from, t, true);
            else list.add(encode_move(from, t, CAPTURE));
        }

        // en passant
        if (pos.ep != NO_SQ && (PawnAttacks[us][from] & bb(pos.ep)))
            list.add(encode_move(from, pos.ep, EP_CAPTURE));
    }
}

// Castling: the right must still exist, the squares between king and rook
// must be empty, and the king may not start in, pass through, or land in
// check. (Landing in check is caught by make_move's legality test.)
static void generate_castling(const Position& pos, MoveList& list) {
    const Color us = pos.side, them = ~us;
    const Bitboard occ = pos.occ[BOTH];
    if (us == WHITE) {
        if ((pos.castling & WK_CASTLE) && !(occ & (bb(F1) | bb(G1))) &&
            !pos.is_square_attacked(E1, them) && !pos.is_square_attacked(F1, them))
            list.add(encode_move(E1, G1, KING_CASTLE));
        if ((pos.castling & WQ_CASTLE) && !(occ & (bb(B1) | bb(C1) | bb(D1))) &&
            !pos.is_square_attacked(E1, them) && !pos.is_square_attacked(D1, them))
            list.add(encode_move(E1, C1, QUEEN_CASTLE));
    } else {
        if ((pos.castling & BK_CASTLE) && !(occ & (bb(F8) | bb(G8))) &&
            !pos.is_square_attacked(E8, them) && !pos.is_square_attacked(F8, them))
            list.add(encode_move(E8, G8, KING_CASTLE));
        if ((pos.castling & BQ_CASTLE) && !(occ & (bb(B8) | bb(C8) | bb(D8))) &&
            !pos.is_square_attacked(E8, them) && !pos.is_square_attacked(D8, them))
            list.add(encode_move(E8, C8, QUEEN_CASTLE));
    }
}

void generate_pseudo_legal(const Position& pos, MoveList& list) {
    generate_pawn_moves(pos, list);
    generate_piece_moves(pos, list);
    generate_castling(pos, list);
}

void generate_legal(Position& pos, MoveList& list) {
    MoveList pseudo;
    generate_pseudo_legal(pos, pseudo);
    for (Move m : pseudo) {
        if (pos.make_move(m)) {
            pos.unmake_move();
            list.add(m);
        }
    }
}
