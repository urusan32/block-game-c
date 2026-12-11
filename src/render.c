#include "render.h"

#include <stdio.h>
#include <string.h>

enum { CELL = 30, BOARD_X = 40, BOARD_Y = 40, BOARD_W = COLS * CELL, BOARD_H = ROWS * CELL,
       PANEL_X = 380, MID = VIEW_W / 2, BOARD_MID = BOARD_X + BOARD_W / 2 };

static const SDL_Color BACK = {24, 22, 36, 255}, WELL = {14, 13, 22, 255}, GRID = {28, 26, 42, 255},
    FRAME = {92, 84, 130, 255}, TEXT = {226, 222, 240, 255}, DIM = {134, 128, 164, 255},
    ACCENT = {255, 186, 96, 255};

static const SDL_Color PIECE[SHAPES] = {
    [SHAPE_I] = {240, 112, 104, 255}, [SHAPE_O] = {178, 160, 246, 255},
    [SHAPE_T] = {88, 200, 160, 255},  [SHAPE_S] = {246, 190, 84, 255},
    [SHAPE_Z] = {84, 150, 232, 255},  [SHAPE_J] = {232, 120, 188, 255},
    [SHAPE_L] = {168, 208, 88, 255},
};

static SDL_Renderer *R;

static void rect(int x, int y, int w, int h, SDL_Color c)
{
    SDL_SetRenderDrawColor(R, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(R, &(SDL_Rect){x, y, w, h});
}

/* ---- text: a 5x7 pixel font ---- */

static const Uint8 FONT[128][7] = {
    ['A']={14,17,17,31,17,17,17}, ['B']={30,17,17,30,17,17,30}, ['C']={14,17,16,16,16,17,14},
    ['D']={30,17,17,17,17,17,30}, ['E']={31,16,16,30,16,16,31}, ['F']={31,16,16,30,16,16,16},
    ['G']={14,17,16,23,17,17,15}, ['H']={17,17,17,31,17,17,17}, ['I']={14,4,4,4,4,4,14},
    ['J']={7,2,2,2,2,18,12},      ['K']={17,18,20,24,20,18,17}, ['L']={16,16,16,16,16,16,31},
    ['M']={17,27,21,21,17,17,17}, ['N']={17,25,21,19,17,17,17}, ['O']={14,17,17,17,17,17,14},
    ['P']={30,17,17,30,16,16,16}, ['Q']={14,17,17,17,21,18,13}, ['R']={30,17,17,30,20,18,17},
    ['S']={15,16,16,14,1,1,30},   ['T']={31,4,4,4,4,4,4},       ['U']={17,17,17,17,17,17,14},
    ['V']={17,17,17,17,17,10,4},  ['W']={17,17,17,21,21,27,17}, ['X']={17,17,10,4,10,17,17},
    ['Y']={17,17,10,4,4,4,4},     ['Z']={31,1,2,4,8,16,31},
    ['0']={14,17,19,21,25,17,14}, ['1']={4,12,4,4,4,4,14},      ['2']={14,17,1,6,8,16,31},
    ['3']={14,17,1,6,1,17,14},    ['4']={2,6,10,18,31,2,2},     ['5']={31,16,30,1,1,17,14},
    ['6']={6,8,16,30,17,17,14},   ['7']={31,1,2,4,8,8,8},       ['8']={14,17,17,14,17,17,14},
    ['9']={14,17,17,15,1,2,12},   [':']={0,4,4,0,4,4,0},        ['-']={0,0,0,31,0,0,0},
    ['/']={1,1,2,4,8,16,16},      ['<']={2,4,8,16,8,4,2},       ['>']={8,4,2,1,2,4,8},
    ['_']={0,0,0,0,0,0,31},       ['.']={0,0,0,0,0,12,12},
};

static void text(int x, int y, int scale, SDL_Color c, const char *s)
{
    for (; *s; s++, x += 6 * scale)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (FONT[*s & 127][row] >> (4 - col) & 1)
                    rect(x + col * scale, y + row * scale, scale, scale, c);
}

static int text_width(const char *s, int scale)
{
    return ((int)strlen(s) * 6 - 1) * scale;
}

static void text_mid(int mid, int y, int scale, SDL_Color c, const char *s)
{
    text(mid - text_width(s, scale) / 2, y, scale, c, s);
}

/* ---- playing screen ---- */

static SDL_Color shade(SDL_Color c, int percent)
{
    int v[] = {c.r * percent / 100, c.g * percent / 100, c.b * percent / 100};
    return (SDL_Color){(Uint8)SDL_min(v[0], 255), (Uint8)SDL_min(v[1], 255),
                       (Uint8)SDL_min(v[2], 255), 255};
}

static void block(int x, int y, int size, int shape)
{
    SDL_Color c = PIECE[shape];
    int edge = size / 8;
    rect(x + 1, y + 1, size - 2, size - 2, shade(c, 62));
    rect(x + 1, y + 1, size - 2 - edge, size - 2 - edge, shade(c, 118));
    rect(x + 1 + edge, y + 1 + edge, size - 2 - 2 * edge, size - 2 - 2 * edge, c);
    rect(x + size / 2 - edge, y + size / 2 - edge, edge * 2, edge * 2, shade(c, 80));
}

static void frame(int x, int y, int w, int h)
{
    rect(x - 4, y - 4, w + 8, h + 8, FRAME);
    rect(x, y, w, h, WELL);
}

static void stat(int y, const char *label, long value)
{
    char s[32];
    snprintf(s, sizeof s, "%ld", value);
    text(PANEL_X, y, 2, DIM, label);
    text(PANEL_X, y + 22, 4, TEXT, s);
}

static void draw_next(const Game *g)
{
    enum { SIZE = 24, BOX_W = 140, BOX_H = 100 };
    int y = BOARD_Y + 26;
    text(PANEL_X, BOARD_Y - 4, 2, DIM, "NEXT");
    frame(PANEL_X + 4, y, BOX_W, BOX_H);

    Cell c[4];
    shape_cells(g->next, 0, c);
    int top = 9, bottom = 0, left = 9, right = 0;
    for (int i = 0; i < 4; i++) {
        top = SDL_min(top, c[i].row);   bottom = SDL_max(bottom, c[i].row + 1);
        left = SDL_min(left, c[i].col); right = SDL_max(right, c[i].col + 1);
    }
    int x0 = PANEL_X + 4 + (BOX_W - (right + left) * SIZE) / 2;
    int y0 = y + (BOX_H - (bottom + top) * SIZE) / 2;
    for (int i = 0; i < 4; i++)
        block(x0 + c[i].col * SIZE, y0 + c[i].row * SIZE, SIZE, g->next);
}

static void draw_game(const App *a)
{
    const Game *g = &a->game;
    frame(BOARD_X, BOARD_Y, BOARD_W, BOARD_H);
    for (int i = 1; i < COLS; i++)
        rect(BOARD_X + i * CELL, BOARD_Y, 1, BOARD_H, GRID);
    for (int i = 1; i < ROWS; i++)
        rect(BOARD_X, BOARD_Y + i * CELL, BOARD_W, 1, GRID);

    if (a->screen != SCREEN_PAUSED) {
        for (int row = 0; row < ROWS; row++)
            for (int col = 0; col < COLS; col++)
                if (g->board[row][col])
                    block(BOARD_X + col * CELL, BOARD_Y + row * CELL, CELL, g->board[row][col] - 1);
        if (!g->over) {
            Cell c[4];
            game_piece_cells(g, c);
            for (int i = 0; i < 4; i++)
                block(BOARD_X + c[i].col * CELL, BOARD_Y + c[i].row * CELL, CELL, g->shape);
        }
    }

    draw_next(g);
    stat(210, "SCORE", g->score);
    stat(290, "LEVEL", g->level);
    stat(370, "LINES", g->lines);

    static const char *HELP[] = {"ARROWS  MOVE/DROP", "SPACE   HARD DROP", "Z / X   ROTATE", "P       PAUSE"};
    for (int i = 0; i < 4; i++)
        text(PANEL_X, 560 + i * 22, 2, DIM, HELP[i]);
}

static void dialog(int y, int h)
{
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    rect(BOARD_X, BOARD_Y, BOARD_W, BOARD_H, (SDL_Color){10, 9, 18, 170});
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
    rect(BOARD_X + 8, y, BOARD_W - 16, h, ACCENT);
    rect(BOARD_X + 11, y + 3, BOARD_W - 22, h - 6, BACK);
}

static void draw_paused(void)
{
    dialog(240, 170);
    text_mid(BOARD_MID, 268, 5, ACCENT, "PAUSED");
    text_mid(BOARD_MID, 340, 2, TEXT, "P  RESUME");
    text_mid(BOARD_MID, 368, 2, TEXT, "Q  QUIT TO MENU");
}

static void draw_game_over(const App *a)
{
    char s[48];
    dialog(200, 280);
    text_mid(BOARD_MID, 230, 4, ACCENT, "GAME OVER");
    text_mid(BOARD_MID, 286, 2, DIM, "FINAL SCORE");
    snprintf(s, sizeof s, "%ld", a->game.score);
    text_mid(BOARD_MID, 310, 4, TEXT, s);
    if (!a->entering) {
        text_mid(BOARD_MID, 420, 2, TEXT, "PRESS ENTER");
        return;
    }
    text_mid(BOARD_MID, 366, 2, DIM, "ENTER YOUR INITIALS");
    size_t n = strlen(a->initials);
    for (size_t i = 0; i < 3; i++) {
        char letter[2] = {i < n ? a->initials[i] : '_', 0};
        text(BOARD_MID - 72 + (int)i * 51, 394, 6, i < n ? TEXT : ACCENT, letter);
    }
    if (n == 3)
        text_mid(BOARD_MID, 452, 2, ACCENT, "ENTER TO CONFIRM");
}

/* ---- menus ---- */

static void menu_item(int y, bool selected, const char *s)
{
    char line[48];
    snprintf(line, sizeof line, selected ? "> %s <" : "%s", s);
    text_mid(MID, y, 4, selected ? ACCENT : TEXT, line);
}

static void draw_menu(const App *a)
{
    static const char *ITEM[MENU_ITEMS] = {"START", "HIGH SCORES", "OPTIONS", "EXIT"};
    text_mid(MID, 120, 9, ACCENT, "BLOCK GAME");
    for (int i = 0; i < SHAPES; i++)
        block(MID - SHAPES * 18 + i * 36 + 2, 220, 32, i);
    for (int i = 0; i < MENU_ITEMS; i++)
        menu_item(330 + i * 56, a->menu_sel == i, ITEM[i]);
    text_mid(MID, 630, 2, DIM, "UP/DOWN  CHOOSE     ENTER  SELECT");
}

static void draw_scores(const App *a)
{
    text_mid(MID, 50, 6, ACCENT, "HIGH SCORES");
    text(80, 130, 2, DIM, "RANK");
    text(180, 130, 2, DIM, "NAME");
    text(420 - text_width("SCORE", 2), 130, 2, DIM, "SCORE");
    text(560 - text_width("LEVEL", 2), 130, 2, DIM, "LEVEL");
    for (int i = 0; i < MAX_SCORES; i++) {
        int y = 160 + i * 44;
        char s[32];
        bool used = i < a->scores.count;
        const Score *e = &a->scores.entry[i];
        SDL_Color c = !used ? DIM : i == a->highlight ? BACK : TEXT;
        if (i == a->highlight)
            rect(64, y - 8, 512, 37, ACCENT);
        snprintf(s, sizeof s, "%2d", i + 1);
        text(80, y, 3, c, s);
        text(180, y, 3, c, used ? e->initials : "---");
        if (used) {
            snprintf(s, sizeof s, "%ld", e->score);
            text(420 - text_width(s, 3), y, 3, c, s);
            snprintf(s, sizeof s, "%d", e->level);
            text(560 - text_width(s, 3), y, 3, c, s);
        }
    }
    text_mid(MID, 630, 2, DIM, "ENTER  BACK TO MENU");
}

static void draw_options(const App *a)
{
    static const char *NAME[OPT_ITEMS] = {"MUSIC", "MUSIC VOLUME", "SOUND EFFECTS", "STARTING LEVEL"};
    char value[OPT_ITEMS][8];
    snprintf(value[OPT_MUSIC], 8, "%s", a->music_on ? "ON" : "OFF");
    snprintf(value[OPT_VOLUME], 8, "%d", a->music_volume);
    snprintf(value[OPT_SFX], 8, "%s", a->sfx_on ? "ON" : "OFF");
    snprintf(value[OPT_LEVEL], 8, "%d", a->start_level);

    text_mid(MID, 90, 6, ACCENT, "OPTIONS");
    for (int i = 0; i < OPT_ITEMS; i++) {
        int y = 220 + i * 70;
        bool sel = a->opt_sel == i;
        SDL_Color c = sel ? ACCENT : TEXT;
        text(80, y, 3, c, NAME[i]);
        text_mid(490, y, 3, c, value[i]);
        if (sel) {
            text(420, y, 3, c, "<");
            text(546, y, 3, c, ">");
        }
    }
    text_mid(MID, 630, 2, DIM, "LEFT/RIGHT  CHANGE     ESC  BACK");
}

void render(SDL_Renderer *r, const App *a)
{
    R = r;
    rect(0, 0, VIEW_W, VIEW_H, BACK);
    switch (a->screen) {
    case SCREEN_MENU:      draw_menu(a); break;
    case SCREEN_SCORES:    draw_scores(a); break;
    case SCREEN_OPTIONS:   draw_options(a); break;
    case SCREEN_PLAYING:   draw_game(a); break;
    case SCREEN_PAUSED:    draw_game(a); draw_paused(); break;
    case SCREEN_GAME_OVER: draw_game(a); draw_game_over(a); break;
    }
}
