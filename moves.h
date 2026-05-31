#ifndef MOVES_H
#define MOVES_H

#include "types.h"
#include <algorithm>

// ── Forward declarations ───────────────────────────────────────────────────

bool              is_in_check(Color color, const Board& board);
std::vector<Move> get_valid_moves(Position from, const Board& board, Color turn);
void              apply_move(Move m, GameState& gs);
void              undo_last_move(GameState& gs);
std::string       move_to_notation(const Move& m, const Board& before);

// ── Helpers ────────────────────────────────────────────────────────────────

inline bool is_empty(const Board& b, Position p) {
    return b.grid[p.row][p.col].type == PieceType::NONE;
}
inline bool is_enemy(const Board& b, Position p, Color my_color) {
    return b.grid[p.row][p.col].type  != PieceType::NONE &&
           b.grid[p.row][p.col].color != my_color;
}

// ── Notation helper ────────────────────────────────────────────────────────

std::string move_to_notation(const Move& m, const Board& before) {
    if (m.is_castle)
        return (m.to.col == 6) ? "O-O" : "O-O-O";

    std::string s;
    const Piece& p = before.grid[m.from.row][m.from.col];

    // Piece letter
    switch (p.type) {
        case PieceType::KNIGHT: s += "N"; break;
        case PieceType::BISHOP: s += "B"; break;
        case PieceType::ROOK:   s += "R"; break;
        case PieceType::QUEEN:  s += "Q"; break;
        case PieceType::KING:   s += "K"; break;
        default: break; // pawn: no letter
    }

    if (m.is_capture && p.type == PieceType::PAWN)
        s += char('a' + m.from.col);   // e.g. "exd5"

    if (m.is_capture) s += "x";

    s += char('a' + m.to.col);
    s += char('1' + (7 - m.to.row));

    // Promotion
    if (p.type == PieceType::PAWN && (m.to.row == 0 || m.to.row == 7)) {
        s += "=";
        switch (m.promotion) {
            case PieceType::QUEEN:  s += "Q"; break;
            case PieceType::ROOK:   s += "R"; break;
            case PieceType::BISHOP: s += "B"; break;
            case PieceType::KNIGHT: s += "N"; break;
            default: break;
        }
    }
    return s;
}

// ── Raw piece move generators ──────────────────────────────────────────────

std::vector<Move> pawn_moves(Position from, const Board& board, Color color) {
    std::vector<Move> moves;
    int dir       = (color == Color::WHITE) ? -1 : 1;
    int promo_row = (color == Color::WHITE) ?  0 : 7;

    // Forward one
    Position one = { from.row + dir, from.col };
    if (one.is_valid() && is_empty(board, one)) {
        if (one.row == promo_row) {
            for (PieceType pt : { PieceType::QUEEN, PieceType::ROOK,
                                   PieceType::BISHOP, PieceType::KNIGHT })
                moves.push_back({ from, one, pt, false, false, false });
        } else {
            moves.push_back({ from, one });
        }
        // Forward two from start
        bool on_start = (color == Color::WHITE && from.row == 6) ||
                        (color == Color::BLACK && from.row == 1);
        Position two = { from.row + 2 * dir, from.col };
        if (on_start && is_empty(board, two))
            moves.push_back({ from, two });
    }

    // Diagonal captures
    for (int dc : { -1, 1 }) {
        Position cap = { from.row + dir, from.col + dc };
        if (!cap.is_valid()) continue;
        if (is_enemy(board, cap, color)) {
            if (cap.row == promo_row) {
                for (PieceType pt : { PieceType::QUEEN, PieceType::ROOK,
                                       PieceType::BISHOP, PieceType::KNIGHT })
                    moves.push_back({ from, cap, pt, true, false, false });
            } else {
                moves.push_back({ from, cap, PieceType::QUEEN, true });
            }
        }
        // En passant
        if (board.en_passant_sq.is_valid() && cap == board.en_passant_sq)
            moves.push_back({ from, cap, PieceType::QUEEN, true, false, true });
    }
    return moves;
}

