/* config.h - parameters read from cfg.txt (lines "name = value"). */
#ifndef CONFIG_H
#define CONFIG_H

typedef enum { FU_ADD = 0, FU_SUB, FU_MUL, FU_DIV, FU_LD, FU_ST, FU_TYPE_COUNT } FuType;

typedef struct {
    int nr_units[FU_TYPE_COUNT]; /* add_nr_units, sub_nr_units, ... */
    int delay[FU_TYPE_COUNT];    /* add_delay, sub_delay, ...       */
    char trace_unit[16];         /* e.g. "ADD0"                     */
} Config;

/* Prefix used in unit names and cfg keys: "ADD", "SUB", "MUL", "DIV", "LD", "ST".
 * Unit k of a type is called <PREFIX><k>, e.g. "ADD0", "LD1". */
const char *fu_type_name(FuType t);

/* Returns 0 on success, -1 if the file cannot be read. */
int config_load(const char *path, Config *cfg);

#endif
