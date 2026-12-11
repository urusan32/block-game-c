/* The rules of the game: board, pieces, gravity, scoring. No I/O. */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

enum { ROWS = 20, COLS = 10, SHAPES = 7 };
enum { SHAPE_I, SHAPE_O, SHAPE_T, SHAPE_S, SHAPE_Z, SHAPE_J, SHAPE_L };

/* Things that happened, as bits, so the caller can play sounds. */
enum {
    EV_MOVE = 1, EV_ROTATE = 2, EV_LOCK = 4, EV_CLEAR = 8,
    EV_CLEAR4 = 16, EV_LEVEL_UP = 32, EV_GAME_OVER = 64
};

typedef struct { int row, col; } Cell;

typedef struct {
    uint8_t board[ROWS][COLS];  /* 0 = empty, otherwise shape + 1; row 0 is the top */
    int shape, rot, row, col;   /* falling piece; row/col is its box's top-left */
    int next;
    int bag[SHAPES], bag_pos;
    uint32_t rng;
    long score;
    int lines, start_level, level;
    bool soft_drop;             /* Down is held */
    bool over;
    int tick_ms;                /* time since the last gravity tick */
    unsigned events;            /* EV_* bits; the caller clears them */
} Game;

void game_start(Game *g, int start_level, uint32_t seed);
void game_step_ms(Game *g);     /* advance the game by one millisecond */
bool game_move(Game *g, int dcol);
bool game_rotate(Game *g, int dir);  /* +1 clockwise, -1 counter-clockwise */
void game_hard_drop(Game *g);
void game_spawn(Game *g, int shape); /* release a shape at the top, or end the game */
int  game_interval_ms(const Game *g);
void game_piece_cells(const Game *g, Cell out[4]);

/* Cells of a shape, relative to the top-left of its box. */
void shape_cells(int shape, int rot, Cell out[4]);

#endif
