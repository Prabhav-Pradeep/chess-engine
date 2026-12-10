#include "ordering.h"

#include "eval.h"
constexpr int VICTIM_SCALE = 100;  // must exceed max attacker gap / min victim gap = 90
int score_move(const Position& pos, Move m) {
    if (!is_capture(m)) return 0;
    int from = from_sq(m);
    int to = to_sq(m);
    int attacker_value = PieceValue[type_of(pos.board[from])];
    int victim_value = 0;
    if (flags_of(m) == EP_CAPTURE){
        victim_value = PieceValue[PAWN];
    }
    else victim_value = PieceValue[type_of(pos.board[to])];
    return victim_value * VICTIM_SCALE-attacker_value;
}

// ============================================================================

// Insertion sort, highest score first. Move lists are short (~35 moves),
// where insertion sort beats std::sort, and it's stable: equal-scored moves
// keep generation order.
void order_moves(const Position& pos, MoveList& list) {
    int scores[256];
    for (int i = 0; i < list.count; i++) scores[i] = score_move(pos, list.moves[i]);
    for (int i = 1; i < list.count; i++) {
        const Move m = list.moves[i];
        const int s = scores[i];
        int j = i - 1;
        while (j >= 0 && scores[j] < s) {
            scores[j + 1] = scores[j];
            list.moves[j + 1] = list.moves[j];
            j--;
        }
        scores[j + 1] = s;
        list.moves[j + 1] = m;
    }
}
