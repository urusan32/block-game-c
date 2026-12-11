/* The top-10 list and its file. */
#ifndef SCORES_H
#define SCORES_H

#include <stdbool.h>

enum { MAX_SCORES = 10 };

typedef struct { char initials[4]; long score; int level; } Score;
typedef struct { Score entry[MAX_SCORES]; int count; } Scores;

void scores_load(Scores *s, const char *path);
bool scores_save(const Scores *s, const char *path);
int  scores_rank(const Scores *s, long score);  /* 0-based place, or -1 if not top 10 */
int  scores_add(Scores *s, const char *initials, long score, int level); /* returns rank */

#endif
