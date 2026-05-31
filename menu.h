#ifndef MENU_H
#define MENU_H

#include "splashkit.h"
#include "types.h"
#include "board.h"   // for WINDOW_WIDTH, WINDOW_HEIGHT, COL_BG

// ── Button struct ──────────────────────────────────────────────────────────

struct Button {
    double x, y, w, h;
    std::string label;
    std::string sublabel;   // smaller text underneath
    color bg;
    color hover_bg;
    color text_col;
    GameMode mode;          // what this button launches
};

// ── Menu state ─────────────────────────────────────────────────────────────

struct MenuState {
    std::vector<Button> buttons;
    int hovered = -1;       // index of button under mouse (-1 = none)
};

// ── Colors ─────────────────────────────────────────────────────────────────

const color MENU_BUTTON_BG    = rgb_color( 44,  62,  90);
const color MENU_BUTTON_HOVER = rgb_color( 66,  99, 148);
const color MENU_BUTTON_BOT   = rgb_color( 44,  80,  55);
const color MENU_BUTTON_BOT_H = rgb_color( 60, 120,  75);
const color MENU_BUTTON_2BOT  = rgb_color( 70,  44,  44);
const color MENU_BUTTON_2BOTH = rgb_color(110,  55,  55);
const color MENU_ACCENT       = rgb_color(180, 150,  80);
const color MENU_TITLE        = rgb_color(230, 210, 160);
const color MENU_SUB          = rgb_color(150, 150, 170);
const color MENU_WHITE        = rgb_color(240, 240, 240);

// ── Build menu ─────────────────────────────────────────────────────────────

MenuState build_menu() {
    MenuState ms;
    double cx  = WINDOW_WIDTH  / 2.0;
    double btn_w = 340, btn_h = 72, gap = 20;
    double start_y = WINDOW_HEIGHT / 2.0 - 20;

    ms.buttons = {
        {
            cx - btn_w/2, start_y,
            btn_w, btn_h,
            "1 vs 1 Human vs Human",
            "Two players on the same keyboard",
            MENU_BUTTON_BG, MENU_BUTTON_HOVER, MENU_WHITE,
            GameMode::HUMAN_VS_HUMAN
        },
        {
            cx - btn_w/2, start_y + btn_h + gap,
            btn_w, btn_h,
            "Play vs Bot",
            "You play White, bot plays Black",
            MENU_BUTTON_BOT, MENU_BUTTON_BOT_H, MENU_WHITE,
            GameMode::HUMAN_VS_BOT
        },
        {
            cx - btn_w/2, start_y + 2*(btn_h + gap),
            btn_w, btn_h,
            "Bot vs Bot  (Watch)",
            "Sit back and watch two bots play",
            MENU_BUTTON_2BOT, MENU_BUTTON_2BOTH, MENU_WHITE,
            GameMode::BOT_VS_BOT
        },
    };
    return ms;
}

// ── Draw a single button ───────────────────────────────────────────────────

void draw_button(const Button& btn, bool hovered) {
    color bg = hovered ? btn.hover_bg : btn.bg;

    // Shadow
    fill_rectangle(rgba_color(0.0, 0.0, 0.0, 0.35),
                   btn.x + 4, btn.y + 4, btn.w, btn.h);

    // Body
    fill_rectangle(bg, btn.x, btn.y, btn.w, btn.h);

    // Border — brighter on hover
    color border = hovered ? rgba_color(200.0,200.0,255.0,0.6)
                           : rgba_color(255.0,255.0,255.0,0.15);
    draw_rectangle(border, btn.x, btn.y, btn.w, btn.h);

    // Left accent bar
    fill_rectangle(MENU_ACCENT, btn.x, btn.y + 12, 4, btn.h - 24);

    // Main label
    double text_x = btn.x + 22;
    draw_text(btn.label, btn.text_col, "Arial", 18,
              text_x, btn.y + 16);

    // Sub label
    draw_text(btn.sublabel, MENU_SUB, "Arial", 13,
              text_x, btn.y + 42);
}

// ── Draw chessboard background pattern ────────────────────────────────────

void draw_menu_board_bg() {
    int sq = 48;
    for (int r = 0; r < WINDOW_HEIGHT / sq + 1; r++) {
        for (int c = 0; c < WINDOW_WIDTH / sq + 1; c++) {
            bool light = (r + c) % 2 == 0;
            color col = light ? rgba_color(255.0,255.0,255.0,0.03)
                              : rgba_color(0.0,0.0,0.0,0.0);
            fill_rectangle(col, c*sq, r*sq, sq, sq);
        }
    }
}

// ── Draw full menu screen ──────────────────────────────────────────────────

void draw_menu(const MenuState& ms) {
    clear_screen(COL_BG);
    draw_menu_board_bg();

    double cx = WINDOW_WIDTH / 2.0;

    // ── Title ──
    // Big chess symbol row
    draw_text("CHESS", MENU_TITLE, "Arial", 72,
              cx - 118, WINDOW_HEIGHT/2.0 - 150);

    draw_text("FIT1045  |  HD Project", MENU_SUB, "Arial", 14,
              cx - 118, WINDOW_HEIGHT/2.0 - 68);

    // Divider
    fill_rectangle(MENU_ACCENT,
                   cx - 170, WINDOW_HEIGHT/2.0 - 44,
                   340, 2);

    // ── Buttons ──
    for (int i = 0; i < (int)ms.buttons.size(); i++)
        draw_button(ms.buttons[i], ms.hovered == i);

    // ── Footer ──
    draw_text("Click a mode to start   |   Ctrl+Z = Undo   |   R = Restart to menu",
              MENU_SUB, "Arial", 12,
              cx - 220, WINDOW_HEIGHT - 28);
}

// ── Update hover state ─────────────────────────────────────────────────────

void update_menu_hover(MenuState& ms, double mx, double my) {
    ms.hovered = -1;
    for (int i = 0; i < (int)ms.buttons.size(); i++) {
        const Button& b = ms.buttons[i];
        if (mx >= b.x && mx <= b.x + b.w &&
            my >= b.y && my <= b.y + b.h) {
            ms.hovered = i;
            break;
        }
    }
}

// ── Handle menu click — returns chosen mode or NONE ───────────────────────

GameMode handle_menu_click(const MenuState& ms, double mx, double my) {
    for (const Button& b : ms.buttons) {
        if (mx >= b.x && mx <= b.x + b.w &&
            my >= b.y && my <= b.y + b.h)
            return b.mode;
    }
    return GameMode::NONE;
}

#endif // MENU_H