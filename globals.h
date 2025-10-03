// globals.h
#ifndef GLOBALS_H
#define GLOBALS_H

#include <stddef.h>  // For size_t
#include <time.h>    // For time_t
#include <gtk/gtk.h> // For GtkWidget, GtkListStore
#include <pthread.h> // For pthread_mutex_t
#include <hamlib/rig.h> // For RIG
#include <stdbool.h> // For bool type
#include "types.h"

extern generic_spot_t *global_spots;
extern size_t global_num_spots;
extern pthread_mutex_t spot_mutex;
extern pthread_mutex_t rig_mutex;
extern unsigned long global_version;
extern volatile int keep_running;

extern double user_lat;
extern double user_lon;
extern double max_age;

extern RIG *global_rig;

extern size_t current_index;
extern double current_age;
extern long current_id;
extern long last_set_id;
extern unsigned long last_version;
extern time_t next_refresh_time;
extern GtkWidget *spot_grid;
extern GtkWidget *refresh_label;
extern GtkWidget *spot_counter_label; // Added for spot counter display
extern GtkWidget *lat_entry;
extern GtkWidget *lon_entry;
extern GtkWidget *max_age_entry;
extern GtkWidget *pota_check;
extern GtkWidget *sota_check;
extern GtkWidget *cw_check;
extern GtkWidget *ssb_check;
extern GtkWidget *fm_check;
extern GtkWidget *am_check;
extern GtkWidget *rig_model_combo;
extern GtkWidget *rig_baudrate_combo;
extern GtkWidget *rig_databits_combo;
extern GtkWidget *rig_stopbits_combo;
extern GtkWidget *rig_parity_combo;
extern GtkWidget *rig_handshake_combo;
extern GtkWidget *rig_port_combo;
extern GtkListStore *rig_model_store;
extern GtkWidget *filters_frame;

extern band_t bands[];
extern const size_t num_bands;

extern spot_record_t *unheard_list;
extern size_t unheard_count;
extern size_t unheard_size;

extern spot_record_t *heard_list;
extern size_t heard_count;
extern size_t heard_size;

extern spot_record_t *worked_list;
extern size_t worked_count;
extern size_t worked_size;

extern bool config_visible;

#endif
