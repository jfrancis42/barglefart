// ui.c
#include "ui.h"
#include "globals.h"
#include "types.h"
#include "utils.h"
#include "config.h"
#include "filter.h"
#include "rig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <float.h>
#include <pthread.h>
#include <gtk/gtk.h>
#include <glib.h>

#ifndef FILPATHLEN
#define FILPATHLEN 100
#endif

void apply_css_to_label(GtkWidget *label, const char *color) {
    static GtkCssProvider *provider = NULL;
    if (!provider) {
        provider = gtk_css_provider_new();
        g_object_ref(provider); // Keep provider alive for the application
    }
    char css[100];
    snprintf(css, sizeof(css), "label { color: %s; }", color);
    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    GtkStyleContext *context = gtk_widget_get_style_context(label);
    gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

static void add_field_row(GtkWidget *grid, int row, const char *label_text, const char *value_text) {
    GtkWidget *label = gtk_label_new(label_text);
    gtk_widget_set_halign(label, GTK_ALIGN_END);
    apply_css_to_label(label, "#FFFFFF"); // White
    gtk_grid_attach(GTK_GRID(grid), label, 0, row, 1, 1);
    GtkWidget *value = gtk_label_new(value_text);
    gtk_widget_set_halign(value, GTK_ALIGN_START);
    const char *color = "#FFFFFF"; // Default white
    if (global_spots && current_index < global_num_spots) {
        if (is_in_list(HEARD, global_spots[current_index].type, global_spots[current_index].id)) {
            color = "#FFFF00"; // Yellow
        } else if (is_in_list(WORKED, global_spots[current_index].type, global_spots[current_index].id)) {
            color = "#00FF00"; // Green
        }
    }
    apply_css_to_label(value, color);
    gtk_grid_attach(GTK_GRID(grid), value, 1, row, 1, 1);
}

gboolean update_label(gpointer user_data) {
    LabelUpdateData *data = (LabelUpdateData *)user_data;
    if (data && data->label && GTK_IS_LABEL(data->label)) {
        gtk_label_set_text(GTK_LABEL(data->label), data->text);
        g_free(data->text);
        g_free(data);
    }
    return FALSE;
}

void recalculate_distances(void) {
    pthread_mutex_lock(&spot_mutex);
    time_t now = time(NULL);
    for (size_t i = 0; i < global_num_spots; i++) {
        generic_spot_t *spot = &global_spots[i];
        if (spot->type == POTA) {
            pota_spot_t *p = (pota_spot_t *)spot->specific;
            spot->age = difftime(now, p->timestamp);
            calculate_bearing_distance(user_lat, user_lon, p->latitude, p->longitude, &p->distance, &p->bearing);
        } else {
            sota_spot_t *s = (sota_spot_t *)spot->specific;
            spot->age = difftime(now, s->timestamp);
            // SOTA doesn't have lat/lon, so skip distance calc or fetch if available
        }
    }
    pthread_mutex_unlock(&spot_mutex);
}

void on_update_settings(GtkWidget *widget, gpointer data) {
    save_config();
    reinitialize_rig(NULL);  // Reinit with current settings
}

void on_mode_toggled(GtkWidget *widget, gpointer data) {
    // Update mode filters if needed, but mainly save_config will handle
    save_config();
}

gboolean update_age(gpointer user_data) {
    if (!keep_running) return FALSE;
    pthread_mutex_lock(&spot_mutex);
    time_t now = time(NULL);
    if (next_refresh_time > 0 && now >= next_refresh_time) {
        // Trigger refresh via idle add or something, but for now just update age
        current_age += 1.0;
    }
    pthread_mutex_unlock(&spot_mutex);
    update_display();
    return TRUE;
}

void on_prev(GtkWidget *widget, gpointer data) {
    pthread_mutex_lock(&spot_mutex);
    if (current_index > 0) {
        current_index--;
    }
    pthread_mutex_unlock(&spot_mutex);
    update_display();
}

void on_next(GtkWidget *widget, gpointer data) {
    size_t valid_count;
    size_t valid_indices[1024];  // Assume max spots
    get_valid_spots(valid_indices, &valid_count);
    pthread_mutex_lock(&spot_mutex);
    if (current_index < valid_count - 1) {
        current_index++;
    }
    pthread_mutex_unlock(&spot_mutex);
    update_display();
}

gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    switch (event->keyval) {
        case GDK_KEY_Left:
            on_prev(NULL, NULL);
            return TRUE;
        case GDK_KEY_Right:
            on_next(NULL, NULL);
            return TRUE;
        case GDK_KEY_F1:
            on_toggle_config(NULL, NULL);
            return TRUE;
        default:
            return FALSE;
    }
}

void on_destroy(GtkWidget *widget, gpointer data) {
    keep_running = 0;
    cleanup_rig();
    save_state();
}

void on_unheard(GtkWidget *widget, gpointer data) {
    clean_list(UNHEARD);
    update_display();
}

void on_heard(GtkWidget *widget, gpointer data) {
    clean_list(HEARD);
    update_display();
}

void on_worked(GtkWidget *widget, gpointer data) {
    clean_list(WORKED);
    update_display();
}

