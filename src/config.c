/* config.c - parse cfg.txt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "config.h"
#include "memory.h"

/* Returns the name prefix of a unit type, e.g. FU_MUL -> "MUL". */
const char *fu_type_name(FuType t)
{
    static const char *names[FU_TYPE_COUNT] = { "ADD", "SUB", "MUL", "DIV", "LD", "ST" };
    return names[t];
}

/* Strips leading and trailing white space in place; returns the first kept character. */
static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = '\0';
    return s;
}

/* Converts a string to lower case in place, so cfg keys are case-insensitive. */
static void lower(char *s) { for (; *s; s++) *s = (char)tolower((unsigned char)*s); }

/* Reads the "name = value" lines of cfg.txt into cfg. Parameters that do not appear keep the
 * default of 1 unit / 1 cycle; unknown names are ignored. Returns 0, or -1 if unreadable. */
int config_load(const char *path, Config *cfg)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); return -1; }

    skip_bom(f);
    memset(cfg, 0, sizeof *cfg);
    for (int t = 0; t < FU_TYPE_COUNT; t++) { cfg->nr_units[t] = 1; cfg->delay[t] = 1; }

    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;                    /* blank / malformed line */
        *eq = '\0';
        char *key = trim(line);
        char *val = trim(eq + 1);
        lower(key);

        if (strcmp(key, "trace_unit") == 0) {
            strncpy(cfg->trace_unit, val, sizeof cfg->trace_unit - 1);
            cfg->trace_unit[sizeof cfg->trace_unit - 1] = '\0';
            continue;
        }
        for (int t = 0; t < FU_TYPE_COUNT; t++) {
            char pre[8], k1[32], k2[32];
            strcpy(pre, fu_type_name((FuType)t));
            lower(pre);
            sprintf(k1, "%s_nr_units", pre);
            sprintf(k2, "%s_delay", pre);
            if (strcmp(key, k1) == 0) {
                int v = atoi(val);
                cfg->nr_units[t] = v < 0 ? 0 : v;
            } else if (strcmp(key, k2) == 0) {
                int v = atoi(val);
                cfg->delay[t] = v < 1 ? 1 : v;   /* a unit needs at least one execute cycle */
            }
        }
    }
    fclose(f);
    return 0;
}
