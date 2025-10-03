// fetch.c
#include "fetch.h"
#include "globals.h"
#include "types.h"
#include "pota.h"
#include "sota.h"
#include "utils.h"
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <gtk/gtk.h>
#include <unistd.h>

void *background_fetch(void *arg) {
    const char *pota_url = "https://api.pota.app/spot/activator";
    const char *sota_url = "https://api2.sota.org.uk/api/spots/50/all|all";

    while (keep_running) {
        fprintf(stderr, "background_fetch: Starting fetch cycle\n");
        pthread_mutex_lock(&spot_mutex);
        double lat = user_lat;
        double lon = user_lon;
        pthread_mutex_unlock(&spot_mutex);

        size_t num_pota = 0;
        pota_spot_t *pota_spots = pota_fetch_spots(pota_url, lat, lon, &num_pota);
        size_t num_sota = 0;
        sota_spot_t *sota_spots = sota_fetch_spots(sota_url, &num_sota);

        size_t total = num_pota + num_sota;
        generic_spot_t *new_spots = NULL;
        if (total > 0) {
            new_spots = malloc(total * sizeof(generic_spot_t));
            if (new_spots) {
                size_t idx = 0;
                for (size_t j = 0; j < num_pota; j++) {
                    new_spots[idx].type = POTA;
                    new_spots[idx].age = pota_spots[j].age;
                    new_spots[idx].id = pota_spots[j].spotId;
                    new_spots[idx].specific = malloc(sizeof(pota_spot_t));
                    if (new_spots[idx].specific) {
                        pota_spot_t *dest = (pota_spot_t *)new_spots[idx].specific;
                        *dest = pota_spots[j];
                        dest->activator = pota_spots[j].activator ? strdup(pota_spots[j].activator) : NULL;
                        dest->mode = pota_spots[j].mode ? strdup(pota_spots[j].mode) : NULL;
                        dest->reference = pota_spots[j].reference ? strdup(pota_spots[j].reference) : NULL;
                        dest->name = pota_spots[j].name ? strdup(pota_spots[j].name) : NULL;
                        idx++;
                    }
                }
                for (size_t j = 0; j < num_sota; j++) {
                    new_spots[idx].type = SOTA;
                    new_spots[idx].age = sota_spots[j].age;
                    new_spots[idx].id = sota_spots[j].id;
                    new_spots[idx].specific = malloc(sizeof(sota_spot_t));
                    if (new_spots[idx].specific) {
                        sota_spot_t *dest = (sota_spot_t *)new_spots[idx].specific;
                        *dest = sota_spots[j];
                        dest->callsign = sota_spots[j].callsign ? strdup(sota_spots[j].callsign) : NULL;
                        dest->associationCode = sota_spots[j].associationCode ? strdup(sota_spots[j].associationCode) : NULL;
                        dest->summitCode = sota_spots[j].summitCode ? strdup(sota_spots[j].summitCode) : NULL;
                        dest->activatorCallsign = sota_spots[j].activatorCallsign ? strdup(sota_spots[j].activatorCallsign) : NULL;
                        dest->mode = sota_spots[j].mode ? strdup(sota_spots[j].mode) : NULL;
                        dest->summitDetails = sota_spots[j].summitDetails ? strdup(sota_spots[j].summitDetails) : NULL;
                        idx++;
                    }
                }
                total = idx; // Adjust in case of malloc failures
                qsort(new_spots, total, sizeof(generic_spot_t), compare_generic_by_age);
            }
        }

        pthread_mutex_lock(&spot_mutex);
        generic_spot_t *old_spots = global_spots;
        size_t old_num = global_num_spots;
        global_spots = new_spots;
        global_num_spots = total;
        global_version++;
        next_refresh_time = time(NULL) + 60;
        fprintf(stderr, "background_fetch: Updated global_spots, version=%lu, num_spots=%zu, next_refresh_time=%ld\n",
                global_version, total, next_refresh_time);
        pthread_mutex_unlock(&spot_mutex);

        if (old_spots) {
            for (size_t j = 0; j < old_num; j++) {
                if (old_spots[j].type == POTA) {
                    pota_spot_t *p = (pota_spot_t *)old_spots[j].specific;
                    free(p->activator);
                    free(p->mode);
                    free(p->reference);
                    free(p->name);
                    free(p);
                } else {
                    sota_spot_t *s = (sota_spot_t *)old_spots[j].specific;
                    free(s->callsign);
                    free(s->associationCode);
                    free(s->summitCode);
                    free(s->activatorCallsign);
                    free(s->mode);
                    free(s->summitDetails);
                    free(s);
                }
            }
            free(old_spots);
        }

        pota_free_spots(pota_spots, num_pota);
        sota_free_spots(sota_spots, num_sota);

        g_idle_add((GSourceFunc)update_display, NULL);

        for (int i = 0; i < 60 && keep_running; i++) {
            sleep(1);
        }
    }
    fprintf(stderr, "background_fetch: Exiting\n");
    return NULL;
}