std::vector<Move> sliding_moves(Position from, const Board& board, Color color,
                                std::vector<std::pair<int,int>> dirs) {
    std::vector<Move> moves;
    for (auto d : dirs) {
        Position cur = { from.row + d.first, from.col + d.second };
        while (cur.is_valid()) {
            if (is_empty(board, cur)) {
                moves.push_back({ from, cur });
            } else {
                if (is_enemy(board, cur, color))
                    moves.push_back({ from, cur, PieceType::QUEEN, true });
                break;
            }
            cur.row += d.first; cur.col += d.second;
        }
    }
    return moves;
}

std::vector<Move> rook_moves  (Position f, const Board& b, Color c) { return sliding_moves(f,b,c,{{-1,0},{1,0},{0,-1},{0,1}}); }
std::vector<Move> bishop_moves(Position f, const Board& b, Color c) { return sliding_moves(f,b,c,{{-1,-1},{-1,1},{1,-1},{1,1}}); }
std::vector<Move> queen_moves (Position f, const Board& b, Color c) {
    auto r = rook_moves(f,b,c); auto bm = bishop_moves(f,b,c);
    r.insert(r.end(),bm.begin(),bm.end()); return r;
}

std::vector<Move> knight_moves(Position from, const Board& board, Color color) {
    std::vector<Move> moves;
    for (auto d : std::vector<std::pair<int,int>>{{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}}) {
        Position to = { from.row + d.first, from.col + d.second };
        if (!to.is_valid()) continue;
        if (is_empty(board, to))        moves.push_back({from, to});
        else if (is_enemy(board,to,color)) moves.push_back({from, to, PieceType::QUEEN, true});
    }
    return moves;
}

std::vector<Move> king_moves_raw(Position from, const Board& board, Color color) {
    std::vector<Move> moves;
    for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
            if (dr==0 && dc==0) continue;
            Position to = { from.row+dr, from.col+dc };
            if (!to.is_valid()) continue;
            if (is_empty(board,to))             moves.push_back({from,to});
            else if (is_enemy(board,to,color))  moves.push_back({from,to,PieceType::QUEEN,true});
        }
    return moves;
}

// ── is_in_check ────────────────────────────────────────────────────────────

bool is_in_check(Color color, const Board& board) {
    Position king_pos = INVALID_POS;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (board.grid[r][c].type  == PieceType::KING &&
                board.grid[r][c].color == color)
                king_pos = {r, c};
    if (!king_pos.is_valid()) return false;

    Color opp = (color == Color::WHITE) ? Color::BLACK : Color::WHITE;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board.grid[r][c].color != opp) continue;
            Position from = {r, c};
            std::vector<Move> atk;
            switch (board.grid[r][c].type) {
                case PieceType::PAWN:   atk = pawn_moves(from,board,opp);   break;
                case PieceType::ROOK:   atk = rook_moves(from,board,opp);   break;
                case PieceType::BISHOP: atk = bishop_moves(from,board,opp); break;
                case PieceType::QUEEN:  atk = queen_moves(from,board,opp);  break;
                case PieceType::KNIGHT: atk = knight_moves(from,board,opp); break;
                case PieceType::KING:   atk = king_moves_raw(from,board,opp); break;
                default: break;
            }
            for (auto& m : atk)
                if (m.to == king_pos) return true;
        }
    }
    return false;
}

// ── Castling ───────────────────────────────────────────────────────────────

