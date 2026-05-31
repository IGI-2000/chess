# Chess — FIT1045 HD Custom Project

A fully playable chess game in C++ using SplashKit for graphics.

---

## Build & Run (SplashKit skm)

```bash
# 1. Create a new skm project
skm new chess
cd chess

# 2. Copy these files into the project folder:
#    main.cpp  types.h  board.h  moves.h  CMakeLists.txt

# 3. Drop your piece PNG files into the same folder:
#    white_pawn.png  white_rook.png  white_knight.png
#    white_bishop.png  white_queen.png  white_king.png
#    black_pawn.png  black_rook.png  black_knight.png
#    black_bishop.png  black_queen.png  black_king.png
#
#    Free piece sprites: https://commons.wikimedia.org/wiki/Category:SVG_chess_pieces
#    (export each as 70x70 PNG)

# 4. Build and run
skm clang++ *.cpp -o chess
./chess
```

---

## File Structure

| File | Purpose |
|------|---------|
| `types.h` | All enums and structs (Piece, Board, Move, GameState) |
| `board.h` | Board rendering, piece drawing, coordinate helpers |
| `moves.h` | Move generation, apply/undo, check detection, AI |
| `main.cpp` | Game loop, input handling |

---

## Day-by-Day TODO

### Day 1 ✓ — Structs + rendering
- [x] types.h: Piece, Board, Move, GameState
- [x] board.h: draw_board(), draw_pieces(), load_piece_bitmaps()
- [x] main.cpp: window, game loop, draw calls

### Day 2 — Click handling
- [x] handle_click() in main.cpp
- [ ] Test: click a piece → it highlights yellow
- [ ] Test: click again → deselects

### Day 3 — Move generation
- [ ] Complete get_valid_moves() — all 6 piece types
- [ ] Complete apply_move() — move executes on board
- [ ] Test: pieces move legally on screen

### Day 4 — Check + checkmate
- [ ] Implement is_in_check(color, board)
- [ ] Filter illegal moves (can't move into check)
- [ ] Detect CHECKMATE and STALEMATE, update gs.status
- [ ] Check highlights king square red

### Day 5 — Special moves + undo
- [ ] Castling (kingside + queenside)
- [ ] En passant
- [ ] Pawn promotion (auto-queen for now)
- [ ] undo_last_move() with Ctrl+Z

### Day 6 — AI (HD unlock!)
- [ ] evaluate_board(): material score (Q=9,R=5,B=3,N=3,P=1)
- [ ] minimax(board, depth, isMax, alpha, beta)
- [ ] Wire up: after player's move, AI picks best response
- [ ] Depth 3 is fast enough for real-time play

### Day 7 — Polish + submit
- [ ] Sound effects (SplashKit audio)
- [ ] Game reset on 'R' key
- [ ] Record 3-min screencast
- [ ] Write H2 PDF document
- [ ] Concatenate all files → submit to OnTrack

---

## Controls

| Input | Action |
|-------|--------|
| Left click | Select / move piece |
| Ctrl+Z | Undo last move |
| R | Reset game (Day 7) |

---

## HD Criteria Checklist

- [x] Uses structs: `Piece`, `Board`, `Move`, `GameState`, `Position`
- [x] Uses arrays: `grid[8][8]`, `vector<Move>` for history and valid moves
- [x] Functions/procedures: 10+ clearly scoped functions
- [ ] External library beyond unit: SplashKit graphics + audio
- [ ] Not-covered algorithm: Minimax with alpha-beta pruning (Day 6)
- [ ] Iterative development: 7 daily milestones
- [x] Good naming: snake_case functions, PascalCase structs, UPPER enums
