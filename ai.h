#ifndef AI_H
#define AI_H

#include "types.h"
#include "moves.h"

// ─────────────────────────────────────────────────────────────────────────────
//  ai.h  —  Chess Bot using Minimax + Alpha-Beta Pruning
//
//  READ THIS TO UNDERSTAND THE IDEA, THEN WRITE YOUR OWN VERSION.
//
//  The bot works in 3 stages:
//    1. evaluate_board()  — score any position (positive = bot winning)
//    2. minimax()         — look ahead N moves, find the best score
//    3. bot_pick_move()   — try every legal move, return the one minimax likes best
// ─────────────────────────────────────────────────────────────────────────────


// ─────────────────────────────────────────────────────────────────────────────
//  STAGE 1 — Board evaluation
//  Returns a score from the bot's perspective.
//  Positive = bot is winning. Negative = bot is losing. 0 = equal.
// ─────────────────────────────────────────────────────────────────────────────

// Standard piece values (centipawns — 1 pawn = 100)
int piece_value(PieceType type) {
    switch (type) {
        case PieceType::PAWN:   return 100;
        case PieceType::KNIGHT: return 320;
        case PieceType::BISHOP: return 330;
        case PieceType::ROOK:   return 500;
        case PieceType::QUEEN:  return 900;
        case PieceType::KING:   return 20000;
        default:                return 0;
    }
}

// Bonus points for controlling centre squares (d4,d5,e4,e5)
// Makes the bot prefer active, central piece placement
int position_bonus(PieceType type, int row, int col, Color color) {
    // Centre control bonus for pawns and knights
    bool in_centre      = (col >= 3 && col <= 4 && row >= 3 && row <= 4);
    bool near_centre    = (col >= 2 && col <= 5 && row >= 2 && row <= 5);

    if (type == PieceType::PAWN) {
        // Pawns closer to promotion are worth more
        int advance = (color == Color::BLACK) ? row : (7 - row);
        return advance * 5 + (in_centre ? 15 : 0);
    }
    if (type == PieceType::KNIGHT) return near_centre ? 20 : 0;
    if (type == PieceType::BISHOP) return near_centre ? 10 : 0;
    return 0;
}

// Main evaluation — counts material + small positional bonuses
int evaluate_board(const Board& board, Color bot_color) {
    int score = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            const Piece& p = board.grid[r][c];
            if (p.type == PieceType::NONE) continue;

            int val = piece_value(p.type)
                    + position_bonus(p.type, r, c, p.color);

            // Add if it's ours, subtract if it's theirs
            score += (p.color == bot_color) ? val : -val;
        }
    }
    return score;
}


// ─────────────────────────────────────────────────────────────────────────────
//  STAGE 2 — Apply a move to a Board copy (no GameState needed)
//  Minimax needs to simulate moves without touching the real game.
//  This is a stripped-down version of apply_move() from moves.h
// ─────────────────────────────────────────────────────────────────────────────

void apply_move_to_board(const Move& m, Board& b) {
    Piece moving = b.grid[m.from.row][m.from.col];
    moving.has_moved = true;

    // Update en passant square
    b.en_passant_sq = INVALID_POS;
    if (moving.type == PieceType::PAWN && abs(m.to.row - m.from.row) == 2)
        b.en_passant_sq = { (m.from.row + m.to.row) / 2, m.from.col };

    // Move piece
    b.grid[m.to.row][m.to.col]     = moving;
    b.grid[m.from.row][m.from.col] = EMPTY_PIECE;

    // En passant capture
    if (m.is_en_passant)
        b.grid[m.from.row][m.to.col] = EMPTY_PIECE;

    // Castling — move rook too
    if (m.is_castle) {
        int row = m.from.row;
        if (m.to.col == 6) {
            b.grid[row][5] = b.grid[row][7];
            b.grid[row][5].has_moved = true;
            b.grid[row][7] = EMPTY_PIECE;
        } else {
            b.grid[row][3] = b.grid[row][0];
            b.grid[row][3].has_moved = true;
            b.grid[row][0] = EMPTY_PIECE;
        }
    }

    // Promotion — always promote to queen in AI search (simplification)
    if (moving.type == PieceType::PAWN && (m.to.row == 0 || m.to.row == 7))
        b.grid[m.to.row][m.to.col].type = PieceType::QUEEN;
}

// Get all legal moves for a color — used by minimax to explore branches
std::vector<Move> get_all_moves(const Board& board, Color color) {
    std::vector<Move> all;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (board.grid[r][c].color == color) {
                auto moves = get_valid_moves({r, c}, board, color);
                all.insert(all.end(), moves.begin(), moves.end());
            }
    return all;
}


// ─────────────────────────────────────────────────────────────────────────────
//  STAGE 3 — Minimax with Alpha-Beta Pruning
//
//  How it works:
//    - depth = how many moves ahead to look (3 = good balance of speed/strength)
//    - maximising = true  → it's the bot's turn, pick HIGHEST score
//    - maximising = false → it's human's turn, pick LOWEST score
//    - alpha = best score bot is guaranteed so far (starts at -∞)
//    - beta  = best score human is guaranteed so far (starts at +∞)
//
//  Alpha-Beta pruning:
//    If we find a branch where beta <= alpha, stop searching it.
//    The opponent would never let us reach this position anyway.
// ─────────────────────────────────────────────────────────────────────────────

int minimax(Board board, int depth, int alpha, int beta,
            bool maximising, Color bot_color) {

    // Base case: depth 0 — just score the position
    if (depth == 0)
        return evaluate_board(board, bot_color);

    Color current  = maximising ? bot_color
                                : (bot_color == Color::WHITE ? Color::BLACK : Color::WHITE);
    auto  moves    = get_all_moves(board, current);

    // No moves = checkmate or stalemate — score it
    if (moves.empty()) {
        if (is_in_check(current, board))
            return maximising ? -99999 : 99999;  // checkmate
        return 0;                                 // stalemate
    }

    if (maximising) {
        int best = -99999;
        for (const Move& m : moves) {
            Board copy = board;
            apply_move_to_board(m, copy);
            int score = minimax(copy, depth - 1, alpha, beta, false, bot_color);
            if (score > best)  best  = score;
            if (best  > alpha) alpha = best;
            if (beta <= alpha) break;   // ← prune: human won't allow this branch
        }
        return best;
    } else {
        int best = 99999;
        for (const Move& m : moves) {
            Board copy = board;
            apply_move_to_board(m, copy);
            int score = minimax(copy, depth - 1, alpha, beta, true, bot_color);
            if (score < best) best = score;
            if (best < beta)  beta = best;
            if (beta <= alpha) break;   // ← prune: bot won't allow this branch
        }
        return best;
    }
}


// ─────────────────────────────────────────────────────────────────────────────
//  STAGE 4 — Pick the best move
//  Loops through all bot moves, runs minimax on each, returns the best one.
// ─────────────────────────────────────────────────────────────────────────────

const int BOT_DEPTH = 3;   // increase to 4 for stronger play (but slower)

Move bot_pick_move(const GameState& gs, Color bot_color) {
    auto moves = get_all_moves(gs.board, bot_color);

    Move best_move  = moves[0];
    int  best_score = -99999;

    for (const Move& m : moves) {
        Board copy = gs.board;
        apply_move_to_board(m, copy);

        // After bot moves, it's human's turn → minimising = false
        int score = minimax(copy, BOT_DEPTH - 1, -99999, 99999, false, bot_color);

        if (score > best_score) {
            best_score = score;
            best_move  = m;
        }
    }
    return best_move;
}

#endif // AI_H