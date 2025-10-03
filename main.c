// main.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <float.h>
#include <curl/curl.h>
#include <json-c/json.h>
#include <pthread.h>
#include <gtk/gtk.h>
#include <glib.h>
#include <hamlib/rig.h>
#include <glob.h>

#include "types.h"
#include "globals.h"
#include "utils.h"
#include "fetch.h"
#include "ui.h"
#include "config.h"
#include "rig.h"

#ifndef FILPATHLEN
#define FILPATHLEN 100
#endif

gboolean save_state_periodic(gpointer user_data) {
    if (!keep_running) return FALSE;
    save_state();
    return TRUE;
}

void load_config() {
    char *home = getenv("HOME");
    if (!home) return;

    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/.spota", home);

    FILE *fp = fopen(filepath, "r");
    if (!fp) return;

    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *buffer = malloc(fsize + 1);
    if (!buffer) {
        fclose(fp);
        return;
    }

    fread(buffer, 1, fsize, fp);
    fclose(fp);
    buffer[fsize] = 0;

    json_object *root = json_tokener_parse(buffer);
    free(buffer);
    if (!root) return;

    json_object *lat_obj = json_object_object_get(root, "latitude");
    if (lat_obj) user_lat = json_object_get_double(lat_obj);

    json_object *lon_obj = json_object_object_get(root, "longitude");
    if (lon_obj) user_lon = json_object_get_double(lon_obj);

    json_object *max_age_obj = json_object_object_get(root, "max_age");
    if (max_age_obj) max_age = json_object_get_double(max_age_obj);

    json_object *pota_obj = json_object_object_get(root, "pota");
    if (pota_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(pota_check), json_object_get_boolean(pota_obj));

    json_object *sota_obj = json_object_object_get(root, "sota");
    if (sota_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(sota_check), json_object_get_boolean(sota_obj));

    json_object *cw_obj = json_object_object_get(root, "cw");
    if (cw_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cw_check), json_object_get_boolean(cw_obj));

    json_object *ssb_obj = json_object_object_get(root, "ssb");
    if (ssb_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ssb_check), json_object_get_boolean(ssb_obj));

    json_object *fm_obj = json_object_object_get(root, "fm");
    if (fm_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(fm_check), json_object_get_boolean(fm_obj));

    json_object *am_obj = json_object_object_get(root, "am");
    if (am_obj) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(am_check), json_object_get_boolean(am_obj));

    json_object *bands_obj = json_object_object_get(root, "bands");
    if (bands_obj) {
        for (size_t i = 0; i < num_bands; i++) {
            json_object *band_obj = json_object_object_get(bands_obj, bands[i].name);
            if (band_obj) {
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(bands[i].check), json_object_get_boolean(band_obj));
            }
        }
    }

    json_object *rig_model_obj = json_object_object_get(root, "rig_model");
    if (rig_model_obj) {
        rig_model_t model = json_object_get_int(rig_model_obj);
        GtkTreeModel *model_store = gtk_combo_box_get_model(GTK_COMBO_BOX(rig_model_combo));
        GtkTreeIter iter;
        gboolean valid = gtk_tree_model_get_iter_first(model_store, &iter);
        while (valid) {
            rig_model_t m;
            gtk_tree_model_get(model_store, &iter, 1, &m, -1);
            if (m == model) {
                gtk_combo_box_set_active_iter(GTK_COMBO_BOX(rig_model_combo), &iter);
                break;
            }
            valid = gtk_tree_model_iter_next(model_store, &iter);
        }
    }

    json_object *baud_obj = json_object_object_get(root, "baudrate");
    if (baud_obj) set_combo_box_text_active(GTK_COMBO_BOX_TEXT(rig_baudrate_combo), json_object_get_string(baud_obj));

    json_object *databits_obj = json_object_object_get(root, "databits");
    if (databits_obj) set_combo_box_text_active(GTK_COMBO_BOX_TEXT(rig_databits_combo), json_object_get_string(databits_obj));

    json_object *stopbits_obj = json_object_object_get(root, "stopbits");
    if (stopbits_obj) set_combo_box_text_active(GTK_COMBO_BOX_TEXT(rig_stopbits_combo), json_object_get_string(stopbits_obj));

    json_object *parity_obj = json_object_object_get(root, "parity");
    if (parity_obj) set_combo_box_text_active(GTK_COMBO_BOX_TEXT(rig_parity_combo), json_object_get_string(parity_obj));

    json_object *handshake_obj = json_object_object_get(root, "handshake");
    if (handshake_obj) set_combo_box_text_active(GTK_COMBO_BOX_TEXT(rig_handshake_combo), json_object_get_string(handshake_obj));

    json_object *port_obj = json_object_object_get(root, "port");
    if (port_obj) {
        const char *port = json_object_get_string(port_obj);
        gtk_entry_set_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(rig_port_combo))), port);
    }

    json_object_put(root);
}

