# Chess — FIT1045 HD Custom Project

A fully playable chess game written in C++ using SplashKit for graphics.
Supports Human vs Human, Human vs Bot, and Bot vs Bot modes.
The bot uses Minimax with Alpha-Beta pruning at depth 3.

---

## Build & Run (SplashKit skm)

```bash
# 1. Navigate to your project folder
cd path/to/chess

# 2. Make sure these files are all present:
#    main.cpp  types.h  board.h  moves.h  menu.h  ai.h

# 3. Drop your piece PNG files into the same folder.
#    You need exactly 12 files named like this:
#    white_pawn.png   white_rook.png   white_knight.png
#    white_bishop.png white_queen.png  white_king.png
#    black_pawn.png   black_rook.png   black_knight.png
#    black_bishop.png black_queen.png  black_king.png
#
#    Free sprites (Maurizio Monge set):
#    https://commons.wikimedia.org/wiki/Category:SVG_chess_pieces/Maurizio_Monge
#    Download each SVG and export as 70x70 PNG with the names above.

# 4. Build
skm clang++ main.cpp -o chess

# 5. Run
./chess
```

---

## File Structure

| File | Purpose |
|------|---------|
| `types.h` | All enums and structs — `Piece`, `Board`, `Move`, `GameState`, `Position` |
| `board.h` | SplashKit rendering — board squares, piece bitmaps, move highlights, promotion UI, move history panel, status bar |
| `moves.h` | Full chess rule engine — move generation for all 6 piece types, check detection, apply/undo, castling, en passant, promotion |
| `menu.h` | Startup screen — button layout, hover effects, mode selection |
| `ai.h` | Bot opponent — board evaluation, Minimax with Alpha-Beta pruning |
| `main.cpp` | Game loop — input handling, screen switching, bot trigger, draw calls |

---

## Controls

| Input | Action |
|-------|--------|
| Left click on piece | Select piece — shows valid moves as green dots, captures as red rings |
| Left click on dot/ring | Execute the move |
| Left click on promotion overlay | Choose promotion piece (Queen / Rook / Bishop / Knight) |
| Ctrl + Z | Undo last move (Human vs Human only) |
| R key | Return to main menu |
| ← Menu button (top right panel) | Return to main menu from in-game |

---

## Game Modes

| Mode | Description |
|------|-------------|
| Human vs Human | Two players on the same machine, takes turns clicking |
| Human vs Bot | You play White, the Minimax bot plays Black |
| Bot vs Bot | Watch two bots play each other (one move every ~0.6 seconds) |

---

## HD Criteria Checklist

- [x] Structs model system entities: `Piece`, `Board`, `Move`, `GameState`, `Position`
- [x] Arrays and collections: `grid[8][8]`, `vector<Move>` for history, valid moves, move generation
- [x] Functions divided clearly: 25+ named functions across 6 files, each with a single responsibility
- [x] Iterative development: 7 daily phases, each producing a working executable
- [x] Good naming conventions: `snake_case` functions, `PascalCase` structs, `UPPER_CASE` enums, consistent 4-space indentation
- [x] External library not covered in unit: SplashKit (graphics, bitmap rendering, event handling)
- [x] Algorithm not covered in unit: Minimax with Alpha-Beta pruning (ai.h)
- [x] Creativity and sophistication: complete chess ruleset, graphical promotion chooser, scrolling move history with standard algebraic notation (including + and #), three game modes, computer opponent with positional evaluation
- [x] Ownership of architecture: all structs, move generation, check filtering, undo system, and AI written from first principles — no external chess libraries used

---

## Features

- Complete chess rules: all piece movement, captures, castling (kingside + queenside), en passant, pawn promotion
- Check, checkmate, and stalemate detection
- Legal move filtering — you cannot make a move that leaves your king in check
- Undo (Ctrl+Z) with perfect state restoration including castling and en passant
- Move history panel showing standard algebraic notation (e.g. Nf3, O-O, exd5, e8=Q+, Qh7#)
- Last move highlighted on the board
- Promotion chooser overlay — click to pick Queen, Rook, Bishop, or Knight
- Bot opponent using Minimax at depth 3 with Alpha-Beta pruning and positional evaluation
- Bot vs Bot mode with adjustable speed (BOT_VS_BOT_DELAY in main.cpp)
- Startup menu with three game modes and hover effects