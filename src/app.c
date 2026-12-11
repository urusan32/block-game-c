#include "app.h"

#include <stdio.h>
#include <string.h>

enum { REPEAT_DELAY_MS = 170, REPEAT_MS = 50 };

void app_init(App *a, const char *scores_path, uint32_t seed)
{
    memset(a, 0, sizeof *a);
    a->scores_path = scores_path;
    a->seed = seed;
    a->music_on = a->sfx_on = true;
    a->music_volume = 6;
    a->highlight = -1;
    scores_load(&a->scores, scores_path);
}

Music app_music(const App *a)
{
    if (!a->music_on)
        return MUSIC_NONE;
    switch (a->screen) {
    case SCREEN_PLAYING:   return MUSIC_GAME;
    case SCREEN_PAUSED:
    case SCREEN_GAME_OVER: return MUSIC_NONE;
    default:               return MUSIC_MENU;
    }
}

/* Stops what held keys are doing to the game; the keys themselves stay held. */
static void release_keys(App *a)
{
    a->repeat_dir = 0;
    a->game.soft_drop = false;
}

/* Keys still held when the game resumes take effect again, as if just pressed,
 * but without the immediate sideways step. */
static void resume_keys(App *a)
{
    bool last = a->last_side < 0 ? a->held_left : a->held_right;
    bool other = a->last_side < 0 ? a->held_right : a->held_left;
    a->repeat_dir = last ? a->last_side : other ? -a->last_side : 0;
    a->repeat_ms = REPEAT_DELAY_MS;
    a->game.soft_drop = a->held_down;
}

static void track_key(App *a, int key, bool down)
{
    if (key == KEY_LEFT || key == KEY_RIGHT) {
        int dir = key == KEY_LEFT ? -1 : 1;
        *(dir < 0 ? &a->held_left : &a->held_right) = down;
        if (down)
            a->last_side = dir;
    } else if (key == KEY_DOWN) {
        a->held_down = down;
    }
}

static void start_game(App *a)
{
    a->seed = a->seed * 1664525u + 1013904223u;
    game_start(&a->game, a->start_level, a->seed);
    release_keys(a);
    a->screen = SCREEN_PLAYING;
}

static void show_menu(App *a)
{
    a->screen = SCREEN_MENU;
    a->menu_sel = MENU_START;
}

static void show_scores(App *a, int highlight)
{
    a->screen = SCREEN_SCORES;
    a->highlight = highlight;
}

static void check_game_over(App *a)
{
    if (a->screen != SCREEN_PLAYING || !a->game.over)
        return;
    release_keys(a);
    a->screen = SCREEN_GAME_OVER;
    a->entering = scores_rank(&a->scores, a->game.score) >= 0;
    a->initials[0] = '\0';
}

/* ---- keys, by screen ---- */

static void sideways_key(App *a, int dir, bool down)
{
    if (down) {
        game_move(&a->game, dir);
        a->repeat_dir = dir;
        a->repeat_ms = REPEAT_DELAY_MS;
    } else if (a->repeat_dir == dir) {
        /* if the opposite key is still held, it takes over */
        bool other = dir < 0 ? a->held_right : a->held_left;
        a->repeat_dir = other ? -dir : 0;
        a->repeat_ms = REPEAT_DELAY_MS;
    }
}

static void playing_key(App *a, int key, bool down)
{
    Game *g = &a->game;
    switch (key) {
    case KEY_LEFT:  sideways_key(a, -1, down); return;
    case KEY_RIGHT: sideways_key(a, +1, down); return;
    case KEY_DOWN:  g->soft_drop = down; return;
    }
    if (!down)
        return;
    switch (key) {
    case KEY_SPACE: game_hard_drop(g); break;
    case 'Z':       game_rotate(g, -1); break;
    case 'X':
    case KEY_UP:    game_rotate(g, +1); break;
    case 'P':
    case KEY_ESC:
        release_keys(a);
        a->screen = SCREEN_PAUSED;
        break;
    }
}

static int moved_selection(int sel, int key, int count)
{
    if (key == KEY_UP)   return (sel + count - 1) % count;
    if (key == KEY_DOWN) return (sel + 1) % count;
    return sel;
}

static void menu_key(App *a, int key)
{
    a->menu_sel = moved_selection(a->menu_sel, key, MENU_ITEMS);
    if (key != KEY_ENTER)
        return;
    switch (a->menu_sel) {
    case MENU_START:   start_game(a); break;
    case MENU_SCORES:  show_scores(a, -1); break;
    case MENU_OPTIONS: a->screen = SCREEN_OPTIONS; a->opt_sel = 0; break;
    case MENU_EXIT:    a->quit = true; break;
    }
}

static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static void options_key(App *a, int key)
{
    if (key == KEY_ESC) {
        a->screen = SCREEN_MENU;
        return;
    }
    a->opt_sel = moved_selection(a->opt_sel, key, OPT_ITEMS);
    int d = key == KEY_LEFT ? -1 : key == KEY_RIGHT ? 1 : 0;
    bool toggle = d || key == KEY_ENTER;
    switch (a->opt_sel) {
    case OPT_MUSIC:  a->music_on ^= toggle; break;
    case OPT_VOLUME: a->music_volume = clamp(a->music_volume + d, 0, 10); break;
    case OPT_SFX:    a->sfx_on ^= toggle; break;
    case OPT_LEVEL:  a->start_level = clamp(a->start_level + d, 0, 9); break;
    }
}

static void game_over_key(App *a, int key)
{
    if (!a->entering) {
        if (key == KEY_ENTER || key == KEY_ESC)
            show_menu(a);
        return;
    }
    size_t n = strlen(a->initials);
    if (key >= 'A' && key <= 'Z' && n < 3) {
        a->initials[n] = (char)key;
        a->initials[n + 1] = '\0';
    } else if (key == KEY_BACKSPACE && n > 0) {
        a->initials[n - 1] = '\0';
    } else if (key == KEY_ENTER && n == 3) {
        int rank = scores_add(&a->scores, a->initials, a->game.score, a->game.level);
        if (!scores_save(&a->scores, a->scores_path))
            fprintf(stderr, "block-game: could not save %s\n", a->scores_path);
        a->entering = false;
        show_scores(a, rank);
    }
}

void app_key(App *a, int key, bool down)
{
    track_key(a, key, down);
    if (a->screen == SCREEN_PLAYING) {
        playing_key(a, key, down);
        check_game_over(a);
        return;
    }
    if (!down)
        return;
    switch (a->screen) {
    case SCREEN_MENU:      menu_key(a, key); break;
    case SCREEN_OPTIONS:   options_key(a, key); break;
    case SCREEN_GAME_OVER: game_over_key(a, key); break;
    case SCREEN_SCORES:
        if (key == KEY_ENTER || key == KEY_ESC)
            show_menu(a);
        break;
    case SCREEN_PAUSED:
        if (key == KEY_ESC || key == 'P') {
            a->screen = SCREEN_PLAYING;
            resume_keys(a);
        } else if (key == 'Q')
            show_menu(a);
        break;
    default: break;
    }
}

void app_update(App *a, int ms)
{
    check_game_over(a);
    for (; ms > 0 && a->screen == SCREEN_PLAYING; ms--) {
        if (a->repeat_dir && --a->repeat_ms <= 0) {
            game_move(&a->game, a->repeat_dir);
            a->repeat_ms = REPEAT_MS;
        }
        game_step_ms(&a->game);
        check_game_over(a);
    }
}
