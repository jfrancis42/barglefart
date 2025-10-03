// config.c
#include "config.h"
#include "globals.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <json-c/json.h>
#include <gtk/gtk.h>
#include <time.h>
#include <stdbool.h>

void save_config() {
    json_object *root = json_object_new_object();

    // Save location
    json_object_object_add(root, "latitude", json_object_new_double(user_lat));
    json_object_object_add(root, "longitude", json_object_new_double(user_lon));
    json_object_object_add(root, "max_age", json_object_new_double(max_age));

    // Save spot types
    json_object_object_add(root, "pota", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(pota_check))));
    json_object_object_add(root, "sota", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(sota_check))));

    // Save modes
    json_object_object_add(root, "cw", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(cw_check))));
    json_object_object_add(root, "ssb", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ssb_check))));
    json_object_object_add(root, "fm", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(fm_check))));
    json_object_object_add(root, "am", json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(am_check))));

    // Save bands as an object with band names as keys
    json_object *bands_obj = json_object_new_object();
    for (size_t i = 0; i < num_bands; i++) {
        json_object_object_add(bands_obj, bands[i].name,
                              json_object_new_boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(bands[i].check))));
    }
    json_object_object_add(root, "bands", bands_obj);

    // Save rig model
    GtkTreeIter iter;
    rig_model_t rig_model = 0;
    if (gtk_combo_box_get_active_iter(GTK_COMBO_BOX(rig_model_combo), &iter)) {
        GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(rig_model_combo));
        gtk_tree_model_get(model, &iter, 1, &rig_model, -1);
    }
    json_object_object_add(root, "rig_model", json_object_new_int(rig_model));

    // Save baudrate
    const char *baud_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo));
    json_object_object_add(root, "baudrate", json_object_new_string(baud_text ? baud_text : "9600"));

    // Save databits
    const char *databits_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_databits_combo));
    json_object_object_add(root, "databits", json_object_new_string(databits_text ? databits_text : "8"));

    // Save stopbits
    const char *stopbits_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_stopbits_combo));
    json_object_object_add(root, "stopbits", json_object_new_string(stopbits_text ? stopbits_text : "1"));

    // Save parity
    const char *parity_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_parity_combo));
    json_object_object_add(root, "parity", json_object_new_string(parity_text ? parity_text : "None"));

    // Save handshake
    const char *handshake_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_handshake_combo));
    json_object_object_add(root, "handshake", json_object_new_string(handshake_text ? handshake_text : "None"));

    // Save port
    const char *port_text = gtk_entry_get_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(rig_port_combo))));
    json_object_object_add(root, "port", json_object_new_string(port_text ? port_text : "/dev/ttyUSB0"));

    // Write to file
    char *home = getenv("HOME");
    if (!home) {
        json_object_put(root);
        return;
    }

    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/.spota", home);

    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        json_object_put(root);
        return;
    }

    fprintf(fp, "%s", json_object_to_json_string_ext(root, JSON_C_TO_STRING_PRETTY));
    fclose(fp);
    json_object_put(root);
}

void add_to_list(enum ListType list_type, enum SpotType spot_type, long id, time_t timestamp) {
    spot_record_t **list;
    size_t *count, *size;
    if (list_type == UNHEARD) {
        list = &unheard_list;
        count = &unheard_count;
        size = &unheard_size;
    } else if (list_type == HEARD) {
        list = &heard_list;
        count = &heard_count;
        size = &heard_size;
    } else {
        list = &worked_list;
        count = &worked_count;
        size = &worked_size;
    }
    if (*count >= *size) {
        size_t new_size = *size ? *size * 2 : 10;
        spot_record_t *new_list = realloc(*list, new_size * sizeof(spot_record_t));
        if (!new_list) return;
        *list = new_list;
        *size = new_size;
    }
    (*list)[*count].type = spot_type;
    (*list)[*count].id = id;
    (*list)[*count].timestamp = timestamp;
    (*count)++;
}

void clean_list(enum ListType list_type) {
    spot_record_t *list;
    size_t *count;
    if (list_type == UNHEARD) {
        list = unheard_list;
        count = &unheard_count;
    } else if (list_type == HEARD) {
        list = heard_list;
        count = &heard_count;
    } else {
        list = worked_list;
        count = &worked_count;
    }
    time_t now = time(NULL);
    size_t k = 0;
    while (k < *count) {
        if (now - list[k].timestamp > 86400) { // 24 hours
            memmove(&list[k], &list[k + 1], (*count - k - 1) * sizeof(spot_record_t));
            (*count)--;
        } else {
            k++;
        }
    }
}

bool is_in_list(enum ListType list_type, enum SpotType spot_type, long id) {
    clean_list(list_type);
    spot_record_t *list;
    size_t count;
    if (list_type == UNHEARD) {
        list = unheard_list;
        count = unheard_count;
    } else if (list_type == HEARD) {
        list = heard_list;
        count = heard_count;
    } else {
        list = worked_list;
        count = worked_count;
    }
    for (size_t k = 0; k < count; k++) {
        if (list[k].type == spot_type && list[k].id == id) return true;
    }
    return false;
}