int main(int argc, char *argv[]) {
  g_setenv("GTK_THEME", "Adwaita:dark", TRUE);
    gtk_init(&argc, &argv);
    curl_global_init(CURL_GLOBAL_ALL);
    rig_load_all_backends();

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "SOTA/POTA Chaser");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 5);

    spot_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(spot_grid), 5);
    gtk_grid_set_column_spacing(GTK_GRID(spot_grid), 10);
    gtk_box_pack_start(GTK_BOX(vbox), spot_grid, TRUE, TRUE, 0);

    GtkWidget *buttons_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(vbox), buttons_hbox, FALSE, FALSE, 0);
    gtk_widget_set_halign(buttons_hbox, GTK_ALIGN_CENTER);

    GtkWidget *prev_button = gtk_button_new_with_label("Previous");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(prev_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), prev_button, FALSE, FALSE, 0);
    g_signal_connect(prev_button, "clicked", G_CALLBACK(on_prev), NULL);

    GtkWidget *next_button = gtk_button_new_with_label("Next");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(next_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), next_button, FALSE, FALSE, 0);
    g_signal_connect(next_button, "clicked", G_CALLBACK(on_next), NULL);

    GtkWidget *unheard_button = gtk_button_new_with_label("Unheard");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(unheard_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), unheard_button, FALSE, FALSE, 0);
    g_signal_connect(unheard_button, "clicked", G_CALLBACK(on_unheard), NULL);

    GtkWidget *heard_button = gtk_button_new_with_label("Heard");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(heard_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), heard_button, FALSE, FALSE, 0);
    g_signal_connect(heard_button, "clicked", G_CALLBACK(on_heard), NULL);

    GtkWidget *worked_button = gtk_button_new_with_label("Worked");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(worked_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), worked_button, FALSE, FALSE, 0);
    g_signal_connect(worked_button, "clicked", G_CALLBACK(on_worked), NULL);

    GtkWidget *toggle_config_button = gtk_button_new_with_label("Toggle Config");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(toggle_config_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(buttons_hbox), toggle_config_button, FALSE, FALSE, 0);
    g_signal_connect(toggle_config_button, "clicked", G_CALLBACK(on_toggle_config), NULL);

    filters_frame = gtk_frame_new(NULL); // Initialize global filters_frame
    gtk_box_pack_start(GTK_BOX(vbox), filters_frame, FALSE, FALSE, 0);
    gtk_widget_set_hexpand(filters_frame, TRUE);

    GtkWidget *filters_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(filters_frame), filters_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(filters_vbox), 5);

    GtkWidget *location_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(filters_vbox), location_hbox, FALSE, FALSE, 0);

    GtkWidget *lat_label = gtk_label_new("Latitude:");
    apply_css_to_label(lat_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(location_hbox), lat_label, FALSE, FALSE, 0);
    lat_entry = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(lat_entry), 10);
    gtk_box_pack_start(GTK_BOX(location_hbox), lat_entry, FALSE, FALSE, 0);

    GtkWidget *lon_label = gtk_label_new("Longitude:");
    apply_css_to_label(lon_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(location_hbox), lon_label, FALSE, FALSE, 0);
    lon_entry = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(lon_entry), 10);
    gtk_box_pack_start(GTK_BOX(location_hbox), lon_entry, FALSE, FALSE, 0);

    GtkWidget *max_age_label = gtk_label_new("Max Age (s):");
    apply_css_to_label(max_age_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(location_hbox), max_age_label, FALSE, FALSE, 0);
    max_age_entry = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(max_age_entry), 10);
    gtk_box_pack_start(GTK_BOX(location_hbox), max_age_entry, FALSE, FALSE, 0);

    GtkWidget *types_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(filters_vbox), types_hbox, FALSE, FALSE, 0);

    pota_check = gtk_check_button_new_with_label("POTA");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(pota_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(pota_check), TRUE);
    gtk_box_pack_start(GTK_BOX(types_hbox), pota_check, FALSE, FALSE, 0);
    g_signal_connect(pota_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    sota_check = gtk_check_button_new_with_label("SOTA");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(sota_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(sota_check), TRUE);
    gtk_box_pack_start(GTK_BOX(types_hbox), sota_check, FALSE, FALSE, 0);
    g_signal_connect(sota_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    GtkWidget *modes_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(filters_vbox), modes_hbox, FALSE, FALSE, 0);

    cw_check = gtk_check_button_new_with_label("CW");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(cw_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cw_check), TRUE);
    gtk_box_pack_start(GTK_BOX(modes_hbox), cw_check, FALSE, FALSE, 0);
    g_signal_connect(cw_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    ssb_check = gtk_check_button_new_with_label("SSB");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(ssb_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ssb_check), TRUE);
    gtk_box_pack_start(GTK_BOX(modes_hbox), ssb_check, FALSE, FALSE, 0);
    g_signal_connect(ssb_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    fm_check = gtk_check_button_new_with_label("FM");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(fm_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(fm_check), TRUE);
    gtk_box_pack_start(GTK_BOX(modes_hbox), fm_check, FALSE, FALSE, 0);
    g_signal_connect(fm_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    am_check = gtk_check_button_new_with_label("AM");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(am_check)), "#FFFFFF"); // White
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(am_check), TRUE);
    gtk_box_pack_start(GTK_BOX(modes_hbox), am_check, FALSE, FALSE, 0);
    g_signal_connect(am_check, "toggled", G_CALLBACK(on_mode_toggled), NULL);

    GtkWidget *bands_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(filters_vbox), bands_hbox, FALSE, FALSE, 0);
    for (size_t i = 0; i < num_bands; i++) {
        bands[i].check = gtk_check_button_new_with_label(bands[i].name);
        apply_css_to_label(gtk_bin_get_child(GTK_BIN(bands[i].check)), "#FFFFFF"); // White
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(bands[i].check), TRUE);
        gtk_box_pack_start(GTK_BOX(bands_hbox), bands[i].check, FALSE, FALSE, 0);
        g_signal_connect(bands[i].check, "toggled", G_CALLBACK(on_mode_toggled), NULL);
    }

    rig_model_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
    rig_model_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(rig_model_store));
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(rig_model_combo), renderer, TRUE);
    gtk_cell_layout_set_attributes(GTK_CELL_LAYOUT(rig_model_combo), renderer, "text", 0, NULL);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_model_combo, FALSE, FALSE, 0);
    rig_list_foreach(add_rig, rig_model_store);
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_model_combo), 0);

    rig_baudrate_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo), "9600");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo), "19200");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo), "38400");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo), "115200");
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_baudrate_combo), 0);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_baudrate_combo, FALSE, FALSE, 0);

    rig_databits_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_databits_combo), "7");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_databits_combo), "8");
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_databits_combo), 1);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_databits_combo, FALSE, FALSE, 0);

    rig_stopbits_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_stopbits_combo), "1");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_stopbits_combo), "2");
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_stopbits_combo), 0);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_stopbits_combo, FALSE, FALSE, 0);

    rig_parity_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_parity_combo), "None");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_parity_combo), "Odd");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_parity_combo), "Even");
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_parity_combo), 0);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_parity_combo, FALSE, FALSE, 0);

    rig_handshake_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_handshake_combo), "None");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_handshake_combo), "XON/XOFF");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_handshake_combo), "Hardware");
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_handshake_combo), 0);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_handshake_combo, FALSE, FALSE, 0);

    rig_port_combo = gtk_combo_box_text_new_with_entry();
    int num_ports;
    char **ports = get_serial_ports(&num_ports);
    for (int i = 0; i < num_ports; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(rig_port_combo), ports[i]);
        free(ports[i]);
    }
    free(ports);
    gtk_combo_box_set_active(GTK_COMBO_BOX(rig_port_combo), 0);
    gtk_box_pack_start(GTK_BOX(filters_vbox), rig_port_combo, FALSE, FALSE, 0);

    load_state();
    load_config();

    char buf[100];
    snprintf(buf, sizeof(buf), "%.5f", user_lat);
    gtk_entry_set_text(GTK_ENTRY(lat_entry), buf);
    snprintf(buf, sizeof(buf), "%.5f", user_lon);
    gtk_entry_set_text(GTK_ENTRY(lon_entry), buf);
    snprintf(buf, sizeof(buf), "%.0f", max_age);
    gtk_entry_set_text(GTK_ENTRY(max_age_entry), buf);

    GtkWidget *update_button = gtk_button_new_with_label("Update");
    apply_css_to_label(gtk_bin_get_child(GTK_BIN(update_button)), "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(filters_vbox), update_button, FALSE, FALSE, 0);
    g_signal_connect(update_button, "clicked", G_CALLBACK(on_update_settings), NULL);

    GtkWidget *refresh_frame = gtk_frame_new(NULL);
    gtk_box_pack_start(GTK_BOX(vbox), refresh_frame, FALSE, FALSE, 0);
    GtkWidget *refresh_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_container_add(GTK_CONTAINER(refresh_frame), refresh_hbox);
    gtk_container_set_border_width(GTK_CONTAINER(refresh_hbox), 5);
    gtk_widget_set_hexpand(refresh_frame, TRUE);

    GtkWidget *refresh_name_label = gtk_label_new("Next refresh in:");
    apply_css_to_label(refresh_name_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(refresh_hbox), refresh_name_label, FALSE, FALSE, 0);
    refresh_label = gtk_label_new("60 seconds");
    gtk_label_set_justify(GTK_LABEL(refresh_label), GTK_JUSTIFY_LEFT);
    apply_css_to_label(refresh_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(refresh_hbox), refresh_label, FALSE, FALSE, 0);
    spot_counter_label = gtk_label_new("Spot 0 of 0");
    gtk_label_set_justify(GTK_LABEL(spot_counter_label), GTK_JUSTIFY_LEFT);
    apply_css_to_label(spot_counter_label, "#FFFFFF"); // White
    gtk_box_pack_start(GTK_BOX(refresh_hbox), spot_counter_label, FALSE, FALSE, 10);

    rig_set_debug(RIG_DEBUG_TRACE);
    // Remove or comment out this entire block:
    // rig_settings_t default_rig_settings = {
    //     .model = RIG_MODEL_DUMMY,
    //     .baudrate = 9600,
    //     .databits = 8,
    //     .stopbits = 1,
    //     .parity = RIG_PARITY_NONE,
    //     .handshake = RIG_HANDSHAKE_NONE,
    //     .port = "/dev/ttyUSB0"
    // };
    // reinitialize_rig(&default_rig_settings);

    // Replace it with this:
    rig_settings_t settings;
    get_rig_settings(&settings);
    reinitialize_rig(&settings);

    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key_press), NULL);
    g_signal_connect(window, "destroy", G_CALLBACK(on_destroy), NULL);

    pthread_t thread;
    pthread_create(&thread, NULL, background_fetch, NULL);

    pthread_mutex_lock(&spot_mutex);
    next_refresh_time = time(NULL) + 60;
    pthread_mutex_unlock(&spot_mutex);

    if (!g_timeout_add(1000, update_age, NULL)) {
        fprintf(stderr, "main: Failed to add update_age timeout\n");
    }
    if (!g_timeout_add(30000, save_state_periodic, NULL)) {
        fprintf(stderr, "main: Failed to add save_state_periodic timeout\n");
    }

    gtk_widget_show_all(window);
    gtk_widget_hide(filters_frame); // Hide config initially
    config_visible = false; // Set initial state to hidden
    update_display(); // Initial display update

    gtk_main();

    pthread_join(thread, NULL);
    pthread_mutex_destroy(&spot_mutex);

    return 0;
}
