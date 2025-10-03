// globals.c
#include "types.h"
#include "globals.h"
#include <gtk/gtk.h>
#include <pthread.h>
#include <hamlib/rig.h>
#include <stdbool.h>

generic_spot_t *global_spots = NULL;
size_t global_num_spots = 0;
pthread_mutex_t spot_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t rig_mutex = PTHREAD_MUTEX_INITIALIZER;
unsigned long global_version = 0;
volatile int keep_running = 1;

double user_lat = 39.35534;
double user_lon = -104.67299;
double max_age = 900.0;

RIG *global_rig = NULL;

size_t current_index = 0;
double current_age = 0.0;
long current_id = 0;
long last_set_id = 0;
unsigned long last_version = 0;
time_t next_refresh_time = 0;
GtkWidget *spot_grid = NULL;
GtkWidget *refresh_label = NULL;
GtkWidget *spot_counter_label = NULL; // Added for spot counter display
GtkWidget *lat_entry = NULL;
GtkWidget *lon_entry = NULL;
GtkWidget *max_age_entry = NULL;
GtkWidget *pota_check = NULL;
GtkWidget *sota_check = NULL;
GtkWidget *cw_check = NULL;
GtkWidget *ssb_check = NULL;
GtkWidget *fm_check = NULL;
GtkWidget *am_check = NULL;
GtkWidget *rig_model_combo = NULL;
GtkWidget *rig_baudrate_combo = NULL;
GtkWidget *rig_databits_combo = NULL;
GtkWidget *rig_stopbits_combo = NULL;
GtkWidget *rig_parity_combo = NULL;
GtkWidget *rig_handshake_combo = NULL;
GtkWidget *rig_port_combo = NULL;
GtkListStore *rig_model_store = NULL;
GtkWidget *filters_frame = NULL;

band_t bands[] = {
    {"160m", 1800000, 2000000, NULL},
    {"80m", 3500000, 4000000, NULL},
    {"60m", 5332000, 5403000, NULL},
    {"40m", 7000000, 7300000, NULL},
    {"30m", 10100000, 10150000, NULL},
    {"20m", 14000000, 14350000, NULL},
    {"17m", 18068000, 18168000, NULL},
    {"15m", 21000000, 21450000, NULL},
    {"12m", 24890000, 24990000, NULL},
    {"10m", 28000000, 29700000, NULL},
    {"6m", 50000000, 54000000, NULL},
    {"2m", 144000000, 148000000, NULL},
    {"1.25m", 222000000, 225000000, NULL},
    {"70cm", 420000000, 450000000, NULL},
};

const size_t num_bands = sizeof(bands) / sizeof(band_t);

spot_record_t *unheard_list = NULL;
size_t unheard_count = 0;
size_t unheard_size = 0;

spot_record_t *heard_list = NULL;
size_t heard_count = 0;
size_t heard_size = 0;

spot_record_t *worked_list = NULL;
size_t worked_count = 0;
size_t worked_size = 0;

bool config_visible = false; // Default hidden
