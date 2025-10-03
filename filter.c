// filter.c
#include "filter.h"
#include "globals.h"
#include "types.h"
#include "config.h"
#include <string.h>
#include <gtk/gtk.h>
#include <stdbool.h>

void get_valid_spots(size_t *valid_indices, size_t *valid_count) {
    *valid_count = 0;
    gboolean pota_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(pota_check));
    gboolean sota_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(sota_check));
    gboolean cw_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(cw_check));
    gboolean ssb_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ssb_check));
    gboolean fm_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(fm_check));
    gboolean am_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(am_check));

    gboolean checked_bands[num_bands];
    for (size_t i = 0; i < num_bands; i++) {
        checked_bands[i] = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(bands[i].check));
    }

    //    fprintf(stderr, "get_valid_spots: Checking %zu spots\n", global_num_spots);
    for (size_t i = 0; i < global_num_spots; i++) {
        if (is_in_list(UNHEARD, global_spots[i].type, global_spots[i].id)) {
	  //            fprintf(stderr, "Spot %zu skipped: in unheard list\n", i);
            continue;
        }

        int type_match = 0;
        if (global_spots[i].type == POTA && pota_enabled) type_match = 1;
        else if (global_spots[i].type == SOTA && sota_enabled) type_match = 1;
        if (!type_match) {
	  //            fprintf(stderr, "Spot %zu skipped: type mismatch (POTA=%d, SOTA=%d)\n", i, pota_enabled, sota_enabled);
            continue;
        }

        int mode_match = 0;
        const char *mode = global_spots[i].type == POTA ?
            ((pota_spot_t *)global_spots[i].specific)->mode :
            ((sota_spot_t *)global_spots[i].specific)->mode;
        if (mode) {
            if (cw_enabled && strcasecmp(mode, "CW") == 0) mode_match = 1;
            else if (ssb_enabled && (strcasecmp(mode, "SSB") == 0 || strcasecmp(mode, "USB") == 0 || strcasecmp(mode, "LSB") == 0)) mode_match = 1;
            else if (fm_enabled && strcasecmp(mode, "FM") == 0) mode_match = 1;
            else if (am_enabled && strcasecmp(mode, "AM") == 0) mode_match = 1;
        }
        if (!mode_match) {
	  //            fprintf(stderr, "Spot %zu skipped: mode mismatch (mode=%s)\n", i, mode ? mode : "N/A");
            continue;
        }

        int band_match = 0;
        double freq = global_spots[i].type == POTA ?
            (double)((pota_spot_t *)global_spots[i].specific)->frequency :
            ((sota_spot_t *)global_spots[i].specific)->frequency;
        for (size_t j = 0; j < num_bands; j++) {
            if (checked_bands[j] && freq >= bands[j].low && freq <= bands[j].high) {
                band_match = 1;
                break;
            }
        }
        if (!band_match) {
	  //            fprintf(stderr, "Spot %zu skipped: band mismatch (freq=%.0f)\n", i, freq);
            continue;
        }

        int age_match = (global_spots[i].age <= max_age);
        if (!age_match) {
	  //            fprintf(stderr, "Spot %zu skipped: age too old (age=%.0f, max_age=%.0f)\n", i, global_spots[i].age, max_age);
            continue;
        }

        valid_indices[(*valid_count)++] = i;
	//        fprintf(stderr, "Spot %zu added to valid_indices (index=%zu)\n", i, *valid_count - 1);
    }
    //    fprintf(stderr, "get_valid_spots: Found %zu valid spots\n", *valid_count);
}
