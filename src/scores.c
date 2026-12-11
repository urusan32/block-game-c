#include "scores.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int scores_rank(const Scores *s, long score)
{
    int rank = 0;
    while (rank < s->count && s->entry[rank].score >= score)
        rank++;
    return rank < MAX_SCORES ? rank : -1;
}

int scores_add(Scores *s, const char *initials, long score, int level)
{
    int rank = scores_rank(s, score);
    if (rank < 0)
        return -1;
    if (s->count < MAX_SCORES)
        s->count++;
    memmove(&s->entry[rank + 1], &s->entry[rank],
            (size_t)(s->count - rank - 1) * sizeof *s->entry);
    Score *e = &s->entry[rank];
    memcpy(e->initials, initials, 3);
    e->initials[3] = '\0';
    e->score = score;
    e->level = level;
    return rank;
}

static bool parse_number(const char **p, long max, long *out)
{
    if (**p < '0' || **p > '9')
        return false;
    char *end;
    errno = 0;
    *out = strtol(*p, &end, 10);
    *p = end;
    return errno == 0 && *out <= max;
}

static bool parse_line(const char *line, Score *e)
{
    long level;
    for (int i = 0; i < 3; i++) {
        if (line[i] < 'A' || line[i] > 'Z')
            return false;
        e->initials[i] = line[i];
    }
    e->initials[3] = '\0';
    const char *p = line + 3;
    if (*p++ != ' ' || !parse_number(&p, LONG_MAX, &e->score))
        return false;
    if (*p++ != ' ' || !parse_number(&p, INT_MAX, &level))
        return false;
    e->level = (int)level;
    return p[strspn(p, " \t\r\n")] == '\0';
}

void scores_load(Scores *s, const char *path)
{
    char line[256];
    s->count = 0;
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        Score e;
        if (!strchr(line, '\n') && strlen(line) == sizeof line - 1) {
            int c;  /* far too long to be valid: skip all of it */
            while ((c = fgetc(f)) != EOF && c != '\n') {}
            continue;
        }
        if (parse_line(line, &e))
            scores_add(s, e.initials, e.score, e.level);
    }
    fclose(f);
}

/* Written to a temporary file first, so a failed write can't lose the old list. */
bool scores_save(const Scores *s, const char *path)
{
    char tmp[4096];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp)
        return false;
    FILE *f = fopen(tmp, "w");
    if (!f)
        return false;
    for (int i = 0; i < s->count; i++)
        fprintf(f, "%s %ld %d\n", s->entry[i].initials, s->entry[i].score, s->entry[i].level);
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    if (!ok || rename(tmp, path) != 0) {
        remove(tmp);
        return false;
    }
    return true;
}
