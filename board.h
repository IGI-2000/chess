#ifndef BOARD_H
#define BOARD_H

#include "types.h"
#include "splashkit.h"

// ── Layout constants ───────────────────────────────────────────────────────

const int SQUARE_SIZE    = 76;
const int BOARD_OFFSET_X = 50;
const int BOARD_OFFSET_Y = 40;
const int BOARD_PX       = SQUARE_SIZE * 8;   

const int PANEL_X        = BOARD_OFFSET_X + BOARD_PX + 20;
const int PANEL_W        = 220;
const int WINDOW_WIDTH   = PANEL_X + PANEL_W + 16;   
const int WINDOW_HEIGHT  = BOARD_OFFSET_Y + BOARD_PX + 50;  

// ── Colors ─────────────────────────────────────────────────────────────────

const color COL_LIGHT    = rgb_color(240, 217, 181);
const color COL_DARK     = rgb_color(181, 136,  99);
const color COL_BG       = rgb_color( 24,  24,  32);
const color COL_PANEL_BG = rgb_color( 32,  32,  44);
const color COL_PANEL_BD = rgb_color( 70,  70, 100);
const color COL_LABEL    = rgb_color(170, 140, 110);
const color COL_WHITE_TXT= rgb_color(240, 240, 240);
const color COL_BLACK_TXT= rgb_color(160, 160, 160);
const color COL_HEADER   = rgb_color(100, 160, 220);
const color COL_STATUS_BG= rgb_color( 20,  20,  28);

// ── Coordinate helpers ─────────────────────────────────────────────────────

inline int col_to_x(int col) { return BOARD_OFFSET_X + col * SQUARE_SIZE; }
inline int row_to_y(int row) { return BOARD_OFFSET_Y + row * SQUARE_SIZE; }

inline Position pixel_to_pos(double px, double py) {
    int col = (int)(px - BOARD_OFFSET_X) / SQUARE_SIZE;
    int row = (int)(py - BOARD_OFFSET_Y) / SQUARE_SIZE;
    Position p = { row, col };
    if (!p.is_valid()) return INVALID_POS;
    // inside the board pixel area exactly
    if (px < BOARD_OFFSET_X || py < BOARD_OFFSET_Y) return INVALID_POS;
    if (px >= BOARD_OFFSET_X + BOARD_PX || py >= BOARD_OFFSET_Y + BOARD_PX) return INVALID_POS;
    return p;
}

inline std::string sprite_name(const Piece& p) {
    if (p.type == PieceType::NONE) return "";
    std::string col  = (p.color == Color::WHITE) ? "white" : "black";
    std::string type;
    switch (p.type) {
        case PieceType::PAWN:   type = "pawn";   break;
        case PieceType::ROOK:   type = "rook";   break;
        case PieceType::KNIGHT: type = "knight"; break;
        case PieceType::BISHOP: type = "bishop"; break;
        case PieceType::QUEEN:  type = "queen";  break;
        case PieceType::KING:   type = "king";   break;
        default: return "";
    }
    return col + "_" + type;
}

// ── Load bitmaps ───────────────────────────────────────────────────────────

void load_piece_bitmaps() {
    for (auto col : { std::string("white"), std::string("black") })
        for (auto type : { std::string("pawn"), std::string("rook"), std::string("knight"),
                           std::string("bishop"), std::string("queen"), std::string("king") }) {
            std::string name = col + "_" + type;
            load_bitmap(name, name + ".png");
        }
}

// ── Init board ─────────────────────────────────────────────────────────────

void init_board(Board& board) {
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            board.grid[r][c] = EMPTY_PIECE;

    for (int c = 0; c < 8; c++) {
        board.grid[1][c] = { PieceType::PAWN, Color::BLACK, false };
        board.grid[6][c] = { PieceType::PAWN, Color::WHITE, false };
    }
    auto place = [&](int row, Color color) {
        board.grid[row][0] = { PieceType::ROOK,   color, false };
        board.grid[row][1] = { PieceType::KNIGHT, color, false };
        board.grid[row][2] = { PieceType::BISHOP, color, false };
        board.grid[row][3] = { PieceType::QUEEN,  color, false };
        board.grid[row][4] = { PieceType::KING,   color, false };
        board.grid[row][5] = { PieceType::BISHOP, color, false };
        board.grid[row][6] = { PieceType::KNIGHT, color, false };
        board.grid[row][7] = { PieceType::ROOK,   color, false };
    };
    place(0, Color::BLACK);
    place(7, Color::WHITE);
    board.en_passant_sq = INVALID_POS;
    board.history.clear();
}