void on_toggle_config(GtkWidget *widget, gpointer data) {
    config_visible = !config_visible;
    if (config_visible) {
        gtk_widget_show(filters_frame);
    } else {
        gtk_widget_hide(filters_frame);
    }
    save_config();  // Save visibility state if needed
}

void update_display(void) {
    size_t valid_count;
    size_t valid_indices[1024];  // Assume reasonable max
    get_valid_spots(valid_indices, &valid_count);

    char buf[256];
    snprintf(buf, sizeof(buf), "Spot %zu of %zu", current_index + 1, valid_count);
    LabelUpdateData *counter_data = g_new(LabelUpdateData, 1);
    counter_data->label = spot_counter_label;
    counter_data->text = strdup(buf);
    g_idle_add((GSourceFunc)update_label, counter_data);

    time_t now = time(NULL);
    int seconds_left = next_refresh_time > 0 ? (int)(next_refresh_time - now) : 0;
    if (seconds_left < 0) seconds_left = 0;
    snprintf(buf, sizeof(buf), "%d seconds", seconds_left);
    LabelUpdateData *refresh_data = g_new(LabelUpdateData, 1);
    refresh_data->label = refresh_label;
    refresh_data->text = strdup(buf);
    g_idle_add((GSourceFunc)update_label, refresh_data);

    if (valid_count == 0) {
        pthread_mutex_lock(&spot_mutex);
        gtk_container_foreach(GTK_CONTAINER(spot_grid), (GtkCallback)gtk_widget_destroy, NULL);
        add_field_row(spot_grid, 0, "Status", "No valid spots");
        pthread_mutex_unlock(&spot_mutex);
        return;
    }

    pthread_mutex_lock(&spot_mutex);
    current_index = current_index >= valid_count ? 0 : current_index;
    size_t spot_idx = valid_indices[current_index];
    generic_spot_t *spot = &global_spots[spot_idx];
    current_id = spot->id;
    current_age = spot->age;

    // Declare variables for rig setting (used in both branches)
    double freq = 0.0;
    const char *mode_str = NULL;

    char spot_buf[256];
    int row = 0;
    gtk_container_foreach(GTK_CONTAINER(spot_grid), (GtkCallback)gtk_widget_destroy, NULL);

    if (spot->type == POTA) {
        pota_spot_t *p = (pota_spot_t *)spot->specific;
        add_field_row(spot_grid, row++, "Type", "POTA");
        snprintf(spot_buf, sizeof(spot_buf), "%s", p->activator ? p->activator : "N/A");
        add_field_row(spot_grid, row++, "Activator", spot_buf);
        freq = (double)p->frequency;  // Cast long to double for rig_set_freq
        snprintf(spot_buf, sizeof(spot_buf), "%.3f MHz", freq / 1000000.0);
        add_field_row(spot_grid, row++, "Frequency", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s", p->mode ? p->mode : "N/A");
        add_field_row(spot_grid, row++, "Mode", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s", p->reference ? p->reference : "N/A");
        add_field_row(spot_grid, row++, "Reference", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s", p->name ? p->name : "N/A");
        add_field_row(spot_grid, row++, "Name", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%.1f miles", p->distance);
        add_field_row(spot_grid, row++, "Distance", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%.1f°", p->bearing);
        add_field_row(spot_grid, row++, "Bearing", spot_buf);
        mode_str = p->mode;
    } else {
        sota_spot_t *s = (sota_spot_t *)spot->specific;
        add_field_row(spot_grid, row++, "Type", "SOTA");
        snprintf(spot_buf, sizeof(spot_buf), "%s", s->activatorCallsign ? s->activatorCallsign : "N/A");
        add_field_row(spot_grid, row++, "Activator", spot_buf);
        freq = s->frequency;  // Already double
        snprintf(spot_buf, sizeof(spot_buf), "%.3f MHz", freq / 1000000.0);
        add_field_row(spot_grid, row++, "Frequency", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s", s->mode ? s->mode : "N/A");
        add_field_row(spot_grid, row++, "Mode", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s/%s", s->associationCode ? s->associationCode : "N/A",
                 s->summitCode ? s->summitCode : "N/A");
        add_field_row(spot_grid, row++, "Summit", spot_buf);
        snprintf(spot_buf, sizeof(spot_buf), "%s", s->summitDetails ? s->summitDetails : "N/A");
        add_field_row(spot_grid, row++, "Summit Details", spot_buf);
        mode_str = s->mode;
    }

    snprintf(spot_buf, sizeof(spot_buf), "%.0f seconds", current_age);
    add_field_row(spot_grid, row++, "Age", spot_buf);

    // Set rig only if this is a new spot (ID changed)
    if (current_id != last_set_id) {
        set_rig_frequency_and_mode(freq, mode_str);
        last_set_id = current_id;
        fprintf(stderr, "update_display: Set rig for new spot id=%ld (was %ld), age=%.0f, spot_counter=%s\n",
                current_id, last_set_id - current_id, current_age, buf);
    }

    pthread_mutex_unlock(&spot_mutex);
    gtk_widget_show_all(spot_grid);
    gtk_widget_queue_draw(spot_grid);
}
