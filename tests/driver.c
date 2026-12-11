/* Headless game for the tests. Reads one command per line on stdin and, after
 * each, prints the whole state as one line of JSON.
 *
 *   press KEY | hold KEY | release KEY | wait MS | state
 *   board ROW CELLS     set one row ('.' = empty, '#' = filled)
 *   spawn SHAPE         replace the falling piece
 *   score N | lines N   (lines also sets the level)
 */
#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char LETTERS[] = "IOTSZJL";

static int key_code(const char *s)
{
    static const char *NAMES[] = {"Left", "Right", "Up", "Down", "Space", "Enter", "Esc", "Backspace"};
    if (strlen(s) == 1 && *s >= 'A' && *s <= 'Z')
        return *s;
    for (int i = 0; i < 8; i++)
        if (!strcmp(s, NAMES[i]))
            return KEY_LEFT + i;
    fprintf(stderr, "driver: bad key %s\n", s);
    exit(2);
}

static void bad_command(const char *line)
{
    fprintf(stderr, "driver: bad command %s", line);
    exit(2);
}

static void print_state(App *a)
{
    static const char *SCREENS[] = {"menu", "playing", "paused", "game over", "high scores", "options"};
    static const char *MUSIC[] = {"none", "menu", "game"};
    static const char *EVENTS[] = {"move", "rotate", "lock", "clear", "clear4", "levelup", "gameover"};
    static const char *MENU[] = {"Start", "High Scores", "Options", "Exit"};
    Game *g = &a->game;
    Cell c[4];

    game_piece_cells(g, c);
    printf("{\"screen\":\"%s\",\"menu\":\"%s\",\"music\":\"%s\",\"quit\":%d",
           SCREENS[a->screen], MENU[a->menu_sel], MUSIC[app_music(a)], a->quit);
    printf(",\"options\":[\"%s\",\"%d\",\"%s\",\"%d\"]", a->music_on ? "on" : "off",
           a->music_volume, a->sfx_on ? "on" : "off", a->start_level);
    printf(",\"shape\":\"%c\",\"next\":\"%c\",\"score\":%ld,\"lines\":%d,\"level\":%d,\"interval\":%d",
           LETTERS[g->shape], LETTERS[g->next], g->score, g->lines, g->level, game_interval_ms(g));
    printf(",\"piece\":[[%d,%d],[%d,%d],[%d,%d],[%d,%d]],\"board\":[", c[0].row, c[0].col,
           c[1].row, c[1].col, c[2].row, c[2].col, c[3].row, c[3].col);
    for (int r = 0; r < ROWS; r++) {
        printf("%s\"", r ? "," : "");
        for (int i = 0; i < COLS; i++)
            putchar(g->board[r][i] ? '#' : '.');
        putchar('"');
    }
    printf("],\"entering\":%d,\"initials\":\"%s\",\"highlight\":%d,\"scores\":[",
           a->entering, a->initials, a->highlight);
    for (int i = 0; i < a->scores.count; i++)
        printf("%s\"%s %ld %d\"", i ? "," : "", a->scores.entry[i].initials,
               a->scores.entry[i].score, a->scores.entry[i].level);
    printf("],\"events\":[");
    for (int i = 0, n = 0; i < 7; i++)
        if (g->events >> i & 1)
            printf("%s\"%s\"", n++ ? "," : "", EVENTS[i]);
    puts("]}");
    fflush(stdout);
    g->events = 0;
}

int main(int argc, char **argv)
{
    static App app;
    char line[256];
    if (argc != 3) {
        fprintf(stderr, "usage: driver SCORES_PATH SEED\n");
        return 2;
    }
    app_init(&app, argv[1], (uint32_t)strtoul(argv[2], NULL, 10));
    while (fgets(line, sizeof line, stdin)) {
        char cmd[16] = "", x[32] = "", y[32] = "";
        sscanf(line, "%15s %31s %31s", cmd, x, y);
        if (!strcmp(cmd, "press")) {
            app_key(&app, key_code(x), true);
            app_key(&app, key_code(x), false);
        } else if (!strcmp(cmd, "hold")) {
            app_key(&app, key_code(x), true);
        } else if (!strcmp(cmd, "release")) {
            app_key(&app, key_code(x), false);
        } else if (!strcmp(cmd, "wait")) {
            app_update(&app, atoi(x));
        } else if (!strcmp(cmd, "board")) {
            char *end;
            long row = strtol(x, &end, 10);
            if (end == x || *end || row < 0 || row >= ROWS || strlen(y) != COLS || strspn(y, ".#") != COLS)
                bad_command(line);
            for (int c = 0; c < COLS; c++)
                app.game.board[row][c] = y[c] == '#' ? 1 : 0;
        } else if (!strcmp(cmd, "spawn")) {
            const char *shape = strchr(LETTERS, *x);
            if (strlen(x) != 1 || !shape)
                bad_command(line);
            game_spawn(&app.game, (int)(shape - LETTERS));
            app_update(&app, 0);
        } else if (!strcmp(cmd, "score")) {
            app.game.score = atol(x);
        } else if (!strcmp(cmd, "lines")) {
            app.game.lines = atoi(x);
            app.game.level = app.game.start_level + app.game.lines / 10;
        } else if (strcmp(cmd, "state") != 0) {
            bad_command(line);
        }
        print_state(&app);
    }
    return 0;
}