std::vector<Move> castling_moves(Position kpos, const Board& board, Color color) {
    std::vector<Move> moves;
    if (board.grid[kpos.row][kpos.col].has_moved) return moves;
    if (is_in_check(color, board)) return moves;

    int row = kpos.row;

    auto squares_safe = [&](int col_a, int col_b) {
        for (int c = col_a; c <= col_b; c++) {
            Board tmp = board;
            tmp.grid[row][c]    = board.grid[row][kpos.col];
            tmp.grid[row][kpos.col] = EMPTY_PIECE;
            if (is_in_check(color, tmp)) return false;
        }
        return true;
    };

    // Kingside: cols 5,6 empty; rook at 7 unmoved; king safe through 5,6
    if (board.grid[row][7].type  == PieceType::ROOK &&
        board.grid[row][7].color == color &&
        !board.grid[row][7].has_moved &&
        is_empty(board,{row,5}) && is_empty(board,{row,6}) &&
        squares_safe(5,6))
        moves.push_back({ kpos, {row,6}, PieceType::QUEEN, false, true });

    // Queenside: cols 1,2,3 empty; rook at 0 unmoved; king safe through 2,3
    if (board.grid[row][0].type  == PieceType::ROOK &&
        board.grid[row][0].color == color &&
        !board.grid[row][0].has_moved &&
        is_empty(board,{row,1}) && is_empty(board,{row,2}) && is_empty(board,{row,3}) &&
        squares_safe(2,3))
        moves.push_back({ kpos, {row,2}, PieceType::QUEEN, false, true });

    return moves;
}

// ── get_valid_moves ────────────────────────────────────────────────────────

std::vector<Move> get_valid_moves(Position from, const Board& board, Color turn) {
    const Piece& p = board.grid[from.row][from.col];
    std::vector<Move> raw;
    switch (p.type) {
        case PieceType::PAWN:   raw = pawn_moves(from,board,turn);   break;
        case PieceType::ROOK:   raw = rook_moves(from,board,turn);   break;
        case PieceType::BISHOP: raw = bishop_moves(from,board,turn); break;
        case PieceType::QUEEN:  raw = queen_moves(from,board,turn);  break;
        case PieceType::KNIGHT: raw = knight_moves(from,board,turn); break;
        case PieceType::KING: {
            raw = king_moves_raw(from,board,turn);
            auto cs = castling_moves(from,board,turn);
            raw.insert(raw.end(),cs.begin(),cs.end());
            break;
        }
        default: break;
    }

    // Filter: remove moves that leave own king in check
    std::vector<Move> legal;
    for (auto& m : raw) {
        Board test = board;
        test.grid[m.to.row][m.to.col]     = test.grid[m.from.row][m.from.col];
        test.grid[m.from.row][m.from.col] = EMPTY_PIECE;
        if (m.is_en_passant)
            test.grid[m.from.row][m.to.col] = EMPTY_PIECE;
        if (!is_in_check(turn, test))
            legal.push_back(m);
    }
    return legal;
}

// ── update_status ──────────────────────────────────────────────────────────

void update_status(GameState& gs) {
    Color next = gs.current_turn;
    bool has_legal = false;
    for (int r = 0; r < 8 && !has_legal; r++)
        for (int c = 0; c < 8 && !has_legal; c++)
            if (gs.board.grid[r][c].color == next)
                if (!get_valid_moves({r,c}, gs.board, next).empty())
                    has_legal = true;

    if (!has_legal)
        gs.status = is_in_check(next, gs.board) ? GameStatus::CHECKMATE
                                                 : GameStatus::STALEMATE;
    else if (is_in_check(next, gs.board))
        gs.status = GameStatus::CHECK;
    else
        gs.status = GameStatus::PLAYING;
}

// ── apply_move ─────────────────────────────────────────────────────────────

