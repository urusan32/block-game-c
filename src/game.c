#include "game.h"

#include <string.h>

/* Starting rotation of each shape. A rotation turns the box clockwise. */
static const struct { int box; Cell cells[4]; } SHAPE[SHAPES] = {
    [SHAPE_I] = {4, {{1,0},{1,1},{1,2},{1,3}}},
    [SHAPE_O] = {2, {{0,0},{0,1},{1,0},{1,1}}},
    [SHAPE_T] = {3, {{0,1},{1,0},{1,1},{1,2}}},
    [SHAPE_S] = {3, {{0,1},{0,2},{1,0},{1,1}}},
    [SHAPE_Z] = {3, {{0,0},{0,1},{1,1},{1,2}}},
    [SHAPE_J] = {3, {{0,0},{1,0},{1,1},{1,2}}},
    [SHAPE_L] = {3, {{0,2},{1,0},{1,1},{1,2}}},
};

enum { SOFT_DROP_MS = 50 };

void shape_cells(int shape, int rot, Cell out[4])
{
    int last = SHAPE[shape].box - 1;
    for (int i = 0; i < 4; i++) {
        Cell c = SHAPE[shape].cells[i];
        for (int r = 0; r < rot; r++)
            c = (Cell){c.col, last - c.row};
        out[i] = c;
    }
}

void game_piece_cells(const Game *g, Cell out[4])
{
    shape_cells(g->shape, g->rot, out);
    for (int i = 0; i < 4; i++) {
        out[i].row += g->row;
        out[i].col += g->col;
    }
}

static bool fits(const Game *g, int rot, int row, int col)
{
    Cell cells[4];
    shape_cells(g->shape, rot, cells);
    for (int i = 0; i < 4; i++) {
        int r = row + cells[i].row, c = col + cells[i].col;
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS || g->board[r][c])
            return false;
    }
    return true;
}

static uint32_t next_random(Game *g)
{
    g->rng ^= g->rng << 13;
    g->rng ^= g->rng >> 17;
    g->rng ^= g->rng << 5;
    return g->rng;
}

static int draw_from_bag(Game *g)
{
    if (g->bag_pos == SHAPES) {
        for (int i = 0; i < SHAPES; i++)
            g->bag[i] = i;
        for (int i = SHAPES - 1; i > 0; i--) {
            int j = (int)(next_random(g) % (uint32_t)(i + 1));
            int t = g->bag[i]; g->bag[i] = g->bag[j]; g->bag[j] = t;
        }
        g->bag_pos = 0;
    }
    return g->bag[g->bag_pos++];
}

/* Offsets are tried in the order 0, -1, +1, -2, +2, ... */
static int nth_offset(int n)
{
    return n % 2 ? -(n + 1) / 2 : n / 2;
}

void game_spawn(Game *g, int shape)
{
    /* The I sits in the second row of its box; start it in the top board row. */
    int row = shape == SHAPE_I ? -1 : 0;
    int col = shape == SHAPE_O ? 4 : 3;

    g->shape = shape;
    g->rot = 0;
    g->row = row;
    g->col = col;
    g->tick_ms = 0;
    for (int n = 0; n <= 2 * COLS; n++) {
        if (fits(g, 0, row, col + nth_offset(n))) {
            g->col = col + nth_offset(n);
            return;
        }
    }
    g->over = true;
    g->events |= EV_GAME_OVER;
}

static void spawn_next(Game *g)
{
    int shape = g->next;
    g->next = draw_from_bag(g);
    game_spawn(g, shape);
}

void game_start(Game *g, int start_level, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1;
    g->start_level = g->level = start_level;
    g->bag_pos = SHAPES;
    g->next = draw_from_bag(g);
    spawn_next(g);
}

static int clear_full_rows(Game *g)
{
    int cleared = 0;
    for (int r = ROWS - 1; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < COLS; c++)
            full = full && g->board[r][c];
        if (full)
            cleared++;
        else if (cleared)
            memcpy(g->board[r + cleared], g->board[r], COLS);
    }
    memset(g->board, 0, (size_t)cleared * COLS);
    return cleared;
}

static void lock_piece(Game *g)
{
    static const int POINTS[] = {0, 100, 300, 500, 800};
    Cell cells[4];
    game_piece_cells(g, cells);
    for (int i = 0; i < 4; i++)
        g->board[cells[i].row][cells[i].col] = (uint8_t)(g->shape + 1);

    int cleared = clear_full_rows(g);
    g->events |= cleared == 4 ? EV_CLEAR4 : cleared ? EV_CLEAR : EV_LOCK;
    g->score += (long)POINTS[cleared] * (g->level + 1);
    g->lines += cleared;
    int level = g->start_level + g->lines / 10;
    if (level > g->level)
        g->events |= EV_LEVEL_UP;
    g->level = level;
    spawn_next(g);
}

int game_interval_ms(const Game *g)
{
    static const int INTERVAL[] = {
        800, 720, 630, 550, 470, 380, 300, 220, 130, 100, 80, 80, 80, 70, 70, 70, 50
    };
    int last = (int)(sizeof INTERVAL / sizeof *INTERVAL) - 1;
    int ms = INTERVAL[g->level < last ? g->level : last];
    return g->soft_drop && ms > SOFT_DROP_MS ? SOFT_DROP_MS : ms;
}

void game_step_ms(Game *g)
{
    if (g->over || ++g->tick_ms < game_interval_ms(g))
        return;
    g->tick_ms = 0;
    if (fits(g, g->rot, g->row + 1, g->col)) {
        g->row++;
        if (g->soft_drop)
            g->score++;
    } else {
        lock_piece(g);
    }
}

bool game_move(Game *g, int dcol)
{
    if (g->over || !fits(g, g->rot, g->row, g->col + dcol))
        return false;
    g->col += dcol;
    g->events |= EV_MOVE;
    return true;
}

bool game_rotate(Game *g, int dir)
{
    if (g->over)
        return false;
    int rot = (g->rot + dir + 4) % 4;
    for (int n = 0; n < 5; n++) {
        int col = g->col + nth_offset(n);
        if (fits(g, rot, g->row, col)) {
            g->rot = rot;
            g->col = col;
            g->events |= EV_ROTATE;
            return true;
        }
    }
    return false;
}

void game_hard_drop(Game *g)
{
    if (g->over)
        return;
    while (fits(g, g->rot, g->row + 1, g->col)) {
        g->row++;
        g->score += 2;
    }
    lock_piece(g);
}
