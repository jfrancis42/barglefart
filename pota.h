// pota.h

#ifndef POTA_H
#define POTA_H

#include "types.h"

pota_spot_t *pota_fetch_spots(const char *url, double user_lat, double user_lon, size_t *num_spots);
void pota_free_spots(pota_spot_t *spots, size_t num_spots);
int pota_compare_spots_by_age(const void *a, const void *b);

#endif
