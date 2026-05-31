#include "splashkit.h"
#include "types.h"
#include "board.h"
#include "moves.h"
#include "menu.h"
#include "ai.h"

// ── Promotion click handler ────────────────────────────────────────────────

bool handle_promotion_click(double px, double py, GameState& gs) {
    Position clicked = pixel_to_pos(px, py);
    if (!clicked.is_valid()) return false;

    Move& pm  = gs.pending_promo_move;
    int   col = pm.to.col;
    int   row = pm.to.row;
    int   dir = (row == 0) ? 1 : -1;

    std::vector<PieceType> choices = { PieceType::QUEEN, PieceType::ROOK,
                                        PieceType::BISHOP, PieceType::KNIGHT };
    for (int i = 0; i < 4; i++) {
        int choice_row = row + dir * i;
        if (clicked.row == choice_row && clicked.col == col) {
            pm.promotion = choices[i];
            apply_move(pm, gs);
            return true;
        }
    }
    return false;
}

// ── Board click handler ────────────────────────────────────────────────────

void handle_click(double px, double py, GameState& gs) {
    if (gs.choosing_promotion) {
        handle_promotion_click(px, py, gs);
        return;
    }

    if (gs.status == GameStatus::CHECKMATE ||
        gs.status == GameStatus::STALEMATE) return;

    Position clicked = pixel_to_pos(px, py);
    if (clicked == INVALID_POS) return;

    // Block human input when it's the bot's turn
    if ((gs.mode == GameMode::HUMAN_VS_BOT ||
         gs.mode == GameMode::BOT_VS_BOT) &&
        gs.current_turn != gs.player_color) return;

    if (gs.selected_sq.is_valid()) {
        for (const Move& m : gs.valid_moves) {
            if (m.to == clicked) {
                const Piece& moving = gs.board.grid[m.from.row][m.from.col];
                bool is_promo = (moving.type == PieceType::PAWN &&
                                 (m.to.row == 0 || m.to.row == 7));
                if (is_promo) {
                    gs.pending_promo_move = m;
                    gs.choosing_promotion = true;
                    return;
                }
                apply_move(m, gs);
                return;
            }
        }
        gs.selected_sq = INVALID_POS;
        gs.valid_moves.clear();
        return;
    }

    const Piece& p = gs.board.grid[clicked.row][clicked.col];
    if (p.color == gs.current_turn) {
        gs.selected_sq = clicked;
        gs.valid_moves = get_valid_moves(clicked, gs.board, gs.current_turn);
    } else {
        gs.selected_sq = INVALID_POS;
        gs.valid_moves.clear();
    }
}

// ── Bot turn handler ───────────────────────────────────────────────────────
// Returns true if the bot made a move this frame

bool run_bot_if_needed(GameState& gs) {
    if (gs.status != GameStatus::PLAYING &&
        gs.status != GameStatus::CHECK) return false;
    if (gs.choosing_promotion) return false;

    bool bot_should_move = false;

    if (gs.mode == GameMode::HUMAN_VS_BOT &&
        gs.current_turn != gs.player_color)
        bot_should_move = true;

    if (gs.mode == GameMode::BOT_VS_BOT)
        bot_should_move = true;

    if (!bot_should_move) return false;

    Color bot_color = gs.current_turn;  // whoever's turn it is, bot plays it
    Move  best      = bot_pick_move(gs, bot_color);
    apply_move(best, gs);
    return true;
}

// ── Reset / start game ─────────────────────────────────────────────────────

void start_game(GameState& gs, GameMode mode) {
    gs = GameState();
    init_board(gs.board);
    gs.mode         = mode;
    gs.player_color = Color::WHITE;  // human plays White vs bot
}

// ── Draw in-game back-to-menu button ──────────────────────────────────────

