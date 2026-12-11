/* Screens, menus and keyboard handling around the game. No SDL in here, so
 * the tests can drive it with simulated keys and time. */
#ifndef APP_H
#define APP_H

#include "game.h"
#include "scores.h"

typedef enum {
    SCREEN_MENU, SCREEN_PLAYING, SCREEN_PAUSED, SCREEN_GAME_OVER, SCREEN_SCORES, SCREEN_OPTIONS
} Screen;

typedef enum { MUSIC_NONE, MUSIC_MENU, MUSIC_GAME } Music;

/* Letter keys are 'A'..'Z'. */
enum {
    KEY_LEFT = 256, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_SPACE, KEY_ENTER, KEY_ESC, KEY_BACKSPACE
};

enum { MENU_START, MENU_SCORES, MENU_OPTIONS, MENU_EXIT, MENU_ITEMS };
enum { OPT_MUSIC, OPT_VOLUME, OPT_SFX, OPT_LEVEL, OPT_ITEMS };

typedef struct {
    Screen screen;
    Game game;
    Scores scores;
    const char *scores_path;
    uint32_t seed;

    int menu_sel, opt_sel;
    bool music_on, sfx_on;
    int music_volume;       /* 0-10 */
    int start_level;        /* 0-9 */

    /* Keys physically held now, on any screen, so they work again on resume. */
    bool held_left, held_right, held_down;
    int last_side;              /* -1 or +1: the sideways key pressed most recently */
    int repeat_dir, repeat_ms;  /* sideways auto-repeat: direction, time to next move */

    bool entering;          /* game over screen is asking for initials */
    char initials[4];
    int highlight;          /* row to highlight on the score screen, or -1 */
    bool quit;
} App;

void app_init(App *a, const char *scores_path, uint32_t seed);
void app_key(App *a, int key, bool down);  /* no OS key repeats, please */
void app_update(App *a, int ms);
Music app_music(const App *a);  /* what the current screen calls for */

#endif