// ── Draw board squares ─────────────────────────────────────────────────────

void draw_board(const GameState& gs) {
    // Find king in check to highlight
    Position check_king = INVALID_POS;
    if (gs.status == GameStatus::CHECK || gs.status == GameStatus::CHECKMATE) {
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++)
                if (gs.board.grid[r][c].type  == PieceType::KING &&
                    gs.board.grid[r][c].color == gs.current_turn)
                    check_king = {r, c};
    }

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int x = col_to_x(col), y = row_to_y(row);
            bool light = (row + col) % 2 == 0;
            fill_rectangle(light ? COL_LIGHT : COL_DARK, x, y, SQUARE_SIZE, SQUARE_SIZE);

            Position here = {row, col};

            // Selected square
            if (here == gs.selected_sq)
                fill_rectangle(rgba_color(255.0, 220.0, 0.0, 0.55), x, y, SQUARE_SIZE, SQUARE_SIZE);

            // Last move highlight (subtle)
            if (!gs.board.history.empty()) {
                const Move& last = gs.board.history.back();
                if (here == last.from || here == last.to)
                    fill_rectangle(rgba_color(100.0, 200.0, 100.0, 0.30), x, y, SQUARE_SIZE, SQUARE_SIZE);
            }

            // Check/Checkmate king highlight
            if (here == check_king)
                fill_rectangle(rgba_color(220.0, 30.0, 30.0, 0.65), x, y, SQUARE_SIZE, SQUARE_SIZE);
        }
    }

    // Valid move dots
    for (const Move& m : gs.valid_moves) {
        int cx = col_to_x(m.to.col) + SQUARE_SIZE / 2;
        int cy = row_to_y(m.to.row) + SQUARE_SIZE / 2;
        if (m.is_capture || m.is_en_passant) {
            // Capture: ring around square
            draw_circle(rgba_color(220.0, 50.0, 50.0, 0.80), cx, cy, SQUARE_SIZE/2 - 4);
        } else {
            fill_circle(rgba_color(30.0, 180.0, 30.0, 0.70), cx, cy, 13);
        }
    }

    // Rank labels (8..1)
    for (int row = 0; row < 8; row++) {
        std::string lbl = std::to_string(8 - row);
        draw_text(lbl, COL_LABEL, "Arial", 13,
                  BOARD_OFFSET_X - 18, row_to_y(row) + SQUARE_SIZE/2 - 8);
    }
    // File labels (a..h)
    for (int col = 0; col < 8; col++) {
        std::string lbl(1, char('a' + col));
        draw_text(lbl, COL_LABEL, "Arial", 13,
                  col_to_x(col) + SQUARE_SIZE/2 - 5,
                  BOARD_OFFSET_Y + BOARD_PX + 6);
    }
}

// ── Draw pieces ────────────────────────────────────────────────────────────

void draw_pieces(const Board& board) {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            const Piece& p = board.grid[row][col];
            if (p.type == PieceType::NONE) continue;
            std::string name = sprite_name(p);
            if (!has_bitmap(name)) continue;
            bitmap bmp = bitmap_named(name);
            double bw  = bitmap_width(bmp), bh = bitmap_height(bmp);
            double x   = col_to_x(col) + (SQUARE_SIZE - bw) / 2.0;
            double y   = row_to_y(row) + (SQUARE_SIZE - bh) / 2.0;
            draw_bitmap(name, x, y);
        }
    }
}

// ── Draw promotion chooser ─────────────────────────────────────────────────
// Shows a small overlay above/below the pawn asking which piece to promote to

void draw_promotion_chooser(const GameState& gs) {
    if (!gs.choosing_promotion) return;

    // The promoting player IS current_turn (turn hasn't switched yet)
    Color promo_color = gs.current_turn;

    int col = gs.pending_promo_move.to.col;
    int row = gs.pending_promo_move.to.row;

    // Draw 4 choices in a vertical strip at that column
    std::vector<PieceType> choices = { PieceType::QUEEN, PieceType::ROOK,
                                        PieceType::BISHOP, PieceType::KNIGHT };
    int dir = (row == 0) ? 1 : -1;   // expand downward if at top, upward if at bottom

    for (int i = 0; i < 4; i++) {
        int draw_row = row + dir * i;
        if (draw_row < 0 || draw_row > 7) break;
        int x = col_to_x(col), y = row_to_y(draw_row);

        // Highlight box
        fill_rectangle(rgba_color(40.0, 40.0, 80.0, 0.92), x, y, SQUARE_SIZE, SQUARE_SIZE);
        draw_rectangle(rgba_color(180.0, 180.0, 255.0, 0.90), x, y, SQUARE_SIZE, SQUARE_SIZE);

        Piece choice_piece = { choices[i], promo_color, false };
        std::string name = sprite_name(choice_piece);
        if (has_bitmap(name)) {
            bitmap bmp = bitmap_named(name);
            double bw = bitmap_width(bmp), bh = bitmap_height(bmp);
            draw_bitmap(name, x + (SQUARE_SIZE-bw)/2.0, y + (SQUARE_SIZE-bh)/2.0);
        }
    }
}

