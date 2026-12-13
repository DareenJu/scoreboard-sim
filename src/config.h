/* config.h - parameters read from cfg.txt (lines "name = value"). */
#ifndef CONFIG_H
#define CONFIG_H

typedef enum { FU_ADD = 0, FU_SUB, FU_MUL, FU_DIV, FU_LD, FU_ST, FU_TYPE_COUNT } FuType;

typedef struct {
    int nr_units[FU_TYPE_COUNT]; /* add_nr_units, sub_nr_units, ... */
    int delay[FU_TYPE_COUNT];    /* add_delay, sub_delay, ...       */
    char trace_unit[16];         /* e.g. "ADD0"                     */
} Config;

/* Returns 0 on success. */
int config_load(const char *path, Config *cfg);

#endif
