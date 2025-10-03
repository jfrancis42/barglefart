// rig.c

#include "rig.h"
#include "globals.h"
#include <stdio.h>
#include <string.h>
#include <hamlib/rig.h>
#include <gtk/gtk.h>

#ifndef FILPATHLEN
#define FILPATHLEN 100
#endif

int add_rig(const struct rig_caps *caps, void *data) {
    GtkListStore *store = GTK_LIST_STORE(data);
    GtkTreeIter iter;
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s %s", caps->mfg_name, caps->model_name);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter, 0, buf, 1, caps->rig_model, -1);
    return 1;
}

void get_rig_settings(rig_settings_t *settings) {
    GtkTreeIter iter;
    settings->model = 0;
    if (gtk_combo_box_get_active_iter(GTK_COMBO_BOX(rig_model_combo), &iter)) {
        GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(rig_model_combo));
        gtk_tree_model_get(model, &iter, 1, &settings->model, -1);
    }

    const char *baud_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_baudrate_combo));
    settings->baudrate = atoi(baud_text ? baud_text : "9600");

    const char *databits_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_databits_combo));
    settings->databits = atoi(databits_text ? databits_text : "8");

    const char *stopbits_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_stopbits_combo));
    settings->stopbits = atoi(stopbits_text ? stopbits_text : "1");

    const char *parity_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_parity_combo));
    settings->parity = RIG_PARITY_NONE;
    if (strcmp(parity_text, "Odd") == 0) settings->parity = RIG_PARITY_ODD;
    else if (strcmp(parity_text, "Even") == 0) settings->parity = RIG_PARITY_EVEN;

    const char *handshake_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(rig_handshake_combo));
    settings->handshake = RIG_HANDSHAKE_NONE;
    if (strcmp(handshake_text, "XON/XOFF") == 0) settings->handshake = RIG_HANDSHAKE_XONXOFF;
    else if (strcmp(handshake_text, "Hardware") == 0) settings->handshake = RIG_HANDSHAKE_HARDWARE;

    settings->port = gtk_entry_get_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(rig_port_combo))));
    if (!settings->port) settings->port = "/dev/ttyUSB0";
}

void reinitialize_rig(const rig_settings_t *settings) {
    pthread_mutex_lock(&rig_mutex);
    if (global_rig) {
        rig_close(global_rig);
        rig_cleanup(global_rig);
        global_rig = NULL;
    }

    if (settings->model == RIG_MODEL_DUMMY) {
        // Dummy rig: initialize without serial port
        global_rig = rig_init(settings->model);
        if (!global_rig) {
            fprintf(stderr, "Failed to initialize Hamlib dummy rig\n");
            pthread_mutex_unlock(&rig_mutex);
            return;
        }
        // No serial port settings needed for dummy rig
        int retcode = rig_open(global_rig);
        if (retcode != RIG_OK) {
            fprintf(stderr, "Failed to open Hamlib dummy rig: %s\n", rigerror(retcode));
            rig_cleanup(global_rig);
            global_rig = NULL;
        }
    } else {
        // Non-dummy rig: proceed with serial port configuration
        global_rig = rig_init(settings->model);
        if (!global_rig) {
            fprintf(stderr, "Failed to initialize Hamlib rig\n");
            pthread_mutex_unlock(&rig_mutex);
            return;
        }

        strncpy(global_rig->state.rigport.pathname, settings->port, FILPATHLEN - 1);
        global_rig->state.rigport.pathname[FILPATHLEN - 1] = '\0';
        global_rig->state.rigport.parm.serial.rate = settings->baudrate;
        global_rig->state.rigport.parm.serial.data_bits = settings->databits;
        global_rig->state.rigport.parm.serial.stop_bits = settings->stopbits;
        global_rig->state.rigport.parm.serial.parity = settings->parity;
        global_rig->state.rigport.parm.serial.handshake = settings->handshake;

        int retcode = rig_open(global_rig);
        if (retcode != RIG_OK) {
            fprintf(stderr, "Failed to open Hamlib rig: %s\n", rigerror(retcode));
            rig_cleanup(global_rig);
            global_rig = NULL;
        }
    }
    pthread_mutex_unlock(&rig_mutex);
}

void cleanup_rig(void) {
    pthread_mutex_lock(&rig_mutex);
    if (global_rig) {
        rig_close(global_rig);
        rig_cleanup(global_rig);
        global_rig = NULL;
    }
    pthread_mutex_unlock(&rig_mutex);
}

void set_rig_frequency_and_mode(double frequency, const char *mode) {
    if (global_rig) {
        pthread_mutex_lock(&rig_mutex);
        vfo_t vfo = RIG_VFO_A;
        rig_set_freq(global_rig, vfo, frequency);
        if (mode) {
            if (strcasecmp(mode, "CW") == 0) {
                rig_set_mode(global_rig, vfo, RIG_MODE_CW, RIG_PASSBAND_NORMAL);
            } else if (strcasecmp(mode, "SSB") == 0) {
                rmode_t ssb_mode = RIG_MODE_USB;
                if (frequency < 10000000.0) {
                    if (!(frequency >= 5332000.0 && frequency <= 5403000.0)) {
                        ssb_mode = RIG_MODE_LSB;
                    }
                }
                rig_set_mode(global_rig, vfo, ssb_mode, RIG_PASSBAND_NORMAL);
            } else if (strcasecmp(mode, "USB") == 0) {
                rig_set_mode(global_rig, vfo, RIG_MODE_USB, RIG_PASSBAND_NORMAL);
            } else if (strcasecmp(mode, "LSB") == 0) {
                rig_set_mode(global_rig, vfo, RIG_MODE_LSB, RIG_PASSBAND_NORMAL);
            } else if (strcasecmp(mode, "FM") == 0) {
                rig_set_mode(global_rig, vfo, RIG_MODE_FM, RIG_PASSBAND_NORMAL);
            } else if (strcasecmp(mode, "AM") == 0) {
                rig_set_mode(global_rig, vfo, RIG_MODE_AM, RIG_PASSBAND_NORMAL);
            }
        }
        pthread_mutex_unlock(&rig_mutex);
    }
}