// ── Draw move history panel ────────────────────────────────────────────────

void draw_move_panel(const GameState& gs) {
    // Panel background
    fill_rectangle(COL_PANEL_BG, PANEL_X, BOARD_OFFSET_Y, PANEL_W, BOARD_PX);
    draw_rectangle(COL_PANEL_BD, PANEL_X, BOARD_OFFSET_Y, PANEL_W, BOARD_PX);

    // Header
    fill_rectangle(rgb_color(44, 44, 66), PANEL_X, BOARD_OFFSET_Y, PANEL_W, 30);
    draw_text("Move History", COL_HEADER, "Arial", 14,
              PANEL_X + 12, BOARD_OFFSET_Y + 8);

    // Column headers
    int hdr_y = BOARD_OFFSET_Y + 36;
    draw_text("#",     COL_LABEL, "Arial", 12, PANEL_X + 8,   hdr_y);
    draw_text("White", COL_LABEL, "Arial", 12, PANEL_X + 36,  hdr_y);
    draw_text("Black", COL_LABEL, "Arial", 12, PANEL_X + 126, hdr_y);
    draw_line(COL_PANEL_BD, PANEL_X+4, hdr_y+16, PANEL_X+PANEL_W-4, hdr_y+16);

    const auto& hist = gs.board.history;
    int line_h = 20;
    int max_visible = (BOARD_PX - 60) / line_h;  // how many rows fit
    int total_pairs = ((int)hist.size() + 1) / 2;
    int start_pair  = std::max(0, total_pairs - max_visible);

    for (int i = start_pair; i < total_pairs; i++) {
        int y = hdr_y + 22 + (i - start_pair) * line_h;

        // Alternating row background
        if ((i % 2) == 0)
            fill_rectangle(rgba_color(255.0,255.0,255.0,0.04), PANEL_X+4, y-2, PANEL_W-8, line_h);

        // Move number
        draw_text(std::to_string(i+1) + ".", COL_LABEL, "Arial", 12, PANEL_X + 8, y);

        // White's move
        int white_idx = i * 2;
        if (white_idx < (int)hist.size())
            draw_text(hist[white_idx].notation, COL_WHITE_TXT, "Arial", 12, PANEL_X + 36, y);

        // Black's move
        int black_idx = i * 2 + 1;
        if (black_idx < (int)hist.size())
            draw_text(hist[black_idx].notation, COL_BLACK_TXT, "Arial", 12, PANEL_X + 126, y);
    }

    // If no moves yet
    if (hist.empty())
        draw_text("No moves yet", COL_LABEL, "Arial", 12, PANEL_X + 20, hdr_y + 30);
}

// ── Draw status bar ────────────────────────────────────────────────────────

void draw_status(const GameState& gs) {
    std::string turn = (gs.current_turn == Color::WHITE) ? "White" : "Black";
    std::string msg;
    switch (gs.status) {
        case GameStatus::PLAYING:
            msg = turn + "'s turn";
            if (gs.choosing_promotion) msg = "Choose promotion piece (click the column)";
            break;
        case GameStatus::CHECK:     msg = turn + " is in CHECK!";                   break;
        case GameStatus::CHECKMATE: msg = turn + " is CHECKMATED!  Press R to restart"; break;
        case GameStatus::STALEMATE: msg = "STALEMATE — Draw!  Press R to restart";  break;
    }

    int bar_y = BOARD_OFFSET_Y + BOARD_PX + 14;
    draw_text(msg, COL_WHITE_TXT, "Arial", 14, BOARD_OFFSET_X, bar_y);

    // Move count on right
    std::string moves_str = "Moves: " + std::to_string(gs.board.history.size());
    draw_text(moves_str, COL_LABEL, "Arial", 12,
              BOARD_OFFSET_X + BOARD_PX - 80, bar_y);

    // Ctrl+Z hint
    draw_text("Ctrl+Z = Undo", COL_LABEL, "Arial", 11,
              PANEL_X + 10, BOARD_OFFSET_Y + BOARD_PX + 10);
}

#endif // BOARD_H