void draw_menu_button() {
    fill_rectangle(rgb_color(44, 44, 66), PANEL_X + 10, 8, PANEL_W - 20, 26);
    draw_rectangle(rgba_color(150.0,150.0,200.0,0.5),
                   PANEL_X + 10, 8, PANEL_W - 20, 26);
    draw_text("← Menu  (R = Restart)", rgb_color(180,180,220), "Arial", 12,
              PANEL_X + 22, 14);
}

bool menu_button_clicked(double mx, double my) {
    return mx >= PANEL_X + 10 && mx <= PANEL_X + PANEL_W - 10 &&
           my >= 8 && my <= 34;
}

// ── Draw mode label in panel ───────────────────────────────────────────────

void draw_mode_label(const GameState& gs) {
    std::string label;
    switch (gs.mode) {
        case GameMode::HUMAN_VS_HUMAN: label = "Mode: Human vs Human"; break;
        case GameMode::HUMAN_VS_BOT:   label = "Mode: You vs Bot";     break;
        case GameMode::BOT_VS_BOT:     label = "Mode: Bot vs Bot";     break;
        default: break;
    }
    draw_text(label, rgb_color(140,140,180), "Arial", 11,
              PANEL_X + 10, BOARD_OFFSET_Y + BOARD_PX + 26);
}

// ── Bot vs Bot delay ───────────────────────────────────────────────────────
// Slow down Bot vs Bot so it's watchable (one move every N frames)

int bot_vs_bot_timer = 0;
const int BOT_VS_BOT_DELAY = 40;   // frames between moves (~0.6s at 60fps)

// ── Main ───────────────────────────────────────────────────────────────────

int main() {
    open_window("Chess", WINDOW_WIDTH, WINDOW_HEIGHT);
    load_piece_bitmaps();

    AppScreen screen = AppScreen::MENU;
    MenuState menu   = build_menu();
    GameState gs;

    while (!window_close_requested("Chess")) {
        process_events();

        double mx = mouse_x(), my = mouse_y();

        // ── MENU SCREEN ──────────────────────────────────────────────────
        if (screen == AppScreen::MENU) {
            update_menu_hover(menu, mx, my);

            if (mouse_clicked(LEFT_BUTTON)) {
                GameMode chosen = handle_menu_click(menu, mx, my);
                if (chosen != GameMode::NONE) {
                    start_game(gs, chosen);
                    bot_vs_bot_timer = 0;
                    screen = AppScreen::PLAYING;
                }
            }

            draw_menu(menu);
            refresh_screen(60);
            continue;
        }

        // ── PLAYING SCREEN ───────────────────────────────────────────────

        // Back to menu / restart
        if (mouse_clicked(LEFT_BUTTON) && menu_button_clicked(mx, my)) {
            screen = AppScreen::MENU;
            menu   = build_menu();
            continue;
        }

        if (key_typed(R_KEY)) {
            screen = AppScreen::MENU;
            menu   = build_menu();
            continue;
        }

        // Undo — only in Human vs Human
        if (key_typed(Z_KEY) && key_down(LEFT_CTRL_KEY) &&
            gs.mode == GameMode::HUMAN_VS_HUMAN)
            undo_last_move(gs);

        // Human click
        if (mouse_clicked(LEFT_BUTTON))
            handle_click(mx, my, gs);

        // Bot move
        if (gs.mode == GameMode::HUMAN_VS_BOT) {
            // Bot moves immediately after human
            run_bot_if_needed(gs);

        } else if (gs.mode == GameMode::BOT_VS_BOT) {
            // Slow down so it's watchable
            bot_vs_bot_timer++;
            if (bot_vs_bot_timer >= BOT_VS_BOT_DELAY) {
                bot_vs_bot_timer = 0;
                run_bot_if_needed(gs);
            }
        }

        // Draw everything
        clear_screen(COL_BG);
        draw_board(gs);
        draw_pieces(gs.board);
        draw_promotion_chooser(gs);
        draw_move_panel(gs);
        draw_status(gs);
        draw_menu_button();
        draw_mode_label(gs);
        refresh_screen(60);
    }

    return 0;
}