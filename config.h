// config.h
#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include "types.h"

void save_config(void);
void load_state(void);
void save_state(void);
void add_to_list(enum ListType list_type, enum SpotType spot_type, long id, time_t timestamp);
bool is_in_list(enum ListType list_type, enum SpotType spot_type, long id);
void clean_list(enum ListType list_type);
void log_worked(const generic_spot_t *spot);

#endif
