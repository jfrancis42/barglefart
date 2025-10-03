// sota.h

#ifndef SOTA_H
#define SOTA_H

#include "types.h"

sota_spot_t *sota_fetch_spots(const char *url, size_t *num_spots);
void sota_free_spots(sota_spot_t *spots, size_t num_spots);
int sota_compare_spots_by_age(const void *a, const void *b);

#endif