void apply_move(Move m, GameState& gs) {
    Board& b = gs.board;

    // Save state needed for undo
    m.captured_piece  = b.grid[m.to.row][m.to.col];
    m.prev_ep_sq      = b.en_passant_sq;
    m.moved_had_moved = b.grid[m.from.row][m.from.col].has_moved;

    // Build notation before we touch the board
    m.notation = move_to_notation(m, b);

    Piece moving = b.grid[m.from.row][m.from.col];

    // Update en passant square
    b.en_passant_sq = INVALID_POS;
    if (moving.type == PieceType::PAWN && abs(m.to.row - m.from.row) == 2)
        b.en_passant_sq = { (m.from.row + m.to.row) / 2, m.from.col };

    // Place piece
    moving.has_moved = true;
    b.grid[m.to.row][m.to.col]     = moving;
    b.grid[m.from.row][m.from.col] = EMPTY_PIECE;

    // En passant: remove the captured pawn (it's beside the destination, not on it)
    if (m.is_en_passant)
        b.grid[m.from.row][m.to.col] = EMPTY_PIECE;

    // Castling: move the rook too
    if (m.is_castle) {
        int row = m.from.row;
        if (m.to.col == 6) {                        // kingside
            b.grid[row][5] = b.grid[row][7];
            b.grid[row][5].has_moved = true;
            b.grid[row][7] = EMPTY_PIECE;
        } else {                                     // queenside
            b.grid[row][3] = b.grid[row][0];
            b.grid[row][3].has_moved = true;
            b.grid[row][0] = EMPTY_PIECE;
        }
    }

    // Promotion: replace pawn with chosen piece
    if (moving.type == PieceType::PAWN && (m.to.row == 0 || m.to.row == 7))
        b.grid[m.to.row][m.to.col].type = m.promotion;

    b.history.push_back(m);
    gs.current_turn      = (gs.current_turn == Color::WHITE) ? Color::BLACK : Color::WHITE;
    gs.selected_sq       = INVALID_POS;
    gs.valid_moves.clear();
    gs.choosing_promotion = false;

    update_status(gs);

    // Append check / checkmate symbol to notation now that status is known
    if (gs.status == GameStatus::CHECKMATE)
        b.history.back().notation += "#";
    else if (gs.status == GameStatus::CHECK)
        b.history.back().notation += "+";
}

// ── undo_last_move ─────────────────────────────────────────────────────────

void undo_last_move(GameState& gs) {
    Board& b = gs.board;
    if (b.history.empty()) return;

    // Can't undo mid-promotion
    if (gs.choosing_promotion) {
        gs.choosing_promotion = false;
        return;
    }

    Move last = b.history.back();
    b.history.pop_back();

    Color moved_color = (gs.current_turn == Color::WHITE) ? Color::BLACK : Color::WHITE;

    // Restore piece to origin square
    Piece moved = b.grid[last.to.row][last.to.col];

    // If it was promoted, restore it to a pawn
    if (moved.type != PieceType::PAWN && moved.type != PieceType::KING &&
        (last.to.row == 0 || last.to.row == 7))
        moved.type = PieceType::PAWN;

    moved.has_moved = last.moved_had_moved;
    b.grid[last.from.row][last.from.col] = moved;
    b.grid[last.to.row][last.to.col]     = last.captured_piece;  // restore capture

    // En passant: restore captured pawn (it was beside, not on 'to')
    if (last.is_en_passant) {
        Color opp = (moved_color == Color::WHITE) ? Color::BLACK : Color::WHITE;
        b.grid[last.from.row][last.to.col] = { PieceType::PAWN, opp, true };
        b.grid[last.to.row][last.to.col]   = EMPTY_PIECE; // 'to' was actually empty
    }

    // Castling: restore rook
    if (last.is_castle) {
        int row = last.from.row;
        if (last.to.col == 6) {             // kingside
            b.grid[row][7] = b.grid[row][5];
            b.grid[row][7].has_moved = false;
            b.grid[row][5] = EMPTY_PIECE;
        } else {                            // queenside
            b.grid[row][0] = b.grid[row][3];
            b.grid[row][0].has_moved = false;
            b.grid[row][3] = EMPTY_PIECE;
        }
        b.grid[last.from.row][last.from.col].has_moved = false;
    }

    // Restore en passant square
    b.en_passant_sq = last.prev_ep_sq;

    gs.current_turn = moved_color;
    gs.selected_sq  = INVALID_POS;
    gs.valid_moves.clear();
    gs.status       = GameStatus::PLAYING;
    update_status(gs);
}

#endif // MOVES_H