void save_state() {
    clean_list(UNHEARD);
    clean_list(HEARD);
    clean_list(WORKED);
    json_object *root = json_object_new_object();
    json_object *unheard_arr = json_object_new_array();
    for (size_t i = 0; i < unheard_count; i++) {
        json_object *o = json_object_new_object();
        json_object_object_add(o, "type", json_object_new_int(unheard_list[i].type));
        json_object_object_add(o, "id", json_object_new_int64(unheard_list[i].id));
        json_object_object_add(o, "timestamp", json_object_new_int64(unheard_list[i].timestamp));
        json_object_array_add(unheard_arr, o);
    }
    json_object_object_add(root, "unheard", unheard_arr);
    json_object *heard_arr = json_object_new_array();
    for (size_t i = 0; i < heard_count; i++) {
        json_object *o = json_object_new_object();
        json_object_object_add(o, "type", json_object_new_int(heard_list[i].type));
        json_object_object_add(o, "id", json_object_new_int64(heard_list[i].id));
        json_object_object_add(o, "timestamp", json_object_new_int64(heard_list[i].timestamp));
        json_object_array_add(heard_arr, o);
    }
    json_object_object_add(root, "heard", heard_arr);
    json_object *worked_arr = json_object_new_array();
    for (size_t i = 0; i < worked_count; i++) {
        json_object *o = json_object_new_object();
        json_object_object_add(o, "type", json_object_new_int(worked_list[i].type));
        json_object_object_add(o, "id", json_object_new_int64(worked_list[i].id));
        json_object_object_add(o, "timestamp", json_object_new_int64(worked_list[i].timestamp));
        json_object_array_add(worked_arr, o);
    }
    json_object_object_add(root, "worked", worked_arr);
    char *home = getenv("HOME");
    if (!home) {
        json_object_put(root);
        return;
    }
    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/.spota.state", home);
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        json_object_put(root);
        return;
    }
    fprintf(fp, "%s", json_object_to_json_string_ext(root, JSON_C_TO_STRING_PRETTY));
    fclose(fp);
    json_object_put(root);
}

void load_state() {
    char *home = getenv("HOME");
    if (!home) return;
    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/.spota.state", home);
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

    json_object *unheard_arr = json_object_object_get(root, "unheard");
    if (unheard_arr && json_object_is_type(unheard_arr, json_type_array)) {
        size_t len = json_object_array_length(unheard_arr);
        for (size_t i = 0; i < len; i++) {
            json_object *o = json_object_array_get_idx(unheard_arr, i);
            enum SpotType type = json_object_get_int(json_object_object_get(o, "type"));
            long id = json_object_get_int64(json_object_object_get(o, "id"));
            time_t timestamp = json_object_get_int64(json_object_object_get(o, "timestamp"));
            add_to_list(UNHEARD, type, id, timestamp);
        }
    }
    json_object *heard_arr = json_object_object_get(root, "heard");
    if (heard_arr && json_object_is_type(heard_arr, json_type_array)) {
        size_t len = json_object_array_length(heard_arr);
        for (size_t i = 0; i < len; i++) {
            json_object *o = json_object_array_get_idx(heard_arr, i);
            enum SpotType type = json_object_get_int(json_object_object_get(o, "type"));
            long id = json_object_get_int64(json_object_object_get(o, "id"));
            time_t timestamp = json_object_get_int64(json_object_object_get(o, "timestamp"));
            add_to_list(HEARD, type, id, timestamp);
        }
    }
    json_object *worked_arr = json_object_object_get(root, "worked");
    if (worked_arr && json_object_is_type(worked_arr, json_type_array)) {
        size_t len = json_object_array_length(worked_arr);
        for (size_t i = 0; i < len; i++) {
            json_object *o = json_object_array_get_idx(worked_arr, i);
            enum SpotType type = json_object_get_int(json_object_object_get(o, "type"));
            long id = json_object_get_int64(json_object_object_get(o, "id"));
            time_t timestamp = json_object_get_int64(json_object_object_get(o, "timestamp"));
            add_to_list(WORKED, type, id, timestamp);
        }
    }
    json_object_put(root);
}

void log_worked(const generic_spot_t *spot) {
    char *home = getenv("HOME");
    if (!home) return;
    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/spota.csv", home);
    FILE *fp = fopen(filepath, "a");
    if (!fp) return;
    time_t ts = spot->type == POTA ? ((pota_spot_t *)spot->specific)->timestamp : ((sota_spot_t *)spot->specific)->timestamp;
    struct tm *local = localtime(&ts);
    struct tm *gmt = gmtime(&ts);
    char local_str[20], gmt_str[20];
    strftime(local_str, sizeof(local_str), "%Y-%m-%d %H:%M:%S", local);
    strftime(gmt_str, sizeof(gmt_str), "%Y-%m-%d %H:%M:%S", gmt);
    if (spot->type == POTA) {
        pota_spot_t *p = (pota_spot_t *)spot->specific;
        fprintf(fp, "%s,%s,%ld,%s,%.3f,%s,%s\n",
                local_str, gmt_str, ts,
                p->mode ? p->mode : "N/A",
                p->frequency / 1000000.0,
                p->activator ? p->activator : "N/A",
                p->reference ? p->reference : "N/A");
    } else {
        sota_spot_t *s = (sota_spot_t *)spot->specific;
        char summit[32];
        snprintf(summit, sizeof(summit), "%s/%s",
                 s->associationCode ? s->associationCode : "N/A",
                 s->summitCode ? s->summitCode : "N/A");
        fprintf(fp, "%s,%s,%ld,%s,%.3f,%s,%s\n",
                local_str, gmt_str, ts,
                s->mode ? s->mode : "N/A",
                s->frequency / 1000000.0,
                s->callsign ? s->callsign : "N/A",
                summit);
    }
    fclose(fp);
}
