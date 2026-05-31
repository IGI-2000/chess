#ifndef TYPES_H
#define TYPES_H

#include <vector>
#include <string>

// ── Enums ──────────────────────────────────────────────────────────────────

enum class PieceType  { NONE, PAWN, ROOK, KNIGHT, BISHOP, QUEEN, KING };
enum class Color      { NONE, WHITE, BLACK };
enum class GameStatus { PLAYING, CHECK, CHECKMATE, STALEMATE };
enum class GameMode   { NONE, HUMAN_VS_HUMAN, HUMAN_VS_BOT, BOT_VS_BOT };
enum class AppScreen  { MENU, PLAYING };

// ── Position ───────────────────────────────────────────────────────────────

struct Position {
    int row = -1;
    int col = -1;

    bool operator==(const Position& o) const { return row == o.row && col == o.col; }
    bool operator!=(const Position& o) const { return !(*this == o); }
    bool is_valid() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }
};

const Position INVALID_POS = { -1, -1 };

// ── Piece ──────────────────────────────────────────────────────────────────

struct Piece {
    PieceType type      = PieceType::NONE;
    Color     color     = Color::NONE;
    bool      has_moved = false;
};

const Piece EMPTY_PIECE = { PieceType::NONE, Color::NONE, false };

// ── Move ───────────────────────────────────────────────────────────────────

struct Move {
    Position  from;
    Position  to;
    PieceType promotion     = PieceType::QUEEN;
    bool      is_capture    = false;
    bool      is_castle     = false;
    bool      is_en_passant = false;

    // Saved for perfect undo
    Piece     captured_piece  = EMPTY_PIECE;
    Position  prev_ep_sq      = INVALID_POS;
    bool      moved_had_moved = false;

    // Chess notation e.g. "Nf3", "O-O", "e8=Q+", "Qh7#"
    std::string notation;
};

// ── Board ──────────────────────────────────────────────────────────────────

struct Board {
    Piece    grid[8][8];
    Position en_passant_sq = INVALID_POS;
    std::vector<Move> history;

    Board() {
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++)
                grid[r][c] = EMPTY_PIECE;
    }
};

// ── GameState ──────────────────────────────────────────────────────────────

struct GameState {
    Board      board;
    Color      current_turn  = Color::WHITE;
    Position   selected_sq   = INVALID_POS;
    std::vector<Move> valid_moves;
    GameStatus status        = GameStatus::PLAYING;

    // Game mode
    GameMode   mode          = GameMode::NONE;
    Color      player_color  = Color::WHITE;   // human's color in vs-bot

    // Promotion chooser
    bool       choosing_promotion = false;
    Move       pending_promo_move;
};

#endif // TYPES_H